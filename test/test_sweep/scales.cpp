// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>
#include <vector>

#include "scales.h"
#include "sweep.h"

// The scales, swept: what must hold at every marking of every scale, and for
// every number that can be put on one. test_scales has the markings
// themselves, at chosen cases, from the spec.

namespace {

// Everything that is turned along a scale, with the scale's two ends as
// docs/spec-v1.md gives them. The markings between are found by clicking
// (sweep.h), so a new marking is swept without being named. A new scale is a
// list of its markings in sweep.h, a row here and a line of markingsOn below.
const struct Turned {
  const char* name;
  float low, high;
  float (*step)(float value, int clicks);
  const std::vector<float>& markings;
} kTurned[] = {
    {"rated ISO",         1.0f,            6400.0f, stepRatedIso,         kRatedIsos     },
    {"compensation",     -5.0f,              20.0f, stepCompensation,     kCompensations },
    {"aperture",          1.0f,            1024.0f, stepAperture,         kApertures     },
    {"exact aperture",   32.0f,            1024.0f, stepExactAperture,    kExactApertures},
    {"set time",          1.0f / 8000.0f, 57600.0f, stepSetTime,          kSetTimes      },
    {"fastest speed",     1.0f / 8000.0f,     1.0f, stepFastestSeconds,   kFastestSpeeds },
    {"threshold",         0.5f,             120.0f, stepThresholdSeconds, kThresholds    },
    {"exponent",          1.0f,               2.0f, stepExponent,         kExponents     },
    {"calibration",      -5.0f,               5.0f, stepCalibration,      kCalibrations  },
};

// The markings a number put on each scale may come to rest on. A scale that
// is added to lib/exposure/scales.h and not here is a compiler warning, which
// tools/check.sh refuses.
struct Markings {
  const char* name = nullptr;  // none: there is no such scale
  std::vector<float> markings;
};
Markings markingsOn(Scale scale) {
  switch (scale) {
    case Scale::RatedIso:
      return {"rated ISO", kRatedIsos};
    case Scale::Compensation:
      return {"compensation", kCompensations};
    case Scale::Aperture: {
      // A camera's aperture is a marking of the scale, or an exact aperture.
      std::vector<float> both;
      std::set_union(kApertures.begin(), kApertures.end(), kExactApertures.begin(),
                     kExactApertures.end(), std::back_inserter(both));
      return {"aperture", both};
    }
    case Scale::SetSeconds:
      return {"set time", kSetTimes};
    case Scale::FastestSeconds:
      return {"fastest speed", kFastestSpeeds};
    case Scale::ThresholdSeconds:
      return {"threshold", kThresholds};
    case Scale::Exponent:
      return {"exponent", kExponents};
    case Scale::Calibration:
      return {"calibration", kCalibrations};
  }
  return {};
}

// A click on and a click back, and a click back and a click on, from every
// marking of a scale but its two ends, where a click one way does nothing.
// Then the scale is seen to run from the one end the spec gives it to the
// other, so that it is the whole of it that was swept.
template <class Step>
void assertAClickOnAndBackReturns(const char* name, Step step, const std::vector<float>& markings,
                                  float low, float high) {
  for (size_t i = 1; i + 1 < markings.size(); i++) {
    float from = markings[i];
    float onAndBack = step(step(from, 1), -1);
    float backAndOn = step(step(from, -1), 1);
    if (onAndBack != from) {
      SWEEP_FAIL("%s: a click on from %.9g and a click back gives %.9g", name, from, onAndBack);
    }
    if (backAndOn != from) {
      SWEEP_FAIL("%s: a click back from %.9g and a click on gives %.9g", name, from, backAndOn);
    }
  }
  TEST_ASSERT_EQUAL_FLOAT_MESSAGE(low, markings.front(), name);
  TEST_ASSERT_EQUAL_FLOAT_MESSAGE(high, markings.back(), name);
}

// The numbers put on a scale: the odd ones that no scale holds (sweep.h),
// every size of number a float has room for either side of nought, a
// sixty-fourth of a stop apart where the scales are, and the corners. A corner
// is a marking, and the middle between two markings, where the nearest marking
// changes: the middle as a difference, which is how most scales find the
// nearest, and as a ratio, which is how the times do. Each corner is taken
// with the floats either side of it.
std::vector<float> numbersToPutOn(const std::vector<float>& markings) {
  const float inf = std::numeric_limits<float>::infinity();
  std::vector<float> numbers(std::begin(kOddNumbers), std::end(kOddNumbers));
  for (int sixtyFourths = -30 * 64; sixtyFourths <= 30 * 64; sixtyFourths++) {
    float size = std::exp2(static_cast<float>(sixtyFourths) / 64.0f);
    numbers.push_back(size);
    numbers.push_back(-size);
  }
  std::vector<float> corners = markings;
  for (size_t i = 1; i < markings.size(); i++) {
    corners.push_back((markings[i - 1] + markings[i]) / 2.0f);
    if (markings[i - 1] > 0.0f) corners.push_back(std::sqrt(markings[i - 1] * markings[i]));
  }
  for (float corner : corners) {
    float below = corner, above = corner;
    numbers.push_back(corner);
    for (int floats = 0; floats < 3; floats++) {
      numbers.push_back(below = std::nextafter(below, -inf));
      numbers.push_back(above = std::nextafter(above, inf));
    }
  }
  return numbers;
}

}  // namespace

