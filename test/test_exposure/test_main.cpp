#include <unity.h>

#include "exposure.h"

void setUp(void) {}
void tearDown(void) {}

// EV 15 at ISO 100 is f/16 at 1/128 s. f/256 is eight stops smaller, so 2 s.
void test_pinhole_at_f256_in_full_sun_meters_two_seconds(void) {
  Camera pinhole{};
  pinhole.fNumber = 256;
  pinhole.ratedIso = 100;

  Exposure exposure = expose(15.0f, pinhole);

  TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.0f, exposure.meteredSeconds);
}

// Same scene as above, rated at ISO 400: two stops faster, so 0.5 s.
void test_rating_the_film_two_stops_faster_quarters_the_time(void) {
  Camera pinhole{};
  pinhole.fNumber = 256;
  pinhole.ratedIso = 400;

  Exposure exposure = expose(15.0f, pinhole);

  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.5f, exposure.meteredSeconds);
}

// A 3-stop ND filter on the 2 s scene: 2 x 2^3 = 16 s.
void test_three_stops_of_compensation_makes_the_time_eight_times_longer(void) {
  Camera pinhole{};
  pinhole.fNumber = 256;
  pinhole.ratedIso = 100;
  pinhole.compensationStops = 3;

  Exposure exposure = expose(15.0f, pinhole);

  TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f, exposure.meteredSeconds);
}

// Ilford gives HP5+ an exponent of 1.31 above 1 s. A 16 s metered time
// becomes 16^1.31 = 37.8 s.
void test_a_long_exposure_is_lengthened_by_the_films_exponent(void) {
  Camera pinhole{};
  pinhole.fNumber = 256;
  pinhole.ratedIso = 100;
  pinhole.film = {1.0f, 1.31f};

  Exposure exposure = expose(12.0f, pinhole);

  TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f, exposure.meteredSeconds);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 37.8f, exposure.correctedSeconds);
}

// HP5+ needs no correction at 1 s or shorter, so 0.5 s stays 0.5 s.
void test_a_time_at_or_below_the_threshold_is_not_corrected(void) {
  Camera pinhole{};
  pinhole.fNumber = 256;
  pinhole.ratedIso = 400;
  pinhole.film = {1.0f, 1.31f};

  Exposure exposure = expose(15.0f, pinhole);

  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.5f, exposure.correctedSeconds);
}

// A film that holds up to 128 s, exponent 1.5. A 256 s metered time is twice
// the threshold, so it becomes 128 x 2^1.5 = 362 s (see ADR 0001).
void test_correction_is_measured_from_the_threshold_not_from_one_second(void) {
  Camera pinhole{};
  pinhole.fNumber = 256;
  pinhole.ratedIso = 100;
  pinhole.film = {128.0f, 1.5f};

  Exposure exposure = expose(8.0f, pinhole);

  TEST_ASSERT_FLOAT_WITHIN(0.5f, 362.0f, exposure.correctedSeconds);
}

// f/256 at EV 0 meters 65536 s, about 18 hours. That is within the limit for
// a film needing no correction, and far over it once HP5+ is corrected.
void test_a_corrected_time_over_24_hours_is_too_long(void) {
  Camera pinhole{};
  pinhole.fNumber = 256;
  pinhole.ratedIso = 100;

  pinhole.film = {1.0f, 1.0f};
  TEST_ASSERT_FALSE(expose(0.0f, pinhole).tooLong);

  pinhole.film = {1.0f, 1.31f};
  TEST_ASSERT_TRUE(expose(0.0f, pinhole).tooLong);
}

// Sunny 16: EV 15 at ISO 100 and f/16 is 1/125 on the shutter dial.
void test_a_lens_camera_gets_the_nearest_shutter_speed(void) {
  Camera slr{};
  slr.kind = Kind::Lens;
  slr.fNumber = 16;
  slr.ratedIso = 100;
  slr.film = {1.0f, 1.0f};

  Exposure exposure = expose(15.0f, slr);

  TEST_ASSERT_EQUAL(125, exposure.shutterDenominator);
  TEST_ASSERT_EQUAL(0, exposure.leftoverThirds);
}

// A third of a stop darker than sunny 16 needs about 1/100 s. The nearest
// speed is still 1/125, which leaves the film a third of a stop short.
void test_the_leftover_says_how_much_exposure_the_nearest_speed_still_owes(void) {
  Camera slr{};
  slr.kind = Kind::Lens;
  slr.fNumber = 16;
  slr.ratedIso = 100;
  slr.film = {1.0f, 1.0f};

  Exposure exposure = expose(15.0f - 1.0f / 3, slr);

  TEST_ASSERT_EQUAL(125, exposure.shutterDenominator);
  TEST_ASSERT_EQUAL(1, exposure.leftoverThirds);
}

