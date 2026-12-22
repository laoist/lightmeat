// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <stdexcept>
#include <string>

// PlatformIO finds a test's libraries from the headers its own file names, and
// does not look inside driver.h for them.
#include "chip.h"
#include "driver.h"

// The driver the other tests and tools/draw_screens.cpp work the meter with
// (test/driver.h): that it reaches a row by its name, says so when there is no
// such row, and keeps a clock the meter's own times can be told by.

void setUp(void) {}
void tearDown(void) {}

// Here a failure of the driver is thrown, so that a test can see it and read
// what it says. In the other tests it fails the test (test/driver_unity.h).
inline void driverFailed(const std::string& why) { throw std::runtime_error(why); }

namespace {

// What the driver says as it fails at what is done, and "" if it does not fail.
template <class Done>
std::string failure(Done done) {
  try {
    done();
  } catch (const std::runtime_error& failed) {
    return failed.what();
  }
  return "";
}

void assertRow(const char* name, const char* value, const Row& row) {
  TEST_ASSERT_EQUAL_STRING(name, row.name.c_str());
  TEST_ASSERT_EQUAL_STRING(value, row.value.c_str());
}

void assertSays(const char* words, const std::string& said) {
  TEST_ASSERT_TRUE_MESSAGE(said.find(words) != std::string::npos, said.c_str());
}

}  // namespace

// A new meter's cameras have 1/8000 as their fastest speed and are not locked,
// and it sleeps after 60 seconds (docs/spec-v1.md). The fastest speed is after
// the lock in the settings, so the lock is found from there by going on round.
// Asked for the row it is on, the driver turns nothing.
void test_a_row_of_the_settings_is_reached_by_its_name(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);

  turnTo(meter, "Fastest");
  assertRow("Fastest", "1/8000", highlightedRow(meter));
  turnTo(meter, "Sleep");
  assertRow("Sleep", "after 60s", highlightedRow(meter));
  turnTo(meter, "Lock");
  assertRow("Lock", "off", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);

  ScreenText before = screenText(meter);
  turnTo(meter, "Lock");
  TEST_ASSERT_TRUE(before == screenText(meter));
}

// Tri-X 400 is far down the list of films, and its box speed is 400. A custom
// film is in that list too, and in the list of custom films, where a new one
// has a box speed of 100.
void test_a_film_is_reached_by_its_name_and_loaded(void) {
  Meter meter = newMeter();
  load(meter, "Tri-X 400");
  TEST_ASSERT_EQUAL_STRING("Tri-X 400", loadedFilm(meter).name);
  TEST_ASSERT_EQUAL_STRING("1 Tri-X 400", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("400", screenText(meter).topRight.c_str());

  load(meter, "Custom 2");
  TEST_ASSERT_EQUAL_STRING("Custom 2", loadedFilm(meter).name);

  pressSettingsButton(meter);
  turnTo(meter, "Custom films");
  click(meter);
  turnTo(meter, "Custom 3");
  TEST_ASSERT_EQUAL_STRING("Custom", screenText(meter).topLeft.c_str());
  assertRow("Custom 3", "100", highlightedRow(meter));
}

// No row of the settings is called "Shutter", and no film "Kodachrome". The
// driver goes all the way round the list, which leaves the highlight where it
// began, and then fails, saying the name it was asked for and the list it
// looked in.
void test_asked_for_a_row_that_is_not_there_it_fails_and_says_its_name(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Lock");
  std::string said = failure([&] { turnTo(meter, "Shutter"); });
  assertSays("\"Shutter\"", said);
  assertSays("\"Settings\"", said);
  assertRow("Lock", "off", highlightedRow(meter));

  turnTo(meter, "Film");
  click(meter);
  said = failure([&] { turnTo(meter, "Kodachrome"); });
  assertSays("\"Kodachrome\"", said);
  assertSays("\"Film\"", said);
  TEST_ASSERT_EQUAL_STRING("Acros II", highlightedRow(meter).name.c_str());

  said = failure([&] { load(meter = newMeter(), "Kodachrome"); });
  assertSays("\"Kodachrome\"", said);
}

// With no list showing, or with a row open so that a turn would change its
// value, the driver fails before it turns anything. A new meter is at f/8, and
// its fastest speed is 1/8000.
void test_asked_for_a_row_with_the_highlight_on_no_row_it_fails_and_turns_nothing(void) {
  Meter meter = newMeter();
  assertSays("\"Lock\"", failure([&] { turnTo(meter, "Lock"); }));
  TEST_ASSERT_EQUAL_STRING("f/8", screenText(meter).middleLeft.c_str());

  pressSettingsButton(meter);
  turnTo(meter, "Fastest");
  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::RowValue);
  assertSays("\"Lock\"", failure([&] { turnTo(meter, "Lock"); }));
  assertRow("Fastest", "1/8000", highlightedRow(meter));
}

