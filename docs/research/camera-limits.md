# Camera limits research: what a stored camera should know about its shutter and lens

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-16 for issue #16, to answer one question: when the meter gives a result the camera cannot set, such as 1/8000 on a shutter that stops at 1/500, what should it show, and what should a stored camera know about its own limits. It is research only. Nothing here changes the firmware, [`docs/spec-v1.md`](../spec-v1.md) or an ADR. Terms follow [`GLOSSARY.md`](../../GLOSSARY.md).

How the sources were checked: every document cited was opened on 2026-12-16. Scanned manuals were read from a rendered image of the page; where a figure came from extracted text only, the entry says so. What a maker says and what users say are kept apart and marked. Sums that are mine are marked as such. The proposed screens were drawn with the meter's own drawing code (`lib/display/display.cpp`) in a scratch program, the same check `test/test_display` makes, and "fits" below means that check passed.

## Headline

**Give each camera one new value, its fastest speed, and let the rule the meter already has do the rest.** The result stops at the camera's fastest speed and the leftover says by how many thirds of a stop it is out. In the starting case the screen shows `1/500` with `-4.0` beside it. The four stops are what the photographer has to lose, by stopping down or by a filter, and turning the set value or the compensation until the leftover goes away finds either answer.

- **Fastest speed is the limit that matters.** Large format shutters stop at 1/500, 1/400 or 1/125 depending on their size [1], and medium format leaf shutters at 1/400 or 1/500 [2][3]. A pinhole camera has no speeds at all.
- **The same value serves a pinhole camera.** Set to 1 s, it means "nothing shorter can be timed", and a short result shows as `1s` with a leftover, not as 1/4.
- **Slowest speed does not matter.** Every shutter found has B or T, and almost every one's slowest marked speed is 1 s [1][2], which is where the meter already changes to exact times.
- **Aperture limits are real but can wait.** They help only a camera with its time set, and they cost two values and two settings where the fastest speed costs one.
- **Each camera's own list of speeds is not worth its cost.** The old speeds differ from the modern ones by about a third of a stop (my sum), and a list cannot be entered with a knob.
- **Among the other meters read, only KEKS stores limits; two phone apps do too [15][16].** KEKS keeps a fastest and slowest speed for three cameras and a widest and smallest aperture for three lenses [8][9]. Sekonic and Hedeco warn only at the meter's own ends [10][13][14]. Reveni says to round to the nearest speed the camera has [12]. No maker's manual read says what its meter shows at a limit the user has set.

## 1. The limits that matter

### Fastest speed

| Shutter or camera | Speeds, as its maker gives them | Source |
|---|---|---|
| Copal 0 (large format) | B, T, 1 to 1/500 s | Rodenstock [1] |
| Copal 1 | B, T, 1 to 1/400 s | Rodenstock [1] |
| Copal 3 | B, T, 1 to 1/125 s | Rodenstock [1] |
| Synchro-Compur 0 | B, 1 to 1/500 s | Rodenstock [1] |
| Compur 1 | T, 1 to 1/500 s | Rodenstock [1] |
| Compur 3 | T, 1 to 1/200 s | Rodenstock [1] |
| Prontor professional 01, 1 and 3 | B, 1 to 1/125 s | Rodenstock [1] |
| Mamiya RB67 Pro-SD, Seiko #1 shutter in the lens | "1 to 1/400 second and T (Time)" | Mamiya [2] |
| Mamiya 7II, leaf shutter in the lens | B, 4 to 1/500 s | Mamiya [3] |
| Graflex Graphex (X) shutter | B and T; top speed 1/400 ("Extra effort is required to overcome the booster spring at 1/400") | Graflex [4] |
| Pacemaker Speed Graphic, focal plane shutter | 1/30, 1/50, 1/125, 1/250, 1/500, 1/1000 only | Graflex [4] |

What this shows:

- **No large format or medium format leaf shutter here goes past 1/500.** The meter's scale runs four stops further, to 1/8000, so on these cameras the top four markings can never be set.
- **In large format the limit belongs to the lens, not the camera.** Rodenstock's own table puts the same Sironar-N design in a Copal 0 at 150 mm, a Copal 1 at 210 mm and a Copal 3 at 300 mm [1]. One photographer's three lenses stop at 1/500, 1/400 and 1/125. This is a question for the owner (section 6).
- **How often the starting case happens.** At f/5.6 and ISO 400, 1/8000 is about EV 16 at ISO 100 (my sum), which is full sun. Stopped down to f/22 the same light asks for 1/500. So the limit bites when a fast film is used with the lens well open, and on a Copal 3 two stops sooner. **Users say** (forum threads seen only as search summaries; the sites refused to be read, see "Not checked") that 1/125 is rarely a limit in large format and that a 2 or 3 stop filter is the usual cure when it is.

### Slowest marked speed, B and T

- **Every shutter in the table has B, T or both** [1][2][3][4]. A time longer than the slowest marking can always be given.
- **The slowest marked speed is 1 s on almost all of them** [1][2]. The meter already gives every time over 1 s exactly, "timed by hand" in the words of `lib/exposure/scales.h`. So the meter's fixed change at 1 s is the right one for these shutters, and a stored slowest speed would change nothing.
- **The exceptions are few.** The Mamiya 7II times down to 4 s [3]; Rodenstock lists electronic shutters to 32 s and 15 min [1]. On those a result of "2.4s" is hand-timed where the shutter could have given 2 s. The Speed Graphic's focal plane shutter has nothing slower than 1/30: "If shutter speeds slower than 1/30 of a second are required, use the front shutter" [4].
- **Rare enough to leave out.**

### A lens's range of apertures

| Lens | Apertures, as its maker gives them | Source |
|---|---|---|
| Rodenstock Sironar-N 150 mm f/5.6 in Copal 0 | f/5.6 to f/64 | Rodenstock [1] |
| The same lens in Compur 0 | f/5.6 to f/45 | Rodenstock [1] |
| Sironar-N 300 mm f/5.6 in Copal 3 | f/5.6 to f/64 | Rodenstock [1] |
| Sironar-N 210 mm f/5.6 in Copal 1 | f/5.6 to f/64 | Rodenstock [1] |
| Mamiya KL 127 mm f/3.5 L (RB67) | "f/3.5 to 32 (with click-stops for aperture settings)" | Mamiya [2] |
| HARMAN TiTAN pinhole, 72 mm cone | f/206 only (f/250 and f/288 with the longer cones) | HARMAN [5] |
| Zero Image Zero 2000 pinhole | f/138 only (f/45 with a zone plate) | Zero Image [6] |

- **It matters only when the time is set.** The meter then gives an aperture from f/1 to f/1024. The large format lenses above open no wider than f/5.6 and close no further than f/45 or f/64, so five stops at the wide end and eight or more at the small end of the meter's scale cannot be set.
- **It is the same problem as the starting case, turned round.** With 1/60 set and a result of f/2, a lens that opens to f/5.6 is three stops short.
- **Intermediate apertures are not a problem.** "As there are no aperture click stops, any desired intermediate f-stop values can be readily set" on a Copal; a Compur has click stops at halves or thirds [1]. The meter's thirds suit both.
- **Real, but second.** A pinhole camera always has its aperture set, and the issue's own starting case has the aperture set. Whether this project's users set the time often is the owner's to say.

### Shutters with other speeds, or with speeds missing

- **The old scale exists.** Hedeco's manual: "By default shutter times are on the standard 1/60 based scale. For some older cameras stops based in the 1/50 scale (...1/25, 1/50, 1/100..) settings marked 'BASE 1/50' are also available" [10]. Sekonic's L-858D adds 1/200 and 1/400 to its list of speeds [14].
- **Top speeds off the modern scale are common, not old:** 1/400 on the Copal 1, the Seiko #1 and the Graphex, 1/200 on the Compur 3 [1][2][4].
- **The difference is about a third of a stop (my sum).** 1/25 against 1/30 and 1/50 against 1/60 are 0.26 stop; 1/100 against 1/125, 1/200 against 1/250 and 1/400 against 1/500 are 0.32 stop. Each old marking is the longer time, so it gives that much more exposure. A third of a stop is the smallest step the meter shows.
- **Speeds missing:** the Speed Graphic's focal plane shutter has six speeds with nothing between 1/50 and 1/125 or below 1/30 [4].
- **Could not verify:** a maker's own full list of an old leaf shutter's speeds. The manuals opened name only the fragments above. Nor a maker's figure for how far a mechanical shutter's real speeds may stray from its markings, which would say whether a third of a stop is inside that anyway.
- **Rare enough, and small enough, to leave out** (section 4, options D and F).

