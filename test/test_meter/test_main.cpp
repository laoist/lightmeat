#include <unity.h>

#include <cstring>

#include "meter.h"
#include "screen.h"

// How the reading button and the knob drive the meter, as docs/spec-v1.md
// describes it.

void setUp(void) {}
void tearDown(void) {}

namespace {

// The selected camera's settings.
const Camera& camera(const Meter& meter) { return meter.cameras[meter.selectedCamera].camera; }

void clicks(Meter& meter, int count) {
  for (int i = 0; i < count; i++) click(meter);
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

}  // namespace

// A new meter has the first film loaded, which is Acros II, at its box speed.
void test_a_new_meter_turns_the_first_cameras_aperture(void) {
  Meter meter = newMeter();
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera(meter).fNumber);
  TEST_ASSERT_EQUAL_STRING("Acros II", loadedFilm(meter).name);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, camera(meter).ratedIso);

  turn(meter, 1);
  TEST_ASSERT_EQUAL_FLOAT(9.0f, camera(meter).fNumber);
  turn(meter, -3);
  TEST_ASSERT_EQUAL_FLOAT(6.3f, camera(meter).fNumber);
}

void test_a_click_moves_the_knob_to_the_next_value_on_the_main_screen(void) {
  Meter meter = newMeter();

  click(meter);
  turn(meter, 1);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.333f, camera(meter).compensationStops);

  click(meter);
  turn(meter, 1);
  TEST_ASSERT_EQUAL_FLOAT(125.0f, camera(meter).ratedIso);  // a third of a stop up from 100

  click(meter);
  turn(meter, 1);
  TEST_ASSERT_EQUAL(1, meter.selectedCamera);

  // After the camera, a click comes back round to the set value.
  click(meter);
  turn(meter, 1);
  TEST_ASSERT_EQUAL_FLOAT(9.0f, camera(meter).fNumber);
}

void test_each_camera_keeps_its_own_values_and_the_cameras_go_round(void) {
  Meter meter = newMeter();
  turn(meter, 6);  // camera 1 to f/16
  clicks(meter, 3);
  turn(meter, 1);  // on to camera 2
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera(meter).fNumber);

  turn(meter, 3);  // past camera 4, back to camera 1
  TEST_ASSERT_EQUAL(0, meter.selectedCamera);
  TEST_ASSERT_EQUAL_FLOAT(16.0f, camera(meter).fNumber);

  turn(meter, -1);
  TEST_ASSERT_EQUAL(3, meter.selectedCamera);
}

// Sunny 16: 1884.5 lux on the sensor is EV 15, and ISO 100 film at f/16 wants
// 1/125. Opening up a stop to f/11 wants 1/250, with no new reading.
void test_a_reading_gives_a_result_that_follows_later_changes(void) {
  Meter meter = newMeter();
  TEST_ASSERT_FALSE(meter.hasReading);

  turn(meter, 6);  // f/16
  takeReading(meter, 1884.5f);
  TEST_ASSERT_TRUE(meter.hasReading);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.0f, readingEv(meter));
  TEST_ASSERT_FALSE(readingTooDark(meter));
  TEST_ASSERT_EQUAL(125, currentExposure(meter).shutterDenominator);

  turn(meter, -3);  // f/11
  TEST_ASSERT_EQUAL(250, currentExposure(meter).shutterDenominator);

  takeReading(meter, 0.01f);
  TEST_ASSERT_TRUE(readingTooDark(meter));
}

void test_holding_the_knob_opens_the_settings_where_the_set_value_is_chosen(void) {
  Meter meter = newMeter();

  hold(meter);
  TEST_ASSERT_TRUE(meter.inSettings);
  turn(meter, 1);
  TEST_ASSERT_TRUE(camera(meter).set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera(meter).fNumber);  // the knob no longer reaches it

  hold(meter);
  TEST_ASSERT_FALSE(meter.inSettings);
  turn(meter, 1);  // back on the main screen, the set value is now the time
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 60.0f, camera(meter).seconds);
}

// FP4+ has a box speed of 125.
void test_loading_a_film_resets_the_rated_iso_and_leaves_compensation(void) {
  Meter meter = newMeter();
  click(meter);
  turn(meter, 3);  // compensation +1
  click(meter);
  turn(meter, 2);  // rated ISO 160

  load(meter, "FP4+");
  TEST_ASSERT_EQUAL_STRING("FP4+", loadedFilm(meter).name);
  TEST_ASSERT_EQUAL_FLOAT(125.0f, camera(meter).ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, camera(meter).compensationStops);
}

