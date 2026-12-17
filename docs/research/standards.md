# Standards research: what the meter should be designed to, and whether it is

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-17 for the issue on standards. It answers one question: which standards should the **meter** be designed to, and does it follow them. It is research only. Nothing in the firmware, the case model, the spec or the guides was changed.

**Nothing here has been built, tested or measured.** No meter exists yet.

How it was checked:

- **The standards.** Each standard's free sample or preview was downloaded and read as extracted text, with tables and drawings also looked at as pictures. One standard, ISO 2720, was read whole through an Indian standard whose foreword says it is identical. For each standard the table in section 1 says how much of it was read. ISO's own site refused every request, so whether a standard is current comes from ISO's open data file [2].
- **Who read what.** The reading was split among helpers working at once, each given one field and told to use primary sources, and their reports were put together here. I read for myself the repo, the accessory shoe's drawings [10], the open hardware association's pages [22] [23] and the licences in the repo [25].
- **(t)** marks something read only through a tool that fetches a page and answers questions about it. Words in quotation marks from those are as the tool returned them.
- **This meter.** `docs/spec-v1.md`, `docs/build.md`, `lib/exposure/scales.cpp`, `lib/exposure/exposure.cpp`, `case/lightmeat.scad`, `LICENSE`, `LICENSE-CERN-OHL-S-2.0.txt`, `README.md`.
- Sums marked "my sum" are mine, and so is anything marked "my reading" or "my judgement".

It builds on [`calibration.md`](calibration.md) and [`metering-angle.md`](metering-angle.md) and does not repeat them. A "stop" is a doubling or halving of light.

## Headline

**The meter follows the standards that matter for what it shows**: its aperture, shutter and ISO scales match the standard series value for value wherever a series could be read, its constant of 12.5 is inside the 10.6 to 13.4 that ISO 2720 allows, and its shoe foot fits the standard shoe on paper.

**What to change is small**: state the constant in the guide, correct one comment in the code, give the shoe foot its source and a little more room, put the cell on a plug, fix the libraries' versions, and give the design its licence notices (section 7).

**No standard gives a photographic light meter a class or a mark of accuracy that this one could claim.** The standards for photometers describe how a meter's quality is stated; the honest course is to claim no class and to measure and state the meter's own figures (section 5).

## 1. The standards to design to

