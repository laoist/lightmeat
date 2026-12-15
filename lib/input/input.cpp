#include "input.h"

namespace {
const uint32_t kBounceMs = 20;  // a switch must stay put this long before its new state counts
const uint32_t kHoldMs = 600;   // a press this long is a hold
}  // namespace

// Times are subtracted, never compared, so the millisecond count wrapping round
// to zero after 49 days does no harm.
Press Switch::update(bool pressed, uint32_t nowMs) {
  if (pressed != raw_) {
    raw_ = pressed;
    changedMs_ = nowMs;
  }
  if (raw_ != down_ && nowMs - changedMs_ >= kBounceMs) {
    down_ = raw_;
    if (down_) {
      downMs_ = nowMs;
      held_ = false;
      return Press::Down;
    }
    return held_ ? Press::None : Press::Click;
  }
  // Only while it is still pressed: a release that has just been noticed, late,
  // was a click however long ago the press began.
  if (down_ && raw_ && !held_ && nowMs - downMs_ >= kHoldMs) {
    held_ = true;
    return Press::Hold;
  }
  return Press::None;
}

int Knob::update(bool a, bool b) {
  // The contacts close and open one after the other, never both at once, so
  // each change of state is a quarter-click one way or the other. Indexed by
  // the state before and the state now; anything else (no change, or a state
  // skipped) counts for nothing.
  static const int8_t kQuarter[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  int now = (a ? 2 : 0) | (b ? 1 : 0);
  quarters_ += kQuarter[last_ * 4 + now];
  last_ = now;
  if (now != 0) return 0;

  // Back at rest. Three quarters is enough, in case one change was missed.
  int clicks = quarters_ >= 3 ? 1 : quarters_ <= -3 ? -1 : 0;
  quarters_ = 0;
  return clicks;
}

bool dueToSleep(uint32_t nowMs, uint32_t lastTouchedMs, bool sleeps) {
  return sleeps && nowMs - lastTouchedMs >= kSleepSeconds * 1000u;
}
