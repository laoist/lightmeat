// SPDX-License-Identifier: GPL-3.0-or-later

#include "films.h"

#include <cstring>
#include <iterator>

// Each film's box speed and reciprocity correction, from its maker's own data
// sheet. The makers' figures as they print them, their sources and how each
// was read are in docs/research/film-reciprocity.md.
//
// A built-in film holds its maker's figures as published (docs/adr/0007), in
// one of three ways, each a function of lib/exposure:
// - formula: the maker publishes an exponent for times over a threshold, and
//   states no end to it. Ilford does, for times over 1 s. Harman makes
//   Ilford's films, and publishes Kentmere's and its own the same way.
// - table: the maker publishes a table, which is held as the film's points,
//   below. Its figures end at the last of them.
// - noFigures: the maker says only how far no correction is needed, and to
//   "make tests" beyond. Kodak does for its colour films, to 1 s, or to 10 s
//   for E100. They are uncorrected at every length, so past that limit a long
//   exposure is too short, and the screen shows the shortfall mark, "+?".

namespace {

// The makers' tables. Each row is a metered time and the corrected time its
// maker gives for it, in seconds. tools/films.py has every maker's rows as the
// maker prints them, prints these numbers from them, and fails if a table
// here has others.
//
// - A table starts at the longest time its maker says needs no correction.
//   Where a maker gives a step, as Fuji does for Acros II with nothing "less
//   than 120 seconds", it starts at the first corrected row, and nothing is
//   corrected under that row's metered time.
// - A row its maker gives as a time, or as a multiplier, is that time.
// - A row its maker gives in stops is a lens opening, which is what Fuji
//   calls it and what Kodak's "Change Aperture" says. Bergger does not say,
//   and is read the same way, which gives the longer time. The row's time is
//   given through a lens opened that far, so its metered time is that many
//   stops shorter: a third of a stop is 1.2599 times, a half 1.4142 and two
//   thirds 1.5874.
// - Where a maker gives two figures for one time on a negative film, the
//   longer is taken: Rollei's ranges, and Foma's two rows where they disagree.

// Fuji: +1/2 stop from 120 s to 1000 s, and none "less than 120 seconds".
constexpr ReciprocityPoint kAcrosII[] = {
    { 84.853f,  120.0f},  // the step: 120 s, +1/2 stop
    {707.107f, 1000.0f},  // 1000 s, +1/2 stop
};

// Adox: a multiplier, and the time it makes, for each of four times.
constexpr ReciprocityPoint kChs100II[] = {
    {  1.000f,    1.0f},  // "up to 1 sec. no correction necessary"
    {  2.000f,    3.0f},
    {  4.000f,    8.0f},
    {  8.000f,   20.0f},
    { 15.000f,   45.0f},
};

// Foma: a "lengthening of exposure" at three times, which it calls
// approximate, and none from 1/1000 to 1/2 s.
constexpr ReciprocityPoint kFomapan100[] = {
    {  0.500f,    0.5f},
    {  1.000f,    2.0f},  // 2x
    { 10.000f,   80.0f},  // 8x
    {100.000f, 1600.0f},  // 16x
};

constexpr ReciprocityPoint kFomapan200[] = {
    {  0.500f,    0.5f},
    {  1.000f,    3.0f},  // 3x
    { 10.000f,   90.0f},  // 9x
    {100.000f, 1800.0f},  // 18x
};

// Foma prints this table for Fomapan 400 and for Retropan 320 soft.
constexpr ReciprocityPoint kFomapan400[] = {
    {  0.500f,    0.5f},
    {  1.000f,    2.0f},  // "1.5x", or "-1" stop, which is 2x: the longer
    { 10.000f,   60.0f},  // 6x
    {100.000f,  800.0f},  // 8x
};

// Bergger: stops, and none for "exposures shorter than one second".
constexpr ReciprocityPoint kPancro400[] = {
    {  0.707f,    1.0f},  // the step: 1 s, +0.5 stop
    {  5.000f,   10.0f},  // 10 s, +1 stop
    { 15.000f,   60.0f},  // 60 s, +2 stops
};

// Fuji: one row, in stops, for an exposure made through a colour filter that
// Fuji names. 8 minutes is "Not Recommended".
constexpr ReciprocityPoint kProvia100F[] = {
    {128.000f,  128.0f},  // none from 1/4000 to 128 s
    {190.488f,  240.0f},  // 4 minutes, +1/3 stop
};

// Rollei prints this table of times for Retro 80S and for Superpan 200.
constexpr ReciprocityPoint kRetro80S[] = {
    {  0.500f,    0.5f},
    {  1.000f,    2.0f},  // "1 - 2 sec": the longer
    {  2.000f,    4.0f},  // "3 - 4 sec": the longer
    {  4.000f,    8.0f},
    {  8.000f,   24.0f},
    { 15.000f,   60.0f},
    { 30.000f,  180.0f},
};

// Rollei: a table of times for each film.
constexpr ReciprocityPoint kRpx25[] = {
    {  1.000f,    1.0f},
    {  2.000f,    3.0f},
    { 10.000f,   20.0f},
    { 20.000f,   50.0f},
    { 50.000f,  180.0f},
};

constexpr ReciprocityPoint kRpx100[] = {
    {  1.000f,    1.0f},
    {  2.000f,    3.0f},
    {  5.000f,    8.0f},
    { 10.000f,   25.0f},
    { 20.000f,   75.0f},
    { 30.000f,  150.0f},
};

constexpr ReciprocityPoint kRpx400[] = {
    {  0.500f,    0.5f},
    {  1.000f,    2.0f},
    {  5.000f,   10.0f},
    { 10.000f,   30.0f},
    { 15.000f,   55.0f},
    { 20.000f,   80.0f},
};

// Kodak: for each "indicated" time, a lens opening "OR" an "adjusted" time, and
// "Change Aperture" where it gives no time.
constexpr ReciprocityPoint kTMax100[] = {
    {  0.100f,    0.1f},
    {  0.794f,    1.0f},  // 1 s, +1/3 stop, "Change Aperture"
    { 10.000f,   15.0f},
    {100.000f,  200.0f},
};

constexpr ReciprocityPoint kTMax400[] = {
    {  1.000f,    1.0f},
    {  7.937f,   10.0f},  // 10 s, +1/3 stop, "Change Aperture"
    {100.000f,  300.0f},
};

// Kodak prints this table for Tri-X 320 and for Tri-X 400. It is doubtful: it
// is Kodak's average for most of its black-and-white films, unchanged since
// the 1970s, and the one careful measurement found puts Tri-X 1.5 to 2 stops
// under it from 8 s on (docs/research/reciprocity-accuracy.md). The meter
// follows the maker all the same.
constexpr ReciprocityPoint kTriX[] = {
    {  0.100f,    0.1f},
    {  1.000f,    2.0f},
    { 10.000f,   50.0f},
    {100.000f, 1200.0f},
};

// Fuji: stops, for an exposure made through a colour filter that Fuji names
// for each time. The meter knows nothing of the filter. 64 s is "Not
// recommend[ed]".
constexpr ReciprocityPoint kVelvia50[] = {
    {  1.000f,    1.0f},  // none from 1/4000 to 1 s
    {  3.175f,    4.0f},  // 4 s, +1/3 stop
    {  5.657f,    8.0f},  // 8 s, +1/2 stop
    { 10.079f,   16.0f},  // 16 s, +2/3 stop
    { 16.000f,   32.0f},  // 32 s, +1 stop
};

constexpr ReciprocityPoint kVelvia100[] = {
    { 60.000f,   60.0f},  // none from 1/4000 s to 1 minute
    { 95.244f,  120.0f},  // 2 minutes, +1/3 stop
    {169.706f,  240.0f},  // 4 minutes, +1/2 stop
    {302.381f,  480.0f},  // 8 minutes, +2/3 stop
};

}  // namespace

