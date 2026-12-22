// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <optional>
#include <string>

#include "meter.h"

// What the screen shows for the meter's state: pieces of text, each with its
// own fixed place and size, and which one the knob is on. The code that draws
// the screen only has to place them.
//
// Every word the meter shows, and every choice of what to show, is made in
// here, but for two things. A row of the settings has its name and value come
// with the row, from lib/meter/settings. And the diagnostics screen comes
// whole from lib/meter/diagnostics, which has everything that screen is. Only
// the writing of a number is left to lib/screen_text.
enum class Piece {
  TopLeft,
  TopRight,
  MiddleLeft,
  MiddleRight,
  Row,       // a whole row of a list
  RowValue,  // the value of a row, which turning changes
};

// One row of a list: a name at the left and its value, if it has one, at the right.
struct Row {
  std::string name, value;
};

// A list shows this many rows at a time: the one the knob is on, the row
// before it and the row after it.
const int kRowCount = 3;

// Whether a screen is dark, and why: the meter is asleep, or it is switched
// off. Either looks the same, and they are told apart for whoever cannot see
// the screen (screenWords).
enum class Dark { No, Asleep, Off };

// What the screen says when the board's memory did not keep the meter.
inline constexpr const char* kStoreFailed = "Store failed";
// And when the meter's calibration could not be got back from it.
inline constexpr const char* kCalibrationLost = "Cal not read";

struct ScreenText {
  std::string topLeft, topRight, middleLeft, middleRight, large;
  std::string leftover;         // small, beside the large piece
  // Small, beside the large piece: the reciprocity mark, the doubt mark or the
  // shortfall mark.
  std::string resultMark;
  // A list: the settings, the films, the custom films, or one custom film's
  // numbers. Its rows take the place of everything under the top line, and
  // the main screen has none. The diagnostics screen is no list, and puts its
  // three lines under the top one in the same places.
  Row rows[kRowCount];
  // The project's mark (docs/brand.md), drawn in the top left corner. Only the
  // switch-on picture has it, with the top right and large pieces and no others.
  bool mark;
  // The battery is low, and this screen is the one to say so: the main screen.
  // (The diagnostics screen says it in a line of its own.) It is said in
  // words for as long as it is so, and drawn only as the battery mark.
  bool batteryLow;
  // The battery mark stands in the top right piece's place, which is then not
  // drawn: a small battery on its side with one bar left in it. It takes turns
  // with that piece, so a screen has it only while batteryLow, and only at
  // the battery mark's turn.
  bool batteryMark;
  // The meter's last store failed, and this is the main screen: said in words
  // for as long as it is so, as a low battery is.
  bool storeFailed;
  // kStoreFailed stands in the top left piece's place, which is then not
  // drawn. It has the same turn as the battery mark, at the other end of the
  // line, so a screen has it only while storeFailed.
  bool storeFailedShows;
  // The meter's calibration was lost (lib/meter/calibration), so its results
  // are out, and this is the main screen: said in words for as long as it is so.
  bool calibrationLost;
  // kCalibrationLost stands in the top left piece's place, which is then not
  // drawn. It takes no turns, since every result is out: only kStoreFailed, at
  // its turn, and the knob on the camera take it away.
  bool calibrationLostShows;
  // The screen is dark, and has nothing on it: only the two screens the meter
  // shows before it sleeps are (asleepText, offText), and it shows no other
  // after one until it has slept. What shows a screen puts a dark one out,
  // to save the battery.
  Dark dark;
  Piece highlighted;
  int highlightedRow;  // which of the rows, when the highlight is on a row or its value
};

