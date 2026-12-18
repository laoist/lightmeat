#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later

# Lands work on main, and says how GitHub's workflows ended for it.
#
#   tools/land.sh <commit>   puts that one commit on main, then the rest. A commit that is on
#                            main already is left where it is, and the rest is done
#   tools/land.sh            the rest only, for commits made on main already
#
# The rest: the whole check, a push, and a wait for every workflow GitHub starts for the commit.
# It stops at the first thing that fails and says which. A commit that does not apply cleanly is
# taken off again, with the files that clashed named, so that whoever wrote it can rebase it. A
# commit whose check fails is left on main, unpushed, to be looked at.
#
# It signs, pushes and asks GitHub, so where commands run in a sandbox it runs outside it.
set -e
cd "$(dirname "$0")/.."
if [ "$(git rev-parse --abbrev-ref HEAD)" != main ] || [ -n "$(git status --porcelain)" ]; then
  echo "land: this is for a clean checkout of main"
  exit 1
fi
if [ -n "$1" ]; then
  if git merge-base --is-ancestor "$1" HEAD 2> /dev/null; then
    echo "land: $1 is on main already"
  elif ! git cherry-pick "$1" > /dev/null 2>&1; then
    echo "land: $1 does not apply to main. It clashes in:"
    git diff --name-only --diff-filter=U
    git cherry-pick --abort
    exit 1
  fi
fi
tools/check.sh --all
git push --quiet origin main
commit=$(git rev-parse HEAD)
echo "land: pushed $(git log --oneline -1)"

# GitHub takes a little while to start each workflow, and asks for the commit's whole name.
sleep 60
waited=60
while :; do
  runs=$(gh run list --commit "$commit" --json name,status,conclusion \
    --jq '.[] | "\(.name): \(if .status == "completed" then .conclusion else .status end)"')
  if [ -n "$runs" ] && ! echo "$runs" | grep -qvE ": (success|failure|cancelled|skipped|timed_out|neutral|action_required|startup_failure)$"; then
    break
  fi
  if [ "$waited" -ge 1500 ]; then
    echo "$runs"
    echo "land: still running after 25 minutes"
    exit 1
  fi
  sleep 20
  waited=$((waited + 20))
done
echo "$runs"
if echo "$runs" | grep -qvE ": (success|skipped)$"; then
  echo "land: a workflow did not pass"
  exit 1
fi
echo "land: every workflow passed"
