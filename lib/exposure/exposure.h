#pragma once

// The exposure sums: no hardware in here, so it is tested on a computer.
// Vocabulary follows GLOSSARY.md.

// One of a film's figures: a metered time, and the corrected time for it.
struct ReciprocityPoint {
  float meteredSeconds;
  float correctedSeconds;
};

// A film's reciprocity correction (docs/adr/0007): a list of points, and an
// exponent for times past the last of them. Between two points the corrected
// time follows a straight line in log time, and below the first nothing is
// corrected.
//
// A film with one point is written without a list: the point is its
// threshold, uncorrected, and the exponent is all there is beyond it. That is
// a custom film, whose two numbers are the user's to turn, and a film whose
// maker publishes an exponent. A film with more points has them as a table,
// which lib/films holds and nothing but these sums reads; past its last point
// it carries on at the slope of its last stretch, and its exponent is not
// used. It is made by one of the three functions below, which keep these
// fields in step.
struct Reciprocity {
  float thresholdSeconds;  // the first point's metered time: nothing is corrected below this
  // For a film with one point: the corrected time is
  // threshold x (metered / threshold) ^ exponent, so 1 means no correction.
  float exponent;
  // The table of a film with more than one point, shortest time first, the
  // first of them at the threshold. The first is a time that needs no
  // correction, or, for a maker that gives a step, the first corrected figure:
  // the step is there.
  const ReciprocityPoint* points = nullptr;
  int pointCount = 0;
  // Whether its maker's figures end at its last point. Past there the meter
  // cannot stand behind the time.
  bool figuresEnd = false;
};

// A film whose maker publishes a table: its points, where its figures end.
template <int count>
constexpr Reciprocity table(const ReciprocityPoint (&points)[count]) {
  static_assert(count >= 2, "a table is two points at least: the last stretch carries on");
  return {points[0].meteredSeconds, 1.0f, points, count, true};
}

// A film with a threshold and an exponent, and no end to them: a custom film,
// and a film whose maker publishes its exponent with no upper limit.
constexpr Reciprocity formula(float thresholdSeconds, float exponent) {
  return {thresholdSeconds, exponent, nullptr, 0, false};
}

// A film whose maker says only how far no correction is needed. It is not
// corrected at any length, and its figures end at that time.
constexpr Reciprocity noFigures(float uncorrectedToSeconds) {
  return {uncorrectedToSeconds, 1.0f, nullptr, 0, true};
}

enum class Set { Aperture, Time };  // which one the user chose; the meter gives the other

struct Camera {
  Set set;
  float fNumber;            // when the aperture is set
  float seconds;            // when the time is set: real time on the shutter
  float fastestSeconds;     // its fastest shutter speed: a result is never a shorter time
  float ratedIso;
  float compensationStops;  // positive means more exposure
  Reciprocity reciprocity;  // of the loaded film
};

struct Exposure {
  float fNumber;           // aperture to use
  int shutterDenominator;  // 1/x s on the shutter scale; 0 when the time is exact
  int leftoverThirds;      // exposure still owed after snapping, in thirds of a stop
  float meteredSeconds;
  float correctedSeconds;
  bool tooLong;            // corrected time is over 24 hours
  bool inDoubt;            // metered time is past the end of the film's figures
};

Exposure expose(float ev, const Camera& camera);

// The EV of a reading, from the light on the sensor behind the metering tube.
float evFromLux(float lux, float calibrationStops);

// Whether the light on the sensor is too little to read reliably.
bool tooDark(float lux);
