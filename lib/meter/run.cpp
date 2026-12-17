// SPDX-License-Identifier: GPL-3.0-or-later

#include "run.h"

#include <cstring>

#include "saved.h"

namespace {
const uint32_t kSettleMs = 2000;    // how long a control stuck at waking is waited for
const uint32_t kPictureMs = 1000;   // how long the switch-on picture shows
const uint32_t kNoSensorMs = 1500;  // how long "no sensor" shows
const uint32_t kStoreMs = 3000;     // how long the meter is left alone before it is stored
// How long after one of the diagnostics screen's readings comes in the next begins.
const uint32_t kDiagnosticsReadingMs = 1000;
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
  meter_.woke = woke;  // which its diagnostics screen says
  // Whatever press or turn woke it must do nothing more, so the controls start
  // out settling.
  settling_ = true;
  wokeMs_ = lastTouchedMs_ = nowMs;
  reading_ = unstored_ = picture_ = lightBegun_ = false;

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
      Taking taking = takeFromSensor(nowMs, lux);
      if (taking == Taking::UnderWay) return;
      if (taking == Taking::NoAnswer) {
        // A sensor that stops answering part way fails the reading as a
        // missing one does, and says so for as long, from here.
        hasSensor_ = false;
        readingBeganMs_ = nowMs;
        parts_.show(waitingText(meter_, false));
        return;
      }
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
  bool wasDiagnosing = meter_.settings.where() == Where::Diagnostics;
  if (now.knobClicks != 0) turn(meter_, now.knobClicks);
  if (clicked) click(meter_);
  if (settingsPressed) pressSettingsButton(meter_);

  // On the diagnostics screen the controls are shown as this look found them,
  // closed or open, whatever their presses did or did not do. The reading
  // button is only shown there: its press is a touch, as any press is, and
  // takes no reading. That holds for a press seen in the same look as the one
  // that leaves the screen, or opens it: two controls pressed together can be
  // first seen together.
  bool diagnosing = meter_.settings.where() == Where::Diagnostics;
  bool readingOnlyShown = readingPressed && (wasDiagnosing || diagnosing);
  bool touched = now.knobClicks != 0 || clicked || settingsPressed || readingOnlyShown;
  bool changed = diagnosing && seeControls(meter_, now);
  if (touched) {
    lastTouchedMs_ = nowMs;
    unstored_ = true;
    picture_ = false;  // a control that is used ends the switch-on picture, and acts
  }
  if (touched || changed) parts_.show(screenText(meter_));
  if (diagnosing) {
    readForDiagnostics(nowMs);
  } else {
    lightBegun_ = false;  // a reading being taken for that screen is given up when it is left
    if (readingPressed && !readingOnlyShown) return beginReading(nowMs);
  }

  if (unstored_ && nowMs - lastTouchedMs_ >= kStoreMs) store();
  if (meter_.sleeps && nowMs - lastTouchedMs_ >= secondsBeforeSleep(meter_) * 1000u) sleep(now);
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
  parts_.show(waitingText(meter_, hasSensor_));
  if (hasSensor_) beginSensorReading();
}

// Taking the light from the sensor, by its maker's rule (lib/sensor): the
// sensor is set to a sensitivity, rested, and its counts taken, and so on
// until the rule has the light. beginSensorReading starts it, and
// takeFromSensor is asked at every look until it is over, when it gives the
// light, or the sensor does not answer. Nothing waits: a look that finds the
// sensor still resting is over at once.
void Run::beginSensorReading() {
  sensorReading_ = SensorReading();
  setSensor();
}

// Sets the sensor to what the rule now asks for. Its rest is counted from the
// look after this one, which is the first time known to be after the sensor
// was set: setting it takes the board a moment, and so does drawing a screen
// in the same look.
void Run::setSensor() {
  sensorSet_ = parts_.setSensor(sensorReading_.sensitivity());
  resting_ = false;
}

Run::Taking Run::takeFromSensor(uint32_t nowMs, float& lux) {
  // A sensor that did not take its sensitivity is still counting at another,
  // or not at all, so its counts would mean nothing.
  if (!sensorSet_) return Taking::NoAnswer;
  if (!resting_) {
    resting_ = true;
    restBeganMs_ = nowMs;
    return Taking::UnderWay;
  }
  if (nowMs - restBeganMs_ < restMs(sensorReading_.sensitivity().time)) return Taking::UnderWay;
  uint16_t counts;
  if (!parts_.sensorCounts(counts)) return Taking::NoAnswer;
  if (sensorReading_.take(counts)) {
    lux = sensorReading_.lux();
    return Taking::Over;
  }
  setSensor();
  return Taking::UnderWay;
}

// The diagnostics screen's own readings of the light, one after another for as
// long as it shows: the first as it opens, and each one after a second after
// the one before came in. They are told to the meter for that screen alone, so
// the held reading stays as it was, and the controls go on being looked at
// and shown while one is taken. The time is counted from a reading coming in,
// and not from its beginning, so that there is a second between one reading
// and the next however long each takes. A sensor that stops answering while
// it is read is said to be missing, and is looked for again a second later.
void Run::readForDiagnostics(uint32_t nowMs) {
  if (lightBegun_) {
    float lux;
    Taking taking = takeFromSensor(nowMs, lux);
    if (taking == Taking::UnderWay) return;
    lightBegun_ = false;
    lightMs_ = nowMs;
    if (taking == Taking::Over) {
      seeLight(meter_, lux);
    } else {
      seeNoSensor(meter_);
    }
    parts_.show(screenText(meter_));
    return;
  }
  bool first = meter_.diagnostics.light == Light::Awaited;
  if (!first && nowMs - lightMs_ < kDiagnosticsReadingMs) return;
  lightMs_ = nowMs;  // with no sensor, when it was last looked for
  if (parts_.hasSensor()) {
    beginSensorReading();
    lightBegun_ = true;
  } else if (seeNoSensor(meter_)) {
    parts_.show(screenText(meter_));
  }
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
