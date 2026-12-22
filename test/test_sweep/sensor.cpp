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

// The most light a sensitivity can count: what the sums make of all its
// counts. The sums are swept that far, whatever a reading makes of a full
// sensor.
float mostLuxAt(Sensitivity sensitivity) { return luxFor(kMostCounts, sensitivity); }

// Whether counts make more light than the meter reads, in the spec's figures
// and not the code's: "More than 100 000 lux on the sensor is too bright to
// read ... which is 21 857 lux by Vishay's table" (docs/spec-v1.md). To two
// more places it is 21 856.60: by Vishay's correction that is 137 232.74 -
// 98 067.34 + 38 927.71 + 21 906.87 = 99 999.98. Only a corrected gain can
// count so much.
const float kMostLuxByTheTable = 21856.60f;
bool pastTheMost(uint16_t counts, const NamedSensitivity& at) {
  return at.corrected && static_cast<float>(counts) * at.luxACountByTheTable > kMostLuxByTheTable;
}

// The most counts that are a light at the least sensitive setting, gain 1/8
// and 25 ms, and so the most a steady light is read as: "10 163 counts"
// (docs/spec-v1.md, the table): 10 163 x 2.1504 = 21 854.5 lux by the table,
// and one more is 21 856.7.
const uint16_t kMostCountsRead = 10163;
float brightestRead() {
  return luxFor(kMostCountsRead, {Gain::Eighth, IntegrationTime::Ms25});
}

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

// What became of a reading, by name, for a failure to say.
const char* nameOf(Reading::Kind kind) {
  const char* const names[] = {"a light", "too dark", "too bright", "unsteady", "no answer"};
  return names[static_cast<int>(kind)];
}

// docs/spec-v1.md: a reading starts at gain 1/8 and 100 ms and goes to a more
// sensitive setting or a shorter time until its counts are the reading, and "A
// steady light needs three at most". So every steady light from the floor to
// the most the meter reads ends as a light the meter stands behind: in three
// counts or fewer, and within half a count of the light at the sensitivity it
// ended at.
//
// Restated twice. This went to all the counts at the least sensitive
// setting, and said only that the reading was not too dark. Then a full
// sensor stopped being read as a light, and the range ended a count short of
// it, at 2.1265e8 lux. Now nothing past 100 000 lux is read, so it ends at
// the most counts that are a light there, 10 163, which are 99 966 lux. The
// reading is held to being a light, which is none of the other four. The
// lights past the top have the test after this one.
//
// The lights are 1024 to a stop, and the corners. The rule asks two questions
// of the counts: whether they are 100 or fewer, and whether they are more than
// 10 000. So for every sensitivity the lights that are exactly 100, 101,
// 10 000 and 10 001 counts there are read as well, which are both sides of
// both questions wherever a reading passes through.
void test_every_light_from_the_floor_to_the_brightest_ends_as_a_light_in_three_counts_or_fewer(
    void) {
  const float brightest = brightestRead();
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
      if (++taken > 3) {
        SWEEP_FAIL("%.9g lux is not read in three counts: it is at %s", lux,
                   named(reading.sensitivity()).name.c_str());
      }
    }
    std::optional<float> read = reading.reading().lux();
    if (!read) {
      SWEEP_FAIL("%.9g lux is %s, from %d counts at %s", lux, nameOf(reading.reading().kind()),
                 counts, named(endedAt).name.c_str());
    }
    float aCount = aCountAt(counts, endedAt);
    if (!(std::fabs(*read - lux) <= kHalfACount * aCount)) {
      SWEEP_FAIL("%.9g lux is read as %.9g lux, from %d counts at %s: out by more than half a "
                 "count of %.9g lux",
                 lux, *read, counts, named(endedAt).name.c_str(), aCount);
    }
  }
}

// docs/spec-v1.md: the meter passes over the chart's steps that cannot be
// enough, and "ends at the setting the chart would". The chart is worked here
// by its own words: from gain 1/8 and 100 ms, the first setting in order with
// more than 100 counts, or the last. Every light from a thousandth of the
// floor to 100 lux, 1024 to a stop, on both of the sensors here. The brighter
// ones pass over nothing.
void test_a_dim_light_ends_at_the_setting_the_chart_would_try_every_step_to_reach(void) {
  const int start = 2;  // gain 1/8 and 100 ms, of the nine
  TEST_ASSERT_TRUE(kReadingSensitivities[start] ==
                   (Sensitivity{Gain::Eighth, IntegrationTime::Ms100}));
  for (bool byTheTable : {false, true}) {
    auto counted = [&](float lux, Sensitivity at) {
      return byTheTable ? countedByTheTable(lux, named(at)) : countsFor(lux, at);
    };
    for (float lux : lightsBetween(kFloorLux / 1000.0f, 100.0f, 1024)) {
      int step = start;
      const int last = static_cast<int>(std::size(kReadingSensitivities)) - 1;
      while (step < last && counted(lux, kReadingSensitivities[step]) <= 100) step++;
      SensorReading reading;
      while (!reading.take(counted(lux, reading.sensitivity()))) continue;
      if (!(reading.sensitivity() == kReadingSensitivities[step])) {
        SWEEP_FAIL("%.9g lux ends at %s, and by the chart at %s", lux,
                   named(reading.sensitivity()).name.c_str(),
                   named(kReadingSensitivities[step]).name.c_str());
      }
    }
  }
}

