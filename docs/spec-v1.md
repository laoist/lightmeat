# lightmeat v1 spec

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

What v1 is, how it behaves and what it is built from, as agreed on 2026-12-15. Terms in **bold** are defined in [`GLOSSARY.md`](../GLOSSARY.md).

## Goal

An open-source physical light **meter** for film photographers that knows the film and the camera: each film's **reciprocity correction** as its maker publishes it, and several cameras, each with its own film and limits. It reaches very small apertures and very long times, and so must serve pinhole cameras as well as cameras with a lens.

What sets it apart is the films, the cameras and the correction, not the reach. Of the shoe-mount meters read in December 2026, two already reach f/1024 and times of an hour or more, and others stop at f/128 and 30 seconds. None knows a film or corrects for reciprocity, which is left to phone apps ([`docs/research/controls-and-screen.md`](research/controls-and-screen.md), section 1).

v1 is done when one working unit exists and someone else could build it from this repo alone.

## Out of scope for v1

- Incident and spot metering
- Any phone, WiFi or Bluetooth link. The board has a radio for both, and it is never started: the firmware links none of the code that starts it, and `tools/check.sh --all` fails if a build ever does
- Per-camera shutter or aperture scales. A camera has its fastest speed and nothing more: no list of the speeds it has, no slowest speed, and no widest or smallest aperture
- A countdown timer for the exposure
- Solargraphy and anything longer than 24 hours
- A custom circuit board
- Kits or assembled units for sale

## Behaviour

### Reading

- **Reflective metering** only, with a 30° **metering angle**: about the middle half of what a camera with a normal lens sees. A second **tube**, of 45°, is for pinhole cameras and dim light; see "Case".
- Pressing the reading button takes one **reading**, which stays on screen until the next press. While the reading is being taken the result shows "...". If the sensor cannot be found, or stops answering while the reading is taken, whether to being set or to being asked for its counts, it shows "no sensor" for 1.5 seconds, and the reading before is kept. A read of the sensor's counts is an answer only if every step of it was: the sensor took the choice of which of its registers to read, and gave both bytes of the count. Anything short of that is no answer, and nothing is made of whatever bytes came.
- While a reading is being taken the controls do nothing, and turns of the knob made meanwhile are dropped. A press of any control that began before the reading was over does nothing either, however long it lasts: the control has to be let go and pressed again.
- **A reading ends in one of five ways**, and the meter says which. Only the first gives a result:
  - **A light the meter stands behind.** The screen shows its result.
  - **Too dark**: the scene is darker than the sensor can read reliably. The screen says "too dark".
  - **Too bright**: the sensor is full at its least sensitive setting, so the light is that much or more, by an amount nobody knows. The screen says "too bright". A full sensor is never turned into an exposure.
  - **Unsteady**: the light kept changing while it was read, and the last counts taken were no fair reading by themselves. The screen says "unsteady". No average is shown: the counts were taken at different sensitivities of a changing light, and their average is the light of no moment.
  - **No answer from the sensor**: "no sensor", as above.

  Where each begins is under "The light from the sensor". The words stand where the result would be, with no leftover and no mark, until the next reading. "Too dark", "too bright" and "unsteady" each take the place of the reading before, so its result is gone. "No sensor" does not: it says nothing of the light.
- **Only a light the meter stands behind is the held reading**: it alone gives a result, can become a set value, shows an EV while calibration is open, and is stored.
- A reading takes about 0.13 seconds in ordinary light and about two and a half in the dark, where the meter goes through the sensor's sensitivities one after another; see "The light from the sensor".
- Changing a setting after a reading recalculates the result from that reading straight away.

### Cameras

- The meter stores four **cameras**, numbered 1 to 4. They have no names.
- Each camera carries its aperture or time setting, its loaded **film**, its **rated ISO**, its **compensation**, its **lock** and its **fastest speed**. Switching camera switches all of them.
- Every camera works the same way, whether it has a lens or a pinhole. The user sets either the aperture or the time and the meter gives the other.
  - Apertures are in thirds of a stop from f/1 to f/1024. From f/32 up a camera's aperture can also be an **exact aperture**, any whole number, as below. A pinhole camera is a camera left at its one aperture, which can be exact.
  - The times that can be set are the shutter speeds from 1/8000 s to 1 s in full stops, then 2, 4, 8, 15, 30 and 60 s.
  - A result is the nearest setting on the scale, with the leftover shown beside it in thirds of a stop, such as "1/125 +0.3". Thirds are written as cameras show them: 0.3 for a third and 0.7 for two thirds.
  - Times longer than 1 second are exact, such as "2m 14s".
  - When the result is off the end of a scale, the meter gives the end of the scale (1/8000 s, f/1 or f/1024) and the leftover says by how many thirds of a stop it is out.
- A camera can be locked, so that its set value is not changed by accident. On a locked camera the knob never rests on the set value: a click passes over it, and after a reading or a wake the knob is on compensation. Nothing on the main screen marks a locked camera; the lock shows as on or off in the settings. A pinhole camera is a camera that is locked. It is still a camera like any other; see [ADR 0002](adr/0002-every-camera-works-the-same-way.md).
- Each camera has a fastest speed: the fastest shutter speed it has. It is one of the shutter speeds on the meter's scale, from 1 s to 1/8000 s, and no other. A new meter has every camera at 1/8000 s, so nothing changes until it is set. A camera here is a body with its lens: lenses in different shutters are different cameras.
  - For that camera the shutter scale ends at its fastest speed. A result that would be faster is given as the fastest speed, and the leftover says the rest, as it does off the end of any scale. At f/5.6 in light that wants 1/8000, a camera whose fastest speed is 1/500 shows "1/500" and "-4.0".
  - Nothing else marks a result that has stopped there, and it follows a change of the set value, the compensation or the rated ISO as any result does.
  - Times longer than 1 second are exact whatever the fastest speed is. Only a shutter speed can stop there.
  - The camera's time cannot be set faster than its fastest speed: the knob stops there. Making the fastest speed slower than the camera's time brings the time down to it, whether or not the time is the set value just then.
  - It is one more setting that every camera has, a pinhole camera's as much as any other's, and it is whatever its owner sets.
- A camera's aperture can be an exact aperture: any whole number from f/32 to f/1024, entered in the settings. It is for a pinhole camera, whose one f-number is rarely an aperture on the scale: f/300 falls between f/287 and f/323, and f/225 between f/203 and f/228.
  - It moves one whole number to a click, starting from where the camera's aperture is, and stops at f/32 and at f/1024. From f/287, thirteen clicks give f/300.
  - Below f/32 there are only the apertures on the scale. Nothing on the meter makes an f-number such as f/2.3 or f/5.7: no camera has them.
  - The sums use the number the camera holds and the screen writes it, so at f/300 the screen shows "f/300" and the time is the time for f/300: an eighth of a stop more than for f/287.
  - The knob on the main screen keeps to the scale. A turn there from an exact aperture goes to the nearest aperture on the scale and on from it, so the exact number is lost: from f/300 a click on gives f/323 and a click back f/256. The lock is what keeps it, so a pinhole camera is a camera given its exact aperture and then locked.
  - A result is not touched. When the time is the set value, the aperture the meter gives is the nearest on the scale, with a leftover.
  - It is one more setting that every camera has, and not a kind of camera; see [ADR 0002](adr/0002-every-camera-works-the-same-way.md).

### Film and reciprocity

- A film is a name, a **box speed** and a reciprocity correction.
- A film's reciprocity correction is a short list of points, each a **metered time** and the **corrected time** for it, and an exponent `p` for times past the last point. Between two points the corrected time follows a straight line in log time: a straight line between the points when both times are taken as logarithms. At or below the first point nothing changes. See [ADR 0007](adr/0007-a-film-holds-its-makers-figures-as-points.md).
  - A **built-in film**'s points are its maker's figures as published, starting at the longest time the maker says needs no correction. Past the last of them the curve carries on at the slope of its last stretch.
  - A film whose maker publishes an exponent, and a **custom film**, have one point, the threshold, and the exponent. Above the threshold, corrected time = threshold × (metered time ÷ threshold) ^ `p`. With a threshold of 1 second this is the metered time raised to `p`. An exponent of 1 corrects nothing.
  - A maker's step is held as a step. Where a maker says that nothing is needed under some time and gives a correction at that time, the film's first point is that first corrected figure, and nothing is corrected under its metered time.
  - A maker's figure in stops is a lens opening, as Fuji states and as Kodak's "Change Aperture" says: the time in the row is given through a lens opened that far, so its metered time is that many stops shorter. "+1 stop at 32 s" is a metered 16 s and a corrected 32 s.
  - Where a maker's figure is in doubt on negative film, the longer time is taken.
- The meter's own sums are within 0.1 stop of the maker's figure at every long time the maker publishes one, and add nothing where the maker says no correction is needed. How near a maker's figure is to the film is not the meter's to promise; the aim is a third of a stop for negative film and a sixth for slide film, inside the maker's figures and nowhere else.
- The rated ISO starts at box speed and can be changed per camera, from ISO 1 to 6400 in thirds of a stop. Exposures are calculated from the rated ISO.
- Loading a different film in a camera resets its rated ISO to the new film's box speed. Compensation stays as it was. Changing a custom film's box speed does the same in every camera that has it loaded; a turn at the end of the scale, which changes nothing, resets nothing. Loading the film that is loaded already changes nothing.
- Compensation is one value per camera, from −5 to +20 stops in thirds. Positive means more exposure: a 3-stop ND filter is +3.
- Reciprocity correction applies to every camera. When the user sets the time, that time is the real time on the shutter, and the meter works the correction backwards along the same points to find the aperture. At a maker's step no metered time gives a time between the step's foot and its top: a set time there is taken as the step's own metered time, so the film gets more than was metered and never less.
- Only the corrected time is shown. A small "R" beside it, the **reciprocity mark**, says that reciprocity correction has lengthened it.
- Where the meter cannot stand behind the time it shows "R?" in that place, the **doubt mark**. That is when the metered time is past the end of the film's figures, which is its maker's last published point, or when the film's maker gives no figures and the metered time is past the longest one the maker says needs no correction. Past the end of a film's figures the time is still given, lengthened as the last figures go. A film with no figures is not lengthened at any length, and shows the doubt mark all the same. A film whose maker prints its exponent with no upper limit has figures that do not end, and so has a custom film: neither ever shows the doubt mark.
- Where the maker says no correction is needed, nothing is added and no mark shows.
- Corrected times over 24 hours show "too long".

