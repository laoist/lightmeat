#include "run.h"

#include <cstring>

#include "saved.h"

namespace {
const uint32_t kSettleMs = 2000;    // how long a control stuck at waking is waited for
const uint32_t kNoSensorMs = 1500;  // how long "no sensor" shows
const uint32_t kStoreMs = 3000;     // how long the meter is left alone before it is stored
const uint32_t kLookAgainSeconds = 10;  // when every control is stuck closed as it sleeps

bool everyControlClosed(const ControlStates& now) {
  return now.readingButton && now.knobPush && now.knobA && now.knobB;
}
}  // namespace

// Times are subtracted, never compared, so the millisecond count wrapping round
// to zero after 49 days does no harm.

void Run::start(Woke woke, uint32_t nowMs) {
  // Whatever was stored is checked by restoreMeter; nothing stored gives a new meter.
  Saved stored;
  meter_ = restoreMeter(&stored, parts_.load(&stored, sizeof stored));
  readingButton_ = knobPush_ = Switch();
  // Whatever press or turn woke it must do nothing more, so the controls start
  // out settling.
  settling_ = true;
  wokeMs_ = lastTouchedMs_ = nowMs;
  reading_ = unstored_ = pushSpent_ = false;

  // A timed wake that finds every control still closed sleeps again at once,
  // without lighting the screen.
  ControlStates now = parts_.controls();
  if (woke == Woke::Timer && everyControlClosed(now)) return sleep(now);

  // The reading button wakes the meter and takes a reading in the same press.
  if (woke == Woke::ReadingButton) return beginReading(nowMs);
  parts_.show(screenText(meter_));
}

void Run::step(uint32_t nowMs) {
  // Looked at even when they are to be ignored, so that turns made meanwhile
  // are dropped and not kept for later.
  ControlStates now = parts_.controls();
  if (reading_) {
    // With no sensor the reading fails: it ends by the clock, with no result.
    float lux;
    if (hasSensor_) {
      if (!parts_.readingReady(lux)) return;
      takeReading(meter_, lux);
    } else if (nowMs - readingBeganMs_ < kNoSensorMs) {
      return;
    }
    reading_ = false;
    // A push of the knob that began before now does nothing more. Its click or
    // hold, arriving late, would move the knob off the set value again.
    knobPush_ = Switch();
    pushSpent_ = now.knobPush;
    lastTouchedMs_ = nowMs;  // the time it took does not count towards sleeping
    unstored_ = true;
    parts_.show(screenText(meter_));
    return;
  }
  if (settling_) {
    // A control stuck closed (a button pressed in a bag, a knob left between
    // clicks) is waited for only so long, or the meter would never sleep again.
    bool inUse = now.readingButton || now.knobPush || now.knobA || now.knobB;
    lastTouchedMs_ = nowMs;
    if (!inUse || nowMs - wokeMs_ >= kSettleMs) settling_ = false;
    return;
  }

  Press push = Press::None;
  if (pushSpent_) {
    pushSpent_ = now.knobPush;  // until it is let go
  } else {
    push = knobPush_.update(now.knobPush, nowMs);
  }
  Press button = readingButton_.update(now.readingButton, nowMs);
  if (now.knobClicks != 0) turn(meter_, now.knobClicks);
  if (push == Press::Click) click(meter_);
  if (push == Press::Hold) hold(meter_);

  if (now.knobClicks != 0 || push != Press::None) {
    lastTouchedMs_ = nowMs;
    unstored_ = true;
    parts_.show(screenText(meter_));
  }
  // Letting go of the reading button is not a touch: the press already was.
  if (button == Press::Down) return beginReading(nowMs);

  if (unstored_ && nowMs - lastTouchedMs_ >= kStoreMs) store();
  bool calibrating =
      meter_.inSettings && meter_.settingOpen && meter_.setting == Setting::Calibration;
  uint32_t sleepSeconds = calibrating ? kCalibrationSleepSeconds : kSleepSeconds;
  if (meter_.sleeps && nowMs - lastTouchedMs_ >= sleepSeconds * 1000u) sleep(now);
}

void Run::beginReading(uint32_t nowMs) {
  reading_ = true;
  hasSensor_ = parts_.hasSensor();
  readingBeganMs_ = nowMs;
  restKnob(meter_);  // at the press, so a reading that fails does it too
  parts_.show(waitingText(meter_, hasSensor_));  // first: the board's sensor may not answer for seconds
  if (hasSensor_) parts_.beginReading();
}

// The board's memory wears a little with each write, so write only what has changed.
void Run::store() {
  unstored_ = false;
  Saved saved = saveMeter(meter_);
  Saved stored;
  if (parts_.load(&stored, sizeof stored) != sizeof stored ||
      std::memcmp(&saved, &stored, sizeof saved) != 0) {
    parts_.store(&saved, sizeof saved);
  }
}

void Run::sleep(const ControlStates& now) {
  store();
  // A control that is closed already (a button pressed in a bag) would wake the
  // meter at once, so it is left out. With all of them closed, look again later.
  SleepOrder order = {!now.readingButton, !now.knobPush, !now.knobA, !now.knobB, 0};
  if (everyControlClosed(now)) order.wakeAfterSeconds = kLookAgainSeconds;
  parts_.sleep(order);
}
