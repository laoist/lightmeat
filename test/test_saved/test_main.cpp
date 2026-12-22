// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "driver_unity.h"
#include "saved.h"
#include "screen.h"
#include "stored.h"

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

// The meter that wakes on the memory a meter was stored in.
Meter savedAndRestored(const Meter& meter) {
  FakeParts parts;
  TEST_ASSERT_TRUE(SavedMeter(parts).store(meter, 0));
  return SavedMeter(parts).wake();
}

// Every setting that is stored is the same in the two.
void assertSameSettings(const Meter& expected, const Meter& actual) {
  const Saved wanted = settingsStoredBy(expected), given = settingsStoredBy(actual);
  TEST_ASSERT_EQUAL_MEMORY(&wanted, &given, sizeof wanted);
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
  TEST_ASSERT_FALSE(wokenOn(settingsStoredBy(used)).calibration.stops().has_value());
}

// A calibration is one of the scale's figures, a tenth of a stop apart from
// -5 to +5, and comes back from its block as the figure that was set: the two
// ends, nothing added, and some between.
void test_a_calibration_comes_back_from_its_own_block(void) {
  for (float stops : {-5.0f, -0.7f, 0.0f, 0.3f, 5.0f}) {
    std::optional<float> restored = calibrationWokenOn(calibrationStoredAt(stops));
    TEST_ASSERT_TRUE(restored.has_value());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, stops, *restored);
  }
}

// A damaged block, a block cut short, one with more after it, and memory that
// was never written or was wiped: each is no calibration, and never a figure.
// A block of nothing but zeros is not a calibration of +0.0.
void test_a_calibration_block_that_cannot_be_trusted_gives_none(void) {
  SavedCalibration saved = calibrationStoredAt(-0.7f);

  SavedCalibration damaged = saved;
  damaged.tenths = 3;  // changed without the check being redone
  TEST_ASSERT_FALSE(calibrationWokenOn(damaged).has_value());

  TEST_ASSERT_FALSE(calibrationWokenOn(&saved, sizeof saved - 1).has_value());
  SavedCalibration twice[2] = {saved, saved};
  TEST_ASSERT_FALSE(calibrationWokenOn(twice, sizeof twice).has_value());
  TEST_ASSERT_FALSE(calibrationWokenOn(&saved, 0).has_value());

  uint8_t neverWritten[sizeof(SavedCalibration)];
  for (uint8_t& byte : neverWritten) byte = 0xFF;
  TEST_ASSERT_FALSE(calibrationWokenOn(neverWritten, sizeof neverWritten).has_value());
  const uint8_t wiped[sizeof(SavedCalibration)] = {};
  TEST_ASSERT_FALSE(calibrationWokenOn(wiped, sizeof wiped).has_value());
}

// A block can pass its check and still hold a figure the knob could never
// have set, if a faulty build wrote it. A setting that is off its scale is
// moved onto it. A calibration is not: +5.0 in place of a figure nobody set
// would be a wrong reading with nothing to say so, so it is no calibration.
// +5.0 is the end of the scale, and is one. The sweep tries every figure.
void test_a_stored_calibration_off_its_scale_is_none_and_is_not_moved_onto_it(void) {
  for (int tenths : {51, 400, -51, -32768}) {
    const SavedCalibration off = {static_cast<int16_t>(tenths), 0};
    TEST_ASSERT_FALSE(calibrationWokenOn(withItsCheck(off)).has_value());
  }
  std::optional<float> end = calibrationWokenOn(withItsCheck(SavedCalibration{50, 0}));
  TEST_ASSERT_TRUE(end.has_value());
  TEST_ASSERT_EQUAL_FLOAT(5.0f, *end);
}

