# Charging research: how the meter can know that it is charging, and where it should say so

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-18 for [issue 72](https://github.com/laoist/lightmeat/issues/72), to answer three wishes: a charging symbol while the power switch is at off, a charging symbol while the meter is on, and a way to tell a charging fault, where the charger is connected and the cell is not charging. It is research only. Nothing here is built, and nothing here has been tried on real parts: no board has been built, so every figure is a maker's or a sum.

How the claims were checked. Every claim about the board comes from a document opened on the day: Seeed's schematic, looked at as pictures [2], Seeed's data sheet for the XIAO ESP32-S3 series [3], its wiki page [1] and its picture of the board's front [4]. The chips are from their makers' data sheets, read as extracted text and cited by section, table and page: the charger [5], the diode beside it [6], and Espressif's chip [7]. What the chip's software can do is from Espressif's own guides and source [8][9][10][11]. The other chargers and the fuel gauge in section 3 are each from their maker's data sheet [12] to [17], and the screen's panel from one maker's [18]. A maker's statement is quoted or cited; "my sum", "my reading" and "my reasoning" mark what is mine. What [`power-switch.md`](power-switch.md) and [`addons.md`](addons.md) already establish is used, and checked again where this file leans on it.

The meter is not to be tied to this board: a board of the project's own, or another bought one, is expected later. So each wish is answered twice, for this board in section 2 and for any board in section 3.

## Headline

**The meter can know that USB power is in. On this board it cannot know that the cell is charging.** Those are two things, and the board gives the firmware only the first, and only with two added resistors.

- **USB power, yes: two resistors from the 5V pin to D2.** The 5V pin is USB's 5 V by the schematic, and D2 can read it and can wake the chip from its sleep. The ticket's guess holds, with one correction: the resistors have to be thousands of ohms and not the millions the battery's pair uses, because without USB the 5V pin is held down only weakly, against a leak through a diode on the board (1.2).
- **The charger's own word, no.** The chip is an SGM40567. Its one status line blinks while it charges, and it is joined to nothing but the red light. It is on no pin and no pad (1.5).
- **A fault, no, on any wiring of this board.** The charger chip has no fault signal at all: no timer that gives up, no temperature input, no "power is good" line. Its line says "I am charging" and "I have just finished", and nothing else (1.5).
- **So a symbol on this board can truly say "the meter has power from outside", and not "charging".** A plug, not a battery filling up. With the battery's voltage, which the meter already reads, it can add "and the battery reads full", which a meter with no cell at all would also show (1.6).
- **A board of the project's own can do all three properly** with a charger chip that brings out its state on steady lines. Microchip's MCP73871 and TI's BQ25185 both say "fault" on their pins; this board's chip, the MCP73831 and the TP4056 do not (3.2).
- **One thing wants measuring before anything is built:** what the 5V pin sits at on the cell alone, cold and warm. Seeed says "no voltage". The diode's own data sheet suggests a few tenths of a volt at room temperature and more in warmth (1.2).

## 1. The facts

### 1.1 What the board has

From sheet 4 of Seeed's schematic [2], as in [`power-switch.md`](power-switch.md), looked at again:

| Net | What is on it |
|---|---|
| VBUS | The USB socket's 5 V, the 5V header pin, the charger's input (U4, VIN), a 1 µF capacitor at the charger (C25) and another at the transistor (C10), the gate of the transistor Q1 with a 100 kΩ resistor to GND (R9), the anode of a Schottky diode (D2 on the schematic, an LMBR4010BST5G; not the header pin D2), and a 10 kΩ resistor (R11) to the red light |
| VBAT | The BAT+ pad, the charger's output (U4, BAT), a 1 µF capacitor (C26), one end of Q1 |
| VIN | The other end of Q1, the diode's cathode, the regulator's input |
| CHGO | The charger's status pin (U4, nCHG) and the red light's cathode. Nothing else |

- **The charger is an SGM40567-4.2XG/TR**, by the schematic [2] and by Seeed's data sheet (Table 4-3, p. 45 [3]). Its sixth pin, F, is joined to GND, which sets its limit to 4.2 V ("Device Selection Table", p. 2 [5]).
- **With USB in, the meter runs from USB and not from the cell.** "When USB is connected, VBUS supplies the system through the Schottky-diode path and supplies the battery charger. The P-channel MOSFET isolates the battery path from the system input." (section 4.1.2, p. 41 [3]). So a screen lit through a charge takes nothing from the cell and does not slow the charge: the charger has its own way to the cell. Seeed measured 155.53 mA from USB with the board awake and charging, and 51.82 mA awake and not charging (Table 4-2, p. 42 [3]).
- **The chip itself has no pin for USB's 5 V.** Its USB function is two pins, D− and D+ (Table 2-7 and Table 2-8, p. 24 [7]).
- **The schematic's sheets are titled "XIAO ESP32-S3-Sense", revision V1.3, dated 2026-02-10.** Seeed links the file as the plain board's, v1.4, and its first sheet names its file `XIAO ESP32S3_V1.5.kicad_sch` [2]. The revision list changes no power part. Which revision a bought board is cannot be told from here.

### 1.2 Is the 5V pin live only while USB is in?

**Nearly. With USB in it is USB's 5 V. Without, it is pulled down to GND through 100 kΩ, against a leak.**

- **Seeed says it is dead on the cell.** "When you use battery power, there will be no voltage on the 5V pin." ("Battery Usage" [1]). And of the pin with USB in: "The VBUS pin on the header mirrors the USB 5V rail. When USB is connected, it provides 5V output for external peripherals." (section 4.3.1, p. 44 [3]).
- **The schematic agrees in kind.** The cell cannot feed VBUS forwards: the only part between them is the diode, which points from VBUS to VIN, and R9 pulls VBUS to GND [2]. "R9 (100kΩ) pulls the gate to GND when VBUS is absent" (section 4.3.2, p. 45 [3]).
- **But the diode leaks backwards, into that 100 kΩ.** On the cell the diode has the cell's voltage across it the wrong way round. Its maker allows up to 30 µA of reverse current at 10 V and 25 °C (section 5, p. 1 [6]), and its typical curve, read off a log scale, is about 3 to 10 µA at the 3 to 4 V a cell gives, and about 200 to 500 µA at 85 °C ("IR vs. VR", p. 2 [6]). Through 100 kΩ, 3 to 10 µA is 0.3 to 1.0 V on the 5V pin (my sum). At 30 µA it would be 3 V. In warmth the pin could sit near the cell's own voltage: it cannot go higher, since the leak comes from the cell.
- **A sum that fits.** Seeed measured 18.39 µA for the board asleep (Table 4-6, p. 47 [3]). The chip is 7 to 8 µA, the regulator 2.3 µA and the charger 0.08 µA ([`power-switch.md`](power-switch.md), 1.5). That leaves 8 to 9 µA unnamed (my sum), which is the size of this leak. It is not proof.
- **So "no voltage" is to be measured, not taken.** Not known until tried on a board ([#7](https://github.com/laoist/lightmeat/issues/7)): what the 5V pin reads on the cell alone, at room temperature and warm.

**What it takes to read it on a pin.** Espressif describes exactly this, for a device with its own power that has to know when USB arrives: "On the ESP32-S3, this will require using a GPIO to act as a voltage sensing pin", by "a resistor voltage divider that outputs (0.75 x Vdd) if VBUS is 4.4 V" ("Self-Powered Device" [10]). 0.75 × Vdd is the least voltage the chip is sure to read as high (VIH, Table 5-4, p. 65 [7]).

- **Two resistors**: one from the 5V pin to the reading pin, one from the reading pin to GND. Espressif's rule asks for 0.75 × 3.3 ÷ 4.4 = 0.5625 of the 5V pin's voltage at the reading pin (my sum).
- **A worked pair, mine and untried: 7.5 kΩ above and 10 kΩ below**, which gives 0.571. USB at 4.4 V reads 2.51 V, just over the 2.475 V that is surely high. At 5.0 V it reads 2.86 V. At 6.0 V, the most the board's USB input allows, it reads 3.43 V, under the 3.6 V the board allows on a pin (Table 6-1, p. 66 [3]). All my sums.
- **Why thousands of ohms and not millions.** The pair is also a second pull-down on the 5V pin: 17.5 kΩ beside R9's 100 kΩ is 14.9 kΩ. Against a 10 µA leak that holds the 5V pin at 0.15 V and the reading pin at 0.09 V, far under the 0.825 V that is surely low (VIL, Table 5-4 [7]). The reading pin stays surely low up to a leak of about 97 µA, which by the typical curve is somewhere about 50 to 65 °C (my sums, between two curves on a log scale). Two resistors of 1 MΩ, as the battery's pair has, would leave R9 alone to hold the pin down, and a leak of about 15 µA would already lift the reading pin out of "surely low" (my sum).
- **What it draws.** With USB in, 5 V ÷ 17.5 kΩ = 0.29 mA, from USB and not from the cell. On the cell the pair has no supply of its own: only the diode's leak runs through it, and that leak runs today, through R9. At room temperature the pair should add nothing that can be measured. In heat it lets more leak through than R9 alone would: R9 alone caps it near 40 µA, the pair at up to about 280 µA (my sums, a cell's voltage over each resistance).
- **How quickly it falls when the cable is pulled.** The 2 µF on VBUS empties through 14.9 kΩ, a time constant of 30 ms, so the reading pin is surely low in about 40 ms (my sum).

### 1.3 The two pins nothing uses

D2 is the chip's GPIO3 and D6 is GPIO43 (the pin map under "Hardware Overview" [1]).

| Pin | Read a voltage | Read a level while awake | Wake the chip from deep sleep | Catch |
|---|---|---|---|---|
| D2 (GPIO3) | Yes, ADC1_CH2 | Yes | Yes, RTC_GPIO3 | Strapping pin, ignored unless an eFuse has been burned; no pull resistor of its own at reset; driven low for about 60 µs at power-up |
| D6 (GPIO43) | No | Yes | No | The chip's serial transmit pin: it is driven at every start-up |

- **D2 reads a voltage.** Table 2-8 "Analog Functions" gives GPIO3 as ADC1_CH2 (p. 24 [7]), and Seeed's own table gives D2 as "ADC1_CH2" and "A2 / RTC / Strapping" (Table 3-2, p. 31 [3]).
- **D2 wakes the chip.** GPIO3 is RTC_GPIO3 (Table 2-6 "RTC Functions", p. 23 [7]) on the VDD3P3_RTC supply (Table 2-1, p. 16 [7]). Seeed lists D2 as "EXT0 / EXT1 / Touch" (Table 5-20, p. 63 [3]).
- **D2 as a strapping pin.** "The strapping pin GPIO3 can be used to control the source of JTAG signals during the early boot process. This pin does not have any internal pull resistors and the strapping value must be controlled by the external circuit that cannot be in a high impedance state." (section 3.4, p. 34 [7]). Table 3-5 (p. 35) has GPIO3 "Ignored" in every row but the two where EFUSE_STRAP_JTAG_SEL is 1, and there it chooses only where a debugger connects.
- **Seeed now says the eFuse is not burned.** "D2/GPIO3 is the JTAG signal-source strapping pin. It is sampled only when EFUSE_STRAP_JTAG_SEL is burned. This eFuse is not burned by default." (section 3.5.1, p. 36 [3]). [`addons.md`](addons.md) had this as not verified. It is now a maker's statement. It is still not seen on a real board: `espefuse.py summary` shows it (#7).
- **The two resistors suit a strapping pin.** They hold D2 at a level and never leave it to float, which is what Espressif asks of whatever is on GPIO3. The 60 µs low pulse at power-up (Table 2-2, p. 18 [7]) drives into 7.5 kΩ and harms nothing (my reasoning).
- **D6 cannot read a voltage and cannot wake the chip.** Tables 2-6 and 2-8 have no row for GPIO43 (pp. 23 to 24 [7]), and it is on the VDD3P3_CPU supply (Table 2-1, p. 17 [7]). Seeed: "Digital domain pins D6, D7, D11, D12, D13, D14, and D15 do not possess RTC capabilities. These pins cannot be used for EXT0/EXT1 wakeup" (section 5.13, p. 64 [3]).
- **D6 could read a level while the meter is awake.** It is an ordinary pin once the firmware runs. At start-up it is the chip's serial output and is driven ([`addons.md`](addons.md), section 1), which into resistors of thousands of ohms is harmless (my reasoning, untried).

### 1.4 Can the chip's own USB port say that a cable is in?

**From a computer, yes, while awake. From a plain charger, never.**

- **Espressif says so in as many words.** Of its function that asks whether the port is connected: the port "is considered 'connected' so long as it is receiving SOF packets from the host", and "Having the USB port connected to a power bank will never be considered as connected (due to the lack of SOF packets)." (the comment on `usb_serial_jtag_is_connected` [9]). A charger sends no such packets either.
- **Asleep it sees nothing at all.** "When entering Deep-sleep, both the USB Serial/JTAG controller and the USB PHY are powered off" ("Sleep Mode Considerations" [8]). The one way of waking by USB that the guide lists is "by High-Speed USB-OTG", and "Wakeup caused by USB HS (light sleep only)" [11]. This chip's port is a full-speed one (section 4.2.1.7, p. 55 [7]).
- **So it cannot serve any of the three wishes.** It could tell the diagnostics screen that a computer is on the other end, which nobody has asked for.

### 1.5 What the charger says, and where

**One line, nCHG. It blinks while charging, holds for 51 seconds when done, and then lets go. It never says "fault".**

- **The maker's words.** "Charge Status Indication. Period T = 1280ms when the battery is charging, this pin sinks current intermittently in T/8. When charging is complete, this pin sinks current continuously for 40 indication cycles, that is 51.2s, then the nCHG is high impedance." (pin description, p. 3 [5]). The table has 160 ms low in every 1280 ms, and 51.2 s (p. 5 [5]).
- **Seeed's account of the light matches.** "The red CHG LED blinks while the battery is charging. After charging completes, it stays on for about 51 s and then turns off. With USB connected and no battery, it lights briefly and then turns off." (section 4.3.2, p. 45 [3]). Its wiki has the light going off "after 30 seconds" with no battery [1]. The two do not agree on that time.
- **No fault is described anywhere in the data sheet.** Read whole, it has no fault state, no line that says power is good, no input for the cell's temperature, and no timer that stops a charge that is going nowhere. Its one timer ends a charge as complete: full is "after the charging current is less than 6.5% × ICHG", or once the output has been over 98.5 % of the limit for 44 minutes (p. 11 [5]). Its one protection is to cut the current when the chip itself passes 130 °C (p. 11 [5]). So a cell that never rises would be blinked at for ever (my reading: the sheet names nothing that ends it).
- **"Not charging" has many causes and one look.** The line is let go when the charge is complete, when there is no cell, and when USB is out. It is the same dark light each time.
- **Where it is: on the red light, and nowhere else.** The net CHGO joins the chip's pin to the light's cathode; the light's other end goes through 10 kΩ to VBUS [2]. It reaches no header pin and none of the pads under the board. The chip is 0.92 × 1.16 mm with its six contacts underneath (the package drawing after p. 13 [5]). The light is on the board's top face, between the Reset button and D0 (Seeed's picture, "CHARGE_LED" [4]).
- **Could a builder reach it?** Only by soldering a wire to one end of the light itself, a surface-mount part whose size was not looked up. That is not a joint for a build guide. And the line is not fit for a pin as it stands: let go, it rests near USB's 5 V through the light and the 10 kΩ, over the 3.6 V a pin allows, so it would want resistors of its own (my reasoning).
- **The maker does expect a processor to read it.** "When using IO to read the charge state, the capacitor can be directly connected in parallel with nCHG, and the capacitor can be kept in the output state during the period when nCHG is not driven (high impedance), which is convenient for reading." (p. 13 [5]). On this board the light's resistor would fill such a capacitor again between blinks, so a reader would have to watch the line for 1.28 seconds and look for a blink (my reasoning).

### 1.6 What the cell's voltage can say once USB is known to be in

The meter already reads the BAT+ pad on D10, good to about a tenth of a volt (the spec, "Known risks"). That pad is the charger's output (1.1), so with USB in it reads the cell with the charger on it.

| What is true | What the pad should read | Source |
|---|---|---|
| Charging, cell not yet full | The cell's voltage, raised a little by the charge, rising over hours | 109 mA by the chip's formula, about 100 mA by Seeed ([`power-switch.md`](power-switch.md), 1.1) |
| Charge just finished | 4.2 V: 4.166 to 4.234 V | "Maximum Charging Voltage", SGM40567-4.2, p. 4 [5] |
| Left on USB after that | Held at 96 % of the limit, 4.03 V: 4.007 to 4.061 V | "Output Voltage Fold-Back Holding", 95.4 to 96.7 %, p. 4 [5]; my sums |
| No cell at all | The same 4.03 V, since the charger judges an empty pad full at once and then holds it | My reading of p. 11 to 12 [5], as in [`power-switch.md`](power-switch.md), 1.3. Not observed |
| USB in, charger not charging a cell that is not full | The cell's own resting voltage, not rising | My reasoning: the meter runs from USB (1.1), so nothing empties the cell either |

- **"Reads full" can be said.** With USB in, a pad at about 4.0 V or more is a cell that is full or nearly, or no cell. The line would have to be set on a bench, because 4.03 V less the pin's tenth of a volt is 3.93 V.
- **A full cell cannot be told from no cell** by the voltage. Nor, as far as the documents go, from a cell whose lead has come off. What tells them apart is pulling the cable: a meter with no cell goes dark.
- **"Charging" can only be inferred**, from USB in and a voltage that is under full and rising. How fast it rises decides how soon that can be said. From the discharge curve the spec uses, a quarter of the cell's charge moves it about 0.11 V in its flat middle; at 109 mA a quarter of 400 mAh takes 55 minutes; so about 2 mV a minute (my sum, and from a discharge curve, which a charge need not follow). How steadily the pin reads from one minute to the next is not known (#7).
- **"Not charging" can be inferred the same way, slowly.** USB in, the pad under full, and no rise. In the flat middle that takes a quarter of an hour or more to be sure of. At the worst, a whole charge is 400 ÷ 109 = 3.7 hours of steady current and then a tail whose length no document gives (my sum), so a meter on USB for much longer than that and still under 4.0 V has a fault.

### 1.7 Waking on power from outside

A symbol while the meter is switched off needs the chip woken by the plug. Nothing wakes it today: the plug resets nothing, and the chip sleeps on.

- **Looking by the clock is too dear.** A switched-off meter that woke by its timer to look at the 5V pin would start the chip afresh at each look, at the 35.08 mA Seeed measured for the board running (Table 4-6, p. 47 [3]), against the 18 µA it sleeps at. How long a start takes was not looked up, so no figure is worked out: a start of a tenth of a second every ten seconds would already be twenty times the sleeping current (my sum).
- **A pin that can wake the chip is the way, and D2 is the only free one** (1.3).
- **The chip's two ways of waking on a pin.** One, "ext0", watches one pin for one level. The other, "ext1", watches several, and "when we use more than one IO for EXT1 wakeup, it is not allowed to configure different wakeup levels for the IOs" ("External Wakeup (ext1)" [11]). Today the controls use the second, to wake on low, and the power switch uses the first, at a level of its own ([ADR 0006](../adr/0006-the-power-switch-is-read-by-the-firmware.md)).
- **Switched off, there is room.** The controls are not armed, so the second way is free, and the plug wakes the chip on a high level, as the switch does.
- **Asleep and switched on, there is room only by moving something.** Three things would wake it: the controls and the switch going low, and the plug going high. The switch could join the controls, both being low, which frees the first way for the plug (my reading of [11], untried). Espressif's guide also lists a third way for this chip, "GPIO Wakeup from Deep-sleep", with a level for each call [11]; whether it can be armed beside the other two was not found.
- **A pin held between high and low through a sleep** may raise the chip's own current. Espressif's nearest word is about another case ([`addons.md`](addons.md), section 3). The resistors in 1.2 are chosen to hold D2 near 0 V on the cell. Not known until measured (#7).

## 2. The three wishes on this board

### 2.1 A symbol while the power switch is at off

**It can, with two resistors: 5V pin to D2, D2 to GND.**

- **What happens.** Switched off, the chip is armed to wake on D2 going high. The plug wakes it. The firmware finds the switch at off and power from outside, lights the screen with the symbol alone, and leaves the controls dead, as off has them. When D2 goes low the screen goes dark and the meter is off again.
- **What the symbol would truly mean: "the meter has power from outside."** Not that the cell is charging, not that there is a cell. A plug says that. A battery with a lightning bolt says more than the meter knows.
- **It need not sleep while it shows.** The cell supplies nothing while USB is in (1.1), so being awake through a charge costs the cell nothing.

### 2.2 A symbol while the meter is on

**It can, with the same two resistors, and no waking is needed.** The firmware reads D2's level as it reads its controls. The place is the one the spec has already given the battery's mark: the top right corner, taking turns with the rated ISO.

- **If this wish alone were granted, D6 would do**, since an awake meter only has to read a level (1.3). That would leave D2, the last free pin that can wake the chip or read a voltage. With the first wish granted too, D2 does both and D6 stays free.
- **A second form, "reads full", is possible** (1.6): on outside power, and the pad at about 4.0 V or more. It would also show on a meter with no cell. Nobody has asked for it.
- **Asleep and switched on** is a third case, between the two wishes. The plug could wake the meter there too (1.7), or leave it dark until a control wakes it. The build ticket would have to say which.

### 2.3 A way to tell a charging fault

**It cannot, in the sense meant: no signal on this board says "fault".** The charger chip has none to give (1.5), and its one line is out of a builder's reach.

**What it can do is show the evidence, on the diagnostics screen.** The battery's page already shows the voltage. With the two resistors it can also say whether power from outside is in, and for how long it has been. A builder who sees an hour on USB and a voltage that has not moved has found a fault. The meter giving that verdict itself, "not charging", is a rule with two numbers, how little a rise and over how long, that only a bench can supply (1.6, #7).

### 2.4 What each costs

| | Symbol while off | Symbol while on | Fault, as evidence on the diagnostics screen |
|---|---|---|---|
| Added parts | Two resistors, three joints: the 5V pin, D2 and GND | The same two, shared | None beyond the two |
| Room | Not worked out: the case model was not opened. The 5V pin and GND are on one side of the board and D2 on the other, so one resistor or its lead crosses the board. There is no room under it ([#27](https://github.com/laoist/lightmeat/issues/27)) | The same | None |
| Pins | D2, the last free pin that can wake the chip. D6 is left | D2; or D6 if the first wish is refused | None |
| Current asleep, on the cell | Nothing that can be measured at room temperature, by the diode's curve; more leak in heat (1.2). A pin between levels may add (1.7). Not known until measured | None while awake; the same asleep, since the parts are the same | None |
| Screen lit through a charge | Hours at a time on the same few dots. Nothing from the cell | Only while the meter is awake, as now | None |
| ADR 0006's "only the switch ends it" | No longer true as written: power from outside ends the sleep too, to show the symbol. The controls still do nothing | Untouched | Untouched |
| Firmware and docs | A fourth way of waking and what follows a refusal of it, a screen with one symbol, a plug in the simulator, the spec, the glossary's "Power switch" and "Armed", the guide and its pictures | One more piece in a corner, the simulator's plug, the spec, the guide | Rows on one page, and a count of time that is not stored |

- **The lit screen.** A charge is about four hours from empty (1.6). A panel of this kind is rated by one maker at 10 000 hours to half its brightness, at 100 cd/m² with half its dots lit (Univision's UG-2864HSWEG01, section 5.2 [18]). Whether the module in the build guide carries that panel is not known. A hundred charges would put 400 hours on the symbol's dots and none on the rest, 4 % of that life (my sum), and uneven wear is what shows on such a screen. A symbol that is small, dim and moved a few dots now and then spreads it; one shown only for some seconds after the plug goes in avoids it.
- **A false "plugged in".** If the 5V pin rises in heat with no cable in (1.2), a switched-off meter would wake and light its screen on the cell. The resistor values guard against it on paper. It is the reason to measure the pin before building.
- **A meter built without the two resistors** has nothing on D2, and what a bare pin reads is not known. With the pin's own pull-down on, it would read "no power from outside", which is the safe answer; that pull-down, 45 kΩ typically (Table 5-4 [7]), then becomes part of the divider and the values have to allow for it (my reasoning).

### 2.5 The low mark while USB is in

Today's rule, from the spec: the battery is low from a reading under 3.50 V until a reading of 3.60 V or more, so a low cell on its charger says low for its first minutes.

- **That is true of the cell, and should stay.** The cell does read low. Hiding the mark while USB is in would say the battery is not low when it is, and pulling the cable would bring the mark back within a second.
- **What is no longer true is the mark's warning.** "Low" warns that the meter will soon go dark. On USB it will not: it runs from USB (1.1).
- **So the plug should stand with the low mark and not in place of it.** Together they say what is so: the battery reads low, and the meter is on outside power. The low rule itself needs no change and need not know about USB.
- **The mark may clear sooner on USB than the cell deserves**, since the charge lifts the reading, and come back when the cable is pulled early. The spec already says so.

### 2.6 A window over the red light

A window in the case over the board's red light costs no pin and no part, and it shows the one thing the firmware cannot get: the charger's own word. Through it a user would see a short blink every 1.28 seconds while the cell charges, a steady light for 51 seconds when it finishes, and then nothing (1.5). The dark light is the catch: it is the same for a full cell, no cable, no cell and a charge that never began. The light is also faint, behind a 10 kΩ resistor: about 0.3 mA if the light drops 2 V (my sum; the 2 V is my assumption). It stays a question for the case (#27).

## 3. Not only this board

### 3.1 What the meter would want of any board

- **A line that says power from outside is present**, steady, at a logic level, held firmly both ways, on a pin that can wake the chip from its deepest sleep. A charger's "power is good" output is that. A divider on a net that floats, as here, is the least that works.
- **The charger's state on one or two lines, as steady levels**, on pins the firmware can read while awake. They need not wake it. At the least charging and not charging; better a chip that also says fault, and that tells "no battery" from "full".
- **The cell's voltage on a pin that reads a voltage**, as now.
- **The meter fed from outside power while that is present**, as this board does, so that a lit screen neither drains the cell nor keeps the charge from ending. A charger ends a charge when its current falls (6.5 % of the set current here [5]); a meter drawing from the charger's output would hold that current up. That last step is my reasoning.
- **Nothing on the cell while switched off that is not needed.** Any added chip's own draw is weighed against the 18 µA the board sleeps at.

### 3.2 What common charger chips bring out

Each row is from the maker's data sheet.

| Chip | Status lines | Charging | Done | Fault | Power good | No battery |
|---|---|---|---|---|---|---|
| SG Micro SGM40567, this board's [5] | nCHG | A blink, low 160 ms in every 1.28 s | Low for 51.2 s, then let go | Not said | No line | Not said: Seeed has the light on "briefly" [3] |
| Microchip MCP73831 [12] | STAT, with three states | Low | High | Not said | No line | Let go, the same as shut down (Table 5-1, p. 15) |
| NanJing Top Power TP4056 [13] | CHRG and STDBY | CHRG low | STDBY low | Both let go, the same as "Vin too low" and "no battery" | No line | Both let go; or with a capacitor on the output, STDBY low and CHRG flickering (p. 3) |
| TI BQ24074 [14] | CHG and PGOOD | CHG low | CHG let go | CHG "Flashing at 2 Hz" when the safety timers expire | PGOOD low while the input is in range (Tables 9-1 and 9-2, p. 28) | Not read |
| Microchip MCP73871 [15] | STAT1, STAT2 and PG | Low, let go, low | Let go, low, low | Low, low, low, for a temperature or a timer fault | PG low | Let go, let go, low: its own row (Table 5-1, p. 25) |
| TI BQ25185 [16] | STAT1 and STAT2 | High, low | High, high | Low, high for a fault that can pass; low, low for one that cannot | No line: "charger in sleep mode" shares the row for done | STAT2 toggles (Table 6-2, p. 19; section 6.3.10, p. 18) |

- **Only the last two say "fault" as a steady level.** The BQ24074 says it as a flashing line, which has to be watched as this board's blink does.
- **Only the MCP73871 answers all three wishes with three steady lines**: power is good, charging or done, fault, and a row of its own for no battery.
- **The last three also feed the meter from outside power** by themselves, with an output for the meter apart from the one for the cell [14][15][16].
- **Not looked at**: prices, sizes, what each draws from the cell with USB out, and whether any is sold on a small board. Those are for whoever lays out a board.

### 3.3 Is a fuel gauge worth its place?

**Not for these three wishes. Only if a level is wanted, which the spec has turned down.**

- **What it gives.** The MAX17048 answers the cell's voltage, a percentage, and "CRATE", the "approximate charge or discharge rate of the battery", in steps of 0.208 % an hour (Table 2, p. 11 [17]). A rate above zero is the cell saying that it is filling, which is nearer to "charging" than anything the charger's line says.
- **What it does not give.** It knows nothing of USB or of the charger, so "plugged in and not charging" would still be worked out by the firmware, from a rate of nothing while outside power is in. It cannot wake the chip on a plug.
- **What it costs.** 23 µA active and 3 µA in its own sleep (p. 1 [17]), on a board that sleeps at 18 µA. It shares the screen's two wires and takes no pin. On this board it was turned down for want of room ([`addons.md`](addons.md)).
- **On a board of the project's own** a charger that says its state does the three wishes without it.

### 3.4 What the firmware would ask through the seam

In the words of [ADR 0004](../adr/0004-the-meter-drives-its-parts-through-one-seam.md): an adapter reports what a part answered and decides nothing. So the questions are a board's to answer and the meaning is the meter's, behind the seam, tested against the fake. No code is proposed here.

| What the meter asks | The answers | This board's answer |
|---|---|---|
| Is there power from outside? | Yes; no; this board cannot say | D2's level, with the two resistors fitted. Without them it cannot say |
| What does the charger say? | Charging; charge complete; fault; nothing; this board cannot say | Always "this board cannot say" |
| What does the pin the battery is read on read? | Millivolts, as today (`batteryPinMillivolts`) | D10, unchanged |
| Arm waking on power from outside, as one more of the ways an order to sleep names | Armed, or refused, as for the other three | The chip's waking on a pin, on D2 at high |
| What woke the meter? | One more cause: power from outside | Which way of waking fired |

- **"Cannot say" is an answer of its own**, and not "no". A meter that cannot say shows no plug and no "not charging", as a meter whose battery pin cannot be read never says low.
- **What follows a refusal to arm** is the meter's to decide, as it is for the other ways. Here nothing need stand in: a plug that does not wake the meter costs only the symbol. The timer should not be armed in its place, since looking by the clock is what costs the cell (1.7).
- **What the symbol says, and when "not charging" is said**, belong in `lib/`, with the low rule, and are worked out from those answers and the clock. A board with a better charger then changes one adapter and no rule.
- **The page and the fake** each need a plug that can be put in and pulled, and a charger that can be made to say each thing.

## 4. Not known until tried on a board

All of it is for [#7](https://github.com/laoist/lightmeat/issues/7).

- **What the 5V pin reads on the cell alone**, at room temperature and warm. Everything about waking by the plug rests on it. The diode's figures here are one maker's typical curve, read off a log scale.
- **Whether the two resistors, at the values worked here or others, give a sure high with a weak charger and a sure low on the cell.**
- **Whether Seeed ships D2's eFuse unburned.** Seeed now says so; no board has been asked.
- **What the chip draws asleep with D2 held near 0 V by the resistors**, and whether arming D2 changes it.
- **That the chip wakes on D2 by one way while the switch and the controls wake it by the others**, and says which woke it.
- **What the pad reads with USB in**: through a charge, after it, and with no cell. The 4.03 V hold and the "full at once" with no cell are my readings of the charger's data sheet.
- **How steadily D10 reads from minute to minute**, which decides whether a rise of a few millivolts a minute can be seen.
- **How long a charge takes**, and the length of its tail.
- **What the red light does with no cell**: "briefly", 30 seconds or 51 seconds.
- **Whether a plug symbol lit for hours marks the screen.**

Not found, as opposed to not tried:

- **The red light's part and its size**, so how hard a wire on it would be.
- **A first-hand copy of the diode's data sheet.** The copy read is one a distributor hosts [6].
- **USB's own limits for its 5 V.** They are quoted here from Espressif's guide [10], not from the USB specification.
- **Whether the Arduino core this repo builds with lets the firmware call `usb_serial_jtag_is_connected`.** The function was read in Espressif's source [9], not in the core as installed.
- **Any charger's price, size or draw from the cell**, and the MAX17048's data sheet on its maker's own site: the copy read is the one Adafruit hosts.

## 5. Where the spec and the ticket stand against the sources

Nothing here is changed in the spec; these are for the owner.

- **The ticket: "The board brings no such pin out."** It brings the 5V pin out, and that pin is USB's 5 V. What is true is that no pin the firmware can read is joined to it.
- **The ticket's guess, "two resistors from the 5V pin to D2"**, holds. Espressif describes the same thing [10]. The correction is their size (1.2).
- **Seeed's "there will be no voltage on the 5V pin" on battery power** is not borne out by its own schematic and the diode's data sheet, which make it a weak pull-down against a leak (1.2).
- **The spec, "Wiring": "D2 is left free because the chip reads it at power-up."** By Espressif's table the chip ignores D2 at power-up unless an eFuse is burned, and Seeed now states that it is not burned by default (1.3). The reason given is weaker than it reads.
- **The spec, "Known risks": with no cell "the charger's own data sheet has it hold its output a little under 4.2 V".** The data sheet's figure is 96 % of the limit, 4.03 V (1.6). "A little" is 0.17 V.
- **Seeed's two documents disagree** on how long the red light stays on with no battery (1.5), and the schematic's file is called v1.4 in its link, V1.3 on its sheets and V1.5 in its own first sheet (1.1).

## Sources

Read as text extracted from the page or PDF unless marked: (p) looked at as a picture.

1. https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
2. Seeed's schematic for the board, four sheets, dated 2026-02-10 (p): https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/new-res/202003751_XIAO%20ESP32S3_v1.4_SCH_260226.pdf.pdf
3. Seeed Studio XIAO ESP32-S3 Series Datasheet, version 1.0, 2026-11-03, cited by its printed page numbers: https://files.seeedstudio.com/wiki/XIAO/Seeed_Studio_XIAO_ESP32-S3_Series_Datasheet-26.11.3.pdf
4. https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32S3/img/XIAO_ESP32-S3_front_pinout.png (p)
5. SG Micro SGM40567 data sheet, October 2022, rev. A: https://www.sg-micro.com/rect/assets/e95e555a-a8a2-4761-b86a-6554dff2d8ed/SGM40567.pdf
6. Leshan Radio Company LMBR4010BST5G data sheet, rev. C, May 2020, three pages, in a distributor's copy; its curves (p): https://static.chipdip.ru/lib/572/DOC042572745.pdf
7. ESP32-S3 Series Datasheet v2.2: https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf
8. "USB Serial/JTAG Controller Console", ESP-IDF Programming Guide v6.1.1: https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/usb-serial-jtag-console.html
9. `usb_serial_jtag.h` in Espressif's ESP-IDF, as on its main branch on the day: https://github.com/espressif/esp-idf/blob/master/components/esp_driver_usb_serial_jtag/include/driver/usb_serial_jtag.h
10. "USB Device Stack", Espressif's USB documentation, under "Self-Powered Device": https://docs.espressif.com/projects/esp-usb/en/latest/esp32s3/usb_device.html
11. "Sleep Modes", ESP-IDF Programming Guide v6.1.1: https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/sleep_modes.html
12. Microchip MCP73831/2 data sheet, DS20001984H: https://ww1.microchip.com/downloads/en/DeviceDoc/MCP73831-Family-Data-Sheet-DS20001984H.pdf
13. NanJing Top Power TP4056 data sheet, three pages, in a retailer's copy: https://dlnmh9ip6v2uc.cloudfront.net/datasheets/Prototyping/TP4056.pdf
14. Texas Instruments BQ2407x data sheet, SLUS810N, revised October 2021: https://www.ti.com/lit/ds/symlink/bq24074.pdf
15. Microchip MCP73871 data sheet, DS20002090E: https://ww1.microchip.com/downloads/en/DeviceDoc/MCP73871-Data-Sheet-20002090E.pdf
16. Texas Instruments BQ25185 data sheet, SLUSF65B, revised August 2026: https://www.ti.com/lit/ds/symlink/bq25185.pdf
17. MAX17048/MAX17049 data sheet, 19-6171 rev 7, as hosted by Adafruit: https://cdn-learn.adafruit.com/assets/assets/000/114/607/original/MAX17048-MAX17049.pdf
18. Univision UG-2864HSWEG01 OLED panel specification, SAS1-9046-B, as hosted by Adafruit: https://cdn-shop.adafruit.com/datasheets/UG-2864HSWEG01.pdf

## For the owner

One proposal for each of the three. Each needs a yes or a no, and each one agreed wants a build ticket of its own. Before any of them is built, one measurement is owed on a bare board with a cell on it: what the 5V pin reads with no cable in, at room temperature and warmed (section 4).

### 1. A symbol while the power switch is at off

- **Today.** A switched-off meter that is plugged in shows nothing. The cell charges, and the board's red light blinks inside the case where nobody sees it.
- **A yes changes this.** Every meter gets two more small resistors, from the 5V pin to D2 and from D2 to GND. Plugging in a switched-off meter lights its screen with one symbol, a plug, for as long as the cable is in. The buttons and the knob still do nothing. Pulling the cable darkens it. The symbol means "the meter has power from outside". It does not mean that the battery is charging, and it is drawn so as not to say so.
- **It costs.** Two parts and three joints, with one lead across the board, in a case with no room under it. D2, the last free pin that can wake the meter. A screen lit for about four hours at each charge, which takes nothing from the battery and may in time mark the screen unless the symbol is small, dim and moved, or shown only briefly. ADR 0006's "a sleep that only the switch ends" becomes untrue and is rewritten, with the glossary and the spec. And a risk that only the bench can clear: a meter that takes heat for a plug, and lights its screen on the battery.

### 2. A symbol while the meter is on

- **Today.** The main screen says nothing about USB. A low battery on its charger goes on saying low for its first minutes, with nothing to say that the charger is in.
- **A yes changes this.** With the same two resistors, an awake meter on outside power shows the plug in the top right corner, where the battery's mark is to go, taking turns with the rated ISO as that mark does. The low mark keeps its rule and stands with the plug: the battery reads low, and the meter is on outside power. The diagnostics screen says whether outside power is in.
- **It costs.** No part beyond the first proposal's. If the first is refused, the two resistors can go to D6 in place of D2, and D2 stays free. One more piece on the main screen, a plug in the simulator, and the guide's pictures drawn again. Whether plugging in should also wake a meter that is asleep and switched on is left for the build ticket.

### 3. A way to tell a charging fault

- **Today.** Nothing says it. Even the red light cannot: the charger chip on this board has no fault signal, and a dark light is the same for a full battery, no cable, no battery and a charge that never began.
- **A yes changes this.** No fault mark is promised, because the meter could not stand behind one. The battery's page of the diagnostics screen gains what the meter does know: whether outside power is in, and for how long. Beside the voltage already there, that lets a builder see a battery that is on its charger and not rising. A verdict from the meter itself, "not charging", is left until a built meter has given the rule its numbers. A true fault signal is left for a board whose charger has one: section 3 names two chips that do.
- **It costs.** No part beyond the two resistors. A row or two on one page, and a count of time on outside power that is kept only while the meter is awake.
