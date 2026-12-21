// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <string>

// How the meter writes its numbers. Nothing in here knows a camera or a
// result, or chooses what to show: every word on the screen, and every choice
// of which number goes where, is in lib/meter/screen.

// A hand-timed exposure: "2.4s", "37s", "2m 14s" or "4h 12m".
std::string timeText(float seconds);
// A marking on the shutter scale, the x of 1/x s: "1/125", or "1s" for its slowest.
std::string shutterText(int marking);
// A time picked from a list and not worked out, as a plain number of seconds: "2s", "0.5s".
std::string secondsText(float seconds);
// A time picked from a list that is whole minutes or whole hours, as its
// number and one letter: "2m", "30m", "1h", "16h". Hours from an hour up.
std::string minutesOrHoursText(float seconds);

std::string apertureText(float fNumber);  // "f/5.6"

// A number of thirds of a stop: "+0.3", "-0.7", "+1.0", and "0.0" for none.
std::string thirdsText(long thirds);

std::string isoText(float iso);  // a bare number: "400"

std::string exponentText(float exponent);  // to two places: "1.31"

// To a tenth: stops with their sign, "+0.3", and an EV without, "15.3".
std::string stopsText(float stops);
std::string evText(float ev);

// How far through a list: a place, counted from 1, and how many there are. "12/42".
std::string placeText(int place, int count);

// A light in lux, as a bare number of six digits at most: "0.03", "58.9", "1884".
std::string luxText(float lux);

// A count that goes either way, with its sign: "+3", "-2", and "0" for none.
std::string countText(int count);

// A voltage, from its millivolts, in volts to a hundredth: "3.87 V". The
// thousandths are cut off and not rounded.
std::string voltsText(unsigned millivolts);