| Standard | What it fixes | How much of it was read | Does the meter follow it | What to change |
|---|---|---|---|---|
| ISO 2720:1974, hand-held exposure meters [1] | How a meter is calibrated; the limits of the constants K and C; the series its scales are chosen from; what an EV is; three ways of stating a metering angle. No figure for allowed error | Every clause, through IS 10917:1984, which is "identical with ISO 2720-1974". A scan: clause 6 and Table 2 were checked by eye | Mostly. K = 12.5 is inside 10.6 to 13.4. The scales are its series, with 64, 640 and 6400 where its table prints 63, 630 and 6300. The constant is not stated to the user. The sensor sees a little past 700 nm. The metering angle has not been measured in any of its three senses | State K = 12.5 in the guides. Once the tube is measured, say which of the three angles the figure is |
| ISO 2721:2013, exposure control built into film cameras [3] | The exposure a camera's own automatic control aims for. Says a camera's scales follow ISO 2720 | Introduction and clauses 1 to 5.3, from the free sample | It does not apply: the meter is not a camera | Nothing |
| ISO 517:2008, apertures [4] | The series of f-numbers, the calculated values of half and third stops, and how far a lens's marking may be from the truth | Clauses 1 to 4 and both tables, from the free sample | Yes for whole stops from f/1 to f/128. It gives no labels for thirds, so the meter's are convention. Past f/128 it is silent | Correct the comment in `lib/exposure/exposure.cpp`, lines 18 to 20 (below) |
| ISO 516:2019, shutter timing [5] | Shutter times as 1/2ⁿ seconds, how they are marked, and how far a shutter may be out | Clauses 1 to 5.1.2 and Table 1, from the free sample. Annex A was not in it | Yes | Nothing |
| ISO 6:1993, ISO 5800:1987, ISO 2240:2003, film speed [6] [7] [8] | What a speed is for black and white negative, colour negative and reversal film, and the series of speeds | ISO 6: clauses 1 to 7 and its table. ISO 5800: the 1987 scope and definitions, and the table of the 1979 edition it replaced. ISO 2240: clauses 1 to 6.1.1 of 2003, and the table of the 1994 edition it replaced | Yes: from 4 to 3200 the scale is the standards' series value for value. Below 4 and above 3200 no table was read | Nothing |
| EV: ISO 2720 clause 6.1 [1]; the APEX sums in the Exif standard's Annex C [9] | "Ev = log2(A²/t)", with A the f-number and t the time in seconds | The clauses themselves | Yes | Call the figure shown while calibrating "EV at ISO 100" in the guide |
| ISO 518:2006, the camera's accessory shoe [10] | The shoe's sizes and tolerances, and the space a camera must keep clear round it. It gives no sizes for the foot | The whole standard, five pages, from the free sample. Sizes read off its drawings by eye, by a helper and again by me | Yes on paper: the shoe foot goes into the smallest shoe the standard allows, with 0.1 to 0.2 mm to spare | Give the model's numbers their source; consider 0.1 mm more room in the foot's thickness; print a test (section 3) |
| ISO 1222:2010, tripod connections [11] | The two threads, and how deep a socket and how long a screw must be | The whole standard, from the free sample | The meter has no socket | If one is ever wanted: 1/4-20 UNC, at least 5.5 mm deep |
| ISO/CIE 19476:2014; CIE 231:2019; DIN 5032-7; JIS C 1609-1; BS 667 [12] to [17] | The figures by which a photometer's quality is stated, and the classes national standards sort photometers into | ISO/CIE 19476: contents, scope and part of clause 3.2. The others: an abstract, a contents list or a scope. The class limits come from a maker's summary [15] | No figure is stated for the meter, and it is in no class | Claim no class. Measure and state the meter's own figures (section 5) |
| Open Source Hardware Definition 1.0 [22] | What may be called open source hardware | The definition's page (t) | Yes, on the face of the three licences | Add licence notices to the design files; certify (section 6) |
| DIN SPEC 3105-1:2020, documenting open hardware [24] | What the documents must hold for someone else to build the thing | The authors' published text of the clauses, and DIN's contents list. Not DIN's own PDF | Mostly. There is no release number and no stated hardware version | Tag releases, and say which version of the case a guide is for |

## 2. The three scales, value by value

**Aperture.** ISO 517 gives the marking series for whole stops as "0,5 – 0,7 – 1 (or 1,0) – 1,4 – 2 – 2,8 – 4 – 5,6 – 8 – 11 – 16 – 22 – 32 – 45 – 64 – 90 – 128" (clause 3.2.1), each being 2 raised to a half-integer power (3.2.2). It says a whole stop "may be divided into two or three subdivisions" and gives the calculated value of each (3.2.4, Table 1). It gives no rounded label for a third: no 1.1, 3.5 or 7.1 [4]. ISO 2720 asks that a meter's intermediate divisions "shall be at one-third of a step intervals" and lists none either [1]. So **the labels for thirds are makers' convention, and no standard read fixes them.**

The meter's scale (`lib/exposure/scales.cpp`, lines 10 to 23) against ISO 517's Table 1. "Off by" is how far the label is from the calculated value, in stops, as 2 × log2(calculated ÷ label) (my sum):

