// The meter, run on this computer for tools/draw_screens.py, which builds this
// and draws the pictures in docs/screens/ from what it prints.
//
// It reads what to do to the meter from its input, a line at a time, does it
// to the real code that runs the meter (lib/meter/run), and at "shot" prints
// the screen the meter last showed, as lib/display draws it. The meter is
// worked by the driver the tests use, on their fake parts (test/driver.h), so
// a row of a list is reached by its name, as the screen gives it, and not by
// counting clicks:
//
//   on            a new meter is switched on, and shows the switch-on picture
//   main          it is left alone until that picture gives way to the main screen
//   turn -2       the knob is turned that many clicks
//   to Fastest    the knob is turned until the highlight is on the row of that
//                 name: a row of the settings, a film, or a custom film
//   load HP5+     from the main screen, that film is loaded in the selected camera
//   click         the knob is clicked
//   settings      the settings button is pressed
//   sensor 1200   the light on the sensor, in lux, for the readings that follow;
//                 "sensor none" is a meter with no sensor
//   read          the reading button is pressed, and the meter left alone until
//                 the reading is over
//   hold read     the reading button is pressed, and kept pressed: a reading
//                 it begins is still being taken
//   shot          print the screen
//
// A screen is printed as how many dots wide and tall it is, its rows of dots,
// "#" lit and "." dark, and then a line for each piece of it that says something: the piece's name, the
// box of dots it is drawn in (left, top, right, bottom) and its words. The
// pieces are named as a ScreenText names them, with "mark" for the mark and
// "row1" to "row3" for the rows of a list.
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

#include "display.h"
#include "driver.h"
#include "run.h"

namespace {

// The switch-on picture is waited for this long at most. It shows for far less.
const uint32_t kGivenUpMs = 60000;

u8g2_t display;

uint8_t noHardware(u8x8_t*, uint8_t, uint8_t, void*) { return 1; }

// The screen's size in dots, as the screen library has it.
int width() { return u8g2_GetDisplayWidth(&display); }
int height() { return u8g2_GetDisplayHeight(&display); }

bool lit(int x, int y) {
  return (u8g2_GetBufferPtr(&display)[(y / 8) * width() + x] >> (y % 8)) & 1;
}

[[noreturn]] void fail(const std::string& why) {
  std::fprintf(stderr, "draw_screens: %s\n", why.c_str());
  std::exit(1);
}

// Draws one piece of a screen with nothing else on it, and prints the box of
// dots it lit. A piece that says nothing lights none, and gets no line.
void printPiece(const char* name, const std::string& words, const ScreenText& alone) {
  drawScreen(&display, alone);
  int left = width(), top = height(), right = -1, bottom = -1;
  for (int y = 0; y < height(); y++) {
    for (int x = 0; x < width(); x++) {
      if (!lit(x, y)) continue;
      left = x < left ? x : left;
      right = x > right ? x : right;
      top = y < top ? y : top;
      bottom = y > bottom ? y : bottom;
    }
  }
  if (right < 0) return;
  std::printf("piece %s %d %d %d %d %s\n", name, left, top, right, bottom, words.c_str());
}

// A screen with one of its pieces on it and no other, highlighted if it is on
// the whole screen. A ScreenText cannot say that nothing is highlighted, so
// otherwise the highlight is put on a piece that says nothing.
ScreenText alone(const ScreenText& shown, std::string ScreenText::* piece, bool highlighted) {
  ScreenText one{};
  one.*piece = shown.*piece;
  one.highlighted = highlighted         ? shown.highlighted
                    : one.topLeft.empty() ? Piece::TopLeft
                                          : Piece::TopRight;
  return one;
}

void printScreen(const ScreenText& shown) {
  if (!drawScreen(&display, shown)) fail("a piece of the screen is too wide to fit");
  std::printf("screen %d %d\n", width(), height());
  for (int y = 0; y < height(); y++) {
    for (int x = 0; x < width(); x++) std::putchar(lit(x, y) ? '#' : '.');
    std::putchar('\n');
  }

  // Each piece by the name it has in a ScreenText, and where the highlight is
  // when the knob is on it. The knob is never on the result or what is beside it.
  const struct {
    const char* name;
    std::string ScreenText::* piece;
    std::optional<Piece> knobPlace;
  } kPieces[] = {
      {"topLeft",         &ScreenText::topLeft,         Piece::TopLeft},
      {"topRight",        &ScreenText::topRight,        Piece::TopRight},
      {"middleLeft",      &ScreenText::middleLeft,      Piece::MiddleLeft},
      {"middleRight",     &ScreenText::middleRight,     Piece::MiddleRight},
      {"large",           &ScreenText::large,           std::nullopt},
      {"leftover",        &ScreenText::leftover,        std::nullopt},
      {"resultMark",      &ScreenText::resultMark,      std::nullopt},
  };
  for (const auto& each : kPieces) {
    printPiece(each.name, shown.*each.piece,
               alone(shown, each.piece, each.knobPlace == shown.highlighted));
  }
  if (shown.mark) {
    ScreenText one{};
    one.mark = true;
    printPiece("mark", "", one);
  }
  // A row of a list, whole ("row1"), and then its value alone ("row1Value"),
  // which is what is highlighted once the row is open.
  for (int i = 0; i < kRowCount; i++) {
    const Row& row = shown.rows[i];
    if (row.name.empty()) continue;
    bool on = i == shown.highlightedRow;
    ScreenText one{};
    one.rows[i] = row;
    if (on && (shown.highlighted == Piece::Row || shown.highlighted == Piece::RowValue)) {
      one.highlighted = shown.highlighted;
      one.highlightedRow = i;
    }
    printPiece(("row" + std::to_string(i + 1)).c_str(), rowWords(row), one);
    one.rows[i].name = "";
    if (one.highlighted == Piece::Row) one.highlighted = Piece::TopLeft;
    printPiece(("row" + std::to_string(i + 1) + "Value").c_str(), row.value, one);
  }
  std::printf("end\n");
}

}  // namespace

