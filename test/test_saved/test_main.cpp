// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cmath>
#include <cstring>

#include "driver_unity.h"
#include "saved.h"
#include "screen.h"

// The meter must wake with its settings as they were, with the knob back where
// it rests and with no reading (docs/spec-v1.md, "Power and memory"), and must
// never trust what it reads back from memory. Its calibration is kept apart from its settings, in a
// block of its own (docs/spec-v1.md, "Calibration"; docs/adr/0009).

void setUp(void) {}
void tearDown(void) {}

namespace {

// A meter with something other than the starting value everywhere. It goes to
// each row of the settings, and to each film, by its name (test/driver.h).
Meter usedMeter() {
  Meter meter = newMeter();
  turn(meter, 6);      // camera 1: f/16
  flipTheLock(meter);  // and locked, which moves the knob on to compensation
  pressSettingsButton(meter);
  turnTo(meter, "Fastest");
  click(meter);    // its fastest speed, open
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
  load(meter, "Custom 2");  // loaded, and the main screen again
  pressSettingsButton(meter);
  turnTo(meter, "Set");
  click(meter);  // camera 3 sets the time
  turnTo(meter, "Fastest");
  click(meter);
  turn(meter, 5);  // its fastest speed: 1/250
  click(meter);
  turnTo(meter, "Custom films");
  click(meter);  // the list of custom films
  turnTo(meter, "Custom 2");
  click(meter);    // Custom 2's numbers, with the knob on the first
  turn(meter, 6);  // its box speed: 400, and with it camera 3's rated ISO
  click(meter);
  turn(meter, 2);  // its threshold: 4 s
  click(meter);
  turn(meter, 31);  // its exponent: 1.31
  pressSettingsButton(meter);  // back to the list of custom films
  pressSettingsButton(meter);  // and to the settings
  turnTo(meter, "Sleep");
  click(meter);  // never sleeps
  turnTo(meter, "Calibrate");
  click(meter);
  turn(meter, -7);  // calibration -0.7
  pressSettingsButton(meter);  // back to the list
  pressSettingsButton(meter);  // and to the main screen
  takeReading(meter, lightOf(26.9f));
  return meter;
}

// The meter that wakes from what a meter stores: its settings from their
// block and, if it has one, its calibration from its own.
Meter savedAndRestored(const Meter& meter) {
  Saved saved = saveMeter(meter);
  Meter restored = restoreMeter(&saved, sizeof saved);
  if (std::optional<float> stops = meter.calibration.stops()) {
    SavedCalibration calibration = saveCalibration(*stops);
    restored.calibration = restoreCalibration(&calibration, sizeof calibration);
  }
  return restored;
}

// The meter a block gives once its check is right for what a test has put in
// it. Only the meter's own code knows how the check is worked out, so the
// right one is found by trying each: with a wrong check the meter starts as
// new. So the block has to hold something a new meter does not, and the test
// fails if it does not.
Meter restoredWithItsCheck(Saved saved) {
  const Saved asNew = saveMeter(newMeter());
  for (int check = 0; check <= 0xFFFF; check++) {
    saved.check = static_cast<uint16_t>(check);
    Meter restored = restoreMeter(&saved, sizeof saved);
    Saved again = saveMeter(restored);
    if (std::memcmp(&again, &asNew, sizeof again) != 0) return restored;
  }
  TEST_FAIL_MESSAGE("no check made the block one the meter reads");
  return newMeter();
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

  // The reading is not stored: the meter that had one wakes with none.
  TEST_ASSERT_TRUE(before.reading.has_value());
  TEST_ASSERT_FALSE(after.reading.has_value());

  // The knob and the reading apart, every camera shows what it showed before,
  // and so does each row of its settings.
  before.field = Field::SetValue;
  before.reading.reset();
  for (int camera = 0; camera < kCameraCount; camera++) {
    before.selectedCamera = camera;
    after.selectedCamera = camera;
    assertSameScreen(before, after);
    for (int setting = 0; setting < settingCount(); setting++) {
      Meter was = before, is = after;
      pressSettingsButton(was);
      pressSettingsButton(is);
      turn(was, setting);  // from the first row, on to each row in turn
      turn(is, setting);
      assertSameScreen(was, is);
    }
  }
  // And the settings that have no place on the main screen.
  after.selectedCamera = 2;
  TEST_ASSERT_TRUE(after.cameras[2].values().set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, after.cameras[0].values().fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, after.cameras[1].values().fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 250.0f, after.cameras[2].values().fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(400.0f, loadedFilm(after).boxSpeed);
  TEST_ASSERT_EQUAL_FLOAT(4.0f, loadedFilm(after).reciprocity.thresholdSeconds);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.31f, loadedFilm(after).reciprocity.exponent);
  TEST_ASSERT_FALSE(after.sleeps);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, -0.7f, *after.calibration.stops());
  TEST_ASSERT_TRUE(after.settings.where() == Where::MainScreen);
}

