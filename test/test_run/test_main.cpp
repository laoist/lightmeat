#include <unity.h>

#include "fake_parts.h"
#include "run.h"

// The meter run from waking to sleeping, with stand-ins for the real parts
// (docs/spec-v1.md, "Reading", "Screen and controls" and "Power and memory").

void setUp(void) {}
void tearDown(void) {}

namespace {

const ControlStates kUntouched = {false, false, false, false, 0, false, false};
const ControlStates kReadingButtonDown = {true, false, false, false, 0, false, false};
const ControlStates kKnobPushed = {false, true, false, false, 0, false, false};
const ControlStates kBothPressed = {true, true, false, false, 0, false, false};
const ControlStates kSettingsButtonDown = {false, false, false, false, 0, true, false};

// Holds the controls in one state from `fromMs` to `toMs`, looked at every
// 10 ms as the loop would.
void holdFor(Run& run, FakeParts& parts, const ControlStates& states, uint32_t fromMs,
             uint32_t toMs) {
  parts.now = states;
  // Counted by time gone, so that it can cross the millisecond count's wrap.
  for (uint32_t gone = 0; gone <= toMs - fromMs && !parts.asleep; gone += 10) run.step(fromMs + gone);
}

void turn(Run& run, FakeParts& parts, int clicks, uint32_t ms) {
  parts.now = kUntouched;
  parts.now.knobClicks = clicks;
  run.step(ms);
}

// A click of the knob: pushed for 100 ms from `ms`, then let go for 100 ms.
void click(Run& run, FakeParts& parts, uint32_t ms) {
  holdFor(run, parts, kKnobPushed, ms, ms + 100);
  holdFor(run, parts, kUntouched, ms + 110, ms + 200);
}

// A press of the settings button: pressed for 100 ms from `ms`, then let go
// for 100 ms.
void pressSettingsButton(Run& run, FakeParts& parts, uint32_t ms) {
  holdFor(run, parts, kSettingsButtonDown, ms, ms + 100);
  holdFor(run, parts, kUntouched, ms + 110, ms + 200);
}

// The same controls, with the power switch at off.
ControlStates switchedOff(ControlStates states) {
  states.switchedOff = true;
  return states;
}

// Wakes a sleeping meter. Waking restarts the board, so it is a new Run on the
// same parts.
Run wake(FakeParts& parts, Woke woke, uint32_t ms) {
  parts.asleep = false;
  Run run(parts);
  run.start(woke, ms);
  return run;
}

// Powers the meter up a second before time 0, switched on, so that the
// switch-on picture is over at 0 and the main screen shows, and leaves it
// untouched to time 100. The second runs across the millisecond count's wrap.
void powerUp(Run& run, FakeParts& parts) {
  const uint32_t aSecondBefore = 0u - 1000u;
  run.start(Woke::PowerUp, aSecondBefore);
  holdFor(run, parts, kUntouched, aSecondBefore + 10, 100);
}

}  // namespace

// A new meter is at f/8, and the apertures go in thirds of a stop: f/9 is next.
void test_on_the_main_screen_the_knob_changes_the_set_value(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());

  turn(run, parts, 1, 200);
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
    Run run(parts);
    run.start(woke, 0);
    TEST_ASSERT_TRUE(parts.shown.mark);
    TEST_ASSERT_EQUAL_STRING("lightmeat", parts.shown.large.c_str());
    TEST_ASSERT_EQUAL_STRING("1234abc+", parts.shown.topRight.c_str());
    TEST_ASSERT_EQUAL_STRING("", parts.shown.topLeft.c_str());

    holdFor(run, parts, kUntouched, 10, 990);
    TEST_ASSERT_TRUE(parts.shown.mark);
    run.step(1000);
    TEST_ASSERT_FALSE(parts.shown.mark);
    TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
    TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
  }
}

// Waking never shows it. Woken by the knob, or by the timer with nothing stuck,
// the meter shows its main screen at once; woken by the reading button, the
// reading it is taking.
void test_woken_from_sleep_it_never_shows_the_switch_on_picture(void) {
  for (Woke woke : {Woke::OtherControl, Woke::Timer, Woke::ReadingButton}) {
    FakeParts parts;
    parts.sensorBusy = true;
    Run run(parts);
    run.start(woke, 0);
    TEST_ASSERT_FALSE(parts.shown.mark);
    TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
    TEST_ASSERT_EQUAL_STRING(woke == Woke::ReadingButton ? "..." : "--", parts.shown.large.c_str());
  }
}

// The picture's second does not count towards sleeping: switched on at 0 and
// left alone, the meter is awake until 61 s.
void test_the_switch_on_pictures_time_does_not_count_towards_sleeping(void) {
  FakeParts parts;
  Run run(parts);
  run.start(Woke::PowerSwitch, 0);
  holdFor(run, parts, kUntouched, 10, 60990);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, parts, kUntouched, 61000, 61010);
  TEST_ASSERT_TRUE(parts.asleep);
}

