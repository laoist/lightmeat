# A result is only from a reading taken in this waking

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

The screen shows a result only from a reading taken in this waking: since the meter was last woken, switched on, powered up or restarted. The reading is not stored. A meter wakes and starts showing "--", and a reading that fails takes the result before with it. We chose this because the meter's one job is a true exposure, and a result on the screen is read as the light now. The meter never said how old the reading on its screen was, and in three cases it showed an old one as if it were the latest ([#62](https://github.com/laoist/lightmeat/issues/62)): after a reading that failed, when "no sensor" showed for a second and a half and the result before came back; after a sleep, when the knob woke it showing a reading from a minute or six hours before; and after being switched off, when the stored reading came back on another day and in another light.

## Considered Options

- **Keep the reading through a sleep, and mark it "held".** This was the first answer to the sleep. It was dropped: a mark at 61 seconds and none at 59 says nothing true about how fresh a reading is, the mark wanted a line of the screen to itself ([#67](https://github.com/laoist/lightmeat/issues/67)), and storing the reading was a write to the flash at every sleep.
- **No reading outlives its waking (chosen).** One rule in one sentence, with nothing to mark and nothing to store.

## Consequences

A photographer who reads a spot up close, walks back to the camera and takes over a minute finds the reading gone. The "Sleep" setting, at "never", keeps the meter awake and the reading with it. The reading button wakes the meter and takes a reading in the same press, so where the scene can be read again a new result is one press away.

Within a waking nothing marks a reading's age. A meter set never to sleep shows its last reading until the next press, however old.

"No sensor" stays where the result would be until the next reading, as "too dark" does, though it says nothing of the light ([ADR 0010](0010-a-reading-ends-in-one-of-five-ways.md) had it leave the reading before). The reading still takes its second and a half, and in the settings, which have no place for the words after, they show for that long.

The stored block lost the reading, so its layout number went from 6 to 7 and settings stored before are not read. The calibration is stored apart and is kept ([ADR 0009](0009-calibration-is-stored-apart-and-the-settings-stay-one-block.md)). No meter had been built. A reading stores nothing now: once the settings' block is stored, taking one, and sleeping or switching off after one, write nothing to the board's memory.

Bringing a stored reading back would be another change of layout, which starts every meter in use as new.
