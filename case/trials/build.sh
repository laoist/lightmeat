#!/bin/sh
# SPDX-License-Identifier: CERN-OHL-S-2.0

# TRIALS. Draws each trial's pictures again, into its own folder, and says what
# size it comes to. Needs OpenSCAD on the path, and ImageMagick for the
# pictures' ground.
#
#   ./build.sh             every trial
#   ./build.sh landscape   the ones named
#   ./build.sh --print     also each trial's print files, into print/<trial>/,
#                          which is not kept in the repo. Nothing here has been
#                          printed.
#
# A trial is a folder holding a model of the same name, deck/deck.scad, which
# takes the bought parts from ../parts/parts.scad and draws the parts
# "assembly", "closed" and "inside". printed_parts, below, names the parts it
# prints, each of which the model turns the way up it prints.
set -e
cd "$(dirname "$0")"
print=""
trials=""
for asked in "$@"; do
  case "$asked" in
    --print) print=1 ;;
    *) trials="$trials $asked" ;;
  esac
done
if [ -z "$trials" ]; then
  for model in */*.scad; do trials="$trials $(dirname "$model")"; done
fi

printed_parts() {
  case "$1" in
    deck) echo "tub deck cover tube foot knob_cap read_cap set_cap fit_test" ;;
    landscape) echo "tub shelf table box knob_pad cover tube tube_45 foot knob_cap read_cap set_cap fit_test" ;;
  esac
}

# The pictures stand on the project's Bone (docs/brand.md), as docs/case.png
# does. The real build should take the colour from tools/brand.py; a trial
# need not.
picture() {
  # A picture that was not drawn stops the run, or the old one would be taken for it.
  if ! said=$(openscad -o "$1/$2.png" --imgsize=1400,1000 --render=true --backend=manifold \
    --autocenter --viewall --camera="$3" --colorscheme=Tomorrow -D "part=\"$4\"" "$1/$1.scad" 2>&1); then
    echo "$said" >&2
    echo "build: OpenSCAD did not draw $1/$2.png" >&2
    exit 1
  fi
  echo "$said" | grep -E "CASE CHECK|SIZE|is set by|LEAD|ISO 518" | sed -e 's/^ECHO: "//' -e 's/"$//' -e 's/^ERROR: .*failed: "//' || true
  magick "$1/$2.png" -fill "#f3efe7" -opaque "#f8f8f8" "$1/$2.png"
}
for trial in $trials; do
  echo "== $trial"
  picture "$trial" apart 0,0,0,66,0,32,0 assembly
  picture "$trial" back 0,0,0,28,0,18,0 closed > /dev/null
  picture "$trial" inside 0,0,0,152,0,160,0 inside > /dev/null
  # Those three show the bottom edge and the right side. The landscape has
  # things on its top edge, its left side and its front face, so it has three
  # more, each with the meter standing as it does on a camera.
  if [ "$trial" = landscape ]; then
    picture "$trial" top 0,0,0,300,340,0,0 closed > /dev/null
    picture "$trial" left 0,0,0,345,310,0,0 closed > /dev/null
    picture "$trial" front 0,0,0,345,140,0,0 closed > /dev/null
  fi
done
if [ -n "$print" ]; then
  for trial in $trials; do
    mkdir -p "print/$trial"
    for part in $(printed_parts "$trial"); do
      openscad -q -o "print/$trial/$part.stl" --backend=manifold -D "part=\"$part\"" "$trial/$trial.scad"
    done
    echo "wrote case/trials/print/$trial/*.stl"
  done
fi