// A control used while the picture shows ends it and does what it does on the
// main screen, so the picture never costs a turn or a press. A new meter is at
// f/8, and f/9 is the next aperture. The turn is a touch like any other: made
// at 0.3 s, the meter is awake until 60.3 s, and nothing happens at 1 s, when
// the picture would have ended by itself.
void test_a_turn_while_the_switch_on_picture_shows_ends_it_and_changes_the_set_value(void) {
  FakeParts parts;
  Run run(parts);
  run.start(Woke::PowerSwitch, 0);
  holdFor(run, parts, kUntouched, 10, 290);
  TEST_ASSERT_TRUE(parts.shown.mark);

  turn(run, parts, 1, 300);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());

  holdFor(run, parts, kUntouched, 310, 60290);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, parts, kUntouched, 60300, 60310);
  TEST_ASSERT_TRUE(parts.asleep);
}

// A click of the knob and a press of the settings button do the same. The
// click moves the knob on to the compensation, which then shows even at zero,
// and the settings button opens the settings.
void test_a_click_or_the_settings_button_while_the_switch_on_picture_shows_ends_it_and_acts(void) {
  FakeParts parts;
  Run run(parts);
  run.start(Woke::PowerSwitch, 0);
  holdFor(run, parts, kUntouched, 10, 290);
  holdFor(run, parts, kKnobPushed, 300, 400);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);

  FakeParts other;
  Run second(other);
  second.start(Woke::PowerSwitch, 0);
  holdFor(second, other, kUntouched, 10, 290);
  holdFor(second, other, kSettingsButtonDown, 300, 400);
  TEST_ASSERT_FALSE(other.shown.mark);
  TEST_ASSERT_EQUAL_STRING("Settings", other.shown.topLeft.c_str());
}

// A press of the reading button while the picture shows ends it and takes the
// reading: the picture never costs a reading. Sunny 16: 1884.5 lux on the
// sensor is EV 15, and ISO 100 film at f/8, where a new meter is, wants 1/500.
// The reading is over at 0.4 s and the meter left alone from then, so it is
// awake until 60.4 s, and nothing happens at 1 s, when the picture would have
// ended by itself.
void test_the_reading_button_while_the_switch_on_picture_shows_ends_it_and_takes_the_reading(void) {
  FakeParts parts;
  parts.lux = 1884.5f;
  parts.sensorBusy = true;
  Run run(parts);
  run.start(Woke::PowerSwitch, 0);
  holdFor(run, parts, kUntouched, 10, 290);
  TEST_ASSERT_TRUE(parts.shown.mark);

  holdFor(run, parts, kReadingButtonDown, 300, 390);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());

  parts.sensorBusy = false;
  holdFor(run, parts, kUntouched, 400, 60390);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, parts, kUntouched, 60400, 60410);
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
  Run run(parts);
  run.start(Woke::PowerSwitch, 0);
  holdFor(run, parts, kReadingButtonDown, 10, 500);
  holdFor(run, parts, stuckAndTurned, 510, 510);
  holdFor(run, parts, kReadingButtonDown, 520, 990);
  TEST_ASSERT_TRUE(parts.shown.mark);

  holdFor(run, parts, kReadingButtonDown, 1000, 1500);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  holdFor(run, parts, kUntouched, 1510, 1600);
  holdFor(run, parts, kReadingButtonDown, 1610, 1700);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
}

// A click moves the knob on to the compensation, which then shows even at
// zero. The settings button opens the settings, and a second press leaves them.
void test_a_click_moves_the_knob_on_and_the_settings_button_opens_and_leaves_the_settings(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);

  holdFor(run, parts, kKnobPushed, 300, 400);
  holdFor(run, parts, kUntouched, 410, 500);
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);

  pressSettingsButton(run, parts, 600);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());

  // The reading button takes a reading there too.
  holdFor(run, parts, kReadingButtonDown, 1510, 1600);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  holdFor(run, parts, kUntouched, 1610, 1700);

  pressSettingsButton(run, parts, 1800);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// On the main screen the settings button opens the settings, on their first
// row: the film, which on a new meter is Acros II. It does that at the press,
// and nothing more however long it is kept pressed.
void test_the_settings_button_opens_the_settings_from_the_main_screen(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  holdFor(run, parts, kSettingsButtonDown, 200, 300);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Film", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Acros II", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);
  TEST_ASSERT_EQUAL(0, parts.shown.highlightedRow);

  holdFor(run, parts, kSettingsButtonDown, 310, 5000);
  holdFor(run, parts, kUntouched, 5010, 5100);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
}

// In the settings each press of the button goes back one level. From the list
// of films it goes back to the settings and loads nothing: the highlight was
// on CHS 100 II, the film after Acros II, and Acros II is still loaded. From an
// open row it goes back to the list: calibration is two rows back from the
// first, and a click opens it. From the list it goes back to the main screen.
void test_in_the_settings_each_press_of_the_settings_button_goes_back_one_level(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  pressSettingsButton(run, parts, 200);
  click(run, parts, 500);
  turn(run, parts, 1, 800);
  TEST_ASSERT_EQUAL_STRING("Film", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("CHS 100 II", parts.shown.rows[parts.shown.highlightedRow].name.c_str());

  pressSettingsButton(run, parts, 900);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Film", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Acros II", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);
  TEST_ASSERT_EQUAL(0, parts.shown.highlightedRow);

  turn(run, parts, -2, 1200);
  click(run, parts, 1300);
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);

  pressSettingsButton(run, parts, 1600);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);

  pressSettingsButton(run, parts, 1900);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.topRight.c_str());
}

