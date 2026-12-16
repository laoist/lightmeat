#include "screen.h"

#include <array>
#include <cmath>

#include "scales.h"
#include "screen_text.h"

// The commit the firmware was built from, as a short hash. Each build gives
// its own (tools/commit.py), and one that gives none says so.
#ifndef LIGHTMEAT_COMMIT
#define LIGHTMEAT_COMMIT ""
#endif
// The tests draw the row with a stand-in of this length, so no build may give more.
static_assert(sizeof(LIGHTMEAT_COMMIT) <= sizeof("1234567+"),
              "the commit is at most 7 characters and a mark");

namespace {
// What the commit is called: its row of the settings, and how it is said for
// the switch-on picture, which shows it with no name.
const char* const kCommitName = "Firmware";

std::string commitText() {
  std::string commit = LIGHTMEAT_COMMIT;
  return commit.empty() ? "unknown" : commit;
}

// The set value: an aperture, or a time. A set time of a second or less is a
// marking on the shutter scale, and a longer one is whole seconds.
std::string setValueText(const Camera& camera) {
  if (camera.set == Set::Aperture) return apertureText(camera.fNumber);
  int marking = nearestShutterSpeed(camera.seconds).marking;
  return marking > 0 ? shutterText(marking) : secondsText(camera.seconds);
}

// The result, with its leftover and reciprocity mark: the aperture when the
// time is set, and otherwise the time, as a shutter speed or an exact time. A
// time too long to give has neither a leftover nor a mark, and a result that
// is exact has no leftover.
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
  if (exposure.correctedSeconds > exposure.meteredSeconds) screen.reciprocityMark = "R";
}

// One row of the settings: its name, and its value for the selected camera.
Row settingRow(const Meter& meter, Setting setting) {
  const CameraSlot& slot = meter.cameras[meter.selectedCamera];
  const Film& film = loadedFilm(meter);
  switch (setting) {
    case Setting::Film:
      return {"Film", film.name};
    case Setting::Set:
      return {"Set", slot.camera.set == Set::Aperture ? "aperture" : "time"};
    case Setting::Lock:
      return {"Lock", slot.locked ? "on" : "off"};
    case Setting::BoxSpeed:
      return {"Box speed", isoText(film.boxSpeed)};
    case Setting::Threshold:
      return {"Threshold", secondsText(film.reciprocity.thresholdSeconds)};
    case Setting::Exponent:
      return {"Exponent", exponentText(film.reciprocity.exponent)};
    case Setting::Sleep:
      return {"Sleep", meter.sleeps ? "after " + secondsText(kSleepSeconds) : "never"};
    case Setting::Calibration:
      return {"Calibrate", stopsText(meter.calibrationStops)};
    case Setting::Commit:
      return {kCommitName, commitText()};
  }
  return {};
}

// Where the row the knob is on sits among the rows shown: in the middle, with
// the row before it above and the row after it below. The first row of a list
// has none before it and the last has none after, so there it sits at that
// end with the two rows beyond it, and the list is seen to end.
int placeInRows(bool first, bool last) { return first ? 0 : last ? kRowCount - 1 : 1; }

// The list of films, each with its box speed. lib/films knows their order: a
// new LoadedFilm is the first of them, and the one before it is the last.
ScreenText filmListText(const Meter& meter) {
  ScreenText screen{};
  screen.topLeft = "Film";
  screen.highlighted = Piece::Row;
  LoadedFilm first;
  screen.highlightedRow =
      placeInRows(meter.chosenFilm == first, meter.chosenFilm == turnFilm(first, -1));
  for (int i = 0; i < kRowCount; i++) {
    const Film& film =
        filmOf(turnFilm(meter.chosenFilm, i - screen.highlightedRow), meter.customFilms);
    screen.rows[i] = {film.name, isoText(film.boxSpeed)};
  }
  return screen;
}

