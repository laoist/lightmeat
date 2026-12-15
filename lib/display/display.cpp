#include "display.h"

#include <string>

namespace {
const int kScreenWidth = 128;

// A size of text: its font, and a smaller font for the digits of a fraction.
struct Type {
  const uint8_t* font;
  const uint8_t* fractionFont;
};
const Type kSmall = {u8g2_font_helvR08_tf, u8g2_font_micro_tn};
const Type kLarge = {u8g2_font_helvB18_tf, u8g2_font_helvB08_tn};
const Type kMedium = {u8g2_font_helvB14_tf, u8g2_font_5x7_tn};  // for a result too long for kLarge

// Text is drawn 1 dot in from the edge, which leaves room for a highlight round it.
const int kMargin = 1;
const int kGap = 4;  // least space between the left and right piece of a line

// Draws text with its left end at x, or only measures it, and returns where it
// ends. The fonts have no ⅓ or ⅔ (UTF-8 E2 85 93 and E2 85 94), so those are
// made of a small digit at the top left and a 3 at the bottom right.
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
    if (draw) {
      u8g2_DrawStr(display, x, top + digitHeight, numerator);
      u8g2_DrawStr(display, x + digitWidth + 1, baseline, "3");
      // A slash only where the digits leave a clear diagonal between them.
      if (2 * digitHeight < baseline - top) u8g2_DrawLine(display, x, baseline - 1, x + width - 2, top);
    }
    x += width + 1;
    at = fraction + 3;
  }
  return x;
}

// Draws one line: a piece at the left, a piece at the right, either of which
// may be highlighted as dark text on a lit block. False if they do not fit.
bool line(u8g2_t* display, const Type& type, int baseline, const std::string& left,
          const std::string& right, bool leftLit, bool rightLit) {
  int leftWidth = put(display, type, 0, baseline, left, false);
  int rightWidth = put(display, type, 0, baseline, right, false);
  u8g2_SetFont(display, type.font);
  int top = baseline - u8g2_GetAscent(display) - 1;
  int height = u8g2_GetAscent(display) - u8g2_GetDescent(display) + 2;

  const struct {
    const std::string& text;
    int x, width;
    bool lit;
  } pieces[] = {{left, kMargin, leftWidth, leftLit},
                {right, kScreenWidth - kMargin - rightWidth, rightWidth, rightLit}};
  for (const auto& piece : pieces) {
    if (piece.text.empty()) continue;
    if (piece.lit) {
      u8g2_DrawBox(display, piece.x - kMargin, top, piece.width + 2 * kMargin, height);
      u8g2_SetDrawColor(display, 0);
    }
    put(display, type, piece.x, baseline, piece.text, true);
    u8g2_SetDrawColor(display, 1);
  }
  int needed = leftWidth + rightWidth + 2 * kMargin + (left.empty() || right.empty() ? 0 : kGap);
  return needed <= kScreenWidth;
}
}  // namespace

bool drawScreen(u8g2_t* display, const ScreenText& text) {
  u8g2_ClearBuffer(display);
  u8g2_SetFontMode(display, 1);  // letters draw only their own dots, so they can sit on a lit block
  u8g2_SetDrawColor(display, 1);
  Piece lit = text.highlighted;
  bool fits = line(display, kSmall, 9, text.topLeft, text.topRight, lit == Piece::TopLeft,
                   lit == Piece::TopRight);
  fits &= line(display, kSmall, 22, text.middleLeft, text.middleRight, lit == Piece::MiddleLeft,
               lit == Piece::MiddleRight);
  bool roomy = put(display, kLarge, 0, 0, text.large, false) + 2 * kMargin <= kScreenWidth;
  fits &= line(display, roomy ? kLarge : kMedium, 53, text.large, "", lit == Piece::Large, false);
  return fits;
}
