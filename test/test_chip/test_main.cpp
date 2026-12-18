// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include "chip.h"
#include "driver_unity.h"

// The meter from waking to sleeping and back, with nobody waking it by hand:
// a run, the chip's stand-in and the fake parts together (docs/spec-v1.md,
// "Power and memory").
//
// A test works the controls through the driver (test/driver.h), which keeps
// the time: each hold says how long it lasts. So the times in a test's comment
// are counted from when the meter is powered up, unless it names another
// moment, and never from a clock of the test's own.

void setUp(void) {}
void tearDown(void) {}

namespace {

const ControlStates kAllButOneClosed = closed(
    {&ControlStates::readingButton, &ControlStates::knobPush, &ControlStates::knobA});

// Closes every control and keeps them closed until the meter sleeps. Closing
// them is itself a touch, so the moment it sleeps is taken from the meter and
// not worked out; what the tests check is the 10 seconds that follow it.
void closeEveryControlUntilAsleep(ChipDriver& chip) {
  for (uint32_t gone = 0; !chip.asleep() && gone < 120000; gone += kLookMs) {
    holdFor(chip, kAllClosed, kLookMs);
  }
  TEST_ASSERT_TRUE(chip.asleep());
}

// Powers the meter up, leaves it until the switch-on picture's second is over
// and takes a reading in sunny 16's light, 862.0 lux, which is EV 15
// (test_exposure works the sum): a new meter's f/8 at ISO 100 wants 64 / 32768
// = 1/512 s there, so it shows "1/500".
void powerUpAndReadInSun(ChipDriver& chip) {
  chip.powerUp();
  holdFor(chip, kUntouched, 1100);
  chip.parts.lux = 862.0f;
  pressReadingButton(chip);
  TEST_ASSERT_EQUAL_STRING("1/500", chip.parts.shown.large.c_str());
}

// The main screen says that no reading has been taken: "--" where the result
// would be, with no leftover and no mark. `how` is the way the meter was woken
// or started, for a failure to name.
void assertNoResult(const FakeParts& parts, const char* how) {
  TEST_ASSERT_FALSE_MESSAGE(parts.shown.mark, how);
  TEST_ASSERT_EQUAL_STRING_MESSAGE("1 Acros II", parts.shown.topLeft.c_str(), how);
  TEST_ASSERT_EQUAL_STRING_MESSAGE("--", parts.shown.large.c_str(), how);
  TEST_ASSERT_EQUAL_STRING_MESSAGE("", parts.shown.leftover.c_str(), how);
  TEST_ASSERT_EQUAL_STRING_MESSAGE("", parts.shown.resultMark.c_str(), how);
}

}  // namespace

// Powered up and never touched, the meter shows the switch-on picture for a
// second and sleeps 60 seconds after that: awake at 59, asleep by 61. The
// reading button then wakes it and takes a reading in the same press.
void test_the_reading_button_wakes_a_sleeping_meter_and_a_reading_begins(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 59000);
  TEST_ASSERT_FALSE(chip.asleep());
  holdFor(chip, kUntouched, 2000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_FALSE(chip.off());  // asleep, and still switched on

  holdFor(chip, kUntouched, 9000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  holdFor(chip, kReadingButtonDown, 100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
}

// The chip wakes the meter only by a way the order named. A meter left alone
// names no time, so parts that answer "armed" for the timer all the same do
// not have it woken by one. A meter woken by the timer with no control held
// sleeps again at once, so it is asleep either way: what shows that it was
// not woken is that no further sleep was armed, half a minute on.
void test_a_way_of_waking_that_no_order_named_does_not_wake_it_whatever_the_parts_answer(void) {
  FakeParts parts;
  parts.answersForEveryWay = true;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.arms);

  holdFor(chip, kUntouched, 30000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.arms);
}

// A new meter is at f/8, and f/9 is the next aperture. The turn that woke the
// meter leaves it at f/8; the turn after that counts.
void test_the_knob_wakes_a_sleeping_meter_and_changes_nothing(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_TRUE(chip.asleep());

  // The knob mid-turn, as the board sees it: one contact closes, and the
  // click it completes arrives later.
  holdFor(chip, closed({&ControlStates::knobA}), 60);
  TEST_ASSERT_FALSE(chip.asleep());
  turn(chip, 1);
  holdFor(chip, kUntouched, 140);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  turn(chip, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
}

// A button pressed in a bag. Pressed from 0.11 s it takes one reading, and 60
// seconds on the meter sleeps with the button left out of the controls that
// can wake it: asleep by 70 s. It stays left out until something else wakes
// the meter, so letting it go and pressing it again does nothing.
void test_a_button_held_as_the_meter_sleeps_does_not_wake_it_even_when_pressed_again(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 100);
  holdFor(chip, kReadingButtonDown, 69900);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, kReadingButtonDown, 10000);
  TEST_ASSERT_TRUE(chip.asleep());

  holdFor(chip, kUntouched, 1000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, kReadingButtonDown, 1000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);

  // The knob still wakes it.
  holdFor(chip, kUntouched, 1000);
  holdFor(chip, closed({&ControlStates::knobB}), 50);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);

  // Let go at 83.06 s, it is asleep again by 145 s, and now that something
  // else has woken it the button wakes it as before.
  holdFor(chip, kUntouched, 61950);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, kReadingButtonDown, 100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
}