// f/16 at EV 3 meters 32 s, past the end of the shutter dial, so it is timed
// by hand and given exactly.
void test_a_lens_camera_time_over_one_second_is_exact(void) {
  Camera slr{};
  slr.kind = Kind::Lens;
  slr.fNumber = 16;
  slr.ratedIso = 100;
  slr.film = {1.0f, 1.0f};

  Exposure exposure = expose(3.0f, slr);

  TEST_ASSERT_EQUAL(0, exposure.shutterDenominator);
  TEST_ASSERT_EQUAL(0, exposure.leftoverThirds);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 32.0f, exposure.correctedSeconds);
}

// f/2 at EV 16 and ISO 400 needs 1/65536 s: three stops faster than 1/8000.
// The meter gives 1/8000 and says the film gets nine thirds too much.
void test_a_time_faster_than_the_dial_stops_at_its_fastest_speed(void) {
  Camera slr{};
  slr.kind = Kind::Lens;
  slr.fNumber = 2;
  slr.ratedIso = 400;
  slr.film = {1.0f, 1.0f};

  Exposure exposure = expose(16.0f, slr);

  TEST_ASSERT_EQUAL(8000, exposure.shutterDenominator);
  TEST_ASSERT_EQUAL(-9, exposure.leftoverThirds);
}

// Sunny 16 the other way round: 1/125 s at EV 15 and ISO 100 wants f/16.
void test_setting_the_time_on_a_lens_camera_gives_the_aperture(void) {
  Camera slr{};
  slr.kind = Kind::Lens;
  slr.set = Set::Time;
  slr.seconds = 1.0f / 125;
  slr.ratedIso = 100;
  slr.film = {1.0f, 1.0f};

  Exposure exposure = expose(15.0f, slr);

  TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f, exposure.fNumber);
  TEST_ASSERT_EQUAL(0, exposure.leftoverThirds);
}

// The mirror of the HP5+ case: 37.8 s on the shutter is worth only 16 s of
// metered light. At EV 4 and ISO 100, 16 s wants f/16.
void test_a_set_time_is_real_time_so_correction_is_worked_backwards(void) {
  Camera slr{};
  slr.kind = Kind::Lens;
  slr.set = Set::Time;
  slr.seconds = 37.8f;
  slr.ratedIso = 100;
  slr.film = {1.0f, 1.31f};

  Exposure exposure = expose(4.0f, slr);

  TEST_ASSERT_FLOAT_WITHIN(0.01f, 16.0f, exposure.fNumber);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 16.0f, exposure.meteredSeconds);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 37.8f, exposure.correctedSeconds);
}

// A third of a stop darker than sunny 16 at 1/125 s opens up one click: f/14.
void test_the_aperture_is_the_nearest_third_of_a_stop(void) {
  Camera slr{};
  slr.kind = Kind::Lens;
  slr.set = Set::Time;
  slr.seconds = 1.0f / 125;
  slr.ratedIso = 100;
  slr.film = {1.0f, 1.0f};

  Exposure exposure = expose(15.0f - 1.0f / 3, slr);

  TEST_ASSERT_FLOAT_WITHIN(0.01f, 14.0f, exposure.fNumber);
}

// 1 s in full sun wants f/181, three stops past f/64: nine thirds too much.
// 1/125 s at EV 3 wants f/0.25, four stops past f/1: twelve thirds short.
void test_an_aperture_off_the_scale_stops_at_its_end_and_says_by_how_much(void) {
  Camera slr{};
  slr.kind = Kind::Lens;
  slr.set = Set::Time;
  slr.ratedIso = 100;
  slr.film = {1.0f, 1.0f};

  slr.seconds = 1.0f;
  Exposure tooBright = expose(15.0f, slr);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 64.0f, tooBright.fNumber);
  TEST_ASSERT_EQUAL(-9, tooBright.leftoverThirds);

  slr.seconds = 1.0f / 125;
  Exposure tooDark = expose(3.0f, slr);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1.0f, tooDark.fNumber);
  TEST_ASSERT_EQUAL(12, tooDark.leftoverThirds);
}

// When the aperture is what the user set, the result carries it unchanged.
void test_a_set_aperture_is_the_aperture_to_use(void) {
  Camera pinhole{};
  pinhole.fNumber = 256;
  pinhole.ratedIso = 100;
  pinhole.film = {1.0f, 1.0f};

  TEST_ASSERT_FLOAT_WITHIN(0.01f, 256.0f, expose(15.0f, pinhole).fNumber);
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
  RUN_TEST(test_a_lens_camera_gets_the_nearest_shutter_speed);
  RUN_TEST(test_the_leftover_says_how_much_exposure_the_nearest_speed_still_owes);
  RUN_TEST(test_a_lens_camera_time_over_one_second_is_exact);
  RUN_TEST(test_a_time_faster_than_the_dial_stops_at_its_fastest_speed);
  RUN_TEST(test_setting_the_time_on_a_lens_camera_gives_the_aperture);
  RUN_TEST(test_a_set_time_is_real_time_so_correction_is_worked_backwards);
  RUN_TEST(test_the_aperture_is_the_nearest_third_of_a_stop);
  RUN_TEST(test_an_aperture_off_the_scale_stops_at_its_end_and_says_by_how_much);
  RUN_TEST(test_a_set_aperture_is_the_aperture_to_use);
  return UNITY_END();
}
