// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cmath>

#include "scales.h"

// The values here are the scales as docs/spec-v1.md gives them.

void setUp(void) {}
void tearDown(void) {}

void test_rated_iso_steps_in_thirds_from_1_to_6400(void) {
  TEST_ASSERT_EQUAL_FLOAT(500.0f, stepRatedIso(400.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(320.0f, stepRatedIso(400.0f, -1));
  TEST_ASSERT_EQUAL_FLOAT(200.0f, stepRatedIso(100.0f, 3));
  TEST_ASSERT_EQUAL_FLOAT(1.2f, stepRatedIso(1.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, stepRatedIso(1.0f, -1));
  TEST_ASSERT_EQUAL_FLOAT(6400.0f, stepRatedIso(5000.0f, 4));
}

void test_compensation_steps_in_thirds_from_minus_5_to_plus_20(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.333f, stepCompensation(0.0f, 1));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.667f, stepCompensation(3.0f, -1));
  TEST_ASSERT_EQUAL_FLOAT(20.0f, stepCompensation(19.667f, 2));
  TEST_ASSERT_EQUAL_FLOAT(-5.0f, stepCompensation(-5.0f, -1));
  // Three single clicks make exactly one stop, with nothing lost to rounding.
  TEST_ASSERT_EQUAL_FLOAT(1.0f, stepCompensation(stepCompensation(stepCompensation(0.0f, 1), 1), 1));
}

void test_aperture_steps_in_thirds_from_f1_to_f1024(void) {
  TEST_ASSERT_EQUAL_FLOAT(18.0f, stepAperture(16.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(5.6f, stepAperture(8.0f, -3));
  TEST_ASSERT_EQUAL_FLOAT(72.0f, stepAperture(64.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(1024.0f, stepAperture(912.0f, 2));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, stepAperture(1.0f, -1));
}

// An exact aperture is a whole f-number from f/32 to f/1024, one to a click
// (docs/spec-v1.md, "Cameras"). The scale's marking nearest f/300 is f/287,
// and 287 + 13 is 300; the one nearest f/225 is f/228, and 228 - 3 is 225. It
// stops at f/32 and at f/1024.
void test_an_exact_aperture_steps_in_whole_numbers_from_f32_to_f1024(void) {
  TEST_ASSERT_EQUAL_FLOAT(300.0f, stepExactAperture(287.0f, 13));
  TEST_ASSERT_EQUAL_FLOAT(225.0f, stepExactAperture(228.0f, -3));
  TEST_ASSERT_EQUAL_FLOAT(33.0f, stepExactAperture(32.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(32.0f, stepExactAperture(32.0f, -1));
  TEST_ASSERT_EQUAL_FLOAT(32.0f, stepExactAperture(40.0f, -20));
  TEST_ASSERT_EQUAL_FLOAT(1023.0f, stepExactAperture(1024.0f, -1));
  TEST_ASSERT_EQUAL_FLOAT(1024.0f, stepExactAperture(1024.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(1024.0f, stepExactAperture(1000.0f, 50));

  // Every one of them is the whole number itself and nothing near it: clicked
  // through one at a time from f/32 and back, each is compared exactly, with
  // no tolerance.
  float fNumber = 32.0f;
  for (int whole = 33; whole <= 1024; whole++) {
    fNumber = stepExactAperture(fNumber, 1);
    TEST_ASSERT_TRUE_MESSAGE(fNumber == static_cast<float>(whole), "going up");
  }
  for (int whole = 1023; whole >= 32; whole--) {
    fNumber = stepExactAperture(fNumber, -1);
    TEST_ASSERT_TRUE_MESSAGE(fNumber == static_cast<float>(whole), "coming down");
  }
}

// Below f/32 there are only the scale's markings, and the step to an exact
// aperture makes no other: no camera has f/2.3 or f/5.7. A turn back from one
// of them does nothing. A turn on goes to f/32: the first click reaches it
// and any more go on from it, so three clicks at once are the same as three
// clicks, f/34.
void test_from_below_f32_a_turn_on_goes_to_f32_and_a_turn_back_does_nothing(void) {
  TEST_ASSERT_EQUAL_FLOAT(8.0f, stepExactAperture(8.0f, 0));
  TEST_ASSERT_EQUAL_FLOAT(8.0f, stepExactAperture(8.0f, -1));
  TEST_ASSERT_EQUAL_FLOAT(5.6f, stepExactAperture(5.6f, -4));
  TEST_ASSERT_EQUAL_FLOAT(32.0f, stepExactAperture(8.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(32.0f, stepExactAperture(29.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(34.0f, stepExactAperture(8.0f, 3));
  TEST_ASSERT_EQUAL_FLOAT(34.0f, stepExactAperture(stepExactAperture(8.0f, 1), 2));
}

// A fastest speed is always asked for. Here it is the fast end of the scale,
// which is a camera with every shutter speed.
void test_a_set_time_steps_along_the_shutter_speeds_and_on_through_the_seconds(void) {
  const float wholeScale = kShutterFastEndSeconds;
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 60.0f, stepSetSeconds(1.0f / 125.0f, 1, wholeScale));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 250.0f, stepSetSeconds(1.0f / 125.0f, -1, wholeScale));
  TEST_ASSERT_EQUAL_FLOAT(2.0f, stepSetSeconds(1.0f, 1, wholeScale));
  TEST_ASSERT_EQUAL_FLOAT(15.0f, stepSetSeconds(8.0f, 1, wholeScale));
  TEST_ASSERT_EQUAL_FLOAT(60.0f, stepSetSeconds(15.0f, 2, wholeScale));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, stepSetSeconds(1.0f / 8000.0f, -1, wholeScale));
}

// After 60 s the times that can be set go on in full stops, as 8 s goes to
// 15 s: 2, 4, 8, 15 and 30 minutes, then 1, 2, 4, 8 and 16 hours
// (docs/spec-v1.md, "Cameras"). Each is its face value. A minute is 60 s, so
// the minutes are 120, 240, 480, 900 and 1800 s, and an hour is 3600 s, so the
// hours are 3600, 7200, 14 400, 28 800 and 57 600 s. The clicks are counted,
// since a click to a marking is what is tested. The scale stops at 16 h, and
// turning back retraces it to 60 s.
void test_a_set_time_steps_on_from_60_seconds_to_16_hours_and_stops_there(void) {
  const float wholeScale = kShutterFastEndSeconds;
  const float past60Seconds[] = {120.0f,  240.0f,  480.0f,   900.0f,   1800.0f,
                                 3600.0f, 7200.0f, 14400.0f, 28800.0f, 57600.0f};
  float seconds = 60.0f;
  for (float next : past60Seconds) {
    seconds = stepSetSeconds(seconds, 1, wholeScale);
    TEST_ASSERT_EQUAL_FLOAT(next, seconds);
  }
  TEST_ASSERT_EQUAL_FLOAT(57600.0f, stepSetSeconds(seconds, 1, wholeScale));
  TEST_ASSERT_EQUAL_FLOAT(57600.0f, stepSetSeconds(seconds, 5, wholeScale));

  for (int i = 8; i >= 0; i--) {
    seconds = stepSetSeconds(seconds, -1, wholeScale);
    TEST_ASSERT_EQUAL_FLOAT(past60Seconds[i], seconds);
  }
  TEST_ASSERT_EQUAL_FLOAT(60.0f, stepSetSeconds(seconds, -1, wholeScale));
  // Ten clicks at once are the same as ten clicks.
  TEST_ASSERT_EQUAL_FLOAT(57600.0f, stepSetSeconds(60.0f, 10, wholeScale));
  TEST_ASSERT_EQUAL_FLOAT(60.0f, stepSetSeconds(57600.0f, -10, wholeScale));
}

// A camera's fastest speed is one of the shutter speeds, from 1 s to 1/8000 s,
// and nothing else: not the longer times that can be set. It turns the way a
// set time does, so a click on is the next longer time.
void test_a_cameras_fastest_speed_steps_along_the_shutter_speeds_and_no_further(void) {
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 4000.0f, stepFastestSeconds(1.0f / 8000.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, stepFastestSeconds(1.0f / 8000.0f, 4));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 1000.0f, stepFastestSeconds(1.0f / 500.0f, -1));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, stepFastestSeconds(1.0f / 2.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, stepFastestSeconds(1.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, stepFastestSeconds(1.0f / 8000.0f, -1));
}

// A set time cannot be turned past its camera's fastest speed, here 1/500.
// With no clicks a time is only put in its place, so one that is faster than
// the camera's fastest speed is brought to it, and any other is left alone.
// A camera whose fastest speed is 1 s still has the longer times, all sixteen
// of them: six of seconds, five of minutes and five of hours, to 16 h.
void test_a_set_time_stops_at_the_cameras_fastest_speed(void) {
  const float fastest = 1.0f / 500.0f;
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, stepSetSeconds(1.0f / 250.0f, -1, fastest));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, stepSetSeconds(1.0f / 500.0f, -1, fastest));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, stepSetSeconds(1.0f / 125.0f, -5, fastest));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 250.0f, stepSetSeconds(1.0f / 500.0f, 1, fastest));

  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, stepSetSeconds(1.0f / 4000.0f, 0, fastest));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 60.0f, stepSetSeconds(1.0f / 60.0f, 0, fastest));
  TEST_ASSERT_EQUAL_FLOAT(30.0f, stepSetSeconds(30.0f, 0, fastest));

  TEST_ASSERT_EQUAL_FLOAT(1.0f, stepSetSeconds(2.0f, -3, 1.0f));
  TEST_ASSERT_EQUAL_FLOAT(57600.0f, stepSetSeconds(1.0f, 16, 1.0f));
}

void test_a_custom_films_threshold_and_exponent_step_within_their_limits(void) {
  TEST_ASSERT_EQUAL_FLOAT(2.0f, stepThresholdSeconds(1.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(15.0f, stepThresholdSeconds(8.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(0.5f, stepThresholdSeconds(1.0f, -2));
  TEST_ASSERT_EQUAL_FLOAT(120.0f, stepThresholdSeconds(60.0f, 2));

  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.32f, stepExponent(1.31f, 1));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.21f, stepExponent(1.31f, -10));
  TEST_ASSERT_EQUAL_FLOAT(2.0f, stepExponent(1.99f, 2));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, stepExponent(1.0f, -1));
}

// The shutter scale's markings are nominal: "125" is 1/128 s, seven stops from
// 1 s. A time a third of a stop longer, 1/102 s, is still nearest to 1/125,
// which then gives a third of a stop too little: the spec's "1/125 +0.3".
void test_an_exact_time_is_moved_to_the_nearest_shutter_speed_with_its_leftover(void) {
  ShutterMarking onTheMark = nearestShutterSpeed(1.0f / 128.0f);
  TEST_ASSERT_EQUAL(125, onTheMark.marking);
  TEST_ASSERT_EQUAL(0, onTheMark.leftoverThirds);

  ShutterMarking aThirdLonger = nearestShutterSpeed(1.0f / 101.6f);
  TEST_ASSERT_EQUAL(125, aThirdLonger.marking);
  TEST_ASSERT_EQUAL(1, aThirdLonger.leftoverThirds);

  // 1/8000 is really 1/8192 s. Two stops faster than that, 1/32768 s, is off
  // the end: the meter gives 1/8000, which is six thirds too much.
  ShutterMarking offTheEnd = nearestShutterSpeed(1.0f / 32768.0f);
  TEST_ASSERT_EQUAL(8000, offTheEnd.marking);
  TEST_ASSERT_EQUAL(-6, offTheEnd.leftoverThirds);
}

// A camera's shutter may stop short of the scale's end, and then a result
// stops at the camera's fastest speed. The scale's speeds are a stop apart:
// 1/500 is really 1/512 s, nine stops from 1 s, and 1/8000 is 1/8192 s,
// thirteen. So for a camera whose fastest speed is 1/500, a time of 1/8192 s
// is four stops off the end: the meter gives 1/500, which is twelve thirds too
// much. A time of 1/512 s is that camera's fastest speed itself, with nothing owed.
void test_a_time_faster_than_the_cameras_fastest_speed_stops_there_with_its_leftover(void) {
  ShutterMarking stopped = nearestShutterSpeed(1.0f / 8192.0f, 1.0f / 500.0f);
  TEST_ASSERT_EQUAL(500, stopped.marking);
  TEST_ASSERT_EQUAL(-12, stopped.leftoverThirds);

  ShutterMarking atItsFastest = nearestShutterSpeed(1.0f / 512.0f, 1.0f / 500.0f);
  TEST_ASSERT_EQUAL(500, atItsFastest.marking);
  TEST_ASSERT_EQUAL(0, atItsFastest.leftoverThirds);

  // 1/128 s is two stops slower than that, and is 1/125 as it always was.
  ShutterMarking slower = nearestShutterSpeed(1.0f / 128.0f, 1.0f / 500.0f);
  TEST_ASSERT_EQUAL(125, slower.marking);
  TEST_ASSERT_EQUAL(0, slower.leftoverThirds);

  // A camera whose fastest speed is 1 s: 1/4 s is two stops off its end, six
  // thirds too much at 1 s. A time over a second is exact all the same.
  ShutterMarking atOneSecond = nearestShutterSpeed(0.25f, 1.0f);
  TEST_ASSERT_EQUAL(1, atOneSecond.marking);
  TEST_ASSERT_EQUAL(-6, atOneSecond.leftoverThirds);
  TEST_ASSERT_EQUAL(0, nearestShutterSpeed(2.0f, 1.0f).marking);
  TEST_ASSERT_EQUAL(0, nearestShutterSpeed(2.0f, 1.0f).leftoverThirds);

  // The fast end of the scale is 1/8000, and a camera that reaches it stops nothing.
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, kShutterFastEndSeconds);
  TEST_ASSERT_EQUAL(4000, nearestShutterSpeed(1.0f / 4096.0f, kShutterFastEndSeconds).marking);
}

// A fastest speed that is no speed at all, as a camera has that was never
// given one, stops nothing: the scale ends at 1/8000 as it does for a new
// meter's cameras. 1/128 s is 1/125, 1/32768 s is two stops off the end of the
// scale, and a set time of 1/125 turns back to 1/250.
void test_a_fastest_speed_that_is_no_speed_stops_nothing(void) {
  const float noSpeeds[] = {0.0f, -1.0f, NAN, INFINITY};
  for (float noSpeed : noSpeeds) {
    TEST_ASSERT_EQUAL(125, nearestShutterSpeed(1.0f / 128.0f, noSpeed).marking);
    TEST_ASSERT_EQUAL(8000, nearestShutterSpeed(1.0f / 32768.0f, noSpeed).marking);
    TEST_ASSERT_EQUAL(-6, nearestShutterSpeed(1.0f / 32768.0f, noSpeed).leftoverThirds);
    TEST_ASSERT_EQUAL_FLOAT(1.0f / 250.0f, stepSetSeconds(1.0f / 125.0f, -1, noSpeed));
  }
}

// The times that can be set are the shutter speeds from 1/8000 s to 1 s, then
// 2, 4, 8, 15, 30 and 60 s, and on to 16 h. Those over a second are timed by
// hand: they have no marking on the shutter scale, and neither has any other
// time over a second.
void test_a_set_time_says_which_shutter_marking_it_is_and_a_longer_time_has_none(void) {
  TEST_ASSERT_EQUAL(8000, nearestShutterSpeed(1.0f / 8000.0f).marking);
  TEST_ASSERT_EQUAL(125, nearestShutterSpeed(1.0f / 125.0f).marking);
  TEST_ASSERT_EQUAL(15, nearestShutterSpeed(1.0f / 15.0f).marking);
  TEST_ASSERT_EQUAL(1, nearestShutterSpeed(1.0f).marking);
  // A set time is its marking at face value: 1/125 s is a thirtieth of a stop
  // from the 1/128 s the marking stands for, which is no leftover at all.
  TEST_ASSERT_EQUAL(0, nearestShutterSpeed(1.0f / 125.0f).leftoverThirds);

  const float handTimed[] = {2.0f, 15.0f, 60.0f, 37.8f, 900.0f, 57600.0f};
  for (float seconds : handTimed) {
    TEST_ASSERT_EQUAL(0, nearestShutterSpeed(seconds).marking);
    TEST_ASSERT_EQUAL(0, nearestShutterSpeed(seconds).leftoverThirds);
  }
}

// A time from elsewhere, such as a result's, is put on the nearest time that
// can be set (docs/spec-v1.md, "Screen and controls"). Over a second each is
// its face value, and the nearest is the one fewest stops away, which is the
// one the time is nearer to as a ratio:
//
//   240 s, 4 m, is a marking, and stays.
//   350 s is 350 / 240 = 1.46 times 4 m, and 8 m is 480 / 350 = 1.37 times it: 8 m.
//   300 s is 300 / 240 = 1.25 times 4 m, and 8 m is 480 / 300 = 1.60 times it: 4 m.
//   24 m, 1440 s, is 1.60 times 15 m, and 30 m is 1.25 times it: 30 m.
//   1 h 30 m, 5400 s, is 1.50 times 1 h, and 2 h is 1.33 times it: 2 h.
//   22 s is 22 / 15 = 1.47 times 15 s, and 30 s is 30 / 22 = 1.36 times it: 30 s.
//   20 s is 1.33 times 15 s, and 30 s is 1.50 times it: 15 s.
//   90 s is 1.50 times 60 s, and 2 m is 1.33 times it: 2 m.
//
// Past 16 h there is no marking, so 20 h, 72 000 s, and 24 h, 86 400 s, both
// go to 16 h.
//
// Under a second a time is put where a result's is shown, so that a result of
// "1/60" becomes a set time of 1/60. The shutter speeds' markings are nominal:
// 1/60 is really 1/64 s and 1/125 is 1/128 s. 1/88 s is 88 / 64 = 1.38 times
// as fast as 1/64 s, and 1/128 s is 128 / 88 = 1.45 times as fast as it: 1/60.
void test_a_time_is_put_on_the_nearest_time_that_can_be_set(void) {
  const float kFallback = 3.0f;
  const struct {
    float seconds, nearest;
  } each[] = {
      {  240.0f,   240.0f},
      {  350.0f,   480.0f},
      {  300.0f,   240.0f},
      { 1440.0f,  1800.0f},
      { 5400.0f,  7200.0f},
      {   22.0f,    30.0f},
      {   20.0f,    15.0f},
      {   90.0f,   120.0f},
      {72000.0f, 57600.0f},
      {86400.0f, 57600.0f},
  };
  for (const auto& one : each) {
    TEST_ASSERT_EQUAL_FLOAT(one.nearest, onScale(Scale::SetSeconds, one.seconds, kFallback));
  }
  TEST_ASSERT_EQUAL(60, nearestShutterSpeed(1.0f / 88.0f).marking);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 60.0f, onScale(Scale::SetSeconds, 1.0f / 88.0f, kFallback));
}

// An aperture is given as stops smaller than f/1. Each stop doubles the
// f-number squared, so f/16 is 8 stops (16 squared is 2^8) and the markings a
// third of a stop either side of it are f/14 and f/18. f/5.5 squared is 30.25,
// which is 4.92 stops: nearest the 15th third, 5 stops, marked f/5.6.
void test_a_results_aperture_is_moved_to_the_nearest_third_of_a_stop_with_its_leftover(void) {
  TEST_ASSERT_EQUAL_FLOAT(16.0f, nearestAperture(8.0f).fNumber);
  TEST_ASSERT_EQUAL_FLOAT(18.0f, nearestAperture(8.0f + 1.0f / 3.0f).fNumber);
  TEST_ASSERT_EQUAL_FLOAT(14.0f, nearestAperture(8.0f - 1.0f / 3.0f).fNumber);
  TEST_ASSERT_EQUAL_FLOAT(5.6f, nearestAperture(4.92f).fNumber);
  TEST_ASSERT_EQUAL(0, nearestAperture(8.0f + 1.0f / 3.0f).leftoverThirds);

  // f/2048 is 22 stops, two past the end at f/1024: that gives six thirds too
  // much. f/0.5 is two stops before the start: f/1 gives six thirds too little.
  ApertureMarking tooSmall = nearestAperture(22.0f);
  TEST_ASSERT_EQUAL_FLOAT(1024.0f, tooSmall.fNumber);
  TEST_ASSERT_EQUAL(-6, tooSmall.leftoverThirds);
  ApertureMarking tooWide = nearestAperture(-2.0f);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, tooWide.fNumber);
  TEST_ASSERT_EQUAL(6, tooWide.leftoverThirds);
}

// What the meter stored is not trusted when it wakes (docs/spec-v1.md, "Power
// and memory"): a number off its scale goes to the nearest end, and something
// that is not a finite number gets the fallback, which is a new meter's value.
// The ends are the spec's.
void test_a_stored_number_is_put_on_its_scale_or_given_its_fallback(void) {
  struct {
    Scale scale;
    float zero, farBelow, farAbove;  // what 0, -1e30 and 1e30 become
  } const kinds[] = {
      {Scale::RatedIso,         1.0f,  1.0f, 6400.0f},
      {Scale::Compensation,     0.0f, -5.0f,   20.0f},
      {Scale::Aperture,         1.0f,  1.0f, 1024.0f},
      {Scale::ThresholdSeconds, 0.5f,  0.5f,  120.0f},
      {Scale::Exponent,         1.0f,  1.0f,    2.0f},
      {Scale::Calibration,      0.0f, -5.0f,    5.0f},
  };
  const float kFallback = 3.0f;
  for (const auto& kind : kinds) {
    TEST_ASSERT_EQUAL_FLOAT(kind.zero, onScale(kind.scale, 0.0f, kFallback));
    TEST_ASSERT_EQUAL_FLOAT(kind.farBelow, onScale(kind.scale, -1e30f, kFallback));
    TEST_ASSERT_EQUAL_FLOAT(kind.farAbove, onScale(kind.scale, 1e30f, kFallback));
    TEST_ASSERT_EQUAL_FLOAT(kFallback, onScale(kind.scale, NAN, kFallback));
    TEST_ASSERT_EQUAL_FLOAT(kFallback, onScale(kind.scale, INFINITY, kFallback));
  }

  // A set time of zero or less cannot be placed, so it gets the fallback too.
  TEST_ASSERT_EQUAL_FLOAT(kFallback, onScale(Scale::SetSeconds, 0.0f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(kFallback, onScale(Scale::SetSeconds, -1.0f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(kFallback, onScale(Scale::SetSeconds, NAN, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, onScale(Scale::SetSeconds, 1e-30f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(57600.0f, onScale(Scale::SetSeconds, 1e30f, kFallback));

  // A camera's fastest speed is a time as well, and its scale is the shutter
  // speeds: it ends at 1 s, where a set time goes on to 16 h.
  TEST_ASSERT_EQUAL_FLOAT(kFallback, onScale(Scale::FastestSeconds, 0.0f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(kFallback, onScale(Scale::FastestSeconds, -1.0f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(kFallback, onScale(Scale::FastestSeconds, NAN, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(kFallback, onScale(Scale::FastestSeconds, INFINITY, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, onScale(Scale::FastestSeconds, 1e-30f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, onScale(Scale::FastestSeconds, 1e30f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, onScale(Scale::FastestSeconds, 60.0f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, onScale(Scale::FastestSeconds, 1.0f / 500.0f, kFallback));

  // A camera's aperture is one of the scale's markings below f/32, and any
  // whole number from f/32 to f/1024. A stored one that is such a whole number
  // is kept exactly, and not moved to the scale's nearest marking: f/300 is
  // not f/287.
  const float exact[] = {32.0f, 33.0f, 225.0f, 300.0f, 1023.0f, 1024.0f};
  for (float fNumber : exact) {
    TEST_ASSERT_TRUE(onScale(Scale::Aperture, fNumber, kFallback) == fNumber);
  }
  // Below f/32 one that is not a marking of the scale is still moved to the
  // nearest: f/2.3 is 0.1 from f/2.2 and 0.2 from f/2.5, f/5.7 is 0.1 from
  // f/5.6, f/30 is 1 from f/29 and 2 from f/32, and f/31 is 1 from f/32.
  TEST_ASSERT_EQUAL_FLOAT(2.2f, onScale(Scale::Aperture, 2.3f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(5.6f, onScale(Scale::Aperture, 5.7f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(29.0f, onScale(Scale::Aperture, 30.0f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(32.0f, onScale(Scale::Aperture, 31.0f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(8.0f, onScale(Scale::Aperture, 8.0f, kFallback));
  // From f/32 up one that is not whole goes to the nearest whole number, and
  // one past f/1024 to f/1024.
  TEST_ASSERT_TRUE(onScale(Scale::Aperture, 300.4f, kFallback) == 300.0f);
  TEST_ASSERT_TRUE(onScale(Scale::Aperture, 224.6f, kFallback) == 225.0f);
  TEST_ASSERT_TRUE(onScale(Scale::Aperture, 1024.5f, kFallback) == 1024.0f);

  // A number already on its scale stays where it is.
  TEST_ASSERT_EQUAL_FLOAT(400.0f, onScale(Scale::RatedIso, 400.0f, kFallback));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, onScale(Scale::SetSeconds, 1.0f / 125.0f, kFallback));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_rated_iso_steps_in_thirds_from_1_to_6400);
  RUN_TEST(test_compensation_steps_in_thirds_from_minus_5_to_plus_20);
  RUN_TEST(test_aperture_steps_in_thirds_from_f1_to_f1024);
  RUN_TEST(test_an_exact_aperture_steps_in_whole_numbers_from_f32_to_f1024);
  RUN_TEST(test_from_below_f32_a_turn_on_goes_to_f32_and_a_turn_back_does_nothing);
  RUN_TEST(test_a_set_time_steps_along_the_shutter_speeds_and_on_through_the_seconds);
  RUN_TEST(test_a_set_time_steps_on_from_60_seconds_to_16_hours_and_stops_there);
  RUN_TEST(test_a_cameras_fastest_speed_steps_along_the_shutter_speeds_and_no_further);
  RUN_TEST(test_a_set_time_stops_at_the_cameras_fastest_speed);
  RUN_TEST(test_a_custom_films_threshold_and_exponent_step_within_their_limits);
  RUN_TEST(test_an_exact_time_is_moved_to_the_nearest_shutter_speed_with_its_leftover);
  RUN_TEST(test_a_time_faster_than_the_cameras_fastest_speed_stops_there_with_its_leftover);
  RUN_TEST(test_a_fastest_speed_that_is_no_speed_stops_nothing);
  RUN_TEST(test_a_set_time_says_which_shutter_marking_it_is_and_a_longer_time_has_none);
  RUN_TEST(test_a_time_is_put_on_the_nearest_time_that_can_be_set);
  RUN_TEST(test_a_results_aperture_is_moved_to_the_nearest_third_of_a_stop_with_its_leftover);
  RUN_TEST(test_a_stored_number_is_put_on_its_scale_or_given_its_fallback);
  return UNITY_END();
}
