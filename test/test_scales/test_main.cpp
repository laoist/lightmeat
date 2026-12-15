#include <unity.h>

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

void test_a_set_time_steps_along_the_shutter_speeds_and_on_to_60_seconds(void) {
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 60.0f, stepSetSeconds(1.0f / 125.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 250.0f, stepSetSeconds(1.0f / 125.0f, -1));
  TEST_ASSERT_EQUAL_FLOAT(2.0f, stepSetSeconds(1.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(15.0f, stepSetSeconds(8.0f, 1));
  TEST_ASSERT_EQUAL_FLOAT(60.0f, stepSetSeconds(30.0f, 2));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, stepSetSeconds(1.0f / 8000.0f, -1));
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

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_rated_iso_steps_in_thirds_from_1_to_6400);
  RUN_TEST(test_compensation_steps_in_thirds_from_minus_5_to_plus_20);
  RUN_TEST(test_aperture_steps_in_thirds_from_f1_to_f1024);
  RUN_TEST(test_a_set_time_steps_along_the_shutter_speeds_and_on_to_60_seconds);
  RUN_TEST(test_a_custom_films_threshold_and_exponent_step_within_their_limits);
  return UNITY_END();
}
