#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later

# The one check: what the workflows run, and what to run before a commit.
#
#   tools/check.sh              the tests; a compiler warning in our own code fails it
#                               (on a Mac with Homebrew's GCC, a warning from that too)
#   tools/check.sh --sanitized  also the tests again, built with the compiler's address and
#                               undefined-behaviour sanitizers; a report from either fails it
#   tools/check.sh --all        also that, the board build, and the simulator build and its
#                               two checks when Emscripten is installed
set -e
cd "$(dirname "$0")/.."
all=""
sanitized=""
for asked in "$@"; do
  case "$asked" in
    --all) all=1 sanitized=1 ;;
    --sanitized) sanitized=1 ;;
    # Refused, so that a misspelling is not taken for the plain check, and passed.
    *) echo "check: $asked is not --sanitized or --all"; exit 2 ;;
  esac
done
export PLATFORMIO_SETTING_ENABLE_TELEMETRY=No

# The shell scripts themselves, where shellcheck is installed (GitHub's runners have it).
if command -v shellcheck > /dev/null; then
  shellcheck tools/*.sh web/*.sh case/*.sh case/trials/*.sh case/trials/*/*.sh .githooks/*
fi

# The rule for a commit's title, what a build is known by, and what is kept out of the board's
# link: each script's own test of its cases.
python3 tools/title.py test > /dev/null
python3 tools/commit.py test > /dev/null
python3 tools/unlink.py test > /dev/null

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

# The ADRs: no two begin with one number. Two branches that each add the next one give their
# files different names, so git joins them without a clash.
twice=$(printf '%s\n' docs/adr/* | cut -d- -f1 | sort | uniq -d)
if [ -n "$twice" ]; then
  for number in $twice; do echo "$number"-*; done
  echo "check: the ADRs on each line above begin with one number. Give the later the next free number"
  exit 1
fi

# The simulator's driver: its own test, on a made-up meter, where node is installed (GitHub's runners have it).
if command -v node > /dev/null; then
  driver=$(node web/driver.test.js 2>&1) || { echo "$driver"; echo "check: the simulator's driver failed its test (which needs node 20.4 or newer)"; exit 1; }
fi

# What the firmware and the simulator are built from that is not ours: the notices are for the
# versions pinned and the fonts used (tools/notices.py).
python3 tools/notices.py test > /dev/null
python3 tools/notices.py

# The page's colours: each pair readable, and none written twice (docs/brand.md).
python3 tools/brand.py --check

# The mark on the meter's screen: its dots are the ones tools/draw_mark.py makes from the mark's shapes.
python3 tools/draw_mark.py > /dev/null

# The wiring picture: it is the one tools/draw_wiring.py draws, and for the pins src/main.cpp reads.
python3 tools/draw_wiring.py --check

# The films' tables: each has the points tools/films.py makes from its maker's published figures.
# And the guide's list of the built-in films: it has each film once, as lib/films/films.cpp holds it.
python3 tools/films.py test > /dev/null
python3 tools/films.py > /dev/null

log=$(mktemp)
report=$(mktemp)
# Runs every test, built as one of platformio.ini's environments builds them: the environment,
# what a failure there is called, and anything more for pio test.
run_tests() {
  environment=$1
  failure=$2
  shift 2
  status=0
  : > "$report"  # so that a run which writes no report does not show the one before as its own
  pio test -e "$environment" "$@" --json-output-path "$report" > "$log" 2>&1 || status=$?
  # What failed and why, a sanitizer's report and the calls that led to it among them.
  grep -E "FAILED|ERRORED|:FAIL|error:|Sanitizer|^ +#[0-9]+ 0x|test cases" "$log" || true
  # On GitHub the run's summary page gets a table of the tests, pass or fail.
  if [ -n "$GITHUB_STEP_SUMMARY" ] && [ -s "$report" ]; then
    python3 tools/summary.py tests "$report"
  fi
  if [ "$status" -ne 0 ]; then
    echo "check: $failure"
    exit 1
  fi
}
# The compiler warns only of what it compiles, so our own code is compiled afresh each time. Else
# a warning would fail the check once, and the next run, with nothing changed, would pass.
if [ -d .pio/build/native ]; then
  find .pio/build/native -name '*.o' ! -path '*/U8g2/*' ! -path '*/Unity/*' -delete
fi
run_tests native "the tests failed"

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

# A Mac builds the tests with clang, and GitHub builds them with GCC, which warns of things clang
# does not. Where Homebrew has put a GCC beside clang, the code in lib/ is compiled with that as
# well, so that such a warning is found here and not after a push. Where the tests were built with
# GCC already, as on GitHub, there is nothing more to learn.
if ! c++ --version 2> /dev/null | grep -q "Free Software Foundation"; then
  gcc=""
  newest=0
  for candidate in /opt/homebrew/bin/g++-[0-9]* /usr/local/bin/g++-[0-9]*; do
    # The newest, by its number: by its name g++-9 comes after g++-16.
    version=${candidate##*-}
    if [ -x "$candidate" ] && [ "$version" -gt "$newest" ]; then gcc=$candidate newest=$version; fi
  done
  if [ -n "$gcc" ]; then
    includes=""
    for folder in lib/*/; do includes="$includes -I$folder"; done
    for source in lib/*/*.cpp; do
      # shellcheck disable=SC2086  # the list is meant to split into separate words
      "$gcc" -std=gnu++17 -Wall -Wextra -Werror -O2 '-DLIGHTMEAT_COMMIT="1234abc+"' $includes \
        -I.pio/libdeps/native/U8g2/src -c "$source" -o /dev/null ||
        { echo "check: GCC, which GitHub builds with, warns of $source"; exit 1; }
    done
  fi
fi

# The guide's pictures of the screen: each is the one tools/draw_screens.py draws from the meter's own
# code, and docs/using.md shows it with its labels as alt text. After the tests, which fetch and build
# the screen library it draws with.
python3 tools/draw_screens.py --check

# The tests again, built with the sanitizers: the sanitized environment in platformio.ini, which
# says what they stop at. As well as the plain run and not in its place, and why is in
# CONTRIBUTING.md, "The tests under the sanitizers". With -v, since only then does PlatformIO
# show what a test's program printed, and the sanitizer's report is in that.
if [ -n "$sanitized" ]; then
  if [ -n "$GITHUB_STEP_SUMMARY" ]; then
    printf '\n## The tests again, under the address and undefined-behaviour sanitizers\n\n' >> "$GITHUB_STEP_SUMMARY"
  fi
  run_tests sanitized "the tests failed under the sanitizers" -v
fi

if [ -n "$all" ]; then
  pio run -e xiao > "$log" 2>&1 || { grep -E "error|FAILED" "$log"; echo "check: the board build failed"; exit 1; }
  grep -E "Flash:|RAM:|SUCCESS" "$log"
  # Within its budget of flash and RAM. On GitHub the Firmware workflow writes the summary itself.
  GITHUB_STEP_SUMMARY="" python3 tools/summary.py firmware "$log" > /dev/null
  # The board has a radio the meter does not use: the firmware links nothing that could start it.
  python3 tools/radio.py
  # And the notices name every library it links, and no other.
  python3 tools/notices.py built
  if command -v em++ > /dev/null; then
    site=$(mktemp -d)
    web/build.sh "$site" > /dev/null
    # The notices name every library it links, as they do for the firmware.
    python3 tools/notices.py simulator
    node web/smoke.js "$site/sim.js"
  else
    echo "check: Emscripten is not installed, so the simulator was not built." \
      "Its adapter, web/sim.cpp, was tested with the rest (test/test_sim)"
  fi
fi
echo "check: passed"
