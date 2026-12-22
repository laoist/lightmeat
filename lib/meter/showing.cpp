// SPDX-License-Identifier: GPL-3.0-or-later

#include "showing.h"

#include "run.h"

namespace {
const uint32_t kPictureMs = 1000;  // how long the switch-on picture shows
// While the battery is low the battery mark takes turns with the rated ISO at
// the right of the main screen's top line (lib/meter/screen): of every round
// of this long the ISO has the place first, and the battery mark for the last
// of it. The ISO is one of the things the result is worked out from, so it has
// most of the round, and a round is short enough that the battery mark is seen
// in a look of a few seconds (docs/spec-v1.md, "Screen and controls").
const uint32_t kBatteryRoundMs = 4000;
const uint32_t kBatteryMarkMs = 1000;
}  // namespace

void Showing::switchOnPicture(uint32_t nowMs) { put(switchOnText(), nowMs); }

void Showing::show(const Meter& meter, uint32_t nowMs) { put(screenText(meter), nowMs); }

void Showing::showWaiting(const Meter& meter, bool sensorFound, uint32_t nowMs) {
  put(waitingText(meter, sensorFound), nowMs);
}

// Times are subtracted, never compared, so the millisecond count wrapping round
// to zero after 49 days does no harm.
void Showing::look(const Meter& meter, uint32_t nowMs) {
  uint32_t shownForMs = nowMs - shownMs_;
  if (pictureShows()) {
    if (shownForMs >= kPictureMs) show(meter, nowMs);
    return;
  }
  // A change comes before a turn: it starts a round, so it shows with the ISO.
  bool marksTurn = shown_.batteryMark;
  if (!(screenText(meter, marksTurn) == shown_)) return show(meter, nowMs);
  // Only a low battery has turns.
  if (!shown_.batteryLow) return;
  if (shownForMs < (marksTurn ? kBatteryMarkMs : kBatteryRoundMs - kBatteryMarkMs)) return;
  ScreenText next = screenText(meter, !marksTurn);
  // With the knob on the rated ISO the mark is given no turn.
  if (!(next == shown_)) put(next, nowMs);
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
