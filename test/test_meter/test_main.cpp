// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

#include "driver_unity.h"
#include "saved.h"
#include "meter.h"
#include "screen.h"

// How the reading button, the knob and the settings button drive the meter, as
// docs/spec-v1.md describes it.
//
// A test goes to a row of the settings, or to a film, by its name: turnTo and
// load, from test/driver.h. One test lists the rows of the settings in their
// order. A turn is counted only where the count is what the test is about, and
// the test says so.

void setUp(void) {}
void tearDown(void) {}

namespace {

// The selected camera's settings.
const Camera& camera(const Meter& meter) { return meter.cameras[meter.selectedCamera].values(); }

// Whether the settings are open, at any level of them.
bool inSettings(const Meter& meter) { return meter.settings.where() != Where::MainScreen; }

void clicks(Meter& meter, int count) {
  for (int i = 0; i < count; i++) click(meter);
}

void assertRow(const char* name, const char* value, const Row& row) {
  TEST_ASSERT_EQUAL_STRING(name, row.name.c_str());
  TEST_ASSERT_EQUAL_STRING(value, row.value.c_str());
}

// Makes the time the set value of a camera that has its aperture set, as the
// user would: which value is set has a row of the settings, "Set", and a click
// swaps it. The settings button opens the settings and leaves them.
void setTheTime(Meter& meter) {
  pressSettingsButton(meter);
  turnTo(meter, "Set");
  click(meter);
  pressSettingsButton(meter);
}

// The same again swaps it back: the aperture is the set value once more.
void setTheAperture(Meter& meter) { setTheTime(meter); }

// Turns the selected camera's fastest speed, as the user would: a click opens
// its row of the settings, and turning on gives the next slower speed. The
// settings button closes the row and then leaves the settings. A new meter's
// cameras are at 1/8000, so four clicks on is 1/500: 1/4000, 1/2000, 1/1000,
// 1/500.
void turnTheFastestSpeed(Meter& meter, int clicksOn) {
  pressSettingsButton(meter);
  turnTo(meter, "Fastest");
  click(meter);
  turn(meter, clicksOn);
  pressSettingsButton(meter);
  pressSettingsButton(meter);
}

// Turns the selected camera's aperture in the settings, as the user would: a
// click opens the Aperture row, and each click of a turn is one whole
// f-number. The settings button closes the row and then leaves the settings.
void turnTheApertureRow(Meter& meter, int clicksOn) {
  pressSettingsButton(meter);
  turnTo(meter, "Aperture");
  click(meter);
  turn(meter, clicksOn);
  pressSettingsButton(meter);
  pressSettingsButton(meter);
}

// Opens a custom film's numbers from the main screen, as the user would: a
// click on the custom films' row of the settings opens the list of them,
// turning moves through it, and a click opens the one the highlight is on.
void openCustomFilm(Meter& meter, const char* name) {
  pressSettingsButton(meter);
  turnTo(meter, "Custom films");
  click(meter);
  turnTo(meter, name);
  click(meter);
}

// The film a camera has loaded, by the camera's place among the four, from 0.
const char* filmIn(const Meter& meter, int camera) {
  return filmOf(meter.cameras[camera].film(), meter.customFilms).name;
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

// The set value, compensation, the camera, the rated ISO, and round again.
// Every camera of a new meter is at f/8 and ISO 100.
void test_a_click_moves_the_knob_to_the_next_value_on_the_main_screen(void) {
  Meter meter = newMeter();

  click(meter);
  turn(meter, 1);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.333f, camera(meter).compensationStops);

  click(meter);
  turn(meter, 1);
  TEST_ASSERT_EQUAL(1, meter.selectedCamera);
  TEST_ASSERT_EQUAL_FLOAT(100.0f, camera(meter).ratedIso);

  click(meter);
  turn(meter, 1);
  TEST_ASSERT_EQUAL(1, meter.selectedCamera);
  TEST_ASSERT_EQUAL_FLOAT(125.0f, camera(meter).ratedIso);  // a third of a stop up from 100

  // After the rated ISO, a click comes back round to the set value.
  click(meter);
  turn(meter, 1);
  TEST_ASSERT_EQUAL_FLOAT(125.0f, camera(meter).ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(9.0f, camera(meter).fNumber);
}

void test_each_camera_keeps_its_own_values_and_the_cameras_go_round(void) {
  Meter meter = newMeter();
  turn(meter, 6);  // camera 1 to f/16
  clicks(meter, 2);
  turn(meter, 1);  // on to camera 2
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera(meter).fNumber);

  turn(meter, 3);  // past camera 4, back to camera 1
  TEST_ASSERT_EQUAL(0, meter.selectedCamera);
  TEST_ASSERT_EQUAL_FLOAT(16.0f, camera(meter).fNumber);

  turn(meter, -1);
  TEST_ASSERT_EQUAL(3, meter.selectedCamera);
}

// Sunny 16: 862.0 lux on the sensor is EV 15 behind the 30 degree tube, since
// 2^15 / 38.01 = 862.0 (test_exposure works the sum), and ISO 100 film at f/16
// wants 1/125. Opening up a stop to f/11 wants 1/250, with no new reading.
void test_a_reading_gives_a_result_that_follows_later_changes(void) {
  Meter meter = newMeter();
  TEST_ASSERT_FALSE(meter.reading.has_value());

  turn(meter, 6);  // f/16
  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_TRUE(meter.reading.has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.0f, readingEv(meter).value_or(NAN));
  TEST_ASSERT_EQUAL(125, currentExposure(meter)->shutterDenominator);

  turn(meter, -3);  // f/11
  TEST_ASSERT_EQUAL(250, currentExposure(meter)->shutterDenominator);
}

// A result needs a light the meter stands behind. A reading ends in one of
// five ways (lib/sensor), and the other four give none: until the last
// reading is a light the meter has no result to show or to make a set value
// of, and no EV. Each takes the place of the reading before, so a light that
// was held is gone. 862.0 lux is sunny 16, and f/8 at ISO 100 wants 1/500
// there: two stops faster than f/16's 1/125.
void test_only_a_light_the_meter_stands_behind_gives_a_result(void) {
  Meter meter = newMeter();
  TEST_ASSERT_FALSE(currentExposure(meter).has_value());
  TEST_ASSERT_FALSE(readingEv(meter).has_value());

  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_TRUE(currentExposure(meter).has_value());
  TEST_ASSERT_EQUAL(500, currentExposure(meter)->shutterDenominator);

  for (Reading none :
       {Reading::tooDark(), Reading::tooBright(), Reading::unsteady(), Reading::noAnswer()}) {
    takeReading(meter, lightOf(862.0f));
    takeReading(meter, none);
    TEST_ASSERT_TRUE(meter.reading->kind() == none.kind());
    TEST_ASSERT_FALSE(currentExposure(meter).has_value());
    TEST_ASSERT_FALSE(readingEv(meter).has_value());
  }
}

// A reading that was never taken and one that was too dark are two things,
// and the meter holds them as two: none, and a reading that says it was too
// dark. Each has its own words where the result goes.
void test_no_reading_yet_is_not_a_reading_that_was_too_dark(void) {
  Meter meter = newMeter();
  TEST_ASSERT_FALSE(meter.reading.has_value());
  TEST_ASSERT_EQUAL_STRING("--", screenText(meter).large.c_str());

  takeReading(meter, Reading::tooDark());
  TEST_ASSERT_TRUE(meter.reading.has_value());
  TEST_ASSERT_TRUE(meter.reading->kind() == Reading::Kind::TooDark);
  TEST_ASSERT_EQUAL_STRING("too dark", screenText(meter).large.c_str());
}

// Each way a reading ends with no light has its own words on the main screen,
// where the result would be, with no leftover and no mark beside them
// (docs/spec-v1.md, "Reading"). They stay until the next reading.
void test_the_main_screen_says_why_a_reading_gave_no_result(void) {
  Meter meter = newMeter();
  const struct {
    Reading reading;
    const char* words;
  } each[] = {
      {Reading::tooDark(),   "too dark"  },
      {Reading::tooBright(), "too bright"},
      {Reading::unsteady(),  "unsteady"  },
  };
  for (const auto& one : each) {
    takeReading(meter, lightOf(684.2f));  // 1/125 with a leftover, to be replaced
    takeReading(meter, one.reading);
    ScreenText screen = screenText(meter);
    TEST_ASSERT_EQUAL_STRING(one.words, screen.large.c_str());
    TEST_ASSERT_EQUAL_STRING("", screen.leftover.c_str());
    TEST_ASSERT_EQUAL_STRING("", screen.resultMark.c_str());
  }
  // The four of them, as the screen code words them. The fourth is the next
  // test's, and is said while a reading fails too: the waiting screens below.
  TEST_ASSERT_EQUAL_STRING("no sensor", noLightWords(Reading::Kind::NoAnswer));
  TEST_ASSERT_EQUAL_STRING("", noLightWords(Reading::Kind::Light));
}

// A sensor that gave no answer takes the reading before with it, as any
// reading that gave no light does (docs/spec-v1.md, "Reading"): the screen
// shows a result only from the last reading, so the result of the one before,
// 1/125 with a leftover, is gone, and "no sensor" stands in its place with no
// leftover and no mark. It takes the place of a reading that was too dark as
// well, and on a new meter of none at all. A result with the reciprocity mark
// loses the mark with it: HP5+ at ISO 400 and f/256 in EV 10 (26.9 lux) is
// 38 s and "R" (worked with the marks' own tests, below).
void test_a_sensor_that_gave_no_answer_takes_the_reading_before_with_it(void) {
  Meter meter = newMeter();
  takeReading(meter, Reading::noAnswer());
  TEST_ASSERT_EQUAL_STRING("no sensor", screenText(meter).large.c_str());

  turn(meter, 6);  // f/16
  takeReading(meter, lightOf(684.2f));
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", screenText(meter).leftover.c_str());
  takeReading(meter, Reading::noAnswer());
  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("no sensor", screen.large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.leftover.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.resultMark.c_str());
  TEST_ASSERT_FALSE(currentExposure(meter).has_value());

  takeReading(meter, Reading::tooDark());
  takeReading(meter, Reading::noAnswer());
  TEST_ASSERT_EQUAL_STRING("no sensor", screenText(meter).large.c_str());

  load(meter, "HP5+");
  turn(meter, 24);  // f/16 to f/256
  takeReading(meter, lightOf(26.9f));
  TEST_ASSERT_EQUAL_STRING("38s", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("R", screenText(meter).resultMark.c_str());
  takeReading(meter, Reading::noAnswer());
  TEST_ASSERT_EQUAL_STRING("no sensor", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).resultMark.c_str());
}

// The settings button opens the settings from the main screen, on their first
// row, which is the film. A new meter has Acros II loaded.
void test_the_settings_button_opens_the_settings_from_the_main_screen(void) {
  Meter meter = newMeter();
  TEST_ASSERT_EQUAL_STRING("1 Acros II", screenText(meter).topLeft.c_str());

  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("Settings", screenText(meter).topLeft.c_str());
  assertRow("Film", "Acros II", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
}

// In the settings the button goes back one level at a time. An open row closes
// and keeps what was turned: three clicks of the knob on calibration are three
// tenths of a stop. From the list of rows it goes back to the main screen.
void test_the_settings_button_goes_back_from_an_open_row_to_the_list_and_then_to_the_main_screen(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  click(meter);
  turn(meter, 3);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::RowValue);

  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("Settings", screenText(meter).topLeft.c_str());
  assertRow("Calibrate", "+0.3", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);

  pressSettingsButton(meter);
  TEST_ASSERT_FALSE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("1 Acros II", screenText(meter).topLeft.c_str());

  // The settings open on their first row the next time, wherever they were left.
  pressSettingsButton(meter);
  assertRow("Film", "Acros II", highlightedRow(meter));
}

// In the settings a turn moves the highlight from row to row and changes no
// value. Which value is set has two values, so a click on its row swaps it.
// The turn after the click is counted, since what a turn does there is what
// is tested: it moves on from the row and swaps nothing back.
void test_in_the_settings_a_turn_moves_the_highlight_and_a_click_swaps_which_value_is_set(void) {
  Meter meter = newMeter();

  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(inSettings(meter));
  turnTo(meter, "Set");  // from the film row to which value is set
  TEST_ASSERT_TRUE(camera(meter).set == Set::Aperture);
  click(meter);
  TEST_ASSERT_TRUE(camera(meter).set == Set::Time);
  turn(meter, 1);
  TEST_ASSERT_TRUE(camera(meter).set == Set::Time);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera(meter).fNumber);
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 125.0f, camera(meter).seconds);

  pressSettingsButton(meter);
  TEST_ASSERT_FALSE(inSettings(meter));
  turn(meter, 1);  // back on the main screen, the set value is now the time
  TEST_ASSERT_EQUAL_FLOAT(1.0f / 60.0f, camera(meter).seconds);
}

// Swapping which value is set starts from the result, so the exposure stays
// where it was. Sunny 16: f/16 at ISO 100 in EV 15 (862.0 lux) is 1/125, so
// 1/125 becomes the set time. The camera's own last time, 1/30, is passed over.
//
// The other way round, on a new meter: its time is 1/125 and its aperture f/8.
// 1/125 in the same light wants f/16, so f/16 becomes the set aperture.
void test_swapping_which_value_is_set_starts_from_the_result(void) {
  Meter meter = newMeter();
  setTheTime(meter);
  turn(meter, 2);  // 1/125 to 1/60 and 1/30
  setTheAperture(meter);
  turn(meter, 6);  // f/16
  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).large.c_str());

  setTheTime(meter);
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/16", screenText(meter).large.c_str());

  meter = newMeter();
  setTheTime(meter);
  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_EQUAL_STRING("f/16", screenText(meter).large.c_str());

  setTheAperture(meter);
  TEST_ASSERT_EQUAL_STRING("f/16", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).large.c_str());
}

// A long result gives the nearest time that can be set, past 60 s as under it
// (docs/spec-v1.md, "Screen and controls"). f/256 is 8 stops smaller than
// f/16, which wants 1/125 (really 1/128) in EV 15, so f/256 wants 2 s there.
// EV 9 is 6 stops darker, 862.0 / 64 = 13.47 lux, and wants 2 x 64 = 128 s.
// Acros II is given half a stop from a metered 85 s, which is 1.414 times as
// long: 181 s, "3m 1s". That is 181 / 120 = 1.51 times 2 m, and 4 m is 240 /
// 181 = 1.33 times it, so the set time is 4m.
//
// The times that can be set end at 16 h, and a result runs to 24 hours, so one
// between the two gives 16 h. A custom film starts at ISO 100 with no
// correction. With fifteen stops of compensation the 2 s of f/256 in EV 15 is
// 2 x 32 768 = 65 536 s, which is 18 hours and 12 minutes. The sensor counts
// in whole numbers, which is a minute either way at that length, so only the
// hours are held to.
//
// A result over 24 hours is "too long", and gives 16 h as well. HP5+ at ISO
// 400 and f/256 in EV 10 (26.9 lux) with ten stops of compensation is nearly
// four days.
void test_a_long_result_gives_the_nearest_time_that_can_be_set_and_16_hours_at_the_most(void) {
  Meter meter = newMeter();
  turn(meter, 30);  // f/256
  takeReading(meter, lightOf(13.47f));
  TEST_ASSERT_EQUAL_STRING("3m 1s", screenText(meter).large.c_str());
  setTheTime(meter);
  TEST_ASSERT_EQUAL_STRING("4m", screenText(meter).middleLeft.c_str());

  meter = newMeter();
  load(meter, "Custom 1");
  turn(meter, 30);  // f/256
  click(meter);
  turn(meter, 45);  // compensation +15
  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_EQUAL_STRING_LEN("18h ", screenText(meter).large.c_str(), 4);
  setTheTime(meter);
  TEST_ASSERT_EQUAL_STRING("16h", screenText(meter).middleLeft.c_str());

  meter = newMeter();
  load(meter, "HP5+");
  turn(meter, 30);  // f/256
  click(meter);
  turn(meter, 30);  // compensation +10
  takeReading(meter, lightOf(26.9f));
  TEST_ASSERT_EQUAL_STRING("too long", screenText(meter).large.c_str());
  setTheTime(meter);
  TEST_ASSERT_EQUAL_STRING("16h", screenText(meter).middleLeft.c_str());
}

