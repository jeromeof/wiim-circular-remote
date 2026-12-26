#pragma once
#include <Arduino.h>
#include <Arduino_GFX_Library.h>

extern Arduino_RGB_Display *gfx;
extern volatile int32_t knobSteps;  // positive = clockwise

void hwBegin();
bool buttonPressed();
bool touchRead(int &x, int &y);
void backlight(uint8_t level);
