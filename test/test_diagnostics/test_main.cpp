// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <string>

#include "diagnostics.h"
#include "driver_unity.h"
#include "meter.h"
#include "screen.h"

// The diagnostics screen, at its own interface (lib/meter/diagnostics): what
// it shows of what it is fed, what the knob does while it shows, and when its
// next reading of the light is due. Behaviour is as docs/spec-v1.md, "Screen
// and controls", describes it.
//
// A bare meter is worked here, with the driver (test/driver.h): the settings
// open the screen and hand it the knob, as on a real meter, and the test
// feeds it what the run would. That the run does feed it, from the parts and
// by its clock, is tested in test/test_run. The times here are the run's
// clock, in milliseconds, and each test says what they are counted from.

void setUp(void) {}
void tearDown(void) {}

namespace {

void assertRow(const char* name, const char* value, const Row& row) {
  TEST_ASSERT_EQUAL_STRING(name, row.name.c_str());
  TEST_ASSERT_EQUAL_STRING(value, row.value.c_str());
}

// The nine sensitivities a reading can end at, least sensitive first
// (docs/spec-v1.md, "The light from the sensor"), each as the screen writes
// it: the gain as a multiplier and the integration time in milliseconds.
const struct {
  Sensitivity sensitivity;
  const char* words;
} kEachSensitivity[] = {
    {kEighth25,   "x1/8 25ms" },
    {kEighth50,   "x1/8 50ms" },
    {kEighth100,  "x1/8 100ms"},
    {kQuarter100, "x1/4 100ms"},
    {kOne100,     "x1 100ms"  },
    {kTwo100,     "x2 100ms"  },
    {kTwo200,     "x2 200ms"  },
    {kTwo400,     "x2 400ms"  },
    {kTwo800,     "x2 800ms"  },
};

// The sensitivity the screen holds the sensor at, which the test expects it
// to be holding one.
Sensitivity heldAt(const Meter& meter) {
  TEST_ASSERT_TRUE_MESSAGE(meter.diagnostics.heldAt().has_value(), "the sensor is not held");
  return meter.diagnostics.heldAt().value_or(Sensitivity{});
}

}  // namespace

// The screen has four lines and nothing highlighted. Under the light, each
// control has its name and after it "-" while it is open and "*" while it is
// closed: the reading button and the settings button on one line, and on the
// next the knob's push, its two turning contacts and the clicks it has been
// turned. The last line says what woke the meter. As it opens nothing has
// been seen: every control is open and no click is counted.
//
// It is told how the controls are, and answers whether that changes what it
// shows: the same states a second time change nothing.
void test_it_shows_each_control_open_or_closed(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  Diagnostics& diagnostics = meter.diagnostics;
  ScreenText screen = screenText(meter);
  assertRow("Read -", "Settings -", screen.rows[0]);
  assertRow("Push - A - B -", "0", screen.rows[1]);
  assertRow("Woken by", "power-up", screen.rows[2]);
  // Nothing is highlighted: the highlight is on a piece that says nothing.
  TEST_ASSERT_TRUE(screen.highlighted == Piece::MiddleLeft);
  TEST_ASSERT_EQUAL_STRING("", screen.middleLeft.c_str());

  TEST_ASSERT_TRUE(diagnostics.seeControls(closed({&ControlStates::readingButton})));
  assertRow("Read *", "Settings -", screenText(meter).rows[0]);
  assertRow("Push - A - B -", "0", screenText(meter).rows[1]);
  TEST_ASSERT_FALSE(diagnostics.seeControls(closed({&ControlStates::readingButton})));

  TEST_ASSERT_TRUE(diagnostics.seeControls(closed({&ControlStates::settingsButton})));
  assertRow("Read -", "Settings *", screenText(meter).rows[0]);
  TEST_ASSERT_TRUE(diagnostics.seeControls(closed({&ControlStates::knobPush})));
  assertRow("Read -", "Settings -", screenText(meter).rows[0]);
  assertRow("Push * A - B -", "0", screenText(meter).rows[1]);
  // A knob left between clicks has a turning contact closed, and no click.
  TEST_ASSERT_TRUE(diagnostics.seeControls(closed({&ControlStates::knobA})));
  assertRow("Push - A * B -", "0", screenText(meter).rows[1]);
  TEST_ASSERT_TRUE(diagnostics.seeControls(closed({&ControlStates::knobB})));
  assertRow("Push - A - B *", "0", screenText(meter).rows[1]);

  TEST_ASSERT_TRUE(diagnostics.seeControls(kAllClosed));
  assertRow("Read *", "Settings -", screenText(meter).rows[0]);
  assertRow("Push * A * B *", "0", screenText(meter).rows[1]);
  TEST_ASSERT_TRUE(diagnostics.seeControls(kUntouched));
  TEST_ASSERT_EQUAL_STRING("..., Read - Settings -, Push - A - B - 0, Woken by power-up, ",
                           screenWords(screenText(meter)).c_str());
}

