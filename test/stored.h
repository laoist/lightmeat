// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include "fake_parts.h"
#include "saved.h"

// What a meter stores and what one wakes as, for the tests of lib/meter/saved:
// each goes through SavedMeter and the fake parts' memory, as the meter does.
// Include test/driver_unity.h as well, which says what a failure does.

// The block a meter leaves in the memory under a name.
template <class Block>
Block blockStoredBy(const Meter& meter, const char* name) {
  FakeParts parts;
  SavedMeter(parts).store(meter, 0);
  Block block{};
  if (parts.memory[name].size() != sizeof block) {
    driverFailed(std::string("the meter stored no whole block under ") + name);
    return block;
  }
  std::memcpy(&block, parts.memory[name].data(), sizeof block);
  return block;
}
inline Saved settingsStoredBy(const Meter& meter) {
  return blockStoredBy<Saved>(meter, kSettingsName);
}
inline SavedCalibration calibrationStoredAt(float stops) {
  Meter meter = newMeter();
  meter.calibration = Calibration::restored(stops);
  return blockStoredBy<SavedCalibration>(meter, kCalibrationName);
}

// The meter that wakes on a memory with those bytes under a name, and nothing
// under the other.
inline Meter wokenOn(const char* name, const void* bytes, size_t length) {
  const uint8_t* from = static_cast<const uint8_t*>(bytes);
  FakeParts parts;
  parts.memory[name].assign(from, from + length);
  return SavedMeter(parts).wake();
}
inline Meter wokenOn(const Saved& block) { return wokenOn(kSettingsName, &block, sizeof block); }
inline std::optional<float> calibrationWokenOn(const void* bytes, size_t length) {
  return wokenOn(kCalibrationName, bytes, length).calibration.stops();
}
inline std::optional<float> calibrationWokenOn(const SavedCalibration& block) {
  return calibrationWokenOn(&block, sizeof block);
}

// The blocks' checks, as lib/meter/saved.cpp works them out, so that a block
// a test has changed can be given the check that is right for it: without that
// a test of what is in a block tests only its check. The meter's own code does
// not give the sum out, so this is a copy, the tests' only one. It is held to
// the check of blocks the meter stored itself, in test_saved and in the sweep,
// so that a change to what is stored is still caught.
inline uint16_t sumOf(const void* block, size_t count, uint16_t from) {
  const uint8_t* bytes = static_cast<const uint8_t*>(block);
  uint16_t sum = from;
  for (size_t i = 0; i < count; i++) sum = static_cast<uint16_t>(sum * 31 + bytes[i]);
  return sum;
}
// A settings block's check is two bytes, four from its end: the two after it
// are room it does not use. The block may be another firmware's, and longer.
inline uint16_t settingsCheckOf(const std::vector<uint8_t>& block) {
  return sumOf(block.data(), block.size() - 4, 0);
}
inline uint16_t checkOf(const Saved& block) { return sumOf(&block, offsetof(Saved, check), 0); }
inline uint16_t checkOf(const SavedCalibration& block) {
  return sumOf(&block, offsetof(SavedCalibration, check), 0xCA1B);
}
template <class Block>
Block withItsCheck(Block block) {
  block.check = checkOf(block);
  return block;
}
