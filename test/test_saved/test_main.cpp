#include <unity.h>

#include <cmath>
#include <cstring>

#include "saved.h"
#include "screen.h"

// The meter must wake as it was, with the knob back where it rests
// (docs/spec-v1.md, "Power and memory"), and must never trust what it reads
// back from memory.

void setUp(void) {}
void tearDown(void) {}

namespace {

// Locks the selected camera: the lock is the third row of the settings, and a
// click flips it.
void lock(Meter& meter) {
  pressSettingsButton(meter);
  turn(meter, 2);
  click(meter);
  pressSettingsButton(meter);
}

// A meter with something other than the starting value everywhere.
Meter usedMeter() {
  Meter meter = newMeter();
  turn(meter, 6);  // camera 1: f/16
  lock(meter);     // and locked, which moves the knob on to compensation
  pressSettingsButton(meter);
  turn(meter, 3);
  click(meter);    // its fastest speed, the fourth row
  turn(meter, 4);  // four speeds slower than 1/8000: 1/500
  pressSettingsButton(meter);
  pressSettingsButton(meter);
  turn(meter, 4);  // compensation +1.3
  click(meter);
  click(meter);
  turn(meter, -3);  // rated ISO 50
  click(meter);  // round past the locked set value to compensation, then the camera
  click(meter);
  turn(meter, 2);  // on to camera 3
  pressSettingsButton(meter);
  click(meter);     // the list of films
  turn(meter, -3);  // back from the first film to Custom 2
  click(meter);     // loaded, and the main screen again
  pressSettingsButton(meter);
  turn(meter, 1);
  click(meter);  // camera 3 sets the time
  turn(meter, 2);
  click(meter);
  turn(meter, 5);  // its fastest speed: 1/250
  click(meter);
  turn(meter, 2);  // past its aperture
  click(meter);  // the list of custom films
  turn(meter, 1);
  click(meter);    // Custom 2's numbers, with the knob on the first
  turn(meter, 6);  // its box speed: 400, and with it camera 3's rated ISO
  click(meter);
  turn(meter, 2);  // its threshold: 4 s
  click(meter);
  turn(meter, 31);  // its exponent: 1.31
  pressSettingsButton(meter);  // back to the list of custom films
  pressSettingsButton(meter);  // and to the settings
  turn(meter, 1);
  click(meter);  // never sleeps
  turn(meter, 1);
  click(meter);
  turn(meter, -7);  // calibration -0.7
  pressSettingsButton(meter);  // back to the list
  pressSettingsButton(meter);  // and to the main screen
  takeReading(meter, 58.9f);
  return meter;
}

// Loads a film in the selected camera as the user would: the settings open on
// the film row, a click opens the list of films, turning moves through it and
// a click loads the film the highlight is on.
void load(Meter& meter, const char* name) {
  pressSettingsButton(meter);
  click(meter);
  for (int i = 0; i < 100; i++) {
    ScreenText screen = screenText(meter);
    if (screen.rows[screen.highlightedRow].name == name) break;
    turn(meter, 1);
  }
  click(meter);
  TEST_ASSERT_EQUAL_STRING(name, loadedFilm(meter).name);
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
  // row of its settings.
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
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, after.cameras[0].camera.fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, after.cameras[1].camera.fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 250.0f, after.cameras[2].camera.fastestSeconds);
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
  // An aperture is a marking of the scale below f/32, and from there up any
  // whole number. Nothing on the meter makes f/5.7, so it goes to the nearest
  // marking, f/5.6. An aperture that is not a number gets a new meter's, f/8.
  // An exact aperture, f/300, is kept, and not moved to the nearest marking,
  // f/287.
  meter.cameras[1].camera.fNumber = 5.7f;
  meter.cameras[2].camera.fNumber = NAN;
  meter.cameras[3].camera.fNumber = 300.0f;
  // A fastest speed is one of the shutter speeds, 1/8000 to 1 s. One that is
  // zero or less, or not a number, gets a new meter's, which is 1/8000. One
  // off the slow end of the scale goes to that end, 1 s, and a set time
  // longer than that is left alone.
  meter.cameras[0].camera.fastestSeconds = 0.0f;
  meter.cameras[1].camera.fastestSeconds = 1e9f;
  meter.cameras[1].camera.seconds = 4.0f;
  meter.cameras[2].camera.fastestSeconds = NAN;
  // A set time faster than the camera's fastest speed is brought to it: the
  // knob could not have set 1/1000 on a camera that stops at 1/30.
  meter.cameras[3].camera.fastestSeconds = 1.0f / 30.0f;
  meter.cameras[3].camera.seconds = 1.0f / 1000.0f;
  meter.customFilms[0].boxSpeed = 1e9f;
  meter.customFilms[0].reciprocity = {0.0f, NAN};
  meter.calibrationStops = 40.0f;
  meter.hasReading = true;
  meter.lux = -5.0f;

