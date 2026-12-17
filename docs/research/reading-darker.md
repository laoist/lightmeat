# Reading darker research: how dark the meter needs to read, how dark its sensor can, and what would read darker

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-17. It answers one question: how dark does a **meter** like this need to read, how dark can its sensor truly read behind its **tube**, and if that is not enough, what is the most accurate way to read darker: the same sensor used better, another sensor, or optics in front of it. It is research only. Nothing in the firmware, the case model, the spec or the guides was changed.

**Nothing here has been built or measured.** No meter exists yet. Every figure about this meter is a sum, shown so that it can be checked by hand, or a maker's figure for a part.

How it was checked:

- **The sensors.** Each maker's data sheet was downloaded on the day from the maker's own site and read as extracted text: Vishay [1] [2] [14] [15], ams OSRAM [4] [12] [13], Texas Instruments [7] [8] [9] [16], Lite-On [10]. ROHM's own link to the BH1750's data sheet is dead, so a copy on a retailer's site was read [11]. Two pages of Vishay's note were looked at as pictures (Fig. 4 and Fig. 15 and 16). Page numbers are the PDF's.
- **Other meters and the scenes.** The reading was split between two helpers working at once, each told to use primary sources and to say how each was read, and their reports were put together here. What they read and how is in the source list.
- **(t)** marks something read only through a tool that fetches a page and answers questions about it. Words in quotation marks from those are as the tool returned them and were not checked against the page by eye. Shop pages, for whether a board is on sale, were all read that way.
- **This meter.** `docs/spec-v1.md`, `lib/exposure/exposure.cpp`, and the research in [`calibration.md`](calibration.md), [`metering-angle.md`](metering-angle.md), [`standards.md`](standards.md) and [`hardware.md`](hardware.md), which this builds on and does not repeat.
- Sums marked "my sum" are mine, and so is anything marked "my reading", "my reasoning" or "my judgement".

A "stop" is a doubling or halving of light, and one EV is one stop. Every EV here is at ISO 100. "Behind the tube" means behind an ideal 30° tube, where a lux at the sensor is EV 5.25: 2^EV = lux × 38.01, the sum in `evFromLux`. A third of a stop is +26 % or −21 % of the light, and a tenth is +7.2 % or −6.7 % (my sums: 2^(1/3) − 1, 1 − 2^(−1/3), 2^0.1 − 1, 1 − 2^(−0.1)).

## Headline

**EV 0 is where a meter of this kind is taken seriously, and EV −2.5 is the best made today.** Sekonic's L-308X and Gossen's Digisix 2 read reflected light from EV 0; Gossen's larger meters claim EV −2.5 and Hedeco −3 with a warning; the small meters for the shoe stop at EV 0.5 to 1. The scenes a pinhole camera can expose in one night run from about EV 1 up, because under EV 0 the time at f/128 is over four hours. A full moon is EV −3 to −5.5 and starlight under EV −9.

**The VEML7700 behind a 30° tube ends at about EV 0.** One count is EV −2.65, but a count is not a reading. A reading good to a third of a stop needs about 10 counts of light once the dark reading is taken off, which is EV 0.6; with four readings averaged, about EV 0; with sixteen, perhaps EV −0.3. Today's firmware stops at EV 1.2, and if the data sheet's dark offset is real it is good to a third of a stop only from EV 1.6. So there is half a stop to a stop and a half unused, and all of it hangs on one measurement nobody has made: how steady the sensor's dark reading is.

**Vishay's documents disagree with each other at the dark end in five places**, among them the lux a count, the dark reading and the least light the sensor answers to.

**No part on a small board is promised by its maker to read below about EV −1.5 behind this tube.** A finer count is not a lower floor: every maker's stated dark reading is between 0.008 and 0.03 lux, and none says how steady it is. The parts whose lux can be trusted in any light are Texas Instruments'. The one that counts finest, the TSL2591, has no lux figure from its maker at all.

**A lens gains nothing unless it is faster than f/2, cannot gain more than 3.9 stops, and does not suit a sensor a third of a millimetre across.** What serious meters use is a silicon photodiode sixty times that area and an amplifier, which on paper reads to EV −5 behind the same tube. That is a second design with a board of its own.

**Recommendation: keep the part, use it better, and measure before promising.** Aim for EV 0 at 30° with the VEML7700, in the meter's own driver. Run four checks on a real sensor first (section 7, checks 1, 4, 5 and 7); they decide whether the floor moves down to EV 0 or has to move up. Leave a lens out. If the owner wants the meter to read moonlight, that is a change of part chosen on the bench, or the photodiode design, and not a setting.

## 1. What is needed

### The scenes

Two kinds of figure, kept apart. A **suggested exposure** is a film maker's judgement of what makes a good picture of the lit subject; its EV is log2(aperture² ÷ time), less log2(ISO ÷ 100). A **measured light** is what falls on the scene, in lux; a matt grey surface that reflects 18 % of it has the luminance 0.18 × lux ÷ π, which a meter built to K = 12.5 reads as EV = log2(lux) − 1.13 ([`calibration.md`](calibration.md) section 4). A measured **luminance**, in candelas per square metre, reads as EV = log2(8 × luminance). All sums are mine.

| Scene | The figure, as stated | Kind | EV at ISO 100 | Source |
|---|---|---|---|---|
| **Dusk** | | | | |
| Skyline, right after sunset | "1/60 sec f/4" at ISO 100 | suggested exposure | 9.9 | [43] |
| Skyline, 10 minutes after sunset | "1/30 sec f/4" | suggested exposure | 8.9 | [43] |
| The sun's centre on the horizon | "68 fc", 732 lux | measured light | 8.4 off grey | [47] |
| The end of civil twilight, the sun 6° down, clear | "3.4 lux"; the sky overhead 450 mcd/m² | measured light; luminance | 0.6 off grey; the sky 1.9 | [45] |
| The end of nautical twilight, the sun 12° down, clear | "8.1 mlux"; the sky overhead 1.9 mcd/m² | measured light; luminance | −8.1 off grey; the sky −6.0 | [45] |
| **Streets and buildings at night** | | | | |
| "Neon signs and other lighted signs" | "1/30 sec f/4" | suggested exposure | 8.9 | [43] |
| "Store windows" | "1/30 sec f/2.8" | suggested exposure | 7.9 | [43] |
| "Brightly lighted downtown street scenes" | "1/30 sec f/2"; and "1/60 f/2.8" at ISO 400 | suggested exposure | 6.9 | [43] [44] |
| "Subjects lighted by street lights" | "1/4 sec f/2" | suggested exposure | 4.0 | [43] |
| "Floodlighted buildings, fountains, monuments" | "1 sec f/4" | suggested exposure | 4.0 | [43] |
| A lit road, as road builders design it | 0.3 to 2 cd/m² on the road, from 2 to 30 lux | luminance and light, as designed | the road 1.3 to 4.0; grey −0.1 to 3.8 | [45] [48] |
| "Skyline - distant view of lighted buildings at night" | "4 sec f/2.8" | suggested exposure | 1.0 | [43] |
| **Rooms** | | | | |
| "Home interiors at night", "Areas with bright light" | "1/15 sec f/2" | suggested exposure | 5.9 | [43] |
| The same, "Area with average light" | "1/4 sec f/2.8" | suggested exposure | 5.0 | [43] |
| "Church interiors - tungsten light" | "1 sec f/5.6" | suggested exposure | 5.0 | [43] |
| "Candlelighted close-ups" | "1/4 sec f/2" | suggested exposure | 4.0 | [43] |
| **Under the moon** | | | | |
| "Moonlite - Landscape", "for the full moon unobscured" | "30 sec f/2"; "Snow scenes" "15 sec f/2" | suggested exposure | −2.9; snow −1.9 | [43] |
| A full moon, measured, 55° up on a clear night | "0.26 lux" on the ground, "0.30 lux" facing the moon | measured light | −3.1 and −2.9 off grey | [46] |
| The most a full moon can give | "approximately 0.3 lux" | measured light | −2.8 off grey | [46] |
| A full moon as it usually is at middle latitudes | "0.05–0.2 lux" | measured light | −5.5 to −3.5 off grey | [46] |
| A half moon at its most | "25 mlux" | measured light | −6.5 off grey | [45] |
| **Under the stars** | | | | |
| A city's overcast night sky | 9 to 170 mcd/m² overhead; 30 to 550 mlux on the ground | luminance; light | the sky −3.8 to 0.4; grey −6.2 to −2.0 | [45] |
| A clear country night with no moon | 0.25 to 0.8 mcd/m² overhead; 0.7 to 3 mlux | luminance; light | the sky −9.0 to −7.3; grey −11.6 to −9.5 | [45] |
| "natural starlit night" | 0.2 to 0.3 mcd/m² overhead; "0.6-0.9 mlux" | luminance; light | the sky −9.3 to −8.7; grey −11.8 to −11.3 | [45] |

