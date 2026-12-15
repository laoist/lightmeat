#include "exposure.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace {

// Dial markings, one stop apart. They are nominal: 1/125 is really 1/128 s, and
// f/5.6 really f/5.66. A marking the user sets is taken at face value all the
// same: the error is under a tenth of a stop, too small to show on film.
const int kShutterScale[] = {1, 2, 4, 8, 15, 30, 60, 125, 250, 500, 1000, 2000, 4000, 8000};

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

const int kFastestShutter = static_cast<int>(std::size(kShutterScale)) - 1;
const int kSmallestAperture = static_cast<int>(std::size(kApertureScale)) - 1;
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
