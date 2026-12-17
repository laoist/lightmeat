// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

// PlatformIO finds a suite's libraries from the headers its own files name.
#include "exposure.h"
#include "films.h"
#include "saved.h"
#include "scales.h"
#include "sensor.h"

#include "sweep.h"

// The sweeps: what the meter's sums must do everywhere, and not only at the
// cases the other suites choose (sweep.h). Each of the five parts that are
// swept is a file here, and this runs them.

void setUp(void) {}
void tearDown(void) {}

int main(void) {
  UNITY_BEGIN();
  sweepTheCorrection();
  sweepTheExposureSum();
  sweepTheScales();
  sweepTheSensorRule();
  sweepWhatIsStored();
  return UNITY_END();
}
