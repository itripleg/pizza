#include "PizzaDebugDisplay.h"

#ifdef PIZZA_DEBUG_DISPLAY

#include <Arduino.h>
#include <TFT_HX8357.h>

// The screen, landscape 480 x 320:
//
//   pizza                                   live from bottango     header
//   ----------------------------------------------------------
//   id        us     500    1000    1500    2000    2500           scale
//   5       1500      |------|------[]------|------|               one row per effector
//   6       1210      |----[]|-------|------|------|
//   ...
//   ----------------------------------------------------------
//   pir pin 2  high  x3      bit 4           loop 2 ms, peak 6     footer
//
// Every draw is a "job" of a few thousand pixels at most, and tick() runs one job
// per slice. That keeps the longest stall of the driver's loop to a couple of
// milliseconds: the Mega's serial buffer is 64 bytes, about 5 ms at 115200 baud.

namespace PizzaDebug
{
    namespace
    {
        TFT_HX8357 tft = TFT_HX8357();

        // ---- colours: one accent, the rest neutral, green and red kept for meaning ----
        const uint16_t COL_BG = TFT_BLACK;
        const uint16_t COL_PRIMARY = PIZZA_PRIMARY;
        const uint16_t COL_TEXT = TFT_WHITE;
        const uint16_t COL_LABEL = TFT_LIGHTGREY;
        const uint16_t COL_DIM = TFT_DARKGREY;
        const uint16_t COL_GOOD = TFT_GREEN;
        const uint16_t COL_BAD = TFT_RED;

        // ---- fonts (the library's built-in ones) ----
        const int SMALL = 2; // 16 px high
        const int SMALL_H = 16;
        const int BIG = 4; // 26 px high
        const int BIG_H = 26;

        // ---- layout ----
        const int SCREEN_W = 480;
        const int MARGIN = 12;

        const int TITLE_Y = 8;
        const int MODE_Y = 14;
        const int MODE_W = 240;
        const int HEADER_RULE_Y = 40;

        const int SCALE_Y = 46;

        const int MAX_ROWS = 6;
        const int ROW_Y0 = 66;
        const int ROW_H = 34;
        const int ROW_TEXT_DY = 4;
        const int ROW_MID_DY = 17;
        const int WIPE_W = SCREEN_W / 3;

        const int NUMBER_RIGHT = 196;
        const int NUMBER_W = 72;

        // the track maps 500..2500 us onto 240 px, a tick every 500 us
        const int SIGNAL_MIN = 500;
        const int SIGNAL_MAX = 2500;
        const int TRACK_X = 220;
        const int TRACK_SPAN = 240;
        const int TICKS = 5;
        const int TICK_GAP = TRACK_SPAN / (TICKS - 1);
        const int TICK_HALF = 4;
        const int MARKER_HALF = 2;
        const int MARKER_DY = 5;
        const int MARKER_H = 24;

        const int FOOTER_RULE_Y = 276;
        const int FOOTER_Y = 290;
        const int PIR_W = 180;
        const int ACTIVITY_X = 210;
        const int ACTIVITY_W = 90;
        const int LOOP_W = 160;

        // ---- timing ----
        const unsigned long SLICE_MS = 10;       // at least this long between two jobs
        const unsigned long LOOP_WINDOW_MS = 1000; // the loop figure is the worst loop in this window
        const int LOOP_SLOW_MS = 20;             // one servo frame; slower than this shows in the motion

        // ---- rows ----
        enum : uint8_t
        {
            ST_CLEAN, // nothing on screen, nothing to do
            ST_WIPE0, // clearing the row, a third at a time
            ST_WIPE1,
            ST_WIPE2,
            ST_FRAME, // label, track and ticks
            ST_LIVE   // following the signal
        };

        const int NOTHING = -32768;

        struct Row
        {
            const void *key; // the effector this row follows, nullptr when free
            char id[9];
            int signal;      // latest from the driver
            int shownSignal; // the number on screen
            int shownX;      // the marker on screen, NOTHING when there is none
            uint8_t stage;
        };

        Row rows[MAX_ROWS];

        // ---- jobs, served round robin ----
        enum : uint8_t
        {
            JOB_MODE,
            JOB_ROW0,
            JOB_PIR = JOB_ROW0 + MAX_ROWS,
            JOB_ACTIVITY,
            JOB_LOOP,
            JOB_EMPTY,
            JOB_COUNT
        };

        bool begun = false;
        uint8_t nextJob = 0;
        unsigned long lastDrawMs = 0;