- **Kodak's table is a reprint.** Its publication AC-61 was read as a United States Army manual reprints it, "courtesy of Eastman Kodak Company" [43]; the page was looked at as a picture. Kodak says under it: "The suggested exposures are approximate. For important pictures, bracket at least 1 stop on either side". An older Kodak table for Tri-X agrees with it wherever both have a row [44]. Kodak's data sheets of today carry no such table (the helper read six).
- **The measured figures are "representative, not definitive"**, in their authors' words, and the sky's are for straight overhead [45].
- **Kodak and the measurements agree on the moon.** Kodak's EV −2.9 is the brightest full moon on a grey card. The usual full moon is up to two and a half stops darker than that.
- **Vishay's own table of everyday light is wrong about the moon.** It has "1 lx" for a "Full moon overhead at tropical latitudes" ([2] page 22), three times what the measured study gives as the most possible [46].
- **A meter does not see the grey card.** A 30° meter pointed at a street at night takes in the lit walls and also the black sky and the unlit ground between the lamps, so it reads lower than the suggested exposure for the lit subject, by an amount that depends on the scene (my reasoning; no source gives a figure). A meter whose floor sits just under a scene's figure will say "too dark" for much of it.

**What these scenes are to a pinhole camera.** The metered time is aperture² ÷ 2^EV, before any reciprocity correction (my sums):

| EV at ISO 100 | Such as | At f/2.8 | At f/128 | At f/256 |
|---|---|---|---|---|
| 7 | a bright street | 1/15 s | 2 min | 8.5 min |
| 4 | floodlit buildings, street lights | 1/2 s | 17 min | 68 min |
| 1 | a distant lit skyline | 4 s | 2.3 h | 9 h |
| 0 | the end of civil twilight | 8 s | 4.6 h | 18 h |
| −3 | the brightest full moon | 63 s | 36 h | 6 days |
| −5 | a usual full moon | 4 min | 6 days | 24 days |

So for a pinhole camera, **nothing under about EV 0 can be exposed in one night**, and the scenes these users can shoot in dim light run from about EV 1 to EV 9. Under EV 0 the meter is of use only to a camera with a fast lens. [`metering-angle.md`](metering-angle.md) said the same of the floor: it "is reached only where the metered time is already hours".

### What commercial meters state

Each figure is the maker's own, at ISO 100, for steady light. "Reflected" is the meter pointed at the scene, as this one is. The low end for incident light, where the meter's white dome is held in the light that falls on the subject, is given beside it for scale: a dome takes in half the sky, so it always reads darker.

| Meter | Reflected, from | Its angle | Incident, from | Light sensor the maker names | What the maker says of the low end | Source |
|---|---|---|---|---|---|---|
| **Hand-held, wide** | | | | | | |
| Gossen Profisix (Luna-Pro sbc), 1970s to 1990s | "0.007 cd/m²", EV −4.2 | 30° | "0.17 lx" | "lag-free silicon photo diode (silicon blue cell = sbc)" | Nothing. "Its output current is measured logarithmically" | [29] [30] |
| Gossen Lunasix 3, older still | ".002" footlamberts, EV −4.2 | 30° | ".0175" footcandle | "photo-conductive cell" | The cell remembers bright light; in poor light "hold down the selector for several seconds" | [31] |
| Gossen Digipro F2 | "LW –2.5", one range for both ways of metering | 30° in the manual, "Approx. 25°" in the catalogue | the same line | "Silicon blue cell photodiode" | Outside its range it "will not produce any useful readings" | [24] [28] |
| Gossen Sixtomat F2 | "LW –2.5", the same | 25° or 30°: its manual says both | the same line | "Silicon blue cell photodiode" | The same | [25] [28] |
| Sekonic L-308X | "EV 0" | 40°, with a lens | EV 0 | "Silicon photo diode" | "measurements cannot be made" | [21] |
| Gossen Digisix 2 | "EV 0" | "approx. 25°" | the same line | "sbc photo diode" | "Eu (too dark)" | [27] |
| Minolta Auto Meter VF, Kenko KFM-1100, with the attachment for reflected light | "EV2.5" | 40° | EV −2.0 | "Silicon photocell" | Nothing found | [34] [35] |
| Sekonic L-208 | "EV3" | 33°, with a lens | EV 3 | "Silicon photo diode" | Nothing | [22] |
| Sekonic L-398A, which has no battery | "EV9" | 30°, a grid | EV 4 | "AMORPHOUS PHOTOSENSOR" | Nothing | [23] |
| **In the shoe** | | | | | | |
| Hedeco Lime Two | "-3" | "roughly 35°" | none | "photo diodes" | "Below 0 EV: lower resolution, more noisy signal"; below EV 6 it reads once a second, not ten times, "To increase accuracy in low light" | [37] |
| Reveni Labs Light Meter and Lumo | "EV 0.5" | 45° | EV 0.7 (Lumo) | not stated | Nothing | [39] |
| KEKS KM02 | "EV Range: 1-20", ISO not stated | 30 | none | not stated | Nothing | [38] |
| Voigtländer VC Meter II | "EV1" | "approx. 30°" | none | "Silicon photodiode" | "readings to be taken starting from EV 1" | [40] (t) |
| TTArtisan Light Meter II | not stated | "Approximately 45°" | none | not stated | Nothing | [41] |
| **Spot, through a lens and a viewfinder** | | | | | | |
| Sekonic L-858D | "EV-1" | 1° | EV −5 | "Silicon photo diodes" | Repeats to "0.1EV or less" from EV 1 and to "0.2EV or less" under it | [18] |
| Gossen Starlite 2 | "EV 0" at 5°, "EV 2.0" at 1° | 5° or 1° | EV −2.5 | "2 Sbc silicon photo diodes, color-corrected" | "Err" | [26] |
| Sekonic L-758D | "EV 1" | 1° | EV −2 | "2-Silicon photo diodes" | Nothing | [19] |
| Pentax Digital Spotmeter | "EV 1" | 1° | none | "Silicon Photo Diode" | Nothing | [32] |
| Minolta Spotmeter F | "EV 1.0" | 1° | none | "silicon photo cell" | Nothing found | [33] |
| Kenko KFM-2200 | "Ev2.0" | 1° | EV −2.0 | "Silicon photocell" | Nothing found | [36] |
| Reveni Labs Spot Meter Mk.3 | "EV2" | "~1 degree" | none | not stated; "Glass optics, AR coated sensor lens" | Nothing | [39] |
| Sekonic L-478D, with its viewfinder | "EV3.0" | 5° | EV −2 | "Silicon photo diodes" | Nothing | [20] |

The sums: a meter built to K = 12.5 gives 2^EV = 8 × luminance, so 0.007 cd/m² is log2(0.056) = EV −4.2. Gossen's American manual for the same meter gives "ASA 25 —6 +15", which is EV −4 at ISO 100 [30]. The Lunasix's .002 footlamberts are 0.0069 cd/m². Gossen states no K, so those two are to a few tenths.

What the table says:

- **Among meters made today that read reflected light over 25° to 45°, the low end runs from EV 1 down to EV −2.5.** EV 0 is the commonest figure among the hand-held ones: Sekonic's L-308X and Gossen's Digisix 2. The small meters for the shoe stop at EV 0.5 to 1.
- **Only Gossen and Hedeco claim to read below EV 0 at such an angle**, and Hedeco says in the same breath that the reading is worse there. Gossen's "–2.5" is one line for both ways of metering; its manuals do not say that the meter reaches it pointed at the scene.
- **The darkest figure any maker gives for a 30° meter is EV −4**, for a Gossen design of fifty years ago with a silicon cell and a logarithmic amplifier.
- **Spot meters stop higher**: EV 1 to 2 for most, EV −1 for the dearest, which says outright that it repeats half as well under EV 1.
- **No maker states an accuracy at the low end.** Each "±0.1" is how closely the meter repeats itself ([`calibration.md`](calibration.md) section 1). Sekonic's 0.2 EV under EV 1 is the only figure that admits the dark end is worse, and Hedeco's sentence the only words.
- **Every maker that names its light sensor names a silicon photodiode**, but for the one meter with no battery, which stops at EV 9.

### What that makes the target

| Low end, reflected, at 30° | What it serves | Who states it |
|---|---|---|
| EV 1.2, today | Dusk to the end of civil twilight, lit streets and rooms, with little to spare for the dark parts of a night scene | KEKS and Voigtländer at EV 1; Reveni at 0.5 |
| EV 0 | The same with a stop to spare; everything a pinhole camera can expose in a night | Sekonic L-308X, Gossen Digisix 2 |
| EV −2.5 to −3 | The brightest moonlit landscapes, for a camera with a lens | Gossen's current meters; Hedeco, with a warning |
| EV −5 | Usual moonlight | No exposure meter made today, pointed at the scene. Gossen's Profisix reached EV −4 |
| EV −9 and under | Starlight | No exposure meter. An instrument for the night sky does (section 5) |

**EV 0 at 30°, kept to a third of a stop, is the figure that puts this meter beside the hand-held meters it will be compared with, and it covers what its own users can shoot** (my judgement). EV −2.5 would put it beside the best made today. Nobody's exposure meter reads a starlit scene.


## 2. What the VEML7700 can do

### What Vishay states

"Gain" is how much the sensor amplifies what it collects, "integration time" is how long it collects for, and a "count" is one step of the number it gives.