// With no result to start from, the new set value is the camera's last value
// of that kind: here 1/30 and f/8. That is so before any reading, and when the
// last reading gave no light, whichever way.
void test_with_no_result_swapping_which_value_is_set_gives_the_cameras_last_value(void) {
  Meter meter = newMeter();
  setTheTime(meter);
  turn(meter, 2);  // 1/125 to 1/60 and 1/30
  setTheAperture(meter);
  TEST_ASSERT_EQUAL_STRING("f/8", screenText(meter).middleLeft.c_str());
  setTheTime(meter);
  TEST_ASSERT_EQUAL_STRING("1/30", screenText(meter).middleLeft.c_str());

  const struct {
    Reading reading;
    const char* words;
  } each[] = {
      {Reading::tooDark(),   "too dark"  },
      {Reading::tooBright(), "too bright"},
      {Reading::unsteady(),  "unsteady"  },
      {Reading::noAnswer(),  "no sensor" },
  };
  for (const auto& one : each) {
    takeReading(meter, lightOf(862.0f));  // a result, which the next reading takes with it
    takeReading(meter, one.reading);
    TEST_ASSERT_EQUAL_STRING(one.words, screenText(meter).large.c_str());
    setTheAperture(meter);
    TEST_ASSERT_EQUAL_STRING("f/8", screenText(meter).middleLeft.c_str());
    setTheTime(meter);
    TEST_ASSERT_EQUAL_STRING("1/30", screenText(meter).middleLeft.c_str());
  }
}

// The settings are a list, three rows at a time under their name. They open
// on the first row, the film, with the two rows after it: which value is set
// and the lock. A new meter has Acros II loaded and its aperture set, and
// nothing locked.
void test_opening_the_settings_shows_the_film_row_highlighted_with_the_rows_after_it(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);

  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Settings", screen.topLeft.c_str());
  assertRow("Film", "Acros II", screen.rows[0]);
  assertRow("Set", "aperture", screen.rows[1]);
  assertRow("Lock", "off", screen.rows[2]);
  TEST_ASSERT_TRUE(screen.highlighted == Piece::Row);
  TEST_ASSERT_EQUAL(0, screen.highlightedRow);

  // The list takes the place of everything under the top line.
  TEST_ASSERT_EQUAL_STRING("", screen.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.middleRight.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.large.c_str());
}

// The rows in order: the film, which value is set, the lock, the camera's
// fastest speed, its aperture, the custom films, sleep, the calibration lock,
// calibration, the firmware's version or commit and the diagnostics
// (docs/spec-v1.md, "Screen and controls"). The list joins at its ends. The rows are the same whatever film is loaded: a custom
// film's numbers are not among them, even while one is loaded.
//
// This is the one test that says what order the rows are in, and it counts its
// way through them. Every other test goes to a row by its name, so a row that
// is added or moved is put right here, and in the few tests that spell out
// which rows show beside one another on a screen.
void test_turning_moves_the_highlight_through_the_rows_in_order_and_round_again(void) {
  Meter meter = newMeter();
  const char* const rows[] = {"Film",      "Set",          "Lock",        "Fastest",
                              "Aperture",  "Custom films", "Sleep",       "Cal lock",
                              "Calibrate", "Firmware",     "Diagnostics", "Film"};
  const char* const loaded[] = {"Acros II", "Custom 1"};
  for (const char* film : loaded) {
    load(meter, film);
    pressSettingsButton(meter);
    for (const char* row : rows) {
      TEST_ASSERT_EQUAL_STRING(row, highlightedRow(meter).name.c_str());
      TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
      turn(meter, 1);
    }
    turn(meter, -2);  // back the other way, past the first row to the last
    TEST_ASSERT_EQUAL_STRING("Diagnostics", highlightedRow(meter).name.c_str());
    turn(meter, 5);  // five on from the last of eleven rows is the fifth
    TEST_ASSERT_EQUAL_STRING("Aperture", highlightedRow(meter).name.c_str());
    pressSettingsButton(meter);
  }
}

// The row the knob is on shows with the row before it and the row after it.
// The first row has none before it and the last has none after, so there the
// two rows beyond on the other side show, and the list is seen to end.
void test_the_highlighted_row_shows_with_its_neighbours(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Lock");
  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Set", screen.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Lock", screen.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Fastest", screen.rows[2].name.c_str());
  TEST_ASSERT_EQUAL(1, screen.highlightedRow);

  turnTo(meter, "Diagnostics");  // the last row
  screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Calibrate", screen.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Firmware", screen.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Diagnostics", screen.rows[2].name.c_str());
  TEST_ASSERT_EQUAL(2, screen.highlightedRow);
}

// The film row opens the list of films, each with its box speed, at the film
// that is loaded. The films are in alphabetical order with the custom films
// last (docs/spec-v1.md, "Film and reciprocity"), and the list joins at its
// ends. A number in a name counts as a number, so Delta 3200 comes after Delta
// 400. A custom film starts at ISO 100. Box speeds are the makers': CHS 100 II,
// Delta 100 and Kentmere 100 are 100, Gold 200 is 200, Delta 400 and HP5+ are
// 400 and Delta 3200 is 3200. The turns are counted, since the order of the
// films and where the list joins are what is tested here.
void test_the_film_row_opens_the_list_of_films_at_the_loaded_film(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  click(meter);

  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Film", screen.topLeft.c_str());
  assertRow("Acros II", "100", screen.rows[0]);
  assertRow("CHS 100 II", "100", screen.rows[1]);
  assertRow("Delta 100", "100", screen.rows[2]);
  TEST_ASSERT_TRUE(screen.highlighted == Piece::Row);
  TEST_ASSERT_EQUAL(0, screen.highlightedRow);

  turn(meter, 3);
  screen = screenText(meter);
  assertRow("Delta 100", "100", screen.rows[0]);
  assertRow("Delta 400", "400", screen.rows[1]);
  assertRow("Delta 3200", "3200", screen.rows[2]);
  TEST_ASSERT_EQUAL(1, screen.highlightedRow);

  turn(meter, -4);  // back past the first film to the last
  screen = screenText(meter);
  assertRow("Custom 2", "100", screen.rows[0]);
  assertRow("Custom 3", "100", screen.rows[1]);
  assertRow("Custom 4", "100", screen.rows[2]);
  TEST_ASSERT_EQUAL(2, screen.highlightedRow);
  pressSettingsButton(meter);  // back to the settings
  pressSettingsButton(meter);  // and to the main screen

  load(meter, "HP5+");
  pressSettingsButton(meter);
  click(meter);
  screen = screenText(meter);
  assertRow("Gold 200", "200", screen.rows[0]);
  assertRow("HP5+", "400", screen.rows[1]);
  assertRow("Kentmere100", "100", screen.rows[2]);
  TEST_ASSERT_EQUAL(1, screen.highlightedRow);
}

// The list of films says where the highlight is, at the right of its top
// line: the place of the film the knob is on, counted from 1, out of every
// film on the list, built-in and custom, as "12/42" (docs/spec-v1.md, "Screen
// and controls"). It follows the highlight. The list has 42 films: the
// thirty-eight built in (README.md) and the four custom films. Acros II is the
// first and CHS 100 II the second. The custom films are last, so Custom 4 is
// the 42nd and Custom 1 the 39th. The settings themselves show no place. The
// turns are counted, since a place is a count.
//
// A film added to the built-in list changes these numbers: CONTRIBUTING.md,
// "Adding a film".
void test_the_list_of_films_shows_the_place_of_the_highlighted_film_out_of_them_all(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).topRight.c_str());
  click(meter);

  TEST_ASSERT_EQUAL_STRING("Acros II", highlightedRow(meter).name.c_str());
  TEST_ASSERT_EQUAL_STRING("1/42", screenText(meter).topRight.c_str());
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("CHS 100 II", highlightedRow(meter).name.c_str());
  TEST_ASSERT_EQUAL_STRING("2/42", screenText(meter).topRight.c_str());

  turn(meter, -2);  // back past the first film to the last
  TEST_ASSERT_EQUAL_STRING("Custom 4", highlightedRow(meter).name.c_str());
  TEST_ASSERT_EQUAL_STRING("42/42", screenText(meter).topRight.c_str());
  turn(meter, -3);
  TEST_ASSERT_EQUAL_STRING("Custom 1", highlightedRow(meter).name.c_str());
  TEST_ASSERT_EQUAL_STRING("39/42", screenText(meter).topRight.c_str());

  // The knob is not on the place, and nothing but the list of films has one.
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).topRight.c_str());
}

// Acros II is rated two stops up here, at 400: six thirds on from 100. The
// list has fewer than 50 films, so 50 turns pass every one of them.
void test_turning_through_the_film_list_loads_no_film_and_leaves_the_rated_iso(void) {
  Meter meter = newMeter();
  clicks(meter, 3);
  turn(meter, 6);
  pressSettingsButton(meter);
  click(meter);

  for (int i = 0; i < 50; i++) {
    turn(meter, 1);
    TEST_ASSERT_EQUAL_STRING("Acros II", loadedFilm(meter).name);
    TEST_ASSERT_EQUAL_FLOAT(400.0f, camera(meter).ratedIso);
  }
}

// FP4+ has a box speed of 125.
void test_a_click_on_a_film_loads_it_at_box_speed_leaves_compensation_and_shows_the_main_screen(void) {
  Meter meter = newMeter();
  click(meter);
  turn(meter, 3);  // compensation +1
  clicks(meter, 2);
  turn(meter, 2);  // rated ISO 160

  load(meter, "FP4+");
  TEST_ASSERT_EQUAL_STRING("FP4+", loadedFilm(meter).name);
  TEST_ASSERT_EQUAL_FLOAT(125.0f, camera(meter).ratedIso);
  TEST_ASSERT_EQUAL_FLOAT(1.0f, camera(meter).compensationStops);
  TEST_ASSERT_FALSE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("1 FP4+", screenText(meter).topLeft.c_str());

  // The settings open on their first row the next time, not in the list of films.
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("Settings", screenText(meter).topLeft.c_str());
  assertRow("Film", "FP4+", highlightedRow(meter));
}