Built-in films. Each film's figures come from its maker's own data sheet; the makers' figures as printed, their sources and how each was read are in [`docs/research/film-reciprocity.md`](research/film-reciprocity.md), and `tools/films.py` fails unless each film's table is made of its maker's rows.

- Ilford: HP5+, FP4+, Delta 100, Delta 400, Delta 3200, Pan F+, Ortho+, SFX 200, XP2 Super
- Kentmere: Kentmere 100, 200, 400, shown without the space ("Kentmere100") to fit a name's 11 characters
- Harman: Phoenix II
- Kodak: Tri-X 320, Tri-X 400, T-Max 100, T-Max 400, Portra 160, Portra 400, Portra 800, Ektar 100, Gold 200, Ektachrome E100, shown as "E100"
- Foma: Fomapan 100, 200, 400, and Retropan 320 soft, shown as "Retropan320"
- Fuji: Acros II, Velvia 50, Velvia 100, Provia 100F
- Rollei: RPX 25, RPX 100, RPX 400, Retro 80S, and Superpan 200, shown as "Superpan200"
- Adox: CHS 100 II
- Bergger: Pancro 400

How each maker's figures are held. Every film gives its maker's figure at every long time the maker publishes one, and nothing where the maker says none is needed:

- Ilford publishes the exponent itself, for times over 1 second, and states no upper limit for it, so those nine are as published at any length. So are the Kentmere films and Phoenix II: Harman makes them as it makes Ilford's, and their data sheets give an exponent in the same way. The graph in each data sheet that has one stops at a metered 50 seconds.
- Delta 3200's box speed is 3200, the number in its name, which is what Ilford says to set a light meter to. The ISO Ilford measures for it is 1000.
- Ortho+'s box speed is 80, which Ilford gives for daylight. For tungsten light Ilford gives 40, which has to be set as the rated ISO.
- Kodak's black-and-white films have Kodak's tables, as published: nothing to 1/10 second for Tri-X and T-Max 100 and to 1 second for T-Max 400, and figures to 100 seconds. Where Kodak prints the time to give, that is the figure; its two rows that say "Change Aperture" are a lens opening. Kodak prints one table for Tri-X 320 and Tri-X 400, so they have the same figures. Kodak also asks for more exposure at very short times, 1/10,000 second for Tri-X and T-Max 100 and 1/100,000 for Tri-X. The meter corrects long times only and those figures are not held; its shutter scale ends at 1/8000.
- **Tri-X's table is doubtful.** It is Kodak's average for most of its black-and-white films, unchanged since the 1970s, and not a figure for Tri-X. The one careful measured test found puts Tri-X 1.5 to 2 stops under it from 8 seconds on. The meter follows the maker all the same, so a long exposure on Tri-X may be given much more than it needs; see [`docs/research/reciprocity-accuracy.md`](research/reciprocity-accuracy.md).
- Kodak's colour films are uncorrected at every length: Portra 160, Portra 400, Portra 800, Ektar 100, Gold 200 and E100. Kodak publishes no figure for them past 1 second, or past 10 seconds for E100, and says to make tests. Long exposures on them will be too short, and past that limit the screen shows the doubt mark. For E100 Kodak also asks for a colour filter at 120 seconds, which is the photographer's to add.
- The Fomapan films have Foma's three points, as published, which Foma calls approximate: nothing to 1/2 second, and figures at 1, 10 and 100 seconds. Foma gives each as a lengthening of the time and as a change of aperture, and the lengthening is the figure. For Fomapan 400 at 1 second the two disagree, 1.5 times against one stop: the longer is taken, 2 seconds. Foma prints Fomapan 400's table for Retropan 320 soft, so it has Fomapan 400's figures.
- Rollei's films have Rollei's tables of times, as published: nothing to 1 second, or to 1/2 second for RPX 400, Retro 80S and Superpan 200, and figures to 50 seconds for RPX 25, 30 for RPX 100 and 20 for RPX 400. Rollei prints one table for Retro 80S and Superpan 200, so they have the same figures, to 30 seconds; its rows at 1 and 2 seconds are ranges ("1 – 2 sec", "3 – 4 sec"), and the longer end is taken.
- CHS 100 II has Adox's table of times, as published: nothing to 1 second, and figures to 15 seconds.
- Pancro 400 has Bergger's table, which is in stops: nothing for "exposures shorter than one second", half a stop at 1 second, one at 10 and two at 60. Bergger does not say what its stops are. They are read as a lens opening, as Fuji's are, since that gives the longer time. It is a step: nothing is corrected under a metered 0.71 seconds, which is 1 second through a lens opened half a stop, and the figures end at a metered 15 seconds, which is the 60.
- Acros II has Fuji's single step, as published: nothing "less than 120 seconds", and half a stop of lens opening from 120 to 1000 seconds. So nothing is corrected under a metered 85 seconds, from there a time is 1.41 times its metered time, and the figures end at a metered 707 seconds, which is the 1000.
- Fuji's slide films have Fuji's tables, as published, which are in stops of lens opening: Velvia 50 from 4 to 32 seconds with nothing to 1 second, Velvia 100 from 2 to 8 minutes with nothing to 1 minute, and Provia 100F with one row, a third of a stop at 4 minutes, and nothing to 128 seconds. Fuji marks Velvia 50 at 64 seconds and Provia 100F at 8 minutes "not recommended": both are past the end of its figures, where the screen shows the doubt mark.
- Fuji gives those stops for an exposure made through a colour filter, which it names for each time, and they include the light the filter takes. The meter gives the time for Fuji's figure and does nothing else: it does not know of the filter and shows nothing about it. The filter is the photographer's to add, with no compensation set for it, since its light is already counted. Without the filter the time is a little longer than the film alone needs, by an amount Fuji does not give, and the colour shifts.
- Between a maker's figures, and from the longest uncorrected time to the first figure, the times are the meter's own straight lines, about which the maker says nothing.

On the meter, the list of films has the built-in films in alphabetical order by the name shown, whatever their maker, and films loaded in the other cameras do not come first, so that a film is always in the same place: capitals are ignored, and a number in a name counts as a number, so "Delta 3200" comes after "Delta 400". A digit or a space comes before a letter, so "E100" comes before "Ektar 100". The four custom films come after the built-in ones. A new meter has the first film loaded in every camera, which is Acros II.

There are four **custom film** slots, named "Custom 1" to "Custom 4", entered on the meter as numbers only: a box speed from ISO 1 to 6400, a threshold of 0.5, 1, 2, 4, 8, 15, 30, 60 or 120 s, and an exponent from 1.00 to 2.00. A new named film is added by contributing to the built-in list.

### Screen and controls

After a reading the screen shows three lines, the same for every camera:

```
1 HP5+              400
f/256              +3.0
2m 14s                R
```

- Top: the camera number and film at the left, the rated ISO at the right as a bare number.
- Middle: the value the user set at the left, and the compensation at the right when it is not zero. While the knob is on the compensation it shows even at zero, as "0.0".
- Bottom: the result, large, at the left. At the right, small, are its leftover and under that one of two marks. "R", the **reciprocity mark**, says that reciprocity correction has lengthened the time. "R?", the **doubt mark**, takes its place when the meter cannot stand behind the time, whether or not it was lengthened; when each shows is under "Film and reciprocity". A time too long to give has neither.

There are two sizes of text: small, and large for the result. Every piece always has the same size and the same place, whatever it says, so the longest thing each piece can say has to fit; tests check that it does.

Times are written "2.4s" under 10 seconds, "37s" up to a minute, "2m 14s" up to an hour and "4h 12m" beyond.

A press of the knob is a click. It counts as the knob is pressed, and keeping it pressed does nothing more. That goes for every control: nothing the meter does depends on how long a press lasts. On this screen a click of the knob moves between the set value, compensation, the camera and the rated ISO, in that order and round again, and turning changes the highlighted one. On a locked camera the click passes over the set value.

Pressing the reading button puts the knob back on the set value, and so does waking, so a turn made straight after a reading or a wake changes the set value and nothing else. The knob goes back at the press, whether or not the reading then succeeds. On a locked camera it goes to compensation instead, which shows while the knob is on it, even at zero. A reading taken in the settings leaves them as they were, on the same row and with that row still open if it was, since calibrating needs readings; the knob is back where it rests once they are left.

The settings button is a third control: a small push button of the same kind as the reading button. On the main screen a press of it opens the settings. In the settings each press goes back one level: from an open row to the list, from the list of films to the settings without loading a film, from a custom film's numbers to the list of custom films and from that list to the settings, from the diagnostics screen to the settings, and from the settings to the main screen. Like the others it acts as it is pressed.

The settings are a list, which opens on its first row each time:

```
Settings
Film           Acros II
Set            aperture
Lock                off
```

- Under the list's name three rows show at a time, each a name at the left and its value, if it has one, at the right, in the small text. The row the knob is on is highlighted from edge to edge. It shows with the row before it and the row after it. The first row has none before it and the last none after, so each of those shows with the two rows beyond it, and the list is seen to end there.
- Turning moves the highlight, and the list joins at its ends.
- A click opens the row: only its value is highlighted then, turning changes it, and a click closes it. A row with only two values flips on the click, without opening.
- The rows, in order: the film ("Film"), which value is set ("Set", aperture or time), the lock ("Lock", on or off), the camera's fastest speed ("Fastest", a shutter speed), its aperture ("Aperture", an f-number, which can be made exact there), the custom films ("Custom films", a row with no value), sleep ("Sleep", after 60s or never), calibration ("Calibrate"), the firmware's version or commit ("Firmware") and the diagnostics ("Diagnostics", a row with no value). The first five belong to the selected camera and the rest to the meter. The rows are the same whatever film is loaded.
- The film row opens the list of films, under the name "Film": each film with its box speed, starting at the film that is loaded. Turning moves through it and loads nothing. A click loads the film the highlight is on and goes back to the main screen. The settings button goes back to the settings with the film as it was.
- The list of films says where the highlight is, at the right of its top line: the place of the film the knob is on, counted from 1, and how many films the list has, built-in and custom, as "12/42". It follows the highlight. Nothing else shows a place: the settings are short, and the right of their top line is where the EV shows while calibration is open.
- The custom films row opens the list of the four custom films, under the name "Custom": each with its box speed, starting at the first. Turning moves the highlight, and the list joins at its ends. A click on a custom film opens its three numbers under its name, as three rows: "Box speed", "Threshold" and "Exponent". None of them has to be opened: the value the knob is on is highlighted, turning changes it, and a click moves the knob on to the next number and round again, as it does on the main screen. The settings button goes back to the list of custom films, on that film.
- Editing a custom film loads nothing and changes no camera's film, so one can be set up before it is wanted. It is loaded from the list of films like any other. A custom film starts at ISO 100 with no correction.
- On a locked camera the row for which value is set does nothing. Unlock the camera first.
- The fastest speed's row opens like any other, at the shutter speeds from 1/8000 s to 1 s. Turning on gives the next slower speed, as it does for a set time, and stops at the ends. It works on a locked camera too: the lock keeps the knob off the set value on the main screen, and the fastest speed is not the set value. A locked camera's time follows its fastest speed down as any camera's does.
- The aperture's row, "Aperture", shows the camera's aperture and opens like any other, to make it an exact aperture. Turning moves it one whole number to a click, from f/32 to f/1024, and stops at the ends.
  - On a camera whose aperture is below f/32 the row shows the aperture as it is. A turn back does nothing. A turn on takes it to f/32: the first click reaches f/32 and any more go on from it. The row never goes back below f/32; the knob on the main screen does.
  - While the time is the set value the aperture is the result and not the photographer's, so the row shows "--" in place of an aperture and a click does not open it.
  - It works on a locked camera too: the lock keeps the knob off the set value on the main screen, where it could be turned by accident, and this row is the deliberate way to give a pinhole camera its aperture.
  - It is the last of the camera's rows, three after "Set". Three rows show at a time, so "Set", whose value reads "aperture" or "time", and "Aperture", whose value is an f-number, are never on the screen together.
