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
  text.topLeft = "1  HP5+";
  text.topRight = "ISO 400";
  text.middleLeft = "f/256";
  text.middleRight = "+1⅓";
  text.large = "2m 14s R";
  text.highlighted = Piece::MiddleLeft;
  return text;
}

}  // namespace

void setUp(void) {}
void tearDown(void) {}

void test_the_screen_text_is_drawn_and_the_highlight_lights_more_dots(void) {
  ScreenText text = mainScreen();
  TEST_ASSERT_TRUE(drawScreen(&display, text));
  show("main screen");
  int dots = litDots();
  TEST_ASSERT_GREATER_THAN(300, dots);

  // A highlighted piece is dark text on a lit block, so the bigger the piece
  // the more dots light up.
  text.highlighted = Piece::Large;
  drawScreen(&display, text);
  show("large piece highlighted");
  TEST_ASSERT_GREATER_THAN(dots, litDots());
}

// Camera 4 with each film in turn, rated at ISO 6400, with the knob on the ISO.
void test_every_film_fits_the_top_line_at_the_longest_rated_iso(void) {
  for (int film = 0; film < kBuiltInFilmCount + kCustomFilmCount; film++) {
    Meter meter = newMeter();
    meter.selectedCamera = 3;
    meter.cameras[3].film = film;
    meter.cameras[3].camera.ratedIso = 6400.0f;
    meter.field = Field::RatedIso;

    ScreenText text = screenText(meter);
    bool fits = drawScreen(&display, text);
    if (film == 11) show("longest film name");
    TEST_ASSERT_TRUE_MESSAGE(fits, text.topLeft.c_str());
  }
}

void test_the_longest_text_in_each_place_fits(void) {
  ScreenText text{};
  text.middleLeft = "f/1024";
  text.middleRight = "+19⅔";
  text.highlighted = Piece::MiddleRight;
  const char* const results[] = {"1/8000 -3 R", "f/1024 +1⅔ R", "1/125 +⅓ R", "23h 59m R",
                                 "59m 59s R",   "too long",     "too dark"};
  for (const char* result : results) {
    text.large = result;
    bool fits = drawScreen(&display, text);
    show(result);
    TEST_ASSERT_TRUE_MESSAGE(fits, result);
  }

  // The settings: an item's name, the EV beside calibration, and its value.
  text = ScreenText{};
  text.topLeft = "Settings";
  text.middleLeft = "Calibration";
  text.middleRight = "EV -12.3";
  text.highlighted = Piece::Large;
  const char* const values[] = {"Fomapan 400", "Custom 4", "aperture", "after 30s", "ISO 6400", "-5.0"};
  for (const char* value : values) {
    text.large = value;
    bool fits = drawScreen(&display, text);
    if (value == values[0]) show(value);
    TEST_ASSERT_TRUE_MESSAGE(fits, value);
  }
}

int main(void) {
  u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
  UNITY_BEGIN();
  RUN_TEST(test_the_screen_text_is_drawn_and_the_highlight_lights_more_dots);
  RUN_TEST(test_every_film_fits_the_top_line_at_the_longest_rated_iso);
  RUN_TEST(test_the_longest_text_in_each_place_fits);
  return UNITY_END();
}
