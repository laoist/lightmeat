// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cmath>
#include <optional>

#include "camera.h"
#include "films.h"

// A camera as the meter keeps it, and its four rules (lib/meter/camera.h),
// each at the camera's own interface. What the knob, the rows of the settings
// and the stored block make of them is in test_meter and test_saved.
//
// The shutter speeds are a stop apart, 1/8000 to 1 s, and a turn on is the
// next slower one (docs/spec-v1.md, "Cameras"). A new camera has its aperture
// set, at f/8, its time at 1/125, and the whole shutter scale.

void setUp(void) {}
void tearDown(void) {}

namespace {

// No result: what the meter gives a camera before a reading is taken, and for
// light too dark to read.
const std::optional<Exposure> kNoResult;

// A result, as far as a camera reads one: its aperture and its corrected time.
Exposure resultOf(float fNumber, float correctedSeconds) {
  Exposure result{};
  result.fNumber = fNumber;
  result.correctedSeconds = correctedSeconds;
  return result;
}

// A new camera with its time made the set value: with no result to start
// from, that is a new camera's own time, 1/125.
CameraSlot cameraWithItsTimeSet() {
  CameraSlot camera;
  camera.swapSet(kNoResult);
  return camera;
}

// The film of that name, as the list of films has it.
LoadedFilm filmCalled(const char* name) {
  LoadedFilm film;
  TEST_ASSERT_TRUE_MESSAGE(filmNamed(name, film), name);
  return film;
}

// The meter's four custom films as they start: each at ISO 100.
struct CustomFilms {
  Film films[kCustomFilmCount];
  CustomFilms() {
    for (int i = 0; i < kCustomFilmCount; i++) films[i] = newCustomFilm(i);
  }
};

// What a stored block holds for a new camera, for a test to change a number of.
Camera storedNewCamera() { return CameraSlot().values(); }

}  // namespace

// Rule 1: the set time is never faster than the camera's fastest speed.

// Four speeds slower than 1/8000 is 1/500: 1/4000, 1/2000, 1/1000, 1/500.
void test_a_set_time_turns_as_far_as_the_cameras_fastest_speed_and_no_further(void) {
  CameraSlot camera = cameraWithItsTimeSet();
  TEST_ASSERT_TRUE(camera.values().set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, camera.values().seconds);
  camera.turnFastest(4);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, camera.values().fastestSeconds);

  camera.turnSetValue(-1);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 250.0f, camera.values().seconds);
  camera.turnSetValue(-1);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, camera.values().seconds);
  camera.turnSetValue(-1);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, camera.values().seconds);

  // A turn of many clicks stops there too, and a turn on is still a slower time.
  camera.turnSetValue(2);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, camera.values().seconds);
  camera.turnSetValue(-9);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, camera.values().seconds);
}

// 1/125 turned three speeds faster is 1/1000: 1/250, 1/500, 1/1000. Five
// speeds slower than 1/8000 is 1/250, which the set time follows down. The
// time that was chosen is kept behind it, so the fastest speed turned back
// brings it back, on a locked camera and on one that is not. It never goes
// faster than was chosen.
void test_a_set_time_follows_a_slower_fastest_speed_down_and_comes_back_with_it(void) {
  for (bool locked : {false, true}) {
    CameraSlot camera = cameraWithItsTimeSet();
    camera.turnSetValue(-3);
    if (locked) camera.flipLock();
    TEST_ASSERT_EQUAL_FLOAT(1.0f / 1000.0f, camera.values().seconds);

    camera.turnFastest(5);
    TEST_ASSERT_EQUAL_FLOAT(1.0f / 250.0f, camera.values().fastestSeconds);
    TEST_ASSERT_EQUAL_FLOAT(1.0f / 250.0f, camera.values().seconds);

    camera.turnFastest(-1);
    TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, camera.values().seconds);
    camera.turnFastest(-4);
    TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, camera.values().fastestSeconds);
    TEST_ASSERT_EQUAL_FLOAT(1.0f / 1000.0f, camera.values().seconds);
  }
}

