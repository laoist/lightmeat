// SPDX-License-Identifier: GPL-3.0-or-later

#include "screen_text.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
std::string formatted(const char* format, double value) {
  char text[16];
  std::snprintf(text, sizeof text, format, value);
  return text;
}
}  // namespace

// Each way of writing a time is rounded first, so a time that rounds up moves
// to the next way of writing it.
std::string timeText(float seconds) {
  char text[48];  // room for two of the longest numbers a long can hold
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

std::string shutterText(int marking) {
  return marking == 1 ? "1s" : "1/" + std::to_string(marking);
}

std::string secondsText(float seconds) { return formatted("%gs", seconds); }

std::string minutesOrHoursText(float seconds) {
  return seconds < 3600.0f ? formatted("%gm", seconds / 60.0f) : formatted("%gh", seconds / 3600.0f);
}

std::string apertureText(float fNumber) { return formatted("f/%g", fNumber); }

// The way cameras show them. Plain digits stay clear on a small screen where
// a ⅓ does not.
std::string thirdsText(long thirds) {
  if (thirds == 0) return "0.0";
  static const char* const kDecimals[] = {".0", ".3", ".7"};
  long size = std::labs(thirds);
  return (thirds > 0 ? "+" : "-") + std::to_string(size / 3) + kDecimals[size % 3];
}

std::string isoText(float iso) { return formatted("%g", iso); }

std::string exponentText(float exponent) { return formatted("%.2f", exponent); }

std::string stopsText(float stops) { return formatted("%+.1f", stops); }

std::string evText(float ev) {
  const std::string text = formatted("%.1f", ev);
  return text == "-0.0" ? "0.0" : text;  // an EV a hair under zero
}

std::string placeText(int place, int count) {
  return std::to_string(place) + "/" + std::to_string(count);
}

// Rounded first, as a time is, so a light that rounds up moves to the next way
// of writing it.
std::string luxText(float lux) {
  const float kMostLux = 999999.0f;  // six digits, which is all a light is given room for
  if (!(lux > 0.0f)) lux = 0.0f;     // and one that is not a number
  if (lux > kMostLux) lux = kMostLux;
  // Room for any two longs, which is what the compiler counts, not the six digits kept to.
  char text[48];
  long hundredths = std::lround(lux * 100.0f);
  long tenths = std::lround(lux * 10.0f);
  if (hundredths < 1000) {
    std::snprintf(text, sizeof text, "%ld.%02ld", hundredths / 100, hundredths % 100);
  } else if (tenths < 1000) {
    std::snprintf(text, sizeof text, "%ld.%ld", tenths / 10, tenths % 10);
  } else {
    std::snprintf(text, sizeof text, "%ld", std::lround(lux));
  }
  return text;
}

std::string countText(int count) { return (count > 0 ? "+" : "") + std::to_string(count); }

std::string voltsText(unsigned millivolts) {
  char text[32];  // room for any unsigned, which is what the compiler counts
  std::snprintf(text, sizeof text, "%u.%02u V", millivolts / 1000, millivolts % 1000 / 10);
  return text;
}