// From the list of films the settings button goes back to the settings, and
// the film the highlight was on is not loaded: only a click loads one. The
// highlight is turned to CHS 100 II, whose box speed is 100 as Acros II's is,
// so the camera is rated a third of a stop up first, at 125, to show that
// nothing was reset.
void test_the_settings_button_goes_back_from_the_list_of_films_to_the_settings_and_loads_nothing(void) {
  Meter meter = newMeter();
  clicks(meter, 3);
  turn(meter, 1);  // rated ISO 125
  pressSettingsButton(meter);
  click(meter);
  turnTo(meter, "CHS 100 II");
  TEST_ASSERT_EQUAL_STRING("Film", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("CHS 100 II", highlightedRow(meter).name.c_str());

  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("Settings", screenText(meter).topLeft.c_str());
  assertRow("Film", "Acros II", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
  TEST_ASSERT_EQUAL_STRING("Acros II", loadedFilm(meter).name);
  TEST_ASSERT_EQUAL_FLOAT(125.0f, camera(meter).ratedIso);

  // The list opens at the film that is loaded the next time, not where it was left.
  click(meter);
  TEST_ASSERT_EQUAL_STRING("Acros II", highlightedRow(meter).name.c_str());

  pressSettingsButton(meter);
  pressSettingsButton(meter);
  TEST_ASSERT_FALSE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("1 Acros II", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("125", screenText(meter).topRight.c_str());
}

// The fault that led to the list of films: turning through the films used to
// load each one, and loading a film resets the rated ISO to its box speed.
// Acros II is rated two stops up here, at 400: six thirds on from 100.
void test_a_camera_rated_away_from_box_speed_keeps_its_rated_iso_when_the_film_list_is_opened_and_left(void) {
  Meter meter = newMeter();
  clicks(meter, 3);
  turn(meter, 6);
  TEST_ASSERT_EQUAL_FLOAT(400.0f, camera(meter).ratedIso);

  pressSettingsButton(meter);  // the settings, which open on the film row
  click(meter);                // the list of films
  turn(meter, 1);
  turn(meter, -1);
  pressSettingsButton(meter);  // back to the settings
  pressSettingsButton(meter);  // and to the main screen
  TEST_ASSERT_FALSE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("Acros II", loadedFilm(meter).name);
  TEST_ASSERT_EQUAL_FLOAT(400.0f, camera(meter).ratedIso);

  // Left with a click on the film that is loaded already, it is the same:
  // only loading a different film resets the rated ISO.
  pressSettingsButton(meter);
  click(meter);
  click(meter);
  TEST_ASSERT_FALSE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("Acros II", loadedFilm(meter).name);
  TEST_ASSERT_EQUAL_FLOAT(400.0f, camera(meter).ratedIso);
}

// No turn of the knob in the settings loads a film or changes a rated ISO
// without a click. Shown over a long run of turns, clicks and presses of the
// settings button picked by a fixed rule, so that a failure can be repeated:
// after each one, every camera's film and rated ISO are compared with what
// they were.
//
// A film is loaded only by a click in the list of films. The one turn in the
// settings that changes a rated ISO is on a custom film's box speed, with that
// film open and the knob on its box speed, which took a click on the film
// (docs/spec-v1.md, "Film and reciprocity"). No click or press there changes
// one, and nothing there loads a film. On the main screen no film is loaded at
// all.
void test_no_turn_in_the_settings_loads_a_film_or_changes_a_rated_iso(void) {
  uint32_t seed = 1;
  auto pick = [&seed](int count) {
    seed = seed * 1664525u + 1013904223u;
    return static_cast<int>((seed >> 16) % static_cast<uint32_t>(count));
  };
  Meter meter = newMeter();
  takeReading(meter, lightOf(862.0f));
  int filmsLoaded = 0;
  for (int step = 0; step < 200000; step++) {
    Meter before = meter;
    int event = pick(10);
    bool turned = event < 6, pressedSettings = event == 9;
    if (turned) {
      turn(meter, pick(41) - 20);
    } else if (pressedSettings) {
      pressSettingsButton(meter);
    } else {
      click(meter);
    }
    bool inFilmList = before.settings.where() == Where::FilmList;
    bool onBoxSpeed = before.settings.where() == Where::CustomFilmNumbers &&
                      before.settings.customNumber() == CustomNumber::BoxSpeed;
    bool mayLoadFilm = inFilmList && !turned && !pressedSettings;
    bool mayChangeRatedIso = mayLoadFilm || (onBoxSpeed && turned) || (!inSettings(before) && turned);
    char where[32];
    std::snprintf(where, sizeof where, "step %d", step);
    for (int i = 0; i < kCameraCount; i++) {
      bool sameFilm = meter.cameras[i].film() == before.cameras[i].film();
      bool sameIso = meter.cameras[i].values().ratedIso == before.cameras[i].values().ratedIso;
      if (!mayLoadFilm) TEST_ASSERT_TRUE_MESSAGE(sameFilm, where);
      if (!mayChangeRatedIso) TEST_ASSERT_TRUE_MESSAGE(sameIso, where);
      filmsLoaded += !sameFilm;
    }
  }
  // The run did load a film, so it reached the list of films and clicked there.
  TEST_ASSERT_GREATER_THAN(0, filmsLoaded);
  // And it changed a custom film's box speed, so it reached a custom film's
  // numbers too: a new meter's are all at ISO 100.
  int boxSpeedsChanged = 0;
  for (const Film& custom : meter.customFilms) boxSpeedsChanged += custom.boxSpeed != 100.0f;
  TEST_ASSERT_GREATER_THAN(0, boxSpeedsChanged);
}

// FP4+ at ISO 125 and f/256 meters 16 s in 86.2 lux (EV 11.68). Ilford's
// exponent for FP4+ is 1.26, so 16 s becomes 16^1.26 = 32.9 s.
void test_a_result_uses_the_loaded_films_reciprocity_correction(void) {
  Meter meter = newMeter();
  load(meter, "FP4+");
  turn(meter, 30);  // f/256

  takeReading(meter, lightOf(86.2f));

  TEST_ASSERT_FLOAT_WITHIN(0.2f, 16.0f, currentExposure(meter)->meteredSeconds);
  TEST_ASSERT_FLOAT_WITHIN(0.4f, 32.9f, currentExposure(meter)->correctedSeconds);
}

// The custom films are edited from a row of the settings, "Custom films",
// which has no value of its own. A click on it opens the four of them as a
// list, each with its box speed as the list of films has it: a custom film
// starts at ISO 100. The list's name is "Custom", which is short enough to
// have "no sensor" beside it. The list opens on the first of them, turning
// moves the highlight and it joins at its ends: those turns are counted, since
// they are what is tested. It shows no place: there are only four. The
// settings button goes back to the settings, on the row the list was opened
// from, and nothing has been loaded.
void test_the_custom_films_row_opens_the_list_of_the_four_custom_films(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Custom films");
  assertRow("Custom films", "", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);

  click(meter);
  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Custom", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.topRight.c_str());
  assertRow("Custom 1", "100", screen.rows[0]);
  assertRow("Custom 2", "100", screen.rows[1]);
  assertRow("Custom 3", "100", screen.rows[2]);
  TEST_ASSERT_TRUE(screen.highlighted == Piece::Row);
  TEST_ASSERT_EQUAL(0, screen.highlightedRow);

  turn(meter, 2);  // the third shows with the second and the fourth
  screen = screenText(meter);
  assertRow("Custom 2", "100", screen.rows[0]);
  assertRow("Custom 3", "100", screen.rows[1]);
  assertRow("Custom 4", "100", screen.rows[2]);
  TEST_ASSERT_EQUAL(1, screen.highlightedRow);
  turn(meter, 1);  // the last
  TEST_ASSERT_EQUAL_STRING("Custom 4", highlightedRow(meter).name.c_str());
  TEST_ASSERT_EQUAL(2, screenText(meter).highlightedRow);
  turn(meter, 1);  // and round to the first
  TEST_ASSERT_EQUAL_STRING("Custom 1", highlightedRow(meter).name.c_str());
  turn(meter, -2);
  TEST_ASSERT_EQUAL_STRING("Custom 3", highlightedRow(meter).name.c_str());

  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("Settings", screenText(meter).topLeft.c_str());
  assertRow("Custom films", "", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
  TEST_ASSERT_EQUAL_STRING("Acros II", loadedFilm(meter).name);

  // The list opens on the first custom film the next time, wherever it was left.
  click(meter);
  TEST_ASSERT_EQUAL_STRING("Custom 1", highlightedRow(meter).name.c_str());
}

// A click on a custom film in that list opens its three numbers, under its
// name: its box speed, threshold and exponent, which start at ISO 100, 1 s and
// 1.00. None of them has to be opened. The value the knob is on is highlighted,
// turning changes it, and a click moves the knob on to the next of them and
// round again, as it does on the main screen. The box speed moves in thirds of
// a stop, the threshold through its times and the exponent by 0.01
// (docs/spec-v1.md, "Film and reciprocity"). The other custom films are left
// as they were.
void test_a_click_on_a_custom_film_opens_its_three_numbers_to_be_turned(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Custom films");
  click(meter);
  turnTo(meter, "Custom 2");
  TEST_ASSERT_EQUAL_STRING("Custom 2", highlightedRow(meter).name.c_str());
  click(meter);

  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Custom 2", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.topRight.c_str());
  assertRow("Box speed", "100", screen.rows[0]);
  assertRow("Threshold", "1s", screen.rows[1]);
  assertRow("Exponent", "1.00", screen.rows[2]);
  TEST_ASSERT_TRUE(screen.highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(0, screen.highlightedRow);

  turn(meter, 6);  // 100 to 400, in thirds of a stop
  assertRow("Box speed", "400", highlightedRow(meter));

  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(1, screenText(meter).highlightedRow);
  turn(meter, 1);  // threshold 1 s to 2 s
  assertRow("Threshold", "2s", highlightedRow(meter));

  click(meter);
  TEST_ASSERT_EQUAL(2, screenText(meter).highlightedRow);
  turn(meter, 31);  // exponent 1.00 to 1.31
  assertRow("Exponent", "1.31", highlightedRow(meter));

  click(meter);  // round to the box speed, which kept what was turned
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::RowValue);
  assertRow("Box speed", "400", highlightedRow(meter));
  TEST_ASSERT_EQUAL_STRING("Custom 2", screenText(meter).topLeft.c_str());

  TEST_ASSERT_EQUAL_FLOAT(400.0f, meter.customFilms[1].boxSpeed);
  TEST_ASSERT_EQUAL_FLOAT(2.0f, meter.customFilms[1].reciprocity.thresholdSeconds);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.31f, meter.customFilms[1].reciprocity.exponent);
  const int others[] = {0, 2, 3};
  for (int other : others) {
    TEST_ASSERT_EQUAL_FLOAT(100.0f, meter.customFilms[other].boxSpeed);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, meter.customFilms[other].reciprocity.thresholdSeconds);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, meter.customFilms[other].reciprocity.exponent);
  }
}

// Each camera given settings of its own, one after another, and then all four
// looked at: nothing done to one reached another, nor does it when the meter
// has slept and woken. Rated ISO and compensation go in thirds of a stop, 100
// to 125 and 400 to 800; f/9 is the aperture after f/8; 1/250 is one speed
// faster than 1/125 and 1/500 four slower than 1/8000; f/300 is 269 clicks on
// from f/8, by way of f/32.
void test_four_cameras_set_differently_each_keep_their_own_settings(void) {
  Meter meter = newMeter();
  auto select = [&meter](int camera) {
    while (meter.field != Field::Camera) click(meter);
    turn(meter, camera - meter.selectedCamera);
  };
  auto turnField = [&meter](Field field, int clicksOn) {
    while (meter.field != field) click(meter);
    turn(meter, clicksOn);
  };
  // Camera 1: Acros II.
  turnField(Field::SetValue, 1);
  turnField(Field::Compensation, 3);
  turnField(Field::RatedIso, 1);
  // Camera 2: HP5+ at 800, its time set, and locked.
  select(1);
  load(meter, "HP5+");
  turnField(Field::RatedIso, 3);
  setTheTime(meter);
  turnField(Field::SetValue, -1);
  flipTheLock(meter);
  // Camera 3: a custom film, less a stop, and a slow shutter.
  select(2);
  load(meter, "Custom 2");
  turnField(Field::Compensation, -3);
  turnTheFastestSpeed(meter, 4);
  // Camera 4: a pinhole camera, locked.
  select(3);
  load(meter, "FP4+");
  pressSettingsButton(meter);
  turnTo(meter, "Aperture");
  click(meter);
  turn(meter, 269);
  pressSettingsButton(meter);
  pressSettingsButton(meter);
  flipTheLock(meter);

  FakeParts parts;
  SavedMeter(parts).store(meter, 0);
  for (const Meter& kept : {meter, SavedMeter(parts).wake()}) {
    const struct {
      const char* film;
      Set set;
      float fNumber, seconds, fastest, iso, compensation;
      bool locked;
    } expected[kCameraCount] = {
        {"Acros II", Set::Aperture, 9.0f,   1.0f / 125, 1.0f / 8000, 125.0f, 1.0f,  false},
        {"HP5+",     Set::Time,     8.0f,   1.0f / 250, 1.0f / 8000, 800.0f, 0.0f,  true },
        {"Custom 2", Set::Aperture, 8.0f,   1.0f / 125, 1.0f / 500,  100.0f, -1.0f, false},
        {"FP4+",     Set::Aperture, 300.0f, 1.0f / 125, 1.0f / 8000, 125.0f, 0.0f,  true },
    };
    for (int i = 0; i < kCameraCount; i++) {
      const Camera& camera = kept.cameras[i].values();
      TEST_ASSERT_EQUAL_STRING(expected[i].film, filmIn(kept, i));
      TEST_ASSERT_TRUE(expected[i].set == camera.set);
      TEST_ASSERT_EQUAL_FLOAT(expected[i].fNumber, camera.fNumber);
      TEST_ASSERT_EQUAL_FLOAT(expected[i].seconds, camera.seconds);
      TEST_ASSERT_EQUAL_FLOAT(expected[i].fastest, camera.fastestSeconds);
      TEST_ASSERT_EQUAL_FLOAT(expected[i].iso, camera.ratedIso);
      TEST_ASSERT_FLOAT_WITHIN(0.001f, expected[i].compensation, camera.compensationStops);
      TEST_ASSERT_EQUAL(expected[i].locked, kept.cameras[i].locked());
    }
  }
}

// Editing a custom film loads nothing and changes no camera's film: Custom 2
// is edited here with Acros II loaded in the selected camera. A box speed is
// where a roll's rated ISO starts, so changing a custom film's box speed takes
// the rated ISO with it in a camera that has that film loaded and is rated at
// its box speed. A camera rated at anything else was rated by the
// photographer, and keeps that, though the box speed passes it on the way: 100
// to 400 goes by 200. Its threshold and exponent move no rated ISO.
//
// Camera 1 has Acros II rated at 125, a third of a stop up from 100. Camera 2
// has Custom 2 rated at 200, three thirds up. Camera 3 has Custom 2 at its box
// speed, 100. Camera 4 has Custom 1 rated at 125.
void test_editing_a_custom_film_loads_nothing_and_moves_the_rated_iso_only_where_it_was_the_box_speed(void) {
  Meter meter = newMeter();
  clicks(meter, 3);  // the knob on the rated ISO
  turn(meter, 1);
  clicks(meter, 3);  // round to the camera
  turn(meter, 1);    // camera 2
  load(meter, "Custom 2");
  click(meter);
  turn(meter, 3);
  clicks(meter, 3);
  turn(meter, 1);  // camera 3
  load(meter, "Custom 2");
  turn(meter, 1);  // camera 4
  load(meter, "Custom 1");
  click(meter);
  turn(meter, 1);
  clicks(meter, 3);
  turn(meter, 1);  // camera 1 again
  TEST_ASSERT_EQUAL_STRING("1 Acros II", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_FLOAT(200.0f, meter.cameras[1].values().ratedIso);

  openCustomFilm(meter, "Custom 2");
  TEST_ASSERT_EQUAL_STRING("Custom 2", screenText(meter).topLeft.c_str());
  click(meter);
  turn(meter, 2);  // its threshold: 4 s
  click(meter);
  turn(meter, 31);  // its exponent: 1.31
  TEST_ASSERT_EQUAL_FLOAT(200.0f, meter.cameras[1].values().ratedIso);
  click(meter);
  turn(meter, 6);  // its box speed: 400

  TEST_ASSERT_EQUAL(0, meter.selectedCamera);
  TEST_ASSERT_EQUAL_STRING("Acros II", filmIn(meter, 0));
  TEST_ASSERT_EQUAL_FLOAT(125.0f, meter.cameras[0].values().ratedIso);
  TEST_ASSERT_EQUAL_STRING("Custom 2", filmIn(meter, 1));
  TEST_ASSERT_EQUAL_FLOAT(200.0f, meter.cameras[1].values().ratedIso);
  TEST_ASSERT_EQUAL_STRING("Custom 2", filmIn(meter, 2));
  TEST_ASSERT_EQUAL_FLOAT(400.0f, meter.cameras[2].values().ratedIso);
  TEST_ASSERT_EQUAL_STRING("Custom 1", filmIn(meter, 3));
  TEST_ASSERT_EQUAL_FLOAT(125.0f, meter.cameras[3].values().ratedIso);
}

// Custom 1 is loaded and its box speed turned to the end of its scale, ISO
// 6400, which the camera follows. The camera is then rated a stop down, at
// 3200: three thirds. The box speed turned down past that and back up leaves
// it there.
void test_a_box_speed_changed_and_put_back_leaves_a_rated_iso_the_photographer_chose(void) {
  Meter meter = newMeter();
  load(meter, "Custom 1");
  openCustomFilm(meter, "Custom 1");
  turn(meter, 100);
  TEST_ASSERT_EQUAL_FLOAT(6400.0f, meter.customFilms[0].boxSpeed);
  TEST_ASSERT_EQUAL_FLOAT(6400.0f, camera(meter).ratedIso);
  pressSettingsButton(meter);
  pressSettingsButton(meter);
  pressSettingsButton(meter);
  clicks(meter, 3);  // the knob on the rated ISO
  turn(meter, -3);
  TEST_ASSERT_EQUAL_FLOAT(3200.0f, camera(meter).ratedIso);

  openCustomFilm(meter, "Custom 1");
  turn(meter, 1);
  TEST_ASSERT_EQUAL_FLOAT(6400.0f, meter.customFilms[0].boxSpeed);
  TEST_ASSERT_EQUAL_FLOAT(3200.0f, camera(meter).ratedIso);

  for (int i = 0; i < 5; i++) turn(meter, -1);
  TEST_ASSERT_EQUAL_FLOAT(2000.0f, meter.customFilms[0].boxSpeed);
  for (int i = 0; i < 5; i++) turn(meter, 1);
  TEST_ASSERT_EQUAL_FLOAT(6400.0f, meter.customFilms[0].boxSpeed);
  TEST_ASSERT_EQUAL_FLOAT(3200.0f, camera(meter).ratedIso);
}

// The settings button goes back one level from each of these too: from a
// custom film's numbers to the list of custom films, on that film, which shows
// its new box speed; from there to the settings, on the row the list was
// opened from; and from the settings to the main screen. What was turned is
// kept. Camera 1 has Acros II loaded throughout.
void test_the_settings_button_goes_back_from_a_custom_films_numbers_one_level_at_a_time(void) {
  Meter meter = newMeter();
  openCustomFilm(meter, "Custom 3");
  turn(meter, 6);  // Custom 3's box speed: 400
  click(meter);    // the knob on its threshold

  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("Custom", screenText(meter).topLeft.c_str());
  assertRow("Custom 3", "400", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);

  // Opened again, the knob is on the first of its numbers, wherever it was left.
  click(meter);
  TEST_ASSERT_EQUAL_STRING("Custom 3", screenText(meter).topLeft.c_str());
  assertRow("Box speed", "400", highlightedRow(meter));
  pressSettingsButton(meter);

  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("Settings", screenText(meter).topLeft.c_str());
  assertRow("Custom films", "", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);

  pressSettingsButton(meter);
  TEST_ASSERT_FALSE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("1 Acros II", screenText(meter).topLeft.c_str());

  // The settings open on their first row the next time, not where they were left.
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("Settings", screenText(meter).topLeft.c_str());
  assertRow("Film", "Acros II", highlightedRow(meter));
}

// Sleep has two values, so a click flips it without opening the row. The
// meter sleeps after 60 seconds untouched (docs/spec-v1.md, "Power and memory").
// The turn off the row and the turn back to it are counted: that a turn moves
// on from a row that is not open is what is tested.
void test_the_sleep_row_flips_on_a_click(void) {
  Meter meter = newMeter();
  TEST_ASSERT_TRUE(meter.sleeps);

  pressSettingsButton(meter);
  turnTo(meter, "Sleep");
  assertRow("Sleep", "after 60s", highlightedRow(meter));
  click(meter);
  TEST_ASSERT_FALSE(meter.sleeps);
  assertRow("Sleep", "never", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);

  turn(meter, 1);  // it was not opened, so the turn moves on
  TEST_ASSERT_FALSE(meter.sleeps);
  TEST_ASSERT_EQUAL_STRING("Cal lock", highlightedRow(meter).name.c_str());
  turn(meter, -1);
  click(meter);
  TEST_ASSERT_TRUE(meter.sleeps);
}

// Calibration moves in tenths of a stop, from -5 to +5. While its row is open
// the EV of the held reading shows at the right of the top line, and moves
// with the value, so it can be turned until the EV matches a reference. That
// is the one place the EV is shown. The row keeps its name. 862.0 lux is EV
// 15, so with the calibration at -5 it is EV 10.
void test_calibration_opens_to_be_turned_and_shows_the_ev_while_it_is_open(void) {
  Meter meter = newMeter();
  takeReading(meter, lightOf(862.0f));

  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  TEST_ASSERT_EQUAL_STRING("Calibrate", highlightedRow(meter).name.c_str());

  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL_STRING("Calibrate", highlightedRow(meter).name.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 15.0", screenText(meter).topRight.c_str());
  turn(meter, 3);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.3f, *meter.calibration.stops());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.3f, readingEv(meter).value_or(NAN));
  assertRow("Calibrate", "+0.3", highlightedRow(meter));
  TEST_ASSERT_EQUAL_STRING("EV 15.3", screenText(meter).topRight.c_str());
  turn(meter, -100);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, -5.0f, *meter.calibration.stops());
  assertRow("Calibrate", "-5.0", highlightedRow(meter));
  TEST_ASSERT_EQUAL_STRING("EV 10.0", screenText(meter).topRight.c_str());

  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
  assertRow("Calibrate", "-5.0", highlightedRow(meter));
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).topRight.c_str());  // only while it is open
  turn(meter, 1);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, -5.0f, *meter.calibration.stops());
  TEST_ASSERT_EQUAL_STRING("Firmware", highlightedRow(meter).name.c_str());

  // With no reading there is no EV to show, and none when the last reading
  // gave no light, whichever way. A light after them has its EV again.
  meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  click(meter);
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).topRight.c_str());
  for (Reading none :
       {Reading::tooDark(), Reading::tooBright(), Reading::unsteady(), Reading::noAnswer()}) {
    takeReading(meter, lightOf(862.0f));  // an EV, which the next reading takes with it
    takeReading(meter, none);
    TEST_ASSERT_EQUAL_STRING("", screenText(meter).topRight.c_str());
  }
  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_EQUAL_STRING("EV 15.0", screenText(meter).topRight.c_str());
}

