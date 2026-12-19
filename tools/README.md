# Checking without the hardware

It needs only a C++17 compiler on the PC; the build line is at the top of `main.cpp`.

- `director-test` runs the director against a fake clock, PIR and player, prints the
  timeline of a visit and checks its rules: nothing cut short, no extra twice running, the
  breather, the warm-up, one animation and four, a clock wrap.

The old PCA9685 demo sketch is in `pir_display/`, kept until the new wiring is proven.
`site/` is the dashboard: quick start, reference, and settings that make an adjusted firmware zip
in the browser. `build-site.mjs` packs it into one file and into `pizza-handoff.zip`, and
`publish-site.sh` puts both on the haven. A haven sandboxes its pages and blocks files a page makes
itself, so there the settings can only be copied. Opened from the zip, everything works.
