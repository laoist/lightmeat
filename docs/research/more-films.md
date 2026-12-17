# More films for 120 and 4x5: sizes, box speeds and makers' published reciprocity figures

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Collected 2026-12-16. This file records, for 34 films that might join the built-in films, whether each is sold in 120 or 4x5, its box speed, and what its maker publishes about reciprocity failure. It follows `docs/research/film-reciprocity.md`: nothing here is fitted, interpolated or estimated. Formulas and tables are transcribed as published, and the fitting is left to `tools/fit_films.py`.

How the figures were checked: every document was downloaded from the maker's own site on 2026-12-16. Each section says whether the passage on reciprocity failure was read from a rendered image of the page or by text extraction only. No figure comes from a forum, a blog, an app or a third-party chart; I did not look for any.

Since then: on 2026-12-17 the fitting this file speaks of was dropped. A built-in film now holds its maker's rows as points ([ADR 0007](../adr/0007-a-film-holds-its-makers-figures-as-points.md)), `tools/fit_films.py` became `tools/films.py`, which checks them, and a maker's stops are read as a lens opening, not turned into a time at the same metered time. Before that, seventeen of these films were built in later on 2026-12-16, twelve fitted to their makers' tables and five Kodak colour films uncorrected. Their makers' passages were read again from the rendered page for that, and the record is in `film-reciprocity.md`, with the fits. Every figure below agreed with the page. Three statements below did not:

- Rollei RPX 25's sheet does not state its box speed in its text. "25/15°" is in its development table, and "ISO 25" in the table of all Rollei films.
- The Retro 80S and Superpan 200 sheets print no graph under their tables, as rendered. The three RPX sheets do.
- The Retropan 320 soft sheet does name 4x5 inches, though not among the sizes it is sold in: its paragraph on how much film a litre of developer develops says "100 sheets of 4x5 inches".

Notation: "metered" is the time the meter indicates; "corrected" is the time the maker says to give instead. Stops are written as the maker writes them. Makers' own headings ("Schwarzschild effect", "adjusted time") appear only inside quotation marks.

## Summary

- **34 films examined**: the 30 in the candidate pool and 4 found along the way (Kentmere 200, Harman Phoenix II, Foma Ortho 400, Rollei Ortho 25 plus).
- **All 34 are sold in 120, in 4x5, or both**, going by the makers' own pages. None is 35mm only, so none is excluded on size.
- **23 have maker's figures a reciprocity correction can be made from**: 8 with a published exponent (Ilford and Harman), 10 with a table of times or multipliers (Kodak Tri-X 320, Foma, Rollei, Adox CHS 100 II), 5 with a table in stops (Fuji, Adox HR-50, Bergger).
- **11 have no maker's figure past a stated limit, or nothing at all**: five Kodak colour films ("make tests" past 1 second, or past 10 seconds for E100), Rollei Retro 400S, Rollei Infrared, Shanghai GP3 and three CineStill films. These could only be built in uncorrected, as Portra 400 already is.

## Every candidate

"Sizes" lists 120 and 4x5 only; every film here is also sold in 35mm except Tri-X 320. "Include uncorrected only" means: only if the project decides to allow more films with no correction, as it did for Portra 400.

| Film | Sizes sold | Box speed | What the maker publishes | Verdict |
|---|---|---|---|---|
| Ilford Delta 3200 | 120 | ISO 1000 measured; "recommended meter setting" 3200 | exponent 1.33 | include with figures (box speed is an open question) |
| Ilford Ortho Plus | 120, 4x5 | 80 (daylight); 40 (tungsten) | exponent 1.25 | include with figures |
| Ilford SFX 200 | 120 | 200 | exponent 1.43, in the reciprocity document only | include with figures |
| Ilford XP2 Super | 120 | 400 | exponent 1.31 | include with figures |
| Kentmere 100 | 120 | 100 | exponent 1.26 | include with figures |
| Kentmere 200 (added) | 120 | 200 | exponent 1.26, in its data sheet only | include with figures |
| Kentmere 400 | 120 | 400 | exponent 1.30 | include with figures |
| Harman Phoenix II (added) | 120 | 200 | exponent 1.31 | include with figures |
| Kodak Tri-X 320 (320TXP) | 4x5 (sheets only) | 320 | table of 3 times, shared with Tri-X 400 | include with figures |
| Kodak Portra 160 | 120, 4x5 | 160 | no correction to 1 s; "make tests" beyond | include uncorrected only |
| Kodak Portra 800 | 120 | 800 | no correction to 1 s; "make tests" beyond | include uncorrected only |
| Kodak Ektar 100 | 120, 4x5 | 100 | no correction to 1 s; "make tests" beyond | include uncorrected only |
| Kodak Ektachrome E100 | 120, 4x5 | 100 | no correction to 10 s; a colour filter at 120 s; no time figure | include uncorrected only |
| Kodak Gold 200 | 120 | 200 | no correction to 1 s; "make tests" beyond | include uncorrected only |
| Fujifilm Velvia 50 | 120 (4x5 has stopped shipping) | 50 | table of 4 rows in stops, 4 to 32 s; 64 s "not recommended" | include with figures |
| Fujifilm Velvia 100 | 120, 4x5 (not sold in the USA) | 100 | table of 3 rows in stops, 2 to 8 minutes | include with figures |
| Fujifilm Provia 100F | 120, 4x5 | 100 | one row in stops, at 4 minutes; 8 minutes "not recommended" | include with figures (very little to fit) |
| Foma Retropan 320 soft | 120, sheet | 320 | table of 3 points, the same as Fomapan 400's | include with figures |
| Foma Ortho 400 (added) | 120, sheet | 400 | table of 3 points, the same as Fomapan 400's | include with figures |
| Rollei RPX 25 | 120, 4x5 | 25 | table of 4 times | include with figures |
| Rollei RPX 100 | 120 | 100 | table of 5 times | include with figures |
| Rollei RPX 400 | 120 | 400 | table of 5 times | include with figures |
| Rollei Retro 80S | 120 | 80 | table of 6 times, two of them ranges | include with figures |
| Rollei Superpan 200 | 120 | 200 | table of 6 times, the same as Retro 80S's | include with figures |
| Rollei Ortho 25 plus (added) | 120, 4x5 | 25 | table of 5 times | include with figures |
| Rollei Retro 400S | 120 | 400 | nothing | include uncorrected only |
| Rollei Infrared | 120, 4x5 | "ISO 200/24° to 400/27°" | nothing | include uncorrected only (box speed is also unclear) |
| Adox CHS 100 II | sheet; 120 in the data sheet but "in preparation" on the web page | 100 | table of 4 times | include with figures |
| Adox HR-50 | 120, 4x5 | 50 | table of 7 rows in stops | include with figures |
| Bergger Pancro 400 | 120, 4x5 | 400 | table of 3 rows in stops | include with figures |
| Shanghai GP3 100 | 120, 4x5 | 100 | nothing | include uncorrected only |
| CineStill 800T | 120 | 800 | nothing | include uncorrected only |
| CineStill 400D | 120, 4x5 | 400 | nothing | include uncorrected only |
| CineStill 50D | 120 | 50 | nothing | include uncorrected only |