| Whole stop: label, calculated | First third: label, calculated, off by | Second third: label, calculated, off by |
|---|---|---|
| 1.0, 1.000 | 1.1, 1.122, 0.06 | 1.2, 1.260, **0.14** |
| 1.4, 1.414 | 1.6, 1.587, 0.02 | 1.8, 1.782, 0.03 |
| 2.0, 2.000 | 2.2, 2.245, 0.06 | 2.5, 2.520, 0.02 |
| 2.8, 2.828 | 3.2, 3.175, 0.02 | 3.5, 3.564, 0.05 |
| 4.0, 4.000 | 4.5, 4.490, 0.01 | 5.0, 5.040, 0.02 |
| 5.6, 5.657 | 6.3, 6.350, 0.02 | 7.1, 7.127, 0.01 |
| 8.0, 8.000 | 9.0, 8.980, 0.01 | 10, 10.08, 0.02 |
| 11, 11.31 | 13, 12.70, 0.07 | 14, 14.25, 0.05 |
| 16, 16.00 | 18, 17.96, 0.01 | 20, 20.16, 0.02 |
| 22, 22.63 | 25, 25.40, 0.05 | 29, 28.51, 0.05 |
| 32, 32.00 | 36, 35.92, 0.01 | 40, 40.32, 0.02 |
| 45, 45.25 | 51, 50.80, 0.01 | 57, 57.02, 0.00 |
| 64, 64.00 | 72, 71.84, 0.01 | 81, 80.63, 0.01 |
| 90, 90.51 | 102, 101.6, 0.01 | 114, 114.0, 0.00 |
| 128, 128.0 | | |

- **Every whole stop from f/1 to f/128 is the standard's marking.** The whole stops f/11 and f/22 are each 0.08 stop from their calculated values, which is the standard's own rounding.
- **Two of the labels for thirds are not the nearest rounding**: 1.2 for 1.260 and 3.5 for 3.564. Both are what cameras and lenses print, and the spec asks for thirds "as cameras show them". No change.
- **The standard starts at f/0.5 and the meter at f/1.** No change unless a lens faster than f/1 is to be served.
- **Past f/128 the standard has nothing.** The meter carries on to f/1024, with whole stops by the same convention (180, 360 and 720 for 181.0, 362.0 and 724.1) and thirds as the nearest whole number. That is the meter's own extension, for pinholes, and is sound.
- **One thing in the code is not as its comment says.** A marking the user sets is used in the sums as the number printed (`lib/exposure/exposure.cpp`, line 40), and the comment on lines 18 to 20 says "the error is under a tenth of a stop". At f/1.2 it is 0.14 stop, since the scale's place there is really f/1.26. It is 0.08 at f/11 and f/22 and under 0.07 elsewhere. For times it is 0.09 stop at 1/15, 1/30 and 1/60 s, and 0.03 from 1/125 s on. A result is not affected: it is found from its place on the scale, not from its label.
- **It is small beside what a lens is allowed.** ISO 517 lets a lens's marked aperture be up to a third of a stop from the truth below f/5.6 and half a stop from f/5.6 up (Table 2) [4]. So the comment wants correcting; whether the sums should use a marking's place on the scale in place of its label is a matter of taste, and an exact aperture must stay the number it is.

**Shutter speeds.** ISO 516 has exposure times as 1/2ⁿ seconds, "....8,4,2,1,1/2,1/4,1/8,1/16,1/32,1/64,1/128,1/256,1/512,1/1 024,1/2 048...", marked "...8,4,2, 1,2,4,8, 15,30, 60, 125, 250, 500,1 000, 2 000..." (clauses 5.1 and 5.1.1) [5]. Times over a second are not marked as fractions.

| | Values |
|---|---|
| ISO 516's markings, as far as it prints them | 8, 4, 2 (seconds), 1, then 2, 4, 8, 15, 30, 60, 125, 250, 500, 1000, 2000 and on |
| ISO 2720's Table 2 | 1, 1/2, 1/4, 1/8, 1/15, 1/30, 1/60, 1/125, 1/250, 1/500, 1/1000 |
| The meter's shutter scale (`scales.cpp`, line 31) | 1, 2, 4, 8, 15, 30, 60, 125, 250, 500, 1000, 2000, 4000, 8000 |
| The meter's longer times (`scales.cpp`, line 109) | 2, 4, 8, 15, 30, 60 s |

**They agree value for value.** 1/4000 and 1/8000 are the next two of the same series. For the long times the standard's series would give 16, 32 and 64 s and the meter has 15, 30 and 60, which is what cameras mark; a time counted by hand is the time counted, so the label is the truth there. ISO 516 also gives what a shutter may be out by: 0.3 EV at 1/125 s and longer, 0.45 EV for faster speeds (Table 1, "target values") [5]. The meter's third of a stop is as fine as a camera can use.

