#include <unity.h>

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>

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

// A new film goes in its alphabetical place in the table. When this fails, the
// message says which film is out of place and what it belongs before.
void test_the_built_in_films_are_in_alphabetical_order(void) {
  // The rule itself, on the cases the spec gives.
  TEST_ASSERT_LESS_THAN(0, filmOrder("Fomapan 400", "FP4+"));       // capitals ignored
  TEST_ASSERT_LESS_THAN(0, filmOrder("Delta 400", "Delta 3200"));   // 400 is less than 3200
  TEST_ASSERT_LESS_THAN(0, filmOrder("T-Max 400", "Tri-X 400"));
  TEST_ASSERT_GREATER_THAN(0, filmOrder("HP5+", "Acros II"));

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
  RUN_TEST(test_kodak_films_match_kodaks_published_tables);
  RUN_TEST(test_foma_films_follow_fomas_published_tables);
  RUN_TEST(test_acros_ii_stays_within_a_quarter_stop_of_fujis_step);
  RUN_TEST(test_the_built_in_films_are_in_alphabetical_order);
  RUN_TEST(test_the_knob_goes_through_the_built_in_films_then_the_custom_films_and_round);
  RUN_TEST(test_every_film_has_its_own_name_which_fits_the_stored_block);
  return UNITY_END();
}