        Mode mode = MODE_WAITING;
        bool modeDirty = true;

        char activity[14] = "";
        bool activityLit = false;
        bool activityDirty = true;

        bool emptyShown = false;

        unsigned long lastTickUs = 0;
        unsigned long worstUs = 0;
        unsigned long windowStartMs = 0;
        int loopMs = 0;  // worst loop of the last window
        int loopPeak = 0; // worst loop since power on
        bool loopDirty = true;

#ifdef PIZZA_PIR_PIN
        bool pirHigh = false;
        unsigned int pirTrips = 0;
        bool pirDirty = true;
#endif

        int fontHeight(int font)
        {
            return font == BIG ? BIG_H : SMALL_H;
        }

        int textWidth(const char *s, int font)
        {
            return tft.textWidth((char *)s, font);
        }

        // text with its left edge at x. The glyph cells are painted with the background
        // too, so drawing over older text of the same width leaves nothing behind.
        void textAt(const char *s, int x, int y, int font, uint16_t colour)
        {
            tft.setTextColor(colour, COL_BG);
            tft.drawString((char *)s, x, y, font);
        }

        // text inside the box [x, x + w), pushed left or right, the rest of the box cleared
        void textBox(const char *s, int x, int y, int w, int font, uint16_t colour, bool right)
        {
            int tw = textWidth(s, font);
            int gap = w - tw;
            if (gap < 0)
            {
                gap = 0;
            }
            if (right)
            {
                if (gap > 0)
                {
                    tft.fillRect(x, y, gap, fontHeight(font), COL_BG);
                }
                textAt(s, x + gap, y, font, colour);
            }
            else
            {
                textAt(s, x, y, font, colour);
                if (gap > 0)
                {
                    tft.fillRect(x + tw, y, gap, fontHeight(font), COL_BG);
                }
            }
        }

        int rowY(uint8_t i)
        {
            return ROW_Y0 + i * ROW_H;
        }

        int markerX(int signal)
        {
            if (signal < SIGNAL_MIN)
            {
                signal = SIGNAL_MIN;
            }
            if (signal > SIGNAL_MAX)
            {
                signal = SIGNAL_MAX;
            }
            return TRACK_X + (int)((long)(signal - SIGNAL_MIN) * TRACK_SPAN / (SIGNAL_MAX - SIGNAL_MIN));
        }

        void drawTicks(int y, int fromX, int toX)
        {
            for (int t = 0; t < TICKS; t++)
            {
                int tx = TRACK_X + t * TICK_GAP;
                if (tx >= fromX && tx <= toX)
                {
                    tft.drawFastVLine(tx, y + ROW_MID_DY - TICK_HALF, 2 * TICK_HALF + 1, COL_DIM);
                }
            }
        }

        void moveMarker(Row &row, int y, int x)
        {
            if (row.shownX == x)
            {
                return;
            }
            if (row.shownX != NOTHING)
            {
                // take the old marker off and put back the piece of track it covered
                int left = row.shownX - MARKER_HALF;
                int w = 2 * MARKER_HALF + 1;
                tft.fillRect(left, y + MARKER_DY, w, MARKER_H, COL_BG);
                tft.drawFastHLine(left, y + ROW_MID_DY, w, COL_DIM);
                drawTicks(y, left, left + w - 1);
            }
            tft.fillRect(x - MARKER_HALF, y + MARKER_DY, 2 * MARKER_HALF + 1, MARKER_H, COL_PRIMARY);
            row.shownX = x;
        }

        bool runRow(uint8_t i)
        {
            Row &row = rows[i];
            int y = rowY(i);

            switch (row.stage)
            {
            case ST_WIPE0:
            case ST_WIPE1:
            case ST_WIPE2:
                tft.fillRect((row.stage - ST_WIPE0) * WIPE_W, y, WIPE_W, ROW_H, COL_BG);
                if (row.stage == ST_WIPE2)
                {
                    row.stage = row.key != nullptr ? ST_FRAME : ST_CLEAN;
                }
                else
                {
                    row.stage++;
                }
                return true;

            case ST_FRAME:
                textAt(row.id, MARGIN, y + ROW_TEXT_DY, BIG, COL_LABEL);
                // the track runs a marker's half width past both ends, so a marker
                // parked at either end always has track under it to put back
                tft.drawFastHLine(TRACK_X - MARKER_HALF, y + ROW_MID_DY, TRACK_SPAN + 2 * MARKER_HALF + 1, COL_DIM);
                drawTicks(y, TRACK_X, TRACK_X + TRACK_SPAN);
                row.shownSignal = NOTHING;
                row.shownX = NOTHING;
                row.stage = ST_LIVE;
                return true;

            case ST_LIVE:
            {
                if (row.signal == NOTHING || row.signal == row.shownSignal)
                {
                    return false;
                }
                char buf[8];
                itoa(row.signal, buf, 10);
                textBox(buf, NUMBER_RIGHT - NUMBER_W, y + ROW_TEXT_DY, NUMBER_W, BIG, COL_TEXT, true);
                moveMarker(row, y, markerX(row.signal));
                row.shownSignal = row.signal;
                return true;
            }

            default:
                return false;
            }
        }

