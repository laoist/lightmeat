#include <unity.h>

#include "chip.h"
#include "fake_parts.h"

// The meter from waking to sleeping and back, with nobody waking it by hand:
// a run, the chip's stand-in and the fake parts together (docs/spec-v1.md,
// "Power and memory").

void setUp(void) {}
void tearDown(void) {}

namespace {

const ControlStates kUntouched = {false, false, false, false, 0, false};
const ControlStates kReadingButtonDown = {true, false, false, false, 0, false};
const ControlStates kSettingsButtonDown = {false, false, false, false, 0, true};
const ControlStates kAllClosed = {true, true, true, true, 0, false};
const ControlStates kAllButOneClosed = {true, true, true, false, 0, false};

// Holds the controls in one state from `fromMs` to `toMs`, looked at every
// 10 ms as the loop would, asleep or awake.
void holdFor(Chip& chip, FakeParts& parts, const ControlStates& states, uint32_t fromMs,
             uint32_t toMs) {
  parts.now = states;
  // Counted by time gone, so that it can cross the millisecond count's wrap.
  for (uint32_t gone = 0; gone <= toMs - fromMs; gone += 10) chip.step(fromMs + gone);
}

// Turns the knob by whole clicks, with its contacts back at rest.
void turn(Chip& chip, FakeParts& parts, int clicks, uint32_t ms) {
  parts.now = kUntouched;
  parts.now.knobClicks = clicks;
  chip.step(ms);
}

// Closes every control and keeps them closed until the meter sleeps, and
// answers when that was. Closing them is itself a touch, so the moment is
// taken from the meter and not worked out; what the tests check is the 10
// seconds that follow it.
uint32_t closeEveryControlUntilAsleep(Chip& chip, FakeParts& parts, uint32_t fromMs) {
  parts.now = kAllClosed;
  uint32_t gone = 0;
  while (!chip.asleep() && gone < 120000) chip.step(fromMs + (gone += 10));
  TEST_ASSERT_TRUE(chip.asleep());
  return fromMs + gone;
}

}  // namespace

