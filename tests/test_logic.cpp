#include <assert.h>
#include <stdio.h>
#include "../knob/gesture.h"
#include "../knob/wiimlogic.h"

// Hold the button level for ms, collecting the gestures.
static std::vector<Gesture> run(ButtonLogic &b, bool level, uint32_t &t, uint32_t ms) {
  std::vector<Gesture> out;
  for (uint32_t end = t + ms; t < end; t += 2) {
    Gesture g = b.sample(level, t);
    if (g != G_NONE) out.push_back(g);
  }
  return out;
}
using V = std::vector<Gesture>;

int main() {
  uint32_t t = 0;
  { ButtonLogic b;  // single press is reported after the double-press window
    assert(run(b, true, t, 100) == V{}); assert(run(b, false, t, 500) == V{G_PRESS}); }
  { ButtonLogic b;
    run(b, true, t, 100); run(b, false, t, 100); run(b, true, t, 100);
    assert(run(b, false, t, 500) == V{G_DOUBLE}); }
  { ButtonLogic b;
    assert(run(b, true, t, 900) == V{G_HOLD}); assert(run(b, false, t, 500) == V{G_HOLD_END}); }
  { ButtonLogic b;  // hold and turn is never also a press
    run(b, true, t, 100); assert(b.turn(t) == G_HOLD_TURN);
    assert(run(b, false, t, 500) == V{G_HOLD_END}); }
  { ButtonLogic b;
    assert(b.turn(t) == G_TURN); }
  { ButtonLogic b;  // contact bounce shorter than the debounce time is ignored
    run(b, true, t, 10); assert(run(b, false, t, 500) == V{}); }

  assert(cleanField(" unknow ") == "" && cleanField("Abba") == "Abba");
  assert(unhexField("416262612048697473") == "Abba Hits");
  assert(unhexField("Not hex") == "Not hex");
  assert(unhexField("756E6B6E6F77") == "");
  assert(inputsFor("Muzo Light").size() == 2);
  assert(inputsFor("WiiM_Ultra").size() == 7);
  assert(inputsFor("WiiM Amp Ultra").size() == 6);
  puts("all logic tests passed");
}
