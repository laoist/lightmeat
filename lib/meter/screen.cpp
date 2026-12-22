// SPDX-License-Identifier: GPL-3.0-or-later

#include "screen.h"

#include <cmath>

#include "scales.h"
#include "screen_text.h"

// What the firmware's build is known by: a short text that the build gives
// (tools/commit.py). For most builds it is the commit, as a short hash, which
// it is named for. A build made at a release gives its version instead, as
// "v0.3.0". The meter shows whichever it is given, and a build that gives
// none says so.
#ifndef LIGHTMEAT_COMMIT
#define LIGHTMEAT_COMMIT ""
#endif
// The row has room for 9 characters and no more, and a test draws that many
// (test_display), so no build may give more.
static_assert(sizeof(LIGHTMEAT_COMMIT) <= sizeof("v99.99.99"),
              "the commit or the version is at most 9 characters");

std::string commitText() {
  std::string commit = LIGHTMEAT_COMMIT;
  return commit.empty() ? "unknown" : commit;
}

std::string evPiece(float ev) { return "EV " + evText(ev); }

const char* noLightWords(Reading::Kind kind) {
  switch (kind) {
    case Reading::Kind::Light:
      break;
    case Reading::Kind::TooDark:
      return "too dark";
    case Reading::Kind::TooBright:
      return "too bright";
    case Reading::Kind::Unsteady:
      return "unsteady";
    case Reading::Kind::NoAnswer:
      return "no sensor";
  }
  return "";
}

