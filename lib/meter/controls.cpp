#include "controls.h"

namespace {
const uint32_t kSettleMs = 2000;  // how long a control stuck at waking is waited for
const uint32_t kStoreMs = 3000;   // how long the meter is left alone before it is stored
}  // namespace

Controls wakeControls(uint32_t nowMs) {
  Controls controls{};
  controls.settling = true;
  controls.wokeMs = nowMs;
  controls.lastTouchedMs = nowMs;
  return controls;
}

Todo useControls(Meter& meter, Controls& controls, const ControlStates& now, uint32_t nowMs) {
  Todo todo{};
  if (controls.settling) {
    // A control stuck closed (a button pressed in a bag, a knob left between
    // clicks) is waited for only so long, or the meter would never sleep again.
    bool inUse = now.readingButton || now.knobPush || now.knobMoving;
    controls.lastTouchedMs = nowMs;
    if (!inUse || nowMs - controls.wokeMs >= kSettleMs) controls.settling = false;
    return todo;
  }

  Press push = controls.knobPush.update(now.knobPush, nowMs);
  Press button = controls.readingButton.update(now.readingButton, nowMs);
  if (now.knobClicks != 0) turn(meter, now.knobClicks);
  if (push == Press::Click) click(meter);
  if (push == Press::Hold) hold(meter);
  todo.takeReading = button == Press::Down;

  // Letting go of the reading button is not a touch: the press already was.
  if (now.knobClicks != 0 || push != Press::None || button == Press::Down) {
    controls.lastTouchedMs = nowMs;
    controls.unstored = true;
    todo.redraw = true;
  }
  if (controls.unstored && nowMs - controls.lastTouchedMs >= kStoreMs) {
    todo.store = true;
    controls.unstored = false;
  }
  todo.sleep = dueToSleep(nowMs, controls.lastTouchedMs, meter.sleeps);
  return todo;
}

void readingTaken(Controls& controls, uint32_t nowMs) {
  controls.lastTouchedMs = nowMs;
  controls.unstored = true;
}
