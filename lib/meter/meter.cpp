// SPDX-License-Identifier: GPL-3.0-or-later

#include "meter.h"

#include "scales.h"
#include "sensor.h"

namespace {
CameraSlot& selected(Meter& meter) { return meter.cameras[meter.selectedCamera]; }
}  // namespace

Meter newMeter() {
  Meter meter{};
  for (int i = 0; i < kCustomFilmCount; i++) meter.customFilms[i] = newCustomFilm(i);
  for (CameraSlot& slot : meter.cameras) {
    slot.camera.set = Set::Aperture;
    slot.camera.fNumber = 8.0f;
    slot.camera.seconds = 1.0f / 125.0f;
    // Each camera has the whole shutter scale until its fastest speed is set.
    slot.camera.fastestSeconds = kShutterFastEndSeconds;
    // Each camera starts with the first film loaded, at its box speed.
    slot.camera.ratedIso = filmOf(slot.film, meter.customFilms).boxSpeed;
  }
  meter.sleeps = true;
  return meter;
}

int around(int position, int clicks, int count) {
  return ((position + clicks) % count + count) % count;
}

void turn(Meter& meter, int clicks) {
  if (meter.settings.where() != Where::MainScreen) return turnInSettings(meter, clicks);
  Camera& camera = selected(meter).camera;
  switch (meter.field) {
    case Field::SetValue:
      if (camera.set == Set::Aperture) {
        camera.fNumber = stepAperture(camera.fNumber, clicks);
      } else {
        camera.seconds = stepSetSeconds(camera.seconds, clicks, camera.fastestSeconds);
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
  if (meter.settings.where() != Where::MainScreen) return clickInSettings(meter);
  // A locked camera's set value is passed over.
  do {
    meter.field = static_cast<Field>(around(static_cast<int>(meter.field), 1, kFieldCount));
  } while (meter.field == Field::SetValue && selected(meter).locked);
}

void restKnob(Meter& meter) {
  meter.field = selected(meter).locked ? Field::Compensation : Field::SetValue;
}
void takeReading(Meter& meter, float lux) {
  meter.hasReading = true;
  meter.lux = lux;
}

bool seeControls(Meter& meter, const ControlStates& now) {
  ControlStates& seen = meter.diagnostics.controls;
  // The five the screen shows. Whole clicks reach it as turns, and the power
  // switch is at on for as long as anything shows.
  bool changed = now.readingButton != seen.readingButton ||
                 now.settingsButton != seen.settingsButton || now.knobPush != seen.knobPush ||
                 now.knobA != seen.knobA || now.knobB != seen.knobB;
  seen = now;
  return changed;
}

void seeLight(Meter& meter, float lux) {
  meter.diagnostics.light = Light::Known;
  meter.diagnostics.lux = lux;
}

bool seeNoSensor(Meter& meter) {
  bool changed = meter.diagnostics.light != Light::NoSensor;
  meter.diagnostics.light = Light::NoSensor;
  return changed;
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
