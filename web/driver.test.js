// SPDX-License-Identifier: GPL-3.0-or-later

// The test of the simulator's driver, on a made-up meter: no build of the
// simulator is needed. tools/check.sh runs it where node is installed.
//
//   node web/driver.test.js
//
// It needs node 20.4 or newer, for the test runner's clock.
const assert = require('node:assert');
const { test } = require('node:test');

const createDriver = require('./driver.js');

// A made-up meter in place of the built simulator. It shows one list, named
// "Settings", with every row of it on the screen, and the knob moves the
// highlight. It keeps the arguments of every look, in `looks`. `joins` is
// whether the list joins at its ends, as the meter's lists do; `on` is the row
// the highlight starts on, and -1 puts it on no row, as on the main screen.
// With `closes`, the first turn takes the highlight off the rows for good.
function madeUpMeter(rows, { joins = true, on = 0, closes = false } = {}) {
  const looks = [];
  const calls = {
    sim_step(...controls) {
      looks.push(controls);
      const before = on;
      if (on >= 0) {
        const to = on + controls[3];
        on = joins ? ((to % rows.length) + rows.length) % rows.length
                   : Math.min(Math.max(to, 0), rows.length - 1);
        if (closes && controls[3] !== 0) on = -1;
      }
      return on !== before ? 1 : 0;
    },
    sim_scene() {},
    sim_battery() {},
    sim_no_sensor() {},
    sim_unsteady() {},
    sim_no_storing() {},
    sim_forget() {},
    sim_screen: () =>
      'Settings, ' + rows.map((row, at) => row + (at === on ? ' (highlighted)' : '') + ', ').join(''),
    sim_dots: () => 0,
  };
  return { cwrap: (name) => calls[name], HEAPU8: new Uint8Array(1024), looks };
}

// The rows of a new meter's settings, with a value where a row has one
// (docs/spec-v1.md).
const settingsRows = ['Film Acros II', 'Set aperture', 'Lock off', 'Fastest 1/8000', 'Aperture f/8',
                      'Custom films', 'Sleep after 60s', 'Cal lock --', 'Calibrate not set',
                      'Firmware 1234abc', 'Diagnostics'];

test('a turn to a row by its name ends with the highlight on it', () => {
  const sim = madeUpMeter(settingsRows);
  const meter = createDriver(sim, 0);
  meter.turnTo('Lock');
  assert.match(meter.words(), /Lock off \(highlighted\)/);
  meter.turnTo('Custom films');  // a row with no value, and a space in its name
  assert.match(meter.words(), /Custom films \(highlighted\)/);
});

test('a turn to a row goes back through the list when asked to', () => {
  const sim = madeUpMeter(settingsRows);
  const meter = createDriver(sim, 0);
  meter.turnTo('Diagnostics', -1);
  assert.match(meter.words(), /Diagnostics \(highlighted\)/);
  // The count is what this is about: the list joins at its ends, so the last
  // row is one click back from the first.
  assert.deepStrictEqual(sim.looks.map((controls) => controls[3]), [-1]);
});

test('a turn to a row fails, saying the name and the list, when no row has the name', () => {
  // Round a list that joins at its ends, and at the end of one that does not.
  for (const joins of [true, false]) {
    const meter = createDriver(madeUpMeter(settingsRows, { joins }), 0);
    assert.throws(() => meter.turnTo('Shutter'), /no row named "Shutter" in the list "Settings"/);
  }
});

test('a turn to a row fails when the highlight is on no row of a list', () => {
  const meter = createDriver(madeUpMeter(settingsRows, { on: -1 }), 0);
  assert.throws(() => meter.turnTo('Lock'), /turn to "Lock" with the highlight on no row/);
});

test('a turn to a row fails in the driver\'s own words if the highlight leaves the rows on the way', () => {
  const meter = createDriver(madeUpMeter(settingsRows, { closes: true }), 0);
  assert.throws(() => meter.turnTo('Lock'), /no row named "Lock" in the list "Settings"/);
});

