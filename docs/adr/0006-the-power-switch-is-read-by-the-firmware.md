# The power switch is read by the firmware, and does not cut the battery off

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

The meter's power switch is a changeover switch on pin D9, with its two ends on 3V3 and ground. The firmware reads it as it reads the other controls. Switched off, the meter stores what has changed, darkens the screen and sleeps so that only the switch can wake it. So off is sleep: the cell stays joined to the board, which goes on drawing what it draws asleep, about 18 µA by Seeed's data sheet, or about 3% of a 400 mAh cell a month.

Someone who opens the case will expect the switch to cut the power. It does not, because the owner wanted two things, nothing drawn from the cell when off and charging whether off or on, and on this board those pull against each other. The battery's pad and the charger's output are one point on the board, by Seeed's schematic, so a switch that keeps the cell from the board keeps the charger from the cell. Nothing on the board shuts it down with the cell still joined. We chose charging either way, and an off that the firmware keeps. The research is in [`docs/research/power-switch.md`](../research/power-switch.md).

## Considered Options

- **A switch in the cell's lead.** Off draws nothing. But the cell charges only while the meter is switched on, and a meter switched off with USB plugged in runs from USB with nothing to say that its cell is not charging. Cutting the power can also catch the meter in the middle of a write to its memory, which by the spec starts it as new.
- **A switch in the cell's lead, and a second charging board on the cell's side of it.** Both wishes, on paper. It costs a second board about the size of the XIAO in a case that is meant to shrink, six or seven more joints, a few microamps of its own, and two chargers on one cell, which no maker's document covers. The cut in the middle of a write is still there.
- **Holding the board in reset.** It draws 330 to 400 µA, more than sleep does.
- **A switch the firmware reads (chosen).** Charging is untouched, because nothing in the cell's path changes, and the meter is never cut off in the middle of a write.

## Consequences

"Off" still draws what sleep draws. Someone measuring a switched-off meter will find about 18 µA, or more with the screen's chip; a meter left switched off for a year or two will have a flat cell. The second charging board stays in reserve if the current measured on a built meter is much worse ([#7](https://github.com/laoist/lightmeat/issues/7)).

Off is only as good as the firmware. A board with no firmware on it, or with firmware that has stopped, is not switched off by the switch. With USB plugged in the board is powered whichever way the switch is, and nothing can stop that; the meter is then off in the same way, asleep and waiting for the switch.

Off crosses the seam of [ADR 0004](0004-the-meter-drives-its-parts-through-one-seam.md) as an order to sleep: one that names no control and no time, and says that the meter is switched off. Each order also says which way the switch was, because the switch wakes the meter by being moved from there: to on from a meter that is off, and to off from one that is asleep, so that a meter switched off in its sleep ends up off at once and not at the next press of a button. The other controls wake the board together, on being closed; the switch has to wake it at a level of its own, so on the board it uses the chip's way of waking on one pin (ext0), beside the way that watches several (ext1).

The chip can refuse to arm the switch, and an off that nothing ends would be a meter that only its Reset button brings back. So the meter is told whether the switch was armed, and if it was not, an off names a time after all: the meter looks every 10 seconds, and is off again at once while the switch is at off ([#63](https://github.com/laoist/lightmeat/issues/63)). If the timer cannot be armed either it restarts and does not sleep, which keeps it within reach of the switch at the cost of the battery.

The switch holds its pin at 3V3 or at ground, so it needs no resistor and draws nothing in either position. The board's own pull-up is on while the switch is at 3V3, where it draws nothing, so that a board with nothing on D9 takes itself to be switched on: a bare board, or a meter built without the switch. Through an off the pull-up is turned off, since at ground it would draw current for as long as the meter stayed off.
