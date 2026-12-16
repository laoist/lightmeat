// The meter in a browser: the firmware's own code compiled to WebAssembly, with
// the page standing in for the reading button, the knob, the sensor, the screen
// and the board's memory. The meter in lib/ drives it through Parts, as it
// drives the board in src/main.cpp. The chip that sleeps and wakes is played by
// Chip in lib/, which is what the tests use too.
#include <emscripten/emscripten.h>

#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include "chip.h"
#include "display.h"
#include "exposure.h"

namespace {

class Page final : public Parts {
 public:
  uint32_t nowMs = 0;
  ControlStates now{};  // what the page last said the controls were doing
  float sceneEv = 15.0f;
  ScreenText screen;    // as last shown
  bool changed = false;
  bool asleep = false;  // as the chip last said

  ControlStates controls() override { return now; }

  bool hasSensor() override { return true; }
  // The real sensor steps through its sensitivities, which takes longer the
  // darker it is. These times are a rough stand-in for that.
  void beginReading() override {
    readingDoneMs_ = nowMs + (sceneEv < 2.0f ? 4000 : sceneEv < 6.0f ? 1500 : 400);
  }
  bool readingReady(float& lux) override {
    // The light an ideal sensor and tube would see for that scene.
    lux = std::pow(2.0f, sceneEv - evFromLux(1.0f, 0.0f));
    return nowMs >= readingDoneMs_;
  }

  void show(const ScreenText& text) override {
    screen = text;
    changed = true;
  }

  size_t load(void* bytes, size_t length) override {
    size_t held = stored_.size() < length ? stored_.size() : length;
    std::memcpy(bytes, stored_.data(), held);
    return held;
  }
  void store(const void* bytes, size_t length) override {
    const uint8_t* from = static_cast<const uint8_t*>(bytes);
    stored_.assign(from, from + length);
  }

  // Never asked: the chip stands in front of the page and keeps this for itself.
  void sleep(const SleepOrder&) override {}

 private:
  uint32_t readingDoneMs_ = 0;
  std::vector<uint8_t> stored_;  // what the board's memory holds
};

Page page;
Chip chip(page);

std::string text;

// The real screen library, set up for the real screen, with nothing wired to it.
u8g2_t display;
bool displayReady = false;
uint8_t noHardware(u8x8_t*, uint8_t, uint8_t, void*) { return 1; }
}  // namespace

// Switching on, as the board's setup() does.
int main() { chip.switchOn(0); }

extern "C" {

// Sets the scene in front of the sensor, as an EV.
EMSCRIPTEN_KEEPALIVE void sim_scene(float ev) { page.sceneEv = ev; }

// One look at the controls, as the firmware's loop takes many times a second.
// Answers 1 when the screen has changed.
EMSCRIPTEN_KEEPALIVE int sim_step(uint32_t nowMs, int readingButton, int knobPush, int knobClicks) {
  page.nowMs = nowMs;
  // The page's knob is never left between clicks, so its contacts are open.
  page.now = {readingButton != 0, knobPush != 0, false, false, knobClicks};
  page.changed = false;
  bool wasAsleep = page.asleep;
  chip.step(nowMs);
  page.asleep = chip.asleep();
  // Falling asleep blanks the screen, though nothing is shown to do it.
  return page.changed || page.asleep != wasAsleep;
}

// Draws the screen and gives the display's buffer: 8 bands of 128 bytes, each
// byte a column of 8 dots with its lowest bit at the top. Asleep, it is blank.
EMSCRIPTEN_KEEPALIVE const uint8_t* sim_dots() {
  if (!displayReady) {
    u8g2_Setup_ssd1306_i2c_128x64_noname_f(&display, U8G2_R0, noHardware, noHardware);
    displayReady = true;
  }
  if (page.asleep) {
    u8g2_ClearBuffer(&display);
  } else {
    drawScreen(&display, page.screen);
  }
  return u8g2_GetBufferPtr(&display);
}

// The same screen as words, for screen readers.
EMSCRIPTEN_KEEPALIVE const char* sim_screen() {
  if (page.asleep) return "The meter is asleep.";
  text = "";
  for (const std::string* piece :
       {&page.screen.topLeft, &page.screen.topRight, &page.screen.middleLeft,
        &page.screen.middleRight, &page.screen.large, &page.screen.value, &page.screen.leftover,
        &page.screen.reciprocityMark}) {
    if (!piece->empty()) text += *piece + ", ";
  }
  return text.c_str();
}

}  // extern "C"