// docs/spec-v1.md, "Cameras": the knob moves a value along its scale a click
// at a time and stops at the ends. So away from the ends a click on and a
// click back is no change at all, to the last digit: a value that came back a
// digit out would be off its scale.
//
// An exact aperture's scale is the whole numbers from f/32. From under f/32 a
// click on goes to f/32 and a click back does nothing, by design, which is no
// return: test_scales has that, and it is not swept here.
void test_a_click_on_and_a_click_back_returns_to_the_same_marking_away_from_the_ends(void) {
  for (const Turned& turned : kTurned) {
    assertAClickOnAndBackReturns(turned.name, turned.step, turned.markings, turned.low,
                                 turned.high);
  }
}

// docs/spec-v1.md, "Cameras": "The camera's time cannot be set faster than its
// fastest speed: the knob stops there." So for each fastest speed a camera can
// have, the set times run from that speed to 16 h, which is 57 600 s, and a
// click on and a click back returns there too.
void test_a_set_time_returns_to_the_same_marking_whatever_the_cameras_fastest_speed(void) {
  for (float fastest : kFastestSpeeds) {
    auto step = stepSetTimeFrom(fastest);
    std::string name = formatted("set time, fastest speed %.9g s", fastest);
    assertAClickOnAndBackReturns(name.c_str(), step, markingsOf(step, 60.0f), fastest, 57600.0f);
  }
}

// lib/exposure/scales.h: a number from elsewhere is put on its scale, and one
// that is no number gets the fallback. So whatever the number, what comes back
// is a marking of the scale, one the knob stops at, and putting that on the
// scale again changes nothing, to the last digit. The fallback is a marking
// too, as it is wherever the meter gives one: a camera's own value.
void test_a_number_put_on_its_scale_is_a_marking_and_putting_it_there_twice_is_the_same_as_once(
    void) {
  for (int scale = 0;; scale++) {
    Scale on = static_cast<Scale>(scale);
    Markings swept = markingsOn(on);
    if (!swept.name) break;
    const std::vector<float>& markings = swept.markings;
    for (float fallback : {markings.front(), markings.back()}) {
      for (float number : numbersToPutOn(markings)) {
        float once = onScale(on, number, fallback);
        float twice = onScale(on, once, fallback);
        if (!isMarking(markings, once)) {
          SWEEP_FAIL("%s: %.9g put on the scale is %.9g, which is no marking of it", swept.name,
                     number, once);
        }
        if (twice != once) {
          SWEEP_FAIL("%s: %.9g put on the scale is %.9g, and that put on it again is %.9g",
                     swept.name, number, once, twice);
        }
      }
    }
  }
}

