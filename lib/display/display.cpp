// SPDX-License-Identifier: GPL-3.0-or-later

#include "display.h"

#include <algorithm>
#include <iterator>
#include <string>

#include "mark_dots.h"
#include "prototype_plug.h"

namespace {
const int kScreenWidth = 128;

// There are two sizes of text, and every piece always uses the same one, at
// the same place, whatever it says.
// Small is bold with every character 7 dots wide, so a line holds 17.
const uint8_t* const kSmall = u8g2_font_7x13B_tf;
const uint8_t* const kLarge = u8g2_font_helvB18_tf;

// Where each line of text sits: the row of dots its letters stand on.
const int kTopLine = 10;
const int kMiddleLine = 24;
const int kLeftoverLine = 41;
const int kResultLine = 58;
// A list's rows go under the top line, small, this far apart. A highlighted
// row's block is 13 dots tall, so three rows are what the 64 dots have room for.
const int kFirstRowLine = 27;
const int kRowPitch = 16;

const int kMargin = 1;  // text keeps 1 dot from the edge, room for a highlight round it
const int kGap = 4;     // least space between pieces that share a line

// The lit block behind highlighted text in the font now set: a dot taller
// than the text at the top and at the bottom.
void block(u8g2_t* display, int x, int baseline, int width) {
  int top = baseline - u8g2_GetAscent(display) - 1;
  int height = u8g2_GetAscent(display) - u8g2_GetDescent(display) + 2;
  u8g2_DrawBox(display, x, top, width, height);
}

// Draws one piece of text against the left or right edge, highlighted as dark
// text on a lit block if the knob is on it. Returns the width it takes.
int piece(u8g2_t* display, const uint8_t* font, int baseline, const std::string& text,
          bool atRight, bool lit) {
  if (text.empty()) return 0;
  u8g2_SetFont(display, font);
  int width = u8g2_GetUTF8Width(display, text.c_str());
  int x = atRight ? kScreenWidth - kMargin - width : kMargin;
  if (lit) {
    block(display, x - kMargin, baseline, width + 2 * kMargin);
    u8g2_SetDrawColor(display, 0);
  }
  u8g2_DrawUTF8(display, x, baseline, text.c_str());
  u8g2_SetDrawColor(display, 1);
  return width + 2 * kMargin;
}

// The battery mark: a small battery on its side with one bar left in it,
// standing on a line against the right edge as a piece of text there does.
// It is 13 dots wide and 9 tall, which is as tall as a capital of the small
// text: its case, 11 wide, with the bar inside its left end, and its cap,
// 2 wide, on its right. Returns the width it takes.
//
// PROTOTYPE (#74): it stands against `right`, the dot past its last, and the
// width returned is its own, with no margins.
int batteryMark(u8g2_t* display, int baseline, int right) {
  const int kCase = 11, kCap = 2, kHeight = 9;
  const int kBar = 2;  // how wide the one bar is
  // The bar stands this far inside the case, and the cap this far short of
  // the case's corners.
  const int kInset = 2;
  int width = kCase + kCap;
  int x = right - width, top = baseline - kHeight;
  u8g2_DrawFrame(display, x, top, kCase, kHeight);
  u8g2_DrawBox(display, x + kInset, top + kInset, kBar, kHeight - 2 * kInset);
  u8g2_DrawBox(display, x + kCase, top + kInset, kCap, kHeight - 2 * kInset);
  return width;
}

// PROTOTYPE (#74): three drawings of a plug, dot for dot, each 9 dots tall as
// the battery mark is.
const int kPlugHeight = 9;
const char* const kPlugs[3][kPlugHeight] = {
    // 1: on its side and solid, its pins to the right and its lead to the left
    {"....#####....",
     "...######....",
     "...##########",
     "...######....",
     "#########....",
     "...######....",
     "...##########",
     "...######....",
     "....#####...."},
    // 2: standing, its pins up and its lead down
    {"..#...#..",
     "..#...#..",
     "..#...#..",
     "#########",
     "#########",
     ".#######.",
     "..#####..",
     "....#....",
     "....#...."},
    // 3: on its side as 1 is, drawn in outline as the battery mark is
    {"...######....",
     "...#....#....",
     "...#....#####",
     "...#....#....",
     "####....#....",
     "...#....#....",
     "...#....#####",
     "...#....#....",
     "...######...."},
};
const int kMarksGap = 3;  // between the plug and the battery mark, side by side

int plugMark(u8g2_t* display, int baseline, int right) {
  const char* const* rows = kPlugs[std::min(std::max(plugPrototype.look, 1), 3) - 1];
  int width = static_cast<int>(std::string(rows[0]).size());
  for (int y = 0; y < kPlugHeight; y++) {
    for (int x = 0; x < width; x++) {
      if (rows[y][x] == '#') u8g2_DrawPixel(display, right - width + x, baseline - kPlugHeight + y);
    }
  }
  return width;
}

// The marks that have the top right piece's place: the battery mark against
// the edge, and the plug to its left, or against the edge alone. Returns the
// width they take.
int marks(u8g2_t* display, int baseline, bool plug, bool battery) {
  int right = kScreenWidth - kMargin;
  if (battery) right -= batteryMark(display, baseline, right) + (plug ? kMarksGap : 0);
  if (plug) right -= plugMark(display, baseline, right);
  return kScreenWidth - kMargin - right + 2 * kMargin;
}

// Whether two pieces sharing a line leave the gap between them.
bool fit(int left, int right) {
  return left + right + (left && right ? kGap : 0) <= kScreenWidth;
}

// Draws one row of a list: its name at the left and its value, if it has one,
// at the right.
// The knob may be on the whole row, or on its value alone. Returns whether
// the two fit.
bool row(u8g2_t* display, int baseline, const Row& text, bool lit, bool valueLit) {
  int name = piece(display, kSmall, baseline, text.name, false, false);
  int value = piece(display, kSmall, baseline, text.value, true, valueLit);
  if (lit) {
    // The block runs from edge to edge and flips every dot under it, which
    // leaves the row as dark text on a lit block.
    u8g2_SetFont(display, kSmall);
    u8g2_SetDrawColor(display, 2);
    block(display, 0, baseline, kScreenWidth);
    u8g2_SetDrawColor(display, 1);
  }
  return fit(name, value);
}
}  // namespace