// Held at 1/250, a turn that changes the time chooses it anew: 1/125, and the
// fastest speed turned back leaves it there. One against the end changes
// nothing, and the time chosen before is still the one that comes back.
void test_a_turn_of_a_time_held_at_the_fastest_speed_chooses_it_anew(void) {
  CameraSlot camera = cameraWithItsTimeSet();
  camera.turnSetValue(-3);
  camera.turnFastest(5);
  camera.turnSetValue(-1);
  camera.turnFastest(-5);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 1000.0f, camera.values().seconds);

  camera.turnFastest(5);
  camera.turnSetValue(1);
  camera.turnFastest(-5);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, camera.values().seconds);
}

// While the aperture is set the camera still has a time, its last one, which
// comes back when the time is set again. It is held within the fastest speed
// too. Eight speeds slower than 1/8000 is 1/30, slower than a new camera's
// 1/125.
void test_the_time_a_camera_keeps_while_its_aperture_is_set_follows_the_fastest_speed_down(void) {
  CameraSlot camera;
  TEST_ASSERT_TRUE(camera.values().set == Set::Aperture);
  camera.turnFastest(8);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, camera.values().fastestSeconds);

  camera.swapSet(kNoResult);
  TEST_ASSERT_TRUE(camera.values().set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, camera.values().seconds);
}

// A result that would be a faster time than the camera has becomes the
// camera's fastest speed, 1/500 here. The shutter's markings are nominal:
// 1/2000 is really 1/2048 s, and 1/60 really 1/64 s.
void test_a_result_faster_than_the_fastest_speed_becomes_the_fastest_speed_as_the_set_time(void) {
  CameraSlot camera;
  camera.turnFastest(4);

  camera.swapSet(resultOf(8.0f, 1.0f / 2048.0f));
  TEST_ASSERT_TRUE(camera.values().set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, camera.values().seconds);

  // A result the camera has is taken as it is.
  CameraSlot other;
  other.turnFastest(4);
  other.swapSet(resultOf(8.0f, 1.0f / 64.0f));
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 60.0f, other.values().seconds);
}

// The knob could not have set 1/1000 on a camera that stops at 1/30, so a
// stored block that says so is not believed.
void test_a_stored_set_time_faster_than_the_stored_fastest_speed_is_brought_to_it(void) {
  Camera stored = storedNewCamera();
  stored.set = Set::Time;
  stored.fastestSeconds = 1.0f / 30.0f;
  stored.seconds = 1.0f / 1000.0f;
  LoadedFilm first = filmCalled("Acros II");

  CameraSlot camera = CameraSlot::restored(stored, false, first);
  TEST_ASSERT_TRUE(camera.values().set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, camera.values().fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, camera.values().seconds);

  // A stored time the camera has is kept.
  stored.seconds = 4.0f;
  camera = CameraSlot::restored(stored, false, first);
  TEST_ASSERT_EQUAL_FLOAT(4.0f, camera.values().seconds);
}

// Rule 2: the rated ISO follows the box speed of the film that is loaded.

// The first film is Acros II, ISO 100.
void test_a_new_camera_has_the_first_film_loaded_and_is_rated_at_its_box_speed(void) {
  CameraSlot camera;
  TEST_ASSERT_TRUE(camera.film() == filmCalled("Acros II"));
  TEST_ASSERT_EQUAL_FLOAT(100.0f, camera.values().ratedIso);
}

// HP5+ is ISO 400 and FP4+ ISO 125. A rated ISO is a third of a stop to the
// click: 400, 500, 640, 800. Loading a film changes the rated ISO and nothing
// else: compensation, a third of a stop to the click, stays.
void test_loading_a_different_film_rates_the_camera_at_that_films_box_speed(void) {
  CustomFilms custom;
  CameraSlot camera;
  camera.turnCompensation(3);

  camera.load(filmCalled("HP5+"), custom.films);
  TEST_ASSERT_TRUE(camera.film() == filmCalled("HP5+"));
  TEST_ASSERT_EQUAL_FLOAT(400.0f, camera.values().ratedIso);

  camera.turnRatedIso(3);
  TEST_ASSERT_EQUAL_FLOAT(800.0f, camera.values().ratedIso);
  camera.load(filmCalled("FP4+"), custom.films);
  TEST_ASSERT_EQUAL_FLOAT(125.0f, camera.values().ratedIso);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, camera.values().compensationStops);
}

