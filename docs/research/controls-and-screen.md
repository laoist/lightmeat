# Controls and screen research: how to make the meter easy to use

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-16 for issue #15. It answers one question: what arrangement of controls and screen would make the meter natural to use, with nothing about today's controls treated as fixed. It is research only. Nothing in the firmware, the simulator's page or the case was changed.

How it was checked:

- **Other meters and apps.** Every source was opened on 2026-12-16. Makers' manuals read directly, as text or from the rendered page: KEKS KM02 (rendered pages; the PDF has no text), Hedeco Lime Two, Sekonic L-308X and Gossen Digisix 2 (text extraction), and the ESP32-S3 datasheet. The Lightme listing and the TTArtisan store page were read from the page's own text. Everything else was read through a tool that fetches a page and answers questions about it: the Reveni Labs manuals, the reviews, the Pinhole Assist and PinholeMeter listings, the Seeed and Espressif pages. Words in quotation marks from those are as the tool returned them and were not checked against the page by eye.
- **This meter.** Steps were counted from `lib/meter/meter.cpp`, `lib/meter/screen.cpp`, `lib/meter/run.cpp` and `docs/spec-v1.md`. The simulator could not be built on the machine used, so nothing here was tried by hand.
- **What makers say and what reviewers say** are kept apart and marked.

In this file another product's own word for its own part is in quotation marks: "menu", "wheel", "dial", "aperture priority".

## Headline

The knob is the right main control and should stay: the meters that use up and down buttons are the ones reviewers call slow. What is wrong today is the rules around it, and most of that is fixed in firmware alone. The recommendation is today's parts plus one small button that opens and leaves the settings, with the settings turned into a list. It costs one switch, one pin (D7, which leaves D9 and D10 alone), one hole in the case, and a rewrite of the settings.

## 1. What other meters do

| Meter | Kind | Controls | Screen | Reach | Source |
|---|---|---|---|---|---|
| KEKS KM02 | shoe | 5 buttons: one on the back turns it on, takes a reading and confirms; switch between "aperture priority" and "shutter priority"; "menu"; up; down | 0.91" OLED: which value is set, aperture, time, ISO, battery, a mark when compensation is on. A second layout adds lux and EV | f/1 to f/128, 30 s to 1/8000, ISO 6 to 102400, compensation ±3 | [1] |
| Reveni Labs Light Meter Mk.2 | shoe | 4 buttons: "Power/Sample", "Menu", "Left", "Right" | OLED, two lines: aperture above time, an arrow at the value the user sets, a line and dot showing over or under | f/0.7 to f/1024, 1 h to 1/8000, ISO 1 to 12800, compensation ±2 | [2] |
| Reveni Labs Spot Meter Mk.1 | handheld | the same 4 buttons | time above aperture, arrow at the value the user sets | f/0.7 to f/1024, 1 h to 1/8000, compensation ±3 | [3] |
| Reveni Labs Lumo | handheld | 4 buttons, "Up", "Down", "Left", "Right", each with a short and a long press; a double press of "Down" swaps which value is set | time on the second line, aperture on the third, an arrow at the value the user sets | f/0.7 to f/1024, 1 h to 1/8000, compensation ±3 with an "extended range to +20 stops", ND set separately by optical density | [4] |
| Hedeco Lime Two | shoe | one "wheel", one button | set value, compensation, result, a bar graph of compensation | f/0.7 to f/1024, 1/8000 to 8 h 20 min, ISO 0.5 to 12800, compensation ±9 | [5] [6] |
| TTArtisan Light Meter II | shoe | two "dials" with printed scales, one for time and one for aperture, and a button | none: indicator lights for over, under and correct | f/1 to f/22, 1 s to 1/2000, ISO 25 to 6400 | [7] |
| Sekonic L-308X | handheld | 6 buttons: POWER, MODE, ISO, UP, DOWN, MEASURING | LCD: which value is set, ISO, the set value, the result with tenths of a stop, battery | f/0.5 to f/90, 60 s to 1/8000, ISO 3 to 8000 | [8] |
| Gossen Digisix 2 | handheld, 75 × 50 × 23 mm | 2 buttons and a calculator ring turned by hand | LCD shows the EV; the user turns the ring to that EV and reads every aperture and time pair off it | f/1 to f/32, 1/2000 to 4 min, ISO 6 to 3200, correction ±3 | [9] [10] |
| compact-hotshoe-lightmeter (open project) | shoe | one rotary control, a MODE button, an ISO button | "A" or "S" at the upper right, and the result | f/1.4 to f/48, 30 s to 1/8000, ISO 12 to 3200 | [11] |
| Pinhole Assist | phone app | touch | camera name, film name, filters, metered time and corrected time, an EV correction | 119 to 122 films, 60+ reciprocity curves, 170+ to 300+ pinhole cameras (the listing gives several counts) | [12] |
| Lightme | phone app | touch, laid out for one thumb | several aperture and time pairs at once, like a stretched calculator ring | 70+ films in a searchable list with favourites; reciprocity for 25+; a pinhole part for apertures the user enters | [13] |
| PinholeMeter | phone app | touch | preview, exposure time, countdown | the user enters f-number and ISO; no reciprocity | [14] |

