// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>

#include "exposure.h"
#include "films.h"

// Every expected time here is a figure the film's maker publishes, as
// docs/research/film-reciprocity.md records it, or the metered time itself
// where the maker says no correction is needed or publishes none. None is
// taken from the table in lib/films or from tools/films.py. The tests go
// through expose(), so they check the built-in figures and the sums together.
//
// A maker's figure in stops is a lens opening (docs/adr/0007): "+1/2 stop at
// 8 s" is 8 s given through a lens opened half a stop, and that is what the
// meter calls a metered 8 / 1.4142 = 5.657 s. A third of a stop is 1.2599
// times, a half 1.4142 times and two thirds 1.5874 times.

void setUp(void) {}
void tearDown(void) {}

namespace {

const Film* builtIn(const char* name) {
  for (int i = 0; i < kBuiltInFilmCount; i++) {
    if (std::strcmp(kBuiltInFilms[i].name, name) == 0) return &kBuiltInFilms[i];
  }
  return nullptr;
}

// The exposure a film gives when `seconds` are metered.
Exposure exposureAt(const char* name, float seconds) {
  const Film* film = builtIn(name);
  TEST_ASSERT_NOT_NULL_MESSAGE(film, name);

  Camera pinhole{};
  pinhole.fNumber = 256.0f;
  pinhole.ratedIso = 100.0f;
  pinhole.reciprocity = film->reciprocity;
  // f/256 at ISO 100 meters 65536 s at EV 0, halving with each EV.
  return expose(std::log2(65536.0f / seconds), pinhole);
}

// Asserts that metering `metered` seconds on a film gives the maker's
// `published` time, to within a tolerance in stops.
void assertPublished(const char* name, float metered, float published, float toleranceStops) {
  float corrected = exposureAt(name, metered).correctedSeconds;
  TEST_ASSERT_FLOAT_WITHIN_MESSAGE(toleranceStops, 0.0f, std::log2(corrected / published), name);
}

// Asserts that a film adds nothing at all to a metered time.
void assertNoCorrection(const char* name, float metered) {
  Exposure exposure = exposureAt(name, metered);
  TEST_ASSERT_TRUE_MESSAGE(exposure.correctedSeconds == exposure.meteredSeconds, name);
}

// Asserts what metered time a film takes a set time to be worth, which is
// what the aperture is worked out from, to within a tolerance in stops.
void assertWorth(const char* name, float setSeconds, float meteredSeconds, float toleranceStops) {
  const Film* film = builtIn(name);
  TEST_ASSERT_NOT_NULL_MESSAGE(film, name);

  Camera camera{};
  camera.set = Set::Time;
  camera.seconds = setSeconds;
  camera.ratedIso = 100.0f;
  camera.reciprocity = film->reciprocity;
  float worth = expose(5.0f, camera).meteredSeconds;
  TEST_ASSERT_FLOAT_WITHIN_MESSAGE(toleranceStops, 0.0f, std::log2(worth / meteredSeconds), name);
}

void assertBoxSpeed(const char* name, float boxSpeed) {
  const Film* film = builtIn(name);
  TEST_ASSERT_NOT_NULL_MESSAGE(film, name);
  TEST_ASSERT_EQUAL_FLOAT_MESSAGE(boxSpeed, film->boxSpeed, name);
}

// A two-hundredth of a stop: rounding in a maker's printed figure, and in the
// sums done by hand here. The target is a tenth (docs/spec-v1.md).
const float kExact = 0.005f;

// The order the knob goes through the built-in films (docs/spec-v1.md): by the
// name the screen shows, capitals ignored, and a run of digits compared as the
// number it writes. Negative when `a` goes first.
int filmOrder(const char* a, const char* b) {
  while (*a && *b) {
    if (std::isdigit(static_cast<unsigned char>(*a)) && std::isdigit(static_cast<unsigned char>(*b))) {
      char* afterA;
      char* afterB;
      long numberA = std::strtol(a, &afterA, 10), numberB = std::strtol(b, &afterB, 10);
      if (numberA != numberB) return numberA < numberB ? -1 : 1;
      a = afterA;
      b = afterB;
    } else {
      int letterA = std::tolower(static_cast<unsigned char>(*a));
      int letterB = std::tolower(static_cast<unsigned char>(*b));
      if (letterA != letterB) return letterA < letterB ? -1 : 1;
      a++;
      b++;
    }
  }
  return (*a != 0) - (*b != 0);
}

}  // namespace

