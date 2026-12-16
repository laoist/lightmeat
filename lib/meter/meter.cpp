#include "meter.h"

#include "scales.h"

namespace {
CameraSlot& selected(Meter& meter) { return meter.cameras[meter.selectedCamera]; }

// Steps round a list that joins up at its ends.
int around(int position, int clicks, int count) {
  return ((position + clicks) % count + count) % count;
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

void turn(Meter& meter, int clicks) {
  CameraSlot& slot = selected(meter);
  Camera& camera = slot.camera;
  if (meter.inSettings) {
    switch (meter.setting) {
      case Setting::Set:
        if (clicks % 2 != 0) {
          // The new set value starts from the result, so the exposure stays
          // where it was and only what the photographer controls changes.
          // With no result, it is the camera's last value of that kind.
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
        break;
      case Setting::Film: {
        LoadedFilm film = turnFilm(slot.film, clicks);
        if (film != slot.film) {
          slot.film = film;
          camera.ratedIso = loadedFilm(meter).boxSpeed;
        }
        break;
      }
      case Setting::BoxSpeed:
      case Setting::Threshold:
      case Setting::Exponent: {
        Film& film = meter.customFilms[customSlot(slot.film)];
        if (meter.setting == Setting::BoxSpeed) {
          film.boxSpeed = stepRatedIso(film.boxSpeed, clicks);
          // The rated ISO starts at box speed, so it follows in every camera
          // that has this film loaded.
          for (CameraSlot& loaded : meter.cameras) {
            if (loaded.film == slot.film) loaded.camera.ratedIso = film.boxSpeed;
          }
        } else if (meter.setting == Setting::Threshold) {
          film.reciprocity.thresholdSeconds =
              stepThresholdSeconds(film.reciprocity.thresholdSeconds, clicks);
        } else {
          film.reciprocity.exponent = stepExponent(film.reciprocity.exponent, clicks);
        }
        break;
      }
      case Setting::Sleep:
        if (clicks % 2 != 0) meter.sleeps = !meter.sleeps;
        break;
      case Setting::Calibration:
        meter.calibrationStops = stepCalibration(meter.calibrationStops, clicks);
        break;
    }
    return;
  }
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
  if (meter.inSettings) {
    // A built-in film's numbers cannot be changed, so its three items are passed over.
    bool skipCustom = meter.setting == Setting::Film && customSlot(selected(meter).film) < 0;
    meter.setting = skipCustom ? Setting::Sleep
                               : static_cast<Setting>(around(static_cast<int>(meter.setting), 1, kSettingCount));
    return;
  }
  meter.field = static_cast<Field>(around(static_cast<int>(meter.field), 1, kFieldCount));
}
void hold(Meter& meter) {
  meter.inSettings = !meter.inSettings;
  meter.setting = Setting::Set;
}
void pressReadingButton(Meter& meter) { meter.field = Field::SetValue; }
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
