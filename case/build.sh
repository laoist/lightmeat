#!/bin/sh
# Exports the case's four parts for printing, and a picture of how they go
# together. Needs OpenSCAD on the path. The print files go in case/print/,
# which is not kept in the repo: they are only as right as the sizes in
# lightmeat.scad, and those are typical values until checked against real parts.
set -e
cd "$(dirname "$0")"
mkdir -p print
for part in tray lid tube foot; do
  openscad -o "print/$part.stl" --backend=manifold -D "part=\"$part\"" lightmeat.scad
done
openscad -o ../docs/case.png --imgsize=1400,1000 --render=true --backend=manifold \
  --autocenter --viewall --camera=0,0,0,25,0,25,0 -D 'part="assembly"' lightmeat.scad
echo "wrote case/print/*.stl and docs/case.png"