test('a row is not taken for another whose name only starts the same', () => {
  const meter = createDriver(madeUpMeter(['Film Acros II', 'Locked', 'Lock off']), 0);
  meter.turnTo('Lock');
  assert.match(meter.words(), /Lock off \(highlighted\)/);
});

// What a look tells the meter is in the order web/sim.cpp's sim_step takes it:
// the time, the reading button, the knob's push, the knob's clicks, the
// settings button, and the power switch at off. Each control is 1 while it is
// closed. These pick one of them out of every look so far.
const time = 0, readingButton = 1, knobPush = 2, knobClicks = 3, settingsButton = 4, switchedOff = 5;
const each = (sim, control) => sim.looks.map((controls) => controls[control]);

test('a check keeps the clock: each look is 10 ms after the last, from the time given', () => {
  const sim = madeUpMeter(settingsRows);
  createDriver(sim, 3000).wait(30);
  assert.deepStrictEqual(each(sim, time), [3010, 3020, 3030]);
});

test('a press holds its own control closed for 150 ms, and no other', () => {
  const presses = { pressReadingButton: readingButton, click: knobPush, pressSettingsButton: settingsButton };
  for (const [press, pressed] of Object.entries(presses)) {
    const sim = madeUpMeter(settingsRows);
    const meter = createDriver(sim, 0);
    meter[press]();
    meter.wait(200);
    // Of the 20 looks, the 14 at 10 to 140 ms are inside the press's 150 ms.
    for (const control of [readingButton, knobPush, settingsButton, switchedOff]) {
      const closed = each(sim, control).filter((state) => state === 1).length;
      assert.strictEqual(closed, control === pressed ? 14 : 0, `${press}, control ${control}`);
    }
    assert.deepStrictEqual(each(sim, pressed).slice(13, 15), [1, 0], `${press} is let go at 150 ms`);
  }
});

// The meter takes a control as let go only once it has been open for 20 ms
// (lib/input/input.cpp). So a second press made before the first is over, as a
// double click makes, has to let go first, or the two are one long press.
test('a press made while the one before it lasts lets go first, so that the two are two', () => {
  const sim = madeUpMeter(settingsRows);
  const meter = createDriver(sim, 0);
  meter.click();
  meter.wait(100);
  meter.click();
  meter.wait(300);
  // The first is closed from 10 to 100 ms. The control is then open for 50 ms, and
  // closed for the second's 150: the looks at 150 to 290 ms.
  assert.deepStrictEqual(each(sim, knobPush),
                         [...Array(10).fill(1), ...Array(4).fill(0), ...Array(15).fill(1), ...Array(11).fill(0)]);
});

// A notch of a mouse's wheel is one event of about 100 px, or of a few px on a
// Mac. A trackpad's swipe is a stream of small ones, 16 ms or so apart.
test('a scroll turns the knob a click as it begins and at each 100 px, however its events are batched', () => {
  const scrolled = (events, apartMs) => {
    const sim = madeUpMeter(settingsRows);
    const meter = createDriver(sim, 0);
    for (const px of events) {
      meter.scroll(px);
      meter.wait(apartMs);
    }
    return each(sim, knobClicks).reduce((sum, clicks) => sum + clicks, 0);
  };
  assert.strictEqual(scrolled(Array(30).fill(2), 20), 1, 'a swipe of 60 px');
  assert.strictEqual(scrolled(Array(51).fill(-10), 20), -6, 'a swipe back of 510 px');
  assert.strictEqual(scrolled(Array(5).fill(100), 50), 5, 'five quick notches of a wheel');
  assert.strictEqual(scrolled(Array(3).fill(4), 300), 3, 'three slow notches on a Mac');
  assert.strictEqual(scrolled([0, 0], 300), 0, 'a sideways scroll');
  // A browser that is busy hands over in one event what it would have in many.
  for (const events of [[500], [250, 250], [1, 499], [499, 1], Array(50).fill(10), Array(500).fill(1)]) {
    assert.strictEqual(scrolled(events, 1), 5, `500 px in ${events.length}`);
  }
  assert.strictEqual(scrolled([300, -300], 20), 0, 'on, and as far back');
});

