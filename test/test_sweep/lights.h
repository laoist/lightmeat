// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <unity.h>

#include <algorithm>
#include <cmath>
#include <vector>

#include "sensor.h"

// The lights a sweep goes through (sweep.h): from the least light the
// meter reads to the most.

// What a count is worth at the most sensitive setting, gain 2 and 800 ms:
// "0.0042 lux a count at gain 2 and 800 ms, and twice that for each halving of
// the gain or of the time" (docs/spec-v1.md, "The light from the sensor").
const float kLuxACountAtMostSensitive = 0.0042f;

// The least: "Fewer than 15 counts at the most sensitive setting are too dark
// to read" (the same).
const float kFloorLux = 15.0f * kLuxACountAtMostSensitive;

// Each gain and each integration time the sensor has, least sensitive first,
// as lib/sensor/sensor.h names them, with what each is as a number
// (GLOSSARY.md, "Gain" and "Integration time"): twenty-four sensitivities in
// all.
struct NamedGain {
  Gain gain;
  const char* name;
  float times;  // how many times it amplifies
};
inline const NamedGain kGains[] = {
    {Gain::Eighth,  "gain 1/8", 0.125f},
    {Gain::Quarter, "gain 1/4", 0.250f},
    {Gain::One,     "gain 1",   1.000f},
    {Gain::Two,     "gain 2",   2.000f},
};
struct NamedTime {
  IntegrationTime time;
  const char* name;
  float ms;
};
inline const NamedTime kTimes[] = {
    {IntegrationTime::Ms25,   "25 ms",  25.0f},
    {IntegrationTime::Ms50,   "50 ms",  50.0f},
    {IntegrationTime::Ms100, "100 ms", 100.0f},
    {IntegrationTime::Ms200, "200 ms", 200.0f},
    {IntegrationTime::Ms400, "400 ms", 400.0f},
    {IntegrationTime::Ms800, "800 ms", 800.0f},
};

// All the counts the sensor's 16 bits hold (GLOSSARY.md, "Counts"): a sensor
// that counts this many is full.
const uint16_t kMostCounts = 65535;

// The most: a count short of full, at whichever of the sensor's sensitivities
// makes the most of it. "A full sensor is never read as a light"
// (docs/spec-v1.md, "The light from the sensor"), so the count under it is
// the most the meter reads. It is 2.1e8 lux, far more
// than any scene has: at the least gain and the shortest time Vishay's
// correction for bright light is a long way past what it was fitted to.
//
// This was all the counts, until a full sensor stopped being read as a
// light. The sweeps that go to the most lost that one count of their range.
inline float brightestLux() {
  float brightest = 0.0f;
  for (const NamedGain& gain : kGains) {
    for (const NamedTime& time : kTimes) {
      brightest = std::max(brightest, luxFor(kMostCounts - 1, {gain.gain, time.time}));
    }
  }
  return brightest;
}

// A light as a reading the meter stands behind, to hand a meter. Every light
// from the floor to the most is one (Reading::light, in lib/sensor). The
// suites that use the driver have the same in test/driver.h, which the sweeps
// do not use.
inline Reading lightOf(float lux) {
  std::optional<Reading> light = Reading::light(lux);
  TEST_ASSERT_TRUE_MESSAGE(light.has_value(), "a light the sweep goes through is no reading");
  return light.value_or(Reading::noAnswer());
}

// Lights from `from` up to `to`, so many to a stop, with `to` as the last.
inline std::vector<float> lightsBetween(float from, float to, int toAStop) {
  std::vector<float> lights;
  for (int place = 0;; place++) {
    float lux = from * std::exp2(static_cast<float>(place) / static_cast<float>(toAStop));
    if (!(lux < to)) break;
    lights.push_back(lux);
  }
  lights.push_back(to);
  return lights;
}
