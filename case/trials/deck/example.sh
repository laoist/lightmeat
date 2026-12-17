#!/bin/sh
# SPDX-License-Identifier: CERN-OHL-S-2.0

# TRIAL. The worked example for docs/research/case-design.md: one bought
# part's numbers are changed, nothing else, and the model says what follows.
# The last one is meant to fail, to show what a failed check says.
cd "$(dirname "$0")" || exit
report() {
  echo "== $1"
  shift
  out=$(mktemp)
  openscad -o "$out.echo" "$@" deck.scad > /dev/null 2> "$out.err"
  # A failed check is one line; a build that passes says what size it came to.
  if cat "$out.echo" "$out.err" 2> /dev/null | grep -q "CASE CHECK"; then
    cat "$out.echo" "$out.err" 2> /dev/null | grep -o 'CASE CHECK:[^"]*' | head -1
  else
    sed -e 's/^ECHO: "//' -e 's/"$//' "$out.echo"
  fi
  rm -f "$out" "$out.echo" "$out.err"
}
report "As drawn"
report "A screen module 2 mm wider" -D 'screen_pcb=[29.3,27.8,1.6]' -D 'screen_glass=[28.7,19.26,1.6]'
report "A screen module 4 mm wider" -D 'screen_pcb=[31.3,27.8,1.6]' -D 'screen_glass=[30.7,19.26,1.6]'
report "A cell 10 mm thick" -D 'cell=[37.0,17.5,10.0]'
report "The sensor board's older, smaller make, 16.6 x 16.5 mm" -D 'sensor_pcb=[16.6,16.5,1.6]'
report "A screen whose glass stands 2.2 mm above its board" -D 'screen_glass=[26.7,19.26,2.2]'
