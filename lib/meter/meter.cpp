#include "meter.h"

#include "scales.h"

namespace {
CameraSlot& selected(Meter& meter) { return meter.cameras[meter.selectedCamera]; }

// Steps round a list that joins up at its ends.
int around(int position, int clicks, int count) {
  return ((position + clicks) % count + count) % count;
}

// Swaps which value is set. The new set value starts from the result, so the
// exposure stays where it was and only what the photographer controls changes.
// With no result, it is the camera's last value of that kind.
void swapSet(Meter& meter) {
  Camera& camera = selected(meter).camera;
  if (meter.hasReading && !readingTooDark(meter)) {
    Exposure result = currentExposure(meter);
    if (camera.set == Set::Time) {
      camera.fNumber = result.fNumber;
    } else if (!result.tooLong) {
      camera.seconds = onScale(Scale::SetSeconds, result.correctedSeconds, camera.seconds);
    }
  }
  camera.set = camera.set == Set::Aperture ? Set::Time : Set::Aperture;
}

// Turning with a row of the settings open changes its value. In the list of
// films it only moves through them: no film is loaded until a click.
void turnOpenSetting(Meter& meter, int clicks) {
  CameraSlot& slot = selected(meter);
  switch (meter.setting) {
    case Setting::Film:
      meter.chosenFilm = turnFilm(meter.chosenFilm, clicks);
      break;
    case Setting::BoxSpeed: {
      Film& film = meter.customFilms[customSlot(slot.film)];
      film.boxSpeed = stepRatedIso(film.boxSpeed, clicks);
      // The rated ISO starts at box speed, so it follows in every camera
      // that has this film loaded.
      for (CameraSlot& loaded : meter.cameras) {
        if (loaded.film == slot.film) loaded.camera.ratedIso = film.boxSpeed;
      }
      break;
    }
    case Setting::Threshold: {
      Reciprocity& reciprocity = meter.customFilms[customSlot(slot.film)].reciprocity;
      reciprocity.thresholdSeconds = stepThresholdSeconds(reciprocity.thresholdSeconds, clicks);
      break;
    }
    case Setting::Exponent: {
      Reciprocity& reciprocity = meter.customFilms[customSlot(slot.film)].reciprocity;
      reciprocity.exponent = stepExponent(reciprocity.exponent, clicks);
      break;
    }
    case Setting::Calibration:
      meter.calibrationStops = stepCalibration(meter.calibrationStops, clicks);
      break;
    case Setting::Set:
    case Setting::Lock:
    case Setting::Sleep:
    case Setting::Commit:
      break;  // never open: a row with two values flips on the click, and the commit only shows
  }
}

// A click on a row of the settings.
void clickSetting(Meter& meter) {
  CameraSlot& slot = selected(meter);
  if (meter.settingOpen) {
    meter.settingOpen = false;
    if (meter.setting == Setting::Film) {
      // The film the knob is on is loaded, and the main screen comes back.
      // Loading a different film puts the rated ISO at its box speed.
      if (meter.chosenFilm != slot.film) {
        slot.film = meter.chosenFilm;
        slot.camera.ratedIso = loadedFilm(meter).boxSpeed;
      }
      meter.inSettings = false;
    }
    return;
  }
  switch (meter.setting) {
    case Setting::Film:
      meter.chosenFilm = slot.film;  // the list opens at the film that is loaded
      meter.settingOpen = true;
      break;
    case Setting::Set:
      if (!slot.locked) swapSet(meter);  // a locked camera's is left alone: unlock it first
      break;
    case Setting::Lock:
      slot.locked = !slot.locked;
      // The knob never rests on a locked camera's set value, so it moves on.
      if (meter.field == Field::SetValue) restKnob(meter);
      break;
    case Setting::Sleep:
      meter.sleeps = !meter.sleeps;
      break;
    case Setting::BoxSpeed:
    case Setting::Threshold:
    case Setting::Exponent:
    case Setting::Calibration:
      meter.settingOpen = true;
      break;
    case Setting::Commit:
      break;
  }
}
}  // namespace

Meter newMeter() {
  Meter meter{};
  for (int i = 0; i < kCustomFilmCount; i++) meter.customFilms[i] = newCustomFilm(i);
  for (CameraSlot& slot : meter.cameras) {
    slot.camera.set = Set::Aperture;
    slot.camera.fNumber = 8.0f;
    slot.camera.seconds = 1.0f / 125.0f;
    // Each camera starts with the first film loaded, at its box speed.
    slot.camera.ratedIso = filmOf(slot.film, meter.customFilms).boxSpeed;
  }
  meter.sleeps = true;
  return meter;
}

Setting turnSetting(const Meter& meter, Setting setting, int clicks) {
  // A built-in film's numbers cannot be changed, so its three rows are left out.
  bool custom = customSlot(meter.cameras[meter.selectedCamera].film) >= 0;
  for (int left = clicks < 0 ? -clicks : clicks; left > 0; left--) {
    do {
      setting = static_cast<Setting>(
          around(static_cast<int>(setting), clicks < 0 ? -1 : 1, kSettingCount));
    } while (!custom && (setting == Setting::BoxSpeed || setting == Setting::Threshold ||
                         setting == Setting::Exponent));
  }
  return setting;
}

void turn(Meter& meter, int clicks) {
  if (meter.inSettings) {
    if (meter.settingOpen) {
      turnOpenSetting(meter, clicks);
    } else {
      meter.setting = turnSetting(meter, meter.setting, clicks);
    }
    return;
  }
  Camera& camera = selected(meter).camera;
  switch (meter.field) {
    case Field::SetValue:
      if (camera.set == Set::Aperture) {
        camera.fNumber = stepAperture(camera.fNumber, clicks);
      } else {
        camera.seconds = stepSetSeconds(camera.seconds, clicks);
      }
      break;
    case Field::Compensation:
      camera.compensationStops = stepCompensation(camera.compensationStops, clicks);
      break;
    case Field::RatedIso:
      camera.ratedIso = stepRatedIso(camera.ratedIso, clicks);
      break;
    case Field::Camera:
      meter.selectedCamera = around(meter.selectedCamera, clicks, kCameraCount);
      break;
  }
}

void click(Meter& meter) {
  if (meter.inSettings) return clickSetting(meter);
  // A locked camera's set value is passed over.
  do {
    meter.field = static_cast<Field>(around(static_cast<int>(meter.field), 1, kFieldCount));
  } while (meter.field == Field::SetValue && selected(meter).locked);
}

void pressSettingsButton(Meter& meter) {
  if (meter.settingOpen) {
    meter.settingOpen = false;  // the list of films too: the film stays as it was
  } else {
    meter.inSettings = !meter.inSettings;
    meter.setting = Setting::Film;  // they open on their first row
  }
}

void restKnob(Meter& meter) {
  meter.field = selected(meter).locked ? Field::Compensation : Field::SetValue;
}
void takeReading(Meter& meter, float lux) {
  meter.hasReading = true;
  meter.lux = lux;
}

const Film& loadedFilm(const Meter& meter) {
  return filmOf(meter.cameras[meter.selectedCamera].film, meter.customFilms);
}

float readingEv(const Meter& meter) { return evFromLux(meter.lux, meter.calibrationStops); }

bool readingTooDark(const Meter& meter) { return tooDark(meter.lux); }

Exposure currentExposure(const Meter& meter) {
  Camera camera = meter.cameras[meter.selectedCamera].camera;
  camera.reciprocity = loadedFilm(meter).reciprocity;
  return expose(readingEv(meter), camera);
}