        bool runMode()
        {
            if (!modeDirty)
            {
                return false;
            }
            const char *text = "waiting for bottango";
            uint16_t colour = COL_DIM;
            if (mode == MODE_LIVE)
            {
                text = "live from bottango";
                colour = COL_PRIMARY;
            }
            else if (mode == MODE_EXPORTED)
            {
                text = "on its own";
                colour = COL_PRIMARY;
            }
            else if (mode == MODE_STOPPED)
            {
                text = "stopped";
                colour = COL_TEXT;
            }
            textBox(text, SCREEN_W - MARGIN - MODE_W, MODE_Y, MODE_W, SMALL, colour, true);
            modeDirty = false;
            return true;
        }

        bool runPir()
        {
#ifdef PIZZA_PIR_PIN
            if (!pirDirty)
            {
                return false;
            }
            char buf[32];
            char num[8];
            strcpy(buf, "pir pin ");
            itoa(PIZZA_PIR_PIN, num, 10);
            strcat(buf, num);
            strcat(buf, pirHigh ? "  high  x" : "  low  x");
            utoa(pirTrips, num, 10);
            strcat(buf, num);
            textBox(buf, MARGIN, FOOTER_Y, PIR_W, SMALL, pirHigh == (PIZZA_PIR_ACTIVE == HIGH) ? COL_GOOD : COL_DIM, false);
            pirDirty = false;
            return true;
#else
            return false;
#endif
        }

        bool runActivity()
        {
            if (!activityDirty)
            {
                return false;
            }
            // only the exported show has an activity; under the app there is nothing to say
            const char *text = mode == MODE_EXPORTED ? activity : "";
            textBox(text, ACTIVITY_X, FOOTER_Y, ACTIVITY_W, SMALL, activityLit ? COL_PRIMARY : COL_DIM, false);
            activityDirty = false;
            return true;
        }

        bool runLoop()
        {
            if (!loopDirty)
            {
                return false;
            }
            char buf[32];
            char num[8];
            strcpy(buf, "loop ");
            itoa(loopMs, num, 10);
            strcat(buf, num);
            strcat(buf, " ms, peak ");
            itoa(loopPeak, num, 10);
            strcat(buf, num);
            textBox(buf, SCREEN_W - MARGIN - LOOP_W, FOOTER_Y, LOOP_W, SMALL, loopMs >= LOOP_SLOW_MS ? COL_BAD : COL_DIM, true);
            loopDirty = false;
            return true;
        }

        // the first row's slot says so when there is nothing to show
        bool runEmpty()
        {
            if (emptyShown)
            {
                return false;
            }
            for (uint8_t i = 0; i < MAX_ROWS; i++)
            {
                if (rows[i].key != nullptr || rows[i].stage != ST_CLEAN)
                {
                    return false;
                }
            }
            textAt("no servos registered", MARGIN, rowY(0) + ROW_TEXT_DY + 5, SMALL, COL_DIM);
            emptyShown = true;
            return true;
        }

        bool runJob(uint8_t job)
        {
            if (job == JOB_MODE)
            {
                return runMode();
            }
            if (job < JOB_PIR)
            {
                return runRow(job - JOB_ROW0);
            }
            if (job == JOB_PIR)
            {
                return runPir();
            }
            if (job == JOB_ACTIVITY)
            {
                return runActivity();
            }
            if (job == JOB_LOOP)
            {
                return runLoop();
            }
            return runEmpty();
        }

        Row *findRow(const void *key)
        {
            for (uint8_t i = 0; i < MAX_ROWS; i++)
            {
                if (rows[i].key == key)
                {
                    return &rows[i];
                }
            }
            return nullptr;
        }
    } // namespace