// A meter with no calibration stored says so (docs/spec-v1.md, "Calibration"):
// its row says "not set", and never "+0.0" as if someone had set that. Nothing
// is added to an EV meanwhile: 862.0 lux is EV 15. Opening the row and closing
// it sets nothing. A turn of the open row sets it, counted from nothing added:
// three clicks are +0.3. A turn of no clicks is no turn. A meter that needs
// nothing added is set to that by a click on and a click back, and its row
// then says "+0.0".
void test_a_meter_with_no_calibration_says_so_until_a_turn_of_its_open_row_sets_one(void) {
  Meter meter = newMeter();
  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_FALSE(meter.calibration.stops().has_value());
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 15.0f, readingEv(meter).value_or(NAN));

  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  assertRow("Calibrate", "not set", highlightedRow(meter));
  click(meter);  // open
  assertRow("Calibrate", "not set", highlightedRow(meter));
  TEST_ASSERT_EQUAL_STRING("EV 15.0", screenText(meter).topRight.c_str());
  click(meter);  // and closed again, with no turn
  assertRow("Calibrate", "not set", highlightedRow(meter));
  TEST_ASSERT_FALSE(meter.calibration.stops().has_value());

  click(meter);
  turn(meter, 0);
  assertRow("Calibrate", "not set", highlightedRow(meter));
  turn(meter, 3);
  assertRow("Calibrate", "+0.3", highlightedRow(meter));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.3f, *meter.calibration.stops());

  meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  click(meter);
  turn(meter, 1);
  turn(meter, -1);
  assertRow("Calibrate", "+0.0", highlightedRow(meter));
  TEST_ASSERT_TRUE(meter.calibration.stops().has_value());
  TEST_ASSERT_EQUAL_FLOAT(0.0f, *meter.calibration.stops());
}

// The accident the calibration lock is for (docs/spec-v1.md, "Screen and
// controls"): on a meter that has a calibration, a click on "Calibrate" and a
// turn. The lock is on, as the row above says, so the click opens nothing: the
// screen is as it was. The turn then only moves the highlight, and the
// calibration is as it was. "Calibrate" is the ninth of the eleven rows, so
// four clicks on from it, round the end of the list, is the second, "Set".
void test_a_click_and_a_turn_on_a_locked_calibration_only_move_the_highlight(void) {
  Meter meter = calibratedMeter(0.3f);
  takeReading(meter, lightOf(862.0f));  // an EV to show, if the row were to open
  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  const ScreenText before = screenText(meter);
  assertRow("Cal lock", "on", before.rows[0]);
  assertRow("Calibrate", "+0.3", before.rows[1]);
  assertRow("Firmware", "1234abc+", before.rows[2]);

  click(meter);
  TEST_ASSERT_TRUE(before == screenText(meter));
  TEST_ASSERT_FALSE(calibrating(meter));
  turn(meter, 4);
  TEST_ASSERT_EQUAL_STRING("Set", highlightedRow(meter).name.c_str());
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
  TEST_ASSERT_EQUAL_FLOAT(0.3f, *meter.calibration.stops());
  turnTo(meter, "Calibrate");
  assertRow("Calibrate", "+0.3", highlightedRow(meter));
}

// A meter with no calibration has nothing to lock (docs/spec-v1.md, "Screen
// and controls"): the lock's row shows "--", the meter's word for nothing to
// show, a click on it does nothing, and "Calibrate" opens as it always did.
// The first figure set leaves the lock off, so the row can be closed and
// opened to be turned again, until the settings are left. From then on the
// meter has a calibration, and its lock is on each time the settings open.
void test_a_meter_with_no_calibration_has_nothing_to_lock_and_its_first_figure_leaves_the_lock_off(
    void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Cal lock");
  assertRow("Cal lock", "--", highlightedRow(meter));
  assertRow("Calibrate", "not set", screenText(meter).rows[2]);
  const ScreenText before = screenText(meter);
  click(meter);
  TEST_ASSERT_TRUE(before == screenText(meter));

  turnTo(meter, "Calibrate");
  click(meter);
  TEST_ASSERT_TRUE(calibrating(meter));
  click(meter);  // closed with no turn: still nothing to lock
  assertRow("Cal lock", "--", screenText(meter).rows[0]);

  // A first figure, in a visit to the settings in which the lock's row was
  // not clicked: it is the figure that leaves the lock off, and no click.
  pressSettingsButton(meter);
  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  click(meter);
  turn(meter, 3);
  click(meter);
  assertRow("Cal lock", "off", screenText(meter).rows[0]);
  assertRow("Calibrate", "+0.3", highlightedRow(meter));
  click(meter);  // and open again, with no unlocking
  TEST_ASSERT_TRUE(calibrating(meter));
  turn(meter, -1);
  click(meter);
  assertRow("Calibrate", "+0.2", highlightedRow(meter));

  pressSettingsButton(meter);  // the settings are left
  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  assertRow("Cal lock", "on", screenText(meter).rows[0]);
  click(meter);
  TEST_ASSERT_FALSE(calibrating(meter));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.2f, *meter.calibration.stops());
}

// The deliberate change (docs/spec-v1.md, "Screen and controls"): a click on
// "Cal lock" takes the lock off, without opening the row, as a click flips a
// camera's lock. "Calibrate", one click on, then opens, turns and closes as it
// always did: four clicks on from +0.3 are +0.7. A second click on "Cal lock"
// puts the lock back on.
//
// The lock goes back on by itself when the settings are left for the main
// screen, whichever way: by the settings button, and by loading a film. The
// diagnostics screen is a level of the settings, so going there and back
// leaves the lock off: a meter is read there and its figure set straight
// after.
void test_the_calibration_is_unlocked_by_a_click_on_its_lock_which_goes_back_on_when_the_settings_are_left(
    void) {
  Meter meter = calibratedMeter(0.3f);
  pressSettingsButton(meter);
  turnTo(meter, "Cal lock");
  assertRow("Cal lock", "on", highlightedRow(meter));
  click(meter);
  assertRow("Cal lock", "off", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.3f, *meter.calibration.stops());

  turn(meter, 1);  // counted: "Calibrate" is the row after its lock
  assertRow("Calibrate", "+0.3", highlightedRow(meter));
  click(meter);
  TEST_ASSERT_TRUE(calibrating(meter));
  turn(meter, 4);
  click(meter);
  TEST_ASSERT_FALSE(calibrating(meter));
  assertRow("Calibrate", "+0.7", highlightedRow(meter));
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.7f, *meter.calibration.stops());

  turnTo(meter, "Diagnostics");  // there and back: the lock is as it was
  click(meter);
  pressSettingsButton(meter);
  turnTo(meter, "Cal lock");
  assertRow("Cal lock", "off", highlightedRow(meter));

  click(meter);  // on again, by hand
  assertRow("Cal lock", "on", highlightedRow(meter));
  turnTo(meter, "Calibrate");
  click(meter);
  TEST_ASSERT_FALSE(calibrating(meter));

  // Left by the settings button, from the list.
  turnTo(meter, "Cal lock");
  click(meter);
  assertRow("Cal lock", "off", highlightedRow(meter));
  pressSettingsButton(meter);
  TEST_ASSERT_FALSE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("on", settingShown(meter, "Cal lock").c_str());

  // Left by loading a film, which goes straight to the main screen.
  pressSettingsButton(meter);
  turnTo(meter, "Cal lock");
  click(meter);
  assertRow("Cal lock", "off", highlightedRow(meter));
  turnTo(meter, "Film");
  click(meter);
  turnTo(meter, "HP5+");
  click(meter);
  TEST_ASSERT_FALSE(inSettings(meter));
  TEST_ASSERT_EQUAL_STRING("on", settingShown(meter, "Cal lock").c_str());
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.7f, *meter.calibration.stops());
}

// The build guide's calibration steps (docs/build.md, "Calibration"), with
// every turn counted as the guide counts it, since the counts are what a
// builder follows. Step 2: the settings open on their first row, two clicks
// back is "Firmware" and one more is "Calibrate". Step 3: two clicks on is
// "Diagnostics", and a click opens it. Step 9: the settings button goes back
// to the settings, on "Diagnostics", and two clicks back is "Calibrate". A
// meter that has a calibration has it locked, and only for that meter the
// guide adds: one more click back, to "Cal lock", a click, which takes the
// lock off, and one click on, to "Calibrate". A click then opens the row, the
// turn sets the figure and a click closes it. Step 10: two clicks on is
// "Diagnostics" again, and a click opens it. The visit to the diagnostics
// screen leaves the lock as it was, so step 10 can send the builder back to
// step 9's turn with no second unlocking.
void test_the_build_guides_calibration_steps_reach_each_row_in_the_clicks_it_counts(void) {
  for (bool calibratedBefore : {false, true}) {
    Meter meter = calibratedBefore ? calibratedMeter(0.3f) : newMeter();

    pressSettingsButton(meter);  // step 2
    turn(meter, -2);
    TEST_ASSERT_EQUAL_STRING("Firmware", highlightedRow(meter).name.c_str());
    turn(meter, -1);
    assertRow("Calibrate", calibratedBefore ? "+0.3" : "not set", highlightedRow(meter));

    turn(meter, 2);  // step 3
    TEST_ASSERT_EQUAL_STRING("Diagnostics", highlightedRow(meter).name.c_str());
    click(meter);
    TEST_ASSERT_TRUE(meter.settings.where() == Where::Diagnostics);

    pressSettingsButton(meter);  // step 9
    TEST_ASSERT_EQUAL_STRING("Diagnostics", highlightedRow(meter).name.c_str());
    turn(meter, -2);
    TEST_ASSERT_EQUAL_STRING("Calibrate", highlightedRow(meter).name.c_str());
    if (calibratedBefore) {
      turn(meter, -1);
      assertRow("Cal lock", "on", highlightedRow(meter));
      click(meter);
      assertRow("Cal lock", "off", highlightedRow(meter));
      turn(meter, 1);
      TEST_ASSERT_EQUAL_STRING("Calibrate", highlightedRow(meter).name.c_str());
    } else {
      assertRow("Cal lock", "--", screenText(meter).rows[0]);
    }
    click(meter);
    TEST_ASSERT_TRUE(calibrating(meter));
    turn(meter, 1);  // from "not set" the first click on shows "+0.1"
    assertRow("Calibrate", calibratedBefore ? "+0.4" : "+0.1", highlightedRow(meter));
    click(meter);
    TEST_ASSERT_FALSE(calibrating(meter));

    turn(meter, 2);  // step 10
    TEST_ASSERT_EQUAL_STRING("Diagnostics", highlightedRow(meter).name.c_str());
    click(meter);
    TEST_ASSERT_TRUE(meter.settings.where() == Where::Diagnostics);

    pressSettingsButton(meter);  // and back to step 9's turn, if the check failed
    turn(meter, -2);
    assertRow("Cal lock", "off", screenText(meter).rows[0]);  // on either meter, by now
    click(meter);
    TEST_ASSERT_TRUE(calibrating(meter));
  }
}

// The firmware knows the commit it was built from, or its version if it was
// built at a release, and shows it in the row before the last. The tests are
// built with a stand-in for a commit (platformio.ini). The row cannot be
// opened. The turns are counted, since that it is the row before the last,
// two back from the first, is what is tested.
void test_the_row_before_the_last_shows_the_commit(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turn(meter, -2);  // back from the first row, past the last
  assertRow("Firmware", "1234abc+", highlightedRow(meter));
  TEST_ASSERT_EQUAL(1, screenText(meter).highlightedRow);

  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
  turn(meter, 1);  // not open, so the turn moves on, to the last row
  TEST_ASSERT_EQUAL_STRING("Diagnostics", highlightedRow(meter).name.c_str());
}

// A locked camera: the knob never rests on the set value. Locking it with the
// knob there moves the knob on to compensation, and from then on a click goes
// from the rated ISO straight to compensation. A new meter is at f/8.
void test_with_a_camera_locked_clicks_on_the_main_screen_never_reach_the_set_value(void) {
  Meter meter = newMeter();
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleLeft);
  pressSettingsButton(meter);
  turnTo(meter, "Lock");
  assertRow("Lock", "off", highlightedRow(meter));
  click(meter);
  assertRow("Lock", "on", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);  // two values: it flips and stays closed
  pressSettingsButton(meter);

  const Piece round[] = {Piece::MiddleRight, Piece::TopLeft, Piece::TopRight,
                         Piece::MiddleRight, Piece::TopLeft, Piece::TopRight};
  for (Piece place : round) {
    TEST_ASSERT_TRUE(screenText(meter).highlighted == place);
    click(meter);
  }
  turn(meter, 3);  // on compensation: a stop
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera(meter).fNumber);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, camera(meter).compensationStops);

  // Nothing on the main screen marks the lock: it shows what an unlocked
  // camera with the knob on compensation shows.
  Meter unlocked = newMeter();
  click(unlocked);
  turn(unlocked, 3);
  TEST_ASSERT_TRUE(screenText(unlocked) == screenText(meter));

  // Unlocked again, a click comes round to the set value as before.
  flipTheLock(meter);
  clicks(meter, 3);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleLeft);
}

// A press of the reading button puts the knob where it rests, which for a
// locked camera is compensation. Compensation shows while the knob is on it,
// even at zero.
void test_with_a_camera_locked_a_reading_leaves_the_knob_on_compensation(void) {
  Meter meter = newMeter();
  flipTheLock(meter);
  click(meter);  // on to the camera
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::TopLeft);

  restKnob(meter);
  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleRight);
  TEST_ASSERT_EQUAL_STRING("0.0", screenText(meter).middleRight.c_str());
  turn(meter, 1);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera(meter).fNumber);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.333f, camera(meter).compensationStops);
}

// The knob is kept off a locked camera's set value, and the camera does not
// count on that. Put there all the same, where no click and no reading leaves
// it, a turn changes nothing: the aperture stays at a new meter's f/8.
void test_a_turn_with_the_knob_put_on_a_locked_cameras_set_value_changes_nothing(void) {
  Meter meter = newMeter();
  flipTheLock(meter);
  meter.field = Field::SetValue;

  turn(meter, 3);
  TEST_ASSERT_EQUAL_FLOAT(8.0f, camera(meter).fNumber);
}

// Which value is set cannot be swapped on a locked camera: unlock it first.
void test_with_a_camera_locked_the_row_for_which_value_is_set_does_nothing(void) {
  Meter meter = newMeter();
  flipTheLock(meter);

  pressSettingsButton(meter);
  turnTo(meter, "Set");
  assertRow("Set", "aperture", highlightedRow(meter));
  click(meter);
  assertRow("Set", "aperture", highlightedRow(meter));
  TEST_ASSERT_TRUE(camera(meter).set == Set::Aperture);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);

  turnTo(meter, "Lock");
  click(meter);  // unlocked
  turnTo(meter, "Set");
  click(meter);
  assertRow("Set", "time", highlightedRow(meter));
}

