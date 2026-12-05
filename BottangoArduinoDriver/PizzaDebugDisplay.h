#ifndef PizzaDebugDisplay_h
#define PizzaDebugDisplay_h

#include "PizzaConfig.h"

// What the driver is doing, on the TFT. Bottango owns the serial port, so
// Serial.print debugging is out; this is the debug channel while the shield is on.
//
// Nothing here knows about Bottango's types: BottangoArduinoCallbacks.cpp feeds it.
// With PIZZA_DEBUG_DISPLAY off every call below is an empty inline and costs nothing.
namespace PizzaDebug
{
    enum Mode : unsigned char
    {
        MODE_WAITING,  // powered, no handshake with the Bottango app yet
        MODE_LIVE,     // the app is driving over USB
        MODE_EXPORTED, // playing animations compiled into the sketch
        MODE_STOPPED   // the app sent stop
    };

#ifdef PIZZA_DEBUG_DISPLAY
    // once, before the driver starts: clears the screen (blocks ~70 ms)
    void begin();

    void setMode(Mode mode);

    // exported mode only: what the show is doing ("greeting", "bit 4", "resting").
    // lit: draw it in the accent colour
    void setActivity(const char *text, bool lit);

    // key is any pointer that stays the same for the life of the effector
    void effectorAdded(const void *key, const char *identifier);
    void effectorRemoved(const void *key);
    void effectorSignal(const void *key, int signal);

    // every loop. Draws at most one small piece per call, so the driver's loop
    // is never held long enough to drop serial bytes.
    void tick();
#else
    inline void begin() {}
    inline void setMode(Mode) {}
    inline void setActivity(const char *, bool) {}
    inline void effectorAdded(const void *, const char *) {}
    inline void effectorRemoved(const void *) {}
    inline void effectorSignal(const void *, int) {}
    inline void tick() {}
#endif
} // namespace PizzaDebug

#endif
