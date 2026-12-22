// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cmath>

#include "exposure.h"

void setUp(void) {}
void tearDown(void) {}

namespace {

const Reciprocity kNoCorrection = formula(1.0f, 1.0f);
// Ilford's published figure for HP5+: an exponent of 1.31 above 1 s.
const Reciprocity kHp5Plus = formula(1.0f, 1.31f);

// A film with a table, made up so that the sums can be done by hand: nothing
// to 1 s, then 8 s at 4 s and 128 s at 16 s, where its maker's figures end.
constexpr ReciprocityPoint kTablePoints[] = {{1.0f, 1.0f}, {4.0f, 8.0f}, {16.0f, 128.0f}};
const Reciprocity kTable = table(kTablePoints);
// And one whose maker gives a step: nothing under 2 s, then 4 s at 2 s and
// 32 s at 8 s.
constexpr ReciprocityPoint kStepPoints[] = {{2.0f, 4.0f}, {8.0f, 32.0f}};
const Reciprocity kStep = table(kStepPoints);

Camera cameraAtIso100(Set set) {
  Camera camera{};
  camera.set = set;
  camera.ratedIso = 100.0f;
  camera.fastestSeconds = 1.0f / 8000.0f;  // the whole shutter scale, as a new meter's cameras have
  camera.reciprocity = kNoCorrection;
  return camera;
}

// A camera with its aperture set, so the meter gives the time.
Camera cameraAt(float fNumber) {
  Camera camera = cameraAtIso100(Set::Aperture);
  camera.fNumber = fNumber;
  return camera;
}

// A camera with its time set, so the meter gives the aperture.
Camera cameraFor(float seconds) {
  Camera camera = cameraAtIso100(Set::Time);
  camera.seconds = seconds;
  return camera;
}

// The metered time a film takes a set time to be worth, which is what the
// aperture is worked out from.
float worth(const Reciprocity& film, float setSeconds) {
  Camera camera = cameraFor(setSeconds);
  camera.reciprocity = film;
  return expose(4.0f, camera).meteredSeconds;
}

}  // namespace

// Times must agree to within 1%, about a seventieth of a stop: far finer than
// film can show, and loose enough for published figures given to three digits.
#define ASSERT_SECONDS(expected, actual) \
  TEST_ASSERT_FLOAT_WITHIN((expected) * 0.01f, (expected), (actual))

// EV 15 at ISO 100 is f/16 at 1/128 s. f/256 is eight stops smaller, so 2 s.
void test_pinhole_at_f256_in_full_sun_meters_two_seconds(void) {
  Exposure exposure = expose(15.0f, cameraAt(256.0f));

  ASSERT_SECONDS(2.0f, exposure.meteredSeconds);
}

// Same scene, rated at ISO 400: two stops faster, so 0.5 s.
void test_rating_the_film_two_stops_faster_quarters_the_time(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.ratedIso = 400.0f;

  Exposure exposure = expose(15.0f, pinhole);

  ASSERT_SECONDS(0.5f, exposure.meteredSeconds);
}

// A 3-stop ND filter on the 2 s scene: 2 x 2^3 = 16 s.
void test_three_stops_of_compensation_makes_the_time_eight_times_longer(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.compensationStops = 3.0f;

  Exposure exposure = expose(15.0f, pinhole);

  ASSERT_SECONDS(16.0f, exposure.meteredSeconds);
}

// A 16 s metered time on HP5+ becomes 16^1.31 = 37.8 s.
void test_a_long_exposure_is_lengthened_by_the_films_exponent(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = kHp5Plus;

  Exposure exposure = expose(12.0f, pinhole);

  ASSERT_SECONDS(16.0f, exposure.meteredSeconds);
  ASSERT_SECONDS(37.8f, exposure.correctedSeconds);
}

// HP5+ needs no correction at 1 s or shorter, so 0.5 s stays 0.5 s.
void test_a_time_at_or_below_the_threshold_is_not_corrected(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.ratedIso = 400.0f;
  pinhole.reciprocity = kHp5Plus;

  Exposure exposure = expose(15.0f, pinhole);

  ASSERT_SECONDS(0.5f, exposure.correctedSeconds);
}

