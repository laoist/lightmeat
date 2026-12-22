# Changelog

What changed in each release of the firmware. Each release, with its
`firmware.bin`, is on the
[releases page](https://github.com/laoist/lightmeat/releases).

The entry for 0.1.0 was written by hand. Every entry after it is gathered by
[release-please](https://github.com/googleapis/release-please) from the titles
of the commits since the release before, and lists what is new, fixed or
faster. How a release is made is in
[`CONTRIBUTING.md`](CONTRIBUTING.md#making-a-release).

## [0.3.1](https://github.com/laoist/lightmeat/compare/v0.3.0...v0.3.1) (2026-12-22)


### Fixed

* give the leftover as exposure where only the time asked for is corrected ([8f21b5b](https://github.com/laoist/lightmeat/commit/8f21b5b744a9323eb0802c99d7c1fdde856315e6fdf9ffd08d2bbc247cd22545))
* leave an overdue warning until the knob is out of its way ([39a1907](https://github.com/laoist/lightmeat/commit/39a1907b1192e921062310c814191e0f5940938adf161474a66b9f4bdc963b26))

## [0.3.0](https://github.com/laoist/lightmeat/compare/v0.2.0...v0.3.0) (2026-12-22)


### New

* give the simulator four named scenes to pick, a pinhole camera's among them ([4d35dbb](https://github.com/laoist/lightmeat/commit/4d35dbb2c5fbf86f40b3b0b6bd01e55f185829c3456ddcd70144c70a22ac1f72)), closes [#81](https://github.com/laoist/lightmeat/issues/81)
* let a time of up to 16 hours be the set value ([f487b61](https://github.com/laoist/lightmeat/commit/f487b615beddd9c3e92a4393f117e165343d03109ebb9509ed3fe22e41be7181)), closes [#84](https://github.com/laoist/lightmeat/issues/84)
* let the simulator's sensor go missing, its light go unsteady and its storing be refused ([09611cf](https://github.com/laoist/lightmeat/commit/09611cf5a523b8ec3a3334bfa29e316840c884b5740bd5c76918e977b05ddd47)), closes [#80](https://github.com/laoist/lightmeat/issues/80)
* show "+?" beside a long time on a film whose maker gives no figures ([cdfa3c2](https://github.com/laoist/lightmeat/commit/cdfa3c2a36358b48d1916899894103ce41c93de02878d0d2db76edee52300fbd)), closes [#77](https://github.com/laoist/lightmeat/issues/77)
* show a low battery on the main screen, by turns with the rated ISO ([43e0e3d](https://github.com/laoist/lightmeat/commit/43e0e3d938a5674bd4b35b9694c0705e8b2df0283504ea1cd0cf639cdadd5b50))
* show the calibration on the diagnostics screen, and lock its row against a stray turn ([30e5610](https://github.com/laoist/lightmeat/commit/30e5610b878555985c46cc1d687f5142a19f948fac6b05e9c625ef6b9abaa053)), closes [#71](https://github.com/laoist/lightmeat/issues/71)


### Fixed

* bring a camera's time back when its fastest speed is put back ([1b8a7fd](https://github.com/laoist/lightmeat/commit/1b8a7fd04713975912d202ce52df4eda1c4b9b97cc9a281dfdf933c7a1c7d397))
* call a build a release only when it is one that is on GitHub ([f02054b](https://github.com/laoist/lightmeat/commit/f02054b0a10ab1d1ce0a5d045394bf91df5f7ed39a4844b8b71f55ed6cf48f2e))
* give a warning its second however often the meter is used ([ab58386](https://github.com/laoist/lightmeat/commit/ab583866b46095773912fed73fad52224459572de9c532ae5583938f2779f6fe))
* give the leftover as exposure on a film that is being corrected ([bfb85b3](https://github.com/laoist/lightmeat/commit/bfb85b30f2b3a7cddfa40c85158b7339510ed34253b904d5b5ade4ed09447c38))
* ignore a sideways scroll over the simulator's knob ([85d6255](https://github.com/laoist/lightmeat/commit/85d62552b58593c8ff18f6b72cf1cdc784dec30c905afe46d18cd39faeb06f8c))
* keep a knob that is still turning from changing what a push confirms ([46adaca](https://github.com/laoist/lightmeat/commit/46adacabd7941012cd91e91dd75298f7325fe10484dbd00667a174f2368e050e))
* keep an exact aperture when the time is set and then the aperture again ([7750271](https://github.com/laoist/lightmeat/commit/775027135f934bdfda9c09d66ce0bece7ed027f990237a3bbc2ad78a703bd445))
* keep the cameras when the memory cannot be read, and say when settings are not kept ([ff628f8](https://github.com/laoist/lightmeat/commit/ff628f8e0163b9e90eae7638886157b150d056bb7a136ac87d332bfe2bf1d445))
* leave a camera's rated ISO alone when its custom film is edited ([3f9ca78](https://github.com/laoist/lightmeat/commit/3f9ca78af7b670cafdeb87d5b35135b48c722b2c335038f13cca7f61bcbc3388))
* let Enter open a link on the simulator's page ([e6b665e](https://github.com/laoist/lightmeat/commit/e6b665e25b0a0d613bf7b01a980b23760bcb7e70ba1a54d6d497fd326eb8af08))
* push the commit that was checked and no other ([59f0045](https://github.com/laoist/lightmeat/commit/59f004507f421f121635dc5789c81b2a32b48a09c3b16f748a15f0948898603b))
* show an EV just under zero as 0.0, not -0.0 ([f6dde39](https://github.com/laoist/lightmeat/commit/f6dde39c9838b4e4d4d481675daf7dbfc4fa6c7e82cbea25b5cef8354545cf20))
* shut the sensor down when a reading fails because its counts could not be read ([fceebcf](https://github.com/laoist/lightmeat/commit/fceebcf296468fa0a5e6f6a0633f796c3a8445cb8a3757df57a672726ea75143))
* store the settings on time while the calibration cannot be stored ([01a552b](https://github.com/laoist/lightmeat/commit/01a552bae88c027575d55d9f86286e4383140a5d149d6e6569976e6af850aa8f))
* take a press made just before the meter would sleep ([be9853c](https://github.com/laoist/lightmeat/commit/be9853ccfb322317b59c88d46e7a87996b0ee7ac417256331a91c27b032c9b8b))
* take one reading for a held button whose contact flickers ([7ff0739](https://github.com/laoist/lightmeat/commit/7ff073982613eb9cc443b43db13c722d56d6e76c9bb676bc3e06557d0bfe9f89))
* turn the simulator's knob as far for a scroll in lines or pages as in px ([f5c53f9](https://github.com/laoist/lightmeat/commit/f5c53f983b9a55b103c73552abda39b15d8f7930baf68a44e50deea47f7dbd27))
* turn the simulator's knob by how far a scroll goes, and count both of two quick clicks ([f9cff51](https://github.com/laoist/lightmeat/commit/f9cff5149ce0ff65dc51dcd6e061360ad4e38cddf613e7b6a0d3603d818d9942))
* turn the simulator's knob by how far a scroll goes, not by its events ([ce67d54](https://github.com/laoist/lightmeat/commit/ce67d5414ee3c539d667889e993af1a9a6750835771c88a473c82dfe437e1ba1))
* warn on the main screen when the calibration cannot be read ([3bcadf9](https://github.com/laoist/lightmeat/commit/3bcadf9ac9063962b8e20b7c127e44a595e710c5f525337f6c9327de13be6387))


### Faster

* leave the screen alone while the knob hides a warning ([736bf6a](https://github.com/laoist/lightmeat/commit/736bf6a0545db02ca98f6f1794d37053b4d70b824698be6e939a39d19bdb4756))
* read dim light in half the time by passing over settings that cannot be enough ([399018c](https://github.com/laoist/lightmeat/commit/399018cecfbb574b06b66a129516cccf09c3cb99cd39b1de8627b1e695ef9a3d))
* work the diagnostics screen out only when it may have changed ([1be3120](https://github.com/laoist/lightmeat/commit/1be312044814027b425652c6139642a91bef592cda59d3d20cd286a8184864d6))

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