// When the driver cannot do what it was asked, as when no row has the name
// asked for, there is no picture to draw.
inline void driverFailed(const std::string& why) { fail(why); }

int main() {
  u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
  // None until the meter is switched on.
  std::optional<FakeParts> parts;
  std::optional<RunDriver> meter;

  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream words(line);
    std::string what, value;
    words >> what;
    std::getline(words >> std::ws, value);  // the rest of the line: a row's name can be two words
    if (what == "on") {
      // Switched on, it starts as the board does: a new run on new parts.
      // Nothing is kept from the meter before, so each is a new meter.
      meter.reset();
      parts.emplace();
      meter.emplace(*parts);
      meter->start(Woke::PowerSwitch);
    } else if (!meter) {
      fail("\"" + line + "\" before the meter was switched on");
    } else if (what == "main") {
      // When the picture gives way is the meter's to say, so it is not timed here.
      for (uint32_t waited = 0; parts->shown.mark; waited += kLookMs) {
        if (waited > kGivenUpMs) fail("the switch-on picture did not give way to the main screen");
        holdFor(*meter, kUntouched, kLookMs);
      }
    } else if (what == "turn") {
      turn(*meter, std::stoi(value));
    } else if (what == "to") {
      turnTo(*meter, value);
    } else if (what == "load") {
      load(*meter, value);
    } else if (what == "click") {
      click(*meter);
    } else if (what == "settings") {
      pressSettingsButton(*meter);
    } else if (what == "sensor") {
      parts->sensor = value != "none";
      if (parts->sensor) parts->lux = std::stof(value);
    } else if (what == "read") {
      // As long as the longest reading takes, which is one in the dark.
      pressReadingButton(*meter);
      holdFor(*meter, kUntouched, kDarkReadingMs);
    } else if (line == "hold read") {
      holdFor(*meter, kReadingButtonDown, kPressMs);
    } else if (what == "shot") {
      printScreen(parts->shown);
    } else {
      fail("\"" + line + "\" is not something it can do");
    }
    if (parts->asleep) fail("the meter went to sleep, and a sleeping meter shows nothing");
  }
}
