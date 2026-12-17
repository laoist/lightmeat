# Calibration research: what to calibrate against, how close, and how to check it

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-17 for the issue on calibration. It answers one question: how should the **meter** be calibrated, and how is its accuracy checked. It is research only. Nothing in the firmware, the spec or the build guide was changed.

**One remedy here is not followed.** Section 8 says to turn calibration when a film test shows the meter leaning one way. The owner decided otherwise on 2026-12-17: such a lean goes into the rated ISO or compensation, and calibration stays at K = 12.5 ([`docs/spec-v1.md`](../spec-v1.md), "Calibration"). The lux meter with a card, ranked third here, is in the build guide as the second reference.

**Nothing here has been built or measured.** No meter exists yet. Every figure about this meter is a sum, shown so that it can be checked by hand, or a maker's figure for a part.

**Written when the meter read its sensor through Adafruit's library.** It no longer does ([#45](https://github.com/laoist/lightmeat/issues/45)): how a reading is taken is the project's own code, in `lib/sensor`, written from Vishay's data sheet and application note. What is said here of the library is what it did, and is why it went. What is said of the sensor holds. The meter now takes a count as 0.0042 lux, rests the sensor after each change as Vishay's flow chart has it, and calls fewer than 15 counts too dark, which behind the 30° tube is about EV 1.3 and not the 1.2 given below; where its sensitivity changes, and what is still to be checked on a sensor, are in [`docs/spec-v1.md`](../spec-v1.md), under "The light from the sensor" and the known risks.

