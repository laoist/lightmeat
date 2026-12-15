#include "exposure.h"
#include "scales.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace {

// Dial markings, one stop apart. They are nominal: 1/125 is really 1/128 s, and
// f/5.6 really f/5.66. A marking the user sets is taken at face value all the
// same: the error is under a tenth of a stop, too small to show on film.
const int kShutterScale[] = {1, 2, 4, 8, 15, 30, 60, 125, 250, 500, 1000, 2000, 4000, 8000};

const int kFastestShutter = static_cast<int>(std::size(kShutterScale)) - 1;
const int kSmallestAperture = kApertureCount - 1;
const float kLongestSeconds = 24.0f * 60.0f * 60.0f;

// Lengthens a time past the threshold by the exponent. Passing 1 / exponent undoes it.
float correct(float seconds, float thresholdSeconds, float exponent) {
  if (seconds <= thresholdSeconds) return seconds;
  return thresholdSeconds * std::pow(seconds / thresholdSeconds, exponent);
}

// The step on a scale nearest to a position, held within the scale.
int nearestStep(float position, int lastStep) {
  return std::clamp(static_cast<int>(std::lround(position)), 0, lastStep);
}

}  // namespace

Exposure expose(float ev, const Camera& camera) {
  Exposure exposure{};
  const Reciprocity& film = camera.reciprocity;
  // What the scene asks for, as fNumber squared over seconds.
  float light = std::pow(2.0f, ev - camera.compensationStops) * camera.ratedIso / 100.0f;

  if (camera.set == Set::Time) {
    exposure.correctedSeconds = camera.seconds;
    if (camera.seconds <= 1.0f) {
      exposure.shutterDenominator =
          kShutterScale[nearestStep(-std::log2(camera.seconds), kFastestShutter)];
    }
    exposure.meteredSeconds =
        correct(camera.seconds, film.thresholdSeconds, 1.0f / film.exponent);
    float thirds = 3.0f * std::log2(exposure.meteredSeconds * light);
    int step = nearestStep(thirds, kSmallestAperture);
    exposure.fNumber = kApertureScale[step];
    exposure.leftoverThirds = static_cast<int>(std::lround(step - thirds));
    return exposure;
  }

  exposure.fNumber = camera.fNumber;
  exposure.meteredSeconds = camera.fNumber * camera.fNumber / light;
  exposure.correctedSeconds =
      correct(exposure.meteredSeconds, film.thresholdSeconds, film.exponent);
  exposure.tooLong = exposure.correctedSeconds > kLongestSeconds;
  if (exposure.correctedSeconds <= 1.0f) {
    float stops = -std::log2(exposure.correctedSeconds);
    int step = nearestStep(stops, kFastestShutter);
    exposure.shutterDenominator = kShutterScale[step];
    exposure.leftoverThirds = static_cast<int>(std::lround((step - stops) * 3.0f));
  }
  return exposure;
}

// The metering tube lets in a 45 degree cone. A scene of luminance L fills it with
// pi x L x sin^2(22.5 deg) lux, and 2^EV = L x 100 / 12.5, the usual constant for
// reflected light. Together 2^EV = lux x 17.39, so one lux is EV 4.12. Calibration
// takes up whatever the real tube and sensor do differently.
float evFromLux(float lux, float calibrationStops) {
  return std::log2(lux) + 4.12f + calibrationStops;
}

// shortcut: the floor comes from the datasheet's typical dark offset (3 counts at
// 0.0042 lux a count), not from a measurement; measure it on the real sensor.
bool tooDark(float lux) {
  return lux < 0.06f;
}
