// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include "driver_unity.h"
#include "meter.h"
#include "screen.h"
#include "settings.h"

// The settings' own answers (lib/meter/settings): where the meter is in them,
// the way back from each level, whether calibration is open, and that the list
// of settings is as long as the module says. What each row shows and does is
// tested where the meter is driven as a whole, in test/test_meter. Behaviour
// is as docs/spec-v1.md, "Screen and controls", describes it.

void setUp(void) {}
void tearDown(void) {}

namespace {

Where where(const Meter& meter) { return meter.settings.where(); }

// A new meter with its settings open, and the knob on the row of that name.
Meter meterOnRow(const char* name) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, name);
  return meter;
}

}  // namespace

// A new meter is on the main screen. The settings button opens the settings,
// which are a list. The film row leads to the list of films, where a click
// loads a film and goes back to the main screen. A click opens a row to be
// turned, and a click closes it. The custom films row leads to the list of
// custom films, a click on one of them to its three numbers, and a click there
// moves the knob on to the next number and leaves the meter where it is.
void test_each_level_of_the_settings_is_reached_from_the_one_before_it(void) {
  Meter meter = newMeter();
  TEST_ASSERT_TRUE(where(meter) == Where::MainScreen);

  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::SettingsList);
  turn(meter, 1);  // a turn moves the highlight, and the meter is still in the list
  TEST_ASSERT_TRUE(where(meter) == Where::SettingsList);

  turnTo(meter, "Film");
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::FilmList);
  turn(meter, 1);
  TEST_ASSERT_TRUE(where(meter) == Where::FilmList);
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::MainScreen);

  pressSettingsButton(meter);
  turnTo(meter, "Fastest");
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::OpenRow);
  turn(meter, 1);
  TEST_ASSERT_TRUE(where(meter) == Where::OpenRow);
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::SettingsList);

  turnTo(meter, "Custom films");
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::CustomFilmList);
  turn(meter, 1);
  TEST_ASSERT_TRUE(where(meter) == Where::CustomFilmList);
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::CustomFilmNumbers);
  turn(meter, 1);
  TEST_ASSERT_TRUE(where(meter) == Where::CustomFilmNumbers);
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::CustomFilmNumbers);
}

// In the settings each press of the settings button goes back one level: from
// an open row to the list, from the list of films to the settings without
// loading a film, from a custom film's numbers to the list of custom films and
// from that list to the settings, and from the settings to the main screen.
// Each way back comes out on what was left: the row, and the custom film. A
// new meter has Acros II loaded.
void test_the_settings_button_goes_back_one_level_from_each_level(void) {
  Meter meter = meterOnRow("Calibrate");
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::OpenRow);
  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::SettingsList);
  TEST_ASSERT_EQUAL_STRING("Calibrate", highlightedRow(meter).name.c_str());

  turnTo(meter, "Film");
  click(meter);
  turnTo(meter, "HP5+");
  TEST_ASSERT_TRUE(where(meter) == Where::FilmList);
  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::SettingsList);
  TEST_ASSERT_EQUAL_STRING("Film", highlightedRow(meter).name.c_str());
  TEST_ASSERT_EQUAL_STRING("Acros II", highlightedRow(meter).value.c_str());

  turnTo(meter, "Custom films");
  click(meter);
  turnTo(meter, "Custom 3");
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::CustomFilmNumbers);
  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::CustomFilmList);
  TEST_ASSERT_EQUAL_STRING("Custom 3", highlightedRow(meter).name.c_str());
  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::SettingsList);
  TEST_ASSERT_EQUAL_STRING("Custom films", highlightedRow(meter).name.c_str());

  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::MainScreen);
}

// A row with only two values flips on the click, without opening: which value
// is set, the lock, sleep and the calibration lock. The commit's row cannot be
// opened. The aperture's row opens like any other while the aperture is the
// set value, and while the time is set a click does not open it. A new
// meter's cameras have the aperture set. It has no calibration, so there is
// nothing to lock and calibration's row opens; on a meter that has one it
// does not, until a click on the lock's row has taken the lock off.
void test_a_click_opens_only_the_rows_that_open(void) {
  const char* const neverOpen[] = {"Set", "Lock", "Sleep", "Cal lock", "Firmware"};
  for (const char* row : neverOpen) {
    Meter meter = meterOnRow(row);
    click(meter);
    TEST_ASSERT_TRUE_MESSAGE(where(meter) == Where::SettingsList, row);
    TEST_ASSERT_EQUAL_STRING(row, highlightedRow(meter).name.c_str());
  }
  const char* const open[] = {"Fastest", "Aperture", "Calibrate"};
  for (const char* row : open) {
    Meter meter = meterOnRow(row);
    click(meter);
    TEST_ASSERT_TRUE_MESSAGE(where(meter) == Where::OpenRow, row);
    TEST_ASSERT_EQUAL_STRING(row, highlightedRow(meter).name.c_str());
  }

  Meter meter = meterOnRow("Set");
  click(meter);  // the time is now the set value
  turnTo(meter, "Aperture");
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::SettingsList);

  meter = calibratedMeter(0.3f);
  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::SettingsList);
  turnTo(meter, "Cal lock");
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::SettingsList);
  turnTo(meter, "Calibrate");
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::OpenRow);
}

