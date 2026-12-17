# Hardware research: sensors, boards and screens

<!-- SPDX-License-Identifier: CC-BY-SA-4.0 -->

Gathered on 2026-12-15, before the parts were chosen, to answer one question: which off-the-shelf sensor, board and screen suit a small light meter that reads down to about EV -2. It is kept as it was reported then. The choices it led to are in the Build table of [`docs/spec-v1.md`](../spec-v1.md).

Figures marked as estimates, as from memory, or as unverified are exactly that. Prices and stock were as listed on the day.

## What has been learned since

- **The low-light floor is higher than section 2 suggests.** Its floors assume 4 counts and ignore the sensor's dark offset. The VEML7700's typical dark offset is 3 counts, so the firmware treats anything under about 15 counts as too dark, which behind a 45° tube is about EV 0, not EV -1.7. See "Low-light floor" in the spec's known risks.
- **The choice made was the second combination below**: VEML7700, XIAO ESP32-S3 and a 0.96" SSD1306 OLED, with the TSL2591 as the fallback.
- **Nothing here has been measured on real parts yet.**

## Headline

No hobbyist sensor is proven to reach EV -2 behind a 30° baffle. TSL2591 is the only widely stocked breakout that plausibly gets there; VEML7700 (what KEKS uses) bottoms out around EV 0. An ESP32-class board is a reasonable MCU choice. None of the open-source projects I read documents its metering angle, so the optics are yours to design.

## 1. KEKS baseline

No manufacturer spec sheet was reachable; figures are from reviews and retailers.

| | KM02 | EM-01 | KM-Q |
|---|---|---|---|
| Angle | 30° [1] | 30° [2] | 30° [3] |
| EV range | "1-20", ISO unstated [1] | ~EV 0-20 at ISO 100, reviewer-measured [2] | not published |
| Aperture | f/1-f/128 [1] | f/1-f/64 [2] | f/1-f/64 [3] |
| Time | 30 s-1/8000 [1] | 30 s-1/6400 [2] | 30 s-1/6400 [3] |
| ISO | 6-102400 [1] | 50-8000 [2] | not found |
| Display | OLED | OLED | OLED |
| Battery | USB-C, ~21 h on [3] | ~20 h (box label) [2] | 120 mAh, >20 h on, >6 months standby [3] |
| Size | 42×27×15.5 mm, 29 g [3] | not found | 25.5×22×21 mm, 18.5 g [3] |

Sensor: VEML7700 per retailer listings for all three (search snippets, not a teardown). None goes past 30 s or f/128.

## 2. Sensors

EV formula: EV100 = log2(L·100/K) with K = 12.5, and sensor lux E = π·L·sin²(θ) for an acceptance cone of half-angle θ (my derivation). At 30° full angle E = 0.21·L, costing about 3.9 stops versus a bare sensor. EV -2 to 19 therefore needs 0.0066 lx to 13.8 klx at the sensor. The floors below assume 4 counts and ignore noise and window loss; a 45° cone lowers each by 1.1 EV.

| Sensor | Datasheet range | Low-end resolution | EV100 at 30° | Spectral / angular | Breakout |
|---|---|---|---|---|---|
| VEML7700 | 0-140 klx [4] | 0.0042 lx/ct [4] | -0.6 to 22 | Near-photopic; angle is a plot only | Adafruit $4.95, in stock [5] |
| TSL2591 | 188 µlx-88 klx (Adafruit; ams says only 600M:1) [6][7] | ~188 µlx | ~-5 to 21.7 | Visible+IR and IR diodes, empirical lux; "near cosine" | Adafruit $6.95, in stock [6] |
| BH1750 | 1-65535 lx [8] | 0.11 lx best case [9] | +4 to 21 | ~400-700 nm [9] | Adafruit $4.50 [8] |
| OPT3001 | 0.01-83 klx [10] | 0.01 lx | +0.6 to 21.6 | Photopic, >99% IR rejected; half-power angle 47° | Tindie/generic only, price unverified |
| OPT4001 | 312.5 µlx-83 klx or 437.5 µlx-117 klx by package [11] | 0.3-0.44 mlx | ~-4 to 22 | Photopic, IR rejecting | Tindie $20, sold out [12] |
| LTR-329 | 0.01-64 klx [13] | 0.01 lx | +0.6 to 21.2 | Visible+IR and IR | Adafruit $4.50 [13] |

All are I2C. The bright end is easy for every sensor.

- **VEML7700 sources disagree:** Adafruit quotes 0.0036 lx/ct and 120 klx; Vishay rev 1.8 says 0.0042 and 140 klx. Dark offset is typically 3 counts at maximum gain [4], which fits KEKS's EV 0-1 floor.
- **TSL2591 floor is unproven:** dark count is up to 25 counts per 100 ms at maximum gain [7], the same order as an EV -2 signal (my estimate, using the Adafruit library coefficient from memory).
- **BH1750 100 klx claim is doubted:** one analysis computes 54.6 klx at default settings [9].

## 3. Open-source projects