// The custom films are two levels further in than the settings: the list of
// them, and then one custom film's three numbers. Each press of the settings
// button goes back one level from there too. The custom films are the fourth
// row of the settings. A click opens the list on Custom 1, and a click on
// Custom 2, the next, opens its numbers with the knob on the box speed, which
// starts at 100: six thirds of a stop on is 400.
//
// In a custom film's numbers a click moves the knob on to the next of them,
// once, however long it lasts, and a reading leaves them as they were, with
// "..." at the right of the top line meanwhile.
void test_from_a_custom_films_numbers_each_press_of_the_settings_button_goes_back_one_level(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  pressSettingsButton(run, parts, 200);
  turn(run, parts, 5, 500);
  TEST_ASSERT_EQUAL_STRING("Custom films", parts.shown.rows[1].name.c_str());
  click(run, parts, 600);
  TEST_ASSERT_EQUAL_STRING("Custom", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Custom 1", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  turn(run, parts, 1, 900);
  click(run, parts, 1000);
  TEST_ASSERT_EQUAL_STRING("Custom 2", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Box speed", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(0, parts.shown.highlightedRow);
  turn(run, parts, 6, 1300);
  TEST_ASSERT_EQUAL_STRING("400", parts.shown.rows[0].value.c_str());

  holdFor(run, parts, kKnobPushed, 1400, 4400);
  TEST_ASSERT_EQUAL(1, parts.shown.highlightedRow);
  holdFor(run, parts, kUntouched, 4410, 4500);
  TEST_ASSERT_EQUAL_STRING("Threshold", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL(1, parts.shown.highlightedRow);

  parts.lux = 1884.5f;
  parts.sensorBusy = true;
  holdFor(run, parts, kReadingButtonDown, 4600, 4700);
  holdFor(run, parts, kUntouched, 4710, 4800);
  TEST_ASSERT_EQUAL_STRING("Custom 2", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topRight.c_str());
  parts.sensorBusy = false;
  holdFor(run, parts, kUntouched, 4810, 4900);
  TEST_ASSERT_EQUAL_STRING("Custom 2", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", parts.shown.topRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(1, parts.shown.highlightedRow);

  pressSettingsButton(run, parts, 5000);
  TEST_ASSERT_EQUAL_STRING("Custom", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Custom 2", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("400", parts.shown.rows[parts.shown.highlightedRow].value.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);

  pressSettingsButton(run, parts, 5300);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Custom films", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);
  TEST_ASSERT_EQUAL(1, parts.shown.highlightedRow);

  pressSettingsButton(run, parts, 5600);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.topRight.c_str());
}

// A press of the knob is a click however long it lasts, and it counts as the
// knob is pressed. Kept pressed for 3 seconds on the main screen, it has moved
// the knob on to compensation, which then shows even at zero, and it does
// nothing more: the settings stay shut. Kept pressed for 3 seconds on the lock,
// which is the third row of the settings, it has flipped the lock once.
void test_a_long_press_of_the_knob_is_one_click_on_the_main_screen_and_in_the_settings(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);

  holdFor(run, parts, kKnobPushed, 200, 3200);
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
  holdFor(run, parts, kUntouched, 3210, 3300);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);

  pressSettingsButton(run, parts, 3400);
  turn(run, parts, 2, 3700);
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("off", parts.shown.rows[1].value.c_str());
  holdFor(run, parts, kKnobPushed, 3800, 6800);
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[1].value.c_str());
  holdFor(run, parts, kUntouched, 6810, 6900);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[1].value.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);
}

// So a press that outlasts the 60 seconds before the meter sleeps is a click
// all the same. The lock is the third row of the settings. The knob is pushed
// on it at 0.6 s and never let go: the meter is asleep by 61 s, and wakes with
// the camera locked, which puts the knob on compensation.
void test_a_press_of_the_knob_that_outlasts_the_time_to_sleep_is_still_a_click(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  pressSettingsButton(run, parts, 200);
  turn(run, parts, 2, 500);
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[1].name.c_str());

  holdFor(run, parts, kKnobPushed, 600, 61000);
  TEST_ASSERT_TRUE(parts.asleep);

  wake(parts, Woke::OtherControl, 70000);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
}

// Sunny 16: 1884.5 lux on the sensor is EV 15, and ISO 100 film at f/16 wants
// 1/125. Until the sensor has it, the result shows "...".
void test_the_reading_button_takes_a_reading_which_shows_dots_until_it_is_ready(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  turn(run, parts, 6, 200);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());

  parts.lux = 1884.5f;
  parts.sensorBusy = true;
  holdFor(run, parts, kReadingButtonDown, 300, 400);
  holdFor(run, parts, kUntouched, 410, 3000);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL_STRING("f/16", parts.shown.middleLeft.c_str());

  parts.sensorBusy = false;
  run.step(3010);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
}

