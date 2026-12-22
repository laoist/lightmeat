// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cstdint>
#include <cstring>

#include "chip.h"
#include "display.h"
#include "driver_unity.h"

// The simulator's adapter, web/sim.cpp, built for this computer: what it does
// that nothing else does. It sets the fake parts as the page asks, starts the
// meter's clock at the first look, passes each control on as itself, says
// whether the screen changed, and gives the page the screen as dots and as
// words. A test here works the meter only as far as it takes to see one of
// those. What the meter does with a control has its own tests, and that the
// browser's build behaves is for the page's check (web/smoke.js).
//
// The parts behind the adapter are the fake parts every suite runs the meter
// on (lib/meter/fake_parts.h). What the page can ask of them is a scene, a
// battery, a sensor that is gone, a light that never holds steady, a memory
// that will not store and one that forgets what it held. Each is seen here to
// reach the meter: that what the meter stored comes back when it wakes, each
// of its two blocks under its own name, and that each fault is said as the
// meter says it.
//
// The adapter is the file itself, taken in whole below, with the stand-in for
// Emscripten's header that is beside this file. Its main() powers the meter
// up, as loading the page does. It has another name here, so that this suite
// can have a main of its own and call it.
//
// The tests use what the page uses and nothing inside the adapter: sim_scene,
// sim_battery, sim_no_sensor, sim_unsteady, sim_no_storing, sim_forget,
// sim_step, sim_dots and sim_screen.
#define main loadThePage
#include "../../web/sim.cpp"
#undef main

void setUp(void) {}
void tearDown(void) {}

namespace {

// Drives the adapter as the tests' driver drives a run or a chip
// (test/driver.h), so a hold, a press and a turn here are the driver's own.
// The page's parts are fake parts of the adapter's own, inside it, so the fake
// parts do one thing here: they hold the controls as the driver last put them. The scene is set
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
  TEST_ASSERT_SHOWS("f/8 (highlighted),");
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
  TEST_ASSERT_SHOWS("f/9");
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
  TEST_ASSERT_SHOWS("f/9");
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
  TEST_ASSERT_SHOWS("f/9");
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
  TEST_ASSERT_SHOWS("f/10");