// A damaged block, a block cut short, and memory that was never written.
void test_a_block_that_cannot_be_trusted_gives_a_new_meter(void) {
  Saved saved = settingsStoredBy(usedMeter());

  Saved damaged = saved;
  damaged.cameras[0].fNumber = 22.0f;  // changed without the check being redone
  assertSameScreen(newMeter(), wokenOn(damaged));

  assertSameScreen(newMeter(), wokenOn(kSettingsName, &saved, sizeof saved - 4));

  uint8_t blank[sizeof(Saved)];
  std::memset(blank, 0xFF, sizeof blank);
  assertSameScreen(newMeter(), wokenOn(kSettingsName, blank, sizeof blank));
  std::memset(blank, 0, sizeof blank);
  assertSameScreen(newMeter(), wokenOn(kSettingsName, blank, sizeof blank));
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
  Saved saved = settingsStoredBy(newMeter());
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

  Meter restored = wokenOn(withItsCheck(saved));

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
  const Saved without = settingsStoredBy(meter);

  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).large.c_str());
  for (Reading reading : {lightOf(862.0f), Reading::tooDark(), Reading::tooBright(),
                          Reading::unsteady(), Reading::noAnswer()}) {
    takeReading(meter, reading);
    const Saved saved = settingsStoredBy(meter);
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
  Saved saved = settingsStoredBy(meter);
  TEST_ASSERT_EQUAL_STRING("Tri-X 400", saved.cameras[0].film);

  Meter restored = wokenOn(saved);
  TEST_ASSERT_EQUAL_STRING("Tri-X 400", loadedFilm(restored).name);
  TEST_ASSERT_EQUAL_FLOAT(400.0f, restored.cameras[0].values().ratedIso);

  // A custom film too. Camera 3 of the used meter has Custom 2 loaded.
  Saved used = settingsStoredBy(usedMeter());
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
  // it, with the check that is right for it.
  Saved saved = settingsStoredBy(meter);
  std::strncpy(saved.cameras[0].film, "Kodachrome", sizeof saved.cameras[0].film);
  Meter restored = wokenOn(withItsCheck(saved));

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
// here the number the firmware before wrote, with the check that is right for it.
void test_a_block_from_another_layout_gives_a_new_meter(void) {
  Saved saved = settingsStoredBy(usedMeter());
  TEST_ASSERT_EQUAL(7, saved.layout);

  saved.layout = 6;
  assertSameSettings(newMeter(), wokenOn(withItsCheck(saved)));
}

// The tests' copy of the two checks (test/stored.h) is the meter's own, on
// blocks the meter stored itself: every test that puts a check right leans on
// this one.
void test_the_tests_copy_of_the_checks_is_the_meters(void) {
  for (const Meter& meter : {newMeter(), usedMeter()}) {
    const Saved settings = settingsStoredBy(meter);
    TEST_ASSERT_EQUAL_HEX16(settings.check, checkOf(settings));
  }
  const SavedCalibration calibration = calibrationStoredAt(-0.7f);
  TEST_ASSERT_EQUAL_HEX16(calibration.check, checkOf(calibration));
}

// What is stored, and when (docs/spec-v1.md, "Power and memory"), on a memory
// and with no run: the run's own part of it is in test_run.
namespace {

// A meter kept in the parts' memory. Its clock is moved on by looks, as the
// run's is, and it is stored at a look when SavedMeter says a store is due.
// The clock starts a second before the millisecond count wraps round to zero.
struct KeptMeter {
  explicit KeptMeter(FakeParts& parts) : saved(parts), meter(saved.wake()) {}

  SavedMeter saved;
  Meter meter;
  uint32_t nowMs = 0u - 1000u;
  uint32_t touchedMs = nowMs;

  void turnBy(int clicks) {
    turn(meter, clicks);
    saved.touched();
    touchedMs = nowMs;
  }
  void look() {
    nowMs += kLookMs;
    if (saved.due(touchedMs, nowMs)) saved.storeDue(meter, nowMs);
  }
  void leaveFor(uint32_t ms) {
    for (uint32_t gone = 0; gone < ms; gone += kLookMs) look();
  }
};

std::string apertureOf(const Meter& meter) { return screenText(meter).middleLeft; }

}  // namespace

// The board's memory wears with each write, so a block it holds already is
// not written, and the meter is held all the same: a memory that would refuse
// every store is not asked. A calibration set to another figure writes its own
// block and not the settings', and a setting the settings' and not its.
// The memory is read as the meter wakes and never again while it is awake: what
// it holds is kept, and a store with nothing changed neither reads nor writes.
void test_the_memory_is_read_only_at_waking(void) {
  FakeParts parts;
  TEST_ASSERT_TRUE(SavedMeter(parts).store(usedMeter(), 0));
  SavedMeter saved(parts);
  Meter meter = saved.wake();
  int loads = parts.loads, writes = parts.writes;
  TEST_ASSERT_TRUE(saved.store(meter, 0));
  TEST_ASSERT_EQUAL(writes, parts.writes);
  meter.sleeps = !meter.sleeps;
  TEST_ASSERT_TRUE(saved.store(meter, 0));
  TEST_ASSERT_TRUE(saved.store(meter, 0));
  TEST_ASSERT_EQUAL(writes + 1, parts.writes);
  TEST_ASSERT_EQUAL(loads, parts.loads);
}

void test_only_a_block_that_has_changed_is_written(void) {
  FakeParts parts;
  SavedMeter saved(parts);
  Meter meter = usedMeter();
  TEST_ASSERT_TRUE(saved.store(meter, 0));
  TEST_ASSERT_EQUAL(1, parts.writesTo["meter"]);
  TEST_ASSERT_EQUAL(1, parts.writesTo["calibration"]);

  parts.storesToFail = kEveryStore;
  TEST_ASSERT_TRUE(saved.store(meter, 0));
  TEST_ASSERT_EQUAL(2, parts.writes);
  TEST_ASSERT_EQUAL(0, parts.failedWrites);
  parts.storesToFail = 0;

  meter.calibration = Calibration::restored(0.3f);
  TEST_ASSERT_TRUE(saved.store(meter, 0));
  TEST_ASSERT_EQUAL(1, parts.writesTo["meter"]);
  TEST_ASSERT_EQUAL(2, parts.writesTo["calibration"]);

  meter.sleeps = !meter.sleeps;
  TEST_ASSERT_TRUE(saved.store(meter, 0));
  TEST_ASSERT_EQUAL(2, parts.writesTo["meter"]);
  TEST_ASSERT_EQUAL(2, parts.writesTo["calibration"]);
}

// A firmware reads the settings only if their block has its own layout
// number, which is 7, and starts as new on a block with any other. The
// calibration is not in that block, so it is as it was. Here the memory of a
// calibrated meter is given, under the settings' name, the block a firmware
// of another layout leaves there: one to come, 8, whose block is as long as
// this one's or longer, and the two before this one, 6 and 5, whose blocks
// were 4 and 8 bytes longer. Each is a whole block of that firmware's own:
// this one's bytes with that number, more bytes after them where it is
// longer, and the check that is right for it, so that nothing is wrong with
// it but its layout. Layout 6 is tried at this one's length too, where only
// the number tells the two apart.
//
// Layout 6 held the reading, which this one does not (docs/spec-v1.md,
// "Reading"): whether one was held in its fourth byte, and its light, in lux,
// in the four bytes before its check. Its longer block here is given both, as
// a meter that was switched off showing sunny 16's result stored them.
void test_on_what_a_firmware_of_another_layout_stored_it_starts_as_new_and_keeps_its_calibration(
    void) {
  struct Other {
    uint8_t layout;
    size_t longer;
    bool holdsAReading;  // as layout 6 held one
  };
  for (Other other : {Other{8, 0, false}, Other{8, 12, false}, Other{6, 0, false},
                      Other{6, 4, true}, Other{5, 8, false}}) {
    FakeParts parts;
    SavedMeter saved(parts);
    saved.store(usedMeter(), 0);
    // This firmware reads what it stored itself: the settings are not new.
    assertSameSettings(usedMeter(), saved.wake());

    const std::vector<uint8_t> calibration = parts.memory["calibration"];
    std::vector<uint8_t>& settings = parts.memory["meter"];
    // The check is where this test puts one, and is worked out as it does.
    uint16_t stored;
    std::memcpy(&stored, &settings[settings.size() - 4], sizeof stored);
    TEST_ASSERT_EQUAL_HEX16(stored, settingsCheckOf(settings));

    TEST_ASSERT_EQUAL(7, settings[0]);
    settings[0] = other.layout;
    settings.resize(settings.size() + other.longer);
    if (other.holdsAReading) {
      const float sunny16 = 862.0f;
      settings[3] = 1;
      std::memcpy(&settings[settings.size() - 8], &sunny16, sizeof sunny16);
    }
    const uint16_t check = settingsCheckOf(settings);
    std::memcpy(&settings[settings.size() - 4], &check, sizeof check);

    Meter woken = saved.wake();
    assertSameSettings(newMeter(), woken);
    TEST_ASSERT_FALSE(woken.reading.has_value());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -0.7f, *woken.calibration.stops());

    // And it stays so: the new firmware stores its own settings, and the
    // calibration's block is not written.
    TEST_ASSERT_TRUE(saved.store(woken, 0));
    TEST_ASSERT_EQUAL(7, parts.memory["meter"][0]);
    TEST_ASSERT_EQUAL(1, parts.writesTo["calibration"]);
    TEST_ASSERT_TRUE(calibration == parts.memory["calibration"]);
  }
}