Photos and pictures of the screens are in the sources: the KEKS manual's pages 8 to 10, the maker's pages for KEKS and TTArtisan, and the app listings.

### What the makers' manuals show

- **The main control always changes the set value.** On the Sekonic, Reveni, KEKS and Hedeco meters, UP and DOWN, "Left" and "Right", or the "wheel" change the set value whenever the main readout is showing. Nothing has to be selected first. [1] [2] [5] [8]
- **Everything else is behind a button of its own.** Reveni has "Menu", KEKS has a "menu" button, Sekonic has MODE and ISO, Gossen has a function button. Only Hedeco, with one button, uses a double press. [1] [2] [5] [8] [9]
- **Where a "menu" is a list, the control moves through it both ways.** Hedeco: "Rotate the wheel to the desired setting to change and enter the selection by pressing the button." KEKS: up and down move, the back button confirms. Reveni's "Menu" button only goes forward. [1] [2] [5]
- **Chords and long presses carry the second-rank jobs.** Sekonic: "Hold down the ISO Button and press either the UP Button or DOWN Button". KEKS: hold the reading button, then up or down, for ISO; hold another for 3 s for compensation. Hedeco: hold the button while turning for compensation. [1] [5] [8]
- **Buttons need auto-repeat.** Sekonic: "Setting value will change consecutively if the UP Button or DOWN Button is depressed for one second or longer." Gossen's manual describes its ISO only as going up, a third of a stop a press. [8] [9]
- **Hedeco names the accidental turn as a problem** and answers it with a slide-on cover and a way to switch off by hand: "If you have problems with accidentally set parameters by unintentional rotations of the wheel, for example when packing away the meter". [5]
- **None of the hardware meters stores a film, a reciprocity correction, or a camera with its own film and settings.** Hedeco's manual says: "For long exposures of more than a couple of seconds, please look up and account for the reciprocity failure". KEKS stores limits for three lenses and three cameras, and nothing else about them (see the notes for #16). The apps do store films and cameras. [1] [5] [12] [13]
- **Hedeco and Reveni already reach f/1024 and times of an hour or more.** The spec's goal says shoe meters "such as KEKS" do not handle very small apertures and very long times. That is true of KEKS. What no hardware meter read here does is correct for reciprocity failure or know films. [2] [5]
- **How long before they sleep.** Hedeco 40 s; TTArtisan 60 s; Sekonic 4 minutes; KEKS chosen by the user, 15 s to never; Reveni chosen by the user; Gossen never. This meter's 30 s is the shortest. [1] [2] [5] [7] [8] [9]
- **Battery state.** KEKS, Hedeco, Sekonic and Gossen all show it. This meter cannot. [1] [5] [8] [9]

### What reviewers and users say

These are three reviews from one site, and the reviews shown on two app listings. No photographer was asked anything for this file.

