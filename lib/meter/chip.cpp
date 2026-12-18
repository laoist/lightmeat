// SPDX-License-Identifier: GPL-3.0-or-later

#include "chip.h"

void Chip::powerUp(uint32_t nowMs) {
  nowMs_ = nowMs;
  restarting_ = false;
  causes_ = {};
  run_.start(causes_, nowMs);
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
  // The timer wakes it only if the order named a time, as each control does
  // only if the order named it, whatever the parts answered for it. The times
  // are subtracted, never compared, so the millisecond count wrapping round
  // to zero after 49 days does no harm.
  bool timer = armed_.timer && order_.wakeAfterSeconds != 0 &&
               nowMs - sleptMs_ >= order_.wakeAfterSeconds * 1000u;
  if (!switched && !timer && !button && !other) return;

  // Each is named as it was found, as the board names what its chip reports
  // (src/main.cpp). Which of them the meter goes by is the run's to say.
  asleep_ = false;
  causes_ = {};
  causes_.powerSwitch = switched;
  causes_.timer = timer;
  causes_.readingButton = button;
  causes_.otherControl = other;
  run_.start(causes_, nowMs);
}

Armed Chip::arm(const SleepOrder& order) {
  order_ = order;
  return armed_ = parts_.arm(order);
}

void Chip::sleep() {
  asleep_ = true;
  sleptMs_ = nowMs_;
}
