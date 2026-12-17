// SPDX-License-Identifier: GPL-3.0-or-later

#include "diagnostics.h"

#include <algorithm>
#include <iterator>
#include <string>

#include "exposure.h"
#include "meter.h"
#include "screen.h"
#include "screen_text.h"

namespace {
// How long after one of the screen's readings comes in the next begins.
const uint32_t kReadingEveryMs = 1000;

// The knob's clicks are counted this far, either way: as much as their place
// on the screen holds.
const int kMostClicksCounted = 99;

// How many ways the sensor can be read: by the rule, and held at each of the
// sensitivities a reading can end at.
const int kWaysToRead = 1 + static_cast<int>(std::size(kReadingSensitivities));

// A control: its name, and after it a star while it is closed and a dash
// while it is open.
std::string controlText(const std::string& name, bool closed) {
  return name + (closed ? " *" : " -");
}

// The reading button's name, which is also how it is named as what woke the
// meter.
const char* const kReadingButtonName = "Read";

// What woke the meter. The knob is every control but the reading button that
// can wake it: its push, and its turning contacts.
const char* wokeText(Woke woke) {
  switch (woke) {
    case Woke::PowerUp:
      break;
    case Woke::PowerSwitch:
      return "switch";
    case Woke::ReadingButton:
      return kReadingButtonName;
    case Woke::OtherControl:
      return "knob";
    case Woke::Timer:
      return "timer";
  }
  return "power-up";
}

// A sensitivity: the gain as a multiplier, which is how the sensor's maker
// writes it, and the integration time in milliseconds. "x1/8 100ms".
std::string sensitivityText(Sensitivity sensitivity) {
  const char* gain = "";
  switch (sensitivity.gain) {
    case Gain::Eighth:
      gain = "x1/8";
      break;
    case Gain::Quarter:
      gain = "x1/4";
      break;
    case Gain::One:
      gain = "x1";
      break;
    case Gain::Two:
      gain = "x2";
      break;
  }
  return std::string(gain) + " " + std::to_string(milliseconds(sensitivity.time)) + "ms";
}
}  // namespace

void Diagnostics::open() {
  Woke woke = woke_;
  *this = Diagnostics();
  woke_ = woke;
}

// The light on the screen was read for the page that showed, and perhaps at a
// held sensitivity. Neither page may show the other's: the first has no white
// counts with it, and must never show a light that was not read by the rule.
void Diagnostics::click() {
  page_ = page_ == Page::Controls ? Page::Sensor : Page::Controls;
  held_ = 0;
  light_ = Light::Awaited;
}

void Diagnostics::turn(int clicks) {
  if (page_ == Page::Controls) {
    clicks_ = std::max(-kMostClicksCounted, std::min(kMostClicksCounted, clicks_ + clicks));
    return;
  }
  held_ = around(held_, clicks, kWaysToRead);
  light_ = Light::Awaited;  // what is on the page was read another way
}

bool Diagnostics::seeControls(const ControlStates& now) {
  // The five the screen shows. Whole clicks reach it as turns, and the power
  // switch is at on for as long as anything shows.
  bool changed = now.readingButton != controls_.readingButton ||
                 now.settingsButton != controls_.settingsButton ||
                 now.knobPush != controls_.knobPush || now.knobA != controls_.knobA ||
                 now.knobB != controls_.knobB;
  controls_ = now;
  // Only the first page shows them.
  return changed && page_ == Page::Controls;
}

// Times are subtracted, never compared, so the millisecond count wrapping
// round to zero does no harm.
bool Diagnostics::readingDue(uint32_t nowMs) const {
  return light_ == Light::Awaited || nowMs - lightMs_ >= kReadingEveryMs;
}

std::optional<Sensitivity> Diagnostics::heldAt() const {
  if (held_ == 0) return std::nullopt;
  return kReadingSensitivities[held_ - 1];
}

void Diagnostics::seeLight(const SensorFigures& figures, uint32_t nowMs) {
  light_ = Light::Known;
  figures_ = figures;
  lightMs_ = nowMs;
}

bool Diagnostics::seeNoSensor(uint32_t nowMs) {
  bool changed = light_ != Light::NoSensor;
  light_ = Light::NoSensor;
  lightMs_ = nowMs;
  return changed;
}

// Each page has four lines and no name, to have room for them, in the places
// a list has. The top one is the light, on both.
ScreenText Diagnostics::text(float calibrationStops) const {
  ScreenText screen{};
  topLine(screen, calibrationStops);
  if (page_ == Page::Controls) {
    controlsPage(screen);
  } else {
    sensorPage(screen);
  }
  return screen;
}

// The light on the sensor, and the EV it makes: with the calibration, and
// before the film, the rated ISO or compensation come into it.
void Diagnostics::topLine(ScreenText& screen, float calibrationStops) const {
  switch (light_) {
    case Light::Awaited:
      screen.topLeft = kBeingTaken;
      break;
    case Light::NoSensor:
      screen.topLeft = kNoSensor;
      break;
    case Light::Known:
      screen.topLeft = luxText(figures_.lux) + " lux";
      screen.topRight =
          tooDark(figures_.lux) ? kTooDark : evPiece(evFromLux(figures_.lux, calibrationStops));
      break;
  }
}

// The first page: the two buttons, the knob, and what woke the meter. Nothing
// on it is highlighted, since the knob is on nothing there.
void Diagnostics::controlsPage(ScreenText& screen) const {
  screen.rows[0] = {controlText(kReadingButtonName, controls_.readingButton),
                    controlText("Settings", controls_.settingsButton)};
  // The knob: its push, its two turning contacts, and the clicks it has been
  // turned since the screen opened.
  screen.rows[1] = {controlText("Push", controls_.knobPush) + " " +
                        controlText("A", controls_.knobA) + " " + controlText("B", controls_.knobB),
                    countText(clicks_)};
  screen.rows[2] = {"Woken by", wokeText(woke_)};
  // A screen cannot say that nothing is highlighted, so the highlight is on a
  // piece that says nothing.
  screen.highlighted = Piece::MiddleLeft;
}

// The sensor's page: the sensor's own figures, which the light on the top
// line was worked from. Its counts, the white channel's counts, and on the last line how the
// sensor is being read, by the rule or held, with the sensitivity the counts
// were taken at. That is what a turn changes, so its value is highlighted, as
// the value of an open row is.
void Diagnostics::sensorPage(ScreenText& screen) const {
  bool known = light_ == Light::Known;
  // Before the first reading is in the figures are still to come, and with no
  // sensor there are none.
  const char* none = light_ == Light::Awaited ? kBeingTaken : kNothingToShow;
  screen.rows[0] = {"Counts", known ? std::to_string(figures_.counts) : none};
  screen.rows[1] = {"White", known ? std::to_string(figures_.whiteCounts) : none};
  // Held, the sensitivity is the one chosen, and is known before any counts
  // are in. By the rule it is the one the last reading ended at.
  std::optional<Sensitivity> held = heldAt();
  screen.rows[2] = {held ? "Held at" : "By rule",
                    held    ? sensitivityText(*held)
                    : known ? sensitivityText(figures_.sensitivity)
                            : none};
  screen.highlighted = Piece::RowValue;
  screen.highlightedRow = 2;
}
