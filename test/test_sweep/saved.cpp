// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "saved.h"
#include "scales.h"
#include "lights.h"
#include "sweep.h"

// What is stored, swept: whatever bytes the board's memory hands back, the
// meter that wakes from them is one its controls could have made
// (docs/spec-v1.md, "Power and memory": "What it stored is not trusted when it
// wakes"). test_saved has each rule at a chosen value. This changes every byte
// of a block in turn, to every value a byte has.

namespace {

// What is wrong with a meter that its controls could not have made, or
// nothing. The rules are a camera's (lib/meter/camera.h), the scales'
// (lib/exposure/scales.h) and the meter's own (lib/meter/meter.h), and a
// scale's markings are those the knob stops at (sweep.h):
//
// - A camera's aperture is a marking of the scale or an exact aperture, its
//   time one of the set times and its fastest speed one of the shutter speeds,
//   and the time is not faster than the fastest speed.
// - Its rated ISO and its compensation are on their scales, and the film
//   loaded in it is one of the list.
// - A custom film keeps its name, and its box speed, threshold and exponent
//   are on their scales. It has no table and its figures do not end.
// - The calibration is on its scale, and one of the four cameras is selected.
// - A held reading is a light: a number, and not less than none.
// - It is on the main screen, with the knob where it rests: on the set value,
//   or on compensation when the selected camera is locked.
std::string whatTheKnobCouldNotReach(const Meter& meter) {
  if (meter.selectedCamera < 0 || meter.selectedCamera >= kCameraCount) {
    return formatted("camera %d is selected", meter.selectedCamera + 1);
  }
  for (int i = 0; i < kCameraCount; i++) {
    const CameraSlot& slot = meter.cameras[i];
    const Camera& camera = slot.values();
    std::string wrong;
    if (camera.set != Set::Aperture && camera.set != Set::Time) {
      wrong = "set value is neither";
    } else if (!isMarking(kApertures, camera.fNumber) &&
               !isMarking(kExactApertures, camera.fNumber)) {
      wrong = formatted("aperture is f/%.9g", camera.fNumber);
    } else if (!isMarking(kSetTimes, camera.seconds)) {
      wrong = formatted("time is %.9g s", camera.seconds);
    } else if (!isMarking(kFastestSpeeds, camera.fastestSeconds)) {
      wrong = formatted("fastest speed is %.9g s", camera.fastestSeconds);
    } else if (camera.seconds < camera.fastestSeconds) {
      wrong = formatted("time is %.9g s, faster than its fastest speed, %.9g s", camera.seconds,
                   camera.fastestSeconds);
    } else if (!isMarking(kRatedIsos, camera.ratedIso)) {
      wrong = formatted("rated ISO is %.9g", camera.ratedIso);
    } else if (!isMarking(kCompensations, camera.compensationStops)) {
      wrong = formatted("compensation is %.9g", camera.compensationStops);
    } else if (placeInFilms(slot.film()) < 1 || placeInFilms(slot.film()) > filmCount()) {
      wrong = formatted("film is number %d of %d", placeInFilms(slot.film()), filmCount());
    }
    if (!wrong.empty()) return formatted("camera %d's %s", i + 1, wrong.c_str());
  }
  for (int i = 0; i < kCustomFilmCount; i++) {
    const Film& film = meter.customFilms[i];
    std::string wrong;
    if (std::strcmp(film.name, newCustomFilm(i).name) != 0) {
      wrong = "name is another";
    } else if (!isMarking(kRatedIsos, film.boxSpeed)) {
      wrong = formatted("box speed is %.9g", film.boxSpeed);
    } else if (!isMarking(kThresholds, film.reciprocity.thresholdSeconds)) {
      wrong = formatted("threshold is %.9g s", film.reciprocity.thresholdSeconds);
    } else if (!isMarking(kExponents, film.reciprocity.exponent)) {
      wrong = formatted("exponent is %.9g", film.reciprocity.exponent);
    } else if (film.reciprocity.pointCount != 0 || film.reciprocity.figuresEnd) {
      wrong = "correction is not a threshold and an exponent";
    }
    if (!wrong.empty()) return formatted("custom film %d's %s", i + 1, wrong.c_str());
  }
  if (!isMarking(kCalibrations, meter.calibrationStops)) {
    return formatted("the calibration is %.9g", meter.calibrationStops);
  }
  if (meter.hasReading && !(std::isfinite(meter.lux) && meter.lux >= 0.0f)) {
    return formatted("the held reading is %.9g lux", meter.lux);
  }
  if (meter.settings.where() != Where::MainScreen) return "it is not on the main screen";
  bool locked = meter.cameras[meter.selectedCamera].locked();
  if (meter.field != (locked ? Field::Compensation : Field::SetValue)) {
    return "the knob is not where it rests";
  }
  return "";
}

// A meter with other than a new meter's values in every camera and every
// custom film, so that a block of its own is told from a new meter's whichever
// byte of it is changed.
Meter usedMeter() {
  Meter meter = newMeter();
  for (int i = 0; i < kCameraCount; i++) {
    CameraSlot& camera = meter.cameras[i];
    // Any film but the first, and another for each. The last camera has a
    // custom film: the list ends with them, so the one before the first.
    camera.load(turnFilm(LoadedFilm{}, i < 3 ? 7 * i + 3 : -1), meter.customFilms);
    camera.turnSetValue(i + 2);
    camera.turnCompensation(2 * i + 1);
    camera.turnRatedIso(-i - 1);
    camera.turnFastest(i + 1);
  }
  meter.cameras[1].swapSet(std::nullopt);   // its time is set
  meter.cameras[1].turnSetValue(9);
  meter.cameras[2].turnExactAperture(270);  // a pinhole camera: an exact aperture, and locked
  meter.cameras[2].flipLock();
  for (int i = 0; i < kCustomFilmCount; i++) {
    Film& film = meter.customFilms[i];
    film.boxSpeed = stepRatedIso(film.boxSpeed, i + 1);
    film.reciprocity = formula(stepThresholdSeconds(1.0f, i + 1), stepExponent(1.0f, 10 * i + 7));
  }
  meter.calibrationStops = stepCalibration(0.0f, -7);
  meter.sleeps = false;
  meter.selectedCamera = 2;
  restKnob(meter);
  takeReading(meter, 26.9f);
  return meter;
}

// Where things are in a block, as numbers to count bytes with.
const int kBlockBytes = sizeof(Saved);
const int kLayoutAt = offsetof(Saved, layout);
const int kCheckAt = offsetof(Saved, check);
const int kLightAt = offsetof(Saved, lux);
uint8_t& byteAt(Saved& saved, int at) { return reinterpret_cast<uint8_t*>(&saved)[at]; }

// The block's check, as lib/meter/saved.cpp works it out, so that a changed
// block can be given the check that is right for it: without that a sweep
// tests only the check, which turns nearly every changed block away. Only the
// meter's own code has the sum, and test_saved finds a block's check by
// trying all 65 536, which the sweep's tens of thousands of blocks cannot
// each do. So this is a copy, and it is held to the meter's own: the first
// test here fails if it is not the check the meter gives its own block, and
// every block that is changed and given its check has to be seen to be read.
uint16_t checkOf(const Saved& saved) {
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&saved);
  uint16_t sum = 0;
  for (int i = 0; i < kCheckAt; i++) sum = static_cast<uint16_t>(sum * 31 + bytes[i]);
  return sum;
}

