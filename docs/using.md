# Using a lightmeat

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

What the meter's screen means and what each control does, for someone picking the meter up. The rules behind it are in the [spec](spec-v1.md), and the words are the ones in [`GLOSSARY.md`](../GLOSSARY.md). The meter can be tried in the [simulator](https://laoist.github.io/lightmeat/), which runs its own code.

## The controls

- **Reading button.** A press takes a reading of the scene the front face points at. The metering angle is 30°, about the middle half of what a camera with a normal lens sees, so point the meter where the camera points. On a sleeping meter the same press wakes it first.
- **Knob.** Turning it changes the highlighted value, or in a list moves the highlight from row to row. A click moves on: to the next value on the main screen and in a custom film's numbers, and into or out of a row in the settings.
- **Settings button.** Opens the settings. In them, each press goes back one level. It cannot wake the meter.
- **Power switch.** Switches the meter off and on.

A press acts as it begins. Keeping a control pressed does nothing more, so nothing depends on how long a press lasts.

## Pointing the meter

The meter reads everything inside its 30°, and weighs it all alike. Two things in that view spoil a reading.

- **Sky.** Pointed where the camera points at a landscape, the meter takes in sky, and reads too bright. If the sky is three stops brighter than the land, that is about 1.7 stops with the horizon a third of the way down the picture, and about 2.2 with it through the middle. The land then gets that much too little exposure. Tip the meter down about 15°, until the sky is out of its view, take the reading, and then frame the picture. Or leave it level and turn the compensation up a stop or two. These are sums, and nobody has measured them ([`research/metering-angle.md`](research/metering-angle.md)).
- **The sun on the front of the meter.** Sunlight that skims the inside of the tube can reach the sensor though the sun is outside the 30°. How much it adds has not been measured. Shade the front of the meter with a hand, held out of its view, as a lens hood shades a lens.

## The main screen

![The main screen after a reading, with the knob on the set value. Camera and film, "1 Tri-X 400": Camera 1, with Tri-X 400 loaded in it. Set value, "f/16": The aperture you chose. It is highlighted, so turning the knob changes it. Result, "1/2": The time the meter gives for that aperture. Rated ISO, "400": The ISO this roll is being shot at. Compensation, "+1.0": One stop more exposure, as for a filter. Leftover, "+0.3": A third of a stop is still owed at 1/2. Reciprocity mark, "R": Reciprocity correction has lengthened the time.](screens/main.svg)