// The settings are a list. The row the knob is on is highlighted, and once a
// click has opened it, only its value is.
ScreenText settingsText(const Meter& meter) {
  if (meter.settingOpen && meter.setting == Setting::Film) return filmListText(meter);
  ScreenText screen{};
  screen.topLeft = "Settings";
  screen.highlighted = meter.settingOpen ? Piece::RowValue : Piece::Row;
  int place = static_cast<int>(meter.setting);  // the first and last rows are always there
  screen.highlightedRow = placeInRows(place == 0, place == kSettingCount - 1);
  for (int i = 0; i < kRowCount; i++) {
    screen.rows[i] =
        settingRow(meter, turnSetting(meter, meter.setting, i - screen.highlightedRow));
  }
  // While calibration is open the EV of the held reading shows at the right of
  // the top line, to be turned until it matches a reference. It is shown
  // nowhere else.
  if (meter.settingOpen && meter.setting == Setting::Calibration && meter.hasReading &&
      !readingTooDark(meter)) {
    screen.topRight = "EV " + evText(readingEv(meter));
  }
  return screen;
}

// Every piece of a screen but its rows, in the order it is read out. The one
// list of them: a new piece goes in here to be compared and to be said.
std::array<std::string, 7> pieces(const ScreenText& screen) {
  return {screen.topLeft, screen.topRight, screen.middleLeft,     screen.middleRight,
          screen.large,   screen.leftover, screen.reciprocityMark};
}
}  // namespace

ScreenText screenText(const Meter& meter) {
  if (meter.inSettings) return settingsText(meter);
  const Camera& camera = meter.cameras[meter.selectedCamera].camera;
  ScreenText screen{};

  screen.topLeft = std::to_string(meter.selectedCamera + 1) + " " + loadedFilm(meter).name;
  screen.topRight = isoText(camera.ratedIso);
  screen.middleLeft = setValueText(camera);
  // No compensation is left out, except while the knob is on it: the highlight
  // needs something to sit on.
  long compensationThirds = std::lround(camera.compensationStops * 3.0f);
  if (compensationThirds != 0 || meter.field == Field::Compensation) {
    screen.middleRight = thirdsText(compensationThirds);
  }
  if (!meter.hasReading) {
    screen.large = "--";
  } else if (readingTooDark(meter)) {
    screen.large = "too dark";
  } else {
    fillInResult(screen, camera, currentExposure(meter));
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
  std::string& waiting = meter.inSettings ? screen.topRight : screen.large;
  waiting = sensorFound ? "..." : "no sensor";
  screen.leftover = screen.reciprocityMark = "";
  return screen;
}

ScreenText switchOnText() {
  ScreenText screen{};
  screen.mark = true;
  screen.topRight = commitText();
  screen.large = "lightmeat";
  return screen;
}

bool operator==(const ScreenText& one, const ScreenText& other) {
  for (int i = 0; i < kRowCount; i++) {
    if (one.rows[i].name != other.rows[i].name || one.rows[i].value != other.rows[i].value) {
      return false;
    }
  }
  return pieces(one) == pieces(other) && one.mark == other.mark &&
         one.highlighted == other.highlighted && one.highlightedRow == other.highlightedRow;
}

std::string screenWords(const ScreenText& screen) {
  // The switch-on picture is said as its name and then its commit, which is
  // named, since nothing on the screen says what it is. The mark has no words.
  if (screen.mark) return screen.large + ", " + kCommitName + " " + screen.topRight + ", ";
  std::string words;
  for (const std::string& piece : pieces(screen)) {
    if (!piece.empty()) words += piece + ", ";
  }
  for (int i = 0; i < kRowCount; i++) {
    const Row& row = screen.rows[i];
    if (row.name.empty()) continue;
    words += row.name + " " + row.value;
    if (i == screen.highlightedRow && screen.highlighted == Piece::Row) words += " (highlighted)";
    if (i == screen.highlightedRow && screen.highlighted == Piece::RowValue) words += " (open)";
    words += ", ";
  }
  return words;
}

std::string asleepWords() { return "The meter is asleep."; }

std::string offWords() { return "The meter is switched off."; }
