# Contributing

Help is welcome, whether or not you write code. Useful things to do:

- **Try the [simulator](https://laoist.github.io/lightmeat/)** and say what is
  confusing or wrong. It runs the meter's own code, so what you find there is
  true of the real one.
- **Add a film** to the built-in list, from its maker's published figures. The
  steps are [below](#adding-a-film).
- **Build one** from the [build guide](docs/build.md) and report what did not
  fit, work or make sense. Nothing has run on the real parts yet, so this is
  the most valuable help of all.
- **Fix or improve** the firmware, the case or the docs.

## Before you start

For anything larger than a small fix, open an issue first, so that the idea can
be talked over before the work is done. What v1 will and will not do is in
[`docs/spec-v1.md`](docs/spec-v1.md), and the words the project uses are in
[`GLOSSARY.md`](GLOSSARY.md).

A security problem goes in a private report, not an issue: see
[`SECURITY.md`](SECURITY.md).

## Setting up

The meter's behaviour has no hardware in it, so it is built and tested on a
computer. Install
[PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html),
then:

```sh
tools/check.sh
```

That runs the tests (`pio test -e native`) and fails on a compiler warning in
the project's own code. It is the same check the workflows run.

`tools/check.sh --all` also builds the firmware for the board and, with
[Emscripten](https://emscripten.org/docs/getting_started/downloads.html)
installed, builds the simulator and checks it behaves.

To have the check run before every commit, turn on the hook once per clone:

```sh
git config core.hooksPath .githooks
```

Other tools:

- `web/build.sh` builds the simulator into `_site/`. It needs Emscripten,
  Python 3, and the screen library fetched by `pio pkg install -e native`.
- `tools/screenshots.py` saves pictures of the simulator page in a few states,
  to look at before changing the page or what the screen shows. How to set it
  up is at the top of the file. With `--docs` it also retakes the two pictures
  kept in the repo.
- [`docs/brand.md`](docs/brand.md) says how the project looks and sounds. Its
  colours are written once, in `web/index.html`, and every picture is drawn by
  a script that reads them from there.
- `python3 tools/draw_mark.py` prints the mark as the dots the meter shows in
  its switch-on picture, and fails if `lib/display/mark_dots.h` has others.
  With `--write` it writes that file.
- `python3 tools/draw_screens.py` draws the pictures of the screen in
  [`docs/using.md`](docs/using.md), the guide to using the meter. It runs the
  meter's own code and drawing, so run it again after a change to what the
  screen shows; `tools/check.sh` fails until the pictures and the guide's alt
  text match the code. It needs a C++ compiler and `tools/check.sh` to have
  run once, which fetches and builds the screen library.
- `python3 tools/fit_films.py` reproduces the fitted reciprocity numbers from
  the makers' tables in
  [`docs/research/film-reciprocity.md`](docs/research/film-reciprocity.md),
  and fails if the table in `lib/films/films.cpp` has other numbers.
- `case/build.sh` exports the case's parts for printing. It needs a development
  snapshot of [OpenSCAD](https://openscad.org/downloads.html#snapshots).

## How the code is laid out

Everything the meter does lives in `lib/`, where it runs on a computer and has
tests. `src/` only connects the real parts to it, and `web/` is the same code
compiled for the browser. Why is in
[ADR 0003](docs/adr/0003-one-codebase-for-board-tests-and-simulator.md) and
[ADR 0004](docs/adr/0004-the-meter-drives-its-parts-through-one-seam.md).

What a review looks for is in [`CODING_STANDARDS.md`](CODING_STANDARDS.md). It
is short. The two rules that matter most:

- New behaviour goes in `lib/`, with a test that was seen failing before the
  code was written.
- A change carries its own docs: the spec, the glossary, the ADRs and the
  README are checked against it before it is committed, and a change to the
  screen or the controls carries the guide to using the meter.

## Adding a film

Films join the built-in list by pull request:

1. Add the maker's published reciprocity figures, with a link to the source,
   to [`docs/research/film-reciprocity.md`](docs/research/film-reciprocity.md).
2. If the maker publishes a table of times and not an exponent, add its points
   to `tools/fit_films.py` and run it to get the threshold and exponent. It
   prints every fit, and then fails until the table in step 3 has its numbers.
3. Add the film to the table in `lib/films/films.cpp`, in its alphabetical
   place and in the table's columns, with a comment giving the source and how
   far the fit is from the maker's figures. If it is in the wrong place, a test
   says where it belongs.
4. Add the maker's times to a test in `test/test_films/` and run the tests.
   They also check that the film's name fits the screen and the meter's
   memory; "Fomapan 400", at 11 characters, is as long as a name can be.
5. The list of films shows how many films it has, so three things say the
   number and change with it: the count of built-in films in `README.md`, the
   places a test in `test/test_meter/` expects ("1/42" and the like), and the
   guide's picture of the list. Run `python3 tools/draw_screens.py` to draw
   the guide's pictures again, and put the alt text it asks for in
   `docs/using.md`. `tools/check.sh` fails until the test and the pictures
   are right.

Two things to know about a film's name:

- **It is how a meter remembers which film is loaded**, so it must be the only
  film of that name, and it is not changed once it has shipped. Why is in
  [ADR 0005](docs/adr/0005-a-stored-film-is-its-name.md).
- **A new meter starts with whichever film is first.** A film that sorts before
  "Acros II" changes what a new meter shows, and the tests and the simulator's
  check that show a new meter change with it.

Why films are a threshold and an exponent is in
[ADR 0001](docs/adr/0001-reciprocity-as-threshold-and-exponent.md).

No time to do it yourself? Open an issue with the film and a link to its
maker's figures.

## Pull requests

- One change to a pull request, with what it does and why.
- `tools/check.sh` passes. The same check runs on the pull request, with the
  firmware build and the simulator.
- Pull requests are squashed into one commit when they are merged, so the
  commits inside one do not need tidying.

By contributing you agree that your work is released under the project's
[licences](README.md#licence).
