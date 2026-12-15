// The meter in a browser: the firmware's own code compiled to WebAssembly, with
// the page standing in for the reading button, the knob, the sensor and the screen.
#include <emscripten/emscripten.h>

#include <cmath>
#include <string>

#include "display.h"
#include "meter.h"
#include "screen.h"

namespace {
Meter meter = newMeter();
std::string text;

// The real screen library, set up for the real screen, with nothing wired to it.
u8g2_t display;
bool displayReady = false;
uint8_t noHardware(u8x8_t*, uint8_t, uint8_t, void*) { return 1; }
}  // namespace

extern "C" {

EMSCRIPTEN_KEEPALIVE void sim_turn(int clicks) { turn(meter, clicks); }
EMSCRIPTEN_KEEPALIVE void sim_click() { click(meter); }
EMSCRIPTEN_KEEPALIVE void sim_hold() { hold(meter); }

// Takes a reading of a scene of the given EV, as an ideal sensor and tube would see it.
EMSCRIPTEN_KEEPALIVE void sim_reading(float sceneEv) {
  takeReading(meter, std::pow(2.0f, sceneEv - evFromLux(1.0f, 0.0f)));
}

// Draws the screen and gives the display's buffer: 8 bands of 128 bytes, each
// byte a column of 8 dots with its lowest bit at the top.
EMSCRIPTEN_KEEPALIVE const uint8_t* sim_dots() {
  if (!displayReady) {
    u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
    displayReady = true;
  }
  drawScreen(&display, screenText(meter));
  return u8g2_GetBufferPtr(&display);
}

// The same screen as words, for screen readers: five pieces of text, one to a line, then the number of the
// highlighted piece (0 to 4, in the same order).
EMSCRIPTEN_KEEPALIVE const char* sim_screen() {
  ScreenText screen = screenText(meter);
  std::string result = screen.large + screen.value;  // only one of the two is ever shown
  if (!screen.leftover.empty()) result += " " + screen.leftover;
  if (!screen.reciprocityMark.empty()) result += " " + screen.reciprocityMark;
  text = screen.topLeft + "\n" + screen.topRight + "\n" + screen.middleLeft + "\n" +
         screen.middleRight + "\n" + result + "\n" +
         std::to_string(screen.highlighted == Piece::Value ? 4 : static_cast<int>(screen.highlighted));
  return text.c_str();
}

}  // extern "C"
