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

std::string apertureText(float fNumber) {
  char text[16];
  std::snprintf(text, sizeof text, "f/%g", fNumber);
  return text;
}

// A time on the shutter scale: "1/125", or "1s" for its slowest mark.
std::string shutterText(long denominator) {
  return denominator == 1 ? "1s" : "1/" + std::to_string(denominator);
}

// Thirds of a stop as "+1⅓" or "-⅔"; nothing for zero.
std::string thirdsText(long thirds) {
  if (thirds == 0) return "";
  static const char* const kFractions[] = {"", "⅓", "⅔"};
  long size = std::labs(thirds);
  std::string text = thirds > 0 ? "+" : "-";
  if (size >= 3) text += std::to_string(size / 3);
  return text + kFractions[size % 3];
}
}  // namespace

std::string resultLine(const Camera& camera, const Exposure& exposure) {
  if (exposure.tooLong) return "too long";
  std::string line = camera.set == Set::Time           ? apertureText(exposure.fNumber)
                     : exposure.shutterDenominator > 0 ? shutterText(exposure.shutterDenominator)
                                                       : timeText(exposure.correctedSeconds);
  if (exposure.leftoverThirds != 0) line += " " + thirdsText(exposure.leftoverThirds);
  if (exposure.correctedSeconds > exposure.meteredSeconds) line += " R";
  return line;
}

std::string setValueText(const Camera& camera) {
  if (camera.set == Set::Aperture) return apertureText(camera.fNumber);
  if (camera.seconds <= 1.0f) return shutterText(std::lround(1.0f / camera.seconds));
  // Set times over a second are whole seconds, up to 60.
  char text[16];
  std::snprintf(text, sizeof text, "%gs", camera.seconds);
  return text;
}

std::string compensationText(float stops) {
  return thirdsText(std::lround(stops * 3.0f));
}

std::string cameraText(int number, const char* filmName) {
  return std::to_string(number) + "  " + filmName;
}

std::string ratedIsoText(float iso) {
  char text[16];
  std::snprintf(text, sizeof text, "ISO %g", iso);
  return text;
}
