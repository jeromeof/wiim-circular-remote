// Turns raw button samples and knob steps into gestures. No Arduino code, so it can be tested on a computer.
#pragma once
#include <stdint.h>

enum Gesture { G_NONE, G_PRESS, G_DOUBLE, G_HOLD, G_HOLD_TURN, G_HOLD_END, G_TURN };

struct ButtonLogic {
  static const uint32_t DEBOUNCE = 30, DOUBLE_WINDOW = 300, HOLD = 600;
  bool raw = false, down = false, held = false, turnedWhileDown = false;
  uint32_t rawSince = 0, downAt = 0, releaseAt = 0;
  int pending = 0;

  // Call often. pressed: the button's current level.
  Gesture sample(bool pressed, uint32_t now) {
    if (pressed != raw) { raw = pressed; rawSince = now; }
    if (raw != down && now - rawSince >= DEBOUNCE) {
      down = raw;
      if (down) { downAt = now; held = false; turnedWhileDown = false; }
      else {
        if (held) { held = false; pending = 0; return G_HOLD_END; }
        if (!turnedWhileDown) {
          releaseAt = now;
          if (++pending >= 2) { pending = 0; return G_DOUBLE; }
        }
      }
    }
    if (down && !held && now - downAt >= HOLD) { held = true; pending = 0; return G_HOLD; }
    if (pending == 1 && !down && now - releaseAt >= DOUBLE_WINDOW) { pending = 0; return G_PRESS; }
    return G_NONE;
  }

  // The knob moved. Returns what that means given the button.
  Gesture turn(uint32_t now) {
    pending = 0;
    if (down) {
      turnedWhileDown = true;
      held = true;
      return G_HOLD_TURN;
    }
    return G_TURN;
  }
};