// The settings button cannot wake the meter: the reading button and the knob
// do that. Never touched, the meter is asleep by 61 s. A press of the settings
// button then lights nothing, and is not kept for later: the reading button
// wakes the meter on the main screen, with the settings shut.
void test_the_settings_button_does_not_wake_a_sleeping_meter(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_TRUE(chip.asleep());
  int shows = parts.shows;

  holdFor(chip, kSettingsButtonDown, 2000);
  holdFor(chip, kUntouched, 1000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(shows, parts.shows);

  pressReadingButton(chip);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// The settings button pressed in a bag. Pressed from 0.11 s it opens the
// settings, and 60 seconds on the meter sleeps all the same: awake at 59 s,
// asleep by 61 s. Still pressed, let go or pressed again, it does not wake the
// meter. The knob does, and the meter wakes on the main screen.
void test_the_settings_button_kept_pressed_as_the_meter_sleeps_keeps_nothing_awake(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 100);
  holdFor(chip, kSettingsButtonDown, 58900);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_FALSE(chip.asleep());
  holdFor(chip, kSettingsButtonDown, 2000);
  TEST_ASSERT_TRUE(chip.asleep());

  holdFor(chip, kSettingsButtonDown, 19000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, kUntouched, 1000);
  holdFor(chip, kSettingsButtonDown, 1000);
  holdFor(chip, kUntouched, 1000);
  TEST_ASSERT_TRUE(chip.asleep());

  holdFor(chip, closed({&ControlStates::knobB}), 50);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// Asleep, the program is not running. The button held as the meter sleeps
// cannot wake it, so when it is let go and pressed again nothing happens at
// all: awake, that press would take a reading, change the screen and, 3
// seconds on, be stored.
void test_nothing_is_asked_of_the_run_while_the_meter_is_asleep(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 100);
  holdFor(chip, kReadingButtonDown, 69900);
  TEST_ASSERT_TRUE(chip.asleep());
  int shows = parts.shows;
  int writes = parts.writes;

  holdFor(chip, kUntouched, 1000);
  holdFor(chip, kReadingButtonDown, 500);
  holdFor(chip, kUntouched, 4500);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(writes, parts.writes);
}

// The simulator's page reports whole clicks of the knob and never its turning
// contacts. A click closes both contacts in turn, so it wakes the meter if
// either may. Here the knob is left between clicks, one contact closed, from
// powering up: it is waited for 2 seconds, and 60 seconds on the meter sleeps
// with that contact left out, asleep by 70 s. Then the knob is turned a click.
void test_the_knob_turned_a_whole_click_wakes_the_meter_if_either_turning_contact_may(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, closed({&ControlStates::knobB}), 70000);
  TEST_ASSERT_TRUE(chip.asleep());

  turn(chip, 1);
  TEST_ASSERT_FALSE(chip.asleep());
}

// With both contacts closed as it sleeps, neither may wake it, so a click does
// not. The push of the knob still does.
void test_the_knob_turned_a_whole_click_does_not_wake_the_meter_if_neither_contact_may(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, closed({&ControlStates::knobA, &ControlStates::knobB}), 70000);
  TEST_ASSERT_TRUE(chip.asleep());

  turn(chip, 1);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, kKnobPushed, 60);
  TEST_ASSERT_FALSE(chip.asleep());
}