// A browser may give a scroll in lines or in pages (WheelEvent.deltaMode, 1
// and 2; 0 is px). A notch is then 3 lines, or one page, and each is a click
// however quickly the next follows, as a notch of 100 px is.
test('a scroll in lines or in pages turns the knob as far as the same scroll in px', () => {
  const scrolled = (deltas, unit) => {
    const sim = madeUpMeter(settingsRows);
    const meter = createDriver(sim, 0);
    for (const delta of deltas) {
      meter.scroll(delta, unit);
      meter.wait(50);
    }
    return each(sim, knobClicks).reduce((sum, clicks) => sum + clicks, 0);
  };
  assert.strictEqual(scrolled([100, 100, 100, 100, 100], 0), 5, 'five quick notches in px');
  assert.strictEqual(scrolled([3, 3, 3, 3, 3], 1), 5, 'in lines');
  assert.strictEqual(scrolled([-3, -3, -3, -3, -3], 1), -5, 'and back');
  assert.strictEqual(scrolled([1, 1, 1, 1], 1), 2, 'four single lines: 133 px');
  assert.strictEqual(scrolled([1, 1, 1, 1, 1], 2), 5, 'in pages');
});

test('the knob is pushed for as long as it is held', () => {
  const sim = madeUpMeter(settingsRows);
  const meter = createDriver(sim, 0);
  meter.holdKnob(true);
  meter.wait(300);
  meter.holdKnob(false);
  meter.wait(10);
  assert.deepStrictEqual(each(sim, knobPush), Array(30).fill(1).concat(0));
});

test('turns of the knob are passed on at the next look, once, as one number', () => {
  const sim = madeUpMeter(settingsRows);
  const meter = createDriver(sim, 0);
  meter.turn(2);
  meter.turn(1);
  meter.wait(20);
  meter.turn(-1);
  meter.wait(10);
  assert.deepStrictEqual(each(sim, knobClicks), [3, 0, -1]);
});

test('the power switch stays where it is put, and says where that is', () => {
  const sim = madeUpMeter(settingsRows);
  const meter = createDriver(sim, 0);
  meter.wait(10);
  assert.strictEqual(meter.flipPowerSwitch(), true, 'flipped once, it is at off');
  meter.wait(20);
  assert.strictEqual(meter.flipPowerSwitch(), false, 'and flipped again, at on');
  meter.wait(10);
  assert.deepStrictEqual(each(sim, switchedOff), [0, 1, 1, 0]);
});

// A page shows the power switch where it is, so it is told of every move, and
// is told with the words whether the switch is at off, which is when it shows
// them. A scene picked with the switch at off leaves it at on. Picking one
// switches the meter off and on whatever it was, and the page hears of both.
test('a page is told whenever the power switch moves, by a scene too', (t) => {
  const pass = browsersClock(t);
  const sim = madeUpMeter(settingsRows);
  const meter = createDriver(sim);
  const moved = [];
  const saidAtOff = [];
  meter.start({ changed() {}, said: (words, off) => saidAtOff.push(off), turned() {},
                switched: (off) => moved.push(off) });
  assert.deepStrictEqual(moved, [], 'it starts at on');
  meter.flipPowerSwitch();
  assert.deepStrictEqual(moved, [true]);
  meter.turn(1);  // which gives the made-up meter's screen new words
  pass(10);
  assert.deepStrictEqual(saidAtOff, [false, true]);
  meter.pickScene('A street in daylight');
  assert.deepStrictEqual(moved, [true, false], 'at off already, it only moves to on');
  meter.pickScene('A street in daylight');
  assert.deepStrictEqual(moved, [true, false, true, false]);
});