// Calibration is open while its row is open, and at no other time: not on the
// main screen, not in the list with the knob on its row, not with another row
// open, and not once a click or the settings button has closed it.
void test_calibration_is_open_only_while_its_row_is(void) {
  Meter meter = newMeter();
  TEST_ASSERT_FALSE(calibrating(meter));

  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  TEST_ASSERT_FALSE(calibrating(meter));
  click(meter);
  TEST_ASSERT_TRUE(calibrating(meter));
  turn(meter, 3);
  TEST_ASSERT_TRUE(calibrating(meter));
  click(meter);
  TEST_ASSERT_FALSE(calibrating(meter));

  click(meter);
  TEST_ASSERT_TRUE(calibrating(meter));
  pressSettingsButton(meter);
  TEST_ASSERT_FALSE(calibrating(meter));

  turnTo(meter, "Fastest");
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::OpenRow);
  TEST_ASSERT_FALSE(calibrating(meter));
}

// The list of settings is as long as the module says it is, in the order it
// gives. The settings open on their first row, which is the film; turning
// moves the highlight a row to a click; the list joins at its ends; and the
// last row leads to the diagnostics screen. So the knob, turned on from the
// first row, passes each row once, is on "Diagnostics" one click before it is
// on "Film" again, and that takes as many clicks as the list has rows. The
// rows are read from the screen as the knob goes, and the clicks are counted,
// since the count is what is tested. The test in test/test_meter that lists
// the rows says which they are.
void test_the_knob_goes_round_the_list_of_settings_in_as_many_clicks_as_it_has_rows(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("Film", highlightedRow(meter).name.c_str());

  std::vector<std::string> passed;
  do {
    TEST_ASSERT_EQUAL(passed.size(), meter.settings.row());  // counted from 0, a row to a click
    std::string name = highlightedRow(meter).name;
    for (const std::string& before : passed) {
      TEST_ASSERT_TRUE_MESSAGE(before != name, name.c_str());  // which also ends a list that never joins
    }
    passed.push_back(name);
    turn(meter, 1);
  } while (highlightedRow(meter).name != "Film");

  TEST_ASSERT_EQUAL_STRING("Diagnostics", passed.back().c_str());
  TEST_ASSERT_EQUAL(passed.size(), settingCount());
  TEST_ASSERT_EQUAL(0, meter.settings.row());
  // And asked for by where they are in the list, the first and the last are those two.
  TEST_ASSERT_EQUAL_STRING("Film", settingRow(meter, 0).name.c_str());
  TEST_ASSERT_EQUAL_STRING("Diagnostics", settingRow(meter, settingCount() - 1).name.c_str());
}

// The last row, "Diagnostics", has no value of its own, and a click on it
// opens the diagnostics screen (docs/spec-v1.md, "Screen and controls"). What
// the knob does there is that screen's to say (test/test_diagnostics): a click
// and a turn leave the meter on that screen, whichever of its pages shows, and
// change nothing of the selected camera's. A new meter is at f/8, with the
// knob on it. The settings button is the way back, one level as everywhere: to
// the list of settings, on that row.
void test_the_diagnostics_row_opens_the_diagnostics_screen_which_only_the_settings_button_leaves(
    void) {
  Meter meter = meterOnRow("Diagnostics");
  TEST_ASSERT_EQUAL_STRING("", highlightedRow(meter).value.c_str());
  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::Diagnostics);

  click(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::Diagnostics);
  turn(meter, 3);
  turn(meter, -1);
  TEST_ASSERT_TRUE(where(meter) == Where::Diagnostics);

  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::SettingsList);
  TEST_ASSERT_EQUAL_STRING("Diagnostics", highlightedRow(meter).name.c_str());
  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(where(meter) == Where::MainScreen);
  TEST_ASSERT_EQUAL_STRING("f/8", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleLeft);
}

// How long the meter waits, untouched, before it sleeps (docs/spec-v1.md,
// "Power and memory"): 60 seconds, and 5 minutes, which is 300 seconds, in the
// two places where it is being checked against something else: with
// calibration open, and on the diagnostics screen. Nowhere else: not with the
// knob only on either row, and not with another row open.
void test_the_meter_waits_5_minutes_with_calibration_open_and_on_the_diagnostics_screen(void) {
  Meter meter = newMeter();
  TEST_ASSERT_EQUAL(60, secondsBeforeSleep(meter));

  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  TEST_ASSERT_EQUAL(60, secondsBeforeSleep(meter));
  click(meter);
  TEST_ASSERT_EQUAL(300, secondsBeforeSleep(meter));
  click(meter);
  TEST_ASSERT_EQUAL(60, secondsBeforeSleep(meter));

  turnTo(meter, "Diagnostics");
  TEST_ASSERT_EQUAL(60, secondsBeforeSleep(meter));
  click(meter);
  TEST_ASSERT_EQUAL(300, secondsBeforeSleep(meter));
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL(60, secondsBeforeSleep(meter));

  turnTo(meter, "Fastest");
  click(meter);
  TEST_ASSERT_EQUAL(60, secondsBeforeSleep(meter));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_each_level_of_the_settings_is_reached_from_the_one_before_it);
  RUN_TEST(test_the_settings_button_goes_back_one_level_from_each_level);
  RUN_TEST(test_a_click_opens_only_the_rows_that_open);
  RUN_TEST(test_calibration_is_open_only_while_its_row_is);
  RUN_TEST(test_the_knob_goes_round_the_list_of_settings_in_as_many_clicks_as_it_has_rows);
  RUN_TEST(test_the_diagnostics_row_opens_the_diagnostics_screen_which_only_the_settings_button_leaves);
  RUN_TEST(test_the_meter_waits_5_minutes_with_calibration_open_and_on_the_diagnostics_screen);
  return UNITY_END();
}
