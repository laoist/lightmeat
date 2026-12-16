#include "run.h"

#include <cstring>

#include "saved.h"

namespace {
const uint32_t kSettleMs = 2000;    // how long a control stuck at waking is waited for
const uint32_t kPictureMs = 1000;   // how long the switch-on picture shows
const uint32_t kNoSensorMs = 1500;  // how long "no sensor" shows
const uint32_t kStoreMs = 3000;     // how long the meter is left alone before it is stored
// When every control that can wake the meter is stuck closed as it sleeps.
const uint32_t kLookAgainSeconds = 10;

// The settings button cannot wake the meter, so it does not count.
bool everyWakingControlClosed(const ControlStates& now) {
  return now.readingButton && now.knobPush && now.knobA && now.knobB;
}
}  // namespace

// Times are subtracted, never compared, so the millisecond count wrapping round
// to zero after 49 days does no harm.

void Run::start(Woke woke, uint32_t nowMs) {
  // Whatever was stored is checked by restoreMeter; nothing stored gives a new meter.
  Saved stored;
  meter_ = restoreMeter(&stored, parts_.load(&stored, sizeof stored));
  // Whatever press or turn woke it must do nothing more, so the controls start
  // out settling.
  settling_ = true;
  wokeMs_ = lastTouchedMs_ = nowMs;
  reading_ = unstored_ = picture_ = false;

  ControlStates now = parts_.controls();
  // A meter that starts switched off is off at once, without lighting the
  // screen, whatever started it: the battery being joined, or the switch being
  // turned off as it slept.
  if (now.switchedOff) return switchOff();

  // A timed wake that finds every control still closed sleeps again at once,
  // without lighting the screen.
  if (woke == Woke::Timer && everyWakingControlClosed(now)) return sleep(now);

  // The reading button wakes the meter and takes a reading in the same press.
  if (woke == Woke::ReadingButton) return beginReading(nowMs);
  // Switched on, it shows the switch-on picture first. Joining the battery
  // with the switch at on is switching on too. Waking never shows it: a woken
  // meter shows its screen at once.
  picture_ = woke == Woke::PowerSwitch || woke == Woke::PowerUp;
  parts_.show(picture_ ? switchOnText() : screenText(meter_));
}

void Run::step(uint32_t nowMs) {
  // Looked at even when they are to be ignored, so that turns made meanwhile
  // are dropped and not kept for later.
  ControlStates now = parts_.controls();
  // Switched off, it is off at once, wherever it is.
  if (now.switchedOff) return switchOff();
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
    // A press that began before now does nothing more: a click of the knob
    // would move it off the set value again.
    spendPresses(now);
    lastTouchedMs_ = nowMs;  // the time it took does not count towards sleeping
    unstored_ = true;
    parts_.show(screenText(meter_));
    return;
  }
  // The switch-on picture gives way to the main screen by the clock, whether
  // or not the controls have settled: a button stuck closed does not keep it up.
  if (picture_ && nowMs - wokeMs_ >= kPictureMs) {
    picture_ = false;
    lastTouchedMs_ = nowMs;  // the time it showed for does not count towards sleeping
    parts_.show(screenText(meter_));
  }
  if (settling_) {
    // A control stuck closed (a button pressed in a bag, a knob left between
    // clicks) is waited for only so long, or the meter would never sleep again.
    bool inUse = now.readingButton || now.knobPush || now.knobA || now.knobB ||
                 now.settingsButton;
    lastTouchedMs_ = nowMs;
    if (!inUse || nowMs - wokeMs_ >= kSettleMs) {
      settling_ = false;
      // A control still pressed is stuck, or is the press that woke the meter.
      // Either way that press does nothing more, however long it lasts.
      spendPresses(now);
    }
    return;
  }

  // Each press counts as it begins, and is a touch then. How long it lasts,
  // and letting go, count for nothing.
  bool clicked = knobPush_.update(now.knobPush, nowMs);
  bool readingPressed = readingButton_.update(now.readingButton, nowMs);
  bool settingsPressed = settingsButton_.update(now.settingsButton, nowMs);
  if (now.knobClicks != 0) turn(meter_, now.knobClicks);
  if (clicked) click(meter_);
  if (settingsPressed) pressSettingsButton(meter_);

  if (now.knobClicks != 0 || clicked || settingsPressed) {
    lastTouchedMs_ = nowMs;
    unstored_ = true;
    picture_ = false;  // a control that is used ends the switch-on picture, and acts
    parts_.show(screenText(meter_));
  }
  if (readingPressed) return beginReading(nowMs);

  if (unstored_ && nowMs - lastTouchedMs_ >= kStoreMs) store();
  bool calibrating =
      meter_.inSettings && meter_.settingOpen && meter_.setting == Setting::Calibration;
  uint32_t sleepSeconds = calibrating ? kCalibrationSleepSeconds : kSleepSeconds;
  if (meter_.sleeps && nowMs - lastTouchedMs_ >= sleepSeconds * 1000u) sleep(now);
}

// Each switch starts again from the state it is in, and one that is pressed
// starts out spent.
void Run::spendPresses(const ControlStates& now) {
  readingButton_ = Switch(now.readingButton);
  knobPush_ = Switch(now.knobPush);
  settingsButton_ = Switch(now.settingsButton);
}

void Run::beginReading(uint32_t nowMs) {
  reading_ = true;
  picture_ = false;  // a reading ends the switch-on picture too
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

// Off is a sleep that only the power switch ends: no control is named, and no
// time (docs/adr/0006).
void Run::switchOff() {
  store();
  SleepOrder order = {};
  order.switchedOff = true;
  parts_.sleep(order);
}

void Run::sleep(const ControlStates& now) {
  store();
  // A control that is closed already (a button pressed in a bag) would wake the
  // meter at once, so it is left out. With all of them closed, look again later.
  SleepOrder order = {!now.readingButton, !now.knobPush, !now.knobA, !now.knobB, 0, false};
  if (everyWakingControlClosed(now)) order.wakeAfterSeconds = kLookAgainSeconds;
  parts_.sleep(order);
}