  Meter restored = savedAndRestored(meter);

  TEST_ASSERT_EQUAL(0, restored.selectedCamera);
  const CameraSlot& slot = restored.cameras[0];
  TEST_ASSERT_EQUAL_FLOAT(1024.0f, slot.camera.fNumber);
  TEST_ASSERT_EQUAL_FLOAT(5.6f, restored.cameras[1].camera.fNumber);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, restored.cameras[2].camera.fNumber);
  TEST_ASSERT_TRUE(restored.cameras[3].camera.fNumber == 300.0f);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, slot.camera.seconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, slot.camera.ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, slot.camera.compensationStops);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, slot.camera.fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, restored.cameras[1].camera.fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(4.0f, restored.cameras[1].camera.seconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, restored.cameras[2].camera.fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, restored.cameras[3].camera.fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, restored.cameras[3].camera.seconds);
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

// Cameras 1 and 3 are locked, and 2 and 4 are not. The meter wakes on camera
// 3, so with the knob on compensation, which shows even at zero while the
// knob is on it. On camera 2 the knob rests on the set value.
void test_the_lock_is_stored_and_comes_back_for_each_camera_on_its_own(void) {
  Meter meter = newMeter();
  lock(meter);
  click(meter);  // from compensation to the camera
  turn(meter, 2);
  lock(meter);
  TEST_ASSERT_EQUAL_STRING("3 Acros II", screenText(meter).topLeft.c_str());

  Meter restored = savedAndRestored(meter);
  TEST_ASSERT_TRUE(restored.cameras[0].locked);
  TEST_ASSERT_FALSE(restored.cameras[1].locked);
  TEST_ASSERT_TRUE(restored.cameras[2].locked);
  TEST_ASSERT_FALSE(restored.cameras[3].locked);

  TEST_ASSERT_EQUAL_STRING("3 Acros II", screenText(restored).topLeft.c_str());
  TEST_ASSERT_TRUE(screenText(restored).highlighted == Piece::MiddleRight);
  TEST_ASSERT_EQUAL_STRING("0.0", screenText(restored).middleRight.c_str());

  turn(meter, -1);  // the knob is still on the camera: back to camera 2
  TEST_ASSERT_EQUAL_STRING("2 Acros II", screenText(meter).topLeft.c_str());
  TEST_ASSERT_TRUE(screenText(savedAndRestored(meter)).highlighted == Piece::MiddleLeft);
}

// Each camera's fastest speed changed what the block holds, so its layout
// number went from 4 to 5. The exact aperture left it at 5: the block holds
// what it held, and every aperture stored before is read as it was. A block
// with any other number is not read, whatever its check: here the number the
// firmware before the fastest speed wrote, with every check there is.
void test_a_block_from_another_layout_gives_a_new_meter(void) {
  Saved saved = saveMeter(usedMeter());
  TEST_ASSERT_EQUAL(5, saved.layout);

  saved.layout = 4;
  for (int check = 0; check <= 0xFFFF; check++) {
    saved.check = static_cast<uint16_t>(check);
    assertSameScreen(newMeter(), restoreMeter(&saved, sizeof saved));
  }
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_meter_wakes_as_it_was_with_the_knob_back_on_the_set_value);
  RUN_TEST(test_a_block_that_cannot_be_trusted_gives_a_new_meter);
  RUN_TEST(test_a_stored_value_off_its_scale_is_moved_onto_it);
  RUN_TEST(test_a_loaded_film_is_stored_as_its_name);
  RUN_TEST(test_a_stored_film_that_is_not_known_gives_the_first_film);
  RUN_TEST(test_the_lock_is_stored_and_comes_back_for_each_camera_on_its_own);
  RUN_TEST(test_a_block_from_another_layout_gives_a_new_meter);
  return UNITY_END();
}
