// SPDX-License-Identifier: GPL-3.0-or-later

// Drives the built simulator through the page's own driver, the driver.js
// that was built beside it, and checks what it shows. The page cannot be
// published without passing this.
//
//   node web/smoke.js _site/sim.js
//
// It checks that the browser build behaves, not the meter's rules: those have
// their own tests. Each expected text is what docs/spec-v1.md says the screen
// shows. A row of a list is gone to by its name, with turnTo, and never by
// counting clicks: CONTRIBUTING.md, "Working the meter in a test or a picture".
const assert = require('node:assert');
const { execFileSync } = require('node:child_process');
const fs = require('node:fs');
const path = require('node:path');

const built = path.resolve(process.argv[2]);
const createDriver = require(path.join(path.dirname(built), 'driver.js'));

require(built)().then((sim) => {
  // The page's clock has been running for as long as the page took to load: 3
  // seconds here. The meter's own starts at the first look.
  const meter = createDriver(sim, 3000);
  const screen = meter.words;
  // A press of a control as the page makes it, and then time for it to be let
  // go and for the meter to show what it did.
  const press = (control) => {
    control();
    meter.wait(350);
  };
  const litDots = () => {
    let count = 0;
    for (const byte of meter.dots()) {
      for (let bit = 0; bit < 8; bit++) count += (byte >> bit) & 1;
    }
    return count;
  };
  // Whether one dot is lit: `x` from the left and `y` from the top, from 0.
  const litAt = (x, y) => (meter.dots()[(y >> 3) * 128 + x] >> (y & 7)) & 1;
  const shows = (text, message) => assert.ok(screen().includes(text), `${message}: got "${screen()}"`);

  // What the page was built to show: the commit it was built from, the first
  // 7 characters of its hash as git itself gives it, or, if that commit is a
  // release, its version, as version.txt holds it. Which of the two it is to
  // be is for tools/commit.py to say, and that has its own test: here either
  // is right. A page built outside a git checkout says "unknown".
  let commit = 'unknown';
  try {
    const git = { cwd: __dirname, encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] };
    commit = execFileSync('git', ['rev-parse', 'HEAD'], git).slice(0, 7);
  } catch (error) {
    // not a git checkout, or no git
  }
  const version = `v${fs.readFileSync(path.join(__dirname, '../version.txt'), 'utf8').trim()}`;

  // Loading the page switches the meter on, so it shows the switch-on picture:
  // the mark, the name and the commit or the version, for a second from the
  // first look, and then a new meter's main screen.
  // A build from a checkout with changed files has a + after its commit
  // (tools/commit.py), which is every build made by the check before a commit.
  const known = [`${commit}+`, commit, version].find((text) => screen().includes(`lightmeat, Firmware ${text}`));
  assert.ok(known, `a page just loaded shows its commit or its version: got "${screen()}"`);
  assert.ok(litDots() > 300, 'the switch-on picture is drawn');
  // The mark is in the top left corner, a dot in from the edge, with its bone
  // cut out as a ring: the bone's centre is the mark's dot 29 across and 16
  // down, which is lit, and the dot 5 to its left is on the ring, and dark.
  assert.ok(litAt(1 + 29, 16) && !litAt(1 + 24, 16), 'the mark is drawn, with its bone cut out');
  meter.wait(900);
  shows(`lightmeat, Firmware ${known}`, 'the switch-on picture, 0.9 seconds on');
  meter.wait(200);
  shows('1 Acros II, 100, f/8 (highlighted), --', 'a new meter, once the picture is over');
  assert.ok(litDots() > 300, 'the screen is drawn');

  // Sunny 16: ISO 100 at f/16 in EV 15 is 1/125. The turns are counted here,
  // since a click of the knob is a third of a stop: six from f/8 to f/16, and
  // then four from no compensation to +1.3.
  meter.scene(15);
  meter.turn(6);
  meter.wait(10);
  meter.pressReadingButton();
  meter.wait(150);
  shows('...', 'while the reading is taken');
  meter.wait(600);
  shows('f/16 (highlighted), 1/125', 'after a reading');

  press(meter.click);
  meter.turn(4);
  meter.wait(110);
  shows('+1.3', 'a click moves the knob to compensation');

  press(meter.pressSettingsButton);
  shows('Settings, ', 'the settings button opens the settings');
  shows(' (highlighted)', 'with the highlight on a row of them');
  meter.turnTo('Film');
  shows('Film Acros II (highlighted)', 'the film\'s row names the film that is loaded');

  meter.turnTo('Firmware');
  shows(`Firmware ${known} (highlighted)`,
        'the firmware\'s row shows the commit or the version the page was built from');

  // Its row leads to the diagnostics screen, which reads the scene itself
  // and shows each control as it is. The scene is EV 15. The reading button
  // shows as closed while it is pressed, and takes no reading; a turn is
  // counted, and changes nothing. With the scene's slider moved to EV 13 the
  // screen follows within its second or so. Behind the 30 degree tube one lux
  // is EV 5.25, and the page's scene is turned into lux by that number, so
  // EV 13 is 2^(13 - 5.25) = 2^7.75 = 215.3 lux.
  meter.turnTo('Diagnostics');
  meter.click();
  meter.wait(750);
  shows('lux, EV 15.0, Read - Settings -, Push - A - B - 0, Woken by power-up',
        'the diagnostics screen, once its first reading is in');
  meter.pressReadingButton();
  meter.wait(100);
  shows('Read * Settings -', 'the reading button, pressed, shows as closed');
  meter.wait(100);
  shows('Read - Settings -', 'and as open once it is let go');
  meter.turn(2);
  meter.wait(110);
  shows('Push - A - B - +2', 'a turn of the knob is counted');
  meter.scene(13);
  meter.wait(3000);
  shows('215 lux, EV 13.0', 'the light follows the scene');

  // A click of the knob turns to the screen's second page, the sensor's: its
  // counts, the counts of its white channel, and the gain and integration
  // time they were taken at. The rule reads this light at gain 1/8 and
  // 100 ms, where a count is 0.5376 lux and Vishay's correction for bright
  // light is taken off first: 393 counts are 393 x 0.5376 = 211.3 lux by its
  // table, and corrected 211.8 + 3.6 - 0.1 = 215.3. The simulator's sensor is
  // a stand-in, and its white channel counts twice its ordinary one: 786.
  press(meter.click);
  shows('215 lux, EV 13.0, Counts 393, White 786, By rule x1/8 100ms (open)',
        'a click turns to the sensor\'s page');
  // There a turn holds the sensor at one sensitivity. One click back from the
  // rule is gain 2 and 800 ms, where a count is 0.0042 lux: 215.27 / 0.0042 =
  // 51 255 counts, which are in a little over a second after the turn. Twice
  // that is more than the white channel's 16 bits hold, so it counts 65 535.
  meter.turn(-1);
  meter.wait(110);
  shows('Held at x2 800ms (open)', 'a turn there holds the sensor at one sensitivity');
  meter.wait(1200);
  shows('215 lux, EV 13.0, Counts 51255, White 65535, Held at x2 800ms (open)',
        'and its counts there are shown');
  // A click turns to the third page, the battery's, which is read by the rule
  // again. The page's battery is a cell with most of its charge until the
  // page's slider is moved: 3.90 V. The meter reads it once a second, so a
  // voltage the slider sets is on the screen within a second: 3.42 V is under
  // the 3.50 V at which a battery is low, 3.55 V is not the 3.60 V at which a
  // low one stops being so, and 4.20 V, the charger's limit, is. The box under
  // the slider is a meter built without the three parts, whose pin reads
  // next to nothing: no battery, and never a low one.
  press(meter.click);
  shows('215 lux, EV 13.0, Battery 3.90 V', 'a click turns to the battery\'s page');
  const battery = (volts, text, message) => {
    if (volts === null) meter.noBattery();
    else meter.battery(volts);
    meter.wait(1100);
    shows(text, message);
  };
  battery(3.42, 'Battery low 3.42 V', 'a battery under 3.50 V is low');
  battery(3.55, 'Battery low 3.55 V', 'and is low still at 3.55 V');
  battery(4.2, 'Battery 4.20 V', 'a battery at the charger\'s voltage is not low');
  battery(null, 'No battery 0.02 V', 'a meter built without the three parts has no battery to read');
  battery(3.9, 'Battery 3.90 V', 'and a battery again when the slider is moved');
  // A click turns round to the first page, which has kept its count of
  // clicks. The settings button leaves, back to the list.
  press(meter.click);
  shows('215 lux, EV 13.0, Read - Settings -, Push - A - B - +2',
        'a click turns round to the first page');
  meter.scene(15);
  press(meter.pressSettingsButton);
  shows('Diagnostics (highlighted)', 'the settings button leaves the diagnostics screen');

  press(meter.pressSettingsButton);
  shows('1 Acros II', 'a second press of it goes back to the main screen');

  // A low battery on the main screen. Within a second of the slider being set
  // to 3.42 V the words say so, with the rated ISO still in its place. The
  // battery mark then takes that place for the last second of every four, and
  // the ISO has it back: the dots change and the words do not, so a screen
  // reader is not told again each time. A battery that is charged says
  // nothing. The result is the one read above: 1/125 with +1.3 of
  // compensation is four thirds of a stop longer, and the nearest shutter
  // speed, 1/60, is three of them, so a third is left over.
  meter.battery(3.42);
  meter.wait(1100);
  shows('100, f/16, +1.3 (highlighted), 1/60, +0.3, battery low,', 'a low battery is said on the main screen');
  const lowWords = screen();
  const isoDots = meter.dots().slice();
  const isoShows = () => meter.dots().every((byte, at) => byte === isoDots[at]);
  for (let waited = 0; isoShows() && waited < 4000; waited += 100) meter.wait(100);
  assert.ok(!isoShows(), 'within four seconds the battery mark has the rated ISO\'s place');
  assert.strictEqual(screen(), lowWords, 'and the words are as they were');
  meter.wait(1000);
  assert.ok(isoShows(), 'a second later the rated ISO has its place again');
  assert.strictEqual(screen(), lowWords, 'with the same words still');
  meter.battery(4.2);
  meter.wait(1100);
  assert.ok(!screen().includes('battery low'), `a charged battery is not said to be low: got "${screen()}"`);
  meter.battery(3.9);

  meter.wait(61000);
  shows('asleep', 'left alone for 61 seconds');
  assert.strictEqual(litDots(), 0, 'the screen is blank while asleep');

  // The reading it slept with is not kept: "--" stands where the result was.
  meter.turn(1);
  meter.wait(310);
  shows('f/16 (highlighted), +1.3, --,',
        'the knob wakes the meter, which shows its screen at once, with no result, and changes nothing');

  // A dark scene, which takes the meter 1.2 seconds to read, nearly all of
  // it at the sensor's most sensitive setting: EV 1.5, since under about
  // EV 1.3 the meter says "too dark" and gives no result.
  meter.wait(61000);
  meter.scene(1.5);
  meter.pressReadingButton();
  meter.wait(900);
  shows('...', 'the reading button wakes the meter and starts a reading');
  meter.wait(1000);
  assert.ok(!screen().includes('...') && !screen().includes('--') && !screen().includes('too dark'),
            `a result after the reading: got "${screen()}"`);

  // A flooded sensor: more light than it counts at any sensitivity, which the
  // page's box under the slider sets. The meter shortens the sensor's time
  // twice, finds it full at its least sensitive setting, and says "too
  // bright" in the result's place, with no result. A scene the slider has
  // then reads as ever: sunny 16 again, f/16 with +1.3 of compensation, which
  // is the 1/60 it was before.
  meter.flood();
  press(meter.pressReadingButton);
  meter.wait(400);
  shows('f/16 (highlighted), +1.3, too bright,', 'a flooded sensor is too bright, and has no result');
  // Its diagnostics screen says the same, and makes no lux of the full
  // sensor: "--" stands for the lux. Its second page still shows the counts,
  // all 65 535 of them, taken at gain 1/8 and 25 ms.
  press(meter.pressSettingsButton);
  meter.turnTo('Diagnostics', -1);
  meter.click();
  meter.wait(900);
  shows('--, too bright, Read - Settings -', 'the diagnostics screen says so too');
  press(meter.click);
  meter.wait(600);
  shows('--, too bright, Counts 65535, White 65535, By rule x1/8 25ms (open)',
        'and its second page still shows the full sensor\'s counts');
  press(meter.pressSettingsButton);
  press(meter.pressSettingsButton);
  shows('too bright', 'back on the main screen, the reading is as it ended');
  meter.scene(15);
  press(meter.pressReadingButton);
  meter.wait(400);
  shows('f/16 (highlighted), +1.3, 1/60', 'and a scene the slider has is read as ever');

  // What the boxes under the page's sliders set besides: a light that keeps
  // changing, a sensor that is gone and a memory that will not store. Each is
  // made in what the page's parts answer, and the meter says what the
  // spec has it say of that.
  //
  // A light that never holds steady. A reading of it takes fourteen counts,
  // which is 2.1 seconds here and "..." all the while, and then says
  // "unsteady" in the result's place, with no result. The diagnostics screen
  // says the same of its own readings, and makes no lux of such a light.
  meter.unsteady(true);
  meter.pressReadingButton();
  meter.wait(1500);
  shows('...', 'a light that never holds steady is still being read a second and a half on');
  meter.wait(1000);
  shows('f/16 (highlighted), +1.3, unsteady,', 'and the reading runs out of tries, with no result');
  press(meter.pressSettingsButton);
  meter.turnTo('Diagnostics', -1);
  meter.click();
  meter.wait(2600);
  shows('--, unsteady, Read - Settings -', 'the diagnostics screen says so too');
  meter.unsteady(false);
  meter.wait(3500);
  shows('lux, EV 15.0, Read - Settings -', 'and reads the scene again once the light is steady');

  // The sensor taken away. The diagnostics screen looks for it about once a
  // second, and says "no sensor" in the light's place. On its second page
  // "--" stands for each of the sensor's figures. Back on the main screen the
  // unsteady reading is as it ended. A reading there says "no sensor" in the
  // result's place, and is over a second and a half on. With the sensor
  // back, the scene is read as ever.
  meter.noSensor(true);
  meter.wait(1500);
  shows('no sensor, Read - Settings -', 'a meter with its sensor taken away says so on the diagnostics screen');
  press(meter.click);
  shows('no sensor, Counts --, White --,', 'and its second page has no counts to show');
  press(meter.pressSettingsButton);
  press(meter.pressSettingsButton);
  shows('f/16 (highlighted), +1.3, unsteady,', 'back on the main screen, the reading is as it ended');
  press(meter.pressReadingButton);
  shows('f/16 (highlighted), +1.3, no sensor,', 'a reading with no sensor says so, and has no result');
  meter.wait(1500);
  meter.noSensor(false);
  press(meter.pressReadingButton);
  meter.wait(400);
  shows('f/16 (highlighted), +1.3, 1/60', 'and with the sensor back the scene is read as ever');

  // A memory that refuses to store. A click of turning sets f/18, a third of
  // a stop on from f/16. The meter tries to store that 3 seconds after the
  // turn, and the main screen then says "Store failed", as the diagnostics
  // screen's first page does where it said what woke the meter. The meter
  // sleeps all the same, and wakes as it was last stored: at f/16. That the memory stores again once it is let is for the adapter's
  // own tests (test/test_sim).
  meter.noStoring(true);
  meter.turn(1);
  meter.wait(110);
  shows('f/18 (highlighted), +1.3,', 'a turn sets the aperture, whatever the memory does');
  meter.wait(3500);
  shows('Store failed,', 'a memory that refuses to store is said on the main screen');
  press(meter.pressSettingsButton);
  meter.turnTo('Diagnostics', -1);
  meter.click();
  meter.wait(3500);
  shows('Push - A - B - 0, Store failed,', 'a memory that refuses to store is said on the diagnostics screen');
  press(meter.pressSettingsButton);
  press(meter.pressSettingsButton);
  meter.wait(61000);
  shows('asleep', 'the meter sleeps whether or not it was stored');
  meter.turn(1);
  meter.wait(310);
  shows('f/16 (highlighted), +1.3, --,', 'and wakes as it was last stored, without what the memory refused');
  meter.noStoring(false);

  // The power switch. Switched off, the screen is blank and the meter is said
  // to be off, not asleep. No control does anything then. Switched on, it
  // shows the switch-on picture again, and then its main screen with the
  // settings it had and no result: the reading is not kept.
  meter.flipPowerSwitch();
  meter.wait(100);
  shows('switched off', 'the power switch turned off');
  assert.ok(!screen().includes('asleep'), `off is not said to be asleep: got "${screen()}"`);
  assert.strictEqual(litDots(), 0, 'the screen is blank while switched off');
  for (const control of [meter.pressReadingButton, meter.click, () => meter.turn(1), meter.pressSettingsButton]) {
    control();
    meter.wait(150);
  }
  meter.wait(5000);
  shows('switched off', 'no control wakes a meter that is switched off');
  assert.strictEqual(litDots(), 0, 'the screen is still blank');
  meter.flipPowerSwitch();
  meter.wait(300);
  shows('lightmeat', 'switched on, the meter shows the switch-on picture');
  assert.ok(litDots() > 300, 'the screen is drawn again');
  meter.wait(1000);
  shows('f/16 (highlighted), +1.3, --,', 'and then its settings as they were, with no result');

  // The scenes the page offers by name. Each is a light, whose source
  // driver.js names, and the camera it is taken with, and picking one starts
  // a new meter, sets that camera and presses the reading button. So a scene
  // shows the same whatever the meter was set to and wherever it was, and the
  // whole of the main screen's words is checked, to see that nothing is left
  // of what was set. A time is the f-number squared over 2 to the EV, at
  // ISO 100, and the nearest shutter speed to that.
  const pick = (name, words, message) => {
    meter.pickScene(name);
    meter.wait(3000);  // the darkest of them is read in a second and a half
    assert.strictEqual(screen(), words, message);
  };

  // First the meter is set to what no scene has, with the +1.3 of
  // compensation it has already. Two clicks take the knob on to the camera,
  // and a turn selects camera 2. A click more is its rated ISO, turned from
  // 100 to 125. In the settings that camera is given the time as its set value
  // and is locked, and the calibration is set to +0.3 and its row left open.
  press(meter.click);
  press(meter.click);
  meter.turn(1);
  meter.wait(110);
  press(meter.click);
  meter.turn(1);
  meter.wait(110);
  shows('2 Acros II, 125 (highlighted), f/8,', 'another camera, rated at another ISO');
  press(meter.pressSettingsButton);
  meter.turnTo('Set');
  press(meter.click);
  meter.turnTo('Lock');
  press(meter.click);
  shows('Set time, Lock on (highlighted)', 'locked, with the time set');
  meter.turnTo('Calibrate');
  press(meter.click);
  meter.turn(3);
  meter.wait(110);
  shows('Calibrate +0.3 (open)', 'and a calibration, with its row left open');
  // A street in daylight is EV 15, with the film and the aperture of a new
  // meter: 64 / 2^15 = 1/512, which is 1/500.
  pick('A street in daylight', '1 Acros II, 100, f/8 (highlighted), 1/500, ',
       'a street in daylight, picked from the settings of a meter set to something else');

  // A pinhole camera at f/225 in EV 12, picked while the meter sleeps. Its
  // metered time is 225^2 / 2^12 = 50625 / 4096 = 12.36 s. Fomapan 100 is
  // loaded, and Foma gives 80 s for a metered 10 and 1600 s for a metered 100
  // (lib/films). Between those the corrected time is a straight line in the
  // logarithms of both: 80 x 1.236^log10(20) = 80 x 1.236^1.301 = 105.4 s,
  // which is 1 minute 45, with the mark of a corrected time, "R". The camera
  // is locked, so the knob is on compensation, and the words give that too.
  meter.wait(61000);
  shows('asleep', 'left alone for 61 seconds again');
  pick('A pinhole camera at f/225', '1 Fomapan 100, 100, f/225, 0.0 (highlighted), 1m 45s, R, ',
       'a pinhole camera at f/225, picked while the meter sleeps');

  // A portrait indoors is EV 5.9, on HP5+ at f/2, picked with the pinhole
  // camera still set: the lock and the exact aperture are gone. HP5+ is
  // ISO 400, two stops faster than ISO 100, so the time is that of EV 7.9:
  // 4 / 2^7.9 = 4 / 238.9 = 1/59.7, which is 1/60.
  pick('A portrait indoors', '1 HP5+, 400, f/2 (highlighted), 1/60, ',
       'a portrait indoors, picked after the pinhole camera');

  // A landscape at dusk is EV 9.9, with a new meter's film and aperture
  // again: 64 / 2^9.9 = 64 / 955.4 = 1/14.9, which is 1/15. It is picked from
  // the diagnostics screen of a meter that is switched off, and switches it on.
  press(meter.pressSettingsButton);
  meter.turnTo('Diagnostics', -1);
  press(meter.click);
  meter.flipPowerSwitch();
  meter.wait(100);
  shows('switched off', 'switched off on the diagnostics screen');
  pick('A landscape at dusk', '1 Acros II, 100, f/8 (highlighted), 1/15, ',
       'a landscape at dusk, picked with the meter switched off');

  // A scene is a press and no more: the controls work after it as they did.
  // Sunny 16 again, with six clicks from f/8 to f/16 and the scene set to EV 15.
  meter.turn(6);
  meter.scene(15);
  press(meter.pressReadingButton);
  meter.wait(400);
  shows('1 Acros II, 100, f/16 (highlighted), 1/125, ', 'after a scene the knob, the scene and the reading button work as ever');

  console.log('simulator check passed');
}).catch((error) => {
  console.error(error.message);
  process.exit(1);
});
