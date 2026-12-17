#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later

# Builds the browser simulator into the folder given (default: _site).
# Needs Emscripten's emcc on the path, python3, and the screen library fetched
# by PlatformIO: pio pkg install -e native
set -e
out="${1:-_site}"
cd "$(dirname "$0")/.."
root="$PWD"
u8g2="$root/.pio/libdeps/native/U8g2/src"
objects="$root/.pio/build/web"
mkdir -p "$out" "$objects"

# The screen library is C; the meter is C++.
(cd "$objects" && emcc -O2 -c "$u8g2"/clib/*.c)
# Every folder under lib/ goes in, so a new one cannot be forgotten here.
includes=""
sources=""
for dir in lib/*/; do
  includes="$includes -I$dir"
  sources="$sources $dir*.cpp"
done
# The page's meter shows the commit the page was built from, or its version if
# that commit is a release.
commit="$(python3 tools/commit.py)"
# The linker also writes down every piece it placed and the library it took it from, and beside that
# goes which Emscripten this is. tools/notices.py simulator reads the two, and fails if the simulator
# holds a library THIRD-PARTY-NOTICES.md does not name. They stay with the objects, out of the folder
# the page is served from.
# shellcheck disable=SC2086  # the lists are meant to split into separate words
em++ -std=gnu++17 -O2 "-DLIGHTMEAT_COMMIT=\"$commit\"" $includes -I"$u8g2" $sources web/sim.cpp "$objects"/*.o \
  -sMODULARIZE=1 -sEXPORT_NAME=createSim -sEXPORTED_RUNTIME_METHODS=cwrap,HEAPU8 \
  "-Wl,--Map=$objects/sim.map" -o "$out/sim.js"
emcc -dumpversion > "$objects/emscripten-version.txt"
# Only the fonts the meter uses may be in sim.wasm. Every font the screen library has is compiled
# above, 14 MB of them, and the linker drops what nothing uses. Were they in, the file would hold fonts
# whose terms THIRD-PARTY-NOTICES.md does not give, and be seven times this limit.
if [ "$(wc -c < "$out/sim.wasm")" -gt 2097152 ]; then
  echo "build: sim.wasm is over 2 MB, so it holds fonts of the screen library's that the meter does not use"
  exit 1
fi
# The page, the driver it works the meter through, and the picture a shared
# link to it shows. web/smoke.js fails if the driver is not there.
cp web/index.html web/driver.js web/card.png "$out/"
# What the page is given out with, and its closing words link to: the licence, and the notices of what
# the simulator is built from. As .txt, which every browser shows.
cp LICENSE "$out/licence.txt"
cp THIRD-PARTY-NOTICES.md "$out/third-party-notices.txt"
