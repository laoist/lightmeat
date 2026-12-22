// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <string>

#include "driver_unity.h"
#include "run.h"

// Photographs, from the light on the sensor to the words on the screen, with
// everything set by the controls as a photographer sets it.
//
// Each expected value is worked by hand in the test's comment, from
//
//   t = N x N / 2^EV x 100 / ISO x 2^compensation
//
// with the f-number as it is marked, which is how the meter takes it
// (lib/exposure/exposure.cpp). The sensor has 2^EV / 38.01 lux in a scene
// of that EV, behind the 30 degree tube (test_exposure works the sum).
// Shutter speeds are a stop apart, so 1/500 is really 1/512, and 1/15 is 1/16.

void setUp(void) {}
void tearDown(void) {}

namespace {

// Changes a value on the main screen, which the knob comes back to the set
// value of a camera that is not locked: that takes four clicks in all.
void turnAfterClicks(RunDriver& run, int clicksOn, int clicks) {
  for (int i = 0; i < clicksOn; i++) click(run);
  turn(run, clicks);
  for (int i = clicksOn; i < 4; i++) click(run);
}
void compensateBy(RunDriver& run, int thirds) { turnAfterClicks(run, 1, thirds); }
void rateBy(RunDriver& run, int thirds) { turnAfterClicks(run, 3, thirds); }

// Opens a row of the settings, turns it and goes back to the main screen.
void turnRow(RunDriver& run, const std::string& row, int clicks) {
  pressSettingsButton(run);
  turnTo(run, row);
  click(run);
  turn(run, clicks);
  pressSettingsButton(run);
  pressSettingsButton(run);
}

// Takes a reading, in any light, and answers the result with its leftover and
// its mark, if it has them: "1/500 -4.0", "9.3s R".
std::string resultIn(RunDriver& run, float lux) {
  run.parts.lux = lux;
  pressReadingButton(run);
  holdFor(run, kUntouched, kDimReadingMs);
  const ScreenText& shown = run.parts.shown;
  std::string result = shown.large;
  for (const std::string& piece : {shown.leftover, shown.resultMark}) {
    if (!piece.empty()) result += " " + piece;
  }
  return result;
}

// A new meter, switched on, with its main screen showing: f/8, Acros II at ISO 100.
struct Photograph {
  FakeParts parts;
  RunDriver run{parts};
  Photograph() {
    run.start(Woke::PowerSwitch);
    holdFor(run, kUntouched, 1100);
  }
};

const float kSun = 862.0f;         // EV 15: 32768 / 38.01
const float kSunOnSnow = 1724.2f;  // EV 16: 65536 / 38.01
const float kOvercast = 107.76f;   // EV 12: 4096 / 38.01

}  // namespace