namespace {
// The three marks that go beside a result, one at a time and in one place.
// The reciprocity mark says that reciprocity correction has lengthened the
// time. The other two are for a time the meter cannot stand behind, since the
// film's figures do not reach that far, and which of them shows follows from
// what the meter did to the time (docs/adr/0012). The doubt mark is beside a
// time it lengthened, as the film's last figures go: a guess, out either way.
// The shortfall mark is beside a time it did not lengthen, for want of any
// figures: too short, and by an amount nobody publishes.
const char* const kReciprocityMark = "R";
const char* const kDoubtMark = "R?";
const char* const kShortfallMark = "+?";
// The shortfall mark is two signs and no letter, so this is what it is in
// words: only someone who cannot see the screen is given them. They name the
// film, since a leftover may be said just before them, and that is the
// setting's.
const char* const kShortfallWords = "film needs more exposure by an unknown amount";

// The battery mark is a picture, so this is what it is in words: only someone
// who cannot see the screen is given them.
const char* const kBatteryLowWords = "battery low";

// A set time up to this long is written in seconds, so a minute is "60s".
const float kWrittenInSecondsTo = 60.0f;

// The set value: an aperture, or a time. A set time of a second or less is a
// marking on the shutter scale. A longer one is whole seconds, and past a
// minute whole minutes or whole hours.
std::string setValueText(const Camera& camera) {
  if (camera.set == Set::Aperture) return apertureText(camera.fNumber);
  int marking = nearestShutterSpeed(camera.seconds).marking;
  if (marking > 0) return shutterText(marking);
  return camera.seconds > kWrittenInSecondsTo ? minutesOrHoursText(camera.seconds)
                                              : secondsText(camera.seconds);
}

// The result, with its leftover and its mark: the aperture when the time is
// set, and otherwise the time, as a shutter speed or an exact time. A time too
// long to give has neither a leftover nor a mark, and a result that is exact
// has no leftover.
void fillInResult(ScreenText& screen, const Camera& camera, const Exposure& exposure) {
  if (exposure.tooLong) {
    screen.large = "too long";
    return;
  }
  if (camera.set == Set::Time) {
    screen.large = apertureText(exposure.fNumber);
  } else if (exposure.shutterDenominator > 0) {
    screen.large = shutterText(exposure.shutterDenominator);
  } else {
    screen.large = timeText(exposure.correctedSeconds);
  }
  if (exposure.leftoverThirds != 0) screen.leftover = thirdsText(exposure.leftoverThirds);
  bool lengthened = exposure.correctedSeconds > exposure.meteredSeconds;
  if (exposure.inDoubt) {
    screen.resultMark = lengthened ? kDoubtMark : kShortfallMark;
  } else if (lengthened) {
    screen.resultMark = kReciprocityMark;
  }
}

// Puts a list's rows on the screen. The row the knob is on sits in the middle,
// with the row before it above and the row after it below. The first row of a
// list has none before it and the last has none after, so there it sits at
// that end with the two rows beyond it, and the list is seen to end. `rowAt`
// gives the row that many on from the one the knob is on.
template <class RowAt>
void showRows(ScreenText& screen, bool onFirst, bool onLast, RowAt rowAt) {
  screen.highlightedRow = onFirst ? 0 : onLast ? kRowCount - 1 : 1;
  for (int i = 0; i < kRowCount; i++) screen.rows[i] = rowAt(i - screen.highlightedRow);
}

// A film as a row of a list: its name, and its box speed as its value.
Row filmRow(const Film& film) { return {film.name, isoText(film.boxSpeed)}; }

// A custom film's three numbers, under its name, in the order a click goes
// through them. They are the three rows a list has room for, and none has to
// be opened: the value the knob is on is highlighted, and turning changes it.
static_assert(kCustomNumberCount == kRowCount, "a custom film's numbers are a screen of rows");
ScreenText customFilmText(const Meter& meter) {
  const Film& film = meter.customFilms[meter.settings.customFilm()];
  ScreenText screen{};
  screen.topLeft = film.name;
  screen.rows[static_cast<int>(CustomNumber::BoxSpeed)] = {"Box speed", isoText(film.boxSpeed)};
  screen.rows[static_cast<int>(CustomNumber::Threshold)] = {
      "Threshold", secondsText(film.reciprocity.thresholdSeconds)};
  screen.rows[static_cast<int>(CustomNumber::Exponent)] = {
      "Exponent", exponentText(film.reciprocity.exponent)};
  screen.highlighted = Piece::RowValue;
  screen.highlightedRow = static_cast<int>(meter.settings.customNumber());
  return screen;
}

// The list of custom films, each with its box speed as the list of films has
// it. It has no place at the right of its top line: there are only four. Its
// name is shorter than its row's, to leave room beside it for "no sensor".
static_assert(kCustomFilmCount >= kRowCount, "the list of custom films fills its rows");
ScreenText customFilmListText(const Meter& meter) {
  int on = meter.settings.customFilm();
  ScreenText screen{};
  screen.topLeft = "Custom";
  screen.highlighted = Piece::Row;
  showRows(screen, on == 0, on == kCustomFilmCount - 1,
           [&](int rowsOn) { return filmRow(meter.customFilms[on + rowsOn]); });
  return screen;
}

// The list of films, each with its box speed. lib/films knows their order: a
// new LoadedFilm is the first of them, and the one before it is the last.
ScreenText filmListText(const Meter& meter) {
  LoadedFilm on = meter.settings.film();
  ScreenText screen{};
  screen.topLeft = "Film";
  // The list is long, so it says how far through it the knob is.
  screen.topRight = placeText(placeInFilms(on), filmCount());
  screen.highlighted = Piece::Row;
  LoadedFilm first;
  showRows(screen, on == first, on == turnFilm(first, -1), [&](int rowsOn) {
    return filmRow(filmOf(turnFilm(on, rowsOn), meter.customFilms));
  });
  return screen;
}

// The settings are a list. The row the knob is on is highlighted, and once a
// click has opened it, only its value is.
ScreenText settingsText(const Meter& meter) {
  ScreenText screen{};
  screen.topLeft = "Settings";
  screen.highlighted = meter.settings.where() == Where::OpenRow ? Piece::RowValue : Piece::Row;
  int on = meter.settings.row();
  showRows(screen, on == 0, on == settingCount() - 1,
           [&](int rowsOn) { return settingRow(meter, on + rowsOn); });
  // While calibration is open the EV of the held reading shows at the right of
  // the top line, to be turned until it matches a reference. The held
  // reading's EV is shown nowhere else.
  if (std::optional<float> ev = readingEv(meter); ev && calibrating(meter)) {
    screen.topRight = evPiece(*ev);
  }
  return screen;
}

}  // namespace

ScreenText screenText(const Meter& meter, bool warningsTurn) {
  switch (meter.settings.where()) {
    case Where::MainScreen:
      break;
    case Where::SettingsList:
    case Where::OpenRow:
      return settingsText(meter);
    case Where::FilmList:
      return filmListText(meter);
    case Where::CustomFilmList:
      return customFilmListText(meter);
    case Where::CustomFilmNumbers:
      return customFilmText(meter);
    case Where::Diagnostics:
      return meter.diagnostics.text(calibrationInUse(meter), calibrationRow(meter), meter.battery);
  }
  const Camera& camera = meter.cameras[meter.selectedCamera].values();
  ScreenText screen{};

  screen.topLeft = std::to_string(meter.selectedCamera + 1) + " " + loadedFilm(meter).name;
  screen.topRight = isoText(camera.ratedIso);
  // A low battery: the battery mark has the rated ISO's place at its turn,
  // and never while the knob is on the ISO, which is then being changed.
  screen.batteryLow = meter.battery.low();
  screen.batteryMark = screen.batteryLow && warningsTurn && meter.field != Field::RatedIso;
  // A store that failed, in the same way: in the camera and film's place, and
  // never while the knob is on the camera.
  screen.storeFailed = meter.diagnostics.storeFailed();
  screen.storeFailedShows = screen.storeFailed && warningsTurn && meter.field != Field::Camera;
  // A calibration that was lost, in the same place whenever that is not up.
  screen.calibrationLost = meter.calibration.isLost();
  screen.calibrationLostShows =
      screen.calibrationLost && !screen.storeFailedShows && meter.field != Field::Camera;
  screen.middleLeft = setValueText(camera);
  // No compensation is left out, except while the knob is on it: the highlight
  // needs something to sit on.
  long compensationThirds = std::lround(camera.compensationStops * 3.0f);
  if (compensationThirds != 0 || meter.field == Field::Compensation) {
    screen.middleRight = thirdsText(compensationThirds);
  }
  // With no result, it says why there is none: no reading yet, or what
  // became of the last one.
  if (std::optional<Exposure> result = currentExposure(meter)) {
    fillInResult(screen, camera, *result);
  } else {
    screen.large = meter.reading ? noLightWords(meter.reading->kind()) : kNothingToShow;
  }

  switch (meter.field) {
    case Field::SetValue:
      screen.highlighted = Piece::MiddleLeft;
      break;
    case Field::Compensation:
      screen.highlighted = Piece::MiddleRight;
      break;
    case Field::RatedIso:
      screen.highlighted = Piece::TopRight;
      break;
    case Field::Camera:
      screen.highlighted = Piece::TopLeft;
      break;
  }
  return screen;
}

