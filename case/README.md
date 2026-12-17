# The case

<!-- SPDX-License-Identifier: CERN-OHL-S-2.0 -->

The meter's case is still being worked out. The case that builds today is the first one, and the one to come is being tried in [`trials/`](trials/). Nothing in this folder has been checked against a part held in the hand.

| Where | What it is |
|---|---|
| [`lightmeat.scad`](lightmeat.scad), [`build.sh`](build.sh) | The case that builds: the one the spec and the build guide ([`docs/build.md`](../docs/build.md)) describe. `build.sh` exports its parts into `print/`, which is not kept in the repo |
| [`parts/`](parts/) | The bought parts: each one's sizes, written once in [`parts.scad`](parts/parts.scad), and a list of what has been ordered and what has been measured |
| [`trials/`](trials/) | Layouts being tried, one folder each, with its pictures. Every trial takes its parts from `parts/`, so two trials can be set side by side on the same parts |

To try a different part, change its numbers in `parts/parts.scad` and run `trials/build.sh`: each trial grows to fit, or stops with a sentence that says what no longer fits. To try a different layout, add a folder to `trials/`; [`trials/README.md`](trials/README.md) says how.

The investigation the trials come from is [`docs/research/case-design.md`](../docs/research/case-design.md), and what the next case has to do is in [issue 27](https://github.com/laoist/lightmeat/issues/27).
