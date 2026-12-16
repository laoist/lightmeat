#pragma once
#include <unity.h>

#include <cstring>
#include <vector>

#include "run.h"

// The fake the tests give a Run in place of the real parts. It stands in for
// the controls, the sensor, the screen, the board's memory and the chip's
// sleep. In test_run a test plays the chip: after a sleep it starts a new Run.
// In test_chip the Chip from lib/ is put in front of it and does that itself,
// so this fake is never told to sleep there.
struct FakeParts final : Parts {
  ControlStates now{};  // as the controls are held; clicks wait until looked at
  bool sensor = true;
  bool sensorBusy = false;
  int readingsBegun = 0;
  float lux = 0;
  ScreenText shown;
  int shows = 0;
  std::vector<uint8_t> memory;
  int writes = 0;
  bool asleep = false;
  SleepOrder order{};

  ControlStates controls() override {
    ControlStates looked = now;
    now.knobClicks = 0;
    return looked;
  }
  bool hasSensor() override { return sensor; }
  void beginReading() override { readingsBegun++; }
  bool readingReady(float& out) override {
    out = lux;
    return !sensorBusy;
  }
  void show(const ScreenText& text) override {
    shown = text;
    shows++;
  }
  size_t load(void* bytes, size_t length) override {
    size_t held = memory.size() < length ? memory.size() : length;
    std::memcpy(bytes, memory.data(), held);
    return held;
  }
  void store(const void* bytes, size_t length) override {
    TEST_ASSERT_FALSE_MESSAGE(asleep, "stored after it was sent to sleep");
    const uint8_t* from = static_cast<const uint8_t*>(bytes);
    memory.assign(from, from + length);
    writes++;
  }
  void sleep(const SleepOrder& asked) override {
    asleep = true;
    order = asked;
  }
};
