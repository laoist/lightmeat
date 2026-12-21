// SPDX-License-Identifier: GPL-3.0-or-later

#include "scales.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace {
// Aperture markings, a third of a stop apart, from f/1 to f/1024: far enough
// for a pinhole.
const float kApertureScale[] = {
    // Six to a row, so each row is two stops and starts at a doubling.
       1.0f,    1.1f,    1.2f,    1.4f,    1.6f,    1.8f,
       2.0f,    2.2f,    2.5f,    2.8f,    3.2f,    3.5f,
       4.0f,    4.5f,    5.0f,    5.6f,    6.3f,    7.1f,
       8.0f,    9.0f,   10.0f,   11.0f,   13.0f,   14.0f,
      16.0f,   18.0f,   20.0f,   22.0f,   25.0f,   29.0f,
      32.0f,   36.0f,   40.0f,   45.0f,   51.0f,   57.0f,
      64.0f,   72.0f,   81.0f,   90.0f,  102.0f,  114.0f,
     128.0f,  144.0f,  161.0f,  180.0f,  203.0f,  228.0f,
     256.0f,  287.0f,  323.0f,  360.0f,  406.0f,  456.0f,
     512.0f,  575.0f,  645.0f,  720.0f,  813.0f,  912.0f,
    1024.0f,
};
const int kApertureCount = static_cast<int>(std::size(kApertureScale));
// From here to the end of the scale a camera's aperture can be any whole
// number: an exact aperture. The markings are too far apart there for a pinhole.
const float kExactApertureFrom = 32.0f;

// Shutter speeds as their markings: 1/x s, one stop apart, from 1 s to the
// fastest. The markings are nominal: 1/125 is really 1/128 s.
constexpr int kShutterScale[] = {1, 2, 4, 8, 15, 30, 60, 125, 250, 500, 1000, 2000, 4000, 8000};
const int kShutterCount = static_cast<int>(std::size(kShutterScale));

const float kIsoScale[] = {
    // Six to a row, so each row is two stops.
       1.0f,    1.2f,    1.6f,    2.0f,    2.5f,    3.0f,
       4.0f,    5.0f,    6.0f,    8.0f,   10.0f,   12.0f,
      16.0f,   20.0f,   25.0f,   32.0f,   40.0f,   50.0f,
      64.0f,   80.0f,  100.0f,  125.0f,  160.0f,  200.0f,
     250.0f,  320.0f,  400.0f,  500.0f,  640.0f,  800.0f,
    1000.0f, 1250.0f, 1600.0f, 2000.0f, 2500.0f, 3200.0f,
    4000.0f, 5000.0f, 6400.0f,
};

// Moves from the scale's value nearest to `value` by `clicks`, held within the scale.
float stepOnScale(const float* scale, int count, float value, int clicks) {
  // Held within the scale first: far enough off it, every marking is equally far away.
  value = std::clamp(value, scale[0], scale[count - 1]);
  int nearest = 0;
  for (int i = 1; i < count; i++) {
    if (std::fabs(scale[i] - value) < std::fabs(scale[nearest] - value)) nearest = i;
  }
  return scale[std::clamp(nearest + clicks, 0, count - 1)];
}

// Steps a value on a scale with no list of markings: `clicksPerUnit` even
// clicks to the unit, from `low` to `high`.
float stepEvenly(float value, int clicks, float low, float high, float clicksPerUnit) {
  // Held within the scale before it is rounded: a number far off it would not fit a long.
  long place = std::lround(std::clamp(value, low, high) * clicksPerUnit) + clicks;
  return std::clamp(place, std::lround(low * clicksPerUnit), std::lround(high * clicksPerUnit)) /
         clicksPerUnit;
}

// The step on a scale nearest to a position, held within the scale.
int nearestStep(float position, int lastStep) {
  return std::clamp(static_cast<int>(std::lround(position)), 0, lastStep);
}

// The step of the shutter scale that a camera's fastest speed is: where the
// scale ends for that camera. One that is no speed at all ends nothing, so it
// is the scale's own end.
int fastestStep(float fastestSeconds) {
  const int end = kShutterCount - 1;
  if (!std::isfinite(fastestSeconds) || fastestSeconds <= 0.0f) return end;
  return nearestStep(-std::log2(fastestSeconds), end);
}
}  // namespace

const float kShutterFastEndSeconds = 1.0f / kShutterScale[kShutterCount - 1];

float stepRatedIso(float iso, int clicks) {
  return stepOnScale(kIsoScale, std::size(kIsoScale), iso, clicks);
}

float stepCompensation(float stops, int clicks) {
  return stepEvenly(stops, clicks, -5.0f, 20.0f, 3.0f);
}

float stepAperture(float fNumber, int clicks) {
  return stepOnScale(kApertureScale, kApertureCount, fNumber, clicks);
}