// The board waits on its sensor and counts the knob's clicks meanwhile. A click
// of the push is missed then, so the turns are dropped too.
void test_the_controls_do_nothing_while_a_reading_is_taken_and_turns_made_then_are_dropped(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  parts.lux = 1884.5f;
  parts.sensorBusy = true;
  holdFor(run, parts, kReadingButtonDown, 200, 300);

  turn(run, parts, 3, 400);
  holdFor(run, parts, kKnobPushed, 500, 1400);
  holdFor(run, parts, kUntouched, 1410, 1500);
  holdFor(run, parts, kReadingButtonDown, 1510, 1600);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());

  // Two more clicks, not looked at until the sensor is done.
  parts.now = kUntouched;
  parts.now.knobClicks = 2;
  parts.sensorBusy = false;
  run.step(1700);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  // Afterwards the knob counts again.
  holdFor(run, parts, kUntouched, 1710, 1800);
  turn(run, parts, 1, 1900);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
}

// Two clicks put the knob on the camera. The press that takes a reading puts
// it back on the set value, so the turn after a reading changes that and the
// camera stays. A new meter is at f/8 on camera 1, and f/9 is the next aperture.
void test_a_reading_puts_the_knob_back_on_the_set_value(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  click(run, parts, 200);
  click(run, parts, 500);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);

  parts.sensorBusy = true;
  holdFor(run, parts, kReadingButtonDown, 800, 900);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);
  parts.sensorBusy = false;
  holdFor(run, parts, kUntouched, 910, 1000);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);

  turn(run, parts, 1, 1100);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// A push of the knob that began before a reading was over does nothing once
// it is: a click then would move the knob off the set value again. On the
// compensation the screen would show "0.0", and the highlight would be there.
void test_a_push_of_the_knob_that_began_before_a_reading_was_over_does_nothing(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);

  // Pushed before the reading button, and both let go while the reading is taken.
  parts.sensorBusy = true;
  holdFor(run, parts, kKnobPushed, 200, 250);
  holdFor(run, parts, kBothPressed, 260, 400);
  holdFor(run, parts, kUntouched, 410, 500);
  parts.sensorBusy = false;
  holdFor(run, parts, kUntouched, 510, 1000);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);
  TEST_ASSERT_EQUAL_STRING("", parts.shown.middleRight.c_str());

  // Pushed while the reading is taken, and let go after it.
  parts.sensorBusy = true;
  holdFor(run, parts, kReadingButtonDown, 1100, 1200);
  holdFor(run, parts, kKnobPushed, 1210, 1300);
  parts.sensorBusy = false;
  holdFor(run, parts, kKnobPushed, 1310, 1400);
  holdFor(run, parts, kUntouched, 1410, 1500);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);

  // Kept pushed from before the reading until long after it.
  holdFor(run, parts, kKnobPushed, 1600, 1650);
  holdFor(run, parts, kBothPressed, 1660, 1800);
  holdFor(run, parts, kKnobPushed, 1810, 5000);
  holdFor(run, parts, kUntouched, 5010, 5100);
  TEST_ASSERT_EQUAL(3, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);

  // Once it has been let go, the next click counts.
  click(run, parts, 5200);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
}

// While a reading is taken the settings button does nothing, like the other
// controls. A press of it that began before the reading was over does nothing
// either, however long it lasts. The next press counts.
void test_the_settings_button_does_nothing_while_a_reading_is_taken(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);

  // Pressed and let go while the reading is taken.
  parts.sensorBusy = true;
  holdFor(run, parts, kReadingButtonDown, 200, 300);
  holdFor(run, parts, kSettingsButtonDown, 310, 500);
  holdFor(run, parts, kUntouched, 510, 600);
  parts.sensorBusy = false;
  holdFor(run, parts, kUntouched, 610, 1000);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  // Pressed while the reading is taken, and kept pressed until long after it.
  parts.sensorBusy = true;
  holdFor(run, parts, kReadingButtonDown, 1100, 1200);
  holdFor(run, parts, kSettingsButtonDown, 1210, 1300);
  parts.sensorBusy = false;
  holdFor(run, parts, kSettingsButtonDown, 1310, 5000);
  holdFor(run, parts, kUntouched, 5010, 5100);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  // Once it has been let go, the next press counts.
  pressSettingsButton(run, parts, 5200);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
}

// A reading that fails puts the knob back all the same: it was the press that
// did it. With no sensor the reading is over after 1.5 seconds.
void test_a_reading_that_fails_puts_the_knob_back_on_the_set_value_too(void) {
  FakeParts parts;
  parts.sensor = false;
  Run run(parts);
  powerUp(run, parts);
  click(run, parts, 200);
  click(run, parts, 500);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);

  holdFor(run, parts, kReadingButtonDown, 800, 900);
  holdFor(run, parts, kUntouched, 910, 2400);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
  turn(run, parts, 1, 2500);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// Calibrating needs readings, so a reading taken in the settings leaves them