    void begin()
    {
        tft.init();
        tft.setRotation(1);
        tft.fillScreen(COL_BG);

        textAt("pizza", MARGIN, TITLE_Y, BIG, COL_PRIMARY);
        tft.fillRect(0, HEADER_RULE_Y, SCREEN_W, 2, COL_PRIMARY);

        textAt("id", MARGIN, SCALE_Y, SMALL, COL_DIM);
        textAt("us", NUMBER_RIGHT - textWidth("us", SMALL), SCALE_Y, SMALL, COL_DIM);
        for (int t = 0; t < TICKS; t++)
        {
            char buf[8];
            itoa(SIGNAL_MIN + t * ((SIGNAL_MAX - SIGNAL_MIN) / (TICKS - 1)), buf, 10);
            textAt(buf, TRACK_X + t * TICK_GAP - textWidth(buf, SMALL) / 2, SCALE_Y, SMALL, COL_DIM);
        }

        tft.drawFastHLine(0, FOOTER_RULE_Y, SCREEN_W, COL_DIM);

        for (uint8_t i = 0; i < MAX_ROWS; i++)
        {
            rows[i].key = nullptr;
            rows[i].id[0] = 0;
            rows[i].signal = NOTHING;
            rows[i].shownSignal = NOTHING;
            rows[i].shownX = NOTHING;
            rows[i].stage = ST_CLEAN;
        }

        windowStartMs = millis();
        begun = true;
    }

    void setMode(Mode newMode)
    {
        if (newMode != mode)
        {
            mode = newMode;
            modeDirty = true;
            activityDirty = true;
        }
    }

    void setActivity(const char *text, bool lit)
    {
        if (lit != activityLit || strncmp(text, activity, sizeof(activity) - 1) != 0)
        {
            strncpy(activity, text, sizeof(activity) - 1);
            activity[sizeof(activity) - 1] = 0;
            activityLit = lit;
            activityDirty = true;
        }
    }

    void effectorAdded(const void *key, const char *identifier)
    {
        if (key == nullptr || findRow(key) != nullptr)
        {
            return;
        }
        Row *row = findRow(nullptr); // the first free row; more effectors than rows go unshown
        if (row == nullptr)
        {
            return;
        }
        row->key = key;
        strncpy(row->id, identifier, sizeof(row->id) - 1);
        row->id[sizeof(row->id) - 1] = 0;
        row->signal = NOTHING;
        row->stage = ST_WIPE0;
        emptyShown = false; // with nothing registered the free row is the first, where the notice sits
    }

    void effectorRemoved(const void *key)
    {
        if (key == nullptr)
        {
            return;
        }
        Row *row = findRow(key);
        if (row != nullptr)
        {
            row->key = nullptr;
            row->stage = ST_WIPE0;
        }
    }

    void effectorSignal(const void *key, int signal)
    {
        Row *row = findRow(key);
        if (row != nullptr)
        {
            row->signal = signal;
        }
    }

    void tick()
    {
        if (!begun)
        {
            return;
        }

        // worst loop time in the last window, our own drawing included
        unsigned long nowUs = micros();
        if (lastTickUs != 0)
        {
            unsigned long took = nowUs - lastTickUs;
            if (took > worstUs)
            {
                worstUs = took;
            }
        }
        lastTickUs = nowUs;

        unsigned long nowMs = millis();
        if (nowMs - windowStartMs >= LOOP_WINDOW_MS)
        {
            unsigned long ms = (worstUs + 999) / 1000;
            if (ms > 999)
            {
                ms = 999;
            }
            if ((int)ms != loopMs)
            {
                loopMs = (int)ms;
                loopDirty = true;
            }
            if (loopMs > loopPeak)
            {
                loopPeak = loopMs;
                loopDirty = true;
            }
            worstUs = 0;
            windowStartMs = nowMs;
        }

#ifdef PIZZA_PIR_PIN
        // read only: PizzaShow::begin() set the pin's mode
        bool high = digitalRead(PIZZA_PIR_PIN) == HIGH;
        if (high != pirHigh)
        {
            pirHigh = high;
            if (high == (PIZZA_PIR_ACTIVE == HIGH))
            {
                pirTrips++; // a trip is the pin going to whichever level means motion
            }
            pirDirty = true;
        }
#endif

        if (nowMs - lastDrawMs < SLICE_MS)
        {
            return;
        }
        for (uint8_t n = 0; n < JOB_COUNT; n++)
        {
            uint8_t job = (nextJob + n) % JOB_COUNT;
            if (runJob(job))
            {
                nextJob = (job + 1) % JOB_COUNT;
                lastDrawMs = millis();
                return;
            }
        }
    }
} // namespace PizzaDebug

#endif // PIZZA_DEBUG_DISPLAY
