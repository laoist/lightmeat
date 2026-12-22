// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

#include "display.h"
#include "driver_unity.h"
#include "meter.h"
#include "screen.h"

// The drawing is done into the real screen library's buffer, with no screen
// attached, so these tests see the same 128 x 64 dots the meter will show.

namespace {

u8g2_t display;

uint8_t noHardware(u8x8_t*, uint8_t, uint8_t, void*) { return 1; }

bool lit(int x, int y) { return (u8g2_GetBufferPtr(&display)[(y / 8) * 128 + x] >> (y % 8)) & 1; }

int litDots() {
  int count = 0;
  for (int y = 0; y < 64; y++) {
    for (int x = 0; x < 128; x++) count += lit(x, y);
  }
  return count;
}

int litInColumn(int x) {
  int count = 0;
  for (int y = 0; y < 64; y++) count += lit(x, y);
  return count;
}

int litAtLeftEdge() { return litInColumn(0); }

// Prints the screen, two rows of dots to a line of text. Run the test program
// with LIGHTMEAT_SHOW set to see it.
void show(const char* title) {
  if (!std::getenv("LIGHTMEAT_SHOW")) return;
  std::printf("\n%s\n+%.*s+\n", title, 128, "--------------------------------------------------------------------------------------------------------------------------------");
  for (int y = 0; y < 64; y += 2) {
    std::printf("|");
    for (int x = 0; x < 128; x++) {
      bool top = lit(x, y), bottom = lit(x, y + 1);
      std::printf("%s", top && bottom ? "█" : top ? "▀" : bottom ? "▄" : " ");
    }
    std::printf("|\n");
  }
}

ScreenText mainScreen() {
  ScreenText text{};
  text.topLeft = "1 HP5+";
  text.topRight = "400";
  text.middleLeft = "f/256";
  text.middleRight = "+1.3";
  text.large = "2m 14s";
  text.resultMark = "R";
  text.highlighted = Piece::MiddleLeft;
  return text;
}

}  // namespace

void setUp(void) {}
void tearDown(void) {}

void test_the_screen_text_is_drawn_and_the_highlighted_piece_sits_on_a_lit_block(void) {
  ScreenText text = mainScreen();
  TEST_ASSERT_TRUE(drawScreen(&display, text));
  show("main screen");
  TEST_ASSERT_GREATER_THAN(300, litDots());

  // A highlighted piece is dark text on a lit block. Text keeps a dot from the
  // edge of the screen and the block fills it, so the left edge is lit beside
  // a highlighted piece at the left, and not when the highlight is at the right.
  TEST_ASSERT_GREATER_THAN(0, litAtLeftEdge());
  text.highlighted = Piece::MiddleRight;
  drawScreen(&display, text);
  show("compensation highlighted");
  TEST_ASSERT_EQUAL(0, litAtLeftEdge());
}

// Camera 4 with each film in turn, rated at ISO 6400, with the knob on the ISO.
void test_every_film_fits_the_top_line_at_the_longest_rated_iso(void) {
  LoadedFilm film;
  do {
    Meter meter = newMeter();
    meter.selectedCamera = 3;
    meter.cameras[3].load(film, meter.customFilms);
    meter.cameras[3].turnRatedIso(100);  // as far as its scale goes, which is 6400
    meter.field = Field::RatedIso;

    ScreenText text = screenText(meter);
    TEST_ASSERT_EQUAL_STRING("6400", text.topRight.c_str());
    bool fits = drawScreen(&display, text);
    if (text.topLeft == "4 Fomapan 400") show("longest film name");
    TEST_ASSERT_TRUE_MESSAGE(fits, text.topLeft.c_str());
    film = turnFilm(film, 1);
  } while (film != LoadedFilm());
}