// Sunny 16: at f/16 the time is one over the ISO. 256 / 32768 x 100 / 400 = 1/512.
void test_tri_x_at_f16_in_full_sun_is_a_five_hundredth(void) {
  Photograph photo;
  load(photo.run, "Tri-X 400");
  turn(photo.run, 6);
  TEST_ASSERT_EQUAL_STRING("f/16", photo.parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1/500", resultIn(photo.run, kSun).c_str());
}

// A hand-held portrait by a lamp, EV 6, 1.684 lux, on HP5+ pushed two stops to
// 1600: 7.84 / 64 x 100 / 1600 = 1/131.
void test_hp5_pushed_to_1600_by_lamplight(void) {
  Photograph photo;
  load(photo.run, "HP5+");
  rateBy(photo.run, 6);
  TEST_ASSERT_EQUAL_STRING("1600", photo.parts.shown.topRight.c_str());
  turn(photo.run, -9);
  TEST_ASSERT_EQUAL_STRING("f/2.8", photo.parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1/125", resultIn(photo.run, 1.684f).c_str());
}

// A room by its window, EV 5, 0.8419 lux: 7.84 / 32 x 100 / 400 = 1/16.
void test_portra_400_in_a_room_by_its_window(void) {
  Photograph photo;
  load(photo.run, "Portra 400");
  turn(photo.run, -9);
  TEST_ASSERT_EQUAL_STRING("1/15", resultIn(photo.run, 0.8419f).c_str());
}

// Sun on snow, at f/5.6, in a camera whose shutter stops at 1/500: the light
// asks for 31.4 / 65536 x 100 / 400 = 1/8359, four stops faster.
void test_a_shutter_that_stops_at_a_five_hundredth_in_sun_on_snow(void) {
  Photograph photo;
  load(photo.run, "Tri-X 400");
  turnRow(photo.run, "Fastest", 4);
  turn(photo.run, -3);
  TEST_ASSERT_EQUAL_STRING("f/5.6", photo.parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("1/500 -4.0", resultIn(photo.run, kSunOnSnow).c_str());
}

// A waterfall under cloud with a ten-stop filter, at f/11: 121 / 4096 of a
// second, and 1024 times that is 30.25 seconds. Fuji corrects Acros II from 120 seconds.
void test_a_waterfall_through_a_ten_stop_filter(void) {
  Photograph photo;
  compensateBy(photo.run, 30);
  turn(photo.run, 3);
  TEST_ASSERT_EQUAL_STRING("f/11", photo.parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+10.0", photo.parts.shown.middleRight.c_str());
  TEST_ASSERT_EQUAL_STRING("30s", resultIn(photo.run, kOvercast).c_str());
}

// The same water with a minute chosen, and the aperture wanted for it:
// N x N = 60 x 4096 / 1024 = 240, which is f/15.5, and f/16 is a tenth of a
// stop from it. 1/125 to a minute is thirteen clicks.
void test_the_aperture_for_a_minute_through_the_same_filter(void) {
  Photograph photo;
  compensateBy(photo.run, 30);
  pressSettingsButton(photo.run);
  turnTo(photo.run, "Set");
  click(photo.run);
  pressSettingsButton(photo.run);
  turn(photo.run, 13);
  TEST_ASSERT_EQUAL_STRING("60s", photo.parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("f/16", resultIn(photo.run, kOvercast).c_str());
}

// A pinhole camera of f/300, locked, with HP5+ under cloud: 90000 / 4096 x
// 100 / 400 = 5.493 seconds. Ilford's exponent for HP5+ is 1.31, from one
// second: 5.493^1.31 = e^(1.31 x 1.7035) = e^2.2316 = 9.31. From f/8 a click
// goes to f/32, and 268 more to f/300.
void test_a_pinhole_camera_under_cloud(void) {
  Photograph photo;
  load(photo.run, "HP5+");
  turnRow(photo.run, "Aperture", 269);
  flipTheLock(photo.run);
  TEST_ASSERT_EQUAL_STRING("f/300", photo.parts.shown.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("9.3s R", resultIn(photo.run, kOvercast).c_str());
}

// A street at night on Ektar 100, EV 3, 0.2105 lux: 64 / 8 = 8 seconds. Kodak
// gives no figure for it past a second, so the time is marked as too short.
void test_a_street_at_night_on_a_film_with_no_long_figures(void) {
  Photograph photo;
  load(photo.run, "Ektar 100");
  TEST_ASSERT_EQUAL_STRING("8.0s +?", resultIn(photo.run, 0.2105f).c_str());
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_tri_x_at_f16_in_full_sun_is_a_five_hundredth);
  RUN_TEST(test_hp5_pushed_to_1600_by_lamplight);
  RUN_TEST(test_portra_400_in_a_room_by_its_window);
  RUN_TEST(test_a_shutter_that_stops_at_a_five_hundredth_in_sun_on_snow);
  RUN_TEST(test_a_waterfall_through_a_ten_stop_filter);
  RUN_TEST(test_the_aperture_for_a_minute_through_the_same_filter);
  RUN_TEST(test_a_pinhole_camera_under_cloud);
  RUN_TEST(test_a_street_at_night_on_a_film_with_no_long_figures);
  return UNITY_END();
}
