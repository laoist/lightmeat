# Metering angle research: 20°, 30° or 45°

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-17 for the issue on the metering angle. It answers one question: what would a 20°, a 30° and a 45° **metering angle** each mean in use, what does each cost on this meter, and what is standard among meters. It is research only. Nothing in the firmware, the case model or the spec was changed.

**The owner chose 30° after this was written.** On 2026-12-17 the meter's metering angle became 30°, with a 45° tube as the documented second ([#37](https://github.com/laoist/lightmeat/issues/37)): the other way round from the recommendation in section 6, on the answers to the first three questions in section 7. The 30° tube keeps the 6 mm bore and is 11.2 mm long, and the firmware's 4.12 became 5.25. What is said here is otherwise as it was found.

**Nothing here has been built or measured.** No tube was printed and no lamp was lit. Every figure about this meter is a sum, shown with its assumptions.

How it was checked:

- **The sensor.** Vishay's data sheet [1] and application note [2] were downloaded on the day and read as extracted text. The plot of the sensor's response to angle, the package drawing and the note's two pages on windows were looked at as pictures.
- **Other meters.** Makers' manuals read directly: Hedeco Lime Two, Sekonic L-308X, Gossen Digisix 2 (extracted text); KEKS KM02 (the page as a picture; its PDF has no text); Gossen Luna-Pro sbc (text recognised from a scan held on a third-party archive, in which the degree sign came out as ' or "); Gossen Lunasix 3 (a distributor's Japanese edition, text and one page as a picture; the translation is mine). Everything else was read through a tool that fetches a page and answers questions about it: the Reveni Labs manuals, and the makers' pages for Voigtländer, Sekonic, Nikon, Zero Image and Harman. Words in quotation marks from those are as the tool returned them and were not checked against the page by eye. They are marked (t) in the sources.
- **The standard.** ISO 2720 is sold, not published. Its first page and its contents list are in a free preview, which was read as a picture [16]. The rest was not read.
- **This meter.** `docs/spec-v1.md`, `case/lightmeat.scad`, `lib/exposure/exposure.cpp`, `docs/research/case-design.md` and `docs/research/hardware.md`.
- **What makers say and what photographers find** are kept apart. No review or forum is used here for what a meter does.
- Sums marked "my sum" are mine, and so is anything marked "my reading" or "my judgement".

Another maker's own word for its own thing is in quotation marks: "field of view", "measuring angle", "light receiving angle".

## Headline

**No standard fixes a metering angle.** ISO 2720 fixes how a meter is calibrated, against an even surface that fills whatever the meter sees [16]. The makers read state between 25° and 45°, as a whole cone, and 30° is the commonest; a spot meter is 1° and has a viewfinder.

**On this meter 45° is the angle that reads darkest and comes nearest to what a wide lens or a pinhole sees.** 30° is what someone used to a hand-held meter or a KEKS expects, sits inside a normal lens's frame, and costs about 1.1 stops of light. 20° costs about 2.3 stops, is still sixteen times the area of a 5° spot, and is narrower than any meter read here offers without something to aim through.

**Recommendation: keep 45° for the meter as built, and document a 30° plug as the second.** A 30° plug with a 3.9 mm bore is the same length as today's, so the case does not change. Leave 20° out. Change nothing in the firmware: calibration takes up the difference. And measure the real angle with one lamp before any number is promised, because the choice between 45° and 30° matters less than whether the tube does what its number says.

## 1. What other meters state

| Meter | Kind | Stated angle | What the maker says of it | Source |
|---|---|---|---|---|
| KEKS KM02 | shoe | 30 (no degree sign printed) | "30 average metering (Approximately 50mm Lens view)" | [3] |
| Reveni Labs Light Meter Mk.2 | shoe | 45° | "45-degree sensor field of view". Nothing more | [4] (t) |
| Reveni Labs Lumo | hand-held | 45° | "The front sensor has a field of view of 45 degrees." | [5] (t) |
| Hedeco Lime Two | shoe | "roughly 35°" | The sensor's response "follows a Gaussian bell curve. Combined with the cone shaped aperture, it results in a field of view of roughly 35°. The measured area is similar to that of a 50mm lens on a 35mm film camera, measuring center weighted." | [7] |
| Voigtländer VC Meter II | shoe | "approx. 30°" | Nothing more | [8] (t) |
| Sekonic L-308X | hand-held, with a lens | 40° | "Lens (light receiving angle of 40°)"; "As the reflected-light lens has a 40-degree view, measurements made from the camera position will often result in an average of all subject tones." | [9] |
| Sekonic L-208 | hand-held, with a lens | 33° | "Reflected light: Switching, 33 deg. with built-in lens" | [10] (t) |
| Sekonic L-398A | hand-held, with a grid over the cell | 30° | "Lumigrid for measuring reflected light (30 degrees light receiving angle)" | [11] (t) |
| Gossen Digisix 2 | hand-held | "approx. 25°" | "Measuring angle reflected light approx. 25°" | [13] |
| Gossen Luna-Pro sbc | hand-held, with a lens | 30° | "The light from all objects within that 30° measuring range will be averaged to give you the final reading." An attachment gives 15° or 7.5°, and has "a built-in reflex viewfinder" | [14] |
| Gossen Lunasix 3 | hand-held | 30° | The normal angle is 30°; the "Tele" attachment gives 15° or 7.5° and has a viewfinder with a frame for each (my translation) | [15] |
| Reveni Labs Spot Meter | spot, with a viewfinder | "~1 degree" | "The center circle represents a 1 degree cone of vision"; a 5° outer circle is a "zone of influence" where something bright still changes the reading | [6] (t) |
| Sekonic L-858D | spot, with a viewfinder | 1° | "Reflected light: Switching, 1 deg. spot" | [12] (t) |