// The page's keys, as it lists them: the arrows turn the knob, Enter clicks it,
// R is the reading button, S the settings button and P the power switch. A
// control of the page's that has the focus keeps the keys it uses itself: a
// slider the arrows, and a button or a link Enter.
test('each key works its control, but where what has the focus uses that key', () => {
  const does = (key, focus, held = {}) => {
    const sim = madeUpMeter(settingsRows);
    const meter = createDriver(sim, 0);
    const used = meter.pressKey({ key, repeat: false, ctrlKey: false, metaKey: false, altKey: false, ...held }, focus);
    meter.wait(10);
    const did = sim.looks[0].slice(1).join(' ');
    assert.strictEqual(used, did !== '0 0 0 0 0', `${key} on ${focus}: used as it says`);
    return did;
  };
  // The reading button, the knob's push, its clicks, the settings button, the switch.
  const nothing = '0 0 0 0 0';
  const keys = { ArrowLeft: '0 0 -1 0 0', ArrowRight: '0 0 1 0 0', Enter: '0 1 0 0 0', r: '1 0 0 0 0',
                 R: '1 0 0 0 0', s: '0 0 0 1 0', S: '0 0 0 1 0', p: '0 0 0 0 1', P: '0 0 0 0 1', x: nothing };
  const kept = { slider: ['ArrowLeft', 'ArrowRight'], button: ['Enter'], other: [] };
  for (const [focus, itsOwn] of Object.entries(kept)) {
    for (const [key, did] of Object.entries(keys)) {
      assert.strictEqual(does(key, focus), itsOwn.includes(key) ? nothing : did, `${key} on ${focus}`);
    }
  }
  for (const held of ['repeat', 'ctrlKey', 'metaKey', 'altKey']) {
    assert.strictEqual(does('r', 'other', { [held]: true }), nothing, held);
  }
});

// A light that never holds steady is no scene, and is one whether or not the
// sensor is flooded. A flooded sensor is no scene the slider has. Whichever
// goes, the light is then what the page's other controls say.
test('of a page\'s light, unsteady comes before flooded, and flooded before the scene', () => {
  const sim = madeUpMeter(settingsRows);
  let scene, unsteady;
  const calls = { sim_scene: (ev) => { scene = ev; }, sim_unsteady: (on) => { unsteady = on; } };
  const cwrap = sim.cwrap;
  sim.cwrap = (name) => calls[name] || cwrap(name);
  const meter = createDriver(sim, 0);
  assert.strictEqual(meter.light({ ev: 15, flooded: true, unsteady: true }), 'unsteady');
  assert.strictEqual(unsteady, 1);
  assert.strictEqual(meter.light({ ev: 15, flooded: true, unsteady: false }), 'flooded');
  assert.strictEqual(unsteady, 0);
  assert.ok(scene > 17 + 10, `a flooded sensor is a scene of EV ${scene}`);
  assert.strictEqual(meter.light({ ev: 15, flooded: false, unsteady: false }), 'scene');
  assert.strictEqual(scene, 15);
  assert.strictEqual(meter.light({ ev: 15, flooded: false, unsteady: true }), 'unsteady');
});

test('the scene is passed on, and the dots are the screen\'s 1024 bytes', () => {
  const sim = madeUpMeter(settingsRows);
  let scene;
  const calls = { sim_scene: (ev) => { scene = ev; }, sim_dots: () => 16 };
  const cwrap = sim.cwrap;
  sim.cwrap = (name) => calls[name] || cwrap(name);
  sim.HEAPU8 = new Uint8Array(2048);
  sim.HEAPU8[16] = 255;
  sim.HEAPU8[16 + 1023] = 1;
  const meter = createDriver(sim, 0);
  meter.scene(13.5);
  assert.strictEqual(scene, 13.5);
  // Flooding the sensor is a scene too, far past the brightest the page's
  // slider has, EV 17. That the meter then says "too bright" is for the
  // page's check, on the built simulator.
  meter.flood();
  assert.ok(scene > 17 + 10, `a flooded sensor is a scene of EV ${scene}`);
  assert.strictEqual(meter.dots().length, 1024);
  assert.deepStrictEqual([meter.dots()[0], meter.dots()[1023]], [255, 1]);
});

