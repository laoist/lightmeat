#include <unity.h>

#include "screen_text.h"

// What the screen says for a result. The wording is fixed by docs/spec-v1.md.

void setUp(void) {}
void tearDown(void) {}

namespace {

// The line for a camera with its aperture set and an exact time of `seconds`.
std::string lineForTime(float seconds) {
  Camera camera{};
  camera.set = Set::Aperture;
  Exposure exposure{};
  exposure.meteredSeconds = seconds;
  exposure.correctedSeconds = seconds;
  return resultText(camera, exposure);
}

// The line for a camera with its aperture set and a time on the shutter scale.
std::string lineForShutter(int denominator) {
  Camera camera{};
  camera.set = Set::Aperture;
  Exposure exposure{};
  exposure.shutterDenominator = denominator;
  exposure.meteredSeconds = 1.0f / denominator;
  exposure.correctedSeconds = 1.0f / denominator;
  return resultText(camera, exposure);
}

std::string leftoverOf(int thirds) {
  Exposure exposure{};
  exposure.leftoverThirds = thirds;
  return leftoverText(exposure);
}

}  // namespace

void test_a_time_of_minutes_is_written_as_minutes_and_seconds(void) {
  TEST_ASSERT_EQUAL_STRING("2m 14s", lineForTime(134.0f).c_str());
}