Eleven general meters, from 25° to 45°. Five say 30°, and two more say 33° and 35°.

### What the makers mean by the figure

- **The whole cone, not half of it.** None says so in those words, but their own comparisons settle it (my reading). KEKS and Hedeco both liken about 30° to 35° to a 50 mm lens on 35 mm film, whose frame is 40° by 27° (section 2); as a half-angle it would be a 60° to 70° cone, wider than that frame's diagonal. Gossen's Lunasix manual draws its 30° as a circle a little taller than a 50 mm lens's frame and narrower than the frame is wide [15]. Reveni gives its 1° as "approximately a 2"(50mm) target at a 10 foot(3 meter) distance", and 50 mm at 3 m is 0.95° across (my sum) [6].
- **None says how far the response has fallen at the edge.** Every figure is given bare, or with "approx." or "roughly". So the numbers are comparable as whole cones, and not to better than a few degrees.
- **Only Hedeco says what shape the response has**: a bell curve, weighted to the centre [7]. It describes a "cone shaped aperture" and names no lens, which is this meter's arrangement.
- **Three of the hand-held meters use a lens** to set the angle (Sekonic L-308X, L-208; Gossen Luna-Pro sbc) [9] [10] [14].
- **Below about 25° the makers add something to aim through.** Gossen's 15° and 7.5° attachment has a viewfinder, and so has every spot meter [6] [12] [14] [15]. Of its bare 30° meter Gossen says the area read cannot be judged from the meter itself, and prints a diagram to compare with the camera's viewfinder instead (my translation) [15].

### What a standard fixes

ISO 2720:1974, "Photography — General purpose photographic exposure meters (photoelectric type) — Guide to product specification", is the standard for hand-held meters. From its first page, as printed [16]:

- It "specifies calibration levels and test conditions".
- It applies to meters with "a light sensitive element", an indicating instrument, "a directional system and a calculator". The directional system is whatever sets the angle. The standard names it as a part and, on the page read, gives it no size.
- "Exposure meters are calibrated by reference to a standard subject; reflected light meters by reference to an area of known uniform luminance which covers completely the whole field of view of the meter".

So what is fixed is the calibration, and the way to do it: an even surface that fills everything the meter sees. That is the spec's own method ("the same evenly lit wall"). Clause 4, "Requirements for reflected light exposure meters", is not in the preview. Whether it says anything about the angle, such as that a maker must state it, was not read. Sekonic's manual gives the calibration constant that comes from this standard, K = 12.5 [9], which is the one `lib/exposure/exposure.cpp` uses.

### What a camera's own meter sees

Nikon's page for the FM3A: "TTL center-weighted, full-aperture exposure metering system, approx. 60% of the meter's sensitivity concentrated on a 12 mm diameter circle" [17] (t).

On film a 12 mm circle behind a 50 mm lens is 2 × atan(6 / 50) = 13.7° (my sum). So the habit many photographers have is this: the whole frame is read, 40° by 27° with a normal lens, and most of the weight is in a circle about 14° across at the centre. Two things follow.

- A camera's meter is at once wider than any of the three angles (it sees the whole frame) and narrower (its centre counts most). None of the three copies it.
- A camera's meter follows the lens. With a 28 mm lens it sees 65° by 46°. A meter in the shoe keeps its own angle whatever lens is on.

Older cameras that read the whole frame evenly were not looked up in a maker's manual.

## 2. The three angles against what a camera sees

The angle of view is 2 × atan(size of the film ÷ twice the focal length), with the lens focused far away. The meter's circle, drawn on the film, has a diameter of 2 × focal length × tan(half the metering angle). All of these are my sums. Film sizes used: 24 × 36 mm; 56 × 56; 56 × 70; 95 × 120 for the picture on a 4×5 sheet.

| Film and lens | Across the long side | Across the short side | Corner to corner | Circle's area against the frame's: 45° | 30° | 20° |
|---|---|---|---|---|---|---|
| 35 mm, 50 mm (normal) | 40° | 27° | 47° | 156 % | 65 % | 28 % |
| 35 mm, 28 mm (wide) | 65° | 46° | 75° | 49 % | 20 % | 9 % |
| 6×6, 80 mm (normal) | 39° | 39° | 53° | 110 % | 46 % | 20 % |
| 6×6, 50 mm (wide) | 58° | 58° | 77° | 43 % | 18 % | 8 % |
| 6×7, 90 mm (normal) | 43° | 35° | 53° | 111 % | 47 % | 20 % |
| 6×7, 50 mm (wide) | 70° | 58° | 84° | 34 % | 14 % | 6 % |
| 4×5, 150 mm (normal) | 44° | 35° | 54° | 106 % | 45 % | 19 % |
| 4×5, 90 mm (wide) | 67° | 56° | 81° | 38 % | 16 % | 7 % |
| Pinhole, 6×6, 25 mm (Zero 2000 [18]) | 96° | 96° | 115° | 11 % | 4 % | 2 % |
| Pinhole, 4×5, 72 mm (Harman Titan [19]) | 80° | 67° | 93° | 25 % | 10 % | 4 % |

