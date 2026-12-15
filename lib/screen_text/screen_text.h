#pragma once
#include <string>

#include "exposure.h"

// The large line of the main screen: the time or aperture to use.
std::string resultLine(const Camera& camera, const Exposure& exposure);