// as they were: here on calibration, with its row open. Calibration is two
// rows back from the first row, past the commit, and a click opens it. Open,
// it shows the EV of the held reading at the right of the top line. 1884.5 lux is EV
// 15, and three clicks of the knob on calibration are three tenths of a stop.
//
// The knob was on the camera when the settings were opened. The reading put it
// back on the set value all the same, which shows once the settings are left:
// a new meter is at f/8 on camera 1, and f/9 is the next aperture.
void test_a_reading_taken_in_the_settings_leaves_them_open_on_the_same_row(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  click(run, parts, 200);
  click(run, parts, 500);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);
  pressSettingsButton(run, parts, 800);
  turn(run, parts, -2, 1800);
  click(run, parts, 2100);
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);

  parts.lux = 1884.5f;
  holdFor(run, parts, kReadingButtonDown, 2700, 2800);
  holdFor(run, parts, kUntouched, 2810, 2900);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Sleep", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 15.0", parts.shown.topRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(1, parts.shown.highlightedRow);

  turn(run, parts, 3, 3000);
  TEST_ASSERT_EQUAL_STRING("EV 15.3", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", parts.shown.rows[1].value.c_str());

  pressSettingsButton(run, parts, 3100);  // back to the list
  pressSettingsButton(run, parts, 3400);  // and to the main screen
  turn(run, parts, 1, 4100);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// With no sensor the reading fails: "no sensor" for 1.5 seconds, and no result.
void test_without_a_sensor_it_says_so_for_a_second_and_a_half(void) {
  FakeParts parts;
  parts.sensor = false;
  // Woken by the reading button, so the reading begins at 1000 exactly.
  Run run = wake(parts, Woke::ReadingButton, 1000);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());

  holdFor(run, parts, kUntouched, 1010, 2490);
  TEST_ASSERT_EQUAL_STRING("no sensor", parts.shown.large.c_str());
  run.step(2500);
  TEST_ASSERT_EQUAL_STRING("--", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);
}

// Storing wears the board's memory a little, so it waits until the knob has
// been left alone for 3 seconds, and happens once.
void test_a_change_is_stored_3_seconds_after_the_last_touch(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  holdFor(run, parts, kUntouched, 110, 5000);
  TEST_ASSERT_EQUAL(0, parts.writes);  // nothing to store

  turn(run, parts, 1, 6000);
  turn(run, parts, 1, 7000);
  holdFor(run, parts, kUntouched, 7010, 9990);
  TEST_ASSERT_EQUAL(0, parts.writes);
  holdFor(run, parts, kUntouched, 10000, 10010);
  TEST_ASSERT_EQUAL(1, parts.writes);
  holdFor(run, parts, kUntouched, 10020, 20000);
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// Last touched at 1 s, it is awake until 61 s.
void test_it_sleeps_after_60_seconds_untouched(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  turn(run, parts, 1, 1000);
  holdFor(run, parts, kUntouched, 1010, 60990);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, parts, kUntouched, 61000, 61010);
  TEST_ASSERT_TRUE(parts.asleep);
}

// Calibrating means reading a phone as well, which takes longer than a minute,
// so with calibration open the meter stays awake for 5 minutes. Calibration is
// two rows back from the first row of the settings, and a click opens it. Last
// touched at 3 s, it is awake until 303 s.
void test_with_calibration_open_it_sleeps_after_5_minutes_untouched(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  pressSettingsButton(run, parts, 200);
  turn(run, parts, -2, 1200);
  click(run, parts, 1500);
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::RowValue);
  turn(run, parts, 1, 3000);

  holdFor(run, parts, kUntouched, 3010, 302990);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, parts, kUntouched, 303000, 303010);
  TEST_ASSERT_TRUE(parts.asleep);
}

// The 5 minutes are for a calibration that is open. With the highlight only
// on its row the meter sleeps after 60 seconds, as anywhere else. Last touched
// at 1.2 s, it is awake until 61.2 s.
void test_with_calibration_highlighted_but_not_open_it_sleeps_after_60_seconds(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  pressSettingsButton(run, parts, 200);
  turn(run, parts, -2, 1200);
  TEST_ASSERT_EQUAL_STRING("Calibrate", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::Row);

  holdFor(run, parts, kUntouched, 1210, 61190);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, parts, kUntouched, 61200, 61210);
  TEST_ASSERT_TRUE(parts.asleep);
}

// The millisecond count wraps round to zero after 49 days (at 4294967296),
// which must not keep the meter awake or put it to sleep early.
void test_it_sleeps_on_time_when_the_millisecond_count_wraps(void) {
  FakeParts parts;
  Run run(parts);
  run.start(Woke::PowerUp, 4294959000u);
  holdFor(run, parts, kUntouched, 4294959010u, 4294959100u);
  turn(run, parts, 1, 4294960000u);

  holdFor(run, parts, kUntouched, 4294960010u, 50000);  // 57 s across the wrap
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, parts, kUntouched, 50010, 55000);  // 62 s across the wrap
  TEST_ASSERT_TRUE(parts.asleep);
}

