// SPDX-License-Identifier: GPL-3.0-or-later

#include "input.h"

namespace {
const uint32_t kBounceMs = 20;  // a switch must stay put this long before its new state counts
}  // namespace

// Times are subtracted, never compared, so the millisecond count wrapping round
// to zero after 49 days does no harm.
bool Switch::update(bool pressed, uint32_t nowMs) {
  if (pressed != raw_) {
    raw_ = pressed;
    changedMs_ = nowMs;
    settled_ = false;
  }
  if (!settled_ && nowMs - changedMs_ < kBounceMs) return false;
  settled_ = true;
  if (raw_ == down_) return false;
  down_ = raw_;
  return down_;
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