// The meter a block gives. The bytes are handed over in room of exactly their
// length, so that a read past the end of them is one a sanitized run sees.
Meter restored(const void* bytes, size_t length) {
  const uint8_t* from = static_cast<const uint8_t*>(bytes);
  std::vector<uint8_t> room(from, from + length);
  return restoreMeter(room.data(), room.size());
}
Meter restored(const Saved& saved) { return restored(&saved, sizeof saved); }
Meter restoredWithItsCheck(Saved saved) {
  saved.check = checkOf(saved);
  return restored(saved);
}

bool asNew(const Meter& meter) {
  static const Saved fresh = saveMeter(newMeter());
  const Saved saved = saveMeter(meter);
  return std::memcmp(&saved, &fresh, sizeof saved) == 0;
}

}  // namespace

// The sweep's own footing. Its copy of the check is the meter's, for a new
// meter's block and for a used one's. The used meter is one the controls made,
// by this suite's own account of that. And its block comes back as it was,
// and is nothing like a new meter's.
void test_the_sweeps_check_is_the_meters_and_its_block_is_one_the_meter_reads(void) {
  const Saved used = saveMeter(usedMeter()), fresh = saveMeter(newMeter());
  TEST_ASSERT_EQUAL_HEX16(fresh.check, checkOf(fresh));
  TEST_ASSERT_EQUAL_HEX16(used.check, checkOf(used));
  TEST_ASSERT_EQUAL_STRING("", whatTheKnobCouldNotReach(usedMeter()).c_str());
  TEST_ASSERT_EQUAL_STRING("", whatTheKnobCouldNotReach(newMeter()).c_str());

  const Saved again = saveMeter(restored(used));
  TEST_ASSERT_EQUAL_MEMORY(&used, &again, sizeof used);
  TEST_ASSERT_FALSE(asNew(restored(used)));
}

