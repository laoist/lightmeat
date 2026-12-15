#!/bin/sh
# Builds the browser simulator into the folder given (default: _site).
# Needs Emscripten's em++ on the path.
set -e
out="${1:-_site}"
cd "$(dirname "$0")/.."
mkdir -p "$out"
em++ -std=gnu++17 -O2 \
  -Ilib/exposure -Ilib/films -Ilib/meter -Ilib/screen_text \
  lib/exposure/*.cpp lib/films/*.cpp lib/meter/*.cpp lib/screen_text/*.cpp web/sim.cpp \
  -sMODULARIZE=1 -sEXPORT_NAME=createSim -sEXPORTED_RUNTIME_METHODS=cwrap \
  -o "$out/sim.js"
cp web/index.html "$out/"
