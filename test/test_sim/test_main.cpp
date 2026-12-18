// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cstdint>
#include <cstring>

#include "chip.h"
#include "display.h"
#include "driver_unity.h"

// The simulator's adapter, web/sim.cpp, built for this computer: what it does
// that nothing else does. It keeps what the meter stores and gives it back,
// starts the meter's clock at the first look, passes each control on as
// itself, says whether the screen changed, and gives the page the screen as
// dots and as words. A test here works the meter only as far as it takes to
// see one of those. What the meter does with a control has its own tests, and
// that the browser's build behaves is for the page's check (web/smoke.js).
//
// What the meter stores is two blocks, each under a name, and the adapter
// keeps each under its own.
//
// The adapter is the file itself, taken in whole below, with the stand-in for
// Emscripten's header that is beside this file. Its main() powers the meter
// up, as loading the page does. It has another name here, so that this suite
// can have a main of its own and call it.
//
// The tests use what the page uses and nothing inside the adapter: sim_scene,
// sim_battery, sim_step, sim_dots and sim_screen.
#define main loadThePage
#include "../../web/sim.cpp"
#undef main

void setUp(void) {}
void tearDown(void) {}

namespace {

// Drives the adapter as the tests' driver drives a run or a chip
// (test/driver.h), so a hold, a press and a turn here are the driver's own.
// The page's parts are inside the adapter, so the fake parts do one thing
// here: they hold the controls as the driver last put them. The scene is set
// with sim_scene, and what is shown is asked of sim_dots and sim_screen.
//
// The driver's clock is far from zero at the first look, as a page's is that
// has taken time to load.
class SimDriver final : public Driver {
 public:
  SimDriver() : Driver(held_) {}
  bool changed = false;  // the last look said that the screen changed
  int changes = 0;       // how many looks have said so

 private:
  // One look, as the page gives it to the adapter: the time, and each control
  // where sim_step takes it.
  void step() override {
    ControlStates now = parts.controls();
    changed = sim_step(nowMs, now.readingButton, now.knobPush, now.knobClicks,
                       now.settingsButton, now.switchedOff) != 0;
    changes += changed;
  }

  FakeParts held_;
};

// One meter serves the whole suite, as one serves a page from its load to its
// close: the adapter has no way to start another. So the tests run in the
// order they are written in, each taking the meter as the test before left
// it, and each says where that is.
SimDriver sim;

// Holds the controls in one state for a time, and answers how many of the
// looks in it said that the screen changed.
int changesWhile(const ControlStates& states, uint32_t ms) {
  int before = sim.changes;
  holdFor(sim, states, ms);
  return sim.changes - before;
}

// How many of the screen's dots are lit: the adapter gives 8 bands of 128
// bytes, a dot to a bit. That the right ones are lit is for test_display.
int litDots() {
  const uint8_t* dots = sim_dots();
  int lit = 0;
  for (int byte = 0; byte < 8 * 128; byte++) {
    for (int bit = 0; bit < 8; bit++) lit += (dots[byte] >> bit) & 1;
  }
  return lit;
}

// Turns the knob until the highlight is on the row of the settings with that
// name, by the screen's words, which say the row and then that it is
// highlighted: "Calibrate not set (highlighted), ". It fails if the list comes
// round to where it began without such a row.
void turnToRow(const char* name) {
  const std::string first = sim_screen();
  do {
    const char* row = std::strstr(sim_screen(), name);
    // The row's words end at the comma after it.
    const char* mark = row ? std::strstr(row, "(highlighted)") : nullptr;
    if (mark && mark < std::strchr(row, ',')) return;
    turn(sim, 1);
  } while (first != sim_screen());
  TEST_FAIL_MESSAGE(sim_screen());
}

}  // namespace

// The screen's words have this among them, or do not. A failure says what
// they were.
#define TEST_ASSERT_SHOWS(piece) \
  TEST_ASSERT_NOT_NULL_MESSAGE(std::strstr(sim_screen(), piece), sim_screen())
#define TEST_ASSERT_DOES_NOT_SHOW(piece) \
  TEST_ASSERT_NULL_MESSAGE(std::strstr(sim_screen(), piece), sim_screen())

// Before the first look the meter has been powered up with nothing stored,
// and shows the switch-on picture, as words and as dots. The words are the
// name and then the commit, named as its row of the settings names it
// (docs/spec-v1.md), and the tests' commit is the stand-in in platformio.ini.
void test_a_page_just_loaded_shows_the_switch_on_picture(void) {
  TEST_ASSERT_SHOWS("lightmeat, Firmware 1234abc+,");
  TEST_ASSERT_GREATER_THAN(0, litDots());
}