// With every control closed as it sleeps nothing could wake the meter, so it
// wakes by itself after 10 seconds. One control is let go a second after it
// sleeps, pressed again and let go again, and nothing comes of that until the
// 10 seconds are up: asleep at 9, awake with the screen lit by 11.
void test_with_every_control_closed_as_it_sleeps_nothing_wakes_it_until_10_seconds_have_passed(
    void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  closeEveryControlUntilAsleep(chip);
  int shows = parts.shows;

  holdFor(chip, kAllClosed, 1000);
  holdFor(chip, kAllButOneClosed, 2000);
  holdFor(chip, kAllClosed, 2000);
  holdFor(chip, kAllButOneClosed, 4000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  holdFor(chip, kAllButOneClosed, 2000);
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
  ChipDriver chip(parts);
  chip.powerUp();
  closeEveryControlUntilAsleep(chip);
  int shows = parts.shows;
  int writes = parts.writes;

  holdFor(chip, kAllClosed, 25000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(writes, parts.writes);

  holdFor(chip, kAllButOneClosed, 4000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  holdFor(chip, kAllButOneClosed, 2000);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
}

// The millisecond count wraps round to zero after 49 days (at 4294967296),
// which must not wake the meter early or leave it asleep. It is powered up 68
// seconds before the wrap (at 4294899296) with every control closed. Stuck
// controls are waited for 2 seconds and it sleeps 60 seconds after the last
// touch, so it sleeps a few seconds before the wrap and its 10 seconds end
// after it.
void test_the_10_seconds_are_kept_when_the_millisecond_count_wraps(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.nowMs = 4294899296u;
  chip.powerUp();
  closeEveryControlUntilAsleep(chip);
  uint32_t slept = chip.nowMs;
  TEST_ASSERT_TRUE(slept > 4294899296u);  // it slept before the wrap
  TEST_ASSERT_TRUE(slept + 10000u < 4294899296u);  // and the 10 seconds end after it

  holdFor(chip, kAllClosed, 1000);
  holdFor(chip, kAllButOneClosed, 8000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, kAllButOneClosed, 2000);
  TEST_ASSERT_FALSE(chip.asleep());
}

// The screen shows a result only from a reading taken in this waking
// (docs/spec-v1.md, "Reading"), so a reading does not outlive a sleep. A meter
// showing 1/500 is left to sleep, and wakes showing "--", whichever way it is
// woken without a reading being taken. The three tests here are the three
// ways: a turn of the knob, its push, and the meter waking by itself.
void test_woken_by_a_turn_of_the_knob_it_shows_no_result(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  powerUpAndReadInSun(chip);
  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_TRUE(chip.asleep());

  holdFor(chip, closed({&ControlStates::knobA}), 60);  // the knob, mid-turn
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_TRUE(chip.woke() == Woke::OtherControl);
  assertNoResult(parts, "the knob");
}

void test_woken_by_the_push_of_the_knob_it_shows_no_result(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  powerUpAndReadInSun(chip);
  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_TRUE(chip.asleep());

  holdFor(chip, kKnobPushed, 100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_TRUE(chip.woke() == Woke::OtherControl);
  assertNoResult(parts, "the knob's push");
}

// For the timer every control is closed until the meter sleeps. Closing them
// presses the reading button, so a reading is taken then too, and its result
// shows until the sleep, which darkens the screen. One control is then let
// go, and the meter wakes at its look 10 seconds on.
void test_woken_by_the_timer_it_shows_no_result(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  powerUpAndReadInSun(chip);
  closeEveryControlUntilAsleep(chip);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  TEST_ASSERT_TRUE(parts.shown.dark == Dark::Asleep);

  holdFor(chip, kAllButOneClosed, 11000);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_TRUE(chip.woke() == Woke::Timer);
  assertNoResult(parts, "the timer");
}

// The reading button wakes the meter and takes a reading in the same press,
// and what the screen then shows is that reading and nothing of the one before
// the sleep. The meter slept showing 1/500. Woken in a light two stops darker,
// 215.5 lux, which is EV 13 and wants 64 / 8192 = 1/128 s at f/8, it shows
// "..." from the press and then "1/125".
//
// It sleeps again, and its sensor is gone when the button next wakes it. That
// reading fails, and a reading that fails takes the result before with it: the
// screen says "no sensor" from the press, and still says so when the reading
// is over, a second and a half later, and for as long as the meter is awake.
// Neither 1/125 nor 1/500 comes back.
void test_woken_by_the_reading_button_it_shows_that_reading_and_none_from_before(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  powerUpAndReadInSun(chip);
  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_TRUE(chip.asleep());

  parts.lux = 215.5f;
  holdFor(chip, kReadingButtonDown, 100);
  TEST_ASSERT_TRUE(chip.woke() == Woke::ReadingButton);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  holdFor(chip, kUntouched, kReadingMs);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());

  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_TRUE(chip.asleep());
  parts.sensor = false;
  holdFor(chip, kReadingButtonDown, 100);
  TEST_ASSERT_TRUE(chip.woke() == Woke::ReadingButton);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  holdFor(chip, kUntouched, 1300);  // the reading is still being taken
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  holdFor(chip, kUntouched, 300);  // and is over
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  holdFor(chip, kUntouched, 30000);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
}

// A reading does not outlive a switch-off, the battery being pulled, or a
// restart: each starts the meter with no result, on the main screen once the
// switch-on picture's second is over. The three tests here are those three.
// In the first the meter is switched off for 9 seconds and on again.
void test_switched_off_and_on_again_it_shows_no_result(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  powerUpAndReadInSun(chip);
  holdFor(chip, switchedOff(kUntouched), 9000);
  TEST_ASSERT_TRUE(chip.off());

  holdFor(chip, kUntouched, 1100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_TRUE(chip.woke() == Woke::PowerSwitch);
  assertNoResult(parts, "the power switch");
}

// Powered up again, as when the battery is joined or the board reset. The
// knob is turned a click after the reading, to f/9, and the meter left for 5
// seconds, so that it has stored what it stores: the change, 3 seconds on,
// and no reading with it. At f/9, whose number is 8.98, EV 15 wants 80.6 /
// 32768 = 1/406 s, and the nearest shutter speed is still 1/500.
void test_powered_up_again_it_shows_no_result(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  powerUpAndReadInSun(chip);
  turn(chip, 1);
  holdFor(chip, kUntouched, 5000);
  TEST_ASSERT_EQUAL(1, parts.writes);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());

  chip.powerUp();
  TEST_ASSERT_TRUE(parts.shown.mark);
  holdFor(chip, kUntouched, 1100);
  TEST_ASSERT_TRUE(chip.woke() == Woke::PowerUp);
  assertNoResult(parts, "power-up");
}

// A meter whose chip can arm no way of waking restarts in place of sleeping,
// 60 seconds after its last touch.
void test_restarted_it_shows_no_result(void) {
  FakeParts parts;
  parts.controlsArm = parts.timerArms = parts.switchArms = false;
  ChipDriver chip(parts);
  powerUpAndReadInSun(chip);
  holdFor(chip, kUntouched, 59000);
  TEST_ASSERT_EQUAL(0, parts.arms);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());

  holdFor(chip, kUntouched, 1500);
  TEST_ASSERT_EQUAL(2, parts.arms);  // it tried to sleep, and restarted
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_TRUE(parts.shown.mark);
  holdFor(chip, kUntouched, 1100);
  TEST_ASSERT_TRUE(chip.woke() == Woke::PowerUp);
  assertNoResult(parts, "a restart");
}

// A reading is not stored, so taking one writes nothing to the board's memory
// (docs/spec-v1.md, "Power and memory"). A new meter that has stored nothing
// takes a reading and is left for 5 seconds, past the 3 after which a change
// is stored: nothing has changed, and nothing is written. It is turned a
// click, to f/9, which is stored once, 3 seconds on, and where the same light
// still shows 1/500 (80.6 / 32768 = 1/406 s). After that nothing is
// written through a reading and the sleep after it, a wake by the reading
// button with its reading and the sleep after that, and a reading with the
// meter switched off straight after it.
void test_a_reading_writes_nothing_to_the_boards_memory(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  powerUpAndReadInSun(chip);
  holdFor(chip, kUntouched, 5000);
  TEST_ASSERT_EQUAL(0, parts.writes);

  turn(chip, 1);
  holdFor(chip, kUntouched, 3000);
  TEST_ASSERT_EQUAL(1, parts.writes);

  pressReadingButton(chip);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());
  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.writes);

  pressReadingButton(chip);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());
  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.writes);

  pressReadingButton(chip);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());
  holdFor(chip, switchedOff(kUntouched), 100);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_EQUAL(1, parts.writes);
  TEST_ASSERT_EQUAL(0, parts.failedWrites);
}

