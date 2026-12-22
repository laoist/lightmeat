// SPDX-License-Identifier: GPL-3.0-or-later

#include "camera.h"

#include "scales.h"

// Rule 1 is these two functions, the one place a camera's time is chosen and
// the one place its fastest speed is written.
//
// The time is put on its scale, and the set time is that, held within the
// camera's fastest speed. A time that is no time at all leaves the camera's own.
void CameraSlot::chooseTime(float seconds) {
  chosenSeconds_ = onScale(Scale::SetSeconds, seconds, chosenSeconds_);
  values_.seconds = stepSetSeconds(chosenSeconds_, 0, values_.fastestSeconds);
}

// The fastest speed is one of the shutter speeds. The camera's time follows a
// slower one down, and a faster one back as far as the time that was chosen.
// One that is no speed at all leaves the camera's own.
void CameraSlot::setFastest(float seconds) {
  values_.fastestSeconds = onScale(Scale::FastestSeconds, seconds, values_.fastestSeconds);
  chooseTime(chosenSeconds_);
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
  chooseTime(1.0f / 125.0f);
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
  camera.chooseTime(stored.seconds);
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
    float turned = stepSetSeconds(values_.seconds, clicks, values_.fastestSeconds);
    // A turn against the end of the scale changes nothing, the time chosen among it.
    if (turned != values_.seconds) chooseTime(turned);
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
      // One that is not on the scale was entered as an exact aperture. It is the
      // camera's own, and no result can stand for it.
      bool exact = stepAperture(values_.fNumber, 0) != values_.fNumber;
      if (!exact) values_.fNumber = onScale(Scale::Aperture, result->fNumber, values_.fNumber);
    } else {
      // A result that stopped at the camera's fastest speed gives that speed,
      // and one past the longest time that can be set, too long to give or
      // not, gives that time.
      chooseTime(result->correctedSeconds);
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
