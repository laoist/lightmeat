#include "films.h"

#include <cstring>
#include <iterator>

// Each film's box speed and reciprocity correction, from its maker's own data
// sheet. Sources and the makers' figures are in docs/research/film-reciprocity.md.

// In alphabetical order, which is the order the knob goes through them: by the
// name shown, capitals ignored, numbers as numbers. A test says where a new
// film belongs. A film is known by its name (docs/adr/0005), so a name is not
// changed once it has shipped.
//
// How each maker publishes, and how closely the numbers follow:
// - Ilford publishes the exponent, for times over 1 s. These are exact. Harman
//   makes Ilford's films, and publishes Kentmere's and its own the same way.
// - Kodak publishes a table, fitted by tools/fit_films.py.
// - Foma publishes a three-point table it calls approximate, fitted by
//   tools/fit_films.py. The fits start correcting before Foma's stated 1/2 s.
// - Fuji publishes one step: nothing below 120 s, then +1/2 stop to 1000 s.
const Film kBuiltInFilms[] = {
    {"Acros II", 100.0f, {41.6f, 1.163f}},      // Fuji: within 1/4 stop of both sides of the step
    {"Delta 100", 100.0f, {1.0f, 1.26f}},       // Ilford
    {"Delta 400", 400.0f, {1.0f, 1.41f}},       // Ilford
    {"Delta 3200", 3200.0f, {1.0f, 1.33f}},     // Ilford: named 3200; Ilford measures ISO 1000
    {"Fomapan 100", 100.0f, {0.147f, 1.452f}},  // Foma: worst error 0.25 stop
    {"Fomapan 200", 200.0f, {0.046f, 1.389f}},  // Foma: worst error 0.15 stop
    {"Fomapan 400", 400.0f, {0.154f, 1.363f}},  // Foma: worst error 0.40 stop
    {"FP4+", 125.0f, {1.0f, 1.26f}},            // Ilford
    {"HP5+", 400.0f, {1.0f, 1.31f}},            // Ilford
    {"Kentmere100", 100.0f, {1.0f, 1.26f}},     // Kentmere
    {"Kentmere200", 200.0f, {1.0f, 1.26f}},     // Kentmere: exponent in its data sheet only
    {"Kentmere400", 400.0f, {1.0f, 1.30f}},     // Kentmere
    {"Ortho+", 80.0f, {1.0f, 1.25f}},           // Ilford: 80 in daylight; 40 in tungsten light
    {"Pan F+", 50.0f, {1.0f, 1.33f}},           // Ilford
    {"Phoenix II", 200.0f, {1.0f, 1.31f}},      // Harman: exponent in its data sheet only
    // Kodak gives no figures past 1 s ("make tests"), so this is uncorrected
    // and long exposures on it will be too short.
    {"Portra 400", 400.0f, {1.0f, 1.0f}},
    {"SFX 200", 200.0f, {1.0f, 1.43f}},       // Ilford: exponent in its reciprocity document only
    {"T-Max 100", 100.0f, {0.133f, 1.100f}},  // Kodak: worst error 0.04 stop
    {"T-Max 400", 400.0f, {5.42f, 1.377f}},   // Kodak: no error against its rows
    {"Tri-X 400", 400.0f, {0.164f, 1.389f}},  // Kodak: worst error 0.01 stop
    {"XP2 Super", 400.0f, {1.0f, 1.31f}},     // Ilford
};

const int kBuiltInFilmCount = static_cast<int>(std::size(kBuiltInFilms));

namespace {
const char* const kCustomNames[kCustomFilmCount] = {"Custom 1", "Custom 2", "Custom 3", "Custom 4"};

int filmCount() { return kBuiltInFilmCount + kCustomFilmCount; }

const char* nameAt(int place) {
  return place < kBuiltInFilmCount ? kBuiltInFilms[place].name
                                   : kCustomNames[place - kBuiltInFilmCount];
}
}  // namespace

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

Film newCustomFilm(int slot) { return {kCustomNames[slot], 100.0f, {1.0f, 1.0f}}; }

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
