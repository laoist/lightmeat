// SPDX-License-Identifier: GPL-3.0-or-later

#include "meter.h"

#include "sensor.h"

namespace {
CameraSlot& selected(Meter& meter) { return meter.cameras[meter.selectedCamera]; }
const CameraSlot& selected(const Meter& meter) { return meter.cameras[meter.selectedCamera]; }

// Where the knob may be on the main screen: anywhere but on a locked camera's
// set value, which would not turn (lib/meter/camera). This is the one place
// that says so: a click and the knob's rest both ask it.
bool knobMayBeOn(const Meter& meter, Field field) {
  return field != Field::SetValue || !selected(meter).locked();
}
}  // namespace

Meter newMeter() {
  Meter meter{};  // each of its cameras is a new camera
  for (int i = 0; i < kCustomFilmCount; i++) meter.customFilms[i] = newCustomFilm(i);
  meter.sleeps = true;
  return meter;
}

int around(int position, int clicks, int count) {
  return ((position + clicks) % count + count) % count;
}

void turn(Meter& meter, int clicks) {
  if (meter.settings.where() != Where::MainScreen) return turnInSettings(meter, clicks);
  CameraSlot& camera = selected(meter);
  switch (meter.field) {
    case Field::SetValue:
      camera.turnSetValue(clicks);
      break;
    case Field::Compensation:
      camera.turnCompensation(clicks);
      break;
    case Field::RatedIso:
      camera.turnRatedIso(clicks);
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
  } while (!knobMayBeOn(meter, meter.field));
}

void restKnob(Meter& meter) {
  meter.field = knobMayBeOn(meter, Field::SetValue) ? Field::SetValue : Field::Compensation;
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
  return filmOf(selected(meter).film(), meter.customFilms);
}

float readingEv(const Meter& meter) { return evFromLux(meter.lux, meter.calibrationStops); }

bool readingTooDark(const Meter& meter) { return tooDark(meter.lux); }

bool readingUsable(const Meter& meter) { return meter.hasReading && !readingTooDark(meter); }

std::optional<Exposure> currentExposure(const Meter& meter) {
  if (!readingUsable(meter)) return std::nullopt;
  Camera camera = selected(meter).values();
  camera.reciprocity = loadedFilm(meter).reciprocity;
  return expose(readingEv(meter), camera);
}
