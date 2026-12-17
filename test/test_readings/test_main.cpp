// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cstdint>
#include <cstdio>

#include "exposure.h"
#include "sensor.h"

// The readings of a calibrated meter, held still.
//
// A meter is calibrated to one firmware: its calibration figure is what makes
// the EV that firmware works out agree with a reference. A change that moves
// the EV for the same counts from the sensor leaves every calibrated meter
// wrong by that much, with nothing on its screen to say so.
//
// So the table below has the sensor's counts in one steady light after
// another, and for each the sensitivity the reading ends at and the EV the
// meter makes of it. A change that moves any of them fails here, and stays
// failed until the table is changed on purpose, in the same commit, by the
// rule in CONTRIBUTING.md: "A change that moves a reading".
//
// test_sensor and test_exposure each test one half, a branch and a sum at a
// time. This goes the whole way, as the meter does: the counts through the
// rule for a reading (SensorReading), the light it gives through the floor
// (tooDark), and through the sum to an EV with the calibration in it
// (evFromLux). It needs no built meter.
//
// Every EV is worked by hand, further down, from the sensor maker's figures
// and the sum's constant, and none is taken from the code:
//
//   [DS] Vishay, VEML7700 data sheet, document 84286, rev. 1.8, 28-Nov-2024
//   [AN] Vishay, application note "Designing the VEML7700 Into an
//        Application", document 84323, revision 06-Mar-2025

void setUp(void) {}
void tearDown(void) {}

