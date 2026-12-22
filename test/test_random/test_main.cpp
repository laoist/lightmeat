// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cstdio>
#include <cstring>
#include <random>
#include <string>

#include "driver_unity.h"
#include "meter.h"
#include "run.h"
#include "saved.h"
#include "scales.h"
#include "stored.h"

// The meter worked at random, and what has to be so wherever that takes it.
//
// Each walk begins from a number, its seed, and the same seed is the same walk
// on every computer: std::mt19937 is laid down by the language to the bit, and
// the library's distributions, which are not, are left alone. So a failure
// names its seed and its step, and happens again.
//
// What the meter does in a case somebody thought of is in the other suites.

void setUp(void) {}
void tearDown(void) {}

namespace {

class Chance {
 public:
  explicit Chance(uint32_t seed) : next_(seed) {}
  int below(int count) { return static_cast<int>(next_() % static_cast<uint32_t>(count)); }
  bool oneIn(int count) { return below(count) == 0; }

 private:
  std::mt19937 next_;
};

// Where a walk is, for a failure to say.
std::string at(const char* what, uint32_t seed, int step) {
  return std::string(what) + ", at seed " + std::to_string(seed) + ", step " + std::to_string(step);
}
#define CHECK(so) TEST_ASSERT_TRUE_MESSAGE((so), at(#so, seed, step).c_str())

bool sameCamera(const SavedCamera& one, const SavedCamera& other) {
  return std::memcmp(&one, &other, sizeof one) == 0;
}

// Everything about two meters that the knob can change: what they would store,
// where they are in the settings and what they show.
bool same(const Meter& one, const Meter& other) {
  const Saved a = settingsStoredBy(one), b = settingsStoredBy(other);
  return std::memcmp(&a, &b, sizeof a) == 0 &&
         one.calibration.stops() == other.calibration.stops() &&
         one.calibration.locked() == other.calibration.locked() && one.field == other.field &&
         one.settings.where() == other.settings.where() &&
         one.settings.row() == other.settings.row() &&
         one.settings.film() == other.settings.film() &&
         one.settings.customFilm() == other.settings.customFilm() &&
         one.settings.customNumber() == other.settings.customNumber() &&
         screenText(one) == screenText(other);
}

// One to six clicks, either way.
int someClicks(Chance& chance) { return (1 + chance.below(6)) * (chance.oneIn(2) ? 1 : -1); }

// Something that is no turn: a click, the settings button or a reading. A
// click is the likeliest, so that the walk goes deep into the settings.
void doSomethingElse(Meter& meter, Chance& chance) {
  const int what = chance.below(10);
  if (what < 7) return click(meter);
  if (what < 9) return pressSettingsButton(meter);
  switch (chance.below(4)) {
    case 0: return takeReading(meter, Reading::noAnswer());
    case 1: return takeReading(meter, lightOf(0.5f));
    case 2: return takeReading(meter, lightOf(862.0f));
    default: return takeReading(meter, lightOf(50000.0f));
  }
}

const uint32_t kSeeds = 20;
const int kSteps = 3000;

}  // namespace

// Wherever the knob and the settings button take a meter: every value of every
// camera is on its scale and no time is faster than the camera's fastest; the
// knob is never on a locked camera's set value, and the lock keeps that value
// from everything but its own row; no camera changes but the selected one,
// other than its rated ISO as the box speed of its custom film is turned; and
// the meter that wakes from what is stored has the same settings.
void test_wherever_the_controls_take_it_the_meter_keeps_its_rules(void) {
  bool reached[7] = {};
  bool cameraReached[kCameraCount] = {};
  int lockedSteps = 0;
  for (uint32_t seed = 1; seed <= kSeeds; seed++) {
    Chance chance(seed);
    Meter meter = newMeter();
    for (int step = 0; step < kSteps; step++) {
      const Meter before = meter;
      const Saved had = settingsStoredBy(before);
      if (chance.oneIn(2)) {
        turn(meter, someClicks(chance));
      } else {
        doSomethingElse(meter, chance);
      }
      const Saved has = settingsStoredBy(meter);
      const Where where = before.settings.where();
      reached[static_cast<int>(meter.settings.where())] = true;
      cameraReached[meter.selectedCamera] = true;

      CHECK(meter.selectedCamera >= 0 && meter.selectedCamera < kCameraCount);
      for (int i = 0; i < kCameraCount; i++) {
        const Camera& now = meter.cameras[i].values();
        CHECK(now.fNumber == onScale(Scale::Aperture, now.fNumber, 0.0f));
        CHECK(now.seconds == onScale(Scale::SetSeconds, now.seconds, 0.0f));
        CHECK(now.fastestSeconds == onScale(Scale::FastestSeconds, now.fastestSeconds, 0.0f));
        CHECK(now.ratedIso == onScale(Scale::RatedIso, now.ratedIso, 0.0f));
        CHECK(now.compensationStops == onScale(Scale::Compensation, now.compensationStops, 99.0f));
        CHECK(now.seconds >= now.fastestSeconds);

        SavedCamera was = had.cameras[i];
        if (i != before.selectedCamera) {
          if (where == Where::CustomFilmNumbers) was.ratedIso = has.cameras[i].ratedIso;
          CHECK(sameCamera(was, has.cameras[i]));
        } else if (was.locked && has.cameras[i].locked) {
          lockedSteps++;
          CHECK(was.setsTime == has.cameras[i].setsTime);
          CHECK(was.seconds == has.cameras[i].seconds);
          CHECK(was.fNumber == has.cameras[i].fNumber || where == Where::OpenRow);
        }
      }
      CHECK(meter.field != Field::SetValue || !meter.cameras[meter.selectedCamera].locked());

      const Saved again = settingsStoredBy(wokenOn(has));
      CHECK(std::memcmp(&has, &again, sizeof has) == 0);
    }
  }
  // The walks went everywhere, or what they checked says little.
  for (bool place : reached) TEST_ASSERT_TRUE(place);
  for (bool camera : cameraReached) TEST_ASSERT_TRUE(camera);
  TEST_ASSERT_GREATER_THAN(1000, lockedSteps);
}

