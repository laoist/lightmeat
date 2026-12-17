# Trial models of the case

<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->

**These are trials, not the meter's case.** They belong to the investigation in [`docs/research/case-design.md`](../../docs/research/case-design.md), which says what they are for and what they showed. The case that builds is [`../lightmeat.scad`](../lightmeat.scad), and nothing here replaces it. Nothing here has been printed, and the bought parts' sizes are from makers' drawings, not from parts measured in the hand.

| File | What it is |
|---|---|
| [`deck.scad`](deck.scad) | One concept, "the deck", drawn far enough to judge: each bought part described once, the case worked out from those, and checks that stop the build with a sentence when something no longer fits |
| [`build.sh`](build.sh) | Makes the print files and the three pictures again. Needs OpenSCAD and ImageMagick, as `../build.sh` does |
| [`example.sh`](example.sh) | The worked example: one bought part's numbers changed, and what follows |
| `deck-apart.png`, `deck-back.png`, `deck-inside.png` | The pictures `build.sh` makes: pulled apart, the back face, and the inside from the front with the cover off |
| `print/` | The print files `build.sh` makes. Not kept in the repo |

The pale blue blocks in the pictures are the bought parts, drawn as plain boxes.

To try a different part, change its numbers under "1. THE BOUGHT PARTS" at the head of `deck.scad` and run `./build.sh`, or pass them on the command line as `example.sh` does.
