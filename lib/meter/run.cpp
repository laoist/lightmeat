// SPDX-License-Identifier: GPL-3.0-or-later

#include "run.h"

namespace {
const uint32_t kSettleMs = 2000;    // how long a control stuck at waking is waited for
const uint32_t kNoSensorMs = 1500;  // how long a reading that fails takes, saying "no sensor"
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

// The settings button cannot wake the meter, so it does not count.
bool everyWakingControlClosed(const ControlStates& now) {
  return now.readingButton && now.knobPush && now.knobA && now.knobB;
}
bool noWakingControlClosed(const ControlStates& now) {
  return !(now.readingButton || now.knobPush || now.knobA || now.knobB);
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
  meter_ = saved_.wake();
  meter_.diagnostics.wokenBy(woke);
  // Whatever press or turn woke it must do nothing more, so the controls start
  // out settling.
  settling_ = true;
  wokeMs_ = lastTouchedMs_ = settingsLeftMs_ = batteryReadMs_ = nowMs;
  reading_ = lightBegun_ = false;

  ControlStates now = parts_.controls();
  readingButton_ = Switch(now.readingButton);
  knobPush_ = Switch(now.knobPush);
  settingsButton_ = Switch(now.settingsButton);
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
  if (woke == Woke::PowerSwitch || woke == Woke::PowerUp) return showing_.switchOnPicture(nowMs);
  showing_.show(meter_, nowMs);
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
    followPresses(now, nowMs);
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
        parts_.shutSensorDown();  // it may be there still, and counting
        showing_.showWaiting(meter_, false, nowMs);
        return;
      }
      // Whatever became of it is the meter's to keep and the screen's to say.
      takeReading(meter_, *reading);
      parts_.shutSensorDown();
    } else if (nowMs - readingBeganMs_ < kNoSensorMs) {
      return;
    } else {
      takeReading(meter_, Reading::noAnswer());
    }
    reading_ = false;
    // After the reading that woke the meter there is nothing left to settle:
    // what is still pressed is spent here, and the next turn or press is new.
    settling_ = false;
    // A press that began before now does nothing more: a click of the knob
    // would move it off the set value again.
    spendPresses();
    lastTouchedMs_ = nowMs;  // the time it took does not count towards sleeping
    // The meter is as stored still: a reading is not stored.
    showing_.show(meter_, nowMs);
    return;
  }
  // The time the switch-on picture shows for does not count towards sleeping.
  if (showing_.pictureShows()) lastTouchedMs_ = settingsLeftMs_ = nowMs;
  if (settling_) {
    followPresses(now, nowMs);
    // A control stuck closed (a button pressed in a bag, a knob left between
    // clicks) is waited for only so long, or the meter would never sleep again.
    bool inUse = now.readingButton || now.knobPush || now.knobA || now.knobB ||
                 now.settingsButton;
    lastTouchedMs_ = settingsLeftMs_ = nowMs;
    if (!inUse || nowMs - wokeMs_ >= kSettleMs) {
      settling_ = false;
      // A control still pressed is stuck, or is the press that woke the meter.
      // Either way that press does nothing more, however long it lasts.
      spendPresses();
    }
    // The switch-on picture gives way to the main screen by the clock, whether
    // or not the controls have settled: a button stuck closed does not keep it up.
    // Nothing else changes until they have.
    return showing_.look(meter_, false, nowMs);
  }

  // Each press counts as it begins, and is a touch then. How long it lasts,
  // and letting go, count for nothing.
  bool clicked = knobPush_.update(now.knobPush, nowMs);
  bool readingPressed = readingButton_.update(now.readingButton, nowMs);
  bool settingsPressed = settingsButton_.update(now.settingsButton, nowMs);
  bool wasDiagnosing = meter_.settings.where() == Where::Diagnostics;
  // A push of the knob is of what the screen showed as it began, so what the
  // knob turned from there until the push counts is dropped. If it was bounce
  // and no push, those turns are made after all.
  int clicks = turnedAsPushed_ + now.knobClicks;
  turnedAsPushed_ = knobPush_.mayBePress() ? clicks : 0;
  if (clicked || knobPush_.mayBePress()) clicks = 0;
  if (clicks != 0) turn(meter_, clicks);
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
  bool touched = clicks != 0 || clicked || settingsPressed || readingOnlyShown;
  bool controlsChanged = diagnosing && meter_.diagnostics.seeControls(now);
  if (touched) {
    lastTouchedMs_ = settingsLeftMs_ = nowMs;
    saved_.touched();
    showing_.show(meter_, nowMs);  // in place of the switch-on picture too
  }
  bool lightSeen = false;
  if (diagnosing) {
    lightSeen = readForDiagnostics(nowMs);
  } else {
    // A reading being taken for that screen is given up when it is left.
    if (lightBegun_) parts_.shutSensorDown();
    lightBegun_ = false;
    if (readingPressed && !readingOnlyShown) return beginReading(nowMs);
  }
  // The battery is read here, and never while the light is being read, so
  // that nothing comes between the sensor's rest and its counts. For as long
  // as a reading of the meter's own is being taken, step is over before this.
  // One of the diagnostics screen's is waited out: at the look it comes in
  // at, its counts have been taken, and the battery is read then if it is due.
  bool batteryDue = !lightBegun_ && nowMs - batteryReadMs_ >= kBatteryEveryMs;
  if (batteryDue) readBattery(nowMs);

  // A meter cannot wait on a memory that does not store: one that never slept
  // would flatten its battery. It is stored as it sleeps, whatever wait a
  // failed store was in, and sleeps whether or not that worked. It then wakes
  // as it was last stored.
  //
  // A press that has begun and has yet to count is waited for. Slept on, it
  // would be lost, and its button left out of what can wake the meter.
  bool pressBeginning =
      readingButton_.mayBePress() || knobPush_.mayBePress() || settingsButton_.mayBePress();
  if (meter_.sleeps && !pressBeginning &&
      nowMs - lastTouchedMs_ >= secondsBeforeSleep(meter_) * 1000u) {
    store(nowMs);
    return sleep(now);
  }
  bool storeDue = saved_.due(settingsLeftMs_, nowMs);
  if (storeDue) meter_.diagnostics.seeStore(saved_.storeDue(meter_, nowMs));
  // Whatever this look changed is on the screen by its end. A control that was
  // used has shown the meter already. That leaves the battery, a store, and what
  // the diagnostics screen is told: the controls and the light. Anything new
  // that changes the meter by itself is to be named here.
  showing_.look(meter_, controlsChanged || lightSeen || batteryDue || storeDue, nowMs);
}