A worked row, 35 mm film and a 50 mm lens: long side 2 × atan(36 / 100) = 39.6°; short side 2 × atan(24 / 100) = 27.0°; corner to corner 2 × atan(43.3 / 100) = 46.8°. The 45° circle on the film is 2 × 50 × tan(22.5°) = 41.4 mm across, the 30° circle 26.8 mm and the 20° circle 17.6 mm, on a frame of 24 × 36 mm.

A figure over 100 % means the circle is bigger than the frame: some of what the meter reads is not in the picture.

What the table says:

- **With a normal lens, 45° is the frame and a little more.** The circle is nearly as wide as the frame's diagonal. On 35 mm film held level it reaches 22.5° up and down where the picture reaches 13.5°, so it reads sky and foreground the picture does not have.
- **With a normal lens, 30° is the middle of the frame**: a circle about as tall as the frame's short side. This is what KEKS and Hedeco mean by a "50mm lens view" [3] [7].
- **With a normal lens, 20° is the centre**: under a third of the frame, and a little wider than the 14° circle where a Nikon puts most of its weight.
- **With a wide lens every one of them reads part of the frame**, and 45° reads half of it at best.
- **A pinhole camera sees far more than any of them.** The two read here see 80° to 96° across. Even 45° reads a tenth to a quarter of the picture.

The makers' own figures for the two pinhole cameras: Harman gives "Focal length: 72mm", "f/206" and "Angle of view: 97 degree" [19] (t), which my sum matches when the whole 4 × 5 inch sheet is taken (97° corner to corner). Zero Image gives "Focal Length: 1" (25mm)" and "Angle of View: 130 deg. diagonally" [18] (t); my sum from 25 mm and a 56 mm square is 115°, so one of the maker's two figures is rounded or the picture is bigger than 56 mm. Only these two makers were read.

## 3. Three hard scenes

Two rules carry all three scenes (my sums).

**How wide the circle is.** At any distance the meter reads a circle whose width is the distance times 2 × tan(half the angle):

| | 45° | 30° | 20° | 5° spot | 1° spot |
|---|---|---|---|---|---|
| Circle's width, as a share of the distance | 0.83 | 0.54 | 0.35 | 0.09 | 0.017 |
| Circle at 2 m | 1.66 m | 1.07 m | 0.71 m | 0.17 m | 0.035 m |
| How near to go so that a face 0.2 m wide fills it | 0.24 m | 0.37 m | 0.57 m | 2.3 m | 11.5 m |
| How near, for head and shoulders 0.5 m wide | 0.6 m | 0.9 m | 1.4 m | 5.7 m | 29 m |

**What a bright part does to the reading.** If a share s of the circle is k stops brighter than the rest, the reading comes out log2(1 − s + s × 2^k) stops above what the rest alone would give. The sums below take the bright part as 3 stops brighter. That is an assumption, not a finding. Hedeco's manual, for "Snow, a bright sky, the sun", says "overexpose by one or two stops" [7], which is the size of answer these sums give.

Both rules take the tube to weigh everything inside its circle evenly and nothing outside it. Section 4 says how far that can be trusted.

### A bright sky above a landscape

Take 35 mm film, a 50 mm lens, the camera level and the horizon a third of the way down the frame, and the meter in the shoe.

| | Share of it that is sky | Reading above the land alone |
|---|---|---|
| The picture itself | 33 % | 1.7 stops |
| 45° | 38 % | 1.9 stops |
| 30° | 31 % | 1.7 stops |
| 20° | 22 % | 1.4 stops |

- **Pointed where the camera points, the three differ by half a stop.** With the horizon through the middle every one of them is half sky and reads 2.2 stops above the land, whatever its angle. A narrower angle does not fix a sky.
- **What fixes it is tipping the meter down**, until the top of the circle is under the horizon: by half the angle, so 22.5°, 15° or 10°, and a little more for a soft edge. Gossen says the same of its 30° meter: "either by tilting the meter down[,] taking up-close measurement or by using one of the spot attachments" [14].
- **A narrower angle tips less and reads further off.** Tipped just clear of the horizon from 1.5 m up, 45° reads the ground from 1.5 m in front of the feet outwards, centred 3.6 m away. 30° reads from 2.6 m, centred at 5.6 m. 20° reads from 4.1 m, centred at 8.5 m. In the shoe the whole camera is tipped, the reading is held, and the picture is framed again.
- The other way is to leave the meter level and add **compensation**, a stop or two.

### A backlit subject

Head and shoulders, 0.5 × 0.6 m, against a ground 3 stops brighter, read from 2 m:

| | The subject's share of the circle | Reading above the subject alone |
|---|---|---|
| 45° | 14 % | 2.8 stops |
| 30° | 33 % | 2.5 stops |
| 20° | 77 % | 1.4 stops |

- **From the camera's place none of them reads the subject.** 20° is the least wrong and is still more than a stop out.
- **The technique is to walk up until the subject fills the circle**: to 0.6 m at 45°, 0.9 m at 30°, 1.4 m at 20°. Sekonic's manual: "To measure only part of the object, move the meter as close as possible", taking care "that it does not cast a shadow onto the part of the subject you want to measure" [9].
- **This is the real gain of a narrower angle**: the same reading from one and a half times as far at 30°, and nearly two and a half times as far at 20°, with less chance of shading the subject or reading one's own shadow.
- A meter in a camera's shoe is walked up with the camera.

### A small subject against a plain ground

The same two rules. A face or a flower 0.2 m wide fills the circle from 0.24 m, 0.37 m or 0.57 m. Anything that cannot be walked up to, such as a bird, a stage or a sunlit building across a valley, is read by none of them.