// A settings block that cannot be read, however it came to be so, gives a new
// meter's settings and leaves the calibration: one with a byte changed and
// its check not, one cut short, one that is wiped, and none at all.
void test_a_damaged_settings_block_gives_new_settings_and_leaves_the_calibration(void) {
  for (int damage = 0; damage < 4; damage++) {
    FakeParts parts;
    SavedMeter saved(parts);
    saved.store(usedMeter(), 0);
    std::vector<uint8_t>& settings = parts.memory["meter"];
    if (damage == 0) settings[settings.size() / 2] ^= 0x10;
    if (damage == 1) settings.resize(settings.size() - 1);
    if (damage == 2) settings.assign(settings.size(), 0xFF);
    if (damage == 3) parts.memory.erase("meter");

    Meter woken = saved.wake();
    assertSameSettings(newMeter(), woken);
    TEST_ASSERT_TRUE(woken.calibration.stops().has_value());
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -0.7f, *woken.calibration.stops());
  }
}

// A calibration block that cannot be read is no calibration, and never a
// figure. Each of its four bytes changed in turn, then a block cut short, one
// that is wiped to 0xFF and to nothing, and none at all. The settings are as
// they were. The block is left as it is, and nothing is written in its place,
// until a calibration is set.
void test_a_damaged_calibration_is_no_calibration_and_leaves_the_settings(void) {
  for (int damage = 0; damage < 8; damage++) {
    FakeParts parts;
    SavedMeter saved(parts);
    saved.store(usedMeter(), 0);
    std::vector<uint8_t>& calibration = parts.memory["calibration"];
    TEST_ASSERT_EQUAL(4, calibration.size());
    if (damage < 4) calibration[damage] ^= 0x01;
    if (damage == 4) calibration.resize(3);
    if (damage == 5) calibration.assign(4, 0xFF);
    if (damage == 6) calibration.assign(4, 0);
    if (damage == 7) parts.memory.erase("calibration");
    const std::map<std::string, std::vector<uint8_t>> damaged = parts.memory;

    Meter woken = saved.wake();
    TEST_ASSERT_FALSE(woken.calibration.stops().has_value());
    assertSameSettings(usedMeter(), woken);

    TEST_ASSERT_TRUE(saved.store(woken, 0));
    TEST_ASSERT_TRUE(damaged == parts.memory);
    TEST_ASSERT_EQUAL(2, parts.writes);  // the two it was stored with, before

    woken.calibration.turn(3);
    TEST_ASSERT_TRUE(saved.store(woken, 0));
    TEST_ASSERT_EQUAL(2, parts.writesTo["calibration"]);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.3f, *saved.wake().calibration.stops());
  }
}

