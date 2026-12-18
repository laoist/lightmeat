# The bought parts

<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->

[`parts.scad`](parts.scad) has each bought part's sizes, once, and every trial in [`../trials/`](../trials/) works its case out from them. **None of these parts is settled, and none has been measured.** Each size is from a maker's drawing or a part's name; the sources are in [`docs/research/case-design.md`](../../docs/research/case-design.md), section 2, and for the parts added on 2026-12-18 beside each figure in `parts.scad`, which says of each where it is from or that it has no source. When a part arrives, measure it, correct its numbers in `parts.scad`, and mark it here.

| Part | What `parts.scad` has | Ordered on 2026-12-15 | Measured |
|---|---|---|---|
| Board | Seeed XIAO ESP32-S3 | The same | No |
| Screen | A 0.96 inch OLED module, 128 x 64 | Two of these, from two sellers, whose boards differ in size. Also one 1.3 inch module, which no trial is drawn for | No |
| Sensor | A VEML7700 on Adafruit's board 4162, with its two sockets for a plugged lead, which are on the sensor's side and 2.95 mm tall | A VEML7700 on another maker's board, smaller, whose size and whose sensor's place on it are not known. Also a TSL2591 board, which the firmware does not read ([issue 52](https://github.com/laoist/lightmeat/issues/52)) | No |
| Battery | A 602030 cell, 300 mAh: 32 x 20 x 6 mm. Settled on 2026-12-18 (below) | Not ordered. Four 703048 cells of 1100 mAh were, and are more than the meter needs (below) | No |
| Knob | Bourns PEC11R with a push switch and a 15 mm shaft | Not among the orders listed | No |
| Reading and settings buttons | A 6 mm push switch | Not among the orders listed | No |
| Power switch | A small slide switch, the SS-12E17 kind | Not among the orders listed | No |
| Sensor's lead | A lead with a JST SH plug of four wires, from JST's sheet for the plug and the socket [8] | Not among the orders listed | No |
| Cell's plug | A JST PH plug of two wires in the socket it is plugged into, from JST's sheet [9]. That the cell comes with that plug is not known | Leads with a 2 mm PH plug (below) | No |
| Battery's three small parts, and the two resistors from the 5V pin to D2 | Resistors and a capacitor with wire legs. The sizes have no source, and none is chosen | Not among the orders listed | No |
| Screws | M2, self-tapping, 6 mm long. The sizes are the deck's and have no source | Not among the orders listed. Brass inserts were (below) | No |

The shoe foot is printed, and is in `parts.scad` beside the camera's shoe it goes into, whose sizes are ISO 518:2006's, read off the standard's drawings by eye ([`docs/research/standards.md`](../../docs/research/standards.md), section 3).

Also ordered:

- **Leads with a 2 mm PH plug**, so that the cell goes on a plug and is not soldered ([issue 27](https://github.com/laoist/lightmeat/issues/27)). The landscape keeps room for one. Whether what was ordered is the plug and socket `parts.scad` has is not known until it arrives. A cell's plug is not always wired the way round a board's socket is: check the red lead against the board's + pad before the two are joined.
- **Brass heat-set inserts**, M2 to M6. Not in `parts.scad`: both trials are drawn for M2 self-tapping screws in posts 4.6 mm across, which are too thin for an insert.

**A knob with a shorter shaft**, Same Sky's RIC11-22S10D5S-TH, with 10 mm of shaft, is noted beside the knob's figures as something to try on a bench. It is not a change of one number: with the shaft's length alone changed, the landscape stops. Its cap would hold 4.7 mm of the shaft where 5 mm is the least, and with that allowed the shaft ends 2.6 mm short of the outside of the back face ([`../trials/README.md`](../trials/README.md)).

## Parts tried before

To see a trial with one of these again, give its numbers on the command line, as [`../trials/deck/example.sh`](../trials/deck/example.sh) does: `openscad -o out.echo -D 'cell=[37.0,17.5,8.2]' deck/deck.scad`.

| Part | Its numbers | Why it was left |
|---|---|---|
| Battery: PKCell LP801735, 400 mAh | `cell = [37.0, 17.5, 8.2]` | A larger cell was ordered |
| Battery: 502025, 200 mAh | `cell = [25.0, 20.0, 5.0]` | The pocket, a mock-up since removed, was first drawn round it, as a cell of "about 250 mAh". That was wrong: cells of this size are sold as 200 mAh [3]. Too little for two days |
| Battery: 502535, 400 mAh | `cell = [35.0, 25.0, 5.0]` | At 25 mm wide it makes the pocket 4.6 mm wider, for more than two days' shooting needs |
| Battery: 703048, 1100 mAh | `cell = [48.0, 30.0, 7.0]` | Far more than the meter needs, and 48 mm long: it set the width or the height of every layout it was in |
| Tube: a metering angle of 45 degrees | `tube_angle = 45` | 30 degrees was decided ([issue 37](https://github.com/laoist/lightmeat/issues/37)) |

## How large a cell the meter needs

By the spec's own estimates ([`docs/spec-v1.md`](../../docs/spec-v1.md), "Known risks"), the meter draws about 53 mA awake and the board about 18 µA asleep, and the board charges a cell at 100 to 110 mA. A waking is a minute: the meter sleeps when it has been left alone that long.

The last two columns are two trials as each model came out with each cell. The pocket was the mock-up the cell was chosen from; it has since been removed, and its figures are as recorded on 2026-12-18. The landscape ([`../trials/landscape/`](../trials/landscape/)) is the trial drawn in full, run on 2026-12-18.

| Cell | Its size, mm | Awake, screen on | Wakings of a minute | Lost asleep in a month | Charged at, of its capacity an hour | The pocket, mm | The landscape, mm |
|---|---|---|---|---|---|---|---|
| 200 mAh, a 502025 [3] | 25 x 20 x 5 | 3.8 hours | 226 | 6.5% | 0.55 | 34 x 49.5 x 22.6 | 52.7 x 41.9 x 22.6 |
| 250 mAh, a 502030 [4] | 30 x 20 x 5 | 4.7 hours | 283 | 5.2% | 0.44 | 34 x 51.7 x 22.6 | 52.7 x 41.9 x 22.6 |
| 300 mAh, a 602030 [5] | 30 to 32 x 20 x 6 | 5.7 hours | 340 | 4.3% | 0.37 | 34 x 53.7 x 23.6 | 53.9 x 41.9 x 23.6 |
| 400 mAh, a 502535 [1][2] | 35 x 25 x 5 | 7.5 hours | 453 | 3.2% | 0.28 | 38.6 x 56.7 x 22.6 | 56.9 x 46.9 x 22.6 |
| 400 mAh, an 801735 | 37 x 17.5 x 8.2 | 7.5 hours | 453 | 3.2% | 0.28 | 34 x 58.7 x 25.8 | Refused: too thick for the 45 degree tube |
| 500 mAh, a 602530 | 30 x 25 x 6 | 9.4 hours | 566 | 2.6% | 0.22 | 38.6 x 51.7 x 23.6 | 52.7 x 46.9 x 23.6 |
| 1100 mAh, a 703048 | 48 x 30 x 7 | 21 hours | 1245 | 1.2% | 0.1 | 43.6 x 69.7 x 24.6 | Refused: too thick for the 45 degree tube |

- **The owner settled on 300 mAh on 2026-12-18**, the 602030, taken as 32 mm long, which is the longer of what its sellers give.
- **Two days' shooting is within 300 mAh.** A hundred wakings a day for two days is 177 mAh. A 300 mAh cell holds 340, and a 400 mAh cell 453. A 200 mAh cell holds 226, which leaves nothing for a cell that is old or sold as more than it is.
- **A cell 20 mm wide kept the pocket at 34 mm wide**, and a 25 mm one made it 38.6 mm. So 300 mAh was the most that cost the pocket no width, and 400 mAh cost it 4.6 mm, or 3.2 mm of thickness with the narrow thick cell. That is what the choice was made on.
- **In the landscape a cell's width is height**, and its length is width only past 30.8 mm, where the screen stops setting it. The 300 mAh cell costs 1.2 mm of width over a 200 mAh one and 1 mm of thickness. A 400 mAh cell of 35 x 25 x 5 mm would cost 3 mm of width and 5 mm of height over the 300 mAh one, and be 1 mm thinner.
- **The landscape refuses a cell thicker than about 6.6 mm**, and what refuses it is how its second tube, the 45 degree one, is seated, not the cell: [`../trials/README.md`](../trials/README.md) says why.
- **The spec asks for "400 mAh or larger"**, and its battery warning is worked out for 400 mAh, so 300 mAh is a change to the spec, which has not been made yet.
- **A cell's size is from its name here.** With its protection board a cell is a little longer and wider: one seller gives 36.9 x 26.5 x 5 mm for a 400 mAh cell of the 502535 size [2].
- **Whether a cell may be charged at 110 mA is for its maker's sheet to say.** One seller of a 400 mAh cell gives 80 mA as its normal charge and 400 mA as the most [2].

## Why not a coin cell

A coin cell that is not rechargeable cannot run this meter, and would be a hazard on this board.

- **It cannot give the current.** The meter draws about 53 mA awake. Duracell gives its CR2032 a "Maximum Continuous Discharge Current" of 3 mA and 10 mA for a one-second pulse [6], and Energizer's sheet rates its CR2032 at a continuous drain of 0.19 mA [7].
- **Its voltage is too low.** It is a 3 V cell, and falls under load. The board is made for a cell of 3.7 V.
- **The board would try to charge it.** The pad a cell is soldered to is the output of the board's charger (the spec, "Known risks"), so plugging in USB would push current into a cell that must not be charged.
- **A meter that ran on coin cells** would be a different one: another board, and a screen that takes a fraction of the current.

## Sources

Read on 2026-12-18 as a web search's summary of each page, and not from the page itself. Each figure is to be read again from its sheet before a cell is bought.

1. Everwin Tech, "LP502535 3.7V 400mAh" specification: nominal capacity 388 mAh at the least, 400 mAh typical. <https://cdn.shopify.com/s/files/1/2311/3697/files/3.7v_400mah_5fc505bd-e8b6-4d0b-8e0c-45cba3deb0ab.pdf>
2. SparkFun, a 400 mAh cell: 26.5 x 36.9 x 5 mm, normal charge 80 mA, most 400 mA. <https://sparkfun.com/products/13851>
3. VTC Power, VTC-LP502025: 200 mAh nominal, 190 mAh at the least, 5.2 x 20 x 25 mm at most. <https://vtcpowerbrands.pages.dev/Products-List/products/3-7v-200mah-502025-small-lipo-battery/>
4. Jauch LP502030JH, as a distributor lists it: 250 mAh. <https://www.digikey.bg/en/products/detail/jauch-quartz/LP502030JH-PCM-2-WIRES-50MM/13540124>
5. Sellers of 602030 cells: 300 mAh, and 6 x 20 x 30 mm from some and 6 x 20 x 32 mm from others. <https://www.ufinebattery.com/products/3-7-v-300mah-lithium-ion-battery-602030>
6. Duracell, CR2032 (225 mAh) sheet. <https://www.duracell.com/wp-content/uploads/2021/06/CR2032CH_225mAh.pdf>
7. Energizer, CR2032 sheet. <https://data.energizer.com/pdfs/cr2032.pdf>

These two were downloaded on 2026-12-18 and read as extracted text:

8. JST, SH connector: the socket SM04B-SRSS-TB is 6.0 mm across and 4.25 mm deep, the plug SHR-04V-S-B 7.0 mm across its catches, and the two together 6.25 mm deep and 2.95 mm tall. <https://www.jst-mfg.com/product/pdf/eng/eSH.pdf>
9. JST, PH connector: "a mounting height of 8 mm and a width of only 4.5 mm in the top-entry version"; the socket B2B-PH-K-S is 5.9 mm across with legs of 3.4 mm, and the plug takes a wire of up to 1.5 mm over its sleeve. <https://www.jst-mfg.com/product/pdf/eng/ePH.pdf>

The 801735 is the cell the case research took, from PKCell's sheet for its LP801735 ([`docs/research/case-design.md`](../../docs/research/case-design.md)). The 602530 is the cell the spec's battery warning was read from, Zoncell's LP602530T.