namespace {
// The sensitivities a reading in a steady light can end at: the nine of the
// table in docs/spec-v1.md, "The light from the sensor".
const Sensitivity kEighth25   = {Gain::Eighth,  IntegrationTime::Ms25 };
const Sensitivity kEighth50   = {Gain::Eighth,  IntegrationTime::Ms50 };
const Sensitivity kEighth100  = {Gain::Eighth,  IntegrationTime::Ms100};
const Sensitivity kQuarter100 = {Gain::Quarter, IntegrationTime::Ms100};
const Sensitivity kOne100     = {Gain::One,     IntegrationTime::Ms100};
const Sensitivity kTwo100     = {Gain::Two,     IntegrationTime::Ms100};
const Sensitivity kTwo200     = {Gain::Two,     IntegrationTime::Ms200};
const Sensitivity kTwo400     = {Gain::Two,     IntegrationTime::Ms400};
const Sensitivity kTwo800     = {Gain::Two,     IntegrationTime::Ms800};

// In the EV column: the meter gives no EV, and says "too dark", or of too
// much light "too bright".
const float kTooDark = -100.0f;
const float kTooMuch = 100.0f;

struct Row {
  uint16_t counts;          // what the sensor gives where the reading ends
  Sensitivity sensitivity;  // where the reading ends
  float calibration;        // the meter's calibration figure, in stops
  float ev;                 // what the meter makes of the light, or kTooDark
};

// The sums, for a calculator. Three figures are all there is in them:
//
//   A count   0.0042 lx at gain 2 and 800 ms, and twice that for each halving
//             of the gain or of the time ([DS] page 2; [AN] page 5, the table).
//   Bright    At gains 1/8 and 1/4 the lux by the table, x, is corrected to
//             6.0135e-13 x^4 - 9.3924e-9 x^3 + 8.1488e-5 x^2 + 1.0023 x
//             ([AN] page 5). At gains 1 and 2 nothing is corrected.
//   The EV    log2(lux) + 5.25, and the calibration figure added. Behind the
//             30 degree tube 2^EV = lux x 38.01, and log2(38.01) = 5.25
//             (docs/spec-v1.md, "Calibration").
//
// The counts, by the table:
//
//   counts   gain and time   lx a count           x
//   10 164   1/8,  25 ms       2.1504   21 856.6656
//   10 163   1/8,  25 ms       2.1504   21 854.5152
//   10 000   1/8,  25 ms       2.1504   21 504.0000
//     5001   1/8,  25 ms       2.1504   10 754.1504
//   10 000   1/8,  50 ms       1.0752   10 752.0000
//     5001   1/8,  50 ms       1.0752     5377.0752
//   10 000   1/8, 100 ms       0.5376     5376.0000
//      300   1/8, 100 ms       0.5376      161.2800
//      101   1/8, 100 ms       0.5376       54.2976
//      200   1/4, 100 ms       0.2688       53.7600
//      101   1/4, 100 ms       0.2688       27.1488
//      400   1,   100 ms       0.0672       26.8800
//      101   1,   100 ms       0.0672        6.7872
//      200   2,   100 ms       0.0336        6.7200
//      101   2,   100 ms       0.0336        3.3936
//      200   2,   200 ms       0.0168        3.3600
//      101   2,   200 ms       0.0168        1.6968
//      200   2,   400 ms       0.0084        1.6800
//      101   2,   400 ms       0.0084        0.8484
//      200   2,   800 ms       0.0042        0.8400
//       15   2,   800 ms       0.0042        0.0630
//       14   2,   800 ms       0.0042        0.0588
//
// The correction, for the eleven at gains 1/8 and 1/4: its four terms, and
// the lux, which is their sum.
//
//             x       x^4 term       x^3 term     x^2 term       x term           lux
//   21 856.6656   137 234.3869   -98 068.2224  38 927.9447  21 906.9359  100 001.0451
//   21 854.5152   137 180.3868   -98 039.2795  38 920.2851  21 904.7806   99 966.1730
//   21 504.0000   128 589.1486   -93 397.3027  37 681.8452  21 553.4592   94 427.1503
//   10 754.1504      8043.2532   -11 681.6690    9424.2299  10 778.8849   16 564.6990
//   10 752.0000      8036.8218   -11 674.6628    9420.4613  10 776.7296   16 559.3499
//     5377.0752       502.7033     -1460.2086    2356.0575    5389.4425     6787.9947
//     5376.0000       502.3014     -1459.3329    2355.1153    5388.3648     6786.4486
//      161.2800         0.0004        -0.0394       2.1196     161.6509      163.7315
//       54.2976         0.0000        -0.0015       0.2402      54.4225       54.6612
//       53.7600         0.0000        -0.0015       0.2355      53.8836       54.1176
//       27.1488         0.0000        -0.0002       0.0601      27.2112       27.2711
//
// The EV, with calibration at zero. For the eleven at gains 1 and 2 the lux is
// x as it stands.
//
//   counts   gain and time           lux   log2(lux)   + 5.25
//   10 164   1/8,  25 ms    100 001.0451     too bright: over 100 000 lx
//   10 163   1/8,  25 ms     99 966.1730     16.6092  21.8592
//   10 000   1/8,  25 ms     94 427.1503     16.5269  21.7769
//     5001   1/8,  25 ms     16 564.6990     14.0158  19.2658
//   10 000   1/8,  50 ms     16 559.3499     14.0154  19.2654
//     5001   1/8,  50 ms       6787.9947     12.7288  17.9788
//   10 000   1/8, 100 ms       6786.4486     12.7284  17.9784
//      300   1/8, 100 ms        163.7315      7.3552  12.6052
//      101   1/8, 100 ms         54.6612      5.7724  11.0224
//      200   1/4, 100 ms         54.1176      5.7580  11.0080
//      101   1/4, 100 ms         27.2711      4.7693  10.0193
//      400   1,   100 ms         26.8800      4.7485   9.9985
//      101   1,   100 ms          6.7872      2.7628   8.0128
//      200   2,   100 ms          6.7200      2.7485   7.9985
//      101   2,   100 ms          3.3936      1.7628   7.0128
//      200   2,   200 ms          3.3600      1.7485   6.9985
//      101   2,   200 ms          1.6968      0.7628   6.0128
//      200   2,   400 ms          1.6800      0.7485   5.9985
//      101   2,   400 ms          0.8484     -0.2372   5.0128
//      200   2,   800 ms          0.8400     -0.2515   4.9985
//       15   2,   800 ms          0.0630     -3.9885   1.2615
//       14   2,   800 ms          0.0588     too dark: under 15 counts
//
// The floor is on the counts: fewer than 15 at gain 2 and 800 ms are too dark
// to read (docs/spec-v1.md, "Low-light floor"). The calibration does not come
// into it, so no row here has a light too dark with a calibration figure.
//
// The top is on the light: more than 100 000 lx is too bright to read, which
// is as far as Vishay measured the sensor and fitted the correction ([AN]
// page 10, Fig. 8 and Fig. 9; docs/spec-v1.md, "The top of the range"). The
// calibration does not come into that either. The two rows at it were added
// when it became the top: until then every count at 25 ms short of 65 535
// was read, and nothing below it has moved.
//
// With calibration other than zero the figure is added: 17.9784 + 5.0 =
// 22.9784, 12.6052 + 0.8 = 13.4052 and 1.2615 - 5.0 = -3.7385.

// Each sensitivity has the counts a steady light leaves it with at both its
// ends, so the table stands on both sides of every change of sensitivity:
// 100 counts or fewer go to a more sensitive setting, where they are twice as
// many or four times, and more than 10 000 go to a shorter time, where they
// are half ([AN] page 21, Fig. 23). Two ends are not changes. At 25 ms the
// most counts are the top's, and at gain 2 and 800 ms the fewest are the
// floor's.
const Row kReadings[] = {
    {10164, kEighth25,    0.0f, kTooMuch},  // a count over the top
    {10163, kEighth25,    0.0f, 21.8592f},  // the top: the most counts that are read
    {10000, kEighth25,    0.0f, 21.7769f},  // the most at any other time: 2.1 stops of correction
    { 5001, kEighth25,    0.0f, 19.2658f},  // above the change at EV 19.3
    {10000, kEighth50,    0.0f, 19.2654f},  // and below it
    { 5001, kEighth50,    0.0f, 17.9788f},  // above the change at EV 18.0
    {10000, kEighth100,   0.0f, 17.9784f},  // and below it: full sun, corrected by 0.34 stop
    {  300, kEighth100,   0.0f, 12.6052f},  // where a meter is calibrated: EV 12 to 13
    {  101, kEighth100,   0.0f, 11.0224f},  // above the change at EV 11.0
    {  200, kQuarter100,  0.0f, 11.0080f},  // and below it
    {  101, kQuarter100,  0.0f, 10.0193f},  // above the change at EV 10.0: the last corrected
    {  400, kOne100,      0.0f,  9.9985f},  // and below it: the first that is not
    {  101, kOne100,      0.0f,  8.0128f},  // above the change at EV 8.0
    {  200, kTwo100,      0.0f,  7.9985f},  // and below it
    {  101, kTwo100,      0.0f,  7.0128f},  // above the change at EV 7.0
    {  200, kTwo200,      0.0f,  6.9985f},  // and below it
    {  101, kTwo200,      0.0f,  6.0128f},  // above the change at EV 6.0
    {  200, kTwo400,      0.0f,  5.9985f},  // and below it
    {  101, kTwo400,      0.0f,  5.0128f},  // above the change at EV 5.0
    {  200, kTwo800,      0.0f,  4.9985f},  // and below it
    {   15, kTwo800,      0.0f,  1.2615f},  // the floor: the fewest counts that are read
    {   14, kTwo800,      0.0f, kTooDark},  // and a count under it
    // Calibration other than zero: as far as it goes each way, and a likely figure.
    {10000, kEighth100,  +5.0f, 22.9784f},
    {  300, kEighth100,  +0.8f, 13.4052f},
    {   15, kTwo800,     -5.0f, -3.7385f},  // at the floor, which calibration does not move
};

// The first meter's record goes here, once a meter has been built, calibrated
// and checked (issue #7; the record is the sheet in docs/validation/). For
// each of its stations: the lux and the EV the meter showed on its diagnostics
// screen, and its calibration figure. That lux, put through evFromLux with
// that figure, must give that EV, as near as the screen's rounding of the two
// allows. The table above is what the sums say; the record will be what a
// real meter read, by the firmware it was calibrated with. Nothing is here
// yet, because no meter has been built.

// A thousandth of a stop: a hundredth of one click of the calibration row, and
// as near as sums worked to four places can be stood behind.
const float kNearEnough = 0.001f;

// A gain and an integration time, in their enums' orders: how each is written,
// and how many times the counts double from the least sensitive to it. "For
// each shorter integration time by half, the resolution value is doubled. The
// same principle is valid for the gain." ([AN] page 5)
const char* const kGainNames[] = {"1/8", "1/4", "1", "2"};
const int kGainDoublings[] = {0, 1, 3, 4};
const int kTimeMs[] = {25, 50, 100, 200, 400, 800};  // 0 to 5 doublings: its place in the list

int doublings(Sensitivity sensitivity) {
  return kGainDoublings[static_cast<int>(sensitivity.gain)] + static_cast<int>(sensitivity.time);
}

// A stand-in for the sensor in a row's steady light: what it counts when it is
// set to another sensitivity than the row's, and never more than the 65 535
// its 16 bits hold. It only has to lead the reading to the row's sensitivity,
// where the counts are the row's own.
uint16_t countsAt(const Row& row, Sensitivity sensitivity) {
  int more = doublings(sensitivity) - doublings(row.sensitivity);
  uint32_t counts = row.counts;
  counts = more >= 0 ? counts << more : counts >> -more;
  return counts > 65535 ? 65535 : static_cast<uint16_t>(counts);
}

// What a failure says: which row, what has moved, and what to do about it.
const char* moved(const Row& row, const char* what) {
  static char message[400];
  std::snprintf(message, sizeof message,
                "%d counts at gain %s and %d ms, with calibration at %+.1f: %s. This change moves "
                "a calibrated meter's readings, and nothing on the meter will say so. If it is "
                "meant to, follow \"A change that moves a reading\" in CONTRIBUTING.md. If it is "
                "not, the change is wrong",
                static_cast<int>(row.counts), kGainNames[static_cast<int>(row.sensitivity.gain)],
                kTimeMs[static_cast<int>(row.sensitivity.time)],
                static_cast<double>(row.calibration), what);
  return message;
}
}  // namespace

