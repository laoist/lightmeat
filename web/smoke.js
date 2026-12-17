// SPDX-License-Identifier: GPL-3.0-or-later

// Drives the built simulator the way the page does and checks what it shows.
// The page cannot be published without passing this.
//
//   node web/smoke.js _site/sim.js
//
// It checks that the browser build behaves, not the meter's rules: those have
// their own tests. Each expected text is what docs/spec-v1.md says the screen
// shows.
const assert = require('node:assert');
const { execFileSync } = require('node:child_process');
const fs = require('node:fs');
const path = require('node:path');

require(path.resolve(process.argv[2]))().then((sim) => {
  const step = sim.cwrap('sim_step', 'number',
                         ['number', 'number', 'number', 'number', 'number', 'number']);
  const setScene = sim.cwrap('sim_scene', null, ['number']);
  const screen = sim.cwrap('sim_screen', 'string', []);
  const dots = sim.cwrap('sim_dots', 'number', []);

  // The page's clock has been running for as long as the page took to load: 3
  // seconds here. The meter's own starts at the first look.
  let now = 3000;
  // Holds the controls in one state for `ms`, looked at every 10 ms as the page does.
  // The power switch is on unless `off` is 1.
  const run = (ms, read = 0, push = 0, clicks = 0, settings = 0, off = 0) => {
    for (const end = now + ms; now < end; now += 10) {
      step(now, read, push, clicks, settings, off);
      clicks = 0;
    }
  };
  const litDots = () => {
    const start = dots();
    let count = 0;
    for (const byte of sim.HEAPU8.subarray(start, start + 1024)) {
      for (let bit = 0; bit < 8; bit++) count += (byte >> bit) & 1;
    }
    return count;
  };
  // Whether one dot is lit: `x` from the left and `y` from the top, from 0.
  const litAt = (x, y) => (sim.HEAPU8[dots() + (y >> 3) * 128 + x] >> (y & 7)) & 1;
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
  const built = [commit, version].find((text) => screen().includes(`lightmeat, Firmware ${text}`));
  assert.ok(built, `a page just loaded shows its commit or its version: got "${screen()}"`);
  assert.ok(litDots() > 300, 'the switch-on picture is drawn');
  // The mark is in the top left corner, a dot in from the edge, with its bone
  // cut out as a ring: the bone's centre is the mark's dot 29 across and 16
  // down, which is lit, and the dot 5 to its left is on the ring, and dark.
  assert.ok(litAt(1 + 29, 16) && !litAt(1 + 24, 16), 'the mark is drawn, with its bone cut out');
  run(900);
  shows(`lightmeat, Firmware ${built}`, 'the switch-on picture, 0.9 seconds on');
  run(200);
  shows('1 Acros II, 100, f/8, --', 'a new meter, once the picture is over');
  assert.ok(litDots() > 300, 'the screen is drawn');

  // Sunny 16: ISO 100 at f/16 in EV 15 is 1/125.
  setScene(15);
  run(10, 0, 0, 6);
  run(150, 1);
  shows('...', 'while the reading is taken');
  run(600);
  shows('f/16, 1/125', 'after a reading');

  run(150, 0, 1);
  run(200);
  run(10, 0, 0, 4);
  run(100);
  shows('+1.3', 'a click moves the knob to compensation');

  run(150, 0, 0, 0, 1);
  run(200);
  shows('Settings, Film Acros II (highlighted), Set aperture, Lock off',
        'the settings button opens the settings');

  // The last row is one turn back from the first. The row before it shows the same.
  run(10, 0, 0, -1);
  run(100);
  shows(`Firmware ${built}`,'the row before the last shows the commit or the version the page was built from');

  // The last row leads to the diagnostics screen, which reads the scene itself
  // and shows each control as it is. The scene is EV 15. The reading button
  // shows as closed while it is pressed, and takes no reading; a turn is
  // counted, and changes nothing. With the scene's slider moved to EV 13 the
  // screen follows within its second or so. Behind the 30 degree tube one lux
  // is EV 5.25, and the page's scene is turned into lux by that number, so
  // EV 13 is 2^(13 - 5.25) = 2^7.75 = 215.3 lux. The settings button leaves,
  // back to the list.
  shows('Diagnostics (highlighted)', 'the last row leads to the diagnostics screen');
  run(150, 0, 1);
  run(600);
  shows('lux, EV 15.0, Read - Settings -, Push - A - B - 0, Woken by power-up',
        'the diagnostics screen, once its first reading is in');
  run(100, 1);
  shows('Read * Settings -', 'the reading button, pressed, shows as closed');
  run(100);
  shows('Read - Settings -', 'and as open once it is let go');
  run(10, 0, 0, 2);
  run(100);
  shows('Push - A - B - +2', 'a turn of the knob is counted');
  setScene(13);
  run(3000);
  shows('215 lux, EV 13.0', 'the light follows the scene');
  setScene(15);
  run(150, 0, 0, 0, 1);
  run(200);
  shows('Diagnostics (highlighted)', 'the settings button leaves the diagnostics screen');

  run(150, 0, 0, 0, 1);
  run(200);
  shows('1 Acros II', 'a second press of it goes back to the main screen');

  run(61000);
  shows('asleep', 'left alone for 61 seconds');
  assert.strictEqual(litDots(), 0, 'the screen is blank while asleep');

  const before = 'f/16, +1.3';
  run(10, 0, 0, 1);
  run(300);
  shows(before, 'the knob wakes the meter, which shows its screen at once and changes nothing');

  // A dark scene, which takes the meter about two and a half seconds to read,
  // as it goes through the sensor's sensitivities: EV 1.5, since under about
  // EV 1.3 the meter says "too dark" and gives no result.
  run(61000);
  setScene(1.5);
  run(150, 1);
  run(2000);
  shows('...', 'the reading button wakes the meter and starts a reading');
  run(1000);
  assert.ok(!screen().includes('...') && !screen().includes('--') && !screen().includes('too dark'),
            `a result after the reading: got "${screen()}"`);

  // The power switch. Switched off, the screen is blank and the meter is said
  // to be off, not asleep. No control does anything then. Switched on, it
  // shows the switch-on picture again, and then what it showed before.
  const lit = screen();
  run(100, 0, 0, 0, 0, 1);
  shows('switched off', 'the power switch turned off');
  assert.ok(!screen().includes('asleep'), `off is not said to be asleep: got "${screen()}"`);
  assert.strictEqual(litDots(), 0, 'the screen is blank while switched off');
  run(150, 1, 0, 0, 0, 1);
  run(150, 0, 1, 0, 0, 1);
  run(10, 0, 0, 1, 0, 1);
  run(150, 0, 0, 0, 1, 1);
  run(5000, 0, 0, 0, 0, 1);
  shows('switched off', 'no control wakes a meter that is switched off');
  assert.strictEqual(litDots(), 0, 'the screen is still blank');
  run(300);
  shows('lightmeat', 'switched on, the meter shows the switch-on picture');
  assert.ok(litDots() > 300, 'the screen is drawn again');
  run(1000);
  assert.strictEqual(screen(), lit, 'and then what it showed before');

  console.log('simulator check passed');
}).catch((error) => {
  console.error(error.message);
  process.exit(1);
});