// The battery mark, which a low battery puts in the rated ISO's place at its
// turn (docs/spec-v1.md, "Screen and controls"): a small battery on its side
// with one bar left in it, 13 dots by 9. Its dots are the ones picked from
// the prototype's drawings (issue #67), a character to a dot below.
//
// It stands where the rated ISO does: on the top line, whose letters stand on
// row 10, so its 9 rows are 1 to 9, as a capital's are; and a dot in from the
// right edge, as text is, so its 13 columns are 114 to 126. The ISO is not
// drawn under it. It is drawn here beside the longest top left there is,
// camera 4 with Fomapan 400, whose 13 characters of 7 dots end at column 91:
// from there to the right edge, down to the middle line's tallest letters,
// nothing is lit but the battery mark.
//
// It takes its 13 dots and a dot each side, 15, and keeps the 4 dots between
// two pieces of a line that text keeps. So the top left may be 15 characters
// beside it, 15 x 7 + 2 + 4 + 15 = 126 of the screen's 128, and not 16, which
// is 133.
void test_the_battery_mark_is_drawn_in_the_rated_isos_place_and_fits_beside_the_longest_film(void) {
  const char* const kBatteryMark[] = {
      "###########..",
      "#.........#..",
      "#.##......###",
      "#.##......###",
      "#.##......###",
      "#.##......###",
      "#.##......###",
      "#.........#..",
      "###########..",
  };
  Meter meter = newMeter();
  meter.selectedCamera = 3;
  load(meter, "Fomapan 400");
  meter.cameras[3].turnRatedIso(100);  // as far as its scale goes, which is 6400
  meter.battery.see(3400);             // under 3.50 V: low
  ScreenText text = screenText(meter, true);
  TEST_ASSERT_EQUAL_STRING("4 Fomapan 400", text.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("6400", text.topRight.c_str());
  TEST_ASSERT_TRUE(text.batteryMark);
  bool fits = drawScreen(&display, text);
  show("the battery mark, beside the longest film");
  TEST_ASSERT_TRUE(fits);
  for (int y = 0; y < 13; y++) {
    for (int x = 92; x < 128; x++) {
      bool inBatteryMark = y >= 1 && y <= 9 && x >= 114 && x <= 126;
      bool wanted = inBatteryMark && kBatteryMark[y - 1][x - 114] == '#';
      char where[32];
      std::snprintf(where, sizeof where, "column %d, row %d", x, y);
      TEST_ASSERT_EQUAL_MESSAGE(wanted, lit(x, y), where);
    }
  }

  text = ScreenText{};
  text.batteryLow = text.batteryMark = true;
  text.highlighted = Piece::MiddleLeft;
  text.topLeft = "15 characters..";
  TEST_ASSERT_TRUE(drawScreen(&display, text));
  text.topLeft = "16 characters...";
  TEST_ASSERT_FALSE(drawScreen(&display, text));
}

// "Store failed" and "Cal not read" are each drawn just as a camera and film of
// those words would be, and the film they stand in for is not drawn under them.
// Each fits beside the longest rated ISO and beside the battery mark, which can
// show with it.
void test_each_warning_in_the_films_place_fits_beside_the_iso_and_the_battery_mark(void) {
  const struct {
    const char* words;
    bool ScreenText::* shows;
  } warnings[] = {
      {"Store failed", &ScreenText::storeFailedShows    },
      {"Cal not read", &ScreenText::calibrationLostShows},
  };
  for (const auto& warning : warnings) {
    for (bool batteryMark : {false, true}) {
      ScreenText text{};
      text.highlighted = Piece::MiddleLeft;
      text.topRight = "6400";
      text.batteryLow = text.batteryMark = batteryMark;
      text.topLeft = warning.words;
      TEST_ASSERT_TRUE(drawScreen(&display, text));
      std::vector<bool> wanted;
      for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 128; x++) wanted.push_back(lit(x, y));
      }

      text.topLeft = "4 Fomapan 400";
      text.*warning.shows = true;
      bool fits = drawScreen(&display, text);
      show(warning.words);
      TEST_ASSERT_TRUE(fits);
      for (int y = 0; y < 64; y++) {
        for (int x = 0; x < 128; x++) TEST_ASSERT_EQUAL(wanted[y * 128 + x], lit(x, y));
      }
    }
  }
}

// Every piece keeps one size, so the longest thing each can say has to fit.
void test_the_longest_text_in_each_place_fits(void) {
  ScreenText text{};
  text.topLeft = "4 Fomapan 400";
  text.topRight = "6400";
  text.middleLeft = "f/1024";
  text.middleRight = "+19.7";
  text.highlighted = Piece::MiddleRight;

  // Shutter speeds and apertures can carry a leftover; long times cannot. The
  // mark beside each is the doubt mark, "R?", and then the shortfall mark,
  // "+?": the two widest of the three marks, each two characters of the small
  // text, which gives every character the same 7 dots.
  const char* const widestMarks[] = {"R?", "+?"};
  const char* const settings[] = {"1/8000", "f/1024", "1/125", "f/5.6"};
  const char* const times[] = {"23h 59m", "59m 59s", "too long", "too dark"};
  for (const char* mark : widestMarks) {
    text.resultMark = mark;
    for (const char* setting : settings) {
      text.large = setting;
      text.leftover = "-12.7";
      bool fits = drawScreen(&display, text);
      show(setting);
      TEST_ASSERT_TRUE_MESSAGE(fits, (std::string(setting) + " beside " + mark).c_str());
    }
    for (const char* time : times) {
      text.large = time;
      text.leftover = "";
      bool fits = drawScreen(&display, text);
      show(time);
      TEST_ASSERT_TRUE_MESSAGE(fits, (std::string(time) + " beside " + mark).c_str());
    }
  }

  // What stands in a result's place when a reading gave no light, as the
  // screen code words each (lib/meter/screen). "too dark" is above, beside a
  // mark. The other three are wider: "too bright" is 114 dots across, as the
  // screen library measures it, "unsteady" 111 and "no sensor" 115, and such
  // a mark's 16 dots and the gap of 4 would not fit beside them in the
  // screen's 128. None of the four ever has a leftover or a mark: there is no
  // result for either to belong to, and test_meter holds the screen to that.
  // So they are drawn as they are shown, alone on their line.
  for (Reading::Kind kind :
       {Reading::Kind::TooBright, Reading::Kind::Unsteady, Reading::Kind::NoAnswer}) {
    text.large = noLightWords(kind);
    text.leftover = text.resultMark = "";
    bool fits = drawScreen(&display, text);
    show(text.large.c_str());
    TEST_ASSERT_TRUE_MESSAGE(fits, text.large.c_str());
  }
}