// Switched on and never touched, the meter sleeps after 60 seconds: awake at
// 59, asleep by 61. The reading button then wakes it and takes a reading in
// the same press.
void test_the_reading_button_wakes_a_sleeping_meter_and_a_reading_begins(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(0);
  holdFor(chip, parts, kUntouched, 10, 59000);
  TEST_ASSERT_FALSE(chip.asleep());
  holdFor(chip, parts, kUntouched, 59010, 61000);
  TEST_ASSERT_TRUE(chip.asleep());

  holdFor(chip, parts, kUntouched, 61010, 70000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  holdFor(chip, parts, kReadingButtonDown, 70010, 70100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
}

// A new meter is at f/8, and f/9 is the next aperture. The turn that woke the
// meter leaves it at f/8; the turn after that counts.
void test_the_knob_wakes_a_sleeping_meter_and_changes_nothing(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(0);
  holdFor(chip, parts, kUntouched, 10, 61000);
  TEST_ASSERT_TRUE(chip.asleep());

  // The knob mid-turn, as the board sees it: one contact closes, and the
  // click it completes arrives later.
  holdFor(chip, parts, {false, false, true, false, 0, false}, 70000, 70050);
  TEST_ASSERT_FALSE(chip.asleep());
  turn(chip, parts, 1, 70060);
  holdFor(chip, parts, kUntouched, 70070, 70200);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  turn(chip, parts, 1, 70300);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
}

// A button pressed in a bag. Pressed from 0.11 s it takes one reading, and 60
// seconds on the meter sleeps with the button left out of the controls that
// can wake it: asleep by 70 s. It stays left out until something else wakes
// the meter, so letting it go and pressing it again does nothing.
void test_a_button_held_as_the_meter_sleeps_does_not_wake_it_even_when_pressed_again(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(0);
  holdFor(chip, parts, kUntouched, 10, 100);
  holdFor(chip, parts, kReadingButtonDown, 110, 70000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, parts, kReadingButtonDown, 70010, 80000);
  TEST_ASSERT_TRUE(chip.asleep());

  holdFor(chip, parts, kUntouched, 80010, 81000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, parts, kReadingButtonDown, 81010, 82000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);

  // The knob still wakes it.
  holdFor(chip, parts, kUntouched, 82010, 83000);
  holdFor(chip, parts, {false, false, false, true, 0, false}, 83010, 83050);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);

  // Let go at 83.06 s, it is asleep again by 145 s, and now that something
  // else has woken it the button wakes it as before.
  holdFor(chip, parts, kUntouched, 83060, 145000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, parts, kReadingButtonDown, 150000, 150100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
}

// The settings button cannot wake the meter: the reading button and the knob
// do that. Never touched, the meter is asleep by 61 s. A press of the settings
// button then lights nothing, and is not kept for later: the reading button
// wakes the meter on the main screen, with the settings shut.
void test_the_settings_button_does_not_wake_a_sleeping_meter(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(0);
  holdFor(chip, parts, kUntouched, 10, 61000);
  TEST_ASSERT_TRUE(chip.asleep());
  int shows = parts.shows;

  holdFor(chip, parts, kSettingsButtonDown, 70000, 72000);
  holdFor(chip, parts, kUntouched, 72010, 73000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(shows, parts.shows);

  holdFor(chip, parts, kReadingButtonDown, 73010, 73100);
  holdFor(chip, parts, kUntouched, 73110, 73200);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// The settings button pressed in a bag. Pressed from 0.11 s it opens the
// settings, and 60 seconds on the meter sleeps all the same: awake at 59 s,
// asleep by 61 s. Still pressed, let go or pressed again, it does not wake the
// meter. The knob does, and the meter wakes on the main screen.
void test_the_settings_button_kept_pressed_as_the_meter_sleeps_keeps_nothing_awake(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(0);
  holdFor(chip, parts, kUntouched, 10, 100);
  holdFor(chip, parts, kSettingsButtonDown, 110, 59000);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_FALSE(chip.asleep());
  holdFor(chip, parts, kSettingsButtonDown, 59010, 61000);
  TEST_ASSERT_TRUE(chip.asleep());

  holdFor(chip, parts, kSettingsButtonDown, 61010, 80000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, parts, kUntouched, 80010, 81000);
  holdFor(chip, parts, kSettingsButtonDown, 81010, 82000);
  holdFor(chip, parts, kUntouched, 82010, 83000);
  TEST_ASSERT_TRUE(chip.asleep());

  holdFor(chip, parts, {false, false, false, true, 0, false}, 83010, 83050);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// Asleep, the program is not running. The button held as the meter sleeps
// cannot wake it, so when it is let go and pressed again nothing happens at
// all: awake, that press would take a reading, change the screen and, 3
// seconds on, be stored.
void test_nothing_is_asked_of_the_run_while_the_meter_is_asleep(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(0);
  holdFor(chip, parts, kUntouched, 10, 100);
  holdFor(chip, parts, kReadingButtonDown, 110, 70000);
  TEST_ASSERT_TRUE(chip.asleep());
  int shows = parts.shows;
  int writes = parts.writes;

  holdFor(chip, parts, kUntouched, 70010, 71000);
  holdFor(chip, parts, kReadingButtonDown, 71010, 71500);
  holdFor(chip, parts, kUntouched, 71510, 76000);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(writes, parts.writes);
}

// The simulator's page reports whole clicks of the knob and never its turning
// contacts. A click closes both contacts in turn, so it wakes the meter if
// either may. Here the knob is left between clicks, one contact closed, from
// switching on: it is waited for 2 seconds, and 60 seconds on the meter sleeps
// with that contact left out, asleep by 70 s. Then the knob is turned a click.
void test_the_knob_turned_a_whole_click_wakes_the_meter_if_either_turning_contact_may(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(0);
  holdFor(chip, parts, {false, false, false, true, 0, false}, 10, 70000);
  TEST_ASSERT_TRUE(chip.asleep());

  turn(chip, parts, 1, 71000);
  TEST_ASSERT_FALSE(chip.asleep());
}

// With both contacts closed as it sleeps, neither may wake it, so a click does
// not. The push of the knob still does.
void test_the_knob_turned_a_whole_click_does_not_wake_the_meter_if_neither_contact_may(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(0);
  holdFor(chip, parts, {false, false, true, true, 0, false}, 10, 70000);
  TEST_ASSERT_TRUE(chip.asleep());

  turn(chip, parts, 1, 71000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, parts, {false, true, false, false, 0, false}, 72000, 72050);
  TEST_ASSERT_FALSE(chip.asleep());
}

// With every control closed as it sleeps nothing could wake the meter, so it
// wakes by itself after 10 seconds. One control is let go a second after it
// sleeps, pressed again and let go again, and nothing comes of that until the
// 10 seconds are up: asleep at 9, awake with the screen lit by 11.
void test_with_every_control_closed_as_it_sleeps_nothing_wakes_it_until_10_seconds_have_passed(
    void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(0);
  uint32_t slept = closeEveryControlUntilAsleep(chip, parts, 0);
  int shows = parts.shows;

  holdFor(chip, parts, kAllClosed, slept + 10, slept + 1000);
  holdFor(chip, parts, kAllButOneClosed, slept + 1010, slept + 3000);
  holdFor(chip, parts, kAllClosed, slept + 3010, slept + 5000);
  holdFor(chip, parts, kAllButOneClosed, slept + 5010, slept + 9000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  holdFor(chip, parts, kAllButOneClosed, slept + 9010, slept + 11000);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
}

// Still all closed when the 10 seconds are up, it sleeps again at once without
// lighting the screen, and looks again 10 seconds later. All are held closed
// for 25 seconds, through the looks at 10 and 20. Then one is let go, and the
// meter wakes at the look at 30: asleep at 29, awake by 31.
void test_still_closed_after_10_seconds_it_sleeps_again_at_once_and_wakes_once_one_is_let_go(
    void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(0);
  uint32_t slept = closeEveryControlUntilAsleep(chip, parts, 0);
  int shows = parts.shows;
  int writes = parts.writes;

  holdFor(chip, parts, kAllClosed, slept + 10, slept + 25000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(writes, parts.writes);

  holdFor(chip, parts, kAllButOneClosed, slept + 25010, slept + 29000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  holdFor(chip, parts, kAllButOneClosed, slept + 29010, slept + 31000);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
}

// The millisecond count wraps round to zero after 49 days (at 4294967296),
// which must not wake the meter early or leave it asleep. It is switched on 68
// seconds before the wrap (at 4294899296) with every control closed. Stuck
// controls are waited for 2 seconds and it sleeps 60 seconds after the last
// touch, so it sleeps a few seconds before the wrap and its 10 seconds end
// after it.
void test_the_10_seconds_are_kept_when_the_millisecond_count_wraps(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.switchOn(4294899296u);
  uint32_t slept = closeEveryControlUntilAsleep(chip, parts, 4294899296u);
  TEST_ASSERT_TRUE(slept > 4294899296u);  // it slept before the wrap
  TEST_ASSERT_TRUE(slept + 10000u < 4294899296u);  // and the 10 seconds end after it

  holdFor(chip, parts, kAllClosed, slept + 10, slept + 1000);
  holdFor(chip, parts, kAllButOneClosed, slept + 1010, slept + 9000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, parts, kAllButOneClosed, slept + 9010, slept + 11000);
  TEST_ASSERT_FALSE(chip.asleep());
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_the_reading_button_wakes_a_sleeping_meter_and_a_reading_begins);
  RUN_TEST(test_the_knob_wakes_a_sleeping_meter_and_changes_nothing);
  RUN_TEST(test_a_button_held_as_the_meter_sleeps_does_not_wake_it_even_when_pressed_again);
  RUN_TEST(test_the_settings_button_does_not_wake_a_sleeping_meter);
  RUN_TEST(test_the_settings_button_kept_pressed_as_the_meter_sleeps_keeps_nothing_awake);
  RUN_TEST(test_nothing_is_asked_of_the_run_while_the_meter_is_asleep);
  RUN_TEST(test_the_knob_turned_a_whole_click_wakes_the_meter_if_either_turning_contact_may);
  RUN_TEST(test_the_knob_turned_a_whole_click_does_not_wake_the_meter_if_neither_contact_may);
  RUN_TEST(test_with_every_control_closed_as_it_sleeps_nothing_wakes_it_until_10_seconds_have_passed);
  RUN_TEST(test_still_closed_after_10_seconds_it_sleeps_again_at_once_and_wakes_once_one_is_let_go);
  RUN_TEST(test_the_10_seconds_are_kept_when_the_millisecond_count_wraps);
  return UNITY_END();
}