Excluded as 35mm only: none of the candidates.

---

## Ilford and Harman

All Ilford, Kentmere and Harman sheets below were read by **text extraction only**. Each exponent is printed in the extracted text as "Ta = Tm1.33" and the like, the superscript flattened; where the film is in Ilford's reciprocity document, the two agree.

**Common source**, already recorded in `film-reciprocity.md`: "Film Reciprocity Failure Compensation", HARMAN technology Limited, 1 page, <https://www.ilfordphoto.com/amfile/file/download/file/1964/product/695/> (downloaded again today; the product pages label it "Reciprocity_Failure_Compensation_v2"). Formula `Tc = Tm^P`; "Exposure times of one second or less will not require any compensation." Its table lists SFX 1.43, D3200 1.33, XP2 1.31, Ortho+ 1.25, K100 1.26, K400 1.30. It does not list Kentmere 200 or Phoenix II.

Sizes are from the Ilford shop's own listing, <https://www.ilfordphoto.com/black-white-film?product_list_limit=all>, which has a 120 product page for every film below and a sheet page for Ortho Plus only.

No film here comes with a colour-filter correction. The reciprocity document says "pulling the development may be required" for contrast, with no figure.

### Ilford Delta 3200 Professional

- **Sizes:** 120 (and 35mm). Data sheet: "120 Roll film edge numbered 1 to 19". No sheet film.
- **Box speed:** two figures, and the project has to pick one. "The recommended meter setting for DELTA 3200 Professional is EI 3200/36"; "DELTA 3200 Professional has an ISO speed rating of 1000/31° (1000ASA, 31 DIN) to daylight."
- **Exponent:** P = **1.33** (reciprocity document and data sheet agree). "The graph is based on the formulae Ta = Tm^1.33".
- **No-correction range:** the data sheet contradicts itself in one paragraph: "For exposures between ½ and 1/10 000 second, no adjustments are needed for reciprocity law failure. When exposures longer than 1 second are given, DELTA 3200 Professional ... needs to be given more exposure than indicated by a meter."
- **Sources:** "DELTA 3200 PROFESSIONAL Technical Information", footer Jun 2025 (link label "F25"), 7 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1913/product/683/>; product page <https://www.ilfordphoto.com/delta-3200-professional-120>.

### Ilford Ortho Plus

