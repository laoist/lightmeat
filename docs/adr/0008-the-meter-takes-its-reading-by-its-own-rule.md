# The meter takes its reading by its own rule, and by no sensor library

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

How the light is taken from the sensor is the project's own code, in `lib/sensor`: which gain and integration time to start at, when to go to another, how long to rest the sensor after a change, when its counts are a reading, the sum from counts to lux and the correction for bright light. Each is written from the sensor maker's papers, Vishay's data sheet and its application note, with the page of each figure beside it, and is tested on a computer against a stand-in for the sensor. The board speaks to the sensor a 16-bit word at a time, and no sensor library is built in. We chose this because how a reading is taken decides how true it is, and that is what the meter is for ([#45](https://github.com/laoist/lightmeat/issues/45)).

The meter first read through Adafruit's library, in its automatic mode. [`docs/research/calibration.md`](../research/calibration.md) found that it could read the sensor at once after changing its sensitivity, before the sensor had counted at the new one; that it turned counts into lux with an older figure than the data sheet's, 0.22 stop lower; and that none of how it chose a sensitivity could be tested here, since it ran only on the board.

## Considered Options

- **Keep the library's automatic mode, and let calibration take up its figure.** Nothing to write. But calibration is one number for the whole range, and a reading that mixes two sensitivities is wrong only where the sensitivity changes, which the meter's main range crosses several times. And a later version of the library could move every calibrated meter.
- **Keep the library to set the sensor and read its counts, with the rule our own.** The rule would be tested, but each call into the library would still do things of its own: it reads the sensor's settings back before it writes them, changes them on a running sensor, and waits inside its own calls. Those would be unknowns under a rule that is about exactly when the sensor is set and read. What the library was still wanted for is three writes and a read.
- **Our own rule, and the sensor spoken to directly (chosen).**

## Consequences

The seam to the parts carries what the sensor does, set and counts, in place of a reading in lux ([ADR 0004](0004-the-meter-drives-its-parts-through-one-seam.md)), and the run works the rule by its own clock, so the board never waits on its sensor. The simulator's page and the tests' fake share one stand-in sensor, so the page reads as the board will.

The project now owns Vishay's figures, and has to notice when Vishay changes them. Where its papers disagree with each other the spec says which was followed and why ([`docs/spec-v1.md`](../spec-v1.md), "The light from the sensor"). Four things in the rule are the project's and not Vishay's: one that passes over the chart's steps that cannot be enough, two for a light that changes while it is read, and one for a light past what Vishay's correction is fitted for, which the rule calls too bright where Vishay's chart would still make a lux of it. What a reading can end as is in [ADR 0010](0010-a-reading-ends-in-one-of-five-ways.md).

Passing over steps came later. The chart tries up to seven settings in the dark, and most cannot be enough by the counts already in hand. Going to the first that could be ends at the same setting on the same counts in a steady light, and halves the slowest readings, from 2.37 seconds to 1.18. We gave up following the chart step for step for it. The cost is that one change of the sensor can now be of 128 times and not 4, so a rest that is too short would put a reading further out, and a wrong first count costs up to a second more. If a built meter shows either, going back to every step is to take out one loop in `lib/sensor`.

The rule can be stood aside for one purpose. The second page of the diagnostics screen can hold the sensor at any one of the nine sensitivities a reading ends at, and show its counts as they come, so that a builder can check the rule's own figures on a built meter: what a count is worth, whether the counts halve with the light, what the sensor counts in the dark. No reading the meter gives a result from is taken that way ([#55](https://github.com/laoist/lightmeat/issues/55)).

None of it has run on a sensor. The rule is tested against Vishay's papers, and a stand-in built from the same papers cannot show where a real sensor differs from them: the rest after a change is the first thing to check on a built meter.
