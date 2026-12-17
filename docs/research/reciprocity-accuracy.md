# How accurate the corrected times are, film by film

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

2026-12-17: acted on in [#41](https://github.com/laoist/lightmeat/issues/41). A built-in film now holds its maker's figures as points ([ADR 0007](../adr/0007-a-film-holds-its-makers-figures-as-points.md)), the mark asked for here is the doubt mark, "R?", and `tools/fit_films.py` is now `tools/films.py`. What follows is as it was written, and describes the meter before that.

Gathered on 2026-12-17 for the issue on the accuracy of **reciprocity correction**. It answers one question: how accurate and how correct are the meter's **corrected times**, film by film, and what would make them as accurate as they can be. It is research only. Nothing in the firmware, the tools, the tests or the spec was changed.

**Nothing here was shot on film.** Every figure about the meter is a sum made from the film table in `lib/films/films.cpp` and the makers' rows in `tools/fit_films.py`. Every figure about a film comes from a document, named beside it.

How it was checked:

- **The makers' figures** are the ones already transcribed in `docs/research/film-reciprocity.md`, which says how each was read. They were not transcribed again. Seven documents were opened again where a figure carried an argument here: Kodak's Tri-X sheet [5], its Gold 200, Portra 400, Ektar 100 and E100 sheets [7], Fuji's Velvia 50 sheet [11] and Ilford's document on reciprocity failure [9], all as extracted text.
- **New primary sources** read as pictures of the page: Schwarzschild's paper of 1900 [1], Kodak's publication E-31 of 2002 (pages 2 to 5) [4], and Howard Bond's measured test of 2003, all four pages [14]. Read as text recognised from a scan: Halm's paper of 1915 [2]. Read as extracted text only: Kodak's E100G sheet [8] and Fuji's first Acros sheet [12].
- **Pages read through a tool** that fetches a page and answers questions about it are marked (t) in the sources. Words in quotation marks from those are as the tool returned them and were not checked against the page by eye.
- **What a film does and what photographers use** are kept apart. A maker's sheet or a measured test with its method is evidence of what a film does. A forum post, a blog's table or an app's built-in figures are evidence of what photographers use, and are named as that every time.
- **Sums** marked "my sum" are mine, and so is anything marked "my reading" or "my judgement". The sums were made with throwaway scripts that import the makers' rows from `tools/fit_films.py`; the method is in section 4 so that they can be made again. The scripts are not in the repo.
- A maker's or an author's own word for its own thing is in quotation marks: "indicated", "adjusted", "emulsion".

Errors are in stops. Plus means the meter gives more exposure than the figure it is compared with.

## Headline

Where a maker publishes figures, the meter follows them closely at the times the maker prints: exactly for the 13 films with a published exponent, and within 0.40 stop for the 19 fitted to a table. That is a narrower claim than it sounds, for three reasons. The fit lengthens times the maker says need no lengthening, by up to 1.34 stops (Fomapan 200 at 1/2 s), and a photographer sees it as a different shutter speed with the **reciprocity mark** beside it. The one careful independent measurement found (Bond, 2003) puts Tri-X 1.5 to 2 stops below Kodak's table from 8 s on, which is Kodak's old average for most of its black-and-white films and not a figure for Tri-X; the same test puts Ilford's exponents 0.2 to 0.9 stop high and agrees with Kodak's T-Max 100 table within 0.4 stop. Past the end of a maker's table, and for the six Kodak colour films, the meter shows a time with nothing to say it is a guess, and curves that fit the maker's rows equally well are 0.5 to 2.7 stops apart at an hour.

The model should change for the built-in films: hold each maker's figures as published, as points joined by straight lines in log time, with nothing below the time the maker says needs none. That takes the meter's own error to zero at every published point. A **custom film** stays a threshold and an exponent. This reopens [ADR 0001](../adr/0001-reciprocity-as-threshold-and-exponent.md).

"As accurate as it can be" then honestly means this: the meter can reproduce the best published figure exactly and say where that figure ends. It cannot be better than the figure, and the figures are rounded to a third of a stop at best and a whole stop at worst, are called "approximate" or "a rough guide" by their own makers, and for most films have never been checked in public by anyone with a densitometer.

## 1. The model

### Where it comes from

The meter's formula is Schwarzschild's law. In 1900 he proposed that the law of reciprocity (equal light times time gives equal blackening) be replaced by this: "Sources of light of different intensity I cause the same degree of blackening under different exposures t if the products I × t^0.86 are equal." [1, p. 89] His plates were Schleussner gelatine plates, his exposures "ranged from 3 to 5000 seconds", and in one laboratory pair an intensity 81 times weaker needed 785 s where 4.8 s had served, "twice the amount of light" [1, pp. 89–90].

In the project's words (my sum): a meter assumes light times time is constant, so the light is proportional to 1 ÷ **metered time**. Let the law of reciprocity hold at some short time t₀. Then I × t^p equal means corrected^p = (metered ÷ t₀) × t₀^p, so

corrected time = t₀ × (metered time ÷ t₀) ^ (1 ÷ p).

That is ADR 0001's formula exactly, with t₀ as the threshold and 1 ÷ p as the exponent. Schwarzschild's 0.86 is an exponent of 1 ÷ 0.86 = 1.163.

### Where it holds and where it fails

- **It is the end of a curve, not the whole curve.** Kron tested the law in 1913 over a wider range of intensities and on several kinds of plate. Halm, reporting him in 1915, calls the result "the establishment of the 'Schwarzschild law' as a special representation of a more complicated relation between intensities and times of exposure, which is approximately correct only for great and small intensities" [2, p. 151]. Each plate has an intensity at which it is most efficient; near it "the law of reciprocity ... is fulfilled", and the straight line of Schwarzschild's law is reached only "asymptotically" far from it [2, p. 151]. Kron's own paper was not read.
- **So a real film bends, where the model has a corner.** On paper ruled in log time, a film's curve runs flat (no correction), bends, and only then approaches a straight line. A threshold and an exponent draw the flat part and the straight part and put a corner where the bend is.
- **Measured on five films of 2003, the bend is still going on at 4 minutes.** Bond found "the curve is practically a straight line for indicated exposures as long as 15 or 30 seconds". Past about 30 s it bent upward for four of his five films, and Tri-X stayed nearly straight to 240 s [14, pp. 22–23]. From his verified times (my sum), the slope up to 30 s is 1.10 to 1.20, and from 30 s to 240 s it is 1.15 to 1.47, steeper for every film but T-Max 400 by this crude measure. One exponent cannot be right at both ends: fitted to short times it gives too little at long ones.
- **The exponent is not a constant of nature.** Schwarzschild found 0.86 for one make of plate. Temperature moves it: Webb, at Kodak's laboratories in 1935, found that the effect of temperature on a film's sensitivity depends strongly on the intensity, and that at very low intensities cooling can raise the speed of some films several times over [3] (t, the abstract only).

### What the makers who publish an exponent say of its range

Only Ilford (Harman) publishes one, for its own films, Kentmere's and Phoenix II [9]:

- The formula is for times over 1 second: "Exposure times of one second or less will not require any compensation."
- "P is a factor calculated following a range of exposure times." The range is not stated.
- The graph in each data sheet that has one runs to 50 s of metered time and no further.
- "For very long exposures at very low light levels then some other variables come in to play such as the accuracy of the light measurement. This means that some trial and error may be required."

So the maker's own exponent is stated without an upper limit, drawn to 50 s, and qualified beyond.

## 2. The makers' figures

No maker says how its figures were measured. What each says, how old the figures are, and what each asks for beside the time:

| Maker | How the figures were arrived at, where it says | Age and revisions | What it asks beside the time |
|---|---|---|---|
| Ilford, Kentmere, Harman | "calculated following a range of exposure times" [9]. Nothing more. | Per-film exponents are in a document dated Dec 2023; its first edition was at an address dated June 2017, which no longer opens. Before that Ilford printed one curve for all its films: Bond was sent "a single old curve" in sheets dated September 2002, and "found the behavior of these films to be quite different from the curve, and also different from one another" [14, p. 23]. | Contrast may rise; "pulling the development may be required", with no figure [9]. |
| Kodak, black-and-white | E-31: "represent products tested under the condition of exposure and processing specified. They are representative of production coatings and, therefore, do not apply directly to a particular box or roll of film." [4, p. 7] | **Tri-X: the table is not Tri-X's.** In E-31 (July 2002) the same rows are "Table 1, Exposure and Development Adjustments for Most Black-and-White Films", with a graph headed "Average Adjustment for Most KODAK Black-and-White Films", for Ektapan, Plus-X, Tri-X and Verichrome Pan together [4, p. 2]. Bond: "Since at least as long ago as the 1970s, Kodak's Tri-X recommendations have been" these [14, p. 23]. The sheet of October 2021 [5] prints them unchanged. **T-Max 100:** the same in 2002 and now. **T-Max 400:** revised at some time between 2002 (+1/3 stop at 1 s, 15 s at 10 s) and the 2016 sheet (nothing at 1 s, +1/3 stop at 10 s); 300 s at 100 s in both [4, p. 3]. | Tri-X: development −10% at 1 s, −20% at 10 s, −30% at 100 s. T-Max: none. T-Max 100 also +1/3 stop at 1/10,000 s. |
| Kodak, colour | For E100: "based on average emulsions rounded to the nearest 1/3 stop ... Use the data only as a guide." [7] | No exposure figure past 1 s (10 s for E100) in any sheet now linked. See section 6 for what Kodak printed in 2002. | E100: a CC10R filter at 120 s. All six: "make tests". |
| Foma | The catalogue calls the values "approximate". Nothing more. | Sheets dated 05/22, 04/23 and 09/19; the catalogue of 2018 has the same three points. | Nothing. |
| Fuji | Slide films: "based on the use of standard processing for films with average emulsions. These figures should therefore be used as a rough guide only." [11] | Slide sheets carry codes that suggest 2000 to 2007. **Acros II's statement (2020) is word for word that of the first Acros**, in a sheet whose file was made in February 2001: nothing under 120 s, +1/2 stop from 120 to 1000 s [12]. Whether it was measured again for Acros II is not said. | Slide films: a colour filter at every corrected time, and "not recommended" at 64 s (Velvia 50) and 8 minutes (Provia 100F). |
| Rollei | Nothing. | Sheets coded R210701. | Nothing. |
| Adox | Nothing. | 11 July 2024. | Nothing. |
| Bergger | Nothing. | January 2017. | Nothing. |

Three things in the makers' own tables limit how exactly any of them can be followed:

- **Rounding.** Kodak's Tri-X stops are whole stops. Fuji's are thirds and halves. Foma's three points are whole multiples (2×, 8×, 16×). A figure rounded to a third of a stop cannot be known closer than a sixth.
- **Columns that disagree.** Fomapan 400 at 1 s is "1.5x" in one row and "−1" stop in the other: 0.58 stop against 1 stop, 0.42 apart (my sum). That is as large as the meter's worst fitting error for that film.
- **Stops are not the same thing as time.** Kodak: "use a larger lens opening if possible. Extending the exposure time will result in more speed loss, contrast change, and color shift." [4, p. 1] Its Tri-X row at 100 s is "+3 stops" or 1200 s, and 1200 s is 3.58 stops. Fuji and Bergger give stops only, and Fuji says what they are: "the required increase in lens opening" for Acros [12], and the same for its slide films in nearly the same words [11]. `tools/fit_films.py` turns such a figure into a longer time at the same metered time. Section 4 says what that costs.

**What the meter leaves out by giving a time alone:** Kodak's cut in development for Tri-X; Ilford's warning on contrast; Fuji's filter for all three slide films and Kodak's for E100; and Fuji's two "not recommended" times, where the meter gives a time as anywhere else. For Velvia 50 the meter itself reaches the time Fuji does not recommend: a metered 32 s gives 61.6 s, at the edge of Fuji's 64 s, and any longer metered time goes past it.

## 3. Independent measurements

### What exists

One measured test with a stated method was found, and it covers five of the 38 films.

**Howard Bond, "Black-and-White Reciprocity Departure Revisited", Photo Techniques, July/August 2003** [14].

- **Films:** Tri-X, T-Max 100, T-Max 400, HP5 Plus and Delta 100, as 4×5 sheets that "Kodak and Ilford supplied me with ... to test in early 2003". Tri-X in sheets is Tri-X 320 [5]; the article says only "Tri-X" (my reading).
- **Method:** a 30-step tablet laid on the film in the holder and exposed in a camera to a white board lit by two blue photoflood lamps, read with a Pentax spot meter. Metered times of 1, 2, 4 … 120 s were set by the aperture, f/5.6 to f/64, and 240 s by dimming the light one stop. The corrected time sought was the one that kept a shadow density constant: "Zone III", a density of about 0.38, or 0.28 for Tri-X. A frame at 1/4 s was the reference. A wrong trial was corrected from the densities of the neighbouring steps and tried again. It took "well over a month and about 300 sheets of film".
- **Not stated:** the developer, and the instrument the densities were read with.
- **His own caveat:** "Inaccuracies in my exposures and development, and possible variation from one batch of film to another, make my figures somewhat approximate." And: "Exposure corrections ... could no doubt be found more accurately by the manufacturers."

Nothing of the kind was found for any Foma, Rollei, Adox, Bergger or Fuji film, for any colour film now sold, for the other Ilford films, for Tri-X 400 in rolls, or for T-Max 400 as now made.

### How it compares with the makers, and so with the meter

Bond's verified times against the meter's, which are the maker's (my sums; the meter's figure for a Kodak film is the fit to Kodak's table).

| Metered | Tri-X: Bond | meter | meter − Bond | HP5+: Bond | meter | meter − Bond | Delta 100: Bond | meter | meter − Bond |
|---|---|---|---|---|---|---|---|---|---|
| 1 s | 1.3 s | 2.0 s | +0.60 | 1 s | 1.0 s | 0.00 | 1 s | 1.0 s | 0.00 |
| 2 s | 3 s | 5.3 s | +0.82 | 2 s | 2.5 s | +0.31 | 2 s | 2.4 s | +0.26 |
| 4 s | 6 s | 13.9 s | +1.21 | 5 s | 6.1 s | +0.30 | 4.5 s | 5.7 s | +0.35 |
| 8 s | 12 s | 36.3 s | +1.60 | 10 s | 15.2 s | +0.61 | 9 s | 13.7 s | +0.61 |
| 15 s | 29 s | 86.9 s | +1.58 | 24 s | 34.7 s | +0.53 | 19 s | 30.3 s | +0.67 |
| 30 s | 78 s | 228 s | +1.54 | 54 s | 86.1 s | +0.67 | 41 s | 72.6 s | +0.83 |
| 60 s | 180 s | 596 s | +1.73 | 156 s | 214 s | +0.45 | 93 s | 174 s | +0.90 |
| 120 s | 402 s | 1561 s | +1.96 | 345 s | 529 s | +0.62 | 230 s | 417 s | +0.86 |
| 240 s | 1096 s | 4088 s | +1.90 | 1140 s | 1312 s | +0.20 | 560 s | 998 s | +0.83 |

| Metered | T-Max 100: Bond | meter | meter − Bond | T-Max 400 of 2003: Bond | meter (2016 table) | meter − Bond |
|---|---|---|---|---|---|---|
| 1 s | 1 s | 1.2 s | +0.29 | 1 s | 1.0 s | 0.00 |
| 2 s | 2 s | 2.6 s | +0.39 | 2 s | 2.0 s | 0.00 |
| 4 s | 4.5 s | 5.6 s | +0.32 | 4.5 s | 4.0 s | −0.17 |
| 8 s | 10 s | 12.1 s | +0.27 | 10 s | 9.3 s | −0.11 |
| 15 s | 21 s | 24.1 s | +0.20 | 21 s | 22.0 s | +0.07 |
| 30 s | 49 s | 51.6 s | +0.07 | 49 s | 57.2 s | +0.22 |
| 60 s | 107 s | 111 s | +0.05 | 104 s | 149 s | +0.51 |
| 120 s | 279 s | 237 s | −0.24 | 240 s | 386 s | +0.68 |
| 240 s | 770 s | 508 s | −0.60 | 540 s | 1002 s | +0.89 |

Film by film:

- **Tri-X.** Kodak's rows at 1, 10 and 100 s are 2, 50 and 1200 s; Bond "found it necessary to give the new Tri-X 1½, 17, or 311 seconds (5:11) but no need for reduced development" [14, p. 23]. Kodak is higher by 0.58, 1.56 and 1.95 stops (my sums). **Which to believe, and why:** Kodak labels this table an average for most of its black-and-white films [4]; it has not changed since the 1970s [14], though Bond's film came from "their new facility"; and Kodak's tables that were made for one film, T-Max 100's, agree with Bond's method within 0.4 stop, which speaks for the method. Against: it is one tester, one batch, sheet film and 23 years ago, and his aim was the shadows. My judgement: the film is much nearer Bond's figures than Kodak's, and nothing found says by how much for the Tri-X sold today.
- **HP5 Plus and Delta 100.** Ilford's exponents were published after Bond's test, so this compares a later maker's figure with an earlier measurement. Ilford asks for more: 0.2 to 0.7 stop for HP5 Plus and 0.3 to 0.9 stop for Delta 100. What could explain it: Bond's times at 2 to 8 s are whole seconds, so rounding alone is up to 0.3 stop there; a maker may aim at a mid-tone and not the shadows, or prefer to err long on negative film; the film may have changed since 2003; and a single exponent drawn through a curve that bends must be high in the middle if it is right at the ends, which is the shape of the HP5 Plus column (0.2 stop at 240 s, 0.6 between). No reason to pick one: the maker's is newer and is the maker's; Bond's has a method that can be read.
- **T-Max 100.** Agreement within 0.4 stop from 1 to 100 s, which is where Kodak's table ends. Past it the meter's curve falls below Bond: 0.24 stop under at 120 s and 0.60 under at 240 s.
- **T-Max 400.** Bond's film was the T-Max 400 of 2003 and Kodak has since revised the table, so this is weak evidence about the film now sold. At 100 s Kodak's 300 s is 0.70 stop over Bond's 185 s; "Kodak has T-Max 400 requiring 50% more exposure than T-Max 100 at 100 seconds indicated, whereas I found the opposite" [14, p. 23].

### What was found that is not measurement

- **A fit to Bond's figures.** Gainer plotted Bond's data and proposed corrected = metered + a × metered^1.62, with one a for each film [15] (t). It is a model of Bond's test and adds no measurement.
- **Tests judged by eye.** Skokovic shot Ektar 100, Portra 160, 400 and 800 at twilight at the metered time and 2, 3 and 5 times it, one frame each, and picked by eye [16] (t). Section 6 gives the figures and why they cannot be leaned on.
- **Forum reports** of Acros and Fomapan in use were seen only as search results; the threads would not open. They are not used.

## 4. The model against the makers' figures

### What the meter does between a fitted threshold and the maker's stated one

In the code there is one rule and no exception. `correct()` in `lib/exposure/exposure.cpp` returns the metered time unchanged at or below the film's threshold, and above it returns threshold × (metered ÷ threshold) ^ exponent. The threshold is the fitted one in `lib/films/films.cpp`, not the time the maker states. Nothing else is consulted. So from the fitted threshold upward every metered time is lengthened, whatever the maker says about it.

`tools/fit_films.py` chooses the threshold and exponent that make the worst error against the maker's corrected rows as small as it can be. The rows a maker marks as needing no correction are not fitted at all (its own header says so). For a table that goes from nothing to a large correction in one step, the best line through the corrected rows reaches "no correction" far below the maker's stated time.

**Does a photographer see it? Yes.** A result of a second or less is shown as the nearest shutter speed, one stop apart, with a **leftover** in thirds, and the "R" is shown whenever the corrected time is longer than the metered time (`lib/meter/screen.cpp`). What the screen shows (my sums, by the code's own rounding; the leftover is written here in thirds of a stop):

| Film (fitted threshold; maker: nothing up to) | Metered | Corrected | Stops added | Shown |
|---|---|---|---|---|
| Fomapan 200 (0.046 s; 1/2 s) | 1/15 | 0.070 s | +0.17 | 1/15 +1/3 R |
| | 1/8 | 0.184 s | +0.56 | 1/4 −1/3 R |
| | 1/4 | 0.483 s | +0.95 | 1/2 R |
| | 1/2 | 1.27 s | +1.34 | 1.3s R |
| Fomapan 100 (0.147 s; 1/2 s) | 1/4 | 0.318 s | +0.35 | 1/4 +1/3 R |
| | 1/2 | 0.870 s | +0.80 | 1s −1/3 R |
| Fomapan 400, Retropan 320 (0.154 s; 1/2 s) | 1/4 | 0.298 s | +0.25 | 1/4 +1/3 R |
| | 1/2 | 0.767 s | +0.62 | 1s −1/3 R |
| RPX 400 (0.112 s; 1/2 s) | 1/4 | 0.301 s | +0.27 | 1/4 +1/3 R |
| | 1/2 | 0.706 s | +0.50 | 1/2 +1/3 R |
| Pancro 400 (0.408 s; under 1 s) | just under 1 s | 1.24 s | +0.32 | 1.2s R |
| CHS 100 II (0.573 s; 1 s) | 1 s | 1.21 s | +0.28 | 1.2s R |
| RPX 25 (0.593 s; 1 s) | 1 s | 1.15 s | +0.21 | 1.2s R |
| Acros II (41.6 s; under 120 s) | 60 s | 63.7 s | +0.09 | R |
| | 119 s | 141 s | +0.25 | R |
| Velvia 100 (30 s; 1 minute) | 60 s | 67.4 s | +0.17 | R |

On Fomapan 200 a hand-held 1/15 s already carries the mark, and at a metered 1/4 s the meter says 1/2 s: a whole stop of exposure that Foma's sheet says is not needed. When the time is the **set value**, the same thing happens the other way: with 1/2 s set on Fomapan 200 the meter works back to a metered time of 0.256 s and gives an aperture 0.96 stop wider (my sum).

### Today's fit at every maker's row

The meter's error against each row that carries a correction (my sums; they agree with what `tools/fit_films.py` prints).

| Film | At the maker's last uncorrected time | At each corrected row |
|---|---|---|
| Acros II | +0.25 just under 120 s | 120 s: −0.25; 1000 s: +0.25 (against Fuji's +1/2 stop) |
| CHS 100 II | +0.28 at 1 s | 2 s: +0.04; 4 s: −0.04; 8 s: −0.01; 15 s: +0.04 |
| Fomapan 100 | +0.80 at 1/2 s | 1 s: +0.25; 10 s: −0.25; 100 s: +0.25 |
| Fomapan 200 | +1.34 at 1/2 s | 1 s: +0.14; 10 s: −0.15; 100 s: +0.14 |
| Fomapan 400, Retropan 320 | +0.62 at 1/2 s | 1 s: +0.39; 10 s: −0.40; 100 s: +0.39 |
| Pancro 400 | +0.33 just under 1 s | 1 s: −0.17; 10 s: +0.17; 60 s: −0.17 |
| Provia 100F | 0.00 at 128 s | 4 min: 0.00 |
| Retro 80S, Superpan 200 | 0.00 at 1/2 s | 1 s: in range; 2 s: −0.05; 4 s: +0.05; 8 s: −0.02; 15 s: +0.03; 30 s: −0.05 |
| RPX 25 | +0.21 at 1 s | 2 s: −0.11; 10 s: +0.11; 20 s: +0.06; 50 s: −0.11 |
| RPX 100 | 0.00 at 1 s | 2 s: −0.25; 5 s: +0.25; 10 s: +0.05; 20 s: −0.09; 30 s: −0.24 |
| RPX 400 | +0.50 at 1/2 s | 1 s: −0.27; 5 s: +0.27; 10 s: −0.09; 15 s: −0.24; 20 s: −0.27 |
| T-Max 100 | 0.00 at 1/10 s | 1 s: −0.04; 10 s: +0.04; 100 s: −0.04 |
| T-Max 400 | 0.00 at 1 s | 10 s: 0.00; 100 s: 0.00 |
| Tri-X 320, Tri-X 400 | 0.00 at 1/10 s | 1 s: +0.01; 10 s: −0.02; 100 s: +0.01 |
| Velvia 50 | 0.00 at 1 s | 4 s: −0.06; 8 s: 0.00; 16 s: +0.06; 32 s: −0.06 |
| Velvia 100 | +0.17 at 1 minute | 2 min: 0.00; 4 min: 0.00; 8 min: 0.00 |

Between Kodak's rows for Tri-X the fit also follows Kodak's printed graph [4, p. 2]: read by eye from the page at 300 dots to the inch, the graph gives about 10 s at 3 s, 20 s at 5 s, 200 s at 30 s and 413 s at 50 s, and the fit gives 9.3, 18.9, 228 and 463 s, within 0.2 stop (my reading; a graph read by eye is good to perhaps 5%).

### The alternatives tried

Method, so that it can be done again. For each fitted film the maker's rows and its last uncorrected time were taken from `tools/fit_films.py`, with two changes: Acros II was measured against Fuji's own statement (+1/2 stop at 120 s and at 1000 s, nothing just under 120 s), not against the two rows the tool makes up for it; and Provia 100F against its one row. Each curve's numbers were found by trying many thousands of values at random and narrowing in on the best, minimising the worst error in stops against the corrected rows, with the tool's own rule that a time inside a maker's range is not in error. The figures are good to about 0.01 stop.

- **A. Today:** threshold and exponent, both free.
- **B. Threshold pinned to the maker's, one exponent:** nothing up to the maker's last uncorrected time, then threshold × (metered ÷ threshold) ^ exponent with the exponent fitted.
- **C. Pinned, two segments:** as B, with a second exponent from a break point onward: three numbers fitted.
- **D. Pinned, a curve that starts flat:** corrected = metered + a × (metered − threshold) ^ b above the maker's threshold: two numbers fitted.
- **E. Gainer's form, no threshold:** corrected = metered + a × metered ^ b [15]: two numbers fitted.
- **F. The maker's table itself:** the points (last uncorrected time, the same time) and each maker's row, joined by straight lines on paper ruled in log time on both axes. A maker's range is entered at its middle.

Each cell is the worst error at the maker's corrected rows, then the stops added at the maker's last uncorrected time.

| Film | A. Today | B. Pinned, one exponent | C. Pinned, two segments | D. Pinned, starts flat | E. No threshold | F. Table |
|---|---|---|---|---|---|---|
| Acros II | 0.25 / +0.25 | 0.50 / 0 | — | 0.50 / 0 | 0.00 / +0.50 | 0 / 0 |
| CHS 100 II | 0.04 / +0.28 | 0.14 / 0 | 0.01 / 0 | 0.01 / 0 | 0.07 / +0.45 | 0 / 0 |
| Fomapan 100 | 0.25 / +0.80 | 0.47 / 0 | 0.01 / 0 | 0.10 / 0 | 0.33 / +1.02 | 0 / 0 |
| Fomapan 200 | 0.15 / +1.34 | 0.92 / 0 | 0.01 / 0 | 0.04 / 0 | 0.19 / +1.47 | 0 / 0 |
| Fomapan 400, Retropan 320 | 0.40 / +0.62 | 0.57 / 0 | 0.01 / 0 | 0.28 / 0 | 0.48 / +0.83 | 0 / 0 |
| Pancro 400 | 0.17 / +0.33 | 0.50 / 0 | 0.50 / 0 | 0.50 / 0 | 0.08 / +0.42 | 0 / 0 |
| Provia 100F | 0.00 / 0 | 0.00 / 0 | — | 0.00 / 0 | 0.00 / +0.36 | 0 / 0 |
| Retro 80S, Superpan 200 | 0.05 / 0 | 0.21 / 0 | 0.03 / 0 | 0.04 / 0 | 0.06 / +0.28 | 0 / 0 |
| RPX 25 | 0.11 / +0.21 | 0.23 / 0 | 0.11 / 0 | 0.16 / 0 | 0.05 / +0.40 | 0 / 0 |
| RPX 100 | 0.25 / 0 | 0.29 / 0 | 0.20 / 0 | 0.25 / 0 | 0.15 / +0.26 | 0 / 0 |
| RPX 400 | 0.27 / +0.50 | 0.54 / 0 | 0.27 / 0 | 0.34 / 0 | 0.24 / +0.61 | 0 / 0 |
| T-Max 100 | 0.04 / 0 | 0.05 / 0 | 0.03 / 0 | 0.02 / 0 | 0.00 / +0.18 | 0 / 0 |
| T-Max 400 | 0.00 / 0 | 0.31 / 0 | — | 0.00 / 0 | 0.00 / +0.05 | 0 / 0 |
| Tri-X 320, Tri-X 400 | 0.02 / 0 | 0.15 / 0 | 0.02 / 0 | 0.07 / 0 | 0.10 / +0.44 | 0 / 0 |
| Velvia 50 | 0.06 / 0 | 0.07 / 0 | 0.00 / 0 | 0.04 / 0 | 0.02 / +0.14 | 0 / 0 |
| Velvia 100 | 0.00 / +0.17 | 0.08 / 0 | 0.00 / 0 | 0.02 / 0 | 0.01 / +0.24 | 0 / 0 |

"—" is a film with too few rows for three numbers. A sixth form, c × ((metered ÷ c + 1) ^ p − 1), which bends smoothly with no threshold, was tried and did no better than E: 0.02 to 0.46 at the rows and +0.18 to +1.42 at the last uncorrected time.

What this shows:

- **Pinning the threshold and keeping one exponent (B) is not the fix.** It cures the early correction and makes the rows worse: 0.92 stop for Fomapan 200, about half a stop for Fomapan 100, Fomapan 400, RPX 400 and Pancro 400. These makers' tables jump and then climb gently, and one exponent from the maker's threshold cannot do both.
- **Any smooth curve without a threshold (E) is worse still below the maker's threshold**, since it must start bending early to reach the first row.
- **Two or three fitted numbers with a pinned threshold (C, D) nearly do it**, and for Fomapan are within 0.10 stop. But they still fail where the maker's first corrected row is at the threshold itself, a true step: Pancro 400 (nothing under 1 s, +1/2 stop at 1 s) and Acros II (nothing under 120 s, +1/2 stop at 120 s) are left 0.50 stop out. And RPX 400's 5 s row is out of line with its neighbours, which no smooth curve passes within a quarter of a stop.
- **Only the table (F) is exact everywhere the maker speaks**, and it needs no fitting at all. It is exact by construction, so its row in this comparison proves nothing about the film. What it leaves open is what any model leaves open: what happens between the rows, in the gap between the last uncorrected time and the first row, and past the last row. Between rows it cannot stray outside its neighbours. In the gap it rises steadily: for Fomapan 200, a metered 0.71 s gives 1.22 s (my sum), where Foma says nothing about 0.71 s at all.

### What each choice gives up and gains against ADR 0001

| | Gains | Loses |
|---|---|---|
| Keep threshold and exponent for all (today) | One model, two numbers a film, entered with the knob. | Up to 0.40 stop at makers' rows and up to 1.34 stops where makers say none. |
| Table for built-in films, threshold and exponent for custom films | No error at any published point, none below the maker's limit, no fitting to explain. The end of the maker's data becomes a fact the meter holds. | "Every film, built-in or custom, describes its reciprocity correction with two numbers" stops being true. A film's data is of varying length. `tools/fit_films.py` stops being a fitter. |
| Table for every film, custom ones too | One model. | A custom film would need pairs entered with the knob, which ADR 0001 rightly turned down. |

The second need not be two models. A film held as "points, then an exponent past the last point" covers all three kinds: an Ilford film is one point (1 s, 1 s) and Ilford's exponent; a custom film is one point (its threshold) and its exponent, which is today's model unchanged; a table film is its maker's points and an exponent for the far side of the last one. Working it backwards, for a camera whose time is set, is as easy as today, since each stretch is a straight line in log time. At a maker's step some times have no metered time that gives them, and the nearer end has to be taken.

### A maker's stops read two ways

Fuji's tables and Bergger's are in stops, and so are three of Kodak's rows ("Change aperture"). `plus()` in `tools/fit_films.py` reads "+1 stop at 32 s" as: a metered 32 s becomes 64 s. Fuji's footnote says the figure is "the required increase in lens opening" [11][12]: a 32 s exposure through a lens opened one stop. That is the exposure a meter would call 16 s at the wider aperture, given 32 s. So read as written, the point is metered 16 s → 32 s, not metered 32 s → 64 s. The two readings are the same only for a film whose correction is the same number of stops at every time.

The meter against the makers' stops read as lens openings (my sums):

| Film | Maker's row | As a point | Meter gives | Error |
|---|---|---|---|---|
| Velvia 50 | 4 s, +1/3 | 3.17 s → 4 s | 3.66 s | −0.13 |
| | 8 s, +1/2 | 5.66 s → 8 s | 7.41 s | −0.11 |
| | 16 s, +2/3 | 10.1 s → 16 s | 15.0 s | −0.09 |
| | 32 s, +1 | 16 s → 32 s | 26.4 s | −0.28 |
| Velvia 100 | 2, 4, 8 min | 95 s → 120 s; 170 s → 240 s; 302 s → 480 s | 116, 227, 445 s | −0.05, −0.08, −0.11 |
| Provia 100F | 4 min, +1/3 | 190 s → 240 s | 221 s | −0.12 |
| Acros II | 120 s, +1/2 | 84.9 s → 120 s | 95.3 s | −0.33 |
| | 1000 s, +1/2 | 707 s → 1000 s | 1122 s | +0.17 |
| Pancro 400 | 1 s, +1/2 | 0.71 s → 1 s | 0.81 s | −0.30 |
| | 10 s, +1 | 5 s → 10 s | 9.45 s | −0.08 |
| | 60 s, +2 | 15 s → 60 s | 37.5 s | −0.68 |
| T-Max 100 | 1 s, +1/3 | 0.79 s → 1 s | 0.95 s | −0.08 |
| T-Max 400 | 10 s, +1/3 | 7.94 s → 10 s | 9.16 s | −0.13 |

Under this reading the meter is short on every row but one, by up to 0.28 stop on a slide film and 0.68 stop on Pancro 400, and Fuji's data for Velvia 50 end at a metered 16 s, not 32 s. Two cautions. Where makers print both columns, they mostly print the same number of stops in each (Foma's three films, T-Max 100, T-Max 400 within 0.08 stop), so a maker may mean "this much more exposure, however you get it"; only Kodak's Tri-X columns differ much, by 0.32 stop at 10 s and 0.58 at 100 s. And Bergger says only "Correction (f - stop)". For Fuji the footnote is plain, and my reading is that the tool's is not the one Fuji states.

## 5. Past the end of the data

### What evidence exists at long times

| Source | Longest metered time | What it is |
|---|---|---|
| Fuji, Acros II [12] | 1000 s | A maker's single step, with no figure beyond. |
| Fuji, Velvia 100 | 8 minutes | A maker's row, in stops, through a filter. |
| Bond [14] | 240 s (corrected times to 19 minutes) | Measured, five films of 2003. |
| Kodak, Foma | 100 s | Makers' rows. |
| Ilford | 50 s on the graphs; no limit stated for the formula | A maker's formula. |
| Rollei, Adox, Bergger, Velvia 50, Provia 100F | 15 s to 4 minutes | Makers' rows. |

Nothing was found, from a maker or from a measured test, for any built-in film at a metered time of 20 minutes, an hour or longer. Schwarzschild's own plates went to 5000 s [1], which says the form can hold for a plate of 1900 at such times and nothing about a film of today. A pinhole camera at f/256 reaches these times in ordinary daylight shade.

### How far the carried-on curve is from what there is

- **T-Max 100, the one case with a measurement past the maker's last row.** The meter's fit to Kodak's rows (to 100 s) gives 508 s at a metered 240 s. Bond measured 770 s. The meter is 0.60 stop under, 2.4 times past the end of the data. The reason is the bend of section 1: a line fitted to the gentle part runs under the curve where it steepens.
- **HP5 Plus and Delta 100.** Ilford's exponent carried from 50 s to 240 s lands 0.20 stop over Bond for HP5 Plus and 0.83 over for Delta 100.
- **Every other film: no measurement, so the only gauge is how far apart reasonable curves are.** Curves A, D, E and F of section 4 all pass within half a stop of every maker's row, and most much closer, so the rows cannot choose among them. Carried on to a metered hour they give these corrections (my sums; F is carried on at the slope of its last stretch; for Acros II and Pancro 400, D is left out because it misses a row by half a stop):

| Film | Maker's last row | Today's correction at one hour | The curves' range at one hour | Spread |
|---|---|---|---|---|
| T-Max 100 | 100 s | +1.5 stops | +1.5 to +2.0 | 0.5 |
| Acros II | 1000 s | +1.1 | +0.5 to +1.1 | 0.6 |
| Velvia 100 | 8 min | +1.2 | +0.9 to +1.5 | 0.6 |
| Tri-X 320, Tri-X 400 | 100 s | +5.6 | +5.6 to +6.2 | 0.7 |
| Fomapan 200 | 100 s | +6.3 | +5.5 to +6.6 | 1.1 |
| Pancro 400 | 60 s | +3.3 | +3.3 to +4.6 | 1.3 |
| RPX 25 | 50 s | +3.4 | +3.3 to +4.6 | 1.4 |
| Fomapan 100 | 100 s | +6.6 | +5.6 to +7.1 | 1.6 |
| Provia 100F | 4 min | +1.8 | +0.1 to +1.8 | 1.7 |
| Retro 80S, Superpan 200 | 30 s | +6.1 | +6.1 to +7.8 | 1.7 |
| RPX 400 | 20 s | +3.5 | +2.7 to +4.4 | 1.7 |
| Velvia 50 | 32 s | +2.5 | +2.5 to +4.5 | 2.0 |
| T-Max 400 | 100 s | +3.5 | +3.5 to +5.6 | 2.1 |
| Fomapan 400, Retropan 320 | 100 s | +5.3 | +3.7 to +5.9 | 2.2 |
| RPX 100 | 30 s | +5.2 | +5.2 to +7.7 | 2.5 |
| CHS 100 II | 15 s | +4.3 | +3.6 to +6.3 | 2.7 |

So at an hour the published rows leave the answer open by half a stop for the films with the least failure and by two stops or more for the films whose tables end soonest. The meter shows one of those answers to three figures with a plain "R". For the films with heavy failure the corrected time at a metered hour is also beyond use: +6 stops is 64 hours, and the meter rightly says "too long" past 24.

## 6. The six uncorrected films

Portra 160, Portra 400, Portra 800, Ektar 100, Gold 200 and E100.

### What exists

- **Kodak now:** no correction to 1 s (10 s for E100), then "make tests under your conditions". For E100, a CC10R filter at 120 s with no exposure figure [7]. E100's sentence is word for word that of the E100G sheet of September 2009 [8].
- **Kodak in 2002, for the films then sold under these names** [4, pp. 4–5]. These are earlier films and are evidence only of the size of the thing:

| Film of 2002 | To 1 s | 10 s | 100 s |
|---|---|---|---|
| Portra 160NC, 160VC, 400NC, 400VC, 400UC | none | none | "NR" |
| Portra 800 | none | "NR" | "NR" |
| Royal Gold 100, 200, 400, 1000 | none | none | "NR" |
| Ektachrome E100S, E100SW | none | none | +1/3 stop with a CC075Y filter, at 120 s |
| Ektachrome E100VS | none | none | "NR" |
| Portra 100T (tungsten) | none to 5 s | +1/3 stop | +2/3 stop at 30 s, +1 stop at 60 s, +1 1/3 stops at 120 s |

  "NR" is not spelled out on the pages read; elsewhere in the same publication Kodak writes "Not recommended". So in 2002 Kodak's Portra 160 and 400 films needed nothing at 10 s, and the one colour negative film it gave long figures for needed a stop at a minute.
- **Measured tests of the films now sold:** none found. A thread describing a densitometer test of two other colour negative films would not open.
- **Tests by eye.** Skokovic [16] (t): Ektar 100 metered at 2 s looked best at 2 times; Portra 160 metered at 2 s at 3 times; Portra 800 metered at 8 s at 5 times; Portra 400 metered at 30 s apparently at 2 times, though the article's wording there is unclear. That is one frame at each of four times, at twilight when the light is changing, through ND filters, metered with a phone, judged by eye with no reference frame. It cannot separate reciprocity failure from the light falling, the filter's true strength or taste, and its 1 to 2.3 stops at 2 to 8 s sit badly with Kodak's "none to 1 s" now and "none at 10 s" in 2002.
- **What photographers use.** The tables in other tools give an exponent of 1.30 from 1 s for all of these, sourced as "community consensus", "estimated" or, wrongly, "Kodak Technical Pub" [17][18] (t). Two such tables disagree by a stop at a metered minute for Portra 400: 3 minutes in one, 1 minute 30 s in another [17][20] (t). One blog takes its figures from a graph on a photo-sharing site, which was not opened [22] (t).

### How far it can be trusted, and the honest answer

Not at all as a figure. The direction is certain: these films lose speed at long times like any other, Kodak says to test, and the meter's time is too short. The size is unknown: somewhere between nothing at 10 s (Kodak's older Portra films) and a stop or more (the tests by eye and the tools' tables).

An honest correction is not possible from what exists. "Uncorrected, and say so" is the right answer, and today the meter does only the first half: a metered 100 s on Portra 400 shows 100 s with no "R", which reads as "this film needs no correction". The screen should say that the meter has no figures, from the time the maker's statement ends (1 s, or 10 s for E100). A photographer who wants the tools' common guess can have it in a custom film: threshold 1 s, exponent 1.30.

For E100, the older E100S figure (+1/3 stop, filter included, at 120 s) and Kodak's rounding "to the nearest 1/3 stop" suggest the shortfall to 120 s is small. That is a suggestion from a different film and not a figure.

## 7. How much error matters

### What limits any figure for reciprocity failure

| Limit | What is known | Size |
|---|---|---|
| Batch to batch | Kodak: figures "do not apply directly to a particular box or roll of film"; "make test with film of the same emulsion number" [4, p. 7]. Fuji: "average emulsions ... a rough guide only" [11]. | Not stated by any maker. |
| Rounding in the source | Thirds, halves and whole stops (section 2). | Up to half the step: 1/6 to 1/2 stop. |
| The developer and the development | Kodak cuts Tri-X's development by up to 30%; Ilford warns of contrast. Bond found no cut needed on the films of 2003 [14]. | Not stated. |
| Which tone is held | Shadows fail more than highlights: Ilford, "different reciprocity failure within the image" [9]. Bond held the shadows, and at a metered 240 s found the highlights of HP5 Plus and T-Max 100 "elevated about 2/3 zone" [14, p. 23]. | Up to about 2/3 stop between shadow and highlight at 4 minutes, on two films. |
| Temperature | The effect depends strongly on the intensity; cold raises the speed of some films at very low light [3] (t). | Not found for any film now sold. |
| The colour of the light | Kodak's E100 figures apply "only when the films are exposed to daylight" [7]. | Not stated. |
| Timing by hand | A quarter of a second late on a 1 s exposure is +0.32 stop; on 2 s, +0.17; on 8 s, +0.04 (my sums). Bond: "The timing of the one-second exposure is critical." | A third of a stop at 1 s, nothing that matters past 8 s. |
| The reading itself | Ilford: at very low light "the accuracy of the light measurement" comes into play [9]. The meter's own low-light floor is a known risk in the spec. | Not measured. |

### What film forgives

- **Black-and-white negative.** Kodak, of Tri-X: "Because of these films' exposure latitude, you can underexpose by one stop and use normal processing times. Prints will show a slight loss in shadow detail." [5] And of long times: "With black-and-white films, the effect of this speed loss is partially offset by wide exposure latitude." [4, p. 1] No maker's figure for over-exposure was found; it costs printing time and grain before it costs the picture.
- **Colour negative.** Kodak, of Gold 200: "wide exposure latitude—from two stops underexposure to three stops overexposure" [7]. It is the only such figure found in a sheet for a built-in film.
- **Slide film.** No maker's statement of what it forgives was found. The makers' practice says it: Kodak rounds E100's data "to the nearest 1/3 stop" and Fuji gives slide corrections in thirds and halves of a stop. A third of a stop is the grain of the data, and it is also what the meter's leftover shows.

So for negative film an error of a third of a stop is lost in the film, and an error on the long side is cheap where one on the short side costs the shadows. For slide film a third of a stop is seen, and there is no safe side.

### So what the target should be

A target for the owner to accept or change:

1. **The meter's own sums add nothing.** At every time its source gives a figure, the corrected time is within 0.1 stop of that figure, and where the source says no correction is needed the meter gives none. Today this is missed by up to 0.40 stop and 1.34 stops.
2. **Negative film, inside the source's range:** within 1/3 stop of the best available figure. Where two readings of a source differ, the longer time.
3. **Slide film, inside the source's range:** within 1/6 stop of the best available figure, which is half of the third the sources are rounded to. Where two readings differ, the one the maker's words state.
4. **Outside the source's range, or with no source:** no promise, and the screen says so.

What this does not promise is how near the best available figure is to the film. On the evidence here that is about a third to half a stop for a film with a table made for it and checked (T-Max 100), up to a stop for the films with a maker's figure and one differing measurement (HP5 Plus, Delta 100), unknown for the 26 films with a maker's figure and no check, and possibly two stops for Tri-X.

## 8. How other tools do it

All of this is evidence of what photographers use.

| Tool | Model | Where it says its figures come from | Past the end of the maker's data |
|---|---|---|---|
| Ilford's own document [9] | metered ^ P above 1 s | The maker | Carries on; "some trial and error may be required" |
| F8t, a phone app's page of charts [17] (t) | A table for each film, and metered ^ p "for times between data points" | "Manufacturer data, community-tested values, and p-value formulas" | The formula, with no warning |
| FilmMeter, a phone app's guide [18] (t) | metered ^ P above a threshold, 1 s for all but one film | Each film labelled: "Ilford Official", "Kodak Technical Pub", "Estimated", "Community tested" | The formula, with no warning |
| photocalcs.uk, a web calculator [19] (t) | metered ^ p above a threshold the user can change | "published reciprocity data"; colour films "approximate" | The formula; "bracket for critical colour work" |
| Zone Light Meter, an app's blog [20] (t) | The maker's rows, or "typical value" | Makers' sheets; the page says it was drafted with AI and that "Nobody here has hands-on tested every item" | Nothing shown past 60 s |
| Reciprocity Timer, a phone app [21] (t) | Not published; a custom film's curve is worked out "from as few as 5 or 6 data points" | Not published; HP5 Plus updated "as per new Ilford spec" | Not known |
| Gainer's formula [15] (t) | metered + a × metered ^ 1.62 | A fit to Bond's measured times | Not said |

Nearly all use the same model as this meter with a threshold of 1 s. None that could be read marks a time past the end of its data. Three things in their tables are wrong against the makers' sheets, which is a reason not to take any figure from them: FilmMeter gives 1.30 to Portra, Ektar, Gold and E100 and credits Kodak, which publishes no such figure; F8t gives Acros II "metered^1.02" above 120 s where Fuji gives +1/2 stop, and prints Fomapan 100 at 100 s as 13 minutes 20 s where Foma's 16× is 26 minutes 40 s; and F8t's and photocalcs.uk's Tri-X exponent of 1.54 is the power that meets Kodak's 100 s row and no other (my sum: 100^1.54 = 1202), so with a threshold of 1 s it gives 34.7 s at 10 s where Kodak prints 50 s, and 1 s at 1 s where Kodak prints 2 s.

### The same film and the same metered time

Corrected times. "f" marks a figure I worked from the tool's stated exponent and threshold because its page does not print that row (my sums). Bond's figures at 10 s and 100 s are from his chart of thirds of a stop, which he says "were calculated, but are as accurate as the boldface times".

| Film | Metered | This meter | The maker | Bond, measured [14] | F8t [17] | FilmMeter [18] | photocalcs.uk [19] |
|---|---|---|---|---|---|---|---|
| HP5+ | 1 s | 1 s | 1 s | 1 s | 1 s | 1 s f | 1 s f |
| | 10 s | 20.4 s | 20.4 s | 14 s | 20 s | 20.4 s f | 20.4 s f |
| | 100 s | 6.9 min | 6.9 min (formula) | 4.5 min | 6 min 57 s | 6.9 min f | 6.9 min f |
| | 1000 s | 2.4 h | 2.4 h (formula; graph ends at 50 s) | none | 2.4 h f | 2.4 h f | 2.4 h f |
| Tri-X 400 | 1 s | 2.0 s | 2 s | 1.3 s (sheet film) | 2 s | not listed | 1 s f |
| | 10 s | 49.5 s | 50 s | 17 s | 50 s | | 34.7 s f |
| | 100 s | 20.2 min | 20 min | 5.2 min | 20 min | | 20 min f |
| | 1000 s | 8.2 h | none | none (18 min at 240 s) | 11.6 h f | | 11.6 h f |
| T-Max 100 | 1 s | 1.2 s | +1/3 stop | 1 s | 1.3 s | not listed | 1 s f |
| | 10 s | 15.4 s | 15 s | 13 s | 14 s | | 14.1 s f |
| | 100 s | 3.2 min | 3.3 min | 3.5 min | 3 min 20 s | | 3.3 min f |
| | 1000 s | 41 min | none | none (12.8 min at 240 s) | 47 min f | | 47 min f |
| Fomapan 100 | 1 s | 2.4 s | 2 s | none | 2 s | not listed | not listed |
| | 10 s | 67 s | 80 s | | 1 min 20 s | | |
| | 100 s | 32 min | 26.7 min | | 13 min 20 s | | |
| | 1000 s | 15 h | none | | 35 h f | | |
| Acros II | 1 s, 10 s | no change | no change | none | no change | not listed | not listed |
| | 100 s | 1.9 min | no change | | no change | | |
| | 1000 s | 28 min | +1/2 stop, 23.6 min | | 19.1 min f | | |
| Portra 400 | 1 s | 1 s | no change | none | 1.5 s | 1 s f | "approximate"; no figure printed |
| | 10 s | 10 s | "make tests" | | 18 s | 20 s f | |
| | 100 s | 100 s | "make tests" | | not listed (7 min at 2 min) | 6.6 min f | |
| | 1000 s | 16.7 min | "make tests" | | 2.2 h f | 2.2 h f | |
| Velvia 50 | 1 s | 1 s | no change | none | 1 s | 1 s f | not listed |
| | 10 s | 14.9 s | +1/2 stop at 8 s, +2/3 at 16 s, with a filter | | 12 s at 8 s, 28 s at 16 s | 20 s f | |
| | 100 s | 4.1 min | "not recommended" from 64 s | | 4 min 50 s at 2 min | 6.6 min f | |
| | 1000 s | 69 min | "not recommended" | | 1.5 h f | 2.2 h f | |

Where a maker publishes, this meter is as near the maker as any tool read and nearer than most. Where the makers stop, the tools go on without saying so, exactly as this meter does.

## 9. Every built-in film

Grades, in plain words:

- **Good:** the meter follows a figure its maker made for this film within 0.1 stop, and a measured test agrees within half a stop.
- **Fair:** the meter is within a third of a stop of the maker everywhere the maker speaks. Either nothing independent confirms the maker, or a measured test differs by under a stop on the long side.
- **Poor:** the meter is more than a third of a stop from the maker somewhere the maker speaks, or a measured test puts the maker's figure more than a stop out, or the reading of the maker's table is in doubt by more than half a stop.
- **None:** there is no figure.

"Range" is the metered time the source covers. "Meter's error" is the worst at the maker's corrected rows, then at the maker's last uncorrected time. Every grade is for times inside the range; past it no film has a grade.

| Film | Source and its kind | Range | Meter's error against it | Independent evidence | Trust |
|---|---|---|---|---|---|
| Acros II | Fuji; one step in stops | 120 to 1000 s | 0.25; +0.25 just under 120 s | None measured. The step is the first Acros's of 2001 [12]. | Fair. One figure for a film with little failure, a quarter of a stop off at each end. |
| CHS 100 II | Adox; table of 4 times | 2 to 15 s | 0.04; +0.28 at 1 s | None | Fair. Close to the maker, but the table ends at 15 s. |
| Delta 100 | Ilford; exponent 1.26 | Over 1 s; graph to 50 s | 0 | Bond: 0.3 to 0.9 stop less [14] | Fair. The maker's own formula; a measured test says it is long. |
| Delta 400 | Ilford; exponent 1.41 | Over 1 s; graph to 50 s | 0 | None | Fair. The maker's own formula, unchecked. |
| Delta 3200 | Ilford; exponent 1.33 | Over 1 s; graph to 50 s | 0 | None | Fair. The maker's own formula, unchecked. |
| E100 | Kodak; no figure | None past 10 s | No correction given | None. E100S of 2002: +1/3 stop with a filter at 120 s [4]. | None. Too short past 10 s by an unknown and probably small amount; a filter is asked at 120 s. |
| Ektar 100 | Kodak; no figure | None past 1 s | No correction given | None measured. By eye: 2 times at 2 s [16]. | None. Too short past 1 s by an unknown amount. |
| Fomapan 100 | Foma; 3 points, "approximate" | 1 to 100 s | 0.25; +0.80 at 1/2 s | None | Poor. Corrects by most of a stop where Foma says none. |
| Fomapan 200 | Foma; 3 points, "approximate" | 1 to 100 s | 0.15; +1.34 at 1/2 s | None | Poor. Corrects by over a stop where Foma says none, from 1/15 s. |
| Fomapan 400 | Foma; 3 points, "approximate" | 1 to 100 s | 0.40; +0.62 at 1/2 s | None | Poor. The loosest fit, and Foma's own two rows are 0.42 stop apart at 1 s. |
| FP4+ | Ilford; exponent 1.26 | Over 1 s; graph to 50 s | 0 | None | Fair. The maker's own formula, unchecked. |
| Gold 200 | Kodak; no figure | None past 1 s | No correction given | None | None. Too short past 1 s by an unknown amount; the film forgives two stops under [7]. |
| HP5+ | Ilford; exponent 1.31 | Over 1 s; graph to 50 s | 0 | Bond: 0.2 to 0.7 stop less [14] | Fair. The maker's own formula; a measured test says it is a little long. |
| Kentmere100 | Harman; exponent 1.26 | Over 1 s; graph to 50 s | 0 | None | Fair. The maker's own formula, unchecked. |
| Kentmere200 | Harman; exponent 1.26, data sheet only | Over 1 s; graph to 50 s | 0 | None | Fair. The maker's own formula, unchecked. |
| Kentmere400 | Harman; exponent 1.30 | Over 1 s; graph to 50 s | 0 | None | Fair. The maker's own formula, unchecked. |
| Ortho+ | Ilford; exponent 1.25 | Over 1 s; graph to 50 s | 0 | None | Fair. The maker's own formula, unchecked. |
| Pan F+ | Ilford; exponent 1.33 | Over 1 s; graph to 50 s | 0 | None | Fair. The maker's own formula, unchecked. |
| Pancro 400 | Bergger; 3 rows in stops | 1 to 60 s | 0.17; +0.33 just under 1 s | None | Poor. A step the curve cannot follow, and stops that read two ways, 0.68 stop apart at the last row. |
| Phoenix II | Harman; exponent 1.31, data sheet only | Over 1 s; graph to 50 s | 0 | None | Fair. The maker's own formula; a colour film, and the sheet says nothing of colour at long times. |
| Portra 160 | Kodak; no figure | None past 1 s | No correction given | None measured. By eye: 3 times at 2 s [16]. | None. Too short past 1 s by an unknown amount. |
| Portra 400 | Kodak; no figure | None past 1 s | No correction given | None measured. By eye: 2 times at 30 s [16]. | None. Too short past 1 s by an unknown amount. |
| Portra 800 | Kodak; no figure | None past 1 s | No correction given | None measured. By eye: 5 times at 8 s [16]. | None. Too short past 1 s by an unknown amount. |
| Provia 100F | Fuji; one row in stops, with a filter | 128 s to 4 min | 0.00; 0.00 at 128 s | None | Fair. One figure; 8 minutes "not recommended"; 0.12 stop short if the stops are a lens opening. |
| Retro 80S | Rollei; table of 6 times, two of them ranges | 1 to 30 s | 0.05; 0.00 at 1/2 s | None | Fair. Close to the maker; the table ends at 30 s and says nothing of how it was made. |
| Retropan320 | Foma; Fomapan 400's 3 points | 1 to 100 s | 0.40; +0.62 at 1/2 s | None | Poor. As Fomapan 400, and the table is another film's. |
| RPX 25 | Rollei; table of 4 times | 2 to 50 s | 0.11; +0.21 at 1 s | None | Fair. Within a quarter of a stop of the maker. |
| RPX 100 | Rollei; table of 5 times | 2 to 30 s | 0.25; 0.00 at 1 s | None | Fair. A quarter of a stop off at three rows. |
| RPX 400 | Rollei; table of 5 times | 1 to 20 s | 0.27; +0.50 at 1/2 s | None | Poor. Half a stop added where Rollei says none; the table ends at 20 s. |
| SFX 200 | Ilford; exponent 1.43, one document only | Over 1 s; no graph | 0 | None | Fair. The maker's formula, in one document and with no graph. |
| Superpan200 | Rollei; Retro 80S's table | 1 to 30 s | 0.05; 0.00 at 1/2 s | None | Fair. Close to the maker; the same table as another film. |
| T-Max 100 | Kodak; table, 3 rows | 1 to 100 s | 0.04; 0.00 at 1/10 s | Bond: within 0.4 stop to 100 s; the meter 0.6 stop short at 240 s [14] | Good to 100 s. The only film with a maker's table and a measurement that agree. |
| T-Max 400 | Kodak; table, 2 rows, one of them a time | 10 to 100 s | 0.00; 0.00 at 1 s | Bond, on the film of 2003: 0.7 stop less at 100 s [14] | Fair. Two rows; revised since the only measurement. |
| Tri-X 320 | Kodak; its average table for most black-and-white films | 1 to 100 s | 0.02; 0.00 at 1/10 s | Bond, sheet film: 0.6 to 2.0 stops less, and no cut in development needed [14] | Poor. Follows Kodak exactly, and Kodak's figure is not this film's. |
| Tri-X 400 | Kodak; the same table | 1 to 100 s | 0.02; 0.00 at 1/10 s | None for the roll film; Bond's sheet film as above | Poor. The same table, and no measurement of this film at all. |
| Velvia 50 | Fuji; 4 rows in stops, with a filter | 4 to 32 s | 0.06; 0.00 at 1 s | None | Fair. Close to the rows as the tool reads them; 0.28 stop short at the last if the stops are a lens opening; 64 s "not recommended". |
| Velvia 100 | Fuji; 3 rows in stops, with a filter | 2 to 8 min | 0.00; +0.17 at 1 min | None | Fair. Close to the maker; up to 0.11 stop short if the stops are a lens opening. |
| XP2 Super | Ilford; exponent 1.31 | Over 1 s; graph to 50 s | 0 | None | Fair. The maker's own formula, unchecked. |

One Good, twenty-three Fair, eight Poor, six None. With the table of section 10 the five Fomapan and Rollei films marked Poor for the fit alone become Fair, and Pancro 400 becomes Fair once Bergger's stops are settled. Tri-X stays Poor until it is tested, whatever the model.

## 10. Recommendations

### The model

**Reopen ADR 0001, and hold a built-in film's figures as its maker publishes them.** The evidence for it is section 4: no curve with two or three numbers follows every maker, the makers' steps defeat all of them, and the table needs no fitting and leaves no error at any published point. The new decision would read:

> A film's reciprocity correction is a short list of points, each a metered time and its corrected time, and an exponent for times past the last point. Between points the corrected time follows a straight line in log time. At or below the first point nothing is corrected. A built-in film's points are its maker's figures as published, starting at the longest time the maker says needs no correction; a film whose maker publishes an exponent has that one point and the maker's exponent. A custom film is one point, its threshold, and its exponent, entered with the knob as before. Each built-in film also records where its maker's figures end.

Error this leaves, against the makers: none at any published point and none where a maker says no correction is needed, for all 32 films with figures. Against the film: whatever the maker's figure is out by, which this research can put a number on for five films only (section 3).

What stays as it is: the 13 exponent films, to the digit; custom films and how they are entered; the list of films and their names.

Three smaller decisions go with it:

- **Past the last point, carry on at the slope of the last stretch, and mark it** (below). It is a guess, and section 5 says how wide the guesses are.
- **Read a maker's stops as the maker states them.** For Fuji that is a lens opening: the point is (time ÷ 2^stops → time). The same for Kodak's three "Change aperture" rows. Bergger does not say, and should be asked.
- **Hold a maker's step as a step.** Acros II and Pancro 400 jump at their thresholds. A ramp put there, as today, is the meter's invention.

### Tri-X

Kodak's table for Tri-X is its old average for most of its films, and the one measurement found is 1.5 to 2 stops below it. The glossary says a built-in film's correction is "taken from its maker's published figures", and the maker's figure is still what Kodak prints. So: keep Kodak's table, say in the spec and beside the film in `lib/films/films.cpp` that it is doubtful and why, and make Tri-X the first film put through the test below. If the test agrees with Bond, the owner then has grounds to prefer a measured figure to a maker's for the first time, which is a decision of its own (question 2).

### What the meter shows

- **A second mark for a time the meter cannot stand behind.** Shown in place of the plain "R" when either of these is true: the metered time is past the end of the film's figures; or the film has no figures and the metered time is past the maker's no-correction limit (1 s, or 10 s for E100). Today the first shows a plain "R" and the second shows nothing, and nothing is the more misleading of the two. What the mark looks like and what it is called are the owner's (question 4).
- **No mark for what the maker asks that the meter cannot give.** A filter, a cut in development and a "not recommended" are facts about a film and belong where the films are listed for the user, not on a screen with room for one letter. Fuji's "not recommended" times fall past the end of Fuji's figures anyway, so the second mark covers them.
- **Nothing at all where the maker says no correction is needed.** This follows from the model and is the change a photographer will notice first: Fomapan at 1/4 s stops showing "R".

### The target

As in section 7: the meter's own sums within 0.1 stop of the source and silent where the source says none; negative film within 1/3 stop of the best available figure and long where in doubt; slide film within 1/6 stop; no promise past the source, and a mark there.

### A test on film

Any photographer, no densitometer. It compares a long exposure with a short one of the same thing, which is Bond's method [14] with the step tablet taken out.

1. **A target that does not change.** A plain grey or white card filling the frame, out of focus, lit by a lamp indoors. Not daylight: it moves during a long exposure.
2. **A reference frame.** Meter the card, set the **compensation** to −2 stops so that the card lands in the shadows, where reciprocity failure shows first, and choose an aperture that makes the time between 1/30 and 1/8 s. Shoot it.
3. **Long frames.** Stop down, and add ND filters, until the metered time is the one to be tested: say 8 s, 1 minute, 8 minutes. Shoot the meter's corrected time, then the same frame at 2/3 and 1/3 stop less and 1/3 and 2/3 stop more. Time by a watch, and open and close on its ticks.
4. **Check the ND filter first**, at a short time: one frame without it and one with it at the meter's compensated setting, both under a second. If they differ, the filter is not what it says, and the difference comes off every result.
5. **Develop all of it together**, as usual.
6. **Read it.** On a light table, with a card mask so that only two patches show, find the long frame that matches the reference. Its place in the bracket is the meter's error at that metered time, in thirds of a stop. A scanner with its exposure locked, reading the average of each frame, does the same with numbers.

One roll of 120 at twelve frames is a reference, a filter check and two metered times. Half a stop of error is plain by eye; a third is at the edge of it.

A builder with a densitometer can do Bond's test whole: a step tablet in contact with the film, the shadow density held to 0.01, and the corrected time found by interpolating between steps, which gives a figure to about a tenth of a stop and needs no bracket. It would also be worth trying whether the meter's own sensor, laid over a negative on an even light, reads density well enough to do this; that is an idea and has not been tried.

### What would have to change

- **`docs/adr/`:** a new ADR that supersedes 0001, with the decision above and the alternatives of section 4.
- **`GLOSSARY.md`:** "Reciprocity correction" says each film defines it "as a threshold ... and an exponent"; that becomes true of custom films only. A name for the second mark.
- **`lib/films/films.h` and `films.cpp`:** a film's correction as points and a final exponent; where its maker's figures end; whether it has figures at all, and the maker's no-correction limit where it has none. The table of 38 rewritten from the makers' rows. A stored film is its name ([ADR 0005](../adr/0005-a-stored-film-is-its-name.md)), so nothing stored on a meter changes.
- **`lib/exposure/exposure.cpp`:** `correct()` walks the points; its inverse does the same and chooses an end at a step; `Exposure` says when a time is past the film's figures or the film has none.
- **`lib/meter/screen.cpp`, the display and the simulator's words for a screen reader:** the second mark.
- **`tools/fit_films.py`:** it stops fitting. It keeps the makers' rows as the one place they are typed, writes or checks the table in `films.cpp`, and fails unless the meter's curve passes through every row and adds nothing at each maker's last uncorrected time. `plus()` reads Fuji's and Kodak's stops as lens openings. The made-up rows for Acros II go.
- **`test/test_films/test_main.cpp`:** every maker's row asserted at the tolerance now kept for Ilford (0.02 stop); the last uncorrected time asserted for every film, which Fomapan 100 and Fomapan 200 lack today; the tolerances of 0.64 and 0.52 stop at 1/2 s removed; a test of each mark; a test of the inverse across a step.
- **`docs/spec-v1.md`:** "Film and reciprocity" (the model, and the notes on how closely each maker is followed, most of which become "exactly"); the screen's two marks; "Known risks, Long times", which can then say that the screen marks them; a note on Tri-X.
- **`docs/research/film-reciprocity.md`:** its "Fits" section goes or shrinks to the films' points; its note on Kodak's two columns; Acros II's line.
- **The user's documents:** a list of what each maker asks beside the time (section 2).

### What the research shows to be wrong in what is already written

- **`docs/research/film-reciprocity.md`, line 613, and `tools/fit_films.py`, line 49:** Acros II is given a worst error of 0.00. That is against two rows the tool makes up (+1/4 stop at 120 s, +3/4 at 1000 s). Against Fuji's own +1/2 stop the meter is 0.25 stop out at both ends. The comment in `lib/films/films.cpp` and the spec have it right.
- **`tools/fit_films.py`, lines 34 to 36:** `plus()` reads a maker's stops as a longer time at the same metered time. Fuji's footnote says a lens opening. Section 4 gives the difference: up to 0.28 stop for Velvia 50 and 0.33 for Acros II.
- **`lib/films/films.cpp`, line 17:** "Kodak publishes a table for each black-and-white film". For Tri-X it publishes its average table for most of them [4].
- **`docs/research/film-reciprocity.md`, line 654:** Kodak's stops and time columns "do not always match" is listed as a doubt. Kodak says why they differ: a longer time brings "more speed loss" than a wider lens [4].
- **`test/test_films/test_main.cpp`, lines 207 to 216:** nothing asserts what Fomapan 100 or Fomapan 200 do at Foma's 1/2 s, where they are furthest from their maker. Line 222 allows Fomapan 400 0.64 stop there and line 263 allows RPX 400 0.52.
- **`docs/spec-v1.md`, line 64:** "A small 'R' beside it says that reciprocity correction has lengthened it." True, and the screen has no way to say that a time should have been lengthened and was not.

## 11. Questions for the owner

1. **The model.** Is the table for built-in films, with custom films as they are, accepted, and ADR 0001 superseded?
2. **Maker against measurement.** Where a careful measured test and a maker disagree, as for Tri-X, does the meter follow the maker always, or the better evidence? "Taken from its maker's published figures" is in the glossary's definition of a built-in film.
3. **The target.** Are 0.1 stop for the meter's own sums, 1/3 stop for negative film and 1/6 stop for slide film the right figures?
4. **The second mark.** What it looks like on a screen 128 dots wide, and its name. And whether, past the end of a film's figures, the meter should show a marked time at all, or no time.
5. **The six uncorrected films.** Stay uncorrected with the mark, as recommended? Or take the tools' common guess (exponent 1.30 from 1 s), labelled as a guess?
6. **Which side to err on.** For negative film, should a doubtful reading be resolved to the longer time, as recommended?
7. **Asking the makers.** Kodak about Tri-X's table, Bergger about what its stops mean, Fuji about whether Acros II was measured, Ilford about the range its exponents were worked out over. Is the owner willing to write to them, since this research may not?
8. **The test on film.** Which films first? Tri-X is where it would change most; Fomapan and HP5 Plus are what a pinhole photographer is most likely to load.

## Not checked

- **No film was exposed.** Every statement about a film is from a document.
- **The makers' sheets were not all read again.** The figures are those in `docs/research/film-reciprocity.md`, at the level of checking that file states. Opened again here, as text: Kodak F-4017, E-4050, E-4046, E-7022 and E-4000, Fuji's Velvia 50 sheet and Ilford's document.
- **Only one measured test was found.** Searches for a densitometer test of any Foma, Rollei, Adox, Bergger or Fuji film, or of any colour film now sold, found forum threads and tests by eye. That none was found is not proof that none exists.
- **Bond's article** was read from a copy on a photographer's own site [14], not from the magazine. Its developer and its densitometer are not stated in it. The article it says followed in the next issue was not found. Whether his "Tri-X" was Tri-X 320 is my reading from the film being in sheets.
- **Whether the films of 2003 are the films of today** is not known for any of Bond's five. For T-Max 400 Kodak's table has changed since.
- **Kodak E-31** was read from a copy on a retailer's site [4], and the E100G sheet from a museum's [8]; neither is on Kodak's site now. "NR" is not defined on the pages read.
- **The first Acros sheet** [12] was read from a third party's copy, as text only.
- **Ilford's first per-film document (2017)** returns nothing and the web archive could not be reached, so whether its exponents differed from today's is unknown, and so is how any of them was worked out.
- **Kron's paper of 1913** was not read; it is reported through Halm [2]. Webb's paper [3] is known by its abstract through a tool. Later standard texts on the photographic process were not opened.
- **Kodak's graph for Tri-X** was read by eye from a picture of the page.
- **Three forum threads** (on Ilford's exponents, on Acros and on a densitometer test of colour negative film) refused to open, and one more (on Portra) likewise. Nothing from them is used.
- **Other tools:** every page marked (t) was read through a tool, and its figures were not checked against the page by eye. No app was installed or run. Reciprocity Timer and other closed apps publish no figures.
- **The alternatives of section 4** were found by a random search, good to about 0.01 stop, and not by a method that proves the best.
- **No maker was asked anything.**

## Sources

(t) marks a page read through a tool that fetches a page and answers questions about it.

1. K. Schwarzschild, "On the Deviations from the Law of Reciprocity for Bromide of Silver Gelatine", The Astrophysical Journal 11 (1900), pp. 89–91: https://articles.adsabs.harvard.edu/pdf/1900ApJ....11...89S. All three pages as pictures.
2. J. Halm, "On the Determination of Fundamental Photographic Magnitudes", Monthly Notices of the Royal Astronomical Society 75 (1915), pp. 150–177: https://articles.adsabs.harvard.edu/pdf/1915MNRAS..75..150H. Pages 150 to 152, text recognised from the scan. Reports E. Kron, "Über das Schwärzungsgesetz photographischer Platten", Publikationen des Astrophysikalischen Observatoriums zu Potsdam, no. 67 (1913), which was not read.
3. J. H. Webb, "The Effect of Temperature upon Reciprocity Law Failure in Photographic Exposure", Journal of the Optical Society of America 25 (1935), p. 4: https://opg.optica.org/josa/abstract.cfm?uri=josa-25-1-4 (t, the abstract only)
4. Eastman Kodak, "Reciprocity and Special Filter Data for KODAK Films", publication E-31, July 2002, 8 pages, a copy on a retailer's site: https://cyberphoto.se/storage/C0254BB2DFD47BB7DDA9286256ACEF3E997E98C198A401C96283EB306112A972/b21c65bff8d846ad9d061cd1bcbf6adb/pdf/media/c160c5da59fe4ecea361a56f50c24052/Kodak_Reciprocity.pdf. Extracted text; pages 2 to 5 as pictures.
5. Kodak Alaris, "KODAK PROFESSIONAL TRI-X 320 and 400 Films", F-4017, October 2021: https://kodakprofessional.com/sites/default/files/wysiwyg/film/f4017_trix_320400.pdf. Extracted text here; its table as a picture in `docs/research/film-reciprocity.md`.
6. Kodak Alaris, T-Max 100 (F-4016) and T-Max 400 (F-4043) sheets: addresses and how they were read are in `docs/research/film-reciprocity.md`. Not opened again.
7. Kodak Alaris, colour sheets: Portra 400, E-4050, January 2025: https://kodakprofessional.com/sites/default/files/2025-07/e4050.pdf; Ektar 100, E-4046: https://kodakprofessional.com/sites/default/files/2025-07/e4046.pdf; Gold 200, E-7022, June 2023: https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/E7022%20Gold%20tech%20sheet.pdf; Ektachrome E100, E-4000, August 2018: https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/e4000_ektachrome_100.pdf. Extracted text. Portra 160 and Portra 800 as in `docs/research/film-reciprocity.md`.
8. Eastman Kodak, "KODAK PROFESSIONAL EKTACHROME Films E100G and E100GX", E-4024, September 2009, a copy on a museum's site: https://www.tate.org.uk/documents/600/page_8_2_data_sheet_ektachrome_e100g_e100gx_0.pdf. Extracted text.
9. HARMAN technology, "Film Reciprocity Failure Compensation", December 2023: https://www.ilfordphoto.com/amfile/file/download/file/1964/product/695/. Extracted text here. The data sheets of the Ilford, Kentmere and Harman films are in `docs/research/film-reciprocity.md`.
10. Foma, data sheets and catalogue: in `docs/research/film-reciprocity.md`. Not opened again.
11. Fujifilm, "FUJICHROME Velvia 50 Professional [RVP50]", AF3-0221E2: https://asset.fujifilm.com/www/us/files/2020-03/742f83fe2440fce58fbcc08f7370a7e6/AF3-0221E2Velvia50PIB.pdf. Extracted text here. Velvia 100, Provia 100F and Acros II as in `docs/research/film-reciprocity.md`.
12. Fujifilm, "NEOPAN 100 ACROS" (120), AF3-083E, file made 7 February 2001, a third party's copy: https://juneleung.github.io/filmdoc/fuji/Acros-120_AF3-083E.pdf. Extracted text.
13. Rollei, Adox and Bergger data sheets: in `docs/research/film-reciprocity.md`. Not opened again.
14. Howard Bond, "Black-and-White Reciprocity Departure Revisited", Photo Techniques, July/August 2003, pp. 20–23, a copy on a photographer's site: https://www.willwilson.com/articles/0403Bond_Reciprocity2.pdf. All four pages as pictures.
15. Patrick Gainer, "Film Reciprocity: LIRF is easier than you think", Unblinking Eye: https://unblinkingeye.com/Articles/LIRF/lirf.html (t)
16. Toni Skokovic, "Long exposure film tests part three", Emulsive: https://emulsive.org/articles/long-exposure-film-tests-part-three-kodak-professional-ektar-100-portra-160-portra-400-portra-800-and-fujifilm-pro-400h-by-toni-skokovic (t)
17. F8t, "Film Reciprocity Failure Charts": https://f8t.app/reciprocity.html (t, fetched twice)
18. FilmMeter, "Reciprocity Failure Guide": https://vurtnec.github.io/filmmeter-website/guides/reciprocity (t)
19. photocalcs.uk, "Reciprocity Calculator": https://photocalcs.uk/exposure/reciprocity-calculator/ (t)
20. Zone Light Meter, "Reciprocity Failure, Stock by Stock": https://zonelightmeter.com/blog/reciprocity-failure/ (t)
21. Reciprocity Timer, the App Store's page: https://apps.apple.com/gb/app/reciprocity-timer/id459691262 (t)
22. The 35mm Project, "Portra 400 Reciprocity Failure", 17 September 2019: https://the35mmproject.co.uk/2019/09/17/portra-400-reciprocity-failure/ (t)
23. In this repo: `docs/adr/0001-reciprocity-as-threshold-and-exponent.md`, `docs/spec-v1.md`, `docs/research/film-reciprocity.md`, `docs/research/more-films.md`, `lib/films/films.cpp`, `lib/exposure/exposure.cpp`, `lib/exposure/scales.cpp`, `lib/meter/screen.cpp`, `tools/fit_films.py` (run on the day), `test/test_films/test_main.cpp`, `GLOSSARY.md`.
