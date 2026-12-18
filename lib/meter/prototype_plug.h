// SPDX-License-Identifier: GPL-3.0-or-later

// PROTOTYPE for #74, to be thrown away. Not the meter's code.
//
// The question: what the plug looks like on the main screen, and how it and
// the battery mark share the top right corner when the battery is low and the
// meter has power from outside. Three drawings of the plug and two ways of
// sharing, switched from the simulator's page (?plug=1..3&share=side|turns).
//
// The page sets these straight, since the meter cannot yet know that it has
// power from outside (#73).
#pragma once

struct PlugPrototype {
  bool pluggedIn = false;  // the page's cable is in
  int look = 1;            // which drawing of the plug: 1, 2 or 3 (lib/display)
  // Low and plugged in: false shows the two side by side at the marks' turn,
  // and true shows one of them at each turn, the plug first.
  bool byTurns = false;
  unsigned round = 0;  // how many times the marks' turn has come
  // For #75: above 0, the screen is the plug picture and nothing else, the
  // picked plug with each of its dots this many dots square (?picture=3..5).
  int picture = 0;
};
extern PlugPrototype plugPrototype;
