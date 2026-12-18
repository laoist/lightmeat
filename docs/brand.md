# How lightmeat looks and sounds

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

lightmeat is a serious, well-made tool with a silly name. The look is plain and has few parts. The joke is told once, in the mark, and nowhere else.

This is the direction called "Round bone", chosen on 2026-12-16 from three that were proposed.

## The mark

<img src="mark.svg" width="96" height="96" alt="The mark: a pink cut of meat with one straight edge along the top, a round bone in it and a line of fat.">

A cut of meat, with a round bone where the meter has its tube: the meter's front face is a slab with a ring in it, and so is this. It is [`mark.svg`](mark.svg), drawn by `python3 tools/brand.py`.

- **Once on a surface.** The page's heading and tab, the README's title, the picture a shared link shows. It is not a pattern, a bullet or a decoration.
- **At the size of a tab's icon** the bone is drawn larger and the line of fat is left out, so that it still reads.
- **In one colour**, where there is only one, the bone is cut out of the slab, and so is the line of fat.
- **On the meter's screen in one place**: the switch-on picture, which shows for a second when the meter is switched on ([`spec-v1.md`](spec-v1.md), "Screen and controls"). There it is in one colour, 44 dots by 37, above the name. It is on no other screen of the meter, so it is never inside a picture of the meter in use.
- **It is not licensed, and nor is the name.** They may be used to say where this work came from, and not as the name or the mark of anything else ([README](../README.md#licence)). A file that holds the mark is under its licence as a file, and says this under the line that states it: `mark.svg`, `tools/brand.py`, `tools/draw_mark.py`, `lib/display/mark_dots.h`, `web/index.html`, the guide's picture of the switch-on picture, and `case/trials/landscape/landscape.scad`, a trial of the case that sinks the mark in its front face. `web/card.png` and that trial's picture of its front face cannot hold words, so `REUSE.toml` says it.
- **The emoji pair, 💡🥩, is for plain text**, where a drawing cannot go, such as the repo's description. Every system draws emoji differently, so it is not the mark.

## Colours

| Name | Value | What it is for |
|---|---|---|
| Bone | `#f3efe7` | The page, the ground of every picture, the knob, the power switch's lever, and the bone in the mark |
| Case | `#1c1a1b` | The case, and all text |
| Soft | `#625c58` | Second-rank text: captions and notes |
| Pink | `#c2335c` | The mark, the reading button, links and the focus ring. Nothing else |
| Edge | `#d9d2c5` | Hairlines, text that sits on the case, the settings button, and the power switch's slot |
| White | `#ffffff` | The word on the reading button, and a plain button |

Two more belong to the real screen and are not part of the look: Glass, `#050505`, and Lit, `#f2f5f7`. The screen is white dots on black because the part is, and it is always drawn dot for dot.

**The colours are written once**, in the `:root` block of `web/index.html`. `tools/brand.py` reads them from there for every tool that draws a picture, and `tools/check.sh` fails if the page uses a colour that is not in that block, if this table disagrees with it, or if a pair is too faint to read: text needs 4.5 to 1 against its ground, and a shape 3 to 1.

Nothing gets a funny name. The accent is Pink, not Rare.

### Wires

In the wiring diagram red is power and black is ground, because that is how wiring is always drawn. The reading button's wire is Pink, as the reading button is everywhere else. The other wires only have to be told apart, and each is checked against the ground it runs over. Every part is drawn in Case, so that the wires are the only colour in the picture.

## Type

The reader's own system typeface, for text and headings, and their own monospaced one for pin names and code. No font files are shipped, so the page asks for nothing from the network. Headings are a little heavier than the text. There is no second size of heading where one will do.

## Voice

Plain, exact and short, in British spelling. The docs already sound this way; this only writes it down.

- The words for the meter's parts and what it does are the ones in [`GLOSSARY.md`](../GLOSSARY.md). Nothing a photographer reads on the meter, or needs to follow to build one, is renamed for effect.
- The name is never remarked on. It is funny once, without help.

The same sentence three ways:

| | |
|---|---|
| Too plain | The device enters sleep mode after 60 s of inactivity. |
| Right | Leave it alone for 60 seconds and it sleeps, as the real one will. |
| Too much | Leave it to rest for 60 seconds and it nods off, like any good cut. |

## Pictures

Every picture of the meter is drawn by a script from the project's own code and colours, so a change of look is a change of numbers.

| Picture | Made by |
|---|---|
| [`mark.svg`](mark.svg) | `python3 tools/brand.py` |
| [`wiring.svg`](wiring.svg) | `python3 tools/draw_wiring.py` |
| [`simulator.png`](simulator.png), and `web/card.png`, the picture a shared link shows | `tools/screenshots.py _site --docs`, after `web/build.sh _site` |
| [`case.png`](case.png) | `case/build.sh` |
| The pictures in [`screens/`](screens), the screen with its pieces labelled, for [`using.md`](using.md) | `python3 tools/draw_screens.py`, after `tools/check.sh` |

Each stands on Bone, so that it sits the same on a light page and a dark one. Each has alt text that says what it shows.

The mark's dots for the switch-on picture are drawn the same way. `python3 tools/draw_mark.py --write` makes `lib/display/mark_dots.h` from the shapes in `tools/brand.py`, the ones `mark.svg` is drawn from; without `--write` it prints the dots, and `tools/check.sh` fails if the file has others.

The pictures in `screens/` are the meter's own dots, as its code draws them for a meter that has been switched on, turned and read, with labels in Case and Soft round them. `tools/check.sh` fails if one is not what the code draws now, if a label points at a piece of the screen that says nothing, or if `using.md` shows a picture without its labels as alt text.

`web/card.png` is also the repo's social preview. GitHub only lets the repo's owner set that, in the repo's settings.

## Decided for later

- **The colour of the real reading button** is left for later, with the design of the case.
- **The meter drawn on the simulator's page** will take the case's shape in the end, with the screen beside the controls. The case's shape is expected to change first, so the drawing stays as it is for now.
