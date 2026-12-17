// SPDX-License-Identifier: GPL-3.0-or-later

#include "sensor.h"

#include <cmath>

namespace {
// A count at the most sensitive setting, gain 2 and 800 ms: "Digital
// resolution (LSB count)", 0.0042 lx/step ([DS] page 2, and pages 1 and 9;
// [AN] page 5, the table).
//
// Vishay's papers do not agree with each other here. The note of 2019 gave
// 0.0036, and today's still has sums left from it in its words: "for just
// 1 lx, 35 counts" at gain 2 and 100 ms (page 6), which is 0.0036 x 8, and
// "200 counts x 0.2688 ... 46 lx" (page 9), which is 53.8 by its own table and
// 46 at 0.0036. The data sheet's current revision is followed: it is the
// sensor's specification, it says 0.0042 in three places, and the note's own
// table and worked example (page 5) agree with it.
const float kLuxACountAtMostSensitive = 0.0042f;
const int kLongestMs = 800;

// Each gain, in the enum's order: how many times it is halved from 2, and its
// bits in command code 0, ALS_GAIN ([DS] page 7, table 1).
const struct {
  int halvings;
  uint16_t bits;
} kGains[] = {
    {4, 0b10},  // 1/8
    {3, 0b11},  // 1/4
    {1, 0b00},  // 1
    {0, 0b01},  // 2
};

// Each integration time, in the enum's order: its milliseconds, and its bits
// in command code 0, ALS_IT ([DS] page 7, table 1).
const struct {
  int ms;
  uint16_t bits;
} kTimes[] = {
    { 25, 0b1100},
    { 50, 0b1000},
    {100, 0b0000},
    {200, 0b0001},
    {400, 0b0010},
    {800, 0b0011},
};

const auto& of(Gain gain) { return kGains[static_cast<int>(gain)]; }
const auto& of(IntegrationTime time) { return kTimes[static_cast<int>(time)]; }

// The gain or the time that many places on from this one, in its enum's order.
template <class Enum>
Enum next(Enum from, int by) {
  return static_cast<Enum>(static_cast<int>(from) + by);
}

// Command code 0 ([DS] page 7, table 1): the gain in bits 12:11, the
// integration time in bits 9:6, and ALS_SD, which shuts the sensor down, in
// bit 0. The interrupt and its persistence, bits 1 and 5:4, stay at 0: the
// sensor's interrupt is not used.
const uint8_t kSensitivityCommand = kSensorShutDown.command;
const uint16_t kShutDown = kSensorShutDown.word;
const int kGainShift = 11;
const int kTimeShift = 6;

// Command code 3 ([DS] page 8, table 4), whose bit 0, PSM_EN, is 0 to disable
// power saving. Enabled, the sensor refreshes its counts every 600 ms or more
// ([DS] page 9), and the rest after a change would be too short.
const uint8_t kPowerSavingCommand = 0x03;
const uint16_t kPowerSavingOff = 0x0000;

// The gains the correction for bright light is for.
bool lowGain(Gain gain) { return gain == Gain::Eighth || gain == Gain::Quarter; }

// The lux for counts by Vishay's table alone, with no correction.
float luxByTable(uint16_t counts, Sensitivity sensitivity) {
  return static_cast<float>(counts) * luxACount(sensitivity);
}

// Vishay's correction for bright light, where the sensor's counts fall behind
// the light: "Lux calc." of the flow chart ([AN] page 21, Fig. 23; page 5; and
// Fig. 9 on page 10, which fits it). x is the lux by the table. The note says
// the sensor is straight to about 1000 lx and the formula takes it to about
// 100 000 (pages 8 and 10). At 100 lx it adds 1 % to the light, and less
// below.
float brightCorrected(float x) {
  return (((6.0135e-13f * x - 9.3924e-9f) * x + 8.1488e-5f) * x + 1.0023f) * x;
}

// The fewest counts the meter reads, at the most sensitive setting. The data
// sheet gives a typical dark offset of 3 counts there ([DS] page 2): counts
// that are there with no light. Of 15 counts they make the light read
// log2(15 / 12) = 0.32 stop high, within a third of a stop, and of 14,
// log2(14 / 11) = 0.35, which is not.
// shortcut: the offset is the data sheet's typical figure, not a measurement;
// measure it on the real sensor behind its tube.
const int kFewestCounts = 15;

// The flow chart's two questions ([AN] page 21, Fig. 23): "ALS <= 100 cts?",
// where the counts are too few and a more sensitive setting is tried, and
// "ALS > 10 000 cts?", where they are too many and a shorter time is.
const uint16_t kTooFewCounts = 100;
const uint16_t kTooManyCounts = 10000;

// "At lux levels above 100 lux GAIN level 1 and 2 should not be used as the
// sensor becomes non-linear" ([AN] page 5).
const float kMostLuxAtHighGain = 100.0f;

// A steady light is read in seven counts at most: the four gains, and then
// the three longer times. A light that changes once while it is read takes
// twice that at most. One that never steadies is not waited for beyond it.
const int kMostCountsTaken = 14;

// The least sensitive setting there is, where a full sensor has nowhere to
// go: "Detectable maximum illuminance", "with ALS_GAIN = x 1/8, ALS_IT =
// 25 ms" ([DS] page 2).
const Sensitivity kLeastSensitive = {Gain::Eighth, IntegrationTime::Ms25};
}  // namespace