// And each as the meter itself shows it, after a reading that ended that
// way, with the widest film and rated ISO above it and compensation at its
// longest: camera 4 with Fomapan 400 at ISO 6400, and +19.7.
void test_the_main_screen_fits_whatever_became_of_the_reading(void) {
  Meter meter = newMeter();
  meter.selectedCamera = 3;
  load(meter, "Fomapan 400");
  meter.cameras[3].turnRatedIso(100);
  meter.cameras[3].turnCompensation(100);
  const struct {
    Reading reading;
    const char* words;
  } each[] = {
      {Reading::tooDark(),   "too dark"  },
      {Reading::tooBright(), "too bright"},
      {Reading::unsteady(),  "unsteady"  },
  };
  for (const auto& one : each) {
    takeReading(meter, one.reading);
    ScreenText text = screenText(meter);
    TEST_ASSERT_EQUAL_STRING(one.words, text.large.c_str());
    bool fits = drawScreen(&display, text);
    show(one.words);
    TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
  }
}

// Every row of the settings, with each film loaded in turn, and the knob on
// each row in turn so that every row is drawn in each of its places.
void test_every_row_of_the_settings_fits_for_every_film(void) {
  LoadedFilm film;
  do {
    Meter meter = newMeter();
    meter.cameras[0].load(film, meter.customFilms);
    pressSettingsButton(meter);
    do {
      ScreenText text = screenText(meter);
      bool fits = drawScreen(&display, text);
      if (text.rows[0].value == "Fomapan 400" && text.highlightedRow == 0) show("settings");
      TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
      turn(meter, 1);
    } while (meter.settings.row() != 0);
    film = turnFilm(film, 1);
  } while (film != LoadedFilm());
}

// The calibration lock's row at each thing it can say. A new meter's, which
// the test above draws, says "--". On a meter that has a calibration it says
// "on", and "off" after a click on it. Each is drawn with the knob on the row
// before it, on it and on the row after it, so that it is drawn in each of
// its places, last, in the middle and first, beside the calibration at its
// longest figure.
void test_the_calibration_locks_row_fits_at_each_thing_it_says(void) {
  const struct {
    const char* knobOn;
    int locksPlace;  // which of the screen's three rows the lock's is, from 0
  } kEachPlace[] = {
      {"Sleep",     2},
      {"Cal lock",  1},
      {"Calibrate", 0},
  };
  Meter meter = calibratedMeter(-5.0f);
  pressSettingsButton(meter);
  for (const char* value : {"on", "off"}) {
    for (const auto& place : kEachPlace) {
      turnTo(meter, place.knobOn);
      ScreenText text = screenText(meter);
      bool fits = drawScreen(&display, text);
      show(value);
      TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
      TEST_ASSERT_EQUAL_STRING("Cal lock", text.rows[place.locksPlace].name.c_str());
      TEST_ASSERT_EQUAL_STRING(value, text.rows[place.locksPlace].value.c_str());
    }
    turnTo(meter, "Cal lock");
    click(meter);
  }
}

// A camera's fastest speed at each speed it can have: the shutter speeds from
// 1/8000 s to 1 s, a stop apart (docs/spec-v1.md, "Cameras"). Its row is open,
// as it is while it is turned.
void test_the_fastest_row_fits_at_every_shutter_speed(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Fastest");
  click(meter);
  const char* const speeds[] = {"1/8000", "1/4000", "1/2000", "1/1000", "1/500", "1/250", "1/125",
                                "1/60",   "1/30",   "1/15",   "1/8",    "1/4",   "1/2",   "1s"};
  for (const char* speed : speeds) {
    ScreenText text = screenText(meter);
    TEST_ASSERT_EQUAL_STRING("Fastest", text.rows[text.highlightedRow].name.c_str());
    TEST_ASSERT_EQUAL_STRING(speed, text.rows[text.highlightedRow].value.c_str());
    bool fits = drawScreen(&display, text);
    if (text.rows[text.highlightedRow].value == "1/8000") show("the fastest speed, open");
    TEST_ASSERT_TRUE_MESSAGE(fits, speed);
    turn(meter, 1);
  }
}

// A camera's exact aperture at the longest it can be, f/1024: four digits,
// and the small text gives every digit the same width. In its row of the
// settings the first click from a new meter's f/8 is f/32, so 993 clicks
// reach f/1024: 1 + (1024 - 32). The row is drawn open, as it is while
// it is turned, and closed. Then the main screen, where the same number is
// the set value, beside the longest compensation: 60 thirds on from none is
// +20.0 (docs/spec-v1.md, "Film and reciprocity"). And the row once more with
// the time set, when it has no aperture to show.
void test_the_longest_exact_aperture_fits_its_row_and_where_the_set_value_is_drawn(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Aperture");
  click(meter);
  turn(meter, 993);
  ScreenText text = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Aperture", text.rows[text.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("f/1024", text.rows[text.highlightedRow].value.c_str());
  TEST_ASSERT_TRUE(text.highlighted == Piece::RowValue);
  bool fits = drawScreen(&display, text);
  show("the exact aperture, open");
  TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
  click(meter);
  text = screenText(meter);
  TEST_ASSERT_TRUE_MESSAGE(drawScreen(&display, text), screenWords(text).c_str());

  pressSettingsButton(meter);
  click(meter);
  turn(meter, 60);
  text = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("f/1024", text.middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("+20.0", text.middleRight.c_str());
  fits = drawScreen(&display, text);
  show("the exact aperture as the set value");
  TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());

  pressSettingsButton(meter);
  turnTo(meter, "Set");
  click(meter);  // which value is set: the time
  turnTo(meter, "Aperture");
  text = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Aperture", text.rows[text.highlightedRow].name.c_str());
  TEST_ASSERT_EQUAL_STRING("--", text.rows[text.highlightedRow].value.c_str());
  fits = drawScreen(&display, text);
  show("the Aperture row with the time set");
  TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
}

