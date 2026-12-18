// SPDX-License-Identifier: GPL-3.0-or-later

#include "run.h"

#include <algorithm>
#include <cstring>
#include <string>

#include "saved.h"

static_assert(std::char_traits<char>::length(kSettingsName) <= kBlockNameLength &&
                  std::char_traits<char>::length(kCalibrationName) <= kBlockNameLength,
              "the board's memory refuses a longer name");

namespace {
const uint32_t kSettleMs = 2000;    // how long a control stuck at waking is waited for
const uint32_t kPictureMs = 1000;   // how long the switch-on picture shows
const uint32_t kNoSensorMs = 1500;  // how long a reading that fails takes, saying "no sensor"
const uint32_t kStoreMs = 3000;     // how long the meter is left alone before it is stored
// A store that fails is tried again, and how soon is set by what a try may
// cost. The board's memory is a log in flash, five pages of 126 entries, and a
// page is erased when the log has filled it; a store of the settings adds 9
// entries, so a page is erased once in about fourteen stores, and flash is
// commonly good for 100,000 erases of a page (docs/adr/0009, which has these
// from Espressif's account of the memory and from the core's table of
// partitions). Espressif does not say what a store that fails leaves behind,
// so each is counted here as the most it could cost, an erase of a page.
// Tried again at every look, a hundred times a second, a memory that had
// stopped storing would then be through a page's 100,000 in 17 minutes.
//
// So the first try after a failure waits 10 seconds, and each failure after
// it doubles the wait: 10, 20, 40 seconds and on. A fault that passes is
// caught soon: Espressif names a weak battery as one, whose erases "may
// occasionally fail to complete" (the same account, "Unstable Power
// Conditions"). A memory that never stores again is tried less and less:
// three times in the minute a meter is awake, 3, 13 and 33 seconds after the
// last touch, with one more as it sleeps; five times and one more in the five
// minutes it stays awake where it is being checked; and about thirty times
// in a year for a meter that is never let sleep. At four tries a waking, a
// meter woken a hundred times a day takes 250 days to make the 100,000 tries
// that, at the worst, one page is good for.
const uint32_t kStoreAgainMs = 10000;
// The wait is doubled this many times at most, which is 30 days: twice that
// would not fit in the millisecond count.
const int kMostDoublings = 18;
// How long a meter sleeps before it wakes by itself to look again: when every
// control that can wake it is stuck closed as it sleeps, and when a way of
// waking it could not be armed (sleepBy).
const uint32_t kLookAgainSeconds = 10;
// How often the battery's voltage is read while the meter is awake, and how
// long after it starts the first reading is.
//
// The pin sits behind two 1 MΩ resistors and a 100 nF capacitor, which is
// what the chip's converter is read through: Espressif's figures for it are
// "taken with an external 100 nF capacitor connected to the ADC" (ESP32-S3
// data sheet v2.2, section 5.5). Each sample of the pin is taken from the
// capacitor, which fills again through the resistors with a time constant of
// 500 kΩ x 100 nF = 50 ms, so it is back within 1 % in a quarter of a second.
// A second is four times that. The first waits as long because the chip
// holds the pin low for 60 µs as it powers up (the same data sheet, Table
// 2-2), which empties the capacitor, and a half-filled one would be taken
// for a low battery that is not.
//
// A battery's voltage moves over minutes, so nothing is gained by reading
// more often, and nothing is saved by reading less: the board is awake and
// running its loop whether it reads or not.
const uint32_t kBatteryEveryMs = 1000;
// While the battery is low the battery mark takes turns with the rated ISO at
// the right of the main screen's top line (lib/meter/screen): of every round
// of this long the ISO has the place first, and the battery mark for the last
// of it. The ISO is one of the things the result is worked out from, so it has
// most of the round, and a round is short enough that the battery mark is seen
// in a look of a few seconds (docs/spec-v1.md, "Screen and controls").
const uint32_t kBatteryRoundMs = 4000;
const uint32_t kBatteryMarkMs = 1000;

// The settings button cannot wake the meter, so it does not count.
bool everyWakingControlClosed(const ControlStates& now) {
  return now.readingButton && now.knobPush && now.knobA && now.knobB;
}
bool noWakingControlClosed(const ControlStates& now) {
  return !(now.readingButton || now.knobPush || now.knobA || now.knobB);
}

// The board's memory wears a little with each write, so a block is written
// only if it is not what the memory holds under that name already. Answers
// whether the memory now holds it: it did already, or the store worked.
template <class Block>
bool storeIfChanged(Parts& parts, const char* name, const Block& block) {
  Block stored;
  return (parts.load(name, &stored, sizeof stored) == sizeof stored &&
          std::memcmp(&block, &stored, sizeof block) == 0) ||
         parts.store(name, &block, sizeof block);
}

// Arms an order, and answers which of its ways of waking were armed. What
// the parts answer for a way the order did not name is not looked at: it is
// not armed, whatever they say of it, so it is neither a refusal nor
// something to sleep on.
Armed armOrder(Parts& parts, const SleepOrder& order) {
  Armed asked = everyWayOf(order);
  Armed armed = parts.arm(order);
  return {asked.controls && armed.controls, asked.timer && armed.timer,
          asked.powerSwitch && armed.powerSwitch};
}
}  // namespace

