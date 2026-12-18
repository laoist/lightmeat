// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cstddef>
#include <cstring>

#include "driver_unity.h"
#include "run.h"
#include "saved.h"

// The meter run from waking to sleeping, with stand-ins for the real parts
// (docs/spec-v1.md, "Reading", "Screen and controls" and "Power and memory").
//
// A test works the controls through the driver (test/driver.h), which keeps
// the time: each hold says how long it lasts, and a press or a turn takes the
// time it takes. So the times in a test's comment are counted from what it
// names, the last touch or the start, and never from a clock of the test's own.

void setUp(void) {}
void tearDown(void) {}

namespace {

const ControlStates kBothPressed =
    closed({&ControlStates::readingButton, &ControlStates::knobPush});

// Powers the meter up, switched on, and leaves it untouched for 1.1 s: the
// switch-on picture's second, and a tenth more, so that the main screen shows.
void powerUp(RunDriver& run) {
  run.start(Woke::PowerUp);
  holdFor(run, kUntouched, 1100);
}

}  // namespace

// A new meter is at f/8, and the apertures go in thirds of a stop: f/9 is next.
void test_on_the_main_screen_the_knob_changes_the_set_value(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());

  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
}

// The switch-on picture (docs/spec-v1.md, "Power and memory"): the mark, the
// name, and the firmware's commit, which the tests are built with as
// "1234abc+". It shows for a second from the switch being turned on, and then
// the main screen does. Joining the battery with the switch at on counts as
// switching on.
void test_switched_on_it_shows_the_switch_on_picture_for_a_second_and_then_the_main_screen(void) {
  for (Woke woke : {Woke::PowerSwitch, Woke::PowerUp}) {
    FakeParts parts;
    RunDriver run(parts);
    run.start(woke);
    TEST_ASSERT_TRUE(parts.shown.mark);
    TEST_ASSERT_EQUAL_STRING("lightmeat", parts.shown.large.c_str());
    TEST_ASSERT_EQUAL_STRING("1234abc+", parts.shown.topRight.c_str());
    TEST_ASSERT_EQUAL_STRING("", parts.shown.topLeft.c_str());

    holdFor(run, kUntouched, 990);
    TEST_ASSERT_TRUE(parts.shown.mark);
    run.look();
    TEST_ASSERT_FALSE(parts.shown.mark);
    TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
    TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
  }
}

// Waking never shows it. Woken by the knob, or by the timer with a control
// held, here the knob left between clicks, the meter shows its main screen at
// once; woken by the reading button, the reading it is taking. The timer with
// no control held shows nothing: the meter sleeps again.
void test_woken_from_sleep_it_never_shows_the_switch_on_picture(void) {
  for (Woke woke : {Woke::OtherControl, Woke::Timer, Woke::ReadingButton}) {
    FakeParts parts;
    if (woke == Woke::Timer) parts.now = closed({&ControlStates::knobA});
    RunDriver run(parts);
    run.start(woke);
    TEST_ASSERT_FALSE(parts.shown.mark);
    TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
    TEST_ASSERT_EQUAL_STRING(woke == Woke::ReadingButton ? "..." : "--", parts.shown.large.c_str());
  }
}

// The chip can say that more than one thing woke the meter, as when a control
// is used in the moment the timer's time is up. The meter goes by the first of
// them that the chip names, in this order: the power switch, the timer, the
// reading button, any other control (docs/spec-v1.md, "Power and memory").
// With none named it was powered up. The reading button is held all through,
// so that each waking would take a reading if the meter went by the button.
void test_of_the_things_that_woke_it_the_meter_goes_by_the_switch_then_the_timer_then_the_button(
    void) {
  // The switch and the button: it is switched on, with its picture, and takes no reading.
  {
    FakeParts parts;
    parts.now = kReadingButtonDown;
    RunDriver run(parts);
    WakeCauses causes{};
    causes.powerSwitch = causes.timer = causes.readingButton = causes.otherControl = true;
    run.start(causes);
    TEST_ASSERT_TRUE(parts.shown.mark);
    TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  }
  // The timer and the button: it has looked again by itself, and with one
  // control closed and the rest open it wakes to its main screen, as a
  // control would have woken it, and takes no reading.
  {
    FakeParts parts;
    parts.now = kReadingButtonDown;
    RunDriver run(parts);
    WakeCauses causes{};
    causes.timer = causes.readingButton = causes.otherControl = true;
    run.start(causes);
    TEST_ASSERT_FALSE(parts.asleep);
    TEST_ASSERT_FALSE(parts.shown.mark);
    TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
    TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  }
  // The button and another control: the press that woke it takes a reading.
  {
    FakeParts parts;
    parts.now = kReadingButtonDown;
    RunDriver run(parts);
    WakeCauses causes{};
    causes.readingButton = causes.otherControl = true;
    run.start(causes);
    TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
    TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  }
  // Another control alone: the main screen, and no reading for a button that
  // is only still held.
  {
    FakeParts parts;
    parts.now = kReadingButtonDown;
    RunDriver run(parts);
    WakeCauses causes{};
    causes.otherControl = true;
    run.start(causes);
    TEST_ASSERT_FALSE(parts.shown.mark);
    TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
    TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  }
  // Nothing: the battery was joined, or the board reset, which is switching on.
  {
    FakeParts parts;
    parts.now = kReadingButtonDown;
    RunDriver run(parts);
    run.start(WakeCauses{});
    TEST_ASSERT_TRUE(parts.shown.mark);
    TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  }
}

// The picture's second does not count towards sleeping: switched on and left
// alone, the meter is awake for 61 seconds.
void test_the_switch_on_pictures_time_does_not_count_towards_sleeping(void) {
  FakeParts parts;
  RunDriver run(parts);
  run.start(Woke::PowerSwitch);
  holdFor(run, kUntouched, 60990);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_TRUE(parts.asleep);
}

// A control used while the picture shows ends it and does what it does on the
// main screen, so the picture never costs a turn or a press. A new meter is at
// f/8, and f/9 is the next aperture. The turn is a touch like any other: made
// 0.3 s after switching on, the meter is awake for 60 seconds from it, and
// nothing happens at 1 s, when the picture would have ended by itself.
void test_a_turn_while_the_switch_on_picture_shows_ends_it_and_changes_the_set_value(void) {
  FakeParts parts;
  RunDriver run(parts);
  run.start(Woke::PowerSwitch);
  holdFor(run, kUntouched, 290);
  TEST_ASSERT_TRUE(parts.shown.mark);

  turn(run, 1);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());

  holdFor(run, kUntouched, 59990);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_TRUE(parts.asleep);
}

// A click of the knob and a press of the settings button do the same. The
// click moves the knob on to the compensation, which then shows even at zero,
// and the settings button opens the settings.
void test_a_click_or_the_settings_button_while_the_switch_on_picture_shows_ends_it_and_acts(void) {
  FakeParts parts;
  RunDriver run(parts);
  run.start(Woke::PowerSwitch);
  holdFor(run, kUntouched, 290);
  holdFor(run, kKnobPushed, 100);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);

  FakeParts other;
  RunDriver second(other);
  second.start(Woke::PowerSwitch);
  holdFor(second, kUntouched, 290);
  holdFor(second, kSettingsButtonDown, 100);
  TEST_ASSERT_FALSE(other.shown.mark);
  TEST_ASSERT_EQUAL_STRING("Settings", other.shown.topLeft.c_str());
}

// A press of the reading button while the picture shows ends it and takes the
// reading: the picture never costs a reading. Sunny 16: 862.0 lux on the
// sensor is EV 15 behind the 30 degree tube, since 2^15 / 38.01 = 862.0
// (test_exposure works the sum), and ISO 100 film at f/8, where a new meter
// is, wants 1/500.
// The press counts 30 ms after it begins and the reading takes 150 ms from
// then (test/driver.h), so it is over 80 ms after the 100 ms press, which is
// 0.47 s after switching on. The meter is left alone from then, so it is awake
// for 60 seconds more, and nothing happens at 1 s, when the picture would have
// ended by itself.
void test_the_reading_button_while_the_switch_on_picture_shows_ends_it_and_takes_the_reading(void) {
  FakeParts parts;
  parts.lux = 862.0f;
  RunDriver run(parts);
  run.start(Woke::PowerSwitch);
  holdFor(run, kUntouched, 290);
  TEST_ASSERT_TRUE(parts.shown.mark);

  holdFor(run, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());

  holdFor(run, kUntouched, kPressCountsMs + kReadingMs - 100);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());
  holdFor(run, kUntouched, 59990);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_TRUE(parts.asleep);
}

// The rule for any start holds through the picture: a control pressed as the
// meter is switched on does nothing until it is let go or 2 seconds have
// passed, and a turn made meanwhile is dropped. Neither is a control being
// used, so the picture shows for its whole second and gives way to the main
// screen by the clock, while the press is still being waited for. A new meter
// is at f/8. Let go at 1.5 s, the button's next press takes a reading.
void test_a_control_pressed_as_the_meter_is_switched_on_does_not_end_the_switch_on_picture(void) {
  ControlStates stuckAndTurned = kReadingButtonDown;
  stuckAndTurned.knobClicks = 1;
  FakeParts parts;
  parts.now = kReadingButtonDown;
  RunDriver run(parts);
  run.start(Woke::PowerSwitch);
  holdFor(run, kReadingButtonDown, 500);
  holdFor(run, stuckAndTurned, 10);
  holdFor(run, kReadingButtonDown, 480);
  TEST_ASSERT_TRUE(parts.shown.mark);

  holdFor(run, kReadingButtonDown, 510);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  holdFor(run, kUntouched, 100);
  holdFor(run, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
}

// A click moves the knob on to the compensation, which then shows even at
// zero. The settings button opens the settings, and a second press leaves them.
void test_a_click_moves_the_knob_on_and_the_settings_button_opens_and_leaves_the_settings(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);

  holdFor(run, kKnobPushed, 100);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());

  // The reading button takes a reading there too.
  holdFor(run, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  holdFor(run, kUntouched, 100);

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// On the main screen the settings button opens the settings, on their first
// row: the film, which on a new meter is Acros II. It does that at the press,
// and nothing more however long it is kept pressed.
void test_the_settings_button_opens_the_settings_from_the_main_screen(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  holdFor(run, kSettingsButtonDown, 100);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Film", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Acros II", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);
  TEST_ASSERT_EQUAL(0, parts.shown.highlightedRow);

  holdFor(run, kSettingsButtonDown, 5000);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
}

// In the settings each press of the button goes back one level. From the list
// of films it goes back to the settings and loads nothing: the highlight was
// on CHS 100 II, and Acros II is still loaded. From an open row it goes back to
// the list: a click opens calibration. From the list it goes back to the main
// screen.
void test_in_the_settings_each_press_of_the_settings_button_goes_back_one_level(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  pressSettingsButton(run);
  click(run);
  turnTo(run, "CHS 100 II");
  TEST_ASSERT_EQUAL_STRING("Film", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("CHS 100 II", parts.shown.rows[parts.shown.highlightedRow].name.c_str());

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Film", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Acros II", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);
  TEST_ASSERT_EQUAL(0, parts.shown.highlightedRow);

  turnTo(run, "Calibrate");
  click(run);
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.topRight.c_str());
}

// The custom films are two levels further in than the settings: the list of
// them, and then one custom film's three numbers. Each press of the settings
// button goes back one level from there too. A click on the custom films' row
// of the settings opens the list on Custom 1, and a click on Custom 2 opens
// its numbers with the knob on the box speed, which starts at 100: six thirds
// of a stop on is 400.
//
// In a custom film's numbers a click moves the knob on to the next of them,
// once, however long it lasts, and a reading leaves them as they were, with
// "..." at the right of the top line meanwhile.
void test_from_a_custom_films_numbers_each_press_of_the_settings_button_goes_back_one_level(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  pressSettingsButton(run);
  turnTo(run, "Custom films");
  TEST_ASSERT_EQUAL_STRING("Custom films", parts.shown.rows[1].name.c_str());
  click(run);
  TEST_ASSERT_EQUAL_STRING("Custom", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Custom 1", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  turnTo(run, "Custom 2");
  click(run);
  TEST_ASSERT_EQUAL_STRING("Custom 2", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Box speed", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(0, parts.shown.highlightedRow);
  turn(run, 6);
  TEST_ASSERT_EQUAL_STRING("400", parts.shown.rows[0].value.c_str());

  holdFor(run, kKnobPushed, 3000);
  TEST_ASSERT_EQUAL(1, parts.shown.highlightedRow);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("Threshold", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL(1, parts.shown.highlightedRow);

  parts.lux = 862.0f;
  holdFor(run, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL_STRING("Custom 2", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topRight.c_str());
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("Custom 2", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.topRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(1, parts.shown.highlightedRow);

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("Custom", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Custom 2", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("400", parts.shown.rows[parts.shown.highlightedRow].value.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Custom films", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);
  TEST_ASSERT_EQUAL(1, parts.shown.highlightedRow);

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.topRight.c_str());
}

// A press of the knob is a click however long it lasts, and it counts as the
// knob is pressed. Kept pressed for 3 seconds on the main screen, it has moved
// the knob on to compensation, which then shows even at zero, and it does
// nothing more: the settings stay shut. Kept pressed for 3 seconds on the
// lock's row of the settings, it has flipped the lock once.
void test_a_long_press_of_the_knob_is_one_click_on_the_main_screen_and_in_the_settings(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);

  holdFor(run, kKnobPushed, 3000);
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);

  pressSettingsButton(run);
  turnTo(run, "Lock");
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("off", parts.shown.rows[1].value.c_str());
  holdFor(run, kKnobPushed, 3000);
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[1].value.c_str());
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[1].value.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);
}

// So a press that outlasts the 60 seconds before the meter sleeps is a click
// all the same. The knob is pushed on the lock's row of the settings and never
// let go: the meter is asleep 61 seconds later, and wakes with the camera
// locked, which puts the knob on compensation.
void test_a_press_of_the_knob_that_outlasts_the_time_to_sleep_is_still_a_click(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  pressSettingsButton(run);
  turnTo(run, "Lock");
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[1].name.c_str());

  holdFor(run, kKnobPushed, 61000);
  TEST_ASSERT_TRUE(parts.asleep);

  run.start(Woke::OtherControl);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
}

// Sunny 16: 862.0 lux on the sensor is EV 15, and ISO 100 film at f/16 wants
// 1/125. Until the meter has the light, the result shows "...".
//
// The meter takes the light by the sensor maker's rule (lib/sensor, and
// test_sensor for its figures): it sets the sensor to gain 1/8 and 100 ms,
// rests it, and takes its counts, which in this light are the reading. The
// press counts at its third look, 30 ms in, and the sensor is set at that
// look. Its rest is 2.5 ms and 1.3 integration times, 132.5 ms, which is 134
// by the meter's clock, and is counted from the look after: so the counts are
// not taken 140 ms after the sensor is set, and are taken at 150.
void test_the_reading_button_takes_a_reading_which_shows_dots_until_the_sensor_has_rested(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 6);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());

  parts.lux = 862.0f;
  holdFor(run, kReadingButtonDown, 20);
  TEST_ASSERT_EQUAL(0, parts.sensitivities.size());
  run.look();
  TEST_ASSERT_EQUAL(1, parts.sensitivities.size());
  TEST_ASSERT_TRUE(parts.sensitivities[0] == (Sensitivity{Gain::Eighth, IntegrationTime::Ms100}));
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());

  holdFor(run, kUntouched, 140);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL_STRING("f/16", parts.shown.middleLeft.c_str());

  run.look();
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL(1, parts.sensitivities.size());
}

// In the dark the rule goes through seven sensitivities before it has the
// light: the four gains at 100 ms, and then 200, 400 and 800 ms at gain 2.
// Each is rested before its counts are taken, the longer times for longer:
// 150 ms from one being set to the next for each of the first four, then 280,
// 540 and 1060 (test/driver.h works them), which is 2480 ms, about two and a
// half seconds. The result shows "..." all the while.
//
// 0.5 lux is under the 0.84 lux that 100 counts at gain 2 and 400 ms come to,
// so it is read at 800 ms. It is not too dark, so there is a result.
void test_a_reading_in_the_dark_goes_through_seven_sensitivities_in_two_and_a_half_seconds(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);

  parts.lux = 0.5f;
  holdFor(run, kReadingButtonDown, 30);
  holdFor(run, kUntouched, 2470);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL(7, parts.sensitivities.size());

  run.look();
  const Sensitivity kSeven[] = {
      {Gain::Eighth,  IntegrationTime::Ms100},
      {Gain::Quarter, IntegrationTime::Ms100},
      {Gain::One,     IntegrationTime::Ms100},
      {Gain::Two,     IntegrationTime::Ms100},
      {Gain::Two,     IntegrationTime::Ms200},
      {Gain::Two,     IntegrationTime::Ms400},
      {Gain::Two,     IntegrationTime::Ms800},
  };
  TEST_ASSERT_EQUAL(7, parts.sensitivities.size());
  for (int nth = 0; nth < 7; nth++) TEST_ASSERT_TRUE(parts.sensitivities[nth] == kSeven[nth]);
  const std::string result = parts.shown.large;
  TEST_ASSERT_TRUE(result != "..." && result != "--" && result != "too dark");
}

// Fewer than 15 counts at the most sensitive setting are too dark to read
// (test_sensor): 0.05 lux is 0.05 / 0.0042 = 12 of them. The meter says so
// once it has been through the seven sensitivities, and not before.
void test_a_light_too_dark_to_read_says_so_once_the_most_sensitive_setting_has_been_tried(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);

  parts.lux = 0.05f;
  holdFor(run, kReadingButtonDown, kPressCountsMs);
  holdFor(run, kUntouched, kDarkReadingMs - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("too dark", parts.shown.large.c_str());
}

// A sensor that is full at its least sensitive setting has more light on it
// than it can count, by an amount nobody knows, so the reading is too bright
// and no result is made of it (test_sensor). The fake sensor is full at every
// sensitivity in 1.0e9 lux. The rule shortens the time twice, from 100 ms to
// 50 and to 25 at gain 1/8, and the meter says so then, and not before: "..."
// shows until the third counts are in.
//
// The reading before, sunny 16 at f/16 and ISO 100, which is 1/125, is
// replaced, as it is by any reading that the sensor answered.
void test_a_light_too_bright_to_count_says_so_once_the_least_sensitive_setting_has_been_tried(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 6);
  pressReadingButton(run);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
  int before = static_cast<int>(parts.sensitivities.size());

  parts.lux = 1.0e9f;
  holdFor(run, kReadingButtonDown, kPressCountsMs);
  while (parts.sensitivities.size() < before + 3u) {
    TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
    run.look();
  }
  TEST_ASSERT_TRUE(kEighth100 == parts.sensitivities[before]);
  TEST_ASSERT_TRUE(kEighth50 == parts.sensitivities[before + 1]);
  TEST_ASSERT_TRUE(kEighth25 == parts.sensitivities[before + 2]);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());

  holdFor(run, kUntouched, kReadingMs);
  TEST_ASSERT_EQUAL_STRING("too bright", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.leftover.c_str());
  TEST_ASSERT_EQUAL(before + 3, parts.sensitivities.size());
}