// A set time past 60 s, at each of the ten it can be (docs/spec-v1.md,
// "Cameras"), where the set value is drawn, beside the longest compensation:
// 60 thirds on from none is +20.0. Three clicks take the knob on from
// compensation, past the camera and the rated ISO, to the set value again, and
// thirteen turns from a new camera's 1/125 reach 60 s.
void test_every_set_time_past_60_seconds_fits_where_the_set_value_is_drawn(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Set");
  click(meter);  // which value is set: the time
  pressSettingsButton(meter);
  click(meter);
  turn(meter, 60);
  for (int i = 0; i < 3; i++) click(meter);
  turn(meter, 13);
  TEST_ASSERT_EQUAL_STRING("60s", screenText(meter).middleLeft.c_str());

  const char* const past60Seconds[] = {"2m", "4m", "8m", "15m", "30m",
                                       "1h", "2h", "4h", "8h",  "16h"};
  for (const char* time : past60Seconds) {
    turn(meter, 1);
    ScreenText text = screenText(meter);
    TEST_ASSERT_EQUAL_STRING(time, text.middleLeft.c_str());
    TEST_ASSERT_EQUAL_STRING("+20.0", text.middleRight.c_str());
    TEST_ASSERT_TRUE(text.highlighted == Piece::MiddleLeft);
    bool fits = drawScreen(&display, text);
    show(time);
    TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
  }
}

// The list of films, with the knob on each film in turn. The custom films
// have the longest box speed there is, ISO 6400.
//
// Each film's place in the list shows beside the list's name, so by the end
// every place there is has been drawn there, the widest too: the last film's,
// which is as far through the list as the list is long. The list is walked
// and not counted, so this follows it as films are added.
void test_every_row_of_the_film_list_and_every_place_in_it_fits(void) {
  Meter meter = newMeter();
  for (Film& custom : meter.customFilms) custom.boxSpeed = 6400.0f;
  pressSettingsButton(meter);
  click(meter);
  do {
    ScreenText text = screenText(meter);
    bool fits = drawScreen(&display, text);
    if (text.rows[text.highlightedRow].name == "Fomapan 400") show("film list");
    if (text.rows[text.highlightedRow].name == "Custom 4") show("the last film's place");
    TEST_ASSERT_FALSE_MESSAGE(text.topRight.empty(), screenWords(text).c_str());
    TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
    turn(meter, 1);
  } while (meter.settings.film() != LoadedFilm());
}

// The top line of a list: its name at the left, and at the right a reading
// being taken, the missing sensor, or, with calibration open, the longest EV
// there could be.
void test_the_longest_top_line_of_a_list_fits(void) {
  ScreenText text{};
  text.topLeft = "Settings";
  text.rows[0] = {"Sleep", "after 60s"};
  text.rows[1] = {"Calibrate", "-5.0"};
  text.rows[2] = {"Firmware", "1234abc+"};
  text.highlighted = Piece::RowValue;
  text.highlightedRow = 1;
  const char* const longest[] = {"no sensor", "...", "EV -12.3"};
  for (const char* topRight : longest) {
    text.topRight = topRight;
    bool fits = drawScreen(&display, text);
    show(topRight);
    TEST_ASSERT_TRUE_MESSAGE(fits, topRight);
  }
}

// A highlighted row is dark text on a block lit from one edge of the screen
// to the other. Text keeps a dot from each edge, so nothing else lights them.
// Once the row is open only its value is on a lit block, at the right.
void test_a_highlighted_row_is_lit_from_edge_to_edge_and_an_open_row_only_at_its_value(void) {
  Meter meter = newMeter();
  pressSettingsButton(meter);
  turnTo(meter, "Calibrate");
  drawScreen(&display, screenText(meter));
  show("a highlighted row");
  TEST_ASSERT_GREATER_THAN(0, litInColumn(0));
  TEST_ASSERT_EQUAL(litInColumn(0), litInColumn(127));
  TEST_ASSERT_EQUAL(litInColumn(0), litInColumn(64));  // between the name and the value too

  click(meter);
  drawScreen(&display, screenText(meter));
  show("an open row");
  TEST_ASSERT_EQUAL(0, litInColumn(0));
  TEST_ASSERT_GREATER_THAN(0, litInColumn(127));
}