// Ilford publishes an exponent per film and one worked example: HP5+ metered
// at 10 s needs 20.4 s. The other times are 10 raised to each film's exponent.
void test_ilford_films_match_ilfords_published_exponents(void) {
  assertBoxSpeed("HP5+", 400.0f);
  assertBoxSpeed("FP4+", 125.0f);
  assertBoxSpeed("Delta 100", 100.0f);
  assertBoxSpeed("Delta 400", 400.0f);
  assertBoxSpeed("Pan F+", 50.0f);

  assertPublished("HP5+", 10.0f, 20.4f, kExact);
  assertPublished("FP4+", 10.0f, 18.2f, kExact);
  assertPublished("Delta 100", 10.0f, 18.2f, kExact);
  assertPublished("Delta 400", 10.0f, 25.7f, kExact);
  assertPublished("Pan F+", 10.0f, 21.4f, kExact);

  // "Exposure times of one second or less will not require any compensation."
  assertPublished("HP5+", 1.0f, 1.0f, kExact);

  // Delta 3200's box speed is the 3200 of its name, which Ilford says to set a
  // light meter to; the ISO Ilford measures is 1000. Ortho+ is 80 in daylight,
  // which is what its cassettes are coded for, and 40 in tungsten light.
  assertBoxSpeed("Delta 3200", 3200.0f);
  assertBoxSpeed("Ortho+", 80.0f);
  assertBoxSpeed("SFX 200", 200.0f);
  assertBoxSpeed("XP2 Super", 400.0f);

  // 10^1.33 = 21.4, 10^1.25 = 17.8, 10^1.43 = 26.9, 10^1.31 = 20.4.
  assertPublished("Delta 3200", 10.0f, 21.4f, kExact);
  assertPublished("Ortho+", 10.0f, 17.8f, kExact);
  assertPublished("SFX 200", 10.0f, 26.9f, kExact);
  assertPublished("XP2 Super", 10.0f, 20.4f, kExact);

  // One second or less, again.
  assertPublished("Delta 3200", 1.0f, 1.0f, kExact);
  assertPublished("Ortho+", 1.0f, 1.0f, kExact);
  assertPublished("SFX 200", 1.0f, 1.0f, kExact);
  assertPublished("XP2 Super", 1.0f, 1.0f, kExact);
}

// Harman makes Ilford's films, and Kentmere's and its own in the same way:
// each data sheet prints the exponent, with no worked example, and says that
// "between 1 and 1/10 000 second, no adjustments are needed". So each time at
// 10 s is 10 raised to the film's exponent: 10^1.26 = 18.2, 10^1.30 = 20.0,
// 10^1.31 = 20.4.
void test_kentmere_and_harman_films_match_their_data_sheets_exponents(void) {
  assertBoxSpeed("Kentmere100", 100.0f);
  assertBoxSpeed("Kentmere200", 200.0f);
  assertBoxSpeed("Kentmere400", 400.0f);
  assertBoxSpeed("Phoenix II", 200.0f);

  assertPublished("Kentmere100", 10.0f, 18.2f, kExact);
  assertPublished("Kentmere200", 10.0f, 18.2f, kExact);
  assertPublished("Kentmere400", 10.0f, 20.0f, kExact);
  assertPublished("Phoenix II", 10.0f, 20.4f, kExact);

  assertPublished("Kentmere100", 1.0f, 1.0f, kExact);
  assertPublished("Kentmere200", 1.0f, 1.0f, kExact);
  assertPublished("Kentmere400", 1.0f, 1.0f, kExact);
  assertPublished("Phoenix II", 1.0f, 1.0f, kExact);
}