// The battery's pin is sampled, one sample straight after another, and the
// meter told the voltage they make, or that they make none. How many samples,
// what voltage they make and what the meter makes of that are the battery's
// to say (lib/meter/battery).
void Run::readBattery(uint32_t nowMs) {
  batteryReadMs_ = nowMs;
  uint16_t samples[kBatterySamples];
  for (uint16_t& sample : samples) sample = parts_.batteryPinMillivolts();
  meter_.battery.see(batteryFromPin(samples));
}

// While the controls do nothing the switches are followed all the same, so
// that a contact that opens for a moment is known from a button let go.
void Run::followPresses(const ControlStates& now, uint32_t nowMs) {
  readingButton_.update(now.readingButton, nowMs);
  knobPush_.update(now.knobPush, nowMs);
  settingsButton_.update(now.settingsButton, nowMs);
}

void Run::spendPresses() {
  readingButton_.spend();
  knobPush_.spend();
  settingsButton_.spend();
  turnedAsPushed_ = 0;
}

void Run::beginReading(uint32_t nowMs) {
  reading_ = true;
  hasSensor_ = parts_.hasSensor();
  readingBeganMs_ = nowMs;
  restKnob(meter_);  // at the press, so a reading that fails does it too
  showing_.showWaiting(meter_, hasSensor_, nowMs);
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
// Answers whether that screen was told of a light, or of no sensor.
bool Run::readForDiagnostics(uint32_t nowMs) {
  Diagnostics& diagnostics = meter_.diagnostics;
  // The knob has chosen another way to read the sensor since this one began:
  // it is given up, and one is begun as chosen in this same look.
  if (lightBegun_ && !(sensorReading_.heldAt() == diagnostics.heldAt())) lightBegun_ = false;
  if (lightBegun_) {
    std::optional<Reading> reading = takeFromSensor(nowMs);
    if (!reading) return false;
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
    parts_.shutSensorDown();
    return true;
  }
  if (!diagnostics.readingDue(nowMs)) return false;
  if (parts_.hasSensor()) {
    beginSensorReading(SensorReading(diagnostics.heldAt()));
    lightBegun_ = true;
    return false;
  }
  diagnostics.seeNoSensor(nowMs);
  return true;
}

// Stores the meter, and keeps how it went, for the screen to say. What is
// written, and when a store that failed is tried again, are lib/meter/saved's
// to say.
void Run::store(uint32_t nowMs) {
  meter_.diagnostics.seeStore(saved_.store(meter_, nowMs));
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
  showing_.goDark(order.switchedOff);
  // The sensor is shut down, so that it draws nothing through the sleep. It is
  // after each reading too, so this is for one that missed that.
  // Whether it took that is not looked at: there is nothing left to do about
  // it. The meter sleeps either way, and a sensor that did not answer is
  // found missing at the next reading.
  parts_.shutSensorDown();
  parts_.sleep();
}
