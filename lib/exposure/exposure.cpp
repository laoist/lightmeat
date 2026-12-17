#include "exposure.h"
#include "scales.h"

#include <cmath>

namespace {

const float kLongestSeconds = 24.0f * 60.0f * 60.0f;

// Lengthens a time past the threshold by the exponent. Passing 1 / exponent undoes it.
float correct(float seconds, float thresholdSeconds, float exponent) {
  if (seconds <= thresholdSeconds) return seconds;
  return thresholdSeconds * std::pow(seconds / thresholdSeconds, exponent);
}

}  // namespace

// The scales' markings are nominal: 1/125 is really 1/128 s, and f/5.6 really
// f/5.66. A marking the user sets is taken at face value all the same: the
// error is at most 0.14 stop, at f/1.2, too small to show on film.
Exposure expose(float ev, const Camera& camera) {
  Exposure exposure{};
  const Reciprocity& film = camera.reciprocity;
  // What the scene asks for, as fNumber squared over seconds.
  float light = std::pow(2.0f, ev - camera.compensationStops) * camera.ratedIso / 100.0f;

  if (camera.set == Set::Time) {
    exposure.correctedSeconds = camera.seconds;
    exposure.shutterDenominator = nearestShutterSpeed(camera.seconds).marking;
    exposure.meteredSeconds =
        correct(camera.seconds, film.thresholdSeconds, 1.0f / film.exponent);
    // The f-number squared is the metered time times the light, and each stop doubles it.
    ApertureMarking aperture = nearestAperture(std::log2(exposure.meteredSeconds * light));
    exposure.fNumber = aperture.fNumber;
    exposure.leftoverThirds = aperture.leftoverThirds;
    return exposure;
  }

  exposure.fNumber = camera.fNumber;
  exposure.meteredSeconds = camera.fNumber * camera.fNumber / light;
  exposure.correctedSeconds =
      correct(exposure.meteredSeconds, film.thresholdSeconds, film.exponent);
  exposure.tooLong = exposure.correctedSeconds > kLongestSeconds;
  // The camera's fastest speed is where its shutter scale ends. The times stay
  // what the scene asks for: only the speed given stops there, and the leftover says so.
  ShutterMarking speed = nearestShutterSpeed(exposure.correctedSeconds, camera.fastestSeconds);
  exposure.shutterDenominator = speed.marking;
  exposure.leftoverThirds = speed.leftoverThirds;
  return exposure;
}

// The metering tube lets in a 30 degree cone. A scene of luminance L fills it with
// pi x L x sin^2(15 deg) lux, and 2^EV = L x 100 / 12.5, the usual constant for
// reflected light. Together 2^EV = lux x 38.01, so one lux is EV 5.25. Calibration
// takes up whatever the real tube and sensor do differently, and all of what
// another tube does: behind a 45 degree one a lux is EV 4.12, 1.13 stops less.
float evFromLux(float lux, float calibrationStops) {
  return std::log2(lux) + 5.25f + calibrationStops;
}

// The limit is on the light at the sensor, so the darkest scene that is read
// follows the tube: about EV 1.2 behind the 30 degree one.
// shortcut: the floor comes from the datasheet's typical dark offset (3 counts at
// 0.0042 lux a count), not from a measurement; measure it on the real sensor.
bool tooDark(float lux) {
  return lux < 0.06f;
}
