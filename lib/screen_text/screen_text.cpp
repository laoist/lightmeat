#include "screen_text.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
// A hand-timed exposure: "2.4s", "37s", "2m 14s" or "4h 12m". Each is rounded
// first, so a time that rounds up moves to the next way of writing it.
std::string timeText(float seconds) {
  char text[16];
  long tenths = std::lround(seconds * 10.0f);
  long whole = std::lround(seconds);
  if (tenths < 100) {
    std::snprintf(text, sizeof text, "%ld.%lds", tenths / 10, tenths % 10);
  } else if (whole < 60) {
    std::snprintf(text, sizeof text, "%lds", whole);
  } else if (whole < 3600) {
    std::snprintf(text, sizeof text, "%ldm %lds", whole / 60, whole % 60);
  } else {
    long minutes = std::lround(seconds / 60.0f);
    std::snprintf(text, sizeof text, "%ldh %ldm", minutes / 60, minutes % 60);
  }
  return text;
}

// What the nearest setting still owes, as " +1⅓" or " -⅔"; nothing when it is exact.
std::string leftoverText(int thirds) {
  if (thirds == 0) return "";
  static const char* const kFractions[] = {"", "⅓", "⅔"};
  int size = std::abs(thirds);
  std::string text = thirds > 0 ? " +" : " -";
  if (size >= 3) text += std::to_string(size / 3);
  return text + kFractions[size % 3];
}
}  // namespace

std::string resultLine(const Camera& camera, const Exposure& exposure) {
  if (exposure.tooLong) return "too long";
  std::string line;
  if (camera.set == Set::Time) {
    char text[16];
    std::snprintf(text, sizeof text, "f/%g", exposure.fNumber);
    line = text;
  } else if (exposure.shutterDenominator == 1) {
    line = "1s";
  } else if (exposure.shutterDenominator > 1) {
    line = "1/" + std::to_string(exposure.shutterDenominator);
  } else {
    line = timeText(exposure.correctedSeconds);
  }
  line += leftoverText(exposure.leftoverThirds);
  if (exposure.correctedSeconds > exposure.meteredSeconds) line += " R";
  return line;
}
