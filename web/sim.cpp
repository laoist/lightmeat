// The meter in a browser: the firmware's own code compiled to WebAssembly, with
// the page standing in for the reading button, the knob, the sensor, the screen
// and the board's memory. It runs the same controls logic as src/main.cpp.
#include <emscripten/emscripten.h>

#include <cmath>
#include <string>

#include "controls.h"
#include "display.h"
#include "meter.h"
#include "saved.h"
#include "screen.h"

namespace {
Meter meter = newMeter();
Controls controls = wakeControls(0);
Saved stored = saveMeter(meter);  // what the board's memory holds
bool asleep = false;

float sceneEv = 15.0f;
bool reading = false;  // the sensor is busy
uint32_t readingDoneMs = 0;

std::string text;

// The real screen library, set up for the real screen, with nothing wired to it.
u8g2_t display;
bool displayReady = false;
uint8_t noHardware(u8x8_t*, uint8_t, uint8_t, void*) { return 1; }

// The real sensor steps through its sensitivities, which takes longer the
// darker it is. These times are a rough stand-in for that.
void beginReading(uint32_t nowMs) {
  reading = true;
  readingDoneMs = nowMs + (sceneEv < 2.0f ? 4000 : sceneEv < 6.0f ? 1500 : 400);
}

ScreenText shown() { return reading ? waitingText(meter, true) : screenText(meter); }
}  // namespace

extern "C" {

// Sets the scene in front of the sensor, as an EV.
EMSCRIPTEN_KEEPALIVE void sim_scene(float ev) { sceneEv = ev; }

// One look at the controls, as the firmware's loop takes many times a second.
// Answers 1 when the screen has changed.
EMSCRIPTEN_KEEPALIVE int sim_step(uint32_t nowMs, int readingButton, int knobPush, int knobClicks) {
  if (asleep) {
    if (!readingButton && !knobPush && knobClicks == 0) return 0;
    // Waking restarts the firmware, which rebuilds the meter from what was stored.
    asleep = false;
    meter = restoreMeter(&stored, sizeof stored);
    controls = wakeControls(nowMs);
    if (readingButton) beginReading(nowMs);
    return 1;
  }
  if (reading) {
    // The firmware waits on the sensor and sees nothing else meanwhile.
    if (nowMs < readingDoneMs) return 0;
    reading = false;
    // The light an ideal sensor and tube would see for that scene.
    takeReading(meter, std::pow(2.0f, sceneEv - evFromLux(1.0f, 0.0f)));
    readingTaken(controls, nowMs);
    return 1;
  }

  ControlStates now = {readingButton != 0, knobPush != 0, false, knobClicks};
  Todo todo = useControls(meter, controls, now, nowMs);
  if (todo.takeReading) beginReading(nowMs);
  if (todo.store || todo.sleep) stored = saveMeter(meter);
  if (todo.sleep) asleep = true;
  return todo.redraw || todo.takeReading || todo.sleep;
}

// Draws the screen and gives the display's buffer: 8 bands of 128 bytes, each
// byte a column of 8 dots with its lowest bit at the top. Asleep, it is blank.
EMSCRIPTEN_KEEPALIVE const uint8_t* sim_dots() {
  if (!displayReady) {
    u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
    displayReady = true;
  }
  if (asleep) {
    u8g2_ClearBuffer(&display);
  } else {
    drawScreen(&display, shown());
  }
  return u8g2_GetBufferPtr(&display);
}

// The same screen as words, for screen readers.
EMSCRIPTEN_KEEPALIVE const char* sim_screen() {
  if (asleep) return "The meter is asleep.";
  ScreenText screen = shown();
  text = "";
  for (const std::string* piece :
       {&screen.topLeft, &screen.topRight, &screen.middleLeft, &screen.middleRight, &screen.large,
        &screen.value, &screen.leftover, &screen.reciprocityMark}) {
    if (!piece->empty()) text += *piece + ", ";
  }
  return text.c_str();
}

}  // extern "C"
