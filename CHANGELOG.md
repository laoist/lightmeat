# Changelog

What changed in each release of the firmware. Each release, with its
`firmware.bin`, is on the
[releases page](https://github.com/laoist/lightmeat/releases).

The entry for 0.1.0 was written by hand. Every entry after it is gathered by
[release-please](https://github.com/googleapis/release-please) from the titles
of the commits since the release before, and lists what is new, fixed or
faster. How a release is made is in
[`CONTRIBUTING.md`](CONTRIBUTING.md#making-a-release).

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