// The thirteen films whose maker publishes an exponent were not to change when
// the films with tables did (issue #41). Each time here is the metered time
// raised to the maker's exponent, worked outside the meter's code to nine
// figures: 2^1.26 = 2.39495741, and so on for 2 s, 10 s, 100 s and 1000 s.
// The meter is held to two parts in a million of each, which is as fine as a
// float's arithmetic goes through these sums.
void test_the_films_with_a_published_exponent_give_the_time_raised_to_it_to_the_last_digit(void) {
  const struct {
    float exponent;
    float at2, at10, at100, at1000;
  } kRaised[] = {
      {1.25f, 2.37841423f, 17.7827941f, 316.227766f,  5623.4133f},
      {1.26f, 2.39495741f, 18.1970086f, 331.131121f,  6025.5959f},
      {1.30f, 2.46228883f, 19.9526231f, 398.107171f,  7943.2823f},
      {1.31f, 2.47941540f, 20.4173794f, 416.869383f,  8511.3804f},
      {1.33f, 2.51402675f, 21.3796209f, 457.088190f,  9772.3722f},
      {1.41f, 2.65737163f, 25.7039578f, 660.693448f, 16982.4365f},
      {1.43f, 2.69446715f, 26.9153480f, 724.435960f, 19498.4460f},
  };
  // Each film's exponent, from its maker's document (docs/research/film-reciprocity.md).
  const struct {
    const char* name;
    float exponent;
  } kFilms[] = {
      {"Delta 100",   1.26f},
      {"Delta 400",   1.41f},
      {"Delta 3200",  1.33f},
      {"FP4+",        1.26f},
      {"HP5+",        1.31f},
      {"Kentmere100", 1.26f},
      {"Kentmere200", 1.26f},
      {"Kentmere400", 1.30f},
      {"Ortho+",      1.25f},
      {"Pan F+",      1.33f},
      {"Phoenix II",  1.31f},
      {"SFX 200",     1.43f},
      {"XP2 Super",   1.31f},
  };
  for (const auto& film : kFilms) {
    for (const auto& raised : kRaised) {
      if (raised.exponent != film.exponent) continue;
      const float meteredAndRaised[][2] = {
          {2.0f, raised.at2}, {10.0f, raised.at10}, {100.0f, raised.at100}, {1000.0f, raised.at1000}};
      for (const float* each : meteredAndRaised) {
        float corrected = exposureAt(film.name, each[0]).correctedSeconds;
        TEST_ASSERT_FLOAT_WITHIN_MESSAGE(each[1] * 2e-6f, each[1], corrected, film.name);
      }
    }
  }
}

// Kodak publishes a short table per film: for each "indicated" time, a lens
// opening in stops "OR" an "adjusted" time. Where it prints the time, that is
// the figure. Where it prints "Change Aperture" in the time's place there is
// only the lens opening: T-Max 100's +1/3 stop at 1 s is 1 s given at a
// metered 1 / 1.2599 = 0.794 s, and T-Max 400's +1/3 stop at 10 s is 10 s at a
// metered 7.94 s. Kodak prints one table for Tri-X 320 and Tri-X 400, and it
// is its average for most of its black-and-white films
// (docs/research/reciprocity-accuracy.md): the meter follows it all the same.
void test_kodak_films_match_kodaks_published_tables(void) {
  assertBoxSpeed("Tri-X 320", 320.0f);
  assertBoxSpeed("Tri-X 400", 400.0f);
  const char* const sameTable[] = {"Tri-X 320", "Tri-X 400"};
  for (const char* name : sameTable) {
    assertPublished(name, 0.1f, 0.1f, kExact);
    assertPublished(name, 1.0f, 2.0f, kExact);
    assertPublished(name, 10.0f, 50.0f, kExact);
    assertPublished(name, 100.0f, 1200.0f, kExact);
  }

  assertBoxSpeed("T-Max 100", 100.0f);
  assertPublished("T-Max 100", 0.1f, 0.1f, kExact);
  assertPublished("T-Max 100", 0.794f, 1.0f, kExact);  // +1/3 stop at 1 s
  assertPublished("T-Max 100", 10.0f, 15.0f, kExact);
  assertPublished("T-Max 100", 100.0f, 200.0f, kExact);

  assertBoxSpeed("T-Max 400", 400.0f);
  assertPublished("T-Max 400", 1.0f, 1.0f, kExact);
  assertPublished("T-Max 400", 7.94f, 10.0f, kExact);  // +1/3 stop at 10 s
  assertPublished("T-Max 400", 100.0f, 300.0f, kExact);
}

// For its colour films Kodak says only how far no correction is needed: to
// 1 s, or to 10 s for E100, where it asks for a colour filter at 120 s and
// still gives no time. Past that it says "make tests", so these are built in
// uncorrected: the meter adds nothing at any length. Past Kodak's limit the
// time is in doubt, and the screen says so; a test below has that for every
// film.
void test_kodaks_colour_films_are_uncorrected(void) {
  assertBoxSpeed("Portra 160", 160.0f);
  assertBoxSpeed("Portra 400", 400.0f);
  assertBoxSpeed("Portra 800", 800.0f);
  assertBoxSpeed("Ektar 100", 100.0f);
  assertBoxSpeed("Gold 200", 200.0f);
  assertBoxSpeed("E100", 100.0f);

  const char* const all[] = {"Portra 160", "Portra 400", "Portra 800",
                             "Ektar 100",  "Gold 200",   "E100"};
  const float lengths[] = {0.5f, 1.0f, 10.0f, 120.0f, 3600.0f};
  for (const char* name : all) {
    for (float metered : lengths) assertNoCorrection(name, metered);
  }
}

