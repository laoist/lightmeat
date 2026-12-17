# Power switch research: off with no draw, and charging either way

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-16 to answer one question: can the meter have a power switch that leaves no continual draw on the cell when off, and still charge over USB whether the switch is off or on. It is research only. Nothing here is built, and nothing here has been tried on real parts.

How the claims were checked. Every claim about the board comes from a document opened on the day: Seeed's schematic for the board, looked at as pictures and read as extracted text [2], Seeed's data sheet for the XIAO ESP32-S3 series [3], its wiki page [1] and its picture of the pads under the board [4]. Chips are from their makers' data sheets, cited by page or table [5][6][7][12][13][14][22], and cells from cell makers' data sheets [9][10][11]. Pages read through a summarising fetch or only as search snippets are marked in the sources list. Sums marked "my sum" are mine, and so is anything marked "my reading" or "my reasoning". What [`hardware.md`](hardware.md) and [`addons.md`](addons.md) already establish about the board and its free pins is used, not repeated.

**Since this was written, way A was chosen**: a switch that the firmware reads, on D9 ([issue 25](https://github.com/laoist/lightmeat/issues/25)). Why, against the recommendation below, is in [ADR 0006](../adr/0006-the-power-switch-is-read-by-the-firmware.md). What is said below of the firmware under A, that a meter switched off in its sleep finds out only at the next press, is not how it was built: the switch has the chip's other way of waking on a pin, and wakes the meter both ways.

## Headline

**Not with a switch alone.** On this board the cell's pads, the charger's output and the way to the regulator are one node, so a switch that stops the cell feeding the board also stops the board's charger reaching the cell, and anything that leaves them joined leaves the board drawing its sleep current, about 18 µA.

**Both wishes can be had by adding a second, small charging board on the cell's side of a switch in the cell's lead.** It costs $2 to $6, about the footprint of a second XIAO, and six or seven more joints. It can be fed from the XIAO's own 5V pin, so the meter keeps one USB port.

**Whether that is worth it turns on one number.** Asleep, the board takes about 3 % of a 400 mAh cell a month. Cell makers allow a cell to lose 5 to 20 % by itself in the first month after a charge. A switch read by the firmware, which is today's sleep with a lock on it, may be near enough.

## 1. The facts

### 1.1 How the board's power is joined

From sheet 4 of Seeed's schematic [2], with the part names as drawn there:

| Node | What is on it |
|---|---|
| VBAT | The BAT+ pad, the charger's output pin (U4, BAT), a 1 µF capacitor (C26), and one end of a transistor (Q1, a P-channel MOSFET) |
| VBUS | The USB socket's 5 V, the 5V header pin, the charger's input pin (U4, VIN), Q1's gate with a 100 kΩ resistor to GND (R9), one end of a Schottky diode (D2), and the charge light through 10 kΩ |
| VIN | The other end of Q1, the other end of D2, and the regulator's input pin and its enable pin, joined together (U3, VIN and EN) |

- **The battery pad is one node with the charger's output.** Nothing sits between the BAT+ pad and the charger's BAT pin. The regulator is one transistor away, and that transistor is switched by USB, not by anything a builder can reach.
- **A cell on the pads always powers the board when USB is absent.** Seeed: "The gate of Q1 is connected to VBUS. R9 (100kΩ) pulls the gate to GND when VBUS is absent, enabling the battery supply path. When USB power is present, VBUS drives the gate high and turns Q1 off." (section 4.3.2, p. 45 [3]).
- **With USB present the board runs from USB, not from the cell.** "When USB is connected, VBUS supplies the system through the Schottky-diode path and supplies the battery charger. The P-channel MOSFET isolates the battery path from the system input." (section 4.1.2, p. 41 [3]). The block diagram on sheet 3 of the schematic shows the same [2].
- **The charger is an SGM40567-4.2XG/TR**, a linear charger with a 4.2 V limit (sheet 4 [2]; Table 4-3, p. 45 [3]).
- **The charge current is about 100 to 110 mA.** A 220 kΩ resistor (R10) sets it, and the schematic notes "ICharge=24000/220K=110mA" [2]. The chip's own formula is 24000 ÷ the resistor in kΩ, in mA (pin description, p. 3 [5]), which is 109 mA (my sum). Seeed's data sheet says "Approximately 100" mA, "Estimated from USB input-current measurements during charging" (Table 4-3 [3]). Seeed's wiki table has "50mA(Fast) / 3.8mA(Trickle)" in the plain board's column, in a row that has lost its label [1]. The schematic and the data sheet agree with each other, so they are used here.
- **The regulator is an SGM6029C**, a switching regulator, not the linear kind (sheet 4 [2]; Table 4-4, p. 46 [3]).
- **The 5V header pin is VBUS.** Seeed's pin map gives "5V | VBUS | Power Input/Output", and says of it "This is 5v out from the USB port" and "When you use battery power, there will be no voltage on the 5V pin." ("Power Pins" and "Battery Usage" [1]).
- **The schematic's sheets are titled "XIAO ESP32-S3-Sense", revision V1.3**, though Seeed links the file as the plain board's schematic, v1.4. Its list of revisions, v1.0 to v1.3, changes no power part (sheet 2 [2]).

### 1.2 Can the cell charge with a switch in its lead open?

**No.** The pad is the only way from the charger to the cell (1.1), so an open switch in either lead leaves the charger joined to a bare pad. Users of this family of boards report the same of Seeed's own carrier boards, which put a switch in the BAT+ lead: "it won't charge if it is 'off'" [19].

### 1.3 Does the board run from USB with no cell?

**Yes.** USB feeds the regulator through the diode whether or not a cell is there (1.1). So with a switch in the cell's lead open and USB plugged in, the meter runs.

- **The charge light:** "With USB connected and no battery, it lights briefly and then turns off." (section 4.3.2 [3]). The wiki says it "goes off after 30 seconds" [1].
- **What the charger does with nothing on its output** is not stated by Seeed. The chip's data sheet has it hold its output at 96 % of 4.2 V after it judges the charge complete, and start again if the output drops (p. 11 to 12 [5]). With only a 1 µF capacitor to charge, that should mean a pad sitting at 4.0 to 4.2 V (my reading; not observed).
- **The battery warning in [`addons.md`](addons.md) would read that pad as a full cell.**

### 1.4 Can anything be shut down without disconnecting the cell?

**Nothing useful.**

- **The regulator's enable pin is joined to its input** on the board (sheet 4 [2]), and that node comes out on no pad of the plain board. The chip itself draws 120 nA shut down (p. 5 [6]), but it cannot be shut down without cutting a track.
- **The chip's enable line is on a pad.** Seeed's picture shows eight round pads under the board, not four: MTDO, MTDI, MTCK, MTMS, D+, D−, GND and EN [4]. The schematic has EN on that pad, on the reset button, and held up by a 10 kΩ resistor to 3.3 V (R8, sheet 4 [2]).
- **Holding EN low draws more than sleeping does.** The chip itself falls to 1 µA: "Power off: CHIP_PU is set to low level. The chip is shut down." (Table 5-10, p. 68 [7]). But the resistor then carries 3.3 V ÷ 10 kΩ = 330 µA (my sum). A user who tried it on a XIAO measured about that: "it consumes 400uA from the battery even with EN=LOW" [19]. The thread is about the ESP32-C3 board; which board was measured is not said.
- **The charger can be told not to charge** through its IREF pin (p. 3 [5]), which is on no pad either, and is not what is wanted.

### 1.5 What the board draws asleep

| What | Current | Source |
|---|---|---|
| Board in deep sleep | 14 µA | Seeed's wiki [1], as in [`hardware.md`](hardware.md) |
| Board in deep sleep, 3.7 V cell, nothing attached | 18.39 µA | Seeed's data sheet, Table 4-6, p. 47 [3] |
| Board in deep sleep, measured by a third party | 13.4 µA | [`hardware.md`](hardware.md), not reopened |
| Board in "hibernation" | 17.47 µA | Table 4-6 [3] |
| Of which: the chip | 7 to 8 µA | Table 5-10, p. 68 [7] |
| Of which: the regulator | 2.3 µA typical | p. 5 [6]; Table 4-4 [3] |
| Of which: the charger, leaking from the cell | 0.08 µA typical | "BAT Leakage Current without Input", p. 4 [5] |
| Board held in reset | 330 to 400 µA | 1.4 |

What adds to it in a built meter:

- **The screen.** The SSD1306 chip, with its display off, is allowed up to 10 µA on each of its two supplies (Table 12-1, p. 48 [22]). What a whole screen module draws asleep was not found.
- **The sensor.** 0.5 µA shut down ([`addons.md`](addons.md)).
- **The battery warning**, if built. About 2 µA ([`addons.md`](addons.md)).
- **A control held closed.** Each control's pull-up is 45 kΩ ([`addons.md`](addons.md)), so a closed one carries 3.3 V ÷ 45 kΩ = 73 µA (my sum). Controls are open in a meter left alone.

So 18 µA is the floor for a meter that is asleep, and up to about 40 µA is possible (my sum). The figure for a real meter is what [issue 7](https://github.com/laoist/lightmeat/issues/7) is to measure.

### 1.6 What a cell loses by itself

**No maker's figure for the usual loss of a 400 mAh cell was found.** What makers publish are pass limits for the first month after a full charge, and the draw of the protection circuit.

| Cell | Maker's figure | Source |
|---|---|---|
| The cell in the build guide, 400 mAh | Protection circuit: "Supply current ≤7.0 uA" | Section 13, p. 7 [9] |
| The same | After 28 days at 20 °C from full: "Discharge Capacity≥320mAh", so up to 20 % may go | Section 6.1, item 5, p. 3 [9] |
| Another maker, 5200 mAh pack | After a month at 23 °C: 95 % left for the cell, 90 % with its protection circuit | Item 12, p. 4 [10] |
| The same | Protection circuit: "1.0μA to 7.0μA Max." | p. 7 [10] |
| A third maker, 800 mAh | After 30 days at 25 °C: "Residual Capacity>90%" | Item 6, p. 2 [11] |

Set beside the board (my sums, for 400 mAh):

- **The board asleep at 18.39 µA** takes 13 mAh a month, which is 3.3 %, or 161 mAh a year, which is 40 %.
- **The cell's own protection circuit at 7 µA**, its limit, takes 61 mAh a year, 15 %.
- **A cell that loses 5 % in a month** loses 20 mAh, the same as a steady 28 µA.

So the board's sleep current is of the same order as what the cell is allowed to lose by itself, not far above it and not far below. Whether a cell goes on losing at its first month's rate was not found.

### 1.7 A separate charging board wired to the cell

**What it draws from the cell with no USB plugged in:**

| Chip | Draw from the cell | Source |
|---|---|---|
| TP4056 charger | "BAT pin draws less than 2uA current in chip disable mode or in sleep mode" | p. 2 [12] |
| DW01 protection chip, on most TP4056 modules | 3.0 µA typical, 6.0 µA at most | "Supply Current", p. 5 [13] |
| MCP73831 charger, on Adafruit's charging boards | 0.25 µA typical, 2 µA at most, with its input unpowered | "Output Reverse Leakage Current", p. 4 [14] |

A TP4056 module with a protection chip therefore takes about 5 µA and at most 8 µA (my sum), which is 44 to 70 mAh a year, 11 to 18 % of 400 mAh. A board with only an MCP73831 takes at most 2 µA, under 5 % a year. The cell in the build guide has its own protection circuit [9], so a module's second one adds drain and nothing else.

**Size and price**, as listed on 2026-12-16:

| Board | Size | Price | Charge current |
|---|---|---|---|
| TP4056 module with USB-C, DW01A and FS8205A [15] | 28 × 17.3 × 4.9 mm, 2.5 g | €4.02; about $1.30 each in packs of 15 on a marketplace (snippet) | 1 A as sold; changed by swapping one surface-mount resistor |
| DFRobot DFR0668, TP4056X with USB-C [16] | 16.5 × 28 mm | Not shown on the page read | 50, 200 or 500 mA, selectable; how was not read |
| Adafruit 4410, with USB-C, and pads for 5V and VBAT [17] | 24 × 19 × 7.2 mm | $5.95 | 100 mA as sold; 500 mA by a solder jumper |

- **A TP4056 module as sold is set too high for this cell.** The cell's "Maximum Constant Charging Current" is 400 mA and its standard charge is 0.5 C, 200 mA (section 2, items 5 and 6, p. 2 [9]). The module's 1.2 kΩ resistor sets 1000 mA; 3 kΩ sets 400 mA, 5 kΩ 250 mA and 10 kΩ 130 mA (table, p. 3 [12]).

**Two chargers on one cell.** No maker's document was found on joining two different charger chips to one cell.

- **The board's charger is meant to be paralleled with its own kind:** "Using multiple SGM40567s in parallel can increase the charging current." (p. 13 [5]).
- **My reasoning for two different ones:** each limits its own current and stops raising the cell at its own 4.2 V limit, so their currents add while the cell is low and each then ends its charge by its own rule (under 6.5 % of its current for the board's charger [5], a tenth for the TP4056 [12]). The cell is safe if the two currents together stay within its 400 mA. The two charge lights need not agree.
- **Not tried.** See "Not verified".

## 2. The ways of adding a switch

"Off" below is how long the draw named would take to empty a full 400 mAh cell by itself, leaving out the cell's own loss (my sums). A cell on a shelf is the last row.

| | Way | No draw when off | Charges off or on | Both wishes | Draw when off | 400 mAh lasts "off" |
|---|---|---|---|---|---|---|
| A | Switch read by the firmware; off is sleep | No | Yes | Nearly, if 3 % a month is no draw; otherwise not | 18 µA, up to about 40 µA (1.5) | 2.5 years; 1.1 years at 40 µA |
| B | Switch in the cell's lead | Yes | No: only while on | Not | None | As on a shelf |
| C | Switch in the cell's lead, charging board on the cell's side | Yes | Yes | Fully, on paper | 2 to 8 µA, by the board chosen (1.7) | 6 to 23 years: as on a shelf |
| D | Something that cuts off the board and leaves its own charger on the cell | | | Cannot be built without cutting a track | | |
| E | Charging board feeding the XIAO's 5V pin, nothing on the battery pads | Yes | Yes | Fully, on paper | At most 2 µA by the chip's sheet | As on a shelf |
| F | Switch that holds the chip's EN pad low | No | Yes | Not: worse than sleep | 330 to 400 µA | 6 to 7 weeks |
| | A cell on a shelf, nothing connected | | | | At most 7 µA for its protection circuit, plus its own loss (1.6) | Not found |

What each costs:

| | Parts and price | Pins | Room in the case | Joints | Firmware |
|---|---|---|---|---|---|
| A | A small slide switch, about $1 | One that can wake the meter: D9 or D10 | A slot in a wall | 2 or 3 | A new off state; see below |
| B | The same switch | None | A slot in a wall | 2 | None |
| C | The switch and a charging board, $2 to $6 | None | The slot, and a bay about the size of the XIAO's | 6 or 7 | None |
| E | Adafruit's charger add-on, $5.95, and the switch | None | The slot, and a board 20.9 × 17.9 × 7.2 mm | 4, or 8 with a switch of the builder's own; the cell plugs in | None |
| F | The switch | None | A slot in a wall | 2, one on a 1.1 mm pad | None |

A slide switch of the usual small kind is about 8.8 × 3.9 mm and 7.2 mm tall with its lever, and a sibling part is rated 300 mA (distributor's listing, snippet [23]). The meter awake takes about 53 mA by the spec's estimate, and charging about 109 mA (1.1). Where a switch or a second board goes in the tray was not worked out: the case model was not opened.

### A. A switch the firmware reads

**What it gives.** A meter that cannot be woken by a press in a bag, and an "off" the user can see. Charging is untouched, because nothing in the cell's path changes.

**What it does not give.** Any saving. "Off" is the sleep the meter already has: 18 µA for the board, more with the screen and sensor (1.5). The first wish is not met as stated.

**Building it.**

- One pin that can wake the meter. D9 and D10 are free; [`addons.md`](addons.md) keeps D2 for the battery warning.
- Wired with all three legs, the middle one to the pin and the ends to 3V3 and GND, the switch needs no pull-up and carries no current in either position (my reasoning). Wired with two legs to GND and the built-in pull-up, the closed position carries 73 µA for as long as the pull-up is on, so "off" has to be the open position.
- The firmware has to: read the switch at every wake; when it says off, sleep at once with only the switch's pin able to wake it, without lighting the screen; when it says on, leave the switch's pin out of the pins that wake it. The last is forced by the chip: "when we use more than one IO for EXT1 wakeup, it is not allowed to configure different wakeup levels for the IOs" [8], and the switch rests at the level the controls wake on. So a meter switched off while already asleep finds out at the next press, and sleeps again.
- The simulator needs a switch, and the spec's "There is no power switch" goes.

**A variant with no pin and no firmware** (mine, untried): the switch in the one GND wire the four controls share. Off, no control can wake the meter, and it sleeps after its usual 30 seconds. It is a lock, not an off: the screen stays lit until the meter sleeps.

### B. A switch in the cell's lead

**What it gives.** Off is off. The cell sees nothing, not even the charger's 0.08 µA, and the screen, the sensor and the battery warning are cut with the board.

**What it costs.** The second wish. The cell charges only while the switch is on (1.2). With the switch off and USB in, the meter runs from USB, the charge light goes out within half a minute, and nothing says the cell is not charging (1.3).

**Building it.** The switch goes in the cell's red wire: two joints, no pin, no firmware.

**What the firmware should still be checked for**, here and in C and E, from the spec alone, since the code was not opened:

- The switch can cut power at any moment. The spec stores the meter's state "3 seconds after the last change", so a change made in the last 3 seconds is lost.
- A cut during that write could leave a damaged block, and the spec's rule for one is that "the meter starts as new". Whether the store is written so that a cut leaves the old copy whole was not checked.

### C. A switch in the cell's lead, and a charging board on the cell's side

**What it gives.** Both wishes. The charging board is joined to the cell always, so the cell charges with the switch off; the switch cuts everything else.

**Two ways to feed the charging board:**

- **From its own USB-C socket.** The meter then has two sockets: one that charges whether off or on, and the XIAO's, for new firmware, which also charges while on. The case needs a second opening, or the XIAO's socket goes inside.
- **From the XIAO's 5V pin**, one wire to the charging board's 5 V input. One socket does everything. With USB in, the 5V pin carries USB's 5 V; on the cell it carries nothing (1.1). This is the way worth building.

**What it costs.**

- $2 to $6 on a build of about $35, a second board the size of the XIAO in a case that is meant to shrink, and six or seven joints: the cell to the charging board, the charging board to the switch, the switch to the BAT+ pad, GND, and the 5V wire.
- With the switch on and USB in, the board's charger and the new one both charge the cell (1.7). Their currents together have to stay within 400 mA: a board set to 100 to 250 mA does; a TP4056 module as sold, at 1 A, does not.
- With the switch off and USB in, the meter still runs, from USB.

**No pin and no firmware**, with the same two checks as B.

### D. Cutting off the board and leaving its charger on the cell

**The schematic does not allow it.** The place to cut is between the VBAT node and the regulator, and that is inside the board: Q1 and the VIN node, which come out on no pad or pin of the plain board (1.1). The schematic puts VIN on the small connector that the Sense and Plus boards carry for their add-on board [2], which the plain board in the build guide does not have ("1x B2B Connector" is in the wiki's table for those two only [1]). The regulator's enable pin is tied to its input (1.4).

What can be done from outside the board is C and E: leave the board's charger where it is, and put a second charger where the cell is.

### E. As Adafruit's charger add-on does it

Adafruit sells a charger add-on for its board of the XIAO's size and shape [18]. It is the one ready-made arrangement found that gives both wishes.

- **How it is joined.** The cell plugs into the add-on. Its charger, an MCP73831 at "200mA max", is fed from the board's 5V pin; the cell feeds the board back through the same pin: "the battery will reverse charge into the 5V port via a Schottky diode". Its slide switch is in that path.
- **Both wishes, by its maker's word.** "Charging occurs only while the QT Py is plugged into USB, and will happen regardless of the status of the slide switch." The switch "turns the BFF on or off, but only when the QT Py is NOT plugged into USB power". Its latest revision has pads for a switch elsewhere.
- **On this board** the cell would not go on the battery pads at all, so the joint the build guide warns can destroy the board goes away, and only one charger ever meets the cell. Seeed allows the 5V pin as an input through just such a diode: "you must have some sort of diode (schottky, signal, power) between your external power source and this pin with anode to battery, cathode to 5V pin" [1].
- **What it costs.** $5.95; 20.9 × 17.9 × 7.2 mm; the diode's drop off the cell's voltage all the time the meter runs.
- **And a higher sleep current while switched on**, because the cell is then on the VBUS node. Its 100 kΩ resistor takes about 35 µA (my sum, at 3.5 V), and the board's own charger is powered with nothing to charge, a state its data sheet rates between 15 and 110 µA (p. 4 [5]). A meter left switched on and asleep might draw 70 to 165 µA (my sum, not measured), which empties 400 mAh in 3 to 8 months where today's sleep takes 2.5 years.

### F. Holding the chip in reset

Suggested on Seeed's forum, and measured there at 400 µA [19]. It draws twenty times what sleep does (1.4). **No.**

### What comparable open hardware does

- **An open shoe-mount meter on an ESP32-C3 board** lists a slide switch (SS12D07), a separate "LiPo charging board" with a TP4056 suggested, and a cell with a protection circuit [20]. Its page does not say where the switch is wired. With a charging board separate from the processor board, the plain place is between the two, which is C.
- **An open meter on its own circuit board** has its charger and a transistor power path on the board and names no switch [20].
- **Seeed's carrier boards for the XIAO** have a power switch, by a user's account in the BAT+ lead, which is B [19][24].
- **A maker's own ESP32-S3 boards** put a load switch chip after the charger, held on by the firmware, so that a button turns the board on and the firmware turns it off [21]. It needs the charger ahead of the switch, which on a XIAO again means a second charger.

## 3. Recommendation

1. **Measure the sleeping meter first**, screen and sensor attached. It is already owed under [issue 7](https://github.com/laoist/lightmeat/issues/7). If it is near 18 µA, sleep costs about 3 % of the cell a month, and a cell that sat untouched may have lost as much by itself.
2. **If the first wish is meant as stated, build C fed from the 5V pin.** It is the only way found that gives both wishes, keeps one USB socket, keeps today's sleep current while the meter is on, and asks nothing of the firmware. Use a charging board set to 100 to 250 mA. Try the two chargers together on a bench before it goes in the build guide.
3. **If the bench says no to two chargers, E** does the same with one charger, at the price of a hungrier sleep while switched on.
4. **If a second board is too much for the case, the wishes cannot both be met.** B gives a true off and charges only while on. A keeps charging as it is and gives a lock, not an off.

A alone is not recommended as an answer to the question asked: it changes what wakes the meter and nothing about what the cell supplies.

## 4. Questions only the owner can answer

1. Is about 18 µA, which is 3 % of the cell a month and 40 % a year, a continual draw worth a second board to remove? A cell left on a shelf is allowed by its maker to lose more than that in its first month.
2. How long should a switched-off meter keep its charge: a season, or years? Sleep gives 1 to 2.5 years on paper; a true off gives whatever the cell gives.
3. Is "switch it on to charge it" acceptable? If so, B is two joints and nothing else.
4. Is a second board the size of the XIAO acceptable in a case that is meant to shrink?
5. Should the switch also stop the meter running on USB? None of these does: with USB in, the board is powered whatever the switch says.
6. Where does the switch go: an edge, or the back face with the controls?

## 5. Not verified

- **Anything on real parts.** No current was measured and no circuit was built.
- **Two chargers on one cell** (C). No document covers a SGM40567 beside a TP4056 or an MCP73831. The reasoning in 1.7 is mine.
- **The board's charger and its "resistive voltage drop compensation"**, which can raise its limit by about 2 %, once, if its output falls more than 2.2 % when it stops charging (p. 12 [5]). Whether a switch's resistance or a second charger could set that off was not worked out. The cell's own protection circuit acts at 4.25 V ± 0.05 [9].
- **The board's charger powered with no cell** (E, and B with USB in). What it draws and whether its light blinks are not in any document read.
- **Adafruit's add-on on a XIAO.** Its page names only Adafruit's own board. Its schematic was not opened, so the diode's drop, its voltage divider's resistors and anything else it leaves on the cell are unknown. The divider is on pin A2 and can be cut off by a trace on the board [18].
- **The charge current on a given board**: 110 mA by the schematic, about 100 mA by Seeed's data sheet, 50 mA in the wiki's table.
- **Whether the schematic read is the plain board's.** Its sheets are titled for the Sense. Boards made before its date may differ; its revision list says not in the power parts.
- **A cell's usual self-discharge**, and its rate after the first month. Only pass limits were found, and none for a 400 mAh cell but the build guide's own.
- **The screen module's sleep current.** Only the driver chip's limit was read.
- **The DW01 data sheet's maker.** The copy read names none.
- **Prices and sizes of slide switches**, beyond one listing seen as a snippet; the Adafruit one was out of stock.
- **The firmware and the case model.** Neither was opened. What A asks of the firmware, and the two checks under B, are from the spec.
- **A diode across the switch**, to let charge in and not out, and **a transistor that closes the lead whenever USB is present**. Both are mine, neither was found in any source, and neither was worked out: the first costs the diode's drop off the full cell and its leakage back, the second two small surface-mount parts on wires.

## Sources

Read as text extracted from the page or PDF unless marked: (s) through a summarising fetch, (n) search snippet only.

1. https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
2. Seeed's schematic for the board, four sheets, dated 2026-02-10, looked at as pictures and read as text: https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/new-res/202003751_XIAO%20ESP32S3_v1.4_SCH_260226.pdf.pdf
3. Seeed Studio XIAO ESP32-S3 Series Datasheet, version 1.0, 2026-11-03: https://files.seeedstudio.com/wiki/XIAO/Seeed_Studio_XIAO_ESP32-S3_Series_Datasheet-26.11.3.pdf
4. https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/img/XIAO_ESP32-S3_back_pinout.png (looked at as a picture)
5. SG Micro SGM40567 data sheet, October 2022, rev. A: https://www.sg-micro.com/rect/assets/e95e555a-a8a2-4761-b86a-6554dff2d8ed/SGM40567.pdf
6. SG Micro SGM6029 data sheet, November 2022, rev. A.1: https://www.sg-micro.com/rect/assets/3323f5dc-718f-4b81-b820-398ddb702989/SGM6029.pdf
7. ESP32-S3 Series Datasheet v2.2: https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf
8. https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/sleep_modes.html (s); the passage quoted was checked against the page's text
9. PKCell LP801735, 400 mAh, specification of 2016-11-29, as hosted by Adafruit for its product 3898: https://cdn-shop.adafruit.com/product-files/3898/3898_specsheet_LP801735_400mAh_3.7V_20161129.pdf
10. Honcell HCP953998NZC, 5200 mAh pack, data sheet of 2022-05-07, in a copy on a chip maker's forum: https://e2e.ti.com/cfs-file/__key/communityserver-discussions-components-files/196/DATASHEET_2D00_HCP953998NZC_2D00_3.7V-5200MAH_2D00_PACK2022.pdf
11. Cellevia LP453350, 800 mAh, specification, in a distributor's copy: https://www.tme.eu/Document/a7b08ab1344dc6fda65cb481321a84f3/cel0046-new.pdf
12. NanJing Top Power TP4056 data sheet, three pages, in a retailer's copy: https://dlnmh9ip6v2uc.cloudfront.net/datasheets/Prototyping/TP4056.pdf
13. DW01 data sheet, maker not named in the copy, as hosted by a distributor: https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/7158/5272_DW01.pdf
14. Microchip MCP73831/2 data sheet, DS20001984H: https://ww1.microchip.com/downloads/en/DeviceDoc/MCP73831-Family-Data-Sheet-DS20001984H.pdf
15. https://www.open-electronics.org/?p=48075 (s); marketplace pack prices (n)
16. https://wiki.dfrobot.com/dfr0668/ (s)
17. https://www.adafruit.com/product/4410 (s)
18. https://www.adafruit.com/product/5397 and https://learn.adafruit.com/adafruit-qt-py-charger-bff/pinouts (s); the passages quoted were checked against the pages' text
19. https://forum.seeedstudio.com/t/where-to-add-a-power-on-off-switch-to-an-esp32c3-board-with-battery/275730 (s)
20. https://github.com/mhhy2507/compact-hotshoe-lightmeter (s) and https://github.com/dimadl/lightmeter-mini (s)
21. https://www.revk.uk/2026/02/battery-powered-board.html (s)
22. Solomon Systech SSD1306 data sheet, rev. 1.1, April 2008, as hosted by Adafruit: https://cdn-shop.adafruit.com/datasheets/SSD1306.pdf
23. https://www.lcsc.com/product-detail/C22355741.html (n) and https://www.adafruit.com/product/805 (s)
24. https://wiki.seeedstudio.com/Grove-Shield-for-Seeeduino-XIAO-embedded-battery-management-chip/