bool operator==(Sensitivity one, Sensitivity other) {
  return one.gain == other.gain && one.time == other.time;
}

int milliseconds(IntegrationTime time) { return of(time).ms; }

// "For each shorter integration time by half, the resolution value is
// doubled. The same principle is valid for the gain." ([AN] page 5)
float luxACount(Sensitivity sensitivity) {
  int doublings = (1 << of(sensitivity.gain).halvings) * (kLongestMs / of(sensitivity.time).ms);
  return kLuxACountAtMostSensitive * static_cast<float>(doublings);
}

// At gains 1/8 and 1/4 the correction is applied: "When using GAIN level 1/4
// and 1/8 the correction formula should be used" ([AN] page 5). At gains 1 and
// 2 it is not: the formula was fitted at the two low gains (Fig. 9), and the
// high ones are kept to 100 lx and under, where the sensor is straight.
//
// The flow chart's arrows lead every reading of more than 100 counts to the
// formula, whatever its gain, while its labels on that path say gain 1/8. The
// words are followed. The two differ by under half of one percent, on
// readings of 27 lx and less.
float luxFor(uint16_t counts, Sensitivity sensitivity) {
  float lux = luxByTable(counts, sensitivity);
  return lowGain(sensitivity.gain) ? brightCorrected(lux) : lux;
}

// The limit is on the light at the sensor, so the darkest scene that is read
// follows the tube: about EV 1.3 behind the 30 degree one. It is a number of
// counts at the most sensitive setting, which is where the darkest readings
// end, and there the lux is the counts by the table.
bool tooDark(float lux) {
  return lux < static_cast<float>(kFewestCounts) * kLuxACountAtMostSensitive;
}

// Switched on, the sensor needs "a wait time of 2.5 ms before the first
// measurement" ([AN] page 3; Fig. 23). Then "the controller has to wait
// before reading out measurement results, at least for the programmed
// integration time" ([AN] page 15), for which "a tolerance of +/- 30 % can be
// assumed" ([AN] page 4): so 1.3 of them. Up to the next whole millisecond,
// and one more, since two times a millisecond apart on a clock that counts
// whole ones may be hardly apart at all.
uint32_t restMs(IntegrationTime time) { return (25 + 13 * of(time).ms + 9) / 10 + 1; }

// "Before any reconfiguration set ALS_SD to 1 = stand_by!" ([AN] page 21,
// Fig. 23): the chart sets the new gain with the sensor shut down, and then
// switches it on.
std::array<SensorWrite, 3> writesToSet(Sensitivity sensitivity) {
  uint16_t word = static_cast<uint16_t>(of(sensitivity.gain).bits << kGainShift |
                                        of(sensitivity.time).bits << kTimeShift);
  return {{{kPowerSavingCommand, kPowerSavingOff},
           {kSensitivityCommand, static_cast<uint16_t>(word | kShutDown)},
           {kSensitivityCommand, word}}};
}

