#!/bin/sh
# SPDX-License-Identifier: CERN-OHL-S-2.0

# TRIAL. Makes the trial model's print files and pictures again, as
# ../build.sh does for the case itself. Needs OpenSCAD on the path, and
# ImageMagick for the pictures' ground. The print files go in print/ here,
# which is not kept in the repo; the pictures are, and docs/research/case-design.md
# shows them. Nothing here has been printed.
set -e
cd "$(dirname "$0")"
mkdir -p print
for part in tub deck cover tube foot knob_cap read_cap set_cap fit_test; do
  openscad -o "print/$part.stl" --backend=manifold -D "part=\"$part\"" deck.scad
done
# The pictures stand on the project's Bone (docs/brand.md), as docs/case.png
# does. The real build should take the colour from tools/brand.py; a trial
# need not.
picture() {
  openscad -o "$1" --imgsize=1400,1000 --render=true --backend=manifold \
    --autocenter --viewall --camera="$2" --colorscheme=Tomorrow -D "part=\"$3\"" deck.scad
  magick "$1" -fill "#f3efe7" -opaque "#f8f8f8" "$1"
}
picture deck-apart.png 0,0,0,66,0,32,0 assembly
picture deck-back.png 0,0,0,28,0,18,0 closed
picture deck-inside.png 0,0,0,152,0,160,0 inside
echo "wrote case/trials/print/*.stl and case/trials/deck-*.png"
