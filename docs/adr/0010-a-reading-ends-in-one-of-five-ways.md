# A reading ends in one of five ways, and only a light is a number

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

What became of a reading is one type, `Reading`, in `lib/sensor` beside the rule that gives it: a light the meter stands behind, too dark, too bright, unsteady, or no answer from the sensor. Only the first has a lux. The run, the meter, the screen and the diagnostics screen are handed it and ask it, and none works it out again from a lux figure. We chose this because the meter's one job is a true exposure, and a number it cannot stand behind is worse than no number ([#61](https://github.com/laoist/lightmeat/issues/61)).

Before, a reading was a lux figure and a flag. "Too dark" was worked out from the figure wherever it was needed. A reading that was never taken held a lux of zero, which is too dark as well, so a place that forgot to ask the flag still showed no result, and no test could catch it: the camera's refactor found two such places. Two cases gave a wrong number with nothing to mark it: a full sensor at its least sensitive setting was turned into a lux and an exposure, and a light that never steadied ended as its fourteenth counts, whatever they were.

## Considered Options

- **Keep the lux and the flag, and add two more flags.** The least to change. But every place that shows or uses a reading would still have to remember to look at all three, and the faults above are what forgetting one looks like.
- **Show a full sensor's lux with a mark of doubt, as a time past a film's figures has.** A doubtful time is a guess that can be bracketed. A full sensor's light is that much or more with no upper end, so there is nothing to bracket round.
- **Average the counts of a light that never steadied.** It gives a number every time. But the tries are at different sensitivities of a changing light, and their average is the light of no moment.
- **One type, of which only a light has a lux (chosen).**

## Consequences

The meter says "too bright" and "unsteady" where it used to give a result, so it gives a number less often. A photographer in front of a flashing sign gets "unsteady" and presses again.

Only a light the meter stands behind is held, stored, or made a set value. A reading that ended any other way is stored as no reading, in the block's same two places, so the block's layout did not change; a meter that slept showing "too dark" wakes showing "--".

A sensor that gives no answer is one of the five, and still leaves the reading before as it was, as the spec has had it: it says nothing of the light.

Two of these have changed since ([ADR 0011](0011-a-result-is-only-from-a-reading-taken-in-this-waking.md)). No reading is stored at all, a light the meter stands behind no more than any other, so the block's layout did change. And a sensor that gives no answer takes the reading before with it, as the other three do: "no sensor" stays where the result would be until the next reading.

Where "too bright" begins was at first where the sensor is full, and not where Vishay's correction for bright light stops being fitted, which is far lower. The readings between were the formula's and were marked by nothing: 12 000 counts at the least sensitive setting came out as 185 000 lux, and a count short of full as 213 million. It now begins where the fit ends, at more than 100 000 lux on the sensor ([#69](https://github.com/laoist/lightmeat/issues/69)), for the reason this decision was made: a figure nobody fitted or measured is a number the meter cannot stand behind. `Reading::light` is the one place a light is made, the rule's own among them, and holds both ends. What a real sensor does past that is in the spec's known risks.