// Camera 1 is locked and camera 2 is not. The lock row shows the selected
// camera's, and the knob rests where that camera has it.
void test_each_camera_has_its_own_lock(void) {
  Meter meter = newMeter();
  flipTheLock(meter);
  click(meter);  // from compensation to the camera
  turn(meter, 1);
  TEST_ASSERT_EQUAL(1, meter.selectedCamera);

  restKnob(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleLeft);
  pressSettingsButton(meter);
  turnTo(meter, "Lock");
  assertRow("Lock", "off", highlightedRow(meter));
  pressSettingsButton(meter);

  clicks(meter, 2);
  turn(meter, -1);
  TEST_ASSERT_EQUAL(0, meter.selectedCamera);
  restKnob(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleRight);
  pressSettingsButton(meter);
  turnTo(meter, "Lock");
  assertRow("Lock", "on", highlightedRow(meter));
}

// A camera's fastest speed has a row of the settings, among the rows that
// belong to the selected camera. A new meter has every camera at 1/8000, the
// fast end of the shutter scale. A click opens the row, and turning goes
// through the shutter speeds as a set time turns: on is the next slower speed,
// as far as 1 s and no further. Nine speeds faster than 1 s is 1/500: 1/2,
// 1/4, 1/8, 1/15, 1/30, 1/60, 1/125, 1/250, 1/500.
void test_the_fastest_row_opens_to_be_turned_through_the_shutter_speeds(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Fastest");
  assertRow("Fastest", "1/8000", highlightedRow(meter));
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);

  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::RowValue);
  turn(meter, -1);  // it is at the fast end already
  assertRow("Fastest", "1/8000", highlightedRow(meter));
  turn(meter, 4);
  assertRow("Fastest", "1/500", highlightedRow(meter));
  turn(meter, 20);
  assertRow("Fastest", "1s", highlightedRow(meter));
  turn(meter, -9);
  assertRow("Fastest", "1/500", highlightedRow(meter));

  click(meter);  // closed, it keeps its value, and a turn moves on to the next row
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
  assertRow("Fastest", "1/500", highlightedRow(meter));
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("Aperture", highlightedRow(meter).name.c_str());
  pressSettingsButton(meter);

  // It belongs to the camera: camera 2 is still at 1/8000, and camera 1 keeps its own.
  clicks(meter, 2);
  turn(meter, 1);
  TEST_ASSERT_EQUAL(1, meter.selectedCamera);
  pressSettingsButton(meter);
  turnTo(meter, "Fastest");
  assertRow("Fastest", "1/8000", highlightedRow(meter));
  pressSettingsButton(meter);
  turn(meter, -1);
  pressSettingsButton(meter);
  turnTo(meter, "Fastest");
  assertRow("Fastest", "1/500", highlightedRow(meter));
}

// The case the fastest speed is for (issue #26). EV 18 is three stops over
// sunny 16's EV 15, so 8 x 862.0 = 6896 lux. ISO 100 film at f/5.6 wants
// 1/8000 there: f/16 wants 1/125, f/5.6 is three stops wider, and the light
// is three stops more, which is six stops faster than 1/125. A camera whose
// fastest speed is 1/500 is four stops short of that, so it shows "1/500"
// and "-4.0": the film gets four stops too much.
//
// The result still follows what is turned, with no new reading. Each change
// here is worth whole stops, counted from that 1/8000:
//   f/8, one stop smaller, wants 1/4000: three stops past 1/500.
//   f/22, four stops smaller than f/5.6, wants 1/500: nothing owed.
//   A stop of compensation on top wants 1/250, which the camera has.
//   A stop the other way wants 1/1000: one stop past.
//   Rating the film at ISO 200 as well wants 1/2000: two stops past.
void test_a_result_stops_at_the_cameras_fastest_speed_and_the_leftover_says_the_rest(void) {
  Meter meter = newMeter();
  turn(meter, -3);  // f/8 to f/5.6
  takeReading(meter, lightOf(6896.0f));
  TEST_ASSERT_EQUAL_STRING("1/8000", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).leftover.c_str());

  turnTheFastestSpeed(meter, 4);
  TEST_ASSERT_EQUAL_STRING("f/5.6", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1/500", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("-4.0", screenText(meter).leftover.c_str());

  turn(meter, 3);  // f/8
  TEST_ASSERT_EQUAL_STRING("1/500", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("-3.0", screenText(meter).leftover.c_str());
  turn(meter, 9);  // f/22
  TEST_ASSERT_EQUAL_STRING("1/500", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).leftover.c_str());

  click(meter);
  turn(meter, 3);  // compensation +1
  TEST_ASSERT_EQUAL_STRING("1/250", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).leftover.c_str());
  turn(meter, -6);  // compensation -1
  TEST_ASSERT_EQUAL_STRING("1/500", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("-1.0", screenText(meter).leftover.c_str());

  clicks(meter, 2);
  turn(meter, 3);  // rated ISO 200
  TEST_ASSERT_EQUAL_STRING("200", screenText(meter).topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("1/500", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("-2.0", screenText(meter).leftover.c_str());
}

// When the time is the set value it cannot be turned past the camera's
// fastest speed, and making the fastest speed slower than the set time brings
// the set time down to it. Making it faster again leaves the set time where it
// is. A new meter's set time is 1/125, and a turn back is the next faster speed.
void test_a_set_time_stops_at_the_cameras_fastest_speed_and_follows_it_down(void) {
  Meter meter = newMeter();
  setTheTime(meter);
  turnTheFastestSpeed(meter, 4);  // 1/500
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).middleLeft.c_str());
  turn(meter, -5);  // 1/250, 1/500, and no further
  TEST_ASSERT_EQUAL_STRING("1/500", screenText(meter).middleLeft.c_str());

  turnTheFastestSpeed(meter, 3);  // 1/250, 1/125, 1/60
  TEST_ASSERT_EQUAL_STRING("1/60", screenText(meter).middleLeft.c_str());
  turn(meter, -1);
  TEST_ASSERT_EQUAL_STRING("1/60", screenText(meter).middleLeft.c_str());
  turn(meter, 1);  // slower is as free as it was
  TEST_ASSERT_EQUAL_STRING("1/30", screenText(meter).middleLeft.c_str());

  turnTheFastestSpeed(meter, -7);  // back to 1/8000
  TEST_ASSERT_EQUAL_STRING("1/30", screenText(meter).middleLeft.c_str());
  turn(meter, -2);
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).middleLeft.c_str());

  // A camera with its aperture set keeps a time too, for when the time is
  // set. That stops there as well: camera 2's is 1/125, and with its fastest
  // speed at 1/30, eight clicks from 1/8000, setting the time gives 1/30.
  clicks(meter, 2);
  turn(meter, 1);
  TEST_ASSERT_EQUAL(1, meter.selectedCamera);
  turnTheFastestSpeed(meter, 8);
  setTheTime(meter);
  TEST_ASSERT_EQUAL_STRING("1/30", screenText(meter).middleLeft.c_str());
}

// Changing which value is set starts from the result, and a result stopped at
// the camera's fastest speed is that speed. The case above: f/5.6 in EV 18
// wants 1/8000, and the camera stops at 1/500, four stops over. The time that
// becomes the set value is 1/500, the one the camera has. At 1/500 the same
// light wants an aperture four stops smaller than f/5.6, which is f/22, and
// then nothing is owed.
void test_setting_the_time_from_a_result_stopped_at_the_fastest_speed_gives_that_speed(void) {
  Meter meter = newMeter();
  turn(meter, -3);  // f/5.6
  turnTheFastestSpeed(meter, 4);
  takeReading(meter, lightOf(6896.0f));
  TEST_ASSERT_EQUAL_STRING("1/500", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("-4.0", screenText(meter).leftover.c_str());

  setTheTime(meter);
  TEST_ASSERT_EQUAL_STRING("1/500", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/22", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).leftover.c_str());
}

// The lock keeps the knob off the set value on the main screen. The fastest
// speed is not the set value, so its row works on a locked camera as on any
// other. A locked camera's set time is still never faster than its fastest
// speed: here it is 1/125, and follows the fastest speed down to 1/30.
void test_a_locked_cameras_fastest_speed_can_be_changed(void) {
  Meter meter = newMeter();
  setTheTime(meter);
  flipTheLock(meter);

  pressSettingsButton(meter);
  turnTo(meter, "Fastest");
  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::RowValue);
  turn(meter, 8);
  assertRow("Fastest", "1/30", highlightedRow(meter));
  pressSettingsButton(meter);
  turnTo(meter, "Lock");
  assertRow("Lock", "on", highlightedRow(meter));  // still locked
  pressSettingsButton(meter);

  TEST_ASSERT_EQUAL_STRING("1/30", screenText(meter).middleLeft.c_str());
}

// The case the exact aperture is for (issue #30): a pinhole camera marked
// f/300. The scale's marking nearest it is f/287, 31 clicks on from a new
// meter's f/8: f/256 is five doublings of f/8, which is ten stops and thirty
// thirds, and f/287 is the third after it. The Aperture row comes after the
// fastest speed: it is the last of the rows that belong to the selected
// camera, and the custom films come next. A click opens it, and each click of
// a turn is one whole f-number, so thirteen clicks from f/287 give f/300, and
// the main screen then shows it.
void test_the_aperture_row_takes_f287_to_f300_in_thirteen_clicks(void) {
  Meter meter = newMeter();
  turn(meter, 31);
  TEST_ASSERT_EQUAL_STRING("f/287", screenText(meter).middleLeft.c_str());

  pressSettingsButton(meter);
  turnTo(meter, "Aperture");
  assertRow("Aperture", "f/287", highlightedRow(meter));
  assertRow("Fastest", "1/8000", screenText(meter).rows[0]);
  assertRow("Custom films", "", screenText(meter).rows[2]);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);

  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::RowValue);
  const char* const numbers[] = {"f/288", "f/289", "f/290", "f/291", "f/292", "f/293", "f/294",
                                 "f/295", "f/296", "f/297", "f/298", "f/299", "f/300"};
  for (const char* number : numbers) {
    turn(meter, 1);
    assertRow("Aperture", number, highlightedRow(meter));
  }

  click(meter);  // closed, it keeps its value, and a turn moves on to the next row
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
  assertRow("Aperture", "f/300", highlightedRow(meter));
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("Custom films", highlightedRow(meter).name.c_str());
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("f/300", screenText(meter).middleLeft.c_str());

  // It belongs to the camera: camera 2 is still at a new meter's f/8, and camera 1 keeps its own.
  clicks(meter, 2);
  turn(meter, 1);
  TEST_ASSERT_EQUAL(1, meter.selectedCamera);
  TEST_ASSERT_EQUAL_STRING("f/8", screenText(meter).middleLeft.c_str());
  pressSettingsButton(meter);
  turnTo(meter, "Aperture");
  assertRow("Aperture", "f/8", highlightedRow(meter));
  pressSettingsButton(meter);
  turn(meter, -1);
  TEST_ASSERT_EQUAL_STRING("f/300", screenText(meter).middleLeft.c_str());
}

// The Aperture row stops at f/32 and at f/1024, and every whole number
// between is written as itself: "f/225" and never "f/224.99998". f/32 is
// twelve clicks on from a new meter's f/8: two doublings, four stops, twelve
// thirds. The main screen writes the same number, here at the two ends and at
// the two cameras the row was asked for, f/225 and f/300: 32 + 193 is 225,
// 225 + 75 is 300 and 300 + 724 is 1024.
void test_the_aperture_row_stops_at_f32_and_at_f1024_and_writes_each_whole_number(void) {
  Meter meter = newMeter();
  turn(meter, 12);
  TEST_ASSERT_EQUAL_STRING("f/32", screenText(meter).middleLeft.c_str());

  pressSettingsButton(meter);
  turnTo(meter, "Aperture");
  click(meter);
  turn(meter, -1);
  assertRow("Aperture", "f/32", highlightedRow(meter));
  for (int number = 33; number <= 1024; number++) {
    turn(meter, 1);
    assertRow("Aperture", ("f/" + std::to_string(number)).c_str(), highlightedRow(meter));
  }
  turn(meter, 1);
  assertRow("Aperture", "f/1024", highlightedRow(meter));
  turn(meter, -2000);  // a long way back stops at f/32 as well
  assertRow("Aperture", "f/32", highlightedRow(meter));
  turn(meter, 2000);
  assertRow("Aperture", "f/1024", highlightedRow(meter));
  turn(meter, -992);  // 1024 - 992
  assertRow("Aperture", "f/32", highlightedRow(meter));
  pressSettingsButton(meter);
  pressSettingsButton(meter);

  TEST_ASSERT_EQUAL_STRING("f/32", screenText(meter).middleLeft.c_str());
  turnTheApertureRow(meter, 193);
  TEST_ASSERT_EQUAL_STRING("f/225", screenText(meter).middleLeft.c_str());
  turnTheApertureRow(meter, 75);
  TEST_ASSERT_EQUAL_STRING("f/300", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1 Acros II, 100, f/300 (highlighted), --, ", screenWords(screenText(meter)).c_str());
  turnTheApertureRow(meter, 724);
  TEST_ASSERT_EQUAL_STRING("f/1024", screenText(meter).middleLeft.c_str());
}

// At f/300 the result is the time for f/300, and not for f/287, the scale's
// nearest marking. Custom 1 is a new custom film: ISO 100 with no reciprocity
// correction. The light is five stops under sunny 16's EV 15, which is EV 10:
// 862.0 / 32 = 26.94 lux. There f/16 wants 32 / 128 = 1/4 s, since 1/125 is
// really 1/128 s, and the time goes as the square of the f-number:
//   f/287: (287 / 16)^2 / 4 = 321.75 / 4 = 80.4 s, "1m 20s"
//   f/300: (300 / 16)^2 / 4 = 351.56 / 4 = 87.9 s, "1m 28s"
// The two differ by 2 x log2(300 / 287) = 0.128 stop, an eighth. A time over
// a second is exact, so there is no leftover for the difference to go into.
void test_at_f300_the_result_is_the_time_for_f300_and_not_for_the_nearest_marking(void) {
  Meter meter = newMeter();
  load(meter, "Custom 1");
  turn(meter, 31);
  takeReading(meter, lightOf(26.94f));
  TEST_ASSERT_EQUAL_STRING("f/287", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1m 20s", screenText(meter).large.c_str());

  turnTheApertureRow(meter, 13);
  TEST_ASSERT_EQUAL_STRING("f/300", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1m 28s", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).leftover.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).resultMark.c_str());
}

// The main screen's knob keeps to the scale. A turn there from an exact
// aperture goes to the nearest marking and on from it, and the exact number
// is lost. The markings either side of f/300 are f/287, which is 13 away, and
// f/323, which is 23 away, so it goes from f/287: a click on is f/323, and a
// click back is f/256.
void test_a_turn_on_the_main_screen_from_an_exact_aperture_goes_back_onto_the_scale(void) {
  Meter meter = newMeter();
  turn(meter, 31);
  turnTheApertureRow(meter, 13);
  TEST_ASSERT_EQUAL_STRING("f/300", screenText(meter).middleLeft.c_str());
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("f/323", screenText(meter).middleLeft.c_str());

  turn(meter, -1);  // on the scale again, at f/287
  turnTheApertureRow(meter, 13);
  TEST_ASSERT_EQUAL_STRING("f/300", screenText(meter).middleLeft.c_str());
  turn(meter, -1);
  TEST_ASSERT_EQUAL_STRING("f/256", screenText(meter).middleLeft.c_str());
}

// On a camera whose aperture is below f/32 the Aperture row shows it as it
// is. There are only the scale's markings there, so a turn back does nothing
// and a turn on goes to f/32, the first click reaching it and any more going
// on from it. The row does not go back below f/32: the main screen's knob does,
// where a click back from f/32 is f/29.
void test_below_f32_the_aperture_row_shows_the_aperture_and_only_turns_on_to_f32(void) {
  Meter meter = newMeter();
  turn(meter, -3);  // f/8 to f/5.6
  pressSettingsButton(meter);
  turnTo(meter, "Aperture");
  assertRow("Aperture", "f/5.6", highlightedRow(meter));
  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::RowValue);
  turn(meter, -1);
  assertRow("Aperture", "f/5.6", highlightedRow(meter));
  turn(meter, -5);
  assertRow("Aperture", "f/5.6", highlightedRow(meter));
  turn(meter, 1);
  assertRow("Aperture", "f/32", highlightedRow(meter));
  turn(meter, -1);
  assertRow("Aperture", "f/32", highlightedRow(meter));
  pressSettingsButton(meter);
  pressSettingsButton(meter);

  TEST_ASSERT_EQUAL_STRING("f/32", screenText(meter).middleLeft.c_str());
  turn(meter, -1);
  TEST_ASSERT_EQUAL_STRING("f/29", screenText(meter).middleLeft.c_str());
  turnTheApertureRow(meter, 3);  // f/32, f/33, f/34
  TEST_ASSERT_EQUAL_STRING("f/34", screenText(meter).middleLeft.c_str());
}

// The lock keeps the knob off the set value on the main screen, where it
// could be turned by accident. The Aperture row is the deliberate way to give
// a pinhole camera its aperture, so it works on a locked camera, and the
// camera stays locked: the knob rests on compensation, and a turn there
// leaves the aperture alone.
void test_a_locked_cameras_exact_aperture_can_be_changed(void) {
  Meter meter = newMeter();
  turn(meter, 31);
  flipTheLock(meter);

  pressSettingsButton(meter);
  turnTo(meter, "Aperture");
  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::RowValue);
  turn(meter, 13);
  assertRow("Aperture", "f/300", highlightedRow(meter));
  pressSettingsButton(meter);
  turnTo(meter, "Lock");
  assertRow("Lock", "on", highlightedRow(meter));
  pressSettingsButton(meter);

  TEST_ASSERT_EQUAL_STRING("f/300", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleRight);
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("f/300", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+0.3", screenText(meter).middleRight.c_str());
}

// While the time is the set value the aperture is the meter's result, and not
// the photographer's to give. So the Aperture row has none to show: its value
// is "--", as the main screen says where it has no result. A click does not
// open it, as a click on "Set" does nothing on a locked camera, and a turn
// moves on to the next row. With no reading the camera keeps its last
// aperture for when the aperture is set again, here f/300, and the row has
// left it alone.
void test_while_the_time_is_set_the_aperture_row_shows_no_aperture_and_does_nothing(void) {
  Meter meter = newMeter();
  turn(meter, 31);
  turnTheApertureRow(meter, 13);
  setTheTime(meter);
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).middleLeft.c_str());

  pressSettingsButton(meter);
  turnTo(meter, "Aperture");
  assertRow("Aperture", "--", highlightedRow(meter));
  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::Row);
  assertRow("Aperture", "--", highlightedRow(meter));
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("Custom films", highlightedRow(meter).name.c_str());
  pressSettingsButton(meter);

  setTheAperture(meter);
  TEST_ASSERT_EQUAL_STRING("f/300", screenText(meter).middleLeft.c_str());
  pressSettingsButton(meter);
  turnTo(meter, "Aperture");
  assertRow("Aperture", "f/300", highlightedRow(meter));
}

