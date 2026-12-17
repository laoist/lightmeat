// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstdint>
#include <optional>

// The battery, as far as the meter knows it: its voltage, from what its pin
// reads, and whether it is low. The meter says that it is low and never a
// level. A lithium cell's voltage barely moves through the middle of its
// discharge and falls steeply only near the end, and the pin the voltage is
// read on is good to about a tenth of a volt, so "low" can be told and a
// percentage cannot (docs/spec-v1.md, "Power and memory").
//
// The run (lib/meter/run) asks the parts what the pin reads and tells it
// here. No pin and no screen in here: millivolts in, "low" out. It is afresh
// at each waking, and nothing of it is stored.
//
// None of the figures here has been tried on a board: each is from a maker's
// document, and is to be replaced by a measurement
// (docs/spec-v1.md, "Known risks").

// How many samples of the pin make one voltage, taken one straight after
// another. Their mean is what counts: Espressif says of the chip's converter
// that "you can sample multiple times and apply a filter, or calculate the
// average value" (ESP32-S3 data sheet v2.2, Table 5-5), and Seeed's own
// account of reading a battery this way on its sister board takes the mean of
// 16 (https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/, "Check the
// battery voltage").
const int kBatterySamples = 16;

// The battery's voltage, in millivolts, from that many samples of its pin, in
// millivolts each: twice their mean. The pin sits at half the battery's
// voltage, behind two equal resistors (docs/spec-v1.md, "Wiring").
//
// A sample of 0 is one the board could not take: its way of reading the pin
// answers 0 for that, and has no other way to say so (src/main.cpp). With one
// among them there is no voltage: counted in, it would pull the mean down,
// and make a battery that is not low into one that is. A pin that truly sits
// at 0 V, as one joined to GND does, gives no voltage either, and nothing is
// lost by that: it is no battery's.
std::optional<uint16_t> batteryFromPin(const uint16_t samples[kBatterySamples]);

// Under this the battery is low. On the one maker's discharge curve found for
// a cell of this kind and size, at a fifth of its capacity an hour, a cell at
// 3.50 V has about a quarter of its capacity left, at 3.40 V a tenth, and
// under 3.3 V next to none (Zoncell LP602530T, "Typical 0.2C / 0.5C / 1C
// Discharging Curve for Single Cell"). The pin can read a tenth of a volt
// either way, so the line is where a meter that reads that much high still
// warns with a tenth left.
const uint16_t kBatteryLowMillivolts = 3500;
// A battery that is low stays low until it reads this much, a tenth of a volt
// higher. A cell at the line would otherwise come and go: its voltage moves by
// a few millivolts with what the screen is lighting, and from one time it is
// read to the next. No cell climbs a tenth of a volt while it is being used:
// on that curve 3.60 V is half its capacity. So while the meter is awake,
// what ends "low" is the battery being charged.
const uint16_t kBatteryNotLowMillivolts = 3600;
// Under this there is no battery on the pin: the three parts that bring it
// there are not fitted, or a joint is open. No cell that is running the board
// reads so little: the chip restarts itself at about 2.44 V (Espressif's
// CONFIG_ESP_BROWNOUT_DET_LVL_SEL_7, which the Arduino core is built with),
// and the cell's own protection cuts it off at 2.5 V, give or take a tenth
// (PKCell LP801735, section 13). Such a voltage says nothing of a battery, so
// it is never low.
const uint16_t kNoBatteryMillivolts = 2000;

class Battery {
 public:
  // Its voltage has been read, in millivolts at the battery, or could not be,
  // which says nothing new: it is low still if it was.
  void see(std::optional<uint16_t> millivolts);

  // Whether it is low: the one thing the meter says of its battery.
  bool low() const { return low_; }

  // For the diagnostics screen, which shows the figure.
  //
  // The voltage as last read. There is none before the first time, and none
  // when the last could not be read.
  std::optional<uint16_t> millivolts() const { return millivolts_; }
  // It has not been read yet: the first time is a second after waking.
  bool awaited() const { return awaited_; }
  // What was last read was no battery at all (kNoBatteryMillivolts).
  bool missing() const { return millivolts_ && *millivolts_ < kNoBatteryMillivolts; }

 private:
  std::optional<uint16_t> millivolts_;
  bool awaited_ = true;
  bool low_ = false;
};
