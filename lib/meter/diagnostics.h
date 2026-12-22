// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include <cstdint>
#include <optional>

#include "battery.h"
#include "controls.h"
#include "sensor.h"

// The diagnostics screen, for building and checking a meter: what the parts
// report, and nothing a photograph is taken with. All of it is here: what it
// has been told of the parts, its three pages and their words, and what the
// knob does while it shows. The run (lib/meter/run) feeds it, the settings
// (lib/meter/settings) open it from their last row and hand it the knob, and
// the screen (lib/meter/screen) asks it for its text. So a new part to show
// is a new thing the run feeds it and a new piece of its text, and nothing
// else learns of the part. The battery is the one part it is not fed: whether
// the battery is low is the meter's own to know (lib/meter/battery), so the
// screen is handed that with its text, as it is the calibration: the figure
// for its EV, and the settings' own row of it for the line that says what it
// is. Vocabulary follows GLOSSARY.md; behaviour follows docs/spec-v1.md,
// "Screen and controls".
//
// Three things about it are kept elsewhere, each where its rule is. That it is
// a level of the settings, which their button leaves, and that the meter
// waits longer there before it sleeps, are the settings'. That the reading
// button takes no reading while it shows is the run's, which is what takes
// one.

struct ScreenText;  // lib/meter/screen.h
struct Row;         // and one line of it

// One of the screen's readings of the light, with the sensor's own figures
// for it, as the run took them from the sensor.
struct SensorFigures {
  Reading reading;          // what became of it (lib/sensor)
  uint16_t counts;          // the sensor's, that it ended on
  Sensitivity sensitivity;  // what they were taken at
  // The white channel's, taken straight after them at the same sensitivity.
  // They are read only when wantsWhiteCounts says so, and are nothing
  // otherwise.
  uint16_t whiteCounts;
};

class Diagnostics {
 public:
  // The settings open it. It starts afresh each time: on its first page, with
  // nothing seen of the controls, no click counted, its light still to be
  // read, and the sensor read by the meter's own rule. What woke the meter is
  // kept, and so is how the last store went. Nothing of it is stored.
  void open();

  // The knob, while it shows. The settings hand both on. Neither changes a
  // setting, or anything a photograph's reading is taken with.
  //
  // A click turns the page: from the first, which has the controls, to the
  // sensor's, which has the sensor's own figures, then to the battery's, and
  // round to the first. The light on the screen is not the new page's, so it
  // goes, and a reading for the page turned to is due at once, by the rule.
  void click();
  // A turn on the first page is counted, and changes nothing else. On the
  // sensor's page it chooses how the sensor is read for this screen: by the
  // meter's own rule, where it starts, or held at one of the sensitivities a
  // reading can end at (kReadingSensitivities, in lib/sensor), a click on to
  // each in turn and round to the rule again. The light on the screen was read
  // another way, so it goes, and a reading as chosen is due at once. On the
  // battery's page a turn does nothing.
  void turn(int clicks);

  // What the run feeds it.
  //
  // What woke the meter, as the run was told when it started.
  void wokenBy(Woke woke) { woke_ = woke; }
  // How the controls are, at each look while it shows. The knob's clicks are
  // not counted here: they come as turns. Answers whether any that the screen
  // shows is not as it was.
  bool seeControls(const ControlStates& now);
  // How a store of the meter went: whether the board's memory now holds the
  // meter as it is. One that failed is said on the first page, in the place
  // of what woke the meter, until one works. A memory that could not be
  // opened stores nothing, so its first store is one that failed.
  void seeStore(bool worked);
  // Whether the last store failed, which the main screen says too.
  bool storeFailed() const { return storeFailed_; }
  // Its own readings of the light, one after another for as long as it
  // shows: whether the next is to begin now. The first is due as it opens,
  // and each one after a second after the one before came in, or found no
  // sensor. The time is counted from a reading coming in and not from its
  // beginning, so that there is a second between one reading and the next
  // however long each takes. One is due at once after a click or a choice,
  // too.
  bool readingDue(uint32_t nowMs) const;
  // How each of those readings is to be taken: with the sensor held at this
  // sensitivity, or, with none, by the meter's own rule. A reading being
  // taken another way is of no use to it, and is given up. This is asked for
  // the screen's own readings and for no other: the reading a photograph is
  // taken with never sees it.
  std::optional<Sensitivity> heldAt() const;
  // Whether the white channel's counts are to be read with them: only while
  // the sensor's page shows.
  bool wantsWhiteCounts() const { return page_ == Page::Sensor; }
  // One of those readings has come in, whatever became of it, or there was
  // no sensor to take it, which is looked for again when the next is due.
  // Neither is the held reading, which stays as it was.
  void seeLight(const SensorFigures& figures, uint32_t nowMs);
  void seeNoSensor(uint32_t nowMs);

  // What the screen shows: the page it is on. The EV of its light has the
  // meter's calibration in it, as an EV has everywhere. The battery's page
  // says what the calibration is, in the words of its row of the settings
  // (calibrationRow, in lib/meter/settings), which is handed in whole. The
  // battery is the meter's too, as it last read it: the screen is handed it
  // and keeps none of it, so the battery's page says what the meter itself
  // goes by.
  ScreenText text(float calibrationStops, const Row& calibrationLine, const Battery& battery) const;

 private:
  enum class Page {
    Controls,  // the first: the light, each control, and what woke the meter or that a store failed
    Sensor,    // the light, and the sensor's own figures for it
    Battery,   // the last: the light, the battery's voltage and the calibration
  };
  void topLine(ScreenText& screen, float calibrationStops) const;
  void controlsPage(ScreenText& screen) const;
  void sensorPage(ScreenText& screen) const;
  void batteryPage(ScreenText& screen, const Row& calibrationLine, const Battery& battery) const;

  Woke woke_ = Woke::PowerUp;
  bool storeFailed_ = false;  // the meter's last store failed
  Page page_ = Page::Controls;
  ControlStates controls_{};  // as they were at the last look
  int clicks_ = 0;  // the knob's, turned on the first page since it was opened: on adds and back takes away
  // How the sensor is read: 0 by the rule, and from 1 held at that one of
  // kReadingSensitivities, counted from 1. It is the rule on the first page.
  int held_ = 0;
  // The last of its own readings, and none while the first is awaited. With
  // no sensor it is a reading the sensor gave no answer to, and has no figures.
  std::optional<SensorFigures> figures_;
  uint32_t lightMs_ = 0;  // when that came in, or no sensor was found
};
