// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include "input.h"

// What the user did, worked out from the state of the pins over time.

void setUp(void) {}
void tearDown(void) {}

// A press is answered once, as it begins. Nothing is answered while it lasts or
// when it ends.
void test_a_press_is_answered_once_as_it_begins(void) {
  Switch button;
  TEST_ASSERT_FALSE(button.update(true, 1000));
  TEST_ASSERT_TRUE(button.update(true, 1030));
  TEST_ASSERT_FALSE(button.update(true, 1200));
  TEST_ASSERT_FALSE(button.update(false, 1300));
  TEST_ASSERT_FALSE(button.update(false, 1330));
  TEST_ASSERT_FALSE(button.update(false, 1400));
}

// Nothing depends on how long a press lasts: kept down for two seconds, it has
// answered the same once, and answers nothing more.
void test_a_long_press_answers_no_more_than_a_short_one(void) {
  Switch button;
  button.update(true, 0);
  TEST_ASSERT_TRUE(button.update(true, 30));
  TEST_ASSERT_FALSE(button.update(true, 600));
  TEST_ASSERT_FALSE(button.update(true, 640));
  TEST_ASSERT_FALSE(button.update(true, 2000));
  button.update(false, 2100);
  TEST_ASSERT_FALSE(button.update(false, 2130));
  TEST_ASSERT_FALSE(button.update(false, 2200));
}

// A switch's contacts chatter for a few milliseconds as they close and open.
void test_contact_bounce_is_not_mistaken_for_presses(void) {
  Switch button;
  TEST_ASSERT_FALSE(button.update(true, 0));
  TEST_ASSERT_FALSE(button.update(false, 3));
  TEST_ASSERT_FALSE(button.update(true, 6));
  TEST_ASSERT_FALSE(button.update(false, 9));
  TEST_ASSERT_FALSE(button.update(true, 12));
  TEST_ASSERT_TRUE(button.update(true, 40));

  // The same chatter on the way up is no new press.
  TEST_ASSERT_FALSE(button.update(false, 200));
  TEST_ASSERT_FALSE(button.update(true, 203));
  TEST_ASSERT_FALSE(button.update(false, 206));
  TEST_ASSERT_FALSE(button.update(false, 240));

  // The next press counts.
  button.update(true, 300);
  TEST_ASSERT_TRUE(button.update(true, 330));
}

// Turning one way, contact A closes first; the other way, contact B does.
void test_a_full_click_of_the_knob_counts_once_in_its_direction(void) {
  Knob knob;
  TEST_ASSERT_EQUAL(0, knob.update(true, false));
  TEST_ASSERT_EQUAL(0, knob.update(true, true));
  TEST_ASSERT_EQUAL(0, knob.update(false, true));
  TEST_ASSERT_EQUAL(1, knob.update(false, false));

  TEST_ASSERT_EQUAL(0, knob.update(false, true));
  TEST_ASSERT_EQUAL(0, knob.update(true, true));
  TEST_ASSERT_EQUAL(0, knob.update(true, false));
  TEST_ASSERT_EQUAL(-1, knob.update(false, false));

  // Reading the same state twice changes nothing.
  TEST_ASSERT_EQUAL(0, knob.update(false, false));
}

// A contact that chatters, or a knob nudged and let go, is not a click.
void test_a_knob_that_only_wobbles_does_not_count(void) {
  Knob knob;
  TEST_ASSERT_EQUAL(0, knob.update(true, false));
  TEST_ASSERT_EQUAL(0, knob.update(false, false));
  TEST_ASSERT_EQUAL(0, knob.update(true, false));
  TEST_ASSERT_EQUAL(0, knob.update(true, true));
  TEST_ASSERT_EQUAL(0, knob.update(true, false));
  TEST_ASSERT_EQUAL(0, knob.update(false, false));
}

// A switch found pressed already, as a reading ends or after a wake, was
// pressed while the controls did nothing. That press answers nothing, however
// long it lasts. The next one counts.
void test_a_switch_that_starts_out_pressed_answers_nothing_for_that_press(void) {
  Switch button(true);
  TEST_ASSERT_FALSE(button.update(true, 0));
  TEST_ASSERT_FALSE(button.update(true, 30));
  TEST_ASSERT_FALSE(button.update(true, 3000));
  TEST_ASSERT_FALSE(button.update(false, 3100));
  TEST_ASSERT_FALSE(button.update(false, 3130));

  button.update(true, 3200);
  TEST_ASSERT_TRUE(button.update(true, 3230));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_press_is_answered_once_as_it_begins);
  RUN_TEST(test_a_long_press_answers_no_more_than_a_short_one);
  RUN_TEST(test_contact_bounce_is_not_mistaken_for_presses);
  RUN_TEST(test_a_full_click_of_the_knob_counts_once_in_its_direction);
  RUN_TEST(test_a_knob_that_only_wobbles_does_not_count);
  RUN_TEST(test_a_switch_that_starts_out_pressed_answers_nothing_for_that_press);
  return UNITY_END();
}
