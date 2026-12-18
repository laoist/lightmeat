#!/bin/sh
# SPDX-License-Identifier: CERN-OHL-S-2.0

# TRIAL. One bought part's numbers are changed on the command line, nothing
# else, and the model says what follows: it grows, or it stops with a sentence
# that says what no longer fits. ../deck/example.sh does the same for the deck.
cd "$(dirname "$0")" || exit
report() {
  echo "== $1"
  shift
  out=$(mktemp)
  openscad -o "$out.echo" "$@" landscape.scad > /dev/null 2> "$out.err"
  # A failed check is one line; a build that passes says what size it came to.
  if cat "$out.echo" "$out.err" 2> /dev/null | grep -q "CASE CHECK"; then
    cat "$out.echo" "$out.err" 2> /dev/null | grep -o 'CASE CHECK:[^"]*' | head -1
  else
    grep -E "SIZE|is set by|LEAD" "$out.echo" | sed -e 's/^ECHO: "//' -e 's/"$//'
  fi
  rm -f "$out" "$out.echo" "$out.err"
}
report "As drawn"
report "A cell 5 mm longer" -D 'cell=[37.0,20.0,6.0]'
report "A cell 5 mm wider" -D 'cell=[32.0,25.0,6.0]'
report "A cell 8 mm thick" -D 'cell=[32.0,20.0,8.0]'
report "A cell 12 mm thick" -D 'cell=[32.0,20.0,12.0]'
report "A screen on the largest board sold, 33 x 33.5 mm" -D 'screen_pcb=[33.0,33.5,1.6]'
report "A screen whose glass stands 2.2 mm above its board" -D 'screen_glass=[26.7,19.26,2.2]'
report "A sensor's board with no sockets, its lead soldered" -D 'sensor_socket=[0,0,0]'
