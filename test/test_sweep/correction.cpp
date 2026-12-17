// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

#include "exposure.h"
#include "films.h"
#include "scales.h"
#include "sweep.h"

// A film's reciprocity correction, swept: what must hold for every film at
// every time (docs/spec-v1.md, "Film and reciprocity", and docs/adr/0007).
// test_films has each maker's figures and test_exposure the sums at chosen
// times. This says that the times between and beyond those make sense.

namespace {

// A float holds a time to one part in sixteen million, and the sums round a
// corrected time three times on its way: a division, a power and a product.
// So where the arithmetic on paper has two times exactly equal, just over a
// film's threshold and either side of one of its points, the floats may
// differ in their last digit. A float's last digit is two parts in sixteen
// million at most, and four are allowed, a third of a millionth of a stop:
// one digit is all that is seen here, and another computer's power may round
// the other way.
//
// Without them the built-in films fail in three places, each by one part.
// T-Max 100 gives a metered 0.100000054 s, just over its threshold, as
// 0.100000046 s, which is shorter, and thirty of the custom films do the same
// just over theirs. It gives a metered 9.99999905 s as 15.000001 s, where its
// point at 10 s is 15 s, and Acros II gives a metered 707.106934 s as
// 1000.00006 s, where its point at 707.107 s is 1000 s: each a longer time
// given a shorter one.
const float kLastDigits = 4.0f / 16777216.0f;

// Going back is a second power, of one over the first's exponent. Each
// exponent is held to a float's digits, and what that costs grows with how far
// the time is from the film's point: at 2^51 s, the longest time swept, it is
// 3 millionths of a stop. A hundred-thousandth of a stop is allowed
// everywhere, which no fault in which stretch a time is on, or in its slope,
// comes near.
const float kBackStops = 1.0e-5f;

// A made-up film whose maker gives a step, so that the sweep has one whatever
// the built-in films are: nothing under 2 s, then 4 s at 2 s and 32 s at 8 s.
constexpr ReciprocityPoint kStepPoints[] = {{2.0f, 4.0f}, {8.0f, 32.0f}};

struct SweptFilm {
  std::string name;
  Reciprocity reciprocity;
  int timesAStop;  // how close together its metered times are swept
};

// Every film the meter can have loaded. Each built-in film, as lib/films has
// it, so that a new one is swept without being named. And every custom film
// the knob can make, which is each threshold with each exponent: they are
// nine hundred films with one point each, and are swept less closely.
std::vector<SweptFilm> everyFilm() {
  std::vector<SweptFilm> films;
  for (int i = 0; i < kBuiltInFilmCount; i++) {
    films.push_back({kBuiltInFilms[i].name, kBuiltInFilms[i].reciprocity, 64});
  }
  films.push_back({"a made-up film with a step", table(kStepPoints), 64});
  for (float threshold : kThresholds) {
    for (float exponent : kExponents) {
      films.push_back({formatted("a custom film of %g s and %.2f", threshold, exponent),
                       formula(threshold, exponent), 8});
    }
  }
  return films;
}

// A film's points: its table, or the one point of a film that has no table,
// which is its threshold, uncorrected.
std::vector<ReciprocityPoint> pointsOf(const Reciprocity& film) {
  if (film.pointCount == 0) return {{film.thresholdSeconds, film.thresholdSeconds}};
  return std::vector<ReciprocityPoint>(film.points, film.points + film.pointCount);
}

Camera cameraWith(const Reciprocity& film, Set set) {
  Camera camera{};
  camera.set = set;
  camera.fNumber = 1.0f;
  camera.seconds = 1.0f;
  camera.fastestSeconds = kShutterFastEndSeconds;
  camera.ratedIso = 100.0f;
  camera.reciprocity = film;
  return camera;
}

// A metered time and what the film makes of it. The sums are reached as the
// meter reaches them, through expose, which has no way in for a metered time:
// the light and the aperture make it, and it is read back from the result.
struct Corrected {
  float metered, corrected;
};
Corrected corrected(const Reciprocity& film, float ev, float fNumber) {
  Camera camera = cameraWith(film, Set::Aperture);
  camera.fNumber = fNumber;
  Exposure exposure = expose(ev, camera);
  return {exposure.meteredSeconds, exposure.correctedSeconds};
}

// The metered time a film takes a set time to be worth: the correction, gone
// back along.
float wentBack(const Reciprocity& film, float setSeconds) {
  Camera camera = cameraWith(film, Set::Time);
  camera.seconds = setSeconds;
  return expose(0.0f, camera).meteredSeconds;
}

// The times a film is swept at, shortest first.
//
// From 2^-51 s to 2^51 s, which is past both ends of what the meter can ask
// of the sums. The shortest metered time it can make is 2^-48.9 s: f/1 at ISO
// 6400 with -5 stops of compensation and +5 of calibration, in the most light
// the sensor's sums give, 2.1e8 lux. The longest is 2^50.4 s: f/1024 at ISO 1
// with +20 stops of compensation and -5 of calibration, in the least light
// that is read, 0.063 lux. The fastest shutter speed, 2^-13 s, and 24 hours,
// 2^16.4 s, are well inside.
//
// And the corners: each of the film's points, with the metered times a float
// or two either side of it, where one stretch of its curve hands over to the
// next. Those are made at EV 0 and ISO 100, where the metered time is the
// f-number squared.
const int kStopsEitherWay = 51;
std::vector<Corrected> sweepOf(const SweptFilm& film) {
  std::vector<Corrected> swept;
  for (int place = -kStopsEitherWay * film.timesAStop; place <= kStopsEitherWay * film.timesAStop;
       place++) {
    float ev = -static_cast<float>(place) / static_cast<float>(film.timesAStop);
    swept.push_back(corrected(film.reciprocity, ev, 1.0f));  // at f/1 the time is 2^-EV
  }
  for (const ReciprocityPoint& point : pointsOf(film.reciprocity)) {
    float at = std::sqrt(point.meteredSeconds), below = at, above = at;
    swept.push_back(corrected(film.reciprocity, 0.0f, at));
    for (int floats = 0; floats < 8; floats++) {
      below = std::nextafter(below, 0.0f);
      above = std::nextafter(above, std::numeric_limits<float>::infinity());
      swept.push_back(corrected(film.reciprocity, 0.0f, below));
      swept.push_back(corrected(film.reciprocity, 0.0f, above));
    }
  }
  std::sort(swept.begin(), swept.end(), [](const Corrected& one, const Corrected& other) {
    return one.metered < other.metered;
  });
  return swept;
}

// Every film with its sweep, made once: a million times in all.
struct Swept {
  SweptFilm film;
  std::vector<Corrected> times;
};
const std::vector<Swept>& theSweep() {
  static std::vector<Swept> sweep;
  if (sweep.empty()) {
    for (const SweptFilm& film : everyFilm()) sweep.push_back({film, sweepOf(film)});
  }
  return sweep;
}

}  // namespace

