# Security

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

## Reporting a problem

Please report a security problem privately, not in a public issue: on the
repo's **Security** tab, choose **Report a vulnerability**. That opens a report
only the maintainers can see.

This is a hobby project, so there is no promised reply time, but reports are
read and answered.

## What is covered

- The firmware in `src/` and `lib/`.
- The simulator page published from `web/`.
- The workflows in `.github/workflows/` and the scripts they run.

The meter itself has no radio in use and no network connection: it reads a
light sensor and drives a small screen. The most likely problems are therefore
in the simulator page and the workflows.

## Which version

Only the latest commit on `main` is supported. A fix goes there and into the
next release; an earlier release is not changed.
