#!/bin/sh
# SPDX-License-Identifier: CERN-OHL-S-2.0

# Exports the case's four parts for printing, and a picture of how they go
# together. Needs OpenSCAD on the path, and python3 and ImageMagick for the
# picture's colours. The print files go in case/print/,
# which is not kept in the repo: they are only as right as the sizes in
# lightmeat.scad, and those are typical values until checked against real parts.
set -e
cd "$(dirname "$0")"
mkdir -p print
for part in tray lid tube foot; do
  openscad -o "print/$part.stl" --backend=manifold -D "part=\"$part\"" lightmeat.scad
done
# The picture is in the project's colours (docs/brand.md): each part a tone of
# the case's black, on the page's ground. OpenSCAD cannot be told a ground, so
# its plainest one is swapped for ours afterwards.
tone() { python3 ../tools/brand.py --tone "$1"; }
openscad -o ../docs/case.png --imgsize=1400,1000 --render=true --backend=manifold \
  --autocenter --viewall --camera=0,0,0,25,0,25,0 --colorscheme=Tomorrow -D 'part="assembly"' \
  -D "tray_colour=\"$(tone 0.15)\"" -D "lid_colour=\"$(tone 0.3)\"" \
  -D "tube_colour=\"$(tone 0)\"" -D "foot_colour=\"$(tone 0.42)\"" lightmeat.scad
magick ../docs/case.png -fill "$(python3 ../tools/brand.py --colour bone)" -opaque "#f8f8f8" ../docs/case.png
echo "wrote case/print/*.stl and docs/case.png"
