// !!! DRIVER VERSION: 0.8.0e1 !!!
// !!! Api Version: 9 !!!

#include "src/BottangoCore.h"
#include "src/BasicCommands.h"
#include "PizzaShow.h"         // PIZZA

void setup()
{
  PizzaShow::begin(); // PIZZA: before the driver, so it can refuse to start
  BottangoCore::bottangoSetup();
}

void loop()
{
  BottangoCore::bottangoLoop();
}