// The sweep is what it says it is: for every film it starts before the
// shortest time the meter can ask for and ends past the longest, and it has a
// time within eight floats of every point on each side of it, so that every
// corner is crossed.
void test_the_sweep_crosses_every_point_of_every_film_and_reaches_past_both_ends(void) {
  TEST_ASSERT_GREATER_THAN(kBuiltInFilmCount, static_cast<int>(theSweep().size()));
  for (const Swept& swept : theSweep()) {
    const char* film = swept.film.name.c_str();
    TEST_ASSERT_TRUE_MESSAGE(swept.times.front().metered < std::exp2(-49.0f), film);
    TEST_ASSERT_TRUE_MESSAGE(swept.times.back().metered > std::exp2(50.5f), film);
    for (const ReciprocityPoint& point : pointsOf(swept.film.reciprocity)) {
      const float near = 8.0f * FLT_EPSILON * point.meteredSeconds;
      bool under = false, atOrOver = false;
      for (const Corrected& time : swept.times) {
        float over = time.metered - point.meteredSeconds;
        if (over < 0.0f && over > -near) under = true;
        if (over >= 0.0f && over < near) atOrOver = true;
      }
      if (!under || !atOrOver) {
        SWEEP_FAIL("%s: no metered time was swept just %s its point at %.9g s", film,
                   under ? "over" : "under", point.meteredSeconds);
      }
    }
  }
}

// GLOSSARY.md: reciprocity correction is "the lengthening of an exposure
// time". No film's figures shorten one, at any length.
void test_the_corrected_time_is_never_shorter_than_the_metered_time(void) {
  for (const Swept& swept : theSweep()) {
    for (const Corrected& time : swept.times) {
      if (!(time.corrected >= time.metered * (1.0f - kLastDigits))) {
        SWEEP_FAIL("%s: a metered %.9g s is given as %.9g s, which is shorter",
                   swept.film.name.c_str(), time.metered, time.corrected);
      }
    }
  }
}

// docs/adr/0007: a film's curve is its points joined by straight lines in log
// time, each point's corrected time longer than the one before, and it
// carries on past the last. So it only ever climbs: less light on the film is
// never given a shorter exposure, between any two times however close.
void test_a_longer_metered_time_never_gives_a_shorter_corrected_time(void) {
  for (const Swept& swept : theSweep()) {
    for (size_t i = 1; i < swept.times.size(); i++) {
      const Corrected& shorter = swept.times[i - 1];
      const Corrected& longer = swept.times[i];
      if (!(longer.corrected >= shorter.corrected * (1.0f - kLastDigits))) {
        SWEEP_FAIL("%s: a metered %.9g s is given as %.9g s, and the longer %.9g s as %.9g s",
                   swept.film.name.c_str(), shorter.metered, shorter.corrected, longer.metered,
                   longer.corrected);
      }
    }
  }
}