// A roll rated at 800 is still that roll when its film is clicked again in
// the list of films.
void test_loading_the_film_already_loaded_leaves_the_rated_iso(void) {
  CustomFilms custom;
  CameraSlot camera;
  camera.load(filmCalled("HP5+"), custom.films);
  camera.turnRatedIso(3);

  camera.load(filmCalled("HP5+"), custom.films);
  TEST_ASSERT_EQUAL_FLOAT(800.0f, camera.values().ratedIso);
}

// Custom 2 is the custom film counted 1 from 0. A custom film starts at ISO
// 100, and 200 is three clicks on: 125, 160, 200. A camera is at a custom
// film's box speed if it has that film loaded and is rated there. Told to
// follow, it goes to the new box speed.
void test_a_camera_knows_a_custom_films_box_speed_from_an_iso_it_was_rated_at(void) {
  CustomFilms custom;
  CameraSlot atBoxSpeed, ratedAt200, withCustom1;
  atBoxSpeed.load(filmCalled("Custom 2"), custom.films);
  ratedAt200.load(filmCalled("Custom 2"), custom.films);
  ratedAt200.turnRatedIso(3);
  withCustom1.load(filmCalled("Custom 1"), custom.films);
  TEST_ASSERT_TRUE(atBoxSpeed.isAtBoxSpeedOf(1, custom.films));
  TEST_ASSERT_FALSE(ratedAt200.isAtBoxSpeedOf(1, custom.films));
  TEST_ASSERT_FALSE(withCustom1.isAtBoxSpeedOf(1, custom.films));

  custom.films[1].boxSpeed = 400.0f;
  atBoxSpeed.followBoxSpeed(custom.films);
  TEST_ASSERT_EQUAL_FLOAT(400.0f, atBoxSpeed.values().ratedIso);
}

// A stored camera keeps the ISO its roll was rated at: Tri-X 400 rated at
// 800 wakes at 800, and not at its box speed. A stored film this firmware
// does not know is as if the first film had just been loaded: Acros II, at
// its ISO 100, whatever was stored. Compensation is kept either way.
void test_a_stored_camera_keeps_its_rated_iso_unless_its_film_is_not_known(void) {
  Camera stored = storedNewCamera();
  stored.ratedIso = 800.0f;
  stored.compensationStops = 1.0f;
  LoadedFilm triX = filmCalled("Tri-X 400");

  CameraSlot known = CameraSlot::restored(stored, false, triX);
  TEST_ASSERT_TRUE(known.film() == triX);
  TEST_ASSERT_EQUAL_FLOAT(800.0f, known.values().ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, known.values().compensationStops);

  CameraSlot notKnown = CameraSlot::restored(stored, false, std::nullopt);
  TEST_ASSERT_TRUE(notKnown.film() == filmCalled("Acros II"));
  TEST_ASSERT_EQUAL_FLOAT(100.0f, notKnown.values().ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, notKnown.values().compensationStops);
}

// Rule 3: a locked camera's set value is left alone.

// Apertures are a third of a stop to the click: f/8, f/9, f/10, f/11. Two
// times slower than 1/125 is 1/30.
void test_a_locked_cameras_set_value_does_not_turn(void) {
  CameraSlot camera;
  camera.flipLock();
  TEST_ASSERT_TRUE(camera.locked());
  camera.turnSetValue(3);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera.values().fNumber);

  camera.flipLock();
  TEST_ASSERT_FALSE(camera.locked());
  camera.turnSetValue(3);
  TEST_ASSERT_EQUAL_FLOAT(11.0f, camera.values().fNumber);

  // A set time is left alone as a set aperture is.
  CameraSlot timed = cameraWithItsTimeSet();
  timed.flipLock();
  timed.turnSetValue(2);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, timed.values().seconds);
  timed.flipLock();
  timed.turnSetValue(2);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, timed.values().seconds);
}

