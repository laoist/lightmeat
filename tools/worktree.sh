#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later

# Makes a new git worktree of this repo ready to build in, and says where it stands. Run it once,
# from inside the worktree, before anything else: docs/agents/worktree.md.
#
# The libraries PlatformIO fetched are not in a new worktree, and fetching them again needs the
# network, so they are copied from the main checkout.
set -e
cd "$(dirname "$0")/.."
main=$(git worktree list --porcelain | sed -n '1s/^worktree //p')
if [ "$main" != "$(pwd)" ] && [ ! -d .pio/libdeps ]; then
  if [ ! -d "$main/.pio/libdeps" ]; then
    echo "worktree: $main has no fetched libraries; run tools/check.sh there once"
    exit 1
  fi
  mkdir -p .pio
  cp -R "$main/.pio/libdeps" .pio/
fi
echo "worktree: $(pwd) on $(git rev-parse --abbrev-ref HEAD), at:"
git log --oneline -1
behind=$(git rev-list --count HEAD..main)
if [ "$behind" != 0 ]; then
  echo "worktree: main has $behind commits this branch does not: rebase onto main before reporting"
fi