// Set never to sleep, it still stores what changed: a flat battery must not
// lose it. Sleep is the seventh row of the settings, after the film, which
// value is set, the lock, the fastest speed, the aperture and the custom
// films, and a click flips it.
void test_set_never_to_sleep_it_stays_awake_and_still_stores(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  pressSettingsButton(run, parts, 200);
  turn(run, parts, 6, 1200);
  TEST_ASSERT_EQUAL_STRING("Sleep", parts.shown.rows[1].name.c_str());
  click(run, parts, 1500);
  TEST_ASSERT_EQUAL_STRING("never", parts.shown.rows[1].value.c_str());

  holdFor(run, parts, kUntouched, 1710, 90000);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// A reading in the dark takes seconds. They do not count towards sleeping.
void test_the_time_a_reading_takes_does_not_count_towards_sleeping(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  parts.sensorBusy = true;
  holdFor(run, parts, kReadingButtonDown, 200, 300);
  holdFor(run, parts, kUntouched, 310, 4990);
  parts.sensorBusy = false;
  run.step(5000);

  holdFor(run, parts, kUntouched, 5010, 64990);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, parts, kUntouched, 65000, 65010);
  TEST_ASSERT_TRUE(parts.asleep);
}

// A meter that has never stored anything has a new meter to store, and nobody
// has touched it to set the 3 seconds going. After that there is nothing new.
void test_it_is_stored_before_it_sleeps_and_not_written_when_nothing_has_changed(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  holdFor(run, parts, kUntouched, 110, 61000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writes);

  Run woken = wake(parts, Woke::OtherControl, 70000);
  holdFor(woken, parts, kUntouched, 70010, 131000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// EV 15 at ISO 100 and f/16 is 1/128. With +1.3 stops of compensation that is
// 1/51, and the nearest shutter speed, 1/60, leaves a third of a stop owing.
// It went to sleep with the knob on the compensation, and wakes with it on the
// set value.
void test_it_wakes_as_it_was_on_the_main_screen(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  turn(run, parts, 6, 200);
  parts.lux = 1884.5f;
  holdFor(run, parts, kReadingButtonDown, 300, 400);
  holdFor(run, parts, kKnobPushed, 500, 600);
  holdFor(run, parts, kUntouched, 610, 700);
  turn(run, parts, 4, 800);
  ScreenText before = parts.shown;
  TEST_ASSERT_EQUAL_STRING("+1.3", before.middleRight.c_str());
  TEST_ASSERT_EQUAL_STRING("1/60", before.large.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", before.leftover.c_str());

  holdFor(run, parts, kSettingsButtonDown, 900, 1000);  // asleep in the settings
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  holdFor(run, parts, kUntouched, 1010, 62000);
  TEST_ASSERT_TRUE(parts.asleep);

  wake(parts, Woke::OtherControl, 80000);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("f/16", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+1.3", parts.shown.middleRight.c_str());
  TEST_ASSERT_EQUAL_STRING("1/60", parts.shown.large.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", parts.shown.leftover.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);
}

// Three clicks put the knob on the rated ISO, and the meter is left to sleep.
// It wakes with the knob on the set value, so the first turn changes that and
// not the rated ISO. A new meter is at f/8 and ISO 100; f/9 is the next aperture.
void test_it_wakes_with_the_knob_on_the_set_value(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  click(run, parts, 200);
  click(run, parts, 500);
  click(run, parts, 800);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopRight);
  holdFor(run, parts, kUntouched, 1010, 100000);
  TEST_ASSERT_TRUE(parts.asleep);

  Run woken = wake(parts, Woke::OtherControl, 200000);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);
  holdFor(woken, parts, kUntouched, 200010, 200100);
  turn(woken, parts, 1, 200200);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.topRight.c_str());
}

// A locked camera's knob never rests on the set value. The lock is the third
// row of the settings, and a click flips it. After a reading the knob is on
// compensation, which shows even at zero while the knob is on it, and after a
// wake it is there too. A new meter is at f/8, and compensation goes in thirds
// of a stop.
void test_with_a_camera_locked_a_reading_and_a_wake_leave_the_knob_on_compensation(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  pressSettingsButton(run, parts, 200);
  turn(run, parts, 2, 1200);
  click(run, parts, 1500);
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[1].value.c_str());
  pressSettingsButton(run, parts, 1800);  // the main screen again
  click(run, parts, 2800);  // on to the camera
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);

  parts.lux = 1884.5f;
  holdFor(run, parts, kReadingButtonDown, 3100, 3200);
  holdFor(run, parts, kUntouched, 3210, 3300);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
  TEST_ASSERT_EQUAL_STRING("0.0", parts.shown.middleRight.c_str());
  turn(run, parts, 1, 3400);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", parts.shown.middleRight.c_str());

  click(run, parts, 3500);  // on to the camera again, and left to sleep
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::TopLeft);
  holdFor(run, parts, kUntouched, 3710, 70000);
  TEST_ASSERT_TRUE(parts.asleep);

  Run woken = wake(parts, Woke::OtherControl, 80000);
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
  holdFor(woken, parts, kUntouched, 80010, 80100);
  turn(woken, parts, 1, 80200);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.7", parts.shown.middleRight.c_str());
}

