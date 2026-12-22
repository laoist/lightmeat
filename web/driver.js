// SPDX-License-Identifier: GPL-3.0-or-later

// The driver of the simulator: how the page (index.html), its check (smoke.js)
// and the tool that takes its pictures (tools/screenshots.py) work the meter.
// It is to them what test/driver.h is to the tests. It keeps to itself what a
// look tells the meter and in what order (sim_step, in sim.cpp), how long a
// press lasts, how often the controls are looked at, how a row of a list is
// found, and the scenes the page offers by name. driver.test.js is its test.
//
// A browser loads this file with a <script>, and node with require(). `sim` is
// the built simulator, as createSim() gives it.
//
//   const meter = createDriver(sim);        on a page: the clock is the browser's,
//   meter.start({ changed, said, turned,    and the meter is looked at from here on
//                 switched });
//
//   const meter = createDriver(sim, 3000);  in a check: the clock is the driver's own. It
//   meter.wait(900);                        starts at that time and moves only at a look
//
// A check's looks are the ones wait() takes, and the ones turnTo and pickScene
// take for themselves: 10 ms each.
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
  const forget = sim.cwrap('sim_forget', null, []);
  // The screen as words: the line the page gives a screen reader.
  const words = sim.cwrap('sim_screen', 'string', []);
  const dotsStart = sim.cwrap('sim_dots', 'number', []);

  const lookMs = 10;    // the controls are looked at this often
  const pressMs = 150;  // a press lasts this long. The meter does the same whatever the length
  const letGoMs = 50;   // a control is open this long between two presses of it, so that the meter sees two
  const scrollPx = 100;      // a scroll turns the knob a click for each of these: a notch of most wheels
  // How many px a scroll of 1 is, by the event's deltaMode: px, lines, pages.
  // A notch in lines is 3 of them, and one in pages is a page.
  const pxPerUnit = [1, scrollPx / 3, scrollPx];
  const scrollPauseMs = 150;  // a scroll is a new one after a pause this long

  const ownClock = startMs !== undefined;
  let clock = startMs;  // the driver's own clock: the time of its last look
  let ahead = 0;        // how far pass() has put a page's meter ahead of the browser's clock
  const now = () => (ownClock ? clock : performance.now() + ahead);

  let page = { changed() {}, said() {}, turned() {}, switched() {} };  // what the page asked to be told, in start()
  let said;               // the screen's words, as the page was last told them
  // The last press of each control: it is closed from the one time until the other.
  const noPress = { from: -Infinity, until: -Infinity };
  let read = noPress, push = noPress, settings = noPress;
  let knobHeld = false;   // the knob is held down, for as long as it is
  let clicks = 0;         // turns of the knob not yet passed on
  let switchedOff = false;
  let scrolledAt = -Infinity;  // when the knob was last scrolled
  let scrolled = 0;            // how far this scroll has gone, in px
  let scrollTurned = 0;        // and how many clicks it has turned the knob

  // A press from now on. One made while the one before it lasts, as a double
  // click makes, ends that one early and lets go first.
  function pressAfter(last) {
    const at = now();
    const from = Math.max(at, Math.min(at, last.until) + letGoMs);
    return { from, until: from + pressMs };
  }

  // One look at the controls as they are. The driver's own clock moves on by
  // the time between two looks at each.
  function look() {
    if (ownClock) clock += lookMs;
    const at = now();
    const closed = (press) => at >= press.from && at < press.until;
    // Each control is 1 while it is closed, and the power switch while it is at off.
    const changed = step(at, closed(read) ? 1 : 0, knobHeld || closed(push) ? 1 : 0, clicks,
                         closed(settings) ? 1 : 0, switchedOff ? 1 : 0);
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
    page.said(now, switchedOff);
  }

  // Puts the power switch at one of its ends, and tells the page if it moved.
  function putPowerSwitch(off) {
    if (off === switchedOff) return;
    switchedOff = off;
    page.switched(off);
  }

  // Leaves the controls as they are for that long by the meter's clock, looked
  // at as often as ever. A check's clock is the driver's own, and moves on. A
  // page's is the browser's, which cannot be moved: the meter is put that much
  // further ahead of it, and stays there. The meter only ever asks how long
  // ago something was, so it cannot tell.
  function pass(ms) {
    for (let gone = 0; gone < ms; gone += lookMs) {
      if (!ownClock) ahead += lookMs;
      look();
    }
  }

  // Turns the knob by whole clicks: forwards, or back if `by` is under 0.
  function turn(by) {
    clicks += by;
    page.turned(by);
  }

  // The row of a list that the highlight is on, as the screen's words give it:
  // its name and then its value, if it has one. Undefined on a screen with the
  // highlight on no row, as on the main screen, whose words begin with the
  // camera's number and whose highlight is on one of its values.
  const highlightWords = ' (highlighted)';  // what the words put after that row (docs/spec-v1.md)
  function highlightedRow() {
    if (/^\d /.test(words())) return undefined;
    const row = words().split(', ').find((piece) => piece.endsWith(highlightWords));
    return row && row.slice(0, -highlightWords.length);
  }

  // A press as a scene makes it: time for it to be let go, and as long again
  // before the next.
  const press = (control) => {
    control();
    pass(2 * pressMs);
  };
  // Loads a film by its name, from the main screen, and ends there: the click
  // that loads a film leaves the settings.
  const load = (film) => {
    press(meter.pressSettingsButton);
    meter.turnTo('Film');
    press(meter.click);
    meter.turnTo(film);
    press(meter.click);
  };

  // The cameras the scenes are taken with. Each is set from a new meter's,
  // which is on its main screen with the knob on the aperture: Acros II loaded,
  // at f/8, and not locked (docs/spec-v1.md). The turns are counted, since the
  // count is what is meant.
  //
  // A new meter's own.
  const asNew = () => {};
  // A fast film behind a lens wide open: HP5+ at f/2. A click of the knob is a
  // third of a stop, so twelve back from f/8 are four stops.
  const fastFilmWideOpen = () => {
    turn(-12);
    pass(lookMs);
    load('HP5+');
  };
  // A pinhole camera: its aperture given as an exact aperture, f/225, and the
  // camera locked, which keeps the knob off it (GLOSSARY.md, "Lock"). In the
  // aperture's open row the first click from under f/32 goes to f/32 and each
  // one more to the next whole f-number: 193 more. Fomapan 100 is loaded so
  // that reciprocity correction shows: in this scene's light its time is
  // lengthened further than that of any other film of ISO 100 the meter has.
  const pinhole = () => {
    load('Fomapan 100');
    press(meter.pressSettingsButton);
    meter.turnTo('Aperture');
    press(meter.click);
    turn(1 + 225 - 32);
    pass(lookMs);
    press(meter.click);
    meter.turnTo('Lock', -1);
    press(meter.click);
    press(meter.pressSettingsButton);
  };

  // The scenes the page offers by name, which the owner chose on 2026-12-18
  // (#81): each a light, and the camera it is taken with.
  //
  // The light is an EV at ISO 100, and none is made up. Each is a row of one
  // of two tables of Kodak's, and is log2(f-number squared / time) of the
  // exposure the row gives for a film of ISO 100:
  //
  // - E-4000 is Kodak's data sheet for Ektachrome E100, whose table is for
  //   "average front lit subjects" in daylight (docs/research/calibration.md,
  //   source 15).
  // - AC-61 is Kodak's "Suggested Existing-Light Exposures for Kodak Film",
  //   read as a United States Army manual reprints it and not in the original
  //   (docs/research/reading-darker.md, source 43).
  //
  // A scene that is changed or added names its row here, as these do.
  const scenes = [
    // E-4000, "Bright or hazy sun, distinct shadows": 1/125 at f/16. log2(256 x 125) = 15.0.
    { name: 'A street in daylight',      ev: 15.0, camera: asNew            },
    // AC-61, "Home interiors at night", "Areas with bright light": 1/15 at f/2. log2(4 x 15) = 5.9.
    // A room lit by its own lamps: neither table has a portrait by a window.
    { name: 'A portrait indoors',        ev:  5.9, camera: fastFilmWideOpen },
    // AC-61, "Skyline", "right after sunset": 1/60 at f/4. log2(16 x 60) = 9.9.
    { name: 'A landscape at dusk',       ev:  9.9, camera: asNew            },
    // E-4000, "Heavy overcast, open shade": 1/125 at f/5.6, which is 4 x the square
    // root of 2. log2(32 x 125) = 12.0.
    { name: 'A pinhole camera at f/225', ev: 12.0, camera: pinhole          },
  ];

  const meter = {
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

    // Sets the light as a page's controls have it: a scene, as an EV, and
    // whether the sensor is flooded or the light never holds steady. Answers
    // which of the three the light is, 'scene', 'flooded' or 'unsteady'. A
    // flooded sensor is no scene, and a light that keeps changing is neither.
    light({ ev, flooded, unsteady }) {
      meter.unsteady(unsteady);
      if (flooded) meter.flood();
      else meter.scene(ev);
      return unsteady ? 'unsteady' : flooded ? 'flooded' : 'scene';
    },

    // Two parts that fail, and a light no reading can be taken of. Each is set
    // with true and put right with false, and is made in what the page's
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
    pressReadingButton() { read = pressAfter(read); },
    click() { push = pressAfter(push); },
    pressSettingsButton() { settings = pressAfter(settings); },

    // Holds the knob down, or lets it go: a press that lasts as long as a
    // finger does.
    holdKnob(held) { knobHeld = held; },

    turn,

    // Turns the knob for a scroll over it, `delta` down the page, or up it if
    // under 0, in the `unit` the wheel event's deltaMode names. It turns a
    // click as the scroll begins, so that a slow notch of any wheel is one, and
    // another as it passes each 100 px: a trackpad sends dozens of small ones
    // for a swipe. Only how far the scroll has gone counts, and not in how
    // many events, since a busy browser puts several into one.
    scroll(delta, unit = 0) {
      const px = delta * pxPerUnit[unit];
      if (px === 0) return;  // a sideways scroll has no way to turn the knob
      const at = now();
      if (at - scrolledAt > scrollPauseMs) {
        scrolled = scrollTurned = 0;
      }
      scrolled += px;
      // Less a hair, for thirds of a notch that add up to a whole one and a hair.
      const clicks = Math.sign(scrolled) * Math.ceil(Math.abs(scrolled) / scrollPx - 1e-6);
      if (clicks !== scrollTurned) turn(clicks - scrollTurned);
      scrollTurned = clicks;
      scrolledAt = at;
    },

    // Moves the power switch to its other end, where it stays. Answers
    // whether it is now at off.
    flipPowerSwitch() {
      putPowerSwitch(!switchedOff);
      return switchedOff;
    },

    // A key pressed on a page, as the browser's event has it, with what has
    // the focus: 'slider', 'button' for a button or a link, or anything else.
    // Answers whether the key was the meter's.
    //
    // A key is left alone where what has the focus uses it: Enter on a button
    // or a link, the arrows on a slider. The letters are nobody's, so they
    // work straight after a click on a button. Every key is left alone while
    // it repeats, and with Ctrl, Cmd or Alt, which make it the browser's own.
    pressKey({ key, repeat, ctrlKey, metaKey, altKey }, focus) {
      if (repeat || ctrlKey || metaKey || altKey) return false;
      if (key === 'ArrowLeft' && focus !== 'slider') turn(-1);
      else if (key === 'ArrowRight' && focus !== 'slider') turn(1);
      else if (key === 'Enter' && focus !== 'button') meter.click();
      else if (key === 's' || key === 'S') meter.pressSettingsButton();
      else if (key === 'r' || key === 'R') meter.pressReadingButton();
      else if (key === 'p' || key === 'P') meter.flipPowerSwitch();
      else return false;
      return true;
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
    // `toTell.said(words, off)` is called with the screen's words, for a
    // screen reader, and whether the power switch is at off: now, and from
    // then on only when the words are new ones. `toTell.switched(off)` is
    // called whenever the power switch moves, by the page or by pickScene.
    start(toTell) {
      if (ownClock) throw new Error('start() looks by the browser\'s clock, and this driver keeps its own');
      page = toTell;
      tellWords();
      // A look that throws is the meter's program having stopped (sim.cpp,
      // driverFailed). It is not looked at again: the browser shows the error
      // once, and the screen stays as it was.
      const looking = setInterval(() => {
        try {
          look();
        } catch (stopped) {
          clearInterval(looking);
          throw stopped;
        }
      }, lookMs);
    },

    // For a check, with the driver's own clock. Leaves the controls as they
    // are for that long, looked at as often as a page's are.
    wait(ms) {
      if (!ownClock) throw new Error('wait() moves the driver\'s own clock, and this one is on the browser\'s clock');
      pass(ms);
    },

    // The scenes, each as its name and its light, for a page to offer.
    scenes: scenes.map(({ name, ev }) => ({ name, ev })),

    // Picks a scene by its name: the meter is set up as the camera the scene
    // is taken with, in the scene's light, and the reading button is pressed.
    //
    // It starts from a new meter, so that the scene shows what its name says
    // whatever the meter was set to and wherever it was: in its settings,
    // asleep or switched off. The meter is switched off, its memory forgets,
    // and it is switched on, which is when a meter reads its memory. So
    // everything the meter had been set to is gone: all four cameras, the
    // custom films, the calibration and the sleep setting. What the page set
    // in its parts is as it was: the battery, a sensor that is gone, a
    // memory that will not store. A press that the driver still holds from
    // before is dropped, and so is a held knob, since a meter that starts
    // with a control closed waits for it.
    //
    // The camera is set at once, on a page too: every press it takes is made
    // and let go here, with the meter's clock moved on for each (pass). The
    // press of the reading button is left to the looks that follow, so a page
    // shows the reading being taken.
    pickScene(name) {
      const scene = scenes.find((one) => one.name === name);
      if (!scene) throw new Error(`there is no scene named "${name}"`);
      read = push = settings = noPress;
      knobHeld = false;
      putPowerSwitch(true);
      pass(lookMs);
      forget();
      putPowerSwitch(false);
      // Two looks: the meter starts at the first, and at the second finds every control let go.
      pass(2 * lookMs);
      scene.camera();
      setScene(scene.ev);
      meter.pressReadingButton();
    },
  };

  return meter;
}

if (typeof module === 'object') module.exports = createDriver;