// The same names work a meter run on the fake parts, by its controls: a Run,
// and a Chip. Powered up, it shows the switch-on picture for a second. A click
// on the sleep row makes it "never". HP5+ has a box speed of 400.
void test_a_meter_run_on_fake_parts_is_driven_by_name_too(void) {
  FakeParts parts;
  RunDriver run(parts);
  run.start(Woke::PowerUp);
  holdFor(run, kUntouched, 1100);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  turnTo(run, "Sleep");
  assertRow("Sleep", "after 60s", highlightedRow(run));
  click(run);
  assertRow("Sleep", "never", highlightedRow(run));
  assertSays("\"Shutter\"", failure([&] { turnTo(run, "Shutter"); }));
  pressSettingsButton(run);

  load(run, "HP5+");
  TEST_ASSERT_EQUAL_STRING("1 HP5+", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("400", parts.shown.topRight.c_str());

  FakeParts others;
  ChipDriver chip(others);
  chip.powerUp();
  holdFor(chip, kUntouched, 1100);
  load(chip, "HP5+");
  TEST_ASSERT_EQUAL_STRING("1 HP5+", others.shown.topLeft.c_str());
  flipTheLock(chip);
  pressSettingsButton(chip);
  turnTo(chip, "Lock");
  assertRow("Lock", "on", highlightedRow(chip));
}

// A press lasts long enough to count: a click moves the knob on to the
// compensation, which then shows even at zero. A press of the reading button
// takes a reading and leaves time for it to show: sunny 16 is 862.0 lux on
// the sensor, EV 15 (2^15 / 38.01, the sum test_exposure works), where ISO 100
// film at a new meter's f/8 wants 1/500.
// With no sensor the reading is over after 1.5 seconds, and the controls do
// nothing until then: it begins during the 0.1 s the button is pressed for, so
// a turn 1.3 s after that is dropped and one 0.3 s later takes f/8 to f/9. It
// says "no sensor" all the while, and after.
void test_a_press_lasts_long_enough_to_count_and_a_reading_ends_by_the_drivers_clock(void) {
  FakeParts parts;
  RunDriver run(parts);
  run.start(Woke::PowerUp);
  holdFor(run, kUntouched, 1100);

  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());

  parts.lux = 862.0f;
  pressReadingButton(run);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());

  FakeParts sensorless;
  sensorless.sensor = false;
  RunDriver other(sensorless);
  other.start(Woke::PowerUp);
  holdFor(other, kUntouched, 1100);
  holdFor(other, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL_STRING("no sensor", sensorless.shown.large.c_str());
  holdFor(other, kUntouched, 1300);
  turn(other, 1);
  TEST_ASSERT_EQUAL_STRING("f/8", sensorless.shown.middleLeft.c_str());
  holdFor(other, kUntouched, 300);
  turn(other, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", sensorless.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("no sensor", sensorless.shown.large.c_str());
  TEST_ASSERT_EQUAL(0, sensorless.readingsBegun);
}

// The clock moves 10 ms a look, by as long as the controls are held. Turned a
// click and then left alone, the meter is awake for 60 seconds and then
// asleep (docs/spec-v1.md, "Power and memory"). The clock goes on while it
// sleeps, and nothing is asked of a sleeping run: with no chip to wake it, the
// reading button begins no reading and nothing is shown. The clock is read
// from before the turn: the turn's one look is 10 ms, 59990 more make 60000,
// and 20 and 5000 more make 65020. A meter with a chip, powered up and never
// touched, sleeps 60 seconds after the switch-on picture's second, and the
// reading button wakes it.
void test_the_clock_moves_as_the_controls_are_held_and_a_meter_left_alone_sleeps_after_60_seconds(
    void) {
  FakeParts parts;
  RunDriver run(parts);
  run.start(Woke::PowerUp);
  holdFor(run, kUntouched, 1100);
  uint32_t before = run.nowMs;
  turn(run, 1);
  TEST_ASSERT_EQUAL_UINT32(10, run.nowMs - before);

  holdFor(run, kUntouched, 59990);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_EQUAL_UINT32(60000, run.nowMs - before);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_TRUE(parts.asleep);
  int shows = parts.shows;
  holdFor(run, kReadingButtonDown, 5000);
  TEST_ASSERT_EQUAL_UINT32(65020, run.nowMs - before);
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  TEST_ASSERT_EQUAL(shows, parts.shows);

  FakeParts others;
  ChipDriver chip(others);
  chip.powerUp();
  holdFor(chip, kUntouched, 60990);
  TEST_ASSERT_FALSE(chip.asleep());
  holdFor(chip, kUntouched, 20);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, kReadingButtonDown, 100);
  TEST_ASSERT_FALSE(chip.asleep());
}

