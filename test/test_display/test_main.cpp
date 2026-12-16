#include <unity.h>

#include <cstdio>
#include <cstdlib>

#include "display.h"
#include "meter.h"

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

int litAtLeftEdge() {
  int count = 0;
  for (int y = 0; y < 64; y++) count += lit(0, y);
  return count;
}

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
  text.reciprocityMark = "R";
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
    meter.cameras[3].film = film;
    meter.cameras[3].camera.ratedIso = 6400.0f;
    meter.field = Field::RatedIso;

    ScreenText text = screenText(meter);
    bool fits = drawScreen(&display, text);
    if (text.topLeft == "4 Fomapan 400") show("longest film name");
    TEST_ASSERT_TRUE_MESSAGE(fits, text.topLeft.c_str());
    film = turnFilm(film, 1);
  } while (film != LoadedFilm());
}

// Every piece keeps one size, so the longest thing each can say has to fit.
void test_the_longest_text_in_each_place_fits(void) {
  ScreenText text{};
  text.topLeft = "4 Fomapan 400";
  text.topRight = "6400";
  text.middleLeft = "f/1024";
  text.middleRight = "+19.7";
  text.highlighted = Piece::MiddleRight;

  // Shutter speeds and apertures can carry a leftover; long times cannot.
  const char* const settings[] = {"1/8000", "f/1024", "1/125", "f/5.6"};
  for (const char* setting : settings) {
    text.large = setting;
    text.leftover = "-12.7";
    text.reciprocityMark = "R";
    bool fits = drawScreen(&display, text);
    show(setting);
    TEST_ASSERT_TRUE_MESSAGE(fits, setting);
  }
  const char* const times[] = {"23h 59m", "59m 59s", "too long", "too dark"};
  for (const char* time : times) {
    text.large = time;
    text.leftover = "";
    text.reciprocityMark = "R";
    bool fits = drawScreen(&display, text);
    show(time);
    TEST_ASSERT_TRUE_MESSAGE(fits, time);
  }

  // The Film setting, with each film in turn as its value.
  LoadedFilm film;
  do {
    Meter meter = newMeter();
    meter.cameras[0].film = film;
    meter.inSettings = true;
    meter.setting = Setting::Film;
    ScreenText settings = screenText(meter);
    bool fits = drawScreen(&display, settings);
    if (settings.value == "Fomapan 400") show("film setting");
    TEST_ASSERT_TRUE_MESSAGE(fits, settings.value.c_str());
    film = turnFilm(film, 1);
  } while (film != LoadedFilm());

  // Calibration, which has the EV beside its name.
  text = ScreenText{};
  text.topLeft = "Settings";
  text.middleLeft = "Calibrate";
  text.middleRight = "EV -12.3";
  text.value = "-5.0";
  text.highlighted = Piece::Value;
  bool fits = drawScreen(&display, text);
  show("calibration");
  TEST_ASSERT_TRUE(fits);
}

void test_the_waiting_screens_fit(void) {
  Meter meter = newMeter();
  TEST_ASSERT_TRUE(drawScreen(&display, waitingText(meter, true)));
  TEST_ASSERT_TRUE(drawScreen(&display, waitingText(meter, false)));
  show("no sensor");
}

int main(void) {
  u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
  UNITY_BEGIN();
  RUN_TEST(test_the_screen_text_is_drawn_and_the_highlighted_piece_sits_on_a_lit_block);
  RUN_TEST(test_every_film_fits_the_top_line_at_the_longest_rated_iso);
  RUN_TEST(test_the_longest_text_in_each_place_fits);
  RUN_TEST(test_the_waiting_screens_fit);
  return UNITY_END();
}