void test_the_waiting_screens_fit(void) {
  Meter meter = newMeter();
  TEST_ASSERT_TRUE(drawScreen(&display, waitingText(meter, true)));
  TEST_ASSERT_TRUE(drawScreen(&display, waitingText(meter, false)));
  show("no sensor");

  pressSettingsButton(meter);  // the settings, and then the list of films
  TEST_ASSERT_TRUE(drawScreen(&display, waitingText(meter, false)));
  show("no sensor, in the settings");
  click(meter);
  TEST_ASSERT_TRUE(drawScreen(&display, waitingText(meter, false)));

  // The list of custom films, and then each custom film's numbers, one after
  // another: "no sensor" goes beside the name at the top there too.
  pressSettingsButton(meter);
  turnTo(meter, "Custom films");
  click(meter);
  TEST_ASSERT_TRUE_MESSAGE(drawScreen(&display, waitingText(meter, false)),
                           screenWords(waitingText(meter, false)).c_str());
  show("no sensor, in the list of custom films");
  for (int slot = 0; slot < kCustomFilmCount; slot++) {
    click(meter);
    TEST_ASSERT_TRUE_MESSAGE(drawScreen(&display, waitingText(meter, false)),
                             screenWords(waitingText(meter, false)).c_str());
    if (slot == 0) show("no sensor, in a custom film's numbers");
    pressSettingsButton(meter);
    turn(meter, 1);
  }
}

// The custom films: the list of them, with the knob on each in turn, and each
// one's numbers, with the knob on each number in turn. They are given the
// longest numbers they can hold: ISO 6400, a threshold of 120 s and an
// exponent of 2.00 (docs/spec-v1.md, "Film and reciprocity").
void test_the_list_of_custom_films_and_each_ones_numbers_fit(void) {
  Meter meter = newMeter();
  for (Film& custom : meter.customFilms) {
    custom.boxSpeed = 6400.0f;
    custom.reciprocity = {120.0f, 2.0f};
  }
  pressSettingsButton(meter);
  turnTo(meter, "Custom films");
  click(meter);
  for (int slot = 0; slot < kCustomFilmCount; slot++) {
    ScreenText text = screenText(meter);
    bool fits = drawScreen(&display, text);
    if (slot == 0) show("the list of custom films");
    TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
    TEST_ASSERT_EQUAL_STRING("6400", text.rows[text.highlightedRow].value.c_str());

    click(meter);  // its numbers
    for (int number = 0; number < kCustomNumberCount; number++) {
      text = screenText(meter);
      fits = drawScreen(&display, text);
      if (slot == 3 && number == 1) show("a custom film's numbers");
      TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
      TEST_ASSERT_EQUAL(number, text.highlightedRow);
      TEST_ASSERT_EQUAL_STRING("120s", text.rows[1].value.c_str());
      click(meter);
    }
    pressSettingsButton(meter);  // back to the list
    turn(meter, 1);
  }
}