// The picture shows for 1 second from the first look, whatever the page's
// clock said then: the time the page took to load is not the meter's. So it
// still shows a look short of a second after the first look, and the look a
// second after it ends the picture and says that the screen changed. A new
// meter is then at f/8.
void test_the_meters_clock_starts_at_the_first_look(void) {
  holdFor(sim, kUntouched, kLookMs);
  TEST_ASSERT_FALSE(sim.changed);
  TEST_ASSERT_EQUAL(0, changesWhile(kUntouched, 1000 - kLookMs));
  TEST_ASSERT_SHOWS("lightmeat");

  TEST_ASSERT_EQUAL(1, changesWhile(kUntouched, kLookMs));
  TEST_ASSERT_DOES_NOT_SHOW("lightmeat");
  TEST_ASSERT_SHOWS("f/8,");
}

// On the main screen, a new meter: ISO 100 at f/8. An exposure at EV 13 is
// f/8 for 64 / 2^13 = 1/128 second, which is 1/125 on the scale, and at EV 15
// it is 64 / 2^15 = 1/512, which is 1/500: sunny 16, opened two stops.
void test_the_scene_the_page_sets_is_the_light_the_meter_reads(void) {
  sim_scene(13);
  pressReadingButton(sim);
  TEST_ASSERT_SHOWS("1/125");

  sim_scene(15);
  pressReadingButton(sim);
  TEST_ASSERT_SHOWS("1/500");
}

// On the main screen at f/8, with the knob on the aperture. Left alone, no
// look says that the screen changed. A click of the knob is a third of a
// stop, to f/9: the look that finds it says so, and the looks after it do not.
void test_a_look_says_that_the_screen_changed_only_when_it_did(void) {
  TEST_ASSERT_EQUAL(0, changesWhile(kUntouched, 1000));

  turn(sim, 1);
  TEST_ASSERT_TRUE(sim.changed);
  TEST_ASSERT_SHOWS("f/9,");
  TEST_ASSERT_EQUAL(0, changesWhile(kUntouched, 1000));
}

// On the main screen at f/9. The reading button and the turn were themselves
// in the tests above. The push of the knob is the click that moves the knob
// on to compensation, where a click of turning is a third of a stop, +0.3,
// and the aperture stays. The settings button opens the settings, and leaves
// them.
void test_each_control_reaches_the_meter_as_itself(void) {
  click(sim);
  turn(sim, 1);
  TEST_ASSERT_SHOWS("f/9,");
  TEST_ASSERT_SHOWS("+0.3");

  pressSettingsButton(sim);
  TEST_ASSERT_SHOWS("Settings,");
  pressSettingsButton(sim);
  TEST_ASSERT_DOES_NOT_SHOW("Settings,");
}

// On the main screen, just touched. The meter sleeps after 60 seconds
// untouched, and shows a dark screen before it does, so the look at which it
// sleeps says that the screen changed: it is the one look in 61 seconds that
// does. Asleep, the screen is dark and the words say so.
void test_falling_asleep_is_a_change_to_a_dark_screen(void) {
  TEST_ASSERT_EQUAL(1, changesWhile(kUntouched, 61000));
  TEST_ASSERT_EQUAL_STRING("The meter is asleep.", sim_screen());
  TEST_ASSERT_EQUAL(0, litDots());
}

// Asleep, having been set to f/9 and +0.3. The knob wakes the meter and
// changes nothing. A woken meter is built from what was stored and nothing
// else, so it is at f/9 and +0.3 only if the adapter kept what the meter
// stored as it slept and gave it back: with nothing given back it would be a
// new meter, at f/8.
void test_what_the_meter_stored_is_given_back_when_it_wakes(void) {
  turn(sim, 1);
  TEST_ASSERT_TRUE(sim.changed);
  TEST_ASSERT_SHOWS("f/9,");
  TEST_ASSERT_SHOWS("+0.3");
  TEST_ASSERT_GREATER_THAN(0, litDots());
}

// Just woken, on the main screen. The controls do nothing after waking until
// every one has been seen let go, so they are first left alone for a moment.
// A press is then a touch when it begins, not for as long as it lasts, so
// with the reading button kept pressed the meter sleeps 60 seconds after the
// press began. A button that is closed as the meter sleeps is left out of
// what can wake it, until something else has: let go and pressed again, it
// does not. So the meter is still asleep after that second press only if the
// adapter said the button was held at every look, and not just as the press
// began. The knob then wakes it.
void test_a_button_kept_pressed_is_passed_on_as_pressed_at_every_look(void) {
  holdFor(sim, kUntouched, kPressMs);
  holdFor(sim, kReadingButtonDown, 61000);
  TEST_ASSERT_SHOWS("asleep");

  holdFor(sim, kUntouched, kPressMs);
  pressReadingButton(sim);
  TEST_ASSERT_SHOWS("asleep");

  turn(sim, 1);
  TEST_ASSERT_DOES_NOT_SHOW("asleep");
}