- **Lux a count, at each setting** (the note's table, "TYPICAL RESOLUTION (lx / cnt)", [2] page 5):

| Integration time | Gain 2 | Gain 1 | Gain 1/4 | Gain 1/8 |
|---|---|---|---|---|
| 800 ms | 0.0042 | 0.0084 | 0.0336 | 0.0672 |
| 400 ms | 0.0084 | 0.0168 | 0.0672 | 0.1344 |
| 200 ms | 0.0168 | 0.0336 | 0.1344 | 0.2688 |
| 100 ms | 0.0336 | 0.0672 | 0.2688 | 0.5376 |
| 50 ms | 0.0672 | 0.1344 | 0.5376 | 1.0752 |
| 25 ms | 0.1344 | 0.2688 | 1.0752 | 2.1504 |

- **The longest integration time is 800 ms**, and "a tolerance of ± 30 % can be assumed" for it ([2] page 4). There is no longer one. The power-saving modes lengthen the wait between readings, not the reading ([2] pages 15 and 16).
- **The count is 16 bits.** At the most sensitive setting it is full at 275 lux by the table.
- **Dark counts.** "Dark offset", typical 3 steps, "With ALS_GAIN = x 2, ALS_IT = 800 ms", "Light conditions: dark". No least and no most ([1] page 2).
- **Noise.** No figure. The data sheet says "low noise amplifier" and nothing more. The one piece of evidence is Fig. 4 of the note, below.
- **How the lowest setting is meant to be used.** "ALS gain x 2 shows the highest resolution and should only be used with very low illumination values, e.g. if sensor is placed below a very 'dark' cover" ([2] page 3). Behind a 30° tube in dim light the sensor is in exactly that place.

### Where Vishay's documents disagree

[`calibration.md`](calibration.md) found two figures for lux a count. There is more than that, and all of it is at the dark end:

| What | One place | Another place |
|---|---|---|
| Lux a count at gain 2 and 800 ms | 0.0042: the data sheet [1] and the note's table ([2] page 5) | 0.0036: the note of 2019 [3], and the screenshots of Vishay's own program in today's note, which show "Resolution 0,0036" at gain 2 and 800 ms (Fig. 4) and "0,4608" at gain 1/8 and 100 ms (Fig. 15), which is 0.0036 × 128 |
| The same, in the note's own words | "even 0.008 lx will deliver 2 digital counts": 0.004 a count ([2] page 6) | "for 0.1 lx just 3.5 counts will remain ... and with 800 ms 28 counts are shown" (the same page): 0.1 ÷ 28 = 0.0036 a count |
| The most light at gain 2 and 800 ms | 275 lux, the table: 65 535 × 0.0042 | "approximately 0 lx to 230 lx" ([2] page 3): 65 535 × 0.0036 = 236 |
| The dark reading | "Dark offset", typical 3 steps [1] | Fig. 4: 0 for most of 70 readings, with hops to 2, 3 and 4 ([2] page 7) |
| The least light it reads | "strictly linear" from "0.0042 lx" ([2] page 8) | "The lowest possible detectable illuminance is 0.008 lx, because with a needed gain of '2' only 2 counts are shown as the lowest result above '0'" ([2] page 7) |

So the note of 2025 carries both figures at once, and Vishay's own program still works with the older one. The two differ by log2(0.0042 ÷ 0.0036) = 0.22 stop. **Calibration** takes that up for every EV the meter shows. It does not settle how many counts a given light makes, so every lux figure at the dark end here is uncertain by that 0.22 stop. The sums below use 0.0042, the data sheet's; with 0.0036 each EV is 0.22 lower.

### What Fig. 4 shows

Fig. 4 of the note is a run of 70 readings at gain 2 and 800 ms, in what the text beside it calls the lowest detectable light ([2] page 7, looked at as a picture). Read from the picture by eye: about 52 readings of 0, twelve of 3, five of 2 and one of 4. No reading of 1. The program beside it shows a rate of 1.05 readings a second, so each took 0.955 s, not 0.8.

- The reading moves by 2 to 4 counts from one reading to the next. As a spread, those 70 readings have a mean of 0.7 counts and a standard deviation of 1.2 (my sum, from figures read by eye).
- **Near nothing the sensor is not a straight line.** It shows 0, or 2 and more, and never 1, and Vishay says so in words. So the first few counts cannot be trusted to mean what the table says, whatever is done with them.
- It is one sensor, at one temperature, in a maker's note. It is not a promise.

### The lowest light at which a reading is good

Two things spoil a dark reading: the dark offset, which adds counts that are not light, and the hop from one reading to the next. Taking the offset as the data sheet's 3 counts and the hop as 2 counts either way, which is what Fig. 4 shows, a reading of S counts of real light is wrong by at most:

- **(a) as the meter is today**, with nothing done about the offset: 3 + 2 = 5 counts too many, so it reads high by log2((S + 5) ÷ S).
- **(b) with the offset measured and taken off**: 2 counts either way.
- **(c) the same, with several readings averaged**: the hop shrinks with the square root of the number of readings, if it is random. With a standard deviation of 1.2 counts, twice that is 2.5 counts for one reading, 1.25 for four and 0.63 for sixteen.

The counts needed are the error divided by the share allowed (my sums: 5 ÷ 0.26, 5 ÷ 0.072, 2 ÷ 0.206, 2 ÷ 0.067, and so on). The lux is counts × 0.0042, and the EV is log2(lux × 38.01).

| | Good to a third of a stop from | Lux at the sensor | EV behind the 30° tube | Good to a tenth from | Lux | EV |
|---|---|---|---|---|---|---|
| (a) Today: one reading, offset left in | 19 counts | 0.081 | 1.6 | 70 counts | 0.29 | 3.5 |
| (b) Offset taken off, one reading | 10 counts | 0.041 | 0.6 | 30 counts | 0.13 | 2.3 |
| (c) Offset taken off, 4 readings averaged | 6 counts | 0.025 | 0.0 | 19 counts | 0.078 | 1.6 |
| (c) Offset taken off, 16 readings averaged | 5 counts (see below) | 0.021 | −0.3 | 9 counts | 0.039 | 0.6 |

- **Sixteen readings.** The sum gives 3 counts for a third of a stop. That is inside the stretch where Fig. 4 shows the sensor is not a straight line, so the table stops at 5 counts, and even that is a judgement.
- **One count** is 0.0042 lux, EV −2.65 behind the tube: log2(0.0042 × 38.01). Vishay's own "lowest possible detectable" 0.008 lux is EV −1.7. Neither is a reading. They are where the sensor stops answering at all.
- **Both rows (b) and (c) need the offset to be steady**, and Fig. 4 says it may not be: a sensor that shows 0 in the dark has no offset to take off. [`calibration.md`](calibration.md) section 5 made the same point and left the question to a built meter. It is still the question.
- **Averaging does not mend the offset, nor a sensor that is not straight.** It only shrinks the hop.

### What the 0.06 lux floor leaves unused

The meter says "too dark" under 0.06 lux as the library counts it, which is 0.06 ÷ 0.0036 = 16.7 counts shown. With 3 of them the offset, that is 13.7 counts of light: 0.058 lux by the data sheet's figure and EV 1.1 behind the tube (my sums). So the spec's "about EV 1.2" stands.

- **At the floor today** the reading is high by log2(16.7 ÷ 13.7) = 0.29 stop from the offset alone, and by up to log2(18.7 ÷ 13.7) = 0.45 stop with a hop on top. Row (a) says a third of a stop is kept only from 19 counts, EV 1.6. So today's floor is, if anything, half a stop too low for what the meter does with the sensor today.
- **With the offset taken off**, the same third of a stop is kept down to 10 counts: log2(13.7 ÷ 9.7) = 0.5 stop below today's floor.
- **With four readings averaged as well**, down to 6 counts: 1.2 stops below today's floor, at about EV 0.
- **With sixteen**, perhaps 1.5 stops below, at about EV −0.3.

So the sensor has between half a stop and a stop and a half that the firmware does not use, on paper. It does not have three. **EV 0 behind a 30° tube is about where this sensor ends, and EV −1 is past it.**

### What averaging costs

A reading at 800 ms takes 0.8 s by the setting and 0.955 s in Vishay's own picture, and the ±30 % puts it between 0.56 s and 1.04 s.

| Readings | Time at 0.955 s each | What it buys, row (c) |
|---|---|---|
| 1 | 1 s | EV 0.6 at a third of a stop |
| 4 | 4 s | EV 0.0 |
| 16 | 15 s | about EV −0.3 |

The spec already allows about 4 seconds for a reading in the dark, most of it spent by the library trying each setting in turn (spec, "Slow readings in the dark"). A reading that went straight to gain 2 and 800 ms when the last one was dark would spend those 4 seconds on four readings instead. Against a metered time of minutes, which is what these scenes give a pinhole camera, 15 seconds is not long (my judgement).

### The white channel

The sensor has a second channel, "white", read from its own register, "which offers a much higher responsivity for a much wider wavelength spectrum" ([2] page 12). Vishay offers it as a way to tell what kind of light there is: "light sources with strong infrared content deliver about > 2 times higher output data at the white channel than all other light sources" ([2] page 14). In its Fig. 16, ten sensors at 100 lux give about 2 500 to 3 200 white counts under three kinds of white LED and about 5 300 to 7 000 under a halogen lamp (read from the bars by eye).

That bears on accuracy, not on the floor. [`calibration.md`](calibration.md) has the sensor reading about 0.14 stop high in tungsten light. The white channel could tell the meter when it is in such light. Vishay gives no formula for the correction, and its chart has no daylight bar.

## 3. The tube's cost

A scene of even luminance L that fills a cone lights a flat sensor at its point with π × L × sin²(half the angle) lux. This is the sum in `lib/exposure/exposure.cpp` and in [`metering-angle.md`](metering-angle.md), carried on to other angles (my sums):

| Metering angle | sin²(half the angle) | Light on the sensor, against no tube at all | Against the 30° tube | Darkest scene read, if 30° stops at EV 1.2 |
|---|---|---|---|---|
| 180° (a flat sensor with no tube) | 1 | 0 stops | +3.9 | −2.7 |
| 90° | 0.5 | −1.0 | +2.9 | −1.7 |
| 60° | 0.25 | −2.0 | +1.9 | −0.7 |
| 45° | 0.1464 | −2.8 | +1.1 | 0.1 |
| 40° | 0.1170 | −3.1 | +0.8 | 0.4 |
| 30° | 0.0670 | −3.9 | 0 | 1.2 |
| 20° | 0.0302 | −5.1 | −1.2 | 2.3 |
| 10° | 0.0076 | −7.0 | −3.1 | 4.3 |
| 5° | 0.0019 | −9.0 | −5.1 | 6.3 |
| 1° | 0.000076 | −13.7 | −9.8 | 11 |

- **A 30° tube throws away 3.9 stops** of what the bare sensor would get: fifteen sixteenths of the light.
- **Halving the angle costs two stops**, near enough, at any angle under about 60°.
- **This is why a narrow meter needs a big cell or a lens.** A bare tube of 1° would put 13.7 stops less light on the sensor than no tube. Section 5 has what a lens does about it.
- **The trade is plain.** Every stop of reach in the dark bought by widening the tube is paid for in what the meter takes in: 45° buys 1.1 stops and takes in 2.4 times the area of a wall; 60° buys 1.9 and takes in 4.6 times (my sums: the squares of the tangents of the half-angles).
- The sensor is not quite the flat surface the sum takes it for: its answer is half at 55° off its axis, where a flat surface gives 0.57 ([`metering-angle.md`](metering-angle.md)). Inside 30° that does not matter.

## 4. Other sensors

Every part here is read over I²C, the two wires the sensor is already on, except where it says otherwise. "One count" is the finest step at the part's most sensitive setting. "Dark reading" is what the maker says the part shows with no light: it is light that is not there, and under it a reading means nothing unless the dark reading is measured and taken off. The EVs are behind the 30° tube: log2(lux × 38.01).

| Part | One count, in lux | Its EV | Dark reading the maker states, in lux | Its EV | Longest integration | Most light | How it follows the eye | Tungsten and infrared | Angle of half response | Address | Current, working | In production | On a small board today |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Vishay VEML7700 (today's) [1] [2] | 0.0042, or 0.0036 | −2.6 | typical 3 counts: 0.013. No most | −1.1 | 800 ms | 140 000 | A filter made to; a plot, no figure | About 10 % high under halogen (Fig. 5 of [2], by eye) | ±55° | 0x10 | 45 µA at 100 ms | Yes, by its data sheet of 2024 | Yes |
| ams TSL2591 [4] | 0.000069, by the library's figure and not the maker's [6] | −8.6 | 0 to 20 counts at the top gain and 100 ms: up to 0.0083, by the same figure | −1.7 | 600 ms | 88 000, by the shop [17] (t) | It does not. Two cells, one seeing visible and infrared and one infrared, and lux "derived using an empirical formula" | Not stated. The first cell answers 850 nm as strongly as white light | "Near cosine", a plot | 0x29 | 275 µA | "Ordering and shipping are still possible" [5] | Yes [17] (t) |
| TI OPT4001 [7] | 0.00044 (0.00031 in the smaller package) | −5.9 (−6.4) | typical 0, at most 0.010 | −1.4 | 800 ms | 117 000 (83 000) | A filter made to; peak at 550 nm | "Light source variation (incandescent, halogen, fluorescent)" 4 %; answer to 850 nm 0.2 %. Both typical | 120° across at half (96°) | 0x44 to 0x46, by a pin (0x45 only) | 30 µA | Yes, data sheet of 2022 | Not found on sale: one small maker's board, "Sold out since Apr 02, 2026" [17] (t); otherwise TI's own test kits |
| TI OPT4048 [8] | 0.00215 | −3.6 | typical 0, at most 10 counts: 0.0215 | −0.3 | 800 ms a channel, four channels | 144 000 | Four filters made to the standard colour curves; lux from the Y channel | Variation 4 %; 850 nm 0.2 %. Typical, and "Spec parameters are preliminary" | 121° across at half, Y channel | 0x44 to 0x46, by a pin | 24 µA in the dark | Yes, data sheet of 2022 | Yes [17] (t) |
| TI OPT3001 [9] | 0.01 | −1.4 | typical 0, at most 3 counts: 0.03 | 0.2 | 800 ms | 83 000 | A filter made to; "Rejects > 99% (typ) of IR" | Variation 4 %; 850 nm 0.2 %. Typical | 47° to half power | 0x44 to 0x47 | 1.8 µA | Yes, data sheet of 2017 | Only on larger boards found (see below) |
| Lite-On LTR-329ALS-01 [10] | about 0.005 (my sum, below); the maker says "0.01 lux" | −2.3 | 0 to 6 counts: up to 0.03, if at the top setting | 0.3 | 400 ms | 64 000 | It does not: two cells and a formula in an appendix | Not stated | A plot | 0x29 | 250 µA | Not checked; data sheet of 2014 | Yes [17] (t) |
| ROHM BH1750FVI [11] | 0.11 at its most sensitive | 2.1 | 0 to 3 counts | | about 440 ms (120 ms × 3.68) | 65 535, or 100 000 with less sensitivity | A filter; peak at 560 nm | "Incandescent / Fluorescent Sensor out ratio" 1, typical | A plot | 0x23 or 0x5C | 120 µA | Doubtful: not in ROHM's 2024 catalogue, and ROHM's link to its data sheet is dead [11] | Yes [17] (t) |
| ams AS7341 [12] | Not given in lux | | 0 to 3 counts at the top gain and 98 ms | | About 46 s (my sum, below) | | Eight narrow colour bands, a clear one and an infrared one. Lux has to be built from them | Not stated as lux | Not looked up | 0x39 | Not looked up | "Ordering and shipping are still possible" [12] | Not checked |
| ams TSL237 [13] | Not given in lux. A frequency, not I²C | | typical 0.1 Hz | | As long as the pulses are counted for | | It does not: a bare silicon cell | Not stated | Plots | none | 2 mA at 5 V | No: "Discontinued" on the maker's page (t) | No |

How each cell was reached, and what is not stated:

- **Resolution is not the floor.** Every maker that states a dark reading puts it between 0.008 and 0.03 lux, which is EV −1.7 to 0.2 behind the tube, whatever the size of one count. Below that, each part is only as good as its dark reading is steady, and **no maker states how steady it is**, nor the noise in the dark. Only Texas Instruments gives the dark reading both a typical figure, nothing, and a most.
- **TSL2591.** The data sheet gives no lux at all: its figures are counts for each microwatt on a square centimetre, 264.1 for white light on the first cell at the "high" gain and 100 ms ([4] page 8). The lux a count is from the common library, whose own comment says "This algorithm is based on preliminary coefficients provided by AMS and may need to be updated in the future" [6] (t): counts a lux = time in ms × gain ÷ 408, so 600 × 9876 ÷ 408 = 14 524, and one count is 0.000069 lux. The dark reading's 20 counts at 100 ms are 20 ÷ (100 × 9876 ÷ 408) = 0.0083 lux. Whether the dark reading grows with the time is not stated. The top gain is "8500" to "9900" times the lowest on the first cell, typical 9200 ([4] page 9), and the library uses 9876: so one sensor's step between gains can be 14 % from the library's, a fifth of a stop, until it is measured. Noise is given at one point only, 1 count typical and 2 at most, as a standard deviation, on 1 315 counts at the "high" gain.
- **TSL2591 and the colour of the light.** This is the part that reads darkest and the one whose lux is least its maker's. Its first cell answers infrared light at 850 nm as strongly as white light: 257.5 counts against 264.1 ([4] page 8). The lux is what is left after the second cell's reading is taken from the first, by a formula. Under a filament lamp, where most of what reaches the cells is infrared, that is a small difference of two large numbers (my reasoning). The maker gives no figure for the error under any light.
- **OPT4001.** The dark reading is the one line that limits it: "Dark Measurement", typical 0, at most "10 mlux" ([7] page 6). Ten thousandths of a lux is 23 counts. If the typical figure holds, it reads 3 stops darker than the VEML7700 with a filter that follows the eye; if a part sits at the most, it reads no darker than the VEML7700 until its dark reading is taken off. Tested at the factory to read 1 800 to 2 200 at 2 000 lux, and it drifts 0.015 % a degree, typical. The address is fixed at 0x45 in the smaller package. TI says of the window over it: "For best performance, use a field of view of at least ±35°, or preferably ±45° or more" ([7] page 36); a 30° tube is ±15°. Why, and what a narrow one costs, is in a TI note that was not read.
- **OPT4048.** The same maker's colour sensor, with lux from one of its four channels: "lux = adc_codes_ch1 x 2.15e-3" ([8] page 18). Its count is half the VEML7700's, and its stated dark reading at most 10 counts, which is more lux than the VEML7700's typical. It is the only TI part of the three found on a small board from a well-known shop. Its four channels would also say what colour the light is.
- **OPT3001.** Coarser than the VEML7700 and with a larger stated dark reading. It reads no darker. Its merit is that its maker states its accuracy: [`standards.md`](standards.md) section 5.
- **LTR-329.** The maker's "0.01 lux" is for its top gain ([10] page 15). The counts it promises are 3 250 to 6 100 for 200 lux at that gain and 50 ms ([10] page 7): the middle of that is 23 counts a lux, 187 at 400 ms, so about 0.005 lux a count (my sum). The same line says one sensor may give nearly twice the counts of another. It reads no darker than the VEML7700.
- **BH1750.** "It is possible to detect min. 0.11 lx" ([11] page 1). It is the least sensitive part here by five stops.
- **AS7341.** Its integration time is "(ATIME + 1) x (ASTEP + 1) x 2.78µs" ([12] page 16), with 256 steps of up to 182 ms each: 46.6 s (my sum). So it can collect for sixty times as long as the others. But it gives ten numbers, none of them lux, and turning them into what the eye sees would be this project's own work to do and to prove.
- **TSL237.** It is here because a meter for the night sky is built on it (section 5). Its dark reading is 0.1 Hz against 2 300 Hz for each microwatt on a square centimetre ([13] page 7): 0.000043 of a microwatt. The TSL2591's 20 dark counts, in the same unit, are 20 ÷ (264.1 × 9200 ÷ 400) = 0.0033 (my sums; one is a typical figure in green light and the other a most in white light, so the comparison is rough). So it is about seventy times quieter in the dark. Its maker has discontinued it.
- **OPT3001 boards.** A search found it on a board made for one maker's own socket and on TI's test kits, and one small maker's board with "no shipping info". None was looked at closely.
- **Seen and not followed.** Vishay's VEML3235 states 0.0021 lux a count ([14] page 2), by doubling the number inside the part; only Vishay's own test board was found for it. Vishay's VEML6030 is the VEML7700 in another package ("function- and feature wise identical", [2] page 22) and is on a small board. ROHM's 2024 catalogue lists a BU27034ANUC at "0.000016" lux a count, working from 1.7 to 2.0 V [11]; its data sheet was not read and no board was found.

### What the table says

1. **Nothing on a small board is promised by its maker to read below about EV −1.5 behind a 30° tube.** That is where the stated dark readings are.
2. **Three parts might read below it, once their dark reading is measured:** the TSL2591, the OPT4001 and the OPT4048. How far below depends on a figure no maker gives.
3. **Of those, the two from Texas Instruments are the ones whose lux can be trusted in every light**, by their maker's figures: a filter that follows the eye, 0.2 % of infrared let through, 4 % between kinds of lamp, tested at the factory. The TSL2591 offers a count sixty times finer and a lux that its maker does not state.
4. **The VEML7700 is not a bad part.** It sits between the OPT3001 and the OPT4048 in what it resolves, and its dark reading, as lux, is of the same size as theirs. What it lacks is a most for anything.
5. **By the size of a count alone**, if each part needed the ten counts that row (b) of section 2 gives the VEML7700 for a third of a stop: the OPT3001 would read to EV 1.9, the VEML7700 to EV 0.6, the OPT4048 to EV −0.3, the OPT4001 to EV −2.6 and the TSL2591 to EV −5.3 (my sums: log2(10 counts × lux a count × 38.01)). So the one accurate part on a small board today, the OPT4048, is worth a stop over the VEML7700 by this measure, and the OPT4001 three. Whether any of them needs ten counts, or two, or fifty, is what no maker states.

## 5. Optics

### What a lens does and does not do

A lens in front of a sensor does not make the scene brighter. The sensor then sees the lens, filled with the scene's own brightness, where it saw the tube's mouth. The light on it is π × L × T × sin²(the half-angle of the lens as the sensor sees it), with T the share of light the glass passes. For a lens of f-number N that half-angle has a sine of 1 ÷ 2N, so the light is π × L × T ÷ 4N². Against the 30° tube's π × L × 0.0670 (my sums, standard optics; no source was read for the formula):

| Lens | Light on the sensor against the 30° tube, no loss in the glass | With 10 % lost |
|---|---|---|
| f/2.8 | −1.1 stops | −1.2 |
| f/2 | −0.1 | −0.25 |
| f/1.93 | 0 | −0.15 |
| f/1.4 | +0.9 | +0.8 |
| f/1 | +1.9 | +1.75 |
| f/0.7 | +2.9 | +2.8 |
| f/0.5, the limit | +3.9 | +3.75 |

- **A lens slower than f/2 gains nothing over the bare tube.** 1 ÷ (2 × sin 15°) = 1.93.
- **The most any lens, mirror or light funnel can gain is 3.9 stops**, the whole of what the tube throws away. Nothing in front of a sensor can put more light on it than the bare sensor would get from a scene that filled half the sky. A funnel-shaped collector has the same limit as a lens, for the same reason (my reasoning).
- **A real gain is one to two stops**, from a lens of f/1.4 to f/1.

**What a lens does give is the metering angle from the sensor's size, in a short body.** With a lens the angle is 2 × atan(half the sensor's width ÷ the focal length), and its edge is as sharp as the lens is good.

- For the VEML7700, whose sensitive part is 0.336 mm across ([`metering-angle.md`](metering-angle.md)), a 30° angle wants a focal length of 0.336 ÷ (2 × tan 15°) = 0.63 mm, and a lens that wide for f/1 (my sums). The sensitive part is inside a clear package at a depth Vishay does not give, and 0.45 mm off the package's middle. **That is not a thing a builder can make or set.** A lens does not suit this sensor, nor any of the parts in section 4, which are as small or smaller.
- For a photodiode 2.7 mm across (section 6), the same angle wants a focal length of 5.1 mm and a lens 5 mm wide for f/1. That is a small moulded lens, and it is how the meters below are made.

### How commercial meters get their low end

What the makers' documents say, and no more (section 1's table):

