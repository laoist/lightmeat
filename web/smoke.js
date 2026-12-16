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
const path = require('node:path');

require(path.resolve(process.argv[2]))().then((sim) => {
  const step = sim.cwrap('sim_step', 'number',
                         ['number', 'number', 'number', 'number', 'number', 'number']);
  const setScene = sim.cwrap('sim_scene', null, ['number']);
  const screen = sim.cwrap('sim_screen', 'string', []);
  const dots = sim.cwrap('sim_dots', 'number', []);

  let now = 0;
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
  const shows = (text, message) => assert.ok(screen().includes(text), `${message}: got "${screen()}"`);

  run(100);
  shows('1 Acros II, 100, f/8, --', 'a new meter');
  assert.ok(litDots() > 300, 'the screen is drawn');

  // Sunny 16: ISO 100 at f/16 in EV 15 is 1/125.
  setScene(15);
  run(10, 0, 0, 6);
  run(150, 1);
  shows('...', 'while the sensor is busy');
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

  // The last row is one turn back from the first. It shows the commit the page
  // was built from: the first 7 characters of its hash, as git itself gives
  // it. A page built outside a git checkout says "unknown".
  let commit = 'unknown';
  try {
    const git = { cwd: __dirname, encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] };
    commit = execFileSync('git', ['rev-parse', 'HEAD'], git).slice(0, 7);
  } catch (error) {
    // not a git checkout, or no git
  }
  run(10, 0, 0, -1);
  run(100);
  shows(`Firmware ${commit}`, 'the last row shows the commit the page was built from');

  run(150, 0, 0, 0, 1);
  run(200);
  shows('1 Acros II', 'a second press of it goes back to the main screen');

  run(61000);
  shows('asleep', 'left alone for 61 seconds');
  assert.strictEqual(litDots(), 0, 'the screen is blank while asleep');

  const before = 'f/16, +1.3';
  run(10, 0, 0, 1);
  run(300);
  shows(before, 'the knob wakes the meter and changes nothing');

  run(61000);
  setScene(1);
  run(150, 1);
  run(1000);
  shows('...', 'the reading button wakes the meter and starts a reading');
  run(4000);
  assert.ok(!screen().includes('...') && !screen().includes('--'), `a result after the reading: got "${screen()}"`);

  // The power switch. Switched off, the screen is blank and the meter is said
  // to be off, not asleep. No control does anything then. Switched on, it
  // shows what it showed before.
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
  assert.strictEqual(screen(), lit, 'switched on, the meter shows what it showed before');
  assert.ok(litDots() > 300, 'the screen is drawn again');

  console.log('simulator check passed');
}).catch((error) => {
  console.error(error.message);
  process.exit(1);
});
