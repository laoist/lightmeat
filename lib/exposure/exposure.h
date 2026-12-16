#pragma once

// The exposure sums: no hardware in here, so it is tested on a computer.
// Vocabulary follows GLOSSARY.md.

// A film's reciprocity correction.
struct Reciprocity {
  float thresholdSeconds;  // no correction at or below this
  float exponent;          // 1 means no correction
};

enum class Set { Aperture, Time };  // which one the user chose; the meter gives the other

struct Camera {
  Set set;
  float fNumber;            // when the aperture is set
  float seconds;            // when the time is set: real time on the shutter
  float fastestSeconds;     // its fastest shutter speed: a result is never a shorter time
  float ratedIso;
  float compensationStops;  // positive means more exposure
  Reciprocity reciprocity;  // of the loaded film
};

struct Exposure {
  float fNumber;           // aperture to use
  int shutterDenominator;  // 1/x s on the shutter scale; 0 when the time is exact
  int leftoverThirds;      // exposure still owed after snapping, in thirds of a stop
  float meteredSeconds;
  float correctedSeconds;
  bool tooLong;            // corrected time is over 24 hours
};

Exposure expose(float ev, const Camera& camera);

// The EV of a reading, from the light on the sensor behind the metering tube.
float evFromLux(float lux, float calibrationStops);

// Whether the light on the sensor is too little to read reliably.
bool tooDark(float lux);
