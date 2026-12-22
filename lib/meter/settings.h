// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "films.h"

// The settings: where the meter is in them, and what each row of them is.
// lib/meter/meter hands the knob on to here once the settings are open, and
// lib/meter/screen and lib/meter/run ask here where the meter is. What the
// rows change is the meter's own and is not in here: a camera's values, the
// sleep setting, the calibration and whether its lock is off. Vocabulary
// follows GLOSSARY.md; behaviour follows docs/spec-v1.md, "Screen and
// controls".

struct Meter;
struct Row;  // one row of a list on the screen: lib/meter/screen.h

// Where the meter is: on the main screen, or at one of the levels of its
// settings.
enum class Where {
  MainScreen,
  SettingsList,       // the list of rows, with the knob on one of them
  OpenRow,            // that row, open: turning changes its value
  FilmList,           // the list of films, which the film row leads to
  CustomFilmList,     // the list of custom films, which their row leads to
  CustomFilmNumbers,  // one custom film's three numbers
  Diagnostics,        // the diagnostics screen, which the last row leads to
};

// A custom film's numbers, in the order a click goes through them.
enum class CustomNumber { BoxSpeed, Threshold, Exponent };
const int kCustomNumberCount = 3;

// Where the meter is in its settings, and what the knob is on there. A new one
// is on the main screen. Only the knob and the settings button move it, through
// the three functions under it, so it is never anywhere they cannot reach.
class Settings {
 public:
  Where where() const { return where_; }

  // What the knob is on. Each is for the levels named beside it, and says
  // nothing at any other.
  int row() const { return row_; }           // SettingsList, OpenRow: the row, counted from 0
  LoadedFilm film() const { return film_; }  // FilmList: the film, which is not loaded until a click
  // CustomFilmList, CustomFilmNumbers: the custom film, counted from 0. No
  // camera has to have it loaded.
  int customFilm() const { return customFilm_; }
  CustomNumber customNumber() const { return customNumber_; }  // CustomFilmNumbers: which of them

 private:
  Where where_ = Where::MainScreen;
  int row_ = 0;
  LoadedFilm film_;
  int customFilm_ = 0;
  CustomNumber customNumber_ = CustomNumber::BoxSpeed;
  // CustomFilmNumbers: the cameras that were at the film's box speed when its
  // numbers were opened, a bit to each. They follow it, and no other does,
  // whatever ISO the box speed is turned past.
  unsigned atBoxSpeed_ = 0;

  friend void turnInSettings(Meter& meter, int clicks);
  friend void clickInSettings(Meter& meter);
  friend void pressSettingsButton(Meter& meter);
};

// A turn and a click of the knob anywhere but on the main screen. In the list
// of settings a turn moves the highlight, through the rows and round to the
// first again, and a click does what the row the knob is on says. In a list of
// films a turn only moves through it: no film is loaded until a click. On the
// diagnostics screen both are handed on to that screen, which says what they
// do there (lib/meter/diagnostics): nothing that changes a setting.
void turnInSettings(Meter& meter, int clicks);
void clickInSettings(Meter& meter);

// A press of the settings button. On the main screen it opens the settings, on
// their first row. In them it goes back one level: from an open row to the
// list, from the list of films to the settings without loading a film, from a
// custom film's numbers to the list of custom films and from that to the
// settings, from the diagnostics screen to the settings, and from the settings
// to the main screen.
void pressSettingsButton(Meter& meter);

// The calibration lock is worked by those three too. It is the meter's, and its
// rules are in lib/meter/calibration. While it is on, a click on calibration's
// row opens nothing. A click on its own row, the one above, flips it. It goes
// back on whenever the settings are left for the main screen: by their button
// from the list, and by the click that loads a film. A meter with no
// calibration has nothing to lock: its row always opens, and its first figure
// leaves the calibration lock off until the settings are left.

// The rows of the settings, in their order: how many there are, and each one
// as the screen shows it, with its name and its value for the selected camera
// or for the meter. `row` is counted from 0. What a row is, what a click on it
// does and what a turn does while it is open are written once, with the row,
// in settings.cpp.
int settingCount();
Row settingRow(const Meter& meter, int row);

// Calibration's row, as the list shows it: its name, and the calibration as
// its value, "not set" on a meter that has none, or "not read" on one whose
// calibration was lost. The diagnostics screen
// says what the calibration is with this row, so the two never differ
// (lib/meter/diagnostics).
Row calibrationRow(const Meter& meter);

// Whether calibration is open: the meter is in its row, and turning changes
// it. The EV of the held reading shows then, and the meter waits longer before
// it sleeps.
bool calibrating(const Meter& meter);

// How long the meter waits, untouched, before it sleeps, where it is now:
// longer where it is being checked against something else, which is with
// calibration open and on the diagnostics screen. Whether it sleeps at all is
// the meter's own setting.
unsigned secondsBeforeSleep(const Meter& meter);
