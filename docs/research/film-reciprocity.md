# Film reciprocity data: makers' published figures

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Collected 2026-12-15; eight more films were added on 2026-12-16, and seventeen more later the same day. On 2026-12-17 the fits that had been made from the makers' tables gave way to the tables themselves ([#41](https://github.com/laoist/lightmeat/issues/41)). This file records, for thirty-eight films, the box speed and the reciprocity-failure data that each maker publishes in its own technical documents. Nothing in the makers' sections is fitted, interpolated or estimated: formulas and tables are transcribed as published. How the meter holds each film's figures, and how a maker's rows were read wherever that was a choice, is in one section, [Points](#points). `tools/films.py` has the same rows and fails unless the meter's tables are made of them.

How the figures were checked: every PDF was downloaded from the maker's site on 2026-12-15 (on 2026-12-16 for the films added then) and the reciprocity passage was read from a rendered image of the page, unless a section says "text extraction only". For the seventeen films added last, the box speed was read from the rendered page as well. No figure in this file comes from a secondary source.

Notation: "metered" is the time the meter indicates; "adjusted" is the time the maker says to give instead. Stops are written as the maker writes them.

---

## Ilford

Ilford publishes one reciprocity document covering all its films, and repeats each film's exponent in that film's own data sheet, except SFX 200's.

**Common source: "Film Reciprocity Failure Compensation"**, HARMAN technology Limited, Technical Information, footer date **Dec 2023** (PDF metadata: created 30 May 2024), 1 page.
<https://www.ilfordphoto.com/amfile/file/download/file/1964/product/695/>

Formula as published: `Tc = Tm^P` (printed as "Tc = Tm" with P as a superscript), "Where Tm is the metered (indicated) time and Tc is the corrected time. P is a factor calculated following a range of exposure times".

No-correction statement: "Exposure times of one second or less will not require any compensation."

Worked example in the document: "using HP5+ at a metered time of 10 seconds gives us: Tc = 10 exp 1.31 = 20.4 seconds. Round this result off to give an exposure of 20 seconds."

Full table, "FACTORS FOR ILFORD FILMS", as published:

| Film | Factor (P) |
|---|---|
| SFX | 1.43 |
| Pan F+ | 1.33 |
| D100 | 1.26 |
| D400 | 1.41 |
| D3200 | 1.33 |
| FP4+ | 1.26 |
| HP5+ | 1.31 |
| XP2 | 1.31 |
| Ortho+ | 1.25 |
| K100 | 1.26 |
| K400 | 1.30 |

Other wording that matters: "For very long exposures at very low light levels then some other variables come in to play such as the accuracy of the light measurement. This means that some trial and error may be required." And on contrast: "pulling the development may be required (reducing development time) but will depend on the range of light levels in the image." No development figure is given.

The per-film data sheets, except SFX 200's, all carry a "MAKING LONG EXPOSURES" section with the same sentence pattern, a graph (metered 0 to 50 s on the x axis, adjusted 0 to 200 s on the y axis) and the line "The graph is based on the formulae Ta = Tm^p" with "Ta = Adjusted Time, Tm = Metered Time" (Delta 100, Pan F Plus and Ortho Plus say "Measured Time").

### Ilford HP5 Plus

- **Box speed:** ISO 400/27° ("ISO 400/27º, BLACK AND WHITE PROFESSIONAL FILM").
- **Exponent:** P = **1.31** (reciprocity document and data sheet agree).
- **No-correction range:** data sheet: "For exposures between ½ and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than ½ second are given, HP5 Plus, along with other films, needs to be given more exposure than indicated by a meter." Reciprocity document: one second or less.
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.31".
- **Sources:** reciprocity document above; "HP5 PLUS Technical Information", footer Nov 2018, 6 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1903/product/691/>
- **Note:** threshold differs between the two documents (½ s vs 1 s); see Gaps and doubts.

### Ilford FP4 Plus

- **Box speed:** ISO 125/22° ("FP4 Plus has a speed rating of ISO 125/22º to daylight").
- **Exponent:** P = **1.26** (both documents agree).
- **No-correction range:** data sheet: "For exposures between ½ and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than ½ second are given, FP4 Plus ... needs to be given more exposure than indicated by a meter." Reciprocity document: one second or less.
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.26".
- **Sources:** reciprocity document above; "FP4 PLUS Technical Information", footer Nov 2018 (PDF metadata: created 16 Sep 2019), 6 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1919/product/686/>
- **Note:** same threshold difference as HP5 Plus.

### Ilford Delta 100 Professional

- **Box speed:** ISO 100/21° ("Delta 100 Professional has a speed rating of ISO 100/21º to daylight").
- **Exponent:** P = **1.26** (listed as "D100" in the reciprocity document; both documents agree).
- **No-correction range:** data sheet: "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than 1 second are given, Delta 100 Professional ... needs to be given more exposure than indicated by a meter." Reciprocity document: one second or less. These agree.
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.26".
- **Sources:** reciprocity document above; "DELTA 100 PROFESSIONAL Technical Information", footer Apr 2023, 7 pages, <https://www.ilfordphoto.com/amfile/file/download/file/3/product/679/>
- **Note:** none; this is the only Ilford sheet of the five read on 2026-12-15 whose threshold matches the reciprocity document.

### Ilford Delta 400 Professional

- **Box speed:** ISO 400/27° ("DELTA 400 Professional has a speed rating of ISO 400/27° to daylight").
- **Exponent:** P = **1.41** (listed as "D400"; both documents agree).
- **No-correction range:** data sheet: "For exposures between ½ and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than ½ second are given, DELTA 400 Professional ... needs to be given more exposure than indicated by a meter." Reciprocity document: one second or less.
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.41".
- **Sources:** reciprocity document above; "DELTA 400 PROFESSIONAL Technical Information", footer Nov 2018, 7 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1915/product/684/>
- **Note:** same threshold difference as HP5 Plus.

### Ilford Pan F Plus

- **Box speed:** ISO 50/18° ("PAN F Plus has a speed rating of ISO 50/18° (50ASA, 18DIN, EI 50/18°) to daylight").
- **Exponent:** P = **1.33** (both documents agree).
- **No-correction range:** data sheet: "For exposures between ½ and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than ½ second are given, PAN F Plus ... needs to be given more exposure than indicated by a meter." Reciprocity document: one second or less.
- **Data sheet formula:** "The graph is based on the formula Ta = Tm^1.33".
- **Sources:** reciprocity document above; "PANF PLUS - Technical Information", footer code "B26" (link on the product page is labelled "PANF+ technical data sheet 2026"; PDF metadata: created 5 May 2026), 6 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1905/product/699/>
- **Note:** same threshold difference as HP5 Plus. This is the most recently revised Ilford sheet and it still says ½ second.

### Ilford Delta 3200 Professional

- **Box speed:** 3200. This is the meter setting Ilford recommends and the number in the film's name, not the ISO Ilford measures, which is 1000. The sheet's headline is "EI 3200/36º, HIGH SPEED, BLACK AND WHITE PROFESSIONAL FILM FOR SUPERB PRINT QUALITY". "The recommended meter setting for DELTA 3200 Professional is EI 3200/36, but good image quality can also be obtained at meter settings from EI 400/27 to EI 6400/39." "DELTA 3200 Professional has an ISO speed rating of 1000/31° (1000ASA, 31 DIN) to daylight." "It should be noted that exposure index (EI) range recommended for DELTA 3200 Professional is based on a practical evaluation of film speed and is not based on foot speed, as is the ISO standard."
- **Exponent:** P = **1.33** (listed as "D3200" in the reciprocity document; both documents agree).
- **No-correction range:** data sheet: "For exposures between ½ and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than 1 second are given, DELTA 3200 Professional, along with other films, needs to be given more exposure than indicated by a meter." Reciprocity document: one second or less.
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.33".
- **Sources:** reciprocity document above; "DELTA 3200 PROFESSIONAL Technical Information", footer Jun 2025, 7 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1913/product/683/>
- **Note:** the sheet gives ½ second and 1 second in consecutive sentences, and a meter setting that is not the ISO it measures; see Gaps and doubts for both.

### Ilford Ortho Plus

- **Box speed:** ISO 80/20°, in daylight. In tungsten light Ilford gives 40: "Daylight sources ISO 80/20°", "Tungsten sources ISO 40/17°", figures which "apply to ORTHO Plus film developed to normal contrast in ILFORD ID-11 developer". "135 Cassettes are DX Coded ISO 80. For tungsten work a manual ISO setting of 40 should be used. Alternatively, a 1 stop exposure correction can be made."
- **Exponent:** P = **1.25** (listed as "Ortho+" in the reciprocity document; both documents agree).
- **No-correction range:** data sheet: "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than 1 second are given, ORTHO Plus film ... needs to be given more exposure than indicated by a meter." Reciprocity document: one second or less. These agree.
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.25".
- **Sources:** reciprocity document above; "ORTHO PLUS" technical information, footer Oct 2019, 5 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1948/product/1658/>
- **Note:** two figures, for two kinds of light. The daylight one is recorded here as the box speed.

### Ilford SFX 200

- **Box speed:** ISO 200/24° ("SFX 200 has a speed rating of ISO 200/24° to daylight").
- **Exponent:** P = **1.43**, from the reciprocity document only, where the film is listed as "SFX".
- **No-correction range:** reciprocity document: one second or less. The data sheet says nothing.
- **Data sheet formula:** none. The SFX 200 data sheet has no "MAKING LONG EXPOSURES" section, no graph of metered against adjusted time, and no mention of reciprocity failure. Its one remark on long times is under "USE OF FILTERS": "With very dark filters, exposure times can be very long, so the use of a tripod is recommended."
- **Sources:** reciprocity document above; "SFX 200 Technical Information", footer Nov 2018, 6 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1907/product/702/>
- **Note:** all six pages were read from the rendered page to check that the section is absent. The sheet's two graphs are a characteristic curve and a chart of development time against temperature.

### Ilford XP2 Super

- **Box speed:** ISO 400/27° ("XP2 SUPER film has a speed rating of ISO 400/27° (400ASA, 27DIN, EI 400/27) to daylight").
- **Exponent:** P = **1.31** (listed as "XP2" in the reciprocity document; both documents agree).
- **No-correction range:** data sheet: "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than 1 second are given, XP2 SUPER ... needs to be given more exposure than indicated by a meter." Reciprocity document: one second or less. These agree.
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.31".
- **Sources:** reciprocity document above; "XP2 SUPER Technical Information", footer Nov 2018, 5 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1909/product/704/>
- **Note:** a black-and-white film developed in C41 colour chemistry, which changes nothing here.

---

## Kentmere and Harman

Kentmere's films and Harman's own come from the maker of Ilford's: every sheet below has "HARMAN technology Limited" at its head, and the same "MAKING LONG EXPOSURES" section and graph as the Ilford sheets, with the line "The graph is based on the formulae Ta = Tm^p" and "Ta = Adjusted Time, Tm = Metered Time". None of the four prints a worked example.

Ilford's reciprocity document, above, lists Kentmere 100 and Kentmere 400 as "K100" and "K400". It does not list Kentmere 200 or Phoenix II.

### Kentmere Pan 100

- **Box speed:** ISO 100/21° ("KENTMERE PAN 100 has a speed rating of ISO 100/21º to daylight").
- **Exponent:** P = **1.26** (listed as "K100" in the reciprocity document; both documents agree).
- **No-correction range:** data sheet: "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than 1 second are given, KENTMERE PAN 100 ... needs to be given more exposure than indicated by a meter." Reciprocity document: one second or less. These agree.
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.26".
- **Sources:** reciprocity document above; "KENTMERE PAN 100" technical information, footer code "B26", 4 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1958/product/2131/>

### Kentmere Pan 200

- **Box speed:** ISO 200/24° ("KENTMERE PAN 200 has a speed rating of ISO 200/24º to daylight").
- **Exponent:** P = **1.26**, from the data sheet only; the reciprocity document does not list the film.
- **No-correction range:** data sheet: "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than 1 second are given, KENTMERE PAN 200 ... needs to be given more exposure than indicated by a meter."
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.26".
- **Source:** "KENTMERE PAN 200" technical information, footer Mar 2025, 4 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1966/product/2191/>
- **Note:** the reciprocity document is dated Dec 2023 and this sheet Mar 2025, which may be why the film is missing from the document.

### Kentmere Pan 400

- **Box speed:** ISO 400/27° ("KENTMERE PAN 400 has a speed rating of ISO 400/27º to daylight").
- **Exponent:** P = **1.30** (listed as "K400" in the reciprocity document; both documents agree).
- **No-correction range:** data sheet: "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than 1 second are given, KENTMERE PAN 400 ... needs to be given more exposure than indicated by a meter." Reciprocity document: one second or less. These agree.
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.30".
- **Sources:** reciprocity document above; "KENTMERE PAN 400" technical information, footer code "B26", 4 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1959/product/2136/>

### Harman Phoenix II

- **Box speed:** ISO 200/24° ("HARMAN Phoenix II film has a speed rating of ISO 200/24° (200ASA, 24DIN, EI 200) to daylight. The speed rating was measured using standard C41 processing and the ISO standard method. Practical evaluations have shown that the film works best in the range EI 100-200.").
- **Exponent:** P = **1.31**, from the data sheet only; the reciprocity document, which is headed for "ILFORD BLACK AND WHITE FILMS", does not list the film.
- **No-correction range:** data sheet: "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than 1 second are given, HARMAN Phoenix II ... needs to be given more exposure than indicated by a meter."
- **Data sheet formula:** "The graph is based on the formulae Ta = Tm^1.31".
- **Source:** "HARMAN Phoenix II Technical Information", footer Jul 2025, 5 pages, <https://www.harmanphoto.co.uk/amfile/file/download/file/1967/product/2216/>
- **Note:** a colour negative film. The sheet gives no colour filter for long exposures (its filter section is about polarising and neutral density filters; checked by text extraction of all five pages).

---

## Kodak

Kodak publishes no exponent. Each black-and-white data sheet has a table "If Indicated Exposure Time Is (Seconds) / Use This Lens-Aperture Adjustment / OR This Adjusted Exposure Time (Seconds)". The two right-hand columns are alternatives. "Change Aperture" in the time column means Kodak gives no adjusted time for that row. Kodak says elsewhere why the two differ: "use a larger lens opening if possible. Extending the exposure time will result in more speed loss" (publication E-31, July 2002, read for [`reciprocity-accuracy.md`](reciprocity-accuracy.md)).

Kodak Alaris hosts several revisions of each sheet. Old `imaging.kodakalaris.com` links now redirect to `business.kodakmoments.com`; the current product pages on `kodakprofessional.com` link the copies listed below.

### Kodak Tri-X 400 (400TX)

- **Box speed:** 400. The sheet names the film "KODAK PROFESSIONAL TRI-X 400 Film / 400TX" and does not print "ISO 400" as a speed statement; the Oct 2021 revision lists "Film Speed 400" in the specification of the Tri-X 400 single-use camera.
- **No-correction range (exposure):** the rows 1/1,000, 1/100 and 1/10 second show "None" for exposure. The next row, 1 second, already calls for +1 stop. The sheet says nothing about times between 1/10 and 1 second.
- **Published table** ("Exposure and Development Adjustments for Long and Short Exposures"; applies to both Tri-X 320 and Tri-X 400; the sheet gives one table for both):

| If indicated exposure time is (seconds) | Use this lens-aperture adjustment | OR this adjusted exposure time (seconds) | AND use this development adjustment |
|---|---|---|---|
| 1/100,000 | +1 stop | Change Aperture | +20% |
| 1/10,000 | +1/2 stop | Change Aperture | +15% |
| 1/1,000 | None | None | +10% |
| 1/100 | None | None | None |
| 1/10 | None | None | None |
| 1 | +1 stop | 2 | -10% |
| 10 | +2 stops | 50 | -20% |
| 100 | +3 stops | 1200 | -30% |

- **Maker's wording:** "At the exposure times in the table below, compensate for the reciprocity characteristics of this film by increasing exposure and adjusting the development as shown." Below the table: "It may be difficult to use the table to estimate the adjusted times for calculated exposure times between 1 and 100 seconds. The graphs that follow will help you find the adjusted times for calculated exposure times between those given in the table."
- **Graph:** the sheet prints a two-panel curve of "Calculated exposure time (seconds)" against "Adjusted exposure time": one panel for 1 to 10 s calculated (adjusted axis 0 to 50 s), one for 10 to 100 s calculated (adjusted axis to 1,200 s / 20 minutes). It is a continuous curve with no printed data points; I have not read values off it.
- **Sources (all F-4017, "KODAK PROFESSIONAL TRI-X 320 and 400 Films"):**
  - October 2021 revision ("Revised 10-21"), newest found: <https://kodakprofessional.com/sites/default/files/wysiwyg/film/f4017_trix_320400.pdf>
  - December 2016 revision, the one linked from the current product page: <https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/f4017_trix_320400_0.pdf>
  - February 2016 revision: <https://imaging.kodakalaris.com/sites/default/files/files/products/f4017_TriX.pdf>
  - Product page: <https://kodakprofessional.com/photographers/film/black-white/kodak-professional-tri-x-films/515>
- **Note:** the table is identical in all three revisions (Feb 2016 and Oct 2021 checked on the rendered page; Dec 2016 by text extraction only).
- **The table is not Tri-X's own.** In Kodak's publication E-31 of July 2002 the same rows are "Exposure and Development Adjustments for Most Black-and-White Films", an average for Ektapan, Plus-X, Tri-X and Verichrome Pan together, and the one careful measured test found puts Tri-X 1.5 to 2 stops under it from 8 seconds on. Both are in [`reciprocity-accuracy.md`](reciprocity-accuracy.md), sections 2 and 3. The meter follows Kodak's table all the same.

### Kodak Tri-X 320 (320TXP)

- **Box speed:** 320, from the film's name: "KODAK PROFESSIONAL TRI-X 320 Film / 320TXP". As for Tri-X 400, the sheet prints no "ISO 320" speed statement for the film.
- **No-correction range and published table:** Tri-X 400's, above. F-4017 is one data sheet for both films, headed "KODAK PROFESSIONAL TRI-X 320 and 400 Films", and it prints one table, "Exposure and Development Adjustments for Long and Short Exposures", with neither film named on it. The rows 1/1,000, 1/100 and 1/10 second show "None" for exposure; 1 second gives 2 seconds, 10 seconds 50 and 100 seconds 1200, with the same development adjustments.
- **Source:** F-4017, October 2021 revision ("Revised 10-21"), 11 pages, <https://kodakprofessional.com/sites/default/files/wysiwyg/film/f4017_trix_320400.pdf>; product page as for Tri-X 400.
- **Note:** sold in sheets only ("TRI-X 320 Film (320TXP) is available in sheets on a 7-mil KODAK ESTAR Thick Base"). The table was read from the rendered page again on 2026-12-16.

### Kodak T-Max 100 (100TMX)

- **Box speed:** ISO 100/21° ("medium speed (ISO 100/21° in most developers)"; "The nominal speed of KODAK PROFESSIONAL T-MAX 100 Film is EI 100").
- **No-correction range:** the rows 1/1,000, 1/100 and 1/10 second show "None". 1/10,000 second and 1 second each call for +1/3 stop.
- **Published table** ("Adjustments for Long and Short Exposures"):

| If indicated exposure time is (seconds) | Use this lens-aperture adjustment | OR this adjusted exposure time (seconds) |
|---|---|---|
| 1/10,000 | +1/3 stop | Change Aperture |
| 1/1,000 | None | None |
| 1/100 | None | None |
| 1/10 | None | None |
| 1 | +1/3 stop | Change Aperture |
| 10 | +1/2 stop | 15 |
| 100 | +1 stop | 200 |

- **Maker's wording:** "At the exposure times in the table below, compensate for the reciprocity characteristics of these films by increasing the exposure as shown." No development adjustment is given.
- **Sources (F-4016, "KODAK PROFESSIONAL T-MAX 100 Film"):**
  - June 2018 revision ("Revised 6-18"), linked from the current product page: <https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/f4016_TMax_100.pdf>
  - February 2016 revision: <https://imaging.kodakalaris.com/sites/default/files/files/products/f4016_TMax_100.pdf>
  - Product page: <https://kodakprofessional.com/photographers/film/black-white/kodak-professional-t-max-100-film/525>
- **Note:** the table is the same in both revisions (Feb 2016 checked on the rendered page; June 2018 by text extraction only).

### Kodak T-Max 400 (400TMY)

- **Box speed:** ISO 400/27° ("high speed (ISO 400/27° in most developers)"; "The nominal speed of KODAK PROFESSIONAL T-MAX 400 Film is EI 400"). The sheet's developer table gives EI 400 for T-Max, T-Max RS, XTOL and D-76, and EI 320 for HC-110 (B).
- **No-correction range:** 1/10,000 second to 1 second (all five rows show "None").
- **Published table** ("Adjustments for Long and Short Exposures"):

| If indicated exposure time is (seconds) | Use this lens-aperture adjustment | OR this adjusted exposure time (seconds) |
|---|---|---|
| 1/10,000 | None | None |
| 1/1,000 | None | None |
| 1/100 | None | None |
| 1/10 | None | None |
| 1 | None | None |
| 10 | +1/3 stop | Change Aperture |
| 100 | +1 1/2 stops | 300 |

- **Maker's wording:** "At the exposure times in the table below, compensate for the reciprocity characteristics of this film by increasing the exposure as shown." No development adjustment is given.
- **Sources (F-4043, "KODAK PROFESSIONAL T-MAX 400 Film"):**
  - February 2016 revision ("Revised 2-16"), linked from the current product page: <https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/f4043_TMax_400.pdf> (byte-identical to <https://imaging.kodakalaris.com/sites/default/files/files/products/f4043_TMax_400.pdf>)
  - Product page: <https://kodakprofessional.com/photographers/film/black-white/kodak-professional-t-max-400-film/526>
- **Note:** only one revision found. Only one row (100 s) gives an adjusted time.

### Kodak Portra 400

- **Box speed:** ISO 400 ("At true ISO 400 speed"; speed table: "Daylight or Electronic Flash, None, 400").
- **No-correction range:** 1/10,000 second to 1 second.
- **Published data:** stops guidance in the negative sense only; there is no table, no formula and no figure for longer times. Full wording ("Adjustments for Long and Short Exposures"): "No filter correction or exposure compensation is required for PORTRA 400 Film for exposures from 1/10,000 second to 1 second. For critical applications with longer exposure times, make tests under your conditions."
- **Sources (E-4050, "KODAK PROFESSIONAL PORTRA 400 Film"):**
  - January 2025 revision ("Revised 1-25"), linked from the current product page: <https://kodakprofessional.com/sites/default/files/2025-07/e4050.pdf>
  - February 2016 revision: <https://imaging.kodakalaris.com/sites/default/files/files/products/e4050_portra_400.pdf>
  - Product page: <https://kodakprofessional.com/photographers/film/color/kodak-professional-portra-400-film/516>
- **Note:** the wording is the same in both revisions (Feb 2016 checked on the rendered page; Jan 2025 by text extraction only). Kodak publishes no correction data for Portra 400 beyond 1 second.

### Kodak Portra 160

- **Box speed:** ISO 160 (speed table, column "ISO Speed": "Daylight or Electronic Flash, None, 160").
- **No-correction range:** 1/10,000 second to 1 second, which the sheet prints as "i second".
- **Published data:** no table, no formula and no figure for longer times. Full wording ("Adjustments for Long and Short Exposures"): "No filter correction or exposure compensation is required for PORTRA 160 Film for exposures from 1/10,000 second to i second. For critical applications with longer exposure times, make tests under your conditions."
- **Source:** E-4051, "KODAK PROFESSIONAL PORTRA 160 Film", January 2025 ("Revised 1-25"), 4 pages, <https://kodakprofessional.com/sites/default/files/2025-07/e4051.pdf>; product page <https://kodakprofessional.com/photographers/film/color/kodak-professional-portra-160-film/529>.
- **Note:** "i second" is as printed, with the letter i. The Portra 400, Portra 800, Ektar 100 and Gold 200 sheets have "1 second" in the same sentence, so it is read here as 1 second; see Gaps and doubts.

### Kodak Portra 800

- **Box speed:** ISO 800 (speed table, column "ISO Speed": "Daylight or Electronic Flash, None, 800").
- **No-correction range:** 1/10,000 second to 1 second.
- **Published data:** no figure for longer times. Full wording: "No filter correction or exposure compensation is required for exposures from 1/10,000 second to 1 second. For critical applications with longer exposure times, make tests under your conditions."
- **Source:** E-4040, "KODAK PROFESSIONAL PORTRA 800 Film", January 2025 ("Revised 1-25"), 5 pages, <https://kodakprofessional.com/sites/default/files/2025-07/e4040.pdf>; product page <https://kodakprofessional.com/photographers/film/color/kodak-professional-portra-800-film/528>.

### Kodak Ektar 100

- **Box speed:** ISO 100 ("With ISO 100 speed"; speed table: "Daylight or Electronic Flash, None, 100").
- **No-correction range:** 1/10,000 second to 1 second.
- **Published data:** no figure for longer times. Full wording: "No filter correction or exposure compensation is required for exposures from 1/10,000 second to 1 second. For critical applications with longer exposure times, make tests under your conditions."
- **Source:** E-4046, "KODAK PROFESSIONAL EKTAR 100 Film", January 2025 ("Revised 1/25"), 4 pages, <https://kodakprofessional.com/sites/default/files/2025-07/e4046.pdf>; product page <https://kodakprofessional.com/photographers/film/color/kodak-professional-ektar-100-film/530>.

### Kodak Gold 200

- **Box speed:** ISO 200 (speed table, column "ISO Speed": "Daylight or Electronic Flash, None, 200").
- **No-correction range:** 1/10,000 second to 1 second.
- **Published data:** no figure for longer times. Full wording: "You do not need to make any exposure or filter adjustments for exposure times of 1/10,000 second to 1 second. For critical applications with longer exposure times, make tests under your conditions."
- **Source:** E-7022, the Gold 200 data sheet, June 2023 ("Revised 06-23"), 4 pages, <https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/E7022%20Gold%20tech%20sheet.pdf>; product page <https://kodakprofessional.com/photographers/film/color/kodak-professional-gold-film-120-format/514>.

### Kodak Ektachrome E100

- **Box speed:** 100 (speed table: "Daylight or Electronic Flash, None, 100"; the column is headed "Exposer Index", as printed).
- **No-correction range:** 1/10,000 second to 10 seconds.
- **Published data:** a colour filter at one longer time, and no exposure figure. Full wording ("Adjustments for Long and Short Exposures"): "No filter correction or exposure compensation is required for exposure times from 1/10,000 to 10 seconds. At exposure times of 120 seconds, add CC10R filtration. Note: This information applies only when the films are exposed to daylight. The data are based on average emulsions rounded to the nearest 1/3 stop and assume normal, recommended processing. Use the data only as a guide. For critical applications, make tests under your conditions."
- **Source:** E-4000, "KODAK PROFESSIONAL EKTACHROME Film E100", August 2018 ("Revised 8-18"), 4 pages, <https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/e4000_ektachrome_100.pdf>; product page <https://kodakprofessional.com/photographers/film/color/kodak-professional-ektachrome-film-e100/531>.
- **Note:** Kodak gives no exposure increase with the CC10R filter, and says nothing about times between 10 and 120 seconds or beyond 120.

---

## Foma

Foma publishes no exponent. Each data sheet has a four-column "Schwarzschild effect" table. "Lengthening of exposure" is a multiplier on the metered time; "Correction of aperture number" is the alternative, in stops (negative means open up). The two rows are alternatives and are not always exactly equivalent to each other (see Gaps and doubts).

A second Foma document repeats the same figures: "FOMA Products Catalogue: applications, procedures, informations" (PDF metadata: created 28 Mar 2018; 31 pages), page 6, <https://www.foma.cz/ew/92cad2bd-ec2b-4442-bc3c-b13be9ea63ff-ru>. Its wording: "In the following table, the approximate values are given of prolonged exposure multiples and aperture number corrections for the basic series of FOMA films. They should be applied when exposure time exceeds 0.5 second and may thus cause the so called Schwarzschild effect." (Text extraction only.)

### Fomapan 100 Classic

- **Box speed:** ISO 100/21° ("Speed: ISO 100/21°, 21° ČSN").
- **No-correction range:** 1/1000 to 1/2 second.
- **Published table** ("Schwarzschild effect"):

| Exposure (seconds) | 1/1000–1/2 | 1 | 10 | 100 |
|---|---|---|---|---|
| Lengthening of exposure | 1x | 2x | 8x | 16x |
| Correction of aperture number | 0 | -1 | -3 | -4 |

- **Source:** "FOMAPAN 100 Classic, black-and-white negative film", footer 05/22 (PDF metadata: created 16 Jun 2022), 2 pages, <https://www.foma.cz/en/fomapan-100> (this URL serves the PDF directly).
- **Note:** the catalogue gives the same three points (1 s 2x -1; 10 s 8x -3; 100 s 16x -4). No development adjustment is given.

### Fomapan 200 Creative

- **Box speed:** ISO 200/24° ("Speed: ISO 200/24°, 24° ČSN").
- **No-correction range:** 1/1000 to 1/2 second.
- **Published table** ("Schwarzschild effect"):

| Exposure (seconds) | 1/1000–1/2 | 1 | 10 | 100 |
|---|---|---|---|---|
| Lengthening of exposure | 1x | 3x | 9x | 18x |
| Correction of aperture number | 0 | -1,5 | -3 | -4 |

- **Source:** "FOMAPAN 200 Creative, black-and-white negative film", footer 05/22 (PDF metadata: created 12 Apr 2023), 2 pages, <https://www.foma.cz/en/fomapan-200> (serves the PDF directly).
- **Note:** "-1,5" is a decimal comma (1.5 stops). The catalogue gives the same three points. No development adjustment is given.

### Fomapan 400 Action

- **Box speed:** ISO 400/27° ("Speed: ISO 400/27°, 27° ČSN").
- **No-correction range:** 1/1000 to 1/2 second.
- **Published table** ("Schwarzschild effect"):

| Exposure (seconds) | 1/1000–1/2 | 1 | 10 | 100 |
|---|---|---|---|---|
| Lengthening of exposure | 1x | 1.5x | 6x | 8x |
| Correction of aperture number | 0 | -1 | -2.5 | -3 |

- **Source:** "FOMAPAN 400 Action, black-and-white negative film", footer 04/23 (PDF metadata: created 12 Apr 2023), 2 pages, <https://www.foma.cz/en/fomapan-400> (serves the PDF directly).
- **Note:** the catalogue gives the same three points (written "1,5x" and "-2,5"). At 1 second the two rows disagree with each other: 1.5x is less than one stop, but the aperture row says -1. No development adjustment is given.

### Foma Retropan 320 soft

- **Box speed:** ISO 320/26° ("Speed: ISO 320/26°, 26° ČSN").
- **No-correction range:** 1/1000 to 1/2 second.
- **Published table** ("Schwarzschild effect"), the same figures as Fomapan 400's:

| Exposure (seconds) | 1/1000–1/2 | 1 | 10 | 100 |
|---|---|---|---|---|
| Lengthening of exposure | 1x | 1.5x | 6x | 8x |
| Correction of aperture number | 0 | -1 | -2.5 | -3 |

- **Source:** "RETROPAN 320 soft" data sheet, footer "FOMA 09/19", 1 page, <https://www.foma.cz/en/retropan320> (serves the PDF directly).
- **Note:** the two rows disagree at 1 second, as they do for Fomapan 400. No development adjustment is given. Foma's catalogue was not checked for this film.

---

## Fujifilm

### Fujifilm Neopan 100 Acros II

- **Box speed:** ISO 100/21° ("2. SPEED: ISO100/21°").
- **No-correction range:** shutter speeds of less than 120 seconds.
- **Published data:** stops guidance, one row. Wording ("Reciprocity Characteristics"): "No exposure compensation is required for exposures at shutter speeds of less than 120 seconds. However, for exposures of 120 seconds or longer, provide the compensation indicated below."

| Exposure Time (sec.) | 120 - 1000 |
|---|---|
| Exposure Corrections* | +1/2 |

  Footnote as printed: "* A "+" followed by a number indicates the required increase in lens opening." So the correction is +1/2 stop. No adjusted time and no development adjustment are given.
- **Sources:**
  - "Product Information Bulletin, NEOPAN 100 ACROS II (135)", AF3-0258E, "Ref.No. AF3-0258E (20.02-BX)", 4 pages: <https://asset.fujifilm.com/www/us/files/2020-08/73080443d0289b1a7b116add14a9bdfc/films_neopan100acros2_135_01_0.pdf>
  - "Product Information Bulletin, NEOPAN 100 ACROS II (120)", AF3-0259E, "Ref.No. AF3-0259E (20.02-BX)", 4 pages: <https://asset.fujifilm.com/www/us/files/2020-08/ed6acf9a3aeefed477d0f169df7c8457/films_neopan100acros2_120_01.pdf>
  - Both linked from <https://www.fujifilm.com/us/en/business/professional-photography/film/neopan-100-acros-ii/support>
- **Note:** the 135 and 120 bulletins carry the same reciprocity text and table (135 checked on the rendered page; 120 by text extraction only). Nothing is published for exposures longer than 1000 seconds.

### Fujifilm's slide films: what the stops include

Velvia 50, Velvia 100 and Provia 100F each have a table with two rows under each time: a colour compensating filter, and an exposure correction in stops. Fuji states the exposure correction with the filter in place. It does not give the film's own loss apart from the light the filter takes.

- Velvia 50 and Velvia 100, footnote to "Exposure Corrections": "Exposure correction values when using a filter relative to unfiltered exposure results. A "+" followed by a number indicates the required increase in the lens opening."
- Provia 100F, footnote to "Exposure Corrections": "Exposure correction values include filter exposure factors. These values are added to unfiltered exposure meter readings. "+" followed by number = required increase in lens opening."

So each figure is the whole increase over an unfiltered meter reading, for a frame exposed through the filter named above it.

What the meter does with this: it reads Fuji's figure as Fuji states it, as a lens opening, so the time in Fuji's row is the time it gives when the metered time is that many stops shorter (see [Points](#points)). What it does not do: it knows nothing of the filter, does not show it, and adds nothing for it. With the filter fitted, the meter's time is the exposure Fuji asks for, and no compensation should be set for the filter, because its light is already in the figure. Without the filter, the time is longer than the film alone needs by the filter's share of the figure, which Fuji does not state, and the colour shifts as Fuji says it will.

### Fujifilm Velvia 50

- **Box speed:** ISO 50/18° (speed table: "Daylight, ISO 50/18º, None").
- **No-correction range:** 1/4000 second to 1 second.
- **Published data** ("5. LONG EXPOSURE COMPENSATION"): "No exposure correction or color balance compensation is required for exposures within a shutter speed range of 1/4000 second to 1 second. However, for exposures of 4 seconds or longer, 'reciprocity law failure'-related color balance and exposure compensations are required."

| Exposure Time (sec.) | 1/4000 to 1 | 4 | 8 | 16 | 32 | 64 |
|---|---|---|---|---|---|---|
| Color Compensating Filters | None | 5M | 7.5M | 10M | 12.5M | Not recommend |
| Exposure Corrections* | None | +1/3 stop | +1/2 stop | +2/3 stop | +1 stop | Not recommend |

  Footnote: as quoted above. Note under the table: "The above figures are based on the use of standard processing for films with average emulsions. These figures should therefore be used as a rough guide only. For more accurate results, it is recommended that test exposures be made under the actual shooting conditions."
- **Maker's limit:** 64 seconds is "Not recommend[ed]", for filter and exposure both. Nothing is published between 1 and 4 seconds.
- **Source:** "FUJICHROME Velvia 50 Professional [RVP50]" data sheet, "Ref. No. AF3-0221E2 (KAMIQ-07.3-FP)", 8 pages, <https://asset.fujifilm.com/www/us/files/2020-03/742f83fe2440fce58fbcc08f7370a7e6/AF3-0221E2Velvia50PIB.pdf>.

### Fujifilm Velvia 100

- **Box speed:** ISO 100/21° (speed table: "Daylight, ISO 100/21°, None").
- **No-correction range:** 1/4000 second to 1 minute.
- **Published data** ("6. LONG AND MULTIPLE EXPOSURE COMPENSATION"): "No exposure correction or color balance compensation is required for exposures within a shutter speed range of 1/4000 second to 1 minute. However, for exposures of 2 minutes or longer, 'reciprocity law failure'-related color balance and exposure compensations are required."

| Exposure Time | 1/4000 sec. – 1 min. | 2 min. | 4 min. | 8 min. |
|---|---|---|---|---|
| Color Compensating Filter | None | 2.5M | 2.5M | 2.5M |
| Exposure Corrections* | None | + 1/3 stop | + 1/2 stop | + 2/3 stop |

  Footnote: as quoted above.
- **Maker's limit:** none stated; the table ends at 8 minutes. Nothing is published between 1 and 2 minutes.
- **Source:** "FUJICHROME Velvia 100 Professional [RVP100]" data sheet, "Ref. No. AF3-202E (EIGI-05.2-FG(HB) • 5-1)", 8 pages, <https://asset.fujifilm.com/www/us/files/2020-03/0a569e6e2a9921af89a81a75a526611c/AF3-202E.pdf>.
- **Note:** Fujifilm USA's page for the film says it is no longer sold in the USA.

### Fujifilm Provia 100F

- **Box speed:** ISO 100/21° (speed table: "Daylight, ISO 100/21°, None").
- **No-correction range:** 1/4000 to 128 seconds.
- **Published data** ("5. LONG AND MULTIPLE EXPOSURE COMPENSATION"): "No exposure correction or color balance compensation is required for exposures within a 1/4000 to 128 seconds shutter speed range. However, for exposures of 128 seconds or longer, reciprocity-failure related color balance and exposure compensations are required."

| Exposure time | 1/4000 – 128 sec. | 4 min. | 8 min. |
|---|---|---|---|
| Color Compensating Filter | None | 2.5G | Not Recommended |
| Exposure Corrections* | None | +1/3 stop | Not Recommended |

  Footnote: as quoted above.
- **Maker's limit:** 8 minutes is "Not Recommended". One correction figure in all, at 4 minutes, and nothing between 128 seconds and 4 minutes.
- **Source:** "FUJICHROME PROVIA 100F Professional [RDP III]" data sheet, "Ref. No. AF3-036E (EIGI-00.10-HB•5-4)", 6 pages, <https://asset.fujifilm.com/www/us/files/2020-03/dc6e1c21c643f82b7fb393cef94d524a/Provia100FAF3-036E.pdf>.
- **Note:** the passage starts at the foot of page 2 and its table is at the head of page 3.

---

## Rollei

Sources are the brand's own site, `rolleianalog.com`. Each data sheet is six pages and carries the code "R210701" on each page. Page 3 has a table headed "SCHWARZSCHILD EFFECT:" with two columns, "At" and "Effective exposure", in seconds. The table has no caption, no caveat, no colour filter and no development change. The RPX sheets print a small graph under it, a line through points; no values were read off it. Page 5, "All Rollei films at a glance", gives each film's ISO.

### Rollei RPX 25

- **Box speed:** ISO 25. The sheet has no speed statement in its text ("Nominal Sensitivity: low sensitive"); "25/15°" is the ISO in every row of its development table, and the table on page 5 gives "ISO 25".
- **No-correction range:** 1/1000 to 1 second.

| At | Effective exposure |
|---|---|
| 1/1000 – 1 sec | – |
| 2 sec | 3 sec |
| 10 sec | 20 sec |
| 20 sec | 50 sec |
| 50 sec | 180 sec |

- **Source:** <https://www.rolleianalog.com/wp-content/uploads/2021/07/RPX25_Data-Sheet_EN_R210701.pdf>.

### Rollei RPX 100

- **Box speed:** ISO 100/21° ("With a nominal sensitivity of ISO 100/21°").
- **No-correction range:** 1/1000 to 1 second.

| At | Effective exposure |
|---|---|
| 1/1000 – 1 sec | – |
| 2 sec | 3 sec |
| 5 sec | 8 sec |
| 10 sec | 25 sec |
| 20 sec | 75 sec |
| 30 sec | 150 sec |

- **Source:** <https://www.rolleianalog.com/wp-content/uploads/2021/07/RPX100_Data-Sheet_EN_R210701.pdf>.

### Rollei RPX 400

- **Box speed:** ISO 400/27° ("With a nominal sensitivity of ISO 400/27°").
- **No-correction range:** 1/1000 to 1/2 second.

| At | Effective exposure |
|---|---|
| 1/1000 – 1/2 sec | – |
| 1 sec | 2 sec |
| 5 sec | 10 sec |
| 10 sec | 30 sec |
| 15 sec | 55 sec |
| 20 sec | 80 sec |

- **Source:** <https://www.rolleianalog.com/wp-content/uploads/2021/07/RPX400_Data-Sheet_EN_R210701.pdf>.

### Rollei Retro 80S and Rollei Superpan 200

The two sheets print the same table.

- **Box speeds:** Retro 80S ISO 80/20° ("With a nominal sensitivity of ISO 80/20°"); Superpan 200 ISO 200/24° ("With a nominal sensitivity of ISO 200/24°").
- **No-correction range:** 1/1000 to 1/2 second.

| At | Effective exposure |
|---|---|
| 1/1000 – 1/2 sec | -- |
| 1 sec | 1 – 2 sec |
| 2 sec | 3 – 4 sec |
| 4 sec | 8 sec |
| 8 sec | 24 sec |
| 15 sec | 60 sec |
| 30 sec | 180 sec |

- **Sources:** <https://www.rolleianalog.com/wp-content/uploads/2021/07/Retro80S_Data-Sheet_EN_R210701.pdf>; <https://www.rolleianalog.com/wp-content/uploads/2021/07/SUPERPAN200_Data-Sheet_EN_R210701.pdf>.
- **Note:** the rows at 1 and 2 seconds are ranges, as printed. Every row of both tables was read from the rendered page.

---

## Adox

### Adox CHS 100 II

- **Box speed:** ISO 100/21° ("Speed: ISO 100/21°").
- **No-correction range:** up to 1 second.
- **Published table**, the last rows of the sheet's table of properties. Each row gives a multiplier and, in brackets, the time it makes:

| | |
|---|---|
| Reciprocity failure: | up to 1 sec. no correction necessary |
| 2 sec: | 1,5x (3 sec) |
| 4 sec: | 2x ( 8 sec) |
| 8 sec: | 2,5x (20 sec) |
| 15 sec: | 3x (45 sec) |

- **Source:** "CHS 100 TYPE II" data sheet, footer "11. Juli 2024", 2 pages, <https://www.fotoimpex.com/shop/images/products/media/44450_4_PDF-Datenblatt.pdf>, which Adox's product page <https://www.adox.de/films/chs100ii-en/> links as the film's data sheet.
- **Note:** "1,5x" and "2,5x" are decimal commas. Each multiplier agrees with the time beside it. No colour filter or development change is given.

---

## Bergger

### Bergger Pancro 400

- **Box speed:** ISO 400 ("Sensitivity : ISO 400"; "Black & white film ISO 400/27°").
- **No-correction range:** shorter than one second.
- **Published data** ("Long exposure corrections"), in stops: "BERGGER Pancro400 exhibits no reciprocity failures for exposures shorter than one second. For longer exposure times, please follow the table below."

| Theorical exposure time | Correction (f - stop) |
|---|---|
| < 1 s | - |
| 1 s | + 0,5 |
| 10 s | + 1 |
| 60 s | + 2 |

- **Source:** "BERGGER Pancro400" data sheet, "January 2017", 5 pages, <https://bergger.com/fr/index.php?controller=attachment&id_attachment=4> (the English one).
- **Note:** "0,5" is a decimal comma. The table steps from nothing under 1 second to half a stop at 1 second. No time to give instead, no colour filter and no development change are given.

---

## Summary

| Film | Box speed (ISO) | Form of published data | Source |
|---|---|---|---|
| Ilford HP5 Plus | 400 | exponent (1.31) | Ilford "Film Reciprocity Failure Compensation", Dec 2023; HP5 Plus data sheet, Nov 2018 |
| Ilford FP4 Plus | 125 | exponent (1.26) | Same reciprocity document; FP4 Plus data sheet, Nov 2018 |
| Ilford Delta 100 Professional | 100 | exponent (1.26) | Same reciprocity document; Delta 100 data sheet, Apr 2023 |
| Ilford Delta 400 Professional | 400 | exponent (1.41) | Same reciprocity document; Delta 400 data sheet, Nov 2018 |
| Ilford Pan F Plus | 50 | exponent (1.33) | Same reciprocity document; Pan F Plus data sheet, 2026 (B26) |
| Ilford Delta 3200 Professional | 3200 (meter setting; ISO 1000 measured) | exponent (1.33) | Same reciprocity document; Delta 3200 data sheet, Jun 2025 |
| Ilford Ortho Plus | 80 (daylight; 40 tungsten) | exponent (1.25) | Same reciprocity document; Ortho Plus data sheet, Oct 2019 |
| Ilford SFX 200 | 200 | exponent (1.43) | Same reciprocity document only; SFX 200 data sheet, Nov 2018, for the box speed |
| Ilford XP2 Super | 400 | exponent (1.31) | Same reciprocity document; XP2 Super data sheet, Nov 2018 |
| Kentmere Pan 100 | 100 | exponent (1.26) | Same reciprocity document; Kentmere Pan 100 data sheet, B26 |
| Kentmere Pan 200 | 200 | exponent (1.26) | Kentmere Pan 200 data sheet only, Mar 2025 |
| Kentmere Pan 400 | 400 | exponent (1.30) | Same reciprocity document; Kentmere Pan 400 data sheet, B26 |
| Harman Phoenix II | 200 | exponent (1.31) | Phoenix II data sheet only, Jul 2025 |
| Kodak Tri-X 400 (400TX) | 400 | table (3 long-exposure rows, with development adjustment, plus a graph) | Kodak F-4017, Oct 2021 / Dec 2016 / Feb 2016 |
| Kodak Tri-X 320 (320TXP) | 320 | the same table as Tri-X 400 | Kodak F-4017, Oct 2021 |
| Kodak T-Max 100 | 100 | table (3 long-exposure rows; adjusted time for 2 of them) | Kodak F-4016, June 2018 / Feb 2016 |
| Kodak T-Max 400 | 400 | table (2 long-exposure rows; adjusted time for 1 of them) | Kodak F-4043, Feb 2016 |
| Kodak Portra 400 | 400 | stops guidance (no correction to 1 s; "make tests" beyond) | Kodak E-4050, Jan 2025 / Feb 2016 |
| Kodak Portra 160 | 160 | stops guidance (no correction to 1 s, printed "i second"; "make tests" beyond) | Kodak E-4051, Jan 2025 |
| Kodak Portra 800 | 800 | stops guidance (no correction to 1 s; "make tests" beyond) | Kodak E-4040, Jan 2025 |
| Kodak Ektar 100 | 100 | stops guidance (no correction to 1 s; "make tests" beyond) | Kodak E-4046, Jan 2025 |
| Kodak Gold 200 | 200 | stops guidance (no correction to 1 s; "make tests" beyond) | Kodak E-7022, June 2023 |
| Kodak Ektachrome E100 | 100 | stops guidance (no correction to 10 s; a colour filter at 120 s; no time) | Kodak E-4000, Aug 2018 |
| Fomapan 100 Classic | 100 | table (3 points) | Foma data sheet, 05/22; Foma catalogue |
| Fomapan 200 Creative | 200 | table (3 points) | Foma data sheet, 05/22; Foma catalogue |
| Fomapan 400 Action | 400 | table (3 points) | Foma data sheet, 04/23; Foma catalogue |
| Foma Retropan 320 soft | 320 | table (3 points, the same as Fomapan 400's) | Foma data sheet, 09/19 |
| Fujifilm Neopan 100 Acros II | 100 | stops guidance (+1/2 stop for 120 to 1000 s) | Fujifilm bulletins AF3-0258E (135) and AF3-0259E (120), 20.02 |
| Fujifilm Velvia 50 | 50 | table in stops (4 rows, 4 to 32 s, with a colour filter; 64 s not recommended) | Fujifilm data sheet AF3-0221E2 |
| Fujifilm Velvia 100 | 100 | table in stops (3 rows, 2 to 8 minutes, with a colour filter) | Fujifilm data sheet AF3-202E |
| Fujifilm Provia 100F | 100 | table in stops (1 row, at 4 minutes, with a colour filter; 8 minutes not recommended) | Fujifilm data sheet AF3-036E |
| Rollei RPX 25 | 25 | table of times (4 rows, to 50 s) | Rollei data sheet, R210701 |
| Rollei RPX 100 | 100 | table of times (5 rows, to 30 s) | Rollei data sheet, R210701 |
| Rollei RPX 400 | 400 | table of times (5 rows, to 20 s) | Rollei data sheet, R210701 |
| Rollei Retro 80S | 80 | table of times (6 rows, to 30 s; two are ranges) | Rollei data sheet, R210701 |
| Rollei Superpan 200 | 200 | the same table as Retro 80S | Rollei data sheet, R210701 |
| Adox CHS 100 II | 100 | table of times (4 rows, to 15 s) | Adox data sheet, 11 July 2024 |
| Bergger Pancro 400 | 400 | table in stops (3 rows, to 60 s) | Bergger data sheet, January 2017 |

No film is "not found": every film has a maker document. Portra 160, Portra 400, Portra 800, Ektar 100, Gold 200 and Ektachrome E100 are the films for which the maker publishes no exposure figure at all above its no-correction limit.

## Points

How the meter holds each film's figures ([ADR 0007](../adr/0007-a-film-holds-its-makers-figures-as-points.md)). A film's reciprocity correction is a list of points, each a metered time and the corrected time for it. Between two points the corrected time is on a straight line when both times are taken as logarithms. Below the first point nothing is corrected. Past the last, the line of the last stretch carries on, and the screen shows the doubt mark, "R?", in place of "R".

How a maker's row becomes a point:

- **A time, or a multiplier,** is the corrected time for that metered time. Rollei, Adox, Foma's "lengthening of exposure" and Kodak's "adjusted exposure time".
- **Stops are a lens opening.** Fuji's footnotes say so: "the required increase in lens opening". So a row is its time given through a lens opened that many stops, and the meter would have called that exposure a time that many stops shorter. "+1 stop at 32 s" is the point 16 s → 32 s, not 32 s → 64 s. A third of a stop is 1.2599 times, a half 1.4142 and two thirds 1.5874. This is done for every row of Acros II, Velvia 50, Velvia 100, Provia 100F and Pancro 400, and for Kodak's two rows that say "Change Aperture": T-Max 100's at 1 s and T-Max 400's at 10 s.
- **The first point** is the longest time the maker says needs no correction, uncorrected. A maker that gives a step has no such time: Fuji says "less than 120 seconds" and Bergger "shorter than one second". Such a film's first point is its first corrected row, and nothing is corrected under that row's metered time.
- **Where a figure is in doubt on a negative film, the longer time is taken.** It costs printing time and grain, where too short a time costs the shadows.
- **Kodak's rows for very short times are not held.** Tri-X at 1/100,000 and 1/10,000 second and T-Max 100 at 1/10,000 ask for more exposure. The meter corrects long times only, and its shutter scale ends at 1/8000.

The tables. Times are in seconds, metered → corrected, as `lib/films/films.cpp` types them and `tools/films.py` prints them. "Slope" is that of the last stretch, which carries on past the end.

| Film | Points | Figures end at a metered | Slope past the end |
|---|---|---|---|
| Acros II | 84.853 → 120; 707.107 → 1000. A step: nothing under 84.853 | 707.107 | 1.00 |
| CHS 100 II | 1 → 1; 2 → 3; 4 → 8; 8 → 20; 15 → 45 | 15 | 1.29 |
| Fomapan 100 | 0.5 → 0.5; 1 → 2; 10 → 80; 100 → 1600 | 100 | 1.30 |
| Fomapan 200 | 0.5 → 0.5; 1 → 3; 10 → 90; 100 → 1800 | 100 | 1.30 |
| Fomapan 400, Retropan 320 soft | 0.5 → 0.5; 1 → 2; 10 → 60; 100 → 800 | 100 | 1.12 |
| Pancro 400 | 0.707 → 1; 5 → 10; 15 → 60. A step: nothing under 0.707 | 15 | 1.63 |
| Provia 100F | 128 → 128; 190.488 → 240 | 190.488 | 1.58 |
| Retro 80S, Superpan 200 | 0.5 → 0.5; 1 → 2; 2 → 4; 4 → 8; 8 → 24; 15 → 60; 30 → 180 | 30 | 1.58 |
| RPX 25 | 1 → 1; 2 → 3; 10 → 20; 20 → 50; 50 → 180 | 50 | 1.40 |
| RPX 100 | 1 → 1; 2 → 3; 5 → 8; 10 → 25; 20 → 75; 30 → 150 | 30 | 1.71 |
| RPX 400 | 0.5 → 0.5; 1 → 2; 5 → 10; 10 → 30; 15 → 55; 20 → 80 | 20 | 1.30 |
| T-Max 100 | 0.1 → 0.1; 0.794 → 1; 10 → 15; 100 → 200 | 100 | 1.12 |
| T-Max 400 | 1 → 1; 7.937 → 10; 100 → 300 | 100 | 1.34 |
| Tri-X 320, Tri-X 400 | 0.1 → 0.1; 1 → 2; 10 → 50; 100 → 1200 | 100 | 1.38 |
| Velvia 50 | 1 → 1; 3.175 → 4; 5.657 → 8; 10.079 → 16; 16 → 32 | 16 | 1.50 |
| Velvia 100 | 60 → 60; 95.244 → 120; 169.706 → 240; 302.381 → 480 | 302.381 | 1.20 |

The other films have no table:

- **The thirteen with a published exponent** (Ilford's nine, the three Kentmere films and Phoenix II) are one point, 1 s → 1 s, and the maker's exponent: the corrected time is the metered time raised to it. The maker states no upper limit for the formula, so their figures do not end and they never show the doubt mark, though the graph in each data sheet that has one stops at a metered 50 seconds.
- **Kodak's six colour films** have no figures. Kodak says only that no correction is needed up to 1 second (Portra 160, Portra 400, Portra 800, Ektar 100, Gold 200) or 10 seconds (E100). They are not corrected at any length, and past that limit the screen shows the shortfall mark, "+?" ([ADR 0012](../adr/0012-a-time-in-doubt-says-whether-it-was-lengthened.md)).

What was decided where a maker's sheet can be read more than one way, and why:

- **Acros II** (negative). Fuji's one row is a range, "120 - 1000", at +1/2 stop of lens opening, so both ends are points: 120 s is given at a metered 120 ÷ 1.4142 = 84.853 s, and 1000 s at 707.107 s. Between them every time is 1.4142 times its metered time. Fuji's table goes by the time given, and for a metered time from 84.853 to 120 s that leaves two answers: the time as metered, which is under 120 s and so needs nothing, or 1.4142 times it, which is over 120 s and so wants the half stop. The longer is taken, so the step is at a metered 84.853 s. Nothing was fitted: the two rows this file once said were fitted without error, +1/4 stop at 120 s and +3/4 at 1000 s, were made up by the tool and are gone.
- **Pancro 400** (negative). Bergger heads its column "Correction (f - stop)" and does not say what the stops are. They are read as Fuji's are, as a lens opening, by the owner's decision: that reading gives the longer time. So 1 s is given at a metered 0.707 s, 10 s at 5 s and 60 s at 15 s, and Bergger's figures end at a metered 15 s, not 60. It is a step, as Acros II's is, at a metered 0.707 s. Read the other way the last row would be 60 s → 240 s, which the meter now passes at a metered 35 s.
- **Fomapan 400 and Retropan 320 soft** (negative). At 1 s Foma's two rows disagree: "1.5x", or "-1" stop, which is 2x. They are 0.42 stop apart. In the other eight cells of Foma's three tables the aperture row is the lengthening rounded to half a stop, so the lengthening is taken as Foma's figure everywhere else, and it is the longer of the two wherever they differ. In this one cell it is the shorter, so the aperture row's 2 s is taken. This is the one place the meter departs from a time or a multiplier its maker prints. Following the "1.5x" would be the point 1 → 1.5.
- **Fomapan 100 and Fomapan 200** (negative). The lengthening row, which is the longer or the same in every cell.
- **Retro 80S and Superpan 200** (negative). Rollei's rows at 1 s and 2 s are ranges, "1 – 2 sec" and "3 – 4 sec", and it does not say what the range depends on. The longer end of each is taken: 2 s and 4 s.
- **Tri-X 320 and Tri-X 400** (negative). Kodak's adjusted time, in each of the three rows. Its other column, read as a lens opening, would put points at 0.5 → 1, 2.5 → 10 and 12.5 → 100, which is 0.3 to 0.6 stop longer than the curve through the times. The times are followed: they are what Kodak prints for a meter that lengthens the time, and they are the finer figures, where the stops are whole stops. Kodak says nothing of times between 1/10 and 1 second, and the meter's straight line gives 0.81 s at a metered 1/2 s. The table itself is Kodak's average for most of its black-and-white films, and doubtful; see the film's own section.
- **T-Max 100 and T-Max 400** (negative). Kodak's adjusted time where it prints one, and the lens opening where it prints "Change Aperture": 1 s at a metered 0.794 s for T-Max 100, and 10 s at a metered 7.937 s for T-Max 400.
- **Velvia 50, Velvia 100 and Provia 100F** (slide). A lens opening, as Fuji's footnotes state, in every row. On slide film there is no safe side to err on, and the maker's own words settle it. Fuji's "Not recommend" at 64 s for Velvia 50 and "Not Recommended" at 8 minutes for Provia 100F are not points: both are past the end of Fuji's figures, where the meter gives a time and shows the doubt mark. For Provia 100F, Fuji's sentence asks for compensation "for exposures of 128 seconds or longer" and its table gives none for "1/4000 – 128 sec."; the table is followed, and 128 s is uncorrected.
- **Kodak's colour films.** The limit is the one Kodak prints: 1 second, or 10 for E100. Portra 160's sheet misprints it as "i second", which is read as 1. E100's colour filter at 120 seconds is the photographer's to add.

Between two of a maker's rows, and from the longest uncorrected time to the first row, the meter's straight line is its own: no maker says anything about those times.

## Gaps and doubts

- **Ilford threshold, two maker documents disagree.** The reciprocity document (Dec 2023) says no compensation at "one second or less". The HP5 Plus, FP4 Plus and Delta 400 sheets (Nov 2018) and the Pan F Plus sheet (2026, the newest of all these documents) say adjustments start above ½ second. Only the Delta 100 sheet (Apr 2023) says 1 second. The published formula has no threshold term; raising a time between ½ and 1 second to a power above 1 gives a shorter time, not a longer one, so the formula as written only produces an increase from 1 second upward.
- **Ilford threshold in the sheets read on 2026-12-16.** Delta 3200's (Jun 2025) says "between ½ and 1/10 000 second" and, in the next sentence, "longer than 1 second". The Ortho Plus, XP2 Super, three Kentmere and Phoenix II sheets say 1 second in both sentences, as the reciprocity document does.
- **Delta 3200's box speed is a choice between two maker's figures.** Ilford measures ISO 1000 and recommends a meter setting of 3200 ("EI 3200/36"), which is the number in the film's name. 3200 is recorded here as the box speed.
- **Exponents found in one maker's document only.** SFX 200's is in the reciprocity document and not in its data sheet. Kentmere 200's and Phoenix II's are in their data sheets and not in the reciprocity document.
- **Phoenix II is a colour film,** and the only one here with an exponent. Its sheet says nothing about colour in long exposures.
- **Ilford exponents, older values not checked.** The Dec 2023 document says "Our Film Fact Sheets use graphs based on a single factor for all our films", but every fact sheet downloaded today prints the per-film exponent, matching the reciprocity document. An earlier edition of the reciprocity document (2017, `wp-content/uploads/2017/06/Reciprocity-Failure-Compensation.pdf`) now returns 404 and the web archive could not be reached, so I could not check whether its factors differed.
- **Kodak Portra 400:** no data above 1 second. Any exponent for it would have to come from a non-maker source or from testing.
- **Kodak tables are sparse.** T-Max 400 has one row with an adjusted time (100 s gives 300 s); T-Max 100 has two (10 s gives 15 s, 100 s gives 200 s). The remaining long-exposure rows give only a stops figure with "Change Aperture".
- **Kodak's stops and time columns are alternatives and do not match.** For example Tri-X at 10 s: "+2 stops" or 50 s; at 100 s: "+3 stops" or 1200 s. T-Max 100 at 10 s: "+1/2 stop" or 15 s. Kodak says why: a longer time brings "more speed loss" than a wider lens. Both are transcribed as printed, and the meter follows the time; see [Points](#points).
- **Kodak Tri-X between 1/10 and 1 second:** not stated. The table jumps from "None" at 1/10 s to +1 stop at 1 s. The meter draws a straight line in log time between the two.
- **Kodak's Tri-X table is not Tri-X's own.** It is Kodak's average for most of its black-and-white films, and a measured test puts Tri-X well under it; see the film's section.
- **Kodak Tri-X graph:** exists in the sheet (legible in the Oct 2021 revision) but is a continuous curve; no values were read off it.
- **Kodak Tri-X box speed:** taken from the product name; the data sheet has no "ISO 400" speed statement for the film itself.
- **Kodak Tri-X development adjustments** (-10%, -20%, -30%) are part of the maker's correction. T-Max, Foma and Fujifilm give none.
- **Foma rows are not always equivalent.** Fomapan 400 at 1 s: 1.5x against -1 stop. Fomapan 200: 3x against -1,5; 9x against -3; 18x against -4. Foma's catalogue calls the values "approximate". The longer of the two is taken in each cell; see [Points](#points).
- **Foma threshold:** the data sheet's first column ends at 1/2 s and the next is 1 s; the catalogue says to apply corrections "when exposure time exceeds 0.5 second". Nothing is published between 1/2 and 1 second.
- **Fujifilm Acros II:** a single step (+1/2 stop from 120 to 1000 s), no figure beyond 1000 s, and no adjusted time. Fuji's statement of 2020 is word for word that of the first Acros, of 2001; whether it was measured again is not said ([`reciprocity-accuracy.md`](reciprocity-accuracy.md)).
- **Makers' tables that end early.** Rollei's tables end at 20 s (RPX 400), 30 s (RPX 100, Retro 80S, Superpan 200) or 50 s (RPX 25); Adox's at 15 s; Bergger's at 60 s; Velvia 50's at 32 s, Velvia 100's at 8 minutes and Provia 100F's at 4 minutes. Fuji marks Velvia 50 at 64 s and Provia 100F at 8 minutes "not recommended". None says what happens beyond, and beyond is where the meter shows the doubt mark.
- **Fuji's slide films: the filter.** The stops are stated with the colour filter in place, and Fuji does not give the film's share apart from the filter's. See "what the stops include" above.
- **Fuji's slide-film data sheets are old.** Their reference codes ("00.10" for Provia 100F, "05.2" for Velvia 100, "07.3" for Velvia 50) suggest dates from 2000 to 2007. They are what Fujifilm's support pages link today; whether the films made now behave as they say is unverified.
- **Kodak's colour films.** No exposure figure past 1 second, or past 10 seconds for Ektachrome E100. For E100 Kodak asks for a CC10R filter at 120 seconds and gives no exposure change with it.
- **Portra 160's no-correction limit is misprinted** as "i second". It is read as 1 second, which the same sentence says in Kodak's other colour negative sheets.
- **Rollei RPX 25's box speed** is not stated in the sheet's text, only in its development table (25/15°) and the table of all Rollei films (ISO 25).
- **Rollei's ranges.** Retro 80S's and Superpan 200's first two corrected rows are "1 – 2 sec" and "3 – 4 sec". The sheets do not say what the range depends on. The longer end is taken.
- **Rollei's and Adox's tables say nothing of how they were made**, and give no caveat. Bergger's and Fuji's are in stops, and give no time. Fuji says its stops are a lens opening; Bergger does not say what its are.
- **Verification level, 2026-12-16, the seventeen films added last.** Read from the rendered page, for every one of the seventeen: the whole reciprocity passage or table, and the box speed. That is Kodak F-4017 (Oct 2021), E-4051, E-4040, E-4046, E-7022 and E-4000; Foma's Retropan 320 soft sheet; the three Fuji data sheets, footnotes included; the five Rollei sheets; the Adox and Bergger sheets. Each agrees with the text extracted from the same file. Text extraction only: publication codes, dates and page counts, and the Tri-X 320 sheet's statement of the sizes it is sold in. Not checked: older revisions of any of these sheets, and Foma's catalogue for Retropan 320 soft.
- **Verification level, 2026-12-16, the eight films added first.** Read from the rendered page: the Ilford reciprocity document again, and the speed and long-exposure passages of the Delta 3200, Ortho Plus, XP2 Super, Kentmere Pan 100, 200 and 400 and Phoenix II sheets, with each exponent read again from the formula line enlarged; the SFX 200 sheet's box speed, and all six of its pages for the lack of a long-exposure section. Each agrees with the text extracted from the same file. Text extraction only: that the Phoenix II sheet gives no colour filter for long exposures.
- **Verification level, 2026-12-15.** Read from the rendered page: Ilford reciprocity document and all five Ilford sheets; Kodak F-4017 (Feb 2016, Oct 2021), F-4016 (Feb 2016), F-4043, E-4050 (Feb 2016); all three Foma data sheets; Fujifilm 135 bulletin. Text extraction only: Kodak F-4017 (Dec 2016), F-4016 (June 2018), E-4050 (Jan 2025); Foma catalogue; Fujifilm 120 bulletin. Text extraction dropped a table row once during this work (Tri-X 100 s row in the Feb 2016 sheet, caught on the rendered page), so the text-only items carry slightly more risk, though each matches a version that was read from the page.
- **Hosting.** `imaging.kodakalaris.com` links redirect to `business.kodakmoments.com`. Ilford's `amfile` download links, Foma's product URLs, Bergger's attachment link and the Adox PDF on `fotoimpex.com` serve PDFs directly and may change without notice.
