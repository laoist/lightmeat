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

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_result_left_alone_is_worked_out_only_when_the_battery_is_read);
  RUN_TEST(test_with_a_low_battery_it_is_worked_out_for_the_marks_turns_too);
  return UNITY_END();
}
