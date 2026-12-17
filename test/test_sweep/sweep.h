// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <unity.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

#include "scales.h"

// What the sweeps share. A sweep tests something that must hold everywhere,
// and not at a chosen case: it goes through the whole range the meter can
// meet, in order and never by chance, so that a failure is the same on every
// run and says which value failed.
//
// What a sweep expects is the property itself, which is in the spec's words
// above each test, and never a number the code gave.
//
// They are one suite, so that they are built once, with a file for each part
// of the meter that is swept: each file runs its own tests, and test_main.cpp
// runs the files.
void sweepTheCorrection(void);   // correction.cpp: a film's reciprocity correction
void sweepTheExposureSum(void);  // exposure.cpp: from the light to a result
void sweepTheScales(void);       // scales.cpp: the knob's clicks, and a number put on a scale
void sweepTheSensorRule(void);   // sensor.cpp: from the sensor's counts to the light
void sweepWhatIsStored(void);    // saved.cpp: the two blocks the meter wakes from

// What was being swept when a property failed: the film, the time, the counts,
// the byte.
__attribute__((format(printf, 1, 2))) inline std::string formatted(const char* format, ...) {
  char words[400];
  va_list values;
  va_start(values, format);
  std::vsnprintf(words, sizeof words, format, values);
  va_end(values);
  return words;
}

// Fails the test, saying so. The first value to fail is the one named, and a
// sweep goes upwards, so it is the least of them.
#define SWEEP_FAIL(...) TEST_FAIL_MESSAGE(formatted(__VA_ARGS__).c_str())

// A scale's markings, found as the knob finds them: from its low end, a click
// at a time, for as long as a click on gives a larger value. So a marking
// added to a scale is swept without being named. `step` is the scale's own
// (lib/exposure/scales.h), and `from` is any value on the scale.
//
// They are in order, least first. Whether they are the whole scale is for
// scales.cpp to say: it holds each scale's two ends to the spec's.
template <class Step>
std::vector<float> markingsOf(Step step, float from) {
  std::vector<float> markings = {step(from, -100000)};
  for (float next; (next = step(markings.back(), 1)) > markings.back();) {
    markings.push_back(next);
    if (markings.size() > 2000) break;  // no scale is this long: this one has no end
  }
  return markings;
}

// Whether a value is one of a scale's markings, to the last digit. Something
// that is not a number is no marking.
inline bool isMarking(const std::vector<float>& markings, float value) {
  return std::isfinite(value) && std::binary_search(markings.begin(), markings.end(), value);
}

// What a click does to the set time of a camera with that fastest speed, and
// of one with the whole shutter scale.
inline auto stepSetTimeFrom(float fastest) {
  return [fastest](float seconds, int clicks) { return stepSetSeconds(seconds, clicks, fastest); };
}
inline float stepSetTime(float seconds, int clicks) {
  return stepSetSeconds(seconds, clicks, kShutterFastEndSeconds);
}

// Each scale's markings. The set times are those of a camera with the whole
// shutter scale.
inline const std::vector<float> kRatedIsos = markingsOf(stepRatedIso, 100.0f);
inline const std::vector<float> kCompensations = markingsOf(stepCompensation, 0.0f);
inline const std::vector<float> kApertures = markingsOf(stepAperture, 8.0f);
inline const std::vector<float> kExactApertures = markingsOf(stepExactAperture, 32.0f);
inline const std::vector<float> kSetTimes = markingsOf(stepSetTime, 1.0f);
inline const std::vector<float> kFastestSpeeds = markingsOf(stepFastestSeconds, 1.0f);
inline const std::vector<float> kThresholds = markingsOf(stepThresholdSeconds, 1.0f);
inline const std::vector<float> kExponents = markingsOf(stepExponent, 1.0f);
inline const std::vector<float> kCalibrations = markingsOf(stepCalibration, 0.0f);

// Numbers that no scale holds, for whatever takes a number from outside: not a
// number, infinite, nothing, less than nothing, too large and too small for
// any scale, and some that are between a scale's markings.
inline const float kOddNumbers[] = {
    NAN,      -NAN,      INFINITY, -INFINITY, 0.0f,    -0.0f,    -1.0f,   //
    FLT_MAX,  -FLT_MAX,  FLT_MIN,  -FLT_MIN,  1.0e30f, -1.0e30f, 1.0e-9f, //
    1.0e-45f, -1.0e-45f, 0.3f,     5.7f,      31.5f,   33.3f,    90.0f,   //
    1024.5f,  6401.0f,   1.0f / 3000.0f,
};