// A film that holds up to 128 s, exponent 1.5. A 256 s metered time is twice
// the threshold, so it becomes 128 x 2^1.5 = 362 s (see ADR 0007).
void test_correction_is_measured_from_the_threshold_not_from_one_second(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = formula(128.0f, 1.5f);

  Exposure exposure = expose(8.0f, pinhole);

  ASSERT_SECONDS(362.0f, exposure.correctedSeconds);
}

// A film with a table is on a straight line between two of its points, when
// both times are taken as logarithms (ADR 0007). From 1 s to 4 s the metered
// time grows 4 times and the corrected time 8 times, so the slope there is
// log 8 / log 4 = 1.5, and a metered 2 s is 1 x 2^1.5 = 2.83 s. From 4 s to
// 16 s they grow 4 times and 16 times, a slope of 2, so a metered 8 s is
// 8 x (8 / 4)^2 = 32 s. f/256 at ISO 100 meters 2 s at EV 15 and 8 s at EV 13.
void test_between_two_of_a_films_points_the_time_follows_a_straight_line_in_log_time(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = kTable;

  ASSERT_SECONDS(2.83f, expose(15.0f, pinhole).correctedSeconds);
  ASSERT_SECONDS(32.0f, expose(13.0f, pinhole).correctedSeconds);
}

// At one of its points a film gives that point's corrected time: 8 s at a
// metered 4 s (EV 14) and 128 s at 16 s (EV 12). At or below its first point
// nothing is corrected: 1 s (EV 16) stays 1 s, and 1/2 s (EV 17) stays 1/2 s.
void test_a_film_gives_each_of_its_points_and_corrects_nothing_at_or_below_the_first(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = kTable;

  ASSERT_SECONDS(8.0f, expose(14.0f, pinhole).correctedSeconds);
  ASSERT_SECONDS(128.0f, expose(12.0f, pinhole).correctedSeconds);
  ASSERT_SECONDS(1.0f, expose(16.0f, pinhole).correctedSeconds);
  ASSERT_SECONDS(0.5f, expose(17.0f, pinhole).correctedSeconds);
}

// Past its last point a film carries on at the slope of its last stretch,
// which for this one is 2: a metered 64 s (EV 10) is four times the last
// point's 16 s, so it is 128 x 4^2 = 2048 s.
void test_past_its_last_point_a_film_carries_on_at_the_slope_of_its_last_stretch(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = kTable;

  ASSERT_SECONDS(2048.0f, expose(10.0f, pinhole).correctedSeconds);
}

// A maker's step is held as a step. Under the step's 2 s nothing is corrected:
// 1.41 s (EV 15.5) stays 1.41 s. At 2 s (EV 15) the time is the maker's 4 s.
// From there to 8 s the metered time grows 4 times and the corrected time 8
// times, a slope of log 8 / log 4 = 1.5, so 4 s (EV 14) is 4 x 2^1.5 = 11.3 s.
void test_a_makers_step_is_a_step_with_nothing_corrected_under_it(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = kStep;

  ASSERT_SECONDS(1.414f, expose(15.5f, pinhole).correctedSeconds);
  ASSERT_SECONDS(4.0f, expose(15.0f, pinhole).correctedSeconds);
  ASSERT_SECONDS(11.31f, expose(14.0f, pinhole).correctedSeconds);
}

// A time is in doubt when its metered time is past the end of the film's
// figures: the meter gives it and cannot stand behind it. This film's figures
// end at a metered 16 s. At 8 s (EV 13) and at the 16 s itself (EV 12) the
// time is the maker's; at 32 s (EV 11) it is the last slope carried on.
void test_a_time_past_the_end_of_a_films_figures_is_in_doubt(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = kTable;

  TEST_ASSERT_FALSE(expose(13.0f, pinhole).inDoubt);
  TEST_ASSERT_FALSE(expose(12.0f, pinhole).inDoubt);
  TEST_ASSERT_TRUE(expose(11.0f, pinhole).inDoubt);
}

// A film whose maker gives no figures, only that none is needed up to 1 s. It
// is not corrected at any length, and past the 1 s its time is in doubt all
// the same: at 2 s (EV 15) the meter gives 2 s, and that is too short by an
// amount nobody publishes. At 1 s (EV 16) and under, the maker says so.
void test_a_film_with_no_figures_is_in_doubt_past_its_makers_limit_though_nothing_is_added(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = noFigures(1.0f);

  Exposure past = expose(15.0f, pinhole);
  ASSERT_SECONDS(2.0f, past.correctedSeconds);
  TEST_ASSERT_TRUE(past.inDoubt);
  TEST_ASSERT_FALSE(expose(16.0f, pinhole).inDoubt);
  TEST_ASSERT_FALSE(expose(17.0f, pinhole).inDoubt);
}

