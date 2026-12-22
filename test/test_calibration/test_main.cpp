// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cmath>

#include "calibration.h"

// The meter's calibration and its lock (lib/meter/calibration.h), each rule at
// their own interface. What the rows of the settings and the stored block make
// of them is in test_meter and test_saved.
//
// A calibration is a figure in tenths of a stop from -5 to +5, a click of the
// knob to each (docs/spec-v1.md, "Screen and controls").

void setUp(void) {}
void tearDown(void) {}

// "Not set" is not "+0.0": there is no figure, though nothing is added either
// way. A turn of no clicks is no turn.
void test_a_new_meter_has_no_calibration_and_a_turn_of_no_clicks_sets_none(void) {
  Calibration calibration;
  TEST_ASSERT_FALSE(calibration.stops().has_value());
  calibration.turn(0);
  TEST_ASSERT_FALSE(calibration.stops().has_value());
}

// Three clicks from nothing added are +0.3, and three back are +0.0, which is
// a calibration.
void test_a_first_turn_is_counted_from_nothing_added(void) {
  Calibration calibration;
  calibration.turn(3);
  TEST_ASSERT_EQUAL_FLOAT(0.3f, calibration.stops().value_or(NAN));
  calibration.turn(-3);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, calibration.stops().value_or(NAN));
}

void test_a_turn_stops_at_each_end_of_the_scale(void) {
  Calibration calibration;
  calibration.turn(73);
  TEST_ASSERT_EQUAL_FLOAT(5.0f, calibration.stops().value_or(NAN));
  calibration.turn(-200);
  TEST_ASSERT_EQUAL_FLOAT(-5.0f, calibration.stops().value_or(NAN));
}

// So that the row can be closed and opened to be turned again.
void test_a_first_figure_leaves_the_lock_off_until_it_is_locked(void) {
  Calibration calibration;
  calibration.turn(3);
  TEST_ASSERT_FALSE(calibration.locked());
  calibration.turn(1);
  TEST_ASSERT_EQUAL_FLOAT(0.4f, calibration.stops().value_or(NAN));
  calibration.lock();
  TEST_ASSERT_TRUE(calibration.locked());
}

// Whichever way the lock was left, there is nothing for it to lock, and the
// first figure leaves it off.
void test_with_no_figure_there_is_nothing_to_lock(void) {
  for (int flips = 0; flips <= 2; flips++) {
    Calibration calibration;
    TEST_ASSERT_FALSE(calibration.locked());
    calibration.lock();
    TEST_ASSERT_FALSE(calibration.locked());
    for (int i = 0; i < flips; i++) {
      calibration.flipLock();
      TEST_ASSERT_FALSE(calibration.locked());
    }
    calibration.turn(3);
    TEST_ASSERT_FALSE(calibration.locked());
  }
}

// The lock is not stored, so a restored calibration has it on.
void test_a_restored_calibration_starts_locked_and_turns_only_once_unlocked(void) {
  Calibration calibration = Calibration::restored(-0.7f);
  TEST_ASSERT_TRUE(calibration.locked());
  calibration.turn(1);
  TEST_ASSERT_EQUAL_FLOAT(-0.7f, calibration.stops().value_or(NAN));

  calibration.flipLock();
  TEST_ASSERT_FALSE(calibration.locked());
  calibration.turn(1);
  TEST_ASSERT_EQUAL_FLOAT(-0.6f, calibration.stops().value_or(NAN));
  calibration.flipLock();
  TEST_ASSERT_TRUE(calibration.locked());
}

// It is not moved onto the scale, as a setting is (docs/adr/0009): past an
// end, between two figures, and no number at all.
void test_a_stored_figure_that_is_not_on_the_scale_is_no_calibration(void) {
  for (float stops : {-5.0f, 0.0f, 5.0f}) {
    TEST_ASSERT_EQUAL_FLOAT(stops, Calibration::restored(stops).stops().value_or(NAN));
  }
  for (float stops : {5.1f, -5.1f, 7.3f, 0.34f, NAN, INFINITY, -INFINITY}) {
    TEST_ASSERT_FALSE(Calibration::restored(stops).stops().has_value());
  }
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_new_meter_has_no_calibration_and_a_turn_of_no_clicks_sets_none);
  RUN_TEST(test_a_first_turn_is_counted_from_nothing_added);
  RUN_TEST(test_a_turn_stops_at_each_end_of_the_scale);
  RUN_TEST(test_a_first_figure_leaves_the_lock_off_until_it_is_locked);
  RUN_TEST(test_with_no_figure_there_is_nothing_to_lock);
  RUN_TEST(test_a_restored_calibration_starts_locked_and_turns_only_once_unlocked);
  RUN_TEST(test_a_stored_figure_that_is_not_on_the_scale_is_no_calibration);
  return UNITY_END();
}