// A turn of the knob changes nothing there, and is counted: clicks on add and
// clicks back take away, so the count says which way the knob goes. It stops
// at 99 either way, which is as much as its place on the screen holds. Each
// time the screen is opened the count starts from none, and the controls from
// open, until it is told otherwise. A new meter is at f/8.
void test_it_counts_the_knobs_clicks_from_when_it_was_opened(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  turn(meter, 3);
  TEST_ASSERT_EQUAL_STRING("+3", screenText(meter).rows[1].value.c_str());
  turn(meter, -5);
  TEST_ASSERT_EQUAL_STRING("-2", screenText(meter).rows[1].value.c_str());
  turn(meter, 2);
  TEST_ASSERT_EQUAL_STRING("0", screenText(meter).rows[1].value.c_str());
  turn(meter, 250);
  TEST_ASSERT_EQUAL_STRING("+99", screenText(meter).rows[1].value.c_str());
  turn(meter, -1);
  TEST_ASSERT_EQUAL_STRING("+98", screenText(meter).rows[1].value.c_str());
  turn(meter, -250);
  TEST_ASSERT_EQUAL_STRING("-99", screenText(meter).rows[1].value.c_str());

  meter.diagnostics.seeControls(kAllClosed);
  pressSettingsButton(meter);
  click(meter);  // the same row, so the screen again
  assertRow("Read -", "Settings -", screenText(meter).rows[0]);
  assertRow("Push - A - B -", "0", screenText(meter).rows[1]);

  pressSettingsButton(meter);
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("f/8", screenText(meter).middleLeft.c_str());
}

