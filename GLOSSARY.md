# lightmeat

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

An open-source, physical light meter for film photographers, covering both lens cameras and pinhole cameras.

## Language

**Meter**:
The lightmeat device itself: a standalone physical object that measures light and calculates an exposure.
_Avoid_: App, gadget, sensor (the sensor is one part of the meter)

**Reading button**:
The button on the meter that takes a reading.
_Avoid_: Shutter button, trigger, measure button

**Knob**:
The one rotary control on the meter. It can be turned and clicked. A press of it is a click, which counts as the knob is pressed, however long the press lasts.
_Avoid_: Encoder, dial, wheel, joystick

**Settings button**:
The small button on the meter that opens the settings and, in them, goes back one level. It cannot wake the meter.
_Avoid_: Menu button, back button, mode button, set button

**Power switch**:
The slide switch on the meter that switches it off and on. The firmware reads it; it does not cut the battery off. Switched off, the meter is in a sleep that only the switch ends, which is not the same as asleep: a meter left alone sleeps, and its controls wake it.
_Avoid_: Power button, on/off button, battery switch, kill switch

**Reflective metering**:
Measuring the light bouncing off the scene, with the meter pointing the same way as the camera. The only metering method the meter supports.
_Avoid_: Reflected metering, averaging

**Metering angle**:
The width of the cone of scene the meter takes its reading from.
_Avoid_: Field of view, acceptance angle, coverage

**Tube**:
The short dark hole in front of the sensor that blocks light from the sides and so sets the metering angle. A separate plug pressed into the case.
_Avoid_: Baffle, hood, snoot, lens

**Barrel**:
The part of the case that stands out of the front face round the tube, where the tube is longer than the case is deep in front of the sensor. It is part of the case; the tube is the plug inside it.
_Avoid_: Lens, snout, nozzle

**Front face**:
The face of the meter that points at the scene. It carries the sensor and the tube.
_Avoid_: Top, sensor side, business end

**Back face**:
The face of the meter that points at the user. It carries the screen, the knob, the reading button and the settings button.
_Avoid_: Rear, screen side, user side

**Shoe foot**:
The removable piece that lets the meter sit in a camera's flash shoe.
_Avoid_: Hot shoe mount, cold shoe adapter, bracket

**Reading**:
One measurement of scene brightness taken by the meter. It ends in one of five ways, and the meter says which: a light the meter stands behind, too dark, too bright, unsteady, or no answer from the sensor. Only the first has a lux, and the meter gives a result from no other.
_Avoid_: Sample, measurement

**Held reading**:
The light of the last reading taken in this waking, where that reading was a light the meter stands behind. It gives the result and can become a set value. It is not stored, so it does not outlive the waking it was taken in. A reading that ended any other way is not held, and none is until the first reading of a waking is taken, which is not the same as a reading that was too dark.
_Avoid_: Usable reading, last value, current lux

**Waking**:
One stretch of the meter being awake: from its being woken, switched on, powered up or restarted until it next sleeps or is switched off. The screen shows a result only from a reading taken in the waking it is in. A waking is the stretch, however it began. To wake, and waking from sleep, are one of the ways a waking begins, and the only one that never shows the switch-on picture.
_Avoid_: Session, power cycle

**Too dark**:
What became of a reading whose light is under the floor: fewer than 15 counts at the sensor's most sensitive setting.
_Avoid_: Underexposed, out of range

**Too bright**:
What became of a reading whose light is more than 100 000 lux on the sensor, which is as far as the sensor's maker measured it and fitted the correction for bright light, or whose sensor was full. Past there the formula's figure has nothing measured under it, so no exposure is made of it. At the sensor's least sensitive setting it begins at 10 164 counts, well short of full.
_Avoid_: Overexposed, saturated, clipped, out of range

**Unsteady**:
What became of a reading whose light kept changing until its fourteen tries ran out, with its last counts neither in range nor too dark nor too bright. No average is taken.
_Avoid_: Unstable, timeout, no lock

**Full**:
A sensor that counts all its 16 bits hold, 65 535. The light is then that much or more, by an amount nobody knows, so a full count is never turned into a light, at any sensitivity. "Too bright" begins long before the sensor is full.
_Avoid_: Saturated, clipped, overflowed, maxed out

**In range**:
Counts that are a light the meter stands behind, at the sensitivity they were taken at: more than 100, or at the most sensitive setting 15 or more; no more than 10 000, or at 25 ms as many as make no more than 100 000 lux; and at gain 1 or 2 no more than 100 lux.
_Avoid_: Valid, good, usable