// The last three are times that round up into the next way of writing them.
void test_a_time_is_written_to_suit_its_length(void) {
  TEST_ASSERT_EQUAL_STRING("2.4s", lineForTime(2.4f).c_str());
  TEST_ASSERT_EQUAL_STRING("37s", lineForTime(37.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("4h 12m", lineForTime(15120.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("10s", lineForTime(9.96f).c_str());
  TEST_ASSERT_EQUAL_STRING("1m 0s", lineForTime(59.6f).c_str());
  TEST_ASSERT_EQUAL_STRING("1h 0m", lineForTime(3599.6f).c_str());
}

void test_a_shutter_speed_is_written_as_on_the_dial(void) {
  TEST_ASSERT_EQUAL_STRING("1/125", lineForShutter(125).c_str());
  TEST_ASSERT_EQUAL_STRING("1/8000", lineForShutter(8000).c_str());
  TEST_ASSERT_EQUAL_STRING("1s", lineForShutter(1).c_str());
}

// The leftover is its own piece of text, shown beside the result. A third of
// a stop is written 0.3 and two thirds 0.7, as cameras show them.
void test_the_leftover_is_written_in_thirds_and_left_out_when_exact(void) {
  TEST_ASSERT_EQUAL_STRING("", leftoverOf(0).c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", leftoverOf(1).c_str());
  TEST_ASSERT_EQUAL_STRING("-0.7", leftoverOf(-2).c_str());
  TEST_ASSERT_EQUAL_STRING("+1.3", leftoverOf(4).c_str());
  TEST_ASSERT_EQUAL_STRING("-3.0", leftoverOf(-9).c_str());
}

// 16 s metered on HP5+ is corrected to 37.8 s. The mark is its own piece of
// text; a result that was not lengthened has none.
void test_a_time_lengthened_for_reciprocity_is_marked_r(void) {
  Camera camera{};
  camera.set = Set::Aperture;
  Exposure exposure{};
  exposure.meteredSeconds = 16.0f;
  exposure.correctedSeconds = 37.8f;
  TEST_ASSERT_EQUAL_STRING("38s", resultText(camera, exposure).c_str());
  TEST_ASSERT_EQUAL_STRING("R", reciprocityMark(exposure).c_str());

  exposure.correctedSeconds = 16.0f;
  TEST_ASSERT_EQUAL_STRING("", reciprocityMark(exposure).c_str());
}

void test_a_time_over_24_hours_says_too_long(void) {
  Camera camera{};
  camera.set = Set::Aperture;
  Exposure exposure{};
  exposure.meteredSeconds = 65536.0f;
  exposure.correctedSeconds = 2000000.0f;
  exposure.tooLong = true;

  TEST_ASSERT_EQUAL_STRING("too long", resultText(camera, exposure).c_str());
}

// With the time set, the result is the aperture, written as on a lens.
void test_a_camera_with_its_time_set_is_given_the_aperture(void) {
  Camera camera{};
  camera.set = Set::Time;
  Exposure exposure{};
  exposure.shutterDenominator = 125;
  exposure.meteredSeconds = 1.0f / 125.0f;
  exposure.correctedSeconds = 1.0f / 125.0f;

  exposure.fNumber = 16.0f;
  TEST_ASSERT_EQUAL_STRING("f/16", resultText(camera, exposure).c_str());

  exposure.fNumber = 5.6f;
  TEST_ASSERT_EQUAL_STRING("f/5.6", resultText(camera, exposure).c_str());

  exposure.fNumber = 1024.0f;
  TEST_ASSERT_EQUAL_STRING("f/1024", resultText(camera, exposure).c_str());
}

void test_a_set_aperture_is_written_as_an_f_number(void) {
  Camera camera{};
  camera.set = Set::Aperture;
  camera.fNumber = 256.0f;
  TEST_ASSERT_EQUAL_STRING("f/256", setValueText(camera).c_str());

  camera.fNumber = 5.6f;
  TEST_ASSERT_EQUAL_STRING("f/5.6", setValueText(camera).c_str());
}

void test_a_set_time_is_written_as_a_shutter_speed_or_in_seconds(void) {
  Camera camera{};
  camera.set = Set::Time;
  camera.seconds = 1.0f / 125.0f;
  TEST_ASSERT_EQUAL_STRING("1/125", setValueText(camera).c_str());

  camera.seconds = 1.0f;
  TEST_ASSERT_EQUAL_STRING("1s", setValueText(camera).c_str());

  camera.seconds = 2.0f;
  TEST_ASSERT_EQUAL_STRING("2s", setValueText(camera).c_str());

  camera.seconds = 60.0f;
  TEST_ASSERT_EQUAL_STRING("60s", setValueText(camera).c_str());
}

void test_compensation_is_written_in_thirds_and_left_out_when_zero(void) {
  TEST_ASSERT_EQUAL_STRING("+3.0", compensationText(3.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("+1.3", compensationText(4.0f / 3.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("-0.7", compensationText(-2.0f / 3.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("", compensationText(0.0f).c_str());
}

void test_the_top_line_names_the_camera_its_film_and_rated_iso(void) {
  TEST_ASSERT_EQUAL_STRING("1 HP5+", cameraText(1, "HP5+").c_str());
  TEST_ASSERT_EQUAL_STRING("4 Custom 2", cameraText(4, "Custom 2").c_str());
  TEST_ASSERT_EQUAL_STRING("400", ratedIsoText(400.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("1.2", ratedIsoText(1.2f).c_str());
  TEST_ASSERT_EQUAL_STRING("6400", ratedIsoText(6400.0f).c_str());
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_time_of_minutes_is_written_as_minutes_and_seconds);
  RUN_TEST(test_a_time_is_written_to_suit_its_length);
  RUN_TEST(test_a_shutter_speed_is_written_as_on_the_dial);
  RUN_TEST(test_the_leftover_is_written_in_thirds_and_left_out_when_exact);
  RUN_TEST(test_a_time_lengthened_for_reciprocity_is_marked_r);
  RUN_TEST(test_a_time_over_24_hours_says_too_long);
  RUN_TEST(test_a_camera_with_its_time_set_is_given_the_aperture);
  RUN_TEST(test_a_set_aperture_is_written_as_an_f_number);
  RUN_TEST(test_a_set_time_is_written_as_a_shutter_speed_or_in_seconds);
  RUN_TEST(test_compensation_is_written_in_thirds_and_left_out_when_zero);
  RUN_TEST(test_the_top_line_names_the_camera_its_film_and_rated_iso);
  return UNITY_END();
}
