// SPDX-License-Identifier: GPL-3.0-or-later

#include "meter.h"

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
void takeReading(Meter& meter, Reading reading) {
  if (reading.kind() != Reading::Kind::NoAnswer) meter.reading = reading;
}

const Film& loadedFilm(const Meter& meter) {
  return filmOf(selected(meter).film(), meter.customFilms);
}

float calibrationInUse(const Meter& meter) { return meter.calibrationStops.value_or(0.0f); }

std::optional<float> heldLux(const Meter& meter) {
  return meter.reading ? meter.reading->lux() : std::nullopt;
}

std::optional<float> readingEv(const Meter& meter) {
  std::optional<float> lux = heldLux(meter);
  if (!lux) return std::nullopt;
  return evFromLux(*lux, calibrationInUse(meter));
}

std::optional<Exposure> currentExposure(const Meter& meter) {
  std::optional<float> ev = readingEv(meter);
  if (!ev) return std::nullopt;
  Camera camera = selected(meter).values();
  camera.reciprocity = loadedFilm(meter).reciprocity;
  return expose(*ev, camera);
}