// The settings' block has no calibration in it: the meter it gives has none,
// whatever the meter that was stored had, so that nothing done to that block
// can reach the calibration.
void test_the_settings_block_holds_no_calibration(void) {
  Meter used = usedMeter();
  TEST_ASSERT_TRUE(used.calibration.stops().has_value());
  Saved saved = saveMeter(used);
  TEST_ASSERT_FALSE(restoreMeter(&saved, sizeof saved).calibration.stops().has_value());
}

// A calibration is one of the scale's figures, a tenth of a stop apart from
// -5 to +5, and comes back from its block as the figure that was set: the two
// ends, nothing added, and some between.
void test_a_calibration_comes_back_from_its_own_block(void) {
  for (float stops : {-5.0f, -0.7f, 0.0f, 0.3f, 5.0f}) {
    SavedCalibration saved = saveCalibration(stops);
    std::optional<float> restored = restoreCalibration(&saved, sizeof saved).stops();
    TEST_ASSERT_TRUE(restored.has_value());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, stops, *restored);
  }
}

// A damaged block, a block cut short, one with more after it, and memory that
// was never written or was wiped: each is no calibration, and never a figure.
// A block of nothing but zeros is not a calibration of +0.0.
void test_a_calibration_block_that_cannot_be_trusted_gives_none(void) {
  SavedCalibration saved = saveCalibration(-0.7f);

  SavedCalibration damaged = saved;
  damaged.tenths = 3;  // changed without the check being redone
  TEST_ASSERT_FALSE(restoreCalibration(&damaged, sizeof damaged).stops().has_value());

  TEST_ASSERT_FALSE(restoreCalibration(&saved, sizeof saved - 1).stops().has_value());
  SavedCalibration twice[2] = {saved, saved};
  TEST_ASSERT_FALSE(restoreCalibration(twice, sizeof twice).stops().has_value());
  TEST_ASSERT_FALSE(restoreCalibration(&saved, 0).stops().has_value());

  uint8_t neverWritten[sizeof(SavedCalibration)];
  for (uint8_t& byte : neverWritten) byte = 0xFF;
  TEST_ASSERT_FALSE(restoreCalibration(neverWritten, sizeof neverWritten).stops().has_value());
  const uint8_t wiped[sizeof(SavedCalibration)] = {};
  TEST_ASSERT_FALSE(restoreCalibration(wiped, sizeof wiped).stops().has_value());
}