// A film with a threshold and an exponent and nothing more has figures that
// do not end: a custom film, whose numbers are the user's, and a film whose
// maker prints its formula with no upper limit. It is never in doubt, here at
// a metered 1024 s (EV 6).
void test_a_film_whose_figures_do_not_end_is_never_in_doubt(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = kHp5Plus;

  TEST_ASSERT_FALSE(expose(6.0f, pinhole).inDoubt);
}

// The same when the time is set: 128 s on the shutter is worth the metered
// 16 s the figures end at, and 2048 s is worth 64 s, which is past it.
void test_a_set_time_worth_more_than_the_end_of_the_films_figures_is_in_doubt(void) {
  Camera camera = cameraFor(128.0f);
  camera.reciprocity = kTable;
  TEST_ASSERT_FALSE(expose(4.0f, camera).inDoubt);

  camera.seconds = 2048.0f;
  TEST_ASSERT_TRUE(expose(4.0f, camera).inDoubt);
}

// A film with an exponent of 1 is not corrected, whatever its threshold: the
// time is the metered time to its last digit, so that nothing says it was
// lengthened. 15 x (metered / 15) is not always the metered time in a float's
// arithmetic, so many times are tried: a hundredth of a stop apart from 16 s
// (EV 12) to 17 minutes (EV 6), over a threshold of 15 s.
void test_an_exponent_of_1_adds_nothing_at_all_whatever_the_threshold(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = formula(15.0f, 1.0f);

  for (int hundredths = 600; hundredths <= 1200; hundredths++) {
    Exposure exposure = expose(hundredths / 100.0f, pinhole);
    TEST_ASSERT_TRUE(exposure.correctedSeconds == exposure.meteredSeconds);
  }
}

// f/256 at EV 0 meters 65536 s, about 18 hours. That is within the limit for
// a film needing no correction, and far over it once HP5+ is corrected. A
// film with a table is no different: past its last point the made-up one
// goes as the square of the time, and 16384 s (EV 2) is far over a day.
void test_a_corrected_time_over_24_hours_is_too_long(void) {
  Camera pinhole = cameraAt(256.0f);
  TEST_ASSERT_FALSE(expose(0.0f, pinhole).tooLong);

  pinhole.reciprocity = kHp5Plus;
  TEST_ASSERT_TRUE(expose(0.0f, pinhole).tooLong);

  pinhole.reciprocity = kTable;
  TEST_ASSERT_FALSE(expose(10.0f, pinhole).tooLong);  // 2048 s, as above
  TEST_ASSERT_TRUE(expose(2.0f, pinhole).tooLong);
}

// When the aperture is what the user set, the result carries it unchanged.
void test_a_set_aperture_is_the_aperture_to_use(void) {
  TEST_ASSERT_EQUAL_FLOAT(256.0f, expose(15.0f, cameraAt(256.0f)).fNumber);
}

// Sunny 16: EV 15 at ISO 100 and f/16 is 1/125 on the shutter dial.
void test_a_short_time_is_the_nearest_shutter_speed(void) {
  Exposure exposure = expose(15.0f, cameraAt(16.0f));

  TEST_ASSERT_EQUAL(125, exposure.shutterDenominator);
  TEST_ASSERT_EQUAL(0, exposure.leftoverThirds);
}

// A third of a stop darker than sunny 16 needs about 1/100 s. The nearest
// speed is still 1/125, which leaves the film a third of a stop short.
void test_the_leftover_says_how_much_exposure_the_nearest_speed_still_owes(void) {
  Exposure exposure = expose(15.0f - 1.0f / 3.0f, cameraAt(16.0f));

  TEST_ASSERT_EQUAL(125, exposure.shutterDenominator);
  TEST_ASSERT_EQUAL(1, exposure.leftoverThirds);
}

