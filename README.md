# Animatronic pizza

An Arduino Mega 2560 moves five servos, and a motion sensor (PIR) tells it when someone is
there. The movements are made in the [Bottango](https://www.bottango.com/) app, then stored
on the Mega so the pizza runs without a computer.

The zip includes **Start here.html**. Open it in a browser for a visual guide, the wiring, and a
settings page that makes you an adjusted copy of this firmware with no code to edit. It works offline.
The page is built from the `bottango` branch; a plain checkout of this branch does not have it.

## Quick start

### Everyday use

1. Plug it in. The servos go to their start position.
2. Give it 30 seconds. The motion sensor needs that long to settle, and is ignored until then.
3. Walk up to it. It plays.

There is nothing to switch on or log in to. If it ever misbehaves, unplug it, wait a few
seconds and plug it back in. Keep fingers clear of it while it has power: it can move at
any time.

### Putting animations on it

You need a computer with the [Arduino IDE](https://www.arduino.cc/en/software) and Bottango,
and a USB cable.

**Once, to set up:**

1. In the Arduino IDE, open `BottangoArduinoDriver/BottangoArduinoDriver.ino`.
2. Choose **Tools > Board > Arduino Mega or Mega 2560**, and the Mega's port under
   **Tools > Port**.
3. In the Library Manager, install **Servo** if it is not there already.
4. Click **Upload**.

**Make the animations:**

5. Connect to the Mega from Bottango. Add each servo as a pin servo, with the pin it is
   wired to.
6. Animate. Start and end every animation in the same pose, or the pizza will jump between them.

**Put them on the pizza:**

7. In Bottango, export the animations as code. Leave "play on start" unticked.
8. Copy the two files it makes, `GeneratedCodeAnimations.h` and `GeneratedCodeAnimations.cpp`,
   into the `BottangoArduinoDriver` folder, next to the `.ino`.
9. Click **Upload** again. It finds the files and runs on its own.

To animate from Bottango again later, move those two files out of the folder and upload.

### One animation or four

Both work, with nothing to change.

| Exported | What happens |
|---|---|
| **One** | Still until someone arrives, then it plays once. After a cooldown of 60 s it is ready for the next person. |
| **Four** | In this order: a **rest** loop for when nobody is there, a **greeting**, a **sign-off** for when they leave, and an **extra**, a short routine for people who stay after the greeting. |
| **More** | The first three as above. All the others are extras, shuffled. |

Any of them can be tiny, or have no movement at all. Rest is the one to think about: it runs all
day, so a still or barely moving rest saves wear on the servos.

The order is the order in the exported file. If the wrong one plays at the wrong time, change
the three `PIZZA_ANIM_` numbers in `PizzaConfig.h`. The first animation is 0.

### How long can it be?

The Mega holds about **62 KB** of animation in total. What uses space is keyframes, not
seconds, at roughly 40 bytes per keyframe per servo:

- All five servos keyed twice a second: about two and a half minutes.
- Slower, calmer movement: much longer.

So one long animation fits, as long as it is not packed with keyframes. Ignore the "Sketch
uses" percentage the Arduino IDE prints: animations run out of room long before that does.

### If something is wrong

| What you see | What to do |
|---|---|
| Nothing happens when you walk up | Wait 30 seconds after plugging in, then walk past the sensor. With one animation, also wait out the cooldown after it last played. |
| It plays too often, or for nobody | Watch the small light on the Mega: it is on while the sensor sees something. Then change the cooldown, or the sensor's one knob. |
| It never stops | The sensor is seeing something (heat, a fan, sunlight) or is wired wrongly. Clear its view for a minute, then try its one knob. |
| The small light on the Mega blinks fast and nothing moves | The animations are too big. Use fewer keyframes, export and upload again. The Serial Monitor at 115200 says by how much. |
| Upload stops with `value of ... too large for field of 2 bytes` | The same: the animations are far too big. |
| It ignores the animations you exported | Both exported files must be next to the `.ino` (step 8). Then upload again. |
| Servos twitch or ignore it | Check that the servo supply, the sensor and the Mega share a ground. |

---

The rest is for whoever works on the wiring or the code.

## Wiring

As built, for reference.

![wiring](docs/wiring.svg)

Servo power comes from its own supply, never from the Mega's 5V pin. All the grounds are joined,
including the sensor's and the buck converter's.

### Servo limits

Each servo's range is set in Bottango (its min and max signal) and goes into every export. The
driver never sends a servo past it, so these numbers are what keeps the mechanism safe. Set
them once in the Bottango project and do not widen them to make an animation fit.

| Servo | Pin | Range (µs) | Home (µs) | Direction | Checked |
|---|---|---|---|---|---|
| Eye left/right | D5 | 1000–2000 | 1500 | lower looks to your left, facing the pizza | not yet |
| Eye up/down | D6 | 1000–2000 | 1590 | higher looks up | not yet |
| Blink | D7 | 1291–2000 | 1650 (open) | higher closes | not yet |
| Brow | D8 | 1000–2000 | 1202 | not attached yet | not yet |
| Wave | D9 | **1000–1262** | 1262 (arm at rest) | lower moves the arm out of rest | yes |

The servos run at 7.5 V from the supply, so each one must be rated for 7.5 V.

### The motion sensor

It runs on 12V and puts out 12V when it sees motion. A buck converter on that output brings it
down to 5V for pin 2. Its output must be set to 5V before it is connected to the Mega.

Recommended, not yet fitted: a 10 kΩ resistor from pin 2 to ground (dashed in the picture). It
pulls the pin low quickly when the sensor goes quiet, and keeps it low if the signal wire comes
loose. Without it the pizza may notice people leaving a little late, and a loose wire can
set off a show with nobody there.

If the sensor is ever replaced with one that switches to ground instead, wire that straight to
the pin, leave out the resistor, and set `PIZZA_PIR_INPUT` to `INPUT_PULLUP` and `PIZZA_PIR_ACTIVE` to `LOW`. 12V straight into a Mega pin destroys it.

## How it decides what to play

A motion sensor can only say "someone moved lately", so the show is built on how long people stay.

| What the sensor says | What plays |
|---|---|
| nobody there | the rest loop, or nothing if there is none |
| someone arrives | the greeting, once |
| still there when an animation ends | a pause of 1 to 4 s, then an extra |
| still there, but there are no extras | nothing for the 60 s cooldown, then the greeting again if the sensor still sees someone |
| gone when an animation ends | the sign-off, if there is one, then back to rest |

- A greeting, extra or sign-off is never cut short. Only the rest loop is interrupted, so keep
  it close to the common pose.
- Extras are dealt like a shuffled deck: every one comes up before any repeats.
- After the greeting and 6 more animations in one visit, it signs off and rests for 20 s
  whoever is watching. That lets the servos cool, and stops a sensor stuck on from running
  the show for ever.
- With no extras, the sensor is ignored during the cooldown. Someone who arrives in the middle
  of it and stays gets their play when it ends.
- Someone counts as still there for 4 s after the sensor last saw them. That only delays the
  sign-off: the next animation needs the sensor to have seen them since the last one ended.

These rules replace the play on start, idle and pin trigger settings in Bottango's export dialog.

## Settings

The easy way is the Settings tab of `Start here.html`. By hand, they are all in `BottangoArduinoDriver/PizzaConfig.h`, each explained beside it.

| Setting | What it does |
|---|---|
| `PIZZA_PIR_PIN`, `PIZZA_PIR_INPUT`, `PIZZA_PIR_ACTIVE` | where the sensor is and how to read it |
| `PIZZA_ANIM_REST`, `_GREETING`, `_SIGNOFF` | which animation plays which part, -1 for none |
| `PIZZA_COOLDOWN_MS` | with one animation: how long before it can play again |
| `PIZZA_PIR_WARMUP_MS`, `PIZZA_LINGER_MS`, `PIZZA_GAP_MIN_MS`, `PIZZA_GAP_MAX_MS` | timing |
| `PIZZA_EXTRAS_BEFORE_BREATHER`, `PIZZA_BREATHER_MS` | the forced rest |
| `PIZZA_DIRECTOR` | comment it out to use Bottango's own playback settings instead |

## The code

The firmware is Bottango's Arduino driver 0.8.0e1 with a few files added (`Pizza*`) and a few
lines changed, each marked `PIZZA`, in the `.ino`, the three `BottangoArduino` files next to it
and `src/CodeCommandStreamDataSource.cpp`.

| File | What it is |
|---|---|
| `PizzaConfig.h` | the settings |
| `PizzaDirector` | the rules above, with no Bottango or pin code in them |
| `PizzaShow` | reads the sensor and tells the driver what to play |

To build from the command line:

```
arduino-cli compile --fqbn arduino:avr:mega BottangoArduinoDriver
arduino-cli upload  --fqbn arduino:avr:mega -p COMx BottangoArduinoDriver
```

To move to a newer Bottango driver, replace the folder and put back the `Pizza*` files and
the marked lines. `PizzaShow.cpp` depends on the driver's playback internals, so recheck that one.

## Licence

See [LICENSE.txt](LICENSE.txt). In short: use and change it freely for this pizza, ask before
selling it or using it elsewhere. The Bottango driver has its own licence, in its folder.

## Credits

Made by Joshua Bell / Motherhaven. Animation by [Bottango](https://www.bottango.com/).
