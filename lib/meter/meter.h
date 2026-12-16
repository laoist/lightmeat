#pragma once
#include "exposure.h"
#include "films.h"

// The meter's state, and how the reading button and the knob change it. No
// screen and no pins in here: events in, state out. Vocabulary follows
// GLOSSARY.md; behaviour follows docs/spec-v1.md.

const int kCameraCount = 4;
const int kCustomFilmCount = 4;

// What the knob changes on the main screen, in click order.
enum class Field { SetValue, Compensation, RatedIso, Camera };
const int kFieldCount = 4;

// What the knob changes in the settings, in click order. The three custom film
// items are there only while the selected camera has a custom film loaded.
enum class Setting { Set, Film, BoxSpeed, Threshold, Exponent, Sleep, Calibration };
const int kSettingCount = 7;

struct CameraSlot {
  Camera camera;  // its reciprocity is filled in from the film when a result is worked out
  int film;       // the built-in films in order, then the custom films
};

const unsigned kSleepSeconds = 30;  // untouched this long, a meter that sleeps does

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
  Setting setting;
};

Meter newMeter();

void turn(Meter& meter, int clicks);
void click(Meter& meter);
void hold(Meter& meter);
void takeReading(Meter& meter, float lux);

// All of these are for the selected camera and the held reading.
const Film& loadedFilm(const Meter& meter);
float readingEv(const Meter& meter);
bool readingTooDark(const Meter& meter);
Exposure currentExposure(const Meter& meter);
