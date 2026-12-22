// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include "driver_unity.h"
#include "showing.h"

// What is on the screen, and when it is shown again (docs/spec-v1.md, "Screen
// and controls"), on a meter and a screen alone: each test says what time it
// is. That the run shows the right thing at the right moment is test_run's.

void setUp(void) {}
void tearDown(void) {}

namespace {
// A new meter whose battery reads 3.30 V, under the 3.50 V at which it is low.
Meter meterWithALowBattery() {
  Meter meter = newMeter();
  meter.battery.see(3300);
  return meter;
}
}  // namespace

// A meter that nothing changes is shown once, however often it is looked at.
// A change to it is shown at the next look, and once.
void test_a_change_to_the_meter_is_shown_at_the_next_look_and_only_once(void) {
  FakeParts parts;
  Showing showing(parts);
  Meter meter = newMeter();
  showing.show(meter, 0);
  for (uint32_t ms = 10; ms <= 10000; ms += 10) showing.look(meter, true, ms);
  TEST_ASSERT_EQUAL(1, parts.shows);

  turn(meter, 1);
  showing.look(meter, true, 10010);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  showing.look(meter, true, 10020);
  TEST_ASSERT_EQUAL(2, parts.shows);
}

// The screen is worked out and compared only at a look that is told the meter
// may have changed. A change nobody spoke of waits for the next that is.
void test_a_change_waits_for_a_look_that_is_told_there_may_be_one(void) {
  FakeParts parts;
  Showing showing(parts);
  Meter meter = newMeter();
  showing.show(meter, 0);
  turn(meter, 1);
  showing.look(meter, false, 10);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  showing.look(meter, true, 20);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
}

// The switch-on picture shows for a second (docs/spec-v1.md). What changes
// meanwhile does not take its place: here the battery is found low half a
// second in. The main screen that follows says so.
void test_the_switch_on_picture_has_its_second_whatever_changes_meanwhile(void) {
  FakeParts parts;
  Showing showing(parts);
  Meter meter = newMeter();
  showing.switchOnPicture(0);
  TEST_ASSERT_TRUE(showing.pictureShows());
  meter.battery.see(3300);
  showing.look(meter, true, 500);
  showing.look(meter, true, 990);
  TEST_ASSERT_TRUE(parts.shown.mark);
  TEST_ASSERT_EQUAL(1, parts.shows);

  showing.look(meter, true, 1000);
  TEST_ASSERT_FALSE(showing.pictureShows());
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_TRUE(parts.shown.batteryLow);
  TEST_ASSERT_EQUAL(2, parts.shows);
}

