#!/bin/sh
# Builds the browser simulator into the folder given (default: _site).
# Needs Emscripten's emcc on the path, and the screen library fetched by
# PlatformIO: pio pkg install -e native
set -e
out="${1:-_site}"
cd "$(dirname "$0")/.."
root="$PWD"
u8g2="$root/.pio/libdeps/native/U8g2/src"
objects="$root/.pio/build/web"
mkdir -p "$out" "$objects"

# The screen library is C; the meter is C++.
(cd "$objects" && emcc -O2 -c "$u8g2"/clib/*.c)
em++ -std=gnu++17 -O2 \
  -Ilib/exposure -Ilib/films -Ilib/input -Ilib/meter -Ilib/screen_text -Ilib/display -I"$u8g2" \
  lib/exposure/*.cpp lib/films/*.cpp lib/input/*.cpp lib/meter/*.cpp lib/screen_text/*.cpp \
  lib/display/*.cpp \
  web/sim.cpp "$objects"/*.o \
  -sMODULARIZE=1 -sEXPORT_NAME=createSim -sEXPORTED_RUNTIME_METHODS=cwrap,HEAPU8 \
  -o "$out/sim.js"
cp web/index.html "$out/"
