#ifndef PizzaShow_h
#define PizzaShow_h

// The join between the Bottango driver and the pizza's own logic, for when the sketch is
// playing exported animations: reads the PIR, asks PizzaDirector what to play, tells the
// driver, and tells the debug display. Does nothing under live control from the app.
namespace PizzaShow
{
    // once, before the driver starts. Does not return if the exported animations are too big
    // for the Mega to read: it blinks the built-in LED and says so over serial instead.
    void begin();

    // every loop, before the driver moves anything (from Callbacks::onEarlyLoop)
    void loop();
} // namespace PizzaShow

#endif
