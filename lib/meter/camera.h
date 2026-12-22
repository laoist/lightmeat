// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <optional>

#include "exposure.h"
#include "films.h"

// A camera as the meter keeps it: one of its four, with the film loaded in it
// and its lock. Vocabulary follows GLOSSARY.md; behaviour follows
// docs/spec-v1.md, "Cameras".
//
// A camera has four rules. What each does to a camera's values is written
// here and nowhere else:
//
//   1. Its set time is never faster than its fastest speed. The time that was
//      chosen is kept behind it, and is the set time again once the fastest
//      speed lets it be.
//   2. Its rated ISO starts at the box speed of the film that is loaded, and
//      goes back there when a different film is loaded. When a custom film's
//      box speed is changed it goes along, if that is what it was.
//   3. While it is locked its set value is left alone: the knob does not turn
//      it, and which value is set does not swap.
//   4. A result becomes its set value only through swapSet, which is handed
//      the result or none.
//
// Two things follow from them and are the meter's to say, each in one place
// in lib/meter/meter: where the knob may be, which is not on a locked
// camera's set value, and whether there is a result to hand over, which there
// is not unless the last reading was a light the meter stands behind.
//
// Its values cannot be written from outside. Everything that changes a camera
// is one of the operations below, and each leaves it as the rules have it and
// with every value on its scale (lib/exposure/scales.h). So a new way to
// change a camera is a new operation here. Inside, each value that a rule
// ties to another has one private function that writes it, and the rule is in
// that function: an operation that goes through it keeps the rule untold.
class CameraSlot {
 public:
  // A new camera: its aperture set, at f/8, its time 1/125, the whole shutter
  // scale, no compensation, not locked, and the first film loaded at its box
  // speed.
  CameraSlot();

  // A camera from the numbers a stored block holds for it, none of which is
  // trusted: each is put on its scale, and the rules are applied to them. A
  // number that is no number at all gives a new camera's. There is no `film`
  // when this firmware knows no film of the stored name, which is as if the
  // first film had just been loaded: that film, at its box speed, whatever
  // rated ISO was stored.
  static CameraSlot restored(const Camera& stored, bool locked,
                             const std::optional<LoadedFilm>& film);

  // What the camera is now. Its values are those the exposure sums read, but
  // for the film's reciprocity correction, which is the film's and is filled
  // in when a result is worked out.
  const Camera& values() const { return values_; }
  // The time that was chosen for it, which is what is stored. Its set time is
  // this, or its fastest speed where that is slower.
  float chosenSeconds() const { return chosenSeconds_; }
  LoadedFilm film() const { return film_; }
  bool locked() const { return locked_; }

  // A turn of the knob on the main screen, on each of the camera's three
  // values there. The set value keeps to its scale, so a turn takes an exact
  // aperture back onto it. A locked camera's set value does not turn.
  void turnSetValue(int clicks);
  void turnCompensation(int clicks);
  void turnRatedIso(int clicks);

  // The camera's rows of the settings.
  //
  // Loads a film. A different film puts the rated ISO at its box speed; the
  // film that is loaded already changes nothing. `customFilms` are the
  // meter's own.
  void load(LoadedFilm film, const Film* customFilms);
  // Swaps which value is set, the aperture or the time. The new set value
  // starts from the result, put on its scale, so that the exposure stays where
  // it was. A time past the end of the scale gets the end, one too long to
  // give among them. With no result it is the camera's last value of that
  // kind, and so it is of an exact aperture that is not on the scale. A locked camera's does not swap: unlock it first.
  void swapSet(const std::optional<Exposure>& result);
  void flipLock();
  // Its fastest speed, through the shutter speeds. It turns on a locked
  // camera too: the lock is about the set value.
  void turnFastest(int clicks);
  // Its aperture as an exact aperture: a whole f-number from f/32 up, a click
  // to each. It turns on a locked camera too: it is the deliberate way to give
  // a pinhole camera its aperture.
  void turnExactAperture(int clicks);

  // Whether that custom film, counted from 0, is loaded and the camera is
  // rated at its box speed. One rated at anything else was rated by hand.
  bool isAtBoxSpeedOf(int customFilm, const Film* customFilms) const;
  // The box speed of the custom film that is loaded has been changed, to what
  // `customFilms` now has for it: the camera is rated there. It is for a camera
  // that was at the box speed when the changing began (lib/meter/settings).
  void followBoxSpeed(const Film* customFilms);

 private:
  void chooseTime(float seconds);
  void setFastest(float seconds);
  void rateAtBoxSpeed(const Film* customFilms);

  Camera values_{};
  float chosenSeconds_ = 0.0f;
  LoadedFilm film_;
  bool locked_ = false;
};