// Times are subtracted, never compared, so the millisecond count wrapping round
// to zero after 49 days does no harm.

void Run::start(const WakeCauses& causes, uint32_t nowMs) {
  Woke woke = whatWoke(causes);
  // Whatever was stored is checked by restoreMeter; nothing stored gives a new meter.
  Saved stored;
  meter_ = restoreMeter(&stored, parts_.load(kSettingsName, &stored, sizeof stored));
  // The calibration is in a block of its own, read whatever became of the
  // settings, and checked by restoreCalibration; nothing stored gives none.
  SavedCalibration calibration;
  meter_.calibrationStops = restoreCalibration(
      &calibration, parts_.load(kCalibrationName, &calibration, sizeof calibration));
  meter_.diagnostics.wokenBy(woke);
  // Whatever press or turn woke it must do nothing more, so the controls start
  // out settling.
  settling_ = true;
  wokeMs_ = lastTouchedMs_ = batteryReadMs_ = placeTakenMs_ = nowMs;
  reading_ = unstored_ = picture_ = lightBegun_ = batteryMarkShown_ = false;
  storesFailed_ = 0;

  ControlStates now = parts_.controls();
  // A meter that starts switched off is off at once, without lighting the
  // screen, whatever started it: the battery being joined, or the switch being
  // turned off as it slept.
  //
  // Neither this nor the timed wake below stores anything: nothing has
  // changed since the meter was last stored. Both can come round every 10
  // seconds for as long as a meter lies in a bag, and a memory that had
  // stopped storing would be tried each time.
  if (now.switchedOff) return switchOff();

  // A timed wake is the meter looking again by itself, and lights the screen
  // only for someone using it. With every control still closed it sleeps
  // again at once, to look again. With none closed it sleeps again at once
  // too, on its controls: they have been let go, or could not be armed before
  // and are tried again (sleepBy). With some closed and some not it wakes,
  // as a control would have woken it.
  if (woke == Woke::Timer && (everyWakingControlClosed(now) || noWakingControlClosed(now))) {
    return sleep(now);
  }

  // The reading button wakes the meter and takes a reading in the same press.
  if (woke == Woke::ReadingButton) return beginReading(nowMs);
  // Switched on, it shows the switch-on picture first. Joining the battery
  // with the switch at on is switching on too. Waking never shows it: a woken
  // meter shows its screen at once.
  picture_ = woke == Woke::PowerSwitch || woke == Woke::PowerUp;
  show(picture_ ? switchOnText() : screenText(meter_), nowMs);
}

