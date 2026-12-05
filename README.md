# pizza

Animatronic pizza. An Arduino Mega 2560 drives five servos straight off its pins, animated
with [Bottango](https://www.bottango.com/), and a PIR tells it when someone is there.

The firmware is Bottango's own Arduino driver (0.8.0e1, BSD-3, see
`BottangoArduinoDriver/BottangoArduinoLicence.txt`) plus two things of ours: a director
that picks which animation plays, and a debug display. Motion is not in this code: it
lives in the Bottango project and is either streamed over USB or exported into the sketch.

![debug display](docs/debug-display.png)

## Pins

| Pins | Used by |
|---|---|
| 0, 1 | USB serial. Bottango owns it at 115200 baud, so no `Serial.print` debugging. |
| 2 | PIR output, after level shifting (`PIZZA_PIR_PIN`) |
| 5 to 9 | the five servo signals (suggested; the pin of each servo is set in the Bottango app) |
| 22 to 41, 44 | the TFT shield, while it is fitted |

Avoid 13 for a servo (the bootloader blinks it) and 4 if the display library's `FAST_RS`
hack is ever turned on.

Servo power comes from the conditioned supply, never from the Mega's 5V pin. The servo
supply ground, the PIR ground and a Mega GND pin must all be tied together.

## Build

Board: Arduino Mega or Mega 2560 (`arduino:avr:mega`). Open
`BottangoArduinoDriver/BottangoArduinoDriver.ino`, or:

```
arduino-cli compile --fqbn arduino:avr:mega BottangoArduinoDriver
arduino-cli upload  --fqbn arduino:avr:mega -p COMx BottangoArduinoDriver
```

Libraries:

- **Servo** (Library Manager).
- **TFT_HX8357** by Bodmer, only while the debug display is on. It is not in the Library
  Manager: install it from https://github.com/Bodmer/TFT_HX8357. Which panel driver it
  talks to (`HX8357B`, `HX8357C`, `ILI9481`, `ILI9486`) is chosen in the library's own
  `User_Setup.h`, on each machine. A white or scrambled screen means that choice is wrong.

## The switches

All in `BottangoArduinoDriver/PizzaConfig.h`, each with its explanation beside it.

| Define | What it does |
|---|---|
| `PIZZA_DEBUG_DISPLAY` | The TFT readout. Comment it out for the final build and the display code and library drop out. |
| `PIZZA_PIR_PIN`, `PIZZA_PIR_INPUT`, `PIZZA_PIR_ACTIVE` | Where the PIR is and how to read it. |
| `PIZZA_DIRECTOR` | The director. Comment it out to go back to Bottango's own play, idle and pin trigger settings. |
| `PIZZA_ANIM_REST`, `_GREETING`, `_SIGNOFF` | Which exported animation plays which part. |
| `PIZZA_PIR_WARMUP_MS`, `PIZZA_LINGER_MS`, `PIZZA_GAP_MIN_MS`, `PIZZA_GAP_MAX_MS` | The director's timing. |
| `PIZZA_BITS_BEFORE_BREATHER`, `PIZZA_BREATHER_MS` | A forced rest after so many bits in one visit. |
| `PIZZA_PRIMARY` | The display's accent colour. |

## Animating (live)

1. Leave `USE_CODE_COMMAND_STREAM` commented out in `BottangoArduinoModules.h` (the default).
2. Upload, then connect from the Bottango app over USB.
3. Add each servo as a pin servo with its pin. Start every servo at the default 1000 to
   2000 range and widen it per servo in the app.

The director does nothing in this mode. The display still shows what the PIR pin reads.

## Running on its own (exported)

1. In the app, export the animations as code.
2. Put the two generated files, `GeneratedCodeAnimations.cpp` and `.h`, next to the `.ino`.
3. Uncomment `USE_CODE_COMMAND_STREAM` in `BottangoArduinoModules.h` and upload.

Notes:

- A Mega has room for roughly 50 KB of exported animation, and cannot read them from SD.
  Size follows the number of keyframes, not the seconds: about 40 bytes per keyframe per
  servo (an estimate from the driver's command format). The size of the generated file is
  the real figure. The debug display's fonts probably come out of the same budget, so
  measure the limit with the display off.
- Exported animations do not blend into each other. Start and end every one on the same pose.

## The director

One PIR can only say "someone moved lately", so the show is built on how long they stay:

| What the PIR says | What plays |
|---|---|
| nobody there | the rest loop, over and over (or nothing) |
| someone arrives | the greeting, once |
| they are still there when an animation ends | a pause of 1 to 4 s, then a bit |
| they have gone when an animation ends | the sign-off, then back to rest |

- Bits are dealt like a shuffled deck: every bit comes up before any comes round again, and
  never the same one twice running.
- It never cuts a greeting, a bit or the sign-off short. Only the rest loop is interrupted,
  so keep the rest loop close to the common pose.
- After 6 bits in one visit it signs off and rests for 20 s whoever is watching. That lets
  the servos cool, and stops a PIR pin stuck on from running the show for ever.
- For the first 30 s after power on it ignores the PIR, which is not to be trusted while
  it settles.
- Someone counts as still there for 4 s after the PIR last saw them.

Which animation is which goes by its index in the export, the first being 0. As shipped:
0 is the rest loop, 1 the greeting, 2 the sign-off, and every other animation is a bit.
Set a part to -1 if the pizza has none. With a single animation exported, set the greeting
to 0 and the other two to -1: it replays while someone is there.

Not yet known, because no export has been made: the order Bottango gives the animations
in the generated file. Check it after the first export. The debug display names what is
playing ("greeting", "bit 4", "sign-off"), which shows quickly if two are swapped.

With the director on, the play on start, idle and pin trigger settings in Bottango's
export dialog are switched off at power on, so the two cannot fight. Leave "play on
start" unticked: the driver starts that one before the director can stop it.

On the PIR itself (the garage light kind): turn its TIME knob to minimum so the firmware
owns the timing, and its LUX knob to the daylight end or it will not trigger in a lit room.
SENS is its range.

## The debug display

One row per registered servo: its pin, the pulse it is being sent in microseconds, and
where that sits between 500 and 2500. Top right is what the driver is doing (waiting for
the app, live, playing on its own, stopped). The footer shows what the Mega reads on the
PIR pin with a count of trips, what the director is doing, and the worst loop time of the
last second and since power on. A loop over 20 ms turns red: that is one servo frame, and
slower shows in the motion.

With nothing wired to the PIR pin it floats, and the trip count runs away. That is the
display telling the truth about the pin.

## Wiring the PIR

It runs on 12V. Before wiring it to the Mega, meter its output against ground, idle and
triggered.

- It drives 12V when it sees motion: 10k from the output to the pin, 4.7k from the pin to
  ground (3.8V at 12V, 4.5V at 14V; the Mega reads high above 3.0V). The 4.7k also holds
  the pin low at idle. Leave `PIZZA_PIR_INPUT` as `INPUT` and `PIZZA_PIR_ACTIVE` as `HIGH`.
- It is a relay contact or open collector that connects to ground on motion: wire it
  straight to the pin, no divider, and set `INPUT_PULLUP` and `LOW`.

## Updating the Bottango driver

Replace `BottangoArduinoDriver/` with the folder from the new Bottango download, then put
back what is ours: the `Pizza*` files, and the lines marked `PIZZA` in the `.ino` and in
`BottangoArduinoCallbacks.cpp`. `git diff` against the "Vendor the Bottango Arduino driver"
commit shows exactly those lines. `PizzaShow.cpp` reaches into the driver's exported
playback (`ExportedAnimationPlaybackControl`, `CommandStreamProvider`), so that is the file
to recheck when the driver changes.

## Checking without the hardware

Both need only a C++17 compiler on the PC; the build line is at the top of each `main.cpp`.

- `tools/director-test` runs the director against a fake clock, PIR and player, prints the
  timeline of a visit and checks its rules: nothing cut short, no bit twice running, the
  breather, the warm-up, a clock wrap.
- `tools/display-render` draws the debug display with the TFT library's real fonts, walks
  it through every state and writes each screen as an image. It also checks that no single
  draw is large enough to stall the driver and that moving markers leave nothing behind.

`pir_display/` is the old PCA9685 demo sketch, kept until the new wiring is proven.
