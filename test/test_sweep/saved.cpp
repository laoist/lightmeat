// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <optional>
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
//
// There are two blocks, and each is swept: the settings' first, and then the
// calibration's, which is kept apart from it (docs/spec-v1.md, "Calibration").
// Whatever bytes the calibration's block is, the meter has a figure of the
// calibration's scale or has no calibration, and nothing in the settings'
// block gives it one.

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
// - Its calibration, if it has one, is on its scale, and one of the four
//   cameras is selected.
// - What it holds of a reading is none, or a light the meter stands behind:
//   "only a light the meter stands behind ... is stored" (docs/spec-v1.md,
//   "Reading"). That light is one a reading could have given, from the floor
//   to the most (lights.h).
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
  if (meter.calibrationStops && !isMarking(kCalibrations, *meter.calibrationStops)) {
    return formatted("the calibration is %.9g", *meter.calibrationStops);
  }
  if (meter.reading) {
    std::optional<float> lux = meter.reading->lux();
    if (!lux) return "it holds a reading that is not a light";
    if (!(*lux >= kFloorLux && *lux <= brightestLux())) {
      return formatted("the held reading is %.9g lux", *lux);
    }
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
  takeReading(meter, lightOf(26.9f));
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
uint16_t sumOf(const void* block, int count, uint16_t from) {
  const uint8_t* bytes = static_cast<const uint8_t*>(block);
  uint16_t sum = from;
  for (int i = 0; i < count; i++) sum = static_cast<uint16_t>(sum * 31 + bytes[i]);
  return sum;
}
uint16_t checkOf(const Saved& saved) { return sumOf(&saved, kCheckAt, 0); }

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

// The calibration's block, the same way. Its check is the same sum, begun
// from a number of its own, and this copy of it is held to the meter's own as
// the other is: by the first of the calibration's tests below.
const int kCalibrationBytes = sizeof(SavedCalibration);
uint8_t& byteAt(SavedCalibration& saved, int at) { return reinterpret_cast<uint8_t*>(&saved)[at]; }
uint16_t checkOf(const SavedCalibration& saved) {
  return sumOf(&saved, offsetof(SavedCalibration, check), 0xCA1B);
}

// The calibration a block gives, from room of exactly its length.
std::optional<float> calibrationFrom(const void* bytes, size_t length) {
  const uint8_t* from = static_cast<const uint8_t*>(bytes);
  std::vector<uint8_t> room(from, from + length);
  return restoreCalibration(room.data(), room.size());
}
std::optional<float> calibrationFrom(const SavedCalibration& saved) {
  return calibrationFrom(&saved, sizeof saved);
}

// What a block with its check right is to give, by the spec and not by the
// meter's code: calibration moves in tenths of a stop from -5 to +5
// (docs/spec-v1.md, "Screen and controls"), so that many tenths is the figure
// as it is written, "-0.7", and past 50 either way there is none. The number
// is read from its writing, so no sum of the meter's is repeated here.
std::optional<float> figureOf(int tenths) {
  if (tenths < -50 || tenths > 50) return std::nullopt;
  const int size = tenths < 0 ? -tenths : tenths;
  return std::strtof(formatted("%s%d.%d", tenths < 0 ? "-" : "", size / 10, size % 10).c_str(),
                     nullptr);
}

// What is wrong with what a block gave, when its check was made right, or
// nothing. It is to be the scale's own figure, to the last digit, or none.
std::string wrongCalibration(const SavedCalibration& saved, std::optional<float> gave) {
  std::optional<float> right = figureOf(saved.tenths);
  if (gave == right) return "";
  if (!gave) return formatted("%d tenths, which the scale has, is no calibration", saved.tenths);
  if (!right) return formatted("%d tenths, which the scale has not, is %.9g", saved.tenths, *gave);
  return formatted("%d tenths is %.9g, and the scale has %.9g", saved.tenths, *gave, *right);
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
      // The calibration is not in this block, so no byte of it is one.
      if (meter.calibrationStops) {
        SWEEP_FAIL("byte %d changed to 0x%02X, with its check: the settings' block gave the meter "
                   "a calibration, %.9g",
                   at, value, *meter.calibrationStops);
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

// A held reading is a light the meter stands behind, and the most a reading
// gives is 2.1e8 lux: a count short of full at the least gain and the shortest
// time. This sweep found restoreMeter keeping any stored light that was a
// number and not less than none: the used meter's block with the top byte of
// its light changed to 0x4D woke holding 4.5e8 lux, and with it at 0x7E,
// 1.43e38 lux, for which the exposure sum has no number: the metered time was
// 0 s, shown as a result of "1s" with nothing left over. restoreMeter now
// wakes with no reading.
//
// Restated twice since. The most was all the counts, and a full sensor is no
// longer a light, so it is a count short of them. And there is a least: a
// stored light under the floor is one the meter now calls too dark and does
// not store, so it wakes with no reading too. The used meter's block with the
// top byte of its light changed to 0x00 held 2.0e-38 lux, and woke showing
// "too dark".
void test_a_stored_reading_is_a_light_a_reading_could_have_given(void) {
  const float brightest = brightestLux();
  const Saved good = saveMeter(usedMeter());
  for (int at = kLightAt; at < kLightAt + static_cast<int>(sizeof good.lux); at++) {
    for (int value = 0; value < 256; value++) {
      Saved changed = good;
      byteAt(changed, at) = static_cast<uint8_t>(value);
      Meter meter = restoredWithItsCheck(changed);
      if (!meter.reading) continue;
      std::optional<float> lux = meter.reading->lux();
      if (!lux) {
        SWEEP_FAIL("byte %d changed to 0x%02X, with its check: it holds a reading that is not a "
                   "light",
                   at, value);
      }
      if (!(*lux >= kFloorLux && *lux <= brightest)) {
        SWEEP_FAIL("byte %d changed to 0x%02X, with its check: the held reading is %.9g lux, and "
                   "a reading gives from %.9g to %.9g lux",
                   at, value, *lux, kFloorLux, brightest);
      }
    }
  }
}

// The calibration's block. The sweep's footing first: the scale the knob
// stops at is the spec's, 101 figures from -5 to +5, each the tenth it is
// written as. The sweep's copy of the check is the meter's, for every figure
// of the scale. And each of them comes back from its block as itself, to the
// last digit.
void test_every_figure_of_the_calibrations_scale_comes_back_from_its_block_as_itself(void) {
  TEST_ASSERT_EQUAL(101, kCalibrations.size());
  for (int tenths = -50; tenths <= 50; tenths++) {
    if (!(figureOf(tenths) == kCalibrations[tenths + 50])) {
      SWEEP_FAIL("%d tenths is %.9g on the scale", tenths, kCalibrations[tenths + 50]);
    }
  }
  for (float figure : kCalibrations) {
    const SavedCalibration saved = saveCalibration(figure);
    if (saved.check != checkOf(saved)) {
      SWEEP_FAIL("the block of %.9g: the sweep's check is not the meter's", figure);
    }
    std::optional<float> back = calibrationFrom(saved);
    if (!(back == figure)) {
      SWEEP_FAIL("the block of %.9g gives %s", figure,
                 back ? formatted("%.9g", *back).c_str() : "no calibration");
    }
  }
}

// Every byte of a good block, changed in turn to each of the 255 other values
// a byte has. With its check left alone it is a damaged block, and is no
// calibration: that holds for the check's own two bytes too, and the block
// has no others. With its check made right it is another figure's block, and
// gives that figure if the scale has it and none if not. It never gives a
// figure off the scale, and the block holds a whole number of tenths, so
// there is nothing in it that could be read as not a number.
void test_every_byte_of_a_calibration_block_changed_in_turn_gives_a_figure_of_the_scale_or_none(
    void) {
  const SavedCalibration good = saveCalibration(-0.7f);
  for (int at = 0; at < kCalibrationBytes; at++) {
    for (int value = 0; value < 256; value++) {
      SavedCalibration changed = good;
      if (byteAt(changed, at) == value) continue;
      byteAt(changed, at) = static_cast<uint8_t>(value);
      if (std::optional<float> read = calibrationFrom(changed)) {
        SWEEP_FAIL("byte %d changed to 0x%02X, its check left alone: the block is read, as %.9g",
                   at, value, *read);
      }
      changed.check = checkOf(changed);
      std::string wrong = wrongCalibration(changed, calibrationFrom(changed));
      if (!wrong.empty()) {
        SWEEP_FAIL("byte %d changed to 0x%02X, with its check: %s", at, value, wrong.c_str());
      }
    }
  }
}

// A changed byte makes few of the figures a block can hold. So every one of
// them: each of the 65 536 numbers of tenths its two bytes can be, with its
// check made right. The 101 that the scale has are read, each as the scale's
// own figure, and the 65 435 others are no calibration: none is moved onto
// the scale, as a setting off its scale is.
void test_every_figure_a_calibration_block_can_hold_is_one_of_the_scale_or_none(void) {
  int read = 0;
  for (int tenths = INT16_MIN; tenths <= INT16_MAX; tenths++) {
    SavedCalibration saved;
    saved.tenths = static_cast<int16_t>(tenths);
    saved.check = checkOf(saved);
    std::optional<float> gave = calibrationFrom(saved);
    std::string wrong = wrongCalibration(saved, gave);
    if (!wrong.empty()) SWEEP_FAIL("with its check: %s", wrong.c_str());
    if (gave) read++;
  }
  TEST_ASSERT_EQUAL(101, read);
}

// Every check there is, on a good figure's block and on one whose figure the
// scale has not: the good figure is read with one check of the 65 536, its
// own, and the other with none.
void test_a_calibration_block_is_read_with_its_own_check_and_no_other(void) {
  const SavedCalibration good = saveCalibration(-0.7f);
  for (int check = 0; check <= 0xFFFF; check++) {
    SavedCalibration saved = good;
    saved.check = static_cast<uint16_t>(check);
    if (calibrationFrom(saved).has_value() != (saved.check == good.check)) {
      SWEEP_FAIL("-0.7 with the check 0x%04X: the block is %s", check,
                 saved.check == good.check ? "not read" : "read");
    }
    saved.tenths = 51;
    if (calibrationFrom(saved)) SWEEP_FAIL("+5.1 with the check 0x%04X: the block is read", check);
  }
}

// Memory that was never written, or was wiped, is one byte over and over. No
// such block is a calibration as it is: one of nothing but zeros is not +0.0.
// With its check made right it is whatever figure its two bytes are, as any
// block is: nothing added for zeros, -0.1 for 0xFF, and none for the rest.
void test_a_calibration_block_of_any_one_byte_is_no_calibration(void) {
  for (int value = 0; value < 256; value++) {
    SavedCalibration filled;
    std::memset(&filled, value, sizeof filled);
    if (std::optional<float> read = calibrationFrom(filled)) {
      SWEEP_FAIL("a block of 0x%02X, as it is: the block is read, as %.9g", value, *read);
    }
    filled.check = checkOf(filled);
    std::string wrong = wrongCalibration(filled, calibrationFrom(filled));
    if (!wrong.empty()) SWEEP_FAIL("a block of 0x%02X, with its check: %s", value, wrong.c_str());
  }
}

// Every length from none to four times a block's, but a block's own: the
// bytes are a good block's, cut short, or a good block and then more.
void test_a_calibration_block_of_any_wrong_length_is_no_calibration(void) {
  const SavedCalibration good = saveCalibration(-0.7f);
  const SavedCalibration four[4] = {good, good, good, good};
  for (int length = 0; length <= 4 * kCalibrationBytes; length++) {
    if (length == kCalibrationBytes) continue;
    if (calibrationFrom(four, length)) SWEEP_FAIL("%d bytes of a block are read", length);
  }
}

void sweepWhatIsStored(void) {
  UnitySetTestFile(__FILE__);
  RUN_TEST(test_the_sweeps_check_is_the_meters_and_its_block_is_one_the_meter_reads);
  RUN_TEST(test_every_byte_of_a_block_changed_in_turn_gives_a_meter_the_knob_could_have_reached);
  RUN_TEST(test_every_number_of_a_block_made_an_odd_one_gives_a_meter_the_knob_could_have_reached);
  RUN_TEST(test_a_block_of_any_one_byte_gives_a_meter_the_knob_could_have_reached);
  RUN_TEST(test_a_block_of_any_wrong_length_gives_a_new_meter);
  RUN_TEST(test_a_stored_reading_is_a_light_a_reading_could_have_given);
  RUN_TEST(test_every_figure_of_the_calibrations_scale_comes_back_from_its_block_as_itself);
  RUN_TEST(test_every_byte_of_a_calibration_block_changed_in_turn_gives_a_figure_of_the_scale_or_none);
  RUN_TEST(test_every_figure_a_calibration_block_can_hold_is_one_of_the_scale_or_none);
  RUN_TEST(test_a_calibration_block_is_read_with_its_own_check_and_no_other);
  RUN_TEST(test_a_calibration_block_of_any_one_byte_is_no_calibration);
  RUN_TEST(test_a_calibration_block_of_any_wrong_length_is_no_calibration);
}