// The top line is the light on the sensor: in lux at the left, and at the
// right the EV it makes, with the calibration in it as everywhere and no film,
// rated ISO or compensation. Until the first of the screen's own readings is
// in, "..." stands there, as it does for any reading being taken. A reading
// ends in one of five ways (lib/sensor), and the top line says each: a light
// as its lux and its EV, and the other four in words. A light too dark to
// read reliably still has its lux, which is what the sums make of its counts,
// with "too dark" where the EV would be. A full sensor and a light that never
// steadied have no lux, so "--" stands for it, with "too bright" or
// "unsteady" where the EV would be. With no sensor "no sensor" stands where
// the lux would.
//
// 862.0 lux is EV 15, so a quarter of it is EV 13. That is 215.5 lux, on the
// edge between two ways of writing it, so the light here is 215 lux, which is
// EV 13.0 as well: 215 x 38.01 = 8172, and 2^13 = 8192. With three tenths of
// a stop of calibration it is EV 13.3. The meter calls anything
// under 0.063 lux too dark, which is 15 of the sensor's counts at its most
// sensitive setting (test_sensor): 7 counts there are 7 x 0.0042 = 0.0294 lux.
//
// These readings are the screen's own. The held reading stays as it was: here
// there is none, before and after, and the main screen still shows "--".
void test_it_shows_the_light_in_lux_and_the_ev_it_makes(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  Diagnostics& diagnostics = meter.diagnostics;
  TEST_ASSERT_EQUAL_STRING("...", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).topRight.c_str());

  diagnostics.seeLight(figuresOf(215.0f), 0);
  TEST_ASSERT_EQUAL_STRING("215 lux", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 13.0", screenText(meter).topRight.c_str());
  TEST_ASSERT_EQUAL_STRING(
      "215 lux, EV 13.0, Read - Settings -, Push - A - B - 0, Woken by power-up, ",
      screenWords(screenText(meter)).c_str());

  meter.calibration = Calibration::restored(0.3f);
  TEST_ASSERT_EQUAL_STRING("EV 13.3", screenText(meter).topRight.c_str());

  diagnostics.seeLight({Reading::tooDark(), 7, kTwo800, 0}, 0);
  TEST_ASSERT_EQUAL_STRING("0.03 lux", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too dark", screenText(meter).topRight.c_str());

  diagnostics.seeLight({Reading::tooBright(), 65535, kEighth25, 0}, 0);
  TEST_ASSERT_EQUAL_STRING("--", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too bright", screenText(meter).topRight.c_str());
  TEST_ASSERT_EQUAL_STRING(
      "--, too bright, Read - Settings -, Push - A - B - 0, Woken by power-up, ",
      screenWords(screenText(meter)).c_str());

  diagnostics.seeLight({Reading::unsteady(), 50, kQuarter100, 0}, 0);
  TEST_ASSERT_EQUAL_STRING("--", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("unsteady", screenText(meter).topRight.c_str());

  TEST_ASSERT_TRUE(diagnostics.seeNoSensor(0));
  TEST_ASSERT_EQUAL_STRING("no sensor", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).topRight.c_str());
  TEST_ASSERT_FALSE(diagnostics.seeNoSensor(0));  // told again, nothing on the screen changes

  TEST_ASSERT_FALSE(meter.reading.has_value());
  pressSettingsButton(meter);
  click(meter);  // opened again, its light is still to be read
  TEST_ASSERT_EQUAL_STRING("...", screenText(meter).topLeft.c_str());
  pressSettingsButton(meter);
  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("--", screenText(meter).large.c_str());
}

// The last line says what woke the meter, as the run was told when it started
// (docs/spec-v1.md, "Power and memory"): the battery being joined or the board
// reset, the power switch, the reading button, the knob, which is the only
// other control that can, or the timer, when every control was closed as the
// meter slept. The reading button goes by the name it has two lines above.
// Opening the screen starts everything else on it afresh, and keeps this.
void test_it_says_what_woke_the_meter(void) {
  const struct {
    Woke woke;
    const char* words;
  } causes[] = {
      {Woke::PowerUp,       "power-up"},
      {Woke::PowerSwitch,   "switch"  },
      {Woke::ReadingButton, "Read"    },
      {Woke::OtherControl,  "knob"    },
      {Woke::Timer,         "timer"   },
  };
  for (const auto& cause : causes) {
    Meter meter = newMeter();
    meter.diagnostics.wokenBy(cause.woke);
    openDiagnostics(meter);
    assertRow("Woken by", cause.words, screenText(meter).rows[2]);
    pressSettingsButton(meter);
    click(meter);  // opened again
    assertRow("Woken by", cause.words, screenText(meter).rows[2]);
  }
}

// A meter whose last store failed says so, where a builder will see it: in
// the first page's last line, in place of what woke the meter, for as long as
// that is so (docs/spec-v1.md, "Screen and controls"). The screen is told how
// each store went, and answers whether that changes what it shows. A store
// that worked changes nothing on a meter that had none fail. One that failed
// puts "Store failed" there, and a second that failed changes nothing more.
// Opening the screen again keeps it, as it keeps what woke the meter. The
// sensor's page has its own last line, and nothing told to the screen while
// that page shows changes it. A store that then works gives the first page's
// last line back to what woke the meter.
void test_it_says_that_the_last_store_failed_in_place_of_what_woke_the_meter(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  TEST_ASSERT_FALSE(meter.diagnostics.seeStore(true));
  assertRow("Woken by", "power-up", screenText(meter).rows[2]);

  TEST_ASSERT_TRUE(meter.diagnostics.seeStore(false));
  assertRow("Store", "failed", screenText(meter).rows[2]);
  TEST_ASSERT_FALSE(meter.diagnostics.seeStore(false));

  pressSettingsButton(meter);
  click(meter);  // opened again
  assertRow("Store", "failed", screenText(meter).rows[2]);

  click(meter);  // the sensor's page
  assertRow("By rule", "...", screenText(meter).rows[2]);
  TEST_ASSERT_FALSE(meter.diagnostics.seeStore(true));
  assertRow("By rule", "...", screenText(meter).rows[2]);
  click(meter);  // the battery's page, which has no last line
  TEST_ASSERT_FALSE(meter.diagnostics.seeStore(false));
  assertRow("", "", screenText(meter).rows[2]);
  TEST_ASSERT_FALSE(meter.diagnostics.seeStore(true));
  click(meter);  // and round to the first
  assertRow("Woken by", "power-up", screenText(meter).rows[2]);
}

// Its own readings of the light are taken one after another for as long as it
// shows, and it says when the next is due. The first is due as it opens,
// whatever the time. Each one after is due a second after the one before came
// in, and not a millisecond sooner: here that is at 5000 ms, so at 6000. With
// no sensor it is looked for again a second after it was found missing: at
// 7000 ms here, so at 8000. Opened again, the first is due at once.
//
// Times are subtracted, never compared, so the millisecond count wrapping
// round to zero makes no difference: a reading in 300 ms before the wrap is
// followed by the next 700 ms after it.
void test_its_next_reading_is_due_as_it_opens_and_a_second_after_each_comes_in(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  Diagnostics& diagnostics = meter.diagnostics;
  TEST_ASSERT_TRUE(diagnostics.readingDue(0));
  TEST_ASSERT_TRUE(diagnostics.readingDue(123456));

  diagnostics.seeLight(figuresOf(215.0f), 5000);
  TEST_ASSERT_FALSE(diagnostics.readingDue(5000));
  TEST_ASSERT_FALSE(diagnostics.readingDue(5999));
  TEST_ASSERT_TRUE(diagnostics.readingDue(6000));

  diagnostics.seeNoSensor(7000);
  TEST_ASSERT_FALSE(diagnostics.readingDue(7999));
  TEST_ASSERT_TRUE(diagnostics.readingDue(8000));

  diagnostics.seeLight(figuresOf(215.0f), 0u - 300u);
  TEST_ASSERT_FALSE(diagnostics.readingDue(699));
  TEST_ASSERT_TRUE(diagnostics.readingDue(700));

  pressSettingsButton(meter);
  click(meter);
  TEST_ASSERT_TRUE(diagnostics.readingDue(701));
}

// The screen has three pages, and a click of the knob turns the page: to the
// sensor's page, to the battery's, and round to the first. It opens on the
// first. The second has the light on its top line as the first does, and
// under it the sensor's counts, the counts of its white channel, and how the
// sensor is being read. The third has the light and the battery's voltage.
//
// A click there changes no setting: the meter is still on the diagnostics
// screen, and a new meter's camera is as it was, at f/8 and ISO 100 with the
// knob on its set value. The settings button leaves from any page, one
// level as everywhere, to the list of settings on the diagnostics' row.
void test_a_click_of_the_knob_turns_the_page_and_the_settings_button_leaves_from_any(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  TEST_ASSERT_EQUAL_STRING("Read -", screenText(meter).rows[0].name.c_str());

  click(meter);
  TEST_ASSERT_TRUE(meter.settings.where() == Where::Diagnostics);
  TEST_ASSERT_EQUAL_STRING("Counts", screenText(meter).rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("White", screenText(meter).rows[1].name.c_str());
  TEST_ASSERT_EQUAL_STRING("By rule", screenText(meter).rows[2].name.c_str());

  click(meter);
  TEST_ASSERT_TRUE(meter.settings.where() == Where::Diagnostics);
  TEST_ASSERT_EQUAL_STRING("Battery", screenText(meter).rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).rows[2].name.c_str());

  click(meter);
  TEST_ASSERT_TRUE(meter.settings.where() == Where::Diagnostics);
  TEST_ASSERT_EQUAL_STRING("Read -", screenText(meter).rows[0].name.c_str());
  TEST_ASSERT_EQUAL_STRING("Woken by", screenText(meter).rows[2].name.c_str());

  click(meter);  // the sensor's page again
  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(meter.settings.where() == Where::SettingsList);
  TEST_ASSERT_EQUAL_STRING("Diagnostics", highlightedRow(meter).name.c_str());
  click(meter);  // opened again, it is on its first page
  TEST_ASSERT_EQUAL_STRING("Read -", screenText(meter).rows[0].name.c_str());
  pressSettingsButton(meter);
  TEST_ASSERT_TRUE(meter.settings.where() == Where::SettingsList);

  pressSettingsButton(meter);
  TEST_ASSERT_EQUAL_STRING("f/8", screenText(meter).middleLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("100", screenText(meter).topRight.c_str());
  TEST_ASSERT_TRUE(screenText(meter).highlighted == Piece::MiddleLeft);
}

// The sensor's page shows the sensor's own figures for the light on its top
// line: its counts, the counts of its white channel, and the gain and
// integration time they were taken at, which is the sensitivity the reading
// ended at. The gain is written as a multiplier and the time in
// milliseconds. Read by the meter's own rule, as everywhere else, the last
// line says so: "By rule". Its value is highlighted, since the knob is on it
// there, and the words for a screen reader say it is open, as they do of
// anything a turn changes.
//
// Each is shown as it was fed. 149 counts at gain 1 and 100 ms are
// 149 x 0.0672 = 10.0128 lux (test_sensor), which is written to a tenth, and
// 10.0128 x 38.01 = 380.6 is 2^8.57: EV 8.6. The white channel's counts are
// the sensor's own and no sum of the others: 431 here.
//
// Until the first reading is in, "..." stands for each figure, as it does for
// the light.
void test_the_sensors_page_shows_its_counts_its_white_counts_and_the_sensitivity_they_were_taken_at(
    void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  click(meter);
  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("...", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.topRight.c_str());
  assertRow("Counts", "...", screen.rows[0]);
  assertRow("White", "...", screen.rows[1]);
  assertRow("By rule", "...", screen.rows[2]);
  TEST_ASSERT_TRUE(screen.highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(2, screen.highlightedRow);

  meter.diagnostics.seeLight({lightOf(10.0128f), 149, kOne100, 431}, 0);
  screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("10.0 lux", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 8.6", screen.topRight.c_str());
  assertRow("Counts", "149", screen.rows[0]);
  assertRow("White", "431", screen.rows[1]);
  assertRow("By rule", "x1 100ms", screen.rows[2]);
  TEST_ASSERT_TRUE(screen.highlighted == Piece::RowValue);
  TEST_ASSERT_EQUAL(2, screen.highlightedRow);
  TEST_ASSERT_EQUAL_STRING("10.0 lux, EV 8.6, Counts 149, White 431, By rule x1 100ms (open), ",
                           screenWords(screen).c_str());

  // Each gain and each integration time, as it is written.
  for (const auto& each : kEachSensitivity) {
    meter.diagnostics.seeLight({lightOf(10.0128f), 149, each.sensitivity, 431}, 0);
    assertRow("By rule", each.words, screenText(meter).rows[2]);
  }

  // The most its 16 bits hold, on both channels: a full sensor, which is no
  // light. The counts are shown all the same.
  meter.diagnostics.seeLight({Reading::tooBright(), 65535, kEighth25, 65535}, 0);
  assertRow("Counts", "65535", screenText(meter).rows[0]);
  assertRow("White", "65535", screenText(meter).rows[1]);
}

// The page exists to show the sensor's counts, so it shows them whatever
// became of the reading, with the sensitivity they were taken at. The top
// line never makes a lux or an EV of a full sensor's counts, or of an
// unsteady light's: "--" stands for the lux, and the words where the EV
// would be.
//
// Held at a sensitive setting in ordinary light a full sensor is ordinary:
// at gain 2 and 800 ms all 65 535 counts are 275 lux by Vishay's table. The
// page says "too bright", which there is too bright for the sensitivity it is
// held at, and still says the counts.
//
// By the rule, a light that never steadied ended on 50 counts at gain 1/4 and
// 100 ms (test_sensor), and those are shown, with no lux made of them.
void test_the_sensors_page_shows_the_counts_and_makes_no_lux_of_a_full_sensor_or_an_unsteady_light(
    void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  click(meter);
  turn(meter, -1);  // held at gain 2 and 800 ms
  meter.diagnostics.seeLight({Reading::tooBright(), 65535, kTwo800, 65535}, 0);
  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("--", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too bright", screen.topRight.c_str());
  assertRow("Counts", "65535", screen.rows[0]);
  assertRow("White", "65535", screen.rows[1]);
  assertRow("Held at", "x2 800ms", screen.rows[2]);
  TEST_ASSERT_EQUAL_STRING(
      "--, too bright, Counts 65535, White 65535, Held at x2 800ms (open), ",
      screenWords(screen).c_str());

  turn(meter, 1);  // by the rule again
  meter.diagnostics.seeLight({Reading::unsteady(), 50, kQuarter100, 100}, 0);
  screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("--", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("unsteady", screen.topRight.c_str());
  assertRow("Counts", "50", screen.rows[0]);
  assertRow("White", "100", screen.rows[1]);
  assertRow("By rule", "x1/4 100ms", screen.rows[2]);

  // Too dark, it has the lux the sums make of its counts, as on the first
  // page: 12 counts at gain 2 and 800 ms are 12 x 0.0042 = 0.0504 lux.
  meter.diagnostics.seeLight({Reading::tooDark(), 12, kTwo800, 24}, 0);
  screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("0.05 lux", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("too dark", screen.topRight.c_str());
  assertRow("Counts", "12", screen.rows[0]);
}

// On the sensor's page a turn of the knob chooses how the sensor is read: by
// the meter's own rule, or held at one sensitivity. It starts at the rule. A
// click on holds the sensor at the first of the nine sensitivities a reading
// can end at, the least sensitive, and each click on from there at the next,
// and after the ninth it is the rule again. A click back from the rule is the
// ninth, the most sensitive, which is where the dark is checked.
//
// The page says which way it is being read: "Held at", and the sensitivity,
// at once, before any counts are in. What was read the other way is gone
// from the page, with "..." in its place until a reading taken this way is
// in, and that reading is due at once: here a second has not passed since
// the last came in, at 5000 ms. Held, the page still shows the lux and the
// EV those counts make: 48 counts at gain 2 and 800 ms are 0.2016 lux
// (test_sensor), and 0.2016 x 38.01 = 7.663 is 2^2.94: EV 2.9.
//
// A turn there is not a click counted on the first page.
void test_on_the_sensors_page_a_turn_holds_the_sensor_at_each_sensitivity_in_turn(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  Diagnostics& diagnostics = meter.diagnostics;
  click(meter);
  TEST_ASSERT_FALSE(diagnostics.heldAt().has_value());

  for (const auto& each : kEachSensitivity) {
    diagnostics.seeLight({lightOf(10.0128f), 149, kOne100, 431}, 5000);
    TEST_ASSERT_FALSE(diagnostics.readingDue(5100));
    turn(meter, 1);
    TEST_ASSERT_TRUE(each.sensitivity == heldAt(meter));
    ScreenText screen = screenText(meter);
    TEST_ASSERT_EQUAL_STRING("...", screen.topLeft.c_str());
    TEST_ASSERT_EQUAL_STRING("", screen.topRight.c_str());
    assertRow("Counts", "...", screen.rows[0]);
    assertRow("White", "...", screen.rows[1]);
    assertRow("Held at", each.words, screen.rows[2]);
    TEST_ASSERT_TRUE(screen.highlighted == Piece::RowValue);
    TEST_ASSERT_EQUAL(2, screen.highlightedRow);
    TEST_ASSERT_TRUE(diagnostics.readingDue(5100));
  }
  turn(meter, 1);  // the tenth: round to the rule
  TEST_ASSERT_FALSE(diagnostics.heldAt().has_value());
  assertRow("By rule", "...", screenText(meter).rows[2]);

  turn(meter, -1);
  TEST_ASSERT_TRUE(kTwo800 == heldAt(meter));
  diagnostics.seeLight({lightOf(0.2016f), 48, kTwo800, 96}, 6000);
  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("0.20 lux", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("EV 2.9", screen.topRight.c_str());
  assertRow("Counts", "48", screen.rows[0]);
  assertRow("White", "96", screen.rows[1]);
  assertRow("Held at", "x2 800ms", screen.rows[2]);
  TEST_ASSERT_EQUAL_STRING("0.20 lux, EV 2.9, Counts 48, White 96, Held at x2 800ms (open), ",
                           screenWords(screen).c_str());
  TEST_ASSERT_FALSE(diagnostics.readingDue(6999));  // and from then on, a second after each
  TEST_ASSERT_TRUE(diagnostics.readingDue(7000));

  turn(meter, -3);  // three more back: gain 2 at 400, 200 and 100 ms
  TEST_ASSERT_TRUE(kTwo100 == heldAt(meter));

  click(meter);  // past the battery's page
  click(meter);  // the first page: none of those turns was counted
  assertRow("Push - A - B -", "0", screenText(meter).rows[1]);
}

// The choice is not kept. Turning the page on from the sensor's goes back to
// the rule, so the light on the other two pages is never one read at a held
// sensitivity: what was read so is gone from the screen, and a reading by the
// rule is due at once. Leaving the screen goes back to the rule too: opened
// again, and turned to the sensor's page, it reads by the rule.
//
// The clicks counted on the first page are kept while the pages are turned,
// and start from none when the screen is opened again.
void test_the_sensor_is_read_by_the_rule_again_when_the_page_is_turned_back_or_the_screen_is_left(
    void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  Diagnostics& diagnostics = meter.diagnostics;
  turn(meter, 2);
  click(meter);
  turn(meter, -1);
  diagnostics.seeLight({lightOf(0.2016f), 48, kTwo800, 96}, 5000);
  TEST_ASSERT_TRUE(kTwo800 == heldAt(meter));

  click(meter);  // on, to the battery's page
  TEST_ASSERT_FALSE(diagnostics.heldAt().has_value());
  TEST_ASSERT_EQUAL_STRING("...", screenText(meter).topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", screenText(meter).topRight.c_str());
  TEST_ASSERT_TRUE(diagnostics.readingDue(5100));
  click(meter);  // and round to the first
  assertRow("Push - A - B -", "+2", screenText(meter).rows[1]);
  click(meter);
  assertRow("By rule", "...", screenText(meter).rows[2]);

  turn(meter, 4);
  TEST_ASSERT_TRUE(kQuarter100 == heldAt(meter));
  pressSettingsButton(meter);  // leaves, to the list of settings
  click(meter);                // and opens it again
  TEST_ASSERT_FALSE(diagnostics.heldAt().has_value());
  assertRow("Push - A - B -", "0", screenText(meter).rows[1]);
  click(meter);
  assertRow("By rule", "...", screenText(meter).rows[2]);
}

// The white channel's counts are wanted only while the sensor's page shows:
// the run reads them for that page and for nothing else. A turn of the page
// starts the light afresh, with "..." until a reading taken for the page now
// showing is in, which is due at once: on the first page that reading had no
// white counts with it.
void test_the_white_channels_counts_are_wanted_only_while_the_sensors_page_shows(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  Diagnostics& diagnostics = meter.diagnostics;
  TEST_ASSERT_FALSE(diagnostics.wantsWhiteCounts());
  diagnostics.seeLight({lightOf(10.0128f), 149, kOne100, 0}, 5000);
  TEST_ASSERT_FALSE(diagnostics.readingDue(5100));

  click(meter);
  TEST_ASSERT_TRUE(diagnostics.wantsWhiteCounts());
  TEST_ASSERT_TRUE(diagnostics.readingDue(5100));
  assertRow("White", "...", screenText(meter).rows[1]);
  turn(meter, 1);
  TEST_ASSERT_TRUE(diagnostics.wantsWhiteCounts());

  click(meter);
  TEST_ASSERT_FALSE(diagnostics.wantsWhiteCounts());
  pressSettingsButton(meter);
  click(meter);
  TEST_ASSERT_FALSE(diagnostics.wantsWhiteCounts());
}

// With no sensor the sensor's page says so where the light goes, as the first
// page does, and has nothing to show for its figures: "--". Held, it still
// says what the sensor would be held at.
void test_with_no_sensor_the_sensors_page_says_so_and_shows_no_figures(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  click(meter);
  TEST_ASSERT_TRUE(meter.diagnostics.seeNoSensor(0));
  ScreenText screen = screenText(meter);
  TEST_ASSERT_EQUAL_STRING("no sensor", screen.topLeft.c_str());
  TEST_ASSERT_EQUAL_STRING("", screen.topRight.c_str());
  assertRow("Counts", "--", screen.rows[0]);
  assertRow("White", "--", screen.rows[1]);
  assertRow("By rule", "--", screen.rows[2]);
  TEST_ASSERT_EQUAL_STRING("no sensor, Counts --, White --, By rule -- (open), ",
                           screenWords(screen).c_str());

  turn(meter, -1);
  meter.diagnostics.seeNoSensor(0);
  assertRow("Counts", "--", screenText(meter).rows[0]);
  assertRow("Held at", "x2 800ms", screenText(meter).rows[2]);
}

// The third page is the battery's: under the light, a line with the
// battery's voltage as the meter last read it, in volts to a hundredth. It is
// what the meter knows of its battery (lib/meter/battery), which the screen is
// handed and does not keep. Under it is the calibration's line, which has a
// test of its own below, and the last line is empty. Nothing on the page is
// highlighted: the knob is on nothing there.
//
// The line's name says what the meter makes of the voltage. "Battery" is a
// battery that is not low. "Battery low" is one that is: under 3.50 V, and
// from then until it reads 3.60 V, so 3.59 V on the way up is low still.
// 4.20 V is the charger's limit, which a battery being charged comes to, and
// is simply not low. "No battery" is a reading under 2.00 V, which no cell that
// runs the board has: the three parts are not fitted, and the figure is what
// the pin read all the same.
//
// "..." stands for the voltage until the first reading, a second after
// waking, and "--" when the pin could not be read, which leaves a low
// battery low.
void test_the_batterys_page_shows_its_voltage_and_says_when_it_is_low(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  click(meter);
  click(meter);
  ScreenText screen = screenText(meter);
  assertRow("Battery", "...", screen.rows[0]);
  assertRow("Calibrate", "not set", screen.rows[1]);
  assertRow("", "", screen.rows[2]);
  TEST_ASSERT_TRUE(screen.highlighted == Piece::MiddleLeft);
  TEST_ASSERT_EQUAL_STRING("", screen.middleLeft.c_str());

  meter.diagnostics.seeLight(figuresOf(215.0f), 0);
  meter.battery.see(3870);
  assertRow("Battery", "3.87 V", screenText(meter).rows[0]);
  TEST_ASSERT_EQUAL_STRING("215 lux, EV 13.0, Battery 3.87 V, Calibrate not set, ",
                           screenWords(screenText(meter)).c_str());

  meter.battery.see(3420);
  assertRow("Battery low", "3.42 V", screenText(meter).rows[0]);
  TEST_ASSERT_EQUAL_STRING("215 lux, EV 13.0, Battery low 3.42 V, Calibrate not set, ",
                           screenWords(screenText(meter)).c_str());
  meter.battery.see(3590);
  assertRow("Battery low", "3.59 V", screenText(meter).rows[0]);
  meter.battery.see(3600);
  assertRow("Battery", "3.60 V", screenText(meter).rows[0]);
  meter.battery.see(3500);  // at the line on the way down: not low
  assertRow("Battery", "3.50 V", screenText(meter).rows[0]);
  meter.battery.see(4200);
  assertRow("Battery", "4.20 V", screenText(meter).rows[0]);

  meter.battery.see(20);
  assertRow("No battery", "0.02 V", screenText(meter).rows[0]);

  meter.battery.see(std::nullopt);
  assertRow("Battery", "--", screenText(meter).rows[0]);
  meter.battery.see(3420);
  meter.battery.see(std::nullopt);
  assertRow("Battery low", "--", screenText(meter).rows[0]);
}

// The battery's page says what the meter's calibration is, straight under the
// battery's voltage (docs/spec-v1.md, "Screen and controls"): "Calibrate", and
// what that row of the settings shows as its value. On a meter with none that
// is "not set", and never a figure. On a calibrated one it is the figure in
// use, which the EV on the top line has in it: 215 lux is EV 13.0 with nothing
// added, EV 13.3 at +0.3 and EV 8.0 at -5.0. A meter set to add nothing says
// "+0.0", which is not "not set". The line follows the calibration: set from
// the settings, four clicks on from +0.3, it says "+0.7" when the screen is
// opened again.
//
// It only says it. A click and a turn on the page leave the calibration as it
// was, as they leave every setting.
void test_the_batterys_page_says_what_the_calibration_is_as_its_row_of_the_settings_does(void) {
  const struct {
    std::optional<float> stops;
    const char* shown;
    const char* ev;
  } kEach[] = {
      {std::nullopt, "not set", "EV 13.0"},
      { 0.3f,        "+0.3",    "EV 13.3"},
      { 0.0f,        "+0.0",    "EV 13.0"},
      {-5.0f,        "-5.0",    "EV 8.0" },
  };
  for (const auto& each : kEach) {
    Meter meter = newMeter();
    if (each.stops) meter.calibration = Calibration::restored(*each.stops);
    TEST_ASSERT_EQUAL_STRING(each.shown, settingShown(meter, "Calibrate").c_str());
    openDiagnostics(meter);
    click(meter);
    click(meter);
    meter.diagnostics.seeLight(figuresOf(215.0f), 0);
    meter.battery.see(3870);
    ScreenText screen = screenText(meter);
    TEST_ASSERT_EQUAL_STRING(each.ev, screen.topRight.c_str());
    assertRow("Battery", "3.87 V", screen.rows[0]);
    assertRow("Calibrate", each.shown, screen.rows[1]);
    assertRow("", "", screen.rows[2]);
    TEST_ASSERT_TRUE(screen.highlighted == Piece::MiddleLeft);
  }

  Meter meter = calibratedMeter(0.3f);
  openDiagnostics(meter);
  click(meter);
  click(meter);
  meter.diagnostics.seeLight(figuresOf(215.0f), 0);
  meter.battery.see(3870);
  TEST_ASSERT_EQUAL_STRING("215 lux, EV 13.3, Battery 3.87 V, Calibrate +0.3, ",
                           screenWords(screenText(meter)).c_str());
  turn(meter, 4);
  click(meter);
  click(meter);
  click(meter);  // round to the battery's page again
  assertRow("Calibrate", "+0.3", screenText(meter).rows[1]);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.3f, *meter.calibration.stops());

  pressSettingsButton(meter);  // to the settings, and from them to the main screen
  pressSettingsButton(meter);
  calibrateBy(meter, 4);
  openDiagnostics(meter);
  click(meter);
  click(meter);
  assertRow("Calibrate", "+0.7", screenText(meter).rows[1]);
}

// The battery's page is the last, and a click there turns to the first again.
// Its light is read by the meter's own rule, as the first page's is, with no
// white counts. A turn of the knob does nothing there: it is not counted, as
// a turn on the first page is, and holds the sensor at nothing, as one on the
// sensor's page does.
void test_the_batterys_page_is_after_the_sensors_and_a_turn_does_nothing_there(void) {
  Meter meter = newMeter();
  openDiagnostics(meter);
  Diagnostics& diagnostics = meter.diagnostics;
  click(meter);
  turn(meter, 3);  // on the sensor's page: held at gain 1/8 and 100 ms
  TEST_ASSERT_TRUE(kEighth100 == heldAt(meter));
  diagnostics.seeLight({lightOf(215.0f), 3200, kEighth100, 6400}, 5000);

  click(meter);
  TEST_ASSERT_TRUE(meter.settings.where() == Where::Diagnostics);
  TEST_ASSERT_EQUAL_STRING("Battery", screenText(meter).rows[0].name.c_str());
  // The light on the screen was read held, for the page before: it goes, and
  // one by the rule is due at once.
  TEST_ASSERT_FALSE(diagnostics.heldAt().has_value());
  TEST_ASSERT_FALSE(diagnostics.wantsWhiteCounts());
  TEST_ASSERT_EQUAL_STRING("...", screenText(meter).topLeft.c_str());
  TEST_ASSERT_TRUE(diagnostics.readingDue(5100));

  diagnostics.seeLight(figuresOf(215.0f), 5200);
  turn(meter, 2);
  TEST_ASSERT_FALSE(diagnostics.heldAt().has_value());
  TEST_ASSERT_EQUAL_STRING("215 lux", screenText(meter).topLeft.c_str());
  assertRow("Battery", "...", screenText(meter).rows[0]);

  click(meter);  // round to the first page, where that turn was not counted
  assertRow("Read -", "Settings -", screenText(meter).rows[0]);
  assertRow("Push - A - B -", "0", screenText(meter).rows[1]);
  TEST_ASSERT_EQUAL_STRING("...", screenText(meter).topLeft.c_str());
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_it_shows_each_control_open_or_closed);
  RUN_TEST(test_it_counts_the_knobs_clicks_from_when_it_was_opened);
  RUN_TEST(test_it_shows_the_light_in_lux_and_the_ev_it_makes);
  RUN_TEST(test_it_says_what_woke_the_meter);
  RUN_TEST(test_it_says_that_the_last_store_failed_in_place_of_what_woke_the_meter);
  RUN_TEST(test_its_next_reading_is_due_as_it_opens_and_a_second_after_each_comes_in);
  RUN_TEST(test_a_click_of_the_knob_turns_the_page_and_the_settings_button_leaves_from_any);
  RUN_TEST(test_the_sensors_page_shows_its_counts_its_white_counts_and_the_sensitivity_they_were_taken_at);
  RUN_TEST(test_the_sensors_page_shows_the_counts_and_makes_no_lux_of_a_full_sensor_or_an_unsteady_light);
  RUN_TEST(test_on_the_sensors_page_a_turn_holds_the_sensor_at_each_sensitivity_in_turn);
  RUN_TEST(test_the_sensor_is_read_by_the_rule_again_when_the_page_is_turned_back_or_the_screen_is_left);
  RUN_TEST(test_the_white_channels_counts_are_wanted_only_while_the_sensors_page_shows);
  RUN_TEST(test_with_no_sensor_the_sensors_page_says_so_and_shows_no_figures);
  RUN_TEST(test_the_batterys_page_shows_its_voltage_and_says_when_it_is_low);
  RUN_TEST(test_the_batterys_page_says_what_the_calibration_is_as_its_row_of_the_settings_does);
  RUN_TEST(test_the_batterys_page_is_after_the_sensors_and_a_turn_does_nothing_there);
  return UNITY_END();
}