### Is 20° a tool for reading parts of a scene?

Only parts that can be approached. The area of the circle goes with the square of the tangent of half the angle (my sums):

- 45° to 20°: the circle shrinks 5.5 times.
- 20° to a 5° spot: 16 times more.
- 20° to a 1° spot: 400 times more.

So 20° is much nearer to 45° than to a spot meter. It reads "the part that matters" only from about a metre and a half, and with no viewfinder the photographer cannot see which part that is (section 4, "Aiming").

### How technique differs

- **45°: point where the camera points, and correct.** It reads the view. The photographer learns when to tip it down and when to add compensation.
- **30°: the same, and every hand-held meter's manual applies.** It reads the middle of a normal lens's view.
- **20°: point at the part that matters.** That only works when the photographer knows where the circle is.

## 4. What each costs on this meter

### Light, and the darkest scene that can be read

A scene of even luminance L that fills a cone lights a flat sensor at its point with π × L × sin²(half the angle) lux. This is the sum already in `lib/exposure/exposure.cpp` and in `docs/research/hardware.md`.

| | sin²(half the angle) | Light on the sensor, against 45° | In stops | Darkest scene, EV at ISO 100 | Metered time there at f/256 | At f/2 |
|---|---|---|---|---|---|---|
| 45° | sin²(22.5°) = 0.1464 | 1 | 0 | 0.1 | 17 h | 3.8 s |
| 30° | sin²(15°) = 0.0670 | 0.457 | −1.13 | 1.2 | 8 h | 1.8 s |
| 20° | sin²(10°) = 0.0302 | 0.206 | −2.28 | 2.3 | 3.6 h | 0.8 s |

The darkest scene: the meter says "too dark" under 0.06 lux at the sensor (spec, "Low-light floor"). At 45° that is L = 0.06 ÷ (π × 0.1464) = 0.130 cd/m², and EV = log2(L × 100 ÷ 12.5) = 0.06. The spec's "about EV 0" is right. The times are aperture² ÷ 2^EV, before reciprocity correction.

- **30° costs 1.1 stops and 20° costs 2.3**, at the dark end only. In daylight there is light to spare at any angle.
- **The bore does not come into it.** A narrower bore with a shorter tube, at the same angle, passes the same light (for a sensor small against the bore).
- **How sure the figure is.** The sum is exact for a perfect tube. On a real one it moves with the real angle of each tube: a millimetre in the length of the 45° tube is about 5°, which is about 0.3 of a stop (my sum, below). Light reflected from the wall adds to it. Take it as 1.1 and 2.3 stops, give or take a third of a stop, until two tubes have been read against the same wall.
- **It agrees with what makers state**, for what that is worth. KEKS gives "EV Range: 1-20" at 30° [3], against 1.2 here; the spec has KEKS's sensor as "reported to be" this one. Reveni gives EV 0.5 at 45° [4] (t). Voigtländer gives EV 1 at about 30° [8] (t).
- **For pinhole work at dusk the cost is smaller than it sounds.** A general table of scenes puts subjects "just after sunset" at EV 9 to 11 and "distant views of lighted buildings" at EV 2 [22] (t; a secondary source). At f/256 and ISO 100, EV 10 is a metered time of 64 s and EV 5 is 34 minutes. All three angles read those. The floor is reached only where the metered time is already hours.
- **Where it bites is a lens at night.** Between EV 0 and EV 2, where an f/2 lens still gives times of a second or so, 45° reads, 30° reads down to EV 1.2, and 20° has stopped.

### Calibration

- **Each tube needs its own calibration.** `evFromLux` in `lib/exposure/exposure.cpp` turns lux into EV by adding 4.12, and its comment says where that comes from: a 45° cone and K = 12.5. For a 30° cone the number would be 5.25 and for 20° 6.40 (my sums: log2 of 8 ÷ (π × sin²)). The code has one number, and **calibration** takes up the rest.
- **So a 30° plug wants about 1.1 stops more calibration than the 45° plug on the same meter, and a 20° plug about 2.3 more.** Calibration runs from −5 to +5, so there is room.
- **The meter does not need to know which tube is fitted.** It needs calibrating again after a swap, or the owner notes each plug's figure once and sets it by hand. That is two numbers on a piece of tape, and eleven clicks of the knob.
- **"Too dark" needs no change either.** It is tested on the lux at the sensor, before calibration, so the darkest scene that can be read moves with the tube by itself.
- **The wall has to fill the circle**, for the meter and for the reference. At 0.5 m a 45° circle is 0.41 m wide. A narrower tube makes this easier, not harder.

### How sharp the edge really is

**The sensor by itself is very wide.** Vishay: "The VEML7700 has an angle of half sensitivity of about ± 55°" [2]. Its plot (Fig. 7 in [1]) is close to the curve of any flat surface: full straight ahead, about 0.9 at 22.5° (read from the plot by eye), half at ±55°. Inside any of the three cones the sensor is nearly even. The tube does all of the cutting.

**The sensor's light-sensitive part is small.** Vishay's note draws it as a square of 0.336 mm, 0.475 mm corner to corner, and takes it as 0.5 mm in its own sums [2].

**The model's rule.** `case/lightmeat.scad` takes the tube's length as half the bore divided by the tangent of half the angle: "a sensor at its inner end sees a cone that just fills the opening". For a 6 mm bore that is 7.2 mm at 45°, 11.2 mm at 30° and 17.0 mm at 20°. The rule treats the sensor as a point on the tube's centre line.

