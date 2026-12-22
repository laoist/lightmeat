#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later

# Lands work on main, and says how GitHub's workflows ended for it.
#
#   tools/land.sh <commit>...   puts each commit on main, in the order given, then the rest. A
#                               commit that is on main already is left where it is
#   tools/land.sh               the rest only, for commits made on main already
#
# The rest: the whole check, a push, and a wait for every workflow GitHub starts for the commit.
# It stops at the first thing that fails and says which. A commit that does not apply cleanly is
# taken off again, and so is each one put on before it, with the files that clashed named, so that
# whoever wrote it can rebase it. The same goes for one git cannot put on at all, such as a
# mistyped hash. Commits whose check fails are left on main, unpushed, to be
# looked at.
#
# It signs, pushes and asks GitHub, so where commands run in a sandbox it runs outside it.
set -e
cd "$(dirname "$0")/.."
if [ "$(git rev-parse --abbrev-ref HEAD)" != main ] || [ -n "$(git status --porcelain)" ]; then
  echo "land: this is for a clean checkout of main"
  exit 1
fi
start=$(git rev-parse HEAD)
for commit in "$@"; do
  if git merge-base --is-ancestor "$commit" HEAD 2> /dev/null; then
    echo "land: $commit is on main already"
  elif ! said=$(git cherry-pick "$commit" 2>&1); then
    clashes=$(git diff --name-only --diff-filter=U)
    if [ -n "$clashes" ]; then
      echo "land: $commit does not apply to main. It clashes in:"
      echo "$clashes"
    else
      echo "land: $commit cannot be put on main. git says:"
      echo "$said"
    fi
    # There is nothing to abort where git never began, as with a hash it does not know.
    git cherry-pick --abort 2> /dev/null || true
    # --keep moves main back and refuses if that would lose a change to a file, where --hard would not.
    git reset --quiet --keep "$start"
    exit 1
  fi
done
# What is pushed is what was checked, by its hash. The check takes minutes, and somebody may commit
# or change a file meanwhile: then it is not known what the check was of, and nothing is pushed.
commit=$(git rev-parse HEAD)
tools/check.sh --all
if [ "$(git rev-parse HEAD)" != "$commit" ] || [ -n "$(git status --porcelain)" ]; then
  echo "land: main or a file changed while the check ran, so nothing was pushed. Land again"
  exit 1
fi
git push --quiet origin "$commit:refs/heads/main"
echo "land: pushed $(git log --oneline -1 "$commit")"

# Each workflow that starts on a push has to be seen to pass: one GitHub has not started yet is not
# in its list, and the rest passing says nothing of it.
wanted=$(for file in .github/workflows/*.yml; do
  if grep -q '^  push:' "$file"; then sed -n 's/^name: //p' "$file"; fi
done)
unstarted() {
  echo "$wanted" | while read -r name; do echo "$runs" | grep -q "^$name: " || echo "$name"; done
}

# GitHub takes a little while to start each workflow, and asks for the commit's whole name.
sleep 60
waited=60
while :; do
  # A question GitHub does not answer is asked again: the commit is pushed, and the wait goes on.
  runs=$(gh run list --commit "$commit" --json name,status,conclusion \
    --jq '.[] | "\(.name): \(if .status == "completed" then .conclusion else .status end)"') || runs=""
  if [ -n "$runs" ] && [ -z "$(unstarted)" ] && ! echo "$runs" | grep -qvE ": (success|failure|cancelled|skipped|timed_out|neutral|action_required|startup_failure)$"; then
    break
  fi
  if [ "$waited" -ge 1500 ]; then
    echo "$runs"
    unstarted | sed 's/^/land: GitHub has not started /'
    echo "land: not known to have passed after 25 minutes: still running, or GitHub did not answer"
    exit 1
  fi
  sleep 20
  waited=$((waited + 20))
done
echo "$runs"
if echo "$runs" | grep -qvE ": (success|skipped)$" ||
  echo "$wanted" | while read -r name; do echo "$runs" | grep -qx "$name: success" || echo "$name"; done | grep -q .; then
  echo "land: a workflow did not pass"
  exit 1
fi
echo "land: every workflow passed"
