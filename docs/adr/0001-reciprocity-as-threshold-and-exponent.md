---
status: superseded by ADR-0007
---

# Reciprocity correction is a threshold and an exponent, not a table

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Superseded by [ADR 0007](0007-a-film-holds-its-makers-figures-as-points.md): a built-in film now holds its maker's figures as points, and nothing is fitted. A custom film is still a threshold and an exponent, for the reason given here.

Every film, built-in or custom, describes its reciprocity correction with two numbers: a threshold below which nothing is corrected, and an exponent `p` where corrected time = threshold × (metered time ÷ threshold) ^ `p`. Scaling by the threshold keeps the result continuous wherever correction starts; with a threshold of 1 second it is simply the metered time raised to `p`. We chose this because a custom film has to be entered on the meter itself with a knob and a small screen, and two numbers are practical there where a table of pairs is not.

## Considered Options

- **Table of metered → corrected pairs, interpolated.** Matches how some makers publish their data and can follow curves an exponent cannot, but means entering many numbers per custom film and storing a variable-length list per slot.
- **Threshold and exponent (chosen).** Matches how other makers publish, needs two numbers per film, and is easy to run backwards when the user sets the time and wants the aperture.

## Consequences

Films whose makers publish only a table are fitted to a best-fit exponent when added to the built-in list, so their corrected times are approximations of the published figures. The fit, and the source it was fitted from, should be recorded alongside each such film.