// f/16 at EV 3 meters 32 s, past the end of the shutter dial, so it is timed
// by hand and given exactly.
void test_a_time_over_one_second_is_exact(void) {
  Exposure exposure = expose(3.0f, cameraAt(16.0f));

  TEST_ASSERT_EQUAL(0, exposure.shutterDenominator);
  TEST_ASSERT_EQUAL(0, exposure.leftoverThirds);
  ASSERT_SECONDS(32.0f, exposure.correctedSeconds);
}

// f/2 at EV 16 and ISO 400 needs 1/65536 s: three stops faster than 1/8000.
// The meter gives 1/8000 and says the film gets nine thirds too much.
void test_a_time_faster_than_the_dial_stops_at_the_dials_end(void) {
  Camera slr = cameraAt(2.0f);
  slr.ratedIso = 400.0f;

  Exposure exposure = expose(16.0f, slr);

  TEST_ASSERT_EQUAL(8000, exposure.shutterDenominator);
  TEST_ASSERT_EQUAL(-9, exposure.leftoverThirds);
}

// The case the fastest speed is for (issue #26). f/5.6 is really f/5.66, whose
// square is 32, or 2^5. At EV 18 and ISO 100 the scene asks for 2^18, so the
// time is 2^5 / 2^18 = 1/8192 s: 1/8000 on the scale, with nothing owed. 1/500
// is really 1/512 s, four stops slower. So a camera whose fastest speed is
// 1/500 is given 1/500, and that is twelve thirds too much: "1/500 -4.0".
void test_a_time_faster_than_the_cameras_fastest_speed_stops_there(void) {
  Camera camera = cameraAt(5.6f);
  Exposure whole = expose(18.0f, camera);
  TEST_ASSERT_EQUAL(8000, whole.shutterDenominator);
  TEST_ASSERT_EQUAL(0, whole.leftoverThirds);

  camera.fastestSeconds = 1.0f / 500.0f;
  Exposure stopped = expose(18.0f, camera);
  TEST_ASSERT_EQUAL(500, stopped.shutterDenominator);
  TEST_ASSERT_EQUAL(-12, stopped.leftoverThirds);
  TEST_ASSERT_EQUAL_FLOAT(5.6f, stopped.fNumber);

  // Two stops less light, EV 16, asks for 1/2048 s: still two stops past
  // 1/500, six thirds. And EV 13 asks for 1/256 s, which this camera has: 1/250.
  TEST_ASSERT_EQUAL(-6, expose(16.0f, camera).leftoverThirds);
  TEST_ASSERT_EQUAL(250, expose(13.0f, camera).shutterDenominator);
  TEST_ASSERT_EQUAL(0, expose(13.0f, camera).leftoverThirds);
}

// Only a shutter speed can stop there. f/16 at EV 3 meters 32 s, which is timed
// by hand and exact, whatever the camera's fastest speed: here 1 s, the
// slowest there is. And 1/2 s, at EV 9, stops at 1 s: three thirds too much.
void test_a_time_over_one_second_is_exact_whatever_the_cameras_fastest_speed(void) {
  Camera camera = cameraAt(16.0f);
  camera.fastestSeconds = 1.0f;

  Exposure exposure = expose(3.0f, camera);
  TEST_ASSERT_EQUAL(0, exposure.shutterDenominator);
  TEST_ASSERT_EQUAL(0, exposure.leftoverThirds);
  ASSERT_SECONDS(32.0f, exposure.correctedSeconds);

  Exposure stopped = expose(9.0f, camera);
  TEST_ASSERT_EQUAL(1, stopped.shutterDenominator);
  TEST_ASSERT_EQUAL(-3, stopped.leftoverThirds);
}

// Sunny 16 the other way round: 1/125 s at EV 15 and ISO 100 wants f/16.
void test_setting_the_time_gives_the_aperture(void) {
  Exposure exposure = expose(15.0f, cameraFor(1.0f / 125.0f));

  TEST_ASSERT_EQUAL_FLOAT(16.0f, exposure.fNumber);
  TEST_ASSERT_EQUAL(0, exposure.leftoverThirds);
}

