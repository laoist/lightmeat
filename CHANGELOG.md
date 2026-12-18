# Changelog

What changed in each release of the firmware. Each release, with its
`firmware.bin`, is on the
[releases page](https://github.com/laoist/lightmeat/releases).

The entry for 0.1.0 was written by hand. Every entry after it is gathered by
[release-please](https://github.com/googleapis/release-please) from the titles
of the commits since the release before, and lists what is new, fixed or
faster. How a release is made is in
[`CONTRIBUTING.md`](CONTRIBUTING.md#making-a-release).

## [0.3.0](https://github.com/laoist/lightmeat/compare/v0.2.0...v0.3.0) (2026-12-18)


### New

* give the simulator four named scenes to pick, a pinhole camera's among them ([4d35dbb](https://github.com/laoist/lightmeat/commit/4d35dbb2c5fbf86f40b3b0b6bd01e55f185829c3456ddcd70144c70a22ac1f72)), closes [#81](https://github.com/laoist/lightmeat/issues/81)
* let the simulator's sensor go missing, its light go unsteady and its storing be refused ([09611cf](https://github.com/laoist/lightmeat/commit/09611cf5a523b8ec3a3334bfa29e316840c884b5740bd5c76918e977b05ddd47)), closes [#80](https://github.com/laoist/lightmeat/issues/80)
* show "+?" beside a long time on a film whose maker gives no figures ([cdfa3c2](https://github.com/laoist/lightmeat/commit/cdfa3c2a36358b48d1916899894103ce41c93de02878d0d2db76edee52300fbd)), closes [#77](https://github.com/laoist/lightmeat/issues/77)
* show a low battery on the main screen, by turns with the rated ISO ([43e0e3d](https://github.com/laoist/lightmeat/commit/43e0e3d938a5674bd4b35b9694c0705e8b2df0283504ea1cd0cf639cdadd5b50))
* show the calibration on the diagnostics screen, and lock its row against a stray turn ([30e5610](https://github.com/laoist/lightmeat/commit/30e5610b878555985c46cc1d687f5142a19f948fac6b05e9c625ef6b9abaa053)), closes [#71](https://github.com/laoist/lightmeat/issues/71)

## [0.2.0](https://github.com/laoist/lightmeat/compare/v0.1.0...v0.2.0) (2026-12-17)


### ⚠ BREAKING CHANGES

* no reading moves, but "too bright" now begins at more than 100 000 lux on the sensor, about EV 21.9, where it was a full sensor: a light past that was read and is now "too bright". A calibrated meter's readings are as they were and it need not be calibrated again.
* a meter updated to this firmware starts as new, with its cameras, films and sleep setting at a new meter's, and its calibration kept. A meter no longer wakes or switches on with a result on its screen: press the reading button. No meter has been built, so nobody has this to do.
* a meter updated to this firmware starts as new, with its cameras, films and sleep setting at a new meter's, and its "Calibrate" row says "not set": set the figure again from the tape in the lid. No meter has been built, so nobody has this to do.

### New

* follow each film's reciprocity figures as its maker publishes them, and mark a time the meter cannot stand behind ([384af4d](https://github.com/laoist/lightmeat/commit/384af4d4486381ee5a8a6e2549938fc9ea921b76eccfcb8ac79b3347965af90e)), closes [#41](https://github.com/laoist/lightmeat/issues/41)
* give the diagnostics screen one home, and a second page for the sensor's own figures ([e0e3188](https://github.com/laoist/lightmeat/commit/e0e3188ba4643c9351855be23f74727e5b2e05d9bc9800082b2880d25ecae362)), closes [#55](https://github.com/laoist/lightmeat/issues/55)
* know when the battery is low, and show its voltage on the diagnostics screen ([6e7647f](https://github.com/laoist/lightmeat/commit/6e7647f44b9326d456668a47a0a588e5d2f46d2e08a2780f57a781bc12003c42))
* read over a 30° angle, with a 45° tube as a second ([a28cc4d](https://github.com/laoist/lightmeat/commit/a28cc4d8c1ee423a3f9f826cd177608e0c7abcdb552ad22743e7a37f3060d189)), closes [#37](https://github.com/laoist/lightmeat/issues/37)
* say what became of a reading in one type, and never read a full sensor as a light ([898d0c4](https://github.com/laoist/lightmeat/commit/898d0c455b71225b5c3a0ce4ee041073752a0a4bab720e4e0641811637ac4fa6)), closes [#61](https://github.com/laoist/lightmeat/issues/61)
* store calibration apart from the settings ([fd9cb97](https://github.com/laoist/lightmeat/commit/fd9cb970e4b38ef44910f4b53c6df2efa22373e936eba58fa4ad9623af71ede3)), closes [#66](https://github.com/laoist/lightmeat/issues/66)


### Fixed

* act on a store, a read of the sensor or a sleep that the board says failed ([c661491](https://github.com/laoist/lightmeat/commit/c6614913fd6e72550bba5d19a84fc18bd5493b566dc951d6841fdebb9259e5be)), closes [#63](https://github.com/laoist/lightmeat/issues/63)
* do not copy from an empty store in the simulator and the tests ([369b442](https://github.com/laoist/lightmeat/commit/369b4422bccc08be7f03fbe4eedd0e041d956dbb0c114a35e0769731afc2a1fa))
* let the simulator's letter keys work straight after a click on one of its buttons ([e5ac8af](https://github.com/laoist/lightmeat/commit/e5ac8af4b18f2180c75b6f1fafa0ce21057d9eb2e5f013beeb8adfea0118af3d))
* say "too bright" where the sensor maker's correction for bright light ends ([1630996](https://github.com/laoist/lightmeat/commit/16309964912f004f9d8f52a820832188f186d4e3d97f2a09f1964313cb02cca2)), closes [#69](https://github.com/laoist/lightmeat/issues/69)
* show a result only from a reading taken in this waking ([837062f](https://github.com/laoist/lightmeat/commit/837062f40a1201ea3e0b897d8556c3d94d1aa29c165a737cfa608e37d33acadc)), closes [#62](https://github.com/laoist/lightmeat/issues/62)
* take a reading by the sensor maker's own flow chart, in tested code ([8705636](https://github.com/laoist/lightmeat/commit/87056362cea9be383fab2bdd485ea71431dff1b0bf1b79974608d5e0dfc9b6bf)), closes [#45](https://github.com/laoist/lightmeat/issues/45)
* wake with no reading when the stored light is more than the sensor could give ([c908064](https://github.com/laoist/lightmeat/commit/c908064ce218ef5f63b1e50dfc5cd656084c86c0285512c4c0c5883233d597a6))

## 0.1.0 (2026-12-17)

The first numbered release: the firmware as it stood when releases began.

It has not yet run on real parts. Everything below is written and tested on a
computer and runs in the [simulator](https://laoist.github.io/lightmeat/), and
the firmware builds for the board, but no meter has been built from it yet.
What that leaves unknown is under "Known risks" in
[the spec](https://github.com/laoist/lightmeat/blob/main/docs/spec-v1.md#known-risks).

What the meter does at 0.1.0:

- Takes a reflective reading over a 45° angle when the reading button is
  pressed, and keeps it on the screen until the next press.
- Stores four cameras, each with its loaded film, rated ISO, compensation,
  lock and fastest shutter speed.
- Works the same way for every camera, with apertures from f/1 to f/1024: set
  the aperture or the time and it gives the other. From f/32 up a camera can
  have an exact aperture, such as a pinhole's f/300, and a camera can be
  locked, so that its one aperture is not changed by accident.
- Gives short times as the nearest shutter speed, with the leftover in thirds
  of a stop, and times over a second exactly. A result stops at the camera's
  fastest shutter speed.
- Lengthens long times for the loaded film's reciprocity failure, from the
  maker's own figures. Thirty-eight films are built in and four more can be
  entered on the meter.
- Keeps what is changed rarely in its settings, opened with the settings
  button: the film, which value is set, the lock, the fastest speed, the
  camera's aperture, the custom films, sleep, calibration and the firmware's
  version.
- Has a diagnostics screen, reached from the last row of the settings, which
  shows what the sensor and each control are reporting, for checking a meter
  that has just been built.
- Sleeps when left alone for 60 seconds and wakes as it was, and has a power
  switch. Switched on, it shows the mark, its name and its version for a
  second.