// The diagnostics screen, with each of its four lines at the longest it can
// be (docs/spec-v1.md, "Screen and controls"). Every control is closed, and
// the knob has been turned back as many clicks as are counted, 99. The last
// line says each of the five things that can have woken the meter, and what
// takes their place when the meter's last store failed.
//
// The top line says each thing it can. Its longest is the most light that is
// read, the only one of six digits, beside an EV: 100 000 lux (test_sensor) is
// 2^16.61 lux, and a lux is EV 5.25, so with the most calibration, +5, it is
// EV 26.9. The least light that is not too dark is 0.063 lux (test_sensor):
// 0.07 lux is 2^-3.84 lux, which with the least calibration, -5, is EV -3.6.
// 12 counts at the most sensitive setting are 0.05 lux, which is too dark. A
// full sensor and an unsteady light have "--" for the lux, beside their
// words: "too bright" is the longest of them.
//
// Nothing on it is highlighted, so no column is lit from the top of a row to
// its bottom, as the edges are beside a highlighted row.
void test_the_diagnostics_screen_fits_at_its_longest_and_nothing_on_it_is_highlighted(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  ControlStates everyControl = kAllClosed;
  everyControl.settingsButton = true;
  meter.diagnostics.seeControls(everyControl);
  turn(meter, -250);
  ScreenText text = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Read *", text.rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Settings *", text.rows[0].value.c_str());
  TEST_ASSERT_EQUAL_STRING("Push * A * B *", text.rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("-99", text.rows[1].value.c_str());

  for (Woke woke : {Woke::PowerUp, Woke::PowerSwitch, Woke::ReadingButton, Woke::OtherControl,
                    Woke::Timer}) {
    meter.diagnostics.wokenBy(woke);
    text = screenText(meter);
    TEST_ASSERT_TRUE_MESSAGE(drawScreen(&display, text), screenWords(text).c_str());
  }
  // In that line's place, a meter whose last store failed says so.
  meter.diagnostics.seeStore(false);
  text = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("Store failed", rowWords(text.rows[2]).c_str());
  TEST_ASSERT_TRUE_MESSAGE(drawScreen(&display, text), screenWords(text).c_str());
  meter.diagnostics.seeStore(true);
  text = screenText(meter);
  drawScreen(&display, text);
  show("the diagnostics screen, before its first reading");
  TEST_ASSERT_EQUAL(0, litInColumn(0));
  TEST_ASSERT_EQUAL(0, litInColumn(127));

  meter.calibration = Calibration::restored(5.0f);
  meter.diagnostics.seeLight(figuresOf(100000.0f), 0);
  text = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("100000 lux", text.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 26.9", text.topRight.c_str());
  bool fits = drawScreen(&display, text);
  show("the diagnostics screen, at its longest");
  TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());

  meter.calibration = Calibration::restored(-5.0f);
  meter.diagnostics.seeLight(figuresOf(0.07f), 0);
  text = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("0.07 lux", text.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV -3.6", text.topRight.c_str());
  TEST_ASSERT_TRUE_MESSAGE(drawScreen(&display, text), screenWords(text).c_str());

  meter.diagnostics.seeLight({Reading::tooDark(), 12, kTwo800, 0}, 0);
  text = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("0.05 lux", text.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too dark", text.topRight.c_str());
  TEST_ASSERT_TRUE_MESSAGE(drawScreen(&display, text), screenWords(text).c_str());

  // A full sensor at the least sensitive setting, and an unsteady light's
  // last counts, 50 at gain 1/4 and 100 ms (test_sensor).
  const struct {
    SensorFigures figures;
    const char* words;
  } noLux[] = {
      {{Reading::tooBright(), 65535, kEighth25,   0}, "too bright"},
      {{Reading::unsteady(),     50, kQuarter100, 0}, "unsteady"  },
  };
  for (const auto& one : noLux) {
    meter.diagnostics.seeLight(one.figures, 0);
    text = screenText(meter);
    TEST_ASSERT_EQUAL_STRING("--", text.topLeft.c_str());
    TEST_ASSERT_EQUAL_STRING(one.words, text.topRight.c_str());
    fits = drawScreen(&display, text);
    show(one.words);
    TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
  }

  meter.diagnostics.seeNoSensor(0);
  text = screenText(meter);
  fits = drawScreen(&display, text);
  show("the diagnostics screen, with no sensor");
  TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
}

// The sensor's page of the diagnostics screen, with each of its lines at the
// longest it can be. The top line is the first page's, at its longest: the
// most light that is read, and with the most calibration EV 26.9 (worked
// above). The white channel counts the most its 16 bits hold, 65 535, and the
// other a count short of that, 65 534, since a full sensor is no light: full,
// it is drawn too, with "too bright" at the top. No sensitivity makes that
// light of those counts: each line is at its longest, and they are not one
// reading. The last
// line says how the sensor is read, with the sensitivity: by the rule, at
// each sensitivity a reading can end at, and held at each. Those are walked
// as lib/sensor lists them, so this follows the list. The longest are gains
// 1/8 and 1/4 at 100 ms, "x1/8 100ms", which with "Held at" or "By rule" fill
// the line's 17 characters.
//
// It fits before its first reading and with no sensor, too. Only the last
// line's value is highlighted, so the left edge is dark and the right is lit.
void test_the_sensors_page_of_the_diagnostics_screen_fits_at_its_longest(void) {
  Meter meter = newMeter();
  meter.calibration = Calibration::restored(5.0f);
  openDiagnostics(meter);
  click(meter);
  ScreenText text = screenText(meter);
  bool fits = drawScreen(&display, text);
  show("the sensor's page, before its first reading");
  TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());

  // By the rule, ended at each sensitivity.
  for (Sensitivity sensitivity : kReadingSensitivities) {
    meter.diagnostics.seeLight({lightOf(100000.0f), 65534, sensitivity, 65535}, 0);
    text = screenText(meter);
    TEST_ASSERT_EQUAL_STRING("By rule", text.rows[2].name.c_str());
    TEST_ASSERT_TRUE_MESSAGE(drawScreen(&display, text), screenWords(text).c_str());
  }

  // Held at each: a click on from the rule to the first, and on to each after.
  for (Sensitivity sensitivity : kReadingSensitivities) {
    turn(meter, 1);
    text = screenText(meter);
    TEST_ASSERT_EQUAL_STRING("Held at", text.rows[2].name.c_str());
    TEST_ASSERT_TRUE_MESSAGE(drawScreen(&display, text), screenWords(text).c_str());  // counts still to come
    meter.diagnostics.seeLight({lightOf(100000.0f), 65534, sensitivity, 65535}, 0);
    text = screenText(meter);
    fits = drawScreen(&display, text);
    if (text.rows[2].value == "x1/8 100ms") {
      show("the sensor's page, at its longest");
      TEST_ASSERT_EQUAL_STRING("100000 lux", text.topLeft.c_str());
      TEST_ASSERT_EQUAL_STRING("EV 26.9", text.topRight.c_str());
      TEST_ASSERT_EQUAL_STRING("65534", text.rows[0].value.c_str());
      TEST_ASSERT_EQUAL_STRING("65535", text.rows[1].value.c_str());
      TEST_ASSERT_EQUAL(0, litInColumn(0));
      TEST_ASSERT_GREATER_THAN(0, litInColumn(127));
    }
    TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());

    // Held there with the sensor full: its counts, and no lux of them.
    meter.diagnostics.seeLight({Reading::tooBright(), 65535, sensitivity, 65535}, 0);
    text = screenText(meter);
    fits = drawScreen(&display, text);
    if (text.rows[2].value == "x1/8 100ms") {
      show("the sensor's page, held with the sensor full");
      TEST_ASSERT_EQUAL_STRING("too bright", text.topRight.c_str());
      TEST_ASSERT_EQUAL_STRING("65535", text.rows[0].value.c_str());
    }
    TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
  }

  meter.diagnostics.seeNoSensor(0);
  text = screenText(meter);
  fits = drawScreen(&display, text);
  show("the sensor's page, with no sensor");
  TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
}

