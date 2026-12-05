# pizza

Animatronic pizza. An Arduino Mega 2560 drives five servos straight off its pins, animated
with [Bottango](https://www.bottango.com/), triggered by a PIR.

The firmware is Bottango's own Arduino driver (0.8.0e1, BSD-3, see
`BottangoArduinoDriver/BottangoArduinoLicence.txt`) plus a debug display. Motion is not in
this code: it lives in the Bottango project and is either streamed over USB or exported
into the sketch.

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

`BottangoArduinoDriver/PizzaConfig.h`:

| Define | What it does |
|---|---|
| `PIZZA_DEBUG_DISPLAY` | The TFT readout. Comment it out for the final build: the display code and the library drop out and the sketch is the stock driver again (25 KB against 48 KB). |
| `PIZZA_PIR_PIN` | The pin the display watches for the PIR. Display only, it triggers nothing. |
| `PIZZA_PRIMARY` | The display's accent colour. |

## The debug display

One row per registered servo: its pin, the pulse it is being sent in microseconds, and
where that sits between 500 and 2500. Top right is what the driver is doing (waiting for
the app, live, playing on its own, stopped). The footer shows what the Mega reads on the
PIR pin with a count of trips, and the worst loop time of the last second and since power
on. A loop over 20 ms turns red: that is one servo frame, and slower shows in the motion.

With nothing wired to the PIR pin it floats, and the trip count runs away. That is the
display telling the truth about the pin.

## Animating (live)

1. Leave `USE_CODE_COMMAND_STREAM` commented out in `BottangoArduinoModules.h` (the default).
2. Upload, then connect from the Bottango app over USB.
3. Add each servo as a pin servo with its pin. Start every servo at the default 1000 to
   2000 range and widen it per servo in the app.

## Running on its own (exported)

1. In the app, export the animations as code. Set the PIR there: give the animation a pin
   trigger on the PIR pin, "high" (the driver will not restart an animation that is already
   playing). Start, loop and idle animations are set in the same dialog.
2. Put the two generated files, `GeneratedCodeAnimations.cpp` and `.h`, next to the `.ino`.
3. Uncomment `USE_CODE_COMMAND_STREAM` in `BottangoArduinoModules.h` and upload.

Notes:

- A Mega has room for roughly 50 KB of exported animation, and cannot read them from SD.
  The debug display's fonts probably come out of the same budget, so measure the real
  limit with the display off.
- Exported animations do not blend into each other. Start and end each one on the same pose.
- If the PIR turns out to be a relay or open collector output rather than a driven level,
  set `EXPORTED_ANIMATION_INPUT` to `INPUT_PULLUP` in `BottangoArduinoConfig.h` and trigger
  on "low".
- A cooldown or a random pick between animations is a few lines in `onEarlyLoop` in
  `BottangoArduinoCallbacks.cpp`; the stock file has the example.

## The PIR

It runs on 12V. Before wiring it to the Mega, meter its output against ground, idle and
triggered. If it really drives 12V: 10k from the output to the pin, 4.7k from the pin to
ground (3.8V at 12V, 4.5V at 14V; the Mega reads high above 3.0V). The 4.7k also holds the
pin low at idle.

## Updating the Bottango driver

Replace `BottangoArduinoDriver/` with the folder from the new Bottango download, then put
back what is ours: the three `Pizza*` files, the two lines in the `.ino`, and the lines
marked `PIZZA` in `BottangoArduinoCallbacks.cpp`. The commit that added the display shows
exactly those lines.

## Checking the display without the hardware

`tools/display-render` compiles `PizzaDebugDisplay.cpp` for the PC against a stand-in for
the TFT library that uses the library's real fonts, walks it through every state and writes
each screen as an image. It also checks that no single draw is large enough to stall the
driver and that moving markers leave nothing behind. See the comment at the top of
`tools/display-render/main.cpp`.

`pir_display/` is the old PCA9685 demo sketch, kept until the new wiring is proven.
