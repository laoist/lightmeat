#pragma once
#include <string>

#include "exposure.h"

// The result: the time or aperture to use, shown large. Beside it go two small
// pieces: the leftover, and an R when reciprocity correction lengthened the time.
std::string resultText(const Camera& camera, const Exposure& exposure);
std::string leftoverText(const Exposure& exposure);     // empty when the result is exact
std::string reciprocityMark(const Exposure& exposure);  // "R" or empty

// The middle line: the set value on the left, the compensation on the right.
std::string setValueText(const Camera& camera);
std::string compensationText(float stops);  // empty when there is none

// The top line: the camera and its film on the left, the rated ISO on the right,
// as a bare number.
std::string cameraText(int number, const char* filmName);
std::string ratedIsoText(float iso);
