// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "exposure.h"

// A film as the meter knows it (see GLOSSARY.md).
struct Film {
  const char* name;
  float boxSpeed;
  Reciprocity reciprocity;
};

// The films a meter can load: the built-in ones in alphabetical order, then
// the custom films, whose numbers are the user's and are kept by the meter.
// This module answers every question about that list. A film is known by its
// name (docs/adr/0005): its place in the list moves when a film is added, so
// nothing outside this module works anything out from a place or from how many
// films there are. The screen shows both, in the list of films.

extern const Film kBuiltInFilms[];
extern const int kBuiltInFilmCount;
const int kCustomFilmCount = 4;

// The film a camera has loaded. A new one is the first film in the list.
struct LoadedFilm {
  int place = 0;
  bool operator==(const LoadedFilm& other) const { return place == other.place; }
  bool operator!=(const LoadedFilm& other) const { return place != other.place; }
};

// The film `clicks` on from this one as the knob turns: through the built-in
// films, then the custom films, then round to the first again.
LoadedFilm turnFilm(LoadedFilm film, int clicks);

// How far through the list a film is, counted from 1, and how many films the
// list has. They are for showing where the knob is in the list, and for
// nothing else.
int placeInFilms(LoadedFilm film);
int filmCount();

// Which custom film this is, counted from 0, or -1 for a built-in film.
int customSlot(LoadedFilm film);

// The film itself. `customFilms` are the meter's own.
const Film& filmOf(LoadedFilm film, const Film* customFilms);

// A custom film as it starts: named, at ISO 100 with no correction.
Film newCustomFilm(int slot);

// A loaded film is kept in the stored block as its name, in this much room.
const int kFilmNameSize = 12;
void storeFilm(LoadedFilm film, char name[kFilmNameSize]);

// Finds the film of that name. Answers false, and leaves `film` alone, when
// this firmware knows no film of that name.
bool filmNamed(const char* name, LoadedFilm& film);