// A meter that has not been started has no run to look at its controls.
void test_driven_before_it_is_started_it_fails(void) {
  FakeParts parts;
  RunDriver run(parts);
  assertSays("before it was started", failure([&] { turn(run, 1); }));
}

// The controls' states are built by naming the controls that are closed. Every
// other is at rest, and no click has been turned.
void test_the_controls_states_are_built_by_name(void) {
  ControlStates states = closed({&ControlStates::knobPush, &ControlStates::knobB});
  TEST_ASSERT_TRUE(states.knobPush);
  TEST_ASSERT_TRUE(states.knobB);
  TEST_ASSERT_FALSE(states.readingButton || states.knobA || states.settingsButton ||
                    states.switchedOff);
  TEST_ASSERT_EQUAL(0, states.knobClicks);

  TEST_ASSERT_FALSE(kUntouched.readingButton || kUntouched.knobPush || kUntouched.knobA ||
                    kUntouched.knobB || kUntouched.settingsButton || kUntouched.switchedOff);
  TEST_ASSERT_TRUE(kReadingButtonDown.readingButton);
  TEST_ASSERT_FALSE(kReadingButtonDown.knobPush || kReadingButtonDown.settingsButton);
  TEST_ASSERT_TRUE(kKnobPushed.knobPush);
  TEST_ASSERT_FALSE(kKnobPushed.readingButton || kKnobPushed.settingsButton);
  TEST_ASSERT_TRUE(kSettingsButtonDown.settingsButton);
  TEST_ASSERT_FALSE(kSettingsButtonDown.readingButton || kSettingsButtonDown.knobPush);

  ControlStates off = switchedOff(kKnobPushed);
  TEST_ASSERT_TRUE(off.switchedOff);
  TEST_ASSERT_TRUE(off.knobPush);
  TEST_ASSERT_FALSE(off.readingButton);
}

// The fake counts every screen it is shown, and the ones that are not dark
// apart: a test asks how often the screen was lit, and the simulator's page
// says that its screen changed at a dark one too (web/sim.cpp).
void test_the_fake_counts_every_screen_shown_and_those_not_dark_apart(void) {
  FakeParts parts;
  parts.show(ScreenText{});
  ScreenText asleep{};
  asleep.dark = Dark::Asleep;
  parts.show(asleep);

  TEST_ASSERT_EQUAL(2, parts.allShows);
  TEST_ASSERT_EQUAL(1, parts.shows);
}