| Project | Sensor / MCU / display | FOV | Calibration |
|---|---|---|---|
| dimadl/lightmeter-mini [14] | TSL2591 / ESP32-S3-MINI / SSD1306 | not documented | not documented |
| mhhy2507/compact-hotshoe-lightmeter [15] | VEML7700 / ESP32-C3 / 0.96" OLED | "metering window", no angle | user compares to a reference meter, ±3 EV offset; ~4 h continuous |
| rhaamo/Teensy-light-meter [16] | TSL2591 / Teensy 3.2 / OLED | bare sensor | K fitted empirically against a DSLR on a grey card; unfinished |
| addrummond/mlm [17] | LTR-303 / EFM32 / LEDs | acrylic window | one attenuation constant |

## 4. MCU boards

| Board | Size | Charger | Deep sleep (board) | Awake, radio off |
|---|---|---|---|---|
| XIAO ESP32-S3 | 21×17.8 mm | yes | 13.4 µA measured, 14 µA Seeed [18][19] | 28 mA [18] |
| XIAO ESP32-C3 | 21×17.8 mm | yes | 41.6 µA measured, 44 µA Seeed; forums 80+ [18][20] | 17 mA [18] |
| XIAO nRF52840 | 21×17.8 mm | yes | <5 µA Seeed; forums 2.4-338 µA depending on firmware [21] | ~1-2 mA (forum, unverified) |
| QT Py ESP32-S3 | 21.7×17.8 mm | no (pads only) | ~70 µA [22] | not stated |
| Feather ESP32-S3 | 52.3×22.7 mm | yes, plus fuel gauge | ~100 µA [23] | not stated |
| RP2040 boards | n/a | varies | chip ~180 µA; Pico ~0.8 mA (forum) | not found |

The XIAO ESP32-S3 on 120 mAh gives about a year of standby, but only about 3 h of screen-on time with an OLED (my estimate), against KEKS's 20 h. nRF52840 is better on active current, not clearly better overall. RP2040 is the poor fit.

## 5. Displays (Adafruit pages)

| Display | Sunlight | Current | Price | Library |
|---|---|---|---|---|
| 1.3" SSD1306 OLED [24] | emissive, washes out (general knowledge, unverified) | ~25 mA | $19.95; generic 0.96" cheaper (unverified) | easiest |
| Sharp memory LCD 1.3" [25] | daylight readable, no backlight | 4 µA at 1 Hz | $24.95 | Adafruit, SPI; 40×39 mm board |
| 1.54" e-ink [26] | very readable, no backlight | not stated | $24.95, out of stock | Adafruit_EPD; seconds per refresh |
| 1.3" ST7789 IPS [27] | "very bright" | backlight not stated | $16.95 | Adafruit, SPI |

## Best-supported combinations

1. **TSL2591 + XIAO ESP32-S3 + 0.96" SSD1306.** Only stocked sensor plausibly reaching EV -2, and used in two reflected-light builds. Main risk: the low end is unproven (dark counts, IR-sensitive lux formula) and needs dark subtraction and low-light calibration.
2. **VEML7700 + same.** Lowest risk because KEKS proves it at 30°. Main risk: floor near EV 0, so EV -2 is missed unless the cone is widened to 45° or more.

OPT4001 is the best sensor on paper but fails "off the shelf".

Not checked: KEKS's own spec sheet, OLED/TFT/e-ink currents from datasheets, Feather nRF52840 and RP2040 board measurements, SparkFun/Pimoroni prices, and any real low-light sensor test.

## Sources

1. https://www.35mmc.com/12/09/2022/keks-km02-shoe-mount-light-meter-review/
2. https://www.35mmc.com/?p=48833
3. https://www.bhphotovideo.com/c/product/1791531-REG/keks_kekskmqbtd_km_q_light_meter_black.html/specs and https://www.bhphotovideo.com/c/product/1775223-REG/keks_kekskm02b_oled_light_meter_black.html (mostly via search snippets)
4. https://www.vishay.com/docs/84286/veml7700.pdf
5. https://www.adafruit.com/product/4162
6. https://www.adafruit.com/product/1980
7. https://cdn-shop.adafruit.com/datasheets/TSL25911_Datasheet_EN_v1.pdf
8. https://www.adafruit.com/product/4681
9. https://wolles-elektronikkiste.de/en/bh1750fvi-gy-30-302-ambient-light-sensor
10. https://www.ti.com/lit/ds/symlink/opt3001.pdf
11. https://www.ti.com/product/OPT4001
12. https://www.tindie.com/products/helmutlord/opt4001-precision-ambient-light-sensor-stemma-qt
13. https://www.adafruit.com/product/5591
14. https://github.com/dimadl/lightmeter-mini
15. https://github.com/mhhy2507/compact-hotshoe-lightmeter
16. https://github.com/rhaamo/Teensy-light-meter/blob/master/CALIBRATION.md
17. https://github.com/addrummond/mlm
18. https://www.qoitech.com/blog/esp32-s3-c3-c6-sleep-power-consumption/
19. https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/
20. https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/
21. https://wiki.seeedstudio.com/XIAO_BLE/ and https://forum.seeedstudio.com/t/sleep-current-of-xiao-nrf52840-deep-sleep-vs-light-sleep/271841
22. https://www.adafruit.com/product/5426
23. https://www.adafruit.com/product/5477
24. https://www.adafruit.com/product/938
25. https://www.adafruit.com/product/3502
26. https://www.adafruit.com/product/4196
27. https://www.adafruit.com/product/4313
