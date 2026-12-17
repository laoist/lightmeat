// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
// The scales values sit on (see docs/spec-v1.md), and everything that depends
// on where a scale's markings are: stepping a value along it as the knob
// turns, moving a value the sums give to its nearest marking, and putting a stored
// number back on it. The markings themselves are not visible from outside.

// The fast end of the shutter scale. A camera's shutter can stop short of it,
// at the camera's fastest speed, which is then the end for that camera: its
// set time stops there, and so does a result.
extern const float kShutterFastEndSeconds;

// Each step function moves a value by a number of clicks and stops at the ends.
float stepRatedIso(float iso, int clicks);
float stepCompensation(float stops, int clicks);  // a click is a third of a stop
float stepAperture(float fNumber, int clicks);
// An exact aperture: a whole f-number from f/32 to f/1024, a click to each,
// starting from the aperture as it is. Below f/32 there are only the scale's
// markings: a turn on from one goes to f/32, and a turn back does nothing.
float stepExactAperture(float fNumber, int clicks);
// A click on is the next longer time. With no clicks, a time faster than the
// camera's fastest speed is brought to it. The fastest speed is always asked
// for, so that no set time is stepped without one: kShutterFastEndSeconds is
// the whole scale.
float stepSetSeconds(float seconds, int clicks, float fastestSeconds);
// A camera's fastest speed: the shutter speeds and no other time, turning as a set time does.
float stepFastestSeconds(float seconds, int clicks);

// A custom film's reciprocity correction. Its box speed steps like a rated ISO.
float stepThresholdSeconds(float seconds, int clicks);
float stepExponent(float exponent, int clicks);  // a click is 0.01

float stepCalibration(float stops, int clicks);  // a click is a tenth of a stop

// A value the sums give, moved to the nearest marking on its scale, with the leftover:
// the exposure still owed, in thirds of a stop, positive when the marking gives
// too little. A value off the end of a scale gets the end.
struct ShutterMarking {
  int marking;  // the x of 1/x s, or 0 for a time over a second: timed by hand, it has no marking
  int leftoverThirds;
};
// A time shorter than the camera's fastest speed gets that speed, as a time
// off the end of the scale gets the end.
ShutterMarking nearestShutterSpeed(float seconds, float fastestSeconds = kShutterFastEndSeconds);

struct ApertureMarking {
  float fNumber;
  int leftoverThirds;
};
// The aperture is given as stops smaller than f/1: f/16 is 8, since each stop
// doubles the f-number squared.
ApertureMarking nearestAperture(float stopsPastF1);

// A number from elsewhere put on its scale: a stored one, or a result's time
// that is to be the set time. One off the scale goes to its nearest end.
// One that is no number at all, or a time of zero or less that is to be a set
// time or a fastest speed, gets the fallback.
// A custom film's box speed is on the rated ISO's scale.
// An aperture is a camera's: a marking of the scale below f/32, and from there up
// any whole number, which is kept as it is.
enum class Scale {
  RatedIso,
  Compensation,
  Aperture,
  SetSeconds,
  FastestSeconds,
  ThresholdSeconds,
  Exponent,
  Calibration,
};
float onScale(Scale scale, float value, float fallback);