// The pieces of a screen other than its rows and the mark, in the order they
// are read out. The one list of them: a new piece goes in here, and what
// compares two screens, what says a screen in words and what draws the guide's
// pictures (tools/draw_screens.cpp) all find it. lib/display, which gives each
// piece its place and its size, counts them and will not build until it has
// placed the new one.
//
// Each has the name of its field, which is what a picture's label calls it,
// and where the highlight is when the knob is on it. The knob is never on the
// result or on what is beside it.
struct ScreenPiece {
  const char* name;
  std::string ScreenText::* text;
  std::optional<Piece> knobPlace;
};
inline constexpr ScreenPiece kScreenPieces[] = {
    {"topLeft",     &ScreenText::topLeft,     Piece::TopLeft    },
    {"topRight",    &ScreenText::topRight,    Piece::TopRight   },
    {"middleLeft",  &ScreenText::middleLeft,  Piece::MiddleLeft },
    {"middleRight", &ScreenText::middleRight, Piece::MiddleRight},
    {"large",       &ScreenText::large,       std::nullopt      },
    {"leftover",    &ScreenText::leftover,    std::nullopt      },
    {"resultMark",  &ScreenText::resultMark,  std::nullopt      },
};

// Whether two screens show the same: every piece, the highlight, and whether
// and why it is dark.
bool operator==(const ScreenText& one, const ScreenText& other);

// The screen as the meter is. The main screen's top line has three warnings: a
// low battery, by the battery mark in the rated ISO's place, and in the camera
// and film's, that the last store failed and that the calibration was lost. The
// first two take turns with what they stand in for, both at once. The third is
// steady. Whose turn it is comes from what keeps the turns by
// the clock (lib/meter/showing), and with none named it is not the warnings'.
// Whether each then shows is said here.
ScreenText screenText(const Meter& meter, bool warningsTurn = false);

// What the screen shows while a reading is being taken, which takes up to
// two seconds in the dark, or when a reading is asked for and the
// sensor gives no answer. It never has a warning's turn.
ScreenText waitingText(const Meter& meter, bool sensorFound);

// The switch-on picture, shown when the meter is switched on: the mark, with
// the firmware's commit or version small beside it and the meter's name large
// under them.
ScreenText switchOnText();

// The dark screen, shown before the meter sleeps: nothing is on it, and it
// says that the meter is asleep.
ScreenText asleepText();
// And before a sleep that only the power switch ends: the same dark screen,
// which says that the meter is switched off.
ScreenText offText();

// Words that a row of the settings, or the diagnostics screen, shares with the
// rest of the screen. The rows themselves, each with its name and its value,
// are in lib/meter/settings.
//
// What stands where there is nothing to show: a result before the first
// reading, a camera's aperture in the settings while its time is set, the
// calibration lock on a meter with no calibration, and the sensor's figures
// on the diagnostics screen when there is no sensor.
constexpr const char* kNothingToShow = "--";
// What the commit or version is called: its row of the settings, and how it is
// said for the switch-on picture, which shows it with no name.
constexpr const char* kCommitName = "Firmware";
// What the firmware's build is known by: the commit it was built from, as a
// short hash, or its version if the build gave that in the commit's place, or
// "unknown".
std::string commitText();

// What stands for a reading while it is being taken. The main screen, the
// lists and the diagnostics screen all say it.
constexpr const char* kBeingTaken = "...";
// And once it is over with no light: the words for each of the four ways
// that happens (lib/sensor), "too dark", "too bright", "unsteady" and "no
// sensor". They go where its result or its EV would. A light has none. This
// is the one place a reading that is not a light is put into words.
const char* noLightWords(Reading::Kind kind);
// An EV, as it is shown wherever it is: with calibration open, and on the
// diagnostics screen.
std::string evPiece(float ev);

// A row in words: its name, and then its value if it has one.
std::string rowWords(const Row& row);

// A screen as one line of words, for someone who cannot see it: each piece
// that says something, in reading order, with a comma after it. A row of a
// list is one piece, as rowWords gives it. The row the knob is on is said to
// be highlighted, or open when only its value is and turning changes it. The
// shortfall mark, "+?", has no letter in it and is said as what it means. A
// dark screen is said as why it is dark: that the meter is asleep, or that it
// is switched off.
std::string screenWords(const ScreenText& screen);
