#ifndef PizzaConfig_h
#define PizzaConfig_h

// Everything the pizza adds on top of the stock Bottango driver is switched here.

// !! DEBUG DISPLAY !!
// The 480x320 parallel TFT shield (Bodmer's TFT_HX8357 library). Dev only.
// Comment this line out for the final build: the display code, its fonts and the
// library all drop out of the sketch, and the library no longer has to be installed.
#define PIZZA_DEBUG_DISPLAY

// !! PIR !!
// The pin the PIR's output lands on (after the divider). It is only read by the debug
// display, to show what the Mega actually sees on that pin. The trigger itself is not
// code: it is the "pin trigger" set per animation in Bottango's export dialog.
// Comment out if no PIR is wired.
#define PIZZA_PIR_PIN 2

// !! LOOK !!
// The one accent colour of the debug display, RGB565.
#define PIZZA_PRIMARY 0xFD20

#endif
