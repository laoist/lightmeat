// SPDX-License-Identifier: GPL-3.0-or-later

#include "chip.h"

void Chip::powerUp(uint32_t nowMs) {
  nowMs_ = nowMs;
  run_.start(Woke::PowerUp, nowMs);
}

void Chip::step(uint32_t nowMs) {
  nowMs_ = nowMs;
  if (!asleep_) return run_.step(nowMs);

  ControlStates now = parts_.controls();
  // The power switch wakes the meter by being moved from where it was when
  // the meter slept: to on from a meter switched off, and to off from one
  // that is asleep.
  bool switched = now.switchedOff != order_.switchedOff;
  // The simulator's page reports whole clicks of the knob and never its
  // turning contacts. A click closes both in turn, so it counts as both closed.
  bool turned = now.knobClicks != 0;
  // The settings button is not looked at: it cannot wake the meter.
  bool button = now.readingButton && order_.readingButton;
  bool other = (now.knobPush && order_.knobPush) || ((now.knobA || turned) && order_.knobA) ||
               ((now.knobB || turned) && order_.knobB);
  // Subtracted, never compared, so the millisecond count wrapping round to
  // zero after 49 days does no harm.
  bool timer =
      order_.wakeAfterSeconds != 0 && nowMs - sleptMs_ >= order_.wakeAfterSeconds * 1000u;
  if (!switched && !timer && !button && !other) return;

  // The causes are told apart as the board tells them (whatWoke in
  // src/main.cpp): the power switch first, then the timer, then the reading
  // button.
  asleep_ = false;
  woke_ = switched ? Woke::PowerSwitch
          : timer  ? Woke::Timer
          : button ? Woke::ReadingButton
                   : Woke::OtherControl;
  run_.start(woke_, nowMs);
}

void Chip::sleep(const SleepOrder& order) {
  asleep_ = true;
  order_ = order;
  sleptMs_ = nowMs_;
}