// lib/exposure/scales.h: a value the sums give is moved to the nearest marking
// on its scale, with the leftover, "positive when the marking gives too
// little". So a longer time is never moved to a faster speed, and a smaller
// aperture never to a larger one, and while the marking stays the same its
// leftover only goes the one way. exposure.cpp has that for every film as the
// light grows, a twelfth of a stop at a time. This crosses the scales' own
// corners float by float: every sixth of a stop, which is half way between
// two shutter speeds, where the nearest changes, half way between two
// apertures, and where a leftover goes from one third to the next; one
// second, past which a time is exact; and both ends of each scale, for every
// fastest speed a camera can have. Between the corners, 64 to a stop.
void test_a_longer_time_never_gets_a_faster_speed_nor_a_smaller_aperture_a_larger_one(void) {
  const float inf = std::numeric_limits<float>::infinity();
  // Stops from 6 under the start of the scales to 6 past the end of the longer.
  std::vector<float> stops;
  for (int place = -6 * 64; place <= 26 * 64; place++) stops.push_back(place / 64.0f);
  for (int sixths = -6 * 6; sixths <= 26 * 6; sixths++) {
    float below = sixths / 6.0f, above = below;
    stops.push_back(below);
    for (int floats = 0; floats < 4; floats++) {
      stops.push_back(below = std::nextafter(below, -inf));
      stops.push_back(above = std::nextafter(above, inf));
    }
  }
  std::sort(stops.begin(), stops.end());

  for (float fastest : kFastestSpeeds) {
    ShutterMarking before = nearestShutterSpeed(std::exp2(-stops.back()), fastest);
    float beforeSeconds = std::exp2(-stops.back());
    for (auto faster = stops.rbegin(); faster != stops.rend(); ++faster) {
      float seconds = std::exp2(-*faster);  // so many stops faster than 1 s, the fastest first
      ShutterMarking now = nearestShutterSpeed(seconds, fastest);
      // The time given: the speed, or past one second the exact time.
      float given = now.marking ? 1.0f / static_cast<float>(now.marking) : seconds;
      float givenBefore =
          before.marking ? 1.0f / static_cast<float>(before.marking) : beforeSeconds;
      bool sameSpeed = now.marking && now.marking == before.marking;
      if (given < givenBefore || (sameSpeed && now.leftoverThirds < before.leftoverThirds)) {
        SWEEP_FAIL("fastest speed %.9g s: %.9g s is given as 1/%d with %d thirds left over, and "
                   "the longer %.9g s as 1/%d with %d",
                   fastest, beforeSeconds, before.marking, before.leftoverThirds, seconds,
                   now.marking, now.leftoverThirds);
      }
      before = now;
      beforeSeconds = seconds;
    }
  }

  ApertureMarking before = nearestAperture(stops.front());
  for (float stopsPastF1 : stops) {
    ApertureMarking now = nearestAperture(stopsPastF1);
    bool larger = now.fNumber < before.fNumber;
    bool owesMore = now.fNumber == before.fNumber && now.leftoverThirds > before.leftoverThirds;
    if (larger || owesMore) {
      SWEEP_FAIL("%.9g stops past f/1 is given as f/%g with %d thirds left over, and less than "
                 "that as f/%g with %d",
                 stopsPastF1, now.fNumber, now.leftoverThirds, before.fNumber,
                 before.leftoverThirds);
    }
    before = now;
  }
}

void sweepTheScales(void) {
  UnitySetTestFile(__FILE__);
  RUN_TEST(test_a_click_on_and_a_click_back_returns_to_the_same_marking_away_from_the_ends);
  RUN_TEST(test_a_set_time_returns_to_the_same_marking_whatever_the_cameras_fastest_speed);
  RUN_TEST(test_a_number_put_on_its_scale_is_a_marking_and_putting_it_there_twice_is_the_same_as_once);
  RUN_TEST(test_a_longer_time_never_gets_a_faster_speed_nor_a_smaller_aperture_a_larger_one);
}
