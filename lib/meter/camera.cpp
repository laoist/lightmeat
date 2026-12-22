// SPDX-License-Identifier: GPL-3.0-or-later

#include "camera.h"

#include "scales.h"

// Rule 1 is these two functions, the one place a camera's time is written and
// the one place its fastest speed is.
//
// The time is put on its scale, moved by `clicks`, and held within the
// camera's fastest speed. A time that is no time at all leaves the camera's own.
void CameraSlot::setTime(float seconds, int clicks) {
  values_.seconds = stepSetSeconds(onScale(Scale::SetSeconds, seconds, values_.seconds), clicks,
                                   values_.fastestSeconds);
}

// The fastest speed is one of the shutter speeds, and the camera's time
// follows a slower one down. One that is no speed at all leaves the camera's own.
void CameraSlot::setFastest(float seconds) {
  values_.fastestSeconds = onScale(Scale::FastestSeconds, seconds, values_.fastestSeconds);
  setTime(values_.seconds, 0);
}

// Rule 2, and the one place a rated ISO is taken from a film: it is the box
// speed of the film that is loaded.
void CameraSlot::rateAtBoxSpeed(const Film* customFilms) {
  values_.ratedIso = filmOf(film_, customFilms).boxSpeed;
}

CameraSlot::CameraSlot() {
  values_.set = Set::Aperture;
  values_.fNumber = 8.0f;
  // Each camera has the whole shutter scale until its fastest speed is set.
  // It has no time yet for that to bring down: its time comes next.
  values_.fastestSeconds = kShutterFastEndSeconds;
  setTime(1.0f / 125.0f, 0);
  // The first film is a built-in one, so no custom film is asked for.
  rateAtBoxSpeed(nullptr);
}

CameraSlot CameraSlot::restored(const Camera& stored, bool locked,
                                const std::optional<LoadedFilm>& film) {
  CameraSlot camera;  // a new camera's values are the fallbacks
  Camera& values = camera.values_;
  values.set = stored.set;
  camera.locked_ = locked;
  values.fNumber = onScale(Scale::Aperture, stored.fNumber, values.fNumber);
  camera.setFastest(stored.fastestSeconds);
  camera.setTime(stored.seconds, 0);
  // A film that is not known leaves the new camera's: the first film, at its
  // box speed.
  if (film) {
    camera.film_ = *film;
    values.ratedIso = onScale(Scale::RatedIso, stored.ratedIso, values.ratedIso);
  }
  values.compensationStops = onScale(Scale::Compensation, stored.compensationStops, 0.0f);
  return camera;
}

void CameraSlot::turnSetValue(int clicks) {
  if (locked_) return;  // rule 3
  if (values_.set == Set::Aperture) {
    values_.fNumber = stepAperture(values_.fNumber, clicks);
  } else {
    setTime(values_.seconds, clicks);
  }
}

void CameraSlot::turnCompensation(int clicks) {
  values_.compensationStops = stepCompensation(values_.compensationStops, clicks);
}

void CameraSlot::turnRatedIso(int clicks) {
  values_.ratedIso = stepRatedIso(values_.ratedIso, clicks);
}

void CameraSlot::load(LoadedFilm film, const Film* customFilms) {
  if (film == film_) return;
  film_ = film;
  rateAtBoxSpeed(customFilms);
}

void CameraSlot::swapSet(const std::optional<Exposure>& result) {
  if (locked_) return;  // rule 3
  if (result) {
    if (values_.set == Set::Time) {
      // A result's aperture is on the scale already. Whatever is handed over is put there.
      values_.fNumber = onScale(Scale::Aperture, result->fNumber, values_.fNumber);
    } else {
      // A result that stopped at the camera's fastest speed gives that speed,
      // and one past the longest time that can be set, too long to give or
      // not, gives that time.
      setTime(result->correctedSeconds, 0);
    }
  }
  values_.set = values_.set == Set::Aperture ? Set::Time : Set::Aperture;
}

void CameraSlot::flipLock() { locked_ = !locked_; }

void CameraSlot::turnFastest(int clicks) {
  setFastest(stepFastestSeconds(values_.fastestSeconds, clicks));
}

void CameraSlot::turnExactAperture(int clicks) {
  values_.fNumber = stepExactAperture(values_.fNumber, clicks);
}

bool CameraSlot::isAtBoxSpeedOf(int customFilm, const Film* customFilms) const {
  return customSlot(film_) == customFilm &&
         values_.ratedIso == filmOf(film_, customFilms).boxSpeed;
}

void CameraSlot::followBoxSpeed(const Film* customFilms) { rateAtBoxSpeed(customFilms); }