// Foma publishes three points per film, each as a "lengthening of exposure"
// and as a "correction of aperture number", and none from 1/1000 to 1/2 s.
// The lengthening is the time to give: 2x at 1 s is 2 s. For Fomapan 400 at
// 1 s the two disagree, 1.5x against one stop, which is 2x. The film is a
// negative film, so the longer is taken (docs/adr/0007): 2 s. Foma prints
// Fomapan 400's table for Retropan 320 soft.
void test_foma_films_match_fomas_published_tables(void) {
  assertBoxSpeed("Fomapan 100", 100.0f);
  assertPublished("Fomapan 100", 0.5f, 0.5f, kExact);
  assertPublished("Fomapan 100", 1.0f, 2.0f, kExact);       // 2x
  assertPublished("Fomapan 100", 10.0f, 80.0f, kExact);     // 8x
  assertPublished("Fomapan 100", 100.0f, 1600.0f, kExact);  // 16x

  assertBoxSpeed("Fomapan 200", 200.0f);
  assertPublished("Fomapan 200", 0.5f, 0.5f, kExact);
  assertPublished("Fomapan 200", 1.0f, 3.0f, kExact);       // 3x
  assertPublished("Fomapan 200", 10.0f, 90.0f, kExact);     // 9x
  assertPublished("Fomapan 200", 100.0f, 1800.0f, kExact);  // 18x

  assertBoxSpeed("Fomapan 400", 400.0f);
  assertBoxSpeed("Retropan320", 320.0f);
  const char* const sameTable[] = {"Fomapan 400", "Retropan320"};
  for (const char* name : sameTable) {
    assertPublished(name, 0.5f, 0.5f, kExact);
    assertPublished(name, 1.0f, 2.0f, kExact);      // -1 stop; the lengthening says 1.5x
    assertPublished(name, 10.0f, 60.0f, kExact);    // 6x
    assertPublished(name, 100.0f, 800.0f, kExact);  // 8x
  }
}

// Fuji gives Acros II one step: none "at shutter speeds of less than 120
// seconds", then +1/2 stop from 120 to 1000 s, which its footnote calls "the
// required increase in lens opening". So 120 s is given at a metered
// 120 / 1.4142 = 84.85 s and 1000 s at 707.1 s, and every time between is
// 1.4142 times its metered time: 424.3 s at 300 s. Under 84.85 s the meter
// would give a time under 120 s, and Fuji says that needs nothing.
void test_acros_ii_matches_fujis_step(void) {
  assertBoxSpeed("Acros II", 100.0f);
  assertNoCorrection("Acros II", 30.0f);
  assertNoCorrection("Acros II", 84.8f);                // just under the step
  assertPublished("Acros II", 84.9f, 120.0f, kExact);   // and just over it
  assertPublished("Acros II", 300.0f, 424.3f, kExact);
  assertPublished("Acros II", 707.1f, 1000.0f, kExact);

  // With the time set, Fuji's table is read as it is printed: 60 s needs
  // nothing, and 240 s wants the lens opened half a stop, which is the
  // aperture for a metered 240 / 1.4142 = 169.7 s. No metered time gives a
  // time from 84.85 s to 120 s. One set there, such as 100 s, is taken as the
  // step's 84.85 s, which gives the film more than was metered and not less.
  assertWorth("Acros II", 60.0f, 60.0f, kExact);
  assertWorth("Acros II", 100.0f, 84.85f, kExact);
  assertWorth("Acros II", 120.0f, 84.85f, kExact);
  assertWorth("Acros II", 240.0f, 169.7f, kExact);
}

