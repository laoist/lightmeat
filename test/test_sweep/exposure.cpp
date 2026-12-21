// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include "exposure.h"
#include "films.h"
#include "meter.h"
#include "scales.h"
#include "lights.h"
#include "sweep.h"

// The exposure sum, swept: what must hold in every light the meter reads, for
// every film and every value a camera can be set to (docs/spec-v1.md,
// "Cameras" and "Calibration"). test_exposure has the sum at chosen cases and
// test_readings holds a calibrated meter's readings still. This says that the
// results between those make sense.

namespace {

// The rated ISO, the compensation and the calibration do one thing to the
// sum between them: they move the light. So the three adjustments are taken
// together, at the two ends of what they can do and as a new meter has them.
// The first makes the longest times the meter can ask for, and the last the
// shortest.
struct Adjustments {
  const char* name;
  float ratedIso, compensationStops, calibrationStops;
};
const std::vector<Adjustments>& theAdjustments() {
  static const float leastIso = kRatedIsos.front(), mostIso = kRatedIsos.back();
  static const float least = kCompensations.front(), most = kCompensations.back();
  static const float low = kCalibrations.front(), high = kCalibrations.back();
  static const std::vector<Adjustments> adjustments = {
      {"the least ISO, most compensation, least calibration", leastIso, most,  low },
      {"ISO 100, no compensation, no calibration",            100.0f,   0.0f,  0.0f},
      {"the most ISO, least compensation, most calibration",  mostIso,  least, high},
  };
  return adjustments;
}
const Adjustments& asANewMeterHasThem() { return theAdjustments()[1]; }

// A camera as the sum is handed it, with the film that is loaded and the
// meter's calibration.
struct SweptCamera {
  const char* film;
  const Adjustments* adjustments;
  Camera camera;
};
SweptCamera sweptCamera(const Film& film, const Adjustments& adjustments, Set set, float value,
                        float fastest) {
  Camera camera{};
  camera.set = set;
  camera.fNumber = set == Set::Aperture ? value : kApertures.front();
  camera.seconds = set == Set::Time ? value : kSetTimes.back();
  camera.fastestSeconds = fastest;
  camera.ratedIso = adjustments.ratedIso;
  camera.compensationStops = adjustments.compensationStops;
  camera.reciprocity = film.reciprocity;
  return {film.name, &adjustments, camera};
}
std::string nameOf(const SweptCamera& swept) {
  const Camera& camera = swept.camera;
  std::string set = camera.set == Set::Aperture ? formatted("f/%g set", camera.fNumber)
                                                : formatted("%.9g s set", camera.seconds);
  return formatted("%s, %s, fastest speed %.9g s, %s", swept.film, set.c_str(),
                   camera.fastestSeconds, swept.adjustments->name);
}

// Every built-in film, as lib/films has it, so that a new one is swept
// without being named, with every value the camera can have set, at each of
// the three places the adjustments can be. With the aperture set, each film
// is also given every fastest speed a camera can have, at the middle aperture
// with the adjustments as a new meter has them. (A custom film is one more
// threshold and exponent, which correction.cpp sweeps.)
std::vector<SweptCamera> everyCamera(Set set) {
  const std::vector<float>& values = set == Set::Aperture ? kApertures : kSetTimes;
  std::vector<SweptCamera> cameras;
  for (int i = 0; i < kBuiltInFilmCount; i++) {
    const Film& film = kBuiltInFilms[i];
    for (const Adjustments& adjustments : theAdjustments()) {
      for (float value : values) {
        cameras.push_back(sweptCamera(film, adjustments, set, value, kFastestSpeeds.front()));
      }
    }
    if (set == Set::Time) continue;
    for (float fastest : kFastestSpeeds) {
      float middle = kApertures[kApertures.size() / 2];
      cameras.push_back(sweptCamera(film, asANewMeterHasThem(), set, middle, fastest));
    }
  }
  return cameras;
}

// The result in a light, as the meter works it out: the light to an EV with
// the calibration in it, and the EV to a result.
Exposure resultIn(float lux, const SweptCamera& swept) {
  return expose(evFromLux(lux, swept.adjustments->calibrationStops), swept.camera);
}

// Every light the meter reads, so many to a stop.
std::vector<float> everyLight(int toAStop) {
  return lightsBetween(kFloorLux, kMostLux, toAStop);
}

// The time a result gives: a shutter speed, or over a second the exact time.
float givenSeconds(const Exposure& result) {
  return result.shutterDenominator ? 1.0f / static_cast<float>(result.shutterDenominator)
                                   : result.correctedSeconds;
}

int placeOf(float value, const std::vector<float>& markings) {
  return static_cast<int>(std::find(markings.begin(), markings.end(), value) - markings.begin());
}

}  // namespace

