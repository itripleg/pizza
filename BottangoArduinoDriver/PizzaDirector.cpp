#include "PizzaDirector.h"

namespace PizzaDirector
{
    namespace
    {
        const uint8_t MAX_EXTRAS = 32; // the driver's MAX_EXPORTED_ANIMATIONS

        enum State : uint8_t
        {
            WARMING,    // just powered on, not trusting the PIR yet
            RESTING,    // nobody there (or taking a breather): the rest loop, or still
            PERFORMING, // an animation is playing for someone, let it finish
            PAUSING     // between two animations, someone still there
        };

        enum Part : uint8_t
        {
            GREETING,
            EXTRA,
            SIGNOFF
        };

        Settings settings;
        uint8_t count = 0;

        State state = WARMING;
        Part part = GREETING;
        uint8_t playingIndex = 0;

        unsigned long startedMs = 0;
        unsigned long lastMotionMs = 0;
        bool motionSeen = false;
        unsigned long pauseUntilMs = 0;
        unsigned long restUntilMs = 0;
        bool breather = false;

        // Motion only counts towards the next animation if it was seen since the last one
        // ended, and after its cooldown. The linger alone would let a PIR that has already
        // gone quiet start another.
        bool freshMotion = false;
        bool cooling = false;
        unsigned long coolUntilMs = 0;

        uint8_t extrasThisVisit = 0;

        // the extras, dealt like a shuffled deck: every one comes up before any repeats
        uint8_t bag[MAX_EXTRAS];
        uint8_t bagSize = 0;
        uint8_t bagNext = 0;
        uint8_t lastExtra = 255;

        uint32_t rng = 0x9E3779B9UL;

        char description[12];

        uint32_t nextRandom()
        {
            rng ^= rng << 13;
            rng ^= rng >> 17;
            rng ^= rng << 5;
            return rng;
        }

        // the moment someone walks up is the only unpredictable thing this board ever sees
        void stirRandom(unsigned long nowMs)
        {
            rng ^= (uint32_t)nowMs * 2654435761UL;
            if (rng == 0)
            {
                rng = 0x9E3779B9UL;
            }
            nextRandom();
        }

        bool has(int8_t index)
        {
            return index >= 0 && index < (int)count;
        }

        // true once nowMs has reached untilMs, also across the 49 day wrap of millis()
        bool reached(unsigned long nowMs, unsigned long untilMs)
        {
            return (long)(nowMs - untilMs) >= 0;
        }

        void shuffleBag()
        {
            for (uint8_t i = bagSize; i > 1; i--)
            {
                uint8_t j = nextRandom() % i;
                uint8_t swap = bag[i - 1];
                bag[i - 1] = bag[j];
                bag[j] = swap;
            }
            // a fresh deck must not open with the extra that closed the last one
            if (bagSize > 1 && bag[0] == lastExtra)
            {
                uint8_t swap = bag[0];
                bag[0] = bag[bagSize - 1];
                bag[bagSize - 1] = swap;
            }
            bagNext = 0;
        }

        uint8_t dealExtra()
        {
            if (bagNext >= bagSize)
            {
                shuffleBag();
            }
            lastExtra = bag[bagNext++];
            return lastExtra;
        }

        Order none()
        {
            Order order = {Order::NONE, 0, false};
            return order;
        }

        Order perform(uint8_t index, Part what)
        {
            state = PERFORMING;
            part = what;
            playingIndex = index;
            Order order = {Order::START, index, false};
            return order;
        }

        Order rest(unsigned long nowMs)
        {
            state = RESTING;
            restUntilMs = nowMs + (breather ? settings.breatherMs : 0);
            if (has(settings.rest))
            {
                Order order = {Order::START, (uint8_t)settings.rest, true};
                return order;
            }
            Order order = {Order::STOP, 0, false};
            return order;
        }

        bool breatherDue()
        {
            return settings.extrasBeforeBreather > 0 && extrasThisVisit >= settings.extrasBeforeBreather;
        }

        // the visit is over: say goodbye if there is a goodbye, then rest
        Order leave(unsigned long nowMs)
        {
            breather = breatherDue();
            if (has(settings.signoff))
            {
                return perform((uint8_t)settings.signoff, SIGNOFF);
            }
            return rest(nowMs);
        }