test('the battery is passed on in millivolts, and a meter built without its parts as next to none', () => {
  const sim = madeUpMeter(settingsRows);
  const set = [];
  const cwrap = sim.cwrap;
  sim.cwrap = (name) => (name === 'sim_battery' ? (millivolts) => set.push(millivolts) : cwrap(name));
  const meter = createDriver(sim, 0);
  meter.battery(3.42);
  meter.battery(4.2);
  // 4.02 x 1000 is 4019.9999999999995 as a computer works it, and is passed on as 4020.
  meter.battery(4.02);
  meter.noBattery();
  assert.deepStrictEqual(set, [3420, 4200, 4020, 20]);
});

// A sensor that is gone, a light that never holds steady and a memory that
// will not store, each to its own function of the adapter's: 1 while it is
// set, and 0 once it is not. What the meter then does is for the page's
// check, on the built simulator.
test('a missing sensor, an unsteady light and a memory that will not store are each passed on, as set and then as not', () => {
  const sim = madeUpMeter(settingsRows);
  const set = [];
  const cwrap = sim.cwrap;
  const passedOn = ['sim_no_sensor', 'sim_unsteady', 'sim_no_storing'];
  sim.cwrap = (name) => (passedOn.includes(name) ? (on) => set.push([name, on]) : cwrap(name));
  const meter = createDriver(sim, 0);
  for (const setIt of [meter.noSensor, meter.unsteady, meter.noStoring]) {
    setIt(true);
    setIt(false);
  }
  assert.deepStrictEqual(set, [['sim_no_sensor', 1], ['sim_no_sensor', 0], ['sim_unsteady', 1],
                               ['sim_unsteady', 0], ['sim_no_storing', 1], ['sim_no_storing', 0]]);
});

// The scenes the page offers by name, as the owner decided them on 2026-12-18
// (#81): each one's name and its light, as an EV at ISO 100. The figures are
// Kodak's, and web/driver.js gives the row each is from.
test('the scenes are the four decided on, each with its light', () => {
  const meter = createDriver(madeUpMeter(settingsRows), 0);
  assert.deepStrictEqual(meter.scenes, [
    { name: 'A street in daylight', ev: 15 },
    { name: 'A portrait indoors', ev: 5.9 },
    { name: 'A landscape at dusk', ev: 9.9 },
    { name: 'A pinhole camera at f/225', ev: 12 },
  ]);
  assert.throws(() => meter.pickScene('A cellar'), /no scene named "A cellar"/);
});

// A made-up meter that also keeps, in `did`, the order of three things: each
// look, as whether the power switch was at off in it, the memory being made
// to forget, and the scene being set.
function madeUpMeterThatTells() {
  const sim = madeUpMeter(settingsRows);
  const did = [];
  const cwrap = sim.cwrap;
  const step = cwrap('sim_step');
  const calls = {
    sim_step(...controls) {
      did.push(controls[switchedOff] ? 'off' : 'on');
      return step(...controls);
    },
    sim_forget: () => did.push('forget'),
    sim_scene: (ev) => did.push(ev),
  };
  sim.cwrap = (name) => calls[name] || cwrap(name);
  sim.did = did;
  return sim;
}