// A store that fails: the memory says whether it stored a block, and the
// meter is as stored only when it did.
//
// Here the memory fails once. The knob is turned a click, from f/8 to f/9,
// and the store 3 seconds after the turn fails. The next try is 10 seconds
// after that one, 13 seconds after the turn and not a look sooner, and it
// works. Nothing more is written after that, and the meter wakes at f/9.
void test_a_store_that_fails_is_tried_again_10_seconds_later(void) {
  FakeParts parts;
  parts.storesToFail = 1;
  KeptMeter kept(parts);
  kept.turnBy(1);
  kept.leaveFor(2990);
  TEST_ASSERT_EQUAL(0, parts.failedWrites);
  kept.look();
  TEST_ASSERT_EQUAL(1, parts.failedWrites);
  TEST_ASSERT_EQUAL(0, parts.writes);

  kept.leaveFor(9990);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);
  TEST_ASSERT_EQUAL(0, parts.writes);
  kept.look();
  TEST_ASSERT_EQUAL(1, parts.writes);

  kept.leaveFor(47000);
  TEST_ASSERT_EQUAL(1, parts.writes);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);
  TEST_ASSERT_EQUAL_STRING("f/9", apertureOf(kept.saved.wake()).c_str());
}

// A meter that wakes knows nothing of a store that failed before: its first
// store is 3 seconds after a touch, and waits for no try that came before it.
void test_a_store_that_failed_before_a_waking_does_not_hold_up_the_first_after_it(void) {
  FakeParts parts;
  parts.storesToFail = 1;
  SavedMeter saved(parts);
  TEST_ASSERT_FALSE(saved.store(usedMeter(), 0));

  saved.wake();
  TEST_ASSERT_FALSE(saved.due(0, 3000));  // nothing has been touched since
  saved.touched();
  TEST_ASSERT_FALSE(saved.due(0, 2999));
  TEST_ASSERT_TRUE(saved.due(0, 3000));
}

