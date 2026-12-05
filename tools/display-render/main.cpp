// Renders the debug display on a PC, no Mega or panel needed.
//
// Drives PizzaDebugDisplay.cpp through the states the driver will put it in and writes
// each screen as a PPM, then prints three checks:
//   - the largest single draw, in pixels (keep it to a few thousand: each one stalls the driver's loop)
//   - whether rows that have been animated match a clean redraw (must be 0)
//   - pixels drawn outside the panel (must be 0)
//
// Build from this folder with any C++17 compiler, for example a portable zig:
//   zig c++ -std=c++17 -I . -I ../../BottangoArduinoDriver -I <Arduino libraries>/TFT_HX8357
//       main.cpp fonts.cpp ../../BottangoArduinoDriver/PizzaDebugDisplay.cpp -o render
// "-I ." has to come first, so Arduino.h and TFT_HX8357.h resolve to the stand-ins here.
#include "Arduino.h"
#include "TFT_HX8357.h"
#include "PizzaDebugDisplay.h"
#include <math.h>

namespace HostTft
{
    uint16_t fb[H][W];
    long pixels = 0;
    long offscreen = 0;
}

static unsigned long nowUs = 1000;
static int pirLevel = LOW;
unsigned long millis() { return nowUs / 1000; }
unsigned long micros() { return nowUs; }
int digitalRead(int) { return pirLevel; }

static long worstJob = 0;
static void loops(int n, unsigned long stepUs = 1500)
{
    for (int i = 0; i < n; i++)
    {
        nowUs += stepUs;
        HostTft::pixels = 0;
        PizzaDebug::tick();
        if (HostTft::pixels > worstJob)
            worstJob = HostTft::pixels;
    }
}

static void dump(const char *name)
{
    char path[128];
    sprintf(path, "%s.ppm", name);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P6\n%d %d\n255\n", HostTft::W, HostTft::H);
    for (int y = 0; y < HostTft::H; y++)
        for (int x = 0; x < HostTft::W; x++)
        {
            uint16_t c = HostTft::fb[y][x];
            unsigned char rgb[3] = {(unsigned char)(((c >> 11) & 31) * 255 / 31), (unsigned char)(((c >> 5) & 63) * 255 / 63), (unsigned char)((c & 31) * 255 / 31)};
            fwrite(rgb, 1, 3, f);
        }
    fclose(f);
}

static int keys[5];
static const char *ids[5] = {"3", "5", "6", "7", "8"};
static void addAll()
{
    for (int i = 0; i < 5; i++)
        PizzaDebug::effectorAdded(&keys[i], ids[i]);
}
static void setAll(const int *s)
{
    for (int i = 0; i < 5; i++)
        PizzaDebug::effectorSignal(&keys[i], s[i]);
}

int main()
{
    PizzaDebug::begin();
    loops(300);
    dump("1-waiting");

    PizzaDebug::setMode(PizzaDebug::MODE_LIVE);
    addAll();
    const int rest[5] = {1500, 1000, 2000, 620, 2500};
    setAll(rest);
    loops(600);
    dump("2-live");

    // motion: every servo sweeping, the PIR tripping, one slow loop
    for (int step = 0; step < 4000; step++)
    {
        int s[5];
        for (int i = 0; i < 5; i++)
            s[i] = 1500 + (int)(1100 * sin(step * 0.004 * (i + 1)));
        setAll(s);
        pirLevel = (step > 500 && step < 900) || (step > 2000) ? HIGH : LOW;
        loops(1, step == 3000 ? 26000 : 1500);
    }
    loops(200);
    dump("3-moving");

    // incremental drawing must leave what a clean redraw leaves
    setAll(rest);
    loops(600);
    static uint16_t after[HostTft::H][HostTft::W];
    memcpy(after, HostTft::fb, sizeof(after));
    for (int i = 0; i < 5; i++)
        PizzaDebug::effectorRemoved(&keys[i]);
    loops(600);
    addAll();
    setAll(rest);
    loops(600);
    long differ = 0;
    for (int y = 60; y < 272; y++)
        for (int x = 0; x < HostTft::W; x++)
            if (after[y][x] != HostTft::fb[y][x])
                differ++;

    for (int i = 0; i < 5; i++)
        PizzaDebug::effectorRemoved(&keys[i]);
    PizzaDebug::setMode(PizzaDebug::MODE_STOPPED);
    pirLevel = LOW;
    loops(2000);
    dump("4-stopped");

    PizzaDebug::setMode(PizzaDebug::MODE_EXPORTED);
    addAll();
    setAll(rest);
    PizzaDebug::setActivity("bit 4", true);
    loops(2000);
    dump("5-exported");

    printf("worst single job: %ld px\nrows differing after motion vs clean redraw: %ld px\noffscreen pixels: %ld\n", worstJob, differ, HostTft::offscreen);
    return 0;
}
