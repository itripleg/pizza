# Animatronic pizza

An Arduino Mega 2560 moves five servos, and a motion sensor (PIR) tells it when someone is
there. The movements are made in the [Bottango](https://www.bottango.com/) app, then stored
on the Mega so the pizza runs without a computer.

## Quick start

### Everyday use

1. Plug it in. The servos go to their start position.
2. Give it 30 seconds. The motion sensor needs that long to settle, and is ignored until then.
3. Walk up to it. It plays, and keeps going while someone is there.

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
9. Open `BottangoArduinoModules.h` and remove the first `//` from this line:

   ```
   // #define USE_CODE_COMMAND_STREAM
   ```

10. Click **Upload** again. It now runs on its own.

To animate from Bottango again later, put the `//` back and upload.

### One animation or four

Both work, with nothing to change.

| Exported | What happens |
|---|---|
| **One** | Still until someone arrives, then it plays. It plays again while they stay. |
| **Four** | In this order: a **rest** loop for when nobody is there, a **greeting**, a **sign-off** for when they leave, and a **bit** that plays while they stay. |
| **More** | The first three as above. All the rest are bits, shuffled. |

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
| Nothing happens when you walk up | Wait 30 seconds after plugging in. Then check the sensor's knobs: TIME at minimum, LUX at the daylight end, SENS for range. |
| It never stops | The sensor is seeing something (heat, a fan, sunlight) or is wired wrongly. Turn SENS down. |
| The small light on the Mega blinks fast and nothing moves | The animations are too big. Use fewer keyframes, export and upload again. The Serial Monitor at 115200 says by how much. |
| Upload stops with `value of ... too large for field of 2 bytes` | The same: the animations are far too big. |
| Upload stops with `GeneratedCodeAnimations.h: No such file` | The two exported files are not next to the `.ino` (step 8). |
| Servos twitch or ignore it | Check that the servo supply, the sensor and the Mega share a ground. |

---

The rest is for whoever works on the wiring or the code.

## Wiring

| Pins | Used by |
|---|---|
| 0, 1 | USB serial, used by Bottango at 115200 baud |
| 2 | motion sensor output, through the divider below (`PIZZA_PIR_PIN`) |
| 5 to 9 | the five servo signals (suggested: each servo's pin is set in Bottango) |
| 13 | the built-in light. Do not put a servo here. |
| 22 to 41, 44 | the debug display, only while it is fitted |

Servo power comes from the conditioned supply, **never from the Mega's 5V pin**. The servo
supply ground, the sensor ground and a Mega GND pin must all be tied together.

### The motion sensor

It runs on 12V. **Before wiring it to the Mega, meter its output** against ground, idle and
triggered. 12V straight into a Mega pin destroys it.

- It drives 12V on motion: 10k from the output to the pin, 4.7k from the pin to ground
  (3.8V at 12V, 4.5V at 14V; the Mega reads high above 3.0V). Leave `PIZZA_PIR_INPUT` as
  `INPUT` and `PIZZA_PIR_ACTIVE` as `HIGH`.
- It is a relay contact or open collector that connects to ground on motion: wire it straight
  to the pin, no divider, and set `INPUT_PULLUP` and `LOW`.

## How it decides what to play

A motion sensor can only say "someone moved lately", so the show is built on how long people stay.

| What the sensor says | What plays |
|---|---|
| nobody there | the rest loop, or nothing if there is none |
| someone arrives | the greeting, once |
| still there when an animation ends | a pause of 1 to 4 s, then a bit (or the greeting again, if there are no bits) |
| gone when an animation ends | the sign-off, if there is one, then back to rest |

- A greeting, bit or sign-off is never cut short. Only the rest loop is interrupted, so keep
  it close to the common pose.
- Bits are dealt like a shuffled deck: every one comes up before any repeats.
- After the greeting and 6 more animations in one visit, it signs off and rests for 20 s
  whoever is watching. That lets the servos cool, and stops a sensor stuck on from running
  the show for ever. With one long animation that is seven plays in a row: lower
  `PIZZA_BITS_BEFORE_BREATHER` if the servos get hot.
- Someone counts as still there for 4 s after the sensor last saw them.

These rules replace the play on start, idle and pin trigger settings in Bottango's export dialog.

## Settings

All in `BottangoArduinoDriver/PizzaConfig.h`, each explained beside it.

| Setting | What it does |
|---|---|
| `PIZZA_PIR_PIN`, `PIZZA_PIR_INPUT`, `PIZZA_PIR_ACTIVE` | where the sensor is and how to read it |
| `PIZZA_ANIM_REST`, `_GREETING`, `_SIGNOFF` | which animation plays which part, -1 for none |
| `PIZZA_PIR_WARMUP_MS`, `PIZZA_LINGER_MS`, `PIZZA_GAP_MIN_MS`, `PIZZA_GAP_MAX_MS` | timing |
| `PIZZA_BITS_BEFORE_BREATHER`, `PIZZA_BREATHER_MS` | the forced rest |
| `PIZZA_DIRECTOR` | comment it out to use Bottango's own playback settings instead |
| `PIZZA_DEBUG_DISPLAY` | the bench display, off in the finished pizza |

## The debug display

![debug display](docs/debug-display.png)

An optional 480x320 TFT shield for the bench. It shows each servo's pulse in microseconds,
what the Mega reads on the sensor pin with a count of trips, what is playing, and the loop
time, which turns red past 20 ms. It is the easiest way to check the sensor wiring. With
nothing wired to pin 2 the pin floats and the count runs away.

To use it, uncomment `PIZZA_DEBUG_DISPLAY` and install **TFT_HX8357** from
https://github.com/Bodmer/TFT_HX8357 (it is not in the Library Manager). The panel type is
chosen in that library's `User_Setup.h`: a white or scrambled screen means it is wrong. Its
fonts cut the room for animations to about 48 KB, so switch it off for the final upload.

## The code

The firmware is Bottango's Arduino driver 0.8.0e1 with a few files added (`Pizza*`) and a few
lines changed, each marked `PIZZA`, in the `.ino`, `BottangoArduinoCallbacks.cpp` and
`BottangoArduinoConfig.h`.

| File | What it is |
|---|---|
| `PizzaConfig.h` | the settings |
| `PizzaDirector` | the rules above, with no Bottango or pin code in them |
| `PizzaShow` | reads the sensor and tells the driver what to play |
| `PizzaDebugDisplay` | the bench display |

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