// The press that woke it does nothing more, however long it lasts. Here the
// reading is a slow one, as in the dark: the sensor has it 3 seconds after the
// wake, and the button is kept pressed for 2 seconds more.
void test_the_reading_button_wakes_it_and_takes_a_reading_in_the_same_press(void) {
  FakeParts parts;
  parts.lux = 1884.5f;
  parts.sensorBusy = true;
  parts.now = kReadingButtonDown;
  Run run = wake(parts, Woke::ReadingButton, 1000);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.large.c_str());

  holdFor(run, parts, kReadingButtonDown, 1010, 4000);
  parts.sensorBusy = false;
  holdFor(run, parts, kReadingButtonDown, 4010, 6000);
  holdFor(run, parts, kUntouched, 6010, 6100);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());  // f/8: two stops from f/16's 1/125
}

// The turn that woke it must not also change the set value.
void test_the_knob_wakes_it_and_changes_nothing(void) {
  FakeParts parts;
  parts.now = {false, false, true, false, 1, false, false};  // the knob, mid-turn
  Run run = wake(parts, Woke::OtherControl, 1000);
  // Still between clicks, and the click it completes arrives late.
  holdFor(run, parts, {false, false, true, false, 0, false, false}, 1010, 1050);
  holdFor(run, parts, {false, false, false, true, 1, false, false}, 1060, 1100);
  holdFor(run, parts, kUntouched, 1110, 1200);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  // Let go, and the next press counts.
  holdFor(run, parts, kReadingButtonDown, 1210, 1300);
  TEST_ASSERT_EQUAL(1, parts.readingsBegun);

  // The push of the knob wakes it too, and that push does nothing more however
  // long it lasts. Kept pushed for 5 seconds, the knob is still on the set
  // value: on compensation the screen would show "0.0".
  FakeParts pushed;
  pushed.now = kKnobPushed;
  Run other = wake(pushed, Woke::OtherControl, 1000);
  holdFor(other, pushed, kKnobPushed, 1010, 6000);
  holdFor(other, pushed, kUntouched, 6010, 6100);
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
  Run run(parts);
  run.start(Woke::PowerUp, 0);

  holdFor(run, parts, kReadingButtonDown, 10, 1000);
  holdFor(run, parts, stuckAndTurned, 1010, 1010);
  holdFor(run, parts, kReadingButtonDown, 1020, 2000);
  TEST_ASSERT_EQUAL_STRING("f/8", parts.shown.middleLeft.c_str());
  holdFor(run, parts, stuckAndTurned, 2100, 2100);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());

  holdFor(run, parts, kReadingButtonDown, 2110, 5000);
  holdFor(run, parts, kUntouched, 5010, 5100);
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  holdFor(run, parts, kReadingButtonDown, 5110, 5200);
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
  Run run = wake(parts, Woke::OtherControl, 1000);
  holdFor(run, parts, kSettingsButtonDown, 1010, 1500);
  holdFor(run, parts, kUntouched, 1510, 1600);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());

  pressSettingsButton(run, parts, 1700);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());

  ControlStates stuckAndTurned = kSettingsButtonDown;
  stuckAndTurned.knobClicks = 1;
  FakeParts stuck;
  Run other(stuck);
  other.start(Woke::PowerUp, 0);
  holdFor(other, stuck, kSettingsButtonDown, 10, 2000);
  holdFor(other, stuck, stuckAndTurned, 2100, 2100);
  TEST_ASSERT_EQUAL_STRING("f/9", stuck.shown.middleLeft.c_str());
  holdFor(other, stuck, kSettingsButtonDown, 2110, 5000);
  holdFor(other, stuck, kUntouched, 5010, 5100);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", stuck.shown.topLeft.c_str());

  pressSettingsButton(other, stuck, 5200);
  TEST_ASSERT_EQUAL_STRING("Settings", stuck.shown.topLeft.c_str());
}