- **Up and down buttons are slow over a long scale.** Reveni: "a lot of clicking of the little tiny buttons"; "not the fastest light meter". KEKS: scrolling is slow beside the Hedeco, and a scale that ends has to be gone back through. [15] [16]
- **A wheel is quick.** Hedeco Lime Two: "the quickest of all the meters I have tried"; the wheel is "responsive and accurate". [17]
- **Chords, long presses and double presses are what reviewers trip on.** Hedeco: holding the button while turning, and the double press for the "menu", are "slightly fiddly". KEKS: the held-button ways to ISO and compensation could not be remembered without the manual. [16] [17]
- **A plain "menu" is found without a manual.** KEKS: "almost immediately intuitive"; "follow your nose into the menu". [16]
- **An accidental turn is real for some.** A reader's comment under the Hedeco review says the earlier model's loose "wheel" changed settings while hanging round the neck; the reviewer had not noticed it. [17]
- **App users praise reciprocity correction, the timer and stored cameras** (Pinhole Assist), and one asks to enter a pinhole's diameter and not its f-number. [12]

## 2. Steps for each job

A step is one press of a button, one click or hold of the knob, or one click of turning. "Turn 9" is nine clicks of turning; the knob in the build guide has 24 to a full turn. Counts start on the main screen with the meter awake and the knob on the set value. Asleep, add one touch of the knob to wake it; the reading button wakes it and takes a reading in the same press.

| Job | This meter today | Best of the others read |
|---|---|---|
| Take a reading | 1 press | 1 press (all). Hedeco reads all the time once on [5] |
| Change the set value | turn n: 3 a stop for an aperture, 1 a stop for a time. f/8 to f/11 is turn 3. Add 1 to 3 clicks if the knob was left elsewhere | n presses or turns, and never anything first (Sekonic, Reveni, KEKS, Hedeco) |
| Change compensation, a 3-stop filter | click, turn 9: 10. Then 3 clicks to get back to the set value | Hedeco: hold the button and turn; the manual does not give the size of a step [5]. KEKS: hold 3 s, 9 presses, confirm: 11 [1]. Reveni Mk.2: 4 presses of "Menu", a press for each third and one to save, and it stops at ±2 [2] |
| Change the rated ISO, 400 to 800 | 2 clicks, turn 3: 5. Then 2 clicks back | Sekonic: hold ISO, press UP 3 times [8]. KEKS: hold the reading button, press up, once or 3 times as its ISO is set to move in whole stops or thirds [1]. Reveni Mk.2: 2 presses of "Menu", then "Right", then one to save [2] |
| Switch camera | 3 clicks, turn 1 or 2: 4 or 5. Then 1 click back | No hardware meter read has cameras to switch |
| Load a different film | hold, click, turn n, hold: 3 + n. With 17 films n is at most 8. With the 51 that #14 could bring it is at most 25 | Apps only: a list to scroll or search, with favourites (Lightme) [13] |
| Swap between setting the aperture and the time | hold, turn 1, hold: 3, two of them holds of 0.6 s | KEKS: 1 press of its own button [1]. Sekonic: 1 press of MODE one way; 4 the other, or ISO held and MODE pressed [8] |
| Edit a custom film: Custom 1 at ISO 400, threshold 1 s, exponent 1.31, on a new meter | hold, click, turn 4, click, turn 6, click, click, turn 31, hold: 47. The film is left loaded in the selected camera | Apps only [12] |
| Calibrate by 0.3 of a stop | hold, 3 clicks, press to read, turn 3, hold: 9. With a custom film loaded, 3 more clicks | Reveni Mk.2: 6 presses of "Menu", then "Left" or "Right" [2]. Sekonic: switch off, hold ISO and press POWER, 3 presses, POWER [8] |

The longest everyday turns are about a turn and a quarter of the knob: 30 clicks for a 10-stop filter, 30 from f/8 to f/256.

Where this meter is already as good as any: one press wakes it and takes a reading; turning the set value reworks the result at once; compensation is one click away and runs to +20 stops where most others stop at ±3; each camera keeps its own film, rated ISO and compensation.

