// SPDX-License-Identifier: GPL-3.0-or-later

#include "saved.h"

#include <cmath>
#include <cstring>

#include "scales.h"
#include "sensor.h"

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
    const Camera& camera = slot.values();
    to.setsTime = camera.set == Set::Time;
    to.locked = slot.locked();
    storeFilm(slot.film(), to.film);
    to.fNumber = camera.fNumber;
    to.seconds = camera.seconds;
    to.fastestSeconds = camera.fastestSeconds;
    to.ratedIso = camera.ratedIso;
    to.compensationStops = camera.compensationStops;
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
    // A camera's numbers are handed over as they were stored. The camera puts
    // each on its scale and keeps its own rules with them (lib/meter/camera).
    const SavedCamera& from = saved.cameras[i];
    Camera stored{};
    stored.set = from.setsTime ? Set::Time : Set::Aperture;
    stored.fNumber = from.fNumber;
    stored.seconds = from.seconds;
    stored.fastestSeconds = from.fastestSeconds;
    stored.ratedIso = from.ratedIso;
    stored.compensationStops = from.compensationStops;
    // A film this firmware does not know is no film to hand over.
    LoadedFilm named;
    std::optional<LoadedFilm> film;
    if (filmNamed(from.film, named)) film = named;
    meter.cameras[i] = CameraSlot::restored(stored, from.locked, film);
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
  // A held reading is a light the sensor gave. The most its sums give is all
  // its counts at the least gain and the shortest time, so more than that, as
  // less than none or no number at all, was never read: the meter wakes with
  // no reading. A light far past it has no exposure the sums can work out.
  const float mostLux = luxFor(UINT16_MAX, {Gain::Eighth, IntegrationTime::Ms25});
  if (saved.hasReading && saved.lux >= 0.0f && saved.lux <= mostLux) {
    meter.hasReading = true;
    meter.lux = saved.lux;
  }
  restKnob(meter);  // which for a locked camera is not where a new meter has it
  return meter;
}