- **Sizes:** 120 and sheet, including 10.2 x 12.7 cm (4 x 5"). The sheet product page is titled "ORTHO COPY PLUS" but sells ORTHO PLUS and links the same data sheet: <https://www.ilfordphoto.com/ortho-copy-plus-product>.
- **Box speed:** "Daylight sources ISO 80/20°; Tungsten sources ISO 40/17°". "135 Cassettes are DX Coded ISO 80."
- **Exponent:** P = **1.25** (both documents agree). "The graph is based on the formulae Ta = Tm^1.25".
- **No-correction range:** "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure."
- **Sources:** "ORTHO PLUS" technical information, footer Oct 2019, 5 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1948/product/1658/>; product page <https://www.ilfordphoto.com/ortho-plus-120>.

### Ilford SFX 200

- **Sizes:** 120 (and 35mm). "SFX 200 is also available as120 roll film, edge numbered 1 to 19."
- **Box speed:** "SFX 200 has a speed rating of ISO 200/24° to daylight."
- **Exponent:** P = **1.43**, from the reciprocity document only. The SFX 200 data sheet has no "Making long exposures" section and does not mention reciprocity failure at all.
- **No-correction range:** reciprocity document: one second or less.
- **Sources:** reciprocity document above; "SFX 200 Technical Information", footer Nov 2018, 6 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1907/product/702/>; product page <https://www.ilfordphoto.com/sfx-200-120>.
- **Note:** the data sheet's advice for use with deep red filters ("bracket exposures by +/- 2 stops") is about filters, not long exposures.

### Ilford XP2 Super

- **Sizes:** 120 (and 35mm). "It is available in 120 lengths and is edge numbered 1 to 19."
- **Box speed:** "XP2 SUPER film has a speed rating of ISO 400/27° (400ASA, 27DIN, EI 400/27) to daylight."
- **Exponent:** P = **1.31** (both documents agree). "The graph is based on the formulae Ta = Tm^1.31".
- **No-correction range:** "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure."
- **Sources:** "XP2 SUPER Technical Information", footer Nov 2018, 5 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1909/product/704/>; product page <https://www.ilfordphoto.com/xp2-super-120>.
- **Note:** a black-and-white film developed in C41 colour chemistry; that changes nothing for the meter.

### Kentmere Pan 100, 200 and 400

- **Sizes:** each is sold in 120 (and 35mm). "Roll film is available in 120 lengths". No sheet film.
- **Box speed:** "KENTMERE PAN 100 has a speed rating of ISO 100/21º to daylight"; "KENTMERE PAN 200 has a speed rating of ISO 200/24º to daylight"; "KENTMERE PAN 400 has a speed rating of ISO 400/27º to daylight".
- **Exponents:** Kentmere 100 P = **1.26**; Kentmere 400 P = **1.30** (reciprocity document and data sheets agree). Kentmere 200 P = **1.26**, from its data sheet only; the reciprocity document does not list it.
- **No-correction range:** all three sheets: "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure."
- **Sources:**
  - "KENTMERE PAN 100", footer B26 (2026), 4 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1958/product/2131/>; <https://www.ilfordphoto.com/kentmere-100-120>
  - "KENTMERE PAN 200", footer Mar 2025, 4 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1966/product/2191/>; <https://www.ilfordphoto.com/kentmere-200-120>
  - "KENTMERE PAN 400", footer B26 (2026), 4 pages, <https://www.ilfordphoto.com/amfile/file/download/file/1959/product/2136/>; <https://www.ilfordphoto.com/kentmere-400-120>

### Harman Phoenix II

- **Sizes:** 120 (and 35mm). "available in 36 exposure ISO 200 DX coded cassettes ... and in 120 Roll film format".
- **Box speed:** "HARMAN Phoenix II film has a speed rating of ISO 200/24° (200ASA, 24DIN, EI 200) to daylight." The sheet adds "the film works best in the range EI 100-200".
- **Exponent:** P = **1.31**. "The graph is based on the formulae Ta = Tm^1.31".
- **No-correction range:** "For exposures between 1 and 1/10 000 second, no adjustments are needed for reciprocity law failure."
- **Sources:** "HARMAN Phoenix II Technical Information", footer Jul 2025 (link label "G25"), 5 pages, <https://www.harmanphoto.co.uk/amfile/file/download/file/1967/product/2216/>; product page <https://www.harmanphoto.co.uk/harman-phoenix-ii-120>.
- **Note:** a colour negative film, and the only colour film found whose maker publishes an exponent. Harman also lists Phoenix 125, Red 125 and Switch Azure in 120; their sheets were not opened.

---

## Kodak

Sizes are from the product pages on `kodakprofessional.com`, each of which has an "Available in" line. Only Tri-X 320 has figures; the five colour films have a no-correction limit and nothing after it.

### Kodak Tri-X 320 (320TXP)

- **Sizes:** sheets only. Data sheet: "TRI-X 320 Film (320TXP) is available in sheets on a 7-mil KODAK ESTAR Thick Base." Product page: "TRI-X 320 10 Sheets 4x5".
- **Box speed:** 320, taken from the product name ("KODAK PROFESSIONAL TRI-X 320 Film / 320TXP"). As with Tri-X 400, the sheet prints no "ISO 320" statement.
- **Published table:** the same table as Tri-X 400. F-4017 covers both films and prints one "Exposure and Development Adjustments for Long and Short Exposures" table for them. It is transcribed in full in `film-reciprocity.md`; the long-exposure rows are:

| If indicated exposure time is (seconds) | Use this lens-aperture adjustment | OR this adjusted exposure time (seconds) | AND use this development adjustment |
|---|---|---|---|
| 1 | +1 stop | 2 | -10% |
| 10 | +2 stops | 50 | -20% |
| 100 | +3 stops | 1200 | -30% |

- **Development change:** yes, as shown. No colour filter.
- **Sources:** F-4017, "KODAK PROFESSIONAL TRI-X 320 and 400 Films", "Revised 10-21", 11 pages, <https://kodakprofessional.com/sites/default/files/wysiwyg/film/f4017_trix_320400.pdf>; product page <https://kodakprofessional.com/photographers/film/black-white/kodak-professional-tri-x-films/515>.
- **Points for `tools/fit_films.py`:** `[(1, 2), (10, 50), (100, 1200)]`, identical to "Tri-X 400".
- **Verification:** sizes and name by text extraction today; the table was read from the rendered page for `film-reciprocity.md` on 2026-12-15 and not rendered again.

### Kodak Portra 160

- **Sizes:** 120 and sheets. Product page: "Available in 36 / 135 (5 packs), 120 (pro pack) 4x5, 5x7, 8x10, 12x20, 20x24".
- **Box speed:** 160 (speed table: "Daylight or Electronic Flash, None, 160").
- **Published data:** no figure past 1 second. Full wording: "No filter correction or exposure compensation is required for PORTRA 160 Film for exposures from 1/10,000 second to i second. For critical applications with longer exposure times, make tests under your conditions."
- **Note:** "to i second" is printed that way, with the letter i, in both the January 2025 and the February 2016 revisions (January 2025 read from the rendered page). The Portra 400 sheet says "1 second" in the same sentence, so 1 second is the obvious reading, but it is a reading.
- **Sources:** E-4051, "Revised 1-25", 4 pages, <https://kodakprofessional.com/sites/default/files/2025-07/e4051.pdf>; February 2016 revision <https://imaging.kodakalaris.com/sites/default/files/files/products/e4051_portra_160.pdf> (redirects to `business.kodakmoments.com`); product page <https://kodakprofessional.com/photographers/film/color/kodak-professional-portra-160-film/529>.

### Kodak Portra 800

- **Sizes:** 120 (and 35mm). Product page: "Available in 36 / 135, 120 (pro packs)". Data sheet "Sizes available": 135, 120. No sheet film.
- **Box speed:** 800 ("Daylight or Electronic Flash, None, 800").
- **Published data:** no figure past 1 second. "No filter correction or exposure compensation is required for exposures from 1⁄10,000 second to 1 second. For critical applications with longer exposure times, make tests under your conditions."
- **Sources:** E-4040, "January 2025", "Revised 1-25", 5 pages, <https://kodakprofessional.com/sites/default/files/2025-07/e4040.pdf>; product page <https://kodakprofessional.com/photographers/film/color/kodak-professional-portra-800-film/528>. Text extraction only.

### Kodak Ektar 100

- **Sizes:** 120 and sheets. Product page: "Available in 36 /135, 120 (pro pack) 4x5, 5x7, 6x7, 8x10".
- **Box speed:** 100 ("With ISO 100 speed").
- **Published data:** no figure past 1 second. "No filter correction or exposure compensation is required for exposures from 1⁄10,000 second to 1 second. For critical applications with longer exposure times, make tests under your conditions."
- **Sources:** E-4046, "Revised 1/25", 4 pages, <https://kodakprofessional.com/sites/default/files/2025-07/e4046.pdf>; product page <https://kodakprofessional.com/photographers/film/color/kodak-professional-ektar-100-film/530>. Text extraction only.

### Kodak Ektachrome E100

- **Sizes:** 120 and sheets. Product page: "Available in 35mm, 120 and 4x5, 5x7, and 8x10 Sheets".
- **Box speed:** 100 ("Daylight or Electronic Flash, None, 100").
- **Published data:** a longer no-correction range than the negative films, then a colour filter and no time figure. Full wording (read from the rendered page): "No filter correction or exposure compensation is required for exposure times from 1/10,000 to 10 seconds. At exposure times of 120 seconds, add CC10R filtration. Note: This information applies only when the films are exposed to daylight. The data are based on average emulsions rounded to the nearest 1/3 stop and assume normal, recommended processing. Use the data only as a guide. For critical applications, make tests under your conditions."
- **Colour filter:** CC10R at 120 seconds. Kodak gives no exposure increase with it and says nothing about times between 10 and 120 seconds, or beyond 120.
- **Sources:** E-4000, "August 2018", "Revised 8-18", 4 pages, <https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/e4000_ektachrome_100.pdf>; product page <https://kodakprofessional.com/photographers/film/color/kodak-professional-ektachrome-film-e100/531>. The page's "E100 FAQs" PDF (2024) does not mention reciprocity failure or long exposures.

### Kodak Gold 200

- **Sizes:** 120 (and 35mm). Product page title: "Kodak Professional Gold Film in 120 Format". Data sheet "Sizes available": 135, 120.
- **Box speed:** 200 ("Daylight or Electronic Flash, None, 200").
- **Published data:** no figure past 1 second. "You do not need to make any exposure or filter adjustments for exposure times of 1/10,000 second to 1 second. For critical applications with longer exposure times, make tests under your conditions."
- **Sources:** E-7022, "June 2023", "Revised 06-23", 4 pages, <https://kodakprofessional.com/sites/default/files/wysiwyg/pro/resources/E7022%20Gold%20tech%20sheet.pdf>; product page <https://kodakprofessional.com/photographers/film/color/kodak-professional-gold-film-120-format/514>. Text extraction only.

---

## Fujifilm

All three tables were read from the rendered page. The data sheets are old (their reference codes run from 2000 to 2007) but they are the ones Fujifilm's support pages link today. In all three the correction is a row in stops, with a colour filter beside it, and the stops are stated to include the light the filter takes.

Sizes: Fujifilm USA's pages say "Available in 35mm & 120 Format" for Velvia 50 and "Available in 35mm, 120 & Sheet" for Velvia 100 and Provia 100F. Fujifilm Japan's current price list (<https://www.fujifilm.com/jp/ja/consumer/films/negative-and-reversal/jan>) has rows for 135, 120, 4×5 sheet and 8×10 sheet for all three films.

### Fujifilm Velvia 50

- **Sizes:** 120 (and 35mm). 4x5 is still in the Japanese price list, but the Japanese lineup page says of Velvia 50 that the 4×5 and 8×10 sizes have stopped shipping ("CUT 4×5サイズ、8×10サイズは出荷終了いたしました", <https://www.fujifilm.com/jp/ja/consumer/films/negative-and-reversal>).
- **Box speed:** "Daylight ISO 50/18º".
- **No-correction range:** 1/4000 second to 1 second.
- **Published data** ("5. LONG EXPOSURE COMPENSATION"): "No exposure correction or color balance compensation is required for exposures within a shutter speed range of 1/4000 second to 1 second. However, for exposures of 4 seconds or longer, 'reciprocity law failure'-related color balance and exposure compensations are required."

| Exposure Time (sec.) | 1/4000 to 1 | 4 | 8 | 16 | 32 | 64 |
|---|---|---|---|---|---|---|
| Color Compensating Filters | None | 5M | 7.5M | 10M | 12.5M | Not recommend |
| Exposure Corrections* | None | +1/3 stop | +1/2 stop | +2/3 stop | +1 stop | Not recommend |

  Footnote: "* Exposure correction values when using a filter relative to unfiltered exposure results. A "+" followed by a number indicates the required increase in the lens opening." Note below: "The above figures are based on the use of standard processing for films with average emulsions. These figures should therefore be used as a rough guide only."
- **Colour filter:** yes, magenta, growing with time. Nothing is published between 1 and 4 seconds. At 64 seconds the film is "not recommend[ed]".
- **Source:** "FUJICHROME Velvia 50 Professional [RVP50]" data sheet, "Ref. No. AF3-0221E2 (KAMIQ-07.3-FP)", 8 pages, <https://asset.fujifilm.com/www/us/files/2020-03/742f83fe2440fce58fbcc08f7370a7e6/AF3-0221E2Velvia50PIB.pdf>, linked from <https://www.fujifilm.com/us/en/business/professional-photography/film/velvia-50/support>.
- **Points for `tools/fit_films.py`** (stops turned into times, as the tool already does for T-Max 400): `[(4, 4 * 2 ** (1 / 3)), (8, 8 * 2 ** (1 / 2)), (16, 16 * 2 ** (2 / 3)), (32, 64)]`.

### Fujifilm Velvia 100

- **Sizes:** 120 and 4x5 in Fujifilm Japan's price list. **Not sold in the USA**: Fujifilm USA's page says "Fujifilm will discontinue FUJICHROME Velvia 100 Professional film in the U.S. effective immediately (July 6, 2021)", because of a US rule on a chemical in the film (<https://www.fujifilm.com/us/en/business/professional-photography/film/velvia-100>).
- **Box speed:** "Daylight ISO 100/21°".
- **No-correction range:** 1/4000 second to 1 minute.
- **Published data** ("6. LONG AND MULTIPLE EXPOSURE COMPENSATION"): "No exposure correction or color balance compensation is required for exposures within a shutter speed range of 1/4000 second to 1 minute. However, for exposures of 2 minutes or longer, 'reciprocity law failure'-related color balance and exposure compensations are required."

| Exposure Time | 1/4000 sec. – 1 min. | 2 min. | 4 min. | 8 min. |
|---|---|---|---|---|
| Color Compensating Filter | None | 2.5M | 2.5M | 2.5M |
| Exposure Corrections* | None | + 1/3 stop | + 1/2 stop | + 2/3 stop |

  Footnote: the same wording as Velvia 50's.
- **Colour filter:** yes, 2.5M throughout. Nothing is published between 1 and 2 minutes or past 8 minutes.
- **Source:** "FUJICHROME Velvia 100 Professional [RVP100]" data sheet, "Ref. No. AF3-202E (EIGI-05.2-FG(HB) • 5-1)", 8 pages, <https://asset.fujifilm.com/www/us/files/2020-03/0a569e6e2a9921af89a81a75a526611c/AF3-202E.pdf>, linked from <https://www.fujifilm.com/us/en/business/professional-photography/film/velvia-100/support>.
- **Points for `tools/fit_films.py`:** `[(120, 120 * 2 ** (1 / 3)), (240, 240 * 2 ** (1 / 2)), (480, 480 * 2 ** (2 / 3))]`.

### Fujifilm Provia 100F

- **Sizes:** 120 and 4x5 (Fujifilm USA: "35mm, 120 & Sheet"; Japan's price list has 120 and 4×5 rows).
- **Box speed:** "Daylight ISO 100/21°".
- **No-correction range:** 1/4000 to 128 seconds.
- **Published data** ("5. LONG AND MULTIPLE EXPOSURE COMPENSATION"): "No exposure correction or color balance compensation is required for exposures within a 1/4000 to 128 seconds shutter speed range. However, for exposures of 128 seconds or longer, reciprocity-failure related color balance and exposure compensations are required."

| Exposure time | 1/4000 – 128 sec. | 4 min. | 8 min. |
|---|---|---|---|
| Color Compensating Filter | None | 2.5G | Not Recommended |
| Exposure Corrections* | None | +1/3 stop | Not Recommended |

  Footnote: "* Exposure correction values include filter exposure factors. These values are added to unfiltered exposure meter readings. "+" followed by number = required increase in lens opening."
- **Colour filter:** yes, 2.5G at 4 minutes. One correction figure in all, and nothing between 128 seconds and 4 minutes.
- **Source:** "FUJICHROME PROVIA 100F Professional [RDP III]" data sheet, "Ref. No. AF3-036E (EIGI-00.10-HB•5-4)", 6 pages, <https://asset.fujifilm.com/www/us/files/2020-03/dc6e1c21c643f82b7fb393cef94d524a/Provia100FAF3-036E.pdf>, linked from <https://www.fujifilm.com/us/en/business/professional-photography/film/provia-100f/support>.
- **Points for `tools/fit_films.py`:** the maker gives one: no correction to 128 s, and `(240, 240 * 2 ** (1 / 3))`. How one step becomes points is a choice the project already made once, for Acros II; it is not made here.

---

## Foma

Both tables were read from the rendered page. They are the same four-column table as in the Fomapan sheets, and both films carry exactly Fomapan 400's figures. Neither sheet gives a colour filter or a development change.

Sizes: each sheet lists 120 and sheet film. Neither names 4x5 as a sheet size: Retropan's says "in different sizes", Ortho 400's says only "sheet film". **4x5 itself is unverified.**

### Foma Retropan 320 soft

- **Sizes:** "120 rollfilm 60 mm wide, exclusively on a 120 spool"; "sheet film (for large-format cameras) in different sizes, in a box of 50 sheets"; and 35mm.
- **Box speed:** "ISO 320/26°, 26° ČSN".
- **No-correction range:** 1/1000 to 1/2 second.
- **Published table** ("Schwarzschild effect"):

| Exposure (seconds) | 1/1000–1/2 | 1 | 10 | 100 |
|---|---|---|---|---|
| Lengthening of exposure | 1x | 1.5x | 6x | 8x |
| Correction of aperture number | 0 | -1 | -2.5 | -3 |

- **Source:** "RETROPAN 320 soft" data sheet, footer "FOMA 09/19", 1 page, <https://www.foma.cz/en/retropan320> (serves the PDF directly), linked from <https://www.foma.cz/en/catalogue-retropan-320-soft-detail-1767>.
- **Points for `tools/fit_films.py`:** `[(1, 1.5), (10, 60), (100, 800)]`, identical to "Fomapan 400".

### Foma Ortho 400

- **Sizes:** "120 rollfilm 60 mm wide, exlusively on a 120 spool"; "sheet film"; and 35mm.
- **Box speed:** "ISO 400/27°, 27° ČSN" ("The nominal optical sensitivity of the film is ISO 400/27°").
- **No-correction range:** 1/1000 to 1/2 second.
- **Published table** ("Schwarzschild effect"): the same figures as Retropan 320 above: 1 s 1.5x (-1), 10 s 6x (-2.5), 100 s 8x (-3).
- **Source:** "FOMA Ortho 400" data sheet, footer "FOMA 01/25", 1 page, <https://www.foma.cz/en/fomaortho> (serves the PDF directly), linked from <https://www.foma.cz/en/catalogue-foma-ortho-400-detail-1875>. The PDF's metadata title is "FOMAPAN 400".
- **Points for `tools/fit_films.py`:** `[(1, 1.5), (10, 60), (100, 800)]`.

---

## Rollei

Sources are the brand's own site, `rolleianalog.com`. Every data sheet is six pages, carries the code "R210701" on each page (PDF metadata: created 21 July 2021), and has the same page 5, "All Rollei films at a glance", which gives each film's box speed and sizes. That page lists 120 for all eight films, and sheet film for three: RPX 25 ("4 × 5 inch | 25 sh."), Ortho 25 plus ("4 × 5 inch", "5 × 7 inch", "8 × 10 inch") and Infrared ("4 × 5 inch | 25 sh.").

Six sheets have a table headed "Schwarzschild effect" with columns "At" and "Effective exposure". Each was read from the rendered page (Superpan 200's last row by text extraction). The table has no caption, no caveat, no colour filter and no development change. Each sheet also prints a small graph under the table; no values were read off it.

### Rollei RPX 25

- **Sizes:** 120, 4x5, and 35mm. **Box speed:** ISO 25/15°.

| At | Effective exposure |
|---|---|
| 1/1000 – 1 sec | – |
| 2 sec | 3 sec |
| 10 sec | 20 sec |
| 20 sec | 50 sec |
| 50 sec | 180 sec |

- **Source:** <https://www.rolleianalog.com/wp-content/uploads/2021/07/RPX25_Data-Sheet_EN_R210701.pdf>; product page <https://www.rolleianalog.com/products/rollei-rpx-25/?lang=en>.
- **Points for `tools/fit_films.py`:** `[(2, 3), (10, 20), (20, 50), (50, 180)]`.

### Rollei RPX 100

- **Sizes:** 120 and 35mm. **Box speed:** "nominal sensitivity of ISO 100/21°".

| At | Effective exposure |
|---|---|
| 1/1000 – 1 sec | – |
| 2 sec | 3 sec |
| 5 sec | 8 sec |
| 10 sec | 25 sec |
| 20 sec | 75 sec |
| 30 sec | 150 sec |

- **Source:** <https://www.rolleianalog.com/wp-content/uploads/2021/07/RPX100_Data-Sheet_EN_R210701.pdf>.
- **Points for `tools/fit_films.py`:** `[(2, 3), (5, 8), (10, 25), (20, 75), (30, 150)]`.

### Rollei RPX 400

- **Sizes:** 120 and 35mm. **Box speed:** "nominal sensitivity of ISO 400/27°".

| At | Effective exposure |
|---|---|
| 1/1000 – 1/2 sec | – |
| 1 sec | 2 sec |
| 5 sec | 10 sec |
| 10 sec | 30 sec |
| 15 sec | 55 sec |
| 20 sec | 80 sec |

- **Source:** <https://www.rolleianalog.com/wp-content/uploads/2021/07/RPX400_Data-Sheet_EN_R210701.pdf>.
- **Points for `tools/fit_films.py`:** `[(1, 2), (5, 10), (10, 30), (15, 55), (20, 80)]`.

### Rollei Retro 80S and Rollei Superpan 200

The two sheets print the same table.

- **Sizes:** each in 120 and 35mm. **Box speeds:** Retro 80S "nominal sensitivity of ISO 80/20°"; Superpan 200 "nominal sensitivity of ISO 200/24°".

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
- **Points for `tools/fit_films.py`:** `[(4, 8), (8, 24), (15, 60), (30, 180)]` are exact. The first two rows are ranges ("1 – 2 sec" at 1 s, "3 – 4 sec" at 2 s); which value to give the tool for them, if any, is a choice for the fitting step.

### Rollei Ortho 25 plus

- **Sizes:** 120, sheet (4x5, 5x7, 8x10), and 35mm. **Box speed:** "nominal sensitivity of ISO 25/15°".

| At | Effective exposure |
|---|---|
| 1/1000 – 1 sec | – |
| 5 sec | 7,5 sec |
| 10 sec | 20 sec |
| 20 sec | 50 sec |
| 30 sec | 75 sec |
| 40 sec | 100 sec |

- **Source:** <https://www.rolleianalog.com/wp-content/uploads/2021/07/Ortho25_Data-Sheet_EN_R210701.pdf>; product page <https://www.rolleianalog.com/products/rollei-ortho-25-plus/?lang=en>.
- **Points for `tools/fit_films.py`:** `[(5, 7.5), (10, 20), (20, 50), (30, 75), (40, 100)]` ("7,5" is a decimal comma).

### Rollei Retro 400S

- **Sizes:** 120 and 35mm. **Box speed:** "nominal sensitivity of ISO 400/27°".
- **Published data:** nothing. The data sheet has no "Schwarzschild effect" table and no mention of reciprocity failure or long exposures (text extraction).
- **Source:** <https://www.rolleianalog.com/wp-content/uploads/2021/07/Retro400S_Data-Sheet_EN_R210701.pdf>.

### Rollei Infrared

- **Sizes:** 120, 4x5, and 35mm (product page: "Available Sizes 35mm 120 Roll Film 35 mm Bulk Ware Sheet Film | 4×5"").
- **Box speed:** unclear. The sheet says "a nominal sensitivity of ISO 200/24°-400/27°"; the comparison page and the product page's fact sheet say 400.
- **Published data:** nothing, as for Retro 400S (text extraction).
- **Source:** <https://www.rolleianalog.com/wp-content/uploads/2021/07/INFRARED_Data-Sheet_EN_R210701.pdf>; product page <https://www.rolleianalog.com/rollei-infrared/?lang=en>.
- **Note:** the film has a product page and a data sheet but is missing from the site's product list at <https://www.rolleianalog.com/products/?lang=en>. Whether it is still made is unverified.

---

## Adox

Both data sheets are PDFs hosted on `fotoimpex.com`, and are the ones Adox's own product pages link as the film's data sheet. Both tables were read from the rendered page. Neither gives a colour filter or a development change with long exposures.

### Adox CHS 100 II

- **Sizes:** sheet film for certain; 120 is in doubt. The data sheet (July 2024) lists "Kleinbildfilm 135/36", "Rollfilm 120" and "Planfilm in allen Formaten bis 20x24"" (sheet film in all sizes up to 20x24"). Adox's English product page says "Medium format 120 film in preparation (no release date at present)" and "Sheetfilms in all sizes up to 20x24"".
- **Box speed:** "Speed: ISO 100/21°".
- **No-correction range:** up to 1 second.
- **Published table:**

| | |
|---|---|
| Reciprocity failure: | up to 1 sec. no correction necessary |
| 2 sec: | 1,5x (3 sec) |
| 4 sec: | 2x ( 8 sec) |
| 8 sec: | 2,5x (20 sec) |
| 15 sec: | 3x (45 sec) |

- **Source:** "CHS 100 TYPE II Datasheet", footer "11. Juli 2024", 2 pages, <https://www.fotoimpex.com/shop/images/products/media/44450_4_PDF-Datenblatt.pdf>, linked from <https://www.adox.de/films/chs100ii-en/>.
- **Points for `tools/fit_films.py`:** `[(2, 3), (4, 8), (8, 20), (15, 45)]`.

### Adox HR-50

- **Sizes:** "ADOX modifys this film from the master roll and confections it to 35mm, 120 and sheets (4x5)."
- **Box speed:** "ISO: 50/17°".
- **No-correction range:** not stated. The first row is already at 1/2 second.
- **Published table** ("Reciprocity failure:"), in stops only:

| Time | Correction |
|---|---|
| 1/2" | +1/3d Stop |
| 1" | +1/3rd Stop |
| 2" | +1/2 Stop |
| 4" | +1/2 Stop |
| 8" | +2/3rds Stop |
| 15" | +1 Stop |
| 30" | +1 1/3rd Stop |

- **Source:** "HR-50 Datasheet", footer "20. Nov. 2018", 2 pages, <https://www.fotoimpex.com/shop/images/products/media/63360_5_PDF-Datasheet.pdf>, linked from <https://www.adox.de/hr50-en/>.
- **Points for `tools/fit_films.py`** (stops turned into times): `[(0.5, 0.5 * 2 ** (1 / 3)), (1, 2 ** (1 / 3)), (2, 2 * 2 ** (1 / 2)), (4, 4 * 2 ** (1 / 2)), (8, 8 * 2 ** (2 / 3)), (15, 30), (30, 30 * 2 ** (4 / 3))]`.

---

## Others

### Bergger Pancro 400

- **Sizes:** data sheet: "Rolls : 135 / 120; Sheets : 4x5 / 5x7 / 13x18 / 8x10". On 2026-12-16 Bergger's own shop offered the sheets in 4 x 5 inch and showed the 120 roll as out of stock ("Rupture de stock").
- **Box speed:** "Black & white film ISO 400/27°"; "Sensitivity : ISO 400".
- **No-correction range:** shorter than one second.
- **Published data** ("Long exposure corrections", read from the rendered page): "BERGGER Pancro400 exhibits no reciprocity failures for exposures shorter than one second. For longer exposure times, please follow the table below."

| Theorical exposure time | Correction (f - stop) |
|---|---|
| <1s | - |
| 1s | + 0,5 |
| 10 s | +1 |
| 60 s | +2 |

- **Colour filter or development change:** none given.
- **Source:** "BERGGER Pancro400 Datasheet", "January 2017", 5 pages, <https://bergger.com/fr/index.php?controller=attachment&id_attachment=4> (English; `id_attachment=5` is the French one), linked from <https://bergger.com/fr/pellicules-photos-et-plans-films/bergger-pancro-400-rouleau-120.html>.
- **Points for `tools/fit_films.py`** (stops turned into times): `[(1, 2 ** 0.5), (10, 20), (60, 240)]`.

### Shanghai GP3 100

- **Sizes:** 120 and 4x5 (the maker's site has a page for each: <https://www.shjcfilm.com/gp3-100-120>, <https://www.shjcfilm.com/gp3-100-4x5>), and 35mm. The site also lists a GP3 400 in 120 and 220.
- **Box speed:** "100 ISO".
- **Published data:** nothing. The product pages are a few lines each ("Extra fine grain and high contrast offer a retro look..."), link no data sheet, and do not mention reciprocity failure. **I could not find a maker's source.** Whether a leaflet in the box has figures is unverified.

### CineStill 800T, 400D and 50D

- **Sizes** (from the maker's shop, <https://cinestillfilm.com>): 800Tungsten in 120 and 35mm; 400Dynamic in 120, 4x5 (25 sheets) and 35mm; 50Daylight in 120 and 35mm.
- **Box speeds:** 800T: "Treat this film as a high speed 800 ISO film for C-41 processing". 400D: "a base sensitivity of ISO 400". 50D: "an EI 50/18° speed daylight balanced (5500K) color negative motion picture film stock for still photography".
- **Published data:** nothing. The three product descriptions, the FAQ page and the resources page do not mention reciprocity failure or long exposures. **I could not find a maker's source.**
- **Note:** CineStill's resources page links two Kodak motion-picture data sheets (VISION3 500T 5219 and VISION3 50D 5203) under "Additional technical links". Those are another maker's documents for another product, they were not opened, and nothing here relies on them.

---

## Recommended shortlist

Twenty films, ordered by how solid the maker's data is. Names are for the meter's screen: at most 11 characters, and unique among these and the 13 built-in films.

**No proposed name sorts before "Acros II".** The names that would are the CineStill ones if written as on the box ("800T", "400D", "50D" start with a digit), which is why "Cine 800T" and so on are proposed further down.

| # | Screen name | Film | Sizes | Box speed | Maker's data |
|---|---|---|---|---|---|
| 1 | `XP2 Super` | Ilford XP2 Super | 120 | 400 | exponent 1.31, in both Ilford documents |
| 2 | `Kentmere100` | Kentmere Pan 100 | 120 | 100 | exponent 1.26, in both |
| 3 | `Kentmere400` | Kentmere Pan 400 | 120 | 400 | exponent 1.30, in both |
| 4 | `Ortho+` | Ilford Ortho Plus | 120, 4x5 | 80 | exponent 1.25, in both |
| 5 | `Delta 3200` | Ilford Delta 3200 | 120 | 3200 or 1000 | exponent 1.33, in both; box speed to be decided |
| 6 | `Kentmere200` | Kentmere Pan 200 | 120 | 200 | exponent 1.26, data sheet only |
| 7 | `Phoenix II` | Harman Phoenix II | 120 | 200 | exponent 1.31, data sheet only |
| 8 | `SFX 200` | Ilford SFX 200 | 120 | 200 | exponent 1.43, reciprocity document only |
| 9 | `Tri-X 320` | Kodak Tri-X 320 | 4x5 | 320 | 3 times, to 100 s; same table as the built-in Tri-X 400 |
| 10 | `RPX 100` | Rollei RPX 100 | 120 | 100 | 5 times, to 30 s |
| 11 | `RPX 400` | Rollei RPX 400 | 120 | 400 | 5 times, to 20 s |
| 12 | `RPX 25` | Rollei RPX 25 | 120, 4x5 | 25 | 4 times, to 50 s |
| 13 | `CHS 100 II` | Adox CHS 100 II | sheet (120 in doubt) | 100 | 4 times, to 15 s |
| 14 | `Retro 80S` | Rollei Retro 80S | 120 | 80 | 6 times, to 30 s; two are ranges |
| 15 | `Superpan200` | Rollei Superpan 200 | 120 | 200 | the same table as Retro 80S |
| 16 | `Retropan320` | Foma Retropan 320 soft | 120, sheet | 320 | 3 points Foma calls approximate; same as Fomapan 400 |
| 17 | `Pancro 400` | Bergger Pancro 400 | 120, 4x5 | 400 | 3 rows in stops, to 60 s |
| 18 | `Velvia 50` | Fujifilm Velvia 50 | 120 | 50 | 4 rows in stops, with a colour filter; stops at 32 s |
| 19 | `Velvia 100` | Fujifilm Velvia 100 | 120, 4x5 | 100 | 3 rows in stops, with a colour filter; not sold in the USA |
| 20 | `Provia 100F` | Fujifilm Provia 100F | 120, 4x5 | 100 | one row in stops, at 4 minutes |

Three more have maker's figures and are left off only to keep the list near twenty; their data is as good as rows 10 to 16:

| Screen name | Film | Sizes | Box speed | Maker's data |
|---|---|---|---|---|
| `HR-50` | Adox HR-50 | 120, 4x5 | 50 | 7 rows in stops, to 30 s |
| `Ortho 25+` | Rollei Ortho 25 plus | 120, 4x5 | 25 | 5 times, to 40 s |
| `Foma Ortho` | Foma Ortho 400 | 120, sheet | 400 | 3 points; same as Fomapan 400 |

Names for the eleven with no figures, should the project build them in uncorrected:

| Screen name | Film | Sizes | Box speed |
|---|---|---|---|
| `Portra 160` | Kodak Portra 160 | 120, 4x5 | 160 |
| `Portra 800` | Kodak Portra 800 | 120 | 800 |
| `Ektar 100` | Kodak Ektar 100 | 120, 4x5 | 100 |
| `E100` | Kodak Ektachrome E100 | 120, 4x5 | 100 |
| `Gold 200` | Kodak Gold 200 | 120 | 200 |
| `Retro 400S` | Rollei Retro 400S | 120 | 400 |
| `Rollei IR` | Rollei Infrared | 120, 4x5 | 400 or 200 |
| `GP3 100` | Shanghai GP3 100 | 120, 4x5 | 100 |
| `Cine 800T` | CineStill 800T | 120 | 800 |
| `Cine 400D` | CineStill 400D | 120, 4x5 | 400 |
| `Cine 50D` | CineStill 50D | 120 | 50 |

Notes on the names:

- "Kentmere 100", "Retropan 320" and "Superpan 200" are each 12 characters with the space. The proposal drops the space. Shorter alternatives: "Kent 100" / "Kent 200" / "Kent 400", "Retropan", "Superpan".
- "Ortho+" follows "FP4+", "HP5+" and "Pan F+", and is how Ilford's own reciprocity document writes it. With Rollei's and Foma's ortho films also in the list, "Ortho Plus" (10) may be clearer.
- "E100" is what the box and the edge print say; "Ektachrome" (10) is the alternative.

## Open questions for the project owner

1. **More uncorrected films?** The films people most often shoot in 120 and 4x5 colour (Portra 160, Portra 800, Ektar 100, Gold 200, E100, the CineStill films) have no maker's figure to correct with. Portra 400 is already built in uncorrected. Is that a precedent to repeat eleven times, or an exception?
2. **Delta 3200's box speed.** Ilford measures it at ISO 1000 and tells you to set the meter to 3200. The glossary says box speed is "the ISO the manufacturer gives a film". Which is it for this film?
3. **Ortho Plus** is 80 in daylight and 40 under tungsten; the meter has one box speed per film. 80?
4. **`tools/fit_films.py` fits two or three points.** With any other number it uses only the first and last. The Rollei and Adox tables have four to seven rows. Does the tool grow, or are three rows chosen from each table, and if so by what rule?
5. **Tables in stops** (Fuji, HR-50, Pancro 400). The tool already turns one such row into a time, for T-Max 400. Is that the rule for whole tables?
6. **Fuji's stops include the light a colour filter takes**, and the filter is part of the maker's correction. The meter corrects time only. Is a time correction that assumes a filter the user may not have fitted acceptable, and does it need saying anywhere?
7. **Makers' upper limits.** Velvia 50 is "not recommend[ed]" at 64 seconds and Provia 100F at 8 minutes; Rollei's tables end at 20 to 50 seconds and Adox's at 15 or 30. A threshold and an exponent carry on past the last row. That is already true of the built-in films, but these tables end much sooner.
8. **Ranges in a maker's table.** Retro 80S and Superpan 200 give "1 – 2 sec" and "3 – 4 sec" for their first two rows. Low end, high end, middle, or leave the rows out?
9. **Provia 100F has one figure**, like Acros II. Is the Acros II treatment (a ramp either side of the step) the rule for single-step films?
10. **Films that share a table.** Tri-X 320 has Tri-X 400's; Retropan 320 and Foma Ortho 400 have Fomapan 400's; Superpan 200 has Retro 80S's. They would get identical numbers. Fine, or a sign some of them are not worth a place on the knob?
11. **Exponents found in one Ilford document only.** SFX 200's is in the reciprocity document but not its data sheet; Kentmere 200's and Phoenix II's are in their data sheets but not the reciprocity document. Good enough?
12. **Films that are hard to buy.** Velvia 100 is not sold in the USA; Velvia 50 sheets have stopped shipping; CHS 100 II in 120 is "in preparation" on Adox's page; Pancro 400 in 120 was out of stock at Bergger; Rollei Infrared is off Rollei's product list. Does availability matter for a built-in film?
13. **How long a list is still pleasant to turn through?** Twenty more makes 33 built-in films and four custom ones on one knob.
14. **Tri-X 320's development change** (-10%, -20%, -30%) is part of Kodak's correction, as it is for Tri-X 400. Nothing new, but it now applies to a sheet film, where developing one exposure differently is practical.

## Gaps and doubts

- **Verification level.** Read from the rendered page: all three Fuji tables; both Foma tables; the six Rollei tables (Superpan 200's last row by text only); both Adox tables; the Bergger table; the Kodak E100 and Portra 160 passages. Text extraction only: every Ilford, Kentmere and Harman sheet; Kodak Ektar 100, Portra 800 and Gold 200; the Rollei Retro 400S and Infrared sheets (where the finding is that a section is absent). The earlier research found text extraction once dropped a table row, so the text-only items carry slightly more risk.
- **Old Fuji documents.** The three Fuji data sheets date from 2000 to 2007. They are what Fujifilm links today, but whether the films made now still behave as those sheets say is unverified.
- **Foma sheet sizes.** 4x5 is not named for Retropan 320 or Ortho 400 in Foma's documents.
- **Rollei Infrared.** Whether it is still made is unverified, and its box speed is given as a range.
- **Availability.** Sizes come from makers' pages and data sheets as they stood on 2026-12-16. Apart from the notes above, I did not check whether anything is actually on shelves.
- **Shanghai GP3 and CineStill.** Nothing found on the makers' sites. That is a finding about their sites, not proof that no maker's figure exists anywhere.
- **Not examined.** Harman Phoenix 125, Red 125 and Switch Azure; Kodak T-Max P3200; Shanghai GP3 400; Adox CMS 20 II and Scala 50; any film not named in this file.
- **Portra 160's no-correction limit** is printed "to i second".
- **Ilford's threshold.** The doubt recorded in `film-reciprocity.md` (½ second in some data sheets, 1 second in the reciprocity document) applies here to Delta 3200, whose sheet uses both in one paragraph. The other Ilford, Kentmere and Harman sheets read today say 1 second.
- **Hosting.** Ilford's and Harman's `amfile` links, Foma's product URLs, Bergger's attachment links and the Adox PDFs on `fotoimpex.com` serve files directly and may change without notice.