// The real parts are asked nothing more once they have been sent to sleep, so
// the fake fails if it is stored to then.
void test_the_fake_parts_fail_when_stored_to_after_being_sent_to_sleep(void) {
  FakeParts parts;
  uint8_t byte = 1;
  parts.store("a block", &byte, 1);
  TEST_ASSERT_EQUAL(1, parts.writes);

  parts.sleep();
  assertSays("stored after it was sent to sleep",
             failure([&] { parts.store("a block", &byte, 1); }));
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// The fake's memory can be made to fail, as a real one can: the next so many
// stores answer that they did not store, and leave what was there. With a
// name, only that block's stores fail. Here block "a" is stored as 1, the
// next two stores are to fail, and only of "a": a store of "b" is kept and
// uses up neither, two of "a" fail and leave the 1, and the third is kept.
void test_the_fake_memory_fails_as_many_stores_as_it_is_told_to_and_only_of_the_block_named(void) {
  FakeParts parts;
  const uint8_t one = 1, two = 2;
  uint8_t held = 0;
  TEST_ASSERT_TRUE(parts.store("a", &one, 1));
  parts.storesToFail = 2;
  parts.onlyFailing = "a";
  TEST_ASSERT_TRUE(parts.store("b", &two, 1));
  TEST_ASSERT_FALSE(parts.store("a", &two, 1));
  TEST_ASSERT_FALSE(parts.store("a", &two, 1));
  TEST_ASSERT_EQUAL(1, parts.load("a", &held, 1).value_or(0));
  TEST_ASSERT_EQUAL(1, held);
  TEST_ASSERT_EQUAL(2, parts.failedWrites);
  TEST_ASSERT_EQUAL(2, parts.writes);

  TEST_ASSERT_TRUE(parts.store("a", &two, 1));
  parts.load("a", &held, 1);
  TEST_ASSERT_EQUAL(2, held);
}

// The fake's chip arms every way of waking an order names, and answers so,
// unless it is told that one cannot be armed. This order names two controls
// and no time, so the timer is not armed whatever the chip can do. It keeps
// the order, and counts how many it was asked to arm.
void test_the_fake_chip_arms_what_an_order_names_but_for_what_it_is_told_it_cannot(void) {
  FakeParts parts;
  SleepOrder order{};
  order.readingButton = order.knobPush = true;
  Armed armed = parts.arm(order);
  TEST_ASSERT_TRUE(armed.controls);
  TEST_ASSERT_FALSE(armed.timer);
  TEST_ASSERT_TRUE(armed.powerSwitch);

  parts.controlsArm = false;
  order.wakeAfterSeconds = 10;
  armed = parts.arm(order);
  TEST_ASSERT_FALSE(armed.controls);
  TEST_ASSERT_TRUE(armed.timer);
  TEST_ASSERT_TRUE(armed.powerSwitch);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);
  TEST_ASSERT_EQUAL(2, parts.arms);

  parts.timerArms = parts.switchArms = false;
  armed = parts.arm(order);
  TEST_ASSERT_FALSE(armed.controls || armed.timer || armed.powerSwitch);
  TEST_ASSERT_FALSE(parts.asleep || parts.restarted);  // arming is neither
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_the_fake_memory_fails_as_many_stores_as_it_is_told_to_and_only_of_the_block_named);
  RUN_TEST(test_the_fake_chip_arms_what_an_order_names_but_for_what_it_is_told_it_cannot);
  RUN_TEST(test_a_row_of_the_settings_is_reached_by_its_name);
  RUN_TEST(test_a_film_is_reached_by_its_name_and_loaded);
  RUN_TEST(test_asked_for_a_row_that_is_not_there_it_fails_and_says_its_name);
  RUN_TEST(test_asked_for_a_row_with_the_highlight_on_no_row_it_fails_and_turns_nothing);
  RUN_TEST(test_a_meter_run_on_fake_parts_is_driven_by_name_too);
  RUN_TEST(test_a_press_lasts_long_enough_to_count_and_a_reading_ends_by_the_drivers_clock);
  RUN_TEST(test_the_clock_moves_as_the_controls_are_held_and_a_meter_left_alone_sleeps_after_60_seconds);
  RUN_TEST(test_driven_before_it_is_started_it_fails);
  RUN_TEST(test_the_controls_states_are_built_by_name);
  RUN_TEST(test_the_fake_counts_every_screen_shown_and_those_not_dark_apart);
  RUN_TEST(test_the_fake_parts_fail_when_stored_to_after_being_sent_to_sleep);
  return UNITY_END();
}
