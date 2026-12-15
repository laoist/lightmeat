#include <unity.h>

#include <cmath>
#include <cstring>

#include "exposure.h"
#include "films.h"

// Every expected time here is a figure the film's maker publishes; sources are
// in docs/research/film-reciprocity.md. The tests go through expose(), so they
// check the built-in numbers and the sums together.

void setUp(void) {}
void tearDown(void) {}

namespace {

const Film* builtIn(const char* name) {
  for (int i = 0; i < kBuiltInFilmCount; i++) {
    if (std::strcmp(kBuiltInFilms[i].name, name) == 0) return &kBuiltInFilms[i];
  }
  return nullptr;
}

// Asserts that metering `metered` seconds on a film gives the maker's
// `published` time, to within a tolerance in stops.
void assertPublished(const char* name, float metered, float published, float toleranceStops) {
  const Film* film = builtIn(name);
  TEST_ASSERT_NOT_NULL_MESSAGE(film, name);

  Camera pinhole{};
  pinhole.kind = Kind::Pinhole;
  pinhole.fNumber = 256.0f;
  pinhole.ratedIso = 100.0f;
  pinhole.reciprocity = film->reciprocity;
  // f/256 at ISO 100 meters 65536 s at EV 0, halving with each EV.
  float corrected = expose(std::log2(65536.0f / metered), pinhole).correctedSeconds;

  TEST_ASSERT_FLOAT_WITHIN_MESSAGE(toleranceStops, 0.0f, std::log2(corrected / published), name);
}

void assertBoxSpeed(const char* name, float boxSpeed) {
  const Film* film = builtIn(name);
  TEST_ASSERT_NOT_NULL_MESSAGE(film, name);
  TEST_ASSERT_EQUAL_FLOAT_MESSAGE(boxSpeed, film->boxSpeed, name);
}

// Rounding in a maker's printed figure, and in ours.
const float kExact = 0.02f;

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
}

// Kodak publishes a short table per film, with an adjusted time or a number
// of stops per row. Portra 400 has no figures past 1 s, so it is uncorrected.
void test_kodak_films_match_kodaks_published_tables(void) {
  const float kFitted = 0.06f;  // worst error of the fits, plus rounding

  assertBoxSpeed("Tri-X 400", 400.0f);
  assertPublished("Tri-X 400", 0.1f, 0.1f, kExact);
  assertPublished("Tri-X 400", 1.0f, 2.0f, kFitted);
  assertPublished("Tri-X 400", 10.0f, 50.0f, kFitted);
  assertPublished("Tri-X 400", 100.0f, 1200.0f, kFitted);

  assertBoxSpeed("T-Max 100", 100.0f);
  assertPublished("T-Max 100", 0.1f, 0.1f, kExact);
  assertPublished("T-Max 100", 1.0f, 1.26f, kFitted);  // +1/3 stop
  assertPublished("T-Max 100", 10.0f, 15.0f, kFitted);
  assertPublished("T-Max 100", 100.0f, 200.0f, kFitted);

  assertBoxSpeed("T-Max 400", 400.0f);
  assertPublished("T-Max 400", 1.0f, 1.0f, kExact);
  assertPublished("T-Max 400", 10.0f, 12.6f, kFitted);  // +1/3 stop
  assertPublished("T-Max 400", 100.0f, 300.0f, kFitted);

  assertBoxSpeed("Portra 400", 400.0f);
  assertPublished("Portra 400", 1.0f, 1.0f, kExact);
  assertPublished("Portra 400", 100.0f, 100.0f, kExact);
}

// Foma publishes three points per film and calls them approximate. The fits
// are loose, so each film's tolerance is its own worst error plus rounding.
void test_foma_films_follow_fomas_published_tables(void) {
  assertBoxSpeed("Fomapan 100", 100.0f);
  assertPublished("Fomapan 100", 1.0f, 2.0f, 0.26f);
  assertPublished("Fomapan 100", 10.0f, 80.0f, 0.26f);
  assertPublished("Fomapan 100", 100.0f, 1600.0f, 0.26f);

  assertBoxSpeed("Fomapan 200", 200.0f);
  assertPublished("Fomapan 200", 1.0f, 3.0f, 0.16f);
  assertPublished("Fomapan 200", 10.0f, 90.0f, 0.16f);
  assertPublished("Fomapan 200", 100.0f, 1800.0f, 0.16f);

  assertBoxSpeed("Fomapan 400", 400.0f);
  assertPublished("Fomapan 400", 1.0f, 1.5f, 0.42f);
  assertPublished("Fomapan 400", 10.0f, 60.0f, 0.42f);
  assertPublished("Fomapan 400", 100.0f, 800.0f, 0.42f);
}

// Fuji gives one step: nothing below 120 s, then +1/2 stop from 120 to 1000 s.
// A smooth curve cannot step, so it runs within a quarter stop of both sides.
void test_acros_ii_stays_within_a_quarter_stop_of_fujis_step(void) {
  const float kQuarterStop = 0.26f;

  assertBoxSpeed("Acros II", 100.0f);
  assertPublished("Acros II", 30.0f, 30.0f, kExact);
  assertPublished("Acros II", 119.0f, 119.0f, kQuarterStop);
  assertPublished("Acros II", 120.0f, 169.7f, kQuarterStop);    // +1/2 stop
  assertPublished("Acros II", 1000.0f, 1414.0f, kQuarterStop);  // +1/2 stop
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_ilford_films_match_ilfords_published_exponents);
  RUN_TEST(test_kodak_films_match_kodaks_published_tables);
  RUN_TEST(test_foma_films_follow_fomas_published_tables);
  RUN_TEST(test_acros_ii_stays_within_a_quarter_stop_of_fujis_step);
  return UNITY_END();
}
