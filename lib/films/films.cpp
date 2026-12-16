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
// - Kodak publishes a table for each black-and-white film, fitted by
//   tools/fit_films.py. Tri-X 320 and Tri-X 400 have one table between them.
//   For its colour films it publishes no figures past 1 s, or past 10 s for
//   E100, and says "make tests". Those are uncorrected, so long exposures on
//   them will be too short.
// - Foma publishes a three-point table it calls approximate, fitted by
//   tools/fit_films.py. The fits start correcting before Foma's stated 1/2 s.
//   Retropan 320 soft has Fomapan 400's table.
// - Rollei and Adox publish a table of times and Bergger one of stops, fitted
//   by tools/fit_films.py. They end at 15 to 60 s. Retro 80S and Superpan 200
//   have one table between them. RPX 25, RPX 400, CHS 100 II and Pancro 400
//   start correcting before their makers do.
// - Fuji publishes one step for Acros II: nothing below 120 s, then +1/2 stop
//   to 1000 s. For its slide films it publishes stops, fitted by
//   tools/fit_films.py, for an exposure made through a colour filter it
//   names. The meter lengthens the time and knows nothing of the filter.
//   Velvia 100 starts correcting before Fuji's stated 1 minute.
//
// A worst error is against the maker's rows that carry a correction, as
// tools/fit_films.py prints it. The tool also prints how far each fit is from
// the maker where the maker says no correction is needed.
const Film kBuiltInFilms[] = {
    {"Acros II",     100.0f, { 41.600f, 1.163f}},  // Fuji: within 1/4 stop of both sides of the step
    {"CHS 100 II",   100.0f, {  0.573f, 1.344f}},  // Adox: worst error 0.04 stop
    {"Delta 100",    100.0f, {  1.000f, 1.260f}},  // Ilford
    {"Delta 400",    400.0f, {  1.000f, 1.410f}},  // Ilford
    {"Delta 3200",  3200.0f, {  1.000f, 1.330f}},  // Ilford: named 3200; Ilford measures ISO 1000
    {"E100",         100.0f, {  1.000f, 1.000f}},  // Kodak: uncorrected, so long exposures are too short
    {"Ektar 100",    100.0f, {  1.000f, 1.000f}},  // Kodak: uncorrected, so long exposures are too short
    {"Fomapan 100",  100.0f, {  0.147f, 1.452f}},  // Foma: worst error 0.25 stop
    {"Fomapan 200",  200.0f, {  0.046f, 1.389f}},  // Foma: worst error 0.15 stop
    {"Fomapan 400",  400.0f, {  0.154f, 1.363f}},  // Foma: worst error 0.40 stop
    {"FP4+",         125.0f, {  1.000f, 1.260f}},  // Ilford
    {"Gold 200",     200.0f, {  1.000f, 1.000f}},  // Kodak: uncorrected, so long exposures are too short
    {"HP5+",         400.0f, {  1.000f, 1.310f}},  // Ilford
    {"Kentmere100",  100.0f, {  1.000f, 1.260f}},  // Kentmere
    {"Kentmere200",  200.0f, {  1.000f, 1.260f}},  // Kentmere: exponent in its data sheet only
    {"Kentmere400",  400.0f, {  1.000f, 1.300f}},  // Kentmere
    {"Ortho+",        80.0f, {  1.000f, 1.250f}},  // Ilford: 80 in daylight; 40 in tungsten light
    {"Pan F+",        50.0f, {  1.000f, 1.330f}},  // Ilford
    {"Pancro 400",   400.0f, {  0.408f, 1.254f}},  // Bergger: worst error 0.17 stop
    {"Phoenix II",   200.0f, {  1.000f, 1.310f}},  // Harman: exponent in its data sheet only
    {"Portra 160",   160.0f, {  1.000f, 1.000f}},  // Kodak: uncorrected, so long exposures are too short
    {"Portra 400",   400.0f, {  1.000f, 1.000f}},  // Kodak: uncorrected, so long exposures are too short
    {"Portra 800",   800.0f, {  1.000f, 1.000f}},  // Kodak: uncorrected, so long exposures are too short
    {"Provia 100F",  100.0f, {128.000f, 1.368f}},  // Fuji: no error against its one row
    {"Retro 80S",     80.0f, {  0.967f, 1.512f}},  // Rollei: worst error 0.05 stop
    {"Retropan320",  320.0f, {  0.154f, 1.363f}},  // Foma: Fomapan 400's table; worst error 0.40 stop
    {"RPX 25",        25.0f, {  0.593f, 1.272f}},  // Rollei: worst error 0.11 stop
    {"RPX 100",      100.0f, {  1.180f, 1.445f}},  // Rollei: worst error 0.25 stop
    {"RPX 400",      400.0f, {  0.112f, 1.231f}},  // Rollei: worst error 0.27 stop
    {"SFX 200",      200.0f, {  1.000f, 1.430f}},  // Ilford: exponent in its reciprocity document only
    {"Superpan200",  200.0f, {  0.967f, 1.512f}},  // Rollei: Retro 80S's table; worst error 0.05 stop
    {"T-Max 100",    100.0f, {  0.133f, 1.100f}},  // Kodak: worst error 0.04 stop
    {"T-Max 400",    400.0f, {  5.420f, 1.377f}},  // Kodak: no error against its rows
    {"Tri-X 320",    320.0f, {  0.164f, 1.389f}},  // Kodak: Tri-X 400's table; worst error 0.02 stop
    {"Tri-X 400",    400.0f, {  0.164f, 1.389f}},  // Kodak: worst error 0.02 stop
    {"Velvia 50",     50.0f, {  1.680f, 1.222f}},  // Fuji: worst error 0.06 stop
    {"Velvia 100",   100.0f, { 30.000f, 1.167f}},  // Fuji: no error against its rows
    {"XP2 Super",    400.0f, {  1.000f, 1.310f}},  // Ilford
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