**Film speeds.** What a speed is, in each standard:

| Film | Standard | The speed, in outline |
|---|---|---|
| Black and white negative | ISO 6:1993 [6] | From the exposure Hm that gives a density 0.10 above the film's base and fog, with the development fixed by a second point: S = 0.80 ÷ Hm |
| Colour negative | ISO 5800 [7] | From the exposures that give 0.15 above the least density on the colour curves: S = √2 ÷ Hm. This is the 1979 edition's sum; the 1987 edition says "No differences in speed values should result from the changes" |
| Colour reversal (slide) | ISO 2240:2003 [8] | From two points, 0.20 and 2.00 above the least density: S = 10 ÷ Hm |

So one number, such as 100, means three different measurements. The spec's **box speed** is the maker's figure and need not be any of them: Delta 3200 is the case already in the spec.

| | Series |
|---|---|
| ISO 6:1993, Table 1 | 12, 16, 20, 25, 32, 40, 50, 64, 80, 100, 125, 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1250, 1600, 2000, 2500, 3200 |
| ISO 5800:1979 and ISO 2240:1994 | 4, 5, 6, 8, 10, then as ISO 6 to 3200 |
| ISO 2720, Table 2 | 8, 10, 12, 16, 20, 25, 32, 40, 50, **63**, 80, 100, 125, 160, 200, 250, 320, 400, 500, **630**, 800, 1000, 1250, 1600, 2000, 2500, 3200, 4000, 5000, **6300**, 8000, 10 000 |
| The meter (`scales.cpp`, lines 34 to 43) | 1, 1.2, 1.6, 2, 2.5, 3, 4, 5, 6, 8, 10, 12, 16, 20, 25, 32, 40, 50, 64, 80, 100, 125, 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1250, 1600, 2000, 2500, 3200, 4000, 5000, 6400 |

- **From 4 to 3200 the meter's scale is the film standards' series, value for value.**
- **64, 640 and 6400 against 63, 630 and 6300.** The film standards print 64 and 640, the exposure-meter standard prints 63 and 630. Film boxes follow the film standards, and so does the meter. No change.
- **Below 4 and at 6400 no standard's table was read.** The meter's values there carry the series on by its own rule: a third of a stop below 4 is 3.1, then 2.5, 2.0, 1.6, 1.2 and 1.0 (my sum). No label is more than 0.06 stop from its exact value.

## 3. The accessory shoe and the shoe foot

ISO 518 draws the shoe, which is the camera's part, and gives the foot no sizes at all: it speaks of the "accessory foot" only to keep room for it [10]. So a foot is right when it goes into the smallest shoe the standard allows and is not loose in the largest.

| What | The standard's shoe (mm) | The model (`case/lightmeat.scad`, lines 79 to 83) | Room, smallest shoe to largest |
|---|---|---|---|
| Width of the slot, and of the foot's plate | 18.6, +0.2 −0 | `shoe_w = 18.4` | 0.2 to 0.4 |
| Height of the slot, and thickness of the plate | 2, +0.15 −0 | `shoe_t = 1.9` | 0.10 to 0.25 |
| Opening between the lips, and width of the neck | 12.5, +0.4 −0 | `shoe_neck_w = 12.3` | 0.2 to 0.6 |
| Thickness of the lips, and height of the neck | 1.5 at most | `shoe_neck_h = 2.2` | at least 0.7 |
| Length | 16, +3 −2 | `shoe_len = 18` | 4 longer than the shortest shoe, 1 shorter than the longest |
| Inside corners | radius 0.3 at most | square | |

