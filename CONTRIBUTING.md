# Contributing

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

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
the project's own code, which it compiles afresh each time so that no warning
is missed. The workflows run the same script. A Mac builds the
tests with clang and GitHub builds them with GCC, which warns of other things,
so where Homebrew's GCC is installed the check compiles `lib/` with that too.

`tools/check.sh --sanitized` also runs the tests again, built with the
compiler's address and undefined-behaviour sanitizers
(`pio test -e sanitized`). This is how the Tests workflow runs it: see
[The tests under the sanitizers](#the-tests-under-the-sanitizers).

`tools/check.sh --all` does that too, builds the firmware for the board and,
with [Emscripten](https://emscripten.org/docs/getting_started/downloads.html)
installed, builds the simulator, checks that the notices name every library
it links, and checks it behaves.

`tools/land.sh` is for whoever may push to `main`: it runs `--all`, pushes,
waits for the workflows GitHub starts for the commit and prints how each
ended. Every one that starts on a push has to be seen to pass. Given commits,
it puts each on `main` first, in the order given.

To have the check run before every commit, and a commit refused whose title
is not in [the form](#a-commits-title), turn on the hooks once per clone:

```sh
git config core.hooksPath .githooks
```

Other tools:

- `tools/licences.py` checks that every file states its licence, and that it
  is the one its place takes: see [Licences](#licences). `tools/check.sh` runs
  it.
- `tools/workflows.py` checks that the workflows are safe against a pull
  request from outside: what it looks for is at the top of the file, and
  `tools/check.sh` runs it.
- `tools/notices.py` checks that
  [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md), the list of other
  people's work in the built firmware and the simulator, is still about what
  they are built from: see [Raising a version](#raising-a-version).
  `tools/check.sh` runs it.
- `web/build.sh` builds the simulator into `_site/`. It needs Emscripten,
  Python 3, and the screen library fetched by `pio pkg install -e native`.
  The linker's list of what it placed, which `tools/notices.py simulator`
  reads, is left in `.pio/build/web/` and not in the page's folder.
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
- `python3 tools/films.py` has the makers' tables of reciprocity figures in
  [`docs/research/film-reciprocity.md`](docs/research/film-reciprocity.md)
  as each maker prints them, prints each film's points from them, and fails
  if a film's table in `lib/films/films.cpp` has others. Nothing is fitted.
  It also makes the guide's table of what each film's maker gives, a row for
  each built-in film in `lib/films/films.cpp`, and fails unless
  [`docs/using.md`](docs/using.md) has those rows and no others.
  `python3 tools/films.py test` is its own test of that.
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
- **Make a part fail through the fake.** What the meter does when a part
  refuses is behaviour, and is tested like any other: the fake parts can be
  told to fail. They are in
  [`lib/meter/fake_parts.h`](lib/meter/fake_parts.h). `parts.storesToFail = 1` is a memory that fails once,
  `kEveryStore` one that never stores again, and `parts.onlyFailing` names
  the one block that fails. `parts.countsSilent` is a sensor that takes its
  sensitivity and does not answer a read. `parts.controlsArm`, `timerArms` and
  `switchArms`, made false, are a chip that will not arm that way of waking;
  `ChipDriver` then wakes the meter only by what was armed, and restarts it
  if it asks to be restarted. `parts.answersForEveryWay` is a chip that
  answers "armed" for a way it was not asked to arm. `parts.sensorDeaf` is a
  sensor that takes nothing it is sent, its shut-down before a sleep among
  them. The board's adapter only reports what each
  part answered, so that everything that follows from an answer is in `lib/`
  and can be tested so.

The simulator's page has a driver of its own,
[`web/driver.js`](web/driver.js), and the same rules hold for it. The page
works the meter through it, and so do the page's check, `web/smoke.js`, and
`tools/screenshots.py`, which takes the page's pictures:

- **What the page tells the meter is written there once**: what a look at the
  controls passes on and in what order, how long a press lasts, and how often
  the controls are looked at. The page, the check and the tool do not call the
  built simulator themselves.
- **Go to a row by its name.** `meter.turnTo("Fastest")` turns the knob until
  the screen's words say the highlight is on that row, and fails, saying the
  name, if the list has no such row. `meter.turnTo("Diagnostics", -1)` goes
  back through the list, to the same row. A turn is counted only where the
  count is what is meant, as six clicks from f/8 to f/16, and a comment says
  so.
- **The check keeps the driver's own clock.** `meter.wait(900)` leaves the
  meter alone for that long. Nothing moves the time on but a look of the
  driver's: those `wait` takes, and the ones `turnTo` and `pickScene` take for
  themselves, 10 ms each. The page's clock is the browser's.
- **The page is given the screen's words only when they are new ones.** A
  screen reader says a line each time it is given it, and the screen can
  change with its words as they were, as when the battery mark and the rated
  ISO change places.
- **What the page's own controls mean is the driver's too.** `pressKey` says
  which keys the meter has, and which are left to a slider, a button or a link
  that has the focus. `light` says which the light is when the page has it both
  flooded and unsteady. The driver holds the power switch, and tells the page
  each time it moves. The page passes its events on and draws, and decides
  none of it, since no check runs the page's own script.
- **Make a part fail through the page's parts.** `meter.noSensor(true)`
  takes the sensor away and `meter.noStoring(true)` has the memory refuse to
  store. `meter.unsteady(true)` is no failed part: it makes the light one that
  never holds steady. `false` puts each right. The page's parts are the
  fake parts the tests run the meter on, and `web/sim.cpp` only sets them, so
  they answer as they do in a test, and nothing in `lib/` knows that it is in
  a simulator. A fault the fake parts have already is given to the page in a
  line there. A new one is made in the fake parts, in what a part answers,
  and never as a rule in the page.
- **A meter that stops is left stopped.** The fake parts say when the meter
  uses a part as a real one never is, as when it stores after it was sent to
  sleep. A test fails on that. The built simulator stops its program and says
  why where a browser shows a page's errors, the look that met it throws, and
  the page's driver does not look again: the screen stays as it was.
- **A scene with a name is the driver's.** `meter.scenes` lists them, each
  with its light, and `meter.pickScene("A landscape at dusk")` sets the meter
  up for one and presses the reading button. The table of them in
  `web/driver.js` names the published row each light is from, and a scene
  that is added or changed names its own there. A scene sets its camera with
  the meter's own controls, from a new meter: the driver switches the meter
  off, has the page's memory forget, and switches it on. So nothing the meter
  was set to can change what a scene shows, and all of it is gone. What the
  page set in its parts stays, and does show: a sensor that is gone still
  says "no sensor". On a page a scene is set at once: the driver puts the
  meter's clock ahead of the browser's by the time its presses take.

`tools/screenshots.py` works the page in a real browser, as a person would,
with its buttons. Only its turns to a row go through the page's driver.
`web/driver.test.js` is the driver's own test, on a made-up meter, and
`tools/check.sh` runs it where node is installed.

The simulator's adapter, `web/sim.cpp`, has tests of its own, in
[`test/test_sim/`](test/test_sim). They run with the rest, on any computer,
with Emscripten or without: the adapter is built there with a stand-in for
Emscripten's header, which is beside the tests. They test what the adapter
does that nothing else does: it sets the fake parts as the page asks, starts
the meter's clock at the first look, passes each control on as itself, says
whether the screen changed, and gives the screen as dots and as words. What
the page can ask of the parts is a scene, a battery, a sensor that is gone, a
light that never holds steady, a memory that will not store and one that
forgets what it held, and each is seen to reach the meter. They call the adapter's nine functions themselves, since those are
what they test, and nothing inside it; they hold, press and turn through the
driver in `test/driver.h`, as every suite does. One meter serves the whole
suite, as one serves a page, so those tests run in the order they are written
in. A test there works the meter only as far as it takes to see the adapter's
part. What the meter does with a control belongs in the suites for `lib/`,
and that the browser's build behaves is for `web/smoke.js`.

### The tests under the sanitizers

The tests are run twice: built plainly, and built again with the compiler's
address and undefined-behaviour sanitizers, which is the `sanitized`
environment in `platformio.ini`. Built so, a test's program stops at a read or
a write outside what is its own, and at much of what the language leaves
undefined, such as a sum too big for its type. The run fails there, and the
sanitizer's report says what it was, in which file and on which line. They do
not find everything: a value read before it was set is not looked for.

```sh
tools/check.sh --sanitized   # the check, and then the tests again under the sanitizers
pio test -e sanitized -v     # those tests alone; without -v the report is not shown
```

- **The second run is not in place of the first.** The plain build is the one
  the firmware is nearest to, and the one whose compiler warnings count.
- **A report is a failure**, and is fixed. The suite it is in shows as
  errored, and PlatformIO says the program "received signal" `SIGABRT` or
  `SIGHUP`: it reads the number a stopped program ends with as a signal's.
  The sanitizer's own lines, above that, say what happened.
- **Nothing is silenced in the project's own code.** A report from inside a
  library the project did not write, U8g2 or Unity, may be silenced for that
  one thing alone, with what was reported, where, and why written beside the
  line that silences it. None is today.
- **What is reported depends on the computer.** GitHub's runner is Linux with
  GCC. There memory that is never given back fails the run, and so does
  handing `memcpy` or one of its like an empty pointer, even to copy nothing.
  A Mac reports neither: its compiler does not look for the first, and its
  headers do not mark those pointers. So tests that are clean on a Mac can
  still fail on the pull request.
- **Only the tests are built so.** The firmware and the simulator are built
  as they were.

### The sweeps

Most tests take a chosen case: a maker's row, a film's step, a reading at a
named light. The sweeps, in [`test/test_sweep/`](test/test_sweep), test what
must hold everywhere instead, since a fault between the chosen cases is a
wrong exposure at some light nobody picked. A film's corrected time is never
shorter than its metered time, more light never gives a longer time, a click
on and a click back returns to the same marking, more counts from the sensor
are never less light, no full sensor and nothing past 100 000 lux is ever
read as a light, and whatever bytes the board's memory hands back, the meter
that wakes is one its controls could have made, with no reading and with a
calibration that is a figure of its scale or with none. Each goes through the
whole range the meter can meet, in order and never by chance, so that a
failure is the same on every run and names the value that failed: the film,
the time, the counts, the byte.

- **Nothing is named that the code can list.** Every built-in film is swept
  as `lib/films` has it, and a scale's markings are found by clicking along
  it, so a new film or a new marking is swept without a line being added. A
  new scale is a list of its markings in `sweep.h` there and a row of the
  table in `scales.cpp`: the compiler warns of a scale that a number can be
  put on and that is not swept, and the check refuses a warning. A new value
  that is kept while the meter sleeps is a line of what `saved.cpp` holds a
  woken meter to.
- **Chance has a place of its own.** What the controls do one after another
  has no range to go through in order, so
  [`test/test_random/`](test/test_random) works the meter at random: the
  camera's rules hold wherever that goes, clicks that gathered do what single
  ones do, and a meter whose parts failed and mended works again. Each walk
  begins from a fixed number, so it is the same on every run and every
  computer, and a failure names the number and the step. Whole photographs,
  from the light to the words on the screen, are in
  [`test/test_scenarios/`](test/test_scenarios), each worked by hand.
- **A sweep that fails has found something, and is not loosened to pass.**
  Find the least case that fails, and work out which is wrong, the code or
  the property as it is worded: the spec and the ADRs say what is meant.
  Either way the change says so, with that case, for the finding to be
  decided. A property that was worded wrongly is restated as what is true,
  with the case and the reason in its comment, as a float's last digit is
  allowed for in a film's correction. A fault in the code is fixed, or its
  test stays in, marked as ignored with the finding in its message, until
  it is.
- **A new sweep is seen to fail**, as any test is: put a fault into the sum
  it guards, in a scratch copy, and see the sweep name it.

They are one suite, with a file for each part of the meter they sweep, so
that they are built once. They take about two seconds.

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

What the row changes is the meter's and not the row's. A new value of the
meter's own is a new field of `Meter`, and if it is kept while the meter sleeps
it joins the settings' block: a field of `Saved` in `lib/meter/saved.h`, a
line each way in `settingsOf` and `restoreSettings` in `lib/meter/saved.cpp`,
and a new layout number. Nothing else in `lib/` has to learn of it:
`SavedMeter`, in the same files, is everything about storing the meter, and the
run only tells it when. What the value may be when the meter wakes is a line of
[the sweep](#the-sweeps) of what is stored. The tests of `SavedMeter` are in
`test/test_saved/`, on the fake parts' memory, and
[`test/stored.h`](test/stored.h) has what they share with the sweep, the
tests' copy of the blocks' checks among it. The calibration is the one stored
value that is not in that block: it has a block of its own, so that no change
of layout loses it
([ADR 0009](docs/adr/0009-calibration-is-stored-apart-and-the-settings-stay-one-block.md)).
A value that is not kept is a field of `Meter` and nothing more.

The calibration and its lock are not two such fields but one type,
`Calibration`, in [`lib/meter/calibration.h`](lib/meter/calibration.h), and
nothing outside it can write either: their rules are there, and their tests
are in `test/test_calibration/`. The lock is not kept, so a meter starts with
it on, and the settings put it back on where they are left for the main
screen.

A new value of a camera's is not a field of `Meter`: it goes in the
camera, [as below](#a-cameras-rules-and-adding-a-value-to-a-camera), and the
row calls the camera's operation.

The same file holds where the meter is in its settings: the main screen, the
list, an open row, the list of films, the list of custom films, a custom
film's numbers or the diagnostics screen. The screen, the run and the tests
ask it (`where()`, `calibrating`, `secondsBeforeSleep`); none of them works it
out. What the diagnostics screen is, once the meter is there, is not in that
file: it is [below](#the-diagnostics-screen-and-showing-a-part-on-it).

### A camera's rules, and adding a value to a camera

A camera as the meter keeps it, with the film loaded in it and its lock, is
one class, `CameraSlot`, in [`lib/meter/camera.h`](lib/meter/camera.h). The
plain `Camera` in `lib/exposure` is only what the exposure sums read of it.
Nothing outside the class can write a camera's values. The knob on the main
screen, the rows of the settings and the stored block each change a camera
through one of its operations, and every operation leaves the camera as its
four rules have it:

1. Its set time is never faster than its fastest speed. One function chooses a
   camera's time, `chooseTime`, and one writes its fastest speed,
   `setFastest`, and the rule is those two. The time that was chosen is kept
   and stored, and the set time is worked out from it.
2. Its rated ISO starts at the box speed of the film that is loaded, and goes
   back there when a different film is loaded. When a custom film's box speed
   is changed it goes along, if it was the box speed as the changing began.
   One function takes a rated ISO from a film, `rateAtBoxSpeed`.
3. While it is locked its set value is left alone: `turnSetValue` and
   `swapSet` do nothing. Where the knob may be on the main screen follows from
   the lock, and is one function in `lib/meter/meter.cpp`, `knobMayBeOn`.
4. A result becomes its set value only through `swapSet`, which is handed the
   result or none. Whether the meter has one to hand over is `heldLux`, in
   `lib/meter/meter.cpp`: the last reading was a light the meter stands
   behind. `currentExposure` gives no result without it, and the screen asks
   the same. [What became of a reading](#what-became-of-a-reading) is below.

So a rule is changed in one place. A new way to change a camera is a new
operation of the class, and it keeps a rule by writing the value through the
function that has the rule in it, and never the value itself.

To give a camera a new value:

1. Add it to `CameraSlot` as a private member, with what a new camera has for
   it and a way to read it. If the exposure sums read it, it is a field of the
   plain `Camera` instead, which `values()` hands out.
2. Write the operation that changes it. If its rule ties it to another value,
   the rule goes in the one function that writes that value, so that every
   operation keeps it without being told: a slowest speed that the set time
   may not pass would be one more line of `setTime`.
3. Put it on its scale in `restored`, which is handed what was stored and
   trusts none of it. A value that is not in the plain `Camera` is handed to
   `restored` as one more parameter, as the lock and the film are.
4. Add its tests to `test/test_camera/`, at the camera's own interface, and
   see them fail first.
5. If it is kept while the meter sleeps, it is a field of `SavedCamera` in
   `lib/meter/saved.h` and a line each way in `settingsOf` and
   `restoreSettings` in `lib/meter/saved.cpp`, and the layout number changes.
   What it may be when the meter wakes is a line of [the sweep](#the-sweeps) of
   what is stored.
6. If the user changes it in the settings, it has a row, as above, which calls
   the operation.

### What became of a reading

A reading ends in one of five ways, and one type says which: `Reading`, in
[`lib/sensor/sensor.h`](lib/sensor/sensor.h), beside the rule that gives it.
It is a light the meter stands behind, too dark, too bright, unsteady, or no
answer from the sensor, and only the first has a lux. The rule,
`SensorReading`, gives the first four. The run gives the fifth, since only it
knows that the sensor did not answer.

- **Everything downstream is handed the type and asks it.** The run hands it
  to the meter (`takeReading`) and to the diagnostics screen (`seeLight`).
  The meter keeps it as `meter.reading`, which is none until a reading has
  been taken in this waking: it is not stored, so every run starts with none
  ([ADR 0011](docs/adr/0011-a-result-is-only-from-a-reading-taken-in-this-waking.md)).
  `heldLux` is the one place that says whether there is a held reading: the
  EV and the result both ask it. `noLightWords`,
  in `lib/meter/screen`, is the one place the other four are put into words.
- **Nothing that is handed one works it out again from a lux figure.** A lux
  of zero does not mean "no reading", and a small one does not mean "too
  dark": the type says. `tooDark`, the floor, is asked inside `lib/sensor`,
  by the rule and by `Reading::light`. `test/test_readings` asks it too, of
  `SensorReading::lux`, which is kept for that test.
- **A light is made in one place**, `Reading::light`: the rule's own goes
  through it, and so does a test's. It gives none where no reading could have
  given that light: under the floor, or past the 100 000 lux that the sensor
  maker's correction for bright light is fitted for.
- **A sixth way a reading can end** is a new `Kind`. The compiler then names
  each `switch` that has to say what it does with it: the words, the
  diagnostics screen's top line, and the sweep of the rule in
  `test/test_sweep/sensor.cpp`. The tests' lists of the five by name, there
  and in `test/test_sensor`, are put right by hand.
- **Where a reading begins or stops being a light moves a calibrated meter's
  range, and is said in the commit**: see [A change that moves a
  reading](#a-change-that-moves-a-reading).

### The diagnostics screen, and showing a part on it

The diagnostics screen is one class, `Diagnostics`, in
[`lib/meter/diagnostics.h`](lib/meter/diagnostics.h): what it has been told of
the parts, its three pages and their words, what a turn and a click of the knob
do while it shows, when its next reading of the light is due, and how the
sensor is read for it. The meter has one, `meter.diagnostics`, and nothing of
it is stored. Three other modules touch it, each in one way:

- **The run feeds it** (`lib/meter/run.cpp`): what woke the meter, the
  controls at each look, each of its own readings of the light, and how each
  store of the meter went. The run
  asks it when the next reading is due, whether the sensor is to be held at a
  sensitivity for it, and whether the white channel's counts are wanted.
- **The settings open it and hand it the knob** (`lib/meter/settings.cpp`). It
  is a level of the settings, `Where::Diagnostics`, which the settings button
  leaves.
- **The screen asks it for its text** (`lib/meter/screen.cpp`), in one line,
  and hands it the meter's calibration, the settings' row of that calibration
  (`calibrationRow`), which is its battery page's second line word for word,
  and what the meter knows of its battery.

Two rules about it are kept where they are carried out, and not in the class.
That the reading button takes no reading while it shows is in the run, which
is what takes one. That the meter waits longer there before it sleeps is
`secondsBeforeSleep`, in the settings.

A held sensitivity cannot reach a reading the meter gives a result from: that
reading is begun in one place, `beginReading` in `lib/meter/run.cpp`, always
by the rule, and only the diagnostics screen's own readings ask the class how
the sensor is to be read.

To show one more part on it:

1. If the part does not cross the seam yet, give `Parts` a call for it in
   `lib/meter/run.h`, and carry it out in the two things that supply
   `Parts`: the board (`src/main.cpp`) and the fake parts
   (`lib/meter/fake_parts.h`), which the tests and the simulator's page
   share. The stand-in chip passes it on
   (`lib/meter/chip.h`).
   What the controls report crosses already, in `ControlStates`, and needs
   none of this.
2. Give `Diagnostics` a member for what was seen of it, and a function for
   the run to tell it through, beside `seeControls` and `seeLight`.
3. Put its words on one of the screen's three pages: `controlsPage`,
   `sensorPage` or `batteryPage`, in `lib/meter/diagnostics.cpp`. A line holds
   17 characters of the small text. The first two pages are full, and the
   battery's has one line to spare.
4. Have the run feed it, in `lib/meter/run.cpp`: one line, where the controls
   are fed or where a reading comes in.
5. Add its tests to `test/test_diagnostics/`, at the class's own interface,
   and see them fail first. Add one to `test/test_run/` that the run feeds it
   from the parts, and its longest words to the test in `test/test_display/`
   that draws its page.

`Meter`, the settings and the screen code do not learn of the part. A made-up
battery voltage was shown this way as a trial: nine places in eight files,
five of them the seam, the three things that then supplied `Parts` and the
stand-in chip. The page has since given up parts of its own for the fake
parts, so a part new to the seam now costs four: the seam, the board, the
fake parts and the stand-in chip.

The real battery is the one part that is not shown this way. Whether the
battery is low is not only the diagnostics screen's to show: the meter itself
has to know it, for the main screen. So it is the meter's own, the `battery`
of a `Meter`, in [`lib/meter/battery.h`](lib/meter/battery.h), where the rule
for "low" is, with the sums that make the battery's voltage of what its pin
reads. The run samples the pin through `Parts` and tells the meter, and the
diagnostics screen is handed the battery with its text and keeps nothing of
it. The fake's battery is `batteryMillivolts`, and `batteryMissed` has its pin
miss a sample. The simulator's page sets the voltage through the page's
driver: `battery(3.42)`, in volts, and `noBattery()` for a meter built without
the parts that read it.

The main screen says that the battery is low with the battery mark, which
takes turns with the rated ISO. Three modules each have one part of that.
`lib/meter/screen` says whether the battery mark may show, given whose turn it
is, and what a low battery is in words. `lib/meter/showing` keeps the turns by
the clock: every screen the meter shows goes through it, which is where a
round starts, and showing a screen for the battery mark is no touch.
`lib/display` draws the battery mark in the top right piece's place. In a
picture's steps in `tools/draw_screens.py`, `"battery mark"` leaves the meter
alone until the battery mark shows.

"Store failed" is made the same way, and has the same turns: `storeFailed` and
`storeFailedShows` are to it what `batteryLow` and `batteryMark` are to a low
battery. It stands in the top left piece's place, and `"store failed"` is a
picture's step that waits for it.

Then put right what says the screen in words: the spec, the glossary, the
guide and its picture, and the build guide's table of what the screen should
show.

### When the screen is shown again

Nothing that changes the meter shows the screen. `Showing`, in
[`lib/meter/showing.h`](lib/meter/showing.h), keeps the screen it last showed,
and at the end of a look where the meter may have changed it compares that with
the meter as it now is: what differs is shown. The run says which looks those
are, in one line at the end of `Run::step`: one that read the battery, one that
stored the meter, and every one on the diagnostics screen. So a row or a mark
that is new on the screen, for something the meter has already, needs nothing
said about when to show it. A part that changes the main screen by itself has
to be named in that line, or its change waits for the battery's next read, up
to a second. Comparing at every look would need no such line, but works out the
exposure each time for nothing: `test/test_idle/` counts how often an idle
meter does. The run also tells it what a comparison cannot find: that a control
was used or a reading is over, which begin the four seconds of a warning's
round again even if nothing on the screen changed, that a reading is being
taken, that the meter was switched on, and that it is to go dark. Its tests are
in `test/test_showing/`, on a meter and a screen alone. That a thing which
happens to the meter reaches the screen is tested in `test/test_run/`.

## Adding a film

Films join the built-in list by pull request:

1. Add the maker's published reciprocity figures, as the maker prints them
   and with a link to the source, to
   [`docs/research/film-reciprocity.md`](docs/research/film-reciprocity.md).
   Say there how they were read wherever that is a choice: stops, a range of
   times, two rows that disagree, a step. The rules for each are in
   [ADR 0007](docs/adr/0007-a-film-holds-its-makers-figures-as-points.md),
   and where a figure is in doubt on negative film the longer time is taken.
2. How the film goes into `lib/films/films.cpp` depends on what its maker
   publishes:
   - **An exponent**, as Ilford does: `formula(threshold, exponent)`, with
     the maker's two numbers.
   - **A table**: add its rows to `tools/films.py`, as the maker prints them,
     with the longest time the maker says needs no correction. Run it. It
     prints the film's points, and then fails until `lib/films/films.cpp`
     has them: type them in as a table of their own, in the columns of the
     tables there, and give the film `table(...)` of it. Nothing is fitted:
     every row the maker publishes is a point.
   - **No figures**, only how far no correction is needed: `noFigures(...)`
     of that time. The film is not corrected, and past that time the screen
     shows the shortfall mark, "+?".
3. Add the film's row to the table of films there, in its alphabetical place
   and in the table's columns, with a comment naming its maker. If it is in
   the wrong place, a test says where it belongs.
4. Add the maker's figures to the tests in `test/test_films/`, from the
   maker's sheet and not from the tool or the table: every row it publishes,
   the longest time it says needs no correction, and the film's row in the
   list of where each film's figures start and end. Run the tests. They also
   check that the film's name fits the screen and the meter's memory;
   "Fomapan 400", at 11 characters, is as long as a name can be. [The
   sweeps](#the-sweeps) take the new film in without being told, and hold
   its correction to what any film's must do.
5. Run `python3 tools/films.py`, whatever the film's maker publishes. It
   fails until the guide's table of what each film's maker gives, in
   `docs/using.md`, has the new film's row, and says what the row is.
6. The meter's list of films shows how many films it has, so three things say the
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

Why a built-in film holds its maker's figures as points, and a custom film a
threshold and an exponent, is in
[ADR 0007](docs/adr/0007-a-film-holds-its-makers-figures-as-points.md).

No time to do it yourself? Open an issue with the film and a link to its
maker's figures.

## Raising a version

Every version the build uses is exact: the libraries and the board's platform
in `platformio.ini`, and PlatformIO, Emscripten and the REUSE tool in the
workflows. A library
that brings others with it has those named there too, so that they are exact
as well; none does today. A build today and a build next year fetch the same
things.

That is on purpose: a newer library or platform could change what a built
meter does without a line of this repo changing. How a reading is taken is not
among what they can change. That is the project's own code, in `lib/sensor`,
written from the sensor maker's papers, and no sensor library is used.

To raise one:

1. Raise one version at a time, in a commit of its own, and say why in it.
2. Run `tools/check.sh --all`.
3. For the board's platform, read what changed in it first. It carries the
   code that speaks to the sensor and the screen over their two wires. If that
   has changed, a reading has to be checked again on a built meter
   ([`docs/research/calibration.md`](docs/research/calibration.md)), and the
   commit says so.
4. Look at [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md) again. A raised
   library, platform or Emscripten brings other code into the firmware or the
   simulator, and maybe other terms. `tools/notices.py` fails until the
   notices name the new version. Change that line only once the part has been
   read again at that version: what the firmware links of it now, what its
   licence is, and what notice it asks for. For Emscripten, the Simulator
   workflow then holds the notices to the libraries the new version links, by
   name: [the check](#the-check) says what a computer with another version
   can and cannot tell.
   [`docs/research/third-party.md`](docs/research/third-party.md) says how
   each part was read. The same goes for a font: each of the screen library's
   fonts has terms of its own, and the check fails on one the notices do not
   give.
5. For the Arduino core, change the source a release attaches too. The
   Release workflow has the commit the core is at and the hash of its source,
   as `CORE_COMMIT` and `CORE_SHA256`, and the notices name the same two. The
   commit is the one in `cores/esp32/core_version.h` of the core as
   PlatformIO installs it, written whole. Fetch
   `https://codeload.github.com/espressif/arduino-esp32/tar.gz/` followed by
   that commit, see that every file of `cores/` and of the libraries used is
   the same in it as in the installed core, and take the file's hash with
   `shasum -a 256`. The check fails while the workflow, the notices and the
   core that was compiled do not agree.

## A change that moves a reading

A calibrated meter is calibrated to one firmware. Its calibration figure is
what makes the EV that firmware works out agree with a reference. A change
after which the same light gives another EV leaves every calibrated meter
wrong by that much, and nothing on its screen says so.

Two places can do it, and both are the project's own code:

- **The sum from lux to EV**: `evFromLux` in `lib/exposure`, and its constant.
- **How the sensor is read**, in `lib/sensor`: what a count is worth in lux,
  the correction for bright light, which sensitivity a reading ends at, and
  the fewest counts that are read at all.

A test holds them still.
[`test/test_readings/`](test/test_readings/test_main.cpp) has a table of the
sensor's counts at each sensitivity, with the EV each gives, worked by hand
from the sensor maker's figures. A change that moves one of them fails it, and
the failure names this rule. It needs no built meter. When one has been built
and checked, the stations of its record join the table
([#7](https://github.com/laoist/lightmeat/issues/7)); none is there yet.

The test sees the sums and not the sensor. The rest after a change of
sensitivity, and what is sent to the sensor, are how the sensor is read too,
and a change to either can move a reading on a real meter while every row of
the table stays where it is. Such a change keeps the rule below as far as it
can, and its commit says that a reading has to be checked again on a built
meter ([`docs/research/calibration.md`](docs/research/calibration.md)).

A change that fails it without meaning to is wrong. One that is meant to move
a reading does four things, in one commit:

1. **It says how far a reading moves, in stops, at three lights**: a bright
   one, a middling one and a dim one, such as EV 17, EV 12 and EV 2. The
   commit's message gives the three figures, each as higher or lower, and
   says so if "too dark" or "too bright" now begins at another light.
2. **It is marked as a breaking change**, however little a reading moves: a
   `!` before the colon of its title, which is a `feat` or a `fix`.
3. **It tells whoever has a calibrated meter what to do**, in one line of its
   message that starts `BREAKING CHANGE: `, says how far a reading moves and
   says to calibrate again.
4. **It changes the test's table on purpose, and says why.** The new EVs are
   worked by hand in the table's comment, as the ones there are, and are
   never copied from what the test printed. The commit's message gives the
   reason.

As it would be written for a count that had been 0.0036 lux and became 0.0042:

```
fix!: take a count as the data sheet's 0.0042 lux

Every reading is higher: by 0.25 stop at EV 17, by 0.22 at EV 12 and by 0.22
at EV 2. "Too dark" begins at the same counts, which were EV 1.0 and are now
EV 1.3.

BREAKING CHANGE: every reading is 0.22 stop higher, and 0.25 in full sun. Calibrate the meter again.
```

What the `!` does to the release, as
[release-please](https://github.com/googleapis/release-please) reads a commit:

- **The change is listed first in the release's change list**, under a heading
  for breaking changes, and again under "New" or "Fixed". Under that heading
  it is the `BREAKING CHANGE: ` line that is listed. Without the line it is
  the title's sentence, which then has to say it all.
- **The line is one line**, however long, in the last paragraph of the
  message. When a pull request is squashed, see that it is in the message of
  the squashed commit.
- **The version's number does not say.** Under 1.0.0 a breaking change raises
  the middle number, as a `feat` does; from 1.0.0 on it raises the first. So
  the change list is where to look, and the build guide sends a builder
  there: [`docs/build.md`](docs/build.md#after-a-change).

Nothing checks the `!` or the line: the test only sees that a reading has
moved. No release has yet had such a change in it, so how its change list
reads is from release-please's code and has not been seen.

## A commit's title

Every commit on `main` says in its title what kind of change it is: a kind, a
colon, a space and a sentence. This is
[Conventional Commits](https://www.conventionalcommits.org/en/v1.0.0/), with
no scope. The releases and their change list are made from these titles.

```
feat: add a settings button, and retire holding the knob
fix: keep a gap between the page's controls on a narrow phone
docs: say in the build guide what to do when the meter will not wake
```

Those are three of the project's own commits, from before it wrote them this
way: the first was "Add a settings button, and retire holding the knob".

| Kind | For | In the change list |
|---|---|---|
| `feat` | Something the meter, the simulator or the case could not do before | Under "New" |
| `fix` | Something that was wrong and is now right | Under "Fixed" |
| `perf` | The same thing done faster, or on less battery or memory | Under "Faster" |
| `docs` | Words and pictures only | No |
| `test` | Tests only | No |
| `refactor` | Code rearranged, doing what it did before | No |
| `build` | How the project is built, checked and released: PlatformIO, the tools, the hooks | No |
| `ci` | The workflows on GitHub | No |
| `chore` | Anything else that nobody using or building a meter would notice | No |

- **The kind is chosen by what the change does**, not by the files it touches:
  a `feat` or a `fix` carries its tests and its docs in the same commit. A
  change that is of more than one kind is a `feat` or a `fix` before it is
  any other.
- **The sentence starts in lower case**, as it reads after the kind and as a
  line of the change list. A name keeps its capital: "fix: give Acros II its
  box speed". Nothing checks this.
- **A `!` before the colon** marks a change that breaks something for a meter
  already in use, such as one after which it starts as new because what it
  stored has a new layout: `feat!: store a camera's fastest speed`. Its
  calibration is stored apart and is kept, and the message's
  `BREAKING CHANGE: ` line says what is lost and what to do. The change list
  puts it first. A change that moves a calibrated meter's readings is
  one: see [A change that moves a reading](#a-change-that-moves-a-reading).
- **Only the form is checked.** `tools/title.py` is the one copy of the rule,
  and says what is wrong with a title it refuses. The `commit-msg` hook runs
  it on a commit's title, and the Title workflow on a pull request's.
- **A revert** does not keep the title git writes for it, `Revert "..."`,
  which has no kind. Say what kind of change the revert is:
  `fix: revert "add a settings button"`. git does not ask the hook about a
  commit that `git revert` makes, so the hook cannot refuse that one: revert
  with `git revert --no-commit` and then commit, which it does ask about.
- **A commit that git is to squash into another** (`git commit --fixup`, whose
  title starts with `fixup!`, `squash!` or `amend!`) is let through by the
  hook, to be squashed before it reaches `main`. As a pull request's title it
  is refused.
- **A merge commit is refused.** The history of `main` is one line, so bring a
  branch up to date by rebasing it.

## Pull requests

- One change to a pull request, with what it does and why.
- Its title is in [the form above](#a-commits-title). Pull requests are
  squashed into one commit when they are merged, and that commit takes the
  pull request's title, so the commits inside one do not need tidying. The
  Title workflow checks the title.
- `tools/check.sh` passes. The same check runs on the pull request, with the
  tests again under the sanitizers (`tools/check.sh --sanitized`), the
  firmware build and the simulator.

### What a pull request can and cannot do

A pull request from a fork runs the Tests, Simulator and Title workflows, once
the owner has approved the run, with a token that can only read and with no
secrets. The Title workflow judges the title with `main`'s copy of the rule,
not the pull request's. A pull request cannot start the Release workflow, which
starts on a push to `main` and on nothing else; it cannot publish the
simulator's page, which only a run on `main` does; and it cannot write to the
repository. `tools/workflows.py` keeps the workflows so, and `tools/check.sh`
runs it.

## Making a release

A release is a commit on `main` with a number, its version, such as 0.3.0, a
list of what changed since the release before and the firmware built from it.
[release-please](https://github.com/googleapis/release-please) makes it from
the commits' titles, in the Release workflow:

1. **Commits land on `main`.** After each one the workflow gathers the `feat`,
   `fix` and `perf` commits since the last release and opens a pull request
   for the next, "chore: release 0.3.0", or brings the one it has open up to
   date. The pull request changes `version.txt`,
   `.release-please-manifest.json` and `CHANGELOG.md`, and nothing else. With
   nothing to list, it opens none.
2. **The owner merges that pull request**, when what is on `main` is worth a
   number. Its change list is there to read first.
3. **The workflow runs again, for the merge.** release-please tags the merged
   commit, as `v0.3.0`, and writes the release on GitHub with the change list.
   The whole Tests workflow is then run on that commit, which tests it and
   builds its firmware. Only if all of that passed is its `firmware.bin`
   attached to the release, with `LICENSE` and
   [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md): a built firmware is
   given out with its licence and with the notices of what it is built from.
   The source of the Arduino core that is in the firmware is attached beside
   them, about 81 MB: the core's licence, the LGPL, asks for its source to be
   offered from the place the firmware is. So is `platformio-build.py`, the
   script PlatformIO built that core with, which is not in the core's source:
   the copy the release's own build used. The run's summary says so.

A meter built from that commit shows "v0.3.0" in the "Firmware" row of its settings
and on its switch-on picture, where any other build shows its commit. A build
knows it is at a release because its commit is the one on GitHub's `main` that
raised the version in `version.txt` (`tools/commit.py`), with nothing changed
since and no untracked file among the code. So `version.txt`,
`.release-please-manifest.json` and `CHANGELOG.md` are changed by the release
pull request and by nothing else.

Things to know:

- **The numbers stay under 1.0.0** until a meter has been built from the repo
  and measured. Until then a `feat` raises the middle number, a `fix` or a
  `perf` the last, and a `!` the middle one too. A commit with a line
  `Release-As: 1.0.0` in its message is how another number is asked for.
- **One setting has to be on**, and only the owner can turn it on: "Allow
  GitHub Actions to create and approve pull requests", under the repo's
  Settings, Actions, General. Without it release-please cannot open its pull
  request.
- **The release pull request has no checks on it.** It changes only
  `CHANGELOG.md`, `version.txt` and `.release-please-manifest.json`, and the
  Tests, Simulator and Title workflows leave out a pull request that changes
  nothing else. Every commit it lists was checked when it landed. Without
  that, GitHub would start those workflows and then hold each run for the
  owner's approval, every time release-please updated the pull request, since
  it is opened with the token GitHub gives the workflow.
- **The jobs of the Release workflow are kept apart.** The one that
  builds the firmware fetches a compiler and libraries from outside, so it
  can only read. The one that fetches the Arduino core's source has no token
  at all, fetches one fixed commit, and refuses a file whose hash is not the
  one written in the workflow. The script the core was built with is not
  fetched at all: the job that builds keeps its own copy, from the core it
  compiled, beside `firmware.bin`. release-please, and the attaching of the
  files, each run in a job of their own that can write, builds nothing and
  fetches nothing from outside.
- **The firmware workflow builds the commit its run is for, and cannot be
  told to build another.** So before it builds for a release, a job checks
  that the release's tag is on that commit. It is, unless an earlier run
  failed and a later one made the release. Then the run stops with nothing
  attached: download `lightmeat-firmware` from the Tests run for the tag's
  commit, and attach its `firmware.bin`, `LICENSE`,
  `THIRD-PARTY-NOTICES.md` and `platformio-build.py` with
  `gh release upload`, and with them the Arduino core's source, fetched and
  checked as the workflow's `core-source` job does it.
- **If the tests, the build or the attaching fails**, the release is already
  made, with no firmware on it. Run the failed jobs again from the run's page,
  and the file is attached once they pass. Files that an upload cut short had
  already attached are replaced. If a test fails for a fault in the
  code, fix it and release again: the release before stays without firmware.
- **The firmware has a budget** of flash and RAM, in `tools/summary.py`. The
  Firmware workflow and `tools/check.sh --all` fail a build that is over it.
  It is far under what the board holds, so that growth is noticed. A change
  that is worth more raises the number in the same commit, and says why.
- **0.1.0 was made by hand**, on the commit that began releases: its entry in
  `CHANGELOG.md` says what the firmware did then, and its tag and its release
  on GitHub were made by hand. release-please gathers from there on.

## Licences

By contributing you agree that your work is released under the project's
[licences](README.md#licence). There are three, and every file says which it
is under. A new file takes its licence from where it goes, by the first row
here that fits:

| Where the file goes | Licence | Stated as |
|---|---|---|
| `case/`, and the three files in `docs/` that are the design written out and drawn: `build.md`, `wiring.svg` and `case.png` | CERN Open Hardware Licence Version 2, Strongly Reciprocal | `CERN-OHL-S-2.0` |
| The rest of `docs/`, a Markdown file at the root, and a picture anywhere else | Creative Commons Attribution-ShareAlike 4.0 International | `CC-BY-SA-4.0` |
| `src/`, `lib/`, `web/`, `test/`, `tools/`, `.github/`, `.githooks/`, and the build's own files at the root: `platformio.ini`, `.gitignore`, `REUSE.toml`, `version.txt` and release-please's two | GNU General Public License, version 3 or, at your option, any later version | `GPL-3.0-or-later` |

Where the edges are, and why:

- **`case/` is the design of the case, all of it**: the models, the scripts
  that make the print files and the pictures from them, the trial's notes and
  its pictures. The hardware licence takes as a design's source whatever can
  be used to make the thing or to test it.
- **The build guide is the design written out**: what to buy, the wiring, the
  assembly, and the calibration and check of a built meter. A file has one
  licence, so all of `docs/build.md` is under the hardware licence. The spec,
  which has the wiring as a table, and the research are documents.
- **A script that draws a picture is a tool, and the picture follows what it
  shows.** `tools/draw_wiring.py` is under the GPL, and `docs/wiring.svg`,
  which it draws, is the design of the wiring. `docs/case.png` is the design
  of the case. Every other picture is a picture: the guide's pictures of the
  screen, the picture of the simulator, the mark.
- **The simulator's page**, `web/index.html`, is the simulator. `web/card.png`
  beside it is a picture.
- **What is in `.github/` goes with the workflows**: the issue forms, and the
  words a pull request starts from.
- **A place the table does not name has no licence.** The check refuses a file
  there until its place is given one, here and in `tools/licences.py`.
- **Other people's work is under none of the three.** A built firmware and the
  simulator hold the screen library and its fonts, the Arduino core,
  Espressif's libraries and the compilers' own. None of it is kept in the
  repo: the build fetches it.
  [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md) lists each part with its
  own licence and its notice, and goes with every release and with the
  simulator's page. It is a document of the project, so its own words are
  under CC BY-SA as any Markdown file at the root is, and what it quotes stays
  its holders'. Their licences' texts are in that file and not in `LICENSES/`:
  that folder holds the licences the repo's own files state, and the REUSE
  tool counts one there that no file states as a fault.

<!-- REUSE-IgnoreStart -->

### Stating a file's licence

The form is the [REUSE specification](https://reuse.software/spec-3.3/)'s.

- **In the file, where its kind can hold a comment.** The line is the first of
  the file, with an empty line after it. It goes second where the first has to
  be a `#!` line or `<!DOCTYPE html>`, and in a Markdown file it goes under
  the title, so that the title stays first.

  ```
  // SPDX-License-Identifier: GPL-3.0-or-later      C++, JavaScript, OpenSCAD
  # SPDX-License-Identifier: GPL-3.0-or-later       Python, a shell script, YAML
  ; SPDX-License-Identifier: GPL-3.0-or-later       platformio.ini
  <!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->    Markdown, HTML, SVG
  ```

- **In [`REUSE.toml`](REUSE.toml), where it cannot**: a picture that is not
  text, JSON, and a file whose words a tool writes or copies whole, which are
  release-please's `CHANGELOG.md` and `version.txt` and the pull request's
  starting words. The file is named there by its whole path. No pattern gives
  a licence to a folder, so no file has one that nobody chose.
- **A file that a tool draws gets its line from the tool**, which takes it
  from `tools/licences.py`: the pictures in `docs/` and
  `lib/display/mark_dots.h`.
- **A file that holds the mark says so under its line**, in the README's
  words: its licence is for the file, and the name and the mark are not
  licensed. `tools/brand.py` has the words for a file that is drawn.
- **No file names the copyright holder.** `REUSE.toml` gives one holder to
  every file, and the README's "Licence" says the same. To change the holder,
  change the name in those two files, in every table of the first and the
  last line of the second. The check fails until they agree.
- **The licences' texts are kept twice**: at the root, where GitHub reads
  which licences the repo has, and in `LICENSES/`, where the REUSE
  specification has them, each named by what the files state. The check fails
  if the two copies of one differ.
- **A line that only shows what a notice looks like**, as the four above do,
  goes between two comments, `REUSE-IgnoreStart` and `REUSE-IgnoreEnd`, or
  the REUSE tool reads it as the file's own.

<!-- REUSE-IgnoreEnd -->

### The check

`python3 tools/licences.py` fails, naming the file, if a file git tracks
states no licence, states one that is not its place's, or is in a place the
table above does not name. `tools/check.sh` runs it, so the hook and the
workflows do.

`python3 tools/notices.py` fails if `THIRD-PARTY-NOTICES.md` is not for the
versions the build pins or for the fonts the code names, or if the source of
the Arduino core that a release attaches is not the one the notices name.
With `built`, after a board build, it also fails if the firmware links a
library the notices do not name, or if the core that was compiled is not at
the commit whose source a release attaches: `tools/check.sh --all` and the
Firmware workflow run that, so a release's firmware cannot go out with
notices, or with a source, that are not about it. That is also what keeps
Espressif's radio coexistence library out: it has no published source,
`tools/unlink.py` takes it out of the board's link, and the check fails if a
firmware links it again.

With `simulator`, after `web/build.sh`, it fails if the simulator links a
library the notices do not name under "What the simulator's page holds":
`tools/check.sh --all` and the Simulator workflow run that, so the page
cannot be published with notices that leave out a library it holds. What it
reads is the linker's own list of what it placed, which `web/build.sh` has it
write to `.pio/build/web/sim.map`, beside the objects and out of the page's
folder.

- **It compares the libraries' names and nothing else**: not which files of a
  library are linked, nor their size. The notices give a notice for each
  library and not for each file, so a new file of a library that is already
  named passes.
- **The names are those of the Emscripten that GitHub pins.** Another version
  can keep the same code in other libraries: 6.0.13 has no `libemcc.a`, and
  keeps its two files in `libclang_rt.builtins.a`. So a library that the
  notices name and the simulator does not link is a fault only in a build
  made with the pinned version, or with that version built from its own
  source. In a build made with any other, the check says which Emscripten it
  was and that this half was not looked for. On GitHub such a build fails
  instead: the workflow pins the version, so another there is a fault, and a
  run that passed would hide that only half was judged.
- **A library that is linked and not named fails whichever Emscripten built
  it**, so a computer with another version still catches a change that
  brings a new library in.

The REUSE specification's own tool reads the same lines, with `reuse lint`.
The Tests workflow installs it, at an exact version, and `tools/check.sh` runs
it wherever it is installed. Where it is not, the check says so and gives the
command that installs it. It reads every file in the folder that git does not
ignore, tracked or not.