// Rollei publishes a table of times per film, with nothing to 1 s, or to
// 1/2 s for RPX 400, Retro 80S and Superpan 200.
void test_rollei_films_match_rolleis_published_tables(void) {
  assertBoxSpeed("RPX 25", 25.0f);
  assertPublished("RPX 25", 1.0f, 1.0f, kExact);
  assertPublished("RPX 25", 2.0f, 3.0f, kExact);
  assertPublished("RPX 25", 10.0f, 20.0f, kExact);
  assertPublished("RPX 25", 20.0f, 50.0f, kExact);
  assertPublished("RPX 25", 50.0f, 180.0f, kExact);

  assertBoxSpeed("RPX 100", 100.0f);
  assertPublished("RPX 100", 1.0f, 1.0f, kExact);
  assertPublished("RPX 100", 2.0f, 3.0f, kExact);
  assertPublished("RPX 100", 5.0f, 8.0f, kExact);
  assertPublished("RPX 100", 10.0f, 25.0f, kExact);
  assertPublished("RPX 100", 20.0f, 75.0f, kExact);
  assertPublished("RPX 100", 30.0f, 150.0f, kExact);

  assertBoxSpeed("RPX 400", 400.0f);
  assertPublished("RPX 400", 0.5f, 0.5f, kExact);
  assertPublished("RPX 400", 1.0f, 2.0f, kExact);
  assertPublished("RPX 400", 5.0f, 10.0f, kExact);
  assertPublished("RPX 400", 10.0f, 30.0f, kExact);
  assertPublished("RPX 400", 15.0f, 55.0f, kExact);
  assertPublished("RPX 400", 20.0f, 80.0f, kExact);

  // Rollei prints one table for Retro 80S and Superpan 200. Its rows at 1 s
  // and 2 s are ranges, "1 - 2 sec" and "3 - 4 sec", and it does not say what
  // the range depends on. They are negative films, so the longer end is
  // taken (docs/adr/0007): 2 s and 4 s.
  assertBoxSpeed("Retro 80S", 80.0f);
  assertBoxSpeed("Superpan200", 200.0f);
  const char* const sameTable[] = {"Retro 80S", "Superpan200"};
  for (const char* name : sameTable) {
    assertPublished(name, 0.5f, 0.5f, kExact);
    assertPublished(name, 1.0f, 2.0f, kExact);
    assertPublished(name, 2.0f, 4.0f, kExact);
    assertPublished(name, 4.0f, 8.0f, kExact);
    assertPublished(name, 8.0f, 24.0f, kExact);
    assertPublished(name, 15.0f, 60.0f, kExact);
    assertPublished(name, 30.0f, 180.0f, kExact);
  }
}

// Adox: "up to 1 sec. no correction necessary", then four times, to 15 s.
void test_chs_100_ii_matches_adoxs_published_table(void) {
  assertBoxSpeed("CHS 100 II", 100.0f);
  assertPublished("CHS 100 II", 1.0f, 1.0f, kExact);
  assertPublished("CHS 100 II", 2.0f, 3.0f, kExact);
  assertPublished("CHS 100 II", 4.0f, 8.0f, kExact);
  assertPublished("CHS 100 II", 8.0f, 20.0f, kExact);
  assertPublished("CHS 100 II", 15.0f, 45.0f, kExact);
}

// Bergger gives stops, "Correction (f - stop)": none for "exposures shorter
// than one second", then +0.5 at 1 s, +1 at 10 s and +2 at 60 s. It does not
// say what the stops are, and they are read as Fuji's are, as a lens opening,
// which gives the longer time (docs/adr/0007). So 1 s is given at a metered
// 1 / 1.4142 = 0.7071 s, 10 s at 5 s and 60 s at 15 s. It is a step: under
// 0.7071 s the meter would give a time under 1 s, which needs nothing.
void test_pancro_400_matches_berggers_published_table(void) {
  assertBoxSpeed("Pancro 400", 400.0f);
  assertNoCorrection("Pancro 400", 0.5f);
  assertNoCorrection("Pancro 400", 0.70f);              // just under the step
  assertPublished("Pancro 400", 0.7072f, 1.0f, kExact);  // and just over it
  assertPublished("Pancro 400", 5.0f, 10.0f, kExact);
  assertPublished("Pancro 400", 15.0f, 60.0f, kExact);

  // With the time set, Bergger's table is read as it is printed: 1/2 s needs
  // nothing, 1 s wants half a stop, 10 s a stop and 60 s two stops. A time in
  // the step, such as 0.8 s, is taken as the step's 0.7071 s.
  assertWorth("Pancro 400", 0.5f, 0.5f, kExact);
  assertWorth("Pancro 400", 0.8f, 0.7071f, kExact);
  assertWorth("Pancro 400", 1.0f, 0.7071f, kExact);
  assertWorth("Pancro 400", 10.0f, 5.0f, kExact);
  assertWorth("Pancro 400", 60.0f, 15.0f, kExact);
}

