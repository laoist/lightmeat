#include <unity.h>

#include <cmath>
#include <cstring>

#include "saved.h"
#include "screen.h"

// The meter must wake exactly as it was (docs/spec-v1.md, "Power and memory"),
// and must never trust what it reads back from memory.

void setUp(void) {}
void tearDown(void) {}

namespace {

// A meter with something other than the starting value everywhere.
Meter usedMeter() {
  Meter meter = newMeter();
  turn(meter, 6);  // camera 1: f/16
  click(meter);
  turn(meter, 4);  // compensation +1.3
  click(meter);
  turn(meter, -3);  // rated ISO 200
  click(meter);
  turn(meter, 2);  // on to camera 3
  hold(meter);
  turn(meter, 1);  // camera 3 sets the time
  click(meter);
  turn(meter, -3);  // film: Custom 2
  click(meter);
  turn(meter, 6);  // its box speed: 400
  click(meter);
  turn(meter, 2);  // its threshold: 4 s
  click(meter);
  turn(meter, 31);  // its exponent: 1.31
  click(meter);
  turn(meter, 1);  // never sleeps
  click(meter);
  turn(meter, -7);  // calibration -0.7
  hold(meter);
  takeReading(meter, 58.9f);
  return meter;
}

Meter savedAndRestored(const Meter& meter) {
  Saved saved = saveMeter(meter);
  return restoreMeter(&saved, sizeof saved);
}

void assertSameScreen(const Meter& expected, const Meter& actual) {
  ScreenText a = screenText(expected), b = screenText(actual);
  TEST_ASSERT_EQUAL_STRING(a.topLeft.c_str(), b.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING(a.topRight.c_str(), b.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING(a.middleLeft.c_str(), b.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING(a.middleRight.c_str(), b.middleRight.c_str());
  TEST_ASSERT_EQUAL_STRING(a.large.c_str(), b.large.c_str());
  TEST_ASSERT_EQUAL_STRING(a.leftover.c_str(), b.leftover.c_str());
  TEST_ASSERT_EQUAL_STRING(a.reciprocityMark.c_str(), b.reciprocityMark.c_str());
  TEST_ASSERT_TRUE(a.highlighted == b.highlighted);
}

}  // namespace

void test_a_meter_wakes_exactly_as_it_was(void) {
  Meter before = usedMeter();
  TEST_ASSERT_EQUAL_STRING("3 Custom 2", screenText(before).topLeft.c_str());

  Meter after = savedAndRestored(before);

  // Every camera shows what it showed before, with the knob where it was.
  for (int camera = 0; camera < kCameraCount; camera++) {
    before.selectedCamera = camera;
    after.selectedCamera = camera;
    assertSameScreen(before, after);
  }
  // And the settings that have no place on the main screen.
  after.selectedCamera = 2;
  TEST_ASSERT_TRUE(after.cameras[2].camera.set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(400.0f, loadedFilm(after).boxSpeed);
  TEST_ASSERT_EQUAL_FLOAT(4.0f, loadedFilm(after).reciprocity.thresholdSeconds);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.31f, loadedFilm(after).reciprocity.exponent);
  TEST_ASSERT_FALSE(after.sleeps);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, -0.7f, after.calibrationStops);
  TEST_ASSERT_FALSE(after.inSettings);
}

// A damaged block, a block cut short, and memory that was never written.
void test_a_block_that_cannot_be_trusted_gives_a_new_meter(void) {
  Saved saved = saveMeter(usedMeter());

  Saved damaged = saved;
  damaged.cameras[0].fNumber = 22.0f;  // changed without the check being redone
  assertSameScreen(newMeter(), restoreMeter(&damaged, sizeof damaged));

  assertSameScreen(newMeter(), restoreMeter(&saved, sizeof saved - 4));

  uint8_t blank[sizeof(Saved)];
  std::memset(blank, 0xFF, sizeof blank);
  assertSameScreen(newMeter(), restoreMeter(blank, sizeof blank));
  std::memset(blank, 0, sizeof blank);
  assertSameScreen(newMeter(), restoreMeter(blank, sizeof blank));
}

// A block can pass its check and still hold values the knob could never have
// set, if it was written by a faulty or older build. None may reach the sums.
void test_a_stored_value_off_its_scale_is_moved_onto_it(void) {
  Meter meter = newMeter();
  meter.selectedCamera = 9;
  meter.field = static_cast<Field>(77);
  meter.cameras[0].film = 200;
  meter.cameras[0].camera.fNumber = 99999.0f;
  meter.cameras[0].camera.seconds = -1.0f;
  meter.cameras[0].camera.ratedIso = 0.0f;
  meter.cameras[0].camera.compensationStops = NAN;
  meter.customFilms[0].boxSpeed = 1e9f;
  meter.customFilms[0].reciprocity = {0.0f, NAN};
  meter.calibrationStops = 40.0f;
  meter.hasReading = true;
  meter.lux = -5.0f;

  Meter restored = savedAndRestored(meter);

  TEST_ASSERT_EQUAL(0, restored.selectedCamera);
  TEST_ASSERT_TRUE(restored.field == Field::SetValue);
  const CameraSlot& slot = restored.cameras[0];
  TEST_ASSERT_EQUAL(0, slot.film);
  TEST_ASSERT_EQUAL_FLOAT(1024.0f, slot.camera.fNumber);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, slot.camera.seconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, slot.camera.ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, slot.camera.compensationStops);
  TEST_ASSERT_EQUAL_FLOAT(6400.0f, restored.customFilms[0].boxSpeed);
  TEST_ASSERT_EQUAL_FLOAT(0.5f, restored.customFilms[0].reciprocity.thresholdSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, restored.customFilms[0].reciprocity.exponent);
  TEST_ASSERT_EQUAL_FLOAT(5.0f, restored.calibrationStops);
  TEST_ASSERT_FALSE(restored.hasReading);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_meter_wakes_exactly_as_it_was);
  RUN_TEST(test_a_block_that_cannot_be_trusted_gives_a_new_meter);
  RUN_TEST(test_a_stored_value_off_its_scale_is_moved_onto_it);
  return UNITY_END();
}