**Written for a 45° tube.** On the day this was written, and after it, the owner chose a 30° metering angle ([#37](https://github.com/laoist/lightmeat/issues/37)). What is said here of the sensor, its library, the reference and the procedure holds as it is. What changes is every scene EV that stands for a light level at the sensor, because a 30° tube passes 1.13 stops less light: the sum's 4.12 becomes 5.25; the level below which one adjustment is not enough, given here as about EV 3, becomes about EV 4; and the floor, given here as about EV 0, becomes about EV 1.2. So the target in section 6 should be read as "EV 4 to EV 16" for the main range, and stations 6 and 7 of the procedure, at EV 0.5 to 3, are the dark end or beyond it.

**Taken up on 2026-12-17** ([#44](https://github.com/laoist/lightmeat/issues/44)). The steps a builder follows are now in the build guide, under ["Calibration"](../build.md#calibration) and ["Checking the meter"](../build.md#checking-the-meter), with the 30° figures, and the blank record is [`docs/validation/record.md`](../validation/record.md). Three things differ there from sections 6 and 7 here. The readings are taken on the diagnostics screen, which the meter has since gained, and not with the "Calibrate" row open. The reference's constant is allowed for, so that every meter is calibrated to K = 12.5. And tungsten light is marked against the reference, within 0.5 stop, with its distance from daylight written down and not marked. Where this file and the guide differ, follow the guide. What is said here is otherwise as it was found.

How it was checked:

- **The standard.** ISO 2720:1974 is sold, not published, but a free sample on a standards reseller's site holds its first five pages of seven. They were read as pictures, page by page, and as extracted text [1]. Clause 6, which holds the formulae and the limits of the constant, is on the two pages that are not in the sample and was not read.
- **The sensor.** Vishay's data sheet [10] and application note [11] were downloaded on the day and read as extracted text; the note's figures 3 to 13 and its flow chart were looked at as pictures. An older revision of the note [12] was read as extracted text.
- **The sensor library.** The source as fetched into `.pio/libdeps/xiao/Adafruit VEML7700 Library/`, version 2.1.6, read directly and cited by line [13].
- **Other meters.** Makers' manuals read directly: Sekonic L-308X, Hedeco Lime Two, Gossen Digisix 2 (extracted text); KEKS KM02 and Kenko KFM-1100 (the specifications page as a picture). Two were read through a tool that fetches a page and answers questions about it, and are marked (t): words in quotation marks from those are as the tool returned them and were not checked against the page by eye.
- **Film and grey card.** Kodak's own data sheets and its grey card leaflet, extracted text [14] to [17].
- **What makers say and what photographers find** are kept apart. Two tests by third parties are used for phone apps and are named as such [19] [20]. One secondary source is used for the limits of the constant, and is named as such [2].
- **This meter.** `docs/spec-v1.md`, `docs/build.md`, `lib/exposure/exposure.cpp`, `src/main.cpp`, `platformio.ini`, `docs/research/hardware.md` and `docs/research/metering-angle.md`.
- Sums marked "my sum" are mine, and so is anything marked "my reading", "my reasoning" or "my judgement".

A "stop" here is a doubling or halving of light, and one EV is one stop.

## Headline

**One adjustment is enough from about EV 3 to EV 16, on paper.** The sensor's maker shows it straight over that range, the correction for the bright end is already in the library, and what differs from one sensor to the next is a single factor, which is exactly what one adjustment in stops removes. Below EV 3 there is an error that one adjustment cannot remove, about 0.3 stop at the floor, and it is not yet worth a second stored value: the maker's own picture shows the dark reading hopping between 0 and 4 counts, not sitting at 3.

**Calibrate against a hand-held meter known to be good, or failing that a camera's own meter, and not against a phone app.** Do it once, in daylight, on a pale matt surface at about EV 10 to 12. The one test of phone apps found here had one phone two thirds of a stop under a real meter and another two stops over [19].

**Proposed target: within 0.3 stop of the reference from EV 3 to EV 16 in daylight, and within 0.5 stop below EV 3 and in tungsten light.** That is as close as one maker of a comparable meter claims at the factory (a third of a stop [5]), and closer than two good meters are bound to agree with each other.

**The main risk is the reference.** The meter can be no better than what it is set against, and two good meters built to different constants differ by 0.16 stop before either is wrong. After that, the unknowns are all in the dark: nothing below EV 3 can be trusted until a built meter has been run through the procedure in section 7.

## 1. What a meter that reads reflected light is calibrated to

### What the standard fixes

ISO 2720:1974, "Photography — General purpose photographic exposure meters (photoelectric type) — Guide to product specification", is the standard for hand-held meters. From the pages read [1]:

- **It fixes a method, and leaves the number to the maker within limits.** "The calibration constant K (for reflected light meters) and C (for incident light meters) may be assigned a value within the limits given in 6.3." (clause 3.5). K is the number that ties how bright a surface is (its luminance, in candelas per square metre) to the exposure the meter gives for it: 2^EV = luminance × ISO ÷ K.
- **The range is not a tolerance.** "The allowable range in the value of the constants is not intended to permit increased calibration error. Its purpose is to allow the manufacturer to use and declare an optimum value of the constant within the stipulated limits to take into account design variations and prescribed methods of use." And the maker is to say which: K "may be marked on the nameplate of the exposure meter or given in the instruction manual" (clause 3.5).
- **Accuracy is how far a meter is from its own stated K.** "The criterion of overall accuracy of the meter shall be the deviation, from the stated value, of the constant K." (clause 4.1.1). The pages read give no figure for how large that may be.
- **The test surface is an even one that fills what the meter sees**, "an area of known uniform luminance which covers completely the whole field of view of the meter" (introduction). It must be even enough "to cause a change in the light indication of the meter, not greater than 1/12 step when the meter is rotated 5° in any direction from its test position" (clause 3.3.2). A "step" is the standard's word for a stop.
- **The light is a compromise between daylight and tungsten.** The source "shall operate at such a correlated colour temperature that it represents a reasonable compromise between the requirements of photography under tungsten and daylight lighting conditions"; "a possible correlated colour temperature for this purpose is 4 700 K" (clause 3.3). Colour temperature is how warm or cold a white light is: a filament lamp is about 2 850 K and daylight 5 500 K or more.
- **The meter should see what the eye sees.** "The spectral sensitivity of the meter shall be continuous over the wavelength range 400 to 700 nm but shall not extend appreciably beyond this range" (clause 3.4.1).
- **It is tested at room temperature**, "within the range 20 to 30 °C" (clause 4.1.2.1), with nothing bright on the meter to throw light back at the surface: "inter-reflections between the luminance source and the meter shall be eliminated by covering all reflecting surfaces of the meter with a matt black material" (clause 4.1.2.3).

**The limits of K were not read.** They are in clause 6.3, on a page outside the sample. A secondary source gives them as 10.6 to 13.4, with luminance in candelas per square metre [2] (t). That is not confirmed here.

### What makers state

| Meter | Constant K | Accuracy the maker states | Range at ISO 100 | The owner's own adjustment | Source |
|---|---|---|---|---|---|
| Sekonic L-308X | "K = 12.5" | "Repeat accuracy ± 0.1 EV or less" | "EV 0 to EV19.9" | "-1.0 to +1.0EV (in 1/10 step)" | [3] |
| Kenko KFM-1100 | "Reflected: K=14" | "Repeatability ± 0.1 stop" | "Ev2.5 to 24.4" with its attachment for reflected light | "-10.0 to +10.0Ev" | [4] |
| Hedeco Lime Two | not stated | "calibrated to ± 1/3 of a stop when manufactured" | "-3 ... 20 EV", and "Below 0 EV: lower resolution, more noisy signal" | yes, in its "CALIB" screen | [5] |
| Gossen Digisix 2 | not stated | none stated | "EV 0 to 18" | "± 3 EV", in thirds | [6] |
| KEKS KM02 | not stated | none stated | "EV Range: 1-20", ISO not stated | none in its technical data | [7] |
| Reveni Labs Light Meter Mk.2 | not stated | none stated | "EV 0.5 – EV 20" | −20 to +20 tenths of an EV | [8] (t) |
| Voigtländer VC Meter II | not stated | none stated | "EV1 ... to EV20", ISO not stated | not stated | [9] (t) |

- **Two constants are in use among the makers who state one: 12.5 and 14.** They differ by log2(14 ÷ 12.5) = 0.16 stop (my sum). The meter built to 14 gives 0.16 stop more exposure for the same surface.
- **"Repeat accuracy" is not accuracy.** It says how closely a meter agrees with itself from one reading to the next. Only Hedeco, of the seven, says how close its meter is to anything else: a third of a stop.
- **Every maker that gives the owner an adjustment expects the meter to be set against something.** Sekonic: "compensation may be necessary to calibrate the meter to camera specifications or to match the display to another exposure meter", and it "should be made after sufficient testing of the camera or film in use indicates the necessity" [3]. Gossen: "We recommend you always carry out test exposures prior to final image capture" [6].
- **A tenth of a stop is the finest step any of them offers.** This meter's calibration, in tenths from −5 to +5, is as fine as Sekonic's and has more reach.
- **No maker read claims a range below EV 0 without a warning.** Hedeco goes to −3 and says the signal is noisy below 0. The spec's floor for this meter, about EV 0, is where Sekonic and Gossen stop.

### How far two good meters can honestly disagree

On the same even surface, in the same light (my sum, from the figures above):

| Cause | Size |
|---|---|
| One built to K = 12.5, the other to K = 14 | 0.16 stop |
| Each within its maker's factory tolerance, where one is stated (Hedeco) | up to 0.33 stop each |
| Each reading repeating to ± 0.1 | 0.1 stop each |

So **a third of a stop between two good meters is ordinary, and half a stop is not a fault in either.** On a real scene they differ by more, because each takes in a different part of it; that is the metering angle's business and is in [`metering-angle.md`](metering-angle.md). This is why the target in section 6 is no tighter than a third of a stop: there is nothing to check a tighter one against.

## 2. How this meter gets from lux on the sensor to an EV

The sensor gives lux: the light falling on it, not the brightness of the scene. `evFromLux` in `lib/exposure/exposure.cpp` (lines 52 to 58) turns that into an EV with one number:

```
EV = log2(lux) + 4.12 + calibration
```

The sum behind 4.12, as the code's comment gives it, checked here:

1. A scene of even luminance L that fills a 45° cone lights a flat sensor at its point with π × L × sin²(22.5°) lux. sin²(22.5°) = 0.1464, so lux = 0.4601 × L.
2. A meter built to K = 12.5 gives, at ISO 100, 2^EV = L × 100 ÷ 12.5 = 8 × L.
3. So 2^EV = 8 × lux ÷ 0.4601 = 17.39 × lux, and EV = log2(lux) + log2(17.39) = log2(lux) + 4.12.

Three things about it:

- **The constant is a maker's, inside the standard's range, and not the standard's one number.** The standard has no one number (section 1). 12.5 is what Sekonic states for its meters [3], and is inside the limits a secondary source gives [2] (t). The comment's "the usual constant for reflected light" is fair.
- **The rest of 4.12 is the tube's, and is an ideal.** It assumes a cone of exactly 45° with a sharp edge, a sensor that answers light from every direction inside it as a flat surface does, and a tube wall that reflects nothing. A real tube differs in all three, and [`metering-angle.md`](metering-angle.md) puts a millimetre of tube length at about 0.3 stop. All of that is one factor on the light, the same at every brightness, so **calibration** takes it up whole.
- **Calibration is added to the EV, so it is a factor on the light.** It can correct anything that multiplies the light by a fixed amount: the tube, the sensor's own sensitivity, the library's figure, the reference's K. It cannot correct anything that adds a fixed amount of light, which is what the dark end has (section 3), nor anything that changes with brightness.

The meter says "too dark" when the lux is under 0.06 (`tooDark`, line 62), tested on the lux before calibration.

`src/main.cpp` reads the sensor in one way only: `sensor.readLux(VEML_LUX_AUTO)` (line 96), the library's automatic mode, once for each press of the reading button.

## 3. What the sensor and its library can and cannot do

### What the library does

From `Adafruit_VEML7700.cpp`, version 2.1.6 [13]. "Gain" is how much the sensor amplifies what it collects, and "integration time" is how long it collects for; a "count" is one step of the number the sensor gives.

- **Counts become lux by one figure**: `MAX_RES = 0.0036` lux a count at the most sensitive setting (`Adafruit_VEML7700.h`, line 117), doubled for each halving of gain or integration time (`getResolution`, lines 358 to 361).
- **Each reading starts again at the least sensitive gain**, one eighth, with 100 ms (`autoLux`, lines 407 to 414).
- **If that gives 100 counts or fewer**, it raises the gain a step at a time to 2, then lengthens the integration time a step at a time to 800 ms, stopping as soon as it has more than 100 counts (lines 418 to 430). No correction is applied.
- **If it gives more than 100 counts**, it stays at gain one eighth, shortens the integration time to 50 and then 25 ms while the counts are over 10 000, and applies Vishay's correction for the bright end (lines 432 to 445, and `computeLux`, lines 369 to 375).
- **After each change it waits twice the integration time** before reading (`readWait`, lines 377 to 392). Its comment: "Based on testing, it needs more. So doubling to be sure."

This is the flow chart in Vishay's note (Fig. 23 [11]) with one difference. The chart says "Before any reconfiguration set ALS_SD to 1 = stand_by!", that is, put the sensor to rest before changing a setting. The library changes the setting on a running sensor and waits instead. Whether a reading can then mix two settings is not known; it would show as a jump where the setting changes.

**Where the setting changes**, as the EV this meter shows with calibration at zero (my sums: the lux at 100 counts for each setting, through `evFromLux`). With calibration at c, each moves by c.

| EV shown | Gain | Integration time | Counts | Corrected |
|---|---|---|---|---|
| above 17.3 | 1/8 | 25 ms | 5 000 and up | yes |
| 16.3 to 17.3 | 1/8 | 50 ms | 5 000 to 10 000 | yes |
| 9.65 to 16.3 | 1/8 | 100 ms | 100 to 10 000 | yes |
| 8.65 to 9.65 | 1/4 | 100 ms | 100 to 200 | no |
| 6.65 to 8.65 | 1 | 100 ms | 100 to 400 | no |
| 5.65 to 6.65 | 2 | 100 ms | 100 to 200 | no |
| 4.65 to 5.65 | 2 | 200 ms | 100 to 200 | no |
| 3.65 to 4.65 | 2 | 400 ms | 100 to 200 | no |
| 0.06 to 3.65 | 2 | 800 ms | 17 to 200 | no |

For example the first change: 100 counts at gain 1/8 and 100 ms is 100 × 0.0036 × 16 × 8 = 46.08 lux, and log2(46.08) + 4.12 = 9.65.

### Each effect, and its size in stops

| Effect | What the maker says | Size in stops | Does one adjustment take it up? |
|---|---|---|---|
| The library's lux figure | 0.0042 lux a count today [10] [11]; 0.0036 in the note of 2019 [12] | 0.22 low | Yes, to within 0.03 |
| One sensor against another | Ten sensors within about ±5 % under one light (Fig. 5 [11], my reading) | ±0.08 | Yes |
| Integration time | "a tolerance of ± 30 % can be assumed" [11] | −0.51 to +0.38, if it carries into the counts | Yes, if all six times are out by the same share |
| The steps of gain | One sensor: 3526, 1763, 440 and 220 counts at gains 2, 1, 1/4 and 1/8 (Fig. 3 [11]) | none seen | Nothing to take up |
| The bright end | Straight to "about 1 klx"; above that a correction formula, "the same for all sensors" [11] | 0.09 at EV 14, 0.16 at EV 15, 0.25 at EV 16, 0.36 at EV 17, all removed by the correction | The library already applies it |
| The dark end | "Dark offset" typically 3 counts at the most sensitive setting [10] | 0.29 high at the floor, 0.14 at EV 1, 0.07 at EV 2, 0.03 at EV 3 | **No** |
| Noise at the dark end | A picture of the reading hopping between 0, 2, 3 and 4 counts (Fig. 4 [11]) | about ±0.16 at the floor | No |
| Tungsten light | A halogen lamp reads 5 to 14 % higher than a white LED of the same lux (Fig. 5 [11], my reading) | 0.07 to 0.19 high, about 0.14 | **No** |
| Other lights | LED, fluorescent and daylight "in a close tolerance range of just ± 10 %" [11] | ±0.14 | No |
| Temperature | "Excellent temperature compensation" [10]; no figure and no plot | not known | Not known |

The sums and the reading behind each row:

**The library's lux figure.** Vishay's data sheet gives the most sensitive setting as 0.0042 lux a count [10]. The library uses 0.0036, which is what Vishay's note said in 2019 [12]. log2(0.0042 ÷ 0.0036) = 0.22, so the library's lux is 0.22 stop below the data sheet's. That part is a fixed factor. The correction for the bright end is the same formula in both revisions of the note, but it is worked on the lux, so the library works it at a different point on the curve. The library's shortfall then grows from 0.22 stop in dim light to 0.24 at EV 15 and 0.25 at EV 17 (my sums: 0.857 × f(0.857 × x) ÷ f(x), with f the formula below). Calibration set in the middle leaves 0.03 stop at the top. Which figure is right for a sensor made today was not settled: Vishay changed the lux figure and left the formula as it was. The screenshot of Vishay's own program in the current note still shows "Resolution 0,0036" [11].

**One sensor against another.** The data sheet gives typical figures only: no least and no most for the sensitivity [10]. The one piece of evidence is a chart of ten sensors under four lights (Fig. 5 [11]). Under the standard white LED they stand between about −5 % and +5.5 % of their own average, read from the bars by eye. log2(1.055) = 0.08. Ten sensors from a maker's note are not a promise.

**Integration time.** The note says: "For the integration time a tolerance of ± 30 % can be assumed. This tolerance should also be considered during the read out of the measurement results." [11]. It does not say whether a sensor whose time runs long also counts high. If it did, log2(1.3) = 0.38 and log2(0.7) = −0.51. The ten sensors in Fig. 5 are far closer than that, so either the times are closer in practice or the counts are set at the factory (my reasoning). For calibration it matters only that one sensor's six times keep their ratios to each other; they come from one clock inside the sensor, so they should (my reasoning, not stated). If they did not, the readings would jump at EV 5.65, 4.65 and 3.65, where the time changes.

**The steps of gain.** Fig. 3 of the note is a screenshot of one sensor in steady light at each gain: 3526, 1763, 440 and 220 counts [11]. 3526 ÷ 1763 = 2.000, 1763 ÷ 440 = 4.007 and 440 ÷ 220 = 2.000. The steps are exact to a count, on that one sensor. The note also says "At lux levels above 100 lux GAIN level 1 and 2 should not be used as the sensor becomes non-linear" [11]. The library never does: it uses gain 1 only at 23 lux or less (its lux), and gain 2 at 5.8 or less.

**The bright end.** "For light levels from 0.0042 lx up to about 1000 lx, the output data is strictly linear for 'gain 1/4' and 'gain 1/8'." Above that, "illumination values higher than 1000 lx show non-linearity. This non-linearity is the same for all sensors, so a compensation formula can be applied" [11]. The formula, with x the lux worked out from the counts:

```
lux = 6.0135e-13 x⁴ − 9.3924e-9 x³ + 8.1488e-5 x² + 1.0023 x
```

Vishay's own example: 1500 becomes 1658 [11]. Behind an ideal 45° tube a scene of EV 15 puts 2^15 ÷ 17.39 = 1884 lux on the sensor, which is the formula's answer for x = 1690: a correction of 1884 ÷ 1690 = 1.116, or log2(1.116) = 0.16 stop. The same sum gives 0.01 stop at EV 10, 0.03 at EV 12, 0.09 at EV 14, 0.25 at EV 16 and 0.36 at EV 17. So without the correction this meter would read a quarter to a third of a stop low in bright sun, and the library applies it from EV 9.65 up. Where it switches on, the reading steps by 0.6 %, which is 0.01 stop (my sum: the formula at 46 lux). After the correction the maker claims "within ± 10 %", ±0.14 stop, up to 100 000 lux, which is far more light than this meter's sensor ever gets behind its tube. A narrower tube puts less light on the sensor, so the correction matters less: with a 30° tube each of those figures belongs one EV higher.

**The dark end.** The data sheet gives "Dark offset" as typically 3 counts at gain 2 and 800 ms, measured in the dark, with no least and no most [10]. An offset is light the sensor reports that is not there. Three counts are 3 × 0.0036 = 0.0108 lux as the library counts. Being added, not multiplied, it matters more the less light there is. The reading is high by −log2(1 − 0.0108 ÷ lux) (my sum):

| Lux shown | EV shown, calibration at zero | Counts | High by, if the offset is 3 counts | If it is 6 |
|---|---|---|---|---|
| 0.06 (the floor) | 0.06 | 17 | 0.29 stop | 0.64 stop |
| 0.12 | 1.06 | 33 | 0.14 | 0.29 |
| 0.24 | 2.06 | 67 | 0.07 | 0.14 |
| 0.48 | 3.06 | 133 | 0.03 | 0.07 |
| 0.72 | 3.65 | 200 | 0.02 | 0.04 |

A meter that reads high gives too little exposure. Above EV 3.65 the sensor is at a shorter time, and the offset is at most 3 counts in 100, which is 0.04 stop (my sum); whether it shrinks with the time is not stated.

**But the maker's own picture does not show a steady 3.** Fig. 4 of the note is a run of 70 readings at the most sensitive setting in almost no light: the count sits at 0 for most of them and hops to 2, 3 or 4 and back [11]. The note says of it that "only 2 counts are shown as the lowest result above '0'". So the dark reading moves by 2 counts or more from one reading to the next. At the floor, 17 counts, 2 counts are log2(19 ÷ 17) = 0.16 stop. This is the evidence against storing a dark reading and subtracting it (section 5).

**Two small things in the spec's sum.** The spec has the floor as "0.06 lux, about 15 counts", at 0.0042 lux a count. The 0.06 is tested on the library's lux, at 0.0036 a count, so it is 0.06 ÷ 0.0036 = 17 counts, and by the data sheet's figure it is 0.070 lux. With calibration taking up the library's 0.22 stop, the floor shows as about EV 0.3, not EV 0.06. Neither changes the argument.

**The colour of the light.** The sensor is made to answer colours as the eye does. Its curve (Fig. 5 in [10], Fig. 11 in [11]) peaks at about 530 nm against the eye's 555 nm, and has a low tail from 650 to about 800 nm, past where the eye stops. Vishay calls it "this small bump around 750 nm to 800 nm" and says of it: "Only a halogen lamp with strong infrared content may show higher values" [11]. In Fig. 5, the ten sensors read a halogen lamp 5 to 14 % above the same sensor's reading of a white LED of the same lux, about 10 % in the middle (read from the bars by eye). log2(1.10) = 0.14. A halogen lamp is a tungsten filament lamp. So **in tungsten light this meter reads about 0.14 stop high against the eye**, if it was calibrated in daylight or LED light. A warm white LED, which looks the same colour, goes the other way: about 4 % low, 0.06 stop. So a warm LED bulb is not a stand-in for a tungsten lamp when checking this.

**Against film, not the eye**, nothing was found that gives a figure. What was found:

- The standard calibrates a meter at 4 700 K as "a reasonable compromise" between tungsten and daylight [1], which admits that a meter right in one is a little wrong in the other.
- For most films the makers give one speed for all light. For a film that does not see red they give two: Ilford Ortho Plus is ISO 80 in daylight and 40 in tungsten light, a whole stop ([`film-reciprocity.md`](film-reciprocity.md)). No meter can know that; the spec already says to set it as the rated ISO.
- A daylight colour film in tungsten light needs a filter that costs two stops: Kodak gives E100 as 100 in daylight and 25 through an 80A filter [15]. That is the film and the filter, not the meter.

**Temperature.** The data sheet says "Excellent temperature compensation" and its block diagram has a box for it; neither it nor the note gives a figure or a plot [10] [11]. The sensor works from −25 to +85 °C. The standard tests a meter at 20 to 30 °C and asks how far its reading moves between 0 and 40 °C [1]. Sekonic gives its meter 0 to 40 °C [3]. What a cold morning does to this meter is for the built meter to show; the dark reading is the part most likely to move (my judgement).

## 4. What a builder can check a meter against

Ranked, best first.

| Reference | Trust it to | Why | What goes wrong |
|---|---|---|---|
| 1. A hand-held meter known to be good, reading reflected light | 0.1 to 0.3 stop | Made for this, to a stated constant, repeating to 0.1 [3] [4]; shows the EV in tenths | Its K may be 14, not 12.5: 0.16 stop. An old meter with a selenium or cadmium cell, or one never checked, is not "known to be good" |
| 2. A camera's own meter, on a surface that fills its frame | about a third of a stop | It is what the film has been exposed by so far. Hedeco tells its owners to do exactly this: "Any camera that has working metering, be it digital or analog, can be used as a reference" [5] | It shows thirds or halves of a stop, so it can be read only to a sixth of a stop either way. It reads through its lens, so it includes the light the lens loses |
| 3. A lux meter and a card of known reflectance | about 0.2 stop, above 500 lux | The only reference that does not lean on another exposure meter: it tests the constant itself | Dim light: a cheap lux meter is "±(4%+8)" digits [18] (t), which at 1000 lux is 0.07 stop and at 50 lux is 0.26 (my sum). The card must be matt and lit evenly, and its 18 % is the maker's word |
| 4. A phone metering app | a stop either way, until it has itself been checked against 1 or 2 | It is in every pocket | See below |
| 5. The sunny 16 rule | a stop either way | Needs nothing | It is a rule for an average scene in clear sun, not a figure for a wall. A check that nothing is wildly out, and no more |

**The hand-held meter.** Use its mode for reflected light, not its white dome, which reads the light falling on the subject and answers a different question. Hedeco: "Be careful when trying to use incident/spot meters for calibration. The Lime Two uses reflective metering like most cameras do, so the opportunity of error increases using a dissimilar metering method." [5]. A spot meter is a fair reference on an even surface, where it does not matter how much of it each meter takes in.

**The camera.** Set it to ISO 100, to its averaging or centre-weighted pattern, and to one aperture; point it at the surface so that nothing else is in the frame, out of focus if need be, and read the time. EV = log2(aperture² ÷ time): f/8 at 1/125 s is EV 13. On an even surface every metering pattern gives the same answer (my reasoning). Hedeco adds: "When using a digital camera, make sure not to use auto-ISO." [5].

**The lux meter and the card.** A matt surface that reflects a share ρ of the light falling on it, lit by E lux, has a luminance of ρ × E ÷ π. Through 2^EV = 8 × luminance (section 2):

- Grey side, 18 %: EV = log2(8 × 0.18 ÷ π × E) = log2(E) − 1.13.
- White side, 90 %: EV = log2(E) + 1.20.

Kodak's card: "The gray side of the card reflects 18%" and the white side "reflects 90%" [14]. With 1000 lux on the card the meter should show EV 8.8 off the grey side and EV 11.2 off the white (my sums). Hold the lux meter flat against the card, facing the way the card faces, and take it away before reading the card. Kodak's advice to add half a stop to a reading off the grey card [14] is about what exposure suits a subject. It has no place in a comparison of two meters reading the same card.

**The phone app.** No app maker's figure for accuracy was found: the one app maker's page read says only "reliable, precise exposure measurement" [22] (t). What photographers find, from two tests by third parties:

- A photography school compared two phones with a Minolta hand-held meter and a Nikon camera's spot meter on plain white and grey. One phone read "⅔ of an EV" under and the other so that "they overexpose by 2 EVs" [19] (t). Two phones, one test.
- A lighting laboratory tested apps that give lux, which is a neighbouring thing and not the same: seven phones against a laboratory instrument, with errors "up to 113 %" and "no regularity of any kind" in them, so that setting an app right at one level did not set it right at another [20] (t).

An app reads the phone's camera, and each phone's camera is different (my understanding; not from a source). So an app is as good as that phone, and the phone was not made to be a meter. As a reference it comes last. It becomes usable once it has been set against a real meter or a camera on the same surface, which is a calibration of the phone and not of this meter.

**The sunny 16 rule.** Kodak's own table for a film of ISO 100, "for average front lit subjects from 2 hours after sunrise to 2 hours before sunset" [15]:

| Light | Kodak's exposure at ISO 100 | EV (my sum) |
|---|---|---|
| "Bright/hazy sun on sand or snow" | 1/125 at f/22 | 16 |
| "Bright or hazy sun, distinct shadows" | 1/125 at f/16 | 15 |
| "Weak, hazy sun, soft shadows" | 1/125 at f/11 | 14 |
| "Cloudy bright, no shadows" | 1/125 at f/8 | 13 |
| "Heavy overcast, open shade" | 1/125 at f/5.6 | 12 |

Pointed at an ordinary sunlit scene with no sky in it, the meter should say about EV 15. If it says 13 or 17, something is wrong that calibration should not be asked to hide.

### What makes a comparison fair

- **One even surface that more than fills what both meters see.** A 45° cone is a circle 41 cm across at half a metre ([`metering-angle.md`](metering-angle.md)); a camera with a wide lens sees much more. The two need not stand at the same distance: an even matt surface is as bright from one metre as from two (my statement; it is how luminance behaves).
- **Even enough.** The standard's test serves at home [1]: tilt the meter a little to each side, about 5°, and take a reading each way. If the EV moves by more than 0.1, the surface is not even enough or something else is in view.
- **Matt.** No shine. Kodak: "no glaring (specular) reflections on the card itself" [14]. A painted matt wall, a sheet of white mounting board or a grey card.
- **Neutral.** White or grey. The sensor, a camera and a film each see colours a little differently, so a coloured wall makes them disagree for a reason that is not calibration.
- **The same part of it, square on, one straight after the other.** Seconds apart, not minutes.
- **Steady light.** Overcast sky, open shade, or a room lit by a window with no sun on the surface; not sun through moving cloud. Indoors at night, a filament lamp. A cheap LED lamp or a fluorescent tube can flicker faster than the eye sees, and a phone or camera may catch it differently from the meter.
- **No shadow and no light of your own.** Stand so that neither the meter, the hand nor the body shades the surface. In the dark rooms, keep a phone's screen and pale clothing from lighting it: at EV 1 they are bright enough to matter (my reasoning). The standard covers the meter's own bright parts in black for the same reason [1].
- **Both set to ISO 100, both read as an EV.**
- **A small card has to fill the circle.** Kodak: "hold your exposure meter about 6 inches (15 cm) away" and "be sure that the card fills the metering area" [14]. At 15 cm this meter's circle is 12.4 cm across (2 × 15 × tan 22.5°), which fits a card of 20 × 25 cm if the meter is over its middle and throws no shadow.

## 5. Whether one adjustment is enough

**From about EV 3 to EV 16: yes, on the evidence.** Everything found that differs between one meter and the next is a fixed factor on the light: the tube, the sensor's sensitivity, the library's figure, the reference's constant. The gain steps are exact on the one sensor shown, the bright end is corrected by a formula the maker says fits all sensors, and what the library's different lux figure leaves over is 0.03 stop. Where one adjustment is set matters little, so long as it is in the middle: EV 10 to 12 is above the last change of gain and below where the correction is worth more than 0.03 stop.

**Below EV 3: no, and nothing should be added yet.** The dark offset adds light instead of multiplying it, so the meter reads high by a growing amount as the scene darkens, about 0.3 stop at the floor if the sensor is typical. Three ways of dealing with it:

| | What it is | Costs in the settings | In the stored settings | In the builder's steps | Gains |
|---|---|---|---|---|---|
| A. Leave it | One adjustment, and a looser target below EV 3 | nothing | nothing | nothing | Nothing; the floor reads up to 0.3 stop high on a typical sensor |
| B. Take a fixed 3 counts off every reading | The data sheet's typical figure, in the firmware | nothing | nothing | nothing | Halves the error if the sensor is typical; makes it 0.3 stop low if the sensor's offset is nil |
| C. A stored dark reading | The builder covers the tube and presses the reading button; the meter keeps that lux and takes it off every reading | One more row, such as "Dark", showing the lux kept | One more number, so the layout number goes from 5 to 6 and every meter starts as new once (spec, "Power and memory") | One more step, in a dark room with the tube covered | Removes a steady offset whatever its size |

**Is subtracting a dark reading sound?** Only if the dark reading is steady, and the maker's own picture says it is not: 0 for most readings, with hops to 2, 3 and 4 (Fig. 4 [11]). A stored 3 taken off a reading that had 0 in it is as wrong as leaving 3 in. The data sheet gives the offset at one setting and one temperature, with no spread. So C is the right cure for a fault that has not yet been shown to exist in the form it cures.

**Recommendation: A now, and let the built meter decide.** The procedure in section 7 takes ten readings with the tube covered and three stations below EV 3. If the covered readings are steady and the dark stations read high by what the table in section 3 predicts, C is worth its row and its layout change. If they hop, as Vishay's do, the honest fix is the floor that is already there, and perhaps a higher one. B is not recommended at all: it is a guess written into every meter.

**Each tube needs its own calibration**, since a different tube passes a different amount of light: about 1.1 stops less for a 30° plug ([`metering-angle.md`](metering-angle.md)). One adjustment is still enough for each. Nothing more is needed in the firmware than what is there; the figure for each plug is written down (section 9).

## 6. A proposed target

For the owner to accept or change.

| | Range, as EV at ISO 100 | How close to the reference |
|---|---|---|
| The main range, in daylight | EV 3 to EV 16 | within 0.3 stop at every station |
| The dark end | below EV 3, down to where the meter says "too dark" | within 0.5 stop |
| Tungsten light | wherever it is tried | within 0.3 stop of what the same meter did in daylight at about the same EV |
| One reading against the next, nothing moved | EV 3 and up | within 0.1 stop |
| | below EV 3 | within 0.2 stop |

Why these:

- **0.3 is a third of a stop**, the step the meter's results are shown in, what Hedeco claims at the factory [5], and about as far as two good meters differ anyway (section 1). A tighter target could not be told from the reference's own error.
- **0.3 is reachable on paper.** Calibration removes the fixed part. What is left in the main range is the library's 0.03, the sensor's colour (0.14 between lights), one reading against the next (0.1 for the reference), and reading two figures to a tenth each.
- **0.5 at the dark end** leaves room for the 0.29 stop of a typical dark offset and the noise beside it. It is the target most likely to be changed once a meter is built.
- **Above EV 16** is a white wall in full sun: past anything Kodak's table lists but snow. It is read and written down, and not marked.
- **Tungsten is set against the meter's own daylight figure**, not against the reference alone, because the reference has a colour response of its own.

Half a stop is the step Kodak brackets slide film by [14], so a meter inside this target puts the right frame inside the narrowest bracket anyone shoots.

## 7. The validation procedure

For one builder with the meter, one reference and the rooms of a house. It takes about an hour and a half of work in three sittings on one day: half an hour around midday, twenty minutes in dim daylight or at dusk, and half an hour after dark. Nine stations, each a few minutes.

"Station" here means one place and one light: a surface, lit one way, read by both meters.

### Gather first

1. **The meter**, charged, with the firmware it will be used with. Write down the commit from the last row of the settings.
2. **The reference**, with a fresh battery: the best of section 4 that is to hand. Write down what it is, which mode it is in, the range its maker gives it, and its K if the manual states one.
3. **One surface to carry from station to station**: a sheet of matt white mounting board about 60 × 80 cm, or a matt white or grey wall in each place. One board is better than several walls. A grey card will do if both meters can be held 15 cm from it.
4. **A filament lamp**: a halogen bulb in a plain holder, with no dimmer. Dimming a filament changes its colour; move the lamp instead. A warm white LED bulb is not a substitute (section 3).
5. **Black tape** or a thumb, to cover the tube.
6. **A copy of the table below**, and a pen. A thermometer if there is one.
7. **Optional, for the dark end**: a digital camera with a manual mode, on a tripod (see "If the reference cannot read that dark").

### Set up the meter

8. Set a camera on the meter to ISO 100. Set the reference to ISO 100.
9. Open the settings, turn to "Calibrate" and click it open. The EV of each reading now shows at the top right, as "EV 15.3". Readings taken here leave the row open.
10. **Do not turn the knob while the row is open, except in step 13.** A turn here changes the calibration. Write down the calibration figure now and again at the end; they must be the same.

### Calibrate, once

11. Find daylight at about EV 10 to 12 on the surface: beside a window on a bright day with no sun on the surface, or outdoors in open shade.
12. Check the surface is even: read it square on, then tilted a little to each side. The three should be within 0.1.
13. Read the surface with the meter and with the reference, one straight after the other. Turn the knob until the meter's EV is the reference's.
14. Write down the calibration figure. For the 45° tube expect it between about −0.5 and +1 (my judgement: +0.2 for the library's figure if the data sheet is right, and the rest for the tube). For a 30° tube expect about 1.1 more. Further out than that, stop and find out why before going on: the tube, the sensor's place over it, or the reference.

From here the knob is not touched.

### Read the stations

At each station:

15. Check the surface is even, as in step 12.
16. Take three readings with the meter, pressing the reading button each time, and write down all three. Use the middle one.
17. Read the same part of the surface with the reference, at once, and write it down.
18. Difference = the meter's EV − the reference's EV. Positive means the meter reads brighter than the reference, so its result gives less exposure.

| | Station | Light's kind | Aim for about |
|---|---|---|---|
| 1 | The surface in full sun, outdoors | daylight | EV 16 to 17 |
| 2 | Outdoors in open shade, or under an overcast sky | daylight | EV 12 to 14 |
| 3 | Indoors beside a window (where it was calibrated) | daylight | EV 10 to 12 |
| 4 | Indoors, across the room from the window | daylight | EV 6 to 8 |
| 5 | Indoors with the curtains nearly closed, or at dusk | daylight | EV 4 to 5 |
| 6 | Darker still | daylight | EV 2 to 3 |
| 7 | As dark as still gives a result and not "too dark" | daylight or whatever there is | EV 0.5 to 1.5 |
| 8 | At night, the filament lamp about a metre from the surface, no other light | tungsten | EV 6 to 8 |
| 9 | The same lamp moved well back, or turned to bounce off the ceiling | tungsten | EV 3 to 4 |

The EVs are for a white surface, from Vishay's table of the lux in everyday places [11] (my sums, taking the surface to reflect 80 %: EV = log2(lux) + 1). A living room is about 50 lux, an overcast day 1000, daylight out of the sun 10 000 to 25 000. On a grey card each is about two stops lower. Station 7 is a room at night with its own light off and a door a hand's width open onto a lit hall.

Stations 4 to 6 each sit beside a change of the sensor's setting (section 3), which is the point of them. If two neighbouring stations disagree, take one more between them.

### The covered reading

19. In a dim room, cover the tube completely and take ten readings. Write down what each shows. Today that is "too dark" every time, or an EV if light is leaking in; once the meter can show its lux ([issue 35](https://github.com/laoist/lightmeat/issues/35)), write down the ten figures. A steady 0.01 lux is the typical dark offset. Figures that hop between nothing and 0.01 or more are what Vishay's own picture shows.

### If the reference cannot read that dark

Sekonic and Gossen stop at EV 0, and KEKS and Voigtländer at EV 1 (section 1). Where the reference shows nothing, or its own low-light warning, put "no reference" in the table. That is not a pass.

A digital camera in manual mode can stand in as a ruler, because the meter's own result can be tried on it (my method and my reasoning; not from a source):

- Put the camera on a tripod, in manual, at ISO 100 and one aperture that never changes, such as f/2.8, with the surface filling the frame and out of focus.
- On the meter, set the camera's ISO and that aperture, and load a custom film left at no correction, so that the time shown is the metered time.
- At station 4, where meter and reference agree, take a picture at the meter's time. Look at the histogram and note where its hump sits.
- At the dark station, take a picture at the meter's time, one a third of a stop longer and one a third shorter.
- The picture whose hump sits where station 4's did is the right exposure. If it is the one at the meter's time, the difference is 0. If it is the one a third longer, the meter is reading 0.3 high.

It tells thirds of a stop, which is enough for a target of 0.5. Only the time changes, and a camera times 1/8 s and 8 s equally well.

### The table

One for each run. Copy it.

```
Date:                      Temperature:
Meter (which one):         Firmware commit:
Sensor board:              Tube (angle, bore, length, how printed):
Reference (make, model, mode):
Reference's stated range:  Its K, if stated:
Both set to ISO:  100
Surface:
Calibration before:        Calibration after step 13:        At the end:
Covered readings (ten):
```

| Station | Where, and what lit it | Light's kind | EV by the meter (three readings) | EV by the meter (the middle one) | EV by the reference | Difference (meter − reference) | Lux by the meter, once it shows it | Pass |
|---|---|---|---|---|---|---|---|---|
| 1 | | daylight | | | | | | not marked |
| 2 | | daylight | | | | | | |
| 3 | | daylight | | | | | | |
| 4 | | daylight | | | | | | |
| 5 | | daylight | | | | | | |
| 6 | | daylight | | | | | | |
| 7 | | | | | | | | |
| 8 | | tungsten | | | | | | |
| 9 | | tungsten | | | | | | |

### What passes and what fails

Against the target in section 6:

| Check | Passes when |
|---|---|
| Stations 2 to 5 | the difference is between −0.3 and +0.3 |
| Stations 6 and 7 | the difference is between −0.5 and +0.5 |
| Station 8 | its difference is within 0.3 of station 4's |
| Station 9 | its difference is within 0.3 of station 5's |
| The three readings at each station | within 0.1 of each other from station 5 up, within 0.2 at stations 6 and 7 |
| Neighbouring stations | their differences are within 0.3 of each other |
| The calibration figure | the same at the end as after step 13 |
| A station marked "no reference" | neither passes nor fails; say so |

The meter passes when every marked check passes. Station 1 is written down and not marked.

What a failure means:

| What the table shows | What it points to | What to do |
|---|---|---|
| Every difference out by about the same amount | The calibration was set on a bad reading | Calibrate again and read the stations again |
| The differences climb or fall steadily from station 3 to station 1 | The bright-end correction does not fit this sensor, or the library's lux figure is throwing it | Write it down; it is a finding for the firmware |
| The meter reads higher and higher below station 5 | The dark offset | The case for a stored dark reading (section 5), if the covered readings were steady |
| A jump between two neighbouring stations | A change of the sensor's setting | Find the EV where it jumps with readings in between, and compare with the table in section 3, moved by the calibration figure |
| Only stations 8 and 9 are out, reading high | The sensor's answer to tungsten light, expected at about 0.14 | Write down how much. In use it is a compensation of that size, set by hand, in tungsten light |
| The three readings at a station do not agree | Light that is not steady, a lamp that flickers, or noise at the dark end | Find steadier light and read again; at stations 6 and 7 it may be the sensor |

## 8. A last check on film

The table says the meter agrees with another meter. Film says whether the pictures come out. It is the last check and the least exact, because it also tests the shutter, the lens, the film and the laboratory.

**Use slide film.** Hedeco: "Slide/reversal film on the other hand needs to be fairly accurately/neutrally metered, since the dynamic range in both the highlights as well as the shadows is limited" [5]. Negative film forgives too much to test a meter: Kodak gives Gold 200 "wide exposure latitude—from two stops underexposure to three stops overexposure" [17]. Kodak says of its slide film: "For critical work, make a series of test exposures" [15].

1. Load a slide film in a camera whose shutter is trusted, and set the film's box speed as the rated ISO on the meter, with compensation at zero.
2. Choose three scenes of the kind Kodak's table is for, "average front lit subjects" [15]: one in clear sun, one in open shade or under cloud, one indoors by a window. No sky in what the meter sees, and nothing very dark or very light filling it. Put a grey card or a white towel somewhere in each, to have something known to look at.
3. For each scene take a reading from the camera's place, pointing the meter where the camera points. Write down the scene, the EV and the result.
4. Shoot five frames, as Kodak brackets [14]: at the result, half a stop over and one stop over, half a stop under and one stop under. Change the aperture, not the time, if the camera's shutter is mechanical. If the lens has clicks in thirds, two thirds and one third each way tell more.
5. Write down which frame is which. A frame of a note held in front of the lens before each scene saves guessing.
6. In clear sun, check the result against the sunny 16 rule before shooting: about 1/125 s at f/16 for ISO 100.

**Reading the slides.** On a light table or against a window, not as scans, which a scanner brightens or darkens as it likes. For each scene pick the frame that looks right: white things white but with their texture still showing, dark things dark but not blocked.

| The best frame is | It means | Do |
|---|---|---|
| The one at the result, in all three scenes | The meter and the film agree | Nothing |
| Half a stop either side, not the same side each time | Scenes differ; this is what a meter that averages does | Nothing |
| The same side in all three, by half a stop or more | The meter is out for this film and camera | If the frames with **more** exposure are best, the meter reads high: turn calibration **down** by that much. If the frames with less are best, turn it up |
| A stop or more out, or different in every scene | Something other than calibration: the shutter, the film's age, the processing, or a scene that was not average | Find it before touching calibration |

Move calibration on film only for a lean that all three scenes share, and by no more than was seen. Write down the change (section 9). After it, the table in section 7 no longer reads zero at station 3, and that is right: the meter is now set to the film and not to the reference.

**With negative film**, if slide film is not wanted: bracket by whole stops, two each way, and judge the negatives themselves, by whether the shadows hold detail, not the prints or scans, which are corrected on the way. It will show an error of a stop and little less.

**Tungsten light is left to the table.** A daylight slide film under a filament lamp needs a filter and two stops [15], which makes it a poor test of a meter.

## 9. Where a builder records it

- **The first meter's table goes in the repo.** A new folder, `docs/validation/`, with one file for each run, named by date and meter, holding the header block and the table of section 7 as filled in, and the film test's notes. It holds the readings the spec's known risks are waiting for, so the spec and the build guide's "Not yet checked" can point at it.
- **Other builders post theirs in [issue 6](https://github.com/laoist/lightmeat/issues/6)**, where the build guide already asks for what they find, and keep a copy.
- **The calibration figure for each tube goes on the meter**: a strip of tape inside the lid, or on the plug, with the figure and the date. A meter with two plugs has two figures ([`metering-angle.md`](metering-angle.md)).
- **Always with the firmware's commit.** The figure means nothing without it (see below).

**What a later change is checked against** is that recorded table. Not the EVs, which belong to the light on the day, but the differences:

| What changed | Check |
|---|---|
| The firmware, in the sum from lux to EV, in how the sensor is read, or in the version of the sensor library | Stations 1, 3 and 7 again, against the same reference: bright, middle and dark. Each difference should be within 0.1 of the one recorded. A quarter of an hour |
| The firmware, elsewhere | Nothing |
| The tube | Calibrate again (steps 11 to 14), write down the new figure, then stations 1 and 7 |
| The sensor board | The whole procedure |
| The reference is replaced | Station 3 with both the old and the new, to know how far apart they are |

Two things make this cheaper:

- **Once the meter shows its lux**, the table's lux column and its EV column are a fixture for the tests on a computer: the recorded lux, put through `evFromLux` with the recorded calibration, must give the recorded EV. A change to the sum that moves a calibrated meter then fails a test, with no meter on the bench.
- **The sensor library's version decides the calibration.** `platformio.ini` asks for `adafruit/Adafruit VEML7700 Library@^2.1.6`, which accepts any later 2.x. If a later version moves `MAX_RES` from 0.0036 to the data sheet's 0.0042, every calibrated meter reads 0.22 stop higher after its next upload, with nothing to say so. The same figure is in the library's main branch today [13].

## 10. What would have to change if the recommendation is taken

A list, not work done.

The recommendation, in one place:

1. **Keep one adjustment**, in tenths of a stop, and add no stored dark reading until a built meter shows a steady one (section 5).
2. **Calibrate against a hand-held meter or a camera's own meter**, with a phone app as the last resort (section 4).
3. **Calibrate once, in daylight, on a matt neutral surface at about EV 10 to 12** (section 7, steps 11 to 14).
4. **Accept the target**: 0.3 stop from EV 3 to EV 16, 0.5 below and in tungsten light (section 6).
5. **Run the nine stations on the first meter** and keep the table in the repo (sections 7 and 9).
6. **Shoot one roll of slide film** as the last check (section 8).
7. **Fix the sensor library's version**, so that a calibrated meter stays calibrated (section 9).

**Firmware**

- Nothing in the sum, and no new stored value. One adjustment stays.
- Fix the sensor library at one version in `platformio.ini`, so that its lux figure cannot change unseen.
- A way to see the EV and the lux without the "Calibrate" row open, where a turn of the knob changes the calibration ([issue 35](https://github.com/laoist/lightmeat/issues/35)). The procedure works without it, with care.
- The comment on `tooDark` in `lib/exposure/exposure.cpp`, and the one above its test in `test/test_exposure/test_main.cpp` (line 279), give the floor as 15 counts at 0.0042 lux a count. The lux tested is the library's, at 0.0036: 17 counts.
- Only if the built meter shows a steady dark reading: a stored dark reading, its row, and the layout number from 5 to 6 (section 5, C).
- Only if the built meter jumps at a change of setting: read the sensor without the library's automatic mode, resting it before each change as Vishay's flow chart says.

**Spec (`docs/spec-v1.md`)**

- "Calibration": the reference is a hand-held meter or a camera, with a phone app last; the surface, the light and the EV to do it at; the target; a pointer to the procedure. Each tube has its own figure.
- Known risks, "Low-light floor": the count (17, not 15); that the offset reads high by 0.29 stop at the floor on a typical sensor; that Vishay's own picture shows it unsteady.
- Known risks, "Sensor library figure": calibration takes up 0.22 of it and leaves 0.03 at the bright end; the library's version is to be fixed.
- A new known risk for the colour of the light: about 0.14 stop high in tungsten light.
- A new known risk, or a line under "Firmware untried": the library changes the sensor's setting without resting it first.
- Build table, "Sensor driver": "the way Vishay's application note describes" is true but for that one step.
- Sources: the standard's sample, and this file.

**Build guide (`docs/build.md`)**

- "Calibration", step 1: the reference, ranked, in place of "a phone metering app".
- Step 2: a matt, neutral surface in daylight at about EV 10 to 12, and the tilt test for evenness.
- Step 7, "Take a second reading of a brighter or darker wall to see that the two still agree", has no mark for pass or fail. It becomes a pointer to the procedure and its table.
- The line on the adjustment going to either end: add what figure to expect, and that it differs for each tube.
- Where to write the figure down, and where to post the table.
- "Not yet checked", "Calibration on a real meter": point at the procedure and at where its table will be.
- "You also need": a reference, and a matt white board.

**Elsewhere**

- `GLOSSARY.md`: "Calibration" stands. If the spec comes to use "reference", "station" or "validation" as words of its own, each wants an entry.
- `docs/using.md`: a line on how close the meter is, once a meter has been measured, and on tungsten light.
- [Issue 7](https://github.com/laoist/lightmeat/issues/7): the procedure joins the things to run on a built meter.

## 11. Questions only the owner can answer

1. **What reference is there?** A hand-held meter, and which; a film camera whose meter is trusted; a digital camera. It decides how much the table can be trusted, and whether the dark stations have a reference at all.
2. **Is the target right?** 0.3 stop from EV 3 to EV 16 and 0.5 below. Tighter cannot be checked against anything a home has. Looser, half a stop throughout, would still serve negative film.
3. **Which constant?** Calibrating to a reference takes on its K. If the reference is a Kenko, a Minolta or another built to 14, the meter ends 0.16 stop towards more exposure than its own sum's 12.5. Is that wanted, or should the calibration be moved back by 0.2 afterwards?
4. **Slide film for the last check, or negative?** Slide film tells half a stop and costs more. Negative film tells a stop.
5. **Where do the records live?** A `docs/validation/` folder for the first meter, as proposed, or the issue only.
6. **If the built meter shows a steady dark reading, is a stored one worth it?** It costs a row in the settings and every meter starting as new once. It buys about a third of a stop at the very bottom.
7. **Does tungsten light matter enough to say anything on the meter?** The sensor's 0.14 stop can be left to the photographer's compensation, noted in the guide, or ignored.
8. **Is a figure on a strip of tape enough for a second tube**, or should the meter hold a calibration for each?
9. **Should the guide state how close the meter is?** No maker read but Hedeco does.

## Notes for the other research

For [`metering-angle.md`](metering-angle.md), which was written without clause 4 of the standard:

- **The free sample used here has clause 4.2**, "Acceptance (Directional characteristics of response to light)" [1]. It does not fix an angle. It defines how one is stated: a "specific acceptance angle", where a point of light has to be to read one stop lower than straight ahead; an "oblique acceptance angle", the same for four stops; and an "average acceptance angle", from an even round surface that gives a third of a stop less than an endless one.
- **A lux meter and a grey card measure the tube.** With E lux on an 18 % card, an ideal 45° tube puts 0.4601 × 0.18 ÷ π × E = 0.026 × E lux on the sensor by the data sheet's figure, or 0.023 × E by the library's (my sums). The lux the meter shows, against that, says how much light the real tube passes.

## Not checked

- **Nothing was built or measured.** Every figure for this meter is a sum from a maker's typical figure.
- **Clause 6 of ISO 2720**, with the formulae and the limits of K. The limits 10.6 to 13.4 are from a secondary source [2]. K = 14, which Kenko states, is outside them as that source gives them; why was not found.
- **Whether ISO 2720 gives a figure for allowed error.** The five pages read give the criterion and no number.
- **ISO 2721**, the standard for meters built into cameras, was not read.
- **Which constant a camera's own meter is built to.** A secondary source gives 12.5 for Canon and Nikon and 14 for Pentax, uncited for Pentax [2] (t). No camera maker's statement was read.
- **Gossen's constant.** Its manual does not state one.
- **Which lux figure is right for a VEML7700 made today**, 0.0036 or 0.0042, and which of them the correction formula was fitted with. Vishay changed one and not the other.
- **The spread of the sensor's sensitivity.** The data sheet gives none. Ten sensors in a chart, read by eye.
- **What the ±30 % on the integration time means for the counts.**
- **Whether the six integration times keep their ratios**, and the gain steps theirs, on any sensor but the one in Fig. 3.
- **The dark offset's spread, its steadiness and how it moves with temperature.** One typical figure and one picture.
- **Whether changing a setting on a running sensor, as the library does, can spoil a reading.**
- **Any figure for temperature.** The maker gives none.
- **How film sees tungsten light against how this sensor does.** No figure was found. The 0.14 stop is the sensor against the eye.
- **Daylight against the white LED in Vishay's chart.** The chart has no daylight bar; the ±10 % for daylight is the maker's sentence.
- **Flicker.** The data sheet claims "100 Hz and 120 Hz flicker noise rejection" [10]; what that leaves at 25 and 50 ms was not looked into. Those times are used only above EV 16.
- **Phone apps.** One test of two phones, one test of apps for lux, and one app maker's page. No app was tried. How an app gets its EV from the phone is my understanding, not a source's.
- **The reflectance of a grey card as sold today**, and of white mounting board or house paint. The 80 % used for the stations' EVs is an assumption.
- **A cheap lux meter's real accuracy.** The figure is its maker's, through a tool.
- **The digital camera as a ruler** is my own method. It rests on a camera's sensor answering in step with the time it is open, which was not checked against a source.
- **The stations' EVs** are sums from Vishay's table of everyday lux, not readings.
- **The expected calibration figure**, −0.5 to +1 for the 45° tube, is a judgement.
- **Quotations marked (t)** were returned by a tool and not checked against the page by eye.
- **KEKS, Reveni Labs and Voigtländer** state no accuracy and no constant in what was read. Their makers were not asked.

## Sources

1. ISO 2720:1974, "Photography — General purpose photographic exposure meters (photoelectric type) — Guide to product specification", free sample on a reseller's site, holding the standard's pages 1 to 5 of 7 (clauses 0 to 5.2.1): https://cdn.standards.iteh.ai/samples/7690/31617d4fbe1843c5b8c3eaea5b3c2164/ISO-2720-1974.pdf. Pages 2 to 5 as pictures; all as extracted text. The shorter preview on ANSI's store, first page only, as extracted text: https://webstore.ansi.org/preview-pages/ISO/preview_ISO+2720-1974.pdf. ISO's own catalogue page refused the tool: https://www.iso.org/standard/7690.html
2. Wikipedia, "Light meter", sections on calibration constants, a secondary source: https://en.wikipedia.org/wiki/Light_meter (t)
3. Sekonic L-308X operating manual, December 2017, sections 6-2 and 9, copy on a retailer's site: https://www.adorama.com/col/productManuals/SKSK401305.pdf. Extracted text.
4. Kenko KFM-1100 instruction manual, "Specifications", page 35, from the maker's site: https://kenkoglobal.com/download/product/630b071a4e5b4.pdf. The page as a picture; the file has no text. The maker's product page: https://kenkoglobal.com/product/kfm_1100_auto_digi_meter (t)
5. Hedeco Lime Two, maker's manual V2.2, 19.11.2024, sections 4.2, 4.3, 5.1 and 6: https://hedeco.de/downloads/241119_manual.pdf. Extracted text.
6. Gossen Digisix 2 and Digiflash 2, maker's operating instructions, "Preparation for use", section 2.6 and "Technical data": https://www.gossen-photo.de/wp-content/uploads/DL/FOTO/Anleitung/GA_Digisix2_Digiflash2.pdf. Extracted text.
7. KEKS KM02, maker's manual, "Technical Data", printed page 13: https://cdn.shopify.com/s/files/1/0818/3129/7238/files/keks_km02_user_manual.pdf. The page as a picture.
8. Reveni Labs Light Meter Mk.2, maker's manual: https://www.reveni-labs.com/light-meter-mk2-user-manual (t)
9. Voigtländer VC Meter II, Cosina's page: https://www.cosina.co.jp/voigtlander/en/accessories/vc-meter-ii/ (t)
10. Vishay, VEML7700 data sheet, rev. 1.8, 28-Nov-2024, document 84286: https://www.vishay.com/docs/84286/veml7700.pdf. Extracted text; page 5 (Fig. 5 to 7) as a picture.
11. Vishay, application note "Designing the VEML7700 Into an Application", revision 06-Mar-2025, document 84323: https://www.vishay.com/docs/84323/designingveml7700.pdf. Extracted text; pages 5 to 12 and 21 (the table of resolutions, Fig. 3 to 13 and Fig. 23) as pictures. Figures read off its charts are read by eye.
12. Vishay, the same note, revision 20-Sep-2019, a copy on a retailer's site: https://cdn.sparkfun.com/assets/8/7/4/4/1/VEML7700_Application_Note.pdf. Extracted text.
13. Adafruit VEML7700 Library, version 2.1.6, `Adafruit_VEML7700.cpp` and `Adafruit_VEML7700.h`, as fetched into `.pio/libdeps/xiao/Adafruit VEML7700 Library/`: https://github.com/adafruit/Adafruit_VEML7700. Read directly. The header on the main branch on the day, which has the same `MAX_RES`: https://raw.githubusercontent.com/adafruit/Adafruit_VEML7700/master/Adafruit_VEML7700.h
14. Kodak, leaflet for the KODAK Gray Card R-27, "To Determine Exposure": https://www.kodak.com/content/products-brochures/KODAK-Gray-Card-R27-brochure.pdf. Extracted text, in which the leaflet's columns run together; the passages quoted were checked against a second copy: https://docs.acescentral.com/assets/pdfs/kodak-grey-card.pdf
15. Kodak Professional Ektachrome Film E100, data sheet E-4000, "Exposure": https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/e4000_ektachrome_100.pdf. Extracted text.
16. Kodak Professional Tri-X 320 and 400 Films, data sheet F-4017, "Exposure", whose daylight table agrees with [15]: https://kodakprofessional.com/sites/default/files/wysiwyg/film/f4017_trix_320400.pdf. Extracted text.
17. Kodak Professional Gold 200 Film, data sheet E-7022: https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/E7022%20Gold%20tech%20sheet.pdf. Extracted text.
18. UNI-T UT383 light meter, maker's page, specifications: https://meters.uni-trend.com/?p=6127 (t)
19. Spéos (a photography school), "The smartphone as a light meter", 3 March 2025, a test by its author, not a maker's statement: https://speos-photo.com/?p=42797 (t)
20. DIAL GmbH (a lighting laboratory), "Luxmeter App vs. measuring device", 23 June 2022, a test of apps that give lux, not EV: https://dial.de/en-GB/news/luxmeter-app-vs-measuring-device (t)
21. Ilford Ortho Plus, as already read for [`film-reciprocity.md`](film-reciprocity.md); not read again here.
22. myLightMeter PRO, its maker's page on Apple's App Store: https://apps.apple.com/us/app/mylightmeter-pro/id583922375 (t)
