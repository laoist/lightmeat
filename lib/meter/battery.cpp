// SPDX-License-Identifier: GPL-3.0-or-later

#include "battery.h"

#include <algorithm>

std::optional<uint16_t> batteryFromPin(const uint16_t samples[kBatterySamples]) {
  uint32_t sum = 0;
  for (int i = 0; i < kBatterySamples; i++) {
    if (samples[i] == 0) return std::nullopt;
    sum += samples[i];
  }
  // More than 16 bits of millivolts is nothing the pin reads: it is kept to
  // what they hold.
  return static_cast<uint16_t>(std::min<uint32_t>(2 * sum / kBatterySamples, UINT16_MAX));
}

void Battery::see(std::optional<uint16_t> millivolts) {
  awaited_ = false;
  millivolts_ = millivolts;
  if (!millivolts) return;
  if (*millivolts < kNoBatteryMillivolts) {
    low_ = false;
  } else if (*millivolts < kBatteryLowMillivolts) {
    low_ = true;
  } else if (*millivolts >= kBatteryNotLowMillivolts) {
    low_ = false;
  }
}