- **A photodiode, in every meter that names its sensor.** None gives the cell's size, and none gives its lens's f-number.
- **A lens, where the maker says how the angle is made**: Sekonic's L-308X has a "Lens (light receiving angle of 40°)" and reads from EV 0 [21]; its L-208 has a "lens (light receiving angle of 33°)" and reads from EV 3 [22]. Gossen names no lens for its 25° to 30° meters. Every spot meter looks through an objective lens.
- **An amplifier that works in logarithms**, where the maker says anything of the circuit: Gossen's Profisix, the darkest-reading 30° meter found, "Its output current is measured logarithmically" [29].
- **A narrower angle reads less dark, but by less than a bare tube would lose.** Gossen's Starlite 2 reads from EV 0 at 5° and from EV 2 at 1° [26]: two stops. A bare tube would lose log2(sin²(2.5°) ÷ sin²(0.5°)) = 4.6 stops (my sum). The lens makes up the rest.
- **How much of any meter's low end is the cell's size, how much the lens and how much the amplifier is not stated by anyone.**

One instrument from another field shows how far a lens and a long count go. Unihedron's Sky Quality Meter with a lens reads the brightness of the night sky. Its maker: "A TAOS TSL237S sensor is used", behind "a near-infrared blocking filter" and a lens, with "The Full Width Half Maximum (FWHM) is then ∼20°"; it "should accurately read from about 16 to 23" magnitudes a square arcsecond, to "±10%"; and "Under the very darkest conditions ... the meter may take up to a minute to complete its measurement" [42]. By the maker's own conversion, cd/m² = 10.8 × 10⁴ × 10^(−0.4 × magnitudes), that range is 0.043 to 0.000068 cd/m²: EV −1.5 to EV −10.8 (my sums). So a 20° instrument sold to amateurs reads ten stops darker than any exposure meter in section 1. It pays with the minute, and with the bright end: "it is necessary to sacrifice the ability to record daytime sky surface brightnesses". Its sensor is the TSL237 of section 4, which its maker no longer makes.

