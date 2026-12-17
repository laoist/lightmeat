# Record of a meter's calibration and check

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

A blank record, to copy and fill in. The steps are in the build guide, under ["Calibration"](../build.md#calibration) and ["Checking the meter"](../build.md#checking-the-meter).

- **Copy this file**, and name the copy by the date and the meter, such as `2027-01-16-first-meter.md`. Or print it and fill it in with a pen.
- **The project's own meters' records are kept in this folder.** Other builders post theirs in [issue 6](https://github.com/laoist/lightmeat/issues/6), and keep a copy.
- **Fill in every line.** Where there is nothing to write, say why: "not stated", "no reference", "not known".

## The meter

| | |
|---|---|
| Date | |
| Temperature, if known | |
| Meter (which one) | |
| Firmware: the version or commit in the "Firmware" row | |
| Sensor board | |
| Battery: the voltage on the third page of the diagnostics screen, and a multimeter's on the two battery pads if one is to hand | |
| Tube: its angle, bore and length, and how it was printed | |
| Surface | |

## The reference

| | |
|---|---|
| Kind: a hand-held meter, a lux meter and a card, a camera's own meter, or a phone app. Against a phone app a pass says only that the meter agrees with that phone | |
| Make and model, and the mode it was in | |
| Its calibration certificate, if it has one | |
| The range its maker gives it | |
| Its constant K, as its manual states it, or "not stated" | |
| The correction, added to every one of its EVs: log2(K ÷ 12.5). It is 0 for K = 12.5 and for "not stated", and 0.16 for K = 14 | |
| Set to | ISO 100 |

## Calibration

| | |
|---|---|
| Where, and what lit the surface | |
| The calibration figure before, or "not set", which counts as 0.0 | |
| EV by the meter, before | |
| EV by the reference | |
| The reference's EV with the correction added: what the meter should show | |
| The calibration figure set | |
| EV by the meter, after | |
| The calibration figure at the end of the check | |

## The stations

The difference is the middle one of the meter's three EVs, less the reference's EV with the correction added.

| | Station | Light | Aim for about | Where, and what lit it | Lux and EV by the meter, three readings | The middle EV | EV by the reference | With the correction added | Difference | Pass or fail |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | The surface in full sun, outdoors | Daylight | EV 16 to 17 | | | | | | | Not marked |
| 2 | Outdoors in open shade, or under an overcast sky | Daylight | EV 12 to 14 | | | | | | | |
| 3 | Indoors beside a window, where it was calibrated | Daylight | EV 12 to 13 | | | | | | | |
| 4 | Indoors, across the room from the window | Daylight | EV 6 to 8 | | | | | | | |
| 5 | Indoors with the curtains nearly closed, or at dusk | Daylight | EV 5 to 6 | | | | | | | |
| 6 | Darker still | Daylight | EV 3 to 4 | | | | | | | |
| 7 | As dark as still gives an EV and not "too dark" | | EV 1.5 to 2.5 | | | | | | | |
| 8 | At night, the filament lamp about a metre from the surface | Tungsten | EV 6 to 8 | | | | | | | |
| 9 | The same lamp moved well back, or bounced off the ceiling | Tungsten | EV 4 to 5 | | | | | | | |

A station passes when both of these hold:

| Stations | The reference's EV | The difference is | The three readings are |
|---|---|---|---|
| 1 to 7, in daylight | Over 16 | Written down, and not marked | Written down |
| 1 to 7, in daylight | 4 to 16 | Between −0.3 and +0.3 | Within 0.1 of each other |
| 1 to 7, in daylight | Under 4 | Between −0.5 and +0.5 | Within 0.2 of each other |
| 8 and 9, in tungsten light | 4 or more | Between −0.5 and +0.5 | Within 0.1 of each other |
| 8 and 9, in tungsten light | Under 4 | Between −0.5 and +0.5 | Within 0.2 of each other |

The mark goes by the EV the reference really shows, with the correction added, and not by the station's number.

## Tungsten against daylight

Written down, and not marked.

| | |
|---|---|
| Station 8's difference less station 4's | |
| Station 9's difference less station 5's | |

## The covered reading

The counts with the tube covered, ten times, ten seconds apart, on the diagnostics screen's second page with the sensor held at gain 2 and 800 ms ("Held at x2 800ms"). Say beside any that showed an EV and not "too dark".

| 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
|---|---|---|---|---|---|---|---|---|---|
| | | | | | | | | | |

## Whether the meter passes

| Check | Passes when | Pass or fail |
|---|---|---|
| Each marked station | It is marked "pass" | |
| Stations next to each other in the same light: 2 and 3, 3 and 4, 4 and 5, 5 and 6, 6 and 7, 8 and 9 | Their differences are within 0.3 of each other | |
| The calibration figure | The same at the end of the check as was set | |

| | |
|---|---|
| The meter | Passes, or fails |
| Stations not marked, or at "no reference" | |
| What was found, and anything that went wrong | |