**With a point for a sensor and a wall that reflects nothing, the edge would be perfectly sharp.** With a sensitive part of half-width a, bore radius r and length L, the response is full out to atan((r − a) ÷ L) from the centre line and nothing beyond atan((r + a) ÷ L), and half at the angle the rule gives. Taking a as 0.24 mm, half the square's diagonal (my sums):

| Tube | Full response inside | Nothing outside |
|---|---|---|
| 45°: 6 mm bore, 7.2 mm long | 42° | 48° |
| 30°: 6 mm bore, 11.2 mm long | 28° | 32° |
| 20°: 6 mm bore, 17.0 mm long | 18° | 22° |
| 30°: 3.9 mm bore, 7.2 mm long | 26.5° | 33.5° |
| 20°: 2.6 mm bore, 7.2 mm long | 16° | 24° |

So by its shape alone a plain tube over this sensor cuts off within a few degrees, and its number is honest as the angle at which the response is half. A narrower bore gives a softer edge, because the sensor is bigger against it.

**That is the best case. Three things spoil it, and none has been measured.**

1. **The wall reflects.** Black plastic is not black to light that skims it. A note on a telescope's light shields: "Suitable black paints have a hemispherical reflectance of less than 5% for normal incidence. However, this may rise to 15% or higher if the incidence angle is near grazing", and so "it may be effective to add vanes to the surface that interrupt grazing scattering paths" [20] (t). A smooth shiny plastic acts partly as a mirror: for a plastic of refractive index 1.5 the mirror-like part is 4 % head-on, 9 % at 60° from square-on and 39 % at 80° (my sum, from the standard formula for a clear surface). Light from just outside a 45° cone meets the wall at about 60° to 65° from square-on; from just outside a 20° cone, at about 75° to 80°. So the narrower the angle, the more the wall behaves as a mirror, and a round tube reflects towards its own centre line, where the sensor is. Light from outside the cone then reaches the sensor after one bounce, and the meter has a dim skirt round its circle. **This is what the ridged wall is for**: each ridge turns a skimming hit into a square-on one and sends it back out or into the next ridge. The model cuts grooves 0.4 mm deep into the wall so that they do not narrow the cone. Whether grooves that small print, and whether printed black PETG is dull enough, is not known. The sun on the inside of the tube's mouth is the hard case: the sunlit patch is very much brighter than the scene.
2. **The sensitive part is not at the tube's end.** It is inside the clear package, at a depth Vishay does not give, and its note measures from "the top surface of the sensor" [2]. Any distance between the tube's inner end and the sensitive part lengthens the tube: one millimetre more turns the 45° tube into 40° (2 × atan(3 ÷ 8.24)), the 30° into 27.6° and the 20° into 18.9° (my sums).
3. **The sensitive part is not in the middle of the package.** The data sheet's drawing puts its centre 1.95 mm from the edge the legs are on, on a face 3.0 mm wide: 0.45 mm off the middle [1]. Vishay's note says the same: "the center of the sensitive area is not in the center position of the package" [2]. A tube centred on the package looks 3.6° to one side at 45° (atan(0.45 ÷ 7.24)), 2.3° at 30° and 1.5° at 20° with the 6 mm bore (my sums). The tilt goes with the tube's length, so a short narrow tube tilts as much as today's.

**Is a stated "30°" from a tube honest?** By shape, yes, if it is defined as the width at half response, the wall is dull, and the tube is centred on the sensitive part and measured to it. None of the makers read says what their figure is measured to, so a number checked with a lamp and stated as "about 30°, measured to one stop down" would be more than they give.

### Size

`docs/research/case-design.md` aims for a case 19.3 mm thick, and that thickness is set by the tube: "The tube over the sensor over the reading button sets the thickness". Its tube is the 45° one, 7.2 mm long. With the bore kept at 6 mm (my sums from the rule):

| | Tube's length | Longer than today's by | Case, if the tube stays inside | Or the tube stands out of the front face by |
|---|---|---|---|---|
| 45° | 7.2 mm | 0 | 19.3 mm | 0 |
| 30° | 11.2 mm | 4.0 mm | 23.3 mm | 4.0 mm |
| 20° | 17.0 mm | 9.8 mm | 29.1 mm | 9.8 mm |

Or the bore narrows and the length stays. The bore for a given length is 2 × length × tan(half the angle):

| | Bore for a 7.2 mm tube | Length with a 4 mm bore | Length with a 3 mm bore |
|---|---|---|---|
| 45° | 6.0 mm | 4.8 mm | 3.6 mm |
| 30° | 3.9 mm | 7.5 mm | 5.6 mm |
| 20° | 2.6 mm | 11.3 mm | 8.5 mm |

What a narrower bore trades:

- **Light: nothing**, by the sum above.
- **The edge: a little.** At 30° it goes from 28°–32° to 26.5°–33.5° (table above). At 20° with a 2.6 mm bore, 16°–24°.
- **The aim: something.** A tube kept short keeps today's tilt from an off-centre sensor, 3.6°, which is a quarter of a 30° cone's half-angle and a third of a 20° cone's.
- **Printing: at 2.6 mm, a lot.** A hole that small is six widths of a 0.4 mm nozzle across, and 0.4 mm grooves in its wall are one width deep (my judgement; nothing was printed). At 3.9 mm it is an ordinary small hole.
- **The case: nothing.** A plug with the same outside and the same length goes in the same hole.

So a 30° plug can be had at no cost in size: bore 3.9 mm, length 7.2 mm. A 20° plug cannot: it is a snout of 4 mm or more, or a bore too fine to trust.