// The battery's page of the diagnostics screen, with each of its two lines at
// the longest it can be. The battery's is "Battery low" and a voltage under
// 10 V, such as "3.59 V", which fill the line's 17 characters. It is drawn for
// each thing the line can say: a battery before it is read, one that is not
// low, one that is, at 3.59 V, the most a low one reads, no battery, at
// 1.99 V, the most that is none, and a pin that could not be read, on a
// battery that was low. The most a voltage can be written as is what 16 bits
// of millivolts hold, 65.53 V, which is no battery's and fits all the same.
//
// The calibration's line, under it, is "Calibrate" and what that row of the
// settings shows: at its longest "not read", on a meter whose calibration was
// lost, "not set" on one with none, and otherwise a figure of four characters, from "-5.0" to "+5.0". Each
// thing the battery's line says is drawn over both. The top line is at its
// longest with the most calibration, as above: EV 26.9. With none, 2^16.61
// lux and 5.25 make EV 21.9, and with the least, 5 less, EV 16.9. Nothing is
// highlighted, so both edges are dark.
void test_the_batterys_page_of_the_diagnostics_screen_fits_at_its_longest(void) {
  const struct {
    std::optional<float> stops;
    const char* shown;
    const char* ev;
  } kEachCalibration[] = {
      { 5.0f,        "+5.0",     "EV 26.9"},
      {-5.0f,        "-5.0",     "EV 16.9"},
      {std::nullopt, "not set",  "EV 21.9"},
      {std::nullopt, "not read", "EV 21.9"},
  };
  for (const auto& calibration : kEachCalibration) {
    Meter meter = newMeter();
    if (calibration.stops) meter.calibration = Calibration::restored(*calibration.stops);
    if (std::string(calibration.shown) == "not read") meter.calibration = Calibration::lost();
    openDiagnostics(meter);
    click(meter);
    click(meter);
    meter.diagnostics.seeLight(figuresOf(100000.0f), 0);
    ScreenText text = screenText(meter);
    bool fits = drawScreen(&display, text);
    show("the battery's page, before the battery is read");
    TEST_ASSERT_EQUAL_STRING("...", text.rows[0].value.c_str());
    TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());

    const struct {
      std::optional<uint16_t> millivolts;
      const char* name;
      const char* value;
    } kEach[] = {
        {3870,         "Battery",     "3.87 V" },
        {3400,         "Battery low", "3.40 V" },
        {3590,         "Battery low", "3.59 V" },
        {std::nullopt, "Battery low", "--"     },
        {1990,         "No battery",  "1.99 V" },
        {65535,        "Battery",     "65.53 V"},
    };
    for (const auto& each : kEach) {
      meter.battery.see(each.millivolts);
      text = screenText(meter);
      fits = drawScreen(&display, text);
      show(each.name);
      TEST_ASSERT_EQUAL_STRING("100000 lux", text.topLeft.c_str());
      TEST_ASSERT_EQUAL_STRING(calibration.ev, text.topRight.c_str());
      TEST_ASSERT_EQUAL_STRING(each.name, text.rows[0].name.c_str());
      TEST_ASSERT_EQUAL_STRING(each.value, text.rows[0].value.c_str());
      TEST_ASSERT_EQUAL_STRING("Calibrate", text.rows[1].name.c_str());
      TEST_ASSERT_EQUAL_STRING(calibration.shown, text.rows[1].value.c_str());
      TEST_ASSERT_TRUE_MESSAGE(fits, screenWords(text).c_str());
      TEST_ASSERT_EQUAL(0, litInColumn(0));
      TEST_ASSERT_EQUAL(0, litInColumn(127));
    }
  }
}

