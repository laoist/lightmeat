#pragma once
#include <string>

#include "meter.h"

// What the screen shows for the meter's state: pieces of text, each with its
// own fixed place and size, and which one the knob is on. The code that draws
// the screen only has to place them.
enum class Piece { TopLeft, TopRight, MiddleLeft, MiddleRight, Large, Value };

struct ScreenText {
  std::string topLeft, topRight, middleLeft, middleRight, large;
  std::string leftover;         // small, beside the large piece
  std::string reciprocityMark;  // small, beside the large piece
  std::string value;            // a setting's value: medium, in place of the large piece
  Piece highlighted;
};

ScreenText screenText(const Meter& meter);