// "Too bright" begins well short of a full sensor: at more than 100 000 lux,
// which is as far as the sensor's maker measured it and fitted the correction
// for bright light (docs/spec-v1.md, "The light from the sensor"). The whole
// way, from a light on the fake sensor to the screen, at each side of that.
//
// 99 900 lux is 21 850.43 lux by the table, and at gain 1/8 and 25 ms that is
// 10 161.1 counts. The sensor gives 10 161, which are 99 896.46 lux
// (test_readings works the sum for 10 163) and EV 21.86. At f/16 and ISO 100
// that wants 256 / 2^21.86 = 1/14 850 s, and the fastest speed is 1/8000: 0.9
// stop short, which is 1 stop to the nearest third. 100 100 lux is 21 862.76
// lux by the table and 10 166.8 counts. The sensor gives 10 167, a sixth of
// what it can count, and the meter says "too bright".
//
// The diagnostics screen says the same of each, by the rule and with the
// sensor held at that sensitivity, and still shows the counts.
void test_a_light_is_read_up_to_100_000_lux_and_past_it_is_too_bright_though_the_sensor_is_not_full(
    void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 6);

  // Each reading is at three sensitivities, 100 ms, 50 and 25, and is over
  // within a second of its press.
  parts.lux = 99900.0f;
  pressReadingButton(run);
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_TRUE(kEighth25 == parts.sensitivities.back());
  TEST_ASSERT_EQUAL_STRING("f/16", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1/8000", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL_STRING("-1.0", parts.shown.leftover.c_str());

  parts.lux = 100100.0f;
  pressReadingButton(run);
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_TRUE(kEighth25 == parts.sensitivities.back());
  TEST_ASSERT_EQUAL_STRING("too bright", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.leftover.c_str());

  openDiagnostics(run);
  click(run);
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too bright", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("10167", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("By rule", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("x1/8 25ms", parts.shown.rows[2].value.c_str());
  // Held at the least sensitive setting, a click on from the rule.
  turn(run, 1);
  holdFor(run, kUntouched, 1100);
  TEST_ASSERT_EQUAL_STRING("Held at", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("x1/8 25ms", parts.shown.rows[2].value.c_str());
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too bright", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("10167", parts.shown.rows[0].value.c_str());

  parts.lux = 99900.0f;
  holdFor(run, kUntouched, 1100);
  TEST_ASSERT_EQUAL_STRING("99896 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 21.9", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("10161", parts.shown.rows[0].value.c_str());
}

// A light that never steadies is not waited for beyond its fourteenth counts,
// and where those are no fair reading by themselves the reading is unsteady:
// no result is made of the last counts, or of any average (test_sensor). The
// fake sensor's unsteady light starts the reading again at every third
// counts, so the sensor is set fourteen times, and the meter then says so.
// Each of the fourteen is at 100 ms, 150 ms from one being set to the next
// (test/driver.h): 2100 ms.
void test_a_light_that_never_steadies_says_unsteady_after_fourteen_counts(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 6);
  pressReadingButton(run);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
  int before = static_cast<int>(parts.sensitivities.size());

  parts.unsteady = true;
  holdFor(run, kReadingButtonDown, kPressCountsMs);
  holdFor(run, kUntouched, 14 * kReadingMs - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("unsteady", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL(before + 14, parts.sensitivities.size());

  // A steady light after it is read as ever.
  parts.unsteady = false;
  pressReadingButton(run);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
}

// A reading does not outlive a sleep, whatever became of it (docs/spec-v1.md,
// "Reading" and "Power and memory"). Each of the five ways a reading ends
// shows until the meter sleeps: a result, or the words that say why there is
// none. The meter wakes from each with no reading: "--", and neither that
// result nor those words. Each took the place of sunny 16's result, 1/500 at
// a new meter's f/8, so that is not what wakes either. The light of the five
// is two stops darker, 215.5 lux, which is EV 13 and wants 64 / 8192 = 1/128 s.
void test_whatever_became_of_a_reading_the_meter_wakes_from_sleep_with_none(void) {
  const struct {
    float lux;
    bool unsteady, sensor;
    const char* shown;
  } each[] = {
      {215.5f,   false, true,  "1/125"     },
      {  0.05f,  false, true,  "too dark"  },
      {  1.0e9f, false, true,  "too bright"},
      {862.0f,   true,  true,  "unsteady"  },
      {862.0f,   false, false, "no sensor" },
  };
  for (const auto& one : each) {
    FakeParts parts;
    RunDriver run(parts);
    powerUp(run);
    pressReadingButton(run);
    TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());

    parts.lux = one.lux;
    parts.unsteady = one.unsteady;
    parts.sensor = one.sensor;
    pressReadingButton(run);
    holdFor(run, kUntouched, kDarkReadingMs);
    TEST_ASSERT_EQUAL_STRING(one.shown, parts.shown.large.c_str());

    holdFor(run, kUntouched, 61000);
    TEST_ASSERT_TRUE_MESSAGE(parts.asleep, one.shown);
    run.start(Woke::OtherControl);
    TEST_ASSERT_EQUAL_STRING_MESSAGE("--", parts.shown.large.c_str(), one.shown);
  }
}

// A sensor that stops answering while a reading is taken, as when a wire comes
// off, fails the reading as a missing one does: "no sensor", and no result.
// The reading is over a second and a half after the sensor did not answer.
// It takes the reading before with it: sunny 16 at f/16 and ISO 100 was 1/125,
// and that does not come back (docs/spec-v1.md, "Reading"). The words stay
// where the result would be, whatever is turned, until the next reading:
// with the wire back on, the same light at f/11, a stop wider, is 1/250.
//
// The second reading is of a dim light. Its press counts 30 ms in, and the
// sensor's counts are first asked for 150 ms after that (test/driver.h), which
// is 80 ms after the 100 ms the button is held for. The sensor is gone by then.
void test_a_sensor_that_stops_answering_while_a_reading_is_taken_says_no_sensor(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 6);
  pressReadingButton(run);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());

  parts.lux = 0.5f;
  holdFor(run, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  parts.sensor = false;
  holdFor(run, kUntouched, kPressCountsMs + kReadingMs - 100 - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());

  holdFor(run, kUntouched, 1490);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL(1, static_cast<int>(parts.sensitivities.size()) - 1);  // set once for each reading

  holdFor(run, kUntouched, 30000);
  turn(run, -3);
  TEST_ASSERT_EQUAL_STRING("f/11", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.leftover.c_str());

  parts.sensor = true;
  parts.lux = 862.0f;
  pressReadingButton(run);
  holdFor(run, kUntouched, kReadingMs);
  TEST_ASSERT_EQUAL_STRING("1/250", parts.shown.large.c_str());
}

// A read from the sensor is a reading only if every step of it answered:
// choosing which of the sensor's registers to read, and both of its bytes.
// The board's adapter says so in one answer (src/main.cpp), and anything else
// is no answer. This sensor is there all along, and takes the sensitivity it
// is set to: it answers the write. The read of its counts is not answered,
// though counts are handed over, as a bus that nobody checked would hand over
// whatever it held. No reading is made of them: the meter says "no sensor",
// and goes on saying it once the reading is over, a second and a half later.
// The counts were of a dim light that would have given a time of seconds, and
// the reading before was 1/125 at f/16 in sunny 16: neither shows.
void test_a_sensor_that_takes_its_sensitivity_and_does_not_answer_the_read_gives_no_reading(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 6);
  pressReadingButton(run);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());

  parts.lux = 0.5f;
  parts.countsSilent = true;
  holdFor(run, kReadingButtonDown, 100);
  holdFor(run, kUntouched, kPressCountsMs + kReadingMs - 100 - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL(1, static_cast<int>(parts.sensitivities.size()) - 1);  // it was set, and took it

  holdFor(run, kUntouched, 1490);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());

  // The diagnostics screen's own readings are held to the same.
  openDiagnostics(run);
  holdFor(run, kUntouched, 500);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.topRight.c_str());
}

// A sensor that is there and does not take what it is set to is no better: it
// would go on counting at the sensitivity it had, and its counts would be
// read as if at another. The reading fails at the next look, as "no sensor",
// which stays once it is over.
void test_a_sensor_that_does_not_take_its_sensitivity_says_no_sensor(void) {
  FakeParts parts;
  parts.sensorDeaf = true;
  RunDriver run(parts);
  powerUp(run);

  holdFor(run, kReadingButtonDown, kPressCountsMs);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  holdFor(run, kUntouched, 1490);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
}

// While a reading is taken the controls are looked at and do nothing, and
// turns made then are dropped, not kept for later. The reading here is a slow
// one, in a dim light of 0.5 lux: it is over 2480 ms after the press counts,
// which is 30 ms after it begins.
void test_the_controls_do_nothing_while_a_reading_is_taken_and_turns_made_then_are_dropped(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 0.5f;
  holdFor(run, kReadingButtonDown, 100);

  turn(run, 3);
  holdFor(run, kKnobPushed, 900);
  holdFor(run, kUntouched, 100);
  holdFor(run, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());

  // Two more clicks, handed over at the look that ends the reading: 1210 ms
  // have gone since the press began.
  holdFor(run, kUntouched, kPressCountsMs + kDarkReadingMs - 1210 - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  parts.now = kUntouched;
  parts.now.knobClicks = 2;
  run.look();
  TEST_ASSERT_TRUE(parts.shown.large != "...");
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  // Afterwards the knob counts again.
  holdFor(run, kUntouched, 100);
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
}

// Two clicks put the knob on the camera. The press that takes a reading puts
// it back on the set value, so the turn after a reading changes that and the
// camera stays. A new meter is at f/8 on camera 1, and f/9 is the next aperture.
void test_a_reading_puts_the_knob_back_on_the_set_value(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  click(run);
  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);

  holdFor(run, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_TRUE(parts.shown.large != "...");
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);

  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// A push of the knob that began before a reading was over does nothing once
// it is: a click then would move the knob off the set value again. On the
// compensation the screen would show "0.0", and the highlight would be there.
//
// A reading in this light takes 150 ms from the press that begins it counting,
// which is 30 ms after that press begins (test/driver.h).
void test_a_push_of_the_knob_that_began_before_a_reading_was_over_does_nothing(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);

  // Pushed before the reading button, and both let go while the reading is
  // taken: 120 ms after the reading button's press counts.
  holdFor(run, kKnobPushed, 60);
  holdFor(run, kBothPressed, 150);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  holdFor(run, kUntouched, 600);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);
  TEST_ASSERT_EQUAL_STRING("", parts.shown.middleRight.c_str());

  // Pushed while the reading is taken, and let go after it.
  holdFor(run, kReadingButtonDown, 100);
  holdFor(run, kKnobPushed, 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  holdFor(run, kKnobPushed, 190);
  TEST_ASSERT_TRUE(parts.shown.large != "...");
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);

  // Kept pushed from before the reading until long after it.
  holdFor(run, kKnobPushed, 60);
  holdFor(run, kBothPressed, 150);
  holdFor(run, kKnobPushed, 3200);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL(3, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);

  // Once it has been let go, the next click counts.
  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
}

// While a reading is taken the settings button does nothing, like the other
// controls. A press of it that began before the reading was over does nothing
// either, however long it lasts. The next press counts.
void test_the_settings_button_does_nothing_while_a_reading_is_taken(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);

  // Pressed and let go while the reading is taken: it is over 180 ms after the
  // reading button's press begins (test/driver.h), and the settings button is
  // let go at 150.
  holdFor(run, kReadingButtonDown, 100);
  holdFor(run, kSettingsButtonDown, 50);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  holdFor(run, kUntouched, 500);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  // Pressed while the reading is taken, and kept pressed until long after it.
  holdFor(run, kReadingButtonDown, 100);
  holdFor(run, kSettingsButtonDown, 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  holdFor(run, kSettingsButtonDown, 3790);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  // Once it has been let go, the next press counts.
  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
}

// A reading that fails puts the knob back all the same: it was the press that
// did it. With no sensor the reading is over after 1.5 seconds, and its words
// stay.
void test_a_reading_that_fails_puts_the_knob_back_on_the_set_value_too(void) {
  FakeParts parts;
  parts.sensor = false;
  RunDriver run(parts);
  powerUp(run);
  click(run);
  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);

  holdFor(run, kReadingButtonDown, 100);
  holdFor(run, kUntouched, 1500);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// Calibrating needs readings, so a reading taken in the settings leaves them
// as they were: here on calibration, with its row open. Open, it shows the EV
// of the held reading at the right of the top line. 862.0 lux is EV 15, and
// three clicks of the knob on calibration are three tenths of a stop.
//
// The knob was on the camera when the settings were opened. The reading put it
// back on the set value all the same, which shows once the settings are left:
// a new meter is at f/8 on camera 1, and f/9 is the next aperture.
void test_a_reading_taken_in_the_settings_leaves_them_open_on_the_same_row(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  click(run);
  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);
  pressSettingsButton(run);
  turnTo(run, "Calibrate");
  click(run);
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);

  parts.lux = 862.0f;
  pressReadingButton(run);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Cal lock", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 15.0", parts.shown.topRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(1, parts.shown.highlightedRow);

  turn(run, 3);
  TEST_ASSERT_EQUAL_STRING("EV 15.3", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", parts.shown.rows[1].value.c_str());

  pressSettingsButton(run);  // back to the list
  pressSettingsButton(run);  // and to the main screen
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// With no sensor the reading fails: "no sensor" where the result would be,
// from the press until the next reading (docs/spec-v1.md, "Reading"). The
// reading is over a second and a half after it began, and until then the
// controls do nothing, as while any reading is taken: a turn made 1.4 s in is
// dropped, and one made after 1.5 s takes a new meter's f/8 to f/9, under the
// same words. With a sensor there, the next press takes a reading, and sunny
// 16 at f/9 is "1/500" and "+0.3" (worked beside the calibration's tests).
void test_without_a_sensor_it_says_so_until_the_next_reading(void) {
  FakeParts parts;
  parts.sensor = false;
  RunDriver run(parts);
  // Woken by the reading button, so the reading begins as it wakes, exactly.
  run.start(Woke::ReadingButton);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());

  holdFor(run, kUntouched, 1400);
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  holdFor(run, kUntouched, 80);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  holdFor(run, kUntouched, 100);
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  holdFor(run, kUntouched, 50000);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  parts.sensor = true;
  pressReadingButton(run);
  holdFor(run, kUntouched, kReadingMs);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", parts.shown.leftover.c_str());
}

// Storing wears the board's memory a little, so it waits until the knob has
// been left alone for 3 seconds, and happens once. The knob is turned twice, a
// second apart, and the 3 seconds are counted from the second turn.
void test_a_change_is_stored_3_seconds_after_the_last_touch(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, kUntouched, 4900);
  TEST_ASSERT_EQUAL(0, parts.writes);  // nothing to store

  turn(run, 1);
  holdFor(run, kUntouched, 990);
  turn(run, 1);
  holdFor(run, kUntouched, 2990);
  TEST_ASSERT_EQUAL(0, parts.writes);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_EQUAL(1, parts.writes);
  holdFor(run, kUntouched, 9990);
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// It is awake for 60 seconds from the last touch, and then asleep.
void test_it_sleeps_after_60_seconds_untouched(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 1);
  holdFor(run, kUntouched, 59990);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_TRUE(parts.asleep);
}

// A sleeping meter's screen is dark, and it is the meter that says so: the
// last screen it shows before it sleeps has nothing on it, and says that it
// is dark because the meter is asleep. Switched off, it says that instead
// (docs/spec-v1.md, "Power and memory": the meter "darkens the screen and
// sleeps"). The fake refuses a screen shown after the sleep. The meter is at
// f/9, a click on from a new meter's f/8, so that there is something on the
// screen to go.
void test_before_it_sleeps_it_shows_a_dark_screen_that_says_asleep_or_switched_off(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 1);
  TEST_ASSERT_TRUE(parts.shown.dark == Dark::No);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());

  holdFor(run, kUntouched, 60010);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_TRUE(parts.shown.dark == Dark::Asleep);
  TEST_ASSERT_EQUAL_STRING("", parts.shown.middleLeft.c_str());

  run.start(Woke::OtherControl);
  TEST_ASSERT_TRUE(parts.shown.dark == Dark::No);
  holdFor(run, switchedOff(kUntouched), 10);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_TRUE(parts.shown.dark == Dark::Off);
  TEST_ASSERT_EQUAL_STRING("", parts.shown.middleLeft.c_str());
}

// The sensor is shut down before each sleep, so that it draws no current
// through it (docs/spec-v1.md, "Power and memory"): the order is sent once,
// before the sleep and never while the meter is awake, and the fake refuses
// one sent after the sleep. Switching the meter off is a sleep as well, and
// has it too.
void test_the_sensor_is_shut_down_once_before_each_sleep(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  pressReadingButton(run);
  holdFor(run, kUntouched, 59000);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_EQUAL(0, parts.sensorShutDowns);

  holdFor(run, kUntouched, 2000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.sensorShutDowns);

  run.start(Woke::OtherControl);
  holdFor(run, switchedOff(kUntouched), 10);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(2, parts.sensorShutDowns);
}

// A sensor that does not take the order, or is not there to, changes nothing:
// the meter sleeps all the same, having sent it once. Nothing more can be
// done for it, and a sensor that does not answer is found missing at the next
// reading.
void test_a_sensor_that_does_not_take_its_shut_down_does_not_keep_the_meter_awake(void) {
  for (bool gone : {false, true}) {
    FakeParts parts;
    parts.sensorDeaf = !gone;
    parts.sensor = !gone;
    RunDriver run(parts);
    powerUp(run);
    holdFor(run, kUntouched, 61000);
    TEST_ASSERT_TRUE(parts.asleep);
    TEST_ASSERT_EQUAL(1, parts.sensorShutDowns);
    TEST_ASSERT_EQUAL(0, parts.sensorShutDownsTaken);
  }
}

// Calibrating means reading a phone as well, which takes longer than a minute,
// so with calibration open the meter stays awake for 5 minutes: 300 seconds
// from the last touch, which is a turn of the open row.
void test_with_calibration_open_it_sleeps_after_5_minutes_untouched(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  pressSettingsButton(run);
  turnTo(run, "Calibrate");
  click(run);
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);
  turn(run, 1);

  holdFor(run, kUntouched, 299990);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_TRUE(parts.asleep);
}

// The 5 minutes are for a calibration that is open. With the highlight only
// on its row the meter sleeps after 60 seconds, as anywhere else: 60 seconds
// from the turn that put the highlight there.
void test_with_calibration_highlighted_but_not_open_it_sleeps_after_60_seconds(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  pressSettingsButton(run);
  turnTo(run, "Calibrate");
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);

  holdFor(run, kUntouched, 59990);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_TRUE(parts.asleep);
}

// The millisecond count wraps round to zero after 49 days (at 4294967296),
// which must not keep the meter awake or put it to sleep early. The meter is
// powered up 8.3 s before the wrap, and turned a click a moment later.
void test_it_sleeps_on_time_when_the_millisecond_count_wraps(void) {
  FakeParts parts;
  RunDriver run(parts);
  run.nowMs = 4294959000u;
  run.start(Woke::PowerUp);
  holdFor(run, kUntouched, 100);
  turn(run, 1);

  holdFor(run, kUntouched, 57000);  // 57 s after the turn, across the wrap
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, kUntouched, 5000);  // 62 s after it
  TEST_ASSERT_TRUE(parts.asleep);
}

