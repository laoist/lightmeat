#pragma once

// The exposure sums: no hardware in here, so it is tested on a computer.
// Vocabulary follows GLOSSARY.md.

struct Film {
  float thresholdSeconds;  // no correction at or below this
  float exponent;
};

enum class Kind { Pinhole, Lens };
enum class Set { Aperture, Time };  // which one the user chose; the meter gives the other

struct Camera {
  Kind kind;
  Set set;
  float fNumber;  // when the aperture is set
  float seconds;  // when the time is set: real time on the shutter
  float ratedIso;
  float compensationStops;  // positive means more exposure
  Film film;
};

struct Exposure {
  float fNumber;           // aperture to use
  int shutterDenominator;  // 1/x s on the shutter scale; 0 when the time is exact
  int leftoverThirds;      // exposure still owed after snapping, in thirds of a stop
  float meteredSeconds;
  float correctedSeconds;
  bool tooLong;  // corrected time is over 24 hours
};

Exposure expose(float ev, const Camera& camera);
