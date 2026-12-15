# lightmeat

An open-source, physical light meter for film photographers, covering both lens cameras and pinhole cameras.

## Language

**Meter**:
The lightmeat device itself: a standalone physical object that measures light and calculates an exposure.
_Avoid_: App, gadget, sensor (the sensor is one part of the meter)

**Reflective metering**:
Measuring the light bouncing off the scene, with the meter pointing the same way as the camera. The only metering method the meter supports.
_Avoid_: Reflected metering, averaging

**Metering angle**:
The width of the cone of scene the meter takes its reading from.
_Avoid_: Field of view, acceptance angle, coverage

**Reading**:
One measurement of scene brightness taken by the meter.
_Avoid_: Sample, measurement

**EV**:
The single brightness figure a reading produces, before rated ISO, aperture or compensation are applied. The figure compared against a reference during calibration.
_Avoid_: Light value, LV, brightness

**Reciprocity failure**:
The loss of film sensitivity during long exposures, which makes the metered exposure time too short.
_Avoid_: Schwarzschild effect, reciprocity (alone)

**Reciprocity correction**:
The lengthening of an exposure time to compensate for reciprocity failure. Each film defines it as a threshold, below which nothing is corrected, and an exponent applied to longer times.
_Avoid_: Reciprocity compensation, reciprocity factor

**Metered time**:
The exposure time calculated directly from a reading, before any reciprocity correction.
_Avoid_: Raw time, indicated time

**Corrected time**:
The metered time after reciprocity correction: the time the photographer should actually use.
_Avoid_: Adjusted time, final time

**Film**:
A film stock as the meter knows it: a name, a box speed and a reciprocity correction.
_Avoid_: Film profile, stock, emulsion

**Custom film**:
A film the user defines on the meter by entering its box speed and reciprocity correction, because it is not among the built-in films. It has a numbered slot instead of a name.
_Avoid_: User film, unlisted film

**Camera**:
A camera the user owns, stored on the meter together with the film loaded in it, its rated ISO and its compensation. Either a pinhole camera or a lens camera.
_Avoid_: Profile, preset, mode

**Pinhole camera**:
A camera with one fixed aperture, given as an f-number, and no shutter scale. It is timed by hand, so the meter gives exact times.
_Avoid_: Fixed-aperture mode

**Lens camera**:
A camera whose aperture and shutter speed both come from standard scales, for which the meter gives the nearest setting on those scales. Times longer than the shutter scale are exact, as for a pinhole camera.
_Avoid_: Regular camera, normal camera

**Calibration**:
The one-time adjustment, in stops, that makes a particular meter agree with a trusted reference when both read the same evenly lit surface.
_Avoid_: Offset, trim, tuning

**Box speed**:
The ISO the manufacturer gives a film. A property of the film, never changed by the user.
_Avoid_: Nominal ISO, film speed, ISO (alone, when the distinction matters)

**Rated ISO**:
The ISO the photographer has chosen to shoot the roll loaded in a camera at. Starts at box speed, and is what an exposure is calculated from.
_Avoid_: Exposure index, EI, push/pull setting

**Compensation**:
A single adjustment in stops, set per camera, covering everything that adds or removes light after the reading: filters, bellows extension, personal preference.
_Avoid_: Filter factor, exposure compensation, bias
