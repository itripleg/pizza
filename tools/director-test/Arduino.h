// host stand-in for Arduino.h, just enough for PizzaDirector.cpp
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef uint8_t byte;
typedef bool boolean;
#define HIGH 1
#define LOW 0
#define PROGMEM

unsigned long millis();
unsigned long micros();
int digitalRead(int pin);