// Every byte of a good block, changed in turn to each of the 255 other values
// a byte has, with the block's check made right for it. The block is read: it
// is nothing like a new meter's, unless the byte is the layout's, which no
// check makes good. And the meter is one the knob could have reached.
//
// The same byte changed with the check left alone is a damaged block, and
// gives a new meter: every byte under the check, and the check's own two. (The
// two bytes after the check are room the block does not use.) That is tried
// once a byte, with all its bits turned over.
void test_every_byte_of_a_block_changed_in_turn_gives_a_meter_the_knob_could_have_reached(void) {
  const Saved good = saveMeter(usedMeter());
  for (int at = 0; at < kBlockBytes; at++) {
    Saved damaged = good;
    byteAt(damaged, at) ^= 0xFF;
    if (at < kCheckAt + static_cast<int>(sizeof good.check) && !asNew(restored(damaged))) {
      SWEEP_FAIL("byte %d changed, its check left alone: the block is read", at);
    }

    for (int value = 0; value < 256; value++) {
      Saved changed = good;
      if (byteAt(changed, at) == value) continue;
      byteAt(changed, at) = static_cast<uint8_t>(value);
      Meter meter = restoredWithItsCheck(changed);
      if (asNew(meter) != (at == kLayoutAt)) {
        SWEEP_FAIL("byte %d changed to 0x%02X, with its check: the block is %s", at, value,
                   asNew(meter) ? "not read, and the sweep has tested nothing" : "read");
      }
      std::string wrong = whatTheKnobCouldNotReach(meter);
      if (!wrong.empty()) {
        SWEEP_FAIL("byte %d changed to 0x%02X, with its check: %s", at, value, wrong.c_str());
      }
    }
  }
}

// A changed byte makes few of the numbers a float can hold. So each four
// bytes of the block in turn, which is each of its numbers, is made every odd
// thing a float can be (sweep.h): not a number, infinite, nothing, less than
// nothing, too small and too large for any scale, and numbers between a
// scale's markings.
void test_every_number_of_a_block_made_an_odd_one_gives_a_meter_the_knob_could_have_reached(void) {
  const Saved good = saveMeter(usedMeter());
  for (int at = 0; at + static_cast<int>(sizeof(float)) <= kCheckAt; at += sizeof(float)) {
    for (float odd : kOddNumbers) {
      Saved changed = good;
      std::memcpy(&byteAt(changed, at), &odd, sizeof odd);
      std::string wrong = whatTheKnobCouldNotReach(restoredWithItsCheck(changed));
      if (!wrong.empty()) {
        SWEEP_FAIL("the number at byte %d made %.9g, with its check: %s", at, odd, wrong.c_str());
      }
    }
  }
}

