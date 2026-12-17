// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <string>
#include <vector>

#include "sensor.h"
#include "lights.h"
#include "sweep.h"

// How the meter takes the light from its sensor, swept: what must hold for
// every counts the sensor can give at every sensitivity it has, and for every
// light from the least the meter reads to the most (docs/spec-v1.md, "The
// light from the sensor"). test_sensor has the maker's figures and each
// branch of the rule, and test_readings holds the readings still. This says
// that the sums between those make sense, and that nothing jumps.
//
// There are two sensors here, and neither is the real one, which is for a
// built meter to show. The first is the stand-in of lib/sensor, countsFor: the
// sums run backwards, so that a light and its counts can be told apart by the
// sums alone. The second counts strictly by Vishay's table, from the spec's
// figures and not the code's, so that it can show what the first cannot: a
// sensitivity whose counts the sums take for another light than its
// neighbour's.

namespace {

// Every sensitivity the sensor has (lights.h). A reading in a steady light
// ends at one of nine of them, and all twenty-four are swept.
const int kGainCount = static_cast<int>(std::size(kGains));
const int kTimeCount = static_cast<int>(std::size(kTimes));

struct NamedSensitivity {
  Sensitivity sensitivity;
  std::string name;
  // What a count is worth by Vishay's table, as the spec gives it: 0.0042 lux
  // at gain 2 and 800 ms, and twice that for each halving of either.
  float luxACountByTheTable;
  // "At gains 1/8 and 1/4 Vishay's correction for bright light is applied ...
  // At gains 1 and 2 nothing is corrected." (docs/spec-v1.md)
  bool corrected;
};
const std::vector<NamedSensitivity>& everySensitivity() {
  static std::vector<NamedSensitivity> all;
  if (!all.empty()) return all;
  for (const NamedGain& gain : kGains) {
    for (const NamedTime& time : kTimes) {
      all.push_back({{gain.gain, time.time},
                     formatted("%s and %s", gain.name, time.name),
                     kLuxACountAtMostSensitive * (2.0f / gain.times) * (800.0f / time.ms),
                     gain.times < 1.0f});
    }
  }
  return all;
}
const NamedSensitivity& sensitivityAt(int gain, int time) {
  return everySensitivity()[gain * kTimeCount + time];
}
const NamedSensitivity& named(Sensitivity sensitivity) {
  for (const NamedSensitivity& one : everySensitivity()) {
    if (one.sensitivity == sensitivity) return one;
  }
  TEST_FAIL_MESSAGE("the reading is at no sensitivity the sensor has");
  return everySensitivity().front();
}

// What a sensor that counts strictly by Vishay's table counts for a light,
// which is the lux by the table: in proportion to its gain and its time, to
// the nearest count, and no more than its 16 bits hold.
uint16_t countedByTheTable(float byTable, const NamedSensitivity& at) {
  float counts = std::round(byTable / at.luxACountByTheTable);
  return counts >= kMostCounts ? kMostCounts : static_cast<uint16_t>(counts);
}

// Where one of two sensitivities is corrected for bright light and the other
// is not, the same counted light comes out as two lux. docs/spec-v1.md allows
// it where a reading can be at both: "The readings in question are of 27 lux
// and less, where the formula changes the light by under half of one percent."
const float kMostLuxAtBoth = 27.0f;
const float kCorrectionThere = 0.005f;

// The most light a sensitivity can count.
float mostLuxAt(Sensitivity sensitivity) { return luxFor(kMostCounts, sensitivity); }

// What one count is worth in lux where the counts are `counts`: the light for
// a count more, less the light for these. At the top of the counts it is the
// count below.
float aCountAt(uint16_t counts, Sensitivity sensitivity) {
  uint16_t from = counts < kMostCounts ? counts : kMostCounts - 1;
  return luxFor(from + 1, sensitivity) - luxFor(from, sensitivity);
}

// An ideal sensor counts to the nearest count, so the light its counts stand
// for is within half a count of the light on it. A fiftieth of a count more is
// allowed for the floats. One holds a light to a part in sixteen million, and
// at the top of the counts a count is a part in 65 535, so a float's last
// digit is a 250th of a count there, and the sums round a light several times
// on its way to counts and back. The most seen is 0.511 of a count.
const float kHalfACount = 0.52f;

// A light read at one sensitivity by the stand-in: its counts, and the light
// the sums make of them.
struct Read {
  uint16_t counts;
  float lux;
};
Read readAt(float lux, Sensitivity sensitivity) {
  uint16_t counts = countsFor(lux, sensitivity);
  return {counts, luxFor(counts, sensitivity)};
}

}  // namespace