// The switch-on picture: the mark in the top left corner, a dot in from the
// edge as text is, the firmware's commit small at the right of the top line,
// and the name large under the mark. The tests are built with the longest
// commit there can be, "1234abc+".
//
// The mark is 37 dots tall (tools/draw_mark.py prints it). Its slab is 66.1
// of its own units tall, from 15.9 down, and starts 11.4 from the left, so a
// unit is 0.56 of a dot and the bone's centre, at 64 and 46, is 29.4 dots
// across the mark and 16.9 down: in the dot 29 across and 16 down, counting
// from 0. The bone is cut out of the lit slab as a ring, from 3.4 dots out
// from its centre to 6.7: so that dot is lit, the dot 5 to its left is dark,
// and the dot 10 to its left is lit again.
void test_the_switch_on_picture_shows_the_mark_with_the_bone_cut_out_over_the_name(void) {
  ScreenText text = switchOnText();
  TEST_ASSERT_EQUAL_STRING("1234abc+", text.topRight.c_str());
  TEST_ASSERT_TRUE(drawScreen(&display, text));
  show("the switch-on picture");
  TEST_ASSERT_TRUE(lit(1 + 29, 16));
  TEST_ASSERT_FALSE(lit(1 + 24, 16));
  TEST_ASSERT_TRUE(lit(1 + 19, 16));

  // The name is under the mark, with two dark rows between: the large text's
  // tallest letters start 39 dots down. So with the name there are lit dots
  // from there down, and without it there are none from the mark down. The
  // commit is at the right, clear of the mark, which is 44 dots wide.
  auto litFromRow = [](int row) {
    int count = 0;
    for (int y = row; y < 64; y++) {
      for (int x = 0; x < 128; x++) count += lit(x, y);
    }
    return count;
  };
  TEST_ASSERT_EQUAL(litFromRow(39), litFromRow(37));
  TEST_ASSERT_GREATER_THAN(0, litFromRow(39));
  text.large = "";
  drawScreen(&display, text);
  TEST_ASSERT_EQUAL(0, litFromRow(37));
  for (int x = 1 + 44; x < 1 + 44 + 4; x++) TEST_ASSERT_EQUAL(0, litInColumn(x));
  TEST_ASSERT_GREATER_THAN(0, litInColumn(127 - 1));

  // A build that cannot tell its commit says so, and that fits too.
  text = switchOnText();
  text.topRight = "unknown";
  TEST_ASSERT_TRUE(drawScreen(&display, text));
  show("the switch-on picture, with no commit");
}

// A build made at a release shows its version where any other shows its
// commit (tools/commit.py), and the longest version there is room for,
// "v99.99.99", is a character longer than the longest commit, "1234abc+".
//
// The small text is 7 dots a character, a piece keeps a dot clear at each
// side, and two pieces that share a line keep 4 dots between them. So in its
// row of the settings "Firmware" takes 8 x 7 + 2 = 58 dots and the version
// 9 x 7 + 2 = 65: with the gap, 127 of the screen's 128. One character more
// is 134, which does not fit. Beside the mark, which takes 44 + 2 dots, the
// version has room to spare.
void test_the_longest_version_fits_its_row_and_the_switch_on_picture(void) {
  ScreenText text{};
  text.topLeft = "Settings";
  text.rows[2] = {"Firmware", "v99.99.99"};
  text.highlighted = Piece::Row;
  text.highlightedRow = 2;
  TEST_ASSERT_TRUE(drawScreen(&display, text));
  show("the longest version, in its row");
  text.rows[2].value = "v100.99.99";
  TEST_ASSERT_FALSE(drawScreen(&display, text));

  text = switchOnText();
  text.topRight = "v99.99.99";
  TEST_ASSERT_TRUE(drawScreen(&display, text));
  show("the switch-on picture, at a release");
}

int main(void) {
  u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
  UNITY_BEGIN();
  RUN_TEST(test_the_screen_text_is_drawn_and_the_highlighted_piece_sits_on_a_lit_block);
  RUN_TEST(test_every_film_fits_the_top_line_at_the_longest_rated_iso);
  RUN_TEST(test_the_battery_mark_is_drawn_in_the_rated_isos_place_and_fits_beside_the_longest_film);
  RUN_TEST(test_each_warning_in_the_films_place_fits_beside_the_iso_and_the_battery_mark);
  RUN_TEST(test_the_longest_text_in_each_place_fits);
  RUN_TEST(test_the_main_screen_fits_whatever_became_of_the_reading);
  RUN_TEST(test_every_row_of_the_settings_fits_for_every_film);
  RUN_TEST(test_the_calibration_locks_row_fits_at_each_thing_it_says);
  RUN_TEST(test_the_fastest_row_fits_at_every_shutter_speed);
  RUN_TEST(test_the_longest_exact_aperture_fits_its_row_and_where_the_set_value_is_drawn);
  RUN_TEST(test_every_set_time_past_60_seconds_fits_where_the_set_value_is_drawn);
  RUN_TEST(test_every_row_of_the_film_list_and_every_place_in_it_fits);
  RUN_TEST(test_the_longest_top_line_of_a_list_fits);
  RUN_TEST(test_a_highlighted_row_is_lit_from_edge_to_edge_and_an_open_row_only_at_its_value);
  RUN_TEST(test_the_waiting_screens_fit);
  RUN_TEST(test_the_list_of_custom_films_and_each_ones_numbers_fit);
  RUN_TEST(test_the_diagnostics_screen_fits_at_its_longest_and_nothing_on_it_is_highlighted);
  RUN_TEST(test_the_sensors_page_of_the_diagnostics_screen_fits_at_its_longest);
  RUN_TEST(test_the_batterys_page_of_the_diagnostics_screen_fits_at_its_longest);
  RUN_TEST(test_the_switch_on_picture_shows_the_mark_with_the_bone_cut_out_over_the_name);
  RUN_TEST(test_the_longest_version_fits_its_row_and_the_switch_on_picture);
  return UNITY_END();
}
