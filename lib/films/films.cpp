#include "films.h"

#include <iterator>

// Each film's box speed and reciprocity correction, from its maker's own data
// sheet. Sources and the makers' figures are in docs/research/film-reciprocity.md.

const Film kBuiltInFilms[] = {
    // Ilford publishes the exponent, for times over 1 s.
    {"HP5+", 400.0f, {1.0f, 1.31f}},
    {"FP4+", 125.0f, {1.0f, 1.26f}},
    {"Delta 100", 100.0f, {1.0f, 1.26f}},
    {"Delta 400", 400.0f, {1.0f, 1.41f}},
    {"Pan F+", 50.0f, {1.0f, 1.33f}},

    // Kodak publishes a table, fitted here by tools/fit_films.py. Worst error
    // against Kodak's rows: Tri-X 0.01 stop, T-Max 100 0.04 stop, T-Max 400 none.
    {"Tri-X 400", 400.0f, {0.164f, 1.389f}},
    {"T-Max 100", 100.0f, {0.133f, 1.100f}},
    {"T-Max 400", 400.0f, {5.42f, 1.377f}},
    // Kodak gives no figures past 1 s ("make tests"), so this is uncorrected
    // and long exposures on it will be too short.
    {"Portra 400", 400.0f, {1.0f, 1.0f}},

    // Foma publishes a three-point table it calls approximate, fitted here by
    // tools/fit_films.py. Worst error against Foma's rows: 0.25, 0.15 and 0.40
    // stop. The fits start correcting before Foma's stated 1/2 s.
    {"Fomapan 100", 100.0f, {0.147f, 1.452f}},
    {"Fomapan 200", 200.0f, {0.046f, 1.389f}},
    {"Fomapan 400", 400.0f, {0.154f, 1.363f}},

    // Fuji publishes one step: nothing below 120 s, then +1/2 stop to 1000 s.
    // Fitted by tools/fit_films.py to stay within 1/4 stop of both sides.
    {"Acros II", 100.0f, {41.6f, 1.163f}},
};

const int kBuiltInFilmCount = static_cast<int>(std::size(kBuiltInFilms));
