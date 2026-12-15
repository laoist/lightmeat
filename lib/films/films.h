#pragma once

#include "exposure.h"

// A film as the meter knows it (see GLOSSARY.md).
struct Film {
  const char* name;
  float boxSpeed;
  Reciprocity reciprocity;
};

extern const Film kBuiltInFilms[];
extern const int kBuiltInFilmCount;
