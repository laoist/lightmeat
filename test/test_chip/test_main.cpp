#include <unity.h>

#include "chip.h"
#include "fake_parts.h"

// The meter from waking to sleeping and back, with nobody waking it by hand:
// a run, the chip's stand-in and the fake parts together (docs/spec-v1.md,
// "Power and memory").

void setUp(void) {}
void tearDown(void) {}

namespace {

const ControlStates kUntouched = {false, false, false, false, 0, false, false};
const ControlStates kReadingButtonDown = {true, false, false, false, 0, false, false};
const ControlStates kSettingsButtonDown = {false, false, false, false, 0, true, false};
const ControlStates kAllClosed = {true, true, true, true, 0, false, false};
const ControlStates kKnobPushed = {false, true, false, false, 0, false, false};
const ControlStates kAllButOneClosed = {true, true, true, false, 0, false, false};

// The same controls, with the power switch at off.
ControlStates switchedOff(ControlStates states) {
  states.switchedOff = true;
  return states;
}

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

// A click of the knob: pushed for 100 ms from `ms`, then let go for 100 ms.
void click(Chip& chip, FakeParts& parts, uint32_t ms) {
  holdFor(chip, parts, kKnobPushed, ms, ms + 100);
  holdFor(chip, parts, kUntouched, ms + 110, ms + 200);
}

// A press of the settings button, the same way.
void pressSettingsButton(Chip& chip, FakeParts& parts, uint32_t ms) {
  holdFor(chip, parts, kSettingsButtonDown, ms, ms + 100);
  holdFor(chip, parts, kUntouched, ms + 110, ms + 200);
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

// Powered up and never touched, the meter shows the switch-on picture for a
// second and sleeps 60 seconds after that: awake at 59, asleep by 61. The
// reading button then wakes it and takes a reading in the same press.
void test_the_reading_button_wakes_a_sleeping_meter_and_a_reading_begins(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(0);
  holdFor(chip, parts, kUntouched, 10, 59000);
  TEST_ASSERT_FALSE(chip.asleep());
  holdFor(chip, parts, kUntouched, 59010, 61000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_FALSE(chip.off());  // asleep, and still switched on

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
  chip.powerUp(0);
  holdFor(chip, parts, kUntouched, 10, 61000);
  TEST_ASSERT_TRUE(chip.asleep());

  // The knob mid-turn, as the board sees it: one contact closes, and the
  // click it completes arrives later.
  holdFor(chip, parts, {false, false, true, false, 0, false, false}, 70000, 70050);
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
  chip.powerUp(0);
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
  holdFor(chip, parts, {false, false, false, true, 0, false, false}, 83010, 83050);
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
  chip.powerUp(0);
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
  chip.powerUp(0);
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

  holdFor(chip, parts, {false, false, false, true, 0, false, false}, 83010, 83050);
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
  chip.powerUp(0);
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
// powering up: it is waited for 2 seconds, and 60 seconds on the meter sleeps
// with that contact left out, asleep by 70 s. Then the knob is turned a click.
void test_the_knob_turned_a_whole_click_wakes_the_meter_if_either_turning_contact_may(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(0);
  holdFor(chip, parts, {false, false, false, true, 0, false, false}, 10, 70000);
  TEST_ASSERT_TRUE(chip.asleep());

  turn(chip, parts, 1, 71000);
  TEST_ASSERT_FALSE(chip.asleep());
}

// With both contacts closed as it sleeps, neither may wake it, so a click does
// not. The push of the knob still does.
void test_the_knob_turned_a_whole_click_does_not_wake_the_meter_if_neither_contact_may(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(0);
  holdFor(chip, parts, {false, false, true, true, 0, false, false}, 10, 70000);
  TEST_ASSERT_TRUE(chip.asleep());

  turn(chip, parts, 1, 71000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, parts, {false, true, false, false, 0, false, false}, 72000, 72050);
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
  chip.powerUp(0);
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
  chip.powerUp(0);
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
// which must not wake the meter early or leave it asleep. It is powered up 68
// seconds before the wrap (at 4294899296) with every control closed. Stuck
// controls are waited for 2 seconds and it sleeps 60 seconds after the last
// touch, so it sleeps a few seconds before the wrap and its 10 seconds end
// after it.
void test_the_10_seconds_are_kept_when_the_millisecond_count_wraps(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(4294899296u);
  uint32_t slept = closeEveryControlUntilAsleep(chip, parts, 4294899296u);
  TEST_ASSERT_TRUE(slept > 4294899296u);  // it slept before the wrap
  TEST_ASSERT_TRUE(slept + 10000u < 4294899296u);  // and the 10 seconds end after it

  holdFor(chip, parts, kAllClosed, slept + 10, slept + 1000);
  holdFor(chip, parts, kAllButOneClosed, slept + 1010, slept + 9000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, parts, kAllButOneClosed, slept + 9010, slept + 11000);
  TEST_ASSERT_FALSE(chip.asleep());
}

// The power switch. A new meter is at f/8; it is turned a click, to f/9, at
// 0.2 s and switched off at 0.3 s. It stores the change then, without waiting
// its 3 seconds, and is off. The reading button, the knob and the settings
// button then do nothing, pressed, kept pressed, turned or all closed at once:
// nothing is shown, no reading is taken and nothing more is stored, well past
// the 10 seconds after which a sleeping meter with every control closed looks
// again.
void test_switched_off_it_stores_what_has_changed_and_no_control_does_anything(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(0);
  holdFor(chip, parts, kUntouched, 10, 100);
  turn(chip, parts, 1, 200);
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL(0, parts.writes);
  TEST_ASSERT_FALSE(chip.off());

  holdFor(chip, parts, switchedOff(kUntouched), 300, 300);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_EQUAL(1, parts.writes);
  int shows = parts.shows;

  holdFor(chip, parts, switchedOff(kReadingButtonDown), 1000, 1100);
  holdFor(chip, parts, switchedOff(kUntouched), 1110, 1200);
  holdFor(chip, parts, switchedOff(kKnobPushed), 1210, 1300);
  parts.now = switchedOff(kUntouched);
  parts.now.knobClicks = 3;
  chip.step(1310);
  holdFor(chip, parts, switchedOff(kSettingsButtonDown), 1320, 1400);
  holdFor(chip, parts, switchedOff(kReadingButtonDown), 2000, 9000);
  holdFor(chip, parts, switchedOff(kAllClosed), 9010, 30000);
  holdFor(chip, parts, switchedOff(kUntouched), 30010, 31000);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  TEST_ASSERT_EQUAL(1, parts.writes);
}

// Switched on, the meter starts, and is told that the switch started it. Here
// the reading button is pressed as the switch is moved, and no reading is
// taken: only the switch can start a meter that is off. It shows the switch-on
// picture, for a second from the switch being moved at 5.01 s. Then it shows
// the main screen as it was stored, at f/9, with the knob on the set value, so
// the next turn gives f/10.
void test_switched_on_it_starts_and_is_told_that_the_switch_started_it(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(0);
  TEST_ASSERT_TRUE(chip.woke() == Woke::PowerUp);
  holdFor(chip, parts, kUntouched, 10, 100);
  turn(chip, parts, 1, 200);
  holdFor(chip, parts, switchedOff(kUntouched), 300, 5000);
  TEST_ASSERT_TRUE(chip.off());
  int shows = parts.shows;

  holdFor(chip, parts, kReadingButtonDown, 5010, 5100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_FALSE(chip.off());
  TEST_ASSERT_TRUE(chip.woke() == Woke::PowerSwitch);
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);
  TEST_ASSERT_TRUE(parts.shown.mark);

  holdFor(chip, parts, kUntouched, 5110, 6000);
  TEST_ASSERT_TRUE(parts.shown.mark);
  holdFor(chip, parts, kUntouched, 6010, 6100);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/9", parts.shown.middleLeft.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleLeft);

  turn(chip, parts, 1, 6200);
  TEST_ASSERT_EQUAL_STRING("f/10", parts.shown.middleLeft.c_str());
}

// Switching off takes effect at once while the picture shows, as anywhere
// else. Powered up at 0, the meter is switched off at 0.5 s, half way through
// the picture's second, and nothing more is shown. Switched on at 5 s, it
// shows the picture again for a whole second, and then the main screen.
void test_switched_off_while_the_switch_on_picture_shows_it_is_off_at_once(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(0);
  holdFor(chip, parts, kUntouched, 10, 490);
  TEST_ASSERT_TRUE(parts.shown.mark);
  int shows = parts.shows;

  holdFor(chip, parts, switchedOff(kUntouched), 500, 500);
  TEST_ASSERT_TRUE(chip.off());
  holdFor(chip, parts, switchedOff(kUntouched), 510, 4990);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_EQUAL(shows, parts.shows);

  holdFor(chip, parts, kUntouched, 5000, 5990);
  TEST_ASSERT_FALSE(chip.off());
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
  TEST_ASSERT_TRUE(parts.shown.mark);
  holdFor(chip, parts, kUntouched, 6000, 6000);
  TEST_ASSERT_FALSE(parts.shown.mark);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
}

// Switched off while it is asleep, the meter ends up off without lighting the
// screen. Never touched, it is asleep by 61 s, and it is switched off at 70 s.
// From then no control wakes it, where the reading button or the knob would
// have woken a sleeping meter. Switched on, it lights the screen.
void test_switched_off_while_asleep_it_never_shows_anything_and_no_control_wakes_it(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(0);
  holdFor(chip, parts, kUntouched, 10, 61000);
  TEST_ASSERT_TRUE(chip.asleep());
  TEST_ASSERT_FALSE(chip.off());
  int shows = parts.shows;

  holdFor(chip, parts, switchedOff(kUntouched), 70000, 70100);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_EQUAL(shows, parts.shows);

  holdFor(chip, parts, switchedOff(kReadingButtonDown), 70110, 70500);
  holdFor(chip, parts, switchedOff(kUntouched), 70510, 70600);
  parts.now = switchedOff(kUntouched);
  parts.now.knobClicks = 1;
  chip.step(70610);
  holdFor(chip, parts, switchedOff(kKnobPushed), 70620, 71000);
  holdFor(chip, parts, switchedOff(kSettingsButtonDown), 71010, 71500);
  holdFor(chip, parts, switchedOff(kUntouched), 71510, 90000);
  TEST_ASSERT_TRUE(chip.off());
  TEST_ASSERT_EQUAL(shows, parts.shows);
  TEST_ASSERT_EQUAL(0, parts.readingsBegun);

  holdFor(chip, parts, kUntouched, 90010, 90100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL(shows + 1, parts.shows);
}

// Switching off does not wait for a reading, and the settings do not hold it
// up. Sunny 16: EV 15 at ISO 100 and f/16 is 1/125. A second reading, of half
// the light, is begun in the settings and is still being taken when the meter
// is switched off. It is given up. Switched on, the meter is on the main
// screen with the reading it had before, once the switch-on picture's second
// is over.
void test_switched_off_in_the_middle_of_a_reading_it_stops_there_and_keeps_the_reading_before(
    void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(0);
  holdFor(chip, parts, kUntouched, 10, 100);
  turn(chip, parts, 6, 200);
  parts.lux = 1884.5f;
  holdFor(chip, parts, kReadingButtonDown, 300, 400);
  holdFor(chip, parts, kUntouched, 410, 500);
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());

  pressSettingsButton(chip, parts, 600);
  parts.lux = 942.25f;
  parts.sensorBusy = true;
  holdFor(chip, parts, kReadingButtonDown, 1000, 1100);
  holdFor(chip, parts, kUntouched, 1110, 1200);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("Settings", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("...", parts.shown.topRight.c_str());

  holdFor(chip, parts, switchedOff(kUntouched), 1210, 1210);
  TEST_ASSERT_TRUE(chip.off());

  parts.sensorBusy = false;
  holdFor(chip, parts, switchedOff(kUntouched), 1220, 9000);
  holdFor(chip, parts, kUntouched, 9010, 10100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("1 Acros II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/16", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1/125", parts.shown.large.c_str());
}

// Switched off and on again, the meter is as it was: the same camera, film and
// settings. Camera 2 is chosen (two clicks put the knob on the camera), set to
// f/11 (three thirds of a stop on from a new meter's f/8) with +1.0 of
// compensation, loaded with CHS 100 II, the film after Acros II, and locked:
// the lock is the third row of the settings. It is switched off 0.3 s after
// the last of that, in the settings, before the 3 seconds are up after which
// it would have stored by itself. Switched on, it is on the main screen once
// the switch-on picture's second is over. A locked camera's knob rests on
// compensation.
void test_switched_off_and_on_again_it_has_the_same_camera_film_and_settings(void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(0);
  holdFor(chip, parts, kUntouched, 10, 100);
  click(chip, parts, 200);
  click(chip, parts, 500);
  turn(chip, parts, 1, 800);
  click(chip, parts, 900);
  click(chip, parts, 1200);
  turn(chip, parts, 3, 1500);
  click(chip, parts, 1600);
  turn(chip, parts, 3, 1900);
  pressSettingsButton(chip, parts, 2000);
  click(chip, parts, 2300);
  turn(chip, parts, 1, 2600);
  click(chip, parts, 2700);
  pressSettingsButton(chip, parts, 3000);
  turn(chip, parts, 2, 3300);
  click(chip, parts, 3400);
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[parts.shown.highlightedRow].value.c_str());

  holdFor(chip, parts, switchedOff(kUntouched), 3700, 20000);
  TEST_ASSERT_TRUE(chip.off());

  holdFor(chip, parts, kUntouched, 20010, 21100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("2 CHS 100 II", parts.shown.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", parts.shown.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("f/11", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+1.0", parts.shown.middleRight.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);

  pressSettingsButton(chip, parts, 21200);
  TEST_ASSERT_EQUAL_STRING("Film", parts.shown.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("CHS 100 II", parts.shown.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[2].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[2].value.c_str());
}

// A pinhole camera marked f/300: given its exact aperture and locked, it
// keeps f/300 through readings, sleep and switching off and on, and is never
// put back on the scale at f/287. The scale's marking nearest f/300 is f/287,
// 31 clicks on from a new meter's f/8. The Aperture row is four rows on from
// the first, where thirteen clicks make f/300, and the lock is two rows
// before it.
//
// The light is three stops under sunny 16's EV 15: 1884.5 / 8 = 235.56 lux.
// There f/16 at ISO 100 wants 8 / 128 = 1/16 s, and the time goes as the
// square of the f-number: (300 / 16)^2 / 16 = 351.56 / 16 = 22.0 s. That is
// under the 41.6 s where Acros II's reciprocity correction starts, so "22s".
// At f/287 it would be 321.75 / 16 = 20.1 s.
//
// The last touch before it is left alone ends at 2.3 s, so it is asleep by
// 64 s. The knob wakes it at 70 s and changes nothing. It is switched off at
// 71 s and on at 80 s, and the switch-on picture's second is over by 81.1 s.
void test_a_locked_camera_keeps_its_exact_aperture_through_readings_sleep_and_switching_off(
    void) {
  FakeParts parts;
  Chip chip(parts);
  chip.powerUp(0);
  holdFor(chip, parts, kUntouched, 10, 100);
  turn(chip, parts, 31, 200);
  TEST_ASSERT_EQUAL_STRING("f/287", parts.shown.middleLeft.c_str());
  pressSettingsButton(chip, parts, 300);
  turn(chip, parts, 4, 600);
  click(chip, parts, 700);
  turn(chip, parts, 13, 1000);
  TEST_ASSERT_EQUAL_STRING("Aperture", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("f/300", parts.shown.rows[parts.shown.highlightedRow].value.c_str());
  pressSettingsButton(chip, parts, 1100);
  turn(chip, parts, -2, 1400);
  click(chip, parts, 1500);
  TEST_ASSERT_EQUAL_STRING("Lock", parts.shown.rows[parts.shown.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("on", parts.shown.rows[parts.shown.highlightedRow].value.c_str());
  pressSettingsButton(chip, parts, 1800);

  parts.lux = 235.56f;
  holdFor(chip, parts, kReadingButtonDown, 2100, 2200);
  holdFor(chip, parts, kUntouched, 2210, 2300);
  TEST_ASSERT_EQUAL_STRING("f/300", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("22s", parts.shown.large.c_str());

  holdFor(chip, parts, kUntouched, 2310, 64000);
  TEST_ASSERT_TRUE(chip.asleep());
  holdFor(chip, parts, {false, false, true, false, 0, false, false}, 70000, 70050);
  TEST_ASSERT_FALSE(chip.asleep());
  holdFor(chip, parts, kUntouched, 70060, 70200);
  TEST_ASSERT_EQUAL_STRING("f/300", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("22s", parts.shown.large.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);  // still locked

  holdFor(chip, parts, switchedOff(kUntouched), 71000, 80000);
  TEST_ASSERT_TRUE(chip.off());
  holdFor(chip, parts, kUntouched, 80010, 81100);
  TEST_ASSERT_FALSE(chip.asleep());
  TEST_ASSERT_EQUAL_STRING("f/300", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("22s", parts.shown.large.c_str());

  // And a reading taken after all that is still worked out for f/300.
  holdFor(chip, parts, kReadingButtonDown, 81200, 81300);
  holdFor(chip, parts, kUntouched, 81310, 81400);
  TEST_ASSERT_EQUAL(2, parts.readingsBegun);
  TEST_ASSERT_EQUAL_STRING("f/300", parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("22s", parts.shown.large.c_str());
  TEST_ASSERT_TRUE(parts.shown.highlighted == Piece::MiddleRight);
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
  RUN_TEST(test_switched_off_it_stores_what_has_changed_and_no_control_does_anything);
  RUN_TEST(test_switched_on_it_starts_and_is_told_that_the_switch_started_it);
  RUN_TEST(test_switched_off_while_the_switch_on_picture_shows_it_is_off_at_once);
  RUN_TEST(test_switched_off_while_asleep_it_never_shows_anything_and_no_control_wakes_it);
  RUN_TEST(test_switched_off_in_the_middle_of_a_reading_it_stops_there_and_keeps_the_reading_before);
  RUN_TEST(test_switched_off_and_on_again_it_has_the_same_camera_film_and_settings);
  RUN_TEST(test_a_locked_camera_keeps_its_exact_aperture_through_readings_sleep_and_switching_off);
  return UNITY_END();
}