// The power switch. A new meter is at f/8; it is turned a click, to f/9, and
// switched off at the next look. It stores the change then, without waiting
// its 3 seconds, and is off. The reading button, the knob and the settings
// button then do nothing, pressed, kept pressed, turned or all closed at once:
// nothing is shown, no reading is taken and nothing more is stored, well past
// the 10 seconds after which a sleeping meter with every control closed looks
// again.
void test_switched_off_it_stores_what_has_changed_and_no_control_does_anything(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 100);
  turn(chip, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL(0, parts.writes);
  TEST_ASSERT_FALSE(chip.off());

  holdFor(chip, switchedOff(kUntouched), 10);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.writes);
  int shows = parts.shows;

  holdFor(chip, switchedOff(kReadingButtonDown), 100);
  holdFor(chip, switchedOff(kUntouched), 100);
  holdFor(chip, switchedOff(kKnobPushed), 100);
  parts.now = switchedOff(kUntouched);
  parts.now.knobClicks = 3;
  chip.look();
  holdFor(chip, switchedOff(kSettingsButtonDown), 100);
  holdFor(chip, switchedOff(kReadingButtonDown), 7000);
  holdFor(chip, switchedOff(kAllClosed), 21000);
  holdFor(chip, switchedOff(kUntouched), 1000);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// Switched on, the meter starts, and is told that the switch started it. Here
// the reading button is pressed as the switch is moved, and no reading is
// taken: only the switch can start a meter that is off. It shows the switch-on
// picture, for a second from the switch being moved. Then it shows the main
// screen as it was stored, at f/9, with the knob on the set value, so the next
// turn gives f/10.
void test_switched_on_it_starts_and_is_told_that_the_switch_started_it(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  TEST_ASSERT_TRUE(chip.woke() == Woke::PowerUp);
  holdFor(chip, kUntouched, 100);
  turn(chip, 1);
  holdFor(chip, switchedOff(kUntouched), 5000);
  TEST_ASSERT_TRUE(chip.off());
  int shows = parts.shows;

  holdFor(chip, kReadingButtonDown, 100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_FALSE(chip.off());
  TEST_ASSERT_TRUE(chip.woke() == Woke::PowerSwitch);
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  TEST_ASSERT_TRUE(parts.shown.mark);

  holdFor(chip, kUntouched, 900);
  TEST_ASSERT_TRUE(parts.shown.mark);
  holdFor(chip, kUntouched, 100);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);

  turn(chip, 1);
  TEST_ASSERT_EQUAL_STRING("f/10", parts.shown.middleLeft.c_str());
}

// Switching off takes effect at once while the picture shows, as anywhere
// else. Powered up at 0, the meter is switched off at 0.5 s, half way through
// the picture's second, and nothing more is shown. Switched on at 5 s, it
// shows the picture again for a whole second, and then the main screen.
void test_switched_off_while_the_switch_on_picture_shows_it_is_off_at_once(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 490);
  TEST_ASSERT_TRUE(parts.shown.mark);
  int shows = parts.shows;

  holdFor(chip, switchedOff(kUntouched), 10);
  TEST_ASSERT_TRUE(chip.off());
  holdFor(chip, switchedOff(kUntouched), 4490);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_EQUAL(shows, parts.shows);

  holdFor(chip, kUntouched, 1000);
  TEST_ASSERT_FALSE(chip.off());
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
  TEST_ASSERT_TRUE(parts.shown.mark);
  holdFor(chip, kUntouched, 10);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// Switched off while it is asleep, the meter ends up off without lighting the