### What it would cost a builder

- **Parts:** a lens of about 5 mm and f/1, a holder that sets it at its focal length from the sensor to a tenth of a millimetre or so, and a sensor large enough to be worth it. None was priced.
- **Calibration:** the one adjustment still takes up a lens's loss and a holder's error, because they multiply the light by a fixed amount. What changes is the metering angle's proof: it is no longer a tube's shape, which can be measured with a ruler, but a lens's focus, which has to be measured with a lamp.
- **A new way to be wrong:** a lens passes infrared light as well as visible, and brings stray light from outside the angle to the sensor by reflection inside itself. Neither was looked into.

## 6. A photodiode and amplifier

This is what the serious meters use: every meter in section 1 that names its light sensor names a silicon photodiode, and the darkest-reading of them measures its current "logarithmically" [29].

What it would take, from the data sheet of the one photodiode read that is made to follow the eye, Vishay's BPW21R [15]:

- **The cell is big.** "Radiant sensitive area (in mm2): 7.5", a square of 2.7 mm, against 0.336 mm for the VEML7700: sixty-six times the area (my sum). It gives 9 nA for each lux, typical, with "Adapted to human eye responsivity", a peak at 565 nm and half response at 420 and 675 nm. It is "linear over seven decades", and it is in a metal can with a glass window.
- **The currents behind the 30° tube** (my sums: lux at the sensor × 9 nA):

