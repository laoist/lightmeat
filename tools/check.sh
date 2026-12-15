#!/bin/sh
# The one check: what the workflows run, and what to run before a commit.
#
#   tools/check.sh        the tests; a compiler warning in our own code fails it
#   tools/check.sh --all  also the board build, and the simulator build and its
#                         check when Emscripten is installed
set -e
cd "$(dirname "$0")/.."
export PLATFORMIO_SETTING_ENABLE_TELEMETRY=No

log=$(mktemp)
status=0
pio test -e native > "$log" 2>&1 || status=$?
grep -E "FAILED|ERRORED|error:|test cases" "$log" || true
if [ "$status" -ne 0 ]; then
  echo "check: the tests failed"
  exit 1
fi

# Warnings from libraries we did not write are theirs to fix. Ours are not allowed.
if grep "warning:" "$log" | grep -v "^\.pio/"; then
  echo "check: compiler warnings in our own code"
  exit 1
fi

if [ "$1" = "--all" ]; then
  pio run -e xiao > "$log" 2>&1 || { grep -E "error|FAILED" "$log"; echo "check: the board build failed"; exit 1; }
  grep -E "Flash:|SUCCESS" "$log"
  if command -v em++ > /dev/null; then
    site=$(mktemp -d)
    web/build.sh "$site" > /dev/null
    node web/smoke.js "$site/sim.js"
  else
    echo "check: Emscripten is not installed, so the simulator was not built"
  fi
fi
echo "check: passed"