- Calibration moves in tenths of a stop, from −5 to +5. While its row is open, the EV of the held reading shows at the right of the top line, as "EV 15.3". With no reading, or after one that gave no light, nothing shows there.
  - A meter with no calibration stored says so: the row's value is "not set", and never "+0.0" as if someone had set that. Nothing is added to an EV meanwhile.
  - A turn of the open row sets the calibration, counted from nothing added: three clicks on from "not set" are "+0.3". Opening the row and closing it with no turn sets nothing. A meter that needs nothing added is set to that by a click on and a click back, and then shows "+0.0".
  - Nothing on the meter takes a calibration away again. One that is set stays until another is.
- The row before the last shows what the firmware's build is known by. A firmware built at a **release** shows its version, as "v0.3.0". Any other shows the commit it was built from, as a short hash of 7 characters, with a "+" after it if files had changed since that commit. A build that could not tell its commit says "unknown". The row has room for a version up to "v99.99.99". The row cannot be opened. The simulator shows the same for the commit its page was built from.
- The last row, "Diagnostics", opens the **diagnostics screen** on a click. It is described below.
- While a reading is being taken in the settings, "..." or "no sensor" shows at the right of the top line. In the list of films it shows there instead of the film's place meanwhile.
- The settings button is the way back at every level, so leaving the settings from an open row, a list or the diagnostics screen takes two presses, and from a custom film's numbers three.

The diagnostics screen is for building and checking a meter, not for taking photographs. It says what the parts are reporting, so that a miswired control or a sensor that reads low can be told from a setting. It has two pages, each of four lines of the small text, in the places a list has. It opens on the first, and a click of the knob turns the page. The first has the controls:

```
530 lux         EV 14.3
Read *       Settings -
Push - A - B -       +3
Woken by       power-up
```

The second is the sensor's page, with the sensor's own figures for the light on its top line:

```
530 lux         EV 14.3
Counts              947
White              1894
By rule      x1/8 100ms
```

On both pages:

- Top: the light on the sensor in lux, and at the right the EV it makes: with the calibration in it, as an EV has everywhere, and before the film, the rated ISO or compensation come into it. Lux is written to a hundredth under 10, to a tenth under 100 and whole from there, and never as more than six digits. Each of the screen's own readings ends in one of the five ways a reading does, and the top line says which. A light too dark to read reliably shows the lux its counts make, with "too dark" where the EV would be. A full sensor and an unsteady light have no lux: "--" stands for it, with "too bright" or "unsteady" where the EV would be.
- The screen has no name at its top, to leave the line for the light. Each time it is opened it starts afresh: on its first page, with no click counted, its light still to be read, and the sensor read by the meter's own rule. Nothing of it is stored.
- **A click of the knob turns the page**, to the second and back to the first. It changes no setting. The light on the screen goes with the page it was read for, and "..." stands in its place until a reading for the page turned to is in: one is begun at once, unless one by the rule is already being taken, which is carried on.
- **The settings button is the way back** from either page, one level as everywhere: to the list of settings, on the diagnostics' row. It acts as its press begins, like every press.
- **The reading button takes no reading of the meter's own** on either page, and does not put the knob back where it rests.
- **The light is read again and again** while the screen shows, so that the meter can be swept across a lamp. The first reading begins as the screen opens, with "..." in the light's place until it is in. Each one after it begins a second after the one before came in: a little over once a second in ordinary light, and every three and a half seconds or so in the dark, where a reading takes about two and a half. The last light stays on the screen until the next arrives, and nothing says that a reading is under way. With no sensor the top line says "no sensor", for as long as the screen shows.
- These readings are the screen's own. The held reading, and so the result on the main screen, is as it was when the screen is left. Leaving stops them, and gives up one that was being taken.
- **A store that failed is said on the first page**, in its last line, in place of what woke the meter, since both pages are full:

  ```
  530 lux         EV 14.3
  Read -       Settings -
  Push - A - B -        0
  Store            failed
  ```

  It says so from the look at which a store fails until one works, or the meter sleeps, and what woke the meter is then back. A meter that stores shows the line it always had, and nothing says that a store worked. Opening the screen again keeps it. What a store that fails leads to is under "Power and memory".

On the first page:

- Each control as it is at that moment: its name, and after it "\*" while it is closed and "-" while it is open. The reading button ("Read") and the settings button ("Settings") share a line. The next has the knob's push ("Push") and its two turning contacts ("A" and "B"), and at its right the clicks the knob has been turned on this page since the screen opened. A click on adds one and a click back takes one away, so "+3" is three clicks on, and the count stops at 99 either way. A knob left between clicks shows a contact closed and no click.
- Bottom: what woke the meter: "power-up" for the battery being joined or the board reset, "switch" for the power switch, "Read" for the reading button, "knob" for the knob, which is the only other control that can, and "timer".
- Nothing on it is highlighted: the knob is on nothing there.
- **Each control is shown, and changes nothing of the meter's.** A turn changes nothing but the count, and a click only turns the page.
- The settings button is shown too. It leaves as its press begins, so it is seen closed only for the moment before that. What shows that it works is that it leaves, and that it opened the settings on the way in.
- The controls are shown as they are, and not as presses. One that is closed as the screen opens shows as closed: the push of the knob that opened it, until it is let go, and a button that is stuck. A press that began before the screen opened has been spent, as anywhere: the settings button kept pressed from before shows as closed and leaves nothing until it is let go and pressed again. A control shows closed from the first look that finds it so, with no wait for its contacts to settle, so a contact that flickers is seen to.
- The light there is always read by the meter's own rule, as every reading the meter gives a result from is. It is the page a meter is calibrated on.

On the sensor's page:

- "Counts": the sensor's counts that the top line was worked from, from 0 to 65535. They are shown whatever became of the reading, a full sensor's 65535 too: showing them is what the page is for.
- "White": the counts of the sensor's **white channel**, a second channel "which offers a much higher responsivity for a much wider wavelength spectrum" (Vishay's application note, page 12). They are read from a command code of their own, 5 (data sheet, page 7 and page 8, table 6), straight after the counts above and with nothing sent to the sensor between, so they are of the same sensitivity. They are read only while this page shows, and no reading uses them: two of the checks on a built meter want them beside the others ([`research/reading-darker.md`](research/reading-darker.md), section 7).
- Bottom: how the sensor is read, and at its right the sensitivity the counts were taken at, as the gain and the integration time: "x1/8 100ms" is gain 1/8 and 100 ms. "By rule" is the meter's own rule, as everywhere else, and the sensitivity is then the one the reading ended at. "Held at" is the sensor held at that one sensitivity. So the page always says which way it is being read.
- That value is highlighted, as the value of an open row is, because **a turn of the knob there chooses how the sensor is read**: by the rule, where it starts, or held at one of the nine sensitivities a reading can end at, which are the nine in the table under "The light from the sensor". They go from the least sensitive to the most: a click on from the rule is gain 1/8 at 25 ms, then 1/8 at 50 and 100 ms, gain 1/4, 1 and 2 at 100 ms, and gain 2 at 200, 400 and 800 ms, and one more click is the rule again. A click back from the rule is gain 2 and 800 ms, the most sensitive.
- **Held, the sensor is set to that sensitivity and to no other.** The first counts after its rest end the reading, whatever they are: the rule's questions are not asked of them. Too few or too many, the page still shows the lux and the EV those counts make, by the same sums as any reading, with the correction for bright light at the two low gains, and "too dark" under the same lux. All its 16 bits hold, a full sensor, is ordinary there: a sensitive setting in a lit room. The page then shows the counts, 65535, and makes no lux or EV of them: "--" stands for the lux, with "too bright" where the EV would be, which there means too bright for the sensitivity it is held at.
- **A choice takes effect at once.** A reading being taken the other way is given up, one is begun as chosen, and "..." stands for the light and for both counts until it is in. The words at the bottom change with the turn.
- **The choice is for this page alone.** It is not stored, and nothing the meter uses to take a photograph's reading changes: a reading of the meter's own is always by the rule. It goes back to the rule when the page is turned back to the first, so the first page never shows a light read at a held sensitivity, and when the screen is left.
- Before a reading is in, "..." stands for each figure. With no sensor "--" does, under "no sensor", but for a held sensitivity, which the bottom line still names. A sensor that answers for its counts and not for its white channel has stopped answering part way, and is said to be missing.
- Left off, of what such a screen could show:
  - The power switch. The screen shows only while the switch is at on, and switching off takes effect at once there as everywhere.
  - Whether the meter started from its stored settings or as new, and the stored block's layout number. There was no room to say either plainly, and a setting that is still there after the battery has been taken off says the first.
  - The other fifteen of the sensor's twenty-four sensitivities, which no steady reading ends at.
  - The firmware's commit, which is the row above.

When the meter is switched on it first shows the **switch-on picture**, and nothing else:

```
(the mark)     1234abc
lightmeat
```

- The mark is in the top left corner, 44 dots wide and 37 tall. The screen has one colour, so it is the mark's one-colour form: the slab is lit, and the bone and the line of fat are cut out of it ([`brand.md`](brand.md)). Its dots are made by `tools/draw_mark.py` from the shapes that `docs/mark.svg` is drawn from, and `tools/check.sh` fails if the firmware holds other dots.
- The firmware's commit, or its version if it was built at a release, is at the right of the top line, small: the same text as its row of the settings, "unknown" included.
- The name, "lightmeat", is under the mark, large, where a result goes.