// Set never to sleep, it still stores what changed: a flat battery must not
// lose it. A click on the sleep row of the settings flips it.
void test_set_never_to_sleep_it_stays_awake_and_still_stores(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  pressSettingsButton(run);
  turnTo(run, "Sleep");
  TEST_ASSERT_EQUAL_STRING("Sleep", parts.shown.rows[1].name.c_str());
  click(run);
  TEST_ASSERT_EQUAL_STRING("never", parts.shown.rows[1].value.c_str());

  holdFor(run, kUntouched, 90000);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// A reading in the dark takes about two and a half seconds. They do not count
// towards sleeping. In 0.5 lux the reading is over 2480 ms after the press
// counts, which is 30 ms after it begins (test/driver.h).
void test_the_time_a_reading_takes_does_not_count_towards_sleeping(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 0.5f;
  holdFor(run, kReadingButtonDown, 100);
  holdFor(run, kUntouched, kPressCountsMs + kDarkReadingMs - 100 - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  run.look();
  TEST_ASSERT_TRUE(parts.shown.large != "...");

  holdFor(run, kUntouched, 59990);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_TRUE(parts.asleep);
}

// A meter that has never stored anything has a new meter to store, and nobody
// has touched it to set the 3 seconds going. After that there is nothing new.
void test_it_is_stored_before_it_sleeps_and_not_written_when_nothing_has_changed(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, kUntouched, 60900);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writes);

  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 61000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// EV 15 at ISO 100 and f/16 is 1/128. With +1.3 stops of compensation that is
// 1/51, and the nearest shutter speed, 1/60, leaves a third of a stop owing.
// It went to sleep with the knob on the compensation, and wakes with it on the
// set value, with every setting as it was and no result: the reading is not
// kept through a sleep.
void test_it_wakes_with_its_settings_as_they_were_on_the_main_screen_and_with_no_result(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 6);
  parts.lux = 862.0f;
  pressReadingButton(run);
  click(run);
  turn(run, 4);
  ScreenText before = parts.shown;
  TEST_ASSERT_EQUAL_STRING("+1.3", before.middleRight.c_str());
  TEST_ASSERT_EQUAL_STRING("1/60", before.large.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", before.leftover.c_str());

  holdFor(run, kSettingsButtonDown, 100);  // asleep in the settings
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  holdFor(run, kUntouched, 61000);
  TEST_ASSERT_TRUE(parts.asleep);

  run.start(Woke::OtherControl);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("f/16", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+1.3", parts.shown.middleRight.c_str());
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.leftover.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);
}

// Three clicks put the knob on the rated ISO, and the meter is left to sleep.
// It wakes with the knob on the set value, so the first turn changes that and
// not the rated ISO. A new meter is at f/8 and ISO 100; f/9 is the next aperture.
void test_it_wakes_with_the_knob_on_the_set_value(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  click(run);
  click(run);
  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopRight);
  holdFor(run, kUntouched, 99000);
  TEST_ASSERT_TRUE(parts.asleep);

  run.start(Woke::OtherControl);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);
  holdFor(run, kUntouched, 100);
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.topRight.c_str());
}

// A locked camera's knob never rests on the set value. A click on the lock's
// row of the settings flips it. After a reading the knob is on compensation,
// which shows even at zero while the knob is on it, and after a wake it is
// there too. A new meter is at f/8, and compensation goes in thirds of a stop.
void test_with_a_camera_locked_a_reading_and_a_wake_leave_the_knob_on_compensation(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  pressSettingsButton(run);
  turnTo(run, "Lock");
  click(run);
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[1].value.c_str());
  pressSettingsButton(run);  // the main screen again
  click(run);  // on to the camera
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);

  parts.lux = 862.0f;
  pressReadingButton(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", parts.shown.middleRight.c_str());

  click(run);  // on to the camera again, and left to sleep
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);
  holdFor(run, kUntouched, 66300);
  TEST_ASSERT_TRUE(parts.asleep);

  run.start(Woke::OtherControl);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
  holdFor(run, kUntouched, 100);
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.7", parts.shown.middleRight.c_str());
}

// The press that woke it does nothing more, however long it lasts. The sensor
// is set as the meter wakes, and the meter has the light 150 ms later
// (test/driver.h). The button is kept pressed for 5 seconds.
void test_the_reading_button_wakes_it_and_takes_a_reading_in_the_same_press(void) {
  FakeParts parts;
  parts.lux = 862.0f;
  parts.now = kReadingButtonDown;
  RunDriver run(parts);
  run.start(Woke::ReadingButton);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());

  holdFor(run, kReadingButtonDown, kReadingMs - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  holdFor(run, kReadingButtonDown, 5000);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());  // f/8: two stops from f/16's 1/125
}

// The turn that woke it must not also change the set value.
void test_the_knob_wakes_it_and_changes_nothing(void) {
  // The knob, mid-turn: one turning contact closed and then the other, each
  // with a click to hand over.
  ControlStates midTurn = closed({&ControlStates::knobA});
  midTurn.knobClicks = 1;
  ControlStates lateClick = closed({&ControlStates::knobB});
  lateClick.knobClicks = 1;
  FakeParts parts;
  parts.now = midTurn;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  // Still between clicks, and the click it completes arrives late.
  holdFor(run, closed({&ControlStates::knobA}), 50);
  holdFor(run, lateClick, 50);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  // Let go, and the next press counts.
  holdFor(run, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);

  // The push of the knob wakes it too, and that push does nothing more however
  // long it lasts. Kept pushed for 5 seconds, the knob is still on the set
  // value: on compensation the screen would show "0.0".
  FakeParts pushed;
  pushed.now = kKnobPushed;
  RunDriver other(pushed);
  other.start(Woke::OtherControl);
  holdFor(other, kKnobPushed, 5000);
  holdFor(other, kUntouched, 100);
  TEST_ASSERT_TRUE(pushed.shown.highlighted == Piece::MiddleLeft);
  TEST_ASSERT_EQUAL_STRING("", pushed.shown.middleRight.c_str());
}

// A button pressed in a bag, or a knob left between clicks, must not hold the
// meter up for ever: it is waited for 2 seconds, and then the other controls
// work. A turn made before that is dropped. A new meter is at f/8, and a turn
// after it gives f/9. The stuck press itself does nothing, however long it
// lasts: the button has to be let go and pressed again to take a reading.
void test_a_control_stuck_as_the_meter_wakes_is_waited_for_only_2_seconds(void) {
  ControlStates stuckAndTurned = kReadingButtonDown;
  stuckAndTurned.knobClicks = 1;
  FakeParts parts;
  RunDriver run(parts);
  run.start(Woke::PowerUp);

  holdFor(run, kReadingButtonDown, 1000);
  holdFor(run, stuckAndTurned, 10);
  holdFor(run, kReadingButtonDown, 990);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  holdFor(run, stuckAndTurned, 10);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());

  holdFor(run, kReadingButtonDown, 2900);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  holdFor(run, kReadingButtonDown, 100);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
}

// The settings button cannot wake the meter, but it can be pressed as something
// else does. Like the other controls it then does nothing until it has been
// let go, so the settings stay shut. The next press opens them.
//
// Stuck, it is waited for 2 seconds like any other control. After that the
// other controls work: a new meter is at f/8, and a turn gives f/9. The stuck
// press still does nothing, however long it lasts, until the button has been
// let go and pressed again.
void test_the_settings_button_pressed_as_the_meter_wakes_does_nothing_until_it_is_let_go(void) {
  FakeParts parts;
  parts.now = kSettingsButtonDown;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  holdFor(run, kSettingsButtonDown, 500);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());

  ControlStates stuckAndTurned = kSettingsButtonDown;
  stuckAndTurned.knobClicks = 1;
  FakeParts stuck;
  RunDriver other(stuck);
  other.start(Woke::PowerUp);
  holdFor(other, kSettingsButtonDown, 2000);
  holdFor(other, stuckAndTurned, 10);
  TEST_ASSERT_EQUAL_STRING("f/9", stuck.shown.middleLeft.c_str());
  holdFor(other, kSettingsButtonDown, 2900);
  holdFor(other, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", stuck.shown.topLeft.c_str());

  pressSettingsButton(other);
  TEST_ASSERT_EQUAL_STRING("Settings", stuck.shown.topLeft.c_str());
}

// A press of the settings button is a touch when it begins, and keeping it
// pressed is not. Pressed and never let go, the meter is awake 59 seconds
// later and asleep by 61. The button cannot wake the meter, so the order to
// sleep does not name it: the four controls that can wake it all still may,
// and there is no need to look again later.
void test_the_settings_button_kept_pressed_does_not_keep_the_meter_awake(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, kSettingsButtonDown, 59000);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, kSettingsButtonDown, 2000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_TRUE(parts.order.readingButton);
  TEST_ASSERT_TRUE(parts.order.knobPush);
  TEST_ASSERT_TRUE(parts.order.knobA);
  TEST_ASSERT_TRUE(parts.order.knobB);
  TEST_ASSERT_EQUAL(0, parts.order.wakeAfterSeconds);
}

// A button pressed in a bag would wake the meter the moment it slept.
void test_a_control_closed_as_it_sleeps_is_left_out_of_those_that_may_wake_it(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, kReadingButtonDown, 69900);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_FALSE(parts.order.readingButton);
  TEST_ASSERT_TRUE(parts.order.knobPush);
  TEST_ASSERT_TRUE(parts.order.knobA);
  TEST_ASSERT_TRUE(parts.order.knobB);
  TEST_ASSERT_EQUAL(0, parts.order.wakeAfterSeconds);

  // The knob left between clicks, with one of its contacts closed.
  run.start(Woke::OtherControl);
  holdFor(run, closed({&ControlStates::knobB}), 70000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_TRUE(parts.order.readingButton);
  TEST_ASSERT_TRUE(parts.order.knobPush);
  TEST_ASSERT_TRUE(parts.order.knobA);
  TEST_ASSERT_FALSE(parts.order.knobB);
}

// With every control closed nothing could wake it, so it looks again in 10
// seconds, and goes straight back to sleep while they are all still closed.
void test_with_every_control_closed_it_wakes_in_10_seconds_and_sleeps_again_at_once(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, kAllClosed, 69900);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_FALSE(parts.order.readingButton || parts.order.knobPush || parts.order.knobA ||
                    parts.order.knobB);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);

  int shows = parts.shows;
  int writes = parts.writes;
  parts.order = {};
  // The board's screen starts again with the board, lit and blank.
  parts.shown = {};
  run.start(Woke::Timer);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);
  TEST_ASSERT_EQUAL(shows, parts.shows);  // the screen was not lit
  TEST_ASSERT_TRUE(parts.shown.dark == Dark::Asleep);  // and is put out again
  TEST_ASSERT_EQUAL(2, parts.sensorShutDowns);
  TEST_ASSERT_EQUAL(writes, parts.writes);

  // Once one is let go, it wakes.
  parts.now = kAllClosed;
  parts.now.knobB = false;
  run.start(Woke::Timer);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
}

// The power switch (docs/spec-v1.md, "Power and memory"). Switched off, the
// meter stores what has changed and sleeps at once, without waiting the 3
// seconds to store or the 60 to sleep: it is turned a click, from f/8 to f/9,
// and switched off at the next look. The order to sleep names no control and
// no time, so only the switch wakes it. Switched on, it shows what it stored,
// once the switch-on picture's second is over.
void test_switched_off_it_stores_what_has_changed_and_sleeps_so_that_only_the_switch_wakes_it(
    void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 1);
  TEST_ASSERT_EQUAL(0, parts.writes);

  holdFor(run, switchedOff(kUntouched), 10);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writes);
  TEST_ASSERT_TRUE(parts.order.switchedOff);
  TEST_ASSERT_FALSE(parts.order.readingButton || parts.order.knobPush || parts.order.knobA ||
                    parts.order.knobB);
  TEST_ASSERT_EQUAL(0, parts.order.wakeAfterSeconds);

  parts.now = kUntouched;
  run.start(Woke::PowerSwitch);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
}

// A meter that starts with the switch at off is off at once and lights
// nothing, whatever started it: the battery being joined, the switch being
// turned off as it slept, or a press of the reading button in the same moment,
// which takes no reading.
void test_started_while_switched_off_it_is_off_at_once_and_lights_nothing(void) {
  const Woke causes[] = {Woke::PowerUp, Woke::PowerSwitch, Woke::ReadingButton, Woke::OtherControl,
                         Woke::Timer};
  for (Woke cause : causes) {
    FakeParts parts;
    parts.now = switchedOff(kReadingButtonDown);
    RunDriver run(parts);
    run.start(cause);
    TEST_ASSERT_TRUE(parts.asleep);
    TEST_ASSERT_TRUE(parts.order.switchedOff);
    TEST_ASSERT_FALSE(parts.order.readingButton || parts.order.knobPush || parts.order.knobA ||
                      parts.order.knobB);
    TEST_ASSERT_EQUAL(0, parts.order.wakeAfterSeconds);
    TEST_ASSERT_EQUAL(0, parts.shows);
    TEST_ASSERT_TRUE(parts.shown.dark == Dark::Off);
    TEST_ASSERT_EQUAL(1, parts.sensorShutDowns);
    TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  }
}