// With the aperture set the meter gives the time. In more light it is never a
// longer one: not the metered time, not the corrected time, and not the time
// given, which is a shutter speed or, over a second, the exact time. Nor does
// a shutter speed that stays the same have more exposure left over.
//
// The lights are four to a stop for each aperture, and the apertures are a
// third of a stop apart, so between them the times are crossed a twelfth of a
// stop at a time.
void test_more_light_never_gives_a_longer_time(void) {
  const std::vector<float> lights = everyLight(4);
  for (const SweptCamera& swept : everyCamera(Set::Aperture)) {
    Exposure before = resultIn(lights.front(), swept);
    for (float lux : lights) {
      Exposure now = resultIn(lux, swept);
      bool longer = now.meteredSeconds > before.meteredSeconds ||
                    now.correctedSeconds > before.correctedSeconds ||
                    givenSeconds(now) > givenSeconds(before);
      bool sameSpeed =
          now.shutterDenominator && now.shutterDenominator == before.shutterDenominator;
      bool owesMore = sameSpeed && now.leftoverThirds > before.leftoverThirds;
      if (longer || owesMore) {
        SWEEP_FAIL("%s: at %.9g lux the time is %.9g s, given as %.9g s with %d thirds left over, "
                   "and in less light it was %.9g s, given as %.9g s with %d",
                   nameOf(swept).c_str(), lux, now.correctedSeconds, givenSeconds(now),
                   now.leftoverThirds, before.correctedSeconds, givenSeconds(before),
                   before.leftoverThirds);
      }
      before = now;
    }
  }
}

// With the time set the meter gives the aperture, and in more light it is
// never a larger one: the f-number is never less. Nor does an aperture that
// stays the same have more exposure left over. The lights are twelve to a
// stop.
void test_more_light_never_gives_a_larger_aperture(void) {
  const std::vector<float> lights = everyLight(12);
  for (const SweptCamera& swept : everyCamera(Set::Time)) {
    Exposure before = resultIn(lights.front(), swept);
    for (float lux : lights) {
      Exposure now = resultIn(lux, swept);
      bool larger = now.fNumber < before.fNumber;
      bool owesMore = now.fNumber == before.fNumber && now.leftoverThirds > before.leftoverThirds;
      if (larger || owesMore) {
        SWEEP_FAIL("%s: at %.9g lux the aperture is f/%g with %d thirds left over, and in less "
                   "light it was f/%g with %d",
                   nameOf(swept).c_str(), lux, now.fNumber, now.leftoverThirds, before.fNumber,
                   before.leftoverThirds);
      }
      before = now;
    }
  }
}