// Fuji gives its slide films' corrections in stops, as "the required increase
// in the lens opening", for an exposure made through the colour filter it
// names beside each. Each row is its time given at the metered time that many
// stops shorter:
//   Velvia 50   none to 1 s; 4 s at 4 / 1.2599 = 3.175 s; 8 s at 8 / 1.4142 =
//               5.657 s; 16 s at 16 / 1.5874 = 10.08 s; 32 s at 16 s
//   Velvia 100  none to 1 minute; 120 s at 95.24 s; 240 s at 169.7 s; 480 s
//               at 302.4 s
//   Provia 100F none to 128 s; 240 s at 190.5 s
void test_fujis_slide_films_match_fujis_published_tables(void) {
  assertBoxSpeed("Velvia 50", 50.0f);
  assertPublished("Velvia 50", 1.0f, 1.0f, kExact);
  assertPublished("Velvia 50", 3.175f, 4.0f, kExact);   // +1/3 stop at 4 s
  assertPublished("Velvia 50", 5.657f, 8.0f, kExact);   // +1/2 stop at 8 s
  assertPublished("Velvia 50", 10.08f, 16.0f, kExact);  // +2/3 stop at 16 s
  assertPublished("Velvia 50", 16.0f, 32.0f, kExact);   // +1 stop at 32 s

  assertBoxSpeed("Velvia 100", 100.0f);
  assertPublished("Velvia 100", 60.0f, 60.0f, kExact);
  assertPublished("Velvia 100", 95.24f, 120.0f, kExact);  // +1/3 stop at 2 minutes
  assertPublished("Velvia 100", 169.7f, 240.0f, kExact);  // +1/2 stop at 4 minutes
  assertPublished("Velvia 100", 302.4f, 480.0f, kExact);  // +2/3 stop at 8 minutes

  assertBoxSpeed("Provia 100F", 100.0f);
  assertPublished("Provia 100F", 128.0f, 128.0f, kExact);
  assertPublished("Provia 100F", 190.5f, 240.0f, kExact);  // +1/3 stop at 4 minutes

  // With the time set, the aperture is Fuji's table as printed: 8 s on Velvia
  // 50 wants the lens opened half a stop, and 32 s a whole one.
  assertWorth("Velvia 50", 8.0f, 5.657f, kExact);
  assertWorth("Velvia 50", 32.0f, 16.0f, kExact);
}

// Every film, from its maker's sheet: the longest metered time that needs no
// correction, and the metered time its figures end at, in seconds. For a
// maker's step the first is where the step is, and nothing is corrected under
// it. A film with no end is one whose maker prints a formula with no upper
// limit. Kodak's colour films have no figures, so theirs end where "no
// correction" does. A time in stops is the metered time that many stops
// shorter, as above: Acros II's 1000 s is 707.1 s, Pancro 400's 60 s is 15 s,
// Provia 100F's 4 minutes is 190.5 s, Velvia 50's 32 s is 16 s and Velvia
// 100's 8 minutes is 302.4 s.
const float kNoEnd = 0.0f;
const struct {
  const char* name;
  float uncorrectedTo;
  float figuresEndAt;
} kRanges[] = {
    {"Acros II",     84.8500f,  707.1f},  // Fuji: a step
    {"CHS 100 II",    1.0000f,   15.0f},
    {"Delta 100",     1.0000f,  kNoEnd},
    {"Delta 400",     1.0000f,  kNoEnd},
    {"Delta 3200",    1.0000f,  kNoEnd},
    {"E100",         10.0000f,   10.0f},  // Kodak: no figures
    {"Ektar 100",     1.0000f,    1.0f},  // Kodak: no figures
    {"Fomapan 100",   0.5000f,  100.0f},
    {"Fomapan 200",   0.5000f,  100.0f},
    {"Fomapan 400",   0.5000f,  100.0f},
    {"FP4+",          1.0000f,  kNoEnd},
    {"Gold 200",      1.0000f,    1.0f},  // Kodak: no figures
    {"HP5+",          1.0000f,  kNoEnd},
    {"Kentmere100",   1.0000f,  kNoEnd},
    {"Kentmere200",   1.0000f,  kNoEnd},
    {"Kentmere400",   1.0000f,  kNoEnd},
    {"Ortho+",        1.0000f,  kNoEnd},
    {"Pan F+",        1.0000f,  kNoEnd},
    {"Pancro 400",    0.7071f,   15.0f},  // Bergger: a step
    {"Phoenix II",    1.0000f,  kNoEnd},
    {"Portra 160",    1.0000f,    1.0f},  // Kodak: no figures
    {"Portra 400",    1.0000f,    1.0f},  // Kodak: no figures
    {"Portra 800",    1.0000f,    1.0f},  // Kodak: no figures
    {"Provia 100F", 128.0000f,  190.5f},
    {"Retro 80S",     0.5000f,   30.0f},
    {"Retropan320",   0.5000f,  100.0f},
    {"RPX 25",        1.0000f,   50.0f},
    {"RPX 100",       1.0000f,   30.0f},
    {"RPX 400",       0.5000f,   20.0f},
    {"SFX 200",       1.0000f,  kNoEnd},
    {"Superpan200",   0.5000f,   30.0f},
    {"T-Max 100",     0.1000f,  100.0f},
    {"T-Max 400",     1.0000f,  100.0f},
    {"Tri-X 320",     0.1000f,  100.0f},
    {"Tri-X 400",     0.1000f,  100.0f},
    {"Velvia 50",     1.0000f,   16.0f},
    {"Velvia 100",   60.0000f,  302.4f},
    {"XP2 Super",     1.0000f,  kNoEnd},
};