// A real sensor's counts are not steady to the count. Here each is up to two
// out, either way, in every order over four tries: the reading may end at a
// setting beside the chart's, but it is still a light, out by no more than
// those counts and the half count of any reading, and in no more tries than
// the chart's seven. From four times the floor, where two counts out are not
// under it, to 100 lux, 64 to a stop.
void test_counts_that_are_a_little_out_still_end_in_the_light(void) {
  const int kMostOut = 2, kWays = 5;
  // An order is a number of four digits in base five, a digit to a try.
  const int kPlaces[] = {1, kWays, kWays * kWays, kWays * kWays * kWays};
  for (float lux : lightsBetween(kFloorLux * 4.0f, 100.0f, 64)) {
    for (int order = 0; order < kWays * kWays * kWays * kWays; order++) {
      SensorReading reading;
      int taken = 0;
      for (bool over = false; !over;) {
        int out = order / kPlaces[taken % 4] % kWays - kMostOut;
        int counts = countsFor(lux, reading.sensitivity()) + out;
        over = reading.take(static_cast<uint16_t>(std::max(counts, 0)));
        if (++taken > 7) SWEEP_FAIL("%.9g lux is not read in seven counts, order %d", lux, order);
      }
      std::optional<float> read = reading.reading().lux();
      if (!read) SWEEP_FAIL("%.9g lux is %s, order %d", lux, nameOf(reading.reading().kind()), order);
      float allowed = (kMostOut + kHalfACount) * aCountAt(reading.counts(), reading.sensitivity());
      if (!(std::fabs(*read - lux) <= allowed)) {
        SWEEP_FAIL("%.9g lux is read as %.9g lux at %s, order %d", lux, *read,
                   named(reading.sensitivity()).name.c_str(), order);
      }
    }
  }
}

// The two ends of that range. docs/spec-v1.md: "Fewer than 15 counts at the
// most sensitive setting are too dark to read", and "More than 100 000 lux on
// the sensor is too bright to read". So a steady light under the floor ends
// as too dark, and one past the most as too bright, each still in three
// counts or fewer, and neither as a light.
//
// The sensor counts to the nearest count, so the last half count on each side
// of an end belongs to the other: 0.0621 lux is 14.8 counts, which the sensor
// gives as 15, and that is a light. So what is held to is the counts the
// reading ended on. Under the floor, from a thousandth of it, 64 to a stop;
// and past the top for three stops, 1024 to a stop, and then a stop at a time
// to the light the sums make of a full count, with that light itself.
void test_a_steady_light_past_either_end_is_too_dark_or_too_bright_and_never_a_light(void) {
  const Sensitivity mostSensitive = {Gain::Two, IntegrationTime::Ms800};
  const Sensitivity leastSensitive = {Gain::Eighth, IntegrationTime::Ms25};
  std::vector<float> lights = lightsBetween(kFloorLux / 1000.0f, kFloorLux, 64);
  for (float lux : lightsBetween(brightestRead(), brightestRead() * 8.0f, 1024)) {
    lights.push_back(lux);
  }
  for (float lux : lightsBetween(brightestRead() * 8.0f, mostLuxAt(leastSensitive), 1)) {
    lights.push_back(lux);
  }

  for (float lux : lights) {
    bool dark = lux <= kFloorLux;
    SensorReading reading;
    int taken = 1;
    while (!reading.take(countsFor(lux, reading.sensitivity()))) {
      if (++taken > 3) SWEEP_FAIL("%.9g lux is not read in three counts", lux);
    }
    Reading::Kind kind = reading.reading().kind();
    uint16_t counts = reading.counts();
    const Sensitivity end = dark ? mostSensitive : leastSensitive;
    if (!(reading.sensitivity() == end)) {
      SWEEP_FAIL("%.9g lux ends at %s", lux, named(reading.sensitivity()).name.c_str());
    }
    Reading::Kind expected = dark ? (counts < 15 ? Reading::Kind::TooDark : Reading::Kind::Light)
                                  : (counts > kMostCountsRead ? Reading::Kind::TooBright
                                                              : Reading::Kind::Light);
    if (kind != expected) {
      SWEEP_FAIL("%.9g lux is %d counts at %s, and is %s", lux, counts, named(end).name.c_str(),
                 nameOf(kind));
    }
    // A light here is the floor's own, or the most counts that are one.
    if (kind == Reading::Kind::Light && counts != 15 && counts != kMostCountsRead) {
      SWEEP_FAIL("%.9g lux is read as a light from %d counts", lux, counts);
    }
  }
}

