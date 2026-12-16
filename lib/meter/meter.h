#pragma once
#include "exposure.h"
#include "films.h"

// The meter's state, and how the reading button, the knob and the settings
// button change it. No screen and no pins in here: events in, state out.
// Vocabulary follows GLOSSARY.md; behaviour follows docs/spec-v1.md.

const int kCameraCount = 4;

// What the knob changes on the main screen, in click order.
enum class Field { SetValue, Compensation, Camera, RatedIso };
const int kFieldCount = 4;

// The rows of the settings, in order: five that belong to the selected
// camera, and then those that belong to the meter. The fifth is the camera's
// aperture, which that row can make an exact aperture: not `Set`, the row for
// which value is set.
enum class Setting {
  Film, Set, Lock, Fastest, ExactAperture,  // the camera's
  CustomFilms, Sleep, Calibration, Commit,  // the meter's
};
const int kSettingCount = 9;

// A custom film's numbers, in the order a click goes through them.
enum class CustomNumber { BoxSpeed, Threshold, Exponent };
const int kCustomNumberCount = 3;

struct CameraSlot {
  Camera camera;    // its reciprocity is filled in from the film when a result is worked out
  LoadedFilm film;  // lib/films says which film that is
  bool locked;      // the knob never rests on its set value
};

const unsigned kSleepSeconds = 60;  // untouched this long, a meter that sleeps does
// With calibration open it waits this long: the reference has to be read as well.
const unsigned kCalibrationSleepSeconds = 5 * 60;

struct Meter {
  CameraSlot cameras[kCameraCount];
  int selectedCamera;
  Film customFilms[kCustomFilmCount];
  float calibrationStops;
  bool sleeps;  // false: it stays awake

  bool hasReading;
  float lux;  // the held reading, as the light on the sensor

  bool inSettings;
  Field field;
  Setting setting;  // the row of the settings the knob is on
  // That row is open, so turning changes its value. The film row, open, is the
  // list of films, and the custom films row, open, is the list of those.
  bool settingOpen;
  // The film the knob is on in the list of films. It is not loaded until a click.
  LoadedFilm chosenFilm;
  // The custom film the knob is on in the list of custom films, counted from 0.
  int chosenCustomFilm;
  // That custom film is open, one level further in: its three numbers show,
  // and turning changes the one the knob is on. No camera has to have it loaded.
  bool customFilmOpen;
  CustomNumber customNumber;
};

Meter newMeter();

void turn(Meter& meter, int clicks);
void click(Meter& meter);
// A press of the settings button. On the main screen it opens the settings, on
// their first row. In them it goes back one level: from an open row to the
// list, from the list of films to the settings without loading a film, from a
// custom film's numbers to the list of custom films and from that to the
// settings, and from the settings to the main screen.
void pressSettingsButton(Meter& meter);
// Puts the knob where it rests on the main screen: on the set value, or on
// compensation when the selected camera is locked. A press of the reading
// button does this, so that "press, then turn" always changes the same thing,
// and so does waking. The settings stay as they are. The reading comes later,
// with takeReading, if the sensor gives one.
void restKnob(Meter& meter);
void takeReading(Meter& meter, float lux);

// The row of the settings `clicks` on from this one as the knob turns: through
// the rows, and round to the first again.
Setting turnSetting(Setting setting, int clicks);

// All of these are for the selected camera and the held reading.
const Film& loadedFilm(const Meter& meter);
float readingEv(const Meter& meter);
bool readingTooDark(const Meter& meter);
Exposure currentExposure(const Meter& meter);