// "Set" says which value is set, "aperture" or "time", and "Aperture" gives
// the camera's own f-number. The two are never on the screen together, so
// "Set aperture" is never read beside "Aperture f/8": three rows show at a
// time, and there are two rows between them. Here the knob is on each row of
// the settings in turn.
void test_the_set_row_and_the_aperture_row_never_show_together(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  int showedSet = 0, showedAperture = 0;
  do {
    ScreenText screen = screenText(meter);
    bool set = false, aperture = false;
    for (const Row& row : screen.rows) {
      set = set || row.name == "Set";
      aperture = aperture || row.name == "Aperture";
    }
    TEST_ASSERT_FALSE_MESSAGE(set && aperture, screenWords(screen).c_str());
    showedSet += set;
    showedAperture += aperture;
    turn(meter, 1);
  } while (highlightedRow(meter).name != "Film");
  // Each was looked for and found: it shows from its own row and from the
  // row either side of it.
  TEST_ASSERT_EQUAL(3, showedSet);
  TEST_ASSERT_EQUAL(3, showedAperture);
}

void test_the_main_screen_shows_the_camera_its_settings_and_the_result(void) {
  Meter meter = newMeter();
  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("1 Acros II", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", screen.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("f/8", screen.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.middleRight.c_str());
  TEST_ASSERT_EQUAL_STRING("--", screen.large.c_str());  // no reading yet
  for (const Row& row : screen.rows) assertRow("", "", row);  // and no list

  turn(meter, 6);  // f/16: sunny 16 at ISO 100 is 1/125
  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).leftover.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).resultMark.c_str());

  // A third of a stop darker (EV 14.67 is 684.2 lux) leaves 1/125 a third short.
  takeReading(meter, lightOf(684.2f));
  TEST_ASSERT_EQUAL_STRING("+0.3", screenText(meter).leftover.c_str());

  // At ISO 400 and f/256 in EV 10 (26.9 lux), HP5+ lengthens 16 s to 38 s:
  // Ilford's exponent for it is 1.31, and 16^1.31 is 37.8.
  load(meter, "HP5+");
  turn(meter, 24);
  takeReading(meter, lightOf(26.9f));
  TEST_ASSERT_EQUAL_STRING("38s", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("R", screenText(meter).resultMark.c_str());

  takeReading(meter, Reading::tooDark());
  TEST_ASSERT_EQUAL_STRING("too dark", screenText(meter).large.c_str());
}

// HP5+ at ISO 400 and f/256 in EV 10 (26.9 lux) meters 16 s, as above. Ten
// stops of compensation make that 16 x 1024 = 16384 s, about four and a half
// hours, and HP5+ lengthens it to 16384^1.31 = 330000 s, nearly four days.
// The leftover and the reciprocity mark belong to a result, and there is none.
void test_a_time_over_24_hours_says_too_long_with_no_leftover_and_no_reciprocity_mark(void) {
  Meter meter = newMeter();
  load(meter, "HP5+");
  turn(meter, 30);  // f/256
  click(meter);
  turn(meter, 30);  // compensation +10
  takeReading(meter, lightOf(26.9f));

  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("too long", screen.large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.leftover.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.resultMark.c_str());
}

// The light for the four tests of the marks below. Sunny 16 is 862.0 lux:
// f/16 at ISO 100 wants 1/128 s there, and a time goes as one over the light.
// So at f/16 and ISO 100 the metered time is 862.0 / 128 / lux = 6.734 / lux
// seconds, and at f/64, four stops smaller, 16 times that: 107.75 / lux.

