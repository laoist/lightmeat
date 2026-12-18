// SPDX-License-Identifier: GPL-3.0-or-later

#include "settings.h"

#include "meter.h"
#include "scales.h"
#include "screen.h"
#include "screen_text.h"

namespace {
CameraSlot& selected(Meter& meter) { return meter.cameras[meter.selectedCamera]; }
const CameraSlot& selected(const Meter& meter) { return meter.cameras[meter.selectedCamera]; }

// A row of the settings: everything it is. Each row's own functions are
// under here, and then the table of the rows, which is the list.
struct SettingRow {
  const char* name;
  // Its value, as the screen shows it at the right of the row, for the
  // selected camera or for the meter.
  std::string (*value)(const Meter& meter);
  // What a click on it does, and where the meter is then: still in the list
  // of settings, when the row flips or only shows; in the row, open; or in
  // the list the row leads to.
  Where (*click)(Meter& meter);
  // What a turn does while it is open.
  void (*turn)(Meter& meter, int clicks);
};

// For a row that opens whenever it is clicked, to be turned.
Where opens(Meter&) { return Where::OpenRow; }
// For a row that only shows: a click does nothing.
Where onlyShows(Meter&) { return Where::SettingsList; }
// For a row that is never open to be turned, so that no turn reaches it: one
// with two values, which flips on the click, one that leads to a list, and
// one that only shows.
void notTurned(Meter&, int) {}

// The film loaded in the selected camera. Its row leads to the list of films.
std::string filmValue(const Meter& meter) { return loadedFilm(meter).name; }
Where toFilmList(Meter&) { return Where::FilmList; }

// Which value is set, the aperture or the time. A click swaps it.
std::string whichIsSet(const Meter& meter) {
  return selected(meter).values().set == Set::Aperture ? "aperture" : "time";
}
// The new set value starts from the result, if the meter has one, so the
// exposure stays where it was and only what the photographer controls
// changes. A locked camera's is left alone: unlock it first.
Where clickSet(Meter& meter) {
  selected(meter).swapSet(currentExposure(meter));
  return Where::SettingsList;
}

// What a lock's row shows as its value: the camera's, and the calibration's.
const char* onOrOff(bool on) { return on ? "on" : "off"; }

// The selected camera's lock. A click flips it.
std::string lockValue(const Meter& meter) { return onOrOff(selected(meter).locked()); }
Where flipLock(Meter& meter) {
  selected(meter).flipLock();
  // The knob never rests on a locked camera's set value, so it moves on.
  if (meter.field == Field::SetValue) restKnob(meter);
  return Where::SettingsList;
}

// The camera's fastest speed. It opens on a locked camera too: the lock is
// about its set value.
std::string fastestValue(const Meter& meter) {
  return shutterText(nearestShutterSpeed(selected(meter).values().fastestSeconds).marking);
}
void turnFastest(Meter& meter, int clicks) { selected(meter).turnFastest(clicks); }

// The camera's own aperture, which this row can make an exact aperture. While
// the time is set the camera has none: the aperture is then the result, on the
// main screen, and not the photographer's. So the row shows none, and a click
// does not open it. It opens on a locked camera too: the lock guards the knob
// on the main screen, and this is the deliberate way to give a pinhole camera
// its aperture.
bool hasItsOwnAperture(const Meter& meter) {
  return selected(meter).values().set == Set::Aperture;
}
std::string apertureValue(const Meter& meter) {
  return hasItsOwnAperture(meter) ? apertureText(selected(meter).values().fNumber) : kNothingToShow;
}
Where clickAperture(Meter& meter) {
  return hasItsOwnAperture(meter) ? Where::OpenRow : Where::SettingsList;
}
void turnAperture(Meter& meter, int clicks) { selected(meter).turnExactAperture(clicks); }

// The custom films. Their row has no value of its own: it leads to the list
// of the four of them.
std::string noValue(const Meter&) { return ""; }
Where toCustomFilmList(Meter&) { return Where::CustomFilmList; }

// Whether the meter sleeps when it is left alone. A click flips it.
std::string sleepValue(const Meter& meter) {
  return meter.sleeps ? "after " + secondsText(kSleepSeconds) : "never";
}
Where flipSleep(Meter& meter) {
  meter.sleeps = !meter.sleeps;
  return Where::SettingsList;
}

// The calibration, in stops. A meter that has none says so, and never shows
// "+0.0" as if someone had set that. Only a turn of the open row sets it,
// counted from nothing added: a row that is opened and closed sets nothing,
// and neither does a turn of no clicks.
const char* const kCalibrationRowName = "Calibrate";
std::string calibrationValue(const Meter& meter) {
  return meter.calibrationStops ? stopsText(*meter.calibrationStops) : "not set";
}
void turnCalibration(Meter& meter, int clicks) {
  if (clicks == 0) return;
  // A first figure leaves the calibration lock off, so that it can be turned again.
  if (!meter.calibrationStops) meter.calibrationUnlocked = true;
  meter.calibrationStops = stepCalibration(calibrationInUse(meter), clicks);
}

// The calibration lock, which keeps the calibration's row from opening, so
// that a click and a turn made by accident change nothing. A meter with no
// calibration has nothing to lock, so its row always opens.
bool calibrationLocked(const Meter& meter) {
  return meter.calibrationStops && !meter.calibrationUnlocked;
}
Where clickCalibration(Meter& meter) {
  return calibrationLocked(meter) ? Where::SettingsList : Where::OpenRow;
}
// It has the row above the calibration's. A click flips it, as a click flips
// a camera's lock. With nothing to lock it has no value to show, and a click
// then does nothing that shows: a first figure leaves it off whichever way
// the click left it.
std::string calibrationLockValue(const Meter& meter) {
  return meter.calibrationStops ? onOrOff(calibrationLocked(meter)) : kNothingToShow;
}
Where flipCalibrationLock(Meter& meter) {
  meter.calibrationUnlocked = !meter.calibrationUnlocked;
  return Where::SettingsList;
}
// It goes back on by itself when the settings are left for the main screen,
// however they are left: by their button, or by loading a film. Going to the
// diagnostics screen and back is not leaving them.
void lockCalibrationIfLeft(Meter& meter) {
  if (meter.settings.where() == Where::MainScreen) meter.calibrationUnlocked = false;
}

// The commit the firmware was built from, or its version.
std::string commitValue(const Meter&) { return commitText(); }

// The diagnostics. Their row has no value either: it leads to the diagnostics
// screen, which starts afresh each time it is opened (lib/meter/diagnostics).
Where toDiagnostics(Meter& meter) {
  meter.diagnostics.open();
  return Where::Diagnostics;
}

// The rows, in their order: five that belong to the selected camera, and then
// those that belong to the meter. The list of settings is this table: it has
// as many rows, in this order.
const SettingRow kSettingRows[] = {
    // its name           its value             a click on it        a turn, while it is open
    {"Film",              filmValue,            toFilmList,          notTurned      },
    {"Set",               whichIsSet,           clickSet,            notTurned      },
    {"Lock",              lockValue,            flipLock,            notTurned      },
    {"Fastest",           fastestValue,         opens,               turnFastest    },
    {"Aperture",          apertureValue,        clickAperture,       turnAperture   },
    {"Custom films",      noValue,              toCustomFilmList,    notTurned      },
    {"Sleep",             sleepValue,           flipSleep,           notTurned      },
    {"Cal lock",          calibrationLockValue, flipCalibrationLock, notTurned      },
    {kCalibrationRowName, calibrationValue,     clickCalibration,    turnCalibration},
    {kCommitName,         commitValue,          onlyShows,           notTurned      },
    {"Diagnostics",       noValue,              toDiagnostics,       notTurned      },
};
const int kSettingCount = sizeof kSettingRows / sizeof kSettingRows[0];
static_assert(kSettingCount >= kRowCount, "the list of settings fills the screen's rows");

// A turn with a custom film's numbers showing changes the one the knob is on.
void turnCustomNumber(Meter& meter, int customFilm, CustomNumber number, int clicks) {
  Film& film = meter.customFilms[customFilm];
  switch (number) {
    case CustomNumber::BoxSpeed: {
      float was = film.boxSpeed;
      film.boxSpeed = stepRatedIso(film.boxSpeed, clicks);
      // A turn at the end of the scale changes nothing, and resets nothing.
      if (film.boxSpeed == was) break;
      // The rated ISO starts at box speed, so it follows in every camera
      // that has this film loaded.
      for (CameraSlot& camera : meter.cameras) camera.followBoxSpeed(customFilm, meter.customFilms);
      break;
    }
    case CustomNumber::Threshold:
      film.reciprocity.thresholdSeconds =
          stepThresholdSeconds(film.reciprocity.thresholdSeconds, clicks);
      break;
    case CustomNumber::Exponent:
      film.reciprocity.exponent = stepExponent(film.reciprocity.exponent, clicks);
      break;
  }
}

// Where a press of the settings button goes back to from each level: one level.
Where oneLevelBack(Where where) {
  switch (where) {
    case Where::CustomFilmNumbers:
      return Where::CustomFilmList;  // on the custom film whose numbers they were
    case Where::CustomFilmList:
    case Where::FilmList:  // without loading a film
    case Where::Diagnostics:
    case Where::OpenRow:
      return Where::SettingsList;  // on the row that was open, or that led there
    case Where::SettingsList:
    case Where::MainScreen:
      break;
  }
  return Where::MainScreen;
}
}  // namespace

