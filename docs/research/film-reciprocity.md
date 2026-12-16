# Film reciprocity data: makers' published figures

Collected 2026-12-15; eight more films were added on 2026-12-16. This file records, for twenty-one films, the box speed and the reciprocity-failure data that each maker publishes in its own technical documents. Nothing here is fitted, interpolated or estimated: formulas and tables are transcribed as published, for curve fitting to be done separately.

How the figures were checked: every PDF was downloaded from the maker's site on 2026-12-15 (on 2026-12-16 for the eight films added then) and the reciprocity passage was read from a rendered image of the page, unless a section says "text extraction only". No figure in this file comes from a secondary source.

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

Kodak publishes no exponent. Each black-and-white data sheet has a table "If Indicated Exposure Time Is (Seconds) / Use This Lens-Aperture Adjustment / OR This Adjusted Exposure Time (Seconds)". The two right-hand columns are alternatives. "Change Aperture" in the time column means Kodak gives no adjusted time for that row.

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
| Kodak T-Max 100 | 100 | table (3 long-exposure rows; adjusted time for 2 of them) | Kodak F-4016, June 2018 / Feb 2016 |
| Kodak T-Max 400 | 400 | table (2 long-exposure rows; adjusted time for 1 of them) | Kodak F-4043, Feb 2016 |
| Kodak Portra 400 | 400 | stops guidance (no correction to 1 s; "make tests" beyond) | Kodak E-4050, Jan 2025 / Feb 2016 |
| Fomapan 100 Classic | 100 | table (3 points) | Foma data sheet, 05/22; Foma catalogue |
| Fomapan 200 Creative | 200 | table (3 points) | Foma data sheet, 05/22; Foma catalogue |
| Fomapan 400 Action | 400 | table (3 points) | Foma data sheet, 04/23; Foma catalogue |
| Fujifilm Neopan 100 Acros II | 100 | stops guidance (+1/2 stop for 120 to 1000 s) | Fujifilm bulletins AF3-0258E (135) and AF3-0259E (120), 20.02 |

No film is "not found": every film has a maker document. Portra 400 is the one film for which the maker publishes no correction figure at all above its no-correction limit.

## Gaps and doubts

- **Ilford threshold, two maker documents disagree.** The reciprocity document (Dec 2023) says no compensation at "one second or less". The HP5 Plus, FP4 Plus and Delta 400 sheets (Nov 2018) and the Pan F Plus sheet (2026, the newest of all these documents) say adjustments start above ½ second. Only the Delta 100 sheet (Apr 2023) says 1 second. The published formula has no threshold term; raising a time between ½ and 1 second to a power above 1 gives a shorter time, not a longer one, so the formula as written only produces an increase from 1 second upward.
- **Ilford threshold in the sheets read on 2026-12-16.** Delta 3200's (Jun 2025) says "between ½ and 1/10 000 second" and, in the next sentence, "longer than 1 second". The Ortho Plus, XP2 Super, three Kentmere and Phoenix II sheets say 1 second in both sentences, as the reciprocity document does.
- **Delta 3200's box speed is a choice between two maker's figures.** Ilford measures ISO 1000 and recommends a meter setting of 3200 ("EI 3200/36"), which is the number in the film's name. 3200 is recorded here as the box speed.
- **Exponents found in one maker's document only.** SFX 200's is in the reciprocity document and not in its data sheet. Kentmere 200's and Phoenix II's are in their data sheets and not in the reciprocity document.
- **Phoenix II is a colour film,** and the only one here with an exponent. Its sheet says nothing about colour in long exposures.
- **Ilford exponents, older values not checked.** The Dec 2023 document says "Our Film Fact Sheets use graphs based on a single factor for all our films", but every fact sheet downloaded today prints the per-film exponent, matching the reciprocity document. An earlier edition of the reciprocity document (2017, `wp-content/uploads/2017/06/Reciprocity-Failure-Compensation.pdf`) now returns 404 and the web archive could not be reached, so I could not check whether its factors differed.
- **Kodak Portra 400:** no data above 1 second. Any exponent for it would have to come from a non-maker source or from testing.
- **Kodak tables are sparse.** T-Max 400 has one row with an adjusted time (100 s gives 300 s); T-Max 100 has two (10 s gives 15 s, 100 s gives 200 s). The remaining long-exposure rows give only a stops figure with "Change Aperture".
- **Kodak stops and time columns are alternatives and do not always match.** For example Tri-X at 10 s: "+2 stops" or 50 s; at 100 s: "+3 stops" or 1200 s. T-Max 100 at 10 s: "+1/2 stop" or 15 s. Both are transcribed as printed; which column to fit is a choice for the fitting step.
- **Kodak Tri-X between 1/10 and 1 second:** not stated. The table jumps from "None" at 1/10 s to +1 stop at 1 s.
- **Kodak Tri-X graph:** exists in the sheet (legible in the Oct 2021 revision) but is a continuous curve; no values were read off it.
- **Kodak Tri-X box speed:** taken from the product name; the data sheet has no "ISO 400" speed statement for the film itself.
- **Kodak Tri-X development adjustments** (-10%, -20%, -30%) are part of the maker's correction. T-Max, Foma and Fujifilm give none.
- **Foma rows are not always equivalent.** Fomapan 400 at 1 s: 1.5x against -1 stop. Fomapan 200: 3x against -1,5; 9x against -3; 18x against -4. Foma's catalogue calls the values "approximate".
- **Foma threshold:** the data sheet's first column ends at 1/2 s and the next is 1 s; the catalogue says to apply corrections "when exposure time exceeds 0.5 second". Nothing is published between 1/2 and 1 second.
- **Fujifilm Acros II:** a single step (+1/2 stop from 120 to 1000 s), no figure beyond 1000 s, and no adjusted time, so there is very little to fit.
- **Verification level, 2026-12-16.** Read from the rendered page: the Ilford reciprocity document again, and the speed and long-exposure passages of the Delta 3200, Ortho Plus, XP2 Super, Kentmere Pan 100, 200 and 400 and Phoenix II sheets, with each exponent read again from the formula line enlarged; the SFX 200 sheet's box speed, and all six of its pages for the lack of a long-exposure section. Each agrees with the text extracted from the same file. Text extraction only: that the Phoenix II sheet gives no colour filter for long exposures.
- **Verification level, 2026-12-15.** Read from the rendered page: Ilford reciprocity document and all five Ilford sheets; Kodak F-4017 (Feb 2016, Oct 2021), F-4016 (Feb 2016), F-4043, E-4050 (Feb 2016); all three Foma data sheets; Fujifilm 135 bulletin. Text extraction only: Kodak F-4017 (Dec 2016), F-4016 (June 2018), E-4050 (Jan 2025); Foma catalogue; Fujifilm 120 bulletin. Text extraction dropped a table row once during this work (Tri-X 100 s row in the Feb 2016 sheet, caught on the rendered page), so the text-only items carry slightly more risk, though each matches a version that was read from the page.
- **Hosting.** `imaging.kodakalaris.com` links redirect to `business.kodakmoments.com`. Ilford's `amfile` download links and Foma's product URLs serve PDFs directly and may change without notice.
