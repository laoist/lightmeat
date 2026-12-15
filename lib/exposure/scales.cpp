#include "scales.h"

#include <algorithm>
#include <cmath>
#include <iterator>

// Aperture markings, a third of a stop apart, from f/1 to f/1024: far enough
// for a pinhole.
const float kApertureScale[] = {1.0f, 1.1f, 1.2f, 1.4f, 1.6f, 1.8f, 2.0f, 2.2f, 2.5f, 2.8f,
                                3.2f, 3.5f, 4.0f, 4.5f, 5.0f, 5.6f, 6.3f, 7.1f, 8.0f, 9.0f,
                                10.0f, 11.0f, 13.0f, 14.0f, 16.0f, 18.0f, 20.0f, 22.0f,
                                25.0f, 29.0f, 32.0f, 36.0f, 40.0f, 45.0f, 51.0f, 57.0f,
                                64.0f, 72.0f, 81.0f, 90.0f, 102.0f, 114.0f, 128.0f, 144.0f,
                                161.0f, 180.0f, 203.0f, 228.0f, 256.0f, 287.0f, 323.0f,
                                360.0f, 406.0f, 456.0f, 512.0f, 575.0f, 645.0f, 720.0f,
                                813.0f, 912.0f, 1024.0f};
const int kApertureCount = static_cast<int>(std::size(kApertureScale));

// Shutter speed markings, one stop apart.
const int kShutterScale[] = {1, 2, 4, 8, 15, 30, 60, 125, 250, 500, 1000, 2000, 4000, 8000};
const int kShutterCount = static_cast<int>(std::size(kShutterScale));

namespace {
const float kIsoScale[] = {1.0f,    1.2f,    1.6f,    2.0f,    2.5f,    3.0f,    4.0f,   5.0f,
                           6.0f,    8.0f,    10.0f,   12.0f,   16.0f,   20.0f,   25.0f,  32.0f,
                           40.0f,   50.0f,   64.0f,   80.0f,   100.0f,  125.0f,  160.0f, 200.0f,
                           250.0f,  320.0f,  400.0f,  500.0f,  640.0f,  800.0f,  1000.0f,
                           1250.0f, 1600.0f, 2000.0f, 2500.0f, 3200.0f, 4000.0f, 5000.0f,
                           6400.0f};

// Moves from the scale's value nearest to `value` by `clicks`, held within the scale.
float stepOnScale(const float* scale, int count, float value, int clicks) {
  int nearest = 0;
  for (int i = 1; i < count; i++) {
    if (std::fabs(scale[i] - value) < std::fabs(scale[nearest] - value)) nearest = i;
  }
  return scale[std::clamp(nearest + clicks, 0, count - 1)];
}
}  // namespace

float stepRatedIso(float iso, int clicks) {
  return stepOnScale(kIsoScale, std::size(kIsoScale), iso, clicks);
}

float stepCompensation(float stops, int clicks) {
  long thirds = std::lround(stops * 3.0f) + clicks;
  return std::clamp(thirds, -15L, 60L) / 3.0f;
}

float stepAperture(float fNumber, int clicks) {
  return stepOnScale(kApertureScale, kApertureCount, fNumber, clicks);
}

float stepSetSeconds(float seconds, int clicks) {
  // The times that can be set are the shutter speeds, fastest first, and then
  // these longer ones. A time's place is found by its stops, since the short
  // times are too close together to tell apart by their difference.
  static const float kLongSeconds[] = {2.0f, 4.0f, 8.0f, 15.0f, 30.0f, 60.0f};
  const int oneSecond = kShutterCount - 1;
  const int last = oneSecond + static_cast<int>(std::size(kLongSeconds));
  int nearest = static_cast<int>(std::lround(std::log2(seconds))) + oneSecond;
  int place = std::clamp(std::clamp(nearest, 0, last) + clicks, 0, last);
  return place <= oneSecond ? 1.0f / kShutterScale[oneSecond - place]
                            : kLongSeconds[place - oneSecond - 1];
}

float stepThresholdSeconds(float seconds, int clicks) {
  static const float kThresholds[] = {0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 15.0f, 30.0f, 60.0f, 120.0f};
  return stepOnScale(kThresholds, std::size(kThresholds), seconds, clicks);
}

float stepExponent(float exponent, int clicks) {
  long hundredths = std::lround(exponent * 100.0f) + clicks;
  return std::clamp(hundredths, 100L, 200L) / 100.0f;
}

float stepCalibration(float stops, int clicks) {
  long tenths = std::lround(stops * 10.0f) + clicks;
  return std::clamp(tenths, -50L, 50L) / 10.0f;
}
