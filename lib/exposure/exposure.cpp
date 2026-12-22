// SPDX-License-Identifier: GPL-3.0-or-later

#include "exposure.h"
#include "scales.h"

#include <cmath>

namespace {

const float kLongestSeconds = 24.0f * 60.0f * 60.0f;

// A film's curve is drawn on paper ruled in log time both ways, metered time
// across and corrected time up (docs/adr/0007). Below the threshold it is the
// line of no correction. From there it is a run of straight stretches, each
// from one of the film's points to the next, and the last carries on past the
// last point. A film with one point has the one stretch, from its threshold,
// at its exponent.

// The stretch a time is on: the point it starts from, and how steeply it climbs.
struct Stretch {
  ReciprocityPoint from;
  float slope;
};

// `time` says which of a point's two times `seconds` is: the stretch is found
// from a metered time to correct it, and from a corrected time to undo that.
Stretch stretchAt(const Reciprocity& film, float seconds, float ReciprocityPoint::* time) {
  if (film.pointCount == 0) {
    return {{film.thresholdSeconds, film.thresholdSeconds}, film.exponent};
  }
  const ReciprocityPoint* points = film.points;
  int last = film.pointCount - 1;
  int from = 0;
  while (from < last && seconds >= points[from + 1].*time) from++;
  // A time at a point starts a stretch there, so it is given that point's
  // figure as it is typed. From the last point on there is no next one to
  // climb to, and the slope is the last stretch's.
  const ReciprocityPoint& low = points[from < last ? from : last - 1];
  const ReciprocityPoint& high = points[from < last ? from + 1 : last];
  return {points[from], std::log(high.correctedSeconds / low.correctedSeconds) /
                            std::log(high.meteredSeconds / low.meteredSeconds)};
}

// A film with one point and an exponent of 1 is corrected at no length. It is
// said outright: threshold x (seconds / threshold) is not always the same
// seconds in a float's arithmetic, and a time a digit longer would be marked
// as lengthened.
bool uncorrected(const Reciprocity& film) {
  return film.pointCount == 0 && film.exponent == 1.0f;
}

// The corrected time for a metered time.
float correct(const Reciprocity& film, float meteredSeconds) {
  if (uncorrected(film) || meteredSeconds < film.thresholdSeconds) return meteredSeconds;
  Stretch stretch = stretchAt(film, meteredSeconds, &ReciprocityPoint::meteredSeconds);
  const ReciprocityPoint& from = stretch.from;
  return from.correctedSeconds * std::pow(meteredSeconds / from.meteredSeconds, stretch.slope);
}

// The metered time that a corrected time is the correction of.
float uncorrect(const Reciprocity& film, float correctedSeconds) {
  if (uncorrected(film) || correctedSeconds < film.thresholdSeconds) return correctedSeconds;
  Stretch stretch = stretchAt(film, correctedSeconds, &ReciprocityPoint::correctedSeconds);
  const ReciprocityPoint& from = stretch.from;
  // At a maker's step the curve jumps, and no metered time gives a time
  // between the step's foot and its top. Such a time is taken as the step's
  // own metered time: the aperture is then the one for the step, and the film
  // gets more than was metered, by up to the step, and never less.
  if (correctedSeconds < from.correctedSeconds) return from.meteredSeconds;
  return from.meteredSeconds *
         std::pow(correctedSeconds / from.correctedSeconds, 1.0f / stretch.slope);
}

// Whether a metered time is past the end of the film's figures, which is its
// last point: its threshold, for a film with one. A time at the end is its
// maker's.
bool pastFigures(const Reciprocity& film, float meteredSeconds) {
  float end = film.pointCount > 0 ? film.points[film.pointCount - 1].meteredSeconds
                                  : film.thresholdSeconds;
  return film.figuresEnd && meteredSeconds > end;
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
    exposure.meteredSeconds = uncorrect(film, camera.seconds);
    exposure.inDoubt = pastFigures(film, exposure.meteredSeconds);
    // The f-number squared is the metered time times the light, and each stop doubles it.
    ApertureMarking aperture = nearestAperture(std::log2(exposure.meteredSeconds * light));
    exposure.fNumber = aperture.fNumber;
    exposure.leftoverThirds = aperture.leftoverThirds;
    return exposure;
  }

  exposure.fNumber = camera.fNumber;
  exposure.meteredSeconds = camera.fNumber * camera.fNumber / light;
  exposure.correctedSeconds = correct(film, exposure.meteredSeconds);
  exposure.inDoubt = pastFigures(film, exposure.meteredSeconds);
  exposure.tooLong = exposure.correctedSeconds > kLongestSeconds;
  // The camera's fastest speed is where its shutter scale ends. The times stay
  // what the scene asks for: only the speed given stops there, and the leftover says so.
  ShutterMarking speed = nearestShutterSpeed(exposure.correctedSeconds, camera.fastestSeconds);
  exposure.shutterDenominator = speed.marking;
  exposure.leftoverThirds = speed.leftoverThirds;
  // That is of time. The leftover is exposure, which is the same until the film
  // is corrected, at the time asked for or at the speed given: there it is by
  // what the speed is worth to the film. The speeds are whole stops from a
  // second: 1/125 is really 1/128 s.
  if (speed.marking != 0) {
    float given = std::exp2(-std::round(std::log2(static_cast<float>(speed.marking))));
    float worth = uncorrect(film, given);
    if (worth != given || exposure.correctedSeconds != exposure.meteredSeconds) {
      exposure.leftoverThirds =
          static_cast<int>(std::lround(3.0f * std::log2(exposure.meteredSeconds / worth)));
    }
  }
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