// Whether counts are in range at their own sensitivity, in the spec's words
// and not the code's (docs/spec-v1.md, "The light from the sensor"): more
// than 100 of them, or at gain 2 and 800 ms 15 or more; no more than 10 000,
// or at 25 ms as many as make no more than 100 000 lux; and at gain 1 or 2 no
// more than 100 lux by the table. A full sensor is never in range.
bool inRange(uint16_t counts, const NamedSensitivity& at) {
  bool mostSensitive = at.sensitivity == Sensitivity{Gain::Two, IntegrationTime::Ms800};
  bool shortest = at.sensitivity.time == IntegrationTime::Ms25;
  if (counts == kMostCounts) return false;
  if (mostSensitive ? counts < 15 : counts <= 100) return false;
  if (shortest ? pastTheMost(counts, at) : counts > 10000) return false;
  if (!at.corrected && static_cast<float>(counts) * at.luxACountByTheTable > 100.0f) return false;
  return true;
}

// What a reading by the rule must be, whatever counts it is handed: over in
// fourteen counts or fewer, and exactly one of the four that a sensor which
// answers can give. Held to the counts it ended on and where:
//
//   a light     the counts are in range at their own sensitivity, the lux is
//               the sums' for them, and it is not too dark
//   too dark    fewer than 15 counts, at gain 2 and 800 ms
//   too bright  more counts than make 100 000 lux, a full sensor among them,
//               at 25 ms and gain 1/8 or 1/4
//   unsteady    the fourteenth counts, not in range where they were taken,
//               and at neither end
//
// So no full sensor is ever a light, and neither are the fourteenth counts of
// a light that never steadied unless they are a fair reading by themselves.
// Returns what is wrong, or nothing.
std::string whatIsWrongWith(const SensorReading& reading, int taken) {
  const NamedSensitivity& at = named(reading.sensitivity());
  uint16_t counts = reading.counts();
  Reading::Kind kind = reading.reading().kind();
  std::optional<float> lux = reading.reading().lux();
  bool darkEnd = counts < 15 && at.sensitivity == Sensitivity{Gain::Two, IntegrationTime::Ms800};
  bool brightEnd = pastTheMost(counts, at) && at.sensitivity.time == IntegrationTime::Ms25;
  bool right = false;
  switch (kind) {
    case Reading::Kind::Light:
      right = lux && inRange(counts, at) && *lux == luxFor(counts, at.sensitivity) &&
              *lux >= kFloorLux;
      break;
    case Reading::Kind::TooDark:
      right = !lux && darkEnd;
      break;
    case Reading::Kind::TooBright:
      right = !lux && brightEnd;
      break;
    case Reading::Kind::Unsteady:
      right = !lux && taken == 14 && !inRange(counts, at) && !darkEnd && !brightEnd;
      break;
    case Reading::Kind::NoAnswer:
      break;  // the rule is handed counts, so the sensor answered
  }
  if (right) return "";
  return formatted("it ends after %d counts as %s, on %d counts at %s", taken, nameOf(kind), counts,
                   at.name.c_str());
}

// Counts on either side of everything the rule asks, and of the two ends: the
// floor's 15, the two questions' 100 and 10 000, the 100 lux at gain 1 and
// 100 ms (1488 counts) and at gain 2 and 100 ms (2976), the 100 000 lux at
// gain 1/8 and 25 ms (10 163 counts) and at gain 1/4 and 25 ms (20 327), and
// full.
const uint16_t kCornerCounts[] = {
    0,     50,     // none, and too few anywhere
    14,    15,     // the floor
    100,   101,    // too few, and not
    1488,  1489,   // 100 lux at gain 1 and 100 ms
    2976,  2977,   // and at gain 2 and 100 ms
    10000, 10001,  // not too many, and too many
    10163, 10164,  // 100 000 lux at gain 1/8 and 25 ms
    20327, 20328,  // and at gain 1/4 and 25 ms
    30000, 65534,  // many, and a count short of full
    65535,         // full
};

