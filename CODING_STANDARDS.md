# Coding standards

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Read at review, and for the docs sweep before a commit. Each rule here is a judgement call that no automatic check can make; anything a check can make is in `tools/check.sh` instead. Each one came from a mistake that a review found.

## Behaviour lives in `lib/`, with a test that was seen failing

Everything the meter does belongs in `lib/`, where it runs on a computer and has tests. `src/main.cpp` reads pins and does what `lib/` asks: no decisions, no wording, no timing. A review treats a condition, a string shown to the user or a time limit in `src/` as misplaced. See ADR 0003.

What to do when a part refuses is behaviour too. `src/main.cpp` looks at what each call to a part answers and says so across the seam; what follows from a store that failed, a sensor that did not answer or a sleep the chip would not arm is decided in `lib/`, and tested against the fake parts, which can be made to fail. An answer that is dropped in `src/` has a comment saying why nothing could be done with it. See ADR 0004.

A new behaviour arrives with a test that failed before the code was written. A test that passed first time proves nothing until it is shown to fail.

## One copy of each behaviour

The simulator in `web/` is the firmware's own code, compiled for the browser. A rule re-implemented in the page's script (a time limit, what a press means, what the screen says) is a second copy that will drift. The page reports what the controls are doing and draws what it is given. How it reports them is one copy too: `web/driver.js`, which the page, its check and the tool that takes its pictures all work the meter through.

The same goes inside `lib/`: a scale, a limit or a time is written once and named, and everything else refers to it.

## Expected values come from outside the code

A test's expected value comes from the spec, a maker's data sheet or a sum worked by hand in the comment above it. A value produced by running the code, or by repeating its formula in the test, can never disagree with the code.

## A bought part's figure names its source

A size, a capacity, a current or a price of a part that is bought comes from its maker's sheet or a seller's page. The sentence or the table that gives it says which, or says that it has no source yet. This holds in `case/parts/`, the research, the build guide and the spec alike. A figure with neither reads as a fact and is built on: the pocket was drawn round a cell "of about 250 mAh" that is sold as 200 mAh.

A part is drawn with what stands off it: a socket, a plug, bent legs. A drawing that leaves them out says so beside its size. The sensor's board drawn as a bare plate made a case 8.3 mm lower than its sockets allow, and that size was put to the owner.

## What the screen says comes from the screen code

Every fixed word the meter shows, and every choice of what to show, is in `lib/meter/screen`: "too dark" and the other words for a reading that gave no light, a list's name, whether a result is an aperture, a shutter speed or an exact time, whether a leftover is shown at all. There are two exceptions, below. `lib/screen_text` only writes numbers: it is handed a time, an f-number or a number of thirds of a stop and writes it, and knows nothing of a camera or a result. So a new word goes in `screen`, and a new way of writing a number goes in `screen_text`. Two things on the screen come from elsewhere. A film's name comes with the film, from `lib/films`. The firmware's commit, or its version if it is built at a release, comes from the build, as `tools/commit.py` writes it, and `screen` refuses one too long for its row.

The first exception is wording, not data: a row of the settings is worded with the row, in `lib/meter/settings`. Its name, its value and whether it has one to show are written there once, beside what a click and a turn do to it, so that a rule such as "no aperture to show, and none to open, while the time is set" is not cut in two. So a new word that is a row's name or value goes there, and nothing else does. The row writes its numbers with `lib/screen_text`, takes a word it shares with the rest of the screen ("--", "Firmware") from `screen`, and puts nothing on the screen itself: it is handed to `screen` as a name and a value.

There is a second, of the same kind: the diagnostics screen is worded in `lib/meter/diagnostics`, which holds everything that screen is, so that showing one more part on it is a change to one module. It writes its numbers with `lib/screen_text`, takes the words it shares with the rest of the screen ("...", "--", an EV, and the words for a reading that gave no light: "too dark", "too bright", "unsteady" and "no sensor") from `screen`, and reaches the display only through `screen`, as a whole screen of pieces. Its line that says what the calibration is comes from `lib/meter/settings`, as that row whole, name and value: the two say one thing, so they are one copy.

None of the meter's words are anywhere else. The line of words the simulator gives a screen reader, and what it says for a sleeping meter, come from `lib/meter/screen` too, so `web/sim.cpp` and `src/` word nothing. Text assembled outside the screen code skips the test that checks it fits the display. A row of the settings does not: it reaches the display only through `screen`, so the test that draws the settings draws it, as a new meter has it. A value of its that can be wider than that still needs a test of its own that it fits, as any piece does.

## The words are the glossary's

Names in code, tests and docs use the terms in `GLOSSARY.md`, and none of the words it lists under _Avoid_ in the sense it rules out. Many of those words are ordinary ones ("sensor", "lens", "top") that are right in other senses, which is why this is a review rule and not a search.

## What a photographer reads is in plain words

The screen, the guide (`docs/using.md`), the labels on its pictures and the simulator's page are read by someone holding a meter, who has not read the glossary. The glossary names things for whoever works on the meter. A term made for the code or the spec ("waking", "seam", "held sensitivity") stays out of what a photographer reads, unless the guide itself teaches it: "No reading yet", and not "No reading in this waking". A review reads each new or changed label as that person would.

## Tables line up

A table of values in code is laid out in columns, by hand: each kind of value in a column of its own, numbers with their decimal points in line and, within a column, the same number of decimal places, so that what follows them lines up too, and trailing comments starting in one column. A scale is laid out so that a row means something, as six thirds of a stop to a row make each row two stops. A new row takes the columns of the rows around it. `lib/exposure/scales.cpp` and the table in `lib/films/films.cpp` are the pattern.

## Docs match the change: the docs sweep

Before a commit, each of these five is checked against the change, and whatever the change made untrue is updated in the same commit:

- `docs/spec-v1.md`: behaviour, ranges, wording on the screen, build choices, known risks. A change to what the screen shows or what a control does also carries the guide, `docs/using.md`: its words, and its pictures, which `python3 tools/draw_screens.py` draws again.
- `GLOSSARY.md`: any domain term the change adds, renames or redefines in code, tests or the spec.
- `docs/adr/`: a new ADR for a decision that is hard to reverse, surprising without context and a real trade-off; an existing ADR the change contradicts.
- `README.md` and `CONTRIBUTING.md`: the status line, what the meter does, how to build, test and contribute.
- GitHub issues: the issue the change resolves, and any issue it makes out of date.

The sweep is done when the report of the work names each of the five as updated or still true. A review confirms the report does, and spot-checks one.
