## Agent skills

### Issue tracker

Issues live in this repo's GitHub Issues, via the `gh` CLI. See `docs/agents/issue-tracker.md`.

### Triage labels

The five default labels: `needs-triage`, `needs-info`, `ready-for-agent`, `ready-for-human`, `wontfix`. See `docs/agents/triage-labels.md`.

### Domain docs

Single-context: one `GLOSSARY.md` and `docs/adr/` at the repo root. See `docs/agents/domain.md`.

## Spec

The v1 scope, behaviour and build choices are in `docs/spec-v1.md`.

## Docs sweep

Every commit carries its own docs. Before committing, check each of these against the change and update whatever it made untrue, in the same commit:

- `docs/spec-v1.md`: behaviour, ranges, wording on the screen, build choices, known risks.
- `GLOSSARY.md`: any domain term the change adds, renames or redefines in code, tests or the spec.
- `docs/adr/`: a new ADR for a decision that is hard to reverse, surprising without context and a real trade-off; an existing ADR the change contradicts.
- `README.md`: the status line, what the meter does, how to build, test and contribute.
- GitHub issues: the issue the change resolves, and any issue it makes out of date.

The sweep is done when the report of the work names each of the five as updated or still true.

## Check

`tools/check.sh` is the one check, and what the workflows run. Run it before every commit; `--all` adds the board and the simulator.