// FP4+ at ISO 125 and f/256 meters 16 s in 188.45 lux (EV 11.68). Ilford's
// exponent for FP4+ is 1.26, so 16 s becomes 16^1.26 = 32.9 s.
void test_a_result_uses_the_loaded_films_reciprocity_correction(void) {
  Meter meter = newMeter();
  load(meter, "FP4+");
  turn(meter, 30);  // f/256

  takeReading(meter, 188.45f);

  TEST_ASSERT_FLOAT_WITHIN(0.2f, 16.0f, currentExposure(meter).meteredSeconds);
  TEST_ASSERT_FLOAT_WITHIN(0.4f, 32.9f, currentExposure(meter).correctedSeconds);
}

// With a built-in film loaded the settings go straight from the film to the
// sleep setting. With a custom film loaded, its three numbers come between.
void test_a_custom_film_is_edited_in_the_settings_while_it_is_loaded(void) {
  Meter meter = newMeter();
  hold(meter);
  click(meter);  // film
  click(meter);
  TEST_ASSERT_TRUE(meter.setting == Setting::Sleep);

  hold(meter);
  hold(meter);  // settings again, from the top
  click(meter);
  turn(meter, -4);  // back past the first film to the first custom film
  TEST_ASSERT_EQUAL_STRING("Custom 1", loadedFilm(meter).name);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, camera(meter).ratedIso);

  click(meter);
  turn(meter, 6);  // box speed 100 to 400
  click(meter);
  turn(meter, 1);  // threshold 1 s to 2 s
  click(meter);
  turn(meter, 31);  // exponent 1.00 to 1.31
  TEST_ASSERT_EQUAL_FLOAT(400.0f, loadedFilm(meter).boxSpeed);
  // Changing the box speed takes the rated ISO with it, as loading a film does.
  TEST_ASSERT_EQUAL_FLOAT(400.0f, camera(meter).ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, meter.cameras[1].camera.ratedIso);  // Acros II, untouched
  TEST_ASSERT_EQUAL_FLOAT(2.0f, loadedFilm(meter).reciprocity.thresholdSeconds);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.31f, loadedFilm(meter).reciprocity.exponent);

  click(meter);
  TEST_ASSERT_TRUE(meter.setting == Setting::Sleep);
}

// Calibration moves in tenths of a stop, and the EV of the held reading moves
// with it, so it can be turned until the EV matches a reference.
void test_sleep_and_calibration_are_the_last_two_settings(void) {
  Meter meter = newMeter();
  takeReading(meter, 1884.5f);  // EV 15
  TEST_ASSERT_TRUE(meter.sleeps);

  hold(meter);
  clicks(meter, 2);  // sleep
  turn(meter, 1);
  TEST_ASSERT_FALSE(meter.sleeps);

  click(meter);  // calibration
  turn(meter, 3);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.3f, meter.calibrationStops);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.3f, readingEv(meter));
  turn(meter, -100);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, -5.0f, meter.calibrationStops);

  click(meter);  // round to the top of the settings
  TEST_ASSERT_TRUE(meter.setting == Setting::Set);
}

void test_the_main_screen_shows_the_camera_its_settings_and_the_result(void) {
  Meter meter = newMeter();
  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", screen.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("f/8", screen.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.middleRight.c_str());
  TEST_ASSERT_EQUAL_STRING("--", screen.large.c_str());  // no reading yet

  turn(meter, 6);  // f/16: sunny 16 at ISO 100 is 1/125
  takeReading(meter, 1884.5f);
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).leftover.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).reciprocityMark.c_str());

  // A third of a stop darker (EV 14.67 is 1495.7 lux) leaves 1/125 a third short.
  takeReading(meter, 1495.7f);
  TEST_ASSERT_EQUAL_STRING("+0.3", screenText(meter).leftover.c_str());

  // At ISO 400 and f/256 in EV 10 (58.9 lux), HP5+ lengthens 16 s to 38 s:
  // Ilford's exponent for it is 1.31, and 16^1.31 is 37.8.
  load(meter, "HP5+");
  turn(meter, 24);
  takeReading(meter, 58.9f);
  TEST_ASSERT_EQUAL_STRING("38s", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("R", screenText(meter).reciprocityMark.c_str());

  takeReading(meter, 0.01f);
  TEST_ASSERT_EQUAL_STRING("too dark", screenText(meter).large.c_str());
}