### Aiming with no viewfinder

**In a camera's shoe** the meter points where the camera points, and the camera's viewfinder is the meter's. The centre of the frame is the centre of the circle, as far as the tube is square to the shoe and the shoe to the lens. The meter sits a few centimetres above the lens, which is nothing beyond arm's length. What the photographer has to carry in the head is the circle's size in the frame, from section 2: with a normal lens, the whole frame and more at 45°, the frame's height at 30°, about three quarters of its height at 20°. Those are for 35 mm film; on the squarer films the circles are a little smaller against the frame.

**In the hand** there is only the case to sight along. A rule from star-gazing gives the size of the circle, though hands differ: at arm's length "the width of your fist will approximately be 10 degrees" and "the tip of your little finger and your thumb will span about 25°" [21] (t; a secondary source). So 45° is about four and a half fists, 30° is three, and 20° is two.

- **How well a hand points a small box was not found in any source.** If the aim is out by 5° to 10° (my guess, not a finding), that is a quarter to a half of the 45° cone's half-angle, and half to all of the 20° cone's. At 20° a reading can miss its subject altogether and nothing on the meter will say so.
- **The makers draw the same line.** The narrowest general meter read here with nothing to aim through is 25° [13]. Gossen puts a viewfinder on its 15° and 7.5° attachment [14] [15].
- **A sight would help the hand-held case at any angle**: a groove or a ridge along the case's top edge, in line with the tube. That is a change to the case, and is only noted here.

## 5. The three angles compared

| | 20° | 30° | 45° |
|---|---|---|---|
| Among other meters | Narrower than any general meter read (25° to 45°); far from a spot (1°) | The commonest figure: five of eleven | The widest read; Reveni's, and near Sekonic's 40° |
| Against a normal lens | The centre: 19 % to 28 % of the frame | The middle: 45 % to 65 % | The frame and a little outside it: 106 % to 156 % |
| Against a wide lens | 6 % to 9 % | 14 % to 20 % | 34 % to 49 % |
| Against a pinhole camera | 2 % to 4 % | 4 % to 10 % | 11 % to 25 % |
| Sky above a landscape, pointed with the camera | 1.4 stops over | 1.7 stops over | 1.9 stops over |
| Tip down to clear the horizon | 10° | 15° | 22.5° |
| Backlit head and shoulders: read from | 1.4 m | 0.9 m | 0.6 m |
| Light, against 45° | −2.3 stops | −1.1 stops | 0 |
| Darkest scene, EV at ISO 100 | 2.3 | 1.2 | 0.1 |
| Calibration, against the 45° plug | about +2.3 stops | about +1.1 stops | as now |
| Edge, by shape, 6 mm bore | 18° to 22° | 28° to 32° | 42° to 48° |
| Wall reflections | Worst: light skims the wall | Between | Least |
| Tube, 6 mm bore | 17.0 mm: 9.8 mm more | 11.2 mm: 4.0 mm more | 7.2 mm |
| Tube in today's length | 2.6 mm bore: too fine | 3.9 mm bore: fine | 6 mm bore |
| Aiming by hand | Not without a sight | As other hand-held meters | The most forgiving |
| **Good at** | Reading a person or an object from a pace or two away | Behaving as photographers and manuals expect; reading inside a normal lens's frame | Dim light; wide lenses and pinholes; pointing without care |
| **Bad at** | Light; size; aiming; and it is still not a spot meter | A stop less reach in the dark than 45° | Takes in sky and foreground outside a normal lens's picture; has to be taken closest to read a part |

Figures are from sections 2 to 4, and are sums, not readings.

## 6. Recommendation

**One angle for the meter as built: 45°.** The reasons, in order:

1. **It is the nearest of the three to what this meter's cameras see.** The spec's goal is a meter that "must serve pinhole cameras as well as cameras with a lens". A pinhole camera sees 80° or more, and so does a wide lens on a large camera. No tube follows that, and 45° reads two and a half times the area that 30° does. With a normal lens it is still about the frame.
2. **It reads a stop darker**, and the dark end is this sensor's weak point: EV 0.1 against 1.2. This matters for a lens at night more than for a pinhole at dusk.
3. **It is the easiest to aim** with no viewfinder, in the hand or in a shoe that is not quite square.
4. **It is the one already drawn**, and the firmware's own number is for it.

What it gives up against 30° is small on the sums here: about a fifth of a stop more sky in the worked landscape, and having to go to 0.6 m and not 0.9 m to read a person. It is a close call, and it is the standard that 45° departs from: 30° is what most makers chose. If the owner's answer to the first question below is "mostly a normal lens", 30° is the better default.

**A second plug: yes, 30°, and document it.** Bore 3.9 mm, length 7.2 mm, the same outside as today's. In the model that is `tube_angle = 30` and `tube_bore_d = 3.88`, and the length follows. It costs one print and one calibration, and it gives the meter the behaviour of a Gossen or a KEKS for those who want it. The plugs should be marked so they can be told apart, and the build guide should say that calibration is done again after a swap.

**No 20° plug.** It costs 2.3 stops, it is a snout or a bore too fine, no maker read sells so narrow an angle without a viewfinder, and it is still sixteen times the area of a 5° spot. The spec already puts spot metering out of scope for v1, and `docs/research/addons.md` says a true spot reading "needs a lens and a way to aim, which is a different instrument". Nothing here argues with that.