The picture uses the two sizes of text and the places the main screen has, and nothing on it is highlighted. It is the one place the mark is on the meter's screen. When it shows, for how long, and what the controls do meanwhile are under "Power and memory".

The simulator's page gives a screen reader the screen as one line of words: each piece that says something, in reading order, with a comma after it. A row of a list is one piece, its name and then its value, if it has one. The row the knob is on is followed by "(highlighted)", or by "(open)" when only its value is highlighted and turning changes it: once a click has opened it, and in a custom film's numbers. The diagnostics screen is given the same way, each of its lines under the light as one piece. On its first page none of them is said to be highlighted: "530 lux, EV 14.3, Read \* Settings -, Push - A - B - +3, Woken by power-up,". A meter whose last store failed has "Store failed," as the last of them. On its second the last is said to be open, since a turn changes it: "530 lux, EV 14.3, Counts 947, White 1894, By rule x1/8 100ms (open),". The switch-on picture is given as its name and then its commit or version, which is named as its row of the settings names it: "lightmeat, Firmware 1234abc,". A dark screen has no words, so in its place the page says "The meter is asleep." or "The meter is switched off." The second is also shown, beside the page's power switch, for as long as the meter is off, so that a dark screen is not taken for a meter that is asleep or broken.

Changing which value is set starts from the result. When the last reading gave a result, the new set value is that result, moved to the nearest value that can be set: changing to setting the time gives the result's time, and changing to setting the aperture gives the result's aperture. So the exposure stays right for the light and only what the photographer controls changes. The two values can move a little as they change places. The times that can be set are a full stop apart, so the new set time can be up to half a stop from the result's time, and the aperture then worked out for it is that far from the one that was set. A result's aperture is on its scale already, so changing to setting the aperture takes it as it is. A result longer than 60 s gives 60 s, and a result that has stopped at the camera's fastest speed gives that speed. With no reading, when the last reading gave no light ("too dark", "too bright" or "unsteady"), or when the result is "too long", the new set value is the camera's last value of that kind, which for an aperture may be an exact one. The result's aperture never is: it is one on the scale.

The settings are a first version, to be refined once they can be tried on the real meter.

The same for someone using the meter, with each piece of the screen labelled, is in [`using.md`](using.md). Its pictures are drawn by `tools/draw_screens.py`, which runs this code on a computer and draws each screen with the meter's drawing code; `tools/check.sh` fails when one is no longer what the code draws.

### Power and memory

- The meter sleeps after 60 seconds untouched, and after 5 minutes in the two places where it is being checked against something else: while calibration's row is open, and while the diagnostics screen shows. The time a reading takes does not count. A setting can stop it sleeping at all.
- On the diagnostics screen, on either page, where using a control is the point, a touch is what it is everywhere: a press as it begins, the reading button's too, and a click of the knob. A control kept closed is not one, nor is a turning contact that closes with no click, nor are the screen's own readings, however long they take.
- The reading button wakes it and takes a reading in the same press. The knob wakes it and changes nothing. The settings button does not wake it. After waking, the controls do nothing until every one of them has been let go, the settings button too, or 2 seconds have passed. A press still going on then does nothing either, however long it lasts: that control has to be let go and pressed again.
- A press is a touch when it begins, not for as long as it lasts. So a control kept pressed does not keep the meter awake: it sleeps 60 seconds after the press began.
- A control that is stuck closed when the meter goes to sleep, such as a button pressed in a bag, is left out of the controls that can wake it, so it cannot keep the meter awake. It stays left out until something else wakes the meter.
- If every control that can wake it is closed when it goes to sleep, nothing could wake it, so it wakes by itself after 10 seconds. If they are all still closed it sleeps again at once, without lighting the screen.
- Waking by itself is the meter looking again, and it lights the screen only for someone using it. If it finds no control closed it sleeps again at once too, this time on its controls. If it finds some closed and some not, it wakes as a control would have woken it, and shows its screen.
- **The meter does not sleep with nothing to wake it.** Each way of waking has to be armed before a sleep: the controls, the timer and the power switch. The chip can refuse to arm any of them, and a meter asleep with none armed is woken only by the board's Reset button, inside the case. So the meter is told which were armed, and where one was not it has the timer armed in its place, at the same 10 seconds:
  - **The controls cannot be armed.** The meter sleeps on the timer, and wakes by itself every 10 seconds. Finding no control held, it sleeps again at once without lighting the screen, and has its controls tried again. A control that is held when it looks wakes it. So such a meter is woken by holding a control for up to 10 seconds.
  - **The power switch cannot be armed, on a meter that is asleep.** Its controls wake it as ever, and the timer is armed beside them, so that within 10 seconds of being switched off it finds the switch at off for itself.
  - **The power switch cannot be armed, on a meter that is switched off.** The timer is armed in its place. The meter is off all the same: it looks every 10 seconds, lights nothing, and is off again while the switch is at off. When it finds the switch at on, nobody is using a control, so it sleeps as a meter left alone does and a control wakes it; it does not show the switch-on picture.
  - **The timer cannot be armed.** It is asked for only when every control is closed, and there is nothing to put in its place. The meter sleeps on the power switch alone.
  - **Nothing can be armed.** The meter does not sleep. It restarts, as the Reset button restarts it: it starts again as it was last stored, told that it was powered up, and shows the switch-on picture. A restart sets the chip's pins and its ways of waking up afresh. If nothing can be armed then either, the meter restarts each time it would have slept, every 60 seconds when left alone: it is awake all the while, as a meter set never to sleep is, and the picture each minute says that something is wrong. Switched off, it has nowhere to wait, and restarts over and over with the screen dark until it is switched on. That flattens the battery in hours. It was chosen over a sleep that nothing ends, which keeps the battery and loses the meter until its case is opened.

  Where two of them cannot be armed the same rule holds: the timer is asked for in place of whatever was not armed, unless the sleep had asked for it already, and the meter sleeps on whatever is armed. So with the controls and the timer both refused it sleeps on the power switch alone, with the power switch and the timer both refused on its controls alone, and with the controls and the power switch both refused on the timer alone.

  A meter that looks every 10 seconds cannot tell a control that is stuck closed from one that is held to wake it. So where the timer stands in for the controls or the power switch, a control stuck closed, such as a button pressed in a bag, wakes the meter at each look, and it is lit for most of the time until the control is let go: the rule that a stuck control cannot keep the meter awake holds only where the controls and the power switch are armed.

  None of these is expected on a meter built as the wiring has it: the chip refuses a pin that cannot wake it, and every pin here can.
- It wakes as it was: same camera, film, settings, calibration and held reading. A reading that ended as "too dark", "too bright" or "unsteady" is not stored, and the meter wakes from it with no reading, showing "--". It always wakes on the main screen, even if it went to sleep in the settings, and with the knob where it rests, wherever it was: on the set value, or on compensation for a locked camera. The knob's place is not stored. Each camera's lock is, and so is its fastest speed. An exact aperture wakes as the number it was: f/300 wakes as f/300.
- A loaded film is stored by its name. If the stored name is one the firmware does not know, as after a film is renamed, the camera is treated as if the first film had just been loaded: that film, the rated ISO at its box speed, and compensation as it was. See [ADR 0005](adr/0005-a-stored-film-is-its-name.md).
- The meter stores two blocks, each under a name of its own and each with its own check: its settings, with the cameras, the custom films, the sleep setting and the held reading, under "meter", and its calibration under "calibration". Nothing done to one reaches the other. Why is in [ADR 0009](adr/0009-calibration-is-stored-apart-and-the-settings-stay-one-block.md).
- What it stored is not trusted when it wakes. If the settings' block is damaged, incomplete or left by a firmware with a different layout, the meter starts as new, but for its calibration, which is as it was; settings are not carried across a change of layout. A single stored value that is off its scale is moved onto it, at the nearest end. One that is not a finite number, or a set time or a fastest speed of zero or less, is replaced by a new meter's value. A stored time faster than its camera's fastest speed is brought to that speed. A stored aperture is trusted only as far as the meter could have made it: from f/32 to f/1024 a whole number is kept as it is, and one that is not whole goes to the nearest whole number; below f/32 one that is not on the scale goes to the nearest that is. A stored light is a reading only where a reading could have given it, from the floor to a count short of a full sensor at the least sensitive setting (see "The light from the sensor"): any other wakes as no reading. Taking the calibration out of the block changed what it holds, so its layout number went from 5 to 6, and settings stored before that are not read. Storing only a light the meter stands behind did not change what it holds, so the number stayed at 6.
- The calibration's block is trusted less than a setting is. One that is damaged or incomplete, or whose figure is not one of the scale's, from −5 to +5 in tenths, is no calibration: the meter says "not set". A figure off the scale is not moved onto it, since a calibration nobody set would be a wrong reading with nothing to say so. Memory that was wiped, to zeros or to ones, is no calibration either, and never +0.0.
- The calibration's block is written only when the calibration is set to another figure: 3 seconds after the last touch, or before the meter sleeps or is switched off if that comes first, as a setting is. Storing a camera's settings, sleeping, waking and switching off and on do not write it. A meter that was never calibrated has no such block, and a block that cannot be read is left as it is until a calibration is set.
- **A store that fails is known, and tried again.** The board's memory says whether it stored each block, and the meter takes itself to be stored only when the memory holds both blocks as the meter is. A try that fails is followed by another 10 seconds later, and each failure after that doubles the wait: 20 seconds, then 40, and so on, as far as 2,621,440 seconds, a little over 30 days, where it stays. So a fault that passes is caught soon, and a memory that has stopped storing is not worn out by being tried: three tries in the minute a meter is awake, five in the 5 minutes it stays awake where it is being checked, and about thirty in a year for one that is never let sleep. A try still waits for 3 seconds after the last touch, and a touch does not bring one forward. A block that was stored is not written again while the other is tried.
- The meter does not wait on a memory that will not store. When it is time to sleep, or it is switched off, it tries once more, whatever wait it was in, and then sleeps or is off whether that worked or not: a meter that never slept would flatten its battery. It wakes with each block as that block was last stored, since a block is stored whole or not at all.
- A meter whose last store failed says so on the first page of its diagnostics screen, until a store works or the meter sleeps. A meter that wakes is as it was last stored, and knows nothing of a store that failed before it slept: it says so again only when a store next fails, which is when something is next changed. A memory that could not be opened when the meter started gives no block and stores none. Such a meter starts as new, with no calibration, its first store fails as any other does, and it says so in the same place.
- A meter that starts switched off, or that wakes by itself and sleeps again at once, stores nothing: nothing has changed since it was last stored.
- The meter has a **power switch**. The firmware reads it; it does not cut the battery off. Switched off, the meter is in a sleep that only the switch ends. See [ADR 0006](adr/0006-the-power-switch-is-read-by-the-firmware.md).
- Switching off takes effect at once, wherever the meter is, in the middle of a reading or in the settings too. The meter stores what has changed, without waiting its 3 seconds, darkens the screen and sleeps. A reading that was being taken is given up, and the reading before it is kept.
- Switched off, no button and no turn of the knob does anything, however it is used.
- A meter switched off while it is asleep is woken by the switch, lights nothing, and is off from then on. So is a meter that is powered up or reset while switched off.
- Switching on starts the meter as waking does: as it was, with the knob where it rests, and on the main screen once the switch-on picture has shown. The meter is told that the switch started it, as it is told when the reading button, another control or the timer did, and its diagnostics screen says which.
- Switched on, the meter shows the switch-on picture first, for 1 second, and then the main screen. Joining the battery or resetting the board with the switch at on is switching on too, and so is loading the simulator's page. Waking from sleep never shows the picture: a woken meter shows its screen at once.
- A control used while the picture shows ends it at once and does what it does on the main screen: the reading button takes a reading, a turn changes the value the knob rests on, a click moves the knob on, and the settings button opens the settings. So the picture never costs a press or a turn, and what a control does never depends on whether the picture's second was over.
- The rule for the controls after waking holds after switching on: they do nothing until every one of them has been let go or 2 seconds have passed, a press still going on then does nothing, and a turn made in that time is dropped. None of that is a control being used, so a button pressed as the meter is switched on does not end the picture. The picture ends by the clock all the same, after its 1 second, while that press is still being waited for.
- The picture's second does not count towards sleep: a meter switched on and left alone sleeps 60 seconds after the picture ends. A control used while it shows is a touch like any other, and the 60 seconds run from that.
- Switching off while the picture shows takes effect at once, as anywhere else. Switched on again, the meter shows the picture again for its whole second.
- Left switched on, it sleeps and wakes as above.
- The battery charges whichever way the switch is, since the cell is always joined to the board.

