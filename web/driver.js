// SPDX-License-Identifier: GPL-3.0-or-later

// The driver of the simulator: how the page (index.html), its check (smoke.js)
// and the tool that takes its pictures (tools/screenshots.py) work the meter.
// It is to them what test/driver.h is to the tests. It keeps to itself what a
// look tells the meter and in what order (sim_step, in sim.cpp), how long a
// press lasts, how often the controls are looked at, and how a row of a list
// is found. driver.test.js is its test.
//
// A browser loads this file with a <script>, and node with require(). `sim` is
// the built simulator, as createSim() gives it.
//
//   const meter = createDriver(sim);        on a page: the clock is the browser's,
//   meter.start({ changed, said, turned }); and the meter is looked at from here on
//
//   const meter = createDriver(sim, 3000);  in a check: the clock is the driver's own. It
//   meter.wait(900);                        starts at that time and moves only in wait()
//
// What the meter does with a press or a turn, and when it sleeps, is the
// meter's own code's to say. The driver only says what the controls are doing.
function createDriver(sim, startMs) {
  const step = sim.cwrap('sim_step', 'number',
                         ['number', 'number', 'number', 'number', 'number', 'number']);
  const setScene = sim.cwrap('sim_scene', null, ['number']);
  const setBattery = sim.cwrap('sim_battery', null, ['number']);
  const setNoSensor = sim.cwrap('sim_no_sensor', null, ['number']);
  const setUnsteady = sim.cwrap('sim_unsteady', null, ['number']);
  const setNoStoring = sim.cwrap('sim_no_storing', null, ['number']);
  // The screen as words: the line the page gives a screen reader.
  const words = sim.cwrap('sim_screen', 'string', []);
  const dotsStart = sim.cwrap('sim_dots', 'number', []);

  const lookMs = 10;    // the controls are looked at this often
  const pressMs = 150;  // a press lasts this long. The meter does the same whatever the length

  const ownClock = startMs !== undefined;
  let clock = startMs;  // the driver's own clock: the time of its last look
  const now = () => (ownClock ? clock : performance.now());

  let page = { changed() {}, said() {}, turned() {} };  // what the page asked to be told, in start()
  let said;               // the screen's words, as the page was last told them
  let readUntil = 0;      // a press of the reading button lasts until then
  let pushUntil = 0;      // the same for a press of the knob
  let settingsUntil = 0;  // and for the settings button
  let knobHeld = false;   // the knob is held down, for as long as it is
  let clicks = 0;         // turns of the knob not yet passed on
  let switchedOff = false;

  // One look at the controls as they are. The driver's own clock moves on by
  // the time between two looks at each.
  function look() {
    if (ownClock) clock += lookMs;
    const at = now();
    // Each control is 1 while it is closed, and the power switch while it is at off.
    const changed = step(at, at < readUntil ? 1 : 0, knobHeld || at < pushUntil ? 1 : 0, clicks,
                         at < settingsUntil ? 1 : 0, switchedOff ? 1 : 0);
    clicks = 0;
    if (changed) {
      page.changed();
      tellWords();
    }
  }

  // Tells the page the screen's words, if they are not the ones it was last
  // told. A screen can change with its words as they were, as when the battery
  // mark and the rated ISO change places, and a screen reader says a line
  // again each time it is given it.
  function tellWords() {
    const now = words();
    if (now === said) return;
    said = now;
    page.said(now);
  }

  // Turns the knob by whole clicks: forwards, or back if `by` is under 0.
  function turn(by) {
    clicks += by;
    page.turned(by);
  }

  // The row of a list that the highlight is on, as the screen's words give it:
  // its name and then its value, if it has one. Undefined on a screen with the
  // highlight on no row.
  const highlightWords = ' (highlighted)';  // what the words put after that row (docs/spec-v1.md)
  function highlightedRow() {
    const row = words().split(', ').find((piece) => piece.endsWith(highlightWords));
    return row && row.slice(0, -highlightWords.length);
  }

  return {
    words,

    // The screen's dots, as sim_dots draws them: 8 bands of 128 bytes, each
    // byte a column of 8 dots with its lowest bit at the top.
    dots() {
      const start = dotsStart();
      return sim.HEAPU8.subarray(start, start + 1024);
    },

    // Sets the scene in front of the sensor, as an EV.
    scene: setScene,

    // Floods the sensor: more light than it can count at any sensitivity.
    // The meter calls a light too bright from EV 21.9, which no scene comes
    // near, and a full sensor is far past that. The page's sensor is a
    // stand-in that counts by the meter's own sums run backwards (lib/sensor),
    // and those fill it at its least sensitive setting from about EV 33. This
    // is well past that, and setScene undoes it.
    flood() { setScene(40); },

    // Sets the battery's voltage, in volts: what the meter next reads, within
    // a second. What it makes of a voltage is the meter's own code's to say.
    battery(volts) { setBattery(Math.round(volts * 1000)); },

    // A meter built without the three parts that bring the battery to its
    // pin. What a bare pin reads on a real board is not known: this one reads
    // next to nothing, a hundredth of a volt, which the meter's own sums
    // make a battery of 0.02 V. battery() undoes it.
    noBattery() { setBattery(20); },

    // Two parts that fail, and a light no reading can be taken of. Each is set
    // with true and put right with false, and is made in what the page's own
    // parts answer (sim.cpp): what the meter does about it is the meter's own
    // code's to say.
    //
    // The sensor is missing, or stops answering if a reading is being taken.
    noSensor(gone) { setNoSensor(gone ? 1 : 0); },
    // The light never holds steady, whatever the scene is set to.
    unsteady(on) { setUnsteady(on ? 1 : 0); },
    // The memory refuses to store, and holds what it held before.
    noStoring(refused) { setNoStoring(refused ? 1 : 0); },

    // One press of a control, which is let go by itself. A click is a press
    // of the knob.
    pressReadingButton() { readUntil = now() + pressMs; },
    click() { pushUntil = now() + pressMs; },
    pressSettingsButton() { settingsUntil = now() + pressMs; },

    // Holds the knob down, or lets it go: a press that lasts as long as a
    // finger does.
    holdKnob(held) { knobHeld = held; },

    turn,

    // Moves the power switch to its other end, where it stays. Answers
    // whether it is now at off.
    flipPowerSwitch() {
      switchedOff = !switchedOff;
      return switchedOff;
    },

    // Turns the knob, a click at a time, until the highlight is on the row of
    // that name: a row of the settings, a film in the list of films, or a
    // custom film. The name is the one the screen gives the row. `direction`
    // is 1 to go forwards through the list and -1 to go back: either way ends
    // on the same row, with the page's knob turned the way a person would
    // turn it. It fails if the highlight is on no row of a list, and if it
    // comes all the way round the list, or stops at an end of it, without
    // finding the name.
    //
    // shortcut: the screen's words run a row's name and its value together,
    // so a row named "Lock off" would be taken for the row named "Lock" if the
    // knob met it first. No two rows are named so; if two ever are, sim.cpp
    // has to give a row's name by itself.
    turnTo(name, direction = 1) {
      const first = words();
      if (highlightedRow() === undefined) {
        throw new Error(`asked to turn to "${name}" with the highlight on no row of a list: ` +
                        `the screen says "${first}"`);
      }
      const onIt = () => {
        const row = highlightedRow() || '';
        return row === name || row.startsWith(name + ' ');
      };
      while (!onIt()) {
        const before = words();
        turn(direction);
        look();
        if (words() === first || words() === before) {
          throw new Error(`there is no row named "${name}" in the list "${first.split(', ')[0]}"`);
        }
      }
    },

    // For a page. Looks at the controls from now on, by the browser's clock.
    // `toTell.changed()` is called when the screen has changed, a screen
    // going dark among them, and `toTell.turned(clicks)` whenever the knob is
    // turned, by the page or by turnTo, so that the page can show both.
    // `toTell.said(words)` is called with the screen's words, for a screen
    // reader: now, and from then on only when they are new ones.
    start(toTell) {
      if (ownClock) throw new Error('start() looks by the browser\'s clock, and this driver keeps its own');
      page = toTell;
      tellWords();
      setInterval(look, lookMs);
    },

    // For a check, with the driver's own clock. Leaves the controls as they
    // are for that long, looked at as often as a page's are.
    wait(ms) {
      if (!ownClock) throw new Error('wait() moves the driver\'s own clock, and this one is on the browser\'s clock');
      for (let gone = 0; gone < ms; gone += lookMs) look();
    },
  };
}

if (typeof module === 'object') module.exports = createDriver;
