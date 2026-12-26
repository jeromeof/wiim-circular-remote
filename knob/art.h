// Album art: fetched and scaled to the full screen in its own task.
#pragma once
#include <Arduino.h>

void artBegin();
// The picture for state.artUrl, or nullptr. generation changes when it does.
const uint16_t *artPixels(uint32_t &generation);
