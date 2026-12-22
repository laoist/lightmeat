// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>

#include "controls.h"
#include "input.h"
#include "meter.h"
#include "saved.h"
#include "screen.h"
#include "sensor.h"
#include "showing.h"

// Runs the meter: the order of waking, taking a reading, storing and sleeping,
// and what each control does meanwhile. It calls out: it drives the real parts
// itself, through Parts, so that the order is written once and tested
// (docs/adr/0004). Two parts it does not call: the board's memory, which
// lib/meter/saved does when the run tells it to, and the screen, which
// lib/meter/showing does. The board supplies its own Parts, and the tests, the
// simulator's page and the tool that draws the guide's pictures share a fake
// (lib/meter/fake_parts.h). The controls' states and what woke the meter, which
// cross that seam, are in lib/meter/controls.h.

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

// Which of an order's ways of waking the chip took. Each is a call the chip
// can refuse, and a sleep with none armed is one that only the board's Reset
// button ends, so the run is told, and decides what to do (run.cpp).
//
// The run reads an answer only for the ways its order named, so what an
// adapter answers for a way it was not asked to arm changes nothing.
struct Armed {
  bool controls;     // every control the order names
  bool timer;        // the time the order names
  bool powerSwitch;  // the power switch, to be moved from where the order says it is
};

// What is armed when every way an order names is.
inline Armed everyWayOf(const SleepOrder& order) {
  return {order.readingButton || order.knobPush || order.knobA || order.knobB,
          order.wakeAfterSeconds != 0, true};
}

// The longest name the board's memory keeps a block under: Espressif's
// storage takes a key of 15 characters and refuses a longer one.
const size_t kBlockNameLength = 15;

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
  // The sensor is shut down, so that it draws nothing while no light is being
  // read. Asked as each reading ends or is given up, and once more before each
  // sleep, and the sensor is set again before its
  // counts are next taken, which starts it. It answers false if the sensor
  // did not answer.
  virtual bool shutSensorDown() = 0;

  // What the pin the battery is read on reads now, in millivolts: one sample
  // of it. 0 is a sample that could not be taken, which is all the board's
  // way of reading the pin can say of one, and what a pin at 0 V reads too.
  // How many samples make a voltage, what the battery's voltage then is, and
  // whether it is a battery that is low, or one at all, are the meter's to
  // say (lib/meter/battery). A meter built without the parts that bring the
  // battery to the pin still answers, with whatever its pin reads. When it is
  // sampled is the meter's to say too: never before the meter has been awake
  // a second, and in bursts at least a second apart, which the pin needs
  // between them.
  virtual uint16_t batteryPinMillivolts() = 0;

  virtual void show(const ScreenText& text) = 0;

  // The board's memory, which keeps blocks of bytes, each under a name of up
  // to kBlockNameLength characters. What the names are, and what each block
  // holds, are the meter's to say (lib/meter/saved). The meter counts on two
  // things of it: a block is stored whole or not at all, so that one whose
  // write was cut short is the block that was there before, and storing one
  // leaves every other as it was (docs/adr/0009). load gives the block of
  // that name, if it is no longer than `length`, and answers how many bytes
  // it had: none for a longer one, and when there is no block of that name.
  // It answers nothing at all when the memory could not be read, so that a
  // block may be there and not have been seen. store answers whether the block
  // was stored.
  virtual std::optional<size_t> load(const char* name, void* bytes, size_t length) = 0;
  virtual bool store(const char* name, const void* bytes, size_t length) = 0;

  // Going to sleep is two calls, so that the meter never sleeps with nothing
  // to wake it. arm sets the chip to wake by the ways the order names and by
  // no other, whatever an order before it armed, and answers which of them
  // it armed: it decides nothing, and a way it answers false for is not
  // armed. The run then arms another order, or ends with one of the two
  // below. Nothing more is asked of the parts after either.
  virtual Armed arm(const SleepOrder& order) = 0;
  // Sleeps, to be woken by what was last armed. Waking is a fresh start().
  virtual void sleep() = 0;
  // Starts the board again, as its Reset button does: a fresh start(), told
  // that nothing woke it, which is being powered up. For when nothing could
  // be armed.
  virtual void restart() = 0;

 protected:
  ~Parts() = default;
};

class Run {
 public:
  explicit Run(Parts& parts) : parts_(parts), saved_(parts), showing_(parts) {}

  // The meter has just woken, been switched on or been powered up, and is
  // told everything the chip says woke it: which of them it goes by is its
  // own to say (whatWoke, in lib/meter/controls.h). Switched on or powered
  // up, it shows the switch-on picture for its first second, or until a
  // control is used.
  void start(const WakeCauses& causes, uint32_t nowMs);
  // One look at the controls. The board's loop does this many times a second.
  // While the diagnostics screen shows, that screen is told how the controls
  // are at each look and the light is read again and again for it.
  void step(uint32_t nowMs);

 private:
  void beginReading(uint32_t nowMs);
  bool readForDiagnostics(uint32_t nowMs);
  void beginSensorReading(const SensorReading& reading);
  void setSensor();
  std::optional<Reading> takeFromSensor(uint32_t nowMs);
  void followPresses(const ControlStates& now, uint32_t nowMs);
  void spendPresses();
  void readBattery(uint32_t nowMs);
  void store(uint32_t nowMs);
  void sleep(const ControlStates& now);
  void switchOff();
  void sleepBy(SleepOrder order);

  Parts& parts_;
  SavedMeter saved_;  // the meter as the board's memory holds it
  Showing showing_;   // what is on the screen
  Meter meter_;
  Switch readingButton_, knobPush_, settingsButton_;
  int turnedAsPushed_ = 0;  // clicks turned since a push of the knob began that has yet to count
  bool settling_;  // just woken: nothing counts until every control is let go
  uint32_t wokeMs_;
  uint32_t lastTouchedMs_;
  // The same, but for a reading, which changes nothing that is stored: readings
  // one after another do not put a store off.
  uint32_t settingsLeftMs_;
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
  uint32_t batteryReadMs_;  // when the battery was last read, or the meter started
};