// The board counts the knob's clicks from an interrupt and hands over what
// have gathered since the last look, so a fast turn comes as one of several
// clicks and a slow one as several of one. They do the same, wherever the knob
// is. That is of clicks one way: three on and three back at the end of a scale
// are nothing if they gather, and three back if they do not.
void test_clicks_that_gathered_do_what_they_do_one_at_a_time(void) {
  bool reached[7] = {};
  for (uint32_t seed = 101; seed <= 100 + kSeeds; seed++) {
    Chance chance(seed);
    Meter meter = newMeter();
    for (int step = 0; step < kSteps; step++) {
      if (chance.oneIn(2)) {
        // Now and then far more than a hand turns, to go past the ends.
        const int clicks = someClicks(chance) * (chance.oneIn(10) ? 20 : 1);
        Meter oneAtATime = meter;
        for (int i = 0; i < std::abs(clicks); i++) turn(oneAtATime, clicks > 0 ? 1 : -1);
        turn(meter, clicks);
        reached[static_cast<int>(meter.settings.where())] = true;
        CHECK(same(meter, oneAtATime));
      } else {
        doSomethingElse(meter, chance);
      }
    }
  }
  for (bool place : reached) TEST_ASSERT_TRUE(place);
}

// The whole meter on parts that fail and mend at random, its controls held and
// turned for random times, put to sleep and woken by anything. The fake parts
// fail the test if they are used in a way real ones never are. However it was
// left, with the parts mended and the switch moved to off and on it reads a
// light, and sleeps when it is left alone unless it is set never to.
void test_after_any_run_of_faults_a_meter_switched_off_and_on_works(void) {
  int slept = 0, sleepless = 0;
  for (uint32_t seed = 1; seed <= 40; seed++) {
    Chance chance(seed);
    FakeParts parts;
    RunDriver run(parts);
    run.start(Woke::PowerUp);
    for (int step = 0; step < 300; step++) {
      if (parts.asleep || parts.restarted) {
        if (parts.asleep) slept++;
        const Woke causes[] = {Woke::PowerUp, Woke::ReadingButton, Woke::OtherControl, Woke::Timer,
                               Woke::PowerSwitch};
        run.start(causes[chance.below(5)]);
      }
      switch (chance.below(12)) {
        case 0: parts.sensor = !chance.oneIn(4); break;
        case 1: parts.countsSilent = chance.oneIn(4); break;
        case 2: parts.storesToFail = chance.below(3); break;
        case 3: parts.loadsToFail = chance.below(3); break;
        case 4: parts.lux = chance.oneIn(3) ? 0.0f : 0.5f * (1 << chance.below(18)); break;
        case 5: parts.batteryMillivolts = static_cast<uint16_t>(3200 + 2 * chance.below(500)); break;
        case 6: holdFor(run, kUntouched, chance.oneIn(4) ? 61000 : 2000); break;
        default: {
          ControlStates held{};
          held.readingButton = chance.oneIn(6);
          held.knobPush = chance.oneIn(2);
          held.settingsButton = chance.oneIn(6);
          held.knobClicks = chance.oneIn(2) ? someClicks(chance) : 0;
          holdFor(run, held, 10u * (1 + chance.below(12)));
          holdFor(run, kUntouched, 10u * chance.below(12));
        }
      }
    }
    const int step = 300;
    parts.sensor = true;
    parts.countsSilent = false;
    parts.storesToFail = parts.loadsToFail = 0;
    parts.lux = 862.0f;
    run.start(Woke::PowerSwitch);
    holdFor(run, kUntouched, 3000);
    holdFor(run, switchedOff(kUntouched), 10);
    CHECK(parts.asleep);
    CHECK(!parts.sensorOn);

    parts.now = kUntouched;
    run.start(Woke::PowerSwitch);
    holdFor(run, kUntouched, 1100);
    const bool sleeps = settingShown(run, "Sleep") != "never";
    CHECK(!parts.shown.storeFailed && !parts.shown.calibrationLost);
    pressReadingButton(run);
    holdFor(run, kUntouched, kReadingMs);
    CHECK(parts.shown.large != "..." && parts.shown.large != "no sensor" &&
          parts.shown.large != "--" && !parts.shown.large.empty());
    CHECK(!parts.sensorOn);
    holdFor(run, kUntouched, 61000);
    CHECK(parts.asleep == sleeps);
    if (!sleeps) sleepless++;
  }
  TEST_ASSERT_GREATER_THAN(40, slept);
  TEST_ASSERT_LESS_THAN(40, sleepless);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_wherever_the_controls_take_it_the_meter_keeps_its_rules);
  RUN_TEST(test_clicks_that_gathered_do_what_they_do_one_at_a_time);
  RUN_TEST(test_after_any_run_of_faults_a_meter_switched_off_and_on_works);
  return UNITY_END();
}
