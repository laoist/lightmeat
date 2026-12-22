// SPDX-License-Identifier: GPL-3.0-or-later

#include "showing.h"

#include "run.h"

namespace {
const uint32_t kPictureMs = 1000;  // how long the switch-on picture shows
// While the battery is low, or the last store failed, that takes turns with
// what is on the main screen's top line (lib/meter/screen): of every round of
// this long the rated ISO and the camera and film have their places first, and
// the warnings for the last of it. The result is worked out from what they
// stand in for, so that has most of the round, and a round is short enough
// that a warning is seen in a look of a few seconds (docs/spec-v1.md, "Screen
// and controls").
const uint32_t kRoundMs = 4000;
const uint32_t kWarningsMs = 1000;
// A warning kept off the screen for this long, by a meter in use, is given its
// turn at the next screen: two rounds.
const uint32_t kOverdueMs = 2 * kRoundMs;

bool hasWarning(const ScreenText& screen) { return screen.batteryLow || screen.storeFailed; }
}  // namespace

void Showing::switchOnPicture(uint32_t nowMs) { put(switchOnText(), nowMs); }

void Showing::show(const Meter& meter, uint32_t nowMs) {
  ScreenText screen = screenText(meter);
  bool served = overdue_ && nowMs - overdueMs_ >= kWarningsMs;
  if (!hasWarning(screen) || !hasWarning(shown_) || served) {
    warnedMs_ = nowMs;
    overdue_ = false;
  } else if (!overdue_ && nowMs - warnedMs_ >= kOverdueMs) {
    overdue_ = true;
    overdueMs_ = nowMs;
  }
  if (overdue_) {
    // With the knob on what they would stand in for they have no turn to give,
    // so none has begun, and they are as overdue at the next screen.
    ScreenText warning = screenText(meter, true);
    overdue_ = !(warning == screen);
    screen = warning;
  }
  // Drawing takes far longer than comparing: the whole screen goes over a wire.
  if (screen == shown_) {
    shownMs_ = nowMs;
    return;
  }
  put(screen, nowMs);
}

void Showing::showWaiting(const Meter& meter, bool sensorFound, uint32_t nowMs) {
  // It shows no warning, so one that is cut short here has its second again.
  overdue_ = false;
  put(waitingText(meter, sensorFound), nowMs);
}

// Times are subtracted, never compared, so the millisecond count wrapping round
// to zero after 49 days does no harm.
void Showing::look(const Meter& meter, bool mayHaveChanged, uint32_t nowMs) {
  uint32_t shownForMs = nowMs - shownMs_;
  if (pictureShows()) {
    if (shownForMs >= kPictureMs) show(meter, nowMs);
    return;
  }
  // A change comes before a turn: it starts a round, so no warning is over it.
  bool warningsTurn = shown_.batteryMark || shown_.storeFailedShows;
  if (mayHaveChanged && !(screenText(meter, warningsTurn) == shown_)) return show(meter, nowMs);
  // Only a warning has turns.
  if (!hasWarning(shown_)) return;
  if (overdue_) shownForMs = nowMs - overdueMs_;
  if (shownForMs < (warningsTurn ? kWarningsMs : kRoundMs - kWarningsMs)) return;
  ScreenText next = screenText(meter, !warningsTurn);
  // With the knob on what a warning would stand in for, it is given no turn,
  // and the round starts again, so that this is not worked out at every look.
  if (next == shown_) {
    shownMs_ = nowMs;
    return;
  }
  if (warningsTurn) {
    warnedMs_ = nowMs;
    overdue_ = false;
  }
  put(next, nowMs);
}

void Showing::goDark(bool switchedOff) {
  shown_ = switchedOff ? offText() : asleepText();
  parts_.show(shown_);
}

void Showing::put(const ScreenText& screen, uint32_t nowMs) {
  shown_ = screen;
  shownMs_ = nowMs;
  parts_.show(shown_);
}