  holdFor(sim, kUntouched, 61000);
  TEST_ASSERT_SHOWS("asleep");
  turn(sim, 1);
  TEST_ASSERT_SHOWS("f/10");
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

// On the third page of the diagnostics screen, which reads the scene again
// about once a second: EV 15, and with the +0.2 of calibration EV 15.2. The
// page can take the sensor away. The screen's next reading then finds none,
// and its top line says "no sensor" in the light's place (docs/spec-v1.md).
// Given back, the light is read again.
//
// A sensor that goes part way through a reading has stopped answering. On
// the main screen the reading button is pressed with the sensor there, which
// begins a reading 30 ms in: 50 ms in, "..." says that one is being taken.
// The sensor is taken away then, before its counts are taken at 150 ms or
// so, and the reading says "no sensor" where it would have had a result. It
// is over 1.5 seconds on. Given back again, the next reading says it no more.
void test_a_sensor_the_page_takes_away_is_no_sensor_to_the_meter(void) {
  holdFor(sim, kUntouched, 1500);
  TEST_ASSERT_SHOWS("EV 15.2");

  sim_no_sensor(1);
  holdFor(sim, kUntouched, 1500);
  TEST_ASSERT_SHOWS("no sensor");
  TEST_ASSERT_DOES_NOT_SHOW("EV 15.2");

  sim_no_sensor(0);
  holdFor(sim, kUntouched, 1500);
  TEST_ASSERT_SHOWS("EV 15.2");

  pressSettingsButton(sim);
  pressSettingsButton(sim);
  holdFor(sim, kReadingButtonDown, 50);
  TEST_ASSERT_SHOWS("...");
  sim_no_sensor(1);
  holdFor(sim, kUntouched, 200);
  TEST_ASSERT_SHOWS("no sensor");

  holdFor(sim, kUntouched, 1500);
  sim_no_sensor(0);
  pressReadingButton(sim);
  TEST_ASSERT_DOES_NOT_SHOW("no sensor");
}

// On the main screen, with a result. The page can make the light one that
// never holds steady. Its sensor then counts as the fake one does for such a
// light (lib/meter/fake_parts.h): 50 at gains 1/8 and 1/4, and 3000 at gain 1,
// which is 201.6 lux there and starts the reading again at every third
// counts (test_sensor works it). A reading takes fourteen counts at most,
// and here each is taken 150 ms after the sensor is set (kReadingMs), so the
// reading is over 2100 ms after it begins, which is 30 ms into the press:
// 2.2 seconds after the press began it says "unsteady" where the result
// would be (docs/spec-v1.md). With the light steady again the next reading
// is of the scene, and is over within its press, as one of an unsteady light
// could not be: it is no longer being taken, and it does not say "unsteady".
void test_a_light_the_page_makes_unsteady_runs_a_reading_out_of_tries(void) {
  sim_unsteady(1);
  holdFor(sim, kReadingButtonDown, kPressMs);
  holdFor(sim, kUntouched, 2200 - kPressMs);
  TEST_ASSERT_SHOWS("unsteady");

  sim_unsteady(0);
  pressReadingButton(sim);
  TEST_ASSERT_DOES_NOT_SHOW("...");
  TEST_ASSERT_DOES_NOT_SHOW("unsteady");
}

// On the main screen at f/10, which the memory holds. The page can have the
// memory refuse to store. A click of turning then sets f/11, which the meter
// tries to store 3 seconds after the last touch, and the first page of the
// diagnostics screen says "Store failed" in its last line: the adapter
// answered that the block was not stored (docs/spec-v1.md). Left to sleep
// and woken by the knob, the meter is as it was last stored, at f/10: the
// adapter kept nothing of what it refused. With the memory storing again,
// f/11 is kept through a sleep.
void test_a_memory_the_page_has_refuse_keeps_nothing_and_answers_so(void) {
  sim_no_storing(1);
  turn(sim, 1);
  TEST_ASSERT_SHOWS("f/11");
  pressSettingsButton(sim);
  turnToRow("Diagnostics");
  click(sim);
  holdFor(sim, kUntouched, 3000);
  TEST_ASSERT_SHOWS("Store failed");

  pressSettingsButton(sim);
  pressSettingsButton(sim);
  holdFor(sim, kUntouched, 61000);
  TEST_ASSERT_SHOWS("asleep");
  turn(sim, 1);
  TEST_ASSERT_SHOWS("f/10");

  sim_no_storing(0);
  holdFor(sim, kUntouched, kPressMs);
  turn(sim, 1);
  TEST_ASSERT_SHOWS("f/11");
  holdFor(sim, kUntouched, 61000);
  TEST_ASSERT_SHOWS("asleep");
  turn(sim, 1);
  TEST_ASSERT_SHOWS("f/11");
}

// Awake on the main screen at f/11, with a calibration of +0.2, and the
// memory holds both, each in its own block. The page can have the memory
// forget all it holds. A meter reads its memory only as it starts, so it is
// switched off first, and on again once the memory is empty: with nothing
// given back it is a new meter, at f/8 once the switch-on picture's second is
// over, and with no calibration (docs/spec-v1.md). With either block kept,
// it would be at f/11 or have its +0.2.
void test_a_memory_the_page_has_forget_gives_nothing_back(void) {
  holdFor(sim, switchedOff(kUntouched), kLookMs);
  sim_forget();
  holdFor(sim, kUntouched, 1100);
  TEST_ASSERT_SHOWS("f/8");

  pressSettingsButton(sim);
  turnToRow("Calibrate");
  TEST_ASSERT_SHOWS("Calibrate not set");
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
  RUN_TEST(test_a_sensor_the_page_takes_away_is_no_sensor_to_the_meter);
  RUN_TEST(test_a_light_the_page_makes_unsteady_runs_a_reading_out_of_tries);
  RUN_TEST(test_a_memory_the_page_has_refuse_keeps_nothing_and_answers_so);
  RUN_TEST(test_a_memory_the_page_has_forget_gives_nothing_back);
  return UNITY_END();
}
