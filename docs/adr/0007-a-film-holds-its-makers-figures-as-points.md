# A built-in film holds its maker's figures as points; a custom film is still a threshold and an exponent

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

A film's reciprocity correction is a short list of points, each a metered time and the corrected time for it, and an exponent for times past the last point. Between two points the corrected time follows a straight line in log time: a straight line between the points when both times are taken as logarithms. At or below the first point nothing is corrected. A built-in film's points are its maker's figures as published, starting at the longest time the maker says needs no correction, and past the last of them the curve carries on at the slope of its last stretch. A film whose maker publishes an exponent has one point, its threshold, and the maker's exponent. A custom film is the same: one point, its threshold, and its exponent, entered with the knob as before.

This supersedes [ADR 0001](0001-reciprocity-as-threshold-and-exponent.md), which held every film as a threshold and an exponent and fitted one curve through a maker's table. Reciprocity correction is what the meter is for, and the fit added an error of its own to it: up to 0.40 stop at the times a maker prints, and up to 1.34 stops at times the maker says need no correction, where Fomapan 200 at a metered 1/4 s was shown as 1/2 s. Held as points, the meter gives the maker's figure at every long time the maker prints one, and nothing where the maker says none is needed. The research is in [`docs/research/reciprocity-accuracy.md`](../research/reciprocity-accuracy.md), and the owner decided on 2026-12-17 ([#41](https://github.com/laoist/lightmeat/issues/41)).

A built-in film also says whether its maker's figures end. Past the end of them the meter still gives a time, and shows the doubt mark, "R?", in the reciprocity mark's place, since it cannot stand behind that time. A film whose maker gives no figures at all is not corrected, and shows the doubt mark past the time its maker says needs no correction: Kodak's six colour films, past 1 second, or 10 seconds for E100. A formula that its maker prints with no upper limit does not end, and nor does a custom film, whose figures are the user's own.

The one doubt mark for both has changed since ([ADR 0012](0012-a-time-in-doubt-says-whether-it-was-lengthened.md)). A time past the end of a film's figures, which is lengthened, keeps "R?". A time on a film with no figures, which is not, shows the shortfall mark, "+?", in its place. Where a film's figures end, and what is done to a time past them, are as they are here.

Five readings of the makers' sheets were decided with it:

- **A maker's step is held as a step.** Fuji gives Acros II nothing "less than 120 seconds" and half a stop from there, and Bergger does the same for Pancro 400 at 1 second. Such a film's first point is its maker's first corrected figure, and nothing is corrected under that point's metered time. No ramp is drawn up to it.
- **A maker's stops are read as the maker states them.** Fuji calls its stops "the required increase in lens opening", and Kodak's rows that give no time say "Change Aperture". So "+1 stop at 32 s" is 32 seconds given through a lens opened one stop, and the meter would have called that exposure 16 seconds: the point is a metered 16 s and a corrected 32 s, not 32 s and 64 s. Bergger does not say what its stops are, and they are read the same way, which gives the longer time. Where a maker prints the time to give, or a multiplier, that is the figure, and its stops beside it are not used.
- **The meter follows the maker**, also where a careful measurement disagrees. Kodak's table for Tri-X is its average for most of its black-and-white films, and the one measured test found puts Tri-X 1.5 to 2 stops under it from 8 seconds on. The table is kept, and the spec and the film's table say that it is doubtful.
- **Where a figure is in doubt on negative film, the longer time is taken.** A long exposure given too much costs printing time and grain, and one given too little costs the shadows. This settles Bergger's stops, Rollei's ranges ("1 – 2 sec" is 2 seconds), Foma's two rows where they disagree (Fomapan 400 at 1 second is "1.5x" or one stop, and is taken as 2 seconds), and both sides of a step, below.
- **Kodak's six colour films stay uncorrected.** The guess other tools use, an exponent of 1.30 from 1 second, has no source and is not adopted. A photographer who wants it can enter it as a custom film.

## Considered Options

The research tried each of these against every maker's table. The figures are the worst error in stops at the maker's corrected rows, and then at the longest time the maker says needs no correction.

- **A threshold and an exponent, both fitted (ADR 0001).** Two numbers a film, entered with the knob. Up to 0.40 and 1.34.
- **The maker's threshold, and one fitted exponent.** Nothing is corrected too soon, but the rows are worse: 0.92 for Fomapan 200 and about half a stop for four more films. The makers' tables jump and then climb gently, and one exponent cannot do both.
- **The maker's threshold, and two fitted exponents or a curve that starts flat.** Within 0.10 for the Fomapan films, and still half a stop out for Acros II and Pancro 400, whose first corrected figure is at the threshold itself.
- **A smooth curve with no threshold.** Worse than any other where the maker says no correction is needed, since it has to start bending early to reach the first row.
- **The maker's table for every film, a custom film's too.** One model, but a custom film would be pairs of times entered with a knob, which ADR 0001 rightly turned down.
- **The maker's table for a built-in film, and a threshold and an exponent for a custom film (chosen).** No error at any published point, none where a maker says no correction is needed, and nothing fitted. It is one model and not two: a threshold and an exponent is a list of one point.

## Consequences

"Every film describes its reciprocity correction with two numbers" is no longer true. A built-in film's figures are a table of varying length, held in `lib/films` and read only by the sums in `lib/exposure`. Nothing is fitted: `tools/films.py` has each maker's rows as the maker prints them and fails unless the film's table is made of them. A stored film is its name ([ADR 0005](0005-a-stored-film-is-its-name.md)) and a custom film is stored as its threshold and exponent as before, so nothing stored on a meter changes.

Being exact at the maker's points says nothing about the film, and nothing about the times between them. The straight lines are the meter's: between two rows, in the gap between the last uncorrected time and the first row, and past the last row. Fomapan 200 at a metered 0.71 s is given 1.22 s, and Foma says nothing about 0.71 s at all.

A step leaves a range of times that can be read either way. For Acros II a metered time from 85 to 120 seconds can be given as it is, since Fuji asks nothing of an exposure under 120 seconds, or 1.41 times longer, since that exposure is over 120 seconds and Fuji asks half a stop of it. The meter gives the longer. So the step is at a metered 85 seconds, and no result is ever a time from 85 to 120 seconds. When the time is the set value and is in that range, no metered time gives it. It is taken as the step's own metered time: the aperture is the one for the step, and the film gets more than was metered, by up to the step, and never less.

A film whose figures are in stops has points at times such as 84.853 seconds, typed to a thousandth of a second.

The thirteen films with a published exponent, and every custom film, never show the doubt mark, nor the shortfall mark that has since joined it, though the graphs in Ilford's data sheets stop at a metered 50 seconds. A film whose maker's table ends early shows it from there: Adox's ends at 15 seconds.

What the meter gives is as good as its maker's figure and no better. No film was exposed to decide any of this, and a test on film is still to be made, starting with Tri-X.
