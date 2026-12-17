#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later

# The one check: what the workflows run, and what to run before a commit.
#
#   tools/check.sh        the tests; a compiler warning in our own code fails it
#   tools/check.sh --all  also the board build, and the simulator build and its
#                         check when Emscripten is installed
set -e
cd "$(dirname "$0")/.."
export PLATFORMIO_SETTING_ENABLE_TELEMETRY=No

# The shell scripts themselves, where shellcheck is installed (GitHub's runners have it).
if command -v shellcheck > /dev/null; then
  shellcheck tools/*.sh web/*.sh .githooks/*
fi

# The rule for a commit's title, and what a build is known by: each script's own test of its cases.
python3 tools/title.py test > /dev/null
python3 tools/commit.py test > /dev/null

# The workflows: safe against anything a pull request from outside could try (tools/workflows.py).
python3 tools/workflows.py test > /dev/null
python3 tools/workflows.py

# The licences: every file states its own, and it is the one its place takes (tools/licences.py).
python3 tools/licences.py test > /dev/null
python3 tools/licences.py
# And the REUSE specification's own tool reads them the same. The Tests workflow installs it.
if command -v reuse > /dev/null; then
  reuse lint --lines
elif [ -n "$GITHUB_ACTIONS" ]; then
  echo "check: the REUSE tool is not installed, and a workflow that runs this check installs it"
  exit 1
else
  echo "check: the REUSE tool is not installed, so only tools/licences.py checked the licences." \
    "To install it: pip install '$(grep -o "reuse\[[^']*" .github/workflows/test.yml)'"
fi

# The simulator's driver: its own test, on a made-up meter, where node is installed (GitHub's runners have it).
if command -v node > /dev/null; then
  driver=$(node web/driver.test.js 2>&1) || { echo "$driver"; echo "check: the simulator's driver failed its test (which needs node 20.4 or newer)"; exit 1; }
fi

# The page's colours: each pair readable, and none written twice (docs/brand.md).
python3 tools/brand.py --check

# The mark on the meter's screen: its dots are the ones tools/draw_mark.py makes from the mark's shapes.
python3 tools/draw_mark.py > /dev/null

# The wiring picture: it is the one tools/draw_wiring.py draws, and for the pins src/main.cpp reads.
python3 tools/draw_wiring.py --check

# The films' tables: each has the points tools/films.py makes from its maker's published figures.
python3 tools/films.py > /dev/null

log=$(mktemp)
report=$(mktemp)
status=0
pio test -e native --json-output-path "$report" > "$log" 2>&1 || status=$?
grep -E "FAILED|ERRORED|error:|test cases" "$log" || true
# On GitHub the run's summary page gets a table of the tests, pass or fail.
if [ -n "$GITHUB_STEP_SUMMARY" ] && [ -s "$report" ]; then
  python3 tools/summary.py tests "$report"
fi
if [ "$status" -ne 0 ]; then
  echo "check: the tests failed"
  exit 1
fi

# Warnings from libraries we did not write are theirs to fix. Ours are not allowed.
ours=$(grep "warning:" "$log" | grep -v "^\.pio/" || true)
if [ -n "$ours" ]; then
  echo "$ours"
  if [ -n "$GITHUB_ACTIONS" ]; then
    # GitHub shows each of these against the line it names.
    echo "$ours" | sed -E 's/^([^:]+):([0-9]+):([0-9]+): warning: (.*)$/::error file=\1,line=\2,col=\3,title=Compiler warning::\4/'
    echo "### ❌ Compiler warnings in the project's own code: $(echo "$ours" | wc -l | tr -d ' ')" >> "$GITHUB_STEP_SUMMARY"
  fi
  echo "check: compiler warnings in our own code"
  exit 1
fi
if [ -n "$GITHUB_STEP_SUMMARY" ]; then
  echo "No compiler warnings in the project's own code." >> "$GITHUB_STEP_SUMMARY"
fi

# The guide's pictures of the screen: each is the one tools/draw_screens.py draws from the meter's own
# code, and docs/using.md shows it with its labels as alt text. After the tests, which fetch and build
# the screen library it draws with.
python3 tools/draw_screens.py --check

if [ "$1" = "--all" ]; then
  pio run -e xiao > "$log" 2>&1 || { grep -E "error|FAILED" "$log"; echo "check: the board build failed"; exit 1; }
  grep -E "Flash:|SUCCESS" "$log"
  # The board has a radio the meter does not use: the firmware links nothing that could start it.
  python3 tools/radio.py
  if command -v em++ > /dev/null; then
    site=$(mktemp -d)
    web/build.sh "$site" > /dev/null
    node web/smoke.js "$site/sim.js"
  else
    echo "check: Emscripten is not installed, so the simulator was not built"
  fi
fi
echo "check: passed"
