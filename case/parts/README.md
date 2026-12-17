# The bought parts

<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->

[`parts.scad`](parts.scad) has each bought part's sizes, once, and every trial in [`../trials/`](../trials/) works its case out from them. **None of these parts is settled, and none has been measured.** Each size is from a maker's drawing or a part's name; the sources are in [`docs/research/case-design.md`](../../docs/research/case-design.md), section 2. When a part arrives, measure it, correct its numbers in `parts.scad`, and mark it here.

| Part | What `parts.scad` has | Ordered on 2026-12-15 | Measured |
|---|---|---|---|
| Board | Seeed XIAO ESP32-S3 | The same | No |
| Screen | A 0.96 inch OLED module, 128 x 64 | Two of these, from two sellers, whose boards differ in size. Also one 1.3 inch module, which no trial is drawn for | No |
| Sensor | A VEML7700 on Adafruit's board 4162 | A VEML7700 on another maker's board, smaller, whose size and whose sensor's place on it are not known. Also a TSL2591 board, which the firmware does not read ([issue 52](https://github.com/laoist/lightmeat/issues/52)) | No |
| Battery | A 502025 cell, about 250 mAh: 25 x 20 x 5 mm, from its name. Its capacity is what cells of that size are usually sold as, and has no source yet | Not ordered. Four 703048 cells of 1100 mAh were, and are more than the meter needs (below) | No |
| Knob | Bourns PEC11R with a push switch and a 15 mm shaft | Not among the orders listed | No |
| Reading and settings buttons | A 6 mm push switch | Not among the orders listed | No |
| Power switch | A small slide switch, the SS-12E17 kind | Not among the orders listed | No |

Also ordered, and not in `parts.scad` because no trial uses them yet:

- **Leads with a 2 mm PH plug**, so that the cell goes on a plug and is not soldered ([issue 27](https://github.com/laoist/lightmeat/issues/27)). A cell's plug is not always wired the way round a board's socket is: check the red lead against the board's + pad before the two are joined.
- **Brass heat-set inserts**, M2 to M6. The deck is drawn for M2 self-tapping screws in posts 4.6 mm across, which are too thin for an insert.

## Parts tried before

To see a trial with one of these again, give its numbers on the command line, as [`../trials/deck/example.sh`](../trials/deck/example.sh) does: `openscad -o out.echo -D 'cell=[37.0,17.5,8.2]' deck/deck.scad`.

| Part | Its numbers | Why it was left |
|---|---|---|
| Battery: PKCell LP801735, 400 mAh | `cell = [37.0, 17.5, 8.2]` | A larger cell was ordered |
| Battery: 703048, 1100 mAh | `cell = [48.0, 30.0, 7.0]` | Far more than the meter needs, and 48 mm long: it set the width or the height of every layout it was in |
| Tube: a metering angle of 45 degrees | `tube_angle = 45` | 30 degrees was decided ([issue 37](https://github.com/laoist/lightmeat/issues/37)) |

## How large a cell the meter needs

By the spec's own estimates ([`docs/spec-v1.md`](../../docs/spec-v1.md), "Known risks"), the meter draws about 53 mA awake and the board about 18 µA asleep, and the board charges a cell at 100 to 110 mA.

| Cell | Awake, screen on | Wakings of a minute | Lost asleep in a month | Charged at |
|---|---|---|---|---|
| 250 mAh | about 4.7 hours | about 280 | about 5% | 0.44 of its capacity an hour |
| 400 mAh | about 7.5 hours | about 450 | about 3% | 0.28 |
| 1100 mAh | about 21 hours | about 1250 | about 1% | 0.1 |

The spec asks for "400 mAh or larger", and its battery warning is worked out for 400 mAh, so a 250 mAh cell is a change to the spec, which has not been made. Whether a given 250 mAh cell may be charged at 110 mA is for its maker's data sheet to say.