void test_the_main_screen_highlights_the_value_the_knob_is_on(void) {
  Meter meter = newMeter();
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleLeft);

  click(meter);  // compensation: shown even at zero while the knob is on it
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleRight);
  TEST_ASSERT_EQUAL_STRING("0.0", screenText(meter).middleRight.c_str());
  turn(meter, 4);
  TEST_ASSERT_EQUAL_STRING("+1.3", screenText(meter).middleRight.c_str());

  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::TopRight);
  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::TopLeft);
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("2 Acros II", screenText(meter).topLeft.c_str());
}

void test_the_settings_screen_names_each_item_and_shows_its_value(void) {
  Meter meter = newMeter();
  takeReading(meter, 1884.5f);  // EV 15
  hold(meter);

  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Settings", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Set", screen.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("aperture", screen.value.c_str());
  TEST_ASSERT_TRUE(screen.highlighted == Piece::Value);
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("time", screenText(meter).value.c_str());

  click(meter);
  turn(meter, -4);
  TEST_ASSERT_EQUAL_STRING("Film", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("Custom 1", screenText(meter).value.c_str());

  click(meter);
  TEST_ASSERT_EQUAL_STRING("Box speed", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", screenText(meter).value.c_str());

  click(meter);
  turn(meter, -1);
  TEST_ASSERT_EQUAL_STRING("Threshold", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("0.5s", screenText(meter).value.c_str());

  click(meter);
  turn(meter, 31);
  TEST_ASSERT_EQUAL_STRING("Exponent", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1.31", screenText(meter).value.c_str());

  click(meter);
  TEST_ASSERT_EQUAL_STRING("Sleep", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("after 30s", screenText(meter).value.c_str());
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("never", screenText(meter).value.c_str());

  // Calibration is the one place the EV of the reading is shown.
  click(meter);
  turn(meter, 3);
  TEST_ASSERT_EQUAL_STRING("Calibrate", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", screenText(meter).value.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 15.3", screenText(meter).middleRight.c_str());
}

// A reading in the dark takes seconds, so the result gives way to "..." while
// it is taken. Everything else on the screen stays as it was.
void test_the_screen_says_so_while_a_reading_is_taken_or_the_sensor_is_missing(void) {
  Meter meter = newMeter();
  load(meter, "HP5+");
  turn(meter, 24);  // f/128
  takeReading(meter, 58.9f);  // 4 s, which HP5+ lengthens: a result with a reciprocity mark

  ScreenText waiting = waitingText(meter, true);
  TEST_ASSERT_EQUAL_STRING("...", waiting.large.c_str());
  TEST_ASSERT_EQUAL_STRING("", waiting.leftover.c_str());
  TEST_ASSERT_EQUAL_STRING("", waiting.reciprocityMark.c_str());
  TEST_ASSERT_EQUAL_STRING("1 HP5+", waiting.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/128", waiting.middleLeft.c_str());

  TEST_ASSERT_EQUAL_STRING("no sensor", waitingText(meter, false).large.c_str());

  // In the settings it takes the place of the setting's value.
  hold(meter);
  waiting = waitingText(meter, true);
  TEST_ASSERT_EQUAL_STRING("...", waiting.large.c_str());
  TEST_ASSERT_EQUAL_STRING("", waiting.value.c_str());
  TEST_ASSERT_EQUAL_STRING("Set", waiting.middleLeft.c_str());
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_new_meter_turns_the_first_cameras_aperture);
  RUN_TEST(test_a_click_moves_the_knob_to_the_next_value_on_the_main_screen);
  RUN_TEST(test_each_camera_keeps_its_own_values_and_the_cameras_go_round);
  RUN_TEST(test_a_reading_gives_a_result_that_follows_later_changes);
  RUN_TEST(test_holding_the_knob_opens_the_settings_where_the_set_value_is_chosen);
  RUN_TEST(test_loading_a_film_resets_the_rated_iso_and_leaves_compensation);
  RUN_TEST(test_a_result_uses_the_loaded_films_reciprocity_correction);
  RUN_TEST(test_a_custom_film_is_edited_in_the_settings_while_it_is_loaded);
  RUN_TEST(test_sleep_and_calibration_are_the_last_two_settings);
  RUN_TEST(test_the_main_screen_shows_the_camera_its_settings_and_the_result);
  RUN_TEST(test_the_main_screen_highlights_the_value_the_knob_is_on);
  RUN_TEST(test_the_settings_screen_names_each_item_and_shows_its_value);
  RUN_TEST(test_the_screen_says_so_while_a_reading_is_taken_or_the_sensor_is_missing);
  return UNITY_END();
}