### A pinhole camera: the shortest time that can be timed by hand

- **There is no shutter to set.** HARMAN: "remove the pinhole cover from the camera, and immediately start to time the calculated exposure. As soon as the required exposure time has been reached – replace the pinhole cover" [5]. The Zero 2000 has "a simple shutter", worked by hand or, with the maker's fitting, by a cable release [6].
- **In sun the times are about a second.** Zero Image, answering a customer who had just received a camera: "If your slide film is ASA 100, use 1-2 seconds in bright sunlight, 6-10 seconds in shade" [7].
- **With fast film they fall well under a second (my sum).** By the sunny 16 rule as Reveni's manual states it (f/16 at one over the ISO [12]), f/138 needs 0.74 s at ISO 100 and 0.19 s at ISO 400; f/206 needs 1.7 s and 0.41 s.
- **Short times are a known trouble.** A customer wrote to Zero Image that with a zone plate "many times my fingers are not quick enough opening and closing". The maker's answers: open the shutter and uncover the hole with a finger or a hat "as fast as you can"; "try slower speed film"; or fit the cable release, "a great way for you to deal with fast exposure times" [7]. That is one user's report and a maker's advice, on the maker's page.
- **No maker gives a shortest time in seconds.** Could not verify one. Users' figures were seen only in search summaries of forum threads that could not be opened.
- **What the meter does today:** for 0.19 s it shows `1/4` with `-0.3`, a shutter speed on a camera with no shutter. ADR 0002 lists this as a consequence it accepted.

## 2. What other meters and apps do