// Memory that was never written, or was wiped, is one byte over and over:
// 0xFF, or nothing. Every such block, with the layout and the check a good
// block has, so that it is read. A block of 0xFF has no number in it at all,
// and no film's name ends.
void test_a_block_of_any_one_byte_gives_a_meter_the_knob_could_have_reached(void) {
  const Saved good = saveMeter(usedMeter());
  for (int value = 0; value < 256; value++) {
    Saved filled;
    std::memset(&filled, value, sizeof filled);
    if (!asNew(restored(filled)) && value != good.layout) {
      SWEEP_FAIL("a block of 0x%02X, as it is: the block is read", value);
    }
    filled.layout = good.layout;
    std::string wrong = whatTheKnobCouldNotReach(restoredWithItsCheck(filled));
    if (!wrong.empty()) SWEEP_FAIL("a block of 0x%02X, with its check: %s", value, wrong.c_str());
  }
}

// docs/spec-v1.md: an incomplete block gives a new meter. Every length from
// none to twice a block's, but a block's own: the bytes are a good block's,
// cut short, or a good block and then more.
void test_a_block_of_any_wrong_length_gives_a_new_meter(void) {
  const Saved good = saveMeter(usedMeter());
  uint8_t twice[2 * sizeof(Saved)];
  std::memcpy(twice, &good, sizeof good);
  std::memcpy(twice + sizeof good, &good, sizeof good);
  for (int length = 0; length <= 2 * kBlockBytes; length++) {
    if (length == kBlockBytes) continue;
    if (!asNew(restored(twice, length))) SWEEP_FAIL("%d bytes of a block are read", length);
  }
}

// FINDING, left for the owner to decide (issue #65). A held reading is a light
// the sensor gave, and the most its sums give is 2.1e8 lux: all its counts at
// the least gain and the shortest time. restoreMeter keeps any stored light
// that is a number and not less than none. So a block can wake the meter
// holding a reading that no sensor gave: the used meter's block with the top
// byte of its light changed to 0x4D holds 4.5e8 lux. And from about 1e35 lux
// the exposure sum has no number for the light: with that byte at 0x7E the
// block holds 1.43e38 lux, the metered time is 0 s, and the screen shows a
// result of "1s" with nothing left over. Take the first line away to see it
// fail.
void test_a_stored_reading_is_a_light_the_sensor_could_have_given(void) {
  TEST_IGNORE_MESSAGE("FINDING (#65): restoreMeter keeps a stored light the sensor could not have "
                      "given. A block with the top byte of its light changed to 0x4D wakes holding "
                      "4.5e8 lux, where the sensor gives 2.1e8 at most. At 0x7E it holds 1.43e38 "
                      "lux, and the result from that is a metered time of 0 s, shown as 1s.");
  const float brightest = brightestLux();
  const Saved good = saveMeter(usedMeter());
  for (int at = kLightAt; at < kLightAt + static_cast<int>(sizeof good.lux); at++) {
    for (int value = 0; value < 256; value++) {
      Saved changed = good;
      byteAt(changed, at) = static_cast<uint8_t>(value);
      Meter meter = restoredWithItsCheck(changed);
      if (meter.hasReading && !(meter.lux <= brightest)) {
        SWEEP_FAIL("byte %d changed to 0x%02X, with its check: the held reading is %.9g lux, and "
                   "the most the sensor gives is %.9g lux",
                   at, value, meter.lux, brightest);
      }
    }
  }
}

void sweepWhatIsStored(void) {
  UnitySetTestFile(__FILE__);
  RUN_TEST(test_the_sweeps_check_is_the_meters_and_its_block_is_one_the_meter_reads);
  RUN_TEST(test_every_byte_of_a_block_changed_in_turn_gives_a_meter_the_knob_could_have_reached);
  RUN_TEST(test_every_number_of_a_block_made_an_odd_one_gives_a_meter_the_knob_could_have_reached);
  RUN_TEST(test_a_block_of_any_one_byte_gives_a_meter_the_knob_could_have_reached);
  RUN_TEST(test_a_block_of_any_wrong_length_gives_a_new_meter);
  RUN_TEST(test_a_stored_reading_is_a_light_the_sensor_could_have_given);
}