// An EV is a stop of light: one more is twice the light, and halves the
// metered time, which is the time before a film corrects it or a scale takes
// it to a marking. Both are swept: twice the lux, and one more on the EV. The
// metered time is the same whatever the film, so one film is enough, and the
// apertures are the scale's and every exact aperture.
//
// The two times agree to a hundred-thousandth, a seventy-thousandth of a
// stop. An EV is held in a float, which from EV 16 to EV 32 has two
// millionths of a stop to its last digit, and the sum rounds it three times
// on its way from the lux, for each of the two lights. The most seen is 0.8
// millionths. It was 1.5 while the lights went on past EV 32, where a float
// has four millionths to its last digit.
void test_twice_the_light_and_one_ev_more_each_halve_the_metered_time(void) {
  const float kEvsLastDigits = 1.0e-5f;
  std::vector<float> apertures = kApertures;
  apertures.insert(apertures.end(), kExactApertures.begin(), kExactApertures.end());
  for (const Adjustments& adjustments : theAdjustments()) {
    for (float aperture : apertures) {
      SweptCamera swept = sweptCamera(kBuiltInFilms[0], adjustments, Set::Aperture, aperture,
                                      kFastestSpeeds.front());
      for (float lux : lightsBetween(kFloorLux, kMostLux / 2.0f, 3)) {
        float ev = evFromLux(lux, adjustments.calibrationStops);
        float metered = expose(ev, swept.camera).meteredSeconds;
        float inTwiceTheLight = resultIn(2.0f * lux, swept).meteredSeconds;
        float atOneEvMore = expose(ev + 1.0f, swept.camera).meteredSeconds;
        if (!(std::fabs(2.0f * inTwiceTheLight - metered) <= kEvsLastDigits * metered) ||
            !(std::fabs(2.0f * atOneEvMore - metered) <= kEvsLastDigits * metered)) {
          SWEEP_FAIL("%s: at %.9g lux, EV %.9g, the metered time is %.9g s, in twice the light "
                     "%.9g s and at one EV more %.9g s",
                     nameOf(swept).c_str(), lux, ev, metered, inTwiceTheLight, atOneEvMore);
        }
      }
    }
  }
}

// Every result is one the screen can show and a camera can be given: its
// times finite and more than nothing, its aperture on the scale, its shutter
// speed one of the scale's or none, and its leftover a number of thirds that
// the sums' whole range could leave. That range is well inside fifty stops
// past the end of a scale: the shortest metered time the meter can ask for is
// 2^-37.9 s (see correction.cpp), against a fastest speed of 1 s.
void test_no_result_is_ever_not_a_number_or_off_its_scale(void) {
  const int kMostThirdsLeftOver = 3 * 50;
  const std::vector<float> lights = everyLight(3);
  for (Set set : {Set::Aperture, Set::Time}) {
    for (const SweptCamera& swept : everyCamera(set)) {
      for (float lux : lights) {
        Exposure result = resultIn(lux, swept);
        bool times = std::isfinite(result.meteredSeconds) && result.meteredSeconds > 0.0f &&
                     std::isfinite(result.correctedSeconds) && result.correctedSeconds > 0.0f;
        bool aperture = result.fNumber >= kApertures.front() && result.fNumber <= kApertures.back();
        bool speed =
            result.shutterDenominator == 0 || isMarking(kFastestSpeeds, givenSeconds(result));
        bool leftover = std::abs(result.leftoverThirds) <= kMostThirdsLeftOver;
        if (!(times && aperture && speed && leftover)) {
          SWEEP_FAIL("%s: at %.9g lux the result is f/%g, a metered %.9g s and a corrected %.9g s, "
                     "1/%d s, %d thirds left over",
                     nameOf(swept).c_str(), lux, result.fNumber, result.meteredSeconds,
                     result.correctedSeconds, result.shutterDenominator, result.leftoverThirds);
        }
      }
    }
  }
}