### Calibration

Each unit needs **calibration** once: a single adjustment in stops, stored on the meter. It is set by reading one matt, neutral, evenly lit surface with the meter and with a **reference**, once, in daylight, and adjusting until the meter's **EV** is the reference's, corrected for the reference's constant. The readings are taken on the diagnostics screen, which shows the EV of its own readings with the calibration in it, and where a turn of the knob changes nothing. The calibration row is opened only to set the figure. That row, while it is open, is the only place the EV of the held reading is shown.

- **The reference is the best of four, ranked.** First a hand-held meter known to be good, reading reflected light. Then a lux meter with a card of known reflectance, in light of 500 lux or more: it is the only reference that does not lean on another exposure meter, and it is too coarse in dim light. Then a camera's own meter, on a surface that fills its frame. Last a phone metering app: the one test of such apps that was found had one phone two thirds of a stop under a real meter and another two stops over, so the build guide names an app only with that warning. The meter can be no better than its reference.
- **Every meter is calibrated to K = 12.5**, the constant its sum is built to, and not to whatever its reference was built to. Where the reference's maker states another constant, log2(the reference's K ÷ 12.5) is added to the reference's EV before the two are compared. For a reference built to K = 14 that is 0.16: the calibrated meter shows 0.16 EV more than it, and so gives 0.16 stop less exposure. Where no constant is stated nothing is allowed for.
- **A lean seen on film does not go into calibration.** Where a film, a developer or a camera wants more or less exposure than the meter gives, that is given with the rated ISO or with compensation, which belong to the camera and the roll. Calibration stays what makes the meter agree with K = 12.5, so that two meters mean the same thing. The research's film check ([`docs/research/calibration.md`](research/calibration.md), section 8) says to turn calibration; that part of it is not followed.
- **The surface is read at about EV 12 to 13.** That is above the last change of the sensor's sensitivity short of full sun, and below where its correction for bright light is worth more than 0.03 stop, which is 232 lux on the sensor, EV 13.1. The change is at EV 11.0 with calibration at zero (see "The light from the sensor") and moves with the calibration figure, which is expected to be under +0.8, so EV 12 is above it on any meter that is as expected. The research gave EV 10 to 12, for a 45° tube and for the library the meter then read through.
- **The target is a pass mark.** In daylight the meter is to be within 0.3 stop of the reference from EV 4, the bottom of the main range, to EV 16, and within 0.5 stop below EV 4, the dark end. In tungsten light it is to be within 0.5 stop. Above EV 16 the difference is written down and not marked. A third of a stop is as close as two good meters agree, so it is as tight as a builder's reference can show, and it is tightened when a better reference allows.
- **Whether a meter meets it is found by checking it**: nine stations from full sun to the dark end, seven in daylight and two in tungsten light, three readings at each, and ten readings with the tube covered. The steps, the stations and what passes are in the build guide, under "Checking the meter".
- **A record is kept for each meter**: the firmware's version, the tube, the reference and its constant, the calibration figure, and each station with whether it passed. The blank record is [`docs/validation/record.md`](validation/record.md), and the project's own meters' records are kept beside it.
- **A calibrated meter is calibrated to one firmware.** A change to the sum from lux to EV, or to how the sensor is read, can move every reading, and a meter updated across it is wrong by that much until it is calibrated again. Such a change is marked as a breaking change and says how far a reading moves, so the release's change list says it first, and the build guide's "After a change" sends a builder there. A test, `test/test_readings`, holds still the EV the meter makes of a table of the sensor's counts, at every sensitivity a reading in a steady light ends at, so that none moves unnoticed. The rule is in [`CONTRIBUTING.md`](../CONTRIBUTING.md#a-change-that-moves-a-reading). The table is worked from the sensor maker's figures; the first meter's record joins it once a meter has been built and checked ([#7](https://github.com/laoist/lightmeat/issues/7)).
- **It is stored apart from the settings**, under its own name and with its own check, and nothing the meter does but setting it changes it: a firmware that stores the settings in another layout, a damaged settings block and a meter that starts as new all leave it as it was. The meter writes it only when it is set, and never when it stores a camera's settings. The board's memory keeps both blocks in one place, and may itself move the calibration's block when it clears a page that stores of the settings have filled: see the known risks. A meter that has none says "not set" in its row and adds nothing, and one whose stored calibration cannot be trusted has none. See "Power and memory" and [ADR 0009](adr/0009-calibration-is-stored-apart-and-the-settings-stay-one-block.md).
- **Nothing is stored for the dark end.** One adjustment is all the meter has. The record's covered readings are how it will be known whether a stored dark reading is worth adding.

Where each of these comes from is in [`docs/research/calibration.md`](research/calibration.md), which was written for a 45° tube: its EV 3 is EV 4 here.

The sum that turns the light on the sensor into an EV is for the 30° tube: a scene of luminance L fills its cone with π × L × sin²(15°) lux, and 2^EV = L × 100 ÷ 12.5, so 2^EV = lux × 38.01 and one lux is EV 5.25. Calibration takes up whatever the real tube and sensor do differently. It belongs to the meter with its tube, so a meter given another tube is calibrated again; see "Case".

### The light from the sensor

The meter takes the light from its sensor by the sensor maker's own rule, and by no library. The rule is the flow chart in Vishay's application note for the VEML7700 ("Designing the VEML7700 Into an Application", document 84323, revision 06-Mar-2025: Fig. 23 on page 21, and its words on page 9), with the figures of the data sheet (document 84286, rev. 1.8, 28-Nov-2024). It is the project's own code, in `lib/sensor`, with the page of each figure beside it, and it is tested on a computer against a stand-in for the sensor. "Gain" is how much the sensor amplifies what it collects, "integration time" is how long it collects for, the two together are its sensitivity, and a "count" is one step of the number it gives.

- **A reading starts at the least gain, 1/8, with 100 ms**, so that no light is too much for it.
- **With 100 counts or fewer it goes to a more sensitive setting**: more gain first, a step at a time to 1/4, 1 and 2, and then at gain 2 a longer time, a step at a time to 200, 400 and 800 ms. **With more than 10 000 counts it goes to a shorter time**, 50 ms and then 25. Anything between is the reading. At gain 2 and 800 ms, and at 25 ms, there is nowhere further to go, and the counts there end the reading however few or many they are.
- **For every change the sensor is shut down, set, switched on and rested** before its counts are taken. The rest is 2.5 ms for the sensor to start and 1.3 integration times, since Vishay gives the time a tolerance of 30 %: 0.13 s at 100 ms, and 1.04 s at 800 ms. Its power saving mode is kept off, since with it the sensor refreshes its counts only every 600 ms or more. Nothing waits meanwhile: the meter goes on looking at its controls.
- **Counts become lux by the data sheet's figure**: 0.0042 lux a count at gain 2 and 800 ms, and twice that for each halving of the gain or of the time.
- **At gains 1/8 and 1/4 Vishay's correction for bright light is applied**, where the sensor's counts fall behind the light: lux = 6.0135e-13 x⁴ − 9.3924e-9 x³ + 8.1488e-5 x² + 1.0023 x, with x the lux by the counts. Behind the 30° tube it adds 0.01 stop at EV 11, 0.09 at EV 15 and 0.23 at EV 17. At gains 1 and 2 nothing is corrected.
- **Fewer than 15 counts at the most sensitive setting are too dark to read**; see "Low-light floor" under the known risks.
- **A full sensor is never read as a light.** The sensor counts to 65 535 and stops, so a sensor that counts that many has that much light on it or more, by an amount nobody knows. Vishay gives what all the counts are worth at each setting as its "maximum possible illumination" (application note, page 5, the table), and says of one of them that it is the most "before saturation occurs" (page 9). At the least sensitive setting, gain 1/8 and 25 ms, there is nowhere less sensitive to go, and the reading is "too bright". That is 65 535 × 2.1504 = 140 926 lux by Vishay's table, the data sheet's "detectable maximum illuminance" of 140 000 lux "with ALS_GAIN = x 1/8, ALS_IT = 25 ms" (page 2), and behind the 30° tube a scene of EV 22.4: log2(140 926 × 38.01). At any other setting a full sensor is no reading, and the rule goes to a less sensitive one, as it does for any counts that are too many.
- **Counts are in range at their own sensitivity** where the rule asks for no others: more than 100 of them, or at gain 2 and 800 ms 15 or more; no more than 10 000, or at 25 ms any short of full; and at gain 1 or 2 no more than 100 lux by the table. Such counts are a light the meter stands behind. This is the one definition, and `lib/sensor` has it once.

