# Checking without the hardware

Both need only a C++17 compiler on the PC; the build line is at the top of each `main.cpp`.

- `director-test` runs the director against a fake clock, PIR and player, prints the
  timeline of a visit and checks its rules: nothing cut short, no bit twice running, the
  breather, the warm-up, one animation and four, a clock wrap.
- `display-render` draws the debug display with the TFT library's real fonts, walks it
  through every state and writes each screen as an image. It also checks that no single draw
  is large enough to stall the driver and that moving markers leave nothing behind.

The old PCA9685 demo sketch is in `pir_display/`, kept until the new wiring is proven.
`site/` is the bench status page. Neither, nor this folder, goes into the handoff.