// In alphabetical order, which is the order the knob goes through them: by the
// name shown, capitals ignored, numbers as numbers. A test says where a new
// film belongs. A film is known by its name (docs/adr/0005), so a name is not
// changed once it has shipped.
constexpr Film kBuiltInFilms[] = {
    {"Acros II",     100.0f, table(kAcrosII)     },  // Fuji: one step, in stops
    {"CHS 100 II",   100.0f, table(kChs100II)    },  // Adox
    {"Delta 100",    100.0f, formula(1.0f, 1.26f)},  // Ilford
    {"Delta 400",    400.0f, formula(1.0f, 1.41f)},  // Ilford
    {"Delta 3200",  3200.0f, formula(1.0f, 1.33f)},  // Ilford: named 3200; Ilford measures ISO 1000
    {"E100",         100.0f, noFigures(10.0f)    },  // Kodak: none past 10 s
    {"Ektar 100",    100.0f, noFigures(1.0f)     },  // Kodak: none past 1 s
    {"Fomapan 100",  100.0f, table(kFomapan100)  },  // Foma
    {"Fomapan 200",  200.0f, table(kFomapan200)  },  // Foma
    {"Fomapan 400",  400.0f, table(kFomapan400)  },  // Foma
    {"FP4+",         125.0f, formula(1.0f, 1.26f)},  // Ilford
    {"Gold 200",     200.0f, noFigures(1.0f)     },  // Kodak: none past 1 s
    {"HP5+",         400.0f, formula(1.0f, 1.31f)},  // Ilford
    {"Kentmere100",  100.0f, formula(1.0f, 1.26f)},  // Kentmere
    {"Kentmere200",  200.0f, formula(1.0f, 1.26f)},  // Kentmere: exponent in its data sheet only
    {"Kentmere400",  400.0f, formula(1.0f, 1.30f)},  // Kentmere
    {"Ortho+",        80.0f, formula(1.0f, 1.25f)},  // Ilford: 80 in daylight; 40 in tungsten light
    {"Pan F+",        50.0f, formula(1.0f, 1.33f)},  // Ilford
    {"Pancro 400",   400.0f, table(kPancro400)   },  // Bergger: a step, in stops
    {"Phoenix II",   200.0f, formula(1.0f, 1.31f)},  // Harman: exponent in its data sheet only
    {"Portra 160",   160.0f, noFigures(1.0f)     },  // Kodak: none past 1 s
    {"Portra 400",   400.0f, noFigures(1.0f)     },  // Kodak: none past 1 s
    {"Portra 800",   800.0f, noFigures(1.0f)     },  // Kodak: none past 1 s
    {"Provia 100F",  100.0f, table(kProvia100F)  },  // Fuji: one row, in stops
    {"Retro 80S",     80.0f, table(kRetro80S)    },  // Rollei
    {"Retropan320",  320.0f, table(kFomapan400)  },  // Foma: Fomapan 400's table
    {"RPX 25",        25.0f, table(kRpx25)       },  // Rollei
    {"RPX 100",      100.0f, table(kRpx100)      },  // Rollei
    {"RPX 400",      400.0f, table(kRpx400)      },  // Rollei
    {"SFX 200",      200.0f, formula(1.0f, 1.43f)},  // Ilford: exponent in its reciprocity document only
    {"Superpan200",  200.0f, table(kRetro80S)    },  // Rollei: Retro 80S's table
    {"T-Max 100",    100.0f, table(kTMax100)     },  // Kodak
    {"T-Max 400",    400.0f, table(kTMax400)     },  // Kodak
    {"Tri-X 320",    320.0f, table(kTriX)        },  // Kodak: Tri-X 400's table, and doubtful
    {"Tri-X 400",    400.0f, table(kTriX)        },  // Kodak: its average for most films, and doubtful
    {"Velvia 50",     50.0f, table(kVelvia50)    },  // Fuji: in stops
    {"Velvia 100",   100.0f, table(kVelvia100)   },  // Fuji: in stops
    {"XP2 Super",    400.0f, formula(1.0f, 1.31f)},  // Ilford
};