// Locked, which value is set does not swap, with a result or with none, and
// no result reaches the camera's aperture or its time. 1/30 is really 1/32 s.
void test_which_value_is_set_does_not_swap_on_a_locked_camera(void) {
  CameraSlot camera;
  camera.flipLock();

  camera.swapSet(kNoResult);
  TEST_ASSERT_TRUE(camera.values().set == Set::Aperture);
  camera.swapSet(resultOf(16.0f, 1.0f / 32.0f));
  TEST_ASSERT_TRUE(camera.values().set == Set::Aperture);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera.values().fNumber);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, camera.values().seconds);

  camera.flipLock();
  camera.swapSet(resultOf(16.0f, 1.0f / 32.0f));
  TEST_ASSERT_TRUE(camera.values().set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, camera.values().seconds);
}

// The lock is about the set value. Everything else a camera has still
// changes: compensation, a stop in three clicks; the rated ISO, 100 to 125;
// the film, HP5+ at ISO 400; the fastest speed, four slower than 1/8000; and
// its aperture as an exact aperture, which is how a pinhole camera is given
// its own: a turn on from f/8 goes to f/32, and 268 more clicks to f/300.
void test_everything_but_the_set_value_still_changes_on_a_locked_camera(void) {
  CustomFilms custom;
  CameraSlot camera;
  camera.flipLock();

  camera.turnCompensation(3);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, camera.values().compensationStops);
  camera.turnRatedIso(1);
  TEST_ASSERT_EQUAL_FLOAT(125.0f, camera.values().ratedIso);
  camera.load(filmCalled("HP5+"), custom.films);
  TEST_ASSERT_EQUAL_FLOAT(400.0f, camera.values().ratedIso);
  camera.turnFastest(4);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 500.0f, camera.values().fastestSeconds);
  camera.turnExactAperture(1);
  TEST_ASSERT_EQUAL_FLOAT(32.0f, camera.values().fNumber);
  camera.turnExactAperture(268);
  TEST_ASSERT_EQUAL_FLOAT(300.0f, camera.values().fNumber);
  TEST_ASSERT_TRUE(camera.locked());
}

// The first rule comes before the third: a locked camera's set time still
// follows its fastest speed down, since a time the camera has not got is no
// set value to keep. 1/1000 is three faster than 1/125, and 1/250 five slower
// than 1/8000.
void test_a_locked_cameras_set_time_still_follows_its_fastest_speed_down(void) {
  CameraSlot camera = cameraWithItsTimeSet();
  camera.turnSetValue(-3);
  camera.flipLock();

  camera.turnFastest(5);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 250.0f, camera.values().seconds);
}

void test_a_stored_lock_comes_back_and_the_set_value_does_not_turn(void) {
  LoadedFilm first = filmCalled("Acros II");
  CameraSlot camera = CameraSlot::restored(storedNewCamera(), true, first);
  TEST_ASSERT_TRUE(camera.locked());
  camera.turnSetValue(3);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera.values().fNumber);

  TEST_ASSERT_FALSE(CameraSlot::restored(storedNewCamera(), false, first).locked());
}

// Rule 4: a result becomes the set value only through the swap, which is
// handed the result or none.

// With none, the new set value is the camera's last value of that kind: a new
// camera's 1/125, and then whatever each was turned to.
void test_with_no_result_the_new_set_value_is_the_cameras_last_of_that_kind(void) {
  CameraSlot camera;
  camera.swapSet(kNoResult);
  TEST_ASSERT_TRUE(camera.values().set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, camera.values().seconds);
  camera.turnSetValue(2);  // 1/60, 1/30

  camera.swapSet(kNoResult);
  TEST_ASSERT_TRUE(camera.values().set == Set::Aperture);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera.values().fNumber);
  camera.turnSetValue(3);  // f/9, f/10, f/11

  camera.swapSet(kNoResult);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, camera.values().seconds);
  camera.swapSet(kNoResult);
  TEST_ASSERT_EQUAL_FLOAT(11.0f, camera.values().fNumber);
}

