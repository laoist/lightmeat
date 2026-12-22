// SPDX-License-Identifier: GPL-3.0-or-later

// The exposure sums, with a count of how often they are asked for. The real
// ones are compiled in here under other names, and the two below stand in
// front of them: the linker then has no need of lib/exposure's own.
#define expose realExpose
#define evFromLux realEvFromLux
#include "../../lib/exposure/exposure.cpp"
#undef expose
#undef evFromLux

Exposure expose(float ev, const Camera& camera);
float evFromLux(float lux, float calibrationStops);

#include <unity.h>

#include "driver_unity.h"
#include "run.h"

// How much work the meter does while it is left alone. It looks at its
// controls all the time it is awake, so what it does at every look it does
// for nothing.

namespace {
int exposures = 0;
}  // namespace

Exposure expose(float ev, const Camera& camera) {
  exposures++;
  return realExpose(ev, camera);
}
float evFromLux(float lux, float calibrationStops) { return realEvFromLux(lux, calibrationStops); }

void setUp(void) {}
void tearDown(void) {}

namespace {
// The exposures worked out in ten seconds, a thousand looks, of a meter that
// shows a result and is left alone.
int exposuresInTenIdleSeconds(uint16_t batteryMillivolts) {
  FakeParts parts;
  parts.batteryMillivolts = batteryMillivolts;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 1200);  // the battery is first read after a second
  parts.lux = 862.0f;              // sunny 16: at f/8 and ISO 100 it is 1/500
  pressReadingButton(run);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());
  exposures = 0;
  holdFor(run, kUntouched, 10000);
  TEST_ASSERT_EQUAL_STRING("1/500", parts.shown.large.c_str());
  return exposures;
}
}  // namespace

// Nothing changes a result that is left alone, but the battery is read once a
// second, and may be found low: the screen is worked out then, to see, which
// is ten times in ten seconds.
void test_a_result_left_alone_is_worked_out_only_when_the_battery_is_read(void) {
  TEST_ASSERT_EQUAL(10, exposuresInTenIdleSeconds(3900));
}

// With the battery low the battery mark takes turns with the rated ISO, two
// changes every four seconds (docs/spec-v1.md): at 3, 4, 7 and 8 seconds. The
// screen is worked out for each of those four too.
void test_with_a_low_battery_it_is_worked_out_for_the_marks_turns_too(void) {
  TEST_ASSERT_EQUAL(10 + 4, exposuresInTenIdleSeconds(3300));
}

// A warning is given no turn while the knob is on what it would stand in for.
// Its turn is then not asked about at every look: once in three seconds, which
// is at 3, 6 and 9, besides each read of the battery. First a low battery with
// the knob on the rated ISO, three clicks on from the set value. The clicks have
// the meter stored, 3 seconds after the last, and it is worked out then too.
void test_a_low_battery_with_the_knob_on_the_iso_is_not_worked_out_at_every_look(void) {
  FakeParts parts;
  parts.batteryMillivolts = 3300;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 1200);
  pressReadingButton(run);
  for (int i = 0; i < 3; i++) click(run);
  TEST_ASSERT_TRUE(parts.shown.batteryLow);
  exposures = 0;
  holdFor(run, kUntouched, 10000);
  TEST_ASSERT_FALSE(parts.shown.batteryMark);
  TEST_ASSERT_EQUAL(10 + 3 + 1, exposures);
}

// And a failed store with the knob on the camera, two clicks on. The store is
// tried 3 and 13 seconds after the last click, and the ten seconds are the ones
// from 13.5, between the second try and the third.
void test_a_failed_store_with_the_knob_on_the_camera_is_not_worked_out_at_every_look(void) {
  FakeParts parts;
  parts.storesToFail = kEveryStore;
  RunDriver run(parts);
  run.start(Woke::OtherControl);
  holdFor(run, kUntouched, 1200);
  pressReadingButton(run);
  for (int i = 0; i < 2; i++) click(run);
  holdFor(run, kUntouched, 13500);
  TEST_ASSERT_EQUAL(2, parts.failedWrites);
  TEST_ASSERT_TRUE(parts.shown.storeFailed);
  exposures = 0;
  holdFor(run, kUntouched, 10000);
  TEST_ASSERT_FALSE(parts.shown.storeFailedShows);
  TEST_ASSERT_EQUAL(10 + 3, exposures);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_result_left_alone_is_worked_out_only_when_the_battery_is_read);
  RUN_TEST(test_with_a_low_battery_it_is_worked_out_for_the_marks_turns_too);
  RUN_TEST(test_a_low_battery_with_the_knob_on_the_iso_is_not_worked_out_at_every_look);
  RUN_TEST(test_a_failed_store_with_the_knob_on_the_camera_is_not_worked_out_at_every_look);
  return UNITY_END();
}
