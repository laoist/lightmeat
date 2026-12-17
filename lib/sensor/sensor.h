// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <array>
#include <cstdint>
#include <optional>

// How the meter takes the light from its sensor, a Vishay VEML7700: the
// maker's own rule for choosing a gain and an integration time, and its sums
// from counts to lux. No hardware in here: the meter sets the sensor and takes
// its counts through Parts (lib/meter/run.h), so this is tested on a computer.
//
// Every figure is Vishay's, from one of these two, and says which and where:
//
//   [DS] VEML7700 data sheet, document 84286, rev. 1.8, 28-Nov-2024
//   [AN] application note "Designing the VEML7700 Into an Application",
//        document 84323, revision 06-Mar-2025

// How much the sensor amplifies what it collects. In the order of the flow
// chart's G = 1 to 4, least first ([AN] page 20).
enum class Gain { Eighth, Quarter, One, Two };

// How long the sensor collects light for its counts. In the order of the flow
// chart's IT = -2 to 3, shortest first ([AN] page 20).
enum class IntegrationTime { Ms25, Ms50, Ms100, Ms200, Ms400, Ms800 };

// The sensor's sensitivity: its gain and its integration time together.
struct Sensitivity {
  Gain gain;
  IntegrationTime time;
};
bool operator==(Sensitivity one, Sensitivity other);

// An integration time in milliseconds.
int milliseconds(IntegrationTime time);

// What one count is worth in lux at a sensitivity: Vishay's "resolution".
float luxACount(Sensitivity sensitivity);

// The light for the sensor's counts at a sensitivity, in lux: the counts by
// Vishay's table, with its correction for bright light at the two gains it is
// for.
float luxFor(uint16_t counts, Sensitivity sensitivity);

// Whether the light on the sensor is too little to read reliably.
bool tooDark(float lux);

// How long the sensor is rested after its sensitivity is set, before its
// counts are those of the new sensitivity.
uint32_t restMs(IntegrationTime time);

// The sensor on the board's I2C pins: where it answers, and the command code
// its counts are read from, as a 16-bit word with the low byte first.
const uint8_t kSensorAddress = 0x10;        // [DS] page 6
const uint8_t kSensorCountsCommand = 0x04;  // [DS] page 8, table 5
// The counts of the sensor's second channel, the white channel, "which offers
// a much higher responsivity for a much wider wavelength spectrum" ([AN] page
// 12): read the same way, from a command code of its own. No reading uses
// them. The diagnostics screen shows them, for checking a built meter.
const uint8_t kSensorWhiteCountsCommand = 0x05;  // [DS] page 7, the command codes, and page 8, table 6

// One thing sent to the sensor: a command code, and a 16-bit word for it, low
// byte first.
struct SensorWrite {
  uint8_t command;
  uint16_t word;
};

// What is sent to set the sensor's sensitivity, in order: power saving off,
// the sensor shut down with the new sensitivity, and the sensor switched on.
// Switching it on starts its counting afresh.
std::array<SensorWrite, 3> writesToSet(Sensitivity sensitivity);

// What is sent to shut the sensor down, for the meter's sleep.
constexpr SensorWrite kSensorShutDown = {0x00, 0x0001};  // [DS] page 7, table 1: ALS_SD

// One reading of the light, by Vishay's flow chart ([AN] page 21, Fig. 23, and
// its words on page 9). It starts at the least gain, so that no light is too
// much for it, and goes to a more sensitive setting while the counts are too
// few to trust, or to a shorter time while they are too many.
//
// Two things here are not in the chart, which is drawn for a steady light.
// Counts at gain 1 or 2 that come to more than the 100 lx Vishay keeps those
// gains to start the reading again, and a light that never steadies ends the
// reading at its fourteenth counts.
//
// It is worked from outside, since it has no sensor and no clock of its own:
// the sensor is set to sensitivity() and rested for restMs of its time, its
// counts are handed to take, and that is done again until take answers that
// the reading is over.
class SensorReading {
 public:
  // A reading by the rule, which is every reading the meter gives a result
  // from. Handed a sensitivity, the sensor is held at it instead, and the
  // first counts are the reading whatever they are: that is for the
  // diagnostics screen alone, where a built meter's counts are checked.
  explicit SensorReading(std::optional<Sensitivity> heldAt = std::nullopt)
      : heldAt_(heldAt), sensitivity_(heldAt.value_or(kStart)) {}
  // The sensitivity it is held at, or none for a reading by the rule.
  std::optional<Sensitivity> heldAt() const { return heldAt_; }

  // What the sensor is to be set to now.
  Sensitivity sensitivity() const { return sensitivity_; }
  // The sensor's counts at that sensitivity, after its rest. Answers whether
  // the reading is over. If it is not, sensitivity() has changed.
  bool take(uint16_t counts);
  // Once the reading is over: the light on the sensor, and the counts it
  // ended on, which were taken at sensitivity().
  float lux() const { return lux_; }
  uint16_t counts() const { return counts_; }

 private:
  // Where every reading starts: "for unknown brightness conditions, the
  // application should always start with the lowest gain" ([AN] page 9), and
  // "the integration time starts with 100 ms" ([AN] page 20).
  static constexpr Sensitivity kStart = {Gain::Eighth, IntegrationTime::Ms100};

  std::optional<Sensitivity> heldAt_;
  Sensitivity sensitivity_;
  int taken_ = 0;  // how many counts it has been handed
  uint16_t counts_ = 0;
  float lux_ = 0.0f;
};

// The sensitivities a reading ends at in a steady light, least sensitive
// first: the rule's own steps (docs/spec-v1.md, "The light from the sensor",
// has the light each is for). The diagnostics screen can hold the sensor at
// each.
inline constexpr Sensitivity kReadingSensitivities[] = {
    {Gain::Eighth,  IntegrationTime::Ms25 },
    {Gain::Eighth,  IntegrationTime::Ms50 },
    {Gain::Eighth,  IntegrationTime::Ms100},
    {Gain::Quarter, IntegrationTime::Ms100},
    {Gain::One,     IntegrationTime::Ms100},
    {Gain::Two,     IntegrationTime::Ms100},
    {Gain::Two,     IntegrationTime::Ms200},
    {Gain::Two,     IntegrationTime::Ms400},
    {Gain::Two,     IntegrationTime::Ms800},
};

// A stand-in for the sensor, where there is none: the simulator's page and
// the tests' fake parts. What an ideal sensor counts for a light at a
// sensitivity, which is luxFor run backwards, and never more than its 16 bits
// hold. The board has the real sensor, and does not use this.
uint16_t countsFor(float lux, Sensitivity sensitivity);
// And what it counts on its white channel: twice that, as Vishay's chart has
// a real sensor do under a white LED ([AN] page 14, Fig. 16), and never more
// than its 16 bits hold. Vishay gives no sum for the channel, so this is a
// stand-in for something to show and no more.
uint16_t whiteCountsFor(float lux, Sensitivity sensitivity);