// docs/spec-v1.md, "Screen and controls": "Changing which value is set starts
// from the result. ... the new set value is that result, moved to the nearest
// value that can be set ... So the exposure stays where it was". So changing
// it and changing it back returns a camera to where it started, as nearly as
// the scale in between allows:
//
// - A set time comes back within one marking of its scale. The aperture
//   between is on a scale of thirds of a stop, so it is within a sixth of a
//   stop of the result, and a film's correction makes no more than a stop of
//   that.
// - A set aperture comes back within two markings of its scale, and not
//   within one. The time between is on a scale of whole stops, so it can be
//   half a stop from the result, which is a marking and a half of the
//   aperture's scale, and the shutter speeds' markings are nominal besides:
//   1/30 stands where 1/32 s would be. The first to come back two markings
//   out is Acros II at f/1.1 in 0.713 lux, EV 4.8: the result is 0.0446 s,
//   1/22, which is set as 1/15, and 1/15 gives f/1.4.
//
// Away from the ends: where the result in between is at an end of its scale
// it may have stopped there, and the exposure has not stayed where it was. A
// time has stopped at the camera's fastest speed or at 16 h, the longest that
// can be set, and an aperture at f/1 or f/1024. About a quarter of the cases
// are left out so.
//
// A camera starts from a marking of its scale. An exact aperture has no
// marking to come back to: a result's aperture is always one on the scale.
// And the rated ISO and the compensation are a new meter's: they only move
// the light, which is swept.
//
// Every film a meter can load, on a camera with the whole shutter scale, and
// the first film on a camera with each fastest speed there is; every marking
// of the set value's scale; every light, four to a stop. With apertures a
// third of a stop apart that crosses the times a twelfth of a stop at a time,
// and it meets the aperture in between half way between two markings, where
// the nearest of them changes.
const int kMarkingsOutForASetTime = 1;
const int kMarkingsOutForASetAperture = 2;
void test_changing_which_value_is_set_and_changing_back_returns_where_it_started(void) {
  const std::vector<float> lights = everyLight(4);
  LoadedFilm film;
  for (int films = 0; films < filmCount(); films++, film = turnFilm(film, 1)) {
    for (size_t slower = 0; slower < (films == 0 ? kFastestSpeeds.size() : 1); slower++) {
      Meter meter = newMeter();
      CameraSlot& camera = meter.cameras[meter.selectedCamera];
      camera.load(film, meter.customFilms);
      camera.turnFastest(static_cast<int>(slower));
      const float fastest = camera.values().fastestSeconds;
      const std::vector<float> setTimes =
          markingsOf(stepSetTimeFrom(fastest), kSetTimes.back());

      camera.turnSetValue(-1000);  // the aperture is set: to the end of its scale
      for (size_t place = 0; place < kApertures.size(); place++, camera.turnSetValue(1)) {
        const CameraSlot started = camera;
        for (float lux : lights) {
          takeReading(meter, lightOf(lux));
          std::optional<Exposure> between = currentExposure(meter);
          float time = between->correctedSeconds;
          if (between->tooLong || !(time > fastest && time < setTimes.back())) continue;
          camera.swapSet(between);
          float set = camera.values().seconds;
          camera.swapSet(currentExposure(meter));
          int back = placeOf(camera.values().fNumber, kApertures);
          if (std::abs(back - static_cast<int>(place)) > kMarkingsOutForASetAperture) {
            SWEEP_FAIL("%s, fastest speed %.9g s, at %.9g lux: f/%g gives %.9g s, which is set as "
                       "%.9g s, and that gives f/%g",
                       loadedFilm(meter).name, fastest, lux, kApertures[place], time, set,
                       camera.values().fNumber);
          }
          camera = started;
        }
      }

      camera.swapSet(std::nullopt);  // the time is set, with no result to start from
      camera.turnSetValue(-1000);
      for (size_t place = 0; place < setTimes.size(); place++, camera.turnSetValue(1)) {
        const CameraSlot started = camera;
        for (float lux : lights) {
          takeReading(meter, lightOf(lux));
          std::optional<Exposure> between = currentExposure(meter);
          float aperture = between->fNumber;
          if (!(aperture > kApertures.front() && aperture < kApertures.back())) continue;
          camera.swapSet(between);
          camera.swapSet(currentExposure(meter));
          int back = placeOf(camera.values().seconds, setTimes);
          if (std::abs(back - static_cast<int>(place)) > kMarkingsOutForASetTime) {
            SWEEP_FAIL("%s, fastest speed %.9g s, at %.9g lux: %.9g s gives f/%g, and that set "
                       "gives %.9g s",
                       loadedFilm(meter).name, fastest, lux, setTimes[place], aperture,
                       camera.values().seconds);
          }
          camera = started;
        }
      }
    }
  }
}

void sweepTheExposureSum(void) {
  UnitySetTestFile(__FILE__);
  RUN_TEST(test_more_light_never_gives_a_longer_time);
  RUN_TEST(test_more_light_never_gives_a_larger_aperture);
  RUN_TEST(test_twice_the_light_and_one_ev_more_each_halve_the_metered_time);
  RUN_TEST(test_no_result_is_ever_not_a_number_or_off_its_scale);
  RUN_TEST(test_changing_which_value_is_set_and_changing_back_returns_where_it_started);
}
