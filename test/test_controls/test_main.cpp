#include <unity.h>

#include "controls.h"

// What using the controls does, as the firmware's loop and the simulator both
// see it (docs/spec-v1.md, "Screen and controls" and "Power and memory").

void setUp(void) {}
void tearDown(void) {}

namespace {

const ControlStates kUntouched = {false, false, false, 0};
const ControlStates kReadingButtonDown = {true, false, false, 0};
const ControlStates kKnobPushed = {false, true, false, 0};

ControlStates turned(int clicks) { return {false, false, false, clicks}; }

// Controls that have finished waking, with nothing pressed, at time 100.
Controls settledControls(Meter& meter) {
  Controls controls = wakeControls(0);
  useControls(meter, controls, kUntouched, 100);
  return controls;
}

// Holds the controls in one state from `fromMs` to `toMs`, looked at every
// 10 ms as the loop would, and says whether anything was asked for meanwhile.
Todo holdFor(Meter& meter, Controls& controls, const ControlStates& states, uint32_t fromMs,
             uint32_t toMs) {
  Todo asked{};
  for (uint32_t ms = fromMs; ms <= toMs; ms += 10) {
    Todo todo = useControls(meter, controls, states, ms);
    asked.takeReading |= todo.takeReading;
    asked.redraw |= todo.redraw;
    asked.store |= todo.store;
    asked.sleep |= todo.sleep;
  }
  return asked;
}

}  // namespace

void test_the_reading_button_asks_for_a_reading_and_the_knob_changes_the_meter(void) {
  Meter meter = newMeter();
  Controls controls = settledControls(meter);

  Todo todo = useControls(meter, controls, turned(1), 200);
  TEST_ASSERT_EQUAL_FLOAT(9.0f, meter.cameras[0].camera.fNumber);
  TEST_ASSERT_TRUE(todo.redraw);
  TEST_ASSERT_FALSE(todo.takeReading);

  // A click moves on to compensation; a hold opens the settings.
  holdFor(meter, controls, kKnobPushed, 300, 400);
  holdFor(meter, controls, kUntouched, 410, 500);
  TEST_ASSERT_TRUE(meter.field == Field::Compensation);
  holdFor(meter, controls, kKnobPushed, 600, 1400);
  TEST_ASSERT_TRUE(meter.inSettings);
  holdFor(meter, controls, kUntouched, 1410, 1500);

  todo = holdFor(meter, controls, kReadingButtonDown, 1600, 1700);
  TEST_ASSERT_TRUE(todo.takeReading);
}

// The press or turn that woke the meter must do nothing more.
void test_controls_in_use_as_the_meter_wakes_do_nothing_until_let_go(void) {
  Meter meter = newMeter();
  Controls controls = wakeControls(0);

  Todo todo = holdFor(meter, controls, kReadingButtonDown, 10, 500);
  TEST_ASSERT_FALSE(todo.takeReading);
  todo = holdFor(meter, controls, {false, false, true, 2}, 510, 600);  // the knob, mid-turn
  TEST_ASSERT_EQUAL_FLOAT(8.0f, meter.cameras[0].camera.fNumber);

  // Let go, and the next press counts.
  holdFor(meter, controls, kUntouched, 610, 700);
  todo = holdFor(meter, controls, kReadingButtonDown, 710, 800);
  TEST_ASSERT_TRUE(todo.takeReading);
}

// A button pressed in a bag, or a knob left between clicks, must not hold the
// meter up for ever.
void test_a_control_stuck_as_the_meter_wakes_is_waited_for_only_2_seconds(void) {
  Meter meter = newMeter();
  Controls controls = wakeControls(0);

  TEST_ASSERT_FALSE(holdFor(meter, controls, kReadingButtonDown, 10, 1900).takeReading);
  TEST_ASSERT_TRUE(holdFor(meter, controls, kReadingButtonDown, 1910, 2200).takeReading);
}

// Storing wears the board's memory a little, so it waits until the knob has
// been left alone for 3 seconds, and happens once.
void test_a_change_is_stored_3_seconds_after_the_last_touch(void) {
  Meter meter = newMeter();
  Controls controls = settledControls(meter);
  TEST_ASSERT_FALSE(holdFor(meter, controls, kUntouched, 110, 5000).store);  // nothing to store

  useControls(meter, controls, turned(1), 6000);
  useControls(meter, controls, turned(1), 7000);
  TEST_ASSERT_FALSE(holdFor(meter, controls, kUntouched, 7010, 9990).store);
  TEST_ASSERT_TRUE(holdFor(meter, controls, kUntouched, 10000, 10010).store);
  TEST_ASSERT_FALSE(holdFor(meter, controls, kUntouched, 10020, 20000).store);
}

void test_the_meter_is_sent_to_sleep_after_30_seconds_unless_set_not_to(void) {
  Meter meter = newMeter();
  Controls controls = settledControls(meter);
  useControls(meter, controls, turned(1), 1000);
  TEST_ASSERT_FALSE(holdFor(meter, controls, kUntouched, 1010, 30990).sleep);
  TEST_ASSERT_TRUE(holdFor(meter, controls, kUntouched, 31000, 31010).sleep);

  // Set never to sleep, it still stores what changed: a flat battery must not
  // lose it.
  Meter awake = newMeter();
  awake.sleeps = false;
  Controls awakeControls = settledControls(awake);
  useControls(awake, awakeControls, turned(1), 1000);
  Todo todo = holdFor(awake, awakeControls, kUntouched, 1010, 90000);
  TEST_ASSERT_FALSE(todo.sleep);
  TEST_ASSERT_TRUE(todo.store);
}

// A reading in the dark takes seconds. They do not count towards sleeping.
void test_the_time_a_reading_takes_does_not_count_towards_sleeping(void) {
  Meter meter = newMeter();
  Controls controls = settledControls(meter);
  holdFor(meter, controls, kReadingButtonDown, 200, 300);
  readingTaken(controls, 5000);
  TEST_ASSERT_FALSE(holdFor(meter, controls, kUntouched, 5010, 34990).sleep);
  TEST_ASSERT_TRUE(holdFor(meter, controls, kUntouched, 35000, 35010).sleep);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_the_reading_button_asks_for_a_reading_and_the_knob_changes_the_meter);
  RUN_TEST(test_controls_in_use_as_the_meter_wakes_do_nothing_until_let_go);
  RUN_TEST(test_a_control_stuck_as_the_meter_wakes_is_waited_for_only_2_seconds);
  RUN_TEST(test_a_change_is_stored_3_seconds_after_the_last_touch);
  RUN_TEST(test_the_meter_is_sent_to_sleep_after_30_seconds_unless_set_not_to);
  RUN_TEST(test_the_time_a_reading_takes_does_not_count_towards_sleeping);
  return UNITY_END();
}
