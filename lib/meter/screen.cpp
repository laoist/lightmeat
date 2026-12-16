#include "screen.h"

#include <array>
#include <cmath>

#include "scales.h"
#include "screen_text.h"

namespace {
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

// The settings show one item at a time: its name small, and its value in the
// medium size, which is the largest that fits the longest film name.
ScreenText settingsText(const Meter& meter) {
  const Camera& camera = meter.cameras[meter.selectedCamera].camera;
  const Film& film = loadedFilm(meter);
  ScreenText screen{};
  screen.topLeft = "Settings";
  screen.highlighted = Piece::Value;
  switch (meter.setting) {
    case Setting::Set:
      screen.middleLeft = "Set";
      screen.value = camera.set == Set::Aperture ? "aperture" : "time";
      break;
    case Setting::Film:
      screen.middleLeft = "Film";
      screen.value = film.name;
      break;
    case Setting::BoxSpeed:
      screen.middleLeft = "Box speed";
      screen.value = isoText(film.boxSpeed);
      break;
    case Setting::Threshold:
      screen.middleLeft = "Threshold";
      screen.value = secondsText(film.reciprocity.thresholdSeconds);
      break;
    case Setting::Exponent:
      screen.middleLeft = "Exponent";
      screen.value = exponentText(film.reciprocity.exponent);
      break;
    case Setting::Sleep:
      screen.middleLeft = "Sleep";
      screen.value = meter.sleeps ? "after " + secondsText(kSleepSeconds) : "never";
      break;
    case Setting::Calibration:
      screen.middleLeft = "Calibrate";
      screen.value = stopsText(meter.calibrationStops);
      if (meter.hasReading && !readingTooDark(meter)) {
        screen.middleRight = "EV " + evText(readingEv(meter));
      }
      break;
  }
  return screen;
}

// Every piece of a screen, in the order it is read out. The one list of them:
// a new piece goes in here to be compared and to be said.
std::array<std::string, 8> pieces(const ScreenText& screen) {
  return {screen.topLeft, screen.topRight, screen.middleLeft, screen.middleRight,
          screen.large,   screen.value,    screen.leftover,   screen.reciprocityMark};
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
  screen.large = sensorFound ? "..." : "no sensor";
  screen.leftover = screen.reciprocityMark = screen.value = "";
  return screen;
}

bool operator==(const ScreenText& one, const ScreenText& other) {
  return pieces(one) == pieces(other) && one.highlighted == other.highlighted;
}

std::string screenWords(const ScreenText& screen) {
  std::string words;
  for (const std::string& piece : pieces(screen)) {
    if (!piece.empty()) words += piece + ", ";
  }
  return words;
}

std::string asleepWords() { return "The meter is asleep."; }