Where it is behind: swapping between aperture and time, and anything in the settings.

## 3. What is awkward today, most important first

1. **Loading a film is buried, long, and done by passing through films.** It is a hold, a click, and a turn through one name at a time with no neighbours shown. Each film passed is loaded as it goes by, and loading resets the rated ISO to box speed (`turn` in `meter.cpp`). A roll of HP5+ rated at 1600 that is turned one film on and straight back is at 400 again, and the settings do not show the rated ISO, so nothing says so. With 51 films the turn is up to 25.
2. **Where the knob is has to be read off the screen, and it only moves forward.** The highlight is the only sign. Its place is stored and comes back after sleep (`saved.field`), so a turn after waking changes whatever was last highlighted, which may be the camera. Going one click too far costs 3 more clicks to come round.
3. **A pinhole camera's aperture can be changed by accident** ([ADR 0002](../adr/0002-every-camera-works-the-same-way.md)). The set value is where the knob rests, and one click moves f/256 to f/287, which is easy to miss.
4. **A slow click is a hold.** A press of 0.6 s opens the settings (`kHoldMs` in `input.cpp`), where the first item is which value is set and one click of turning swaps it. In gloves, a slow click and a nudge change what the camera sets.
5. **Nothing says what a click or a hold will do,** on the screen or on the case. The settings show one item, with no sign of how many there are or how to leave.
6. **Calibration fights the sleep timer.** Comparing with a phone outlasts 30 s; the meter wakes on the main screen and it is a hold and 3 clicks back. The build guide already warns of this.
7. **A custom film is edited only by loading it in the selected camera,** which changes that camera's film and rated ISO. The exponent is up to 100 clicks.
8. **Swapping aperture and time does not start from what was on screen.** The new set value is whatever that camera last had of that kind, f/8 or 1/125 s on a new meter, not the result just shown.
9. **The reading button is a 6 mm switch standing about 1 mm proud.** Whether that works in gloves is not known until one is built.

## 4. Three arrangements

### A. The same parts, new rules

Nothing is bought, wired or printed.

```
back face, as today             settings, as a list         a film being chosen
+----------------------------+  +-----------------+         +-----------------+
| +-----------+      (knob)  |  | Settings        |         | Film            |
| | 1 HP5+ 400|              |  |[Film       HP5+]|         |[HP5+         400]|
| | f/256 +3.0|              |  | Set     aperture|         | Acros II     100|
| | 2m 14s   R|      [read]  |  | Lock         off|         | Delta 100    100|
| +-----------+              |  +-----------------+         +-----------------+
+----------------------------+
```

- **A reading puts the knob back on the set value, and so does waking.** "Press, then turn" always changes the set value. A click still goes on to compensation, rated ISO and camera. The knob's place is no longer stored.
- **A camera's set value can be locked.** This is one new setting for each camera. Locked, the knob never rests on the set value, a turn there does nothing, and the screen marks it. A pinhole camera is a camera that is locked.
- **The settings are a list.** Several rows show at once, each a name and its value in the small text. Turning moves the highlight up or down. A click opens the row: its value is highlighted, turning changes it, a click closes it. A row with two values, such as which value is set, flips on the click. The list joins at its ends, as the films do today. A hold leaves, as today.
- **A film is chosen, then loaded.** The Film row opens a list of films with their box speeds. Turning moves through it and loads nothing. A click loads the film and goes back to the main screen; a hold leaves with the film unchanged. The films loaded in the other cameras can come first, since moving a film between cameras is the commonest case and it costs nothing to store.
- **The meter stays awake longer while Calibrate is open,** minutes and not 30 s.

Parts: none. Pins: none. Case: unchanged, though labels by the controls in the next print would answer item 5 for nothing.

What it leaves: the hold is still an unseen gesture with a time limit, though a hold by mistake now lands on a list where a turn only moves the highlight. Clicks on the main screen still only go forward.

### B. One more button

A's rules, and a third control: a small push button that opens the settings from the main screen and goes back one level from anywhere inside them. This file calls it the settings button; the glossary has no word for it yet.

