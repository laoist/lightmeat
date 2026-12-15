#include <unity.h>

#include "input.h"

// What the user did, worked out from the state of the pins over time.

void setUp(void) {}
void tearDown(void) {}

namespace {
bool is(Press expected, Press actual) { return expected == actual; }
}  // namespace

void test_a_short_press_is_a_click_when_it_is_released(void) {
  Switch button;
  TEST_ASSERT_TRUE(is(Press::None, button.update(true, 1000)));
  TEST_ASSERT_TRUE(is(Press::Down, button.update(true, 1030)));
  TEST_ASSERT_TRUE(is(Press::None, button.update(true, 1200)));
  TEST_ASSERT_TRUE(is(Press::None, button.update(false, 1300)));
  TEST_ASSERT_TRUE(is(Press::Click, button.update(false, 1330)));
  TEST_ASSERT_TRUE(is(Press::None, button.update(false, 1400)));
}

// A hold is reported while the switch is still down, 600 ms in, and only once.
// Letting go afterwards is not a click.
void test_a_long_press_is_a_hold_and_not_a_click(void) {
  Switch button;
  button.update(true, 0);
  TEST_ASSERT_TRUE(is(Press::Down, button.update(true, 30)));
  TEST_ASSERT_TRUE(is(Press::None, button.update(true, 600)));
  TEST_ASSERT_TRUE(is(Press::Hold, button.update(true, 640)));
  TEST_ASSERT_TRUE(is(Press::None, button.update(true, 2000)));
  button.update(false, 2100);
  TEST_ASSERT_TRUE(is(Press::None, button.update(false, 2130)));
}

// A switch's contacts chatter for a few milliseconds as they close and open.
void test_contact_bounce_is_not_mistaken_for_presses(void) {
  Switch button;
  TEST_ASSERT_TRUE(is(Press::None, button.update(true, 0)));
  TEST_ASSERT_TRUE(is(Press::None, button.update(false, 3)));
  TEST_ASSERT_TRUE(is(Press::None, button.update(true, 6)));
  TEST_ASSERT_TRUE(is(Press::None, button.update(false, 9)));
  TEST_ASSERT_TRUE(is(Press::None, button.update(true, 12)));
  TEST_ASSERT_TRUE(is(Press::Down, button.update(true, 40)));

  // The same chatter on the way up gives one click.
  button.update(false, 200);
  button.update(true, 203);
  button.update(false, 206);
  TEST_ASSERT_TRUE(is(Press::Click, button.update(false, 240)));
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

// The spec's 30 seconds. The millisecond count wraps round to zero after 49
// days, which must not keep the meter awake or put it to sleep early.
void test_the_meter_is_due_to_sleep_after_30_seconds_untouched(void) {
  TEST_ASSERT_FALSE(dueToSleep(29999, 0, true));
  TEST_ASSERT_TRUE(dueToSleep(30000, 0, true));
  TEST_ASSERT_FALSE(dueToSleep(90000, 0, false));  // set never to sleep

  TEST_ASSERT_FALSE(dueToSleep(10000, 4294960000u, true));  // 17 s across the wrap
  TEST_ASSERT_TRUE(dueToSleep(25000, 4294960000u, true));   // 32 s across the wrap
}

// If nothing looks at the switch for a while (a reading can take seconds), a
// short press that ended in the meantime must not be taken for a hold.
void test_a_click_noticed_late_is_still_a_click(void) {
  Switch button;
  button.update(true, 0);
  TEST_ASSERT_TRUE(is(Press::Down, button.update(true, 30)));
  // Let go at about 300 ms, but not looked at again until 1500 ms.
  TEST_ASSERT_TRUE(is(Press::None, button.update(false, 1500)));
  TEST_ASSERT_TRUE(is(Press::Click, button.update(false, 1530)));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_short_press_is_a_click_when_it_is_released);
  RUN_TEST(test_a_long_press_is_a_hold_and_not_a_click);
  RUN_TEST(test_contact_bounce_is_not_mistaken_for_presses);
  RUN_TEST(test_a_full_click_of_the_knob_counts_once_in_its_direction);
  RUN_TEST(test_a_knob_that_only_wobbles_does_not_count);
  RUN_TEST(test_the_meter_is_due_to_sleep_after_30_seconds_untouched);
  RUN_TEST(test_a_click_noticed_late_is_still_a_click);
  return UNITY_END();
}
