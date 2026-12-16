// The meter, run on this computer for tools/draw_screens.py, which builds this
// and draws the pictures in docs/screens/ from what it prints.
//
// It reads what to do to the meter from its input, a line at a time, does it
// to the real code that runs the meter (lib/meter/run), and at "shot" prints
// the screen the meter last showed, as lib/display draws it:
//
//   on            a new meter is switched on, and shows the switch-on picture
//   main          it is left alone until that picture gives way to the main screen
//   turn -2       the knob is turned that many clicks
//   click         the knob is clicked
//   settings      the settings button is pressed
//   sensor 1200   the light on the sensor, in lux, for the readings that follow;
//                 "sensor none" is a meter with no sensor, and "sensor busy" one
//                 whose sensor has not answered yet
//   read          the reading button is pressed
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
#include "run.h"

namespace {

const uint32_t kLookMs = 10;    // the controls are looked at this often, as they are in the tests
const uint32_t kPressMs = 100;  // how long a press lasts, and how long after it nothing is touched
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

// Stands in for the real parts, as the fake in the tests does. Nothing is
// kept in its memory, so every meter switched on is a new one.
struct StandInParts final : Parts {
  ControlStates now{};
  bool sensor = true;
  bool sensorBusy = false;
  float lux = 0;
  ScreenText shown{};
  bool asleep = false;

  ControlStates controls() override {
    ControlStates looked = now;
    now.knobClicks = 0;
    return looked;
  }
  bool hasSensor() override { return sensor; }
  void beginReading() override {}
  bool readingReady(float& out) override {
    out = lux;
    return !sensorBusy;
  }
  void show(const ScreenText& text) override { shown = text; }
  size_t load(void*, size_t) override { return 0; }
  void store(const void*, size_t) override {}
  void sleep(const SleepOrder&) override { asleep = true; }
};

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
      {"reciprocityMark", &ScreenText::reciprocityMark, std::nullopt},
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
    printPiece(("row" + std::to_string(i + 1)).c_str(), row.name + " " + row.value, one);
    one.rows[i].name = "";
    if (one.highlighted == Piece::Row) one.highlighted = Piece::TopLeft;
    printPiece(("row" + std::to_string(i + 1) + "Value").c_str(), row.value, one);
  }
  std::printf("end\n");
}

}  // namespace

int main() {
  u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
  StandInParts parts;
  std::optional<Run> run;  // none until the meter is switched on
  uint32_t nowMs = 0;

  // Leaves the controls as they are for a time, looked at as the loop would.
  auto wait = [&](uint32_t ms) {
    for (uint32_t gone = 0; gone < ms; gone += kLookMs) {
      if (parts.asleep) fail("the meter went to sleep, and a sleeping meter shows nothing");
      run->step(nowMs += kLookMs);
    }
  };
  // One press of a control, and letting it go.
  auto press = [&](bool ControlStates::* control) {
    parts.now.*control = true;
    wait(kPressMs);
    parts.now.*control = false;
    wait(kPressMs);
  };

  std::string line;
  while (std::getline(std::cin, line)) {
    std::istringstream words(line);
    std::string what, value;
    words >> what >> value;
    if (what == "on") {
      // Switched on, it starts as the board does: a new run on new parts.
      parts = StandInParts();
      run.emplace(parts);
      run->start(Woke::PowerSwitch, nowMs = 0);
    } else if (!run) {
      fail("\"" + line + "\" before the meter was switched on");
    } else if (what == "main") {
      // When the picture gives way is the meter's to say, so it is not timed here.
      while (parts.shown.mark) {
        if (nowMs > kGivenUpMs) fail("the switch-on picture did not give way to the main screen");
        wait(kLookMs);
      }
    } else if (what == "turn") {
      parts.now.knobClicks = std::stoi(value);
      wait(kLookMs);
    } else if (what == "click") {
      press(&ControlStates::knobPush);
    } else if (what == "settings") {
      press(&ControlStates::settingsButton);
    } else if (what == "sensor") {
      parts.sensor = value != "none";
      parts.sensorBusy = value == "busy";
      if (parts.sensor && !parts.sensorBusy) parts.lux = std::stof(value);
    } else if (what == "read") {
      press(&ControlStates::readingButton);
    } else if (what == "shot") {
      printScreen(parts.shown);
    } else {
      fail("\"" + line + "\" is not something it can do");
    }
  }
}
