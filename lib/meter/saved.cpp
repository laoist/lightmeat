// SPDX-License-Identifier: GPL-3.0-or-later

#include "saved.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <optional>
#include <string>

#include "run.h"
#include "scales.h"

static_assert(std::char_traits<char>::length(kSettingsName) <= kBlockNameLength &&
                  std::char_traits<char>::length(kCalibrationName) <= kBlockNameLength,
              "the board's memory refuses a longer name");

namespace {
const uint32_t kStoreMs = 3000;  // how long the meter is left alone before it is stored
// A store that fails is tried again, and how soon is set by what a try may
// cost. The board's memory is a log in flash, five pages of 126 entries, and a
// page is erased when the log has filled it; a store of the settings adds 9
// entries, so a page is erased once in about fourteen stores, and flash is
// commonly good for 100,000 erases of a page (docs/adr/0009, which has these
// from Espressif's account of the memory and from the core's table of
// partitions). Espressif does not say what a store that fails leaves behind,
// so each is counted here as the most it could cost, an erase of a page.
// Tried again at every look, a hundred times a second, a memory that had
// stopped storing would then be through a page's 100,000 in 17 minutes.
//
// So the first try after a failure waits 10 seconds, and each failure after
// it doubles the wait: 10, 20, 40 seconds and on. A fault that passes is
// caught soon: Espressif names a weak battery as one, whose erases "may
// occasionally fail to complete" (the same account, "Unstable Power
// Conditions"). A memory that never stores again is tried less and less:
// three times in the minute a meter is awake, 3, 13 and 33 seconds after the
// last touch, with one more as it sleeps; five times and one more in the five
// minutes it stays awake where it is being checked; and about thirty times
// in a year for a meter that is never let sleep. At four tries a waking, a
// meter woken a hundred times a day takes 250 days to make the 100,000 tries
// that, at the worst, one page is good for.
const uint32_t kStoreAgainMs = 10000;
// The wait is doubled this many times at most, which is 30 days: twice that
// would not fit in the millisecond count.
const int kMostDoublings = 18;

const uint8_t kLayout = 7;

// A sum of a block's bytes up to its check, enough to catch a block that was
// only partly written or has faded. It is begun from a number.
uint16_t sumOf(const void* block, size_t count, uint16_t from) {
  const uint8_t* bytes = static_cast<const uint8_t*>(block);
  uint16_t sum = from;
  for (size_t i = 0; i < count; i++) sum = static_cast<uint16_t>(sum * 31 + bytes[i]);
  return sum;
}

uint16_t checkOf(const Saved& saved) { return sumOf(&saved, offsetof(Saved, check), 0); }

// The calibration's sum is begun from a number of its own. Begun from
// nothing, a block of nothing but zeros, as wiped memory is, would be a
// calibration of +0.0 with its check right.
const uint16_t kCalibrationSumFrom = 0xCA1B;
uint16_t checkOf(const SavedCalibration& saved) {
  return sumOf(&saved, offsetof(SavedCalibration, check), kCalibrationSumFrom);
}
// The block holds tenths of a stop, whatever a click of the knob is.
const float kTenthsToAStop = 10.0f;
static_assert(sizeof(SavedCalibration) == 4, "the block has no gap for the check to miss");

Saved settingsOf(const Meter& meter) {
  Saved saved;
  std::memset(&saved, 0, sizeof saved);  // the gaps between fields too, so the check is steady
  saved.layout = kLayout;
  saved.selectedCamera = static_cast<uint8_t>(meter.selectedCamera);
  saved.sleeps = meter.sleeps;
  for (int i = 0; i < kCameraCount; i++) {
    const CameraSlot& slot = meter.cameras[i];
    SavedCamera& to = saved.cameras[i];
    const Camera& camera = slot.values();
    to.setsTime = camera.set == Set::Time;
    to.locked = slot.locked();
    storeFilm(slot.film(), to.film);
    to.fNumber = camera.fNumber;
    to.seconds = slot.chosenSeconds();
    to.fastestSeconds = camera.fastestSeconds;
    to.ratedIso = camera.ratedIso;
    to.compensationStops = camera.compensationStops;
  }
  for (int i = 0; i < kCustomFilmCount; i++) {
    const Film& film = meter.customFilms[i];
    saved.customFilms[i] = {film.boxSpeed, film.reciprocity.thresholdSeconds,
                            film.reciprocity.exponent};
  }
  saved.check = checkOf(saved);
  return saved;
}

// The settings that were stored, as a meter with no calibration: that is in
// the other block.
Meter restoreSettings(const std::optional<Saved>& block) {
  Meter meter = newMeter();  // also the answer when the block cannot be used
  if (!block) return meter;
  const Saved& saved = *block;
  if (saved.layout != kLayout || saved.check != checkOf(saved)) return meter;

  // From here on each value is checked on its own. `meter` holds a new meter's
  // values, which are the fallbacks.
  if (saved.selectedCamera < kCameraCount) meter.selectedCamera = saved.selectedCamera;
  meter.sleeps = saved.sleeps;
  for (int i = 0; i < kCameraCount; i++) {
    // A camera's numbers are handed over as they were stored. The camera puts
    // each on its scale and keeps its own rules with them (lib/meter/camera).
    const SavedCamera& from = saved.cameras[i];
    Camera stored{};
    stored.set = from.setsTime ? Set::Time : Set::Aperture;
    stored.fNumber = from.fNumber;
    stored.seconds = from.seconds;
    stored.fastestSeconds = from.fastestSeconds;
    stored.ratedIso = from.ratedIso;
    stored.compensationStops = from.compensationStops;
    // A film this firmware does not know is no film to hand over.
    LoadedFilm named;
    std::optional<LoadedFilm> film;
    if (filmNamed(from.film, named)) film = named;
    meter.cameras[i] = CameraSlot::restored(stored, from.locked, film);
  }
  for (int i = 0; i < kCustomFilmCount; i++) {
    const SavedFilm& from = saved.customFilms[i];
    Film& film = meter.customFilms[i];  // keeps the name newMeter gave it
    film.boxSpeed = onScale(Scale::RatedIso, from.boxSpeed, film.boxSpeed);
    film.reciprocity.thresholdSeconds =
        onScale(Scale::ThresholdSeconds, from.thresholdSeconds, film.reciprocity.thresholdSeconds);
    film.reciprocity.exponent = onScale(Scale::Exponent, from.exponent, film.reciprocity.exponent);
  }
  restKnob(meter);  // which for a locked camera is not where a new meter has it
  return meter;
}

SavedCalibration calibrationOf(float stops) {
  SavedCalibration saved;
  saved.tenths = static_cast<int16_t>(std::lround(stops * kTenthsToAStop));
  saved.check = checkOf(saved);
  return saved;
}

// A block that is not there is no calibration. One that could not be read, or
// that cannot be trusted, is a calibration that was lost.
Calibration restoreCalibration(const std::optional<SavedCalibration>& saved, bool unread) {
  if (!saved) return unread ? Calibration::lost() : Calibration();
  if (saved->check != checkOf(*saved)) return Calibration::lost();
  Calibration calibration = Calibration::restored(saved->tenths / kTenthsToAStop);
  return calibration.stops() ? calibration : Calibration::lost();
}

// The block the memory holds under a name, or none if it has none of that
// size. `unread` is whether it could not be read, and so may be there.
template <class Block>
std::optional<Block> loadBlock(Parts& parts, const char* name, bool& unread) {
  Block block;
  std::optional<size_t> length = parts.load(name, &block, sizeof block);
  unread = !length;
  if (length != sizeof block) return std::nullopt;
  return block;
}

// The board's memory wears a little with each write, so a block is written
// only if it is not what the memory holds under that name already. Answers
// whether the memory now holds it: it did already, or the store worked.
// A store that failed leaves it unknown what the memory holds.
template <class Block>
bool storeIfChanged(Parts& parts, const char* name, std::optional<Block>& held,
                    const Block& block) {
  if (held && std::memcmp(&block, &*held, sizeof block) == 0) return true;
  held.reset();
  if (!parts.store(name, &block, sizeof block)) return false;
  held = block;
  return true;
}
}  // namespace

