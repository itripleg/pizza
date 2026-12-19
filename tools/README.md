# Checking without the hardware

It needs only a C++17 compiler on the PC; the build line is at the top of `main.cpp`.

- `director-test` runs the director against a fake clock, PIR and player, prints the
  timeline of a visit and checks its rules: nothing cut short, no extra twice running, the
  breather, the warm-up, one animation and four, a clock wrap.

The old PCA9685 demo sketch is in `pir_display/`, kept until the new wiring is proven.
`site/` is the quick reference page. `publish-site.sh` puts it on the haven with the wiring
picture and a zip of the `handoff` branch. None of this goes into the handoff.
