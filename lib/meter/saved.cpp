#include "saved.h"

#include <cmath>
#include <cstring>

#include "scales.h"

namespace {
const uint8_t kLayout = 2;

// A sum of the block's bytes up to the check itself, enough to catch a block
// that was only partly written or has faded.
uint16_t checkOf(const Saved& saved) {
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&saved);
  uint16_t sum = 0;
  for (size_t i = 0; i < offsetof(Saved, check); i++) sum = static_cast<uint16_t>(sum * 31 + bytes[i]);
  return sum;
}

// A stored number moved onto its scale. One that is not a number at all gets
// the fallback.
float onScale(float value, float (*step)(float, int), float fallback) {
  return std::isfinite(value) ? step(value, 0) : fallback;
}
}  // namespace

Saved saveMeter(const Meter& meter) {
  Saved saved;
  std::memset(&saved, 0, sizeof saved);  // the gaps between fields too, so the check is steady
  saved.layout = kLayout;
  saved.selectedCamera = static_cast<uint8_t>(meter.selectedCamera);
  saved.field = static_cast<uint8_t>(meter.field);
  saved.sleeps = meter.sleeps;
  saved.hasReading = meter.hasReading;
  for (int i = 0; i < kCameraCount; i++) {
    const CameraSlot& slot = meter.cameras[i];
    SavedCamera& to = saved.cameras[i];
    to.setsTime = slot.camera.set == Set::Time;
    storeFilm(slot.film, to.film);
    to.fNumber = slot.camera.fNumber;
    to.seconds = slot.camera.seconds;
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
  if (saved.field <= static_cast<uint8_t>(Field::Camera)) meter.field = static_cast<Field>(saved.field);
  meter.sleeps = saved.sleeps;
  for (int i = 0; i < kCameraCount; i++) {
    const SavedCamera& from = saved.cameras[i];
    CameraSlot& slot = meter.cameras[i];
    Camera& camera = slot.camera;
    // A film this firmware does not know is as if the first film had just
    // been loaded: the camera keeps that film and its box speed from newMeter.
    bool filmKnown = filmNamed(from.film, slot.film);
    camera.set = from.setsTime ? Set::Time : Set::Aperture;
    camera.fNumber = onScale(from.fNumber, stepAperture, camera.fNumber);
    if (from.seconds > 0.0f) camera.seconds = onScale(from.seconds, stepSetSeconds, camera.seconds);
    if (filmKnown) camera.ratedIso = onScale(from.ratedIso, stepRatedIso, camera.ratedIso);
    camera.compensationStops = onScale(from.compensationStops, stepCompensation, 0.0f);
  }
  for (int i = 0; i < kCustomFilmCount; i++) {
    const SavedFilm& from = saved.customFilms[i];
    Film& film = meter.customFilms[i];  // keeps the name newMeter gave it
    film.boxSpeed = onScale(from.boxSpeed, stepRatedIso, film.boxSpeed);
    film.reciprocity.thresholdSeconds =
        onScale(from.thresholdSeconds, stepThresholdSeconds, film.reciprocity.thresholdSeconds);
    film.reciprocity.exponent = onScale(from.exponent, stepExponent, film.reciprocity.exponent);
  }
  meter.calibrationStops = onScale(saved.calibrationStops, stepCalibration, 0.0f);
  if (saved.hasReading && std::isfinite(saved.lux) && saved.lux >= 0.0f) {
    meter.hasReading = true;
    meter.lux = saved.lux;
  }
  return meter;
}
