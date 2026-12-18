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
  bool storeFailed = storeFailed_;
  *this = Diagnostics();
  woke_ = woke;
  storeFailed_ = storeFailed;
}

// The light on the screen was read for the page that showed, and perhaps at a
// held sensitivity. No page may show another's: only the sensor's has white
// counts with it, and the other two must never show a light that was not read
// by the rule.
void Diagnostics::click() {
  switch (page_) {
    case Page::Controls:
      page_ = Page::Sensor;
      break;
    case Page::Sensor:
      page_ = Page::Battery;
      break;
    case Page::Battery:
      page_ = Page::Controls;
      break;
  }
  held_ = 0;
  figures_.reset();
}

void Diagnostics::turn(int clicks) {
  switch (page_) {
    case Page::Controls:
      clicks_ = std::max(-kMostClicksCounted, std::min(kMostClicksCounted, clicks_ + clicks));
      break;
    case Page::Sensor:
      held_ = around(held_, clicks, kWaysToRead);
      figures_.reset();  // what is on the page was read another way
      break;
    case Page::Battery:
      break;
  }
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

bool Diagnostics::seeStore(bool worked) {
  bool failed = !worked;
  bool changed = failed != storeFailed_;
  storeFailed_ = failed;
  // Only the first page says it.
  return changed && page_ == Page::Controls;
}

// Times are subtracted, never compared, so the millisecond count wrapping
// round to zero does no harm.
bool Diagnostics::readingDue(uint32_t nowMs) const {
  return !figures_ || nowMs - lightMs_ >= kReadingEveryMs;
}

std::optional<Sensitivity> Diagnostics::heldAt() const {
  if (held_ == 0) return std::nullopt;
  return kReadingSensitivities[held_ - 1];
}

void Diagnostics::seeLight(const SensorFigures& figures, uint32_t nowMs) {
  figures_ = figures;
  lightMs_ = nowMs;
}

bool Diagnostics::seeNoSensor(uint32_t nowMs) {
  bool changed = !figures_ || figures_->reading.kind() != Reading::Kind::NoAnswer;
  seeLight({Reading::noAnswer(), 0, {}, 0}, nowMs);
  return changed;
}

// Each page has up to four lines and no name, to have room for them, in the
// places a list has. The top one is the light, on each.
ScreenText Diagnostics::text(float calibrationStops, const Row& calibrationLine,
                             const Battery& battery) const {
  ScreenText screen{};
  topLine(screen, calibrationStops);
  switch (page_) {
    case Page::Controls:
      controlsPage(screen);
      break;
    case Page::Sensor:
      sensorPage(screen);
      break;
    case Page::Battery:
      batteryPage(screen, calibrationLine, battery);
      break;
  }
  return screen;
}

// What became of the last reading. A light is its lux, and the EV it makes:
// with the calibration, and before the film, the rated ISO or compensation
// come into it. Any other has its words where the EV would be, or with no
// sensor where the lux would. Only a light that is too dark still has a lux
// beside them, which here is what the sums make of its counts: that screen is
// where a covered sensor's few counts are looked at. An unsteady light's
// counts make no lux at all, and neither do those of a light too bright to
// read: a full sensor's, or more than the correction for bright light is
// fitted for, which the sums would make a figure of and nobody has measured.
void Diagnostics::topLine(ScreenText& screen, float calibrationStops) const {
  if (!figures_) {
    screen.topLeft = kBeingTaken;
    return;
  }
  Reading::Kind kind = figures_->reading.kind();
  switch (kind) {
    case Reading::Kind::Light: {
      float lux = *figures_->reading.lux();
      screen.topLeft = luxText(lux) + " lux";
      screen.topRight = evPiece(evFromLux(lux, calibrationStops));
      break;
    }
    case Reading::Kind::TooDark:
      screen.topLeft = luxText(luxFor(figures_->counts, figures_->sensitivity)) + " lux";
      screen.topRight = noLightWords(kind);
      break;
    case Reading::Kind::TooBright:
    case Reading::Kind::Unsteady:
      screen.topLeft = kNothingToShow;
      screen.topRight = noLightWords(kind);
      break;
    case Reading::Kind::NoAnswer:
      screen.topLeft = noLightWords(kind);
      break;
  }
}

// The first page: the two buttons, the knob, and what woke the meter. Nothing
// on it is highlighted, since the knob is on nothing there.
//
// The page is full, so a meter whose last store failed says so in the last
// line's place: what woke a meter matters less than that it is forgetting
// what it is set to, and a meter that stores shows the line it always had.
void Diagnostics::controlsPage(ScreenText& screen) const {
  screen.rows[0] = {controlText(kReadingButtonName, controls_.readingButton),
                    controlText("Settings", controls_.settingsButton)};
  // The knob: its push, its two turning contacts, and the clicks it has been
  // turned since the screen opened.
  screen.rows[1] = {controlText("Push", controls_.knobPush) + " " +
                        controlText("A", controls_.knobA) + " " + controlText("B", controls_.knobB),
                    countText(clicks_)};
  screen.rows[2] = storeFailed_ ? Row{"Store", "failed"} : Row{"Woken by", wokeText(woke_)};
  // A screen cannot say that nothing is highlighted, so the highlight is on a
  // piece that says nothing.
  screen.highlighted = Piece::MiddleLeft;
}

// The sensor's page: the sensor's own figures, which the top line was worked
// from. Its counts, the white channel's counts, and on the last line how the
// sensor is being read, by the rule or held, with the sensitivity the counts
// were taken at. That is what a turn changes, so its value is highlighted, as
// the value of an open row is. The counts are shown whatever became of the
// reading, those of a light too bright to read too: they are what this page
// is for.
void Diagnostics::sensorPage(ScreenText& screen) const {
  bool known = figures_ && figures_->reading.kind() != Reading::Kind::NoAnswer;
  // Before the first reading is in the figures are still to come, and with no
  // sensor there are none.
  const char* none = figures_ ? kNothingToShow : kBeingTaken;
  screen.rows[0] = {"Counts", known ? std::to_string(figures_->counts) : none};
  screen.rows[1] = {"White", known ? std::to_string(figures_->whiteCounts) : none};
  // Held, the sensitivity is the one chosen, and is known before any counts
  // are in. By the rule it is the one the last reading ended at.
  std::optional<Sensitivity> held = heldAt();
  screen.rows[2] = {held ? "Held at" : "By rule",
                    held    ? sensitivityText(*held)
                    : known ? sensitivityText(figures_->sensitivity)
                            : none};
  screen.highlighted = Piece::RowValue;
  screen.highlightedRow = 2;
}

// The battery's page: the battery's voltage as the meter last read it, and
// under it what the meter's calibration is. The other two pages are full, and
// the voltage is there all the time, where a store that failed is there only
// while it matters, so it has a page and does not share a line.
//
// The battery's line has for its name what the meter makes of the voltage
// (lib/meter/battery), which is the meter's to say and is only put into words
// here: a battery, one that is low, or none on the pin at all. The
// calibration's line is its row of the settings, word for word, so that the
// two say one thing. Nothing is highlighted, as on the first page.
void Diagnostics::batteryPage(ScreenText& screen, const Row& calibrationLine,
                              const Battery& battery) const {
  std::optional<uint16_t> millivolts = battery.millivolts();
  screen.rows[0] = {battery.low() ? "Battery low" : battery.missing() ? "No battery" : "Battery",
                    millivolts          ? voltsText(*millivolts)
                    : battery.awaited() ? kBeingTaken
                                        : kNothingToShow};
  screen.rows[1] = calibrationLine;
  screen.highlighted = Piece::MiddleLeft;
}