// The mirror of the HP5+ case: 37.8 s on the shutter is worth only 16 s of
// metered light. At EV 4 and ISO 100, 16 s wants f/16.
void test_a_set_time_is_real_time_so_correction_is_worked_backwards(void) {
  Camera slr = cameraFor(37.8f);
  slr.reciprocity = kHp5Plus;

  Exposure exposure = expose(4.0f, slr);

  TEST_ASSERT_EQUAL_FLOAT(16.0f, exposure.fNumber);
  ASSERT_SECONDS(16.0f, exposure.meteredSeconds);
  ASSERT_SECONDS(37.8f, exposure.correctedSeconds);
}

// A set time on a film with a table is worked backwards along the same
// points. 32 s on the shutter is on the stretch from 4 s, where the slope is
// 2, so it is worth a metered 4 x (32 / 8)^(1/2) = 8 s; 2.83 s is on the first
// stretch, at 1.5, and is worth 1 x 2.83^(1/1.5) = 2 s. A set time that is one
// of the points is worth that point's metered time: 8 s is worth 4 s. Past the
// last point the last slope carries on: 2048 s is worth 16 x 16^(1/2) = 64 s.
// And a time under the first point is worth itself.
void test_a_set_time_is_worked_backwards_along_a_films_points(void) {
  ASSERT_SECONDS(8.0f, worth(kTable, 32.0f));
  ASSERT_SECONDS(2.0f, worth(kTable, 2.83f));
  ASSERT_SECONDS(4.0f, worth(kTable, 8.0f));
  ASSERT_SECONDS(64.0f, worth(kTable, 2048.0f));
  ASSERT_SECONDS(0.5f, worth(kTable, 0.5f));
}

// At a maker's step there are times no metered time gives: this film gives
// nothing between 2 s and 4 s. Such a time is taken as the step's own metered
// time, 2 s: the aperture stays the one for the step, so the film gets more
// than was metered and never less, which is the side to err on (ADR 0007).
// Under the step a set time is worth itself: 1.5 s. At the step's top, 4 s is
// worth the 2 s. Above it the points are walked as anywhere: 11.31 s is worth
// 2 x (11.31 / 4)^(1/1.5) = 4 s.
void test_a_set_time_that_falls_in_a_makers_step_is_taken_as_the_steps_metered_time(void) {
  ASSERT_SECONDS(1.5f, worth(kStep, 1.5f));
  ASSERT_SECONDS(2.0f, worth(kStep, 2.0f));
  ASSERT_SECONDS(2.0f, worth(kStep, 3.0f));
  ASSERT_SECONDS(2.0f, worth(kStep, 3.9f));
  ASSERT_SECONDS(2.0f, worth(kStep, 4.0f));
  ASSERT_SECONDS(4.0f, worth(kStep, 11.31f));
}

// A third of a stop darker than sunny 16 at 1/125 s opens up one click: f/14.
void test_the_aperture_is_the_nearest_third_of_a_stop(void) {
  Exposure exposure = expose(15.0f - 1.0f / 3.0f, cameraFor(1.0f / 125.0f));

  TEST_ASSERT_EQUAL_FLOAT(14.0f, exposure.fNumber);
}

// The scale runs on past lens apertures to pinhole ones: 1 s in full sun
// wants f/181, marked f/180, and 2 s wants f/256.
void test_the_aperture_scale_reaches_pinhole_apertures(void) {
  TEST_ASSERT_EQUAL_FLOAT(180.0f, expose(15.0f, cameraFor(1.0f)).fNumber);
  TEST_ASSERT_EQUAL_FLOAT(256.0f, expose(15.0f, cameraFor(2.0f)).fNumber);
}

// 256 s in full sun wants f/2896, three stops past f/1024: nine thirds too much.
// 1/125 s at EV 3 wants f/0.25, four stops past f/1: twelve thirds short.
void test_an_aperture_off_the_scale_stops_at_its_end_and_says_by_how_much(void) {
  Exposure tooBright = expose(15.0f, cameraFor(256.0f));
  TEST_ASSERT_EQUAL_FLOAT(1024.0f, tooBright.fNumber);
  TEST_ASSERT_EQUAL(-9, tooBright.leftoverThirds);

  Exposure tooDark = expose(3.0f, cameraFor(1.0f / 125.0f));
  TEST_ASSERT_EQUAL_FLOAT(1.0f, tooDark.fNumber);
  TEST_ASSERT_EQUAL(12, tooDark.leftoverThirds);
}