**Firmware: no change.** One calibration figure covers one tube. The 4.12 in `evFromLux` stays as it is and calibration carries the rest. "Too dark" already moves with the tube. If a second plug turned out to be swapped often, a setting that held a calibration for each plug would save the re-dialling. That is not worth building until someone asks for it.

**How to check the chosen angle on a bench with one lamp.** For the list of things to measure:

1. A dark room. One small lamp, such as a phone's torch or a bare small bulb, 1 to 2 m from the meter and level with the tube. A lamp 2 cm across at 1 m is about 1° wide, small enough not to blur the edge.
2. The meter on a sheet of paper with angles drawn on it, turning about a point under the tube's mouth. Open the calibration row, where the EV of the held reading shows in tenths of a stop.
3. Take a reading with the tube pointed straight at the lamp. Then turn the meter 5° at a time out to 60°, and 2.5° at a time near where the edge should be, taking a reading at each. Do it to the left and to the right. Then lay the meter on its side and do it again, because the sensor is off-centre one way and not the other.
4. Write down how far each reading is below the first, in stops.
5. **The metering angle is the angle between the two directions where the reading is one stop down.** One stop down is half the light. The best case says 45° for today's tube, falling from full at about 21° each side to nothing at about 24°.
6. **The tilt** is half the difference between the left and the right one-stop angles. The sums above expect up to 3.6° if the tube is centred on the package and not on the sensitive part.
7. **The skirt** is what happens beyond the edge. The reading should fall away to "too dark". If it levels off, a few stops down, and stays there out to 40° or 50°, the wall is reflecting, and the grooves or the plastic need another look. Note how many stops down the shelf is.
8. **A check that the room is dark enough**: with a card held in front of the lamp the meter should say "too dark", or read at least five stops under the first reading. A bulb of 470 lumens shining evenly all round gives about 37 lux at 1 m, nine stops above "too dark" (my sum; the bulb is an assumption), so there is room to see a skirt.
9. **With two plugs**: point each at the same evenly lit wall from close enough that the wall fills the circle, and note the two EVs. The difference should be near 1.1 stops for 30° against 45°. That one number checks the light sum and gives the second plug's calibration.

The spec and the build guide should then state the angle as measured, "about 45°, to one stop down", and not the angle the rule was given.

### What this shows about the spec and the case model

- **The sums do assume the angle.** The issue says they assume nothing about it. `lib/exposure/exposure.cpp` has a 45° cone inside its 4.12, and says so. No harm follows, because calibration takes it up, but it is worth knowing before a second plug is written about.
- **The rule for the tube's length measures to the wrong place.** In `case/lightmeat.scad` the tube ends where the sensor board's pocket begins, so the rule's "sensor" is the face of the board. The sensor stands off the board, 6.8 mm long over a 6 mm bore, so as drawn the plug cannot seat. The trial in `docs/research/case-design.md` stacks the board, the sensor and then the tube, which is right. In either, the length should be measured from the tube's mouth to the sensitive part, and that part's depth in its package is not known.
- **The tube should be centred on the sensitive part, not on the package**: 0.45 mm apart [1] [2]. Whether either model does this was not checked.
- **The sensor's height is in doubt.** The stack in `docs/research/case-design.md` takes the sensor as 3.0 mm tall. Vishay's note draws the sensor lying on its back, looking up, and marks its height off the board as 2.35 mm; 3.0 is the width of the face that looks up [2]. Which form is on the bought sensor board was not checked here. Calipers will settle it.
- **The spec's "about EV 0" behind a 45° tube is right** by the same sum (0.06).
- **`docs/research/hardware.md` had KEKS's 30° from reviews.** KEKS's own manual says it: "30 average metering (Approximately 50mm Lens view)" [3].

## 7. Questions for the owner

1. **Which cameras is this meter mostly for?** Pinhole cameras and wide lenses favour 45°. A normal lens on 35 mm or 6×6, and the habits of a hand-held meter, favour 30°.
2. **Mostly in a shoe, or mostly in the hand?** In a shoe the camera's viewfinder does the aiming and a narrower angle is safer than it is in the hand.
3. **Does reading at night with a lens matter?** Between EV 0 and EV 1 only 45° reads. If it does not matter, the main cost of 30° goes away.
4. **May the tube stand out of the front face?** If it may, by 4 mm, a 30° plug can keep the 6 mm bore and its sharper edge. If not, it is the 3.9 mm bore.
5. **How should the angle be stated?** As the rule's number, as other makers do, or as measured with the lamp, "to one stop down"?
6. **Is calibrating again after a swap acceptable**, or should the meter one day hold a calibration for each plug?
7. **Is a sight along the top of the case wanted**, for hand-held use?
8. **Should a 20° plug be drawn anyway**, as an experiment for the bench and not something to offer? It would show how the wall behaves at its worst.

## Not checked

