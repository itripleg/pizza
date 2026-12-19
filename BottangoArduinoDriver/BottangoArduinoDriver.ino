// !!! DRIVER VERSION: 0.8.0e1 !!!
// !!! Api Version: 9 !!!

#include "src/BottangoCore.h"
#include "src/BasicCommands.h"
#include "PizzaDebugDisplay.h" // PIZZA
#include "PizzaShow.h"         // PIZZA

void setup()
{
  PizzaDebug::begin(); // PIZZA: before the driver, so the screen is up before serial opens
  PizzaShow::begin();  // PIZZA
  BottangoCore::bottangoSetup();
}

void loop()
{
  BottangoCore::bottangoLoop();
}
