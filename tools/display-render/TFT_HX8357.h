// host stand-in for Bodmer's TFT_HX8357: a 480x320 framebuffer and the handful of
// calls PizzaDebugDisplay.cpp makes, drawn with the library's real font tables.
#pragma once
#include "Arduino.h"

#define TFT_BLACK 0x0000
#define TFT_LIGHTGREY 0xC618
#define TFT_DARKGREY 0x7BEF
#define TFT_GREEN 0x07E0
#define TFT_RED 0xF800
#define TFT_WHITE 0xFFFF
#define TFT_ORANGE 0xFD20

extern const unsigned char widtbl_f16[96];
extern const unsigned char *const chrtbl_f16[96];
extern const unsigned char widtbl_f32[96];
extern const unsigned char *const chrtbl_f32[96];

namespace HostTft
{
    const int W = 480, H = 320;
    extern uint16_t fb[H][W];
    extern long pixels;    // pixels pushed since last reset
    extern long offscreen; // pixels that fell outside the panel
    inline void put(int x, int y, uint16_t c)
    {
        pixels++;
        if (x < 0 || y < 0 || x >= W || y >= H)
        {
            offscreen++;
            return;
        }
        fb[y][x] = c;
    }
}

class TFT_HX8357
{
public:
    void init() {}
    void setRotation(uint8_t) {}
    void fillScreen(uint16_t c) { fillRect(0, 0, HostTft::W, HostTft::H, c); }
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t c)
    {
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                HostTft::put(x + i, y + j, c);
    }
    void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t c) { fillRect(x, y, w, 1, c); }
    void drawFastVLine(int16_t x, int16_t y, int16_t h, uint16_t c) { fillRect(x, y, 1, h, c); }
    void setTextColor(uint16_t fg, uint16_t bg)
    {
        this->fg = fg;
        this->bg = bg;
    }
    int16_t textWidth(char *s, int16_t font)
    {
        int16_t w = 0;
        const unsigned char *tbl = font == 2 ? widtbl_f16 : widtbl_f32;
        while (*s)
            w += tbl[(uint8_t)(*s++) - 32];
        return w;
    }
    int16_t drawChar(uint8_t ch, int16_t x, int16_t y, int16_t font)
    {
        ch -= 32;
        if (font == 2)
        {
            int width = widtbl_f16[ch];
            const unsigned char *p = chrtbl_f16[ch];
            int bytes = (width + 6) / 8;
            if (x + width >= HostTft::W) // the library refuses a font 2 glyph that touches the right edge
                return width;
            for (int row = 0; row < 16; row++)
                for (int col = 0; col < width; col++)
                {
                    bool on = col < bytes * 8 && (p[row * bytes + col / 8] & (0x80 >> (col % 8)));
                    HostTft::put(x + col, y + row, on ? fg : bg);
                }
            return width;
        }
        int width = widtbl_f32[ch];
        const unsigned char *p = chrtbl_f32[ch];
        int total = width * 26, pc = 0;
        while (pc < total)
        {
            uint8_t line = *p++;
            bool on = line & 0x80;
            int run = (line & 0x7F) + 1;
            while (run-- && pc < total)
            {
                HostTft::put(x + pc % width, y + pc / width, on ? fg : bg);
                pc++;
            }
        }
        return width;
    }
    int16_t drawString(char *s, int16_t x, int16_t y, int16_t font)
    {
        int16_t sum = 0;
        while (*s)
            sum += drawChar(*s++, x + sum, y, font);
        return sum;
    }

private:
    uint16_t fg = 0xFFFF, bg = 0;
};