// screen. Never touched, it is asleep by 61 s, and it is then switched off.
// From then no control wakes it, where the reading button or the knob would
// have woken a sleeping meter. Switched on, it lights the screen.
void test_switched_off_while_asleep_it_never_shows_anything_and_no_control_wakes_it(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_FALSE(chip.off());
  int shows = parts.shows;

  holdFor(chip, switchedOff(kUntouched), 100);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_EQUAL(shows, parts.shows);

  holdFor(chip, switchedOff(kReadingButtonDown), 400);
  holdFor(chip, switchedOff(kUntouched), 100);
  parts.now = switchedOff(kUntouched);
  parts.now.knobClicks = 1;
  chip.look();
  holdFor(chip, switchedOff(kKnobPushed), 390);
  holdFor(chip, switchedOff(kSettingsButtonDown), 500);
  holdFor(chip, switchedOff(kUntouched), 18000);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  holdFor(chip, kUntouched, 100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
}

// Switching off does not wait for a reading, and the settings do not hold it
// up. Sunny 16: EV 15 at ISO 100 and f/16 is 1/125. A second reading, of half
// the light, is begun in the settings and is still being taken when the meter
// is switched off. It is given up. Switched on, the meter is on the main
// screen once the switch-on picture's second is over, at f/16 still and with
// no result: neither the reading it gave up nor the one before it.
void test_switched_off_in_the_middle_of_a_reading_it_stops_there_and_starts_with_no_reading(
    void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 100);
  turn(chip, 6);
  parts.lux = 862.0f;
  pressReadingButton(chip);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());

  pressSettingsButton(chip);
  parts.lux = 431.0f;
  holdFor(chip, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topRight.c_str());

  holdFor(chip, switchedOff(kUntouched), 10);
  TEST_ASSERT_TRUE(chip.off());

  holdFor(chip, switchedOff(kUntouched), 8000);
  holdFor(chip, kUntouched, 1100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/16", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
}

// Switched off and on again, the meter is as it was: the same camera, film and
// settings. Camera 2 is chosen (two clicks put the knob on the camera), set to
// f/11 (three thirds of a stop on from a new meter's f/8) with +1.0 of
// compensation, loaded with CHS 100 II, and locked, by a click on the lock's
// row of the settings. It is switched off straight after the last of that, in
// the settings, before the 3 seconds are up after which it would have stored
// by itself. Switched on, it is on the main screen once the switch-on
// picture's second is over. A locked camera's knob rests on compensation.
void test_switched_off_and_on_again_it_has_the_same_camera_film_and_settings(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 100);
  click(chip);
  click(chip);
  turn(chip, 1);
  click(chip);
  click(chip);
  turn(chip, 3);
  click(chip);
  turn(chip, 3);
  load(chip, "CHS 100 II");
  pressSettingsButton(chip);
  turnTo(chip, "Lock");
  click(chip);
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[parts.shown.highlightedRow].value.c_str());

  holdFor(chip, switchedOff(kUntouched), 16000);
  TEST_ASSERT_TRUE(chip.off());

  holdFor(chip, kUntouched, 1100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("2 CHS 100 II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("f/11", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+1.0", parts.shown.middleRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);

  pressSettingsButton(chip);
  TEST_ASSERT_EQUAL_STRING("Film", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("CHS 100 II", parts.shown.rows[0].value.c_str());
  turnTo(chip, "Lock");
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[parts.shown.highlightedRow].value.c_str());
}