// A memory that never stores again must not be worn out by being tried, so
// each try that fails puts the next off for twice as long: 10 seconds after
// the first, 20 after the second, 40 after the third. The tries come 3
// seconds after a turn, and 13, 33 and 73 seconds after it, each at its look
// and none between. Once one works, the next that fails waits 10 seconds
// again.
void test_a_store_that_goes_on_failing_is_tried_after_10_seconds_then_20_then_40(void) {
  FakeParts parts;
  parts.storesToFail = 4;
  KeptMeter kept(parts);
  kept.turnBy(1);

  const struct {
    uint32_t wait;  // from the look before, in milliseconds
    int failed;     // how many tries have failed by then
  } looks[] = {
      { 2990, 0}, {10, 1},  //  3 s after the turn
      { 9990, 1}, {10, 2},  // 13 s
      {19990, 2}, {10, 3},  // 33 s
      {39990, 3}, {10, 4},  // 73 s
  };
  for (const auto& look : looks) {
    kept.leaveFor(look.wait);
    TEST_ASSERT_EQUAL(look.failed, parts.failedWrites);
  }
  TEST_ASSERT_EQUAL(0, parts.writes);

  kept.leaveFor(79990);
  TEST_ASSERT_EQUAL(0, parts.writes);
  kept.look();  // 153 s
  TEST_ASSERT_EQUAL(1, parts.writes);

  parts.storesToFail = 1;
  kept.turnBy(1);
  kept.leaveFor(3000);
  TEST_ASSERT_EQUAL(5, parts.failedWrites);
  kept.leaveFor(9990);
  TEST_ASSERT_EQUAL(1, parts.writes);
  kept.look();
  TEST_ASSERT_EQUAL(2, parts.writes);
}

