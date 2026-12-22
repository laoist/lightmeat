// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include "screen_text.h"

// How the meter writes its numbers. The wording is fixed by docs/spec-v1.md.
// Which number the screen shows, and every word on it, is tested through a
// meter in test/test_meter.

void setUp(void) {}
void tearDown(void) {}

void test_a_time_of_minutes_is_written_as_minutes_and_seconds(void) {
  TEST_ASSERT_EQUAL_STRING("2m 14s", timeText(134.0f).c_str());
}

// The last three are times that round up into the next way of writing them.
void test_a_time_is_written_to_suit_its_length(void) {
  TEST_ASSERT_EQUAL_STRING("2.4s", timeText(2.4f).c_str());
  TEST_ASSERT_EQUAL_STRING("37s", timeText(37.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("4h 12m", timeText(15120.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("10s", timeText(9.96f).c_str());
  TEST_ASSERT_EQUAL_STRING("1m 0s", timeText(59.6f).c_str());
  TEST_ASSERT_EQUAL_STRING("1h 0m", timeText(3599.6f).c_str());
}

// HP5+ lengthens 16 s to 16^1.31 = 37.8 s, which is shown to the second.
void test_a_time_is_rounded_to_what_is_shown(void) {
  TEST_ASSERT_EQUAL_STRING("38s", timeText(37.8f).c_str());
}

void test_a_shutter_speed_is_written_as_on_the_dial(void) {
  TEST_ASSERT_EQUAL_STRING("1/125", shutterText(125).c_str());
  TEST_ASSERT_EQUAL_STRING("1/8000", shutterText(8000).c_str());
  TEST_ASSERT_EQUAL_STRING("1s", shutterText(1).c_str());
}

// The times over a second that can be set are whole seconds, and a custom
// film's threshold can be half a second.
void test_a_set_time_or_a_threshold_is_written_in_seconds(void) {
  TEST_ASSERT_EQUAL_STRING("2s", secondsText(2.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("60s", secondsText(60.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("0.5s", secondsText(0.5f).c_str());
}

// The set times past 60 s are written short, as a number and one letter
// (docs/spec-v1.md, "Cameras"): 2m, 4m, 8m, 15m, 30m, 1h, 2h, 4h, 8h and 16h.
// A minute is 60 s and an hour is 3600 s, so 15 m is 900 s, an hour is 3600 s
// and 16 h is 57 600 s.
void test_a_time_of_whole_minutes_or_hours_is_written_as_its_number_and_one_letter(void) {
  const struct {
    float seconds;
    const char* written;
  } each[] = {
      {  120.0f, "2m" },
      {  240.0f, "4m" },
      {  480.0f, "8m" },
      {  900.0f, "15m"},
      { 1800.0f, "30m"},
      { 3600.0f, "1h" },
      { 7200.0f, "2h" },
      {14400.0f, "4h" },
      {28800.0f, "8h" },
      {57600.0f, "16h"},
  };
  for (const auto& one : each) {
    TEST_ASSERT_EQUAL_STRING(one.written, minutesOrHoursText(one.seconds).c_str());
  }
}

void test_an_aperture_is_written_as_an_f_number(void) {
  TEST_ASSERT_EQUAL_STRING("f/16", apertureText(16.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("f/5.6", apertureText(5.6f).c_str());
  TEST_ASSERT_EQUAL_STRING("f/256", apertureText(256.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("f/1024", apertureText(1024.0f).c_str());
}

// A third of a stop is written 0.3 and two thirds 0.7, as cameras show them.
// A leftover and a compensation are both written this way. None at all is
// "0.0", which the screen shows only while the knob is on the compensation.
void test_thirds_of_a_stop_are_written_as_cameras_show_them(void) {
  TEST_ASSERT_EQUAL_STRING("0.0", thirdsText(0).c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", thirdsText(1).c_str());
  TEST_ASSERT_EQUAL_STRING("-0.7", thirdsText(-2).c_str());
  TEST_ASSERT_EQUAL_STRING("+1.3", thirdsText(4).c_str());
  TEST_ASSERT_EQUAL_STRING("+3.0", thirdsText(9).c_str());
  TEST_ASSERT_EQUAL_STRING("-3.0", thirdsText(-9).c_str());
}

void test_an_iso_is_written_as_a_bare_number(void) {
  TEST_ASSERT_EQUAL_STRING("400", isoText(400.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("1.2", isoText(1.2f).c_str());
  TEST_ASSERT_EQUAL_STRING("6400", isoText(6400.0f).c_str());
}

// An exponent moves in steps of 0.01, from 1.00 to 2.00.
void test_an_exponent_is_written_to_two_places(void) {
  TEST_ASSERT_EQUAL_STRING("1.00", exponentText(1.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("1.31", exponentText(1.31f).c_str());
}

// Calibration moves in tenths of a stop, from -5 to +5, and the EV beside it
// moves with it, so both are written to a tenth. The calibration has its sign.
void test_a_calibration_and_an_ev_are_written_to_a_tenth(void) {
  TEST_ASSERT_EQUAL_STRING("+0.3", stopsText(0.3f).c_str());
  TEST_ASSERT_EQUAL_STRING("-5.0", stopsText(-5.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("15.3", evText(15.3f).c_str());
  TEST_ASSERT_EQUAL_STRING("-12.3", evText(-12.3f).c_str());
}

// An EV a hair under zero rounds to zero, which has no sign.
void test_an_ev_that_rounds_to_zero_has_no_minus_sign(void) {
  TEST_ASSERT_EQUAL_STRING("0.0", evText(-0.04f).c_str());
  TEST_ASSERT_EQUAL_STRING("0.0", evText(-0.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("0.0", evText(0.04f).c_str());
  TEST_ASSERT_EQUAL_STRING("-0.1", evText(-0.06f).c_str());
}

// How far through a list the knob is: the place, counted from 1, and how many
// there are (docs/spec-v1.md, "Screen and controls").
void test_a_place_in_a_list_is_written_with_how_many_there_are(void) {
  TEST_ASSERT_EQUAL_STRING("12/42", placeText(12, 42).c_str());
  TEST_ASSERT_EQUAL_STRING("1/42", placeText(1, 42).c_str());
  TEST_ASSERT_EQUAL_STRING("100/100", placeText(100, 100).c_str());
}

// The light on the sensor, in lux, for the diagnostics screen (docs/spec-v1.md,
// "Screen and controls"): to a hundredth under 10, to a tenth under 100 and
// whole from there, so that it has three figures or so from moonlight to
// sunlight. It is rounded first, so one that rounds up moves to the next way
// of writing it. It is never written longer than six digits, and a light less
// than none is none.
void test_a_light_in_lux_is_written_to_suit_its_size(void) {
  TEST_ASSERT_EQUAL_STRING("0.03", luxText(0.034f).c_str());
  TEST_ASSERT_EQUAL_STRING("5.25", luxText(5.25f).c_str());
  TEST_ASSERT_EQUAL_STRING("10.0", luxText(9.996f).c_str());
  TEST_ASSERT_EQUAL_STRING("58.9", luxText(58.9f).c_str());
  TEST_ASSERT_EQUAL_STRING("100", luxText(99.96f).c_str());
  TEST_ASSERT_EQUAL_STRING("1884", luxText(1884.4f).c_str());
  TEST_ASSERT_EQUAL_STRING("120000", luxText(120000.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("999999", luxText(2000000.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("0.00", luxText(0.0f).c_str());
  TEST_ASSERT_EQUAL_STRING("0.00", luxText(-1.0f).c_str());
}

// The knob's clicks on the diagnostics screen: more with its sign, less with
// its sign, and none as a bare 0.
void test_a_count_that_goes_either_way_is_written_with_its_sign(void) {
  TEST_ASSERT_EQUAL_STRING("+3", countText(3).c_str());
  TEST_ASSERT_EQUAL_STRING("-2", countText(-2).c_str());
  TEST_ASSERT_EQUAL_STRING("0", countText(0).c_str());
  TEST_ASSERT_EQUAL_STRING("+99", countText(99).c_str());
}

// The battery's voltage on the diagnostics screen, from its millivolts: in
// volts to a hundredth, which is cut and not rounded, so that 3.499 V, which
// is under the line a battery is low at, is never written as the line itself.
void test_a_voltage_is_written_in_volts_to_a_hundredth_cut_short(void) {
  TEST_ASSERT_EQUAL_STRING("3.87 V", voltsText(3870).c_str());
  TEST_ASSERT_EQUAL_STRING("4.20 V", voltsText(4200).c_str());
  TEST_ASSERT_EQUAL_STRING("3.49 V", voltsText(3499).c_str());
  TEST_ASSERT_EQUAL_STRING("3.00 V", voltsText(3005).c_str());
  TEST_ASSERT_EQUAL_STRING("0.02 V", voltsText(20).c_str());
  TEST_ASSERT_EQUAL_STRING("0.00 V", voltsText(0).c_str());
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_time_of_minutes_is_written_as_minutes_and_seconds);
  RUN_TEST(test_a_time_is_written_to_suit_its_length);
  RUN_TEST(test_a_time_is_rounded_to_what_is_shown);
  RUN_TEST(test_a_shutter_speed_is_written_as_on_the_dial);
  RUN_TEST(test_a_set_time_or_a_threshold_is_written_in_seconds);
  RUN_TEST(test_a_time_of_whole_minutes_or_hours_is_written_as_its_number_and_one_letter);
  RUN_TEST(test_an_aperture_is_written_as_an_f_number);
  RUN_TEST(test_thirds_of_a_stop_are_written_as_cameras_show_them);
  RUN_TEST(test_an_iso_is_written_as_a_bare_number);
  RUN_TEST(test_an_exponent_is_written_to_two_places);
  RUN_TEST(test_a_calibration_and_an_ev_are_written_to_a_tenth);
  RUN_TEST(test_an_ev_that_rounds_to_zero_has_no_minus_sign);
  RUN_TEST(test_a_place_in_a_list_is_written_with_how_many_there_are);
  RUN_TEST(test_a_light_in_lux_is_written_to_suit_its_size);
  RUN_TEST(test_a_count_that_goes_either_way_is_written_with_its_sign);
  RUN_TEST(test_a_voltage_is_written_in_volts_to_a_hundredth_cut_short);
  return UNITY_END();
}