// The most light a reading can be: a count short of full at the least
// sensitive setting. It is the formula's figure, far past the 100 000 lx the
// note takes the formula to ([AN] page 10), and is the top only because no
// count there is turned away but the full one.
std::optional<Reading> Reading::light(float lux) {
  // Not a number is neither, and is no light.
  if (!(lux <= luxFor(kFullCounts - 1, kLeastSensitive)) || ::tooDark(lux)) return std::nullopt;
  return Reading(Kind::Light, lux);
}

// The rule's questions, in the chart's order, and the two that are not in it.
std::optional<Sensitivity> SensorReading::goesTo(uint16_t counts) const {
  Gain gain = sensitivity_.gain;
  IntegrationTime time = sensitivity_.time;
  if (counts <= kTooFewCounts) {
    // More gain first, a step at a time to 2, and then more time, a step at a
    // time to 800 ms ([AN] page 9). There the reading ends however few they
    // are: in range from the floor up, and too dark under it.
    if (gain != Gain::Two) return Sensitivity{next(gain, 1), time};
    if (time != IntegrationTime::Ms800) return Sensitivity{gain, next(time, 1)};
    return std::nullopt;
  }
  // The chart never has gain 1 or 2 in a light this bright, since a steady
  // light gets to them only on 100 counts or fewer at gain 1/4, which is
  // 27 lx. So the light has changed since the reading began, and it begins
  // again. A full sensor at either gain is 275 lx or more, and does too.
  if (!lowGain(gain) && luxByTable(counts, sensitivity_) > kMostLuxAtHighGain) return kStart;
  // A shorter time, a step at a time to 25 ms. There the counts are in range
  // however many, short of full.
  if (counts > kTooManyCounts && time != IntegrationTime::Ms25) {
    return Sensitivity{gain, next(time, -1)};
  }
  // A full sensor is no reading while anything is less sensitive, and at
  // 25 ms that is gain 1/8. Only a light that changes has gain 1/4 there.
  if (counts == kFullCounts && !(sensitivity_ == kLeastSensitive)) return kLeastSensitive;
  return std::nullopt;
}

bool SensorReading::take(uint16_t counts) {
  taken_++;
  counts_ = counts;
  // Held, for the diagnostics screen, the rule's questions are not asked.
  if (!heldAt_) {
    if (std::optional<Sensitivity> another = goesTo(counts)) {
      // The light has not steadied, and these counts are no fair reading by
      // themselves.
      if (taken_ >= kMostCountsTaken) {
        reading_ = Reading::unsteady();
        return true;
      }
      sensitivity_ = *another;
      return false;
    }
  }
  // The two ends, and between them a light. A full sensor is here only at the
  // least sensitive setting, or held.
  float lux = luxFor(counts, sensitivity_);
  reading_ = counts == kFullCounts ? Reading::tooBright()
             : tooDark(lux)        ? Reading::tooDark()
                                   : Reading(Reading::Kind::Light, lux);
  return true;
}

uint16_t countsFor(float lux, Sensitivity sensitivity) {
  float byTable = lux;
  if (lowGain(sensitivity.gain)) {
    // The correction run backwards, by halving. It only ever adds to the
    // light, and adds more the more light there is, so the lux by the table is
    // somewhere from none to the light itself.
    float least = 0.0f, most = lux;
    for (int halving = 0; halving < 40; halving++) {
      float middle = (least + most) / 2.0f;
      (brightCorrected(middle) < lux ? least : most) = middle;
    }
    byTable = most;
  }
  float counts = std::round(byTable / luxACount(sensitivity));
  if (counts >= static_cast<float>(kFullCounts)) return kFullCounts;
  return counts > 0.0f ? static_cast<uint16_t>(counts) : 0;  // a light that is not a number counts as none
}

uint16_t whiteCountsFor(float lux, Sensitivity sensitivity) {
  uint32_t twice = 2u * countsFor(lux, sensitivity);
  return twice > kFullCounts ? kFullCounts : static_cast<uint16_t>(twice);
}