float stepExactAperture(float fNumber, int clicks) {
  // Below the first of them there are only the scale's markings. A turn back
  // does nothing, and the first click of a turn on is the one that reaches f/32.
  if (fNumber < kExactApertureFrom) {
    if (clicks <= 0) return fNumber;
    clicks--;
  }
  // Counted in whole numbers, a click to each, so no fraction is ever made.
  return stepEvenly(fNumber, clicks, kExactApertureFrom, kApertureScale[kApertureCount - 1], 1.0f);
}

float stepSetSeconds(float seconds, int clicks, float fastestSeconds) {
  // The times that can be set are the shutter speeds, fastest first, and then
  // these longer ones, a stop apart as the speeds are and each at its face
  // value. A time's place is found by its stops, since the short times are too
  // close together to tell apart by their difference.
  static const float kLongSeconds[] = {
      // A row of seconds, a row of minutes and a row of hours.
         2.0f,    4.0f,     8.0f,    15.0f,    30.0f, 60.0f,
       120.0f,  240.0f,   480.0f,   900.0f,  1800.0f,
      3600.0f, 7200.0f, 14400.0f, 28800.0f, 57600.0f,
  };
  const int oneSecond = kShutterCount - 1;
  const int last = oneSecond + static_cast<int>(std::size(kLongSeconds));
  int nearest = static_cast<int>(std::lround(std::log2(seconds))) + oneSecond;
  // That takes each marking for a doubling of the one before, as the shutter
  // speeds' are. A longer time is its face value, which can be less: 15 m is
  // 900 s, and ten doublings of a second are 1024 s. So the next of them is
  // the nearest where the time is nearer to it, as a ratio.
  const int after = nearest - oneSecond;  // the one after the nearest, counted among them
  if (after > 0 && nearest < last &&
      seconds * seconds > kLongSeconds[after - 1] * kLongSeconds[after]) {
    nearest++;
  }
  // The camera's fastest speed is the first of them that this camera has.
  const int first = oneSecond - fastestStep(fastestSeconds);
  int place = std::clamp(std::clamp(nearest, first, last) + clicks, first, last);
  return place <= oneSecond ? 1.0f / kShutterScale[oneSecond - place]
                            : kLongSeconds[place - oneSecond - 1];
}

float stepFastestSeconds(float seconds, int clicks) {
  // The shutter speeds are the times that can be set, up to the slowest marking.
  return std::min(stepSetSeconds(seconds, clicks, kShutterFastEndSeconds), 1.0f / kShutterScale[0]);
}

float stepThresholdSeconds(float seconds, int clicks) {
  static const float kThresholds[] = {0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 15.0f, 30.0f, 60.0f, 120.0f};
  return stepOnScale(kThresholds, std::size(kThresholds), seconds, clicks);
}

float stepExponent(float exponent, int clicks) {
  return stepEvenly(exponent, clicks, 1.0f, 2.0f, 100.0f);
}

float stepCalibration(float stops, int clicks) {
  return stepEvenly(stops, clicks, -5.0f, 5.0f, 10.0f);
}

ShutterMarking nearestShutterSpeed(float seconds, float fastestSeconds) {
  // Past the slowest marking a time is timed by hand, and given exactly. So is
  // something that is not a time at all.
  if (!(seconds * kShutterScale[0] <= 1.0f)) return {0, 0};
  float stops = -std::log2(seconds);  // faster than 1 s
  int step = nearestStep(stops, fastestStep(fastestSeconds));
  return {kShutterScale[step], static_cast<int>(std::lround((step - stops) * 3.0f))};
}

ApertureMarking nearestAperture(float stopsPastF1) {
  // The scale starts at f/1, with a marking every third of a stop.
  float thirds = 3.0f * stopsPastF1;
  int step = nearestStep(thirds, kApertureCount - 1);
  return {kApertureScale[step], static_cast<int>(std::lround(step - thirds))};
}

float onScale(Scale scale, float value, float fallback) {
  if (!std::isfinite(value)) return fallback;
  switch (scale) {
    case Scale::RatedIso:
      return stepRatedIso(value, 0);
    case Scale::Compensation:
      return stepCompensation(value, 0);
    case Scale::Aperture:
      // Below f/32 an aperture is a marking of the scale. From there up it is any
      // whole number, and is kept: f/300 must not come back as f/287.
      return value < kExactApertureFrom ? stepAperture(value, 0) : stepExactAperture(value, 0);
    case Scale::SetSeconds:
      // A time's place is found from its logarithm, which zero and less have not got.
      return value > 0.0f ? stepSetSeconds(value, 0, kShutterFastEndSeconds) : fallback;
    case Scale::FastestSeconds:
      return value > 0.0f ? stepFastestSeconds(value, 0) : fallback;
    case Scale::ThresholdSeconds:
      return stepThresholdSeconds(value, 0);
    case Scale::Exponent:
      return stepExponent(value, 0);
    case Scale::Calibration:
      return stepCalibration(value, 0);
  }
  return fallback;
}