- **Camera and film**, top left. The meter keeps four cameras, numbered 1 to 4, each with its own film, rated ISO, set value, compensation, lock and fastest speed. This is the one selected, and the film loaded in it.
- **Rated ISO**, top right. The ISO the roll is shot at. It starts at the film's box speed.
- **Set value**, middle left. The aperture or the time you chose. The meter works out the other.
- **Compensation**, middle right, in stops. Positive is more exposure: a 3-stop ND filter is +3.0. It shows only when it is not zero, or while the knob is on it.
- **Result**, large. What the meter gives for the last reading: the time when you set the aperture, the aperture when you set the time. It stays until the next reading, or until the meter sleeps or is switched off, and follows at once when anything above it is changed.
- **Leftover**, beside the result. A result is the nearest setting on its scale, and the leftover is the exposure still owed there, in thirds of a stop. Positive means the setting gives too little: "+0.3" beside "1/2" asks for a third of a stop more than 1/2 s gives. Negative means the setting gives too much: "-0.3" beside "1/125" says that 1/125 s gives a third of a stop more than is wanted. A leftover of a stop or more means the result has stopped at the end of its scale, or at [the camera's fastest speed](#a-cameras-fastest-speed), and could go no further. Nothing shows when nothing is owed.
- **Reciprocity mark**, the "R" under the leftover. Reciprocity correction has lengthened the time, by the figures the loaded film's maker publishes. The time shown is the one to use; do not correct it again. Where the film's maker says no correction is needed, the time is not lengthened and nothing shows here.
- **Doubt mark**, "R?" in the reciprocity mark's place. The time was lengthened by a guess, and the meter cannot stand behind it: see [the doubt mark and the shortfall mark](#the-doubt-mark-and-the-shortfall-mark).
- **Shortfall mark**, "+?" in the same place. The time was not lengthened, and is too short: see [the doubt mark and the shortfall mark](#the-doubt-mark-and-the-shortfall-mark).
- **Low battery**, a small battery in the rated ISO's place, for a second at a time: see [when the battery is low](#when-the-battery-is-low).

### The highlight

The highlighted value is the one the knob is on, and turning changes it. A click moves the highlight from the set value to compensation, the camera, the rated ISO and round again.

Pressing the reading button puts the knob back on the set value, and so does waking. So a turn made straight after a reading changes the set value and nothing else.

### When the battery is low

![The main screen while the battery is low: with the rated ISO at its top right, and with a small battery in the ISO's place. Rated ISO, "100": In its place for three seconds in every four, and whenever the knob is on it. Low battery: A battery with one bar left, in the rated ISO's place for a second. Charge the meter.](screens/low-battery.svg)

When the battery is getting low, a small battery with one bar left in it shows at the top right, in the rated ISO's place, for one second in every four. The rated ISO has the other three. Nothing else on the screen changes, and the result is worked out from the rated ISO whichever of the two is showing.

- **After a reading, a turn or a click the rated ISO shows first**, for three seconds, so it is there when you look. If you keep using the meter without a pause, a warning still gets its second about every eight.
- **While the knob is on the rated ISO the battery does not show**, so the ISO stays put while you change it.
- **In the first seconds after the meter wakes it does not show either.** The meter has to read its battery first, about a second after it wakes, and the battery shows three seconds after that at the soonest.

It says that the battery is low and not how much is left: charge the meter before going out. What "low" is, and what charging does to it, is under [the diagnostics screen](#the-diagnostics-screen), whose third page has the battery's voltage. A meter built without the three small parts that read its battery never shows it.

### When the meter cannot keep its settings

![The main screen of a meter whose last store failed: with the camera and film at its top left, and with "Store failed" in their place. Camera and film, "1 Acros II": In their place for three seconds in every four, and whenever the knob is on the camera. Store failed, "Store failed": In their place for a second. The meter could not keep its settings, and may lose them when it sleeps.](screens/store-failed.svg)

The meter keeps what it is set to 3 seconds after you last touch it. If its memory does not take that, "Store failed" shows at the top left, in the place of the camera and film, for one second in every four, starting three seconds after the failure. The result is still good, and the meter goes on working.

- **Until it goes, take what you have changed as not kept.** A meter that sleeps or is switched off while it shows wakes as it was last stored. Set up a second camera and see "Store failed", and that camera may be back as it was after the next sleep: write its settings down.
- **If the cameras are not as you left them as well**, the meter could not read its memory as it woke. What you had set is still there, and is not written over: switch the meter off and on, and it reads it again. If it keeps saying so, its memory is damaged.
- **It goes by itself when a store works**, and then everything you changed is kept. The meter goes on trying for as long as it is awake.
- **While the knob is on the camera it does not show**, and nor does it in the settings: it shows once you are back on the main screen.
- **A meter switched off, or asleep, before it could show says nothing.** The last try is made as the screen goes dark, so leave the meter on for about six seconds after a change you care about.

### When the meter cannot read its calibration

"Cal not read" at the top left, in the place of the camera and film, means that the meter was calibrated and could not get the figure back as it woke. **Its results are out by that figure until this goes.** A meter calibrated to "-0.7" is then seven tenths of a stop out, which matters on slide film.

- Switch the meter off and on. It reads its memory again, and if the figure is there the warning goes and the results are right.
- If it stays, the figure is damaged. Set it again from the tape in the lid, under [Calibration](#calibration): the row says "not read" until you turn it.
- It shows all the time, not by turns. To see which camera and film you are on, click the knob on to the camera.

A meter that was never calibrated does not show it.

### How a time is written

| On the screen | What it is |
|---|---|
| "1/125" | A shutter speed, the nearest on the scale from 1s to the camera's fastest speed, which is 1/8000 until it is set, with a leftover |
| "2.4s" | An exact time under 10 seconds |
| "37s" | An exact time up to a minute |
| "2m 14s" | An exact time up to an hour |
| "4h 12m" | An exact time beyond that |
| "4m", "2h" | A time you set that is longer than 60 seconds, in whole minutes or whole hours: see [setting the time](#setting-the-time) |

A time over a second is exact, to be timed by hand, and has no leftover.

### The doubt mark and the shortfall mark

![The doubt mark and the shortfall mark, each in the reciprocity mark's place, on two films. Result, "1h 6m": Lengthened as the film's last figures go, which is a guess. Doubt mark, "R?": The film's figures end before this time. Result, "8.0s": Not lengthened, and too short by an amount nobody publishes. Shortfall mark, "+?": The film's maker gives no figures for a time this long.](screens/doubt.svg)

Two marks can stand in place of "R". Either says that the loaded film's figures do not reach as far as this reading, and which of them it is says what the meter did to the time:

- **"R?", the doubt mark: lengthened, by a guess.** A maker's table stops somewhere. Past there the meter lengthens the time as the film's last figures were going, which is a guess. The film may want more, or less.
- **"+?", the shortfall mark: not lengthened, and too short.** Kodak says of its colour films only how far no correction is needed, and to make tests beyond. The meter does not lengthen these films' times at any length. Past Kodak's limit the time shown is too short, and nobody publishes by how much. The "+" is the leftover's sign for exposure still owed, and the "?" says that the meter cannot say how much.

Which built-in film shows which, where each table stops and how far Kodak's limit goes are under [what each film's maker gives](#what-each-films-maker-gives).

What to do about "R?":

- **Bracket, both ways on slide film.** On negative film, take the frame at the time shown and another at twice that time: too much exposure costs little there, and too little costs the shadows. On slide film there is no safe side, so take frames half a stop either side of the time shown.

What to do about "+?":

- **Bracket, with longer times only.** The time shown is too short, so a shorter one is a wasted frame. On negative film, which is the Portras, Ektar 100 and Gold 200, take the frame at the time shown and another at twice that time. On slide film, which is E100, take it at the time shown and at half a stop more, which is 1.4 times as long.

And for either:

- **Test the film**, once, at the long times you use, and enter what you find as a [custom film](#a-custom-film). A custom film's figures are your own, so it shows "R" and never "R?" or "+?".

Films whose maker prints a formula with no end to it never show "R?" or "+?": Ilford's, Kentmere's and Harman's. Their makers' graphs stop at a metered 50 seconds all the same, so a very long time on them deserves the same care.

### Setting the time

![The main screen with a time of four minutes set, after a reading. Set value, "4m": The time you chose: four minutes. It is highlighted, so turning the knob changes it. Result, "f/25": The aperture the meter gives for that time. Compensation, "+10.0": Ten stops more exposure, for the filter. Reciprocity mark, "R": Reciprocity correction has opened the aperture, as it lengthens a time.](screens/set-time.svg)

A new meter has the aperture as its set value. To choose the time and be given the aperture, click the Set row of [the settings](#the-settings). The set value is then a time, and each click of the knob is the next one, about a stop apart:

| On the screen | The times you can set |
|---|---|
| "1/8000" to "1s" | The shutter speeds, from [the camera's fastest speed](#a-cameras-fastest-speed) |
| "2s", "4s", "8s", "15s", "30s", "60s" | Seconds |
| "2m", "4m", "8m", "15m", "30m" | Minutes |
| "1h", "2h", "4h", "8h", "16h" | Hours |

The knob stops at 16h. From 1/8000 that is 29 clicks.

The result is the aperture for that time: the nearest on the scale, with a leftover. The time you set is the time the shutter stays open, so reciprocity correction opens the aperture where it would have lengthened a time. The "R", "R?" or "+?" beside the aperture means what it means beside a time, and a long set time is often past where a film's figures end: 30m on Tri-X 400 shows "R?". In the picture, Acros II is given four minutes through a ten-stop filter under an overcast sky, and wants f/25.

When you click the Set row with a result on the screen, the set time starts from the result's time, at the nearest time you can set: a result of "3m 1s" gives 4m. A result longer than 16 hours gives 16h, and so does "too long". Click it again to go back to the aperture, and it starts from the result's aperture. [An exact aperture](#a-pinhole-cameras-exact-aperture) comes back as you set it, unless it is also on the scale, as f/256 is.

### When there is no result

![The seven things the main screen can say in place of a result. No reading yet, "--": Press the reading button. A reading is being taken, "...": Wait. In the dark it takes up to 2 seconds. No sensor was found, "no sensor": Check the sensor's wiring. Too dark to read, "too dark": The scene is darker than the sensor can read. Too bright to read, "too bright": More light than the meter can read. The light kept changing, "unsteady": Hold the meter still and press again. Over 24 hours, "too long": The time is longer than the meter gives.](screens/messages.svg)

| The screen says | What it means | What to do |
|---|---|---|
| "--" | No reading has been taken since the meter woke or was switched on | Press the reading button |
| "..." | A reading is being taken. In the dark it takes up to two seconds | Wait. The controls do nothing meanwhile |
| "no sensor" | The sensor was not found, or stopped answering part way. The controls do nothing for a second and a half | Check the sensor's wiring against the [build guide](build.md#wiring) |
| "too dark" | The scene is darker than the sensor can read reliably: under about EV 1.3 at ISO 100 | Nothing on the meter helps. Read a lighter part of the scene and allow for the difference. A meter built with the [45° tube](build.md#the-tube) reads about a stop darker |
| "too bright" | There is more light on the sensor than its maker ever measured it in: over 100 000 lux, which behind the tube is about EV 21.9 at ISO 100. Past that the meter has no true figure to give, so it gives none. No scene is that bright: it is seven stops over a scene in full sun. The sun itself, straight down the tube, is about that bright, and so is a bare lamp almost against the tube's end | Point the meter at the scene and not at the light |
| "unsteady" | The light kept changing while it was read, and the last of it was no fair reading: the meter was moved from shadow to sky, or the light flashes | Hold the meter still and press again. It gives no average of a changing light |
| "too long" | The corrected time is over 24 hours | Set a wider aperture, a higher rated ISO or less compensation |

A reading ends as a result or as one of "too dark", "too bright", "unsteady" and "no sensor", and the meter never guesses between them. Each of the four stays on the screen until the next reading, in place of the result before: a result is never left on the screen after a reading that gave none. While the screen says any of them, changing which value is set starts from the camera's own last value, since there is no result to start from, and the Calibrate row shows no EV.

**The screen shows a result only from a reading taken since the meter last woke or was switched on.** No reading is kept through a sleep or a switch-off, so a result on the screen is never one from before the meter last slept: it wakes, and starts, showing "--". The reading button wakes a sleeping meter and takes a reading in the same press, so a new result is one press away. If you read a spot up close and want the result for longer than the 60 seconds the meter stays awake untouched, set [Sleep](#the-settings) to "never" for that while.

## A locked camera

![The main screen of a locked camera after a reading: a pinhole camera at f/300. Set value, "f/300": The pinhole's exact aperture. The knob never rests on it while the camera is locked. Result, "2m 14s": A time over a second is exact, and has no leftover. Compensation, "+3.0": Highlighted: on a locked camera the knob rests here. Reciprocity mark, "R": Reciprocity correction has lengthened the time.](screens/locked.svg)

A camera can be locked, so that its set value is not changed by accident. A pinhole camera, with its one aperture, is a camera given its exact aperture and then locked. On a locked camera the knob never rests on the set value: a click passes over it, and after a reading or a wake the knob is on compensation, which then shows even at zero, as "0.0".

Nothing on the main screen marks a locked camera. The lock is a row of the settings.

### A pinhole camera's exact aperture

A pinhole's f-number is rarely on the meter's scale. The knob on the main screen moves the aperture a third of a stop at a time, and near f/300 that gives f/256, f/287 and f/323. The Aperture row of the settings gives a camera its exact aperture: any whole number from f/32 to f/1024.

1. On the main screen, turn the set value to the aperture nearest the camera's f-number. For f/300 that is f/287.
2. In the settings, click the Aperture row to open it, and turn. Each click is one f-number, from where the aperture is: thirteen clicks on from f/287 give f/300. A click closes the row.
3. Turn back two rows to Lock, and click to lock the camera.

The main screen then shows "f/300", and the time is the time for f/300. In the picture that is the camera, with HP5+ and three stops of compensation.

- The row stops at f/32 and at f/1024. Below f/32 there are only the apertures on the scale, set on the main screen: there the row shows the aperture as it is, a turn on takes it to f/32, and a turn back does nothing.
- A turn of the set value on the main screen takes an exact aperture back to the nearest on the scale and on from it, and the exact number is lost. The lock is what keeps it. The Aperture row itself works on a locked camera.
- While the time is the set value the row shows "--" and a click does nothing. The aperture is then the meter's result, which is the nearest on the scale with a leftover, as before.

The Aperture row is not the Set row. Set says which of the two you set, and reads "aperture" or "time". Aperture is the camera's own f-number, and reads "f/300". The two are never on the screen together.

## A camera's fastest speed

![A camera whose fastest speed is 1/500, in light that asks for 1/8000: its row of the settings, and the result. Fastest speed, open, "1/500": As fast as this camera's shutter goes. Turning the knob changes it. Result, "1/500": The camera's fastest speed. The light asks for 1/8000. Leftover, "-4.0": At 1/500 the film gets four stops too much.](screens/fastest.svg)

Not every shutter reaches 1/8000: many stop at 1/500, and some sooner. Each camera has its fastest speed, set in the Fastest row of the settings. It is one of the shutter speeds on the meter's scale, from 1s to 1/8000, and it is 1/8000 until you set it, so until then nothing is different. With the row open, turning the knob on gives the next slower speed, as it does for a set time.

Some shutters stop at a speed that is not on that scale: 1/400 on many large and medium format lenses, 1/200 on a few. Set Fastest to the next slower marking, 1/250 for a shutter that stops at 1/400 and 1/125 for one that stops at 1/200, and every result is a speed the shutter has. Or set the marking above, 1/500 for 1/400, and use the shutter's own top speed when the meter gives that marking: the film then gets a third of a stop more than the meter reckons.

A camera here is a body with its lens. With several lenses in different shutters, use a camera for each.

A result that would be faster stops at the camera's fastest speed, and the leftover says the rest. In the picture, Tri-X 400 at f/5.6 in sun on snow, a stop brighter than a sunny day, asks for 1/8000, and the camera stops at 1/500. So the screen shows "1/500" and "-4.0": the leftover is negative because 1/500 gives too much exposure, and here it is four stops too much. Nothing else marks such a result.

The leftover is what there is to lose. Turn the set value to a smaller aperture, or fit a filter and turn the compensation to match it, until the leftover is gone. The result follows each click. Here four stops down from f/5.6 is f/22, where 1/500 is right and nothing is owed.

When the time is the set value, it cannot be turned faster than the camera's fastest speed, and making the fastest speed slower than the set time brings the set time down to it. Turn the fastest speed back and the time you chose comes back. The Fastest row works on a locked camera as on any other, and a locked camera's set time follows it in the same way.

A time over a second is exact whatever the fastest speed is: only a shutter speed can stop there.

## The settings

![The settings, as they open. The list's name, "Settings": Three rows show under it. The row the knob is on, "Film Acros II": Highlighted from edge to edge. A click opens it. A row, "Lock off": Its name at the left and its value at the right.](screens/settings.svg)

The settings button opens them, on their first row. Three rows show at a time.

- Turning moves the highlight from row to row. The list joins at its ends.
- A click opens the row the highlight is on. Only its value is highlighted then, turning changes it, and a click closes it. A row with only two values flips on the click, without opening. The Film and Custom films rows open lists of their own, which have their own sections below.
- The settings button goes back one level at each press: from an open row, from either of those lists or from the diagnostics screen to the settings, and from the settings to the main screen. A custom film's numbers are one level further in.

| Row | What it is for | When to touch it |
|---|---|---|
| Film | The film loaded in the selected camera. A click opens the list of films | When a new roll goes in |
| Set | Which value is set, the aperture or the time. When there is a result the new set value starts from it, so the exposure stays right for the light. A time is put on the nearest time you can set, from 1/8000 to 16h, so the aperture can then come out up to half a stop from the one you had set, or more when the result was longer than 16 hours: see [setting the time](#setting-the-time). On a locked camera the row does nothing | When the time is what you want to choose |
| Lock | The selected camera's lock, on or off | For a pinhole camera, or any camera kept at one aperture |
| Fastest | The selected camera's fastest speed, from 1s to 1/8000. A result stops there, and so does a set time | Once for each camera whose shutter stops short of 1/8000 |
| Aperture | The selected camera's aperture, an f-number, which this row can make an [exact aperture](#a-pinhole-cameras-exact-aperture): any whole number from f/32 to f/1024, one to a click. It is not the Set row. While the time is set it shows "--" and does nothing | Once for a pinhole camera, before locking it |
| Custom films | The four custom films. A click opens the list of them, and a click on one opens its numbers | When entering a film that is not built in |
| Sleep | "after 60s" or "never" | When the meter has to stay awake, as to keep a reading on its screen for more than a minute. It costs battery |
| Cal lock | The lock on the Calibrate row, "on" or "off", so that the calibration is not changed by accident. A click takes it off, and it goes back on by itself when you leave the settings. On a meter with no calibration it shows "--" and does nothing | Only just before changing the calibration |
| Calibrate | The meter's calibration, in tenths of a stop, "not set" on a meter that has none, or "not read" on one that could not get it back. Once it has one, a click opens the row only while Cal lock says "off" | Once, when the meter is built, and again if its tube is changed or an update of the firmware moves its readings |
| Firmware | The firmware's version, such as "v0.3.0", if it was built at a release, and otherwise the commit it was built from. It cannot be opened | When reporting a problem |
| Diagnostics | A click opens the [diagnostics screen](#the-diagnostics-screen), which shows what the sensor and each control are reporting | When the meter is built, or when a control or the sensor seems wrong |

Film, Set, Lock, Fastest and Aperture belong to the selected camera. Custom films, Sleep, Cal lock and Calibrate belong to the meter. Lock is a camera's, and keeps the knob off that camera's set value; Cal lock is the meter's, and keeps the Calibrate row shut.

### The list of films

![The list of films, with the highlight turned to HP5+. The list's name, "Film": Three films show under it. The film the knob is on, "HP5+ 400": A click loads it. Place in the list, "13/42": Which film the knob is on, counted from the first, and how many there are. Box speed, "100": Each film is listed with its box speed.](screens/films.svg)

The built-in films are in alphabetical order, with the four custom films after them. The list opens at the film that is loaded. Turning moves through it and loads nothing. At the top right is the place of the film the highlight is on, counted from the first, and after the stroke how many films the list has. It follows the highlight. A click loads the film the highlight is on and goes back to the main screen; the settings button goes back to the settings with the film as it was.

Loading a different film puts the rated ISO at the new film's box speed. Compensation stays.

One film's box speed depends on the light. Ortho+ is 80 in daylight, which is what the meter loads it at, and Ilford gives 40 in tungsten light. Under filament lamps, turn the rated ISO to 40.

### What each film's maker gives

What the meter does with a long time depends on what the loaded film's maker publishes, which is one of three things: a formula with no end to it, a table that ends, or no figures, only the time up to which no correction is needed. Every built-in film is here once, by the name the meter shows and in the order of its list. With each is the metered time its maker's figures reach, and which of [the doubt mark and the shortfall mark](#the-doubt-mark-and-the-shortfall-mark) it shows past that, "R?" or "+?". A metered time is the time the light asks for, before any lengthening. A film with no figures is not lengthened at any length.

| Built-in film | Its maker gives | Its figures reach a metered time of | The time the meter gives there | Past that it shows |
|---|---|---|---|---|
| Acros II | a table | 11 minutes 47 seconds | 16 minutes 40 seconds | "R?" |
| CHS 100 II | a table | 15 seconds | 45 seconds | "R?" |
| Delta 100 | a formula | no end | | |
| Delta 400 | a formula | no end | | |
| Delta 3200 | a formula | no end | | |
| E100 | no figures | 10 seconds | 10 seconds | "+?" |
| Ektar 100 | no figures | 1 second | 1 second | "+?" |
| Fomapan 100 | a table | 1 minute 40 seconds | 26 minutes 40 seconds | "R?" |
| Fomapan 200 | a table | 1 minute 40 seconds | 30 minutes | "R?" |
| Fomapan 400 | a table | 1 minute 40 seconds | 13 minutes 20 seconds | "R?" |
| FP4+ | a formula | no end | | |
| Gold 200 | no figures | 1 second | 1 second | "+?" |
| HP5+ | a formula | no end | | |
| Kentmere100 | a formula | no end | | |
| Kentmere200 | a formula | no end | | |
| Kentmere400 | a formula | no end | | |
| Ortho+ | a formula | no end | | |
| Pan F+ | a formula | no end | | |
| Pancro 400 | a table | 15 seconds | 1 minute | "R?" |
| Phoenix II | a formula | no end | | |
| Portra 160 | no figures | 1 second | 1 second | "+?" |
| Portra 400 | no figures | 1 second | 1 second | "+?" |
| Portra 800 | no figures | 1 second | 1 second | "+?" |
| Provia 100F | a table | 3 minutes 10 seconds | 4 minutes | "R?" |
| Retro 80S | a table | 30 seconds | 3 minutes | "R?" |
| Retropan320 | a table | 1 minute 40 seconds | 13 minutes 20 seconds | "R?" |
| RPX 25 | a table | 50 seconds | 3 minutes | "R?" |
| RPX 100 | a table | 30 seconds | 2 minutes 30 seconds | "R?" |
| RPX 400 | a table | 20 seconds | 1 minute 20 seconds | "R?" |
| SFX 200 | a formula | no end | | |
| Superpan200 | a table | 30 seconds | 3 minutes | "R?" |
| T-Max 100 | a table | 1 minute 40 seconds | 3 minutes 20 seconds | "R?" |
| T-Max 400 | a table | 1 minute 40 seconds | 5 minutes | "R?" |
| Tri-X 320 | a table | 1 minute 40 seconds | 20 minutes | "R?" |
| Tri-X 400 | a table | 1 minute 40 seconds | 20 minutes | "R?" |
| Velvia 50 | a table | 16 seconds | 32 seconds | "R?" |
| Velvia 100 | a table | 5 minutes 2 seconds | 8 minutes | "R?" |
| XP2 Super | a formula | no end | | |

The screen never shows a metered time, only the time to give. So the second of the two times is the one to hold against the screen: a time longer than that has the film's mark. Both times are to the nearest second. A film with a formula has no end to its figures, so it has no time there and shows neither mark.

Some makers ask for more than a longer time, and the meter gives only the time. Nothing on the screen says so. What each asks, as it prints it:

| Film | What its maker asks beside the time | Where it says so |
|---|---|---|
| Velvia 50 | A magenta filter when the exposure lasts 4 seconds or more: 5M at 4 seconds, 7.5M at 8, 10M at 16 and 12.5M at 32. 64 seconds is "not recommended". | Fujifilm's data sheet AF3-0221E2, "Long exposure compensation" |
| Velvia 100 | A 2.5M filter at 2, 4 and 8 minutes. | Fujifilm's data sheet AF3-202E, "Long and multiple exposure compensation" |
| Provia 100F | A 2.5G filter at 4 minutes. 8 minutes is "not recommended". | Fujifilm's data sheet AF3-036E, "Long and multiple exposure compensation" |
| E100 | A CC10R filter at 120 seconds, in daylight. Kodak gives no longer time to go with it: past 10 seconds it says "make tests under your conditions", so the meter lengthens nothing and shows "+?". | Kodak's E-4000 of August 2018, "Adjustments for long and short exposures" |
| Tri-X 320 and Tri-X 400 | Less development: 10% less at a metered 1 second, 20% at 10 and 30% at 100. And 10% more at 1/1000. | Kodak's F-4017, "Exposure and development adjustments for long and short exposures" |
| Ilford's nine films, Kentmere 100 and Kentmere 400 | Nothing with a figure. Contrast may rise in a long exposure, and "pulling the development may be required". | Ilford's "Film Reciprocity Failure Compensation" of December 2023 |
| Portra 160, Portra 400 and Portra 800, Ektar 100, Gold 200 | Past 1 second: "make tests under your conditions". Kodak gives no figure, so the meter lengthens nothing and shows ["+?"](#the-doubt-mark-and-the-shortfall-mark). | Each film's Kodak data sheet |

Four things to know in reading it:

- **Fuji's times are how long the exposure lasts**, which is the time the meter gives, and its figures count the light the filter takes. With the filter fitted, set no compensation for it.
- **Fuji's "not recommended" times are times like any other to the meter.** It gives a time there, with "R?". On Velvia 50 it reaches them soon: a metered 32 seconds is already past a minute.
- **Kodak's figures for Tri-X** are its average for most of its black-and-white films, and a measured test found the film to need much less, so the meter's long times on Tri-X may be longer than the film needs.
- **A film that is not in this table** is one whose maker was found to ask for nothing beside the time. That is what was found in the data sheets, not a promise that the film needs nothing.

The films' names are their makers', and are used here only to say which film is meant.

Each maker's own words are in the [record of the films' figures](research/film-reciprocity.md).

### A custom film

![The way to a custom film's numbers: the settings, the list of custom films, and one film's numbers. The custom films' row, "Custom films": A click opens the list of the four custom films. The film the knob is on, "Custom 2 100": A click opens its three numbers. Nothing is loaded. Box speed, "100": Each custom film is listed with its box speed. The custom film, "Custom 2": Its three numbers show under its name. Exponent, "Exponent 1.00": How much they are lengthened. 1.00 is not at all. Box speed, "100": The ISO its maker gives the film. Threshold, "1s": Times longer than this are lengthened. It is highlighted, so turning the knob changes it.](screens/custom-film.svg)

A film that is not built in goes in one of four slots, "Custom 1" to "Custom 4". Its numbers are set from the Custom films row of the settings, whether or not a camera has it loaded:

- A click on the row opens the list of the four custom films, each with its box speed. Turning moves the highlight.
- A click on one opens its three numbers: box speed, threshold and exponent. The highlighted one is the one the knob is on. Turning changes it, and a click moves the knob on to the next and round again.
- The settings button goes back one level at each press: to the list of custom films, to the settings and to the main screen.

Setting a custom film's numbers loads nothing and changes no camera's film. To use the film, load it from the end of the list of films. Changing its box speed changes the rated ISO with it in a camera that has the film loaded and is rated at its box speed. A camera you rated at another ISO stays there.

Its reciprocity correction is a threshold and an exponent: times longer than the threshold are lengthened, the more so the larger the exponent. A built-in film has [what its maker publishes](#what-each-films-maker-gives) instead, which is often a table, and for a few films is no figures. A custom film starts at ISO 100 with no correction, and never shows "R?" or "+?": its figures are yours. A turn moves the box speed a third of a stop, the threshold to the next of its nine times, from 0.5 to 120 seconds, and the exponent by 0.01, from 1.00 to 2.00. The sum is in the spec, under ["Film and reciprocity"](spec-v1.md#film-and-reciprocity).

### Calibration

![Calibration's row of the settings: on a meter with no calibration stored, locked on a meter that has one, and open, after a reading. Nothing to lock, "Cal lock --": Cal lock has no value until a calibration is set. No calibration stored, "Calibrate not set": The meter says so, and adds nothing to an EV. Cal lock, on, "Cal lock on": Calibrate will not open. A click here turns this off. The calibration, "Calibrate +0.3": Three tenths of a stop are added to every EV. Cal lock, off, "Cal lock off": It goes back on when you leave the settings. Firmware, "Firmware 1234abc": The firmware's version, or the commit it was built from. EV of the held reading, "EV 14.6": It follows as the knob is turned. Calibration, open, "+0.3": Only the value is highlighted. Turning the knob changes it.](screens/calibration.svg)

The Calibrate row holds the meter's calibration: one figure, in tenths of a stop, which the meter adds to every EV. The meter is calibrated to K = 12.5, the usual constant for reflected light, against a reference: a hand-held meter known to be good, or failing that a lux meter with a grey card, or a camera's own meter. A phone app is the last choice, and the build guide says, under ["The reference"](build.md#the-reference), how far such apps were found to be out.

The steps are in the build guide, under ["Calibration"](build.md#calibration), and how to find out whether a calibrated meter can be trusted is under ["Checking the meter"](build.md#checking-the-meter). The readings for both are taken on the first page of the [diagnostics screen](#the-diagnostics-screen), where a turn of the knob changes nothing. This row is opened only to set the figure.

A meter that has no calibration says "not set" in the row, and adds nothing: its readings are then the sum's own, uncorrected for that meter, and may be most of a stop out. It says so on a meter that was never calibrated, and on one whose memory was erased. One that is stored and cannot be read, or is damaged, says "not read", and [the main screen warns of it](#when-the-meter-cannot-read-its-calibration). It never shows a figure it cannot trust. Turning the open row sets the calibration, counted from nothing added, so opening the row and closing it again sets nothing.

**Once the meter has a calibration, the row is locked**, so that a click and a turn made by accident cannot change it. The row above, Cal lock, says "on", and a click on Calibrate then opens nothing: the knob goes on moving the highlight. To change the calibration:

1. Turn back one row, to Cal lock, and click. It says "off".
2. Turn on one row, to Calibrate, and click. The row opens, and turns, as above.

Cal lock goes back to "on" by itself when you leave the settings for the main screen, and it is on each time the meter wakes or is switched on, so nothing has to be done to lock the calibration again. Going to the diagnostics screen and back leaves it as it was. A meter with no calibration has nothing to lock: Cal lock shows "--", a click on it does nothing, and Calibrate opens at a click. The first figure you set leaves Cal lock off until you leave the settings, so that the figure can be turned again.

The meter keeps its calibration apart from its settings. A firmware update that starts the cameras and films as new leaves it as it was, and nothing the meter does but a turn of this row changes it. Erasing the board's memory takes it with everything else, and the row then says "not set".

The figure belongs to the meter, its tube and its firmware. An update of the firmware can move every reading, and nothing on the screen says so. A release that does is marked as a breaking change, first in its change list, and the meter is then calibrated again: see ["After a change"](build.md#after-a-change) in the build guide.

While the row is open, the EV of the held reading shows at the top right, and nowhere else. It is the EV at ISO 100, and it follows as the knob is turned. With the row open the meter stays awake for 5 minutes untouched. A reading taken in the settings leaves them as they are, and "..." or "no sensor" shows at the top right meanwhile.

### The diagnostics screen

![The diagnostics screen, in daylight, with the reading button pressed. The light on the sensor, "530 lux": In lux, read again about once a second. The two buttons, "Read * Settings -": A star is a closed control and a dash an open one. The reading button is pressed. The knob, "Push - A - B - +3": Its push and its two turning contacts, A and B, all open. What woke the meter, "Woken by switch": Here the power switch: it was switched on. The EV it makes, "EV 14.3": With the calibration, and before any film or camera. Clicks turned, "+3": Three on, since the screen opened. Back takes away.](screens/diagnostics.svg)

The last row, Diagnostics, opens a screen for building and checking a meter, not for taking photographs. It says what the parts are reporting, so that a control wired wrongly or a sensor that reads oddly can be told from a setting. It has three pages, and a click of the knob turns the page. It opens on the first:

- **The light**, top left, in lux as the sensor gives it, and top right the EV it makes: with the calibration, and before any film or camera comes into it. It is read again about once a second, so the meter can be swept across a lamp. In the dark a reading takes up to two seconds, and the last one stays until the next is in. "..." stands there until the first is in, and "no sensor" when no sensor was found. Where a reading gave no light, the EV's place says why: "too dark" beside the lux, when the light is darker than the sensor reads reliably, and "too bright" or "unsteady" beside "--", since no lux is made of a light that kept changing, or of one over 100 000 lux, which is as far as the sensor's maker measured it.
- **Each control**, with a star after its name while it is closed and a dash while it is open. "Read" is the reading button, "Settings" the settings button and "Push" the push of the knob. "A" and "B" are the knob's two turning contacts, which close one after the other as it is turned and are both open while it rests in a click.
- **The clicks turned**, at the right of the knob's line, since the screen opened. A click on adds one and a click back takes one away, as far as 99 either way.
- **What woke the meter**, at the bottom: "power-up" when the battery was joined or the board reset, "switch" for the power switch, "Read" for the reading button, "knob" for the knob, and "timer" when the meter woke by itself, which it does after every control was held closed as it slept, and found some of them still held.

![The diagnostics screen of a meter whose last store failed. The last store failed, "Store failed": In place of what woke the meter. The meter tries again by itself, and the line goes when a store works.](screens/diagnostics-store.svg)

If the bottom line says "Store failed" instead, the meter could not keep what it is set to in the board's memory. It goes on working, and tries again by itself: 10 seconds later, then after 20 seconds, then 40 and so on, and once more as it goes to sleep or is switched off. When a store works the line says what woke the meter again. A meter that sleeps while it says "Store failed" wakes as it was last stored, which after a memory that never stored is a new meter with no calibration, and it does not say "Store failed" again until a store next fails. A meter that stores never shows the line, and nothing says that a store worked. What to do about one that shows it is in the build guide, under ["Checking the wiring"](build.md#checking-the-wiring).

![The sensor's page of the diagnostics screen: read by the meter's own rule in daylight, and held at one sensitivity in a dim room. The light on the sensor, "530 lux": As on the first page, with its EV at the right. Counts, "Counts 947": The number the sensor gave for that light. White channel, "White 1894": The counts of the sensor's second channel. How the sensor is read, "By rule x1/8 100ms": By the meter's own rule, as for every reading. Gain and integration time, "x1/8 100ms": What the counts were taken at. It is highlighted, so turning the knob changes it. Held at one sensitivity, "Held at x2 800ms": One click back from the rule: the sensor stays at gain 2 and 800 ms. Counts, "128": Its counts there, whatever the light, for checking a built meter. The EV they make, "EV 4.4": Still shown, from those counts.](screens/diagnostics-sensor.svg)

The second page is the sensor's, for the checks that want its own figures. It has the same light and EV at the top, read again as the page is turned, and under them:

- **Counts**: the number the sensor gave, from 0 to 65535, that the top line was worked out from. It is shown whatever became of the reading, "too bright" too.
- **White**: the counts of the sensor's white channel, a second channel that answers a wider range of colours than the one the meter reads. No reading uses it. It is there to be written down.
- **How the sensor is read**, at the bottom, with the gain and the integration time the counts were taken at: "x1/8 100ms" is gain 1/8 for 100 ms. "By rule" means the meter chose them by its own rule, as it does for every reading. "Held at" means you chose them.

On this page a turn of the knob chooses how the sensor is read. One click on from "By rule" holds the sensor at its least sensitive, gain 1/8 for 25 ms. Each click on is the next more sensitive, nine in all, and one more is the rule again. One click back from "By rule" is the most sensitive, gain 2 for 800 ms. Held, the sensor stays at that sensitivity whatever the light, and the counts are whatever it then gives. "..." stands for them until the first are in, which takes a little over a second at 800 ms. The lux and the EV are still worked out from them, and mean little when the counts are very few. Counts that make more than 100 000 lux show "--" and "too bright", as they do by the rule. At 65535 the sensor is full, which is ordinary at a sensitive setting in a lit room: the counts still show, no lux or EV is made of them, and the top line says "--" and "too bright", which there means too bright for that sensitivity. Turn to a less sensitive one.

The choice changes nothing else and is not kept. A click on to the next page goes back to the rule, and so does leaving the screen. A reading taken with the reading button is always by the rule.

![The battery's page of the diagnostics screen: a battery with most of its charge, one that is low, and a meter built without the parts that read it. The light on the sensor, "530 lux": As on the other pages, with its EV at the right. The battery, "Battery 3.87 V": A battery that is not low. Its voltage, "3.87 V": As the meter last read it, which it does about once a second. The calibration, "Calibrate not set": As its row of the settings says it. This meter has none. A low battery, "Battery low 3.42 V": It read under 3.50 V. It stays low until it reads 3.60 V, or the meter sleeps. No battery to read, "No battery 0.02 V": Under 2.00 V is no battery: the three parts that read it are not fitted. The meter then never says low.](screens/diagnostics-battery.svg)

The third page is the battery's. It has the same light and EV at the top, and under them two lines. The first is the battery's voltage, as the meter last read it. It reads it about once a second, on every screen, and for the first second after waking "..." stands for it.

- **"Battery"** and a voltage is a battery that is not low. A full one is 4.2 V.
- **"Battery low"** is one that is: it has read under 3.50 V since the meter woke. It stays low until it reads 3.60 V, which a battery in use does not climb back to, so while the meter is awake only charging ends it. Each time the meter wakes it starts again, so a battery resting just over 3.50 V can be low late in one use and not at the start of the next. About a quarter of what the battery holds is then left, give or take, so charge it before going out. The figure can be a tenth of a volt out either way, which is why the meter says only "low" and never how much is left.
- **"No battery"**, with a voltage under 2.00 V, is a meter that cannot see its battery: built without the three small parts that read it, or with one of them not joined. Such a meter works, and never says that its battery is low.
- **"--"** in the voltage's place is a reading the board could not make, or a pin that reads nothing at all.

While the battery charges, the meter reads the battery with the charger on it, which is a higher voltage than the battery has by itself. So a low battery stops being low a few minutes into a charge, and one unplugged after only those few minutes is low again at once. The meter does not know that it is charging, and shows nothing for it.

The main screen says that the battery is low too, with a small battery at its top right: see [when the battery is low](#when-the-battery-is-low).

The second line says what the meter's calibration is, as the Calibrate row of the settings says it: its figure, such as "+0.3", or "not set" on a meter that has none. It is the figure in the EV at the top. The page only says it: the calibration is changed in [the settings](#calibration).

A turn of the knob does nothing on this page, and a click turns back to the first.

No control changes a setting on any page. The reading button takes no reading, a turn on the first page changes nothing but the count, and the result on the main screen is as it was when you leave. The settings button goes back to the settings from any page, as everywhere; it leaves as it is pressed, so its star shows only for a moment. The power switch is not shown, and still switches the meter off at once. The meter stays awake there for 5 minutes untouched, as with Calibrate open; a press or a click is a touch, and keeping a control pressed is not.

What each control should show on a newly wired meter, and what to do when one does not, is in the build guide, under ["Checking the wiring"](build.md#checking-the-wiring).

Its first page is also where a meter is read against a reference, for [calibration](build.md#calibration) and for [checking the meter](build.md#checking-the-meter). The EV there is the EV at ISO 100, with the calibration in it, and it is read again without a press. The checks that use the sensor's page are in the build guide too, under ["The sensor's own figures"](build.md#the-sensors-own-figures).

## Switching on, asleep and switched off

![The switch-on picture, which shows for a second when the meter is switched on. The mark: The project's own picture: a cut of meat. The meter's name, "lightmeat": Large, where a result goes. Firmware, "1234abc": The firmware's version, or the commit it was built from.](screens/switch-on.svg)

- **Switched on**, the meter shows the switch-on picture for a second and then the main screen, with everything set as it was left and no result: "--" shows until a reading is taken. A control used during that second ends the picture and does what it does on the main screen.
- **Asleep.** Left alone for 60 seconds the meter sleeps and the screen goes dark. The reading button wakes it and takes a reading in the same press. The knob wakes it and changes nothing. The settings button does not wake it. It wakes on the main screen, with everything set as it was and no result: the reading it slept with is gone.
- **Switched off**, the screen is dark and no control does anything. Only the power switch starts it again. The battery charges whichever way the switch is.

A meter with a dark screen is asleep, switched off or out of battery, so look at the power switch first. A battery that is getting low shows on the main screen before that, as [a small battery at the top right](#when-the-battery-is-low), and its voltage is on the third page of the [diagnostics screen](#the-diagnostics-screen). More is in the build guide, under ["If the meter will not wake"](build.md#if-the-meter-will-not-wake).

## Where the rules are

The spec says exactly what happens and when: the scales and their ends under ["Cameras"](spec-v1.md#cameras), films and reciprocity correction under ["Film and reciprocity"](spec-v1.md#film-and-reciprocity), the screen and every control under ["Screen and controls"](spec-v1.md#screen-and-controls), and sleeping, waking and the power switch under ["Power and memory"](spec-v1.md#power-and-memory).

The pictures here are the meter's own dots: `python3 tools/draw_screens.py` runs the meter's code, draws each screen with its drawing code and adds the labels. The commit they show, "1234abc", is a stand-in.
