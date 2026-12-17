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

### Working the meter in a test or a picture

A test that presses, turns and clicks its way round the meter does it through
the driver in [`test/driver.h`](test/driver.h), and so does
`tools/draw_screens.cpp`, which draws the guide's pictures. A test includes
`test/driver_unity.h`, and still names a header from `lib/` itself, since
PlatformIO finds a test's libraries from the headers its own file names. The
driver works a bare `Meter`, and a meter run on the fake parts as `RunDriver`
or `ChipDriver`, the same way:

- **Go to a row by its name, as the screen gives it.** `turnTo(meter,
  "Fastest")` turns the knob until the highlight is on that row of the
  settings, and fails, saying the name, if there is no such row. It does the
  same for a film in the list of films and for a custom film, and
  `load(meter, "Tri-X 400")` loads a film from the main screen. In a picture's
  steps in `tools/draw_screens.py` these are `"to Fastest"` and
  `"load Tri-X 400"`.
- **Do not count clicks to reach a row.** One test, in `test/test_meter/`,
  lists the rows of the settings in their order, from the spec. A row that is
  added or moved is put right there, in the spec, in the guide's pictures, and
  in the few tests beside it that spell out which rows show together on one
  screen. A turn is counted only where the count is what the test is about, as
  when a list joins at its ends or a click of the knob is a third of a stop,
  and its comment says so.
- **Do not pass a time in.** The driver keeps the clock. `holdFor(run,
  kUntouched, 59990)` leaves the meter alone for that long, a press or a turn
  takes the time it takes, and a test that is about a time says how long from
  what: the last touch, or the meter being powered up.
- **Name the controls.** `closed({&ControlStates::readingButton,
  &ControlStates::knobPush})` is those two pressed and every other at rest.
  The adapters in `src/main.cpp` and `web/sim.cpp` name each control as they
  fill its state in.

`tools/screenshots.py` is the exception: it works the simulator's page in a
real browser, as a person would.

### Adding a row to the settings

A row of the settings is written once, in
[`lib/meter/settings.cpp`](lib/meter/settings.cpp):

1. Write its functions, beside the other rows': its value as the screen shows
   it, what a click on it does and where the meter is then, and, if it opens,
   what a turn does while it is open. A row that flips on the click stays in
   the list. `opens`, `onlyShows` and `notTurned` are there for a row that
   needs nothing of its own.
2. Give it a line in the table of rows, `kSettingRows`, in its place in the
   list and in the table's columns. How long the list is, the order the knob
   goes through it and which rows show together all follow from the table: no
   count, list or `switch` anywhere else has to learn of the row.
3. Add its test to `test/test_meter/`, going to the row by its name, and see
   it fail first. A value that can be wider than those there are needs a test
   in `test/test_display/` that it fits.

Then put right what says the list in words: the spec, the glossary's entry for
the settings, the guide's table of rows, the test in `test/test_meter/` that
lists the rows in their order, and the few tests and pictures that show the
rows beside the new one. The tests and `tools/check.sh` say which.

What the row changes is the meter's and not the row's. A new value is a new
field of `Meter`, and if it is kept while the meter sleeps it joins the stored
block in `lib/meter/saved`, whose layout number then changes.

The same file holds where the meter is in its settings: the main screen, the
list, an open row, the list of films, the list of custom films, a custom
film's numbers or the diagnostics screen. The screen, the run and the tests
ask it (`where()`, `calibrating`, `secondsBeforeSleep`); none of them works it
out.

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
