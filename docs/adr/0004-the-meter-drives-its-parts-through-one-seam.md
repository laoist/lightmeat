# The meter drives its parts through one seam

Everything else in `lib/` is events in, state out: it is told what happened and answers with the new state. `lib/meter/run` is the exception. It calls out: it looks at the controls, begins a reading, shows the screen, stores to the board's memory and sends the meter to sleep itself, through one abstract class, `Parts`. The board (`src/main.cpp`), the simulator's page (`web/sim.cpp`) and a fake in the tests each supply their own `Parts`. We chose this because the order of waking, reading, storing and sleeping is itself behaviour the spec promises, and it has to be written once and tested.

Sleep ends a run, and waking is a fresh start that is told what woke the meter. That is how the board works: its chip restarts the program on waking. Where there is no real chip, the page and the tests share one stand-in for it: `lib/meter/chip` keeps the order to sleep, decides from the controls and the clock whether the meter wakes and what woke it, and starts the run again. Only the tests of the run alone (`test/test_run`) still wake the meter by hand, to choose the cause.

## Considered Options

- **Return what to do.** This is what came first: `useControls` answered with a list (take a reading, redraw, store, sleep) and each caller carried it out. It kept `lib/` free of calls out, but the order, and every rule that hangs on it, leaked into the callers: leaving a closed control out of those that may wake the meter, looking again in 10 seconds when all are closed, writing the memory only when it has changed, showing "no sensor" for 1.5 seconds, dropping turns made during a reading. None had a test, and the board's copy and the page's had already drifted apart.
- **Drive the parts through a seam (chosen).** The module owns the order and the rules, and the tests run them against a fake.

## Consequences

`Parts` is the first virtual interface in the codebase, and `run` the first module whose tests need a fake. An adapter holds no condition, wording or time limit of the meter's own; it reads pins and makes library calls. A reading is two calls across the seam, begin and ready, so that a sensor that answers later (the page's) and one that blocks (the board's) fit the same module. The screen crosses the seam as words, in one call: `show` takes the pieces of text and each adapter hands them to the one drawing code in `lib/display`. The switch-on picture crosses the same way, as a screen that says the mark is on it, and the drawing code holds the mark's dots. A second call on `Parts` for a picture would have given all three adapters something more to carry out, and the fake nothing to compare. The board's adapter is still untried on real parts, but it is now all that is.

The seam has since taken a fourth adapter: `tools/draw_screens.cpp` supplies its own `Parts` to run the meter on a computer and draw the screens in the guide to using it (`docs/using.md`).