**Counts**:
The number the sensor gives for the light on it, from 0 to 65 535. What it means in lux depends on the sensitivity it was taken at. A reading may take counts at several sensitivities before it is over, and fourteen at most.
_Avoid_: Raw value, ALS, sample

**Gain**:
How much the sensor amplifies what it collects: 1/8, 1/4, 1 or 2.
_Avoid_: Amplification, range

**Integration time**:
How long the sensor collects light for one set of counts: 25, 50, 100, 200, 400 or 800 ms.
_Avoid_: Exposure time (that is the camera's), sample time

**Sensitivity**:
The sensor's gain and its integration time together: what the meter sets before it takes counts. Not a film's sensitivity, which is its box speed.
_Avoid_: Range, mode, configuration

**Rest**:
The time the meter leaves the sensor alone after setting its sensitivity, before its counts are those of the new sensitivity.
_Avoid_: Delay, wait, settle time

**White channel**:
The sensor's second channel, which answers a wider range of colours than the one the meter reads the light from. Its counts are shown on the diagnostics screen's second page, for checking a built meter. No reading uses them.
_Avoid_: Clear channel, infrared channel, broadband

**Held sensitivity**:
The one sensitivity the sensor is kept at on the diagnostics screen's second page, once the knob has chosen that in place of the meter's own rule. The counts are then whatever the sensor gives there. Counts that make more than 100 000 lux are said to be too bright, as they are by the rule, and so is a full sensor, for that sensitivity. It is for checking a built meter, it is not stored, and no reading the meter gives a result from is taken that way.
_Avoid_: Manual mode, fixed range, locked gain (a lock is a camera's, or the calibration's)

**EV**:
The single brightness figure a reading produces, before rated ISO, aperture or compensation are applied. The figure compared against a reference during calibration.
_Avoid_: Light value, LV, brightness

**Reciprocity failure**:
The loss of film sensitivity during long exposures, which makes the metered exposure time too short.
_Avoid_: Schwarzschild effect, reciprocity (alone)

**Reciprocity correction**:
The lengthening of an exposure time to compensate for reciprocity failure. Each film defines it. A built-in film holds its maker's figures as published: a table of points, with nothing corrected below the first, or the threshold and exponent that its maker prints. A built-in film whose maker publishes no figures is not corrected at any length. A custom film holds a threshold, below which nothing is corrected, and an exponent applied to longer times.
_Avoid_: Reciprocity compensation, reciprocity factor

**Point**:
One of a film's reciprocity figures: a metered time, and the corrected time for it. A threshold is a point that is not corrected.
_Avoid_: Sample, knot, data point

**Step**:
Where a film's maker says that nothing is needed under some time and gives a correction at that time, so that the corrected time jumps there. Acros II and Pancro 400 have one.
_Avoid_: Jump, cliff, ramp (a ramp is what a step is not)

**Metered time**:
The exposure time calculated directly from a reading, before any reciprocity correction.
_Avoid_: Raw time, indicated time

**Corrected time**:
The metered time after reciprocity correction: the time the photographer should actually use.
_Avoid_: Adjusted time, final time

**Film**:
A film stock as the meter knows it: a name, a box speed and a reciprocity correction.
_Avoid_: Film profile, stock, emulsion

**Built-in film**:
A film that comes with the meter, with what its maker publishes of its reciprocity correction: a threshold and an exponent, a table of points, or no figures, only the time up to which no correction is needed.
_Avoid_: Preset film, default film, stock film

**Custom film**:
A film the user defines on the meter by entering its box speed and reciprocity correction, because it is not among the built-in films. It cannot be given a name of its own: it goes by its numbered slot, "Custom 1" to "Custom 4". Its numbers are entered from the settings, whether or not a camera has it loaded.
_Avoid_: User film, unlisted film

**Camera**:
A camera the user owns, stored on the meter together with its aperture or time setting, the film loaded in it, its rated ISO, its compensation, its lock and its fastest speed. The meter treats every camera the same way, whether it has a lens or a pinhole.
_Avoid_: Profile, preset, mode, camera kind

**Set value**:
The aperture or the time the user has chosen on a camera. The meter works out the other one.
_Avoid_: Priority, mode, fixed value

**Lock**:
A camera's own setting that keeps the knob off its set value, so that the set value is not changed by accident. A pinhole camera is a camera that is locked. Each camera has one, and it is stored. "The lock", with nothing near it to say whose, is this one. The calibration lock is the meter's, and another thing.
_Avoid_: Pinhole mode, fixed aperture, knob lock, hold

**Exact aperture**:
A camera's aperture as a whole f-number from f/32 to f/1024, where the apertures on the scale are too far apart for a pinhole: f/300, and not the nearest on the scale, f/287. Any camera can have one. It is entered in the "Aperture" row of the settings; the knob on the main screen keeps to the scale, and a turn there takes an exact aperture back onto it. Not a result's aperture, which is always one on the scale.
_Avoid_: Pinhole aperture, custom aperture, fine aperture, true aperture

**Fastest speed**:
The fastest shutter speed a camera has: one of the shutter speeds on the meter's scale, set for each camera. For that camera the scale ends there, so a result that would be faster is given as the fastest speed with the rest as its leftover, and the camera's time is never set faster: a faster one that was chosen before is held there, and comes back if the fastest speed does.
_Avoid_: Top speed, maximum speed, shutter limit, speed cap

**Result**:
The aperture or the time the meter gives for a reading: whichever one is not the set value.
_Avoid_: Answer, output, suggestion

**Leftover**:
The exposure still owed once a result has been moved to the nearest setting on its scale, in thirds of a stop. Positive means the setting gives too little exposure, and negative too much.
_Avoid_: Remainder, error, deviation

**Main screen**:
What the meter shows in use: the selected camera, its film and settings, and the result of the last reading of this waking, or why that reading gave none, or that none has been taken.
_Avoid_: Home screen, default view, dashboard

**Mark**:
The project's own picture: a cut of meat with a round bone in it and a line of fat. Where it may go is in `docs/brand.md`. On the meter's screen it is in the switch-on picture and nowhere else. Not the reciprocity mark, the doubt mark, the shortfall mark or the battery mark.
_Avoid_: Logo, icon, badge

**Switch-on picture**:
What the meter shows for a second when it is switched on, before the main screen: the mark, the name and the firmware's version or, if it was not built at a release, the commit it was built from. It is never shown on waking from sleep.
_Avoid_: Splash screen, boot screen, start-up screen

**Armed**:
Of a way of waking a sleeping meter: the chip has been set to wake it that way. There are three, each armed before a sleep: the controls, the timer and the power switch. The chip can refuse to arm one, and a way that is not armed does not wake the meter.
_Avoid_: Enabled, set (a set value is something else)

**Restart**:
What the meter does in place of sleeping when no way of waking it can be armed: it starts again as the board's Reset button would start it, as it was last stored and with no reading, and shows the switch-on picture. It is not waking from sleep, which never shows that picture.
_Avoid_: Reboot, crash

**Settings**:
The second screen, opened with the settings button, for what is changed rarely. It is a list of rows: the film, which value is set, the lock, the fastest speed, the camera's aperture, the custom films, the sleep setting, the calibration lock, calibration, the firmware's version or commit and the way to the diagnostics screen.
_Avoid_: Menu, options, preferences, config

**Diagnostics screen**:
The screen for building and checking a meter, opened from the last row of the settings. It shows what the parts are reporting, on three pages that a click of the knob turns through. The first has the light on the sensor, read again and again, each control as closed or open, the knob's clicks, and what woke the meter, or in that line's place that the meter's last store failed. It is where a meter is read against a reference, for calibration and for the check of it. The second, the sensor's page, has the same light with the sensor's counts, its white channel's counts and the sensitivity they were taken at, and there a turn of the knob can hold the sensor at one sensitivity. The third, the battery's page, has the same light and the battery's voltage, says when the battery is low, and says what the calibration is, in the words its row of the settings has. No control changes a setting on any page, and the settings button leaves it.
_Avoid_: Debug screen, test mode, service menu, self-test

**Low battery**:
What the meter says of its battery, and all it says: that it is low. The main screen says it with the battery mark, and the diagnostics screen in words. The battery is low once its voltage reads under 3.50 V, and stays low until it reads 3.60 V or more, which takes charging it, or until the meter sleeps: it is worked out afresh at each waking. The meter gives no level and no percentage, since the voltage it can read does not tell one. Only the diagnostics screen shows the voltage as a figure. Reading the battery's voltage is not a reading, which is always of the light.
_Avoid_: Battery level, state of charge, percentage, battery gauge, flat (a flat battery runs nothing; a low one still does)

**Battery mark**:
The small battery on its side, with one bar left in it, that the main screen shows while the battery is low. It takes turns with the rated ISO at the right of the top line: it has the ISO's place for the last second of every four, and never while the knob is on the ISO. The four seconds are a round, and a round starts whenever the meter shows a screen. It says that the battery is low and nothing of how much is left. It is drawn, and has no words on the screen.
_Avoid_: Battery icon, battery indicator, battery warning, battery symbol, low mark, mark (alone: that is the project's picture)

**Row**:
One line of a list on the screen: a name at the left and its value, if it has one, at the right. The settings are rows, and so are the list of films, the list of custom films and a custom film's numbers.
_Avoid_: Item, entry, option, line

**Place**:
How far through the list of films the highlight is, shown at the right of the list's top line as "12/42": the film the knob is on, counted from 1, and how many films the list has, built-in and custom.
_Avoid_: Index, page, counter, scroll bar

**Reciprocity mark**:
The "R" shown beside a result when reciprocity correction has lengthened the time, by figures the meter can stand behind. When the time is the set value, this mark, the doubt mark and the shortfall mark are beside the aperture, by the same rules.
_Avoid_: R flag, correction warning, asterisk

**Doubt mark**:
The "R?" shown in the reciprocity mark's place beside a time that was lengthened and that the meter cannot stand behind: the metered time is past the end of the film's figures, and the time is lengthened as the last of them go. That is a guess, which may be out either way. A custom film never shows it. Not the shortfall mark, which is beside a time that was not lengthened.
_Avoid_: Warning mark, question mark, guess mark, second mark

**Shortfall mark**:
The "+?" shown in the reciprocity mark's place beside a time that was not lengthened and that the meter cannot stand behind: the film's maker gives no figures, and the metered time is past the longest one the maker says needs no correction. The time is too short, by an amount nobody publishes. A custom film never shows it.
_Avoid_: Second doubt mark, plus mark, owed mark (what is owed after a result is the leftover), uncorrected mark, short mark

**Simulator**:
The meter running in a web page: the firmware's own code, with the page standing in for the reading button, the knob, the settings button, the power switch, the sensor and the screen.
_Avoid_: Emulator, demo, mock-up

**Release**:
A commit on `main` that has a number, its version, such as 0.3.0. It is the commit that raised the version in `version.txt`, tagged `v0.3.0`, with what changed since the release before and the firmware built from it. A firmware built at a release shows its version, as "v0.3.0", where any other shows its commit.
_Avoid_: Build, version

**Calibration**:
The adjustment, in stops, that makes a particular meter agree with a reference when both read the same evenly lit surface, after the reference's constant is allowed for: every meter is calibrated to K = 12.5. It is made once for a meter, its tube and its firmware, and again if the tube is changed for another or the firmware is updated across a change that moves its readings. It is no setting: the meter stores it apart from its settings, and a meter that has none says "not set" and adds nothing. One that has one it cannot read or trust adds nothing either, says "not read", and warns of it on the main screen: its calibration is **lost**. The settings and the diagnostics screen both say what it is, and the calibration lock keeps it from a turn made by accident.
_Avoid_: Offset, trim, tuning

**Calibration lock**:
What keeps the calibration's row of the settings from opening, so that a click and a turn made by accident do not change the calibration. It is the meter's, with a row of its own, "Cal lock", above the calibration's, and a click on that row flips it. It is not stored: it is on at each waking and each time the settings are opened, and off only from a click on its row until the settings are next left for the main screen. A meter with no calibration has nothing to lock: the row shows "--", and setting a first figure leaves it off until the settings are left. It is not a camera's lock, which is stored and is about a set value. So it is named in full wherever it is first spoken of and wherever a camera's lock could be meant, and is "its lock" or "the lock" only where the calibration alone is being talked of.
_Avoid_: Lock (alone: that is a camera's), cal lock (that is the row's name on the screen), guard, protection, write protection, password

**Reference**:
The other meter that a meter is calibrated against and checked against: a hand-held meter known to be good, a lux meter with a card of known reflectance, a camera's own meter or, last, a phone metering app, which the one test found was up to two stops out. The meter can be no better than it.
_Avoid_: Standard, master, ground truth

**Station**:
One place and one light in the check of a calibrated meter: a surface, lit one way, read by the meter and by the reference. The check has nine, from full sun to the dark end.
_Avoid_: Test point, checkpoint, step

**Record**:
The sheet filled in for one meter when it is calibrated and checked: its firmware, its tube, its reference and the reference's constant, its calibration figure, and each station with whether it passed.
_Avoid_: Report, log, certificate

**Box speed**:
The ISO the manufacturer gives a film. A property of the film, never changed by the user.
_Avoid_: Nominal ISO, film speed, ISO (alone, when the distinction matters)

**Rated ISO**:
The ISO the photographer has chosen to shoot the roll loaded in a camera at. Starts at box speed, and is what an exposure is calculated from.
_Avoid_: Exposure index, EI, push/pull setting

**Compensation**:
A single adjustment in stops, set per camera, covering everything that adds or removes light after the reading: filters, bellows extension, personal preference.
_Avoid_: Filter factor, exposure compensation, bias
