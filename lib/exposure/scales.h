#pragma once
// The scales the knob steps values along (see docs/spec-v1.md). Each step
// function moves a value by a number of clicks and stops at the ends.

extern const float kApertureScale[];
extern const int kApertureCount;

// Shutter speeds as their markings: 1/x s, from 1 s to the fastest.
extern const int kShutterScale[];
extern const int kShutterCount;

float stepRatedIso(float iso, int clicks);
float stepCompensation(float stops, int clicks);  // a click is a third of a stop
float stepAperture(float fNumber, int clicks);
float stepSetSeconds(float seconds, int clicks);  // a click on is the next longer time

// A custom film's reciprocity correction. Its box speed steps like a rated ISO.
float stepThresholdSeconds(float seconds, int clicks);
float stepExponent(float exponent, int clicks);  // a click is 0.01

float stepCalibration(float stops, int clicks);  // a click is a tenth of a stop