// A control that is used ends the picture early.
void test_showing_the_meter_ends_the_switch_on_picture(void) {
  FakeParts parts;
  Showing showing(parts);
  Meter meter = newMeter();
  showing.switchOnPicture(0);
  showing.show(meter, 300);
  TEST_ASSERT_FALSE(showing.pictureShows());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// While the battery is low the battery mark has the rated ISO's place for the
// last second of every four, counted from when the screen was shown: from 3 s
// to 4 s, from 7 s to 8 s and on. Each change of place is one showing, and
// nothing else on the screen is different. The second time round, the
// millisecond count wraps to zero in the mark's first turn, 3.5 s in, and the
// third time in the ISO's second, 5.5 s in: neither makes a difference.
//
// The turns go by the clock alone: no look here says that the meter may have
// changed.
void test_a_low_battery_has_the_mark_in_the_isos_place_for_the_last_second_of_every_four(void) {
  for (uint32_t shownAt : {0u, 0u - 3500u, 0u - 5500u}) {
    FakeParts parts;
    Showing showing(parts);
    Meter meter = meterWithALowBattery();
    showing.show(meter, shownAt);
    const ScreenText isos = parts.shown;
    TEST_ASSERT_TRUE(isos.batteryLow);
    TEST_ASSERT_FALSE(isos.batteryMark);
    for (int round = 0; round < 3; round++) {
      uint32_t began = shownAt + 4000 * round;
      showing.look(meter, false, began + 2990);
      TEST_ASSERT_TRUE(parts.shown == isos);
      TEST_ASSERT_EQUAL(1 + 2 * round, parts.shows);
      showing.look(meter, false, began + 3000);
      TEST_ASSERT_TRUE(parts.shown.batteryMark);
      TEST_ASSERT_EQUAL(2 + 2 * round, parts.shows);
      ScreenText marks = parts.shown;
      marks.batteryMark = false;
      TEST_ASSERT_TRUE(marks == isos);
      showing.look(meter, false, began + 3990);
      TEST_ASSERT_EQUAL(2 + 2 * round, parts.shows);
      showing.look(meter, false, began + 4000);
      TEST_ASSERT_TRUE(parts.shown == isos);
      TEST_ASSERT_EQUAL(3 + 2 * round, parts.shows);
    }
  }
}

// A round starts at every showing, one that changes nothing on the screen
// among them, as a turn at the end of a scale does. Shown again 2 s into a
// round, the mark comes 3 s after that, at 5 s, and not at 3 s.
void test_showing_the_meter_unchanged_starts_a_round_again(void) {
  FakeParts parts;
  Showing showing(parts);
  Meter meter = meterWithALowBattery();
  showing.show(meter, 0);
  showing.show(meter, 2000);
  showing.look(meter, true, 4990);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  showing.look(meter, true, 5000);
  TEST_ASSERT_TRUE(parts.shown.batteryMark);
}

// A change starts a round too, so it shows with the ISO: one made while the
// mark shows, half a second into its turn, and one made at the very look the
// mark's turn begins. The mark comes 3 s after each.
void test_a_change_shows_with_the_iso_and_starts_a_round(void) {
  for (uint32_t changedAt : {3500u, 3000u}) {
    FakeParts parts;
    Showing showing(parts);
    Meter meter = meterWithALowBattery();
    showing.show(meter, 0);
    if (changedAt > 3000) showing.look(meter, true, 3000);
    turn(meter, 1);
    showing.look(meter, true, changedAt);
    TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
    TEST_ASSERT_FALSE(parts.shown.batteryMark);
    showing.look(meter, true, changedAt + 2990);
    TEST_ASSERT_FALSE(parts.shown.batteryMark);
    showing.look(meter, true, changedAt + 3000);
    TEST_ASSERT_TRUE(parts.shown.batteryMark);
  }
}

// The mark never has the ISO's place while the knob is on the ISO, which is
// then being changed, nor on a screen that is not the main one. Three clicks
// from the set value take the knob to the ISO. Ten seconds show nothing again.
void test_the_mark_has_no_turn_with_the_knob_on_the_iso_or_off_the_main_screen(void) {
  Meter onIso = meterWithALowBattery();
  for (int i = 0; i < 3; i++) click(onIso);
  Meter inSettings = meterWithALowBattery();
  pressSettingsButton(inSettings);
  for (const Meter& meter : {onIso, inSettings}) {
    FakeParts parts;
    Showing showing(parts);
    showing.show(meter, 0);
    for (uint32_t ms = 10; ms <= 10000; ms += 10) showing.look(meter, true, ms);
    TEST_ASSERT_FALSE(parts.shown.batteryMark);
    TEST_ASSERT_EQUAL(1, parts.shows);
  }
}

// A failed store has the same second as a low battery, at the other end of the
// top line, so with both the two show at once and not one after the other.
// With the knob on the camera, two clicks on, "Store failed" gives up its turn
// and the battery mark keeps its own.
void test_a_failed_store_has_the_same_turn_as_a_low_battery(void) {
  Meter failed = newMeter();
  failed.diagnostics.seeStore(false);
  Meter both = meterWithALowBattery();
  both.diagnostics.seeStore(false);
  Meter onCamera = both;
  click(onCamera);
  click(onCamera);
  struct {
    const Meter& meter;
    bool store, battery;
  } const cases[] = {{failed, true, false}, {both, true, true}, {onCamera, false, true}};
  for (const auto& each : cases) {
    FakeParts parts;
    Showing showing(parts);
    showing.show(each.meter, 0);
    for (uint32_t began : {0u, 4000u}) {
      showing.look(each.meter, false, began + 2990);
      TEST_ASSERT_FALSE(parts.shown.storeFailedShows);
      TEST_ASSERT_FALSE(parts.shown.batteryMark);
      showing.look(each.meter, false, began + 3000);
      TEST_ASSERT_EQUAL(each.store, parts.shown.storeFailedShows);
      TEST_ASSERT_EQUAL(each.battery, parts.shown.batteryMark);
      showing.look(each.meter, false, began + 4000);
    }
    TEST_ASSERT_EQUAL(5, parts.shows);
  }
}

// A reading being taken says so, and a sensor that is missing. Either ends the
// switch-on picture.
void test_a_reading_being_taken_shows_its_wait_or_that_there_is_no_sensor(void) {
  FakeParts parts;
  Showing showing(parts);
  Meter meter = newMeter();
  showing.switchOnPicture(0);
  showing.showWaiting(meter, true, 100);
  TEST_ASSERT_FALSE(showing.pictureShows());
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  showing.showWaiting(meter, false, 200);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
}

// The dark screen says why it is dark.
void test_the_dark_screen_says_asleep_or_switched_off(void) {
  FakeParts parts;
  Showing showing(parts);
  showing.goDark(false);
  TEST_ASSERT_TRUE(parts.shown.dark == Dark::Asleep);
  showing.goDark(true);
  TEST_ASSERT_TRUE(parts.shown.dark == Dark::Off);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_change_to_the_meter_is_shown_at_the_next_look_and_only_once);
  RUN_TEST(test_a_change_waits_for_a_look_that_is_told_there_may_be_one);
  RUN_TEST(test_the_switch_on_picture_has_its_second_whatever_changes_meanwhile);
  RUN_TEST(test_showing_the_meter_ends_the_switch_on_picture);
  RUN_TEST(test_a_low_battery_has_the_mark_in_the_isos_place_for_the_last_second_of_every_four);
  RUN_TEST(test_showing_the_meter_unchanged_starts_a_round_again);
  RUN_TEST(test_a_change_shows_with_the_iso_and_starts_a_round);
  RUN_TEST(test_the_mark_has_no_turn_with_the_knob_on_the_iso_or_off_the_main_screen);
  RUN_TEST(test_a_failed_store_has_the_same_turn_as_a_low_battery);
  RUN_TEST(test_a_reading_being_taken_shows_its_wait_or_that_there_is_no_sensor);
  RUN_TEST(test_the_dark_screen_says_asleep_or_switched_off);
  return UNITY_END();
}
