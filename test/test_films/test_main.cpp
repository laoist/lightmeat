#include <unity.h>

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>

#include "exposure.h"
#include "films.h"

// Every expected time here is a figure the film's maker publishes, or the
// metered time itself where the maker says no correction is needed or
// publishes none; sources are in docs/research/film-reciprocity.md. The tests
// go through expose(), so they check the built-in numbers and the sums
// together.

void setUp(void) {}
void tearDown(void) {}

namespace {

const Film* builtIn(const char* name) {
  for (int i = 0; i < kBuiltInFilmCount; i++) {
    if (std::strcmp(kBuiltInFilms[i].name, name) == 0) return &kBuiltInFilms[i];
  }
  return nullptr;
}

// The corrected time a film gives when `metered` seconds are metered.
float correctedTime(const char* name, float metered) {
  const Film* film = builtIn(name);
  TEST_ASSERT_NOT_NULL_MESSAGE(film, name);

  Camera pinhole{};
  pinhole.fNumber = 256.0f;
  pinhole.ratedIso = 100.0f;
  pinhole.reciprocity = film->reciprocity;
  // f/256 at ISO 100 meters 65536 s at EV 0, halving with each EV.
  return expose(std::log2(65536.0f / metered), pinhole).correctedSeconds;
}

// Asserts that metering `metered` seconds on a film gives the maker's
// `published` time, to within a tolerance in stops.
void assertPublished(const char* name, float metered, float published, float toleranceStops) {
  float corrected = correctedTime(name, metered);
  TEST_ASSERT_FLOAT_WITHIN_MESSAGE(toleranceStops, 0.0f, std::log2(corrected / published), name);
}

// The same for a row the maker gives as a range of times, "1 - 2 sec": the
// corrected time is in the range, or outside it by no more than the tolerance.
void assertPublishedBetween(const char* name, float metered, float low, float high, float toleranceStops) {
  float corrected = correctedTime(name, metered);
  TEST_ASSERT_GREATER_OR_EQUAL_FLOAT_MESSAGE(-toleranceStops, std::log2(corrected / low), name);
  TEST_ASSERT_LESS_OR_EQUAL_FLOAT_MESSAGE(toleranceStops, std::log2(corrected / high), name);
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
// of stops per row. It prints one table for Tri-X 320 and Tri-X 400.
void test_kodak_films_match_kodaks_published_tables(void) {
  const float kFitted = 0.06f;  // worst error of the fits, plus rounding

  assertBoxSpeed("Tri-X 320", 320.0f);
  assertBoxSpeed("Tri-X 400", 400.0f);
  const char* const sameTable[] = {"Tri-X 320", "Tri-X 400"};
  for (const char* name : sameTable) {
    assertPublished(name, 0.1f, 0.1f, kExact);
    assertPublished(name, 1.0f, 2.0f, kFitted);
    assertPublished(name, 10.0f, 50.0f, kFitted);
    assertPublished(name, 100.0f, 1200.0f, kFitted);
  }

  assertBoxSpeed("T-Max 100", 100.0f);
  assertPublished("T-Max 100", 0.1f, 0.1f, kExact);
  assertPublished("T-Max 100", 1.0f, 1.26f, kFitted);  // +1/3 stop
  assertPublished("T-Max 100", 10.0f, 15.0f, kFitted);
  assertPublished("T-Max 100", 100.0f, 200.0f, kFitted);

  assertBoxSpeed("T-Max 400", 400.0f);
  assertPublished("T-Max 400", 1.0f, 1.0f, kExact);
  assertPublished("T-Max 400", 10.0f, 12.6f, kFitted);  // +1/3 stop
  assertPublished("T-Max 400", 100.0f, 300.0f, kFitted);
}

// For its colour films Kodak says only how far no correction is needed: to
// 1 s, or to 10 s for E100, where it asks for a colour filter at 120 s and
// still gives no time. Past that it says "make tests", so these are built in
// uncorrected: the meter adds nothing at any length, and long exposures on
// them will be too short.
void test_kodaks_colour_films_are_uncorrected(void) {
  assertBoxSpeed("Portra 160", 160.0f);
  assertBoxSpeed("Portra 400", 400.0f);
  assertBoxSpeed("Portra 800", 800.0f);
  assertBoxSpeed("Ektar 100", 100.0f);
  assertBoxSpeed("Gold 200", 200.0f);
  assertBoxSpeed("E100", 100.0f);

  const char* const negatives[] = {"Portra 160", "Portra 400", "Portra 800", "Ektar 100", "Gold 200"};
  for (const char* name : negatives) {
    assertPublished(name, 1.0f, 1.0f, kExact);
    assertPublished(name, 100.0f, 100.0f, kExact);
  }
  assertPublished("E100", 10.0f, 10.0f, kExact);
  assertPublished("E100", 120.0f, 120.0f, kExact);
}

// Foma publishes three points per film and calls them approximate. The fits
// are loose, so each film's tolerance is its own worst error plus rounding.
// It prints Fomapan 400's three points for Retropan 320 soft, and for those
// two the test has Foma's uncorrected column as well, 1x to 1/2 s: the fit
// starts correcting sooner, and is 0.62 stop over there.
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
  assertBoxSpeed("Retropan320", 320.0f);
  const char* const sameTable[] = {"Fomapan 400", "Retropan320"};
  for (const char* name : sameTable) {
    assertPublished(name, 0.5f, 0.5f, 0.64f);
    assertPublished(name, 1.0f, 1.5f, 0.42f);
    assertPublished(name, 10.0f, 60.0f, 0.42f);
    assertPublished(name, 100.0f, 800.0f, 0.42f);
  }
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

// Rollei publishes a table of times per film, to 20, 30 or 50 s. Each film's
// tolerance is its own worst error plus rounding, as tools/fit_films.py
// prints it. The first row of each table is the times that need no
// correction: a fit that starts correcting sooner is allowed as far from the
// last of them as the tool prints, and the others give that time unchanged.
void test_rollei_films_follow_rolleis_published_tables(void) {
  assertBoxSpeed("RPX 25", 25.0f);
  assertPublished("RPX 25", 1.0f, 1.0f, 0.23f);
  assertPublished("RPX 25", 2.0f, 3.0f, 0.13f);
  assertPublished("RPX 25", 10.0f, 20.0f, 0.13f);
  assertPublished("RPX 25", 20.0f, 50.0f, 0.13f);
  assertPublished("RPX 25", 50.0f, 180.0f, 0.13f);

  assertBoxSpeed("RPX 100", 100.0f);
  assertPublished("RPX 100", 1.0f, 1.0f, kExact);
  assertPublished("RPX 100", 2.0f, 3.0f, 0.27f);
  assertPublished("RPX 100", 5.0f, 8.0f, 0.27f);
  assertPublished("RPX 100", 10.0f, 25.0f, 0.27f);
  assertPublished("RPX 100", 20.0f, 75.0f, 0.27f);
  assertPublished("RPX 100", 30.0f, 150.0f, 0.27f);

  assertBoxSpeed("RPX 400", 400.0f);
  assertPublished("RPX 400", 0.5f, 0.5f, 0.52f);
  assertPublished("RPX 400", 1.0f, 2.0f, 0.29f);
  assertPublished("RPX 400", 5.0f, 10.0f, 0.29f);
  assertPublished("RPX 400", 10.0f, 30.0f, 0.29f);
  assertPublished("RPX 400", 15.0f, 55.0f, 0.29f);
  assertPublished("RPX 400", 20.0f, 80.0f, 0.29f);

  // Rollei prints one table for Retro 80S and Superpan 200. Its rows at 1 s
  // and 2 s are ranges: "1 - 2 sec" and "3 - 4 sec".
  assertBoxSpeed("Retro 80S", 80.0f);
  assertBoxSpeed("Superpan200", 200.0f);
  const char* const sameTable[] = {"Retro 80S", "Superpan200"};
  for (const char* name : sameTable) {
    assertPublished(name, 0.5f, 0.5f, kExact);
    assertPublishedBetween(name, 1.0f, 1.0f, 2.0f, 0.07f);
    assertPublishedBetween(name, 2.0f, 3.0f, 4.0f, 0.07f);
    assertPublished(name, 4.0f, 8.0f, 0.07f);
    assertPublished(name, 8.0f, 24.0f, 0.07f);
    assertPublished(name, 15.0f, 60.0f, 0.07f);
    assertPublished(name, 30.0f, 180.0f, 0.07f);
  }
}

// Adox: "up to 1 sec. no correction necessary", then four times, to 15 s. The
// fit starts correcting before 1 s, and is 0.28 stop over there.
void test_chs_100_ii_follows_adoxs_published_table(void) {
  assertBoxSpeed("CHS 100 II", 100.0f);
  assertPublished("CHS 100 II", 1.0f, 1.0f, 0.30f);
  assertPublished("CHS 100 II", 2.0f, 3.0f, 0.06f);
  assertPublished("CHS 100 II", 4.0f, 8.0f, 0.06f);
  assertPublished("CHS 100 II", 8.0f, 20.0f, 0.06f);
  assertPublished("CHS 100 II", 15.0f, 45.0f, 0.06f);
}

// Bergger gives stops: none "shorter than one second", then +0.5 at 1 s, +1
// at 10 s and +2 at 60 s. A smooth curve cannot step at 1 s, so just under it
// the fit is 0.33 stop over.
void test_pancro_400_follows_berggers_published_table(void) {
  assertBoxSpeed("Pancro 400", 400.0f);
  assertPublished("Pancro 400", 0.99f, 0.99f, 0.35f);
  assertPublished("Pancro 400", 1.0f, 1.41f, 0.19f);    // +1/2 stop
  assertPublished("Pancro 400", 10.0f, 20.0f, 0.19f);   // +1 stop
  assertPublished("Pancro 400", 60.0f, 240.0f, 0.19f);  // +2 stops
}

// Fuji gives its slide films' corrections in stops, for an exposure made
// through the colour filter it names beside each. The times here are the
// metered time lengthened by those stops: a third of a stop is 1.26 times, a
// half 1.41 times, two thirds 1.59 times. Velvia 100 is corrected from 30 s,
// before Fuji's 1 minute, and is 0.17 stop over there. Provia 100F has one
// row, and no correction to 128 s.
void test_fujis_slide_films_follow_fujis_published_tables(void) {
  assertBoxSpeed("Velvia 50", 50.0f);
  assertPublished("Velvia 50", 1.0f, 1.0f, kExact);
  assertPublished("Velvia 50", 4.0f, 5.04f, 0.08f);   // +1/3 stop
  assertPublished("Velvia 50", 8.0f, 11.3f, 0.08f);   // +1/2 stop
  assertPublished("Velvia 50", 16.0f, 25.4f, 0.08f);  // +2/3 stop
  assertPublished("Velvia 50", 32.0f, 64.0f, 0.08f);  // +1 stop

  assertBoxSpeed("Velvia 100", 100.0f);
  assertPublished("Velvia 100", 60.0f, 60.0f, 0.19f);
  assertPublished("Velvia 100", 120.0f, 151.2f, kExact);  // +1/3 stop
  assertPublished("Velvia 100", 240.0f, 339.4f, kExact);  // +1/2 stop
  assertPublished("Velvia 100", 480.0f, 762.0f, kExact);  // +2/3 stop

  assertBoxSpeed("Provia 100F", 100.0f);
  assertPublished("Provia 100F", 128.0f, 128.0f, kExact);
  assertPublished("Provia 100F", 240.0f, 302.4f, kExact);  // +1/3 stop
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
  RUN_TEST(test_kodak_films_match_kodaks_published_tables);
  RUN_TEST(test_kodaks_colour_films_are_uncorrected);
  RUN_TEST(test_foma_films_follow_fomas_published_tables);
  RUN_TEST(test_acros_ii_stays_within_a_quarter_stop_of_fujis_step);
  RUN_TEST(test_rollei_films_follow_rolleis_published_tables);
  RUN_TEST(test_chs_100_ii_follows_adoxs_published_table);
  RUN_TEST(test_pancro_400_follows_berggers_published_table);
  RUN_TEST(test_fujis_slide_films_follow_fujis_published_tables);
  RUN_TEST(test_the_built_in_films_are_in_alphabetical_order);
  RUN_TEST(test_the_knob_goes_through_the_built_in_films_then_the_custom_films_and_round);
  RUN_TEST(test_every_film_has_its_own_name_which_fits_the_stored_block);
  return UNITY_END();
}