// With a result, the new set value starts from it, and the camera's own last
// value of that kind is passed over: f/8 at 1/125 is given 1/30, so 1/30
// becomes the set time, and then f/16 the set aperture.
void test_with_a_result_the_new_set_value_starts_from_it(void) {
  CameraSlot camera;
  camera.swapSet(resultOf(8.0f, 1.0f / 32.0f));
  TEST_ASSERT_TRUE(camera.values().set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 30.0f, camera.values().seconds);

  camera.swapSet(resultOf(16.0f, 1.0f / 32.0f));
  TEST_ASSERT_TRUE(camera.values().set == Set::Aperture);
  TEST_ASSERT_EQUAL_FLOAT(16.0f, camera.values().fNumber);
}

// A result's aperture is a marking of the scale. One handed over that is not
// is put on it all the same: f/5.7 is no marking, and the nearest is f/5.6.
// One that is no number leaves the camera's own aperture, a new camera's f/8.
void test_an_aperture_handed_over_as_a_result_is_put_on_the_scale(void) {
  CameraSlot camera = cameraWithItsTimeSet();
  camera.swapSet(resultOf(5.7f, 1.0f / 125.0f));
  TEST_ASSERT_TRUE(camera.values().set == Set::Aperture);
  TEST_ASSERT_EQUAL_FLOAT(5.6f, camera.values().fNumber);

  CameraSlot other = cameraWithItsTimeSet();
  other.swapSet(resultOf(NAN, 1.0f / 125.0f));
  TEST_ASSERT_TRUE(other.values().set == Set::Aperture);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, other.values().fNumber);
}

// A long result gives the nearest time that can be set (docs/spec-v1.md,
// "Screen and controls"): 128 s is nearest 2 m, which is 120 s. The times that
// can be set end at 16 h, 57 600 s, so a result of 20 h, 72 000 s, gives 16 h.
// So does one over 24 hours, which is too long to give: four days is 345 600 s.
void test_a_long_result_gives_the_nearest_set_time_and_one_past_16_hours_gives_16_hours(void) {
  CameraSlot camera;
  camera.swapSet(resultOf(8.0f, 128.0f));
  TEST_ASSERT_EQUAL_FLOAT(120.0f, camera.values().seconds);

  CameraSlot longer;
  longer.swapSet(resultOf(8.0f, 72000.0f));
  TEST_ASSERT_EQUAL_FLOAT(57600.0f, longer.values().seconds);

  CameraSlot other;
  Exposure tooLong = resultOf(8.0f, 345600.0f);
  tooLong.tooLong = true;
  other.swapSet(tooLong);
  TEST_ASSERT_TRUE(other.values().set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(57600.0f, other.values().seconds);
}

// Every value of a camera is on its scale, whatever a stored block says
// (docs/spec-v1.md, "Cameras" and "Power and memory"). An aperture is a
// marking below f/32, so f/5.7 goes to f/5.6, and any whole number from there
// to f/1024, so f/300 is kept. A fastest speed is a shutter speed, 1/8000 to
// 1 s. The rated ISO's scale starts at 1, and compensation's ends at +20. A
// number that is no number, or a time of zero or less, gives a new camera's.
void test_a_stored_number_off_its_scale_is_moved_onto_it(void) {
  LoadedFilm first = filmCalled("Acros II");
  Camera stored = storedNewCamera();
  stored.fNumber = 99999.0f;
  stored.seconds = -1.0f;
  stored.fastestSeconds = 0.0f;
  stored.ratedIso = 0.0f;
  stored.compensationStops = NAN;
  CameraSlot camera = CameraSlot::restored(stored, false, first);
  TEST_ASSERT_EQUAL_FLOAT(1024.0f, camera.values().fNumber);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, camera.values().seconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, camera.values().fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, camera.values().ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(0.0f, camera.values().compensationStops);

  stored = storedNewCamera();
  stored.fNumber = 5.7f;
  stored.fastestSeconds = 1e9f;
  stored.compensationStops = 40.0f;
  camera = CameraSlot::restored(stored, false, first);
  TEST_ASSERT_EQUAL_FLOAT(5.6f, camera.values().fNumber);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, camera.values().fastestSeconds);
  TEST_ASSERT_EQUAL_FLOAT(20.0f, camera.values().compensationStops);

  stored = storedNewCamera();
  stored.fNumber = NAN;
  stored.fastestSeconds = NAN;
  camera = CameraSlot::restored(stored, false, first);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera.values().fNumber);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 8000.0f, camera.values().fastestSeconds);

  stored = storedNewCamera();
  stored.fNumber = 300.0f;
  camera = CameraSlot::restored(stored, false, first);
  TEST_ASSERT_TRUE(camera.values().fNumber == 300.0f);
}