void turnInSettings(Meter& meter, int clicks) {
  Settings& settings = meter.settings;
  switch (settings.where_) {
    case Where::MainScreen:
      break;  // lib/meter/meter turns what is on the main screen
    case Where::SettingsList:
      settings.row_ = around(settings.row_, clicks, kSettingCount);
      break;
    case Where::OpenRow:
      kSettingRows[settings.row_].turn(meter, clicks);
      break;
    case Where::FilmList:
      settings.film_ = turnFilm(settings.film_, clicks);
      break;
    case Where::CustomFilmList:
      settings.customFilm_ = around(settings.customFilm_, clicks, kCustomFilmCount);
      break;
    case Where::CustomFilmNumbers:
      turnCustomNumber(meter, settings.customFilm_, settings.customNumber_, clicks);
      break;
    case Where::Diagnostics:
      meter.diagnostics.turn(clicks);  // what a turn does there is that screen's to say
      break;
  }
}

void clickInSettings(Meter& meter) {
  Settings& settings = meter.settings;
  CameraSlot& slot = selected(meter);
  switch (settings.where_) {
    case Where::MainScreen:
      break;  // lib/meter/meter moves the knob round the main screen
    case Where::SettingsList:
      settings.where_ = kSettingRows[settings.row_].click(meter);
      // Each list opens afresh: the list of films at the film that is loaded,
      // and the list of custom films on the first of them.
      if (settings.where_ == Where::FilmList) settings.film_ = slot.film();
      if (settings.where_ == Where::CustomFilmList) settings.customFilm_ = 0;
      break;
    case Where::OpenRow:
      settings.where_ = Where::SettingsList;  // the row closes, and keeps what was turned
      break;
    case Where::FilmList:
      // The film the knob is on is loaded, and the main screen comes back.
      // Loading a different film puts the rated ISO at its box speed.
      slot.load(settings.film_, meter.customFilms);
      settings.where_ = Where::MainScreen;
      break;
    case Where::CustomFilmList:
      // A click on a custom film opens its three numbers, with the knob on the
      // first.
      settings.customNumber_ = CustomNumber::BoxSpeed;
      settings.where_ = Where::CustomFilmNumbers;
      break;
    case Where::CustomFilmNumbers:
      // There a click moves the knob on to the next, and round again, as on
      // the main screen: no number has to be opened, and the settings button
      // is the way back.
      settings.customNumber_ = static_cast<CustomNumber>(
          around(static_cast<int>(settings.customNumber_), 1, kCustomNumberCount));
      break;
    case Where::Diagnostics:
      meter.diagnostics.click();  // and a click: the settings button is the way back
      break;
  }
  lockCalibrationIfLeft(meter);
}

void pressSettingsButton(Meter& meter) {
  Settings& settings = meter.settings;
  if (settings.where_ == Where::MainScreen) {
    settings.where_ = Where::SettingsList;
    settings.row_ = 0;  // they open on their first row
  } else {
    settings.where_ = oneLevelBack(settings.where_);
    lockCalibrationIfLeft(meter);
  }
}

int settingCount() { return kSettingCount; }

Row settingRow(const Meter& meter, int row) {
  return {kSettingRows[row].name, kSettingRows[row].value(meter)};
}

Row calibrationRow(const Meter& meter) { return {kCalibrationRowName, calibrationValue(meter)}; }

bool calibrating(const Meter& meter) {
  // The open row is calibration when a turn of it is a turn of the calibration.
  return meter.settings.where() == Where::OpenRow &&
         kSettingRows[meter.settings.row()].turn == turnCalibration;
}

unsigned secondsBeforeSleep(const Meter& meter) {
  bool beingChecked = calibrating(meter) || meter.settings.where() == Where::Diagnostics;
  return beingChecked ? kCheckingSleepSeconds : kSleepSeconds;
}