        // the next thing to do for someone who is still there
        Order nextExtra()
        {
            if (bagSize > 0)
            {
                extrasThisVisit++;
                return perform(dealExtra(), EXTRA);
            }
            // no extras exported: the greeting is all there is, so it comes round again
            if (has(settings.greeting))
            {
                extrasThisVisit++;
                return perform((uint8_t)settings.greeting, GREETING);
            }
            return none();
        }
    } // namespace

    void begin(const Settings &newSettings, uint8_t animationCount, unsigned long nowMs)
    {
        settings = newSettings;
        count = animationCount;
        if (settings.gapMaxMs < settings.gapMinMs)
        {
            settings.gapMaxMs = settings.gapMinMs;
        }
        // A lone animation has index 0, which the config normally names as the rest loop.
        // Left at that it would loop for ever and the PIR would do nothing.
        if (count == 1 && settings.greeting >= 0)
        {
            settings.greeting = 0;
            settings.rest = -1;
            settings.signoff = -1;
        }

        bagSize = 0;
        for (uint8_t i = 0; i < count && bagSize < MAX_EXTRAS; i++)
        {
            if ((int)i != settings.rest && (int)i != settings.greeting && (int)i != settings.signoff)
            {
                bag[bagSize++] = i;
            }
        }
        bagNext = bagSize; // shuffle on the first deal
        lastExtra = 255;

        state = WARMING;
        startedMs = nowMs;
        motionSeen = false;
        freshMotion = false;
        cooling = false;
        breather = false;
        extrasThisVisit = 0;
    }

    Order update(bool motion, bool playing, unsigned long nowMs)
    {
        if (cooling && reached(nowMs, coolUntilMs))
        {
            cooling = false;
        }
        if (motion)
        {
            lastMotionMs = nowMs;
            motionSeen = true;
            freshMotion = freshMotion || !cooling;
        }
        bool present = motionSeen && (nowMs - lastMotionMs) <= settings.lingerMs;

        switch (state)
        {
        case WARMING:
            if (reached(nowMs, startedMs + settings.warmupMs))
            {
                motionSeen = false; // whatever the PIR did while warming up does not count
                freshMotion = false;
                breather = false;
                return rest(nowMs);
            }
            return none();

        case RESTING:
            if (breather && reached(nowMs, restUntilMs))
            {
                breather = false;
            }
            if (present && freshMotion && !breather)
            {
                stirRandom(nowMs);
                extrasThisVisit = 0;
                if (has(settings.greeting))
                {
                    return perform((uint8_t)settings.greeting, GREETING);
                }
                return nextExtra();
            }
            return none();

        case PERFORMING:
            if (playing)
            {
                return none();
            }
            if (part == SIGNOFF)
            {
                return rest(nowMs);
            }
            cooling = bagSize == 0 && settings.cooldownMs > 0;
            coolUntilMs = nowMs + settings.cooldownMs;
            freshMotion = motion && !cooling;
            if (!present || breatherDue())
            {
                return leave(nowMs);
            }
            state = PAUSING;
            pauseUntilMs = nowMs + settings.gapMinMs + nextRandom() % (settings.gapMaxMs - settings.gapMinMs + 1);
            return none();

        case PAUSING:
            if (!present)
            {
                return leave(nowMs);
            }
            if (freshMotion && reached(nowMs, pauseUntilMs))
            {
                return nextExtra();
            }
            return none();
        }
        return none();
    }

    const char *describe()
    {
        const char *text = "resting";
        if (state == WARMING)
        {
            text = "warming up";
        }
        else if (state == RESTING && breather)
        {
            text = "breather";
        }
        else if (state == PAUSING)
        {
            text = "pause";
        }
        else if (state == PERFORMING)
        {
            if (part == GREETING)
            {
                text = "greeting";
            }
            else if (part == SIGNOFF)
            {
                text = "sign-off";
            }
            else
            {
                // "extra 12"
                strcpy(description, "extra ");
                uint8_t n = playingIndex;
                char *p = description + 6;
                if (n >= 100)
                {
                    *p++ = '0' + n / 100;
                }
                if (n >= 10)
                {
                    *p++ = '0' + (n / 10) % 10;
                }
                *p++ = '0' + n % 10;
                *p = 0;
                return description;
            }
        }
        return text;
    }
} // namespace PizzaDirector
