// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

// A stand-in for Emscripten's header, so that the simulator's adapter,
// web/sim.cpp, builds with an ordinary compiler for its tests here. The
// adapter takes one thing from the real header: the word that keeps a
// function in the browser's build for the page to call. Here nothing is
// dropped, so the word stands for nothing.
#define EMSCRIPTEN_KEEPALIVE
