// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstddef>
#include <cstdint>

#include "run.h"

// Plays the chip's part in sleeping and waking, for anything with no real
// chip: the simulator's page and the tests. The board has the real one, and
// does not use this (src/main.cpp).
//
// It stands between a run and the other parts. It passes everything on but the
// order to sleep, which it keeps: the parts behind it are never told to sleep.
// While the meter is asleep nothing is asked of the run. The controls and the
// clock are watched as the chip would watch them, and when one that may wake
// the meter is used, the power switch is moved, or the time asked for is up,
// the run is started again and told what woke it (docs/adr/0004).
class Chip final : private Parts {
 public:
  explicit Chip(Parts& parts) : parts_(parts), run_(*this) {}
  Chip(const Chip&) = delete;  // its run drives this one, not a copy

  // The battery is joined, or the board reset.
  void powerUp(uint32_t nowMs);
  // One look at the controls, many times a second, asleep or awake.
  void step(uint32_t nowMs);
  bool asleep() const { return asleep_; }
  // Switched off: asleep, with only the power switch able to wake it.
  bool off() const { return asleep_ && order_.switchedOff; }
  // What the run was last told had started it, as a real chip can be asked.
  Woke woke() const { return woke_; }

 private:
  ControlStates controls() override { return parts_.controls(); }
  bool hasSensor() override { return parts_.hasSensor(); }
  bool setSensor(Sensitivity sensitivity) override { return parts_.setSensor(sensitivity); }
  bool sensorCounts(uint16_t& counts) override { return parts_.sensorCounts(counts); }
  bool sensorWhiteCounts(uint16_t& counts) override { return parts_.sensorWhiteCounts(counts); }
  void show(const ScreenText& text) override { parts_.show(text); }
  size_t load(const char* name, void* bytes, size_t length) override {
    return parts_.load(name, bytes, length);
  }
  bool store(const char* name, const void* bytes, size_t length) override {
    return parts_.store(name, bytes, length);
  }
  void sleep(const SleepOrder& order) override;

  Parts& parts_;
  Run run_;
  bool asleep_ = false;
  Woke woke_ = Woke::PowerUp;
  SleepOrder order_{};  // which controls may wake it from this sleep
  uint32_t nowMs_ = 0;  // the time of the look being taken
  uint32_t sleptMs_ = 0;
};