// A pinhole camera marked f/300: given its exact aperture and locked, it
// keeps f/300 through readings, sleep and switching off and on, and is never
// put back on the scale at f/287. The scale's marking nearest f/300 is f/287,
// 31 clicks on from a new meter's f/8. Thirteen clicks in the Aperture row of
// the settings make f/300, and a click on the lock's row locks the camera.
//
// The light is three stops under sunny 16's EV 15, which is 862.0 lux behind
// the 30 degree tube (test_exposure works the sum): 862.0 / 8 = 107.75 lux.
// There f/16 at ISO 100 wants 8 / 128 = 1/16 s, and the time goes as the
// square of the f-number: (300 / 16)^2 / 16 = 351.56 / 16 = 22.0 s. That is
// under the 85 s where Acros II's reciprocity correction starts, so "22s".
// At f/287 it would be 321.75 / 16 = 20.1 s.
//
// Left alone after the reading, it is asleep 61.7 s later. The knob wakes it
// and changes nothing. It is switched off for 9 seconds and then on, and the
// switch-on picture's second is over 1.1 s after that. The reading is not
// kept through either, so the screen shows "--" until the next one.
void test_a_locked_camera_keeps_its_exact_aperture_through_readings_sleep_and_switching_off(
    void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 100);
  turn(chip, 31);
  TEST_ASSERT_EQUAL_STRING("f/287", parts.shown.middleLeft.c_str());
  pressSettingsButton(chip);
  turnTo(chip, "Aperture");
  click(chip);
  turn(chip, 13);
  TEST_ASSERT_EQUAL_STRING("Aperture", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("f/300", parts.shown.rows[parts.shown.highlightedRow].value.c_str());
  pressSettingsButton(chip);
  turnTo(chip, "Lock");
  click(chip);
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[parts.shown.highlightedRow].value.c_str());
  pressSettingsButton(chip);

  parts.lux = 107.75f;
  pressReadingButton(chip);
  TEST_ASSERT_EQUAL_STRING("f/300", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("22s", parts.shown.large.c_str());

  holdFor(chip, kUntouched, 61700);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, closed({&ControlStates::knobA}), 60);
  TEST_ASSERT_FALSE(chip.asleep());
  holdFor(chip, kUntouched, 150);
  TEST_ASSERT_EQUAL_STRING("f/300", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);  // still locked

  holdFor(chip, switchedOff(kUntouched), 9000);
  TEST_ASSERT_TRUE(chip.off());
  holdFor(chip, kUntouched, 1100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("f/300", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());

  // And a reading taken after all that is still worked out for f/300.
  pressReadingButton(chip);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("f/300", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("22s", parts.shown.large.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
}

// The diagnostics screen says what woke the meter, each time it has woken
// (docs/spec-v1.md, "Screen and controls"). Powered up, it says so. Left on
// that screen the meter sleeps after 5 minutes and not 1: it is awake 299
// seconds after the screen was opened and asleep by 301. It wakes on the main
// screen, as from any sleep, and the screen then says which control woke it:
// the reading button, and after the next sleep the knob. Switched off and on,
// it says the switch.
void test_the_diagnostics_screen_says_what_woke_the_meter_each_time_it_wakes(void) {
  FakeParts parts;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 1100);
  openDiagnostics(chip);
  TEST_ASSERT_EQUAL_STRING("Woken by", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("power-up", parts.shown.rows[2].value.c_str());

  holdFor(chip, kUntouched, 299000);
  TEST_ASSERT_FALSE(chip.asleep());
  holdFor(chip, kUntouched, 2000);
  TEST_ASSERT_TRUE(chip.asleep());

  pressReadingButton(chip);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  openDiagnostics(chip);
  TEST_ASSERT_EQUAL_STRING("Read", parts.shown.rows[2].value.c_str());

  holdFor(chip, kUntouched, 301000);
  TEST_ASSERT_TRUE(chip.asleep());
  turn(chip, 1);
  holdFor(chip, kUntouched, 100);
  openDiagnostics(chip);
  TEST_ASSERT_EQUAL_STRING("knob", parts.shown.rows[2].value.c_str());

  holdFor(chip, switchedOff(kUntouched), 100);
  TEST_ASSERT_TRUE(chip.off());
  holdFor(chip, kUntouched, 1100);
  openDiagnostics(chip);
  TEST_ASSERT_EQUAL_STRING("switch", parts.shown.rows[2].value.c_str());
}

// What the battery's pin reads reaches the meter through the chip, as the
// parts behind it report it: a cell at 3.42 V is on the battery's page of the
// diagnostics screen, and is low. The battery is read while the meter is
// awake, and not while it is asleep or switched off: 60 seconds asleep and
// 60 switched off add no sample of the pin. Woken with the cell at 3.55 V, it is not
// low: that is worked out afresh at each waking.
void test_the_battery_is_read_through_the_chip_and_not_while_it_sleeps_or_is_off(void) {
  FakeParts parts;
  parts.batteryMillivolts = 3420;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 1100);
  openDiagnostics(chip);
  click(chip);
  click(chip);
  TEST_ASSERT_EQUAL_STRING("Battery low", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("3.42 V", parts.shown.rows[0].value.c_str());

  holdFor(chip, kUntouched, 301000);
  TEST_ASSERT_TRUE(chip.asleep());
  int samples = parts.batterySamples;
  holdFor(chip, kUntouched, 60000);
  TEST_ASSERT_EQUAL(samples, parts.batterySamples);
  holdFor(chip, switchedOff(kUntouched), 60000);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_EQUAL(samples, parts.batterySamples);

  parts.batteryMillivolts = 3550;
  holdFor(chip, kUntouched, 1100);  // switched on again
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(samples + 16, parts.batterySamples);
  openDiagnostics(chip);
  click(chip);
  click(chip);
  TEST_ASSERT_EQUAL_STRING("Battery", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("3.55 V", parts.shown.rows[0].value.c_str());
}

// The calibration is written only when it is set (docs/spec-v1.md,
// "Calibration"), so that the wear of storing a camera's settings never
// reaches it. A meter is calibrated to +0.3, which writes the calibration's
// block once. Then the settings' block is written four times, and the
// calibration's not at all:
//
// - Three changes to a camera, each left for its 3 seconds: its aperture, its
//   film and its lock.
// - A sleep, which has nothing new to store. The knob wakes it, and a reading
//   is taken, which is not stored. It sleeps again, with nothing written.
// - The knob wakes it. It is turned a click, which on a locked camera is a
//   third of a stop of compensation, and switched off at the next look, which
//   stores that: the fourth. It is switched on.
//
// Set to another figure, a click on, the calibration is written once more. A
// meter that was never calibrated goes through the same with no block of a
// calibration at all, until one is set.
void test_the_calibration_is_written_only_when_it_is_set(void) {
  for (bool calibrated : {true, false}) {
    FakeParts parts;
    ChipDriver chip(parts);
    chip.powerUp();
    holdFor(chip, kUntouched, 1100);
    if (calibrated) calibrateBy(chip, 3);
    holdFor(chip, kUntouched, 3000);
    const int set = calibrated ? 1 : 0;
    TEST_ASSERT_EQUAL(set, parts.writesTo["calibration"]);
    const int before = parts.writesTo["meter"];

    turn(chip, 1);
    holdFor(chip, kUntouched, 3000);
    load(chip, "Tri-X 400");
    holdFor(chip, kUntouched, 3000);
    flipTheLock(chip);
    holdFor(chip, kUntouched, 3000);
    TEST_ASSERT_EQUAL(before + 3, parts.writesTo["meter"]);

    holdFor(chip, kUntouched, 61000);
    TEST_ASSERT_TRUE(chip.asleep());
    turn(chip, 1);
    holdFor(chip, kUntouched, kPressMs);
    pressReadingButton(chip);
    holdFor(chip, kUntouched, 61000);
    TEST_ASSERT_TRUE(chip.asleep());
    TEST_ASSERT_EQUAL(before + 3, parts.writesTo["meter"]);

    turn(chip, 1);
    holdFor(chip, kUntouched, kPressMs);
    turn(chip, 1);
    holdFor(chip, switchedOff(kUntouched), 5000);
    TEST_ASSERT_TRUE(chip.off());
    holdFor(chip, kUntouched, 1100);
    TEST_ASSERT_FALSE(chip.asleep());
    TEST_ASSERT_EQUAL(before + 4, parts.writesTo["meter"]);

    TEST_ASSERT_EQUAL(set, parts.writesTo["calibration"]);
    TEST_ASSERT_EQUAL(set, parts.memory.count("calibration"));
    TEST_ASSERT_EQUAL_STRING(calibrated ? "+0.3" : "not set",
                             settingShown(chip, "Calibrate").c_str());

    calibrateBy(chip, 1);
    holdFor(chip, kUntouched, 3000);
    TEST_ASSERT_EQUAL(set + 1, parts.writesTo["calibration"]);
    TEST_ASSERT_EQUAL_STRING(calibrated ? "+0.4" : "+0.1",
                             settingShown(chip, "Calibrate").c_str());
  }
}

// A sleep that cannot be armed (docs/spec-v1.md, "Power and memory"). The
// fake's chip is told which way of waking it cannot arm, and the stand-in
// wakes the meter only by what was armed, as the real chip would.
//
// Here it is the controls. Powered up and left alone, the meter is asleep by
// 61.1 seconds, with the timer armed in their place. A press of the reading
// button does not wake it, since nothing watches the controls, and no reading
// is taken. Left alone for 35 seconds, through three of its looks, it is
// asleep after each, with nothing shown and nothing written. With the knob
// then pushed and held for 10 seconds, its next look finds a control in use:
// it wakes, says the timer woke it, and shows its screen.
void test_a_meter_whose_controls_cannot_be_armed_looks_every_10_seconds_for_one_that_is_held(void) {
  FakeParts parts;
  parts.controlsArm = false;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 61100);
  TEST_ASSERT_TRUE(chip.asleep());
  int shows = parts.shows;
  int writes = parts.writes;

  pressReadingButton(chip);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  holdFor(chip, kUntouched, 35000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(writes, parts.writes);

  holdFor(chip, kKnobPushed, 10000);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_TRUE(chip.woke() == Woke::Timer);
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
}

// Here it is the power switch, which a sleeping meter is to wake by so as to
// end up off. The timer is armed beside the controls, and the meter finds the
// switch for itself. Asleep by 61.1 seconds, it is switched off: nothing
// watches the switch, so a tenth of a second later it is still only asleep,
// and within 10 seconds its look has found the switch and it is off. Switched
// on again it is still off a tenth of a second later, and within 10 seconds
// it is asleep and no longer off: nobody was using a control, so it did not
// start. Nothing has been shown all this while. A turn of the knob then wakes
// it, as it wakes any sleeping meter.
void test_a_meter_whose_power_switch_cannot_be_armed_finds_the_switch_within_10_seconds(void) {
  FakeParts parts;
  parts.switchArms = false;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 61100);
  TEST_ASSERT_TRUE(chip.asleep());
  int shows = parts.shows;

  holdFor(chip, switchedOff(kUntouched), 100);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_FALSE(chip.off());
  holdFor(chip, switchedOff(kUntouched), 10000);
  TEST_ASSERT_TRUE(chip.off());

  holdFor(chip, kUntouched, 100);
  TEST_ASSERT_TRUE(chip.off());
  holdFor(chip, kUntouched, 10000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_FALSE(chip.off());
  TEST_ASSERT_EQUAL(shows, parts.shows);

  turn(chip, 1);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_TRUE(chip.woke() == Woke::OtherControl);
}

// Here it is the timer, which is asked for only when every control is closed
// as the meter sleeps. The meter sleeps on the power switch alone. Held
// closed for 25 seconds more it does not look again, and when every control
// is let go, for 15 seconds, nothing wakes it; a press of the reading button
// then does nothing either, since no control was armed. The switch still
// does: switched off it is off, and switched on it starts, told so, with the
// switch-on picture.
void test_a_meter_whose_timer_cannot_be_armed_is_woken_by_the_power_switch_alone(void) {
  FakeParts parts;
  parts.timerArms = false;
  ChipDriver chip(parts);
  chip.powerUp();
  closeEveryControlUntilAsleep(chip);
  int shows = parts.shows;

  holdFor(chip, kAllClosed, 25000);
  holdFor(chip, kUntouched, 15000);
  pressReadingButton(chip);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  holdFor(chip, switchedOff(kUntouched), 100);
  TEST_ASSERT_TRUE(chip.off());
  holdFor(chip, kUntouched, 100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_TRUE(chip.woke() == Woke::PowerSwitch);
  TEST_ASSERT_TRUE(parts.shown.mark);
}

// With nothing armed the meter restarts in place of sleeping, and a restart
// is the board reset: the run starts afresh at the next look, told it was
// powered up, and shows the switch-on picture. Powered up and left alone, it
// would have slept 61 seconds on; half a second after that it is awake with
// the picture showing, having armed two orders, the second with the timer.
// It goes round again 61 seconds later, and is never asleep.
//
// Switched off, it has nowhere to wait: it starts, finds the switch at off,
// cannot arm it and restarts, at every look, with nothing shown. It is never
// off as a meter that sleeps is off. Switched on, its next start shows the
// picture.
void test_a_meter_that_can_arm_nothing_restarts_each_time_it_would_have_slept(void) {
  FakeParts parts;
  parts.controlsArm = parts.timerArms = parts.switchArms = false;
  ChipDriver chip(parts);
  chip.powerUp();
  holdFor(chip, kUntouched, 60900);
  TEST_ASSERT_EQUAL(0, parts.arms);
  holdFor(chip, kUntouched, 600);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(2, parts.arms);
  TEST_ASSERT_TRUE(chip.woke() == Woke::PowerUp);
  TEST_ASSERT_TRUE(parts.shown.mark);

  holdFor(chip, kUntouched, 61000);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(4, parts.arms);
  TEST_ASSERT_TRUE(parts.shown.mark);

  int shows = parts.shows;
  for (uint32_t gone = 0; gone < 1000; gone += kLookMs) {
    holdFor(chip, switchedOff(kUntouched), kLookMs);
    TEST_ASSERT_FALSE(chip.asleep());
    TEST_ASSERT_FALSE(chip.off());
  }
  TEST_ASSERT_EQUAL(shows, parts.shows);
  holdFor(chip, kUntouched, 2 * kLookMs);
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
  TEST_ASSERT_TRUE(parts.shown.mark);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_the_reading_button_wakes_a_sleeping_meter_and_a_reading_begins);
  RUN_TEST(test_a_way_of_waking_that_no_order_named_does_not_wake_it_whatever_the_parts_answer);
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
  RUN_TEST(test_woken_by_a_turn_of_the_knob_it_shows_no_result);
  RUN_TEST(test_woken_by_the_push_of_the_knob_it_shows_no_result);
  RUN_TEST(test_woken_by_the_timer_it_shows_no_result);
  RUN_TEST(test_woken_by_the_reading_button_it_shows_that_reading_and_none_from_before);
  RUN_TEST(test_switched_off_and_on_again_it_shows_no_result);
  RUN_TEST(test_powered_up_again_it_shows_no_result);
  RUN_TEST(test_restarted_it_shows_no_result);
  RUN_TEST(test_a_reading_writes_nothing_to_the_boards_memory);
  RUN_TEST(test_switched_off_it_stores_what_has_changed_and_no_control_does_anything);
  RUN_TEST(test_switched_on_it_starts_and_is_told_that_the_switch_started_it);
  RUN_TEST(test_switched_off_while_the_switch_on_picture_shows_it_is_off_at_once);
  RUN_TEST(test_switched_off_while_asleep_it_never_shows_anything_and_no_control_wakes_it);
  RUN_TEST(test_switched_off_in_the_middle_of_a_reading_it_stops_there_and_starts_with_no_reading);
  RUN_TEST(test_switched_off_and_on_again_it_has_the_same_camera_film_and_settings);
  RUN_TEST(test_a_locked_camera_keeps_its_exact_aperture_through_readings_sleep_and_switching_off);
  RUN_TEST(test_the_diagnostics_screen_says_what_woke_the_meter_each_time_it_wakes);
  RUN_TEST(test_the_battery_is_read_through_the_chip_and_not_while_it_sleeps_or_is_off);
  RUN_TEST(test_the_calibration_is_written_only_when_it_is_set);
  RUN_TEST(test_a_meter_whose_controls_cannot_be_armed_looks_every_10_seconds_for_one_that_is_held);
  RUN_TEST(test_a_meter_whose_power_switch_cannot_be_armed_finds_the_switch_within_10_seconds);
  RUN_TEST(test_a_meter_whose_timer_cannot_be_armed_is_woken_by_the_power_switch_alone);
  RUN_TEST(test_a_meter_that_can_arm_nothing_restarts_each_time_it_would_have_slept);
  return UNITY_END();
}