Meter SavedMeter::wake() {
  settingsTries_ = calibrationTries_ = Tries();
  settings_ = loadBlock<Saved>(parts_, kSettingsName, settingsUnread_);
  // With settings unread there is a store to fail, so that the screen says so.
  settingsTries_.unstored = settingsUnread_;
  Meter meter = restoreSettings(settings_);
  // Read whatever became of the settings. One that could not be read is lost
  // until the next waking. It is not written over unless another is set.
  bool unread;
  calibration_ = loadBlock<SavedCalibration>(parts_, kCalibrationName, unread);
  meter.calibration = restoreCalibration(calibration_, unread);
  return meter;
}

// Times are subtracted, never compared, so the millisecond count wrapping round
// to zero after 49 days does no harm.
bool SavedMeter::due(uint32_t leftAloneSinceMs, uint32_t nowMs) const {
  return nowMs - leftAloneSinceMs >= kStoreMs &&
         (settingsTries_.due(nowMs) || calibrationTries_.due(nowMs));
}

bool SavedMeter::Tries::due(uint32_t nowMs) const {
  return unstored &&
         (failed == 0 || nowMs - lastMs >= kStoreAgainMs << std::min(failed - 1, kMostDoublings));
}

void SavedMeter::Tries::made(bool stored, uint32_t nowMs) {
  unstored = !stored;
  failed = stored ? 0 : failed + 1;
  lastMs = nowMs;
}

// A meter with no calibration has no block of one to store, and one that is
// there is the figure that was last set, so its block is written only when
// the calibration is set to another figure: storing a camera's settings,
// sleeping and switching off never write it.
bool SavedMeter::storeDue(const Meter& meter, uint32_t nowMs) {
  // Each is tried whatever became of the other: they are stored by themselves.
  if (settingsTries_.due(nowMs)) {
    settingsTries_.made(!settingsUnread_ && storeIfChanged(parts_, kSettingsName, settings_,
                                                           settingsOf(meter)),
                        nowMs);
  }
  if (calibrationTries_.due(nowMs)) {
    std::optional<float> stops = meter.calibration.stops();
    calibrationTries_.made(!stops || storeIfChanged(parts_, kCalibrationName, calibration_,
                                                    calibrationOf(*stops)),
                           nowMs);
  }
  return !settingsTries_.unstored && !calibrationTries_.unstored;
}

// Both blocks are made due, whatever wait either is in.
bool SavedMeter::store(const Meter& meter, uint32_t nowMs) {
  for (Tries* tries : {&settingsTries_, &calibrationTries_}) {
    tries->unstored = true;
    tries->lastMs = nowMs - (kStoreAgainMs << kMostDoublings);
  }
  return storeDue(meter, nowMs);
}
