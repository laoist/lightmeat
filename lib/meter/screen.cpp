#include "screen.h"

#include <cstdio>

#include "screen_text.h"

namespace {
std::string formatted(const char* format, double value) {
  char text[16];
  std::snprintf(text, sizeof text, format, value);
  return text;
}

// The settings show one item at a time: its name, and its value large.
ScreenText settingsText(const Meter& meter) {
  const Camera& camera = meter.cameras[meter.selectedCamera].camera;
  const Film& film = loadedFilm(meter);
  ScreenText screen{};
  screen.topLeft = "Settings";
  screen.highlighted = Piece::Large;
  switch (meter.setting) {
    case Setting::Set:
      screen.middleLeft = "Set";
      screen.large = camera.set == Set::Aperture ? "aperture" : "time";
      break;
    case Setting::Film:
      screen.middleLeft = "Film";
      screen.large = film.name;
      break;
    case Setting::BoxSpeed:
      screen.middleLeft = "Box speed";
      screen.large = ratedIsoText(film.boxSpeed);
      break;
    case Setting::Threshold:
      screen.middleLeft = "Threshold";
      screen.large = formatted("%gs", film.reciprocity.thresholdSeconds);
      break;
    case Setting::Exponent:
      screen.middleLeft = "Exponent";
      screen.large = formatted("%.2f", film.reciprocity.exponent);
      break;
    case Setting::Sleep:
      screen.middleLeft = "Sleep";
      screen.large = meter.sleeps ? "after 30s" : "never";
      break;
    case Setting::Calibration:
      screen.middleLeft = "Calibration";
      screen.large = formatted("%+.1f", meter.calibrationStops);
      if (meter.hasReading && !readingTooDark(meter)) {
        screen.middleRight = formatted("EV %.1f", readingEv(meter));
      }
      break;
  }
  return screen;
}
}  // namespace

ScreenText screenText(const Meter& meter) {
  if (meter.inSettings) return settingsText(meter);
  const Camera& camera = meter.cameras[meter.selectedCamera].camera;
  ScreenText screen{};

  screen.topLeft = cameraText(meter.selectedCamera + 1, loadedFilm(meter).name);
  screen.topRight = ratedIsoText(camera.ratedIso);
  screen.middleLeft = setValueText(camera);
  screen.middleRight = compensationText(camera.compensationStops);
  if (!meter.hasReading) {
    screen.large = "--";
  } else if (readingTooDark(meter)) {
    screen.large = "too dark";
  } else {
    screen.large = resultLine(camera, currentExposure(meter));
  }

  switch (meter.field) {
    case Field::SetValue:
      screen.highlighted = Piece::MiddleLeft;
      break;
    case Field::Compensation:
      screen.highlighted = Piece::MiddleRight;
      // Nothing is shown for no compensation, so give the highlight something to sit on.
      if (screen.middleRight.empty()) screen.middleRight = "0";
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
