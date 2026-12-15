#pragma once
#include <string>

#include "exposure.h"

// The large line of the main screen: the time or aperture to use.
std::string resultLine(const Camera& camera, const Exposure& exposure);

// The middle line: the set value on the left, the compensation on the right.
std::string setValueText(const Camera& camera);
std::string compensationText(float stops);  // empty when there is none

// The top line: the camera and its film on the left, the rated ISO on the right.
std::string cameraText(int number, const char* filmName);
std::string ratedIsoText(float iso);