// The wait stops doubling after 18 doublings, at 2,621,440 seconds, a little
// over 30 days: twice that, in milliseconds, is more than the millisecond
// count holds, and would come round to a wait of about 11 days. So a memory
// that never stores is tried every 30 days from then on, and never sooner.
//
// The clock is moved on to two looks before each try is due, since 60 days of
// looks would take hours: no try is made at the look before it is due, and
// one is at the look it is due. The waits are doubled here from 10 seconds
// until they reach that most, and five more tries follow at it. The clock
// wraps round to zero every 49 days, and so several times here.
void test_the_wait_between_tries_stops_doubling_at_30_days(void) {
  FakeParts parts;
  parts.storesToFail = kEveryStore;
  KeptMeter kept(parts);
  kept.turnBy(1);
  kept.leaveFor(3000);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);

  const uint32_t kMostMs = 2621440000u;
  uint32_t waitMs = 10000;
  int failed = 1;
  for (int atTheMost = 0; atTheMost < 6;) {
    kept.nowMs += waitMs - 2 * kLookMs;
    kept.look();
    TEST_ASSERT_EQUAL(failed, parts.failedWrites);
    kept.look();
    TEST_ASSERT_EQUAL(++failed, parts.failedWrites);
    if (waitMs == kMostMs) {
      atTheMost++;
    } else {
      waitMs *= 2;
    }
  }
  TEST_ASSERT_EQUAL(1 + 18 + 6, failed);  // the first, one after each doubling, and six at the most
  TEST_ASSERT_EQUAL(0, parts.writes);
}

// A touch does not bring a try forward. The first try fails 3 seconds after
// a turn, so the next is due 10 seconds later, 13 seconds after that turn.
// The knob is turned again at 5 seconds. Three seconds after that, at 8, the
// meter has been left alone as long as a store asks, and still does not try:
// it tries at 13, and stores both turns, f/8 to f/10.
void test_a_touch_while_a_failed_store_waits_does_not_bring_the_next_try_forward(void) {
  FakeParts parts;
  parts.storesToFail = 1;
  KeptMeter kept(parts);
  kept.turnBy(1);
  kept.leaveFor(3000);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);

  kept.leaveFor(2000);
  kept.turnBy(1);  // 5 s after the first turn
  kept.leaveFor(7990);
  TEST_ASSERT_EQUAL(0, parts.writes);
  kept.look();  // 13 s
  TEST_ASSERT_EQUAL(1, parts.writes);
  TEST_ASSERT_EQUAL(1, parts.failedWrites);
  TEST_ASSERT_EQUAL_STRING("f/10", apertureOf(kept.saved.wake()).c_str());
}

// The settings and the calibration are two blocks, and each is stored or not
// by itself. A meter is calibrated to -0.7 and turned a click, to f/9, with a
// memory that stores one of its two blocks and not the other. The one is
// stored and the other fails, and the memory does not hold the meter. 10
// seconds later it is tried again: the block that failed, and that one alone,
// since the other is in the memory already and is not written twice. The
// memory is then mended, and the try 20 seconds after that stores the block,
// once. Woken, the meter has both: f/9, and -0.7.
void test_one_block_that_fails_is_tried_again_and_the_other_is_stored_once(void) {
  const struct {
    const char* failing;
    const char* stored;
  } cases[] = {
      {"calibration", "meter"      },
      {"meter",       "calibration"},
  };
  for (const auto& one : cases) {
    FakeParts parts;
    parts.storesToFail = kEveryStore;
    parts.onlyFailing = one.failing;
    KeptMeter kept(parts);
    kept.meter.calibration.turn(-7);
    kept.turnBy(1);
    kept.leaveFor(3000);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.writesTo[one.stored], one.failing);
    TEST_ASSERT_EQUAL_MESSAGE(0, parts.writesTo[one.failing], one.failing);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.failedWrites, one.failing);

    kept.leaveFor(10000);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.writesTo[one.stored], one.failing);
    TEST_ASSERT_EQUAL_MESSAGE(2, parts.failedWrites, one.failing);
    SavedMeter another(parts);
    another.wake();
    TEST_ASSERT_FALSE_MESSAGE(another.store(kept.meter, 0), one.failing);

    parts.storesToFail = 0;
    kept.leaveFor(20000);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.writesTo[one.stored], one.failing);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.writesTo[one.failing], one.failing);
    kept.leaveFor(27000);
    TEST_ASSERT_EQUAL_MESSAGE(2, parts.writes, one.failing);

    Meter woken = kept.saved.wake();
    TEST_ASSERT_EQUAL_STRING_MESSAGE("f/9", apertureOf(woken).c_str(), one.failing);
    TEST_ASSERT_TRUE_MESSAGE(woken.calibration.stops().has_value(), one.failing);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, -0.7f, *woken.calibration.stops());
  }
}