void test_no_reading_of_a_calibrated_meter_has_moved(void) {
  for (const Row& row : kReadings) {
    SensorReading reading;
    for (int taken = 1; !reading.take(countsAt(row, reading.sensitivity())); taken++) {
      TEST_ASSERT_TRUE_MESSAGE(taken < 100, moved(row, "the reading never ends"));
    }
    TEST_ASSERT_TRUE_MESSAGE(reading.sensitivity() == row.sensitivity,
                             moved(row, "the reading ends at another sensitivity"));
    if (row.ev == kTooDark) {
      TEST_ASSERT_TRUE_MESSAGE(tooDark(reading.lux()),
                               moved(row, "the light was too dark to read, and now it is read"));
      continue;
    }
    bool tooBright = reading.reading().kind() == Reading::Kind::TooBright;
    if (row.ev == kTooMuch) {
      TEST_ASSERT_TRUE_MESSAGE(tooBright,
                               moved(row, "the light was too bright to read, and now it is read"));
      continue;
    }
    TEST_ASSERT_FALSE_MESSAGE(tooBright,
                              moved(row, "the light was read, and now it is too bright"));
    TEST_ASSERT_FALSE_MESSAGE(tooDark(reading.lux()),
                              moved(row, "the light was read, and now it is too dark"));
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(kNearEnough, row.ev,
                                     evFromLux(reading.lux(), row.calibration),
                                     moved(row, "the EV is not the one in the table"));
  }
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_no_reading_of_a_calibrated_meter_has_moved);
  return UNITY_END();
}