// A press of the settings button is a touch when it begins, and keeping it
// pressed is not. Pressed at 0.2 s and never let go, the meter is awake at
// 59 s and asleep by 61 s. The button cannot wake the meter, so the order to
// sleep does not name it: the four controls that can wake it all still may,
// and there is no need to look again later.
void test_the_settings_button_kept_pressed_does_not_keep_the_meter_awake(void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  holdFor(run, parts, kSettingsButtonDown, 200, 59000);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(run, parts, kSettingsButtonDown, 59010, 61000);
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
  Run run(parts);
  powerUp(run, parts);
  holdFor(run, parts, kReadingButtonDown, 110, 70000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_FALSE(parts.order.readingButton);
  TEST_ASSERT_TRUE(parts.order.knobPush);
  TEST_ASSERT_TRUE(parts.order.knobA);
  TEST_ASSERT_TRUE(parts.order.knobB);
  TEST_ASSERT_EQUAL(0, parts.order.wakeAfterSeconds);

  // The knob left between clicks, with one of its contacts closed.
  Run woken = wake(parts, Woke::OtherControl, 80000);
  holdFor(woken, parts, {false, false, false, true, 0, false, false}, 80010, 150000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_TRUE(parts.order.readingButton);
  TEST_ASSERT_TRUE(parts.order.knobPush);
  TEST_ASSERT_TRUE(parts.order.knobA);
  TEST_ASSERT_FALSE(parts.order.knobB);
}

// With every control closed nothing could wake it, so it looks again in 10
// seconds, and goes straight back to sleep while they are all still closed.
void test_with_every_control_closed_it_wakes_in_10_seconds_and_sleeps_again_at_once(void) {
  const ControlStates kAllClosed = {true, true, true, true, 0, false, false};
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  holdFor(run, parts, kAllClosed, 110, 70000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_FALSE(parts.order.readingButton || parts.order.knobPush || parts.order.knobA ||
                    parts.order.knobB);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);

  int shows = parts.shows;
  int writes = parts.writes;
  parts.order = {};
  wake(parts, Woke::Timer, 80000);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(10, parts.order.wakeAfterSeconds);
  TEST_ASSERT_EQUAL(shows, parts.shows);  // the screen was not lit
  TEST_ASSERT_EQUAL(writes, parts.writes);

  // Once one is let go, it wakes.
  parts.now = {true, true, true, false, 0, false, false};
  wake(parts, Woke::Timer, 90000);
  TEST_ASSERT_FALSE(parts.asleep);
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
}

// The power switch (docs/spec-v1.md, "Power and memory"). Switched off, the
// meter stores what has changed and sleeps at once, without waiting the 3
// seconds to store or the 60 to sleep: it is turned a click at 0.2 s, from f/8
// to f/9, and switched off at 0.3 s. The order to sleep names no control and
// no time, so only the switch wakes it. Switched on, it shows what it stored,
// once the switch-on picture's second is over.
void test_switched_off_it_stores_what_has_changed_and_sleeps_so_that_only_the_switch_wakes_it(
    void) {
  FakeParts parts;
  Run run(parts);
  powerUp(run, parts);
  turn(run, parts, 1, 200);
  TEST_ASSERT_EQUAL(0, parts.writes);

  holdFor(run, parts, switchedOff(kUntouched), 300, 300);
  TEST_ASSERT_TRUE(parts.asleep);
  TEST_ASSERT_EQUAL(1, parts.writes);
  TEST_ASSERT_TRUE(parts.order.switchedOff);
  TEST_ASSERT_FALSE(parts.order.readingButton || parts.order.knobPush || parts.order.knobA ||
                    parts.order.knobB);
  TEST_ASSERT_EQUAL(0, parts.order.wakeAfterSeconds);

  parts.now = kUntouched;
  Run switchedOn = wake(parts, Woke::PowerSwitch, 5000);
  TEST_ASSERT_FALSE(parts.asleep);
  holdFor(switchedOn, parts, kUntouched, 5010, 6000);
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
    Run run(parts);
    run.start(cause, 0);
    TEST_ASSERT_TRUE(parts.asleep);
    TEST_ASSERT_TRUE(parts.order.switchedOff);
    TEST_ASSERT_FALSE(parts.order.readingButton || parts.order.knobPush || parts.order.knobA ||
                      parts.order.knobB);
    TEST_ASSERT_EQUAL(0, parts.order.wakeAfterSeconds);
    TEST_ASSERT_EQUAL(0, parts.shows);
    TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  }
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_on_the_main_screen_the_knob_changes_the_set_value);
  RUN_TEST(test_switched_on_it_shows_the_switch_on_picture_for_a_second_and_then_the_main_screen);
  RUN_TEST(test_woken_from_sleep_it_never_shows_the_switch_on_picture);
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
  RUN_TEST(test_the_reading_button_takes_a_reading_which_shows_dots_until_it_is_ready);
  RUN_TEST(test_the_controls_do_nothing_while_a_reading_is_taken_and_turns_made_then_are_dropped);
  RUN_TEST(test_a_reading_puts_the_knob_back_on_the_set_value);
  RUN_TEST(test_a_push_of_the_knob_that_began_before_a_reading_was_over_does_nothing);
  RUN_TEST(test_the_settings_button_does_nothing_while_a_reading_is_taken);
  RUN_TEST(test_a_reading_that_fails_puts_the_knob_back_on_the_set_value_too);
  RUN_TEST(test_a_reading_taken_in_the_settings_leaves_them_open_on_the_same_row);
  RUN_TEST(test_without_a_sensor_it_says_so_for_a_second_and_a_half);
  RUN_TEST(test_a_change_is_stored_3_seconds_after_the_last_touch);
  RUN_TEST(test_it_sleeps_after_60_seconds_untouched);
  RUN_TEST(test_with_calibration_open_it_sleeps_after_5_minutes_untouched);
  RUN_TEST(test_with_calibration_highlighted_but_not_open_it_sleeps_after_60_seconds);
  RUN_TEST(test_it_sleeps_on_time_when_the_millisecond_count_wraps);
  RUN_TEST(test_set_never_to_sleep_it_stays_awake_and_still_stores);
  RUN_TEST(test_the_time_a_reading_takes_does_not_count_towards_sleeping);
  RUN_TEST(test_it_is_stored_before_it_sleeps_and_not_written_when_nothing_has_changed);
  RUN_TEST(test_it_wakes_as_it_was_on_the_main_screen);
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
  return UNITY_END();
}
