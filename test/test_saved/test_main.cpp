#include <unity.h>

#include <cmath>
#include <cstring>

#include "saved.h"
#include "screen.h"

// The meter must wake as it was, with the knob back on the set value
// (docs/spec-v1.md, "Power and memory"), and must never trust what it reads
// back from memory.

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
  click(meter);
  turn(meter, -3);  // rated ISO 50
  click(meter);  // round past the set value and compensation to the camera
  click(meter);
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

// Loads a film in the selected camera as the user would: in the settings,
// turning the knob on the film until it comes up.
void load(Meter& meter, const char* name) {
  hold(meter);
  click(meter);
  for (int i = 0; i < 100 && std::strcmp(loadedFilm(meter).name, name) != 0; i++) turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING(name, loadedFilm(meter).name);
  hold(meter);
}

Meter savedAndRestored(const Meter& meter) {
  Saved saved = saveMeter(meter);
  return restoreMeter(&saved, sizeof saved);
}

// The whole screen: every piece and the highlight. A failure says what the
// second meter shows.
void assertSameScreen(const Meter& expected, const Meter& actual) {
  ScreenText shown = screenText(actual);
  TEST_ASSERT_TRUE_MESSAGE(screenText(expected) == shown, screenWords(shown).c_str());
}

}  // namespace

void test_a_meter_wakes_as_it_was_with_the_knob_back_on_the_set_value(void) {
  Meter before = usedMeter();
  TEST_ASSERT_EQUAL_STRING("3 Custom 2", screenText(before).topLeft.c_str());
  TEST_ASSERT_TRUE(screenText(before).highlighted == Piece::TopLeft);  // the knob is on the camera

  Meter after = savedAndRestored(before);
  TEST_ASSERT_TRUE(screenText(after).highlighted == Piece::MiddleLeft);

  // The knob apart, every camera shows what it showed before, and so does each
  // item of its settings.
  before.field = Field::SetValue;
  for (int camera = 0; camera < kCameraCount; camera++) {
    before.selectedCamera = camera;
    after.selectedCamera = camera;
    assertSameScreen(before, after);
    for (int setting = 0; setting < kSettingCount; setting++) {
      Meter was = before, is = after;
      was.inSettings = is.inSettings = true;
      was.setting = is.setting = static_cast<Setting>(setting);
      assertSameScreen(was, is);
    }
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
  const CameraSlot& slot = restored.cameras[0];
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

// A film is stored as its name and not as its place in the list, so that
// adding a film to the list cannot change what a stored camera has loaded.
void test_a_loaded_film_is_stored_as_its_name(void) {
  Meter meter = newMeter();
  load(meter, "Tri-X 400");
  Saved saved = saveMeter(meter);
  TEST_ASSERT_EQUAL_STRING("Tri-X 400", saved.cameras[0].film);

  Meter restored = restoreMeter(&saved, sizeof saved);
  TEST_ASSERT_EQUAL_STRING("Tri-X 400", loadedFilm(restored).name);
  TEST_ASSERT_EQUAL_FLOAT(400.0f, restored.cameras[0].camera.ratedIso);

  // A custom film too. Camera 3 of the used meter has Custom 2 loaded.
  Saved used = saveMeter(usedMeter());
  TEST_ASSERT_EQUAL_STRING("Custom 2", used.cameras[2].film);
}

// A stored film this firmware does not know, as after a film is renamed, is
// treated as if the first film had just been loaded: that film, the rated ISO
// at its box speed, compensation kept. The first film is Acros II, ISO 100.
void test_a_stored_film_that_is_not_known_gives_the_first_film(void) {
  Meter meter = newMeter();
  load(meter, "HP5+");  // rated ISO 400
  click(meter);
  turn(meter, 3);  // compensation +1

  // The block as a firmware that had a film called Kodachrome would have left
  // it. Only the meter's own code knows how the check is worked out, so the
  // right one is found by trying each: with a wrong check the meter starts as
  // new, and a new meter has no compensation.
  Saved saved = saveMeter(meter);
  std::strncpy(saved.cameras[0].film, "Kodachrome", sizeof saved.cameras[0].film);
  Meter restored = newMeter();
  for (int check = 0; check <= 0xFFFF && restored.cameras[0].camera.compensationStops == 0.0f; check++) {
    saved.check = static_cast<uint16_t>(check);
    restored = restoreMeter(&saved, sizeof saved);
  }

  TEST_ASSERT_EQUAL_STRING("Acros II", loadedFilm(restored).name);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, restored.cameras[0].camera.ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, restored.cameras[0].camera.compensationStops);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_meter_wakes_as_it_was_with_the_knob_back_on_the_set_value);
  RUN_TEST(test_a_block_that_cannot_be_trusted_gives_a_new_meter);
  RUN_TEST(test_a_stored_value_off_its_scale_is_moved_onto_it);
  RUN_TEST(test_a_loaded_film_is_stored_as_its_name);
  RUN_TEST(test_a_stored_film_that_is_not_known_gives_the_first_film);
  return UNITY_END();
}
