#ifndef PizzaConfig_h
#define PizzaConfig_h

// Everything the pizza adds on top of the stock Bottango driver is switched here.

// !! PIR !!
// The pin the PIR's output lands on (brought down to 5V), and how to read it.
// A PIR that drives the pin high on motion: INPUT and HIGH.
// A relay or open collector PIR that pulls the pin to ground on motion: INPUT_PULLUP and LOW.
// Comment out PIZZA_PIR_PIN if no PIR is wired (the director needs it).
#define PIZZA_PIR_PIN 2
#define PIZZA_PIR_INPUT INPUT
#define PIZZA_PIR_ACTIVE HIGH

// !! DIRECTOR !!
// Decides which exported animation plays, from the PIR alone:
//   someone arrives         -> the greeting
//   they are still there    -> one extra after another, shuffled, never the same twice running
//   they have gone          -> the sign-off, then back to the rest loop
// It only acts when the sketch is playing exported animations (USE_CODE_COMMAND_STREAM in
// BottangoArduinoModules.h) and it never cuts an animation short, so every animation
// should start and end on the same pose.
// With the director on, the play / idle / pin trigger settings in Bottango's export
// dialog are ignored. Comment this line out to hand playback back to those settings.
#define PIZZA_DIRECTOR

// Which exported animation plays which part, by its index in the export (the first is 0).
// An extra is a short routine for people who stay after the greeting.
// -1 means the pizza has no such part. Every animation not named here is an extra.
// These fit an export of four: rest, greeting, sign-off, extra. With fewer, the missing parts
// are skipped. With only one, that one is the greeting, whatever index the others have: it
// plays once when someone arrives, and the pizza sits still otherwise.
#define PIZZA_ANIM_REST 0     // loops while nobody is there. -1: sit still
#define PIZZA_ANIM_GREETING 1 // plays once when someone arrives
#define PIZZA_ANIM_SIGNOFF 2  // plays once when they have gone

// A PIR's output is not to be trusted for a while after power on.
#define PIZZA_PIR_WARMUP_MS 30000

// With no extras (one animation, for example), the sensor is ignored for this long after the
// greeting ends. After that it plays again as soon as the sensor sees someone, whether they
// stayed or just arrived. Longer: closer to once per visitor. With extras this does nothing.
#define PIZZA_COOLDOWN_MS 60000

// Someone counts as still there for this long after the PIR last saw them.
// Covers the dead time a PIR has after its output drops.
#define PIZZA_LINGER_MS 4000

// The pause between two animations while someone stays: a random time in this range.
#define PIZZA_GAP_MIN_MS 1000
#define PIZZA_GAP_MAX_MS 4000

// After this many extras in one visit the pizza signs off and rests for the breather,
// whoever is watching. It gives the servos time to cool, and stops a PIR pin that is
// stuck on from running the show for ever. 0: never.
#define PIZZA_EXTRAS_BEFORE_BREATHER 6
#define PIZZA_BREATHER_MS 20000

#endif
