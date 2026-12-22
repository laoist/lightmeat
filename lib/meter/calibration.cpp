// SPDX-License-Identifier: GPL-3.0-or-later

#include "calibration.h"

#include "scales.h"

Calibration Calibration::restored(float stops) {
  Calibration calibration;
  float nearest = onScale(Scale::Calibration, stops, 0.0f);
  if (nearest == stops) calibration.stops_ = nearest;
  return calibration;
}

Calibration Calibration::lost() {
  Calibration calibration;
  calibration.lost_ = true;
  return calibration;
}

void Calibration::turn(int clicks) {
  if (clicks == 0 || locked()) return;
  // A first figure leaves the lock off, so that it can be turned again.
  if (!stops_) unlocked_ = true;
  stops_ = stepCalibration(stops_.value_or(0.0f), clicks);
}
