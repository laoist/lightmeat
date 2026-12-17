// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstddef>
#include <cstdint>

#include "controls.h"
#include "input.h"
#include "meter.h"
#include "screen.h"
#include "sensor.h"

// Runs the meter: the order of waking, taking a reading, storing and sleeping,
// and what each control does meanwhile. It is the one piece of lib/ that calls
// out: it drives the real parts itself, through Parts, so that the order is
// written once and tested (docs/adr/0004). The board and the simulator's page
// each supply their own Parts, and the tests and the tool that draws the
// guide's pictures share a fake (test/driver.h). The controls' states and
// what woke the meter, which cross that seam, are in lib/meter/controls.h.

// Which controls may wake the meter from this sleep. The settings button never
// does, so it is not here.
struct SleepOrder {
  bool readingButton, knobPush, knobA, knobB;
  uint32_t wakeAfterSeconds;  // wake then with nothing touched; 0: sleep until a control is used
  // The power switch always may, by being moved from where it is. True: the
  // meter is switched off, nothing above may wake it, and it wakes when it is
  // switched on. False: it is asleep, and wakes when it is switched off too,
  // to end up off (docs/adr/0006).
  bool switchedOff;
};

class Parts {
 public:
  virtual ControlStates controls() = 0;

  virtual bool hasSensor() = 0;
  // The sensor's gain and integration time are set, which starts its counting
  // afresh, and its counts are read as they then stand. What to set, how long
  // to rest the sensor before its counts are those of the new sensitivity, and
  // what light they make, are the meter's to say (lib/sensor). Each answers
  // false if the sensor did not answer, and sensorCounts then gives nothing.
  virtual bool setSensor(Sensitivity sensitivity) = 0;
  virtual bool sensorCounts(uint16_t& counts) = 0;
  // The counts of the sensor's white channel, as they stand: read as its
  // counts are, and nothing is set, so the sensor goes on counting as it was.
  // Asked only for the diagnostics screen, straight after the counts it
  // shows them beside, and no reading of the light uses them. It answers
  // false if the sensor did not answer.
  virtual bool sensorWhiteCounts(uint16_t& counts) = 0;

  virtual void show(const ScreenText& text) = 0;

  // The board's memory, which holds one block of bytes. load answers how many
  // bytes it had, which may be none.
  virtual size_t load(void* bytes, size_t length) = 0;
  virtual void store(const void* bytes, size_t length) = 0;

  // Nothing more is asked of the parts after this. Waking is a fresh start().
  virtual void sleep(const SleepOrder& order) = 0;

 protected:
  ~Parts() = default;
};

class Run {
 public:
  explicit Run(Parts& parts) : parts_(parts) {}

  // The meter has just woken, been switched on or been powered up. Switched on
  // or powered up, it shows the switch-on picture for its first second, or
  // until a control is used.
  void start(Woke woke, uint32_t nowMs);
  // One look at the controls. The board's loop does this many times a second.
  // While the diagnostics screen shows, that screen is told how the controls
  // are at each look and the light is read again and again for it.
  void step(uint32_t nowMs);

 private:
  void beginReading(uint32_t nowMs);
  void readForDiagnostics(uint32_t nowMs);
  // What a look finds of the light being taken from the sensor.
  enum class Taking {
    UnderWay,  // the sensor is resting, or has been set to another sensitivity
    Over,      // the meter has the light
    NoAnswer,  // the sensor did not answer
  };
  void beginSensorReading(const SensorReading& reading);
  void setSensor();
  Taking takeFromSensor(uint32_t nowMs, float& lux);
  void spendPresses(const ControlStates& now);
  void store();
  void sleep(const ControlStates& now);
  void switchOff();

  Parts& parts_;
  Meter meter_;
  Switch readingButton_, knobPush_, settingsButton_;
  bool settling_;  // just woken: nothing counts until every control is let go
  bool picture_;   // the switch-on picture is showing
  uint32_t wokeMs_;
  uint32_t lastTouchedMs_;
  bool unstored_;  // the meter has changed since it was last stored
  bool reading_;    // a reading is in progress
  bool hasSensor_;  // and there is a sensor taking it
  uint32_t readingBeganMs_;
  bool lightBegun_;  // a reading for the diagnostics screen is in progress
  // The light being taken from the sensor: for a reading, or for the
  // diagnostics screen. Only one is ever under way.
  SensorReading sensorReading_;
  bool sensorSet_;  // the sensor took the sensitivity it was last set to
  bool resting_;    // and its rest there has begun
  uint32_t restBeganMs_;
};