// A scene shows what its name says whatever the meter was set to before, so
// it starts from a new meter: the meter is switched off, its memory forgets,
// and it is switched on, which is when a meter reads its memory. The street
// is the scene here because its camera is a new meter's own, so nothing more
// is set. Its light is then set, EV 15, and the reading button pressed, once
// the controls have been seen let go: a meter just started takes nothing from
// a control until then.
test('a picked scene starts a new meter, sets its light and presses the reading button', () => {
  const sim = madeUpMeterThatTells();
  const meter = createDriver(sim, 0);
  meter.wait(10);
  meter.pickScene('A street in daylight');
  assert.deepStrictEqual(sim.did.slice(0, 4), ['on', 'off', 'forget', 'on']);
  assert.deepStrictEqual(sim.did.filter((what) => what !== 'on'), ['off', 'forget', 15]);
  const before = sim.looks.length;
  assert.ok(sim.looks[before - 1].slice(readingButton, switchedOff + 1).every((state) => state === 0),
            'the last look before the press finds every control let go');
  meter.wait(200);
  assert.deepStrictEqual(each(sim, readingButton).slice(before), Array(14).fill(1).concat(Array(6).fill(0)));
});

// A scene takes the controls as they are. A press made a moment before, which
// the driver would still be holding, is dropped, and so is a knob held down:
// a meter that starts with a control closed waits for it. A power switch at
// off is moved to on, where it then is.
test('a picked scene leaves no control pressed from before it, and the power switch at on', () => {
  const sim = madeUpMeterThatTells();
  const meter = createDriver(sim, 0);
  meter.flipPowerSwitch();
  meter.wait(10);
  meter.pressSettingsButton();
  meter.click();
  meter.holdKnob(true);
  const before = sim.looks.length;
  meter.pickScene('A street in daylight');
  for (const control of [knobPush, settingsButton]) {
    assert.ok(each(sim, control).slice(before).every((state) => state === 0), `control ${control}`);
  }
  assert.strictEqual(each(sim, switchedOff).pop(), 0, 'the last look finds the switch at on');
  assert.strictEqual(meter.flipPowerSwitch(), true, 'flipped once more, the switch is at off');
});

// A browser's clock for a test, at 5000.5 ms: what it answers lets that many
// milliseconds pass, a millisecond at a time.
function browsersClock(t) {
  t.mock.timers.enable({ apis: ['setInterval'] });
  let now = 5000.5;
  t.mock.method(performance, 'now', () => now);
  return (ms) => {
    for (; ms > 0; ms--) {
      now += 1;
      t.mock.timers.tick(1);
    }
  };
}