void Run::step(uint32_t nowMs) {
  // Looked at even when they are to be ignored, so that turns made meanwhile
  // are dropped and not kept for later.
  ControlStates now = parts_.controls();
  // Switched off, it is off at once, wherever it is. What has changed is
  // stored first, with one try: a store that fails does not hold it up.
  if (now.switchedOff) {
    store(nowMs);
    return switchOff();
  }
  if (reading_) {
    // With no sensor the reading fails: it ends by the clock, as no answer,
    // which takes the reading before with it as any other does.
    if (hasSensor_) {
      std::optional<Reading> reading = takeFromSensor(nowMs);
      if (!reading) return;
      if (reading->kind() == Reading::Kind::NoAnswer) {
        // A sensor that stops answering part way fails the reading as a
        // missing one does, and says so for as long, from here.
        hasSensor_ = false;
        readingBeganMs_ = nowMs;
        show(waitingText(meter_, false), nowMs);
        return;
      }
      // Whatever became of it is the meter's to keep and the screen's to say.
      takeReading(meter_, *reading);
    } else if (nowMs - readingBeganMs_ < kNoSensorMs) {
      return;
    } else {
      takeReading(meter_, Reading::noAnswer());
    }
    reading_ = false;
    // A press that began before now does nothing more: a click of the knob
    // would move it off the set value again.
    spendPresses(now);
    lastTouchedMs_ = nowMs;  // the time it took does not count towards sleeping
    // The meter is as stored still: a reading is not stored.
    show(screenText(meter_), nowMs);
    return;
  }
  // The switch-on picture gives way to the main screen by the clock, whether
  // or not the controls have settled: a button stuck closed does not keep it up.
  if (picture_ && nowMs - wokeMs_ >= kPictureMs) {
    picture_ = false;
    lastTouchedMs_ = nowMs;  // the time it showed for does not count towards sleeping
    show(screenText(meter_), nowMs);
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
  bool changed = diagnosing && meter_.diagnostics.seeControls(now);
  if (touched) {
    lastTouchedMs_ = nowMs;
    unstored_ = true;
    picture_ = false;  // a control that is used ends the switch-on picture, and acts
  }
  if (touched || changed) show(screenText(meter_), nowMs);
  if (diagnosing) {
    readForDiagnostics(nowMs);
  } else {
    lightBegun_ = false;  // a reading being taken for that screen is given up when it is left
    if (readingPressed && !readingOnlyShown) return beginReading(nowMs);
  }
  // The battery is read here, and never while the light is being read, so
  // that nothing comes between the sensor's rest and its counts. For as long
  // as a reading of the meter's own is being taken, step is over before this.
  // One of the diagnostics screen's is waited out: at the look it comes in
  // at, its counts have been taken, and the battery is read then if it is due.
  if (!lightBegun_ && nowMs - batteryReadMs_ >= kBatteryEveryMs) readBattery(nowMs);

  // A meter cannot wait on a memory that does not store: one that never slept
  // would flatten its battery. It is stored as it sleeps, whatever wait a
  // failed store was in, and sleeps whether or not that worked. It then wakes
  // as it was last stored.
  if (meter_.sleeps && nowMs - lastTouchedMs_ >= secondsBeforeSleep(meter_) * 1000u) {
    store(nowMs);
    return sleep(now);
  }
  // After a store that failed, the next waits its turn as well (kStoreAgainMs).
  bool storeDue = storesFailed_ == 0 ||
                  nowMs - storeTriedMs_ >=
                      kStoreAgainMs << std::min(storesFailed_ - 1, kMostDoublings);
  if (unstored_ && nowMs - lastTouchedMs_ >= kStoreMs && storeDue) store(nowMs);
  changePlaces(nowMs);
}

// Every screen the meter shows while it is awake goes through here, which
// keeps when it was shown: a low battery's round is counted from then, so the
// rated ISO is what shows first after a reading, a turn or anything else that
// shows a screen. The dark screen before a sleep does not go through here,
// since nothing is counted from it (sleepBy).
void Run::show(const ScreenText& text, uint32_t nowMs) {
  placeTakenMs_ = nowMs;
  batteryMarkShown_ = text.batteryMark;
  parts_.show(text);
}

// The rated ISO and the battery mark take turns by the clock. When whichever
// has the place has had its time, the screen is asked for again with the turn
// passed on, and shown if that changes it. Whether it does is the screen's to
// say (lib/meter/screen): it does only on the main screen, with the battery
// low and the knob off the ISO. A turn that changes nothing shows nothing,
// and is counted afresh, so that the screen is asked once a turn and not at
// every look.
//
// Showing the screen for this is no touch: it moves neither the time the
// meter sleeps by nor the time it is stored by, and leaves the meter as
// stored as it was. A meter with a low battery would otherwise never sleep.
void Run::changePlaces(uint32_t nowMs) {
  if (picture_) return;  // the switch-on picture gives way to nothing but the main screen
  uint32_t staysMs = batteryMarkShown_ ? kBatteryMarkMs : kBatteryRoundMs - kBatteryMarkMs;
  if (nowMs - placeTakenMs_ < staysMs) return;
  ScreenText next = screenText(meter_, !batteryMarkShown_);
  if (next.batteryMark != batteryMarkShown_) return show(next, nowMs);
  placeTakenMs_ = nowMs;
}

// The battery's pin is sampled, one sample straight after another, and the
// meter told the voltage they make, or that they make none. How many samples,
// what voltage they make and what the meter makes of that are the battery's
// to say (lib/meter/battery). The screen is shown again if it changes what
// the screen says, whichever screen it is: this does not know which of them
// say anything of the battery.
//
// The switch-on picture is not a screen of the meter's state, and nothing
// here may take its place: while it shows, the meter is told and nothing is
// shown. The main screen that follows it says what the battery is. Today the
// battery is first read at the look that ends the picture, since both wait a
// second; this holds whichever of the two times is changed.
void Run::readBattery(uint32_t nowMs) {
  batteryReadMs_ = nowMs;
  uint16_t samples[kBatterySamples];
  for (uint16_t& sample : samples) sample = parts_.batteryPinMillivolts();
  ScreenText before = screenText(meter_);
  meter_.battery.see(batteryFromPin(samples));
  ScreenText after = screenText(meter_);
  if (!picture_ && !(after == before)) show(after, nowMs);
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
  show(waitingText(meter_, hasSensor_), nowMs);
  // By the meter's own rule, always: a sensitivity the diagnostics screen
  // holds the sensor at is for that screen's readings and never for this one.
  if (hasSensor_) beginSensorReading(SensorReading());
}

// Taking the light from the sensor, by its maker's rule (lib/sensor): the
// sensor is set to a sensitivity, rested, and its counts taken, and so on
// until the reading is over. beginSensorReading starts it, and
// takeFromSensor is asked at every look: it gives nothing while the reading
// is under way, and then what became of it, which the rule says, or that the
// sensor did not answer, which only this can know. Nothing waits: a look that
// finds the sensor still resting is over at once. The reading handed over is
// a new one: by the rule, or for the diagnostics screen one held at a
// sensitivity.
void Run::beginSensorReading(const SensorReading& reading) {
  sensorReading_ = reading;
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

std::optional<Reading> Run::takeFromSensor(uint32_t nowMs) {
  // A sensor that did not take its sensitivity is still counting at another,
  // or not at all, so its counts would mean nothing.
  if (!sensorSet_) return Reading::noAnswer();
  if (!resting_) {
    resting_ = true;
    restBeganMs_ = nowMs;
    return std::nullopt;
  }
  if (nowMs - restBeganMs_ < restMs(sensorReading_.sensitivity().time)) return std::nullopt;
  uint16_t counts;
  if (!parts_.sensorCounts(counts)) return Reading::noAnswer();
  if (sensorReading_.take(counts)) return sensorReading_.reading();
  setSensor();
  return std::nullopt;
}

// The diagnostics screen's own readings of the light, one after another for as
// long as it shows. When each is due, and how the sensor is read for it, by
// the rule or held at one sensitivity, are that screen's to say
// (lib/meter/diagnostics). Each is told to it alone, so the held reading
// stays as it was, and the controls go on being looked at and shown while one
// is taken. A sensor that stops answering while it is read is said to be
// missing, and is looked for again when the next reading is due.
//
// The white channel's counts are read only when that screen wants them, and
// only once the reading is over: straight after the counts it ended on, with
// nothing sent to the sensor between, so they are of the same sensitivity,
// and the reading is over before they are asked for.
void Run::readForDiagnostics(uint32_t nowMs) {
  Diagnostics& diagnostics = meter_.diagnostics;
  // The knob has chosen another way to read the sensor since this one began:
  // it is given up, and one is begun as chosen in this same look.
  if (lightBegun_ && !(sensorReading_.heldAt() == diagnostics.heldAt())) lightBegun_ = false;
  if (lightBegun_) {
    std::optional<Reading> reading = takeFromSensor(nowMs);
    if (!reading) return;
    lightBegun_ = false;
    uint16_t white = 0;
    bool answered = reading->kind() != Reading::Kind::NoAnswer &&
                    (!diagnostics.wantsWhiteCounts() || parts_.sensorWhiteCounts(white));
    if (answered) {
      diagnostics.seeLight({*reading, sensorReading_.counts(), sensorReading_.sensitivity(), white},
                           nowMs);
    } else {
      diagnostics.seeNoSensor(nowMs);
    }
    show(screenText(meter_), nowMs);
    return;
  }
  if (!diagnostics.readingDue(nowMs)) return;
  if (parts_.hasSensor()) {
    beginSensorReading(SensorReading(diagnostics.heldAt()));
    lightBegun_ = true;
  } else if (diagnostics.seeNoSensor(nowMs)) {
    show(screenText(meter_), nowMs);
  }
}

// The settings and the calibration are two blocks, each under its own name.
// A meter with no calibration has no block of one to store, and one that is
// there is the figure that was last set, so its block is written only when
// the calibration is set to another figure: storing a camera's settings,
// sleeping and switching off never write it.
//
// The memory says whether it stored each, and the meter is as stored only
// when it holds both. Until then it is tried again, when step says. The
// diagnostics screen is told how it went, and is shown again if it is
// showing and that changes what it says.
void Run::store(uint32_t nowMs) {
  bool stored = storeIfChanged(parts_, kSettingsName, saveMeter(meter_));
  if (meter_.calibrationStops) {
    // Tried whatever became of the settings: each block is stored by itself.
    stored = storeIfChanged(parts_, kCalibrationName, saveCalibration(*meter_.calibrationStops)) &&
             stored;
  }
  unstored_ = !stored;
  storesFailed_ = stored ? 0 : storesFailed_ + 1;
  storeTriedMs_ = nowMs;
  if (meter_.diagnostics.seeStore(stored) && meter_.settings.where() == Where::Diagnostics) {
    show(screenText(meter_), nowMs);
  }
}

// Off is a sleep that only the power switch ends: no control is named, and no
// time (docs/adr/0006).
void Run::switchOff() {
  SleepOrder order = {};
  order.switchedOff = true;
  sleepBy(order);
}

void Run::sleep(const ControlStates& now) {
  // A control that is closed already (a button pressed in a bag) would wake the
  // meter at once, so it is left out. With all of them closed, look again later.
  SleepOrder order = {!now.readingButton, !now.knobPush, !now.knobA, !now.knobB, 0, false};
  if (everyWakingControlClosed(now)) order.wakeAfterSeconds = kLookAgainSeconds;
  sleepBy(order);
}

// The meter never sleeps with nothing to wake it: only the Reset button,
// inside the case, would bring it back. The chip can refuse each way of
// waking, so it is asked which of the order's it armed.
//
// The timer stands in for whatever was refused, at the time the meter looks
// again after. In place of the controls, a meter that is asleep then wakes by
// itself, finds whether one is held, and if none is tries them again (start).
// In place of the power switch it finds for itself which way the switch is.
// An order that named the timer already has nothing to put in its place.
//
// The meter then sleeps if anything at all is armed, since something can
// wake it. With nothing armed it restarts instead, which sets the chip's
// pins and its ways of waking up afresh. A meter that restarts is awake, and
// one that did so every time it would have slept is no worse off than one
// set never to sleep: it shows the switch-on picture at each, which says so.
// Switched off it has nowhere to wait, and restarts over and over with its
// screen dark until it is switched on: that flattens the battery, where a
// sleep nothing can end would keep the battery and lose the meter.
void Run::sleepBy(SleepOrder order) {
  Armed asked = everyWayOf(order);
  Armed armed = armOrder(parts_, order);
  bool everyWay = armed.controls == asked.controls && armed.timer == asked.timer &&
                  armed.powerSwitch == asked.powerSwitch;
  if (!everyWay && order.wakeAfterSeconds == 0) {
    if (!armed.controls) order.readingButton = order.knobPush = order.knobA = order.knobB = false;
    order.wakeAfterSeconds = kLookAgainSeconds;
    armed = armOrder(parts_, order);
  }
  if (!(armed.controls || armed.timer || armed.powerSwitch)) return parts_.restart();
  // A sleeping meter's screen is dark, and so is one that is switched off: it
  // is put out at every sleep, one the screen was never lit in too, since the
  // board's screen starts again with the board at each waking.
  parts_.show(order.switchedOff ? offText() : asleepText());
  // The sensor is shut down, so that it draws nothing through the sleep.
  // Whether it took that is not looked at: there is nothing left to do about
  // it. The meter sleeps either way, and a sensor that did not answer is
  // found missing at the next reading.
  parts_.shutSensorDown();
  parts_.sleep();
}