// Two things hold for every film. Where its maker says no correction is
// needed the meter adds nothing at all, and the time is not in doubt: tried
// here a fiftieth under the longest such time, and at a quarter of it. And a
// time is in doubt past the end of the film's figures and nowhere else: tried
// a fiftieth either side of the end, and at five and a half hours for a film
// with no end.
void test_every_film_adds_nothing_where_its_maker_says_none_and_is_in_doubt_only_past_its_figures(
    void) {
  TEST_ASSERT_EQUAL(kBuiltInFilmCount, static_cast<int>(std::size(kRanges)));
  for (const auto& film : kRanges) {
    const float under[] = {film.uncorrectedTo * 0.98f, film.uncorrectedTo * 0.25f};
    for (float metered : under) {
      assertNoCorrection(film.name, metered);
      TEST_ASSERT_FALSE_MESSAGE(exposureAt(film.name, metered).inDoubt, film.name);
    }
    if (film.figuresEndAt == kNoEnd) {
      TEST_ASSERT_FALSE_MESSAGE(exposureAt(film.name, 20000.0f).inDoubt, film.name);
    } else {
      TEST_ASSERT_FALSE_MESSAGE(exposureAt(film.name, film.figuresEndAt * 0.98f).inDoubt, film.name);
      TEST_ASSERT_TRUE_MESSAGE(exposureAt(film.name, film.figuresEndAt * 1.02f).inDoubt, film.name);
    }
  }
}

// Which mark a time in doubt has follows from what the meter did to it
// (docs/spec-v1.md, "Film and reciprocity"): the doubt mark, "R?", if it was
// lengthened, and the shortfall mark, "+?", if it was not. test_meter has that
// rule on the screen. This has what the meter did, for every film whose
// figures end, a fiftieth past the end of them. A film with a table is
// lengthened there, as its last figures go. A film with no figures is not:
// those are the films whose figures end where "no correction" does, Kodak's
// six colour films.
void test_past_its_figures_a_film_with_a_table_is_lengthened_and_a_film_with_no_figures_is_not(void) {
  for (const auto& film : kRanges) {
    if (film.figuresEndAt == kNoEnd) continue;
    bool noFigures = film.figuresEndAt == film.uncorrectedTo;
    Exposure past = exposureAt(film.name, film.figuresEndAt * 1.02f);  // in doubt: the test above
    TEST_ASSERT_EQUAL_MESSAGE(!noFigures, past.correctedSeconds > past.meteredSeconds, film.name);
  }
}

// A new film goes in its alphabetical place in the table. When this fails, the
// message says which film is out of place and what it belongs before.
void test_the_built_in_films_are_in_alphabetical_order(void) {
  // The rule itself, on the cases the spec gives.
  TEST_ASSERT_LESS_THAN(0, filmOrder("Fomapan 400", "FP4+"));       // capitals ignored
  TEST_ASSERT_LESS_THAN(0, filmOrder("Delta 400", "Delta 3200"));   // 400 is less than 3200
  TEST_ASSERT_LESS_THAN(0, filmOrder("T-Max 400", "Tri-X 400"));
  TEST_ASSERT_GREATER_THAN(0, filmOrder("HP5+", "Acros II"));
  TEST_ASSERT_LESS_THAN(0, filmOrder("E100", "Ektar 100"));     // a digit before a letter
  TEST_ASSERT_LESS_THAN(0, filmOrder("Pan F+", "Pancro 400"));  // a space before a letter

  for (int i = 1; i < kBuiltInFilmCount; i++) {
    const char* before = kBuiltInFilms[i - 1].name;
    const char* film = kBuiltInFilms[i].name;
    std::string message = std::string(film) + " belongs before " + before;
    TEST_ASSERT_LESS_THAN_MESSAGE(0, filmOrder(before, film), message.c_str());
  }
}