// The result names the shutter speed the same way whichever side was set:
// a dial speed by its marking, a hand-timed exposure as zero.
void test_a_set_time_on_the_dial_is_reported_as_its_dial_marking(void) {
  TEST_ASSERT_EQUAL(125, expose(15.0f, cameraFor(1.0f / 125.0f)).shutterDenominator);
  TEST_ASSERT_EQUAL(0, expose(4.0f, cameraFor(37.8f)).shutterDenominator);
}

// Every camera is treated alike: f/256 with ISO 400 film in full sun meters
// 0.5 s, which is 1/2 on the shutter scale.
void test_a_pinhole_aperture_gets_shutter_speeds_like_any_other(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.ratedIso = 400.0f;

  Exposure exposure = expose(15.0f, pinhole);

  TEST_ASSERT_EQUAL(2, exposure.shutterDenominator);
  TEST_ASSERT_EQUAL(0, exposure.leftoverThirds);
}

// The metering angle is 30 degrees. A scene of luminance L fills that cone with
// pi x L x sin^2(15 deg) lux, and sin^2(15 deg) = 0.06699, so lux = 0.21045 x L.
// 2^EV = L x 100 / 12.5 = 8 x L, so 2^EV = lux x 8 / 0.21045 = lux x 38.01.
// One lux is then EV log2(38.01) = 5.25.
void test_one_lux_through_the_metering_angle_reads_ev_5_25(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 5.25f, evFromLux(1.0f, 0.0f));
}

// EV 15 at ISO 100 is a scene of 4096 cd/m2 (2^15 x 12.5 / 100), which puts
// 0.21045 x 4096 = 862.0 lux on the sensor (2^15 / 38.01).
void test_a_sunny_scene_through_the_metering_angle_reads_ev_15(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.0f, evFromLux(862.0f, 0.0f));
}

// The least light the meter reads is 15 of the sensor's counts at its most
// sensitive setting, which is 15 x 0.0042 = 0.063 lux on the sensor
// (test_sensor). Through the metering angle that is a scene of EV
// log2(0.063 x 38.01) = log2(2.395) = 1.26.
void test_the_least_light_the_meter_reads_is_a_scene_of_ev_1_3(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.26f, evFromLux(0.063f, 0.0f));
}

void test_calibration_shifts_the_ev_by_its_stops(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.5f, evFromLux(862.0f, 0.5f));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 14.0f, evFromLux(862.0f, -1.0f));
}

// The leftover is exposure, and on a film that is being corrected a stop of
// time is less than a stop of that. The film is corrected from 0.5 s at an
// exponent of 2, so 1 s is worth 0.5 x (1 / 0.5)^(1/2) = 0.7071 s to it.
//
// A metered 0.65 s is corrected to 0.5 x 1.3^2 = 0.845 s, and 1 s is given.
// That is a quarter of a stop longer, but log2(0.7071 / 0.65) = 0.12 of a stop
// too much exposure, which is no third. A metered 0.05 s on a camera that goes
// no faster than 1 s is log2(0.7071 / 0.05) = 3.82 stops too much, 11 thirds,
// and not the 4.32 of the time alone.
void test_the_leftover_is_exposure_on_a_film_that_is_being_corrected(void) {
  Camera camera{};
  camera.set = Set::Aperture;
  camera.fNumber = 8.0f;
  camera.ratedIso = 100.0f;
  camera.fastestSeconds = 1.0f;
  camera.reciprocity.thresholdSeconds = 0.5f;
  camera.reciprocity.exponent = 2.0f;

  Exposure result = expose(std::log2(64.0f / 0.65f), camera);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.845f, result.correctedSeconds);
  TEST_ASSERT_EQUAL(1, result.shutterDenominator);
  TEST_ASSERT_EQUAL(0, result.leftoverThirds);

  result = expose(std::log2(64.0f / 0.05f), camera);
  TEST_ASSERT_EQUAL(1, result.shutterDenominator);
  TEST_ASSERT_EQUAL(-11, result.leftoverThirds);
}

