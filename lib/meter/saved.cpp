// SPDX-License-Identifier: GPL-3.0-or-later

#include "saved.h"

#include <cmath>
#include <cstring>

#include "scales.h"
#include "sensor.h"

namespace {
const uint8_t kLayout = 6;

// A sum of a block's bytes up to its check, enough to catch a block that was
// only partly written or has faded. It is begun from a number.
uint16_t sumOf(const void* block, size_t count, uint16_t from) {
  const uint8_t* bytes = static_cast<const uint8_t*>(block);
  uint16_t sum = from;
  for (size_t i = 0; i < count; i++) sum = static_cast<uint16_t>(sum * 31 + bytes[i]);
  return sum;
}

uint16_t checkOf(const Saved& saved) { return sumOf(&saved, offsetof(Saved, check), 0); }

// The calibration's sum is begun from a number of its own. Begun from
// nothing, a block of nothing but zeros, as wiped memory is, would be a
// calibration of +0.0 with its check right.
const uint16_t kCalibrationSumFrom = 0xCA1B;
uint16_t checkOf(const SavedCalibration& saved) {
  return sumOf(&saved, offsetof(SavedCalibration, check), kCalibrationSumFrom);
}
// The block holds tenths of a stop, whatever a click of the knob is.
const float kTenthsToAStop = 10.0f;
static_assert(sizeof(SavedCalibration) == 4, "the block has no gap for the check to miss");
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

SavedCalibration saveCalibration(float stops) {
  SavedCalibration saved;
  saved.tenths = static_cast<int16_t>(std::lround(stops * kTenthsToAStop));
  saved.check = checkOf(saved);
  return saved;
}

std::optional<float> restoreCalibration(const void* bytes, size_t length) {
  SavedCalibration saved;
  if (length != sizeof saved) return std::nullopt;
  std::memcpy(&saved, bytes, sizeof saved);
  if (saved.check != checkOf(saved)) return std::nullopt;
  // The scale's figure nearest that many tenths. Past an end of the scale
  // that is the end, which is not that many tenths.
  float stops = onScale(Scale::Calibration, saved.tenths / kTenthsToAStop, 0.0f);
  if (std::lround(stops * kTenthsToAStop) != saved.tenths) return std::nullopt;
  return stops;
}