// That, for counts that could come from no steady light: the sensor gives one
// count for its first tries and another from then on, every pair of the
// corner counts, changed after each number of tries from none to thirteen.
// Then the same again with a third count at gain 1 and 2 alone, which is how
// a reading is kept starting again until its tries run out. Among them are
// every way a reading ends, a full sensor at each sensitivity the rule can
// be at, the most light from both sides at both gains that can count it, and
// the fourteenth counts on both sides of each question.
void test_whatever_the_counts_a_reading_ends_as_one_of_four_and_none_full_or_past_the_most_is_a_light(
    void) {
  int ended[5] = {};
  auto read = [&](uint16_t first, uint16_t then, int changeAfter, int atHighGain) {
    SensorReading reading;
    int taken = 0;
    for (bool over = false; !over;) {
      Gain gain = reading.sensitivity().gain;
      bool highGain = gain == Gain::One || gain == Gain::Two;
      uint16_t counts = atHighGain >= 0 && highGain ? static_cast<uint16_t>(atHighGain)
                        : taken < changeAfter       ? first
                                                    : then;
      over = reading.take(counts);
      if (++taken > 14) {
        SWEEP_FAIL("counts of %d, and %d after %d: the reading is not over in fourteen", first,
                   then, changeAfter);
      }
    }
    ended[static_cast<int>(reading.reading().kind())]++;
    std::string wrong = whatIsWrongWith(reading, taken);
    if (!wrong.empty()) {
      SWEEP_FAIL("counts of %d, and %d after %d tries, and %d at gains 1 and 2: %s", first, then,
                 changeAfter, atHighGain, wrong.c_str());
    }
  };
  for (uint16_t first : kCornerCounts) {
    for (uint16_t then : kCornerCounts) {
      for (int changeAfter = 0; changeAfter <= 13; changeAfter++) {
        read(first, then, changeAfter, -1);
        for (uint16_t atHighGain : kCornerCounts) read(first, then, changeAfter, atHighGain);
      }
    }
  }
  // Each of the four was met, so none of them is held to nothing.
  for (Reading::Kind kind : {Reading::Kind::Light, Reading::Kind::TooDark, Reading::Kind::TooBright,
                             Reading::Kind::Unsteady}) {
    if (ended[static_cast<int>(kind)] == 0) SWEEP_FAIL("no reading ended as %s", nameOf(kind));
  }
  TEST_ASSERT_EQUAL(0, ended[static_cast<int>(Reading::Kind::NoAnswer)]);
}

// And held at one sensitivity, for the diagnostics screen, where a full
// sensor is ordinary: every count there is, at every sensitivity. The first
// counts end the reading. A full sensor is too bright and has no lux, and so
// are counts that make more than 100 000 lux, at whatever sensitivity they
// do: held, gain 1/8 can at 100 ms and shorter, and gain 1/4 at 50 ms and
// shorter. Counts whose lux is under the floor are too dark and have none,
// and anything else is the lux the sums make of it.
void test_held_at_any_sensitivity_none_full_or_past_the_most_is_a_light(void) {
  for (const NamedSensitivity& at : everySensitivity()) {
    for (int counts = 0; counts <= kMostCounts; counts++) {
      SensorReading reading(at.sensitivity);
      if (!reading.take(static_cast<uint16_t>(counts))) {
        SWEEP_FAIL("held at %s, %d counts do not end the reading", at.name.c_str(), counts);
      }
      float bySums = luxFor(static_cast<uint16_t>(counts), at.sensitivity);
      bool tooBright = counts == kMostCounts || pastTheMost(static_cast<uint16_t>(counts), at);
      Reading::Kind expected = tooBright             ? Reading::Kind::TooBright
                               : bySums < kFloorLux  ? Reading::Kind::TooDark
                                                     : Reading::Kind::Light;
      std::optional<float> lux = reading.reading().lux();
      bool luxRight = expected == Reading::Kind::Light ? lux && *lux == bySums : !lux;
      if (reading.reading().kind() != expected || !luxRight) {
        SWEEP_FAIL("held at %s, %d counts are %s", at.name.c_str(), counts,
                   nameOf(reading.reading().kind()));
      }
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
  RUN_TEST(test_every_light_from_the_floor_to_the_brightest_ends_as_a_light_in_three_counts_or_fewer);
  RUN_TEST(test_a_dim_light_ends_at_the_setting_the_chart_would_try_every_step_to_reach);
  RUN_TEST(test_counts_that_are_a_little_out_still_end_in_the_light);
  RUN_TEST(test_a_steady_light_past_either_end_is_too_dark_or_too_bright_and_never_a_light);
  RUN_TEST(test_whatever_the_counts_a_reading_ends_as_one_of_four_and_none_full_or_past_the_most_is_a_light);
  RUN_TEST(test_held_at_any_sensitivity_none_full_or_past_the_most_is_a_light);
}