| Scene | Lux at the sensor | Current |
|---|---|---|
| EV 17 | 3 450 | 31 µA |
| EV 1.2, today's floor | 0.060 | 540 pA |
| EV 0 | 0.026 | 237 pA |
| EV −3 | 0.0033 | 30 pA |
| EV −5 | 0.00082 | 7.4 pA |
| EV −8 | 0.00010 | 0.9 pA |

- **Those are small but ordinary currents.** The cell's "Dark resistance" is 38 GΩ typical, so an amplifier that holds it within a millivolt of nothing adds 1 mV ÷ 38 GΩ = 0.03 pA (my sum). An amplifier made for this work has an input current of 0.025 pA at most at 25 °C, and 2 pA at most at the ends of its temperature range [16]. At room temperature both are under a hundredth of the signal at EV −5. On paper this reads five to eight stops darker than any part in section 4.
- **What makes it hard is the board, not the parts.** The amplifier's maker: "any circuit which must operate with less than 1000 pA of leakage current requires special layout of the PCB", and "under conditions of high humidity or dust or contamination, the surface leakage will be appreciable"; it asks for a ring of copper round the input on both sides of the board, or for the input pin to be bent "up in the air" and soldered to nothing but the parts ([16] pages 19 and 20).
- **And the range.** From EV −5 to EV 17 the current runs over four million to one. One amplifier does not span that. It takes switched ranges, each with its own resistor to be calibrated against the next, or a circuit that works in logarithms; the BPW21R's data sheet notes "a strictly logarithmic correlation between open circuit voltage and illumination", with a voltage that moves 2 mV a degree. Either way there is then an analogue voltage to measure, and the board's own converter was not looked into.
- **The cell varies two to one.** Its current at 1 000 lux is "4.5" at least and "9" typical, in microamps. The one adjustment takes that up.
- **What is not stated:** how closely the BPW21R follows the eye, as a figure; its answer to infrared; a most for its sensitivity; whether it is still made (its data sheet is of 2011, and Vishay's page for it was open on the day).

**Does it belong in a kit a hobbyist solders?** Not this kit (my judgement). The meter today is bought boards and some wire. This is a circuit of the project's own, on a board of the project's own, with a part of it that must be kept clean and dry, a step between ranges to calibrate, and nothing a builder can check without a second instrument. It is the right way to a meter that reads EV −5. It is a second design, not a change to this one.

## 7. What cannot be known without parts in hand

The issue of things to measure on a built meter ([#7](https://github.com/laoist/lightmeat/issues/7)) and [`calibration.md`](calibration.md) section 7 already hold ten covered readings and the nine stations. These are further checks and do not repeat those. Each wants the firmware to show raw counts at a fixed gain and integration time, which the change now under way to the sensor's driver allows.

1. **The dark reading as a spread, not ten figures.** Tube covered, in a dark room, gain 2 and 800 ms: 200 readings, written down as how many of each count. It answers three things at once: whether there is a steady offset to take off, how big the hop is, and whether a count of 1 ever appears. Rows (b) and (c) of section 2 stand or fall on it.
2. **The same, cold and warm.** Once at room temperature, once after the meter has sat outdoors on a cold evening, once warm from a pocket. Night work is cold work, and no maker gives the dark reading's change with temperature.
3. **The same, straight after switching on and after a minute.** Whether the first readings differ.
4. **Whether the sensor is straight near nothing.** One small steady lamp in a dark room, the meter on a table. Read at one distance, then at 1.41 times and at 2 times that distance: the light halves and quarters. Start where the meter shows about 80 counts and go down to about 5. The counts, less the dark reading, should halve each time. Where they stop halving is the real floor. This needs no reference meter, only a tape measure and a lamp small against the distance.
5. **Which lux a count is right, 0.0042 or 0.0036.** A lux meter beside the bare sensor board, no tube, in even light of about 50 lux, at gain 2 and 100 ms: 0.0336 a count gives about 1 490 counts and 0.0288 gives about 1 740 (my sums). A cheap lux meter is good enough to tell 17 % apart at that level.
6. **How long a reading really takes at 800 ms**, timed over 20 readings. Vishay allows ±30 %.
7. **Whether averaging helps as the sum says.** From the 200 readings of check 1, or 200 more in the dimmest light of check 4: the spread of single readings against the spread of the averages of fours and of sixteens. If the hop is random the second is half the first and the third a quarter.
8. **The white channel in three lights.** The ratio of white counts to ALS counts in daylight, under a white LED bulb and under a halogen lamp. Vishay's chart has no daylight. If daylight and halogen cannot be told apart, the channel is no use for correcting tungsten light.
9. **Whether the tube's plastic passes infrared.** TI warns that "many dark windows attenuate visible light but transmit infrared light" ([9] page 11); whether printed black PETG does is not known. A television remote control pointed at the side of the tube, in the dark, with the mouth covered: any counts on the white channel are infrared coming through the wall. It matters more for a part that sees infrared, such as the TSL2591.
10. **If other parts are bought: all of them on one wall.** Each behind the same printed tube in turn, checks 1 and 4 for each, and the nine stations' dark end and tungsten stations for each. This is the only way to learn the figure no maker gives, and it is the measurement that should decide between them.
11. **The tungsten station for a two-cell part.** For a TSL2591 or an LTR-329, stations 8 and 9 of the procedure matter most: the difference between its reading under the filament lamp and in daylight, at the same EV by the reference, is the error its formula leaves.

## 8. Recommendation

Weighted to accuracy, as the owner's rule asks.

1. **Keep the VEML7700 in this meter.** It follows the eye by a filter, [`calibration.md`](calibration.md) is built on it, and on paper it reaches EV 0 at 30°, which is where Sekonic's L-308X and Gossen's Digisix 2 stop. The one part on a small board that is plainly more accurate, the OPT4048, is worth about a stop more by the size of its count, and its noise is no better known.
2. **Measure before changing anything.** Checks 1, 4, 5 and 7 of section 7 need a built meter, a dark room, a small lamp, a tape measure and a cheap lux meter. They answer what the data sheets cannot: whether there is a dark reading to take off, where the sensor stops being straight, which lux a count is true, and whether averaging helps.
3. **Then use the part better, in the meter's own driver**, as far as the checks allow:
   - go straight to gain 2 and 800 ms when the last reading was dark, and spend the four seconds a dark reading already takes on four readings, averaged;
   - take off a measured dark reading, if check 1 shows a steady one, and not otherwise;
   - set the floor as a number of counts found by check 4, in place of today's 0.06 lux from a typical figure;
   - use the lux a count that check 5 finds.
4. **Do not promise what has not been measured.** If check 1 shows the data sheet's offset and no way to take it off, today's floor is half a stop too low for a third of a stop, and it should rise. A reading between the measured floor and nothing could be shown with a mark of doubt in place of "too dark", as Hedeco does in words; that is for the owner (question 4).
5. **The 45° tube stays the cheapest stop in the dark**: 1.1 stops for no change of parts. With the sensor used better it would read to about EV −1 (my sum: EV 0 less 1.13).
6. **No lens, and no light funnel, for this sensor.**
7. **If EV 0 is not dark enough, change the part and choose it on the bench.** A TSL2591 board and an OPT4048 board, each behind the same tube, through checks 1, 4, 10 and 11. On paper the TSL2591 is the dark one and the Texas Instruments part the true one. The OPT4001 would be the best of both, three stops finer than the VEML7700 with its maker's figures for accuracy, if a small board for it is on sale again.
8. **Record the photodiode and amplifier as the way to EV −5**, for a later design with a board of its own. It is how every serious meter does it, and nothing else found gets there with a response made to follow the eye.

## 9. What each option would change

| Option | Firmware | Spec and guides | Build and case | Calibration |
|---|---|---|---|---|
| **Use the VEML7700 better** | The driver: a dark path that reads at gain 2 and 800 ms, averages, and takes off a stored dark reading if there is one. `tooDark` as counts. Tests whose expected values are the sums of section 2. If a dark reading is stored: one more stored value, so the layout number rises and every meter starts as new once, and one more row in the settings | Spec: "Reading", and the known risks "Low-light floor" and "Slow readings in the dark". `docs/using.md`: what the meter does in the dark, and how long it takes | None | One more step if a dark reading is stored: cover the tube and press. Otherwise none |
| **The 45° tube for night work** | None | A line in `docs/using.md` | None; it is the second tube already | Its own figure, as now |
| **Another sensor on a board** | A driver and a counts-to-lux rule for that part, in the project's own tested code; the bright end handled that part's way, without Vishay's correction formula; a new address. For the OPT4048, four channels of 800 ms each unless fewer can be read, which was not checked | Spec: the Build table, the wiring, the known risks about the sensor. `docs/build.md`: the part, its price, its solder pads. [`calibration.md`](calibration.md) sections 2, 3 and 5 are about the VEML7700 and would be redone. An ADR, since it is hard to reverse | The same four wires. The sensor's pocket in `case/lightmeat.scad`, and where its sensitive part sits under the tube, change with the board. `docs/wiring.svg` is drawn again | The procedure stands. The figures to expect change |
| **A lens** | None | The metering angle becomes a lens's and has to be measured with a lamp | A lens, a holder to a tenth of a millimetre, a new front to the case | The one adjustment still serves |
| **A photodiode and amplifier** | A reader for a converter in place of a sensor on I²C; ranges or a logarithm; a dark reading for each range | Most of the Build section | A printed circuit board of the project's own, an amplifier, a converter, a screened and clean input, a new case | A step for each range, and the dark reading at more than one temperature |

## 10. Questions for the owner

1. **How dark is dark enough?** EV 0 at 30° puts the meter with Sekonic's L-308X and covers what a pinhole camera can expose in a night. EV −2.5 puts it with Gossen's best and serves a lens under a full moon. They are different projects: the first is firmware, the second a different sensor at least.
2. **How long may a reading take in the dark?** Four seconds, as now, buys about EV 0. Fifteen buys perhaps a third of a stop more.
3. **Is one more step at calibration acceptable**, covering the tube and pressing, with one more stored value and every meter starting as new once? It is the price of taking the dark reading off.
4. **Below the floor: "too dark", or a reading with a mark of doubt?** The meter already marks a time it cannot stand behind. A doubtful EV would be more use to a photographer than none, and less honest than a floor.
5. **Will the owner buy two boards for the bench**, a TSL2591 and an OPT4048, to run beside the VEML7700 when the first meter is built? It is the only way to learn what no maker states.
6. **Which matters more in the dark: daylight fading, or lamps?** A sensor that sees infrared is at its worst under filament lamps. If night work for these users is mostly street and room light, that weighs against the TSL2591.
7. **Is a board of the project's own ever on the table?** If it is, the photodiode design is worth a study of its own. If the meter is always to be bought boards and wire, it is not.
8. **Should the guide send night work to the 45° tube?** It is a stop for nothing, and it takes in more of a scene whose dark parts already pull the reading down.

## Not checked

- **Nothing was built or measured.** Every floor here is a sum from a maker's typical figure and one picture in a maker's note.
- **The figures read from Fig. 4 and Fig. 16 of Vishay's note** were read by eye from a picture: the counts of each reading, and so the mean and the spread.
- **Whether the hop in the dark is random**, which the gain from averaging rests on.
- **What the VEML7700 does between nothing and 5 counts**, beyond Vishay's one sentence and one picture.
- **Any maker's figure for noise in the dark, or for how steady a dark reading is.** None was found for any part. The TSL2591's noise is given at one bright point.
- **How any dark reading moves with temperature.** TI's data sheet has a plot of it for the OPT3001; it was not read.
- **The lux a count of the TSL2591.** It is the common library's, read through a tool, and the library calls its own figures preliminary. The ams notes on working out a lux formula that were read are for other parts.
- **The TSL2591 under tungsten light.** No figure from its maker.
- **The LTR-329's formula**, which is in an appendix that was not read, the conditions for its dark count, and whether the part is still made.
- **Whether the BH1750 is still made.** It is missing from ROHM's 2024 catalogue, and distributors' pages seen only as search results call it not for new designs; ROHM's own statement was not found.
- **Whether the TSL237 can still be bought.** "Discontinued" is from the maker's page through a tool.
- **Whether the AS7341 is on a small board, and its angle and current.**
- **The OPT4048's time for one reading** when only its lux channel is wanted.
- **TI's note SBEA002**, on why it asks for a field of view of ±35° or more over its sensors.
- **Boards on sale.** Shop pages were read through a tool on one day. Only well-known shops and one marketplace were looked at; generic boards from other sellers were not.
- **Prices**, for anything.
- **ROHM's BU27034ANUC and Vishay's VEML3235**: seen, not followed.
- **The formula for the light a lens puts on a sensor** is standard optics, from no source read here. The limit on a light funnel is my reasoning.
- **Infrared through a lens, and through printed black PETG.**
- **Any photodiode but the BPW21R**, any amplifier but the one read, and any converter. The amplifier's offset voltage was not read clearly from its data sheet; a millivolt was taken. The XIAO's own converter was not looked into.
- **Whether the BPW21R is still made.**
- **How commercial meters are built inside.** No maker gives its cell's size, its lens's f-number or its circuit, but for Gossen's one sentence.
- **Whether Gossen's "–2.5" holds for reflected light.** Its manuals give one range for both ways of metering.
- **Sekonic's manuals** were read as copies on shops' and a hire firm's sites, but for one in Japanese from Sekonic. Sekonic gives "0.10 cd/m²" beside EV −1 for the L-858D, and by its own K EV −1 is 0.0625; the EV is what is used here.
- **Meters not confirmed**: Doomo, AstrHori, the KEKS KM-Q's range, TTArtisan's range. Voigtländer's page was read through a tool.
- **The helpers' reports.** Five of their quotations were checked against the files they downloaded, and Kodak's table was looked at as a picture. The rest are as reported.
- **Kodak's AC-61 itself.** It was read as an Army manual reprints it. ANSI PH2.7, the exposure guide, was not found free.
- **The Navy's charts of natural light** were read as one page reproduced in another report [47]; the report itself could not be reached.
- **A standards body's figure for a lit facade or a lamp-lit room.** None was reached.
- **How much lower than a suggested exposure a 30° meter reads on a real night scene.** No source; it is why a floor needs room under it.

## Sources

All read on 2026-12-17. "Helper" marks what one of the two helpers read and reported; how it was read is as the helper said.

1. Vishay, VEML7700 data sheet, rev. 1.8, 28-Nov-2024, document 84286, pages 1, 2 and 6: https://www.vishay.com/docs/84286/veml7700.pdf. Extracted text.
2. Vishay, application note "Designing the VEML7700 Into an Application", revision 06-Mar-2025, document 84323, pages 3 to 8, 12 to 16 and 22: https://www.vishay.com/docs/84323/designingveml7700.pdf. Extracted text; pages 7 and 14 as pictures.
3. Vishay, the same note, revision 20-Sep-2019: as read for [`calibration.md`](calibration.md), its source 12. Not read again.
4. ams OSRAM, TSL2591 data sheet, DS000338, v3-00, 2023-Feb-08, pages 2, 7 to 9, 12 and 14: https://look.ams-osram.com/m/c901de8e97608f8/original/TSL2591-DS000338.pdf. Extracted text.
5. ams OSRAM, product page for the TSL25911, for the words on whether it can be ordered: https://ams-osram.com/products/sensor-solutions/ambient-light-color-spectral-proximity-sensors/ams-tsl25911-ambient-light-sensor. The page's own text.
6. Adafruit TSL2591 library, `Adafruit_TSL2591.cpp` and `Adafruit_TSL2591.h` on the main branch: https://raw.githubusercontent.com/adafruit/Adafruit_TSL2591_Library/master/Adafruit_TSL2591.cpp (t)
7. Texas Instruments, OPT4001 data sheet, SBOS993A, December 2021, revised December 2022, pages 1, 6, 7, 21 and 36: https://www.ti.com/lit/ds/symlink/opt4001.pdf. Extracted text.
8. Texas Instruments, OPT4048 data sheet, SBOSA84, December 2022, pages 1, 5, 6 and 18: https://www.ti.com/lit/ds/symlink/opt4048.pdf. Extracted text.
9. Texas Instruments, OPT3001 data sheet, SBOS681C, July 2014, revised November 2017, pages 1, 5, 11, 12 and 27: https://www.ti.com/lit/ds/symlink/opt3001.pdf. Extracted text.
10. Lite-On, LTR-329ALS-01 data sheet, effective 09/04/2014, pages 6, 7 and 13 to 16: https://optoelectronics.liteon.com/upload/download/DS86-2014-0006/LTR-329ALS-01_DS_V1.pdf. Extracted text.
11. ROHM, BH1750FVI data sheet, Rev. C, 2010.04, pages 1, 2 and 11, a copy on a retailer's site, ROHM's own link being dead: https://www.elechouse.com/elechouse/images/product/Digital%20light%20Sensor/bh1750fvi-e.pdf. And ROHM's short-form catalogue of 2024, sensors, page 81 as printed, which lists the BH1721FVC, BH1730FVC and BU27034ANUC and not the BH1750FVI: https://fscdn.rohm.com/en/products/databook/catalog/common/shortform2024/SF2024_EN_Sensors&MEMS.pdf. Extracted text.
12. ams OSRAM, AS7341 data sheet, DS000504, v3-00, 2020-Jun-25, pages 15, 16, 23 and 34: https://look.ams-osram.com/m/24266a3e584de4db/original/AS7341-DS000504.pdf. Extracted text. Its product page, for the words on whether it can be ordered: https://ams-osram.com/products/sensor-solutions/ambient-light-color-spectral-proximity-sensors/ams-as7341-11-channel-spectral-color-sensor
13. ams OSRAM, TSL237 data sheet, DS000156, v1-01, 2018-Mar-27, pages 2, 6 and 7: https://look.ams-osram.com/m/7de13fb52f0fa149/original/TSL237-DS000156.pdf. Extracted text. Its product page, for "Discontinued": https://ams-osram.com/products/photodetectors/photodiodes/ams-tsl237-light-to-frequency (t)
14. Vishay, VEML3235 data sheet, rev. 1.6, 19-Dec-2024, document 80131, pages 1, 2 and 8: https://www.vishay.com/docs/80131/veml3235.pdf. Extracted text.
15. Vishay, BPW21R data sheet, rev. 1.7, 23-Nov-11, document 81519, pages 1 and 2, at the address Vishay's product page links: https://www.vishay.com/docs/81519/bpw12r.pdf. Extracted text.
16. Texas Instruments, LMC6001 data sheet, SNOS694I, March 1995, revised September 2015, pages 1, 5, 19 and 20: https://www.ti.com/lit/ds/symlink/lmc6001.pdf. Extracted text.
17. Shop pages, for what is on sale: https://www.adafruit.com/product/1980 (TSL2591, "In stock"), https://www.adafruit.com/product/6335 (OPT4048, "In stock"), https://www.adafruit.com/product/4681 (BH1750, "In stock"), https://www.adafruit.com/product/5591 (LTR-329, "In stock"), https://www.tindie.com/products/helmutlord/opt4001-precision-ambient-light-sensor-stemma-qt/ (OPT4001, "Sold out since Apr 02, 2026"). All (t).
18. Sekonic L-858D operating manual, section 10, a copy on a retailer's site: https://www.adorama.com/col/productManuals/SK401858GX.pdf. Sekonic's own page agrees: https://sekonic.com/sekonic-l-858d-u-speedmaster-light-meter/. Helper, extracted text; the range and the repeat accuracy checked by me against the file.
19. Sekonic L-758D, Sekonic's own manual in Japanese: https://www.sekonic.co.jp/wordpress/wp-content/themes/herab/download/support/L-758D.pdf; and the English manual, a copy on a hire firm's site: https://www.lensrentals.com/product-assets/802de77e-b0ec-4c9a-ac16-0cb0715e78fe/l-758_operating_manual_english.pdf. Helper, extracted text.
20. Sekonic L-478D operating manual, section 9, a copy on a retailer's site: https://www.adorama.com/col/productManuals/SKL478D.pdf. Helper, extracted text.
21. Sekonic L-308X operating manual, section 9, a copy on a retailer's site: https://www.adorama.com/col/productManuals/SKSK401305.pdf. Helper, extracted text.
22. Sekonic L-208 operating instructions, a scan on a third-party archive: https://www.cameramanuals.org/flashes_meters/sekonic_l-208.pdf. Helper, as a picture.
23. Sekonic L-398A operating instructions, section 2, a copy on a distributor's site: https://cdn.manfrotto.com/media/downloadable/manual/Sekonic-L-398A%20Operating%20Instructions.pdf. Helper, extracted text.
24. Gossen Digipro F2, maker's operating instructions, "Technical data": https://www.gossen-photo.de/wp-content/uploads/DL/FOTO/Anleitung/DIGIPROF2/GA_DigiproF2_DEGB_20150204.pdf. Helper, extracted text; the range and the angle checked by me against the file.
25. Gossen Sixtomat F2, maker's operating instructions: https://www.gossen-photo.de/wp-content/uploads/DL/FOTO/Anleitung/SIXTOMATF2/GA_SixtomatF2_DEGB_20190827.pdf. Helper, extracted text.
26. Gossen Starlite 2, maker's operating instructions, "Technical data": https://www.gossen-photo.de/wp-content/uploads/DL/FOTO/Anleitung/STARLITE_2/BA_Starlite%202_GB_20140822.pdf. Helper, extracted text.
27. Gossen Digisix 2 and Digiflash 2, maker's operating instructions: https://www.gossen-photo.de/wp-content/uploads/DL/FOTO/Anleitung/GA_Digisix2_Digiflash2.pdf. Helper, extracted text.
28. Gossen, catalogue of exposure meters, 2014, the comparison table: https://www.gossen-photo.de/wp-content/uploads/DL/FOTO/GOSSEN_Katalog_Belichtungsmesser_GB_V4.pdf. Helper, extracted text.
29. Gossen Profisix, maker's instructions, pages 32 and 34 as printed, a scan on Gossen's site: https://www.gossen-photo.de/wp-content/uploads/DL/FOTO/AG/ba_profisix_gb.pdf. Helper, as pictures.
30. Gossen Luna-Pro sbc, the American edition, "Specifications", a scan on a third-party archive: https://mail.butkus.org/chinon/flashes_meters/luna-pro_sbc/Luna-pro_sbc.pdf. Helper, as a picture.
31. Gossen Lunasix 3, maker's instructions, pages 4, 18, 22, 26, 28 and 32 as printed, a scan on Gossen's site: https://www.gossen-photo.de/wp-content/uploads/DL/FOTO/AG/ba_lunasix3_gb.pdf. Helper, as pictures.
32. Pentax Digital Spotmeter, "Specifications", a scan on a third-party archive: https://www.cameramanuals.org/pentax_pdf/pentax_digital_spotmeter.pdf. Helper, as a picture.
33. Minolta Spotmeter F, "Technical details", a scan on a third-party archive: https://www.cameramanuals.org/flashes_meters/minolta_spotmeter_f-1.pdf. Helper, as a picture.
34. Minolta Auto Meter VF, "Specifications", a scan on a third-party archive: https://www.cameramanuals.org/flashes_meters/minolta_auto_meter_VF.pdf. Helper, the scan's text.
35. Kenko KFM-1100, maker's manual, page 35: https://kenkoglobal.com/download/product/630b071a4e5b4.pdf. Helper, as a picture.
36. Kenko KFM-2200, maker's manual, page 44: https://kenkoglobal.com/download/product/5bf55915acd16.pdf. Helper, as a picture.
37. Hedeco Lime Two, maker's manual V2.2, sections 1.5, 4.1 and 6: https://hedeco.de/downloads/241119_manual.pdf. Helper, extracted text.
38. KEKS KM02, maker's manual, "Technical Data": https://cdn.shopify.com/s/files/1/0818/3129/7238/files/keks_km02_user_manual.pdf; and the maker's page for the KM-Q, which gives no range: https://www.kekscameras.com/products/kmq-light-meter. Helper, as a picture and as text.
39. Reveni Labs, maker's manuals: https://www.reveni-labs.com/light-meter-mk2-user-manual, https://www.reveni-labs.com/spot-meter-mk3-user-manual and https://www.reveni-labs.com/lumo-user-manual. Helper, the pages' text.
40. Voigtländer VC Meter II, Cosina's page: https://www.cosina.co.jp/voigtlander/en/accessories/vc-meter-ii/ (t)
41. TTArtisan Light Meter II, maker's page: https://www.ttartisan.com/?light-meter/97.html. Helper, the page's text.
42. Unihedron, Sky Quality Meter with lens: the instruction sheet, http://unihedron.com/projects/sqm-l/Instruction_sheet.pdf; the maker's questions and answers, http://unihedron.com/projects/darksky/faqsqml.php; and its converter, http://unihedron.com/projects/darksky/magconv.php. Helper, extracted text; two lines checked by me against the file.
43. Kodak publication AC-61, "Pictures by Existing Light", table "Suggested Existing-Light Exposures for Kodak Film", as reprinted "courtesy of Eastman Kodak Company" in a United States Army manual, STP 11-25V13-SM-TG, 2002, pages I-34 and I-35: https://archive.org/download/manualzilla-id-5645941/5645941.pdf. Helper, as pictures; page I-34 looked at by me.
44. Kodak publication AF-1, "Kodak Films — Color and Black-and-White", 1981, page D 32, the existing-light table for Tri-X: https://archive.org/download/kodak-films-color-and-b-w/Kodak%20Films%20Color%20and%20B%26W.pdf. Helper, as a picture.
45. Hänel and others, "Measuring night sky brightness: methods and challenges", Journal of Quantitative Spectroscopy and Radiative Transfer 205 (2018), table 2, the authors' copy: https://arxiv.org/pdf/1709.09558. Helper, extracted text; four rows checked by me against the file.
46. Kyba, Mohar and Posch, "How bright is moonlight?", Astronomy & Geophysics 58 (2017), pages 1.31 and 1.32, an author's copy: https://gfzpublic.gfz-potsdam.de/pubman/item/item_2022891_5/component/file_2029888/2022891.pdf. Helper, extracted text; three figures checked by me against the file.
47. United States Navy, Bureau of Ships, "Natural Illumination Charts", report 374-1, 1952, its summary page as reproduced in Duntley, "Improved Nomographs for Calculating Visibility by Swimmers", 1960, figure 1: https://misclab.umeoce.maine.edu/education/VisibilityLab/reports/SIO_60-5-3.pdf. Helper, as a picture.
48. Texas Department of Transportation, Highway Illumination Manual, "Illuminance and Luminance Design Values for Continuous Lighting", which says its figures are from a table of the road builders' association's design guide: https://www.txdot.gov/manuals/trf/hwi/lighting_design_and_layout/illumination_levels-i1004163/illuminance_and_luminance_design_values_for_contin.html. Helper, the page's text.