```
+----------------------------+
| +-----------+      (knob)  |
| | 1 HP5+ 400|              |
| | f/256 +3.0|              |
| | 2m 14s   R|  [set] [read]|
| +-----------+              |
+----------------------------+
```

- **The knob's hold is retired.** A press of the knob is a click however long it lasts. No gesture depends on timing.
- **The button is the way back at every level,** which the one-way click never was.

Parts: one more 6 × 6 mm switch of the kind the reading button uses.

Pins: one. D7 if the button need not wake the meter, which it need not, since the knob and the reading button do. That leaves D9 and D10 untouched. D7 is the chip's serial receive pin [18], an input, so a switch to GND there should be harmless; this has not been tried. D6 is not suitable as it stands: it is the serial transmit pin, on which the chip prints messages at start-up by default [19], and a pressed switch would short that output to GND (my reading of the datasheet, not tested). D9 or D10 would be needed only if the button must wake the meter.

Power: nothing more asleep on D7, which cannot wake the board and so needs no pull-up kept on. The pull-up is 45 kΩ typical [19], so a pressed switch draws about 73 µA while awake.

Case: one more hole and fence in the lid, like the reading button's. Where it goes is the owner's call. It should feel different from the reading button, by height or by place, so the two are told apart by touch.

### C. Two knobs

A second knob chooses what the first one changes. Turning it moves the highlight both ways through everything: set value, compensation, rated ISO, camera, and on into the settings. There are no clicks and no holds, except one click to load a film.

```
+----------------------------+
| +-----------+ (choose)     |
| | 1 HP5+ 400|      (change)|
| | f/256 +3.0|              |
| | 2m 14s   R|      [read]  |
| +-----------+              |
+----------------------------+
```

Parts: a second knob and cap, $4.50 in the build guide.

Pins: two for turning. D9 and D10 if it is to wake the meter, which takes every spare pin from #20. Otherwise D7 and D6, and D6 has the start-up doubt above.

Case: a second 7.4 mm hole, and a second body as deep as the first, which the case was already made thicker to clear. The battery sits under that corner (`battery_x` in the model), so the case grows or the battery moves. Two caps on a face 44 mm tall are close together for gloves.

What it gains: both directions, and nothing hidden behind an order of clicks. What it does not fix: a knob of this kind has no pointer and no end, so the screen is still the only thing that says where the chooser is. Item 2 moves to another control; it does not go away. And there are two knobs to brush against.

### Steps for the same jobs

| Job | Today | A | B | C |
|---|---|---|---|---|
| Take a reading | 1 | 1 | 1 | 1 |
| Change the set value | turn n, after 0 to 3 clicks | turn n | turn n | turn n |
| Compensation, 3 stops | 10 | 10 | 10 | 10 |
| Rated ISO, 400 to 800 | 5 | 5 | 5 | 5 |
| Switch camera | 4 or 5 | 4 or 5 | 4 or 5 | 4 or 5 |
| Load a film | 3 + n, n up to 25 of 51; two holds | 3 + n, n up to 3 if another camera has it; one hold | 3 + n, the same; no hold | 5 + n |
| Swap aperture and time | 3, two holds | 4, two holds | 4, no hold | 6 |
| Edit a custom film, as above | 47 | 53 | 53 | 49 |
| Calibrate by 0.3 | 9 | 8 | 8 | 5 |

After compensation, rated ISO or camera, getting back to the set value is 1 to 3 clicks today. In A, B and C the next reading does it.

The counts barely move, and that is the finding. A and B do not make the jobs shorter. They change what kind of step each is, and what a wrong step costs: a film is no longer loaded by passing it, a turn after waking always means the set value, a locked aperture cannot move, and in B nothing is a hold. C costs the most and is no shorter where it matters.

### Extras that go with any of them