ScreenText waitingText(const Meter& meter, bool sensorFound) {
  ScreenText screen = screenText(meter);
  // A list has no result to give way, so there it goes at the right of the
  // top line.
  std::string& waiting =
      meter.settings.where() == Where::MainScreen ? screen.large : screen.topRight;
  waiting = sensorFound ? kBeingTaken : noLightWords(Reading::Kind::NoAnswer);
  screen.leftover = screen.resultMark = "";
  return screen;
}

ScreenText switchOnText() {
  ScreenText screen{};
  screen.mark = true;
  screen.topRight = commitText();
  screen.large = "lightmeat";
  return screen;
}

ScreenText asleepText() {
  ScreenText screen{};
  screen.dark = Dark::Asleep;
  return screen;
}

ScreenText offText() {
  ScreenText screen{};
  screen.dark = Dark::Off;
  return screen;
}

bool operator==(const ScreenText& one, const ScreenText& other) {
  for (int i = 0; i < kRowCount; i++) {
    if (one.rows[i].name != other.rows[i].name || one.rows[i].value != other.rows[i].value) {
      return false;
    }
  }
  for (const ScreenPiece& piece : kScreenPieces) {
    if (one.*piece.text != other.*piece.text) return false;
  }
  return one.mark == other.mark && one.batteryLow == other.batteryLow &&
         one.batteryMark == other.batteryMark && one.storeFailed == other.storeFailed &&
         one.storeFailedShows == other.storeFailedShows &&
         one.calibrationLost == other.calibrationLost &&
         one.calibrationLostShows == other.calibrationLostShows && one.dark == other.dark &&
         one.highlighted == other.highlighted &&
         one.highlightedRow == other.highlightedRow;
}

std::string rowWords(const Row& row) {
  return row.value.empty() ? row.name : row.name + " " + row.value;
}

std::string screenWords(const ScreenText& screen) {
  if (screen.dark == Dark::Asleep) return "The meter is asleep.";
  if (screen.dark == Dark::Off) return "The meter is switched off.";
  // The switch-on picture is said as its name and then its commit or version,
  // which is named, since nothing on the screen says what it is. The mark has
  // no words.
  if (screen.mark) return screen.large + ", " + kCommitName + " " + screen.topRight + ", ";
  std::string words;
  for (const ScreenPiece& piece : kScreenPieces) {
    const std::string& text = screen.*piece.text;
    if (text.empty()) continue;
    bool shortfall = piece.text == &ScreenText::resultMark && text == kShortfallMark;
    words += shortfall ? kShortfallWords : text;
    if (piece.knobPlace == screen.highlighted) words += " (highlighted)";
    words += ", ";
  }
  // A low battery is said whichever of the rated ISO and the battery mark has
  // the top right place, and the ISO is said above at both, so that the words
  // do not change each time the two change places.
  if (screen.batteryLow) words += kBatteryLowWords + std::string(", ");
  // So are a calibration that was lost and a store that failed, with the camera
  // and film said above.
  if (screen.calibrationLost) words += kCalibrationLost + std::string(", ");
  if (screen.storeFailed) words += kStoreFailed + std::string(", ");
  for (int i = 0; i < kRowCount; i++) {
    const Row& row = screen.rows[i];
    if (row.name.empty()) continue;
    words += rowWords(row);
    if (i == screen.highlightedRow && screen.highlighted == Piece::Row) words += " (highlighted)";
    if (i == screen.highlightedRow && screen.highlighted == Piece::RowValue) words += " (open)";
    words += ", ";
  }
  return words;
}
