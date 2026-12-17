#include "screen.h"

#include <array>
#include <cmath>

#include "scales.h"
#include "screen_text.h"
#include "sensor.h"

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

namespace {
// What stands for a reading: while one is being taken, when there is no sensor
// to take it, and when the light is too dark to read reliably. The main
// screen, the lists and the diagnostics screen all say them.
const char* const kBeingTaken = "...";
const char* const kNoSensor = "no sensor";
const char* const kTooDark = "too dark";

// The two marks that go beside a result. The reciprocity mark says that
// reciprocity correction has lengthened the time. The doubt mark takes its
// place when the meter cannot stand behind the time, lengthened or not: the
// film's figures do not reach that far.
const char* const kReciprocityMark = "R";
const char* const kDoubtMark = "R?";

// An EV, as it is shown wherever it is: with calibration open, and on the
// diagnostics screen.
std::string evPiece(float ev) { return "EV " + evText(ev); }

// The set value: an aperture, or a time. A set time of a second or less is a
// marking on the shutter scale, and a longer one is whole seconds.
std::string setValueText(const Camera& camera) {
  if (camera.set == Set::Aperture) return apertureText(camera.fNumber);
  int marking = nearestShutterSpeed(camera.seconds).marking;
  return marking > 0 ? shutterText(marking) : secondsText(camera.seconds);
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
  if (exposure.inDoubt) {
    screen.resultMark = kDoubtMark;
  } else if (exposure.correctedSeconds > exposure.meteredSeconds) {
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
  if (calibrating(meter) && meter.hasReading && !readingTooDark(meter)) {
    screen.topRight = evPiece(readingEv(meter));
  }
  return screen;
}

// A control on the diagnostics screen: its name, and after it a star while it
// is closed and a dash while it is open.
std::string controlText(const std::string& name, bool closed) {
  return name + (closed ? " *" : " -");
}

// The reading button's name there, which is also how it is named as what woke
// the meter.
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

// The diagnostics screen, for building and checking a meter: what the parts
// say, as the meter was last told (lib/meter/meter.h). It has four lines and
// no name, to have room for them: the light, the two buttons, the knob, and
// what woke the meter. It uses the places a list has, and nothing on it is
// highlighted, since the knob is on nothing there.
ScreenText diagnosticsText(const Meter& meter) {
  const Diagnostics& seen = meter.diagnostics;
  ScreenText screen{};
  // The light on the sensor, and the EV it makes: with the calibration, and
  // before the film, the rated ISO or compensation come into it.
  switch (seen.light) {
    case Light::Awaited:
      screen.topLeft = kBeingTaken;
      break;
    case Light::NoSensor:
      screen.topLeft = kNoSensor;
      break;
    case Light::Known:
      screen.topLeft = luxText(seen.lux) + " lux";
      screen.topRight =
          tooDark(seen.lux) ? kTooDark : evPiece(evFromLux(seen.lux, meter.calibrationStops));
      break;
  }
  const ControlStates& controls = seen.controls;
  screen.rows[0] = {controlText(kReadingButtonName, controls.readingButton),
                    controlText("Settings", controls.settingsButton)};
  // The knob: its push, its two turning contacts, and the clicks it has been
  // turned since the screen opened.
  screen.rows[1] = {controlText("Push", controls.knobPush) + " " +
                        controlText("A", controls.knobA) + " " + controlText("B", controls.knobB),
                    countText(seen.clicks)};
  screen.rows[2] = {"Woken by", wokeText(meter.woke)};
  // A screen cannot say that nothing is highlighted, so the highlight is on a
  // piece that says nothing.
  screen.highlighted = Piece::MiddleLeft;
  return screen;
}

// Every piece of a screen but its rows, in the order it is read out. The one
// list of them: a new piece goes in here to be compared and to be said.
std::array<std::string, 7> pieces(const ScreenText& screen) {
  return {screen.topLeft, screen.topRight, screen.middleLeft,     screen.middleRight,
          screen.large,   screen.leftover, screen.resultMark};
}
}  // namespace

ScreenText screenText(const Meter& meter) {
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
      return diagnosticsText(meter);
  }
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
    screen.large = kNothingToShow;
  } else if (readingTooDark(meter)) {
    screen.large = kTooDark;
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
  std::string& waiting =
      meter.settings.where() == Where::MainScreen ? screen.large : screen.topRight;
  waiting = sensorFound ? kBeingTaken : kNoSensor;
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

bool operator==(const ScreenText& one, const ScreenText& other) {
  for (int i = 0; i < kRowCount; i++) {
    if (one.rows[i].name != other.rows[i].name || one.rows[i].value != other.rows[i].value) {
      return false;
    }
  }
  return pieces(one) == pieces(other) && one.mark == other.mark &&
         one.highlighted == other.highlighted && one.highlightedRow == other.highlightedRow;
}

std::string rowWords(const Row& row) {
  return row.value.empty() ? row.name : row.name + " " + row.value;
}

std::string screenWords(const ScreenText& screen) {
  // The switch-on picture is said as its name and then its commit or version,
  // which is named, since nothing on the screen says what it is. The mark has
  // no words.
  if (screen.mark) return screen.large + ", " + kCommitName + " " + screen.topRight + ", ";
  std::string words;
  for (const std::string& piece : pieces(screen)) {
    if (!piece.empty()) words += piece + ", ";
  }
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

std::string asleepWords() { return "The meter is asleep."; }

std::string offWords() { return "The meter is switched off."; }