// Awake on the main screen, and asleep 61 seconds on. A sleeping meter that
// is switched off shows a dark screen again, which looks as the one before
// it did, and the look that finds the switch at off says that the screen
// changed: the words are now that it is off, and not that it is asleep. The look that finds it switched on again
// says so too, and the switch-on picture is on the screen.
void test_switching_off_a_sleeping_meter_is_a_change_and_is_said_as_off(void) {
  holdFor(sim, kUntouched, 61000);
  TEST_ASSERT_SHOWS("asleep");

  holdFor(sim, switchedOff(kUntouched), kLookMs);
  TEST_ASSERT_TRUE(sim.changed);
  TEST_ASSERT_EQUAL_STRING("The meter is switched off.", sim_screen());
  TEST_ASSERT_EQUAL(0, litDots());
  TEST_ASSERT_EQUAL(0, changesWhile(switchedOff(kUntouched), 1000));

  holdFor(sim, kUntouched, kLookMs);
  TEST_ASSERT_TRUE(sim.changed);
  TEST_ASSERT_SHOWS("lightmeat");
  TEST_ASSERT_GREATER_THAN(0, litDots());
}

// Just switched on, at f/9 and +0.3 of compensation, with no calibration.
// The meter keeps two blocks, its settings and its calibration, each under a
// name of its own. Once the switch-on picture is over the calibration is set
// to +0.2, two clicks of its open row, and the aperture to f/10, a click on
// from f/9, and the meter is left to sleep, which stores both. The knob wakes
// it and changes nothing. It has both only if the adapter kept each block
// under its own name: with one kept in the other's place, the one stored
// first would be gone, and the meter would wake at f/8 or with no
// calibration.
void test_each_block_the_meter_stores_is_kept_under_its_own_name(void) {
  holdFor(sim, kUntouched, 1100);
  pressSettingsButton(sim);
  turnToRow("Calibrate");
  TEST_ASSERT_SHOWS("Calibrate not set");
  click(sim);
  turn(sim, 2);
  TEST_ASSERT_SHOWS("Calibrate +0.2 (open)");
  click(sim);
  pressSettingsButton(sim);
  turn(sim, 1);
  TEST_ASSERT_SHOWS("f/10,");

  holdFor(sim, kUntouched, 61000);
  TEST_ASSERT_SHOWS("asleep");
  turn(sim, 1);
  TEST_ASSERT_SHOWS("f/10,");
  holdFor(sim, kUntouched, kPressMs);
  pressSettingsButton(sim);
  turnToRow("Calibrate");
  TEST_ASSERT_SHOWS("Calibrate +0.2");
}

// In the settings, on calibration's row, woken less than a second ago. The
// page's battery is a cell not long off its charger until the page says
// otherwise, 3.90 V, which the third page of the diagnostics screen shows
// once the meter has been awake a second and has read it. The voltage the
// page sets is what the meter next reads, within a second, from a pin that
// has half of it: 3.42 V is a battery that is low, and 0.02 V, which the
// page sets for a meter built without the three parts that bring the battery
// to its pin, is no battery.
void test_the_battery_the_page_sets_is_the_voltage_the_meter_reads(void) {
  turnToRow("Diagnostics");
  click(sim);
  click(sim);
  click(sim);
  holdFor(sim, kUntouched, 1000);
  TEST_ASSERT_SHOWS("Battery 3.90 V");

  sim_battery(3420);
  holdFor(sim, kUntouched, 1000);
  TEST_ASSERT_SHOWS("Battery low 3.42 V");

  sim_battery(20);
  holdFor(sim, kUntouched, 1000);
  TEST_ASSERT_SHOWS("No battery 0.02 V");
}

int main(void) {
  loadThePage();
  UNITY_BEGIN();
  RUN_TEST(test_a_page_just_loaded_shows_the_switch_on_picture);
  RUN_TEST(test_the_meters_clock_starts_at_the_first_look);
  RUN_TEST(test_the_scene_the_page_sets_is_the_light_the_meter_reads);
  RUN_TEST(test_a_look_says_that_the_screen_changed_only_when_it_did);
  RUN_TEST(test_each_control_reaches_the_meter_as_itself);
  RUN_TEST(test_falling_asleep_is_a_change_to_a_dark_screen);
  RUN_TEST(test_what_the_meter_stored_is_given_back_when_it_wakes);
  RUN_TEST(test_a_button_kept_pressed_is_passed_on_as_pressed_at_every_look);
  RUN_TEST(test_switching_off_a_sleeping_meter_is_a_change_and_is_said_as_off);
  RUN_TEST(test_each_block_the_meter_stores_is_kept_under_its_own_name);
  RUN_TEST(test_the_battery_the_page_sets_is_the_voltage_the_meter_reads);
  return UNITY_END();
}