// An exact aperture is the camera's own, as a pinhole camera's is, and a
// result's aperture never is one: it is on the scale. So with the time made
// the set value and then the aperture again, with results to start from, the
// camera has its f/300 still. f/8 turned a click is f/32, and 268 more f/300.
// An aperture on the scale starts from the result as ever: f/16.
void test_an_exact_aperture_outlasts_a_change_to_setting_the_time_and_back(void) {
  CameraSlot pinhole;
  pinhole.turnExactAperture(269);
  pinhole.swapSet(resultOf(300.0f, 5.5f));
  TEST_ASSERT_TRUE(pinhole.values().set == Set::Time);
  pinhole.swapSet(resultOf(256.0f, 4.0f));
  TEST_ASSERT_TRUE(pinhole.values().set == Set::Aperture);
  TEST_ASSERT_EQUAL_FLOAT(300.0f, pinhole.values().fNumber);

  CameraSlot other;
  other.swapSet(resultOf(8.0f, 5.5f));
  other.swapSet(resultOf(16.0f, 4.0f));
  TEST_ASSERT_EQUAL_FLOAT(16.0f, other.values().fNumber);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_set_time_turns_as_far_as_the_cameras_fastest_speed_and_no_further);
  RUN_TEST(test_a_set_time_follows_a_slower_fastest_speed_down_and_comes_back_with_it);
  RUN_TEST(test_a_turn_of_a_time_held_at_the_fastest_speed_chooses_it_anew);
  RUN_TEST(test_the_time_a_camera_keeps_while_its_aperture_is_set_follows_the_fastest_speed_down);
  RUN_TEST(test_a_result_faster_than_the_fastest_speed_becomes_the_fastest_speed_as_the_set_time);
  RUN_TEST(test_a_stored_set_time_faster_than_the_stored_fastest_speed_is_brought_to_it);
  RUN_TEST(test_a_new_camera_has_the_first_film_loaded_and_is_rated_at_its_box_speed);
  RUN_TEST(test_loading_a_different_film_rates_the_camera_at_that_films_box_speed);
  RUN_TEST(test_loading_the_film_already_loaded_leaves_the_rated_iso);
  RUN_TEST(test_a_camera_knows_a_custom_films_box_speed_from_an_iso_it_was_rated_at);
  RUN_TEST(test_a_stored_camera_keeps_its_rated_iso_unless_its_film_is_not_known);
  RUN_TEST(test_a_locked_cameras_set_value_does_not_turn);
  RUN_TEST(test_which_value_is_set_does_not_swap_on_a_locked_camera);
  RUN_TEST(test_everything_but_the_set_value_still_changes_on_a_locked_camera);
  RUN_TEST(test_a_locked_cameras_set_time_still_follows_its_fastest_speed_down);
  RUN_TEST(test_a_stored_lock_comes_back_and_the_set_value_does_not_turn);
  RUN_TEST(test_with_no_result_the_new_set_value_is_the_cameras_last_of_that_kind);
  RUN_TEST(test_with_a_result_the_new_set_value_starts_from_it);
  RUN_TEST(test_an_aperture_handed_over_as_a_result_is_put_on_the_scale);
  RUN_TEST(test_a_long_result_gives_the_nearest_set_time_and_one_past_16_hours_gives_16_hours);
  RUN_TEST(test_a_stored_number_off_its_scale_is_moved_onto_it);
  RUN_TEST(test_an_exact_aperture_outlasts_a_change_to_setting_the_time_and_back);
  return UNITY_END();
}
