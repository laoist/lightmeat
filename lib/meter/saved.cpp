// SPDX-License-Identifier: GPL-3.0-or-later

#include "saved.h"

#include <cmath>
#include <cstring>

#include "scales.h"

namespace {
const uint8_t kLayout = 5;

// A sum of the block's bytes up to the check itself, enough to catch a block
// that was only partly written or has faded.
uint16_t checkOf(const Saved& saved) {
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&saved);
  uint16_t sum = 0;
  for (size_t i = 0; i < offsetof(Saved, check); i++) sum = static_cast<uint16_t>(sum * 31 + bytes[i]);
  return sum;
}
}  // namespace

Saved saveMeter(const Meter& meter) {
  Saved saved;
  std::memset(&saved, 0, sizeof saved);  // the gaps between fields too, so the check is steady
  saved.layout = kLayout;
  saved.selectedCamera = static_cast<uint8_t>(meter.selectedCamera);
  saved.sleeps = meter.sleeps;
  saved.hasReading = meter.hasReading;
  for (int i = 0; i < kCameraCount; i++) {
    const CameraSlot& slot = meter.cameras[i];
    SavedCamera& to = saved.cameras[i];
    to.setsTime = slot.camera.set == Set::Time;
    to.locked = slot.locked;
    storeFilm(slot.film, to.film);
    to.fNumber = slot.camera.fNumber;
    to.seconds = slot.camera.seconds;
    to.fastestSeconds = slot.camera.fastestSeconds;
    to.ratedIso = slot.camera.ratedIso;
    to.compensationStops = slot.camera.compensationStops;
  }
  for (int i = 0; i < kCustomFilmCount; i++) {
    const Film& film = meter.customFilms[i];
    saved.customFilms[i] = {film.boxSpeed, film.reciprocity.thresholdSeconds,
                            film.reciprocity.exponent};
  }
  saved.calibrationStops = meter.calibrationStops;
  saved.lux = meter.lux;
  saved.check = checkOf(saved);
  return saved;
}

Meter restoreMeter(const void* bytes, size_t length) {
  Meter meter = newMeter();  // also the answer when the block cannot be used
  if (length != sizeof(Saved)) return meter;
  Saved saved;
  std::memcpy(&saved, bytes, sizeof saved);
  if (saved.layout != kLayout || saved.check != checkOf(saved)) return meter;

  // From here on each value is checked on its own. `meter` holds a new meter's
  // values, which are the fallbacks.
  if (saved.selectedCamera < kCameraCount) meter.selectedCamera = saved.selectedCamera;
  meter.sleeps = saved.sleeps;
  for (int i = 0; i < kCameraCount; i++) {
    const SavedCamera& from = saved.cameras[i];
    CameraSlot& slot = meter.cameras[i];
    Camera& camera = slot.camera;
    // A film this firmware does not know is as if the first film had just
    // been loaded: the camera keeps that film and its box speed from newMeter.
    bool filmKnown = filmNamed(from.film, slot.film);
    camera.set = from.setsTime ? Set::Time : Set::Aperture;
    slot.locked = from.locked;
    camera.fNumber = onScale(Scale::Aperture, from.fNumber, camera.fNumber);
    camera.fastestSeconds =
        onScale(Scale::FastestSeconds, from.fastestSeconds, camera.fastestSeconds);
    // The set time is put on its scale, and then within the camera's fastest speed.
    camera.seconds = stepSetSeconds(onScale(Scale::SetSeconds, from.seconds, camera.seconds), 0,
                                    camera.fastestSeconds);
    if (filmKnown) camera.ratedIso = onScale(Scale::RatedIso, from.ratedIso, camera.ratedIso);
    camera.compensationStops = onScale(Scale::Compensation, from.compensationStops, 0.0f);
  }
  for (int i = 0; i < kCustomFilmCount; i++) {
    const SavedFilm& from = saved.customFilms[i];
    Film& film = meter.customFilms[i];  // keeps the name newMeter gave it
    film.boxSpeed = onScale(Scale::RatedIso, from.boxSpeed, film.boxSpeed);
    film.reciprocity.thresholdSeconds =
        onScale(Scale::ThresholdSeconds, from.thresholdSeconds, film.reciprocity.thresholdSeconds);
    film.reciprocity.exponent = onScale(Scale::Exponent, from.exponent, film.reciprocity.exponent);
  }
  meter.calibrationStops = onScale(Scale::Calibration, saved.calibrationStops, 0.0f);
  if (saved.hasReading && std::isfinite(saved.lux) && saved.lux >= 0.0f) {
    meter.hasReading = true;
    meter.lux = saved.lux;
  }
  restKnob(meter);  // which for a locked camera is not where a new meter has it
  return meter;
}
