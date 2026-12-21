# Working in a worktree

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

For an agent given one ticket to build in a git worktree of this repo. The brief says what the ticket is and what is particular to it; this says how the work is done. The steps come first, and what they lean on is under "Reference".

## Steps

1. **Set up.** Run `tools/worktree.sh`. It moves a new worktree up to `main` by itself. Done when it prints your branch and commit, and the commit is the one the brief names.
2. **Read.** `CLAUDE.md`, `CODING_STANDARDS.md`, `GLOSSARY.md`, the ticket, the spec's sections the ticket names, and in `CONTRIBUTING.md` the parts of "How the code is laid out" for each module the ticket touches. Done when you can say which modules change and which test folders hold their tests.
3. **Build** with the `mattpocock-skills:tdd` skill: one failing test, then the code that passes it, one slice at a time. Done when every decision in the ticket has a test.
4. **Prove it**, as "How a change is proved" lists. Done when each line there has a result you can quote.
5. **Review** with the `mattpocock-skills:code-review` skill, on your diff against the starting commit, with the ticket as the spec. Wait for both reviews, and fix what is right in them. Done when both have reported and each finding is fixed or answered.
6. **Sweep the docs**, as `CODING_STANDARDS.md` gives it. Done when each of its five items is named as updated or still true.
7. **Catch up.** Run `tools/worktree.sh` again. If it says `main` has moved, rebase onto `main`, settle each clash by reading both sides, and run the check again. Done when it reports nothing behind.
8. **Commit** once, on the worktree's branch, as "The commit" gives it. Done when `git status` is clean and `git log -1` shows it.
9. **Report**, as "The report" gives it, and only once the commit is made: a worktree with no commit of its own is removed when its agent reports.

## Reference

### Commands

- **One plain command to a call.** A call that chains with `cd`, a loop, a subshell or `$(...)` is refused inside a worktree. Anything longer goes in a script file in your scratch folder, and the call runs the script.
- **Files are changed with the edit tool, or a Python script.** `sed -i` differs between this machine's two seds.
- **Where a hook rewrites commands** (`grep` to `rtk grep`, and the same for git, gh, ls, find, cat, head, tail, wc, diff and curl), write the rewritten form yourself, after a pipe as well. `rtk bypass <command>` gives the plain output.
- **Where commands run in a sandbox**, three things run outside it: `git commit`, since the signing key is hidden inside; `gh`; and the browser that takes pictures. PlatformIO's registry is `*.platformio.org`, if a build asks for it.
- **Emscripten's cache** goes in a folder of your own at a real path: `EM_CACHE=<folder> tools/check.sh --all`. On a Mac `/tmp` is a link, so use `/private/tmp/...`.
- **Pictures** of an SVG or of the simulator's page are taken with Playwright, which is in the main checkout's `.venv`. `tools/screenshots.py` takes the page's, and its first lines say which of each state's three to open. Copy each picture that is to be looked at to a folder outside the worktree, and give its full path in the report.

### How a change is proved

Each of these goes in the commit's message.

- **Every new test was seen to fail.** Put the old behaviour back in a scratch copy and name the test that catches it.
- **`tools/check.sh --all` passes**: the tests plainly and under the sanitizers, GCC's warnings, the board build, the notices, the pictures and the simulator.
- **The firmware's size before and after, only where the commit changes what the firmware is built from**: `lib/`, `src/`, `platformio.ini` or a script it names. For any other commit say that none of those changed, and build nothing more. The size also moves by a few bytes with what the firmware is known by, which is built in and gains a "+" while a tracked file has changes (`tools/commit.py`). So take both sizes with the "+": the before from `pio run -e xiao` at the starting commit with a tracked file outside those changed, and the after from the check, before the commit is made.
- **`test/test_readings` is untouched**, unless the ticket moves a reading, and then `CONTRIBUTING.md`, "A change that moves a reading", is followed to the letter.
- **Pictures that changed were looked at.** `python3 tools/draw_screens.py` draws the guide's again. Say what you saw in each that is new or changed.

### The commit

One commit. Its title is a Conventional Commit with no scope; `tools/title.py` is the rule and a hook holds it. The body says what changed and why, then the proofs, and ends with `Closes #<the ticket>`, or `Part of #<the ticket>` when the brief says the ticket stays open. The hook runs the check before the commit is made. The commit carries no attribution line, and it stays on the worktree's branch: the session that gave the brief lands it.

### The report

In plain words, in this order:

1. Anything that goes beyond the ticket, or that the owner should look at or decide. If there is nothing, say so.
2. What changed, as the owner would see it on the meter.
3. The faults planted, and the tests that caught them.
4. The check's results and the firmware's size.
5. The pictures looked at.
6. The docs sweep, item by item.
7. Everything that cannot be known without a real board, as checks for the owner to run.