Where the sensitivity changes, as the scene's EV at ISO 100 behind an ideal 30° tube with calibration at zero. With calibration at c, each moves by c. The top row alone is by Vishay's table with no correction, since no lux is made of a full sensor: see "The top of the range" under the known risks for what the meter shows just under it.

| Scene | Lux on the sensor | Gain | Integration time | Counts | Corrected |
|---|---|---|---|---|---|
| EV 22.4 by Vishay's table, or more | 140 926 by Vishay's table, or more | 1/8 | 25 ms | 65 535: a full sensor | "too bright" |
| above EV 19.3 | over 16 600 | 1/8 | 25 ms | 5 000 to 65 534 | yes |
| EV 18.0 to 19.3 | 6 790 to 16 600 | 1/8 | 50 ms | 5 000 to 10 000 | yes |
| EV 11.0 to 18.0 | 54 to 6 790 | 1/8 | 100 ms | 101 to 10 000 | yes |
| EV 10.0 to 11.0 | 27 to 54 | 1/4 | 100 ms | 101 to 200 | yes |
| EV 8.0 to 10.0 | 6.7 to 27 | 1 | 100 ms | 101 to 400 | no |
| EV 7.0 to 8.0 | 3.4 to 6.7 | 2 | 100 ms | 101 to 200 | no |
| EV 6.0 to 7.0 | 1.7 to 3.4 | 2 | 200 ms | 101 to 200 | no |
| EV 5.0 to 6.0 | 0.84 to 1.7 | 2 | 400 ms | 101 to 200 | no |
| EV 1.3 to 5.0 | 0.063 to 0.84 | 2 | 800 ms | 15 to 200 | no |
| under EV 1.3 | under 0.063 | 2 | 800 ms | under 15 | "too dark" |

Every reading the meter gives a result from is taken this way. One thing is not: the diagnostics screen's second page can hold the sensor at one of those nine sensitivities and show its counts as they come, for checking a built meter. That is for that page alone, and is described under "Screen and controls". The sensor's second channel, the white channel, is read for that page too, and for nothing else.

Three things in the rule are not in Vishay's chart, which is drawn for a steady light and for a sensor that is never full. The first two are for a light that changes while it is read, as when the meter is swung from a shadow to the sky:

- **Counts at gain 1 or 2 that come to more than 100 lux start the reading again**, at gain 1/8 and 100 ms. Vishay says those two gains "should not be used" above 100 lux, where the sensor stops being straight, and a steady light never has them above 27. Its chart would shorten the time and keep the gain.
- **A reading takes fourteen counts at most, and the fourteenth are a light only where they are in range at their own sensitivity.** A steady light needs seven at most, and a light that changes once needs fourteen at most. A light that never steadies, a strobe say, would otherwise keep the meter reading for ever. The fourteenth counts are asked what any counts are. In range, they are a light. At the two ends they are "too dark" or "too bright", as any counts there are. Where the rule would go on from them there is no further try, and the reading is "unsteady". No average of the fourteen is taken.
- **A full sensor at gain 1/4 and 25 ms goes to gain 1/8.** The chart ends every reading at 25 ms, whatever its counts. Only a light that changes has gain 1/4 there.

Where Vishay's papers disagree, and what the meter follows:

- **What a count is worth.** The data sheet's current revision gives 0.0042 lux a count at the most sensitive setting, in three places, and so does the table in the current note. The note of 2019 gave 0.0036, and the current note still has sums left from it in its words: "for just 1 lx, 35 counts" at gain 2 and 100 ms (page 6), which is 0.0036; "200 counts x 0.2688 ... 46 lx" (page 9), which is 53.8 by its own table and 46 at 0.0036; and a range that starts at 0.007 lx (page 20). The data sheet is followed: it is the sensor's specification, and the note's own table and worked example agree with it.
- **Which readings are corrected.** The note says "when using GAIN level 1/4 and 1/8 the correction formula should be used" (page 5), and fits the formula at those two gains (Fig. 9). Its chart's arrows lead every reading of more than 100 counts to the formula, whatever the gain, while the chart's own labels on that path say gain 1/8; and its table says the formula is for more than 1000 lux. The meter corrects at gains 1/8 and 1/4 and not at 1 and 2. The readings in question are of 27 lux and less, where the formula changes the light by under half of one percent.
- **How the chart comes out of its loop for bright light.** As drawn, it shortens the time and asks again whether the counts are over 10 000 without reading them again. The meter reads them again at the shorter time, which is what the words describe.

## Build

| Part | Choice | Why |
|---|---|---|
| Sensor | VEML7700 breakout | Reported to be what KEKS uses; the only sensor seen working in a shoe meter |
| Board | Seeed XIAO ESP32-S3, wireless off | 21 × 18 mm, built-in battery charger, 13 µA measured asleep |
| Screen | 0.96" SSD1306 OLED | Small, cheap, used by comparable open projects |
| Battery | 400 mAh or larger rechargeable cell | Charged through the board's USB-C port |
| Controls | One reading button, one clickable rotary knob, one settings button | Turn to change a value, click for the next field, and a button of its own for the settings, so that nothing depends on how long a press lasts; see [`docs/research/controls-and-screen.md`](research/controls-and-screen.md) |
| Power switch | A small slide switch with three legs, read by the firmware | Off is sleep, so the battery charges whichever way the switch is; see [ADR 0006](adr/0006-the-power-switch-is-read-by-the-firmware.md) |
| Case | 3D printed in matte black PETG, modelled in OpenSCAD | The model is a text file in the repo with every dimension a named number, so it can be changed and rebuilt |
| Firmware | C++ on Arduino, built with PlatformIO | Exposure and reciprocity sums are kept free of hardware and tested on a computer |
| Screen library | U8g2 | Its core is plain C that also runs on a computer and in a browser, so the drawing is tested and simulated dot for dot |
| Sensor driver | The project's own, in `lib/sensor`: no library | How a reading is taken decides how true it is, so it is written from Vishay's data sheet and application note, with each figure's source beside it, and tested on a computer; see "The light from the sensor" and [ADR 0008](adr/0008-the-meter-takes-its-reading-by-its-own-rule.md) |
| Simulator | The firmware's own code compiled for the browser, published with GitHub Pages | The design can be tried before the parts exist; see [ADR 0003](adr/0003-one-codebase-for-board-tests-and-simulator.md) |

The firmware is told what it is known by as it is built: its version if it is built at a release, and otherwise its commit. `tools/commit.py` asks git for it; PlatformIO runs that before it builds for the board, and `web/build.sh` before it builds the simulator. The tests are built with a stand-in, so that what they expect does not change with each commit, and so are the pictures in the guide to using the meter.

The tests are run twice: built plainly, which is the build the firmware is nearest to, and built again with the compiler's address and undefined-behaviour sanitizers, where a read or a write outside what is the program's, and much of what the language leaves undefined, fails the run. The simulator's adapter, `web/sim.cpp`, is among what is tested both ways: it is built for a computer with a stand-in for Emscripten's header and has tests of its own, so it is checked wherever the tests run and not only where the simulator is built. How to run them is in [`CONTRIBUTING.md`](../CONTRIBUTING.md).

