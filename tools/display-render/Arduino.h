// host stand-in for Arduino.h, just enough for PizzaDebugDisplay.cpp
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

static inline char *host_itoa(int v, char *buf, int base)
{
    (void)base;
    sprintf(buf, "%d", v);
    return buf;
}
static inline char *host_utoa(unsigned int v, char *buf, int base)
{
    (void)base;
    sprintf(buf, "%u", v);
    return buf;
}
#define itoa host_itoa
#define utoa host_utoa