// More light on the sensor is more counts, so more counts must be more lux,
// or a brighter scene could be given more exposure. Every count there is, at
// every sensitivity: at gains 1/8 and 1/4 the lux is Vishay's fourth-degree
// correction of the counts, which has to climb all the way to 65 535 counts.
void test_at_each_sensitivity_more_counts_are_more_lux(void) {
  for (const NamedSensitivity& at : everySensitivity()) {
    float before = luxFor(0, at.sensitivity);
    for (int counts = 1; counts <= kMostCounts; counts++) {
      float lux = luxFor(static_cast<uint16_t>(counts), at.sensitivity);
      if (!(lux > before)) {
        SWEEP_FAIL("%s: %d counts are %.9g lux, and %d counts are %.9g lux", at.name.c_str(),
                   counts - 1, before, counts, lux);
      }
      before = lux;
    }
  }
}

// lib/sensor/sensor.h: the stand-in is "luxFor run backwards". So the light
// that the sums make of some counts is counted as those counts again, exactly,
// at every sensitivity. Every count to 12 000, which is past both of the
// questions the rule asks of the counts, and from there every 37th, which is
// no round number of anything, and the last.
void test_counts_turned_into_a_light_and_back_are_the_same_counts(void) {
  for (const NamedSensitivity& at : everySensitivity()) {
    for (int counts = 0; counts <= kMostCounts; counts += counts < 12000 ? 1 : 37) {
      if (counts > kMostCounts - 37) counts = kMostCounts;
      float lux = luxFor(static_cast<uint16_t>(counts), at.sensitivity);
      uint16_t back = countsFor(lux, at.sensitivity);
      if (back != counts) {
        SWEEP_FAIL("%s: %d counts are %.9g lux, which is counted as %d", at.name.c_str(), counts,
                   lux, back);
      }
    }
  }
}

// And the other way: a light turned into counts and back is the same light,
// to within half a count, since the count is the nearest. Every light a
// sensitivity can count, from a tenth of its first count to its last, 64 to
// a stop.
void test_a_light_turned_into_counts_and_back_is_the_same_light_to_within_half_a_count(void) {
  for (const NamedSensitivity& at : everySensitivity()) {
    float least = luxFor(1, at.sensitivity) / 10.0f;
    for (float lux : lightsBetween(least, mostLuxAt(at.sensitivity), 64)) {
      Read read = readAt(lux, at.sensitivity);
      float aCount = aCountAt(read.counts, at.sensitivity);
      if (!(std::fabs(read.lux - lux) <= kHalfACount * aCount)) {
        SWEEP_FAIL("%s: %.9g lux is %d counts, which are %.9g lux: out by more than half a count "
                   "of %.9g lux",
                   at.name.c_str(), lux, read.counts, read.lux, aCount);
      }
    }
  }
}