test('a page\'s clock is the browser\'s: it is looked at every 10 ms, and told what happened', (t) => {
  const pass = browsersClock(t);
  const sim = madeUpMeter(settingsRows);
  const meter = createDriver(sim);
  const heard = [];
  meter.start({ changed: () => heard.push('changed'), said() {}, turned: (clicks) => heard.push(clicks), switched() {} });
  pass(10);
  assert.deepStrictEqual(heard, [], 'nothing has happened yet');
  meter.turn(1);
  assert.deepStrictEqual(heard, [1], 'the page is told of a turn at once');
  pass(10);
  assert.deepStrictEqual(heard, [1, 'changed'], 'and of the changed screen at the next look');
  // A press lasts 150 ms from when it is made, by the browser's clock, and not
  // from the last look: 4 ms after that here, so the 15 looks from 6 to 146 ms
  // into it are inside it, and the one at 156 ms is not.
  pass(4);
  meter.pressReadingButton();
  pass(156);
  assert.deepStrictEqual(each(sim, time).slice(0, 3), [5010.5, 5020.5, 5030.5]);
  assert.deepStrictEqual(each(sim, readingButton), [0, 0].concat(Array(15).fill(1), 0));
  // A turn to a row is a turn like any other: the page hears of each click.
  // The one turn above left the highlight on the second row, "Set", and
  // "Fastest" is the fourth: two clicks on, the screen changed by each.
  heard.length = 0;
  meter.turnTo('Fastest');
  assert.deepStrictEqual(heard, [1, 'changed', 1, 'changed']);
  assert.throws(() => meter.wait(10), /browser's clock/);
  assert.throws(() => createDriver(sim, 0).start({}), /keeps its own/);
});

// The built simulator stops its program when the meter uses a part as a real
// one never is (web/sim.cpp), and the look that met it throws. What is left is
// no meter to look at again, so a page's driver stops looking: the error is
// the browser's to show, once, and the screen stays as it was.
test('a page\'s meter that has stopped is not looked at again', (t) => {
  const pass = browsersClock(t);
  const sim = madeUpMeter(settingsRows);
  const stopped = {
    ...sim,
    cwrap: (name) => (name !== 'sim_step' ? sim.cwrap(name) : (...controls) => {
      sim.looks.push(controls);
      throw new Error('Aborted()');
    }),
  };
  createDriver(stopped).start({ changed() {}, said() {}, turned() {}, switched() {} });
  assert.throws(() => pass(10), /Aborted/, 'the look that met it throws');
  pass(100);
  assert.strictEqual(sim.looks.length, 1, 'and no look follows it');
});

// On a page a scene is set at once: its looks are all taken as it is picked,
// with none of the browser's time gone by. The meter's clock is put ahead of
// the browser's for that, 10 ms at each look, and stays ahead, so no look is
// ever at a time before the one before it. The press of the reading button is
// left to the looks that follow, 150 ms of them by the browser's clock: the
// 14 that are 10 to 140 ms after the scene's last look.
test('on a page a picked scene is set at once, with the meter\'s clock put ahead of the browser\'s', (t) => {
  const pass = browsersClock(t);
  const sim = madeUpMeter(settingsRows);
  const meter = createDriver(sim);
  meter.start({ changed() {}, said() {}, turned() {}, switched() {} });
  pass(10);
  meter.pickScene('A street in daylight');
  const picked = sim.looks.length;
  assert.ok(picked > 3, `picking the scene took ${picked - 1} looks of its own`);
  assert.deepStrictEqual(each(sim, time).slice(0, 4), [5010.5, 5020.5, 5030.5, 5040.5]);
  assert.ok(each(sim, readingButton).every((state) => state === 0), 'the press is still to come');
  pass(200);
  assert.deepStrictEqual(each(sim, readingButton).slice(picked), Array(14).fill(1).concat(Array(6).fill(0)));
  const times = each(sim, time);
  assert.ok(times.every((at, look) => look === 0 || at > times[look - 1]), 'each look is later than the last');
});

// The page gives the screen's words to a screen reader, which says them each
// time it is given them. The screen can change with its words as they were:
// while the battery is low, the battery mark and the rated ISO change places
// twice in every four seconds, and both are in the words throughout
// (docs/spec-v1.md). So the page is told the words as it starts, and after
// that only when they are new ones. The made-up meter here says at every look
// that its screen changed, and its words change only with a turn.
test('a page is told the screen\'s words as it starts, and then only when they are new ones', (t) => {
  const pass = browsersClock(t);
  const sim = madeUpMeter(settingsRows);
  const cwrap = sim.cwrap;
  const step = cwrap('sim_step');
  sim.cwrap = (name) => (name === 'sim_step' ? (...controls) => { step(...controls); return 1; } : cwrap(name));
  const meter = createDriver(sim);
  const heard = [];
  meter.start({ changed: () => heard.push('changed'), said: (words) => heard.push(words), turned() {}, switched() {} });
  const onFilm = meter.words();
  assert.match(onFilm, /Film Acros II \(highlighted\)/);
  assert.deepStrictEqual(heard, [onFilm], 'the words as the page starts');
  pass(30);
  assert.deepStrictEqual(heard, [onFilm, 'changed', 'changed', 'changed'],
                         'the screen changed three times, and its words not at all');
  meter.turn(1);
  pass(10);
  assert.match(meter.words(), /Set aperture \(highlighted\)/);
  assert.deepStrictEqual(heard.slice(4), ['changed', meter.words()], 'new words are passed on, once');
});
