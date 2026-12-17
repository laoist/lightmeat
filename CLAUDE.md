## Agent skills

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

### Issue tracker

Issues live in this repo's GitHub Issues, via the `gh` CLI. See `docs/agents/issue-tracker.md`.

### Triage labels

The five default labels: `needs-triage`, `needs-info`, `ready-for-agent`, `ready-for-human`, `wontfix`. See `docs/agents/triage-labels.md`.

### Domain docs

Single-context: one `GLOSSARY.md` and `docs/adr/` at the repo root. See `docs/agents/domain.md`.

### Running agents

Handing a ticket to an agent in a worktree, and landing its commit: `docs/agents/running-agents.md`. The agent's own steps: `docs/agents/worktree.md`.

## Spec

The v1 scope, behaviour and build choices are in `docs/spec-v1.md`.

## Case

The case that builds, the bought parts' sizes and the layouts being tried: `case/README.md`.

## Commits

A commit's title is a Conventional Commit with no scope, such as `feat: add a settings button`. The kinds, and how a release is made from them, are in `CONTRIBUTING.md`; `tools/title.py` is the rule.

## Docs sweep

Every commit carries its own docs. Before committing, run the docs sweep in `CODING_STANDARDS.md`; the report of the work names each of its five items as updated or still true.

## Check

`tools/check.sh` is the one check, and what the workflows run. The commit hook runs it at every commit, so a run by hand before one is a second run. `--sanitized` adds the tests again under the sanitizers, and `--all` adds that, the board and the simulator: `tools/land.sh` runs `--all`, then pushes and waits for the workflows.

`tools/screenshots.py` saves pictures of the simulator page. Look at them before pushing a change to the page or to what the screen shows.