Releases are numbered, and made by [release-please](https://github.com/googleapis/release-please) from the titles of the commits on `main`, which say what kind of change each is. The version is in `version.txt`, and what changed in each release is in [`CHANGELOG.md`](../CHANGELOG.md). A release is the commit on `main` that raised the version in `version.txt`, so a build is at a release when it is made from that commit with no file changed since: the commit says so by itself, without its tag. A build that cannot be sure shows its commit. Each release has the firmware built from it, `firmware.bin`, attached, with its licence, the notices of what it is built from, the source of the Arduino core that is in it and the script PlatformIO built that core with. Versions stay under 1.0.0 until a meter has been built from this repo and measured. How a commit's title is written and how a release is made are in [`CONTRIBUTING.md`](../CONTRIBUTING.md).

### Wiring

| Part | Board pin | Why this pin |
|---|---|---|
| Screen and sensor, data (SDA) | D4 | The board's default I2C data pin |
| Screen and sensor, clock (SCL) | D5 | The board's default I2C clock pin |
| Reading button | D0 | Can wake the board from sleep |
| Knob, turning contact A | D1 | Can wake the board from sleep |
| Knob, turning contact B | D3 | Can wake the board from sleep |
| Knob, push | D8 | Can wake the board from sleep |
| Settings button | D7 | Does not have to wake the board, so it takes a pin that cannot |
| Power switch, middle leg | D9 | Can wake the board from sleep |
| Power switch, its two ends | 3V3 and GND | The end joined to 3V3 is on |
| Screen and sensor power | 3V3 and GND | |
| Battery | The two pads under the board | Negative is the pad nearest the USB port |

The same wiring as a picture is in [`wiring.svg`](wiring.svg), drawn by `tools/draw_wiring.py`.

Each button, and each contact of the knob, joins its pin to GND when closed and relies on the board's built-in pull-up resistors, so no other parts are needed. The power switch is a changeover switch: its middle leg is on D9 and its ends are on 3V3 and GND, so the pin is always held one way or the other: it needs no resistor and draws nothing in either position. The board's pull-up on D9 is on only while the switch is at 3V3, where it draws nothing; it is there so that a board with nothing on D9, such as a bare one, takes itself to be switched on. D2 is left free because the chip reads it at power-up. D6 is left free because it cannot wake the board and is the chip's serial transmit pin, which a pressed switch would join to GND. D7 cannot wake the board either, but it is the chip's serial receive pin, an input, so a switch can go there. D10 is left free: it is kept for a possible battery warning.

The meter's state is stored in the board's flash memory 3 seconds after the last change, and again before it sleeps or is switched off, so it survives a flat or disconnected battery even when the meter is set never to sleep. It is two blocks, the settings and the calibration, each written only when it has changed: see "Power and memory".

### Case

The case is a flat slab, wider than tall, about 65 × 40 × 20 mm; it is a prototype, so larger is acceptable. It is held in the hand or sits in a camera's flash shoe.

- **Front face**, which points at the scene: the sensor in the middle, behind the **tube**.
- **Back face**, which points at the user: the screen on the left, the knob at the upper right and the reading button at the lower right. The settings button goes here too, but the model has no hole for it yet: where it goes, and how it is told from the reading button by touch, belongs to the case's design ([#19](https://github.com/laoist/lightmeat/issues/19)).
- The power switch needs a slot, which the model does not have yet either. Where it goes belongs to the case's design too ([#19](https://github.com/laoist/lightmeat/issues/19)).
- The tube is a separate plug pressed into the front, open with no window, black with a ridged inner wall, so that it reflects as little as it can.
- **The meter's tube is 30°**: a 6 mm bore, about 11.2 mm long. Its length is measured from its mouth to the sensor's sensitive part, not to the face of the sensor board, and its bore is centred on that part, which Vishay's drawing puts 0.45 mm from the middle of the sensor's package. By its shape it gives the sensor's full response inside 28° and none outside 32°.
- **A 45° tube is the second**, for pinhole cameras, which see far more than either angle, and for dim light. It has the same 6 mm bore and is about 7.2 mm long. It passes 1.13 stops more light, so it reads about a stop darker: down to about EV 0.1, where the 30° tube stops at about EV 1.3.
- The meter has no setting for its tube, and its sum is for the 30° one. With the 45° tube fitted it reads about 1.1 stops high until it is calibrated again, so swapping tubes means calibrating again.
- The screen sits in an open cut-out, its glass about a millimetre below the surface.
- The USB-C port comes out of the left edge, looking at the screen.
- The **shoe foot** screws onto the bottom edge with two M2 screws and comes off for use in the hand.
- There is a lanyard eye at a rear corner.
- The two halves are joined by four M2 self-tapping screws into printed posts.
- The first print has no printed labels.

The model is [`case/lightmeat.scad`](../case/lightmeat.scad): four parts, which are the tray (front face and walls), the lid (back face), the tube and the shoe foot. `case/build.sh` exports them for printing. The tube's length follows from its bore and the metering angle, as half the bore over the tangent of half the angle: a 6 mm bore is 11.2 mm long at 30° and 7.2 mm at 45°. The model still draws the 45° tube, and measures its length to the face of the sensor board. A case that holds the 30° tube, which is 4 mm longer, belongs to the case's design ([#27](https://github.com/laoist/lightmeat/issues/27)). The model is 76 × 44 × 24 mm, a little thicker than first planned, so that the knob's body clears the battery.

How to build one, step by step, with what to buy and what it costs, is in [`build.md`](build.md).

Licence: GPL 3.0 or later for the firmware, the simulator, the tests and the tools; CERN OHL-S 2.0 for the design of the case and the wiring, which takes in the build guide; CC BY-SA 4.0 for the other documents and pictures. Every file states its own, and `tools/check.sh` fails if one does not: the rule is in [`CONTRIBUTING.md`](../CONTRIBUTING.md#licences). What a built firmware and the simulator hold of other people's work is listed in [`THIRD-PARTY-NOTICES.md`](../THIRD-PARTY-NOTICES.md), with each part's own licence and notice. It goes with every release and with the simulator's page, and `tools/check.sh` fails if it is not for the versions the build pins; with `--all` it also fails if the built firmware links a library the notices do not name, or, where Emscripten is installed, the built simulator does. Every part of the firmware is built from source that is published: the build keeps out Espressif's radio coexistence library, which has none and which a meter that starts no radio does not need (`tools/unlink.py`), and each release attaches the source of the Arduino core, as its licence asks, with the script PlatformIO built it with. How each part was read is in [`docs/research/third-party.md`](research/third-party.md).

## Known risks

None of these has been measured on real parts.

- **Low-light floor.** The Vishay datasheet (rev 1.8) gives the VEML7700 a typical dark offset of 3 counts at its most sensitive setting, where one count is 0.0042 lux: counts that are there with no light. The meter calls a reading too dark with fewer than 15 counts there, because under that the offset is more than a third of a stop of the reading: of 15 counts it is log2(15 ÷ 12) = 0.32 stop, and of 14 it is 0.35. The limit is a number of counts, since that is what the offset is, and 15 of them are 0.063 lux. It is on the light at the sensor, so what it means in the scene follows the tube. Behind an ideal 30° tube 0.063 lux is about EV 1.3 at ISO 100: log2(0.063 × 38.01). Behind a 45° one it is about EV 0.1. So the 30° tube costs about a stop of reach in the dark against a 45° one, 1.13 stops by the sum, and the 45° tube is the answer for dim light. At f/256 and ISO 100, EV 1.3 is already a metered time of seven and a half hours, so this covers pinhole use. It limits night-time use with a lens: an f/2 lens at ISO 100 wants 1.7 seconds at EV 1.3 and 4 at EV 0, and the meter with its 30° tube reads the first and not the second. The offset is the data sheet's typical figure, with no least and no most, and is to be measured on a real sensor behind its tube. If the floor matters, the first answer is to use this sensor better, and a change of part is chosen on the bench and not on paper: [`docs/research/reading-darker.md`](research/reading-darker.md) and [#52](https://github.com/laoist/lightmeat/issues/52).
- **Slow readings in the dark.** The meter tries each of the sensor's sensitivities in turn and rests the sensor after each change, so a reading in very low light goes through seven of them and takes about two and a half seconds: 2.37 by the rule's own rests, which are four of 134 ms and then 264, 524 and 1044. In ordinary light it needs one, and takes about 0.13 seconds. The simulator, which looks at its controls every 10 ms or so, takes a little longer: 0.15 and 2.5 seconds. A light that changes while it is read takes longer, and one that never steadies ends the reading at its fourteenth counts, as "unsteady" unless those are a fair reading by themselves, which is 15 seconds at the very most. Nothing else waits meanwhile: a meter switched off in the middle of a reading goes off at once, and the diagnostics screen shows its controls all the while. These times are sums and are to be measured on a built meter ([#7](https://github.com/laoist/lightmeat/issues/7)).
- **The sensor's rest.** The rest after each change of sensitivity is a sum of three of Vishay's figures, the 2.5 ms, the integration time and its 30 %, which Vishay nowhere adds up itself, and it has not been tried on a sensor. If counts taken after it were still those of the sensitivity before, the meter would take them for the new one, and a reading would jump where the sensitivity changes: at EV 5, 6, 7, 8, 10, 11 and 18, with calibration at zero. The library the meter used before waited twice the integration time, "based on testing", but it changed the sensitivity of a running sensor, which Vishay's chart does not. A reading at each of those changes is to be checked against a reference on a built meter, from both sides ([#7](https://github.com/laoist/lightmeat/issues/7)). The rest is one number in `lib/sensor`.
- **The white channel, and a held sensitivity, untried.** The diagnostics screen's second page shows the white channel's counts beside the ordinary ones, as taken at one sensitivity. Vishay's papers do not say in words that the gain and the integration time act on the white channel: its block diagram gives that channel a converter of its own under the one timing controller (application note, Fig. 1, page 1), and its chart of white counts is for one gain and time (Fig. 16, page 14). Nor do they say that the two channels' counts are refreshed in the same moment. The two are read one straight after the other, so on a real sensor they could now and then be of two integrations next to each other. Holding the sensor at a sensitivity where the light is too much for it shows a full sensor's counts, 65535, and "too bright", with no lux made of them. Short of full, the lux those counts make is shown whatever the counts, and means little where they are very few. None of this is used by a reading.
- **The top of the range.** "Too bright" begins at a full sensor, 65 535 counts at gain 1/8 and 25 ms, which Vishay's table makes 140 926 lux: EV 22.4 behind the 30° tube, seven stops over a scene in full sun. Whether a real sensor ever counts that many is not known. Vishay says "even very high illumination - such as direct sunlight - will not saturate the device and read-outs up to 140 klx are possible" (application note, page 1), and its correction for bright light has the sensor's counts falling well behind the light by then. Short of full, every count at 25 ms is still read as a light, and the lux is Vishay's correction carried on past where Vishay takes it: "good linear results up to high lux values even up to around 100 klux" (page 10), which is about 10 200 counts there, EV 21.9. Past that the formula climbs steeply: 20 000 counts come out as 1.5 million lux, EV 25.8, and a count short of full as 213 million, EV 32.9, which no scene is. Vishay's own chart puts a question beside a reading that ends there: "Ambient light really ≥ 200 klx?" (Fig. 23). So a result from more than about 10 000 counts at 25 ms is the formula's and not a measured light. Behind the tube only a lamp or the sun itself, straight down it, gets there. Whether "too bright" should begin where the correction's fit ends, and not only at a full sensor, is not decided: it is to be looked at on a built meter pointed at the sun ([#7](https://github.com/laoist/lightmeat/issues/7)).
- **An unsteady light.** That a reading which runs out of tries says "unsteady" is tested against made-up counts. What a real flickering light does to the sensor's counts has not been seen: mains lighting flickers at 100 or 120 Hz, which the sensor's maker says it rejects, and each count is taken over 25 ms or more, so ordinary lamps should read steadily. To be tried on a built meter under a strobe and under a dimmed LED lamp ([#7](https://github.com/laoist/lightmeat/issues/7)).
- **The sensor's lux figure.** Vishay's papers do not agree on what a count is worth, 0.0042 lux or the older 0.0036; see "The light from the sensor". The meter follows the data sheet's 0.0042. The library it used before followed the older figure and corrected fewer readings, so the meter's lux is now higher than it was: by 0.22 stop from the dark end to EV 10, 0.23 at EV 15 and 0.25 at EV 17. No meter had been built or calibrated, so no stored calibration has to change, and calibration takes up whichever figure a real sensor is nearer to. Vishay does not say which figure its correction for bright light was fitted with, and the formula is the same in both revisions of the note. If it was the older one, the meter corrects 0.02 stop too much at EV 17 and less below.
- **Battery life.** The OLED draws roughly 25 mA and the board about 28 mA awake. About 10 hours of screen-on time from 400 mAh is an estimate.
- **Sunlight.** Whether the OLED stays readable in direct sun was not verified. A Sharp memory LCD is the fallback, at the cost of size and price.
- **Metering angle.** None of the open projects reviewed documents how it sets its angle, so the tube is ours to design and test. The tube's 30° is the rule's number and has not been measured: no tube has been printed and no lamp lit. Neither has what a real tube does to it: the light its wall reflects, which skims the wall more at 30° than at 45°; how deep the sensor's sensitive part lies in its package, where a millimetre more of length makes 30° into about 27.6°; and the 1.13 stops between the two tubes, which is a sum. The angle is to be stated as measured, "about 30°, to one stop down", once it has been checked with one lamp. Why 30° ([#37](https://github.com/laoist/lightmeat/issues/37)), what 20°, 30° and 45° would each mean, what other meters state, and how to measure the real angle on a bench with one lamp are in [`docs/research/metering-angle.md`](research/metering-angle.md).
- **Calibration unchecked.** No meter has been calibrated or checked, so the pass mark under "Calibration" is a sum. On paper one adjustment is enough from EV 4 to EV 16, because everything found that differs from one meter to the next multiplies the light by a fixed amount. Below EV 4 it is not: the sensor's dark offset adds light, and on a typical sensor makes the meter read about 0.03 stop high at EV 4 and about 0.3 stop high at the floor. That is why the dark end's mark is 0.5 stop. The sensor's maker shows the dark reading hopping from one reading to the next, so a stored dark reading is not added until a built meter shows a steady one. The check is to be run on a built meter ([#7](https://github.com/laoist/lightmeat/issues/7)).
- **The stored calibration, untried on a board.** That the calibration outlasts the settings is tested on a computer, against a stand-in for the board's memory. What that memory itself does is from Espressif's account of it and has not been seen: that a block whose write is cut short is the block that was there before, and that storing one block leaves the other. To be tried on a built meter: a first start with nothing stored, an update over what an earlier firmware stored, and the battery pulled while a block is written. Three things take the calibration with everything else, and leave the meter saying "not set": an erase of the whole flash, which some ways of installing do; the Arduino core, which wipes the memory at start-up if it reports no empty page, as Espressif says a weak battery can in rare cases bring about; and a fault in the flash. The calibration is also not wholly out of reach of the settings' wear: the meter never writes it but when it is set, yet both blocks are in one partition of the flash, and the memory moves what a page still holds when it clears the page. A partition of its own for the calibration would guard against both, and is not built ([ADR 0009](adr/0009-calibration-is-stored-apart-and-the-settings-stay-one-block.md)). The figure on the tape in the lid is the copy that none of them reaches.
- **The reference.** A meter is no better than what it is calibrated against. Two good meters built to K = 12.5 and K = 14 differ by 0.16 stop before either is wrong, and each maker's tolerance comes on top, so a third of a stop between two good meters is ordinary. A phone app was found to be up to two stops out. Most makers do not state their constant, and then nothing can be allowed for. Whether a stated 14 is the same constant as the meter's 12.5 is not settled either: 14 is outside the 10.6 to 13.4 that ISO 2720 allows, and inside the limits of the standard's second constant, for film speeds on the DIN scale ([`docs/research/standards.md`](research/standards.md)).
- **Temperature.** The sensor's maker says it has "excellent temperature compensation" and gives no figure and no plot. The standard for hand-held meters tests one at 20 to 30 °C and asks how far its reading moves between 0 and 40 °C. How far this meter's reading moves on a cold morning is not known. The reading in the dark is the part most likely to move. It is on the list to measure ([#7](https://github.com/laoist/lightmeat/issues/7)).
- **Tungsten light.** The sensor's maker shows it reading a halogen lamp 5 to 14% higher than a white LED of the same lux, which is about 0.14 stop high in tungsten light on a meter calibrated in daylight. One adjustment cannot remove it, and the meter does nothing about it. The check reads two stations in tungsten light to find how large it is on a built meter. How film sees tungsten light against how the sensor does was not found.

- **No battery warning.** The board has no way to read the battery's voltage, so the meter cannot warn that the battery is low. It would take two resistors on a spare pin and a mark on the screen.
- **Current while asleep.** Seeed gives 14 µA for the board in deep sleep. The meter keeps the pull-up resistors powered on the four pins that can wake it, which may add to that. The settings button's pin, D7, cannot wake it and is not kept powered. The power switch's pin, D9, has its pull-up on through a sleep, where the switch is at 3V3 and it draws nothing, and off while the meter is switched off.
- **Current when switched off.** Off is sleep, so a switched-off meter draws what a sleeping one draws. Seeed's data sheet gives 18 µA for the board asleep on a 3.7 V cell, which is about 3% of a 400 mAh cell a month; the screen's chip may add to that. To be measured on a built meter ([#7](https://github.com/laoist/lightmeat/issues/7)). If it is much worse, the second charging board in [ADR 0006](adr/0006-the-power-switch-is-read-by-the-firmware.md) is in reserve.
- **Power switch untried.** How the board reads the switch and wakes on it is written from Espressif's documents and has not run on a board ([#7](https://github.com/laoist/lightmeat/issues/7)). To be tried there:
  - That the chip wakes on the one pin at its own level (ext0) while the other controls wake it together (ext1), and that it then says which of them woke it.
  - That a switch moved in the moment before the board sleeps still wakes it. The chip is taken to watch for a level, not for a change.
  - That D9 reads steadily while the switch's lever is between its two ends, and does not flicker the meter on or off.
  - That D9 draws nothing through a sleep in either position, with its pull-up on at 3V3 and off at GND.
  - That a board with nothing on D9 takes itself to be switched on, and stays so through a sleep.
  - What a sleeping meter does when its switch is flicked off and on again quicker than the board starts. It is woken by the switch and finds itself switched on, so it takes itself to have been switched on and shows the switch-on picture. A glitch on D9 would do the same.
  - What the chip's short low pulse on D9 at power-up does. Espressif's data sheet has the chip drive that pin low for about 60 µs as it powers up (see [`docs/research/addons.md`](research/addons.md)), and with the switch at on the pin is joined straight to 3V3. A resistor in the wire to D9 would limit that; none is fitted.
- **Firmware untried.** The firmware builds for the board but has not run on one. The sums, the settings, the drawing, the input timing, what each control does, and when and in what order the meter reads, stores, sleeps and wakes are tested on a computer and run in the simulator. Only the thin layer that carries those out on the board is not: the code that reads pins, talks to the screen and sensor, writes to flash and puts the chip to sleep. See [ADR 0004](adr/0004-the-meter-drives-its-parts-through-one-seam.md).
- **A part that refuses, untried.** What the meter does when a store fails, when the sensor does not answer a read, and when the chip will not arm a way of waking is tested on a computer, against stand-ins that are made to fail. That the board says so when one of them happens is written from Espressif's and the Arduino core's own code and has never been seen: no store has failed on a board, no pin has been refused and no meter has restarted. Three things are not known at all ([#7](https://github.com/laoist/lightmeat/issues/7)):
  - What a store that fails costs the memory. Espressif does not say what one leaves behind, so the waits between tries are worked out as if each cost the most it could, an erase of a page.
  - Whether a restart puts right a chip that would arm no way of waking. If it does not, the meter restarts each time it would have slept, and switched off it restarts without a pause, with the board awake, until its battery is flat.
  - A meter built with no power switch, whose controls and timer both cannot be armed, sleeps on the switch's pin alone, and nothing is on that pin to wake it. The firmware cannot tell that a switch is not fitted.

  Two answers the board gets are still not acted on. The screen library does not say whether a screen took its settings, so a screen that did not start cannot be told from one that did. The order that shuts the sensor down before a sleep is sent once, and a sensor that missed it would go on drawing its current through the sleep.
- **Switch-on picture unseen.** The switch-on picture has been judged only as dots drawn on a computer. Whether the mark reads on the real screen, which is 0.96 inches across the corner, and whether a second is the right time for it, are to be judged on a built meter ([#7](https://github.com/laoist/lightmeat/issues/7)).
- **D7 untried.** The settings button is on D7, the chip's serial receive pin. It is an input with a pull-up, so a switch to GND there should be harmless. That is from the data sheet and has not been tried on a board ([#7](https://github.com/laoist/lightmeat/issues/7)).
- **Knob type.** The firmware assumes the common kind of knob, whose contacts pass through four states for each click felt. Some pass through two, and would then count one step for every two clicks until one number is changed.

- **Long times.** Makers publish reciprocity figures only so far: to 100 s (Kodak, Foma), 1000 s (Fuji, for Acros II) or about 50 s (the graph in each Ilford, Kentmere and Harman data sheet that has one). Some tables stop much sooner: Adox's at 15 s, Rollei's at 20 to 50 s, Velvia 50's at 32 s and Bergger's at 60 s; Provia 100F's stops at 4 minutes and Velvia 100's at 8. Past the end of a table the corrected time is the last figures carried on unverified, and the screen marks it with the doubt mark, "R?". A pinhole camera's times are often past it. Curves that fit a maker's figures equally well are 0.5 to 2.7 stops apart at a metered hour, so a marked time wants bracketing. Fuji also marks Velvia 50 at 64 s and Provia 100F at 8 minutes "not recommended"; the meter gives a time there, with the doubt mark. Kodak's six colour films get no correction at all, and show the doubt mark past the time Kodak says needs none. Three things the screen does not mark:
  - Ilford's, Kentmere's and Harman's exponents are printed with no upper limit, so those thirteen films show "R" at any length, though their graphs stop at 50 s.
  - Tri-X's table is Kodak's average for most of its black-and-white films, and a measured test puts the film 1.5 to 2 stops under it. Inside the table the screen shows "R" as for any film.
  - What a maker asks beside the time: Fuji's and Kodak's colour filters, and Kodak's cut in development for Tri-X.

  How far each film's corrected times can be trusted, and what a measured test found, are in [`docs/research/reciprocity-accuracy.md`](research/reciprocity-accuracy.md). No film has been exposed to check any of it: a test on film is still to be made, and Tri-X is the film to start with.

## Not yet decided

- The exact sizes in the case. They are typical values until the real parts can be measured. Some are already known not to suit the parts in the build guide; see "Not yet checked" in [`build.md`](build.md).

## Sources

The comparison of sensors, boards and screens behind the Build table is in [`docs/research/hardware.md`](research/hardware.md). The ways of adding a power switch, and what the board draws asleep, are in [`docs/research/power-switch.md`](research/power-switch.md). Which standards the meter's scales, its calibration constant and its shoe foot follow is in [`docs/research/standards.md`](research/standards.md). What the built firmware and the simulator hold of other people's work, and what each part's licence asks, is in [`docs/research/third-party.md`](research/third-party.md).

- VEML7700 datasheet, document 84286, rev. 1.8, 28-Nov-2024: https://www.vishay.com/docs/84286/veml7700.pdf
- VEML7700 application note, "Designing the VEML7700 Into an Application", document 84323, revision 06-Mar-2025: https://www.vishay.com/docs/84323/designingveml7700.pdf
- ESP32 board sleep measurements: https://www.qoitech.com/blog/esp32-s3-c3-c6-sleep-power-consumption/
- XIAO ESP32-S3: https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
- ESP32-S3 sleep and wake-up: https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/system/sleep_modes.html
- KEKS KM02 review: https://www.35mmc.com/12/09/2022/keks-km02-shoe-mount-light-meter-review/
- Comparable open project (VEML7700, ESP32-C3): https://github.com/mhhy2507/compact-hotshoe-lightmeter
