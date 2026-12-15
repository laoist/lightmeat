#include "exposure.h"

#include <algorithm>
#include <cmath>

namespace {

// Dial markings, one stop apart. They are nominal: 1/125 is really 1/128.
const int kShutterScale[] = {1, 2, 4, 8, 15, 30, 60, 125, 250, 500, 1000, 2000, 4000, 8000};

// Aperture markings, a third of a stop apart, from f/1 to f/64.
const float kApertureScale[] = {1.0f, 1.1f, 1.2f, 1.4f, 1.6f, 1.8f, 2.0f, 2.2f, 2.5f, 2.8f,
                                3.2f, 3.5f, 4.0f, 4.5f, 5.0f, 5.6f, 6.3f, 7.1f, 8.0f, 9.0f,
                                10,   11,   13,   14,   16,   18,   20,   22,   25,   29,
                                32,   36,   40,   45,   51,   57,   64};

}  // namespace

Exposure expose(float ev, const Camera& camera) {
  Exposure exposure{};
  // What the scene asks for, as fNumber squared over seconds.
  float light = std::pow(2.0f, ev - camera.compensationStops) * camera.ratedIso / 100.0f;

  if (camera.set == Set::Time) {
    exposure.correctedSeconds = camera.seconds;
    exposure.meteredSeconds =
        camera.seconds > camera.film.thresholdSeconds
            ? camera.film.thresholdSeconds *
                  std::pow(camera.seconds / camera.film.thresholdSeconds,
                           1.0f / camera.film.exponent)
            : camera.seconds;
    float thirds = 3 * std::log2(exposure.meteredSeconds * light);
    int index = std::clamp(static_cast<int>(std::lround(thirds)), 0, 36);
    exposure.fNumber = kApertureScale[index];
    exposure.leftoverThirds = static_cast<int>(std::lround(index - thirds));
    return exposure;
  }

  exposure.fNumber = camera.fNumber;
  exposure.meteredSeconds = camera.fNumber * camera.fNumber / light;
  exposure.correctedSeconds =
      exposure.meteredSeconds > camera.film.thresholdSeconds
          ? camera.film.thresholdSeconds *
                std::pow(exposure.meteredSeconds / camera.film.thresholdSeconds,
                         camera.film.exponent)
          : exposure.meteredSeconds;
  exposure.tooLong = exposure.correctedSeconds > 24.0f * 60 * 60;
  if (camera.kind == Kind::Lens && exposure.correctedSeconds <= 1.0f) {
    float stops = -std::log2(exposure.correctedSeconds);
    int index = std::min(static_cast<int>(std::lround(stops)), 13);
    exposure.shutterDenominator = kShutterScale[index];
    exposure.leftoverThirds = static_cast<int>(std::lround((index - stops) * 3));
  }
  return exposure;
}
