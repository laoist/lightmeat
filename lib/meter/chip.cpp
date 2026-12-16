#include "chip.h"

void Chip::switchOn(uint32_t nowMs) {
  nowMs_ = nowMs;
  run_.start(Woke::PowerUp, nowMs);
}

void Chip::step(uint32_t nowMs) {
  nowMs_ = nowMs;
  if (!asleep_) return run_.step(nowMs);

  ControlStates now = parts_.controls();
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
  if (!timer && !button && !other) return;

  // The causes are told apart as the board tells them (whatWoke in
  // src/main.cpp): the timer first, then the reading button.
  asleep_ = false;
  run_.start(timer ? Woke::Timer : button ? Woke::ReadingButton : Woke::OtherControl, nowMs);
}

void Chip::sleep(const SleepOrder& order) {
  asleep_ = true;
  order_ = order;
  sleptMs_ = nowMs_;
}