// A time the screen can write and a camera can be given: finite, and more
// than nothing, from the fastest shutter speed to past 24 hours and on to
// both ends of what the sums can be asked.
void test_the_corrected_time_is_a_finite_positive_number_at_every_length(void) {
  for (const Swept& swept : theSweep()) {
    for (const Corrected& time : swept.times) {
      if (!(std::isfinite(time.corrected) && time.corrected > 0.0f)) {
        SWEEP_FAIL("%s: a metered %.9g s is given as %.9g s", swept.film.name.c_str(),
                   time.metered, time.corrected);
      }
    }
  }
}

// docs/spec-v1.md: "When the user sets the time, that time is the real time on
// the shutter, and the meter works the correction backwards along the same
// points to find the aperture." So a corrected time that is then set is worth
// the metered time it came from, and the aperture is the one that was set.
void test_going_back_from_a_corrected_time_gives_the_metered_time_it_came_from(void) {
  for (const Swept& swept : theSweep()) {
    for (const Corrected& time : swept.times) {
      float back = wentBack(swept.film.reciprocity, time.corrected);
      if (!(std::fabs(std::log2(back / time.metered)) <= kBackStops)) {
        SWEEP_FAIL("%s: a metered %.9g s is given as %.9g s, and that set is worth %.9g s",
                   swept.film.name.c_str(), time.metered, time.corrected, back);
      }
    }
  }
}

// docs/spec-v1.md: "At a maker's step no metered time gives a time between the
// step's foot and its top: a set time there is taken as the step's own metered
// time, so the film gets more than was metered and never less." The step's
// metered time is given the time at the step's top, which is longer than any
// set time in the gap, so that is the side that errs towards more exposure.
//
// A film has a step where its first point is a corrected figure. The gap is
// from that point's metered time, the foot, up to its corrected time, the
// top. It is swept from a few floats under the foot, where nothing is
// corrected and a set time is worth itself, to the top.
void test_a_set_time_in_the_gap_of_a_makers_step_is_worth_the_steps_metered_time(void) {
  const float inf = std::numeric_limits<float>::infinity();
  int steps = 0;
  for (const Swept& swept : theSweep()) {
    const Reciprocity& film = swept.film.reciprocity;
    const ReciprocityPoint step = pointsOf(film).front();
    if (!(step.correctedSeconds > step.meteredSeconds)) continue;
    steps++;
    float foot = step.meteredSeconds, top = step.correctedSeconds;

    float under = foot;
    for (int floats = 0; floats < 8; floats++) {
      under = std::nextafter(under, 0.0f);
      float worth = wentBack(film, under);
      if (worth != under) {
        SWEEP_FAIL("%s: a set %.9g s, under its step, is worth %.9g s", swept.film.name.c_str(),
                   under, worth);
      }
    }

    // The gap: its first floats, then a sixty-fourth of a stop at a time, then
    // its last floats, which stop short of the top.
    std::vector<float> inTheGap;
    float first = foot, last = top;
    for (int floats = 0; floats < 8; floats++, first = std::nextafter(first, inf)) {
      inTheGap.push_back(first);
    }
    for (int place = 1; foot * std::exp2(place / 64.0f) < top; place++) {
      inTheGap.push_back(foot * std::exp2(place / 64.0f));
    }
    for (int floats = 0; floats < 8; floats++) {
      inTheGap.push_back(last = std::nextafter(last, 0.0f));
    }
    for (float set : inTheGap) {
      float worth = wentBack(film, set);
      if (worth != foot) {
        SWEEP_FAIL("%s: a set %.9g s, in the gap of its step from %.9g s to %.9g s, is worth "
                   "%.9g s",
                   swept.film.name.c_str(), set, foot, top, worth);
      }
    }
  }
  TEST_ASSERT_GREATER_THAN(0, steps);
}

void sweepTheCorrection(void) {
  UnitySetTestFile(__FILE__);
  RUN_TEST(test_the_sweep_crosses_every_point_of_every_film_and_reaches_past_both_ends);
  RUN_TEST(test_the_corrected_time_is_never_shorter_than_the_metered_time);
  RUN_TEST(test_a_longer_metered_time_never_gives_a_shorter_corrected_time);
  RUN_TEST(test_the_corrected_time_is_a_finite_positive_number_at_every_length);
  RUN_TEST(test_going_back_from_a_corrected_time_gives_the_metered_time_it_came_from);
  RUN_TEST(test_a_set_time_in_the_gap_of_a_makers_step_is_worth_the_steps_metered_time);
}
