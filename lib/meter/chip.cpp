// SPDX-License-Identifier: GPL-3.0-or-later

#include "chip.h"

void Chip::powerUp(uint32_t nowMs) {
  nowMs_ = nowMs;
  restarting_ = false;
  woke_ = Woke::PowerUp;
  run_.start(woke_, nowMs);
}

void Chip::step(uint32_t nowMs) {
  nowMs_ = nowMs;
  // A restart is the board reset: the run starts afresh, told it was powered
  // up. It does so at the look after it asked, and not inside its own call.
  if (restarting_) return powerUp(nowMs);
  if (!asleep_) return run_.step(nowMs);

  // Only what was armed wakes it, as on the real chip: a way that could not
  // be armed is not watched, whatever the order named.
  ControlStates now = parts_.controls();
  // The power switch wakes the meter by being moved from where it was when
  // the meter slept: to on from a meter switched off, and to off from one
  // that is asleep.
  bool switched = armed_.powerSwitch && now.switchedOff != order_.switchedOff;
  // The simulator's page reports whole clicks of the knob and never its
  // turning contacts. A click closes both in turn, so it counts as both closed.
  bool turned = now.knobClicks != 0;
  // The settings button is not looked at: it cannot wake the meter.
  bool button = armed_.controls && now.readingButton && order_.readingButton;
  bool other = armed_.controls &&
               ((now.knobPush && order_.knobPush) || ((now.knobA || turned) && order_.knobA) ||
                ((now.knobB || turned) && order_.knobB));
  // Subtracted, never compared, so the millisecond count wrapping round to
  // zero after 49 days does no harm.
  bool timer = armed_.timer && nowMs - sleptMs_ >= order_.wakeAfterSeconds * 1000u;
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

Armed Chip::arm(const SleepOrder& order) {
  order_ = order;
  return armed_ = parts_.arm(order);
}

void Chip::sleep() {
  asleep_ = true;
  sleptMs_ = nowMs_;
}
