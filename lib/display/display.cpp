#include "display.h"

#include <string>

namespace {
const int kScreenWidth = 128;

// A size of text: its font, and a smaller font for the digits of a fraction.
// There are three sizes and every piece of text always uses the same one, at
// the same place, whatever it says.
struct Type {
  const uint8_t* font;
  const uint8_t* fractionFont;
};
// The small font is bold and every character is 7 dots wide, so a line holds 17.
const Type kSmall = {u8g2_font_7x13B_tf, u8g2_font_4x6_tn};
const Type kLarge = {u8g2_font_helvB18_tf, u8g2_font_helvB08_tn};
// A setting's value. "Fomapan 400" is 121 dots wide in this and would not fit in kLarge.
const Type kMedium = {u8g2_font_helvB14_tf, u8g2_font_4x6_tn};

// Where each line of text sits: the row of dots its letters stand on.
const int kTopLine = 10;
const int kMiddleLine = 24;
const int kLeftoverLine = 41;
const int kResultLine = 58;
const int kValueLine = 52;

const int kMargin = 1;  // text keeps 1 dot from the edge, room for a highlight round it
const int kGap = 4;     // least space between pieces that share a line

// Draws text with its left end at x, or only measures it, and returns where it
// ends. The fonts have no ⅓ or ⅔ (UTF-8 E2 85 93 and E2 85 94), so those are
// made of a small digit at the top left, a slash, and a 3 at the bottom right.
int put(u8g2_t* display, const Type& type, int x, int baseline, const std::string& text,
        bool draw) {
  size_t at = 0;
  while (at < text.size()) {
    size_t fraction = text.find("\xE2\x85", at);
    std::string run = text.substr(at, fraction == std::string::npos ? fraction : fraction - at);
    u8g2_SetFont(display, type.font);
    if (draw) u8g2_DrawUTF8(display, x, baseline, run.c_str());
    x += u8g2_GetUTF8Width(display, run.c_str());
    if (fraction == std::string::npos) break;

    int top = baseline - u8g2_GetAscent(display);
    const char* numerator = text[fraction + 2] == '\x93' ? "1" : "2";
    u8g2_SetFont(display, type.fractionFont);
    int digitHeight = u8g2_GetAscent(display);
    int digitWidth = u8g2_GetStrWidth(display, "3");
    int width = 2 * digitWidth + 1;
    x += 1;
    if (draw) {
      u8g2_DrawStr(display, x, top + digitHeight, numerator);
      u8g2_DrawStr(display, x + digitWidth + 1, baseline, "3");
      u8g2_DrawLine(display, x + digitWidth - 2, baseline - 1, x + digitWidth + 1, top);
    }
    x += width + 1;
    at = fraction + 3;
  }
  return x;
}

// Draws one piece of text against the left or right edge, highlighted as dark
// text on a lit block if the knob is on it. Returns the width it takes.
int piece(u8g2_t* display, const Type& type, int baseline, const std::string& text, bool atRight,
          bool lit) {
  if (text.empty()) return 0;
  int width = put(display, type, 0, baseline, text, false);
  int x = atRight ? kScreenWidth - kMargin - width : kMargin;
  if (lit) {
    u8g2_SetFont(display, type.font);
    int top = baseline - u8g2_GetAscent(display) - 1;
    int height = u8g2_GetAscent(display) - u8g2_GetDescent(display) + 2;
    u8g2_DrawBox(display, x - kMargin, top, width + 2 * kMargin, height);
    u8g2_SetDrawColor(display, 0);
  }
  put(display, type, x, baseline, text, true);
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
  // small, one above the other, at the right.
  int large = piece(display, kLarge, kResultLine, text.large, false, lit == Piece::Large);
  int leftover = piece(display, kSmall, kLeftoverLine, text.leftover, true, false);
  int mark = piece(display, kSmall, kResultLine, text.reciprocityMark, true, false);

  int value = piece(display, kMedium, kValueLine, text.value, false, lit == Piece::Value);

  return fit(topLeft, topRight) && fit(middleLeft, middleRight) && fit(large, leftover) &&
         fit(large, mark) && fit(value, 0);
}