// Each piece is placed by name below. A new one in the list is placed here too.
static_assert(std::size(kScreenPieces) == 7, "a new piece of the screen has no place yet");

bool drawScreen(u8g2_t* display, const ScreenText& text) {
  u8g2_ClearBuffer(display);
  u8g2_SetFontMode(display, 1);  // letters draw only their own dots, so they can sit on a lit block
  u8g2_SetDrawColor(display, 1);
  Piece lit = text.highlighted;

  // PROTOTYPE (#75): the plug picture, alone in the middle of a dark screen.
  if (int scale = plugPrototype.picture) {
    const int kPlugWidth = 9;
    int left = (kScreenWidth - kPlugWidth * scale) / 2, top = (64 - kPlugHeight * scale) / 2;
    for (int y = 0; y < kPlugHeight; y++) {
      for (int x = 0; x < kPlugWidth; x++) {
        if (kPlugs[1][y][x] == '#') {
          u8g2_DrawBox(display, left + x * scale, top + y * scale, scale, scale);
        }
      }
    }
    return true;
  }

  // The mark goes in the top left corner, a dot in from the edge as text is.
  // The screen code gives it only with the top right piece, which is beside
  // it, and the large piece, which is under it: the mark is as tall as leaves
  // the large text clear (tools/draw_mark.py).
  int mark = 0;
  if (text.mark) {
    u8g2_DrawXBM(display, kMargin, 0, kMarkWidth, kMarkHeight, kMarkDots);
    mark = kMarkWidth + 2 * kMargin;
  }

  int topLeft = piece(display, kSmall, kTopLine, text.topLeft, false, lit == Piece::TopLeft);
  // The battery mark, when the screen code gives it, has the top right piece's
  // place, and that piece is not drawn.
  int topRight = text.batteryMark || text.plugMark
                     ? marks(display, kTopLine, text.plugMark, text.batteryMark)
                     : piece(display, kSmall, kTopLine, text.topRight, true,
                             lit == Piece::TopRight);
  int middleLeft =
      piece(display, kSmall, kMiddleLine, text.middleLeft, false, lit == Piece::MiddleLeft);
  int middleRight =
      piece(display, kSmall, kMiddleLine, text.middleRight, true, lit == Piece::MiddleRight);

  // The result is large at the left. Its leftover and its mark are small, one
  // above the other, at the right. The knob is never on any of them.
  int large = piece(display, kLarge, kResultLine, text.large, false, false);
  int leftover = piece(display, kSmall, kLeftoverLine, text.leftover, true, false);
  int resultMark = piece(display, kSmall, kResultLine, text.resultMark, true, false);

  // A list's rows take the place of everything under the top line. The screen
  // code gives rows or the pieces above, never both.
  bool rowsFit = true;
  for (int i = 0; i < kRowCount; i++) {
    bool on = i == text.highlightedRow;
    rowsFit &= row(display, kFirstRowLine + i * kRowPitch, text.rows[i], on && lit == Piece::Row,
                   on && lit == Piece::RowValue);
  }

  return fit(mark, topRight) && fit(topLeft, topRight) && fit(middleLeft, middleRight) &&
         fit(large, leftover) && fit(large, resultMark) && rowsFit;
}