// The same film, where the speed given is one it is not corrected at and the
// time asked for is one it is. A metered 0.54 s is corrected to 0.5 x 1.08^2 =
// 0.5832 s, and 1/2 is given, which is worth its own half second. That is
// log2(0.54 / 0.5) = 0.11 of a stop too little exposure, which is no third, and
// not the log2(0.5832 / 0.5) = 0.22 of the time, which is one.
void test_the_leftover_is_exposure_where_only_the_time_asked_for_is_corrected(void) {
  Camera camera = cameraAt(8.0f);
  camera.reciprocity = formula(0.5f, 2.0f);

  Exposure result = expose(std::log2(64.0f / 0.54f), camera);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.5832f, result.correctedSeconds);
  TEST_ASSERT_EQUAL(2, result.shutterDenominator);
  TEST_ASSERT_EQUAL(0, result.leftoverThirds);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_pinhole_at_f256_in_full_sun_meters_two_seconds);
  RUN_TEST(test_rating_the_film_two_stops_faster_quarters_the_time);
  RUN_TEST(test_three_stops_of_compensation_makes_the_time_eight_times_longer);
  RUN_TEST(test_a_long_exposure_is_lengthened_by_the_films_exponent);
  RUN_TEST(test_a_time_at_or_below_the_threshold_is_not_corrected);
  RUN_TEST(test_correction_is_measured_from_the_threshold_not_from_one_second);
  RUN_TEST(test_between_two_of_a_films_points_the_time_follows_a_straight_line_in_log_time);
  RUN_TEST(test_a_film_gives_each_of_its_points_and_corrects_nothing_at_or_below_the_first);
  RUN_TEST(test_past_its_last_point_a_film_carries_on_at_the_slope_of_its_last_stretch);
  RUN_TEST(test_a_makers_step_is_a_step_with_nothing_corrected_under_it);
  RUN_TEST(test_a_time_past_the_end_of_a_films_figures_is_in_doubt);
  RUN_TEST(test_a_film_with_no_figures_is_in_doubt_past_its_makers_limit_though_nothing_is_added);
  RUN_TEST(test_a_film_whose_figures_do_not_end_is_never_in_doubt);
  RUN_TEST(test_a_set_time_worth_more_than_the_end_of_the_films_figures_is_in_doubt);
  RUN_TEST(test_an_exponent_of_1_adds_nothing_at_all_whatever_the_threshold);
  RUN_TEST(test_a_corrected_time_over_24_hours_is_too_long);
  RUN_TEST(test_a_set_aperture_is_the_aperture_to_use);
  RUN_TEST(test_a_short_time_is_the_nearest_shutter_speed);
  RUN_TEST(test_the_leftover_says_how_much_exposure_the_nearest_speed_still_owes);
  RUN_TEST(test_a_time_over_one_second_is_exact);
  RUN_TEST(test_a_time_faster_than_the_dial_stops_at_the_dials_end);
  RUN_TEST(test_a_time_faster_than_the_cameras_fastest_speed_stops_there);
  RUN_TEST(test_a_time_over_one_second_is_exact_whatever_the_cameras_fastest_speed);
  RUN_TEST(test_setting_the_time_gives_the_aperture);
  RUN_TEST(test_a_set_time_is_real_time_so_correction_is_worked_backwards);
  RUN_TEST(test_a_set_time_is_worked_backwards_along_a_films_points);
  RUN_TEST(test_a_set_time_that_falls_in_a_makers_step_is_taken_as_the_steps_metered_time);
  RUN_TEST(test_the_aperture_is_the_nearest_third_of_a_stop);
  RUN_TEST(test_the_aperture_scale_reaches_pinhole_apertures);
  RUN_TEST(test_an_aperture_off_the_scale_stops_at_its_end_and_says_by_how_much);
  RUN_TEST(test_a_set_time_on_the_dial_is_reported_as_its_dial_marking);
  RUN_TEST(test_a_pinhole_aperture_gets_shutter_speeds_like_any_other);
  RUN_TEST(test_one_lux_through_the_metering_angle_reads_ev_5_25);
  RUN_TEST(test_a_sunny_scene_through_the_metering_angle_reads_ev_15);
  RUN_TEST(test_the_least_light_the_meter_reads_is_a_scene_of_ev_1_3);
  RUN_TEST(test_calibration_shifts_the_ev_by_its_stops);
  RUN_TEST(test_the_leftover_is_exposure_on_a_film_that_is_being_corrected);
  RUN_TEST(test_the_leftover_is_exposure_where_only_the_time_asked_for_is_corrected);
  return UNITY_END();
}