// The reciprocity mark is beside a time that the film's own figures lengthen,
// and the doubt mark, "R?", is in its place past the end of them
// (docs/spec-v1.md, "Screen and controls"). Foma's figures for Fomapan 100 are
// 8 times at 10 s and 16 times at 100 s, where they end. At f/64, 10.775 lux
// meters 10 s, which is Foma's 80 s. And 0.5388 lux meters 200 s, twice as
// long as Foma goes: the meter carries on at the slope of Foma's last stretch,
// log (1600 / 80) / log (100 / 10) = 1.301, to 1600 x 2^1.301 = 3942 s, which
// is 65.7 minutes, and that is a guess.
void test_the_doubt_mark_takes_the_reciprocity_marks_place_past_the_end_of_a_films_figures(void) {
  Meter meter = newMeter();
  load(meter, "Fomapan 100");
  turn(meter, 18);  // f/8 to f/64

  takeReading(meter, lightOf(10.775f));
  TEST_ASSERT_EQUAL_STRING("1m 20s", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("R", screenText(meter).resultMark.c_str());

  takeReading(meter, lightOf(0.5388f));
  TEST_ASSERT_EQUAL_STRING("1h 6m", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("R?", screenText(meter).resultMark.c_str());
  // The screen as words says it too, for someone who cannot see it.
  TEST_ASSERT_EQUAL_STRING("1 Fomapan 100, 100, f/64 (highlighted), 1h 6m, R?, ",
                           screenWords(screenText(meter)).c_str());

  // With the time set, the mark is beside the aperture. Adox's table for CHS
  // 100 II goes from 20 s at a metered 8 s to 45 s at a metered 15 s, where it
  // ends. A set 30 s is inside it, and a set 60 s is past its end: each is
  // worth a shorter metered time, so both were lengthened.
  meter = newMeter();
  load(meter, "CHS 100 II");
  setTheTime(meter);
  turn(meter, 12);  // 1/125 to 1 s, then 2, 4, 8, 15 and 30 s
  takeReading(meter, lightOf(0.5388f));
  TEST_ASSERT_EQUAL_STRING("30s", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("R", screenText(meter).resultMark.c_str());
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("60s", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("R?", screenText(meter).resultMark.c_str());
}

// Kodak gives no figures for Portra 400: only that nothing is needed up to
// 1 s. So the film is not corrected at any length, and past 1 s the time is
// too short by an amount nobody publishes. The time has not been lengthened,
// so it has neither the reciprocity mark nor the doubt mark, which are both
// beside a time that was: the shortfall mark, "+?", is in their place
// (docs/adr/0012). At ISO 400 and f/16 the metered time is a quarter of
// 6.734 / lux: 3.367 lux meters 1/2 s, which Kodak stands behind, and 0.2104
// lux meters 8 s, which nobody does.
void test_a_film_with_no_figures_shows_the_shortfall_mark_past_its_makers_limit_and_nothing_inside_it(
    void) {
  Meter meter = newMeter();
  load(meter, "Portra 400");
  turn(meter, 6);  // f/8 to f/16

  takeReading(meter, lightOf(3.367f));
  TEST_ASSERT_EQUAL_STRING("1/2", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).resultMark.c_str());

  takeReading(meter, lightOf(0.2104f));
  TEST_ASSERT_EQUAL_STRING("8.0s", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("+?", screenText(meter).resultMark.c_str());
  // The screen as words has it as words, for someone who cannot see it: "+?"
  // is two signs, and a letter is not among them.
  TEST_ASSERT_EQUAL_STRING(
      "1 Portra 400, 400, f/16 (highlighted), 8.0s, film needs more exposure by an unknown amount, ",
      screenWords(screenText(meter)).c_str());

  // With the time set it is the aperture that gives too little. 15 s at ISO
  // 400 in that light: f/16 wants 8 s, and 15 s is 0.91 stop more, so f/22.
  setTheTime(meter);  // from the result: 8 s
  turn(meter, 1);     // 15 s
  TEST_ASSERT_EQUAL_STRING("15s", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/22", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("+?", screenText(meter).resultMark.c_str());
}

// A set time is the real time on the shutter at any length, and the mark
// beside the aperture is the one the rule gives (docs/spec-v1.md, "Film and
// reciprocity"), past 60 s as under it.
//
// Kodak's table for Tri-X 400 gives 50 s for a metered 10 s and 1200 s, which
// is 20 minutes, for a metered 100 s, where it ends. Between two figures the
// time follows a straight line in log time, here of slope log 24 / log 10 =
// 1.38, and past the last it carries on at that slope. At ISO 400 and f/16,
// 0.5388 lux meters a quarter of 6.734 / 0.5388: 3.125 s.
//
// - A set 15m is 900 s, inside the table: "R". It is worth a metered
//   10 x (900 / 50)^(1 / 1.38) = 81 s, which is 26 times 3.125 s, 4.70 stops.
//   f/16 is 8 stops past f/1, so this is 12.70, nearest the 38th third: f/81.
// - A set 30m is 1800 s, past the table's end: "R?". It is worth a metered
//   100 x (1800 / 1200)^(1 / 1.38) = 134 s, which is 42.9 times 3.125 s, 5.42
//   stops: 13.42 past f/1, nearest the 40th third, f/102.
//
// Kodak gives no figures for Portra 400 past 1 s, and the film is not
// lengthened at any length. At ISO 400 and f/16, 0.2104 lux meters 8 s, as in
// the test above. A set 4m is 240 s, 30 times as long, which is 4.91 stops:
// 12.91 past f/1, nearest the 39th third, 13 stops, f/90. "+?".
//
// The clicks to each time are from a new camera's 1/125: thirteen to 60 s.
void test_a_set_time_past_the_end_of_a_films_figures_shows_its_mark_beside_the_aperture(void) {
  Meter meter = newMeter();
  load(meter, "Tri-X 400");
  setTheTime(meter);
  turn(meter, 17);  // 60 s, then 2m, 4m, 8m and 15m
  takeReading(meter, lightOf(0.5388f));
  TEST_ASSERT_EQUAL_STRING("15m", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/81", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("R", screenText(meter).resultMark.c_str());
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("30m", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/102", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("R?", screenText(meter).resultMark.c_str());

  meter = newMeter();
  load(meter, "Portra 400");
  setTheTime(meter);
  turn(meter, 15);  // 60 s, then 2m and 4m
  takeReading(meter, lightOf(0.2104f));
  TEST_ASSERT_EQUAL_STRING("4m", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/90", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).leftover.c_str());
  TEST_ASSERT_EQUAL_STRING("+?", screenText(meter).resultMark.c_str());
}

// A custom film never shows the doubt mark or the shortfall mark. Its
// threshold and its exponent are the user's own figures, and they have no end
// for the meter to be past. Custom 1 is given an exponent of 1.31 over its
// threshold of 1 s, at ISO 100 and f/64: 0.5388 lux meters 200 s, and it is
// lengthened and marked "R". As it starts, with no correction, the same time
// has no mark at all: not lengthened, and not "+?" either.
void test_a_custom_film_shows_the_reciprocity_mark_or_nothing_and_never_the_other_two_marks(void) {
  Meter meter = newMeter();
  load(meter, "Custom 1");
  turn(meter, 18);  // f/8 to f/64
  takeReading(meter, lightOf(0.5388f));
  TEST_ASSERT_EQUAL_STRING("3m 20s", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).resultMark.c_str());

  openCustomFilm(meter, "Custom 1");
  clicks(meter, 2);  // on from the box speed and the threshold to the exponent
  turn(meter, 31);   // 1.00 to 1.31
  for (int level = 0; level < 3; level++) pressSettingsButton(meter);  // back to the main screen
  TEST_ASSERT_EQUAL_STRING("R", screenText(meter).resultMark.c_str());
}

// Every built-in film, at a metered time that is past the end of every
// maker's figures that end: 800 s, where the longest, Fuji's for Acros II, end
// at a metered 707 s (test_films has each film's end, and what the meter does
// to a time past it). Which mark each shows is from what its maker publishes
// (docs/research/film-reciprocity.md). The thirteen whose maker prints an
// exponent with no upper limit are inside their figures at any length, and
// show "R". Kodak's six colour films have no figures, are not lengthened, and
// show "+?". Every other has a table that has ended, is lengthened as its
// last figures go, and shows "R?".
//
// f/1024 is twelve stops past f/16, so at ISO 100 it meters 4096 x 6.734 / lux
// = 27 583 / lux seconds, and at a box speed of S, 2 758 300 / (S x lux): 800 s
// is 3448 / S lux. No time here is over 24 hours. The longest is RPX 100's,
// whose last stretch climbs fastest, from 75 s at 20 s to 150 s at 30 s: a
// slope of log 2 / log 1.5 = 1.71, and 150 x (800 / 30)^1.71 = 41 000 s, which
// is 11.4 hours.
void test_past_every_makers_figures_each_built_in_film_shows_the_mark_for_what_its_maker_gives(void) {
  const char* const withAFormula[] = {
      "Delta 100",   "Delta 400",   "Delta 3200",  "FP4+",   "HP5+",
      "Kentmere100", "Kentmere200", "Kentmere400", "Ortho+", "Pan F+",
      "Phoenix II",  "SFX 200",     "XP2 Super"};
  const char* const withNoFigures[] = {"E100",       "Ektar 100",  "Gold 200",
                                       "Portra 160", "Portra 400", "Portra 800"};
  int formulas = 0, noFigures = 0;
  for (int i = 0; i < kBuiltInFilmCount; i++) {
    const std::string film = kBuiltInFilms[i].name;
    const char* mark = "R?";
    for (const char* name : withAFormula) {
      if (film == name) mark = "R", formulas++;
    }
    for (const char* name : withNoFigures) {
      if (film == name) mark = "+?", noFigures++;
    }
    Meter meter = newMeter();
    load(meter, film);
    turn(meter, 42);  // f/8 to f/1024
    takeReading(meter, lightOf(3448.0f / camera(meter).ratedIso));
    TEST_ASSERT_EQUAL_STRING_MESSAGE(mark, screenText(meter).resultMark.c_str(), film.c_str());
  }
  // Every name above is a built-in film's, so none of them was passed over.
  TEST_ASSERT_EQUAL(13, formulas);
  TEST_ASSERT_EQUAL(6, noFigures);
}

// Where its maker says no correction is needed a film is not corrected, and
// shows no mark. Foma says none from 1/1000 to 1/2 s. Fomapan 200 at ISO 200
// and f/16 meters half of 6.734 / lux: 13.47 lux is 1/4 s, and the meter gives
// 1/4 with nothing owed and nothing beside it.
void test_below_where_its_maker_says_correction_starts_a_film_shows_no_mark(void) {
  Meter meter = newMeter();
  load(meter, "Fomapan 200");
  turn(meter, 6);  // f/8 to f/16
  takeReading(meter, lightOf(13.47f));

  TEST_ASSERT_EQUAL_STRING("1/4", screenText(meter).large.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).leftover.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).resultMark.c_str());
}

// A new camera's time is 1/125. The times that can be set go up in full stops
// to 1 s, seven clicks on, and then 2, 4, 8, 15, 30 and 60 s.
void test_a_set_time_is_shown_as_a_shutter_speed_or_in_seconds(void) {
  Meter meter = newMeter();
  setTheTime(meter);
  TEST_ASSERT_EQUAL_STRING("1/125", screenText(meter).middleLeft.c_str());

  turn(meter, 7);
  TEST_ASSERT_EQUAL_STRING("1s", screenText(meter).middleLeft.c_str());
  const char* const seconds[] = {"2s", "4s", "8s", "15s", "30s", "60s"};
  for (const char* written : seconds) {
    turn(meter, 1);
    TEST_ASSERT_EQUAL_STRING(written, screenText(meter).middleLeft.c_str());
  }
}

// After 60 s the times that can be set go on a stop at a time to 16 h, each
// written as its number and one letter (docs/spec-v1.md, "Cameras"). The
// clicks are counted, since a click to each is what is tested: thirteen from a
// new camera's 1/125 reach 60 s, each of the next ten gives the next of them,
// and the knob stops at 16h. Turning back retraces them to 60s. The screen as
// words has each as the screen does, for someone who cannot see it.
void test_a_set_time_past_60_seconds_is_shown_in_minutes_or_hours_to_16_hours(void) {
  Meter meter = newMeter();
  setTheTime(meter);
  turn(meter, 13);
  TEST_ASSERT_EQUAL_STRING("60s", screenText(meter).middleLeft.c_str());

  const char* const past60Seconds[] = {"2m", "4m", "8m", "15m", "30m",
                                       "1h", "2h", "4h", "8h",  "16h"};
  for (const char* written : past60Seconds) {
    turn(meter, 1);
    TEST_ASSERT_EQUAL_STRING(written, screenText(meter).middleLeft.c_str());
    TEST_ASSERT_EQUAL_STRING((std::string("1 Acros II, 100, ") + written + " (highlighted), --, ").c_str(),
                             screenWords(screenText(meter)).c_str());
  }
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("16h", screenText(meter).middleLeft.c_str());

  for (int i = 8; i >= 0; i--) {
    turn(meter, -1);
    TEST_ASSERT_EQUAL_STRING(past60Seconds[i], screenText(meter).middleLeft.c_str());
  }
  turn(meter, -1);
  TEST_ASSERT_EQUAL_STRING("60s", screenText(meter).middleLeft.c_str());
}

// With the time set, the result is the aperture. Sunny 16 again: 1/125 at ISO
// 100 in EV 15 wants f/16. Three stops darker, EV 12, is 862.0 / 8 = 107.75
// lux and wants f/5.6.
//
// 60 s is under the 85 s where Acros II starts to be corrected, so it is worth
// a metered 60 s. That is 60 x 128 = 7680 times as long as 1/125, which is
// really 1/128 s, or 12.9 stops, so in the first light the aperture wanted is
// 12.9 stops smaller than f/16. The scale ends at f/1024, which is 12 stops
// smaller.
void test_a_camera_with_its_time_set_is_given_the_aperture(void) {
  Meter meter = newMeter();
  setTheTime(meter);

  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_EQUAL_STRING("f/16", screenText(meter).large.c_str());
  takeReading(meter, lightOf(107.75f));
  TEST_ASSERT_EQUAL_STRING("f/5.6", screenText(meter).large.c_str());

  turn(meter, 13);  // 60 s
  takeReading(meter, lightOf(862.0f));
  TEST_ASSERT_EQUAL_STRING("f/1024", screenText(meter).large.c_str());
}

void test_the_top_line_names_the_camera_and_its_film(void) {
  Meter meter = newMeter();
  load(meter, "HP5+");
  TEST_ASSERT_EQUAL_STRING("1 HP5+", screenText(meter).topLeft.c_str());

  clicks(meter, 2);
  turn(meter, 3);  // on to camera 4
  load(meter, "Custom 2");
  TEST_ASSERT_EQUAL_STRING("4 Custom 2", screenText(meter).topLeft.c_str());
}

void test_the_main_screen_highlights_the_value_the_knob_is_on(void) {
  Meter meter = newMeter();
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleLeft);

  click(meter);  // compensation: shown even at zero while the knob is on it
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleRight);
  TEST_ASSERT_EQUAL_STRING("0.0", screenText(meter).middleRight.c_str());
  turn(meter, 4);
  TEST_ASSERT_EQUAL_STRING("+1.3", screenText(meter).middleRight.c_str());
  turn(meter, -6);  // two thirds of a stop the other way
  TEST_ASSERT_EQUAL_STRING("-0.7", screenText(meter).middleRight.c_str());

  click(meter);  // a compensation that is not zero stays once the knob has left it
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::TopLeft);
  TEST_ASSERT_EQUAL_STRING("-0.7", screenText(meter).middleRight.c_str());
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING("2 Acros II", screenText(meter).topLeft.c_str());
  click(meter);
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::TopRight);
}

// A low battery on the main screen (docs/spec-v1.md, "Screen and controls"):
// the battery mark takes turns with the rated ISO at the right of the top
// line. Whose turn it is comes from whoever keeps the clock, and the screen
// says whether the battery mark may have it. At its turn it has the ISO's
// place, and nothing else on the screen is different. A battery that is not
// low has none at either turn, and its screen is the same at both.
//
// Sunny 16 at f/8 and ISO 100 is 1/500. A cell at 3.40 V is low, and one at
// 3.90 V is not (lib/meter/battery).
void test_a_low_battery_puts_the_battery_mark_in_the_rated_isos_place_at_its_turn(void) {
  Meter meter = newMeter();
  takeReading(meter, lightOf(862.0f));
  meter.battery.see(3900);
  TEST_ASSERT_FALSE(screenText(meter, false).batteryMark);
  TEST_ASSERT_FALSE(screenText(meter, true).batteryMark);
  TEST_ASSERT_TRUE(screenText(meter, false) == screenText(meter, true));

  meter.battery.see(3400);
  ScreenText isosTurn = screenText(meter, false);
  ScreenText batteryMarksTurn = screenText(meter, true);
  TEST_ASSERT_FALSE(isosTurn.batteryMark);
  TEST_ASSERT_TRUE(batteryMarksTurn.batteryMark);
  TEST_ASSERT_FALSE(isosTurn == batteryMarksTurn);
  // The two differ in that and in nothing else.
  batteryMarksTurn.batteryMark = false;
  TEST_ASSERT_TRUE(isosTurn == batteryMarksTurn);
  TEST_ASSERT_EQUAL_STRING("1/500", isosTurn.large.c_str());
  // With no turn named it is the ISO's.
  TEST_ASSERT_TRUE(isosTurn == screenText(meter));
}

// While the knob is on the rated ISO the battery mark never has its place,
// whoever's turn it is: the ISO is then being changed, and stays highlighted.
// The knob goes from the set value to compensation, the camera and the rated
// ISO, so the ISO is three clicks on, and the fourth takes the knob off it.
void test_the_battery_mark_never_shows_while_the_knob_is_on_the_rated_iso(void) {
  Meter meter = newMeter();
  meter.battery.see(3400);
  clicks(meter, 3);
  ScreenText batteryMarksTurn = screenText(meter, true);
  TEST_ASSERT_TRUE(batteryMarksTurn.highlighted == Piece::TopRight);
  TEST_ASSERT_FALSE(batteryMarksTurn.batteryMark);
  TEST_ASSERT_TRUE(batteryMarksTurn == screenText(meter, false));

  click(meter);
  TEST_ASSERT_TRUE(screenText(meter, true).batteryMark);
}

// A reading in the dark takes seconds, so the result gives way to "..." while
// it is taken. Everything else on the screen stays as it was.
void test_the_screen_says_so_while_a_reading_is_taken_or_the_sensor_is_missing(void) {
  Meter meter = newMeter();
  load(meter, "HP5+");
  turn(meter, 24);  // f/128
  takeReading(meter, lightOf(26.9f));  // 4 s, which HP5+ lengthens: a result with a reciprocity mark

  ScreenText waiting = waitingText(meter, true);
  TEST_ASSERT_EQUAL_STRING("...", waiting.large.c_str());
  TEST_ASSERT_EQUAL_STRING("", waiting.leftover.c_str());
  TEST_ASSERT_EQUAL_STRING("", waiting.resultMark.c_str());
  TEST_ASSERT_EQUAL_STRING("1 HP5+", waiting.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/128", waiting.middleLeft.c_str());

  TEST_ASSERT_EQUAL_STRING("no sensor", waitingText(meter, false).large.c_str());

  // A list has no result to give way, so there it shows at the right of the
  // top line, and the rows stay as they were.
  pressSettingsButton(meter);
  waiting = waitingText(meter, true);
  TEST_ASSERT_EQUAL_STRING("Settings", waiting.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("...", waiting.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("", waiting.large.c_str());
  assertRow("Film", "HP5+", waiting.rows[0]);
  TEST_ASSERT_EQUAL_STRING("no sensor", waitingText(meter, false).topRight.c_str());

  turnTo(meter, "Calibrate");
  // Calibration open: the EV of the reading before gives way while a new one is taken.
  click(meter);
  TEST_ASSERT_EQUAL_STRING("EV 10.0", screenText(meter).topRight.c_str());
  waiting = waitingText(meter, true);
  TEST_ASSERT_EQUAL_STRING("...", waiting.topRight.c_str());
  TEST_ASSERT_EQUAL_STRING("Calibrate", waiting.rows[1].name.c_str());
}

// The screen as one line of words, as a screen reader says it: each piece
// that says something, in reading order, with a comma after it. That is the
// form the simulator's page has always given, and the one web/smoke.js looks
// for.
//
// The main screen is the spec's own picture of it. f/256 is 16 stops past f/1.
// ISO 400 gives back 2 of them and the compensation takes 3 more, so the time
// is 2^(17 - EV) s. EV 15 is 862.0 lux, so 82.1 lux is EV 11.61 and meters
// 2^5.39 = 42 s, which HP5+ lengthens to 42^1.31 = 133.8 s.
void test_the_screen_is_given_as_one_line_of_words(void) {
  Meter meter = newMeter();
  load(meter, "HP5+");
  turn(meter, 30);  // f/256
  click(meter);
  turn(meter, 9);  // compensation +3
  takeReading(meter, lightOf(82.1f));
  TEST_ASSERT_EQUAL_STRING("1 HP5+, 400, f/256, +3.0 (highlighted), 2m 14s, R, ",
                           screenWords(screenText(meter)).c_str());

  TEST_ASSERT_EQUAL_STRING("1 HP5+, 400, f/256, +3.0 (highlighted), ..., ",
                           screenWords(waitingText(meter, true)).c_str());
  TEST_ASSERT_EQUAL_STRING("1 HP5+, 400, f/256, +3.0 (highlighted), no sensor, ",
                           screenWords(waitingText(meter, false)).c_str());

  // A leftover is said after its result, and the reciprocity mark last. With
  // 15 s set, HP5+ is worked backwards to a metered 15^(1/1.31) = 7.9 s, which
  // is 3 stops over a second. ISO 400 is 2 more, and EV 16 is twice 862.0
  // lux, so the aperture wanted is 21 stops past f/1. The scale ends at
  // f/1024, which is 20, and gives a stop too much exposure.
  meter = newMeter();
  load(meter, "HP5+");
  setTheTime(meter);
  turn(meter, 11);  // 1/125 to 1 s, then 2, 4, 8 and 15 s
  takeReading(meter, lightOf(1724.0f));
  TEST_ASSERT_EQUAL_STRING("1 HP5+, 400, 15s (highlighted), f/1024, -1.0, R, ",
                           screenWords(screenText(meter)).c_str());
}

// The piece the knob is on is said to be highlighted, as a row of a list is, so
// that someone who cannot see the screen knows what a turn would change. A
// click takes it from the set value to compensation, the camera and the ISO.
void test_the_words_say_which_piece_of_the_main_screen_the_knob_is_on(void) {
  Meter meter = newMeter();
  const char* const wanted[] = {
      "1 Acros II, 100, f/8 (highlighted), --, ",
      "1 Acros II, 100, f/8, 0.0 (highlighted), --, ",
      "1 Acros II (highlighted), 100, f/8, --, ",
      "1 Acros II, 100 (highlighted), f/8, --, ",
  };
  for (const char* words : wanted) {
    TEST_ASSERT_EQUAL_STRING(words, screenWords(screenText(meter)).c_str());
    click(meter);
  }
}

// A failed store is said in words in the same way: after everything else, a
// low battery included, whoever's turn it is, while a reading is taken too,
// and not in the settings. Once a store works it is not said.
void test_a_failed_store_is_said_in_the_same_words_at_either_turn(void) {
  Meter meter = newMeter();
  takeReading(meter, lightOf(862.0f));
  meter.diagnostics.seeStore(false);
  for (bool warningsTurn : {false, true}) {
    TEST_ASSERT_EQUAL_STRING("1 Acros II, 100, f/8 (highlighted), 1/500, Store failed, ",
                             screenWords(screenText(meter, warningsTurn)).c_str());
  }
  meter.battery.see(3400);
  TEST_ASSERT_EQUAL_STRING("1 Acros II, 100, f/8 (highlighted), ..., battery low, Store failed, ",
                           screenWords(waitingText(meter, true)).c_str());
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("Settings, Film Acros II (highlighted), Set aperture, Lock off, ",
                           screenWords(screenText(meter, true)).c_str());
  pressSettingsButton(meter);
  meter.diagnostics.seeStore(true);
  TEST_ASSERT_EQUAL_STRING("1 Acros II, 100, f/8 (highlighted), 1/500, battery low, ",
                           screenWords(screenText(meter, true)).c_str());
}

// A calibration that was lost is said in words too, before a failed store, so
// both are heard whichever has the camera and film's place on the screen:
// "Store failed" at its turn, and "Cal not read" the rest of the time.
void test_a_lost_calibration_and_a_failed_store_are_both_said_and_share_one_place(void) {
  Meter meter = newMeter();
  meter.calibration = Calibration::lost();
  meter.diagnostics.seeStore(false);
  for (bool warningsTurn : {false, true}) {
    ScreenText screen = screenText(meter, warningsTurn);
    TEST_ASSERT_EQUAL(warningsTurn, screen.storeFailedShows);
    TEST_ASSERT_EQUAL(!warningsTurn, screen.calibrationLostShows);
    TEST_ASSERT_EQUAL_STRING("1 Acros II, 100, f/8 (highlighted), --, Cal not read, Store failed, ",
                             screenWords(screen).c_str());
  }
  TEST_ASSERT_TRUE(waitingText(meter, true).calibrationLostShows);
}

// A low battery is said in words, last on the line, for as long as the main
// screen shows with the battery low: at the rated ISO's turn and at the
// battery mark's the words are the same, the ISO among them, so that someone
// who cannot see the screen is told both and is not told again each time the
// two change places. It is said with the knob on the ISO too, three clicks on,
// when the battery mark never shows, and while a reading is taken. A battery
// that is not low adds nothing, and nor does a low one in the settings, where
// the main screen is not showing. Sunny 16 at f/8 and ISO 100 is 1/500.
void test_a_low_battery_is_said_in_the_same_words_whichever_has_the_rated_isos_place(void) {
  Meter meter = newMeter();
  takeReading(meter, lightOf(862.0f));
  meter.battery.see(3900);
  TEST_ASSERT_EQUAL_STRING("1 Acros II, 100, f/8 (highlighted), 1/500, ",
                           screenWords(screenText(meter, true)).c_str());

  meter.battery.see(3400);
  for (bool batteryMarksTurn : {false, true}) {
    TEST_ASSERT_EQUAL_STRING("1 Acros II, 100, f/8 (highlighted), 1/500, battery low, ",
                             screenWords(screenText(meter, batteryMarksTurn)).c_str());
  }
  TEST_ASSERT_EQUAL_STRING("1 Acros II, 100, f/8 (highlighted), ..., battery low, ",
                           screenWords(waitingText(meter, true)).c_str());
  clicks(meter, 3);
  TEST_ASSERT_EQUAL_STRING("1 Acros II, 100 (highlighted), f/8, 1/500, battery low, ",
                           screenWords(screenText(meter, true)).c_str());

  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("Settings, Film Acros II (highlighted), Set aperture, Lock off, ",
                           screenWords(screenText(meter, true)).c_str());
}

// A list is said row by row, each row's name and value as one piece. Someone
// who cannot see the highlight is told which row it is on: that row is said
// to be highlighted, or open when a click has opened it for turning.
void test_a_list_is_given_as_words_that_say_which_row_the_highlight_is_on(void) {
  Meter meter = newMeter();
  takeReading(meter, lightOf(862.0f));  // EV 15
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("Settings, Film Acros II (highlighted), Set aperture, Lock off, ",
                           screenWords(screenText(meter)).c_str());
  turnTo(meter, "Set");
  TEST_ASSERT_EQUAL_STRING("Settings, Film Acros II, Set aperture (highlighted), Lock off, ",
                           screenWords(screenText(meter)).c_str());

  turnTo(meter, "Calibrate");
  click(meter);
  turn(meter, 3);
  TEST_ASSERT_EQUAL_STRING(
      "Settings, EV 15.3, Cal lock off, Calibrate +0.3 (open), Firmware 1234abc+, ",
      screenWords(screenText(meter)).c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Settings, ..., Cal lock off, Calibrate +0.3 (open), Firmware 1234abc+, ",
      screenWords(waitingText(meter, true)).c_str());
  click(meter);

  // The list of films says how far through it the highlight is, after its
  // name: on the second film of its 42, one click on from the first.
  turnTo(meter, "Film");
  click(meter);  // the list of films
  turn(meter, 1);
  TEST_ASSERT_EQUAL_STRING(
      "Film, 2/42, Acros II 100, CHS 100 II 100 (highlighted), Delta 100 100, ",
      screenWords(screenText(meter)).c_str());
}

// The custom films in words. Their row of the settings has no value, so it is
// said as its name alone. The list of them is said as any list is. A custom
// film's numbers are said under its name, and the one the knob is on is said
// to be open, since turning changes it.
void test_the_custom_films_are_given_as_words(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Custom films");
  TEST_ASSERT_EQUAL_STRING("Settings, Aperture f/8, Custom films (highlighted), Sleep after 60s, ",
                           screenWords(screenText(meter)).c_str());
  turnTo(meter, "Sleep");
  TEST_ASSERT_EQUAL_STRING("Settings, Custom films, Sleep after 60s (highlighted), Cal lock --, ",
                           screenWords(screenText(meter)).c_str());
  turnTo(meter, "Custom films");

  click(meter);
  TEST_ASSERT_EQUAL_STRING("Custom, Custom 1 100 (highlighted), Custom 2 100, Custom 3 100, ",
                           screenWords(screenText(meter)).c_str());

  click(meter);
  TEST_ASSERT_EQUAL_STRING("Custom 1, Box speed 100 (open), Threshold 1s, Exponent 1.00, ",
                           screenWords(screenText(meter)).c_str());
  click(meter);
  TEST_ASSERT_EQUAL_STRING("Custom 1, Box speed 100, Threshold 1s (open), Exponent 1.00, ",
                           screenWords(screenText(meter)).c_str());
}

// The switch-on picture is given as what is written on it: the name, and then
// the commit, which is said to be the firmware's as its row of the settings
// says it. The tests are built with the commit "1234abc+".
void test_the_switch_on_picture_is_given_as_the_name_and_the_firmwares_commit(void) {
  TEST_ASSERT_EQUAL_STRING("lightmeat, Firmware 1234abc+, ", screenWords(switchOnText()).c_str());
}

// A sleeping meter's screen is dark, so there is nothing on it to say. The
// sentence is the one the simulator's page has always given a screen reader,
// which web/smoke.js looks for.
void test_a_sleeping_meter_is_said_to_be_asleep(void) {
  TEST_ASSERT_EQUAL_STRING("The meter is asleep.", screenWords(asleepText()).c_str());
}

// A meter that is switched off has a dark screen too, and no control wakes
// it, so it is said to be off and not asleep: someone who cannot see the
// switch has to be told which. web/smoke.js looks for "switched off".
void test_a_meter_that_is_switched_off_is_said_to_be_off_and_not_asleep(void) {
  TEST_ASSERT_EQUAL_STRING("The meter is switched off.", screenWords(offText()).c_str());
}

// Two screens are the same only when every piece and the highlight are, and
// two dark ones only when they are dark for the same reason.
void test_two_screens_are_compared_as_wholes(void) {
  Meter meter = newMeter();
  turn(meter, 6);  // f/16
  takeReading(meter, lightOf(862.0f));  // 1/125, with nothing left over
  ScreenText exact = screenText(meter);
  TEST_ASSERT_TRUE(exact == screenText(meter));

  takeReading(meter, lightOf(684.2f));  // 1/125 still, a third short: only the leftover differs
  TEST_ASSERT_FALSE(exact == screenText(meter));

  clicks(meter, 2);  // the knob on the camera, then on the rated ISO: only the highlight differs
  ScreenText onCamera = screenText(meter);
  click(meter);
  TEST_ASSERT_FALSE(onCamera == screenText(meter));

  pressSettingsButton(meter);  // the film's row of the settings, then the row after it: only the highlighted row differs
  ScreenText onFilm = screenText(meter);
  TEST_ASSERT_TRUE(onFilm == screenText(meter));
  turnTo(meter, "Set");
  ScreenText onSet = screenText(meter);
  TEST_ASSERT_FALSE(onFilm == onSet);

  click(meter);  // the aperture set, then the time: only one row's value differs
  TEST_ASSERT_FALSE(onSet == screenText(meter));

  turnTo(meter, "Calibrate");  // calibration closed, then open: only the kind of highlight differs
  ScreenText closed = screenText(meter);
  click(meter);
  ScreenText open = screenText(meter);
  open.topRight = closed.topRight;  // the EV shows while it is open: not the difference meant
  TEST_ASSERT_FALSE(closed == open);

  ScreenText picture = switchOnText();  // with the mark and without: only the mark differs
  TEST_ASSERT_TRUE(picture == switchOnText());
  ScreenText unmarked = picture;
  unmarked.mark = false;
  TEST_ASSERT_FALSE(picture == unmarked);

  TEST_ASSERT_TRUE(asleepText() == asleepText());
  TEST_ASSERT_FALSE(asleepText() == offText());
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_new_meter_turns_the_first_cameras_aperture);
  RUN_TEST(test_a_click_moves_the_knob_to_the_next_value_on_the_main_screen);
  RUN_TEST(test_each_camera_keeps_its_own_values_and_the_cameras_go_round);
  RUN_TEST(test_a_reading_gives_a_result_that_follows_later_changes);
  RUN_TEST(test_only_a_light_the_meter_stands_behind_gives_a_result);
  RUN_TEST(test_no_reading_yet_is_not_a_reading_that_was_too_dark);
  RUN_TEST(test_the_main_screen_says_why_a_reading_gave_no_result);
  RUN_TEST(test_a_sensor_that_gave_no_answer_takes_the_reading_before_with_it);
  RUN_TEST(test_the_settings_button_opens_the_settings_from_the_main_screen);
  RUN_TEST(test_the_settings_button_goes_back_from_an_open_row_to_the_list_and_then_to_the_main_screen);
  RUN_TEST(test_in_the_settings_a_turn_moves_the_highlight_and_a_click_swaps_which_value_is_set);
  RUN_TEST(test_swapping_which_value_is_set_starts_from_the_result);
  RUN_TEST(test_a_long_result_gives_the_nearest_time_that_can_be_set_and_16_hours_at_the_most);
  RUN_TEST(test_with_no_result_swapping_which_value_is_set_gives_the_cameras_last_value);
  RUN_TEST(test_opening_the_settings_shows_the_film_row_highlighted_with_the_rows_after_it);
  RUN_TEST(test_turning_moves_the_highlight_through_the_rows_in_order_and_round_again);
  RUN_TEST(test_the_highlighted_row_shows_with_its_neighbours);
  RUN_TEST(test_the_film_row_opens_the_list_of_films_at_the_loaded_film);
  RUN_TEST(test_the_list_of_films_shows_the_place_of_the_highlighted_film_out_of_them_all);
  RUN_TEST(test_turning_through_the_film_list_loads_no_film_and_leaves_the_rated_iso);
  RUN_TEST(test_a_click_on_a_film_loads_it_at_box_speed_leaves_compensation_and_shows_the_main_screen);
  RUN_TEST(test_the_settings_button_goes_back_from_the_list_of_films_to_the_settings_and_loads_nothing);
  RUN_TEST(test_a_camera_rated_away_from_box_speed_keeps_its_rated_iso_when_the_film_list_is_opened_and_left);
  RUN_TEST(test_no_turn_in_the_settings_loads_a_film_or_changes_a_rated_iso);
  RUN_TEST(test_a_result_uses_the_loaded_films_reciprocity_correction);
  RUN_TEST(test_the_custom_films_row_opens_the_list_of_the_four_custom_films);
  RUN_TEST(test_a_click_on_a_custom_film_opens_its_three_numbers_to_be_turned);
  RUN_TEST(test_four_cameras_set_differently_each_keep_their_own_settings);
  RUN_TEST(test_editing_a_custom_film_loads_nothing_and_moves_the_rated_iso_only_where_it_was_the_box_speed);
  RUN_TEST(test_a_box_speed_changed_and_put_back_leaves_a_rated_iso_the_photographer_chose);
  RUN_TEST(test_the_settings_button_goes_back_from_a_custom_films_numbers_one_level_at_a_time);
  RUN_TEST(test_the_sleep_row_flips_on_a_click);
  RUN_TEST(test_calibration_opens_to_be_turned_and_shows_the_ev_while_it_is_open);
  RUN_TEST(test_a_meter_with_no_calibration_says_so_until_a_turn_of_its_open_row_sets_one);
  RUN_TEST(test_a_click_and_a_turn_on_a_locked_calibration_only_move_the_highlight);
  RUN_TEST(test_a_meter_with_no_calibration_has_nothing_to_lock_and_its_first_figure_leaves_the_lock_off);
  RUN_TEST(test_the_calibration_is_unlocked_by_a_click_on_its_lock_which_goes_back_on_when_the_settings_are_left);
  RUN_TEST(test_the_build_guides_calibration_steps_reach_each_row_in_the_clicks_it_counts);
  RUN_TEST(test_the_row_before_the_last_shows_the_commit);
  RUN_TEST(test_with_a_camera_locked_clicks_on_the_main_screen_never_reach_the_set_value);
  RUN_TEST(test_with_a_camera_locked_a_reading_leaves_the_knob_on_compensation);
  RUN_TEST(test_a_turn_with_the_knob_put_on_a_locked_cameras_set_value_changes_nothing);
  RUN_TEST(test_with_a_camera_locked_the_row_for_which_value_is_set_does_nothing);
  RUN_TEST(test_each_camera_has_its_own_lock);
  RUN_TEST(test_the_fastest_row_opens_to_be_turned_through_the_shutter_speeds);
  RUN_TEST(test_a_result_stops_at_the_cameras_fastest_speed_and_the_leftover_says_the_rest);
  RUN_TEST(test_a_set_time_stops_at_the_cameras_fastest_speed_and_follows_it_down);
  RUN_TEST(test_setting_the_time_from_a_result_stopped_at_the_fastest_speed_gives_that_speed);
  RUN_TEST(test_a_locked_cameras_fastest_speed_can_be_changed);
  RUN_TEST(test_the_aperture_row_takes_f287_to_f300_in_thirteen_clicks);
  RUN_TEST(test_the_aperture_row_stops_at_f32_and_at_f1024_and_writes_each_whole_number);
  RUN_TEST(test_at_f300_the_result_is_the_time_for_f300_and_not_for_the_nearest_marking);
  RUN_TEST(test_a_turn_on_the_main_screen_from_an_exact_aperture_goes_back_onto_the_scale);
  RUN_TEST(test_below_f32_the_aperture_row_shows_the_aperture_and_only_turns_on_to_f32);
  RUN_TEST(test_a_locked_cameras_exact_aperture_can_be_changed);
  RUN_TEST(test_while_the_time_is_set_the_aperture_row_shows_no_aperture_and_does_nothing);
  RUN_TEST(test_the_set_row_and_the_aperture_row_never_show_together);
  RUN_TEST(test_the_main_screen_shows_the_camera_its_settings_and_the_result);
  RUN_TEST(test_a_time_over_24_hours_says_too_long_with_no_leftover_and_no_reciprocity_mark);
  RUN_TEST(test_the_doubt_mark_takes_the_reciprocity_marks_place_past_the_end_of_a_films_figures);
  RUN_TEST(test_a_film_with_no_figures_shows_the_shortfall_mark_past_its_makers_limit_and_nothing_inside_it);
  RUN_TEST(test_a_set_time_past_the_end_of_a_films_figures_shows_its_mark_beside_the_aperture);
  RUN_TEST(test_a_custom_film_shows_the_reciprocity_mark_or_nothing_and_never_the_other_two_marks);
  RUN_TEST(test_past_every_makers_figures_each_built_in_film_shows_the_mark_for_what_its_maker_gives);
  RUN_TEST(test_below_where_its_maker_says_correction_starts_a_film_shows_no_mark);
  RUN_TEST(test_a_set_time_is_shown_as_a_shutter_speed_or_in_seconds);
  RUN_TEST(test_a_set_time_past_60_seconds_is_shown_in_minutes_or_hours_to_16_hours);
  RUN_TEST(test_a_camera_with_its_time_set_is_given_the_aperture);
  RUN_TEST(test_the_top_line_names_the_camera_and_its_film);
  RUN_TEST(test_the_main_screen_highlights_the_value_the_knob_is_on);
  RUN_TEST(test_a_low_battery_puts_the_battery_mark_in_the_rated_isos_place_at_its_turn);
  RUN_TEST(test_the_battery_mark_never_shows_while_the_knob_is_on_the_rated_iso);
  RUN_TEST(test_the_screen_says_so_while_a_reading_is_taken_or_the_sensor_is_missing);
  RUN_TEST(test_the_screen_is_given_as_one_line_of_words);
  RUN_TEST(test_the_words_say_which_piece_of_the_main_screen_the_knob_is_on);
  RUN_TEST(test_a_failed_store_is_said_in_the_same_words_at_either_turn);
  RUN_TEST(test_a_lost_calibration_and_a_failed_store_are_both_said_and_share_one_place);
  RUN_TEST(test_a_low_battery_is_said_in_the_same_words_whichever_has_the_rated_isos_place);
  RUN_TEST(test_a_list_is_given_as_words_that_say_which_row_the_highlight_is_on);
  RUN_TEST(test_the_custom_films_are_given_as_words);
  RUN_TEST(test_the_switch_on_picture_is_given_as_the_name_and_the_firmwares_commit);
  RUN_TEST(test_a_sleeping_meter_is_said_to_be_asleep);
  RUN_TEST(test_a_meter_that_is_switched_off_is_said_to_be_off_and_not_asleep);
  RUN_TEST(test_two_screens_are_compared_as_wholes);
  return UNITY_END();
}