// A reading goes from one sensitivity to a neighbouring one: a step of gain,
// or a step of time. If the same light came out as another lux at the
// neighbour, the result would jump as a scene brightened across the change,
// by more than the counts can account for.
//
// The sensor is the one that counts by Vishay's table. With the code's own
// stand-in this could not fail unless the test before it did: a sensitivity
// that the sums take for twice its light is counted backwards as half the
// counts, and nothing shows. Every pair of neighbours, and every light that
// both can count, 64 to a stop: each of the two is within half a count of the
// light, so they are within half a count of each of one another.
//
// Six of the pairs have a corrected gain, 1/4, beside an uncorrected one, 1.
// There the sums are known to differ, by the correction, and those pairs are
// swept to 27 lux and allowed the half of one percent the spec gives it.
void test_the_same_light_at_two_neighbouring_sensitivities_is_the_same_lux_to_within_their_counts(
    void) {
  for (int gain = 0; gain < kGainCount; gain++) {
    for (int time = 0; time < kTimeCount; time++) {
      const NamedSensitivity& one = sensitivityAt(gain, time);
      for (int neighbour = 0; neighbour < 2; neighbour++) {
        int nextGain = gain + (neighbour == 0), nextTime = time + (neighbour == 1);
        if (nextGain == kGainCount || nextTime == kTimeCount) continue;
        const NamedSensitivity& other = sensitivityAt(nextGain, nextTime);
        bool oneIsCorrected = one.corrected != other.corrected;
        float most = kMostCounts * std::min(one.luxACountByTheTable, other.luxACountByTheTable);
        if (oneIsCorrected) most = std::min(most, kMostLuxAtBoth);
        for (float byTable : lightsBetween(kFloorLux, most, 64)) {
          uint16_t counts[] = {countedByTheTable(byTable, one), countedByTheTable(byTable, other)};
          float lux[] = {luxFor(counts[0], one.sensitivity), luxFor(counts[1], other.sensitivity)};
          float allowed = kHalfACount * (aCountAt(counts[0], one.sensitivity) +
                                         aCountAt(counts[1], other.sensitivity));
          if (oneIsCorrected) allowed += kCorrectionThere * lux[0];
          if (!(std::fabs(lux[0] - lux[1]) <= allowed)) {
            SWEEP_FAIL("%.9g lux by the table is %.9g lux at %s and %.9g lux at %s: %.9g lux is "
                       "allowed between them",
                       byTable, lux[0], one.name.c_str(), lux[1], other.name.c_str(), allowed);
          }
        }
      }
    }
  }
}

// docs/spec-v1.md: a reading starts at gain 1/8 and 100 ms and goes to a more
// sensitive setting or a shorter time until its counts are the reading, and "A
// steady light needs seven at most". So every steady light from the floor to
// the most the sensor reads ends as a reading of that light: in seven counts
// or fewer, not too dark, and within half a count of the light at the
// sensitivity it ended at.
//
// The lights are 1024 to a stop, and the corners. The rule asks two questions
// of the counts: whether they are 100 or fewer, and whether they are more than
// 10 000. So for every sensitivity the lights that are exactly 100, 101,
// 10 000 and 10 001 counts there are read as well, which are both sides of
// both questions wherever a reading passes through.
void test_every_light_from_the_floor_to_the_brightest_ends_as_a_reading_in_seven_counts_or_fewer(
    void) {
  const float brightest = brightestLux();
  std::vector<float> lights = lightsBetween(kFloorLux, brightest, 1024);
  for (const NamedSensitivity& at : everySensitivity()) {
    for (uint16_t counts : {100, 101, 10000, 10001}) {
      float lux = luxFor(counts, at.sensitivity);
      if (lux >= kFloorLux && lux <= brightest) lights.push_back(lux);
    }
  }
  std::sort(lights.begin(), lights.end());

  for (float lux : lights) {
    SensorReading reading;
    Sensitivity endedAt = reading.sensitivity();
    uint16_t counts = 0;
    int taken = 0;
    bool over = false;
    while (!over) {
      endedAt = reading.sensitivity();
      counts = countsFor(lux, endedAt);
      over = reading.take(counts);
      if (++taken > 7) {
        SWEEP_FAIL("%.9g lux is not read in seven counts: it is at %s", lux,
                   named(reading.sensitivity()).name.c_str());
      }
    }
    if (tooDark(reading.lux())) {
      SWEEP_FAIL("%.9g lux is read as %.9g lux, which is too dark", lux, reading.lux());
    }
    float aCount = aCountAt(counts, endedAt);
    if (!(std::fabs(reading.lux() - lux) <= kHalfACount * aCount)) {
      SWEEP_FAIL("%.9g lux is read as %.9g lux, from %d counts at %s: out by more than half a "
                 "count of %.9g lux",
                 lux, reading.lux(), counts, named(endedAt).name.c_str(), aCount);
    }
  }
}