const int kBuiltInFilmCount = static_cast<int>(std::size(kBuiltInFilms));

namespace {
const char* const kCustomNames[kCustomFilmCount] = {"Custom 1", "Custom 2", "Custom 3", "Custom 4"};

const char* nameAt(int place) {
  return place < kBuiltInFilmCount ? kBuiltInFilms[place].name
                                   : kCustomNames[place - kBuiltInFilmCount];
}
}  // namespace

int filmCount() { return kBuiltInFilmCount + kCustomFilmCount; }

int placeInFilms(LoadedFilm film) { return film.place + 1; }

LoadedFilm turnFilm(LoadedFilm film, int clicks) {
  film.place = ((film.place + clicks) % filmCount() + filmCount()) % filmCount();
  return film;
}

int customSlot(LoadedFilm film) {
  return film.place >= kBuiltInFilmCount ? film.place - kBuiltInFilmCount : -1;
}

const Film& filmOf(LoadedFilm film, const Film* customFilms) {
  int slot = customSlot(film);
  return slot < 0 ? kBuiltInFilms[film.place] : customFilms[slot];
}

Film newCustomFilm(int slot) { return {kCustomNames[slot], 100.0f, formula(1.0f, 1.0f)}; }

void storeFilm(LoadedFilm film, char name[kFilmNameSize]) {
  std::strncpy(name, nameAt(film.place), kFilmNameSize);  // and fills the rest with zeros
}

bool filmNamed(const char* name, LoadedFilm& film) {
  // No further than the room a stored name has: a damaged one may have no end.
  for (int place = 0; place < filmCount(); place++) {
    if (std::strncmp(name, nameAt(place), kFilmNameSize) == 0) {
      film.place = place;
      return true;
    }
  }
  return false;
}
