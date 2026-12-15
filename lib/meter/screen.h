#pragma once
#include <string>

#include "meter.h"

// What the screen shows for the meter's state: five pieces of text, and which
// one the knob is on. The code that draws the screen only has to place them.
enum class Piece { TopLeft, TopRight, MiddleLeft, MiddleRight, Large };

struct ScreenText {
  std::string topLeft, topRight, middleLeft, middleRight, large;
  Piece highlighted;
};

ScreenText screenText(const Meter& meter);
