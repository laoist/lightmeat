#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later

# Makes a new git worktree of this repo ready to build in, and says where it stands. Run it once,
# from inside the worktree, before anything else: docs/agents/worktree.md.
#
# The libraries PlatformIO fetched are not in a new worktree, and fetching them again needs the
# network, so they are copied from the main checkout.
#
# A new worktree can be cut from main as it was last pushed, without the commits that are on main
# here only. One with no commit of its own is moved up to main, so that the work starts from it.
set -e
cd "$(dirname "$0")/.."
main=$(git worktree list --porcelain | sed -n '1s/^worktree //p')
if [ "$main" != "$(pwd)" ] && [ ! -d .pio/libdeps ]; then
  if [ ! -d "$main/.pio/libdeps" ]; then
    echo "worktree: $main has no fetched libraries; run tools/check.sh there once"
    exit 1
  fi
  # Copied beside its place and then moved there, so that a copy cut short is not taken for a whole one.
  mkdir -p .pio
  part=$(mktemp -d .pio/copying.XXXXXX)
  cp -R "$main/.pio/libdeps" "$part/"
  mv "$part/libdeps" .pio/
  rmdir "$part"
fi
behind=$(git rev-list --count HEAD..main)
if [ "$behind" != 0 ] && [ "$(git rev-list --count main..HEAD)" = 0 ]; then
  git merge --quiet --ff-only main
  echo "worktree: moved up to main, which had $behind commits this branch did not"
  behind=0
fi
echo "worktree: $(pwd) on $(git rev-parse --abbrev-ref HEAD), at:"
git log --oneline -1
if [ "$behind" != 0 ]; then
  echo "worktree: main has $behind commits this branch does not: rebase onto main before reporting"
fi