- **Nothing was built or measured.** No tube, no lamp, no wall. The edge, the skirt, the tilt and the light lost are all sums.
- **ISO 2720 beyond its first page and contents list.** Clause 4, on meters that read light coming off the scene, was not read, so whether the standard says anything of the angle is open. ISO's own catalogue page refused the tool.
- **How any maker measures its stated angle.** None says.
- **TTArtisan Light Meter II.** The maker's store page refused the tool three times. It is left out of the table.
- **KEKS's other meters, and other shoe meters** (Doomo, AstrHori and the like), were not read from their makers.
- **Sekonic L-208's manual** was not found at the address a search gave. The maker's product page was used.
- **The Gossen manuals.** The Lunasix 3 was read in a distributor's Japanese edition and the translation is mine. The Luna-Pro sbc was read from recognised text of a scan on a third-party archive. Gossen's own site was not searched for either.
- **Quotations marked (t)** were returned by a tool and not checked against the page by eye.
- **The depth of the VEML7700's sensitive part below the face of its package.** Not in the data sheet or the note.
- **Which form of the sensor is on the sensor board, and how tall it stands.**
- **The sensor's response curve** was read from a small plot by eye, not from figures.
- **How dull printed black PETG is, whether 0.4 mm grooves print, and whether they work.** The figures for a shiny plastic are for a smooth surface of refractive index 1.5, which a printed wall is not.
- **Whether today's case, or the trial, has room for a longer tube.** The lengths are from the rule; no model was rebuilt.
- **How accurately a hand aims a small box.** No source was found. The fist-and-span rule is from a secondary source, and others give smaller figures.
- **How much brighter a sky is than the land.** Three stops is an assumption.
- **The EVs of dusk and night scenes** are from a secondary table that cites ANSI's exposure guides, which were not read.
- **Pinhole cameras.** Two makers only. Zero Image's stated 130° does not match the sum from its own focal length.
- **Cameras whose meters read the whole frame evenly.** One maker's centre-weighted figure was read; no other camera was.
- **A lens in front of the sensor**, which is how three of the hand-held meters set their angle, was not looked into. It is a different design.

## Sources

1. Vishay, VEML7700 data sheet, rev. 1.8, 28-Nov-2024, document 84286: https://www.vishay.com/docs/84286/veml7700.pdf. Extracted text; Fig. 7 and the package drawing as pictures.
2. Vishay, application note "Designing the VEML7700 Into an Application", revision 06-Mar-2025, document 84323, pages 17 and 18: https://www.vishay.com/docs/84323/designingveml7700.pdf. Extracted text; both pages as pictures.
3. KEKS KM02, maker's manual, "Technical Data", printed page 13: https://cdn.shopify.com/s/files/1/0818/3129/7238/files/keks_km02_user_manual.pdf. The page as a picture.
4. Reveni Labs Light Meter Mk.2, maker's manual: https://www.reveni-labs.com/light-meter-mk2-user-manual (t)
5. Reveni Labs Lumo, maker's manual: https://www.reveni-labs.com/lumo-user-manual (t)
6. Reveni Labs Spot Meter Mk.1, maker's manual: https://reveni-labs.squarespace.com/spot-meter-user-manual (t)
7. Hedeco Lime Two, maker's manual V2.2, 19.11.2024, sections 4.1, 5.2 and 6: https://hedeco.de/downloads/241119_manual.pdf. Extracted text.
8. Voigtländer VC Meter II, Cosina's page: https://www.cosina.co.jp/voigtlander/en/accessories/vc-meter-ii/ (t)
9. Sekonic L-308X operating manual, December 2017, sections 4-2-2 and 9, copy on a retailer's site: https://www.adorama.com/col/productManuals/SKSK401305.pdf. Extracted text.
10. Sekonic L-208, maker's page: https://www.sekonic.com/exposure-meters/l-208 (t)
11. Sekonic L-398A, maker's page: https://sekonic.com/sekonic-l-398a-studio-deluxe-iii-analog-light-meter/ (t)
12. Sekonic L-858D-U, maker's page: https://www.sekonic.com/exposure-meters/l-858d-u (t)
13. Gossen Digisix 2 and Digiflash 2, maker's operating instructions, "Technical data": https://www.gossen-photo.de/wp-content/uploads/DL/FOTO/Anleitung/GA_Digisix2_Digiflash2.pdf. Extracted text.
14. Gossen Luna-Pro sbc, maker's instruction manual, sections II.h, III.g and IV and the specifications, a scan on a third-party archive: https://mail.butkus.org/chinon/flashes_meters/luna-pro_sbc/Luna-pro_sbc.pdf. Text recognised from the scan.
15. Gossen Lunasix 3, instruction manual in a distributor's Japanese edition, pages 11 and 24: https://kenko-pi.co.jp/horseman/manual/GOSSEN/LUNASIX3_manual.pdf. Extracted text; page 11 as a picture.
16. ISO 2720:1974, preview of the first pages on ANSI's store: https://webstore.ansi.org/preview-pages/ISO/preview_ISO+2720-1974.pdf. Page 1 as a picture; the contents list as text. ISO's catalogue entry, not read: https://www.iso.org/standard/7690.html
17. Nikon, FM3A, specification table: https://imaging.nikon.com/imaging/information/chronicle/history-fm3a/ (t)
18. Zero Image, Zero 2000, maker's page: https://zeroimage.com/web2003/ProductPage/zero2000/Zero2000_2003.htm (t)
19. Harman Titan 4×5 pinhole camera, maker's page: https://www.harmantechnology.com/harman-titan-4x5-pinhole-camera (t)
20. Sloan Digital Sky Survey Telescope Technical Note 19980215, "Sloan Digital Sky Survey 2.5-m telescope: light baffles", section 1: https://newapo.apo.nmsu.edu/mainpage/sdss/sdsseng25mlightbafflesaddendum/ (t)
21. timeanddate.com, "Measuring the sky by hand", a secondary source: https://www.timeanddate.com/astronomy/measuring-the-sky-by-hand.html (t)
22. Wikipedia, "Exposure value", table 2, a secondary source citing ANSI PH2.7-1973 and PH2.7-1986: https://en.wikipedia.org/wiki/Exposure_value (t)
