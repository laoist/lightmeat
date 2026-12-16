#include "display.h"

#include <string>

namespace {
const int kScreenWidth = 128;

// There are three sizes of text, and every piece always uses the same one, at
// the same place, whatever it says.
// Small is bold with every character 7 dots wide, so a line holds 17.
const uint8_t* const kSmall = u8g2_font_7x13B_tf;
const uint8_t* const kLarge = u8g2_font_helvB18_tf;
// A setting's value. "Fomapan 400" is 121 dots wide in this and would not fit in kLarge.
const uint8_t* const kMedium = u8g2_font_helvB14_tf;

// Where each line of text sits: the row of dots its letters stand on.
const int kTopLine = 10;
const int kMiddleLine = 24;
const int kLeftoverLine = 41;
const int kResultLine = 58;
const int kValueLine = 52;

const int kMargin = 1;  // text keeps 1 dot from the edge, room for a highlight round it
const int kGap = 4;     // least space between pieces that share a line

// Draws one piece of text against the left or right edge, highlighted as dark
// text on a lit block if the knob is on it. Returns the width it takes.
int piece(u8g2_t* display, const uint8_t* font, int baseline, const std::string& text,
          bool atRight, bool lit) {
  if (text.empty()) return 0;
  u8g2_SetFont(display, font);
  int width = u8g2_GetUTF8Width(display, text.c_str());
  int x = atRight ? kScreenWidth - kMargin - width : kMargin;
  if (lit) {
    int top = baseline - u8g2_GetAscent(display) - 1;
    int height = u8g2_GetAscent(display) - u8g2_GetDescent(display) + 2;
    u8g2_DrawBox(display, x - kMargin, top, width + 2 * kMargin, height);
    u8g2_SetDrawColor(display, 0);
  }
  u8g2_DrawUTF8(display, x, baseline, text.c_str());
  u8g2_SetDrawColor(display, 1);
  return width + 2 * kMargin;
}

// Whether two pieces sharing a line leave the gap between them.
bool fit(int left, int right) {
  return left + right + (left && right ? kGap : 0) <= kScreenWidth;
}
}  // namespace

bool drawScreen(u8g2_t* display, const ScreenText& text) {
  u8g2_ClearBuffer(display);
  u8g2_SetFontMode(display, 1);  // letters draw only their own dots, so they can sit on a lit block
  u8g2_SetDrawColor(display, 1);
  Piece lit = text.highlighted;

  int topLeft = piece(display, kSmall, kTopLine, text.topLeft, false, lit == Piece::TopLeft);
  int topRight = piece(display, kSmall, kTopLine, text.topRight, true, lit == Piece::TopRight);
  int middleLeft =
      piece(display, kSmall, kMiddleLine, text.middleLeft, false, lit == Piece::MiddleLeft);
  int middleRight =
      piece(display, kSmall, kMiddleLine, text.middleRight, true, lit == Piece::MiddleRight);

  // The result is large at the left. Its leftover and reciprocity mark are
  // small, one above the other, at the right. The knob is never on any of them.
  int large = piece(display, kLarge, kResultLine, text.large, false, false);
  int leftover = piece(display, kSmall, kLeftoverLine, text.leftover, true, false);
  int mark = piece(display, kSmall, kResultLine, text.reciprocityMark, true, false);

  int value = piece(display, kMedium, kValueLine, text.value, false, lit == Piece::Value);

  return fit(topLeft, topRight) && fit(middleLeft, middleRight) && fit(large, leftover) &&
         fit(large, mark) && fit(value, 0);
}
