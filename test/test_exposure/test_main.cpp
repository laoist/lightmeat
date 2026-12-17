#include <unity.h>

#include "exposure.h"

void setUp(void) {}
void tearDown(void) {}

namespace {

const Reciprocity kNoCorrection = {1.0f, 1.0f};
// Ilford's published figure for HP5+: an exponent of 1.31 above 1 s.
const Reciprocity kHp5Plus = {1.0f, 1.31f};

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
// the threshold, so it becomes 128 x 2^1.5 = 362 s (see ADR 0001).
void test_correction_is_measured_from_the_threshold_not_from_one_second(void) {
  Camera pinhole = cameraAt(256.0f);
  pinhole.reciprocity = {128.0f, 1.5f};

  Exposure exposure = expose(8.0f, pinhole);

  ASSERT_SECONDS(362.0f, exposure.correctedSeconds);
}

// f/256 at EV 0 meters 65536 s, about 18 hours. That is within the limit for
// a film needing no correction, and far over it once HP5+ is corrected.
void test_a_corrected_time_over_24_hours_is_too_long(void) {
  Camera pinhole = cameraAt(256.0f);
  TEST_ASSERT_FALSE(expose(0.0f, pinhole).tooLong);

  pinhole.reciprocity = kHp5Plus;
  TEST_ASSERT_TRUE(expose(0.0f, pinhole).tooLong);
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

// The least light the meter reads is 0.06 lux on the sensor (below). Through the
// metering angle that is a scene of EV log2(0.06 x 38.01) = log2(2.281) = 1.19.
void test_the_least_light_the_meter_reads_is_a_scene_of_ev_1_2(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.19f, evFromLux(0.06f, 0.0f));
}

void test_calibration_shifts_the_ev_by_its_stops(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.5f, evFromLux(862.0f, 0.5f));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 14.0f, evFromLux(862.0f, -1.0f));
}

// Vishay's datasheet (rev 1.8) gives the sensor a dark offset of 3 counts at its
// most sensitive setting, 0.0042 lux a count. Under about 15 counts (0.06 lux)
// that offset is more than a third of a stop of the reading.
void test_light_under_the_sensors_floor_is_too_dark(void) {
  TEST_ASSERT_TRUE(tooDark(0.0f));
  TEST_ASSERT_TRUE(tooDark(0.05f));
  TEST_ASSERT_FALSE(tooDark(0.07f));
  TEST_ASSERT_FALSE(tooDark(862.0f));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_pinhole_at_f256_in_full_sun_meters_two_seconds);
  RUN_TEST(test_rating_the_film_two_stops_faster_quarters_the_time);
  RUN_TEST(test_three_stops_of_compensation_makes_the_time_eight_times_longer);
  RUN_TEST(test_a_long_exposure_is_lengthened_by_the_films_exponent);
  RUN_TEST(test_a_time_at_or_below_the_threshold_is_not_corrected);
  RUN_TEST(test_correction_is_measured_from_the_threshold_not_from_one_second);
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
  RUN_TEST(test_the_aperture_is_the_nearest_third_of_a_stop);
  RUN_TEST(test_the_aperture_scale_reaches_pinhole_apertures);
  RUN_TEST(test_an_aperture_off_the_scale_stops_at_its_end_and_says_by_how_much);
  RUN_TEST(test_a_set_time_on_the_dial_is_reported_as_its_dial_marking);
  RUN_TEST(test_a_pinhole_aperture_gets_shutter_speeds_like_any_other);
  RUN_TEST(test_one_lux_through_the_metering_angle_reads_ev_5_25);
  RUN_TEST(test_a_sunny_scene_through_the_metering_angle_reads_ev_15);
  RUN_TEST(test_the_least_light_the_meter_reads_is_a_scene_of_ev_1_2);
  RUN_TEST(test_calibration_shifts_the_ev_by_its_stops);
  RUN_TEST(test_light_under_the_sensors_floor_is_too_dark);
  return UNITY_END();
}
