#ifndef PizzaDirector_h
#define PizzaDirector_h

#include <Arduino.h>

// Decides which animation plays next, from two facts: is the PIR seeing motion, and is
// an animation playing. It knows nothing about Bottango or pins: PizzaShow.cpp feeds it
// and carries out its orders, and the director-test tool on the
// bottango branch runs it on a PC with a fake clock.
namespace PizzaDirector
{
    struct Settings
    {
        // index of the animation for each part, -1 for none. Every other index is an extra.
        int8_t rest;
        int8_t greeting;
        int8_t signoff;

        unsigned long warmupMs; // motion is ignored for this long after begin()
        unsigned long lingerMs; // someone is still there this long after the last motion
        unsigned long gapMinMs; // pause between animations while someone stays
        unsigned long gapMaxMs;

        uint8_t extrasBeforeBreather; // 0: never take one
        unsigned long breatherMs;

        // with no extras: motion is ignored for this long after the greeting ends
        unsigned long cooldownMs;
    };

    struct Order
    {
        enum Kind : uint8_t
        {
            NONE,
            START, // play animation index, looping or once
            STOP   // stop whatever is playing
        };
        Kind kind;
        uint8_t index;
        bool loop;
    };

    // With a single animation exported, that animation is the greeting and there is no rest
    // loop or sign-off, unless settings.greeting is -1.
    void begin(const Settings &settings, uint8_t animationCount, unsigned long nowMs);

    // every loop. playing: is any animation running right now.
    Order update(bool motion, bool playing, unsigned long nowMs);

    // what it is doing, for the tests: "resting", "greeting", "extra 4", ...
    const char *describe();
} // namespace PizzaDirector

#endif