// A block can pass its check and still hold a figure the knob could never
// have set, if a faulty build wrote it. A setting that is off its scale is
// moved onto it. A calibration is not: +5.0 in place of a figure nobody set
// would be a wrong reading with nothing to say so, so it is no calibration.
// Only the meter's own code knows how the check is worked out, so each figure
// is tried with every check there is: +5.1 and +40.0 are a calibration with
// none of them, and +5.0, the end of the scale, with one.
void test_a_stored_calibration_off_its_scale_is_none_and_is_not_moved_onto_it(void) {
  for (int tenths : {51, 400, -51, -32768}) {
    for (int check = 0; check <= 0xFFFF; check++) {
      SavedCalibration saved = {static_cast<int16_t>(tenths), static_cast<uint16_t>(check)};
      TEST_ASSERT_FALSE(restoreCalibration(&saved, sizeof saved).stops().has_value());
    }
  }
  int read = 0;
  for (int check = 0; check <= 0xFFFF; check++) {
    SavedCalibration saved = {50, static_cast<uint16_t>(check)};
    std::optional<float> restored = restoreCalibration(&saved, sizeof saved).stops();
    if (!restored) continue;
    read++;
    TEST_ASSERT_EQUAL_FLOAT(5.0f, *restored);
  }
  TEST_ASSERT_EQUAL(1, read);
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

// A set time longer than 60 s is stored and comes back as itself, at each of
// the ten there are (docs/spec-v1.md, "Cameras" and "Power and memory").
// Thirteen turns from a new camera's 1/125 reach 60 s.
void test_a_set_time_longer_than_60_seconds_comes_back_as_itself(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Set");
  click(meter);  // which value is set: the time
  pressSettingsButton(meter);
  turn(meter, 13);
  const char* const past60Seconds[] = {"2m", "4m", "8m", "15m", "30m",
                                       "1h", "2h", "4h", "8h",  "16h"};
  for (const char* time : past60Seconds) {
    turn(meter, 1);
    TEST_ASSERT_EQUAL_STRING(time, screenText(meter).middleLeft.c_str());
    Meter woken = savedAndRestored(meter);
    TEST_ASSERT_EQUAL_STRING(time, screenText(woken).middleLeft.c_str());
    assertSameScreen(meter, woken);
  }
}

// A block can pass its check and still hold values the knob could never have
// set, if it was written by a faulty or older build. None may reach the sums.
// No meter can be given such values to store, so they are put into the block
// a new meter stores, and its check is then made right.
void test_a_stored_value_off_its_scale_is_moved_onto_it(void) {
  Saved saved = saveMeter(newMeter());
  saved.selectedCamera = 9;
  saved.cameras[0].fNumber = 99999.0f;
  saved.cameras[0].seconds = -1.0f;
  saved.cameras[0].ratedIso = 0.0f;
  saved.cameras[0].compensationStops = NAN;
  // An aperture is a marking of the scale below f/32, and from there up any
  // whole number. Nothing on the meter makes f/5.7, so it goes to the nearest
  // marking, f/5.6. An aperture that is not a number gets a new meter's, f/8.
  // An exact aperture, f/300, is kept, and not moved to the nearest marking,
  // f/287.
  saved.cameras[1].fNumber = 5.7f;
  saved.cameras[2].fNumber = NAN;
  saved.cameras[3].fNumber = 300.0f;
  // A fastest speed is one of the shutter speeds, 1/8000 to 1 s. One that is
  // zero or less, or not a number, gets a new meter's, which is 1/8000. One
  // off the slow end of the scale goes to that end, 1 s, and a set time
  // longer than that is left alone.
  saved.cameras[0].fastestSeconds = 0.0f;
  saved.cameras[1].fastestSeconds = 1e9f;
  saved.cameras[1].seconds = 4.0f;
  saved.cameras[2].fastestSeconds = NAN;
  // A set time faster than the camera's fastest speed is brought to it: the
  // knob could not have set 1/1000 on a camera that stops at 1/30.
  saved.cameras[3].fastestSeconds = 1.0f / 30.0f;
  saved.cameras[3].seconds = 1.0f / 1000.0f;
  saved.customFilms[0] = {1e9f, 0.0f, NAN};  // its box speed, its threshold and its exponent

  Meter restored = restoredWithItsCheck(saved);

  TEST_ASSERT_EQUAL(0, restored.selectedCamera);
  const Camera& first = restored.cameras[0].values();
  TEST_ASSERT_EQUAL_FLOAT(1024.0f, first.fNumber);
  TEST_ASSERT_EQUAL_FLOAT(5.6f, restored.cameras[1].values().fNumber);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, restored.cameras[2].values().fNumber);
  TEST_ASSERT_TRUE(restored.cameras[3].values().fNumber == 300.0f);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, first.seconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, first.ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, first.compensationStops);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, first.fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, restored.cameras[1].values().fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(4.0f, restored.cameras[1].values().seconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, restored.cameras[2].values().fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, restored.cameras[3].values().fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, restored.cameras[3].values().seconds);
  TEST_ASSERT_EQUAL_FLOAT(6400.0f, restored.customFilms[0].boxSpeed);
  TEST_ASSERT_EQUAL_FLOAT(0.5f, restored.customFilms[0].reciprocity.thresholdSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, restored.customFilms[0].reciprocity.exponent);
}