// The time that was chosen is what is stored, and not the one it is held at.
// 1/125 with the fastest speed ten slower than 1/8000, 1/8: it wakes at 1/8,
// and the fastest speed turned back gives 1/125 again.
void test_a_time_held_at_the_fastest_speed_is_still_the_one_chosen_after_waking(void) {
  Meter meter = newMeter();
  meter.cameras[0].turnFastest(10);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8.0f, meter.cameras[0].values().seconds);

  Meter woken = wokenOn(settingsStoredBy(meter));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8.0f, woken.cameras[0].values().seconds);
  woken.cameras[0].turnFastest(-10);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, woken.cameras[0].values().seconds);
}

// A block that goes on failing holds up its own tries and no other's. The
// calibration has failed three times, at 3, 13 and 33 seconds, and is next
// tried at 73. A turn at 40 s is of the settings, which are stored 3 seconds
// after it, with no try of the calibration. The other way about is the same.
void test_a_block_that_goes_on_failing_does_not_hold_up_the_other(void) {
  for (const char* failing : {"calibration", "meter"}) {
    const bool settingsFail = std::string(failing) == "meter";
    const char* healthy = settingsFail ? "calibration" : "meter";
    FakeParts parts;
    parts.storesToFail = kEveryStore;
    parts.onlyFailing = failing;
    KeptMeter kept(parts);
    kept.meter.calibration.turn(-7);
    kept.turnBy(1);
    kept.leaveFor(40000);
    TEST_ASSERT_EQUAL_MESSAGE(3, parts.failedWrites, failing);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.writesTo[healthy], failing);

    if (settingsFail) kept.meter.calibration.turn(1);
    kept.turnBy(settingsFail ? 0 : 1);
    kept.leaveFor(2990);
    TEST_ASSERT_EQUAL_MESSAGE(1, parts.writesTo[healthy], failing);
    kept.look();
    TEST_ASSERT_EQUAL_MESSAGE(2, parts.writesTo[healthy], failing);
    TEST_ASSERT_EQUAL_MESSAGE(3, parts.failedWrites, failing);

    kept.leaveFor(29990);
    TEST_ASSERT_EQUAL_MESSAGE(3, parts.failedWrites, failing);
    kept.look();
    TEST_ASSERT_EQUAL_MESSAGE(4, parts.failedWrites, failing);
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
  RUN_TEST(test_the_tests_copy_of_the_checks_is_the_meters);
  RUN_TEST(test_the_memory_is_read_only_at_waking);
  RUN_TEST(test_only_a_block_that_has_changed_is_written);
  RUN_TEST(test_on_what_a_firmware_of_another_layout_stored_it_starts_as_new_and_keeps_its_calibration);
  RUN_TEST(test_a_damaged_settings_block_gives_new_settings_and_leaves_the_calibration);
  RUN_TEST(test_a_damaged_calibration_is_no_calibration_and_leaves_the_settings);
  RUN_TEST(test_a_store_that_fails_is_tried_again_10_seconds_later);
  RUN_TEST(test_a_store_that_failed_before_a_waking_does_not_hold_up_the_first_after_it);
  RUN_TEST(test_a_store_that_goes_on_failing_is_tried_after_10_seconds_then_20_then_40);
  RUN_TEST(test_the_wait_between_tries_stops_doubling_at_30_days);
  RUN_TEST(test_a_touch_while_a_failed_store_waits_does_not_bring_the_next_try_forward);
  RUN_TEST(test_one_block_that_fails_is_tried_again_and_the_other_is_stored_once);
  RUN_TEST(test_a_time_held_at_the_fastest_speed_is_still_the_one_chosen_after_waking);
  RUN_TEST(test_a_block_that_goes_on_failing_does_not_hold_up_the_other);
  return UNITY_END();
}