- **A slide switch that locks the knob.** One switch, one pin (D7 or D6, as above), a slot in the case. It can be seen and felt without the screen and covers knocks in a bag. The lock in A costs nothing and covers the pinhole case, so this is worth adding only if a real meter shows knocks to be a problem.
- **A 1.3" screen.** The same 128 by 64 dots, each about a third larger. The result's digits are 19 dots tall and the small text 9 (U8g2's font data): about 3.3 mm and 1.6 mm on today's screen, taking its 128 dots as about 22 mm wide as the simulator's page does, and 4.4 mm and 2.1 mm on a 1.3" one with a 29.42 mm picture [20]. The board is 35.6 × 33 mm and $19.95, and Adafruit's page gives its current once as about 40 mA on average and once as typically about 25 mA [20]. Some 1.3" boards use an SH1106 chip, which U8g2 drives with a different constructor [21]. Whether the small text can be read at arm's length on a tripod can only be judged on a real unit.
- **Labels on the case.** The spec says the first print has none.

### Looked at and set aside

- **Up and down buttons in place of the knob.** Reviewers call them slow on meters with shorter scales than this one [15] [16].
- **Holding one control while working another.** It needs two fingers on a meter held in one hand, and a reviewer calls it fiddly [17].
- **A double press.** It depends on timing as a hold does, and the same reviewer calls it fiddly [17].
- **Turning faster to go further.** Not needed: the longest everyday turn is a turn and a quarter.
- **Touch pads.** D9 and D10 can sense touch [18], but not through gloves, and they would take both spare pins.
- **A five-way switch.** It needs five pins, or one analogue pin that then cannot wake the meter. No part was looked up.
- **Scales printed on "dials",** as TTArtisan does [7]. They cannot hold 61 apertures or 51 films.
- **Showing every aperture and time pair at once,** as Gossen's ring and Lightme do [9] [13]. There is no room beside a large result, and turning the set value already walks through the pairs with the result following.

## 5. Recommendation

**Build B: today's knob and reading button, one settings button on D7, and A's rules.**

Why B over A: every meter read that has settings gives the way into them a button of its own, except the one with a single button, and that one's double press is what its reviewer calls fiddly [17]. The holds on the KEKS are what its reviewer could not remember [16]. This meter is to be used in gloves, where a press timed to 0.6 s is the least reliable thing asked of the hand.

Why not C: it spends every spare pin or relies on an untried one, needs a new case, and is no shorter for the jobs done most.

B contains A, so A can be built and tried in the simulator first, with no parts. If the hold then feels fine, stopping at A loses little: the rules are where most of the gain is.

What would have to change:

- **`lib/meter`.** The knob goes back to the set value on a reading and on waking. The stored block drops the knob's place and gains a lock for each camera, so its layout number changes and meters in use start as new once. The settings become a list with a row that can be open or closed, and choosing a film is separated from loading it. The hold goes.
- **`lib/meter/run`, `Parts` and its three adapters** (the board, the simulator's page, the tests' fake): a third switch in the controls. It is not among those that may wake the meter.
- **`lib/screen_text` and `lib/display`.** A list of rows is a new thing to draw; today every piece has one fixed place. The tests that check the longest text fits each piece need rows too. A mark for a locked set value.
- **`src/main.cpp`.** One more pin read.
- **The simulator's page.** A third control and a key for it.
- **The case.** One hole and fence in the lid, and the pictures made from the model.
- **Docs.** The spec's "Screen and controls", "Power and memory", "Wiring", "Build" and "Case"; the glossary's entries for the knob and the settings, and a new one for the button; the build guide's parts, wiring and calibration steps; the wiring picture.

The ADRs stand. None needs reopening.

- **0002** stands. The lock softens the consequence it names, that a pinhole's aperture can be changed by accident, without bringing back a second kind of camera: any camera can be locked and the sums and the screen stay the same. It does add one setting, and extra settings were among the costs that ADR counted against two kinds.
- **0003 and 0004** shape the work: the new button goes through `Parts` and runs in the simulator like the others.
- **0001** holds up: two numbers are still practical with a knob, 31 clicks for an exponent of 1.31.
- **0005** is what makes reordering the film list free: a stored film is its name, so the list can put other cameras' films first or be grouped without touching what is stored.

## 6. Questions for the owner