// A reading is not stored, whatever became of it (docs/spec-v1.md, "Reading":
// the screen shows a result only from a reading taken in this waking). The
// block a meter stores is the same, byte for byte, with no reading, with a
// light it stands behind and with each of the other four ways a reading ends,
// and the meter that wakes from it has no reading: "--". 862.0 lux is sunny
// 16, where f/16 at ISO 100 wants 1/125.
void test_a_reading_is_not_stored_whatever_became_of_it(void) {
  Meter meter = newMeter();
  turn(meter, 6);  // f/16, so that the block is not a new meter's
  const Saved without = saveMeter(meter);

  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).large.c_str());
  for (Reading reading : {lightOf(862.0f), Reading::tooDark(), Reading::tooBright(),
                          Reading::unsteady(), Reading::noAnswer()}) {
    takeReading(meter, reading);
    const Saved saved = saveMeter(meter);
    TEST_ASSERT_EQUAL_MEMORY(&without, &saved, sizeof saved);
    Meter restored = savedAndRestored(meter);
    TEST_ASSERT_FALSE(restored.reading.has_value());
    TEST_ASSERT_EQUAL_STRING("f/16", screenText(restored).middleLeft.c_str());
    TEST_ASSERT_EQUAL_STRING("--", screenText(restored).large.c_str());
  }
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
  TEST_ASSERT_EQUAL_FLOAT(400.0f, restored.cameras[0].values().ratedIso);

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
  // it. A new meter has no compensation, so the block holds something a new
  // meter does not, and its check can be made right.
  Saved saved = saveMeter(meter);
  std::strncpy(saved.cameras[0].film, "Kodachrome", sizeof saved.cameras[0].film);
  Meter restored = restoredWithItsCheck(saved);

  TEST_ASSERT_EQUAL_STRING("Acros II", loadedFilm(restored).name);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, restored.cameras[0].values().ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, restored.cameras[0].values().compensationStops);
}

// Cameras 1 and 3 are locked, and 2 and 4 are not. The meter wakes on camera
// 3, so with the knob on compensation, which shows even at zero while the
// knob is on it. On camera 2 the knob rests on the set value.
void test_the_lock_is_stored_and_comes_back_for_each_camera_on_its_own(void) {
  Meter meter = newMeter();
  flipTheLock(meter);
  click(meter);  // from compensation to the camera
  turn(meter, 2);
  flipTheLock(meter);
  TEST_ASSERT_EQUAL_STRING("3 Acros II", screenText(meter).topLeft.c_str());

  Meter restored = savedAndRestored(meter);
  TEST_ASSERT_TRUE(restored.cameras[0].locked());
  TEST_ASSERT_FALSE(restored.cameras[1].locked());
  TEST_ASSERT_TRUE(restored.cameras[2].locked());
  TEST_ASSERT_FALSE(restored.cameras[3].locked());

  TEST_ASSERT_EQUAL_STRING("3 Acros II", screenText(restored).topLeft.c_str());
  TEST_ASSERT_TRUE(screenText(restored).highlighted == Piece::MiddleRight);
  TEST_ASSERT_EQUAL_STRING("0.0", screenText(restored).middleRight.c_str());

  turn(meter, -1);  // the knob is still on the camera: back to camera 2
  TEST_ASSERT_EQUAL_STRING("2 Acros II", screenText(meter).topLeft.c_str());
  TEST_ASSERT_TRUE(screenText(savedAndRestored(meter)).highlighted == Piece::MiddleLeft);
}

// Taking the reading out of the block changed what it holds, so its layout
// number went from 6 to 7, as it went from 5 to 6 when the calibration was
// taken out. A block with any other number is not read, whatever its check:
// here the number the firmware before wrote, with every check there is.
void test_a_block_from_another_layout_gives_a_new_meter(void) {
  Saved saved = saveMeter(usedMeter());
  TEST_ASSERT_EQUAL(7, saved.layout);

  saved.layout = 6;
  for (int check = 0; check <= 0xFFFF; check++) {
    saved.check = static_cast<uint16_t>(check);
    assertSameScreen(newMeter(), restoreMeter(&saved, sizeof saved));
  }
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_meter_wakes_as_it_was_with_the_knob_back_on_the_set_value);
  RUN_TEST(test_the_settings_block_holds_no_calibration);
  RUN_TEST(test_a_calibration_comes_back_from_its_own_block);
  RUN_TEST(test_a_calibration_block_that_cannot_be_trusted_gives_none);
  RUN_TEST(test_a_stored_calibration_off_its_scale_is_none_and_is_not_moved_onto_it);
  RUN_TEST(test_a_block_that_cannot_be_trusted_gives_a_new_meter);
  RUN_TEST(test_a_set_time_longer_than_60_seconds_comes_back_as_itself);
  RUN_TEST(test_a_stored_value_off_its_scale_is_moved_onto_it);
  RUN_TEST(test_a_reading_is_not_stored_whatever_became_of_it);
  RUN_TEST(test_a_loaded_film_is_stored_as_its_name);
  RUN_TEST(test_a_stored_film_that_is_not_known_gives_the_first_film);
  RUN_TEST(test_the_lock_is_stored_and_comes_back_for_each_camera_on_its_own);
  RUN_TEST(test_a_block_from_another_layout_gives_a_new_meter);
  return UNITY_END();
}
