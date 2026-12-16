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
      // A result that stopped at the camera's fastest speed gives that speed.
      camera.seconds =
          stepSetSeconds(onScale(Scale::SetSeconds, result.correctedSeconds, camera.seconds), 0,
                         camera.fastestSeconds);
    }
  }
  camera.set = camera.set == Set::Aperture ? Set::Time : Set::Aperture;
}

// Turning with a custom film open changes the one of its numbers the knob is on.
void turnCustomNumber(Meter& meter, int clicks) {
  Film& film = meter.customFilms[meter.chosenCustomFilm];
  switch (meter.customNumber) {
    case CustomNumber::BoxSpeed: {
      float was = film.boxSpeed;
      film.boxSpeed = stepRatedIso(film.boxSpeed, clicks);
      // A turn at the end of the scale changes nothing, and resets nothing.
      if (film.boxSpeed == was) break;
      // The rated ISO starts at box speed, so it follows in every camera
      // that has this film loaded.
      for (CameraSlot& loaded : meter.cameras) {
        if (customSlot(loaded.film) == meter.chosenCustomFilm) {
          loaded.camera.ratedIso = film.boxSpeed;
        }
      }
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

// Turning with a row of the settings open changes its value. In the list of
// films it only moves through them: no film is loaded until a click. In the
// list of custom films it only moves through those, until a click opens one.
void turnOpenSetting(Meter& meter, int clicks) {
  switch (meter.setting) {
    case Setting::Film:
      meter.chosenFilm = turnFilm(meter.chosenFilm, clicks);
      break;
    case Setting::Fastest: {
      Camera& camera = selected(meter).camera;
      camera.fastestSeconds = stepFastestSeconds(camera.fastestSeconds, clicks);
      // The camera's set time is never faster, so it follows a slower fastest speed down.
      camera.seconds = stepSetSeconds(camera.seconds, 0, camera.fastestSeconds);
      break;
    }
    case Setting::ExactAperture: {
      Camera& camera = selected(meter).camera;
      camera.fNumber = stepExactAperture(camera.fNumber, clicks);
      break;
    }
    case Setting::Calibration:
      meter.calibrationStops = stepCalibration(meter.calibrationStops, clicks);
      break;
    case Setting::CustomFilms:
      if (meter.customFilmOpen) {
        turnCustomNumber(meter, clicks);
      } else {
        meter.chosenCustomFilm = around(meter.chosenCustomFilm, clicks, kCustomFilmCount);
      }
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
  if (meter.settingOpen && meter.setting == Setting::CustomFilms) {
    // A click on a custom film opens its three numbers, with the knob on the
    // first. There a click moves the knob on to the next, and round again, as
    // on the main screen: no number has to be opened, and the settings button
    // is the way back.
    meter.customNumber =
        meter.customFilmOpen
            ? static_cast<CustomNumber>(
                  around(static_cast<int>(meter.customNumber), 1, kCustomNumberCount))
            : CustomNumber::BoxSpeed;
    meter.customFilmOpen = true;
    return;
  }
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
    case Setting::CustomFilms:
      meter.chosenCustomFilm = 0;  // the list opens on the first of them each time
      meter.settingOpen = true;
      break;
    case Setting::ExactAperture:
      // A locked camera's too: the lock guards the knob on the main screen, and
      // this is the deliberate way to give a pinhole camera its aperture. While
      // the time is set the aperture is the result, and not the photographer's.
      meter.settingOpen = slot.camera.set == Set::Aperture;
      break;
    case Setting::Fastest:  // a locked camera's too: the lock is about its set value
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
    // Each camera has the whole shutter scale until its fastest speed is set.
    slot.camera.fastestSeconds = kShutterFastEndSeconds;
    // Each camera starts with the first film loaded, at its box speed.
    slot.camera.ratedIso = filmOf(slot.film, meter.customFilms).boxSpeed;
  }
  meter.sleeps = true;
  return meter;
}

Setting turnSetting(Setting setting, int clicks) {
  return static_cast<Setting>(around(static_cast<int>(setting), clicks, kSettingCount));
}

void turn(Meter& meter, int clicks) {
  if (meter.inSettings) {
    if (meter.settingOpen) {
      turnOpenSetting(meter, clicks);
    } else {
      meter.setting = turnSetting(meter.setting, clicks);
    }
    return;
  }
  Camera& camera = selected(meter).camera;
  switch (meter.field) {
    case Field::SetValue:
      if (camera.set == Set::Aperture) {
        camera.fNumber = stepAperture(camera.fNumber, clicks);
      } else {
        camera.seconds = stepSetSeconds(camera.seconds, clicks, camera.fastestSeconds);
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
  if (meter.customFilmOpen) {
    meter.customFilmOpen = false;  // back to the list of custom films, on this one
  } else if (meter.settingOpen) {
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