| Meter or app | When a result cannot be set | Source |
|---|---|---|
| KEKS KM02 | Stores limits. "The maximum/minimum aperture and shutter speed value can be set according to the needs of the user's individual cameras and lenses. This, in turn, can prevent unnecessary readings from being displayed." Three cameras and three lenses, kept apart. What the screen shows at a limit: **could not verify**, the manual does not say | KEKS [8][9] |
| Hedeco Lime Two | Warns at the meter's own ends only: "If either the range of the sensor or the range of the calculated parameters is reached or exceeded, 'range' will blink on the main display." No limits for a camera. Has the "BASE 1/50" scale | Hedeco [10] |
| Hedeco Spot One | The same, with "RANGE!" | Hedeco [11] |
| Reveni Labs Light Meter (both versions), Spot Meter, Lumo | Nothing. "This method often may reach a shutter speed which the camera may not offer. In this case, rounding to the nearest shutter speed is sufficient." Nothing in the manuals on a result past the end of a scale | Reveni [12] |
| Sekonic L-308X | Replaces the value at the meter's own ends: "E.o" or "E.u" steady when the value is outside what can be displayed, blinking when the light is outside what can be measured. The manual says what to do: "Press UP Button to select a faster shutter speed setting", or lower the ISO. No limits for a camera | Sekonic [13] |
| Sekonic L-858D | The same with the words "Over" and "Under", steady or blinking, and the same advice | Sekonic [14] |
| Mamiya 7II (a camera's own meter, fastest speed 1/500) | A blinking light and an instruction in the manual: "it indicates overexposure. Rotate the aperture ring to stop down to a smaller f/stop until an LED indicates proper exposure" | Mamiya [3] |
| Lghtmtr (app) | Stores limits: "You can easily add camera profiles to the app to limit the possible values to what's most relevant to your camera and lens combination" | maker's listing [15] |
| Light Meter Ultra (app) | Stores limits, with cameras and lenses kept apart: "Customizable ISO, Shutter Speed and Aperture ranges", "Custom Camera Profiles", "Detachable Lens Profiles" | maker's listing [16] |
| Lightme (app) | Shows many pairs at once, "like a - stretched out - old needle and wheel lightmeter", so the user picks a pair the camera has. For pinhole cameras it gives "precise exposure times for user defined apertures" | maker's listing [17] |
| Pinhole Assist (app) | The camera is its aperture, entered or picked from a list of pinhole cameras. It has a timer for the exposure. Nothing on limits | maker's listing [18] |

What the makers' choices come to:

- **A warning in place of the value** (Sekonic, Hedeco): the photographer learns that the result is out, not by how much.
- **A stop at a stored limit** (KEKS, Lghtmtr, Light Meter Ultra): the values offered end where the camera's do. None of the three documents says what is shown when the light asks for more.
- **Advice in the manual, not on the screen** (Sekonic, Mamiya): change the other setting until the warning stops.
- **Nothing** (Reveni).
- **No meter read here shows by how many stops a result is out.** The leftover already does, so this meter starts ahead.
- **The KEKS choices are short lists** [9]: fastest speed from 1/8000 to 1/125, slowest from 1/60 to 30 s, widest aperture from f/1 to f/8, smallest from f/16 to f/128.

**Users say** (one review and one reader's comment, both opened [19]): the reviewer set the KM02's limits to match a camera, then wrote "I find myself wondering if I would actually use these properly. I suspect the answer is no ... I manage perfectly well without these options at all." A reader who uses it with one camera wrote that "having the aperture and shutter ranges limited to those on the camera (and in steps to match the camera) has already made the device more pleasant to use."

## 3. Where the meter stands

- **The rule exists.** `nearestShutterSpeed` and `nearestAperture` in `lib/exposure/scales.cpp` hold a result within the scale and return the leftover in thirds of a stop. A fastest speed for a camera is the same holding with a nearer end.
- **A leftover of a whole stop or more can only mean the result is off an end.** On the scale a time's leftover is at most two thirds and an aperture's at most one third, because the result is the nearest marking (read from `nearestStep`). So `-4.0` needs no extra mark to say that a limit was reached.
- **The sign.** A negative leftover means the marking gives too much exposure. `-4.0` beside `1/500` is four stops to lose.
- **The room on the screen.** The longest result with a leftover that the tests check is `1/8000` with `-12.7`. A leftover stays at five characters at most however far out the result is (my sum: under 100 stops in every case the scales allow).
- **The stored block** is 196 bytes: a layout number, five small values, four cameras of 32 bytes, four custom films, two more values and a check (measured by compiling `lib/meter/saved.h`). Each stored camera has 3 unused bytes after its film's name. Any new stored value changes the layout number, and every meter then starts as new.
- **No meter has been built yet.** The README says the firmware has not run on real parts, so a change of layout costs nothing today. It will cost every owner their settings once meters exist.

## 4. The options

Each screen is the starting case: camera 1, HP5+ at ISO 400, f/5.6 set, a result of 1/8000, a shutter that stops at 1/500. The sketches follow the spec's. On the result's line the leftover is the upper small piece at the right and the reciprocity mark's place is under it.

### A. Nothing new

```
1 HP5+              400
f/5.6
1/8000
```

- **Screen:** as today. Fits.
- **Cost:** none.
- **What the photographer does:** knows the shutter stops at 1/500, counts four stops, decides.
- **A pinhole camera** still gets `1/4`.
- **ADR 0002:** fits.

### B. A fastest speed for each camera (recommended)

```
1 HP5+              400
f/5.6
1/500              -4.0
```

- **Screen:** fits. So does the worst case tried: camera 4, Fomapan 400, ISO 6400, `f/1024`, `+19.7`, `1/8000`, `-28.0` and the reciprocity mark together.
- **What the photographer does:** reads four stops to lose. Turning the set value to f/22, or the compensation to +4.0 for a filter, brings the leftover to nothing, because a change of setting recalculates the result at once. This is what Mamiya's manual tells its user to do: turn until the warning stops [3].
- **A pinhole camera** has its fastest speed set to 1 s. For 0.19 s the screen shows `1s` with `-2.3`: a time that can be given, and the news that it is two stops too long. Fits.
- **A camera with its time set:** the knob stops at the camera's fastest speed, so a time the shutter has not got cannot be set. If the fastest speed is later made slower than the set time, the set time moves to it, as a stored value off its scale already does.
- **The value:** one of the meter's own shutter markings, 1/8000 to 1 s. A new meter has 1/8000, which is today's behaviour exactly, so the setting can be ignored by anyone who does not want it.
- **Entered with the knob:** one new item in the settings, turned along the 14 markings and stopping at the ends. 1/500 is four clicks from new; 1 s is thirteen.
- **In the settings:** small name `Fastest`, value in the medium size, such as `1/500`. Fits, as does `Fastest speed` with `1/8000`. It belongs with `Set` and `Film`, the two items that are the camera's own. Where exactly is for #15.
- **Stored block:** one value for each camera. Kept as seconds like the set time, the block grows from 196 to 212 bytes. Kept as its marking in two of the unused bytes after the film's name, it does not grow. Either way the layout number changes and every meter starts as new.
- **Code:** a few lines in each of five places (the scales, the sums, the settings, the settings' text, the stored block) and their tests. The main screen's drawing does not change.
- **ADR 0002:** fits. Every camera has the same new value and the same screen; a pinhole camera is still a camera, now one whose fastest speed is 1 s. It softens one consequence the ADR accepted, "A short time on a pinhole camera is given as a shutter speed with a leftover", and that sentence would want a second half when this is built.
- **Spec:** "Per-camera shutter or aperture scales" stays out of scope as worded. This is a limit on the one scale, not a scale of the camera's own.
- **The catch:** 1/400 and 1/200 are not markings. A Copal 1's owner picks 1/500 and reads it as 1/400, a third of a stop more exposure (my sum), or picks 1/250.

### C. Say what to do about it

```
1 HP5+              400
f/5.6
1/500              -4.0
                   f/22
```

- **Screen:** the aperture that works at the limit, small, in the reciprocity mark's place. Fits, and so does `f/1024` beside `1/8000`. `or f/1024` does not fit beside `1/500`. In the middle line's right-hand place `or f/1024` fits, but that place is the compensation's.
- **The trouble is the place, not the width.** The spec gives every piece one size and one place. The reciprocity mark's place is taken whenever the time is corrected, and with a fastest speed of 1 s and a film whose threshold is 1/2 s both would want it at once. A new place does not exist: the result's line has room for two small rows at its right and both are spoken for.
- **For a filter** there is nothing to add. The leftover is the number of stops of filter, and the compensation is where a filter goes.
- **What it buys:** the photographer reads f/22 instead of turning the knob twelve clicks to find it. With B in place the knob already finds it, with the result confirming each step.
- **Cost:** a new piece of text or a shared place, its sums, its tests of fit, and a change to the spec's rule about places. Middling.
- **Stored block:** nothing beyond B.
- **ADR 0002:** fits.
- **No other meter read here does this on its screen.** Sekonic and Mamiya put the advice in the manual [3][13][14].

### D. Each camera's own list of speeds

```
1 HP5+              400
f/5.6
1/400              -4.3
```

- **Screen:** fits; the result's text is no wider.
- **Entered with the knob:** this is the cost. A list of up to fourteen speeds for each of four cameras, each marking switched in or out, needs a kind of settings item the meter has not got. ADR 0001 turned down a table for a custom film for this very reason: numbers by the dozen are not practical with a knob and a small screen.
- **Stored block:** small if the list may only leave out the meter's own markings (fourteen yes-or-no values fit the two unused bytes). Larger, and a second table in the firmware, if it must hold 1/25, 1/50 and 1/100.
- **Other costs:** the leftover stops meaning what section 3 says. With 1/60 missing, `1/125 +1.0` would be an ordinary result, not a limit. The set time's knob would step differently on every camera.
- **What it buys:** about a third of a stop on old shutters, and exactness on a Speed Graphic's focal plane shutter.
- **ADR 0002:** reopens it in spirit. The ADR's cameras differ only in their values; here they would differ in their scales, with a new way to enter them and extra settings, which are the costs the ADR was written to avoid. It is also exactly what the spec's out-of-scope line names. The evidence does not make that worth it.

### E. Aperture limits, when the time is set

Time set to 1/60, a result of f/2, a lens that opens to f/5.6:

```
1 HP5+              400
1/60
f/5.6              +3.0
```

- **Screen:** fits, as does `f/1024` with `-28.0`.
- **The value:** a widest and a smallest aperture for each camera, on the meter's one aperture scale. A new meter has f/1 and f/1024.
- **Entered with the knob:** two more settings items, `Widest` and `Smallest`. Both fit. From new, f/5.6 is 15 clicks and f/64 is 24.
- **A second use:** with the aperture set, the knob would stop at the same two ends. A pinhole camera with both at f/203 could not have its aperture changed by accident on the main screen, which is the other consequence ADR 0002 accepted.
- **Stored block:** two more values for each camera: 8 bytes a camera as numbers like the others, or 2 bytes as places on the scale.
- **ADR 0002:** fits, for the same reason as B: limits on the one scale. It would give back most of what the turned-down "two kinds" option offered, without a second kind.
- **The catch:** in large format the lens is not the camera (section 6).

### F. A choice of two scales (found in Hedeco's manual)

- **What it is:** one yes-or-no value for each camera, modern speeds or old ones, as Hedeco's "BASE 1/50" [10]. The cheap form of D.
- **Screen:** `1/50` where `1/60` would be. Fits.
- **Cost:** one settings item, one stored byte, a second table of markings, and results that differ by a third of a stop.
- **ADR 0002:** bends it. It is one more setting and one more table, not a second kind, but it is the first value that changes a camera's scale.
- **Not worth it now:** the gain is a third of a stop, which the leftover already shows.

## 5. Recommendation

**First: option B, a fastest speed for each camera.**

- It answers the starting case with the rule the meter has: `1/500` and `-4.0`.
- It is the smallest change that does: one value, one settings item, no new text on the main screen.
- It is the limit every large format and medium format leaf shutter has, and the one a pinhole camera needs.
- It fits ADR 0002 and leaves the spec's out-of-scope line standing.
- It should be built before the first meter is, while a change of layout is free.
- The spec should say in words what section 3 found: a leftover of a whole stop or more means the result is off the end of the camera's scale, and it is the number of stops to lose or to find.

**Later, if the owner wants them:**

- **Option E, aperture limits**, once #15 has settled how the settings are laid out, since it adds two items to a list that is clicked through one at a time.
- **1/400 and 1/200 as fastest speeds**, if owners of Copal 1 and Compur 3 shutters ask. The result at the limit would show the limit's own marking.

**Leave out:**

- **A slowest speed.** B and T cover it, and 1 s is already where the meter changes over.
- **Option C, advice on the screen.** It has no place of its own, and the knob gives the same answer.
- **Options D and F, a camera's own speeds.** A third of a stop does not pay for a list entered with a knob, or for reopening ADR 0002.

## 6. Questions only the owner can answer

1. **Is a stored camera a body, or a body with one lens?** In large format the shutter and the apertures belong to the lens. With four cameras stored, a view camera with three lenses either takes three of them or has its fastest speed set to suit the lens in use. KEKS and Light Meter Ultra keep lenses apart from cameras [9][16]. This decides whether aperture limits are worth having at all.
2. **Is the fastest speed changed only in the settings, or on the main screen too?** If a camera stands for several lenses it is changed often.
3. **Is 1 s the right floor for a pinhole camera,** or should the fastest speed run on to 2 s or 4 s for those who will not time less by hand?
4. **Should 1/400 and 1/200 be offered as fastest speeds from the start,** or is 1/500 read as 1/400 close enough?
5. **How often is the time the set value** on your own cameras? Aperture limits help nobody else.
6. **If aperture limits are likely, should the stored block make room for them now,** in the same change of layout, so that owners of the first meters do not lose their settings a second time?
7. **Does a result held at a limit need a mark of its own,** or is a leftover of a stop or more enough? The research found no need; trying it on the meter would say.

## Notes for the other research

For #15 (controls and screen):

- **What other meters show is in section 2.** In short: a word in place of the value (Sekonic "E.o", "E.u", "Over", "Under"; Hedeco a blinking "range"), or nothing (Reveni), or a stored limit whose screen no manual describes (KEKS).
- **Sekonic separates two cases by blinking:** steady when another setting would bring the value back, blinking when the light itself cannot be read [13][14]. This meter has the same two cases already and words them apart: a leftover at the end of a scale, and "too dark".
- **Reveni's newer meter draws the leftover as a picture:** a dot above or below a line, "proportional to the amount of over-exposure, up to 1/2 of a stop" [12]. This meter's number says more.
- **KEKS enters a limit by picking from a short list** with up and down buttons, one item for each limit, under an item for each camera or lens [9]. The same shape fits the knob: one settings item, turned.
- **The settings grow.** Today a built-in film's camera has four items and a custom film's seven. Option B makes that five and eight; option E seven and ten. Each is reached by clicking through the ones before it.
- **Which items are the camera's and which the meter's** is not shown in the settings today. `Set` and `Film` change with the camera; `Sleep` and `Calibrate` do not. A fastest speed is the camera's.
- **The signs may trip people.** A leftover of `-4.0` is cured by a compensation of `+4.0`. Both follow the glossary, and they are opposite.
- **`controls-and-screen.md` asks whether a lock on a pinhole camera's aperture can wait for an aperture range.** Option E is that range: with the widest and smallest set to the same marking, the knob cannot move the aperture. It is recommended for later, not first, so a lock wanted sooner would have to be its own setting.
- **The names tried and found to fit:** `Fastest`, `Fastest speed`, `Widest`, `Smallest`, `Widest aperture`, with values up to `1/8000` and `f/1024`.

For #20 (add-ons on the spare pins):

- **No limit needs a pin.**
- **`addons.md` asks for a camera's longest timed speed, to decide when a countdown is offered.** This research recommends not storing one: it is 1 s on almost every shutter found [1][2], and the meter already treats every result over 1 s as timed by hand. The countdown can use that same line.
- **A fastest speed of 1 s marks a camera whose every exposure is timed by hand,** which is the camera a sounder serves most.
- **Short hand-timed exposures are where pinhole users struggle** [7]. A sounder that counts one or two seconds aloud would help there as much as at the end of a long one.
- **`addons.md` turned down opening a shutter from the meter.** Had it not, a pinhole camera's fastest speed would depend on the add-on. As it stands, nothing in #20 changes what a camera stores.

## Not checked

- **What the KEKS KM02 shows when the light asks for more than a stored limit.** The manual does not say and no meter was to hand.
- **What the apps show at their limits.** Only their makers' listings were read; none was run.
- **Users' reports from forums.** Four threads on photrio.com and largeformatphotography.info, on the Copal 3's top speed, a 1/400 limit and the shortest pinhole exposure, refused to be opened. What section 1 says of them comes from search summaries and is not verified. Their addresses are under Sources.
- **A maker's full list of an old leaf shutter's speeds,** and a maker's figure for the tolerance of a mechanical shutter.
- **A maker's figure for the shortest exposure that can be timed by hand.**
- **Hasselblad and Pentax 67.** Their manuals were opened but the pages read do not state the range of speeds, so neither is in the tables.
- **Packard and other shutters with no timed speeds.** No maker's document was found.
- **Toy cameras with one speed and two apertures.** Not looked at.
- **Where the documents were read.** The camera manuals are scans of the makers' own booklets held by a manuals archive, not the makers' sites. The Rodenstock brochure is a scan held by a camera dealer's reference library. It is undated, and Rodenstock's own copy was not opened. Its table of apertures carries no lens name on its own page; it was matched to the Sironar-N by the focal lengths listed in the section before it. The two Sekonic manuals and the HARMAN sheet are the makers' PDFs held by retailers. The Zero Image pages were read at the address a search gave; the maker's own domain could not be opened to confirm it is theirs.
- **Text extraction only:** the Mamiya 7II's specification line (B, 4 to 1/500 s). Its page 21, and every Rodenstock, RB67, Graflex and KEKS figure, were read from the rendered page.
- **Nothing was tried on a meter.** The screens were drawn by the meter's drawing code on a computer.

## Sources

1. Optische Werke G. Rodenstock, "Camera Lenses, Large Film Format" (brochure, undated), shutters table on p. 23 and the technical data table on p. 17, after the Sironar-N section: https://www.pacificrimcamera.com/rl/00817/00817.pdf
2. Mamiya, "RB67 Pro-SD Instructions", section 3, Specifications: https://www.cameramanuals.org/mamiya_pdf/mamiya_rb67_pro_sd.pdf
3. Mamiya, "Mamiya 7II Instructions", p. 21 and Specifications: https://www.cameramanuals.org/mamiya_pdf/mamiya_7ii.pdf
4. Graflex, "Pacemaker Crown and Speed Graphic, instruction and reference manual", pp. 10 and 15: https://www.cameramanuals.org/prof_pdf/graphic_pacemaster_speed_crown.pdf
5. HARMAN technology Limited, "ILFORD Pinhole Photography Kit, User Information", Nov 2011: https://www.freestylephoto.com/pdf/product_pdfs/harman/HarmanPinholeInstructions.pdf
6. Zero Image, Zero 2000 product page: https://id3494.securedata.net/zeroimage/Pinhole_Camera_2000_2015.html
7. Zero Image, questions and answers (letters dated 2000, with the maker's replies): https://id3494.securedata.net/zeroimage/Pinhole_Camera_QA_2015.html
8. KEKS, KM02 Light Meter product page: https://www.kekscameras.com/products/km02-light-meter
9. KEKS, "KM02 Instructions Manual", pp. 3 to 6, 9 and 12, linked from [8]: https://cdn.shopify.com/s/files/1/0818/3129/7238/files/keks_km02_user_manual.pdf
10. Hedeco, "Lime Two User Manual", V2.2, 19.11.2024, sections 1.5, 2.3 and 6: https://www.hedeco.de/downloads/241119_manual.pdf
11. Hedeco, Spot One manual, V1.1: https://www.hedeco.de/downloads/260506_SP1_V1_1.pdf
12. Reveni Labs user manuals: https://www.reveni-labs.com/light-meter-mk2-user-manual (the line and dot display, the sunny 16 rule), https://www.reveni-labs.com/light-meter-user-manual, https://www.reveni-labs.com/spot-meter-mk3-user-manual and https://www.reveni-labs.com/lumo-user-manual
13. Sekonic, "L-308X Operating Manual", section 5-5 and Specifications: https://www.adorama.com/col/productManuals/SKSK401305.pdf
14. Sekonic, "Speedmaster L-858D Operating Manual", section 5-5: https://www.adorama.com/col/productManuals/SK401858GX.pdf
15. Lghtmtr, App Store listing: https://apps.apple.com/us/app/lghtmtr/id956251190
16. Light Meter Ultra, App Store listing: https://apps.apple.com/us/app/light-meter-ultra/id1558108173
17. Lightme, App Store listing: https://apps.apple.com/us/app/lightme-lightmeter/id1509033790
18. Pinhole Assist, App Store listing: https://apps.apple.com/us/app/pinhole-assist/id466757473
19. A user's review of the KEKS KM02, with readers' comments, 2022: https://www.35mmc.com/12/09/2022/keks-km02-shoe-mount-light-meter-review/

Found but not opened (the sites refused; see "Not checked"):

- https://www.photrio.com/forum/threads/copal-3-highest-shutter-speed-inquiry.170266
- https://www.largeformatphotography.info/forum/archive/index.php/t-157906.html
- https://www.photrio.com/forum/threads/max-of-1-400-limiting.9588
- https://www.photrio.com/forum/threads/fastest-possible-shutter-speeds-for-pinhole.37891