1. **Is a third control welcome on the case, and where?** What is it called? The glossary needs a word. And must it wake the meter? If so it takes D9 or D10 from #20.
2. **The lock.** Is one more setting for each camera acceptable, given ADR 0002? How should a locked set value look on the screen? Or should it wait for #16: if a camera gains an aperture range, a pinhole is a camera whose range is one value, and no separate lock is needed.
3. **Click order on the main screen.** Today it is compensation, rated ISO, camera. Which do you change more often in the field, the camera or the rated ISO?
4. **The first row of the settings.** Film, which this file assumes, or which value is set? The first row is the cheapest to reach.
5. **The film list at 51 films.** Alphabetical only, other cameras' films first, or grouped by maker? Grouping needs each film to know its maker, which it does not today. This belongs with #14.
6. **Should swapping aperture and time start from the result on screen,** and not from that camera's last value of the other kind?
7. **Sleep.** 30 s is shorter than every other meter read. Keep it, lengthen it, or lengthen it only in the settings?
8. **A larger screen.** Would a 1.3" screen, a wider case and possibly more current be acceptable if the 0.96" one proves hard to read at arm's length?
9. **Custom films.** Edited by loading them, as today, or as rows of their own, so that editing one does not change the selected camera?

## 7. Not checked

- **Nothing was handled.** Other meters' steps are counted from their manuals. This meter's are counted from the code.
- **No photographers were asked.** Reviewers' views come from three articles on one site.
- **KEKS KM02.** The manual does not say how one of its three lenses or cameras is chosen, nor what the screen shows when a result is outside their limits. A reviewer found a setting the manual does not mention [16].
- **Reveni Labs Lumo.** The manual's table of buttons and its map of the "menu" are pictures that were not read.
- **Sekonic L-308X.** The manual is Sekonic's, dated December 2017, but was read from a copy on a retailer's site. The pictures of its LCD were not looked at.
- **TTArtisan.** The maker's store page does not say how the ISO is set. A third-party page that does was not relied on.
- **Voigtländer VC Meter II.** No maker's manual was found. It is left out.
- **A second open project** (vpominchuk/lightmeter): its README lists "Buttons" without saying what they do, and the author's site did not answer. It is left out.
- **App steps.** The listings do not give them.
- **How large text must be to read at arm's length.** A guideline was found by search but its page could not be opened, so no figure is claimed.
- **D7 and D6 as control pins.** Read from Seeed's pin table and the chip's datasheet. Not tried on a board.
- **The 0.96" screen's dot size** is taken from the simulator's page, not from a data sheet.
- **Gloves and sunlight.** Nothing was measured.

## Sources

1. KEKS KM02, maker's page and manual: https://www.kekscameras.com/kekskm02.html and https://cdn.shopify.com/s/files/1/0818/3129/7238/files/keks_km02_user_manual.pdf
2. Reveni Labs Light Meter Mk.2, maker's manual: https://www.reveni-labs.com/light-meter-mk2-user-manual
3. Reveni Labs Spot Meter Mk.1, maker's manual: https://reveni-labs.squarespace.com/spot-meter-user-manual
4. Reveni Labs Lumo, maker's manual: https://www.reveni-labs.com/lumo-user-manual
5. Hedeco Lime Two, maker's manual V2.2, 19.11.2024: https://hedeco.de/downloads/241119_manual.pdf
6. Hedeco, maker's site: https://hedeco.de/
7. TTArtisan Light Meter II, maker's store page: https://ttartisan.store/en-cn/products/light-meter-ii
8. Sekonic L-308X operating manual, December 2017, copy on a retailer's site: https://www.adorama.com/col/productManuals/SKSK401305.pdf
9. Gossen Digisix 2 and Digiflash 2, maker's operating instructions: https://www.gossen-photo.de/wp-content/uploads/DL/FOTO/Anleitung/GA_Digisix2_Digiflash2.pdf
10. Gossen Digisix 2, maker's page: https://www.gossen-photo.de/en/digisix-2/
11. compact-hotshoe-lightmeter, README: https://github.com/mhhy2507/compact-hotshoe-lightmeter
12. Pinhole Assist, developer's listing and the reviews shown on it: https://apps.apple.com/us/app/pinhole-assist/id466757473
13. Lightme, developer's listing: https://apps.apple.com/us/app/lightme-lightmeter/id1509033790
14. PinholeMeter, developer's listing and the reviews shown on it: https://apps.apple.com/gb/app/pinholemeter/id501893760
15. Review, Reveni Labs Light Meter: https://www.35mmc.com/28/09/2020/reveni-labs-light-meter-review/
16. Review, KEKS KM02: https://www.35mmc.com/12/09/2022/keks-km02-shoe-mount-light-meter-review/
17. Review, Hedeco Lime Two, and a reader's comment under it: https://www.35mmc.com/02/02/2023/hedeco-lime-two-low-profile-shoe-mount-light-meter-review/
18. Seeed XIAO ESP32-S3, pin table: https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
19. ESP32-S3 datasheet v2.2, pin table, section 3.3 and the pull-up figure: https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf
20. Adafruit 1.3" 128x64 OLED: https://www.adafruit.com/product/938
21. U8g2 FAQ: https://github.com/olikraus/u8g2/blob/master/doc/faq.txt
22. ESP32-S3 sleep and wake-up: https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/sleep_modes.html