// The test before sweeps every pair of neighbours. This one follows the rule:
// where a steady light makes a reading change its sensitivity, the light at
// the change, read on both sides of it, is the same lux to within half a count
// of each. The sensor is again the one that counts by Vishay's table, whose
// counts are what the rule asks its questions of: a reading leaves gain 1/4
// on 100 counts or fewer, which is 27 lux by the table.
//
// One of the changes is from gain 1, uncorrected, to gain 1/4, corrected, and
// it is allowed the spec's half of one percent. Without that it fails: 27.0163
// lux by the table is 27.0144 lux at gain 1 and 27.2711 lux at gain 1/4, 0.257
// lux apart, where half a count of each is 0.169 lux. The half of one percent
// is the spec's only while that change is at 27 lux: a rule that kept gain 1
// to a brighter light would fail here.
//
// A steady light ends at one of nine sensitivities, the nine rows of the
// spec's table, so there are eight changes. The lights are 1024 to a stop,
// from the floor to all the counts at the least sensitive setting.
void test_at_each_change_of_sensitivity_a_light_counted_by_the_table_reads_the_same_on_both_sides(
    void) {
  const float most = kMostCounts * everySensitivity().front().luxACountByTheTable;
  int changes = 0;
  const NamedSensitivity* before = nullptr;
  for (float byTable : lightsBetween(kFloorLux, most, 1024)) {
    SensorReading reading;
    const NamedSensitivity* endedAt = nullptr;
    for (int taken = 0; taken < 14; taken++) {
      endedAt = &named(reading.sensitivity());
      if (reading.take(countedByTheTable(byTable, *endedAt))) break;
    }
    if (before && endedAt != before) {
      changes++;
      uint16_t counts[] = {countedByTheTable(byTable, *before),
                           countedByTheTable(byTable, *endedAt)};
      float lux[] = {luxFor(counts[0], before->sensitivity),
                     luxFor(counts[1], endedAt->sensitivity)};
      float allowed = kHalfACount * (aCountAt(counts[0], before->sensitivity) +
                                     aCountAt(counts[1], endedAt->sensitivity));
      if (before->corrected != endedAt->corrected) allowed += kCorrectionThere * lux[1];
      if (!(std::fabs(lux[0] - lux[1]) <= allowed)) {
        SWEEP_FAIL("%.9g lux by the table is %.9g lux at %s and %.9g lux at %s: %.9g lux is "
                   "allowed between them",
                   byTable, lux[0], before->name.c_str(), lux[1], endedAt->name.c_str(), allowed);
      }
    }
    before = endedAt;
  }
  TEST_ASSERT_EQUAL(8, changes);
}

void sweepTheSensorRule(void) {
  UnitySetTestFile(__FILE__);
  RUN_TEST(test_at_each_sensitivity_more_counts_are_more_lux);
  RUN_TEST(test_counts_turned_into_a_light_and_back_are_the_same_counts);
  RUN_TEST(test_a_light_turned_into_counts_and_back_is_the_same_light_to_within_half_a_count);
  RUN_TEST(test_the_same_light_at_two_neighbouring_sensitivities_is_the_same_lux_to_within_their_counts);
  RUN_TEST(test_at_each_change_of_sensitivity_a_light_counted_by_the_table_reads_the_same_on_both_sides);
  RUN_TEST(test_every_light_from_the_floor_to_the_brightest_ends_as_a_reading_in_seven_counts_or_fewer);
}