// The knob's order: the built-in films as the table has them, then the four
// custom films, then round to the first again. A custom film starts at ISO 100
// with no correction.
void test_the_knob_goes_through_the_built_in_films_then_the_custom_films_and_round(void) {
  Film custom[kCustomFilmCount];
  for (int slot = 0; slot < kCustomFilmCount; slot++) custom[slot] = newCustomFilm(slot);

  LoadedFilm film;
  for (int i = 0; i < kBuiltInFilmCount; i++) {
    TEST_ASSERT_EQUAL_STRING(kBuiltInFilms[i].name, filmOf(film, custom).name);
    TEST_ASSERT_EQUAL(-1, customSlot(film));
    film = turnFilm(film, 1);
  }
  const char* const customNames[] = {"Custom 1", "Custom 2", "Custom 3", "Custom 4"};
  for (int slot = 0; slot < 4; slot++) {
    TEST_ASSERT_EQUAL_STRING(customNames[slot], filmOf(film, custom).name);
    TEST_ASSERT_EQUAL(slot, customSlot(film));
    TEST_ASSERT_EQUAL_FLOAT(100.0f, filmOf(film, custom).boxSpeed);
    TEST_ASSERT_EQUAL_FLOAT(1.0f, filmOf(film, custom).reciprocity.exponent);
    film = turnFilm(film, 1);
  }
  TEST_ASSERT_TRUE(film == LoadedFilm());

  // Back past the first film is the last custom film.
  TEST_ASSERT_EQUAL_STRING("Custom 4", filmOf(turnFilm(LoadedFilm(), -1), custom).name);
}

// A film is stored as its name, so each needs a name of its own that fits the
// room the stored block gives it, and that leads back to the same film.
void test_every_film_has_its_own_name_which_fits_the_stored_block(void) {
  Film custom[kCustomFilmCount];
  for (int slot = 0; slot < kCustomFilmCount; slot++) custom[slot] = newCustomFilm(slot);

  LoadedFilm film;
  do {
    const char* name = filmOf(film, custom).name;
    TEST_ASSERT_LESS_THAN_MESSAGE(kFilmNameSize, std::strlen(name), name);

    char stored[kFilmNameSize];
    storeFilm(film, stored);
    TEST_ASSERT_EQUAL_STRING(name, stored);
    // The first film of that name is this one: no other has it.
    LoadedFilm found = turnFilm(film, 1);
    TEST_ASSERT_TRUE_MESSAGE(filmNamed(stored, found), name);
    TEST_ASSERT_TRUE_MESSAGE(found == film, name);

    film = turnFilm(film, 1);
  } while (film != LoadedFilm());

  // A name no film has finds nothing, and leaves the film it was given alone.
  LoadedFilm untouched = turnFilm(LoadedFilm(), 3);
  LoadedFilm given = untouched;
  TEST_ASSERT_FALSE(filmNamed("Kodachrome", given));
  TEST_ASSERT_TRUE(given == untouched);
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_ilford_films_match_ilfords_published_exponents);
  RUN_TEST(test_kentmere_and_harman_films_match_their_data_sheets_exponents);
  RUN_TEST(test_the_films_with_a_published_exponent_give_the_time_raised_to_it_to_the_last_digit);
  RUN_TEST(test_kodak_films_match_kodaks_published_tables);
  RUN_TEST(test_kodaks_colour_films_are_uncorrected);
  RUN_TEST(test_foma_films_match_fomas_published_tables);
  RUN_TEST(test_acros_ii_matches_fujis_step);
  RUN_TEST(test_rollei_films_match_rolleis_published_tables);
  RUN_TEST(test_chs_100_ii_matches_adoxs_published_table);
  RUN_TEST(test_pancro_400_matches_berggers_published_table);
  RUN_TEST(test_fujis_slide_films_match_fujis_published_tables);
  RUN_TEST(test_every_film_adds_nothing_where_its_maker_says_none_and_is_in_doubt_only_past_its_figures);
  RUN_TEST(test_past_its_figures_a_film_with_a_table_is_lengthened_and_a_film_with_no_figures_is_not);
  RUN_TEST(test_the_built_in_films_are_in_alphabetical_order);
  RUN_TEST(test_the_knob_goes_through_the_built_in_films_then_the_custom_films_and_round);
  RUN_TEST(test_every_film_has_its_own_name_which_fits_the_stored_block);
  return UNITY_END();
}