// The diagnostics screen (docs/spec-v1.md, "Screen and controls"), which a
// click on the last row of the settings opens. It shows each control as it is
// at each look, closed with "*" after its name and open with "-", and not as
// presses: so the push of the knob that opens the screen, which is still
// going as it opens, shows as closed until it is let go, and a control shows
// closed from the first look that finds it so, with no wait for it to settle.
//
// The knob's turning contacts are shown apart from its clicks. Left between
// clicks it has a contact closed and no click counted; a whole click, on or
// back, is counted when it is done.
void test_on_the_diagnostics_screen_each_control_shows_as_it_is(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  pressSettingsButton(run);
  turnTo(run, "Diagnostics");
  holdFor(run, kKnobPushed, 100);
  TEST_ASSERT_EQUAL_STRING("Read -", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Settings -", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("Push * A - B -", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("0", parts.shown.rows[1].value.c_str());
  run.parts.now = kUntouched;
  run.look();
  TEST_ASSERT_EQUAL_STRING("Push - A - B -", parts.shown.rows[1].name.c_str());

  run.parts.now = kReadingButtonDown;
  run.look();
  TEST_ASSERT_EQUAL_STRING("Read *", parts.shown.rows[0].name.c_str());
  run.parts.now = kUntouched;
  run.look();
  TEST_ASSERT_EQUAL_STRING("Read -", parts.shown.rows[0].name.c_str());

  run.parts.now = closed({&ControlStates::knobA});
  run.look();
  TEST_ASSERT_EQUAL_STRING("Push - A * B -", parts.shown.rows[1].name.c_str());
  run.parts.now = closed({&ControlStates::knobA, &ControlStates::knobB});
  run.look();
  TEST_ASSERT_EQUAL_STRING("Push - A * B *", parts.shown.rows[1].name.c_str());
  run.parts.now = closed({&ControlStates::knobB});
  run.look();
  TEST_ASSERT_EQUAL_STRING("Push - A - B *", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("0", parts.shown.rows[1].value.c_str());
  turn(run, 1);  // back at rest, with the click done
  TEST_ASSERT_EQUAL_STRING("Push - A - B -", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("+1", parts.shown.rows[1].value.c_str());
  turn(run, -3);
  TEST_ASSERT_EQUAL_STRING("-2", parts.shown.rows[1].value.c_str());
}

// A control that is shown there changes nothing of the meter's. The reading
// button takes no reading of the meter's own: the held reading stays, the
// knob is not put back where it rests, and the screen stays. A click of the
// knob turns the page, to the sensor's and back, and a turn on the first page
// is counted: neither changes a setting. And nothing is written to the
// board's memory, since nothing has changed.
//
// Sunny 16 again: 862.0 lux is EV 15, and ISO 100 at f/16 wants 1/125. The
// light is then a quarter of that, which is EV 13 and would want 1/30: 215
// lux, the nearest whole lux under the 215.5 that would be written either way
// (215 x 38.01 = 8172, and 2^13 = 8192). Two clicks put the knob on the camera, where the top left is
// highlighted; a reading would put it back on the set value. Each press of the
// settings button on the way out goes back one level: to the list, still on
// the diagnostics' row, and to the main screen.
void test_on_the_diagnostics_screen_no_control_changes_anything_of_the_meters(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 6);
  parts.lux = 862.0f;
  pressReadingButton(run);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
  click(run);
  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);
  holdFor(run, kUntouched, 3000);  // long enough to be stored
  int writes = parts.writes;

  openDiagnostics(run);
  parts.lux = 215.0f;
  pressReadingButton(run);
  holdFor(run, kUntouched, 1100);  // long enough for the screen's own reading
  TEST_ASSERT_EQUAL_STRING("215 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 13.0", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("Read -", parts.shown.rows[0].name.c_str());

  click(run);  // the sensor's page
  TEST_ASSERT_EQUAL_STRING("Counts", parts.shown.rows[0].name.c_str());
  click(run);  // the battery's page
  TEST_ASSERT_EQUAL_STRING("Battery", parts.shown.rows[0].name.c_str());
  click(run);  // and the first again
  TEST_ASSERT_EQUAL_STRING("Push - A - B -", parts.shown.rows[1].name.c_str());
  turn(run, 4);
  TEST_ASSERT_EQUAL_STRING("+4", parts.shown.rows[1].value.c_str());
  holdFor(run, kUntouched, 3100);
  TEST_ASSERT_EQUAL(writes, parts.writes);

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Diagnostics", highlightedRow(run).name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);
  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/16", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);
}

// The settings button is shown there too, and it also leaves, as its press
// begins, like every press: so it is seen closed at the first look that finds
// it so, and only for the moment before its press counts. It goes back one
// level, to the list of settings on the diagnostics' row.
//
// A press of it that began before the screen opened has been spent, so it
// leaves nothing: the button shows as closed for as long as it is kept
// pressed. Here it is pressed on the main screen, which opens the settings on
// their first row, and kept pressed while the knob is turned back, a click at
// a look, until the highlight is on the diagnostics' row, and then pushed. The
// driver's turnTo lets every button go, so the turning is done here. Let go
// and pressed again, the button leaves.
void test_on_the_diagnostics_screen_the_settings_button_is_shown_and_leaves(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  openDiagnostics(run);
  run.parts.now = kSettingsButtonDown;
  run.look();
  TEST_ASSERT_EQUAL_STRING("Settings *", parts.shown.rows[0].value.c_str());
  holdFor(run, kSettingsButtonDown, kPressMs);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Diagnostics", highlightedRow(run).name.c_str());
  holdFor(run, kUntouched, 100);
  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  holdFor(run, kSettingsButtonDown, 100);
  ControlStates heldAndTurned = kSettingsButtonDown;
  heldAndTurned.knobClicks = -1;
  for (int rows = 0; highlightedRow(run).name != "Diagnostics" && rows < settingCount(); rows++) {
    holdFor(run, heldAndTurned, kLookMs);
  }
  TEST_ASSERT_EQUAL_STRING("Diagnostics", highlightedRow(run).name.c_str());
  holdFor(run, closed({&ControlStates::settingsButton, &ControlStates::knobPush}), 100);
  TEST_ASSERT_EQUAL_STRING("Read -", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Settings *", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("Push * A - B -", parts.shown.rows[1].name.c_str());
  holdFor(run, kSettingsButtonDown, 3000);
  TEST_ASSERT_EQUAL_STRING("Settings *", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("Push - A - B -", parts.shown.rows[1].name.c_str());
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("Settings -", parts.shown.rows[0].value.c_str());

  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
}

// The reading button pressed in the same moment as the settings button, on
// the diagnostics screen, is still only shown: the settings button leaves, and
// no reading of the meter's own is taken, though the screen is gone by the
// time the press is acted on. Nor is one taken when the
// reading button is pressed in the same moment as the push of the knob that
// opens the screen. The screen's own first reading is the only one begun each
// time, and the main screen still shows "--".
void test_the_reading_button_pressed_as_the_diagnostics_screen_is_left_or_opened_takes_no_reading(
    void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 215.0f;
  openDiagnostics(run);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);

  holdFor(run, closed({&ControlStates::readingButton, &ControlStates::settingsButton}), 100);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);

  holdFor(run, closed({&ControlStates::readingButton, &ControlStates::knobPush}), 100);
  TEST_ASSERT_EQUAL_STRING("Read *", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  holdFor(run, kUntouched, 100);

  pressSettingsButton(run);
  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
}

// While the diagnostics screen shows, the light is read again and again. The
// first reading begins as the screen opens, with "..." in the light's place
// until it is in. Each one after it begins a second after the one before came
// in. The last light stays on the screen until the next arrives, and nothing
// says that a reading is under way.
//
// 215 lux is EV 13, a quarter of the 862.0 lux that is EV 15, and is read at
// the first sensitivity, 150 ms after the sensor is set (test/driver.h). The
// screen opens as the push of the knob counts, 30 ms in.
//
// 26.9 lux is EV 10. It is 50 counts at gain 1/8 and 100 at gain 1/4, by the
// 0.5376 and 0.2688 lux a count of those gains, and 100 counts are too few:
// so it is read at the third sensitivity, gain 1, 450 ms after the first is
// set. The light before it stays until it is in.
//
// 0.03 lux is 7 counts at the most sensitive setting, which is too dark, and
// takes the 2480 ms of a reading in the dark. The controls are shown all the
// while, and the next reading begins a second after it came in.
void test_on_the_diagnostics_screen_the_light_is_read_again_a_second_after_each_reading(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 215.0f;
  pressSettingsButton(run);
  turnTo(run, "Diagnostics");
  holdFor(run, kKnobPushed, kPressCountsMs);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  holdFor(run, kUntouched, kReadingMs - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("215 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 13.0", parts.shown.topRight.c_str());

  parts.lux = 26.9f;
  holdFor(run, kUntouched, 990);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  run.look();  // a second after it came in
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  holdFor(run, kUntouched, 3 * kReadingMs - 10);
  TEST_ASSERT_EQUAL_STRING("215 lux", parts.shown.topLeft.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("26.9 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 10.0", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);

  parts.lux = 0.03f;
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_EQUAL(3, parts.readingsBegun);
  holdFor(run, kReadingButtonDown, kDarkReadingMs - 10);
  TEST_ASSERT_EQUAL(3, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("26.9 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 10.0", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("Read *", parts.shown.rows[0].name.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("0.03 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too dark", parts.shown.topRight.c_str());
  holdFor(run, kUntouched, 990);
  TEST_ASSERT_EQUAL(3, parts.readingsBegun);
  run.look();
  TEST_ASSERT_EQUAL(4, parts.readingsBegun);
}

// A click of the knob on the diagnostics screen turns to the sensor's page,
// which shows the sensor's own figures for the light on its top line: its
// counts, the counts of its white channel, and the gain and integration time
// they were taken at. No reading is under way here as the page is turned, so
// one is begun for it at once, and the figures are in 150 ms after the click
// counts (test/driver.h).
//
// 400 counts at gain 1/8 and 100 ms are 400 x 0.5376 = 215.04 lx by Vishay's
// table and 219.2107 with its correction for bright light (test_sensor), so
// a light of 219.21 lux is 400 counts there, and that is where the rule ends
// a reading of it. 219.21 x 38.01 = 8332 and 2^13 = 8192: EV 13.0. The fake
// sensor's white channel counts twice its ordinary one: 800.
//
// The white channel is read only for this page: not for a reading of the
// meter's own, not for the first page, and once for each of this page's
// readings, which go on a second after each comes in, 1.15 s apart.
void test_on_the_diagnostics_screen_a_click_turns_to_the_sensors_page_with_its_own_figures(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 219.21f;
  pressReadingButton(run);
  openDiagnostics(run);
  holdFor(run, kUntouched, 2500);
  TEST_ASSERT_EQUAL_STRING("219 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Read -", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL(0, parts.whiteCountsTaken);

  holdFor(run, kKnobPushed, kPressCountsMs);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Counts", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.rows[0].value.c_str());
  holdFor(run, kUntouched, kReadingMs - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL(0, parts.whiteCountsTaken);
  run.look();
  TEST_ASSERT_EQUAL(1, parts.whiteCountsTaken);
  TEST_ASSERT_EQUAL_STRING("219 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 13.0", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("Counts", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("400", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("White", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("800", parts.shown.rows[1].value.c_str());
  TEST_ASSERT_EQUAL_STRING("By rule", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("x1/8 100ms", parts.shown.rows[2].value.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(2, parts.shown.highlightedRow);

  holdFor(run, kUntouched, 1000 + kReadingMs);
  TEST_ASSERT_EQUAL(2, parts.whiteCountsTaken);

  click(run);  // the battery's page
  click(run);  // the first page again
  TEST_ASSERT_EQUAL_STRING("Read -", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("219 lux", parts.shown.topLeft.c_str());
  holdFor(run, kUntouched, 2500);
  TEST_ASSERT_EQUAL(2, parts.whiteCountsTaken);
}

// On the sensor's page a turn of the knob holds the sensor at one
// sensitivity: each of the nine a reading can end at, a click on to each from
// the rule, least sensitive first. The sensor is set to that sensitivity and
// to no other for as long as it is held, the counts are those it gives there,
// and the page still shows the lux and the EV those counts make. Each is left
// for 1.1 s, which is long enough for the longest rest, of 800 ms.
//
// The light is 10.0128 lux, which is 149 counts at gain 1 and 100 ms
// (test_sensor): 149 x 0.0672. At gain 2 it is twice that, 298, and twice
// again for each doubling of the time: 596, 1192 and 2384. Each of those is
// 10.0128 lux by the table, written as "10.0", and 10.0128 x 38.01 = 380.6
// is 2^8.57: EV 8.6.
//
// At the two low gains the stand-in sensor takes off Vishay's correction for
// bright light, which here is the 1.0023 it starts with and 0.008 more:
// 10.0128 lux is 9.9817 by the table. That is 9.9817 / 2.1504 = 4.64 counts
// at gain 1/8 and 25 ms, so 5; 9.28 at 50 ms, so 9; 18.57 at 100 ms, so 19;
// and at gain 1/4 and 100 ms 37.13, so 37. Whole counts, so the lux they
// make is a little off the light's:
//    5 x 2.1504 = 10.7520, corrected 10.7767 + 0.0094 = 10.786: "10.8", EV 8.7
//    9 x 1.0752 =  9.6768, corrected  9.6991 + 0.0076 =  9.707: "9.71", EV 8.5
//   19 x 0.5376 = 10.2144, corrected 10.2379 + 0.0085 = 10.246: "10.2", EV 8.6
//   37 x 0.2688 =  9.9456, corrected  9.9685 + 0.0081 =  9.977: "9.98", EV 8.6
// (10.786 x 38.01 = 410.0 is 2^8.68, and 9.707 x 38.01 = 369.0 is 2^8.53.)
//
// The white channel's counts are twice the ordinary ones on the fake sensor.
// A tenth click on is the rule again, which reads this light at gain 1.
void test_on_the_sensors_page_a_turn_holds_the_sensor_at_each_sensitivity_and_shows_its_counts(
    void) {
  const struct {
    Sensitivity sensitivity;
    const char *words, *counts, *white, *lux, *ev;
  } held[] = {
      {kEighth25,   "x1/8 25ms",  "5",    "10",   "10.8 lux", "EV 8.7"},
      {kEighth50,   "x1/8 50ms",  "9",    "18",   "9.71 lux", "EV 8.5"},
      {kEighth100,  "x1/8 100ms", "19",   "38",   "10.2 lux", "EV 8.6"},
      {kQuarter100, "x1/4 100ms", "37",   "74",   "9.98 lux", "EV 8.6"},
      {kOne100,     "x1 100ms",   "149",  "298",  "10.0 lux", "EV 8.6"},
      {kTwo100,     "x2 100ms",   "298",  "596",  "10.0 lux", "EV 8.6"},
      {kTwo200,     "x2 200ms",   "596",  "1192", "10.0 lux", "EV 8.6"},
      {kTwo400,     "x2 400ms",   "1192", "2384", "10.0 lux", "EV 8.6"},
      {kTwo800,     "x2 800ms",   "2384", "4768", "10.0 lux", "EV 8.6"},
  };
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 10.0128f;
  openDiagnostics(run);
  click(run);
  holdFor(run, kUntouched, 1100);
  TEST_ASSERT_EQUAL_STRING("By rule", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("x1 100ms", parts.shown.rows[2].value.c_str());
  TEST_ASSERT_EQUAL_STRING("149", parts.shown.rows[0].value.c_str());

  for (const auto& each : held) {
    size_t before = parts.sensitivities.size();
    turn(run, 1);
    TEST_ASSERT_EQUAL_STRING_MESSAGE("Held at", parts.shown.rows[2].name.c_str(), each.words);
    TEST_ASSERT_EQUAL_STRING(each.words, parts.shown.rows[2].value.c_str());
    TEST_ASSERT_EQUAL_STRING_MESSAGE("...", parts.shown.rows[0].value.c_str(), each.words);
    holdFor(run, kUntouched, 1100);
    TEST_ASSERT_TRUE_MESSAGE(parts.sensitivities.size() > before, each.words);
    for (size_t set = before; set < parts.sensitivities.size(); set++) {
      TEST_ASSERT_TRUE_MESSAGE(each.sensitivity == parts.sensitivities[set], each.words);
    }
    TEST_ASSERT_EQUAL_STRING_MESSAGE(each.counts, parts.shown.rows[0].value.c_str(), each.words);
    TEST_ASSERT_EQUAL_STRING_MESSAGE(each.white, parts.shown.rows[1].value.c_str(), each.words);
    TEST_ASSERT_EQUAL_STRING_MESSAGE(each.lux, parts.shown.topLeft.c_str(), each.words);
    TEST_ASSERT_EQUAL_STRING_MESSAGE(each.ev, parts.shown.topRight.c_str(), each.words);
    TEST_ASSERT_EQUAL_STRING_MESSAGE("Held at", parts.shown.rows[2].name.c_str(), each.words);
    TEST_ASSERT_EQUAL_STRING(each.words, parts.shown.rows[2].value.c_str());
  }

  turn(run, 1);
  holdFor(run, kUntouched, 1100);
  TEST_ASSERT_EQUAL_STRING("By rule", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("x1 100ms", parts.shown.rows[2].value.c_str());
  TEST_ASSERT_EQUAL_STRING("149", parts.shown.rows[0].value.c_str());
}

// A choice takes effect at once: a reading being taken the other way is given
// up, and one is begun the way now chosen in the same look. Here the light is
// 0.5 lux, which the rule takes two and a half seconds to read, through seven
// sensitivities. Half a second after the sensor's page opens the rule is part
// way through them, and the knob is turned a click back, to gain 2 and
// 800 ms: the sensor is set to that at once, and its counts are in after
// that one rest, 1060 ms after it was set (1044 ms of rest, counted from the
// look after, and seen at the next look), not after the rest of the rule's
// reading and then another.
//
// 0.5 lux at gain 2 and 800 ms is 0.5 / 0.0042 = 119 counts, which are
// 119 x 0.0042 = 0.4998 lux (test_sensor), written "0.50".
void test_on_the_sensors_page_a_turn_gives_up_the_reading_under_way_and_begins_one_as_chosen(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 0.5f;
  openDiagnostics(run);
  click(run);
  holdFor(run, kUntouched, 500);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  TEST_ASSERT_FALSE(kTwo800 == parts.sensitivities.back());

  turn(run, -1);
  TEST_ASSERT_TRUE(kTwo800 == parts.sensitivities.back());
  TEST_ASSERT_EQUAL_STRING("Held at", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("x2 800ms", parts.shown.rows[2].value.c_str());
  holdFor(run, kUntouched, 1050);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  run.look();
  TEST_ASSERT_EQUAL_STRING("0.50 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("119", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("238", parts.shown.rows[1].value.c_str());
}

// A held sensitivity is for the diagnostics screen alone, and never reaches a
// reading of the meter's own. Sunny 16: 862.0 lux is EV 15, and ISO 100 at
// f/16 wants 1/125, six clicks on from a new meter's f/8.
//
// On the sensor's page the sensor is then held at gain 2 and 800 ms, where
// this light is more than its 16 bits count: 65 535 counts, a full sensor.
// The page shows the counts, and makes no lux or EV of them: by Vishay's table
// they would be 65 535 x 0.0042 = 275.2 lux, EV 13.4, under two stops less
// than the light, which would want 1/40. It says "too bright", which there is
// too bright for the sensitivity the sensor is held at. The main screen's
// result is as it was when the
// screen is left, 1/125. And a press of the reading button then reads by the
// rule: the sensor is set where every reading starts, gain 1/8 and 100 ms,
// which is where this light is read, and the result is 1/125 again.
//
// It holds when the screen is left with a held reading still being taken,
// too: the knob is turned back to gain 2 and 800 ms, and the settings button
// pressed at once. And the choice is not kept: opened again, the sensor's
// page reads by the rule.
void test_a_held_sensitivity_never_reaches_a_reading_of_the_meters_own_and_is_not_kept(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 6);
  parts.lux = 862.0f;
  pressReadingButton(run);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());

  openDiagnostics(run);
  click(run);
  turn(run, -1);
  holdFor(run, kUntouched, 1100);
  TEST_ASSERT_EQUAL_STRING("Held at", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("x2 800ms", parts.shown.rows[2].value.c_str());
  TEST_ASSERT_EQUAL_STRING("65535", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too bright", parts.shown.topRight.c_str());
  TEST_ASSERT_TRUE(kTwo800 == parts.sensitivities.back());

  pressSettingsButton(run);
  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("f/16", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
  int begun = parts.readingsBegun;
  pressReadingButton(run);
  TEST_ASSERT_EQUAL(begun + 1, parts.readingsBegun);
  TEST_ASSERT_TRUE(kEighth100 == parts.sensitivities.back());
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());

  openDiagnostics(run);
  click(run);
  holdFor(run, kUntouched, 300);
  TEST_ASSERT_EQUAL_STRING("By rule", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("x1/8 100ms", parts.shown.rows[2].value.c_str());
  turn(run, -1);
  TEST_ASSERT_TRUE(kTwo800 == parts.sensitivities.back());
  pressSettingsButton(run);
  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
  begun = parts.readingsBegun;
  pressReadingButton(run);
  TEST_ASSERT_EQUAL(begun + 1, parts.readingsBegun);
  TEST_ASSERT_TRUE(kEighth100 == parts.sensitivities.back());
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
}

// No page but the sensor's ever shows a light read at a held sensitivity: not
// even one that was still being taken as the page was turned on. Sunny 16
// again: 862.0 lux is EV 15, and held at gain 2 and 800 ms it is all the
// sensor counts, which is too bright there (worked above). On the sensor's
// page the knob is turned back to that, and clicked at once, while its counts
// are still a second off. The held reading is given up as the page turns: the
// sensor is set where the rule starts, the next page, which is the battery's,
// shows "..." and then, 150 ms after the click counted, the light by the
// rule. It still shows that when the held counts would have come in, 1060 ms
// after the turn, and the white channel was not read again for it. The page
// after that is the first, and its light is by the rule as well.
void test_no_page_but_the_sensors_shows_a_light_read_at_a_held_sensitivity(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 862.0f;
  openDiagnostics(run);
  click(run);
  int whiteCountsTaken = parts.whiteCountsTaken;
  turn(run, -1);
  TEST_ASSERT_TRUE(kTwo800 == parts.sensitivities.back());

  holdFor(run, kKnobPushed, kPressCountsMs);
  TEST_ASSERT_EQUAL_STRING("Battery", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  TEST_ASSERT_TRUE(kEighth100 == parts.sensitivities.back());
  holdFor(run, kUntouched, kReadingMs);
  TEST_ASSERT_EQUAL_STRING("862 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 15.0", parts.shown.topRight.c_str());
  holdFor(run, kUntouched, 900);
  TEST_ASSERT_EQUAL_STRING("862 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL(whiteCountsTaken, parts.whiteCountsTaken);

  holdFor(run, kKnobPushed, kPressCountsMs);
  TEST_ASSERT_EQUAL_STRING("Read -", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  holdFor(run, kUntouched, kReadingMs);
  TEST_ASSERT_EQUAL_STRING("862 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_TRUE(kEighth100 == parts.sensitivities.back());
  TEST_ASSERT_EQUAL(whiteCountsTaken, parts.whiteCountsTaken);
}

// The white channel's counts are read in an exchange of their own, straight
// after the ordinary counts. A sensor that answers for the one and not for
// the other has stopped answering part way: the page says "no sensor", as it
// does of one that stops answering while it is read, and shows no figures.
// It is looked for again a second later, and read once it answers.
void test_on_the_sensors_page_a_sensor_that_does_not_answer_for_its_white_counts_is_said_to_be_missing(
    void) {
  FakeParts parts;
  parts.lux = 219.21f;
  parts.whiteSilent = true;
  RunDriver run(parts);
  powerUp(run);
  openDiagnostics(run);
  TEST_ASSERT_EQUAL_STRING("219 lux", parts.shown.topLeft.c_str());  // the first page asks for none

  click(run);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.rows[1].value.c_str());

  parts.whiteSilent = false;
  holdFor(run, kUntouched, 1000 + kReadingMs);
  TEST_ASSERT_EQUAL_STRING("219 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("400", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("800", parts.shown.rows[1].value.c_str());
}

// The diagnostics screen's own readings end in the same five ways, and the run
// hands each on as it ended. A full sensor at the least sensitive setting,
// which the fake sensor is in 1.0e9 lux, shows no lux and "too bright" where
// the EV would be, and a light that never steadies shows "unsteady". On the
// sensor's page the counts each ended on are shown all the same: 65 535 at
// gain 1/8 and 25 ms, and the unsteady light's fourteenth counts, 50 at gain
// 1/4 and 100 ms (test_sensor), with twice that on the fake's white channel.
// None of these readings is the meter's own: the main screen has no reading
// afterwards.
void test_on_the_diagnostics_screen_a_full_sensor_is_too_bright_and_a_changing_light_unsteady(
    void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 1.0e9f;
  openDiagnostics(run);
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too bright", parts.shown.topRight.c_str());

  click(run);
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too bright", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("65535", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("By rule", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("x1/8 25ms", parts.shown.rows[2].value.c_str());

  parts.unsteady = true;
  holdFor(run, kUntouched, 1000 + 14 * kReadingMs);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("unsteady", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("50", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.rows[1].value.c_str());
  TEST_ASSERT_EQUAL_STRING("x1/4 100ms", parts.shown.rows[2].value.c_str());

  pressSettingsButton(run);
  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
}

// With no sensor the diagnostics screen says so where the light goes, in the
// words the meter has for it, for as long as it shows and not for the second
// and a half a reading of the meter's own says it. No reading is begun. The
// parts are asked again each second whether there is a sensor, so one that
// turns up is read: its reading begins within a second and is in 150 ms
// later.
//
// One that stops answering while it is being read is said to be missing too.
// The light is made dim, so that two seconds on one of the screen's readings is
// certainly under way: any reading of the light before is over within 150 ms,
// the next begins a second after that, and in the dark it takes two and a half
// seconds. The sensor is taken away then, and its counts are next asked for
// within the longest rest, about a second.
void test_on_the_diagnostics_screen_a_missing_sensor_is_said_for_as_long_as_it_shows(void) {
  FakeParts parts;
  parts.sensor = false;
  RunDriver run(parts);
  powerUp(run);
  openDiagnostics(run);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.topRight.c_str());
  int shows = parts.shows;
  holdFor(run, kUntouched, 5000);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  TEST_ASSERT_EQUAL(shows, parts.shows);  // nothing changed, so nothing was shown again

  parts.sensor = true;
  parts.lux = 215.0f;
  holdFor(run, kUntouched, 1000 + kReadingMs);
  TEST_ASSERT_EQUAL_STRING("215 lux", parts.shown.topLeft.c_str());

  parts.lux = 0.5f;
  holdFor(run, kUntouched, 2000);
  TEST_ASSERT_EQUAL_STRING("215 lux", parts.shown.topLeft.c_str());
  parts.sensor = false;
  holdFor(run, kUntouched, 1100);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.topRight.c_str());
}

// Leaving the diagnostics screen stops its readings: none is begun for the 5
// seconds after, and one that was being taken for it is given up. The held
// reading is as it was, which here is none: the main screen still shows "--".
// The reading button then takes a reading of the meter's own, as ever: at f/8
// and ISO 100, 215 lux, which is EV 13, wants 1/125. Opened again, the
// screen starts afresh, with a first reading of its own.
//
// The screen's first reading is in 150 ms after the push that opened it
// counts, and that press and its letting go last 170 ms more. The second
// begins a second after the first came in, 980 ms on, and would be in 150 ms
// after that. The settings button's press counts 30 ms after it begins, so
// pressed a second on it leaves with the second reading 50 ms old.
void test_leaving_the_diagnostics_screen_stops_its_readings_and_leaves_the_held_reading(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 215.0f;
  openDiagnostics(run);
  TEST_ASSERT_EQUAL_STRING("215 lux", parts.shown.topLeft.c_str());
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);

  pressSettingsButton(run);
  holdFor(run, kUntouched, 5000);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.topRight.c_str());
  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());

  pressReadingButton(run);
  TEST_ASSERT_EQUAL(3, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());

  pressSettingsButton(run);
  turnTo(run, "Diagnostics");
  holdFor(run, kKnobPushed, 100);
  TEST_ASSERT_EQUAL(4, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
}

// The diagnostics screen keeps the meter awake for 5 minutes untouched, as
// calibration does: 300 seconds from the last touch, which is first a turn of
// the knob. The screen's own readings come in all the while and are no touch:
// each begins a second after the one before came in, which here takes 0.15 s
// (test/driver.h), so they are 1.15 seconds apart and about 261 are begun in
// the 300 seconds.
//
// A touch there is what it is everywhere: a press as it begins, and a click
// of the knob. The reading button's press is one, though it takes no reading.
// Woken again and on the screen for 200 seconds, the meter would sleep 100
// seconds later. The reading button is pressed then, and kept pressed: 200
// seconds on it is still awake. Keeping it pressed is no touch, and neither is
// a turning contact that closes with no click, as one does 200 seconds into
// the press: the meter is awake 299 seconds after the press began and asleep
// by 301. Both are closed as it sleeps, so neither may wake it.
void test_on_the_diagnostics_screen_it_sleeps_after_5_minutes_untouched(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  openDiagnostics(run);
  turn(run, 1);
  holdFor(run, kUntouched, 299990);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_INT_WITHIN(2, 261, parts.readingsBegun);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_TRUE(parts.asleep);

  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 100);
  openDiagnostics(run);
  holdFor(run, kUntouched, 200000);
  holdFor(run, kReadingButtonDown, 200000);
  TEST_ASSERT_FALSE(parts.asleep);
  const ControlStates pressedAndBetweenClicks =
      closed({&ControlStates::readingButton, &ControlStates::knobA});
  holdFor(run, pressedAndBetweenClicks, 99000);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_EQUAL_STRING("Read *", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Push - A * B -", parts.shown.rows[1].name.c_str());
  holdFor(run, pressedAndBetweenClicks, 2000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_FALSE(parts.order.readingButton);
  TEST_ASSERT_FALSE(parts.order.knobA);
  TEST_ASSERT_TRUE(parts.order.knobPush);
  TEST_ASSERT_TRUE(parts.order.knobB);
}

// The run is told what woke the meter as it starts, and the diagnostics screen
// says it on its last line: the battery being joined, the power switch, the
// reading button, the knob or the timer. Each meter is left for 1.1 seconds
// first: the switch-on picture's second, or the reading its waking took. The
// timer wakes a meter to its screen only with a control held, so the knob is
// between clicks as that one starts, and is then let go.
void test_the_diagnostics_screen_says_what_the_run_was_told_woke_the_meter(void) {
  const struct {
    Woke woke;
    const char* words;
  } causes[] = {
      {Woke::PowerUp,       "power-up"},
      {Woke::PowerSwitch,   "switch"  },
      {Woke::ReadingButton, "Read"    },
      {Woke::OtherControl,  "knob"    },
      {Woke::Timer,         "timer"   },
  };
  for (const auto& cause : causes) {
    FakeParts parts;
    if (cause.woke == Woke::Timer) parts.now = closed({&ControlStates::knobA});
    RunDriver run(parts);
    run.start(cause.woke);
    holdFor(run, kUntouched, 1100);
    openDiagnostics(run);
    TEST_ASSERT_EQUAL_STRING("Woken by", parts.shown.rows[2].name.c_str());
    TEST_ASSERT_EQUAL_STRING(cause.words, parts.shown.rows[2].value.c_str());
  }
}

// Switched off while the diagnostics screen shows, the meter is off at once,
// as it is anywhere: in the middle of one of the screen's readings too, which
// in this dim light takes about two and a half seconds. The order to sleep
// names no control, so only the switch wakes it.
void test_switched_off_on_the_diagnostics_screen_it_is_off_at_once(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  parts.lux = 0.5f;
  openDiagnostics(run);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());

  holdFor(run, switchedOff(kReadingButtonDown), 10);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_TRUE(parts.order.switchedOff);
  TEST_ASSERT_FALSE(parts.order.readingButton || parts.order.knobPush || parts.order.knobA ||
                    parts.order.knobB);
}

// The calibration is kept apart from the settings (docs/spec-v1.md,
// "Calibration" and "Power and memory"; docs/adr/0009): in a block of its own,
// under the name "calibration", where the settings' block is under "meter".
// Each test below starts from the memory a calibrated meter leaves: one set to
// f/9, a click on from a new meter's f/8, and calibrated to -0.7, seven clicks
// back from nothing added.
//
// A reading tells a meter that has its calibration from one that has none.
// With nothing added, sunny 16's EV 15 at ISO 100 and f/8 wants 64 / 2^15 =
// 1/512 s, which is 1/500. With -0.7 it is EV 14.3, and wants 64 / 2^14.3 =
// 64 / 20171 = 1/315 s: the nearest shutter speed is 1/250, a third of a stop
// more exposure than that, so "1/250" and "-0.3". At f/9, whose number is
// 8.98, EV 15 wants 80.6 / 32768 = 1/406 s: the nearest is 1/500, a third of
// a stop less, so "1/500" and "+0.3".
namespace {

void leaveACalibratedMeter(FakeParts& parts) {
  RunDriver run(parts);
  powerUp(run);
  turn(run, 1);
  calibrateBy(run, -7);
  holdFor(run, switchedOff(kUntouched), kLookMs);
  TEST_ASSERT_TRUE(parts.asleep);
}

// Switches the meter on, on what its memory now holds, and waits for the
// main screen.
RunDriver switchedOn(FakeParts& parts) {
  parts.now = kUntouched;
  RunDriver run(parts);
  run.start(Woke::PowerSwitch);
  holdFor(run, kUntouched, 1100);
  return run;
}

// The check of a settings block, which is two bytes, four from its end: two
// more are room it does not use. It is the sum lib/meter/saved.cpp works out,
// which only the meter's own code has. This copy of it is held to the
// meter's, where it is used: it has to be the check of a block the meter
// stored itself.
uint16_t settingsCheckOf(const std::vector<uint8_t>& settings) {
  uint16_t sum = 0;
  for (size_t i = 0; i < settings.size() - 4; i++) {
    sum = static_cast<uint16_t>(sum * 31 + settings[i]);
  }
  return sum;
}
void putItsCheckRight(std::vector<uint8_t>& settings) {
  const uint16_t right = settingsCheckOf(settings);
  std::memcpy(&settings[settings.size() - 4], &right, sizeof right);
}

// The result of a reading in sunny 16's light, and then its leftover if it
// has one.
std::string readingInSun(RunDriver& run) {
  pressReadingButton(run);
  holdFor(run, kUntouched, kReadingMs);
  const ScreenText& shown = run.parts.shown;
  return shown.leftover.empty() ? shown.large : shown.large + " " + shown.leftover;
}

}  // namespace

// It is stored when it is set, as a change to a setting is: 3 seconds after
// the last touch, once, under its own name. Set again to the same figure, a
// click on and a click back, it is not written again. Woken, the meter has it:
// its row says so, and a reading has it in it.
void test_a_calibration_is_stored_under_its_own_name_when_it_is_set_and_wakes_as_it_was(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  TEST_ASSERT_EQUAL_STRING("not set", settingShown(run, "Calibrate").c_str());
  TEST_ASSERT_EQUAL_STRING("1/500", readingInSun(run).c_str());
  holdFor(run, kUntouched, 3000);
  TEST_ASSERT_EQUAL(0, parts.memory.count("calibration"));
  TEST_ASSERT_EQUAL(1, parts.writesTo["meter"]);

  calibrateBy(run, -7);
  holdFor(run, kUntouched, 2800);
  TEST_ASSERT_EQUAL(0, parts.writesTo["calibration"]);
  holdFor(run, kUntouched, 100);
  TEST_ASSERT_EQUAL(1, parts.writesTo["calibration"]);
  TEST_ASSERT_EQUAL(4, parts.memory["calibration"].size());
  TEST_ASSERT_EQUAL(1, parts.writesTo["meter"]);  // no setting has changed

  calibrateBy(run, 1);
  calibrateBy(run, -1);
  holdFor(run, kUntouched, 61000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writesTo["calibration"]);

  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, kPressMs);
  TEST_ASSERT_EQUAL_STRING("-0.7", settingShown(run, "Calibrate").c_str());
  TEST_ASSERT_EQUAL_STRING("1/250 -0.3", readingInSun(run).c_str());
}

// The accident the calibration lock is for, on a meter calibrated before
// (docs/spec-v1.md, "Screen and controls"): the settings opened, the knob
// turned to "Calibrate", a click, and a turn of four clicks. The lock is on,
// so the row does not open and the turn moves the highlight to "Set". Nothing
// is stored for it, 3 seconds after the last touch or as the meter is switched
// off: the board's memory holds what it held, the calibration's block and the
// settings' alike, and no block was written. Switched on again, the row still
// says -0.7 and a reading still has it in it: the meter is at f/9, whose
// number is 8.98, and sunny 16's EV 15 less 0.7 is EV 14.3, which wants
// 80.6 / 2^14.3 = 80.6 / 20171 = 1/250 s, with nothing left over.
void test_a_click_and_a_turn_on_a_locked_calibration_change_nothing_and_store_nothing(void) {
  FakeParts parts;
  leaveACalibratedMeter(parts);
  const std::map<std::string, std::vector<uint8_t>> before = parts.memory;
  const int writes = parts.writes;
  TEST_ASSERT_EQUAL(1, parts.writesTo["calibration"]);

  RunDriver run = switchedOn(parts);
  pressSettingsButton(run);
  turnTo(run, "Calibrate");
  TEST_ASSERT_EQUAL_STRING("Cal lock", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("-0.7", parts.shown.rows[1].value.c_str());
  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);
  turn(run, 4);
  TEST_ASSERT_EQUAL_STRING("Set", highlightedRow(run).name.c_str());
  holdFor(run, kUntouched, 3500);
  TEST_ASSERT_EQUAL(writes, parts.writes);
  pressSettingsButton(run);
  TEST_ASSERT_EQUAL_STRING("-0.7", settingShown(run, "Calibrate").c_str());
  TEST_ASSERT_EQUAL_STRING("1/250", readingInSun(run).c_str());

  holdFor(run, switchedOff(kUntouched), kLookMs);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(writes, parts.writes);
  TEST_ASSERT_TRUE(before == parts.memory);

  RunDriver again = switchedOn(parts);
  TEST_ASSERT_EQUAL_STRING("-0.7", settingShown(again, "Calibrate").c_str());
  TEST_ASSERT_EQUAL_STRING("1/250", readingInSun(again).c_str());
}

// The calibration lock is not stored (docs/spec-v1.md, "Screen and
// controls"): taking it off writes nothing, 3 seconds after the click or
// later, and a meter starts with it on however it was left. Here it is taken
// off and the meter left in its settings until it sleeps, 60 seconds after the
// last touch: woken by the knob, the lock is on, and a click on "Calibrate"
// opens nothing. Taken off again and the meter switched off: switched on, the
// lock is on. The deliberate change still works after each: seven clicks back
// from -0.7 are -1.4, and that is stored, once.
void test_the_calibration_lock_is_not_stored_and_is_on_again_at_each_waking_and_switch_on(void) {
  FakeParts parts;
  leaveACalibratedMeter(parts);
  const std::map<std::string, std::vector<uint8_t>> before = parts.memory;
  const int writes = parts.writes;

  RunDriver run = switchedOn(parts);
  pressSettingsButton(run);
  turnTo(run, "Cal lock");
  click(run);
  TEST_ASSERT_EQUAL_STRING("off", highlightedRow(run).value.c_str());
  holdFor(run, kUntouched, 61000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(writes, parts.writes);
  TEST_ASSERT_TRUE(before == parts.memory);

  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, kPressMs);
  pressSettingsButton(run);
  turnTo(run, "Calibrate");
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[0].value.c_str());
  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);

  turnTo(run, "Cal lock");
  click(run);
  TEST_ASSERT_EQUAL_STRING("off", highlightedRow(run).value.c_str());
  holdFor(run, switchedOff(kUntouched), kLookMs);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(writes, parts.writes);

  RunDriver again = switchedOn(parts);
  TEST_ASSERT_EQUAL_STRING("on", settingShown(again, "Cal lock").c_str());
  calibrateBy(again, -7);
  holdFor(again, kUntouched, 3000);
  TEST_ASSERT_EQUAL(2, parts.writesTo["calibration"]);
  TEST_ASSERT_EQUAL(writes + 1, parts.writes);
  TEST_ASSERT_EQUAL_STRING("-1.4", settingShown(again, "Calibrate").c_str());
}

// A firmware reads the settings only if their block has its own layout
// number, which is 7, and starts as new on a block with any other. The
// calibration is not in that block, so it is as it was. Here the memory of a
// calibrated meter is given, under the settings' name, the block a firmware
// of another layout leaves there: one to come, 8, whose block is as long as
// this one's or longer, and the two before this one, 6 and 5, whose blocks
// were 4 and 8 bytes longer. Each is a whole block of that firmware's own:
// this one's bytes with that number, more bytes after them where it is
// longer, and the check that is right for it, so that nothing is wrong with
// it but its layout. Layout 6 is tried at this one's length too, where only
// the number tells the two apart.
//
// Layout 6 held the reading, which this one does not (docs/spec-v1.md,
// "Reading"): whether one was held in its fourth byte, and its light, in lux,
// in the four bytes before its check. Its longer block here is given both, as
// a meter that was switched off showing sunny 16's result stored them.
//
// Switched on, the meter has a new meter's f/8 and no result, and its
// calibration is -0.7 still.
//
// The check is the sum lib/meter/saved.cpp works out, which only the meter's
// own code has. The test's copy of it (settingsCheckOf, above) is held to the
// meter's here: it has to be the check of the block the meter stored itself.
void test_on_what_a_firmware_of_another_layout_stored_it_starts_as_new_and_keeps_its_calibration(
    void) {
  struct Other {
    uint8_t layout;
    size_t longer;
    bool holdsAReading;  // as layout 6 held one
  };
  for (Other other : {Other{8, 0, false}, Other{8, 12, false}, Other{6, 0, false},
                      Other{6, 4, true}, Other{5, 8, false}}) {
    FakeParts parts;
    leaveACalibratedMeter(parts);
    const std::vector<uint8_t> calibration = parts.memory["calibration"];
    {
      // This firmware reads what it stored itself: the settings are not new.
      RunDriver same = switchedOn(parts);
      TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
      holdFor(same, switchedOff(kUntouched), kLookMs);
    }

    std::vector<uint8_t>& settings = parts.memory["meter"];
    uint16_t stored;
    std::memcpy(&stored, &settings[settings.size() - 4], sizeof stored);
    TEST_ASSERT_EQUAL(sizeof(Saved), settings.size());
    TEST_ASSERT_EQUAL(offsetof(Saved, check), settings.size() - 4);
    TEST_ASSERT_EQUAL_HEX16(stored, settingsCheckOf(settings));

    TEST_ASSERT_EQUAL(7, settings[offsetof(Saved, layout)]);
    settings[offsetof(Saved, layout)] = other.layout;
    settings.resize(settings.size() + other.longer);
    if (other.holdsAReading) {
      const float sunny16 = 862.0f;
      settings[3] = 1;
      std::memcpy(&settings[settings.size() - 8], &sunny16, sizeof sunny16);
    }
    putItsCheckRight(settings);

    RunDriver run = switchedOn(parts);
    TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
    TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
    TEST_ASSERT_EQUAL_STRING("-0.7", settingShown(run, "Calibrate").c_str());
    TEST_ASSERT_EQUAL_STRING("1/250 -0.3", readingInSun(run).c_str());

    // And it stays so: the new firmware stores its own settings, and the
    // calibration's block is not written.
    holdFor(run, switchedOff(kUntouched), kLookMs);
    TEST_ASSERT_EQUAL(7, parts.memory["meter"][offsetof(Saved, layout)]);
    TEST_ASSERT_EQUAL(1, parts.writesTo["calibration"]);
    TEST_ASSERT_TRUE(calibration == parts.memory["calibration"]);
  }
}

// A settings block that cannot be read, however it came to be so, gives a new
// meter's settings and leaves the calibration: one with a byte changed and
// its check not, one cut short, one that is wiped, and none at all.
void test_a_damaged_settings_block_gives_new_settings_and_leaves_the_calibration(void) {
  for (int damage = 0; damage < 4; damage++) {
    FakeParts parts;
    leaveACalibratedMeter(parts);
    std::vector<uint8_t>& settings = parts.memory["meter"];
    if (damage == 0) settings[settings.size() / 2] ^= 0x10;
    if (damage == 1) settings.resize(settings.size() - 1);
    if (damage == 2) settings.assign(settings.size(), 0xFF);
    if (damage == 3) parts.memory.erase("meter");

    RunDriver run = switchedOn(parts);
    TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
    TEST_ASSERT_EQUAL_STRING("-0.7", settingShown(run, "Calibrate").c_str());
    TEST_ASSERT_EQUAL_STRING("1/250 -0.3", readingInSun(run).c_str());
  }
}

// A calibration block that cannot be read is no calibration, and never a
// figure: the row says "not set" and nothing is added to a reading. Each of
// its four bytes changed in turn, then a block cut short, one that is wiped to
// 0xFF and to nothing, and none at all. The settings are as they were, at
// f/9. The block is left as it is, and nothing is written in its place, until
// a calibration is set. A meter that has lost its calibration has nothing to
// lock, though it had its lock on when it last slept: the lock's row shows
// "--", and the calibration's opens to be set with no unlocking.
void test_a_damaged_calibration_is_no_calibration_and_leaves_the_settings(void) {
  for (int damage = 0; damage < 8; damage++) {
    FakeParts parts;
    leaveACalibratedMeter(parts);
    std::vector<uint8_t>& calibration = parts.memory["calibration"];
    TEST_ASSERT_EQUAL(4, calibration.size());
    if (damage < 4) calibration[damage] ^= 0x01;
    if (damage == 4) calibration.resize(3);
    if (damage == 5) calibration.assign(4, 0xFF);
    if (damage == 6) calibration.assign(4, 0);
    if (damage == 7) parts.memory.erase("calibration");
    const std::map<std::string, std::vector<uint8_t>> damaged = parts.memory;

    RunDriver run = switchedOn(parts);
    TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
    TEST_ASSERT_EQUAL_STRING("not set", settingShown(run, "Calibrate").c_str());
    TEST_ASSERT_EQUAL_STRING("--", settingShown(run, "Cal lock").c_str());
    TEST_ASSERT_EQUAL_STRING("1/500 +0.3", readingInSun(run).c_str());

    holdFor(run, kUntouched, 61000);
    TEST_ASSERT_TRUE(parts.asleep);
    TEST_ASSERT_EQUAL(1, parts.writesTo["calibration"]);  // the once it was set, before
    TEST_ASSERT_TRUE(damaged.count("calibration") == parts.memory.count("calibration"));
    if (damage != 7) TEST_ASSERT_TRUE(damaged.at("calibration") == parts.memory["calibration"]);

    run.start(Woke::OtherControl);
    holdFor(run, kUntouched, kPressMs);
    pressSettingsButton(run);
    turnTo(run, "Calibrate");
    click(run);
    turn(run, 3);
    click(run);
    pressSettingsButton(run);
    holdFor(run, kUntouched, 3000);
    TEST_ASSERT_EQUAL(2, parts.writesTo["calibration"]);
    TEST_ASSERT_EQUAL_STRING("+0.3", settingShown(run, "Calibrate").c_str());
  }
}

// A store that fails (docs/spec-v1.md, "Power and memory"). The memory says
// whether it stored a block, and the meter is as stored only when it did.
//
// Here the memory fails once. The knob is turned a click, from f/8 to f/9,
// and the store 3 seconds after the turn fails. The next try is 10 seconds
// after that one, 13 seconds after the turn and not a look sooner, and it
// works. Nothing more is written after that, to the meter's sleep 60 seconds
// after the turn or at it, and it wakes at f/9.
void test_a_store_that_fails_is_tried_again_10_seconds_later(void) {
  FakeParts parts;
  parts.storesToFail = 1;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 1);
  holdFor(run, kUntouched, 3000);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);
  TEST_ASSERT_EQUAL(0, parts.writes);

  holdFor(run, kUntouched, 9990);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);
  TEST_ASSERT_EQUAL(0, parts.writes);
  holdFor(run, kUntouched, 10);
  TEST_ASSERT_EQUAL(1, parts.writes);

  holdFor(run, kUntouched, 47000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writes);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);
  run.start(Woke::OtherControl);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
}

namespace {

// Sets the meter never to sleep, from the main screen, and goes back to it: a
// click on the sleep row of the settings flips it.
void setNeverToSleep(RunDriver& run) {
  pressSettingsButton(run);
  turnTo(run, "Sleep");
  click(run);
  TEST_ASSERT_EQUAL_STRING("never", run.parts.shown.rows[1].value.c_str());
  pressSettingsButton(run);
}

}  // namespace

// A memory that never stores again must not be worn out by being tried, so
// each try that fails puts the next off for twice as long: 10 seconds after
// the first, 20 after the second, 40 after the third. The meter is set never
// to sleep, so that nothing but the waits is seen, and then turned a click.
// The tries come 3 seconds after the turn, and 13, 33 and 73 seconds after
// it, each at its look and none between.
void test_a_store_that_goes_on_failing_is_tried_after_10_seconds_then_20_then_40(void) {
  FakeParts parts;
  parts.storesToFail = kEveryStore;
  RunDriver run(parts);
  powerUp(run);
  setNeverToSleep(run);
  turn(run, 1);

  const struct {
    uint32_t wait;  // from the look before, in milliseconds
    int failed;     // how many tries have failed by then
  } looks[] = {
      { 2990, 0}, {10, 1},  //  3 s after the turn
      { 9990, 1}, {10, 2},  // 13 s
      {19990, 2}, {10, 3},  // 33 s
      {39990, 3}, {10, 4},  // 73 s
  };
  for (const auto& look : looks) {
    holdFor(run, kUntouched, look.wait);
    TEST_ASSERT_EQUAL(look.failed, parts.failedWrites);
  }
  TEST_ASSERT_EQUAL(0, parts.writes);
  TEST_ASSERT_FALSE(parts.asleep);
}

// The wait stops doubling after 18 doublings, at 2,621,440 seconds, a little
// over 30 days: twice that, in milliseconds, is more than the millisecond
// count holds, and would come round to a wait of about 11 days. So a memory
// that never stores is tried every 30 days from then on, and never sooner.
//
// The test's own clock is moved on to two looks before each try is due,
// since 60 days of looks would take hours: no try is made at the look before
// it is due, and one is at the look it is due. The waits are doubled here from
// 10 seconds until they reach that most, and five more tries follow at it.
// The clock wraps round to zero every 49 days, and so several times here.
void test_the_wait_between_tries_stops_doubling_at_30_days(void) {
  FakeParts parts;
  parts.storesToFail = kEveryStore;
  RunDriver run(parts);
  powerUp(run);
  setNeverToSleep(run);
  turn(run, 1);
  holdFor(run, kUntouched, 3000);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);

  const uint32_t kMostMs = 2621440000u;
  uint32_t waitMs = 10000;
  int failed = 1;
  for (int atTheMost = 0; atTheMost < 6;) {
    run.nowMs += waitMs - 2 * kLookMs;
    run.look();
    TEST_ASSERT_EQUAL(failed, parts.failedWrites);
    run.look();
    TEST_ASSERT_EQUAL(++failed, parts.failedWrites);
    if (waitMs == kMostMs) {
      atTheMost++;
    } else {
      waitMs *= 2;
    }
  }
  TEST_ASSERT_EQUAL(1 + 18 + 6, failed);  // the first, one after each doubling, and six at the most
  TEST_ASSERT_EQUAL(0, parts.writes);
}

// A touch does not bring a try forward. The first try fails 3 seconds after
// a turn, so the next is due 10 seconds later, 13 seconds after that turn.
// The knob is turned again at 5 seconds. Three seconds after that, at 8, the
// meter has been left alone as long as a store asks, and still does not try:
// it tries at 13, and stores both turns, f/8 to f/10.
void test_a_touch_while_a_failed_store_waits_does_not_bring_the_next_try_forward(void) {
  FakeParts parts;
  parts.storesToFail = 1;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 1);
  holdFor(run, kUntouched, 3000);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);

  holdFor(run, kUntouched, 1990);
  turn(run, 1);  // 5 s after the first turn
  holdFor(run, kUntouched, 7990);
  TEST_ASSERT_EQUAL(0, parts.writes);
  run.look();  // 13 s
  TEST_ASSERT_EQUAL(1, parts.writes);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);

  holdFor(run, switchedOff(kUntouched), kLookMs);
  parts.now = kUntouched;
  run.start(Woke::PowerSwitch);
  holdFor(run, kUntouched, 1100);
  TEST_ASSERT_EQUAL_STRING("f/10", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// A meter cannot wait for ever on a memory that does not store: one that
// never slept would flatten its battery. So when it is time to sleep it tries
// once more, whatever wait it was in, and sleeps whether that worked or not.
// Turned a click, its tries are 3, 13 and 33 seconds after the turn, and the
// fourth is the one as it sleeps, at 60. It then wakes as it was last stored,
// and a block is stored whole or not at all (docs/adr/0009): here nothing
// ever was, so it wakes a new meter, at f/8 and not the f/9 it was turned to.
void test_a_meter_whose_store_has_not_worked_tries_once_more_as_it_sleeps_and_sleeps(void) {
  FakeParts parts;
  parts.storesToFail = kEveryStore;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  holdFor(run, kUntouched, 59990);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_EQUAL(3, parts.failedWrites);
  holdFor(run, kUntouched, 10);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(4, parts.failedWrites);
  TEST_ASSERT_EQUAL(0, parts.writes);

  run.start(Woke::OtherControl);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
}

// Switching off takes effect at once, and a store that has not worked does
// not hold it up. Turned a click, the meter's first try is 3 seconds after
// the turn. It is switched off 2 seconds later, well inside the 10 it would
// have waited: it tries once more and is off.
void test_switched_off_with_a_store_that_has_not_worked_it_tries_once_more_and_is_off(void) {
  FakeParts parts;
  parts.storesToFail = kEveryStore;
  RunDriver run(parts);
  powerUp(run);
  turn(run, 1);
  holdFor(run, kUntouched, 5000);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);

  holdFor(run, switchedOff(kUntouched), kLookMs);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_TRUE(parts.order.switchedOff);
  TEST_ASSERT_EQUAL(2, parts.failedWrites);
  TEST_ASSERT_EQUAL(0, parts.writes);
}

// The settings and the calibration are two blocks, and each is stored or not
// by itself. A meter is turned a click, to f/9, calibrated to -0.7, and
// turned a click more, to f/10, with a memory that stores one of its two
// blocks and not the other. 3 seconds after that last turn the one is stored
// and the other fails. The meter is not as stored, so 10 seconds later it
// tries again: the block that failed, and that one alone, since the other is
// in the memory already and is not written twice. The memory is then mended,
// and the try 20 seconds after that stores the block, once. Woken, the meter
// has both: f/10, and -0.7.
void test_one_block_that_fails_is_tried_again_and_the_other_is_stored_once(void) {
  const struct {
    const char* failing;
    const char* stored;
  } cases[] = {
      {"calibration", "meter"      },
      {"meter",       "calibration"},
  };
  for (const auto& one : cases) {
    FakeParts parts;
    parts.storesToFail = kEveryStore;
    parts.onlyFailing = one.failing;
    RunDriver run(parts);
    powerUp(run);
    turn(run, 1);
    calibrateBy(run, -7);
    turn(run, 1);
    holdFor(run, kUntouched, 3000);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.writesTo[one.stored], one.failing);
    TEST_ASSERT_EQUAL_MESSAGE(0, parts.writesTo[one.failing], one.failing);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.failedWrites, one.failing);

    holdFor(run, kUntouched, 10000);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.writesTo[one.stored], one.failing);
    TEST_ASSERT_EQUAL_MESSAGE(2, parts.failedWrites, one.failing);

    parts.storesToFail = 0;
    holdFor(run, kUntouched, 20000);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.writesTo[one.stored], one.failing);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.writesTo[one.failing], one.failing);
    holdFor(run, kUntouched, 27000);
    TEST_ASSERT_TRUE(parts.asleep);
    TEST_ASSERT_EQUAL_MESSAGE(2, parts.writes, one.failing);

    run.start(Woke::OtherControl);
    TEST_ASSERT_EQUAL_STRING_MESSAGE("f/10", parts.shown.middleLeft.c_str(), one.failing);
    holdFor(run, kUntouched, kPressMs);
    TEST_ASSERT_EQUAL_STRING_MESSAGE("-0.7", settingShown(run, "Calibrate").c_str(), one.failing);
  }
}

// The run tells the diagnostics screen how each store went, and the screen is
// shown again when that changes its last line. The memory fails twice. The
// click that opens the screen is a touch, 30 ms into its press, and the meter
// has never been stored, so its first try is 3 seconds after that and fails:
// the last line says "Store failed" from that look. The try 10 seconds later
// fails too, and the one 20 seconds after that works, which gives the line
// back to what woke the meter. There is no sensor here, so that the screen is
// not shown again each second for its light.
void test_the_diagnostics_screen_says_that_the_last_store_failed_until_one_works(void) {
  FakeParts parts;
  parts.sensor = false;
  parts.storesToFail = 2;
  RunDriver run(parts);
  powerUp(run);
  openDiagnostics(run);  // 170 ms after the touch
  holdFor(run, kUntouched, 2820);
  TEST_ASSERT_EQUAL_STRING("Woken by", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("power-up", parts.shown.rows[2].value.c_str());
  int shows = parts.shows;

  run.look();  // 3 s
  TEST_ASSERT_EQUAL(1, parts.failedWrites);
  TEST_ASSERT_EQUAL_STRING("Store", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("failed", parts.shown.rows[2].value.c_str());
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);

  holdFor(run, kUntouched, 10000);  // 13 s
  TEST_ASSERT_EQUAL(2, parts.failedWrites);
  TEST_ASSERT_EQUAL_STRING("Store", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);  // nothing new to show

  holdFor(run, kUntouched, 19990);
  TEST_ASSERT_EQUAL_STRING("Store", parts.shown.rows[2].name.c_str());
  run.look();  // 33 s
  TEST_ASSERT_EQUAL(1, parts.writes);
  TEST_ASSERT_EQUAL_STRING("Woken by", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("power-up", parts.shown.rows[2].value.c_str());
  TEST_ASSERT_EQUAL(shows + 2, parts.shows);
}

// A memory that could not be opened gives no block and stores none, which is
// how the board's answers (src/main.cpp). The meter that was stored at f/9
// starts as a new one, at f/8, with no calibration. It is not told why, and
// does not need to be: its first store fails, as every one after it does, and
// its diagnostics screen says so. The store is 3 seconds after the click that
// opens that screen, with nothing turned, since a meter that finds nothing
// stored has itself to store.
void test_a_meter_whose_memory_could_not_be_opened_starts_as_new_and_says_its_store_failed(void) {
  FakeParts parts;
  leaveACalibratedMeter(parts);
  TEST_ASSERT_EQUAL(2, parts.writes);

  parts.memory.clear();
  parts.storesToFail = kEveryStore;
  RunDriver run = switchedOn(parts);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("not set", settingShown(run, "Calibrate").c_str());
  openDiagnostics(run);
  holdFor(run, kUntouched, 3000);
  TEST_ASSERT_EQUAL_STRING("Store", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("failed", parts.shown.rows[2].value.c_str());
  TEST_ASSERT_EQUAL(2, parts.writes);
}

// A sleep that cannot be armed (docs/spec-v1.md, "Power and memory"). The
// chip can refuse each way of waking, and a meter asleep with none armed is
// woken only by the Reset button inside its case. So the run is told which
// were armed, and never sleeps with none.
//
// Here the controls cannot be armed. The timer is armed in their place, for
// the 10 seconds it looks again after: the second order names no control and
// that time, and the meter sleeps on it, with the power switch armed too.
//
// The timer then wakes it. Nobody is using it, so it sleeps again at once,
// without lighting the screen and without storing, and tries the controls
// again: they are refused again, and the timer is armed again. A control that
// is held when it looks is someone waking it: it wakes, and shows its screen.
void test_when_the_controls_cannot_be_armed_the_timer_is_armed_in_their_place(void) {
  FakeParts parts;
  parts.controlsArm = false;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, kUntouched, 60000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_FALSE(parts.restarted);
  TEST_ASSERT_EQUAL(2, parts.arms);
  TEST_ASSERT_FALSE(parts.order.readingButton || parts.order.knobPush || parts.order.knobA ||
                    parts.order.knobB);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);
  TEST_ASSERT_FALSE(parts.order.switchedOff);
  TEST_ASSERT_TRUE(parts.armed.timer);
  TEST_ASSERT_TRUE(parts.armed.powerSwitch);

  int shows = parts.shows;
  int writes = parts.writes;
  run.start(Woke::Timer);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(4, parts.arms);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(writes, parts.writes);

  parts.now = kKnobPushed;
  run.start(Woke::Timer);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
}

// A timed wake is the meter looking again by itself, and it lights the screen
// only for someone using it. On a chip that arms everything, every control
// was closed as the meter slept, so the timer was armed, and all were let go
// before it woke: it sleeps again at once, without lighting the screen, and
// this time on its controls, all four, with no timer.
//
// It stores nothing as it does: nothing has changed since it last slept. The
// memory here never stores, and holds nothing, so a store would be tried if
// one were asked for, and with every control stuck closed that would be a try
// every 10 seconds for as long as the meter lay in its bag.
void test_a_timed_wake_with_no_control_closed_sleeps_again_at_once_and_stores_nothing(void) {
  FakeParts parts;
  parts.storesToFail = kEveryStore;
  RunDriver run(parts);
  run.start(Woke::Timer);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(0, parts.shows);
  TEST_ASSERT_TRUE(parts.order.readingButton && parts.order.knobPush && parts.order.knobA &&
                   parts.order.knobB);
  TEST_ASSERT_EQUAL(0, parts.order.wakeAfterSeconds);
  TEST_ASSERT_EQUAL(0, parts.failedWrites);

  parts.now = kAllClosed;
  run.start(Woke::Timer);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);
  TEST_ASSERT_EQUAL(0, parts.failedWrites);

  // Nor does a meter that starts switched off: it is off at once.
  parts.now = switchedOff(kUntouched);
  run.start(Woke::PowerSwitch);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_TRUE(parts.order.switchedOff);
  TEST_ASSERT_EQUAL(0, parts.failedWrites);
}

// The timer is armed only when every control is closed as the meter sleeps,
// since none of them could then wake it. If it cannot be armed either, the
// power switch is all there is, and the meter sleeps on that: something can
// still wake it. One order is armed, since there is nothing to put in the
// timer's place.
void test_when_the_timer_cannot_be_armed_it_sleeps_on_the_power_switch_alone(void) {
  FakeParts parts;
  parts.timerArms = false;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, kAllClosed, 69900);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_FALSE(parts.restarted);
  TEST_ASSERT_EQUAL(1, parts.arms);
  TEST_ASSERT_FALSE(parts.armed.controls || parts.armed.timer);
  TEST_ASSERT_TRUE(parts.armed.powerSwitch);
  TEST_ASSERT_FALSE(parts.order.switchedOff);
}

// The power switch wakes a sleeping meter when it is moved to off, so that
// the meter ends up off. If the switch cannot be armed the controls still
// wake the meter, and the timer is armed beside them, so that it looks every
// 10 seconds and finds the switch at off for itself.
void test_when_the_power_switch_cannot_be_armed_the_timer_is_armed_beside_the_controls(void) {
  FakeParts parts;
  parts.switchArms = false;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, kUntouched, 60000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_FALSE(parts.restarted);
  TEST_ASSERT_EQUAL(2, parts.arms);
  TEST_ASSERT_TRUE(parts.order.readingButton && parts.order.knobPush && parts.order.knobA &&
                   parts.order.knobB);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);
  TEST_ASSERT_TRUE(parts.armed.controls && parts.armed.timer);
  TEST_ASSERT_FALSE(parts.armed.powerSwitch);
}

// Switched off, only the power switch is to wake the meter. If it cannot be
// armed the timer is armed in its place, and the meter is off all the same:
// the order still says so, and names no control. Each time the timer wakes it
// and it finds the switch still at off, it is off again at once and lights
// nothing. When it finds the switch at on, nobody is using a control, so it
// sleeps as a meter left alone does, where a control wakes it.
void test_switched_off_when_the_power_switch_cannot_be_armed_the_timer_is_armed_in_its_place(
    void) {
  FakeParts parts;
  parts.switchArms = false;
  RunDriver run(parts);
  powerUp(run);
  int shows = parts.shows;
  holdFor(run, switchedOff(kUntouched), kLookMs);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_FALSE(parts.restarted);
  TEST_ASSERT_TRUE(parts.order.switchedOff);
  TEST_ASSERT_FALSE(parts.order.readingButton || parts.order.knobPush || parts.order.knobA ||
                    parts.order.knobB);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);
  TEST_ASSERT_TRUE(parts.armed.timer);

  run.start(Woke::Timer);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_TRUE(parts.order.switchedOff);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);

  parts.now = kUntouched;
  run.start(Woke::Timer);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_FALSE(parts.order.switchedOff);
  TEST_ASSERT_TRUE(parts.armed.controls);
  TEST_ASSERT_EQUAL(shows, parts.shows);
}

// Every way a chip can refuse, for each of the three sleeps there are: a
// meter left alone, which asks for its four controls and the power switch;
// one with every control closed, which asks for the timer and the power
// switch; and one switched off, which asks for the power switch alone. The
// rule is the spec's: the timer is asked for in place of whatever was not
// armed, unless it was asked for already; the meter then sleeps on whatever
// is armed, and restarts only with nothing armed. Each row says which ways
// the chip will arm, and what follows: how many orders are armed, whether
// the meter sleeps or restarts, and what is armed as it does. A way the
// sleep never asks for makes no difference, so its two rows are alike.
void test_whatever_cannot_be_armed_the_meter_sleeps_on_what_can_and_restarts_with_nothing(void) {
  enum Sleep { LeftAlone, AllClosed, Off };
  const struct {
    Sleep sleep;
    bool controlsArm, timerArms, switchArms;
    int arms;
    bool sleeps;
    Armed armed;
  } rows[] = {
      // the sleep  what the chip arms   orders  sleeps  controls timer  switch
      {LeftAlone,   true,  true,  true,  1,      true,   {true,   false, true }},
      {LeftAlone,   false, true,  true,  2,      true,   {false,  true,  true }},
      {LeftAlone,   true,  false, true,  1,      true,   {true,   false, true }},
      {LeftAlone,   true,  true,  false, 2,      true,   {true,   true,  false}},
      {LeftAlone,   false, false, true,  2,      true,   {false,  false, true }},
      {LeftAlone,   false, true,  false, 2,      true,   {false,  true,  false}},
      {LeftAlone,   true,  false, false, 2,      true,   {true,   false, false}},
      {LeftAlone,   false, false, false, 2,      false,  {false,  false, false}},
      {AllClosed,   true,  true,  true,  1,      true,   {false,  true,  true }},
      {AllClosed,   false, true,  true,  1,      true,   {false,  true,  true }},
      {AllClosed,   true,  false, true,  1,      true,   {false,  false, true }},
      {AllClosed,   false, false, true,  1,      true,   {false,  false, true }},
      {AllClosed,   true,  true,  false, 1,      true,   {false,  true,  false}},
      {AllClosed,   false, true,  false, 1,      true,   {false,  true,  false}},
      {AllClosed,   true,  false, false, 1,      false,  {false,  false, false}},
      {AllClosed,   false, false, false, 1,      false,  {false,  false, false}},
      {Off,         true,  true,  true,  1,      true,   {false,  false, true }},
      {Off,         false, true,  true,  1,      true,   {false,  false, true }},
      {Off,         true,  false, true,  1,      true,   {false,  false, true }},
      {Off,         false, false, true,  1,      true,   {false,  false, true }},
      {Off,         true,  true,  false, 2,      true,   {false,  true,  false}},
      {Off,         false, true,  false, 2,      true,   {false,  true,  false}},
      {Off,         true,  false, false, 2,      false,  {false,  false, false}},
      {Off,         false, false, false, 2,      false,  {false,  false, false}},
  };
  int row = 0;
  for (const auto& one : rows) {
    const std::string which = "row " + std::to_string(++row);
    FakeParts parts;
    parts.controlsArm = one.controlsArm;
    parts.timerArms = one.timerArms;
    parts.switchArms = one.switchArms;
    RunDriver run(parts);
    powerUp(run);
    if (one.sleep == LeftAlone) holdFor(run, kUntouched, 60000);
    if (one.sleep == AllClosed) holdFor(run, kAllClosed, 69900);
    if (one.sleep == Off) holdFor(run, switchedOff(kUntouched), kLookMs);

    TEST_ASSERT_EQUAL_MESSAGE(one.arms, parts.arms, which.c_str());
    TEST_ASSERT_EQUAL_MESSAGE(one.sleeps, parts.asleep, which.c_str());
    TEST_ASSERT_EQUAL_MESSAGE(!one.sleeps, parts.restarted, which.c_str());
    TEST_ASSERT_EQUAL_MESSAGE(one.armed.controls, parts.armed.controls, which.c_str());
    TEST_ASSERT_EQUAL_MESSAGE(one.armed.timer, parts.armed.timer, which.c_str());
    TEST_ASSERT_EQUAL_MESSAGE(one.armed.powerSwitch, parts.armed.powerSwitch, which.c_str());
    TEST_ASSERT_EQUAL_MESSAGE(one.sleep == Off, parts.order.switchedOff, which.c_str());
  }
}

// With nothing armed the meter does not sleep: it restarts, which is a fresh
// start told that it was powered up. It tries the timer first, in place of
// what was refused, and that is refused too. It is so for a meter left alone
// and for one switched off, and each has stored what changed before it does:
// the click from f/8 to f/9, which the meter that starts again shows.
void test_when_nothing_can_be_armed_it_restarts_and_does_not_sleep(void) {
  for (bool off : {false, true}) {
    FakeParts parts;
    parts.controlsArm = parts.timerArms = parts.switchArms = false;
    RunDriver run(parts);
    powerUp(run);
    turn(run, 1);
    holdFor(run, off ? switchedOff(kUntouched) : kUntouched, off ? kLookMs : 60000);
    TEST_ASSERT_FALSE(parts.asleep);
    TEST_ASSERT_TRUE(parts.restarted);
    TEST_ASSERT_EQUAL(2, parts.arms);
    TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);
    TEST_ASSERT_EQUAL(off, parts.order.switchedOff);
    TEST_ASSERT_EQUAL(1, parts.writes);
    // It is not asleep, so its screen is not darkened and its sensor not shut down.
    TEST_ASSERT_TRUE(parts.shown.dark == Dark::No);
    TEST_ASSERT_EQUAL(0, parts.sensorShutDowns);

    parts.now = kUntouched;
    run.start(Woke::PowerUp);
    TEST_ASSERT_TRUE(parts.shown.mark);  // the switch-on picture
    holdFor(run, kUntouched, 1100);
    TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  }
}

// What the parts answer to an order is read only for the ways the order
// named. A meter left alone sleeps on its controls and the power switch, and
// names no time. Parts that answer "armed" for the timer all the same have
// refused nothing, so the order is armed once, and no timer is put in place
// of anything.
void test_an_answer_of_armed_for_a_way_that_was_not_asked_for_is_no_refusal(void) {
  FakeParts parts;
  parts.answersForEveryWay = true;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, kUntouched, 61000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.arms);
  TEST_ASSERT_EQUAL(0, parts.order.wakeAfterSeconds);
}

// Nor is such an answer something to sleep on. Switched off, only the power
// switch is named. It cannot be armed, and nor can the timer that is tried in
// its place, so nothing that was asked for is armed and the meter restarts:
// the "armed" answered for the controls, which the order did not name, would
// wake it from nothing.
void test_an_answer_of_armed_for_a_way_that_was_not_asked_for_is_nothing_to_sleep_on(void) {
  FakeParts parts;
  parts.answersForEveryWay = true;
  parts.switchArms = parts.timerArms = false;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, switchedOff(kUntouched), kLookMs);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_TRUE(parts.restarted);
}

// The battery's pin is sampled once a second while the meter is awake,
// sixteen times one straight after another, and first a second after it
// starts: not as it starts, so that nothing is added to a waking, and not
// sooner, because the pin's capacitor may have been emptied as the board
// powered up and takes a quarter of a second to fill again
// (docs/spec-v1.md, "Wiring" and "Power and memory").
//
// While a reading is taken it is not sampled at all, so that nothing comes
// between the sensor's rest and its counts: a reading in the dark still
// takes its 2480 ms from the press counting, 30 ms in, and the pin is
// sampled at the look after it is over, being due by then.
void test_the_battery_is_read_each_second_from_a_second_after_starting_and_never_during_a_reading(
    void) {
  FakeParts parts;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  TEST_ASSERT_EQUAL(0, parts.batterySamples);
  holdFor(run, kUntouched, 990);
  TEST_ASSERT_EQUAL(0, parts.batterySamples);
  run.look();
  TEST_ASSERT_EQUAL(16, parts.batterySamples);
  holdFor(run, kUntouched, 990);
  TEST_ASSERT_EQUAL(16, parts.batterySamples);
  run.look();
  TEST_ASSERT_EQUAL(32, parts.batterySamples);

  parts.lux = 0.5f;
  holdFor(run, kReadingButtonDown, kPressCountsMs);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  int samples = parts.batterySamples;
  holdFor(run, kUntouched, kDarkReadingMs - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL(samples, parts.batterySamples);
  run.look();
  TEST_ASSERT_TRUE(parts.shown.large != "...");
  TEST_ASSERT_EQUAL(samples, parts.batterySamples);
  run.look();
  TEST_ASSERT_EQUAL(samples + 16, parts.batterySamples);
}

// The diagnostics screen's own readings of the light are left alone as well:
// the readings a meter is calibrated by are taken there. In the dark each
// takes 2480 ms. The first begins as the screen opens, at the click of the
// knob, which counts 30 ms into a press of 100 ms and is followed by 100 ms
// let go: so the reading is 170 ms old when the screen is open, and still
// being taken 2 seconds later, with the pin not sampled in all that time,
// though it is due every second. It is sampled at the look that the reading
// comes in at, once the sensor's counts have been taken, and not again in the
// second before the next reading begins.
void test_the_battery_is_not_read_while_the_diagnostics_screen_reads_the_light(void) {
  FakeParts parts;
  parts.lux = 0.5f;
  RunDriver run(parts);
  powerUp(run);
  openDiagnostics(run);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  int samples = parts.batterySamples;

  holdFor(run, kUntouched, 2000);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL(samples, parts.batterySamples);
  holdFor(run, kUntouched, kDarkReadingMs - 170 - 2000 - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL(samples, parts.batterySamples);

  run.look();
  TEST_ASSERT_EQUAL_STRING("0.50 lux", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL(samples + 16, parts.batterySamples);
  holdFor(run, kUntouched, 990);
  TEST_ASSERT_EQUAL(samples + 16, parts.batterySamples);
}

// The battery's page of the diagnostics screen shows the battery's voltage,
// as the meter last made it from the parts' pin, and what the meter makes of
// it. The screen is shown again when that changes what it says, and only
// then: with no sensor nothing else on that page changes, so each change of
// the battery is one more showing, and the same voltage again is none.
//
// Each of these is read a second after the one before: a cell not long off
// its charger, one that is low, the same cell a little recovered, which is
// low still, the charger's 4.20 V, a pin with next to nothing on it, which is
// no battery, and a pin that reads nothing at all, which the meter takes for
// one that could not be read.
//
// Then a battery that is low, with one of the sixteen samples of its pin
// not taken: there is no voltage that time, and the battery is low still.
// The next time all sixteen are taken, and the voltage is back.
void test_the_batterys_page_shows_what_the_parts_report_and_is_shown_again_when_that_changes(
    void) {
  FakeParts parts;
  parts.sensor = false;
  RunDriver run(parts);
  powerUp(run);
  openDiagnostics(run);
  click(run);
  click(run);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Battery", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("3.90 V", parts.shown.rows[0].value.c_str());

  const struct {
    uint16_t millivolts;
    const char* name;
    const char* value;
  } kEach[] = {
      {3420, "Battery low", "3.42 V"},
      {3550, "Battery low", "3.55 V"},
      {4200, "Battery",     "4.20 V"},
      {20,   "No battery",  "0.02 V"},
      {0,    "Battery",     "--"    },
  };
  for (const auto& each : kEach) {
    int shows = parts.shows;
    parts.batteryMillivolts = each.millivolts;
    holdFor(run, kUntouched, 1000);
    TEST_ASSERT_EQUAL_STRING(each.name, parts.shown.rows[0].name.c_str());
    TEST_ASSERT_EQUAL_STRING(each.value, parts.shown.rows[0].value.c_str());
    TEST_ASSERT_EQUAL(shows + 1, parts.shows);
    holdFor(run, kUntouched, 2000);  // read twice more, and the same
    TEST_ASSERT_EQUAL(shows + 1, parts.shows);
  }

  parts.batteryMillivolts = 3420;
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_EQUAL_STRING("Battery low", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("3.42 V", parts.shown.rows[0].value.c_str());
  parts.batteryMissed = 1;
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_EQUAL_STRING("Battery low", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.rows[0].value.c_str());
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_EQUAL_STRING("Battery low", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("3.42 V", parts.shown.rows[0].value.c_str());
}

// A low battery on the main screen (docs/spec-v1.md, "Screen and controls"):
// the battery mark takes turns with the rated ISO at the right of the top
// line, and has the ISO's place for the last second of every four, counted
// from when the meter last showed a screen.
//
// The meter is woken with a cell at 3.30 V, which is under the 3.50 V at which
// a battery is low. For its first second it does not know: the battery has not
// been read, and the screen is as a meter with a good battery shows it. At a
// second the battery is read and found low, and the screen is shown again, to
// say so in words, with the ISO still in its place. That showing starts the
// round: the battery mark comes 3 seconds after it and stays for 1, and then
// the ISO has its 3 seconds again, round after round. Each change of place is
// one showing of the screen, and nothing else on it is different.
void test_a_low_battery_puts_the_battery_mark_in_the_rated_isos_place_for_the_last_second_of_every_four(
    void) {
  FakeParts parts;
  parts.batteryMillivolts = 3300;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 990);
  TEST_ASSERT_FALSE(parts.shown.batteryLow);
  TEST_ASSERT_EQUAL(1, parts.shows);
  const ScreenText good = parts.shown;

  run.look();  // a second after waking
  TEST_ASSERT_TRUE(parts.shown.batteryLow);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  TEST_ASSERT_EQUAL(2, parts.shows);
  const ScreenText isosTurn = parts.shown;

  for (int round = 0; round < 3; round++) {
    holdFor(run, kUntouched, 2990);
    TEST_ASSERT_TRUE(parts.shown == isosTurn);
    TEST_ASSERT_EQUAL(2 + 2 * round, parts.shows);
    run.look();  // 3 seconds into the round
    TEST_ASSERT_TRUE(parts.shown.batteryMark);
    TEST_ASSERT_EQUAL(3 + 2 * round, parts.shows);
    ScreenText batteryMarksTurn = parts.shown;

    holdFor(run, kUntouched, 990);
    TEST_ASSERT_TRUE(parts.shown.batteryMark);
    TEST_ASSERT_EQUAL(3 + 2 * round, parts.shows);
    run.look();  // 4 seconds into it: the next round
    TEST_ASSERT_TRUE(parts.shown == isosTurn);
    TEST_ASSERT_EQUAL(4 + 2 * round, parts.shows);

    // The battery mark's screen is the ISO's but for the battery mark, and the
    // ISO's is a good battery's but for saying that this one is low.
    batteryMarksTurn.batteryMark = false;
    TEST_ASSERT_TRUE(batteryMarksTurn == isosTurn);
  }
  ScreenText said = isosTurn;
  said.batteryLow = false;
  TEST_ASSERT_TRUE(said == good);
}

// A meter whose battery is not low shows its main screen once and leaves it:
// nothing takes turns, and nothing is shown again by the clock. A cell at
// 3.90 V, left alone for 20 seconds after a reading.
void test_with_a_battery_that_is_not_low_the_main_screen_is_never_shown_again_by_the_clock(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  pressReadingButton(run);
  const ScreenText before = parts.shown;
  int shows = parts.shows;

  holdFor(run, kUntouched, 20000);
  TEST_ASSERT_TRUE(parts.shown == before);
  TEST_ASSERT_FALSE(parts.shown.batteryLow);
  TEST_ASSERT_EQUAL(shows, parts.shows);
}

// Showing the screen again for the battery mark is no touch: a meter with a
// low battery, left alone, sleeps 60 seconds after its last touch as any
// other does, and nothing is stored for it. Were it a touch, the meter would
// never sleep, and its low battery would be flat the sooner.
//
// The meter here has slept once already, which stored it as a new meter is
// stored, so there is nothing more to store. It is woken by the knob with its
// cell at 3.30 V. The controls are found let go at the first look, 10 ms on,
// and that is the last touch: the meter is awake 59.99 s after waking, and
// asleep 20 ms later.
//
// Meanwhile the screen was shown 31 times: once at waking, once at 1 s when
// the battery was found low, and then by the clock, for the battery mark at 4,
// 8 and so on to 60 s, which is 15 times, and for the rated ISO again at 5, 9
// and so on to 57 s, which is 14.
void test_with_a_low_battery_the_meter_still_sleeps_60_seconds_after_the_last_touch(void) {
  FakeParts parts;
  RunDriver run(parts);
  powerUp(run);
  holdFor(run, kUntouched, 60900);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writes);

  parts.batteryMillivolts = 3300;
  parts.shows = 0;
  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 59990);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_TRUE(parts.shown.batteryLow);
  holdFor(run, kUntouched, 20);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(31, parts.shows);
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// While the knob is on the rated ISO the battery mark never has its place:
// the ISO is being changed, and stays where it is, highlighted. The knob goes
// from the set value to compensation, the camera and the rated ISO, so the
// ISO is three clicks on. Ten seconds there, which is two rounds and more,
// show nothing again. The fourth click takes the knob off the ISO, back to
// the set value, and shows the screen, which starts the round: the click
// counts 30 ms into its press, and the press and its letting go take 200 ms,
// so the battery mark comes 2.83 s after the click is over.
void test_the_battery_mark_never_comes_while_the_knob_is_on_the_rated_iso(void) {
  FakeParts parts;
  parts.batteryMillivolts = 3300;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_TRUE(parts.shown.batteryLow);
  click(run);
  click(run);
  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopRight);
  int shows = parts.shows;

  holdFor(run, kUntouched, 10000);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  TEST_ASSERT_TRUE(parts.shown.batteryLow);
  TEST_ASSERT_EQUAL(shows, parts.shows);

  click(run);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);
  holdFor(run, kUntouched, 3000 - (2 * kPressMs - kPressCountsMs) - 10);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  run.look();
  TEST_ASSERT_TRUE(parts.shown.batteryMark);
}

// The round is counted from when the meter last showed a screen, so the rated
// ISO is what shows first after anything that shows one, for 3 seconds. A turn
// of the knob 2 seconds into a round shows the new aperture, f/9, and the
// battery mark comes 3 seconds after the turn, not a second after it. A turn
// made while the battery mark shows puts the ISO back at once, with f/10, for
// 3 seconds more.
void test_a_low_batterys_round_starts_again_whenever_the_meter_shows_a_screen(void) {
  FakeParts parts;
  parts.batteryMillivolts = 3300;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 1000);
  TEST_ASSERT_TRUE(parts.shown.batteryLow);

  holdFor(run, kUntouched, 2000);
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  holdFor(run, kUntouched, 2990);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  run.look();
  TEST_ASSERT_TRUE(parts.shown.batteryMark);

  holdFor(run, kUntouched, 500);
  TEST_ASSERT_TRUE(parts.shown.batteryMark);
  turn(run, 1);
  TEST_ASSERT_EQUAL_STRING("f/10", parts.shown.middleLeft.c_str());
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  holdFor(run, kUntouched, 2990);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  run.look();
  TEST_ASSERT_TRUE(parts.shown.batteryMark);
}

// No battery mark comes while a reading is taken, and a reading begun while
// the battery mark shows takes it off. The battery is found low a second after
// waking, and the battery mark shows from 3 seconds after that until 4: the
// reading button is pressed half a second into that. The press counts 30 ms
// in, and the screen then says "..." with the rated ISO in its place. In 0.5
// lux the reading takes 2480 ms more, and the screen is not shown again in
// that time. The result shows the ISO too, and starts the round: the battery
// mark comes 3 seconds after it.
void test_no_battery_mark_comes_while_a_reading_is_taken(void) {
  FakeParts parts;
  parts.batteryMillivolts = 3300;
  parts.lux = 0.5f;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 1000 + 3500);
  TEST_ASSERT_TRUE(parts.shown.batteryMark);

  holdFor(run, kReadingButtonDown, kPressCountsMs);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  int shows = parts.shows;
  holdFor(run, kUntouched, kDarkReadingMs - 10);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL(shows, parts.shows);

  run.look();
  TEST_ASSERT_TRUE(parts.shown.large != "...");
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  holdFor(run, kUntouched, 2990);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
  run.look();
  TEST_ASSERT_TRUE(parts.shown.batteryMark);
}

// Switched on with a low battery, the meter shows its switch-on picture for
// the whole of its second, and nothing shows in its place: the battery is
// not read in that second, and a battery found low while the picture shows
// would not end it. The look that ends the picture reads the battery, so the
// main screen says that it is low from the first, and the battery mark comes 3
// seconds after the main screen does.
void test_a_low_battery_leaves_the_switch_on_picture_its_second(void) {
  FakeParts parts;
  parts.batteryMillivolts = 3300;
  RunDriver run(parts);
  run.start(Woke::PowerSwitch);
  holdFor(run, kUntouched, 990);
  TEST_ASSERT_TRUE(parts.shown.mark);
  TEST_ASSERT_EQUAL(1, parts.shows);

  run.look();
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_TRUE(parts.shown.batteryLow);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  holdFor(run, kUntouched, 2990);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  run.look();
  TEST_ASSERT_TRUE(parts.shown.batteryMark);
}

// Nothing of the battery shows while the controls settle after a wake. The
// meter is woken by a push of the knob that is kept down for a second and a
// half: until it is let go the screen is the one shown at waking, and the
// battery is not read. The look that finds the knob let go ends the settling,
// the next reads the battery and finds it low, and the battery mark comes 3
// seconds after that.
void test_no_battery_mark_comes_while_the_controls_settle_after_a_wake(void) {
  FakeParts parts;
  parts.batteryMillivolts = 3300;
  parts.now = kKnobPushed;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  holdFor(run, kKnobPushed, 1500);
  holdFor(run, kUntouched, kLookMs);
  TEST_ASSERT_FALSE(parts.shown.batteryLow);
  TEST_ASSERT_EQUAL(1, parts.shows);
  TEST_ASSERT_EQUAL(0, parts.batterySamples);

  run.look();
  TEST_ASSERT_TRUE(parts.shown.batteryLow);
  holdFor(run, kUntouched, 2990);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  run.look();
  TEST_ASSERT_TRUE(parts.shown.batteryMark);
}

// The millisecond count wraps round to zero after 49 days, which must not
// bring the battery mark early or keep it away. The meter is woken 5.5 s
// before the wrap, and then 4.5 s before it. The battery is found low a second
// after waking, so the battery mark shows from 4 to 5 s and from 8 to 9 s: the
// wrap comes in the rated ISO's second turn the first time, and in the middle
// of the battery mark's first turn the second time.
void test_the_battery_mark_keeps_its_turns_when_the_millisecond_count_wraps(void) {
  for (uint32_t beforeTheWrap : {5500u, 4500u}) {
    FakeParts parts;
    parts.batteryMillivolts = 3300;
    RunDriver run(parts);
    run.nowMs = 0u - beforeTheWrap;
    run.start(Woke::OtherControl);
    holdFor(run, kUntouched, 1000);
    TEST_ASSERT_TRUE(parts.shown.batteryLow);
    for (int round = 0; round < 2; round++) {
      holdFor(run, kUntouched, 2990);
      TEST_ASSERT_FALSE(parts.shown.batteryMark);
      run.look();
      TEST_ASSERT_TRUE(parts.shown.batteryMark);
      holdFor(run, kUntouched, 990);
      TEST_ASSERT_TRUE(parts.shown.batteryMark);
      run.look();
      TEST_ASSERT_FALSE(parts.shown.batteryMark);
    }
  }
}

// Whether the battery is low is worked out afresh at each waking, and nothing
// of it is stored. A cell at 3.45 V is low, and at 3.55 V is low still, for as
// long as the meter is awake. Woken again at 3.55 V it is not low: it has not
// read under 3.50 V in this waking. The board's memory holds the settings and
// nothing else, since no calibration was set.
void test_whether_the_battery_is_low_is_worked_out_afresh_at_each_waking(void) {
  FakeParts parts;
  parts.batteryMillivolts = 3450;
  RunDriver run(parts);
  powerUp(run);
  openDiagnostics(run);
  click(run);
  click(run);
  TEST_ASSERT_EQUAL_STRING("Battery low", parts.shown.rows[0].name.c_str());
  parts.batteryMillivolts = 3550;
  holdFor(run, kUntouched, 4000);  // long enough to be read again, and for the meter to be stored
  TEST_ASSERT_EQUAL_STRING("Battery low", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("3.55 V", parts.shown.rows[0].value.c_str());

  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 1100);
  openDiagnostics(run);
  click(run);
  click(run);
  TEST_ASSERT_EQUAL_STRING("Battery", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("3.55 V", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL(1, parts.memory.size());
  TEST_ASSERT_EQUAL(1, parts.memory.count(kSettingsName));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_on_the_main_screen_the_knob_changes_the_set_value);
  RUN_TEST(test_switched_on_it_shows_the_switch_on_picture_for_a_second_and_then_the_main_screen);
  RUN_TEST(test_woken_from_sleep_it_never_shows_the_switch_on_picture);
  RUN_TEST(test_of_the_things_that_woke_it_the_meter_goes_by_the_switch_then_the_timer_then_the_button);
  RUN_TEST(test_the_switch_on_pictures_time_does_not_count_towards_sleeping);
  RUN_TEST(test_a_turn_while_the_switch_on_picture_shows_ends_it_and_changes_the_set_value);
  RUN_TEST(test_a_click_or_the_settings_button_while_the_switch_on_picture_shows_ends_it_and_acts);
  RUN_TEST(test_the_reading_button_while_the_switch_on_picture_shows_ends_it_and_takes_the_reading);
  RUN_TEST(test_a_control_pressed_as_the_meter_is_switched_on_does_not_end_the_switch_on_picture);
  RUN_TEST(test_a_click_moves_the_knob_on_and_the_settings_button_opens_and_leaves_the_settings);
  RUN_TEST(test_the_settings_button_opens_the_settings_from_the_main_screen);
  RUN_TEST(test_in_the_settings_each_press_of_the_settings_button_goes_back_one_level);
  RUN_TEST(test_from_a_custom_films_numbers_each_press_of_the_settings_button_goes_back_one_level);
  RUN_TEST(test_a_long_press_of_the_knob_is_one_click_on_the_main_screen_and_in_the_settings);
  RUN_TEST(test_a_press_of_the_knob_that_outlasts_the_time_to_sleep_is_still_a_click);
  RUN_TEST(test_the_reading_button_takes_a_reading_which_shows_dots_until_the_sensor_has_rested);
  RUN_TEST(test_a_reading_in_the_dark_goes_through_seven_sensitivities_in_two_and_a_half_seconds);
  RUN_TEST(test_a_light_too_dark_to_read_says_so_once_the_most_sensitive_setting_has_been_tried);
  RUN_TEST(test_a_light_too_bright_to_count_says_so_once_the_least_sensitive_setting_has_been_tried);
  RUN_TEST(test_a_light_is_read_up_to_100_000_lux_and_past_it_is_too_bright_though_the_sensor_is_not_full);
  RUN_TEST(test_a_light_that_never_steadies_says_unsteady_after_fourteen_counts);
  RUN_TEST(test_whatever_became_of_a_reading_the_meter_wakes_from_sleep_with_none);
  RUN_TEST(test_a_sensor_that_stops_answering_while_a_reading_is_taken_says_no_sensor);
  RUN_TEST(test_a_sensor_that_takes_its_sensitivity_and_does_not_answer_the_read_gives_no_reading);
  RUN_TEST(test_a_sensor_that_does_not_take_its_sensitivity_says_no_sensor);
  RUN_TEST(test_the_controls_do_nothing_while_a_reading_is_taken_and_turns_made_then_are_dropped);
  RUN_TEST(test_a_reading_puts_the_knob_back_on_the_set_value);
  RUN_TEST(test_a_push_of_the_knob_that_began_before_a_reading_was_over_does_nothing);
  RUN_TEST(test_the_settings_button_does_nothing_while_a_reading_is_taken);
  RUN_TEST(test_a_reading_that_fails_puts_the_knob_back_on_the_set_value_too);
  RUN_TEST(test_a_reading_taken_in_the_settings_leaves_them_open_on_the_same_row);
  RUN_TEST(test_without_a_sensor_it_says_so_until_the_next_reading);
  RUN_TEST(test_a_change_is_stored_3_seconds_after_the_last_touch);
  RUN_TEST(test_it_sleeps_after_60_seconds_untouched);
  RUN_TEST(test_before_it_sleeps_it_shows_a_dark_screen_that_says_asleep_or_switched_off);
  RUN_TEST(test_the_sensor_is_shut_down_once_before_each_sleep);
  RUN_TEST(test_a_sensor_that_does_not_take_its_shut_down_does_not_keep_the_meter_awake);
  RUN_TEST(test_with_calibration_open_it_sleeps_after_5_minutes_untouched);
  RUN_TEST(test_with_calibration_highlighted_but_not_open_it_sleeps_after_60_seconds);
  RUN_TEST(test_it_sleeps_on_time_when_the_millisecond_count_wraps);
  RUN_TEST(test_set_never_to_sleep_it_stays_awake_and_still_stores);
  RUN_TEST(test_the_time_a_reading_takes_does_not_count_towards_sleeping);
  RUN_TEST(test_it_is_stored_before_it_sleeps_and_not_written_when_nothing_has_changed);
  RUN_TEST(test_it_wakes_with_its_settings_as_they_were_on_the_main_screen_and_with_no_result);
  RUN_TEST(test_it_wakes_with_the_knob_on_the_set_value);
  RUN_TEST(test_with_a_camera_locked_a_reading_and_a_wake_leave_the_knob_on_compensation);
  RUN_TEST(test_the_reading_button_wakes_it_and_takes_a_reading_in_the_same_press);
  RUN_TEST(test_the_knob_wakes_it_and_changes_nothing);
  RUN_TEST(test_a_control_stuck_as_the_meter_wakes_is_waited_for_only_2_seconds);
  RUN_TEST(test_the_settings_button_pressed_as_the_meter_wakes_does_nothing_until_it_is_let_go);
  RUN_TEST(test_the_settings_button_kept_pressed_does_not_keep_the_meter_awake);
  RUN_TEST(test_a_control_closed_as_it_sleeps_is_left_out_of_those_that_may_wake_it);
  RUN_TEST(test_with_every_control_closed_it_wakes_in_10_seconds_and_sleeps_again_at_once);
  RUN_TEST(test_switched_off_it_stores_what_has_changed_and_sleeps_so_that_only_the_switch_wakes_it);
  RUN_TEST(test_started_while_switched_off_it_is_off_at_once_and_lights_nothing);
  RUN_TEST(test_on_the_diagnostics_screen_each_control_shows_as_it_is);
  RUN_TEST(test_on_the_diagnostics_screen_no_control_changes_anything_of_the_meters);
  RUN_TEST(test_on_the_diagnostics_screen_the_settings_button_is_shown_and_leaves);
  RUN_TEST(test_the_reading_button_pressed_as_the_diagnostics_screen_is_left_or_opened_takes_no_reading);
  RUN_TEST(test_on_the_diagnostics_screen_the_light_is_read_again_a_second_after_each_reading);
  RUN_TEST(test_on_the_diagnostics_screen_a_click_turns_to_the_sensors_page_with_its_own_figures);
  RUN_TEST(test_on_the_sensors_page_a_turn_holds_the_sensor_at_each_sensitivity_and_shows_its_counts);
  RUN_TEST(test_on_the_sensors_page_a_turn_gives_up_the_reading_under_way_and_begins_one_as_chosen);
  RUN_TEST(test_a_held_sensitivity_never_reaches_a_reading_of_the_meters_own_and_is_not_kept);
  RUN_TEST(test_no_page_but_the_sensors_shows_a_light_read_at_a_held_sensitivity);
  RUN_TEST(test_on_the_sensors_page_a_sensor_that_does_not_answer_for_its_white_counts_is_said_to_be_missing);
  RUN_TEST(test_on_the_diagnostics_screen_a_full_sensor_is_too_bright_and_a_changing_light_unsteady);
  RUN_TEST(test_on_the_diagnostics_screen_a_missing_sensor_is_said_for_as_long_as_it_shows);
  RUN_TEST(test_leaving_the_diagnostics_screen_stops_its_readings_and_leaves_the_held_reading);
  RUN_TEST(test_on_the_diagnostics_screen_it_sleeps_after_5_minutes_untouched);
  RUN_TEST(test_the_diagnostics_screen_says_what_the_run_was_told_woke_the_meter);
  RUN_TEST(test_switched_off_on_the_diagnostics_screen_it_is_off_at_once);
  RUN_TEST(test_a_calibration_is_stored_under_its_own_name_when_it_is_set_and_wakes_as_it_was);
  RUN_TEST(test_a_click_and_a_turn_on_a_locked_calibration_change_nothing_and_store_nothing);
  RUN_TEST(test_the_calibration_lock_is_not_stored_and_is_on_again_at_each_waking_and_switch_on);
  RUN_TEST(test_on_what_a_firmware_of_another_layout_stored_it_starts_as_new_and_keeps_its_calibration);
  RUN_TEST(test_a_damaged_settings_block_gives_new_settings_and_leaves_the_calibration);
  RUN_TEST(test_a_damaged_calibration_is_no_calibration_and_leaves_the_settings);
  RUN_TEST(test_a_store_that_fails_is_tried_again_10_seconds_later);
  RUN_TEST(test_a_store_that_goes_on_failing_is_tried_after_10_seconds_then_20_then_40);
  RUN_TEST(test_the_wait_between_tries_stops_doubling_at_30_days);
  RUN_TEST(test_a_touch_while_a_failed_store_waits_does_not_bring_the_next_try_forward);
  RUN_TEST(test_a_meter_whose_store_has_not_worked_tries_once_more_as_it_sleeps_and_sleeps);
  RUN_TEST(test_switched_off_with_a_store_that_has_not_worked_it_tries_once_more_and_is_off);
  RUN_TEST(test_one_block_that_fails_is_tried_again_and_the_other_is_stored_once);
  RUN_TEST(test_the_diagnostics_screen_says_that_the_last_store_failed_until_one_works);
  RUN_TEST(test_a_meter_whose_memory_could_not_be_opened_starts_as_new_and_says_its_store_failed);
  RUN_TEST(test_when_the_controls_cannot_be_armed_the_timer_is_armed_in_their_place);
  RUN_TEST(test_a_timed_wake_with_no_control_closed_sleeps_again_at_once_and_stores_nothing);
  RUN_TEST(test_when_the_timer_cannot_be_armed_it_sleeps_on_the_power_switch_alone);
  RUN_TEST(test_when_the_power_switch_cannot_be_armed_the_timer_is_armed_beside_the_controls);
  RUN_TEST(test_switched_off_when_the_power_switch_cannot_be_armed_the_timer_is_armed_in_its_place);
  RUN_TEST(test_whatever_cannot_be_armed_the_meter_sleeps_on_what_can_and_restarts_with_nothing);
  RUN_TEST(test_the_battery_is_read_each_second_from_a_second_after_starting_and_never_during_a_reading);
  RUN_TEST(test_the_battery_is_not_read_while_the_diagnostics_screen_reads_the_light);
  RUN_TEST(test_the_batterys_page_shows_what_the_parts_report_and_is_shown_again_when_that_changes);
  RUN_TEST(test_a_low_battery_puts_the_battery_mark_in_the_rated_isos_place_for_the_last_second_of_every_four);
  RUN_TEST(test_with_a_battery_that_is_not_low_the_main_screen_is_never_shown_again_by_the_clock);
  RUN_TEST(test_with_a_low_battery_the_meter_still_sleeps_60_seconds_after_the_last_touch);
  RUN_TEST(test_the_battery_mark_never_comes_while_the_knob_is_on_the_rated_iso);
  RUN_TEST(test_a_low_batterys_round_starts_again_whenever_the_meter_shows_a_screen);
  RUN_TEST(test_no_battery_mark_comes_while_a_reading_is_taken);
  RUN_TEST(test_a_low_battery_leaves_the_switch_on_picture_its_second);
  RUN_TEST(test_no_battery_mark_comes_while_the_controls_settle_after_a_wake);
  RUN_TEST(test_the_battery_mark_keeps_its_turns_when_the_millisecond_count_wraps);
  RUN_TEST(test_whether_the_battery_is_low_is_worked_out_afresh_at_each_waking);
  RUN_TEST(test_when_nothing_can_be_armed_it_restarts_and_does_not_sleep);
  RUN_TEST(test_an_answer_of_armed_for_a_way_that_was_not_asked_for_is_no_refusal);
  RUN_TEST(test_an_answer_of_armed_for_a_way_that_was_not_asked_for_is_nothing_to_sleep_on);
  return UNITY_END();
}