## Notes for the other research

For #16, what a stored camera should know about its limits:

- **KEKS KM02 stores limits and nothing else.** Its "menu" has "Lens 1, 2, 3", each with a largest aperture (f/1 to f/8) and a smallest (f/16 to f/128), and "Camera 1, 2, 3", each with a fastest speed (1/8000 to 1/125) and a slowest (1/60 to 30 s). The manual does not say how the lens or camera in use is chosen, or what the screen does when a result falls outside. [1]
- **What others show when a result cannot be set.** Sekonic: "E.o" or "E.u" steady when the result is off the display but the reading is good, with the advice to change the set value or the ISO, and blinking when the light itself is out of range [8]. Hedeco: "range" blinks when the sensor's or a worked-out value's limit is reached, such as an aperture below f/0.7 [5]. Gossen: "Eu" or "En" [9]. TTArtisan: a pattern of lights for "Not Available" [7]. The Reveni manuals say nothing, and advise rounding to the nearest speed the camera has [2] [3].
- **A camera's scale is its step as well as its ends.** Hedeco sets thirds, halves or whole stops separately for aperture and time, and offers older shutter markings as "BASE 1/50" [5]. KEKS and Sekonic have the same choice of step [1] [8].
- **A locked set value is a limit.** If #16 gives a camera an aperture range, a pinhole is a camera whose range is one value. That would settle item 3 above with no separate lock.
- **Each limit is another setting.** The list in arrangement A takes more rows without more clicks. Today's one-at-a-time settings would not.

For #20, add-ons on the spare pins:

- **The recommended button asks for D7, not D9 or D10.** It needs D9 or D10 only if it must wake the meter.
- **D9 and D10 are the only spare pins that read a voltage.** Seeed's table gives D6 and D7 serial duties only [18]. So a battery reading has to go on D9 or D10, and controls should stay off them.
- **D6 has a doubt:** the chip prints on it at start-up by default [19]. Anything wired there should allow for that.
- **The board cannot read its battery unaided.** Seeed says so of the plain board; the Plus board has a pin for it [18].
- **A battery mark has the clearest precedent of any add-on.** Four of the meters read show battery state [1] [5] [8] [9].
- **A timer is what pinhole users pair with the reading.** Gossen has one, 1 s to 30 min with sound [9]; all three apps have or reach one [12] [13] [14]. v1 rules a countdown out. If #20 proposes a sounder, starting a timer needs a control: on the main screen the reading button and the knob's click are both taken, and the settings button would be the free one.
- **A fifth control that wakes the meter should cost little asleep.** Espressif says the built-in pull-ups work in sleep only while the chip's low-power pin circuits stay powered or are held [22]. The four controls already need that (my reading; not measured).
