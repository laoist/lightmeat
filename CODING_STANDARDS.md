# Coding standards

Read at review, not while writing. Each rule here is a judgement call that no automatic check can make; anything a check can make is in `tools/check.sh` instead. Each one came from a mistake that a review found.

## Behaviour lives in `lib/`, with a test that was seen failing

Everything the meter does belongs in `lib/`, where it runs on a computer and has tests. `src/main.cpp` reads pins and does what `lib/` asks: no decisions, no wording, no timing. A review treats a condition, a string shown to the user or a time limit in `src/` as misplaced. See ADR 0003.

A new behaviour arrives with a test that failed before the code was written. A test that passed first time proves nothing until it is shown to fail.

## One copy of each behaviour

The simulator in `web/` is the firmware's own code, compiled for the browser. A rule re-implemented in the page's script (a time limit, what a press means, what the screen says) is a second copy that will drift. The page reports what the controls are doing and draws what it is given.

The same goes inside `lib/`: a scale, a limit or a time is written once and named, and everything else refers to it.

## Expected values come from outside the code

A test's expected value comes from the spec, a maker's data sheet or a sum worked by hand in the comment above it. A value produced by running the code, or by repeating its formula in the test, can never disagree with the code.

## What the screen says comes from the screen code

Every piece of text the meter shows is built in `lib/meter/screen` or `lib/screen_text`, where a test checks that it fits the display. Text assembled anywhere else skips that check.

## The words are the glossary's

Names in code, tests and docs use the terms in `GLOSSARY.md`, and none of the words it lists under _Avoid_ in the sense it rules out. Many of those words are ordinary ones ("sensor", "lens", "top") that are right in other senses, which is why this is a review rule and not a search.

## Docs match the change

The docs sweep in `CLAUDE.md` names five things to check against every change. A review confirms that the change's report says, for each of the five, whether it was updated or is still true, and spot-checks one.
