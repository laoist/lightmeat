// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <clib/u8g2.h>

#include "screen.h"

// Draws the screen's pieces of text into the display's buffer, ready to be
// sent to the screen. Returns false if something was too wide to fit.
bool drawScreen(u8g2_t* display, const ScreenText& text);
