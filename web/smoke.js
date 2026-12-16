// Drives the built simulator the way the page does and checks what it shows.
// The page cannot be published without passing this.
//
//   node web/smoke.js _site/sim.js
//
// It checks that the browser build behaves, not the meter's rules: those have
// their own tests. Each expected text is what docs/spec-v1.md says the screen
// shows.
const assert = require('node:assert');
const path = require('node:path');

require(path.resolve(process.argv[2]))().then((sim) => {
  const step = sim.cwrap('sim_step', 'number', ['number', 'number', 'number', 'number']);
  const setScene = sim.cwrap('sim_scene', null, ['number']);
  const screen = sim.cwrap('sim_screen', 'string', []);
  const dots = sim.cwrap('sim_dots', 'number', []);

  let now = 0;
  // Holds the controls in one state for `ms`, looked at every 10 ms as the page does.
  const run = (ms, read = 0, push = 0, clicks = 0) => {
    for (const end = now + ms; now < end; now += 10) {
      step(now, read, push, clicks);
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

  run(900, 0, 1);
  run(200);
  shows('Settings, Set, aperture', 'a hold opens the settings');
  run(900, 0, 1);
  run(200);
  shows('1 Acros II', 'a second hold leaves them');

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

  console.log('simulator check passed');
}).catch((error) => {
  console.error(error.message);
  process.exit(1);
});