- **The model's numbers are sound, and now have a source.** They are the standard's nominal sizes less 0.1 to 0.2 mm.
- **The thickness is the tight one.** 0.10 mm of room in the smallest shoe is less than a printer's usual error (my judgement). The foot is printed on its end, so the profile is drawn by the nozzle's path, where a print tends to come out a little fat. Taking `shoe_t` to 1.8 would give 0.2 to 0.35. A printed foot tried in two or three real shoes settles it. This is for [#27](https://github.com/laoist/lightmeat/issues/27).
- **A foot longer than the shoe is allowed for.** The foot goes in from the back until it meets the shoe's front stop, and the standard keeps a strip 20 mm wide and 25 mm long clear behind the shoe at the height of its floor (clause 3.1.2, Area C) [10].
- **The case is wider than the space the standard keeps clear.** A camera must keep everything within 25 mm of the shoe's centre line, to each side, no more than 2.0 mm above the shoe's top (Area A). The case is 76 mm wide, so it reaches 38 mm to each side, and its underside is at least 5.2 mm above the shoe's top (the 4.5 mm pad and at least 0.7 of the neck; my sum). So it clears anything the standard permits inside those 25 mm, and beyond them the standard promises nothing: a tall dial, a rewind crank or a prism could be in the way.
- **Shoes with springs are let off the sizes** ("the dimensions of the shoe can be changed", clause 1), and many cameras have them. The standard is the least a foot must fit, not a promise that it fits every camera.

## 4. The constant, the EV and the rest of ISO 2720

[`calibration.md`](calibration.md) read five of the standard's seven pages. The rest is now read [1]:

- **The sums (clause 6.2).** For reflected light K = L × t × S ÷ A², with L the luminance in candelas per square metre, t the time, S the speed and A the f-number. That is the sum in `evFromLux` and `expose`.
- **The limits (clause 6.3).** K is "10,6 to 13,4". The meter's 12.5 is inside, 0.10 stop under the top and 0.24 over the bottom (my sum). This confirms from the standard what [`calibration.md`](calibration.md) had from a secondary source.
- **A second constant for speeds on the logarithmic (DIN) scale**, K2, runs from 13.3 to 16.9 and is 1.26 times the first. Kenko's 14, which [`calibration.md`](calibration.md) found outside the limits, is outside the first range and inside the second. Which of the two Kenko means was not found.
- **The constant is to be told to the user**: it "may be marked on the nameplate of the exposure meter or given in the instruction manual" (clause 3.5). The meter's is in a code comment and in the research, and not in `docs/using.md` or `docs/build.md`.
- **No figure for accuracy.** "The criterion of overall accuracy of the meter shall be the deviation, from the stated value, of the constant K" (clause 4.1.1), and the scope says "Quality of product is not covered." So "meets ISO 2720" says how a meter is calibrated, not how close it is.
- **The EV** is "Exposure value defined by 2^Ev = A²/t" (clause 6.1): a pair of camera settings, with no film speed in it. The figure the meter shows while calibrating is the EV those settings would have at ISO 100, which is how makers use the word too. Saying "EV at ISO 100" once in the guide removes the doubt.
- **The metering angle** has three definitions (clause 4.2), given in [`calibration.md`](calibration.md). The tube's figure is none of them yet: it is the angle the tube's shape cuts off.

## 5. What the sensor allows

ISO/CIE 19476 states a photometer's quality as a list of figures, each "ideally zero" [12]. Set against what Vishay publishes for the VEML7700 [19] [20] and what the maker of a class B lux meter publishes [18]:

| Figure | What it says | What Vishay gives for the VEML7700 | Konica Minolta T-10A, for scale |
|---|---|---|---|
| f1′ | How far the sensor's answer to each colour is from the eye's | A plot against the eye's curve. No number | "Within 6% (f1′)" |
| f2 | How far the answer to light from the side is from the ideal | A plot, and "angle of half sensitivity of about ± 55°". No number | "(f2) Within 3%" |
| f3 | Straightness: twice the light reading twice as much | "strictly linear" to about 1000 lux, then a correction formula. No number | "±2% ±1 digit" |
| f6,T | Change with temperature | "Excellent temperature compensation". No number and no plot | "Within ±3%", with humidity |
| f5 | Fatigue: drift while lit | Nothing | Not looked for |
| f7 | Flickering light | "100 Hz and 120 Hz flicker noise rejection". No number | Not looked for |
| f_UV, f_IR | Answer to light the eye cannot see | A plot. Lights agree within "± 10 %", "Only a halogen lamp with strong infrared content may show higher values" | Not looked for |
| f11 | A step when the range changes | Nothing as a number | Not looked for |
| Accuracy of the lux figure | | None. Every figure in the data sheet is "typical", with no least and no most | Class AA of JIS C 1609-1 and class B of DIN 5032-7, as its maker states |

- **None of the figures can be stated for a VEML7700 from its maker's data.** Each is a plot or a phrase.
- **Such a meter can be put in no class.** The one table of class limits read is a maker's summary of DIN 5032-7, probably of an older edition [15]: class C, the lowest, asks f1′ of 9 % or less, f2 of 6 % or less and 20 % in all; class B asks 6 %, 3 % and 10 %. A class is claimed against measured figures, and there are none.
- **The classes are for lux meters, and this is not one.** A lux meter is judged on how well it takes in light from every side; the tube exists to shut that light out. What the meter is nearest to is a luminance meter, for which the standard has other figures. So even measured, the meter would have figures of its own and not a class (my reading).
- **In stops the figures are small.** 10 % is 0.14 stop, and a third of a stop is +26 % or −21 % (my sum). A sensor good to 10 % is good enough for a meter that shows thirds, if the 10 % can be shown.
- **Two sensors' makers do promise a figure.** Texas Instruments tests each OPT3001 and OPT4001 to read between 1800 and 2200 lux at 2000, which is ±10 %, and gives a drift of 0.01 % a degree [21]. [`hardware.md`](hardware.md) passed over both for other reasons.

This feeds [#36](https://github.com/laoist/lightmeat/issues/36).

## 6. The project itself: the licences, the definition and the certification

The project's licences are: the GNU General Public License, version 3 or later, for the firmware, the simulator, the tests and the tools; the CERN Open Hardware Licence Version 2, Strongly Reciprocal, for the design of the case and the wiring; and Creative Commons Attribution-ShareAlike 4.0 for the documents and the pictures. The name "lightmeat" and its mark are not licensed [25].

**Do they meet the open source hardware definition?** On their face, yes [22] [23] (t):

| The definition asks | The project |
|---|---|
| A licence that lets anyone study, modify, distribute, make and sell the design and hardware made from it | The hardware licence governs "the use, copying, modification, Conveying of Covered Source and Products, and the Making of Products" and permits each on its terms |
| Software the hardware needs, under a licence the Open Source Initiative has approved, or interfaces documented well enough to write a replacement | The GPL is one. The association's page says "All Open Source Initiative approved licenses are acceptable" |
| Documents free to share and change | CC BY-SA is one of the three the association recommends. It rules out only the "NonCommercial" and "NoDerivatives" kinds |
| Design files in the form they are edited in | The case is an OpenSCAD text file; the wiring's picture is drawn by a script in the repo |
| A licence "may require" credit, and a different name for what others make of the design | The name and the mark are kept back, which the definition allows for |

- **The hardware licence is one of those the association recommends for hardware**, in its strongly reciprocal form: whoever changes the design and passes it or its products on must publish the changes under the same licence.
- **Bought parts need not be open.** The association: closed parts are acceptable where "the closed component cannot require an NDA for access", and "Third-party components such as chips must have fully accessible and shareable datasheets". The board, the sensor, the screen and the cell are all bought with public data sheets. The hardware licence says the same in its own words, as "Available Components" (clause 1.7).

**The certification** is the association's own, and is a self-declaration: "Any producer may self-certify at any time that their products meet the requirements." "Registration is free." Each certified version gets a number made of "a two character country code and six serially assigned numbers", and may carry the certification mark. Wrongly kept, it brings fines, starting at up to $500 a month after 180 days [23] (t). It attests one thing, that the project's meaning of "open" is the community's. It says nothing of safety or accuracy. **The project could apply today.**

**What documenting open hardware asks** (DIN SPEC 3105-1, free to download) [24]: enough for every stage of the thing's life "without requiring any external document that is not publicly available"; the authors, the licence, a description of what it does, and a name; each release with a date, "an unambiguous release number" and the version of the hardware it is for; the files in the form they are edited in and in a common form that ordinary programs read; free to download. The repo has all of that but the release number: it has no tags, and the build guide does not say which version of the case it describes. A second part of the standard describes a public review that ends in an attestation; whether anyone still runs one was not confirmed.

## 7. Changes worth making now

1. **State the constant.** "Calibrated to K = 12.5" and "EV at ISO 100", once each, in `docs/using.md` and `docs/build.md`. ISO 2720 asks a maker to state it, and it is what a builder needs to know when their reference was built to 14.
2. **Correct the comment** in `lib/exposure/exposure.cpp`: the largest difference between a marking and what it stands for is 0.14 stop, at f/1.2, not "under a tenth".
3. **Give the shoe foot its source.** A comment in `case/lightmeat.scad` naming ISO 518:2006 and the shoe's sizes. Consider `shoe_t = 1.8`. Print one and try it in real shoes ([#27](https://github.com/laoist/lightmeat/issues/27)).
4. **Put the cell on a plug.** Change `docs/build.md` from cutting the plug off to soldering a socket's lead to the pads. It is the safer build: the cell is joined last, nobody solders a live cell, and a tired cell can be replaced.
5. **Fix the libraries' versions** in `platformio.ini`.
6. **Say which version of the case each guide describes.** The firmware's releases are numbered; the case is not yet.
7. **Put licence notices in the design files**, with where the source is.
8. **Apply for the open hardware certification**, and add the bought parts' data sheets to the build guide if any is missing.
9. **Extend the calibration record** proposed in [`calibration.md`](calibration.md), section 9, with the reference's make and its certificate, if it has one ([#36](https://github.com/laoist/lightmeat/issues/36)).
10. **Say of the film names** that they are their owners', used to identify the films.

## Not checked

- **Nothing was built, tested or measured.**
- **Standards.** ISO 516's Annex A; the speed tables of the current editions of ISO 5800 and ISO 2240; any table with speeds below 4 or with 6400; ISO 12232, for digital cameras; the class limits of DIN 5032-7, JIS C 1609-1, BS 667 and CIE 231 from the standards themselves; the meaning, beyond the name, of most of ISO/CIE 19476's figures. DIN 19010 and the American standards behind the APEX system were not found. When ISO last confirmed each standard is known only by its stage code.
- **The shoe's sizes were read off drawings by eye**, twice. Some figures on the drawing for the electrical contact could not be placed and are not used.
- **The open hardware association.** Its pages were read through a tool. One page, as the tool returned it, says certification "lasts one year" and is renewed; that was not confirmed and should be checked on applying. Its page on names and marks returned nothing.
- **DIN SPEC 3105** was read as its authors' published source, not DIN's PDF, and its list of what each kind of hardware must document was not read. The repo was not assessed against it line by line.
- **The licences of everything in the built firmware.** Two libraries' licences were read here, and the board maker's ready-built libraries were not. [`third-party.md`](third-party.md) reads them all.
- **Words in quotation marks from sources marked (t)** are as a tool returned them and were not checked against the page by eye.

## Sources

Every source was read on 2026-12-17. (t) is as described at the top.

Standards

1. ISO 2720:1974, read as IS 10917:1984, "identical with ISO 2720-1974" by its national foreword, a scan: https://archive.org/download/gov.in.is.10917.1984/is.10917.1984.pdf
2. ISO's open data file of its standards' stage codes, as of 2026-12-09: https://isopublicstorageprod.blob.core.windows.net/opendata/_latest/iso_deliverables_metadata/json/iso_deliverables_metadata.jsonl
3. ISO 2721:2013, free sample: https://cdn.standards.iteh.ai/samples/62742/8f9a6690dcad4c8d96c64b759697cbb3/ISO-2721-2013.pdf
4. ISO 517:2008, free sample: https://cdn.standards.iteh.ai/samples/50089/796cb13d68a648b386176d3fe20c1323/ISO-517-2008.pdf
5. ISO 516:2019, free sample: https://cdn.standards.iteh.ai/samples/70966/31d970b16eef4559ae381cb450d46a99/ISO-516-2019.pdf
6. ISO 6:1993, free sample: https://cdn.standards.iteh.ai/samples/3580/192a0f97667044f3ba51276b0ded056a/ISO-6-1993.pdf
7. ISO 5800:1987, preview: https://webstore.ansi.org/preview-pages/ISO/preview_ISO+5800-1987.pdf. ISO 5800:1979, the edition it replaced: https://cdn.standards.iteh.ai/samples/11947/7ab135d691754624b5b32d9aea786d7b/ISO-5800-1979.pdf
8. ISO 2240:2003, free sample: https://cdn.standards.iteh.ai/samples/34533/dfcdba1e25d14634a488a1c2141d7ee4/ISO-2240-2003.pdf. ISO 2240:1994, the edition it replaced: https://cdn.standards.iteh.ai/samples/7050/1071ddd506914521943e1b5e62a00737/ISO-2240-1994.pdf
9. CIPA DC-008-2012 (Exif 2.3), Annex C: https://www.cipa.jp/std/documents/e/DC-008-2012_E.pdf
10. ISO 518:2006, free sample holding all of it: https://cdn.standards.iteh.ai/samples/36330/0f7a221b5b7647cc972f7403f522191a/ISO-518-2006.pdf. Figures 1 and 3 as pictures.
11. ISO 1222:2010, free sample holding all of it: https://cdn.standards.iteh.ai/samples/55918/c73a7958dcef45ada49bf2fdcc959786/ISO-1222-2010.pdf
12. ISO/CIE 19476:2014, free sample: https://cdn.standards.iteh.ai/samples/65048/2af949dd700e459f9f4daa9227f6e4d7/ISO-CIE-19476-2014.pdf
13. CIE 231:2019, abstract: https://cie.co.at/publications/cie-classification-system-illuminance-and-luminance-meters
14. DIN 5032-7, the 2024-12 edition's page: https://www.din.de/en/getting-involved/standards-committees/fnl/publications/wdc-beuth:din21:384401925
15. Gossen, "Compendium of light measurement", a maker's summary of the DIN classes: https://gossen-photo.de/wp-content/uploads/DL/LMT/Kompendium_der_Lichtmesstechnik_GB.pdf
16. JIS C 1609-1:2006, contents list: https://webdesk.jsa.or.jp/preview/pre_jis_c_01609_001_000_2006_j_ed10_ch.pdf
17. BS 667:2005, scope: https://knowledge.bsigroup.com/products/illuminance-meters-requirements-and-test-methods
18. Konica Minolta T-10A, catalogue: https://www.konicaminolta.com/instruments/download/catalog/light/pdf/t10a_catalog_eng.pdf
19. Vishay, VEML7700 data sheet, rev. 1.8: https://www.vishay.com/docs/84286/veml7700.pdf
20. Vishay, "Designing the VEML7700 Into an Application", 06-Mar-2025: https://www.vishay.com/docs/84323/designingveml7700.pdf
21. Texas Instruments, OPT3001 and OPT4001 data sheets: https://www.ti.com/lit/ds/symlink/opt3001.pdf and https://www.ti.com/lit/ds/symlink/opt4001.pdf

Open hardware and the licences

22. Open Source Hardware Association, Open Source Hardware Definition 1.0 (t): https://oshwa.org/resources/open-source-hardware-definition/
23. The same, certification: requirements, basics, FAQ, and the pages on hardware, software and documentation (t): https://certification.oshwa.org/requirements.html, https://certification.oshwa.org/basics.html, https://certification.oshwa.org/basics/faq.html, https://certification.oshwa.org/process/hardware.html, https://certification.oshwa.org/process/software.html, https://certification.oshwa.org/process/documentation.html
24. DIN SPEC 3105-1 and 3105-2:2020-07: https://www.dinmedia.de/en/technical-rule/din-spec-3105-1/324805763 and https://www.dinmedia.de/en/technical-rule/din-spec-3105-2/324805750. The authors' text at its tag 0.10.0: https://gitlab.com/OSEGermany/OHS-3105/-/raw/0.10.0/DIN_SPEC_3105-1.md
25. This repo: `LICENSE` (the GNU General Public License, version 3, clause 6), `LICENSE-CERN-OHL-S-2.0.txt` and the README's "Licence". Read directly.
