// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <cmath>
#include <initializer_list>
#include <iterator>
#include <vector>

#include "sensor.h"

// How the meter takes the light from its sensor, a Vishay VEML7700, against
// the maker's own figures. Every expected value here is typed from one of:
//
//   [DS] Vishay, VEML7700 data sheet, document 84286, rev. 1.8, 28-Nov-2024
//   [AN] Vishay, application note "Designing the VEML7700 Into an
//        Application", document 84323, revision 06-Mar-2025
//
// or is a sum worked by hand from them in the comment above its test.

void setUp(void) {}
void tearDown(void) {}

namespace {
const Gain kGains[] = {Gain::Two, Gain::One, Gain::Quarter, Gain::Eighth};
const IntegrationTime kTimes[] = {IntegrationTime::Ms800, IntegrationTime::Ms400,
                                  IntegrationTime::Ms200, IntegrationTime::Ms100,
                                  IntegrationTime::Ms50,  IntegrationTime::Ms25};

// [AN] page 5, the table "Resolution and maximum detection range", its left
// half, "Typical resolution (lx / cnt)", as printed: a row for each
// integration time from 800 ms down to 25 ms, and a column for each gain,
// 2, 1, 1/4 and 1/8.
const float kTable[6][4] = {
    {0.0042f, 0.0084f, 0.0336f, 0.0672f},  // 800 ms
    {0.0084f, 0.0168f, 0.0672f, 0.1344f},  // 400 ms
    {0.0168f, 0.0336f, 0.1344f, 0.2688f},  // 200 ms
    {0.0336f, 0.0672f, 0.2688f, 0.5376f},  // 100 ms
    {0.0672f, 0.1344f, 0.5376f, 1.0752f},  //  50 ms
    {0.1344f, 0.2688f, 1.0752f, 2.1504f},  //  25 ms
};

// The sensitivities, by the names the tests use.
const Sensitivity kEighth25   = {Gain::Eighth,  IntegrationTime::Ms25 };
const Sensitivity kEighth50   = {Gain::Eighth,  IntegrationTime::Ms50 };
const Sensitivity kEighth100  = {Gain::Eighth,  IntegrationTime::Ms100};
const Sensitivity kQuarter100 = {Gain::Quarter, IntegrationTime::Ms100};
const Sensitivity kOne100     = {Gain::One,     IntegrationTime::Ms100};
const Sensitivity kTwo100     = {Gain::Two,     IntegrationTime::Ms100};
const Sensitivity kTwo200     = {Gain::Two,     IntegrationTime::Ms200};
const Sensitivity kTwo400     = {Gain::Two,     IntegrationTime::Ms400};
const Sensitivity kTwo800     = {Gain::Two,     IntegrationTime::Ms800};

// A stand-in for the sensor in a steady light: what it counts at a
// sensitivity, by the table above, and never more than the 65 535 its 16 bits
// hold. The light is in lux by the table, before any correction.
struct SteadyLight {
  float lux;
  uint16_t operator()(Sensitivity sensitivity, int) const {
    for (int time = 0; time < 6; time++) {
      for (int gain = 0; gain < 4; gain++) {
        if (!(sensitivity == Sensitivity{kGains[gain], kTimes[time]})) continue;
        float counts = std::round(lux / kTable[time][gain]);
        return counts > 65535.0f ? 65535 : static_cast<uint16_t>(counts);
      }
    }
    return 0;
  }
};

// A stand-in for the sensor in a light that changes: the counts it gives, one
// after another, whatever it is set to. The last of them is given from then
// on.
struct Counts {
  std::vector<uint16_t> counts;
  uint16_t operator()(Sensitivity, int nth) const {
    int last = static_cast<int>(counts.size()) - 1;
    return counts[nth < last ? nth : last];
  }
};

struct Taken {
  std::vector<Sensitivity> at;  // each sensitivity the sensor was set to, in order
  float lux;
};

// Takes one reading from a stand-in sensor: sets it as the rule asks, and
// hands the rule its counts, until the rule has the light.
template <class Sensor>
Taken take(const Sensor& sensor) {
  SensorReading reading;
  Taken taken{};
  for (int nth = 0; nth < 1000; nth++) {
    taken.at.push_back(reading.sensitivity());
    if (reading.take(sensor(reading.sensitivity(), nth))) {
      taken.lux = reading.lux();
      return taken;
    }
  }
  TEST_FAIL_MESSAGE("the reading never ended");
  return taken;
}

// That the sensor was set to these sensitivities, in this order, and no others.
void assertSetTo(std::initializer_list<Sensitivity> expected, const Taken& taken) {
  TEST_ASSERT_EQUAL_MESSAGE(expected.size(), taken.at.size(), "how many times the sensor was set");
  int nth = 0;
  for (Sensitivity sensitivity : expected) {
    TEST_ASSERT_TRUE_MESSAGE(sensitivity.gain == taken.at[nth].gain, "the gain");
    TEST_ASSERT_TRUE_MESSAGE(sensitivity.time == taken.at[nth].time, "the integration time");
    nth++;
  }
}
}  // namespace

void test_a_count_is_worth_the_lux_in_vishays_table_at_every_sensitivity(void) {
  for (int time = 0; time < 6; time++) {
    for (int gain = 0; gain < 4; gain++) {
      TEST_ASSERT_EQUAL_FLOAT(kTable[time][gain], luxACount({kGains[gain], kTimes[time]}));
    }
  }
}

// [AN] page 5, Vishay's worked example: 5581 counts at gain 1/4 and 100 ms are
// 5581 x 0.2688 = 1500 lx, and "correcting the lux value with the help of the
// correction formula yields ... 1658 lux". To the lux, as it is printed. To
// more places than the note prints, the counts are 5581 x 0.2688 = 1500.1728
// lx by the table, and the formula's four terms (below) are
// 3.0457 - 31.7103 + 183.3902 + 1503.6232 = 1658.349.
void test_vishays_worked_example_comes_out_at_its_1658_lux(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 1658.0f,
                           luxFor(5581, {Gain::Quarter, IntegrationTime::Ms100}));
}

// The formula is [AN] page 5 and Fig. 9, with x the lux by the table:
//   6.0135e-13 x^4 - 9.3924e-9 x^3 + 8.1488e-5 x^2 + 1.0023 x
// At gain 1/8 and 100 ms, 1860 counts are 1860 x 0.5376 = 999.936 lx, and the
// four terms are 0.6012 - 9.3906 + 81.4776 + 1002.2359 = 1074.924.
void test_at_gain_an_eighth_the_lux_has_vishays_correction_for_bright_light(void) {
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1074.924f,
                           luxFor(1860, {Gain::Eighth, IntegrationTime::Ms100}));
}

// "When using GAIN level 1/4 and 1/8 the correction formula should be used"
// ([AN] page 5), and Fig. 9 fits it for those two. At gains 1 and 2 the light
// is the counts by the table and nothing more: 149 x 0.0672 = 10.0128 and
// 119 x 0.0168 = 1.9992.
void test_at_gains_1_and_2_the_lux_is_the_counts_by_the_table_uncorrected(void) {
  TEST_ASSERT_EQUAL_FLOAT(10.0128f, luxFor(149, {Gain::One, IntegrationTime::Ms100}));
  TEST_ASSERT_EQUAL_FLOAT(1.9992f, luxFor(119, {Gain::Two, IntegrationTime::Ms200}));
}

// What is sent to the sensor to set its sensitivity, as command codes and
// 16-bit words.
//
// Power saving is command code 3, and its bit 0, PSM_EN, is 0 to disable it
// ([DS] page 8, table 4). With it enabled the sensor refreshes its counts only
// every 600 ms or more ([DS] page 9), which the rests here do not wait for.
//
// The sensitivity is command code 0 ([DS] page 7, table 1): the gain in bits
// 12:11 and the integration time in bits 9:6, with bit 0, ALS_SD, at 1 to shut
// the sensor down. "Before any reconfiguration set ALS_SD to 1 = stand_by!"
// ([AN] page 21, Fig. 23): the chart sets the new gain with ALS_SD = 1, and
// then ALS_SD = 0.
//
// Gain 1/8 is 10 in bits 12:11, which is 0x1000, and 100 ms is 0000.
void test_setting_the_sensor_turns_power_saving_off_shuts_it_down_and_switches_it_on(void) {
  auto writes = writesToSet({Gain::Eighth, IntegrationTime::Ms100});
  TEST_ASSERT_EQUAL(3, writes.size());
  TEST_ASSERT_EQUAL_HEX8(0x03, writes[0].command);
  TEST_ASSERT_EQUAL_HEX16(0x0000, writes[0].word);
  TEST_ASSERT_EQUAL_HEX8(0x00, writes[1].command);
  TEST_ASSERT_EQUAL_HEX16(0x1001, writes[1].word);
  TEST_ASSERT_EQUAL_HEX8(0x00, writes[2].command);
  TEST_ASSERT_EQUAL_HEX16(0x1000, writes[2].word);
}

// [DS] page 7, table 1, ALS_GAIN in bits 12:11: 00 is gain x 1, 01 is x 2,
// 10 is x 1/8 and 11 is x 1/4. Shifted 11 places those are 0x0000, 0x0800,
// 0x1000 and 0x1800. At 100 ms, which is 0000 in bits 9:6.
void test_each_gain_is_set_by_its_bits_in_the_data_sheet(void) {
  TEST_ASSERT_EQUAL_HEX16(0x0000, writesToSet({Gain::One, IntegrationTime::Ms100})[2].word);
  TEST_ASSERT_EQUAL_HEX16(0x0800, writesToSet({Gain::Two, IntegrationTime::Ms100})[2].word);
  TEST_ASSERT_EQUAL_HEX16(0x1000, writesToSet({Gain::Eighth, IntegrationTime::Ms100})[2].word);
  TEST_ASSERT_EQUAL_HEX16(0x1800, writesToSet({Gain::Quarter, IntegrationTime::Ms100})[2].word);
}

// [DS] page 7, table 1, ALS_IT in bits 9:6: 1100 is 25 ms, 1000 is 50 ms,
// 0000 is 100 ms, 0001 is 200 ms, 0010 is 400 ms and 0011 is 800 ms. Shifted
// 6 places those are 0x0300, 0x0200, 0x0000, 0x0040, 0x0080 and 0x00C0. At
// gain 1, which is 00 in bits 12:11.
void test_each_integration_time_is_set_by_its_bits_in_the_data_sheet(void) {
  TEST_ASSERT_EQUAL_HEX16(0x0300, writesToSet({Gain::One, IntegrationTime::Ms25})[2].word);
  TEST_ASSERT_EQUAL_HEX16(0x0200, writesToSet({Gain::One, IntegrationTime::Ms50})[2].word);
  TEST_ASSERT_EQUAL_HEX16(0x0000, writesToSet({Gain::One, IntegrationTime::Ms100})[2].word);
  TEST_ASSERT_EQUAL_HEX16(0x0040, writesToSet({Gain::One, IntegrationTime::Ms200})[2].word);
  TEST_ASSERT_EQUAL_HEX16(0x0080, writesToSet({Gain::One, IntegrationTime::Ms400})[2].word);
  TEST_ASSERT_EQUAL_HEX16(0x00C0, writesToSet({Gain::One, IntegrationTime::Ms800})[2].word);
}

// Both together: gain 2 and 800 ms are 0x0800 and 0x00C0, and shut down adds
// bit 0.
void test_the_gain_and_the_time_are_set_in_one_word(void) {
  auto writes = writesToSet({Gain::Two, IntegrationTime::Ms800});
  TEST_ASSERT_EQUAL_HEX16(0x08C1, writes[1].word);
  TEST_ASSERT_EQUAL_HEX16(0x08C0, writes[2].word);
}

// For the meter's sleep: command code 0 with bit 0, ALS_SD, at 1 ([DS] page
// 7, table 1), where the sensor draws 0.5 uA ([DS] page 2).
void test_the_sensor_is_shut_down_by_bit_0_of_command_code_0(void) {
  TEST_ASSERT_EQUAL_HEX8(0x00, kSensorShutDown.command);
  TEST_ASSERT_EQUAL_HEX16(0x0001, kSensorShutDown.word);
}

// The sensor answers at the address 0x10 ([DS] page 6, "the slave address
// (7 bit) is set to 0010000 = 0x10"), and its counts are command code 4
// ([DS] page 8, table 5).
void test_the_sensor_is_at_address_0x10_and_its_counts_are_command_code_4(void) {
  TEST_ASSERT_EQUAL_HEX8(0x10, kSensorAddress);
  TEST_ASSERT_EQUAL_HEX8(0x04, kSensorCountsCommand);
}

// The sensor has a second channel, "called the white channel, which offers a
// much higher responsivity for a much wider wavelength spectrum" ([AN] page
// 12). Its counts are command code 5, read as the ordinary counts are ([DS]
// page 7, "Command register format", and page 8, table 6: "Command code
// address = 05h. To access 16 bit WHITE output, it is suitable to follow read
// protocol to read from command code 05 16 bits register").
void test_the_white_channels_counts_are_command_code_5(void) {
  TEST_ASSERT_EQUAL_HEX8(0x05, kSensorWhiteCountsCommand);
}

// The sensitivities a reading ends at in a steady light, least sensitive
// first: the flow chart's own steps ([AN] page 21, Fig. 23, and page 9). It
// starts at gain 1/8 and 100 ms, comes down to 50 and 25 ms for too many
// counts, and for too few goes up through gains 1/4, 1 and 2 and then, at
// gain 2, through 200, 400 and 800 ms. Nine, and they are what the
// diagnostics screen can hold the sensor at.
//
// And they are those the rule does end at: lights from 0.001 lx to over
// 500 000, each a tenth more than the last, end at each of the nine and at
// nothing else.
void test_a_steady_reading_ends_at_one_of_nine_sensitivities(void) {
  const Sensitivity expected[] = {kEighth25, kEighth50, kEighth100, kQuarter100, kOne100,
                                  kTwo100,   kTwo200,   kTwo400,    kTwo800};
  TEST_ASSERT_EQUAL(9, std::size(kReadingSensitivities));
  for (int i = 0; i < 9; i++) TEST_ASSERT_TRUE(expected[i] == kReadingSensitivities[i]);

  bool endedAt[9] = {};
  for (float lux = 0.001f; lux < 500000.0f; lux *= 1.1f) {
    Sensitivity last = take(SteadyLight{lux}).at.back();
    bool known = false;
    for (int i = 0; i < 9; i++) {
      if (!(expected[i] == last)) continue;
      known = endedAt[i] = true;
    }
    TEST_ASSERT_TRUE_MESSAGE(known, "a reading ended at a sensitivity that is not one of the nine");
  }
  for (bool ended : endedAt) TEST_ASSERT_TRUE(ended);
}

// For the diagnostics screen the sensor can be held at one sensitivity: the
// first counts are then the reading, whatever they are, and the sensitivity
// is never changed. A reading by the rule is not held.
//
// At gain 2 and 800 ms, 48 counts would be read by the rule only after six
// other sensitivities: held there they are 48 x 0.0042 = 0.2016 lx at once.
// At gain 1/8 and 25 ms, 3 counts are far too few for the rule, which would
// go on to more gain: held, they are 3 x 2.1504 = 6.4512 lx by the table,
// and with the correction 0.0000 - 0.0000 + 0.0034 + 6.4660 = 6.4694. And at
// gain 1 and 100 ms, 3000 counts are 201.6 lx, more than the rule keeps that
// gain to: held, they are the reading all the same.
void test_held_at_one_sensitivity_the_first_counts_are_the_reading_whatever_they_are(void) {
  TEST_ASSERT_FALSE(SensorReading().heldAt().has_value());

  SensorReading dark(kTwo800);
  TEST_ASSERT_TRUE(dark.heldAt().has_value() && *dark.heldAt() == kTwo800);
  TEST_ASSERT_TRUE(dark.sensitivity() == kTwo800);
  TEST_ASSERT_TRUE(dark.take(48));
  TEST_ASSERT_TRUE(dark.sensitivity() == kTwo800);
  TEST_ASSERT_EQUAL_FLOAT(0.2016f, dark.lux());

  SensorReading few(kEighth25);
  TEST_ASSERT_TRUE(few.take(3));
  TEST_ASSERT_TRUE(few.sensitivity() == kEighth25);
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 6.4694f, few.lux());

  SensorReading bright(kOne100);
  TEST_ASSERT_TRUE(bright.take(3000));
  TEST_ASSERT_TRUE(bright.sensitivity() == kOne100);
  TEST_ASSERT_EQUAL_FLOAT(201.6f, bright.lux());
}

// A reading says the counts it ended on, for the diagnostics screen: held,
// the only ones, and by the rule the last. 40 lx by the table is 74 counts at
// gain 1/8 and 149 at gain 1/4 (worked above).
void test_a_reading_says_the_counts_it_ended_on(void) {
  SensorReading atOneSensitivity(kTwo800);
  atOneSensitivity.take(48);
  TEST_ASSERT_EQUAL_UINT16(48, atOneSensitivity.counts());

  SensorReading byRule;
  TEST_ASSERT_FALSE(byRule.take(74));
  TEST_ASSERT_TRUE(byRule.take(149));
  TEST_ASSERT_EQUAL_UINT16(149, byRule.counts());
  TEST_ASSERT_TRUE(byRule.sensitivity() == kQuarter100);
}

// An integration time in milliseconds, as the diagnostics screen writes it
// ([DS] page 7, table 1, ALS_IT).
void test_each_integration_time_says_its_milliseconds(void) {
  TEST_ASSERT_EQUAL(25, milliseconds(IntegrationTime::Ms25));
  TEST_ASSERT_EQUAL(50, milliseconds(IntegrationTime::Ms50));
  TEST_ASSERT_EQUAL(100, milliseconds(IntegrationTime::Ms100));
  TEST_ASSERT_EQUAL(200, milliseconds(IntegrationTime::Ms200));
  TEST_ASSERT_EQUAL(400, milliseconds(IntegrationTime::Ms400));
  TEST_ASSERT_EQUAL(800, milliseconds(IntegrationTime::Ms800));
}

// After it is switched on the sensor needs "a wait time of 2.5 ms before the
// first measurement" ([AN] page 3), and then "the controller has to wait
// before reading out measurement results, at least for the programmed
// integration time" ([AN] page 15), for which "a tolerance of +/- 30 % can be
// assumed" ([AN] page 4). So 2.5 ms and 1.3 integration times:
//
//    25 ms:  2.5 +   32.5 =   35.0
//    50 ms:  2.5 +   65.0 =   67.5
//   100 ms:  2.5 +  130.0 =  132.5
//   200 ms:  2.5 +  260.0 =  262.5
//   400 ms:  2.5 +  520.0 =  522.5
//   800 ms:  2.5 + 1040.0 = 1042.5
//
// The meter's clock counts whole milliseconds, so two of its times that are
// 133 apart may be only just over 132 apart. Each is taken up to the next
// whole millisecond, and one more.
void test_the_sensor_is_rested_after_a_change_for_its_start_and_1_3_integration_times(void) {
  TEST_ASSERT_EQUAL_UINT32(36, restMs(IntegrationTime::Ms25));
  TEST_ASSERT_EQUAL_UINT32(69, restMs(IntegrationTime::Ms50));
  TEST_ASSERT_EQUAL_UINT32(134, restMs(IntegrationTime::Ms100));
  TEST_ASSERT_EQUAL_UINT32(264, restMs(IntegrationTime::Ms200));
  TEST_ASSERT_EQUAL_UINT32(524, restMs(IntegrationTime::Ms400));
  TEST_ASSERT_EQUAL_UINT32(1044, restMs(IntegrationTime::Ms800));
}

// The data sheet gives the sensor a typical dark offset of 3 counts at its
// most sensitive setting, gain 2 and 800 ms ([DS] page 2): counts that are
// there with no light. Of 15 counts they are a fifth, and the light reads
// log2(15 / 12) = 0.32 stop high, which is within a third of a stop. Of 14 it
// is log2(14 / 11) = 0.35, which is not. So fewer than 15 counts there are too
// dark to read: 14 x 0.0042 = 0.0588 lux is, and 15 x 0.0042 = 0.063 is not.
void test_fewer_than_15_counts_at_the_most_sensitive_setting_are_too_dark(void) {
  const Sensitivity kMost = {Gain::Two, IntegrationTime::Ms800};
  TEST_ASSERT_TRUE(tooDark(luxFor(0, kMost)));
  TEST_ASSERT_TRUE(tooDark(luxFor(14, kMost)));
  TEST_ASSERT_FALSE(tooDark(luxFor(15, kMost)));
  TEST_ASSERT_FALSE(tooDark(luxFor(200, kMost)));
  TEST_ASSERT_TRUE(tooDark(0.0588f));
  TEST_ASSERT_FALSE(tooDark(0.0631f));
  TEST_ASSERT_FALSE(tooDark(862.0f));
}

// The rule for one reading is Vishay's flow chart ([AN] page 21, Fig. 23) and
// the words that go with it ([AN] page 9). In each test below the light is
// steady unless it says otherwise, and is given in lux by the table.

// "For unknown brightness conditions, the application should always start
// with the lowest gain: 1/8 or 1/4" ([AN] page 9), and "the integration time
// starts with 100 ms" ([AN] page 20). More than 100 counts there, and no more
// than 10 000, are a reading (Fig. 23: "ALS <= 100 cts?" no, "ALS > 10 000
// cts?" no, "Calculation of Lux_calc").
//
// 1000 lx is 1000 / 0.5376 = 1860 counts, which are 999.936 lx by the table
// and 1074.924 with the correction (worked above).
void test_a_reading_starts_at_gain_an_eighth_and_100_ms_and_ends_there_in_ordinary_light(void) {
  Taken taken = take(SteadyLight{1000.0f});
  assertSetTo({kEighth100}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1074.924f, taken.lux);
}

// "If <= 100 counts, increase the gain to 1/4" ([AN] page 9). 40 lx is
// 40 / 0.5376 = 74 counts at gain 1/8, and 40 / 0.2688 = 149 at gain 1/4:
// 149 x 0.2688 = 40.0512 lx by the table, and with the correction
// 0.0000 - 0.0006 + 0.1307 + 40.1433 = 40.2734.
void test_with_100_counts_or_fewer_the_gain_goes_up_to_a_quarter(void) {
  Taken taken = take(SteadyLight{40.0f});
  assertSetTo({kEighth100, kQuarter100}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 40.2734f, taken.lux);
}

// "If they are still <= 100 counts, increase the gain to 1" ([AN] page 9).
// 10 lx is 19 counts at gain 1/8, 37 at 1/4 and 10 / 0.0672 = 149 at gain 1:
// 149 x 0.0672 = 10.0128 lx.
void test_still_too_few_the_gain_goes_up_to_1(void) {
  Taken taken = take(SteadyLight{10.0f});
  assertSetTo({kEighth100, kQuarter100, kOne100}, taken);
  TEST_ASSERT_EQUAL_FLOAT(10.0128f, taken.lux);
}

// "If they are still <= 100 counts, increase the gain to 2" ([AN] page 9).
// 5 lx is 9 counts at gain 1/8, 19 at 1/4, 74 at 1 and 5 / 0.0336 = 149 at
// gain 2: 149 x 0.0336 = 5.0064 lx.
void test_still_too_few_the_gain_goes_up_to_2(void) {
  Taken taken = take(SteadyLight{5.0f});
  assertSetTo({kEighth100, kQuarter100, kOne100, kTwo100}, taken);
  TEST_ASSERT_EQUAL_FLOAT(5.0064f, taken.lux);
}

// "If they are still <= 100 counts, increase the integration time from 100 ms
// to 200 ms, and continue the procedure up to the longest integration time of
// 800 ms" ([AN] page 9).
//
// 2 lx is 60 counts at gain 2 and 100 ms and 2 / 0.0168 = 119 at 200 ms:
// 119 x 0.0168 = 1.9992 lx.
// 1 lx is 30, then 60, and 1 / 0.0084 = 119 at 400 ms: 119 x 0.0084 = 0.9996.
// 0.5 lx is 15, 30, 60, and 0.5 / 0.0042 = 119 at 800 ms: 119 x 0.0042 =
// 0.4998.
void test_at_gain_2_the_integration_time_goes_up_a_step_at_a_time_to_800_ms(void) {
  Taken taken = take(SteadyLight{2.0f});
  assertSetTo({kEighth100, kQuarter100, kOne100, kTwo100, kTwo200}, taken);
  TEST_ASSERT_EQUAL_FLOAT(1.9992f, taken.lux);

  taken = take(SteadyLight{1.0f});
  assertSetTo({kEighth100, kQuarter100, kOne100, kTwo100, kTwo200, kTwo400}, taken);
  TEST_ASSERT_EQUAL_FLOAT(0.9996f, taken.lux);

  taken = take(SteadyLight{0.5f});
  assertSetTo({kEighth100, kQuarter100, kOne100, kTwo100, kTwo200, kTwo400, kTwo800}, taken);
  TEST_ASSERT_EQUAL_FLOAT(0.4998f, taken.lux);
}

// At gain 2 and 800 ms there is nothing more sensitive to go to, so the
// reading ends there however few the counts (Fig. 23: "IT = 4?" yes, "Output
// = LUX_VEML"; the chart's IT is 3 at 800 ms, and 4 is one past it). 0.2 lx is 0.2 / 0.0042 = 48 counts: 48 x 0.0042 = 0.2016 lx.
// And 0.05 lx is 12 counts, 0.0504 lx, which is too dark to read.
void test_at_the_most_sensitive_setting_the_reading_ends_however_few_the_counts(void) {
  Taken taken = take(SteadyLight{0.2f});
  assertSetTo({kEighth100, kQuarter100, kOne100, kTwo100, kTwo200, kTwo400, kTwo800}, taken);
  TEST_ASSERT_EQUAL_FLOAT(0.2016f, taken.lux);
  TEST_ASSERT_FALSE(tooDark(taken.lux));

  taken = take(SteadyLight{0.05f});
  assertSetTo({kEighth100, kQuarter100, kOne100, kTwo100, kTwo200, kTwo400, kTwo800}, taken);
  TEST_ASSERT_EQUAL_FLOAT(0.0504f, taken.lux);
  TEST_ASSERT_TRUE(tooDark(taken.lux));
}

// The flow chart's first question is "ALS <= 100 cts?": 100 counts are too
// few, and 101 are a reading. 101 x 0.5376 = 54.2976 lx by the table, and
// with the correction 0.0000 - 0.0015 + 0.2402 + 54.4225 = 54.6612.
void test_100_counts_are_too_few_and_101_are_a_reading(void) {
  assertSetTo({kEighth100, kQuarter100}, take(Counts{{100, 200}}));

  Taken taken = take(Counts{{101}});
  assertSetTo({kEighth100}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 54.6612f, taken.lux);
}

// "ALS > 10 000 cts?" yes: "IT = IT - 1", "decrease of integration time"
// (Fig. 23). 8000 lx is 8000 / 0.5376 = 14 881 counts at 100 ms, and
// 8000 / 1.0752 = 7440 at 50 ms: 7440 x 1.0752 = 7999.488 lx by the table, and
// with the correction 2462.4991 - 4807.9855 + 5214.5645 + 8017.8868 =
// 10 886.965.
void test_with_more_than_10_000_counts_the_integration_time_comes_down_to_50_ms(void) {
  Taken taken = take(SteadyLight{8000.0f});
  assertSetTo({kEighth100, kEighth50}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 10886.965f, taken.lux);
}

// And again, to 25 ms. 15 000 lx is 27 902 counts at 100 ms, 13 951 at 50 ms
// and 15 000 / 2.1504 = 6975 at 25 ms: 6975 x 2.1504 = 14 999.04 lx by the
// table, and with the correction 30 435.551 - 31 693.264 + 18 332.453 +
// 15 033.538 = 32 108.28.
void test_still_too_many_the_integration_time_comes_down_to_25_ms(void) {
  Taken taken = take(SteadyLight{15000.0f});
  assertSetTo({kEighth100, kEighth50, kEighth25}, taken);
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 32108.28f, taken.lux);
}

// The flow chart's second question is "ALS > 10 000 cts?": 10 000 counts are a
// reading, and 10 001 are too many. 10 000 x 0.5376 = 5376 lx by the table,
// and with the correction 502.3014 - 1459.3329 + 2355.1153 + 5388.3648 =
// 6786.449.
void test_10_000_counts_are_a_reading_and_10_001_are_too_many(void) {
  Taken taken = take(Counts{{10000}});
  assertSetTo({kEighth100}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 6786.449f, taken.lux);

  assertSetTo({kEighth100, kEighth50}, take(Counts{{10001, 5000}}));
}

// At 25 ms there is nothing shorter, so the reading ends there however many
// the counts (Fig. 23: "IT = -2?" yes, "Calculation of Lux_calc"). 30 000 lx
// by the table is 30 000 / 2.1504 = 13 951 counts: 30 000.23 lx by the table,
// and with the correction 487 108.46 - 253 600.64 + 73 340.33 + 30 069.23 =
// 336 917.4. That is the formula's answer and more light than there is: the
// note takes the formula to about 100 000 lx ([AN] page 10), and behind the
// meter's tube only a lamp or the sun itself comes near it.
void test_at_25_ms_the_reading_ends_however_many_the_counts(void) {
  Taken taken = take(SteadyLight{30000.0f});
  assertSetTo({kEighth100, kEighth50, kEighth25}, taken);
  TEST_ASSERT_FLOAT_WITHIN(40.0f, 336917.4f, taken.lux);
}

// A sensor with more light than its 16 bits can count gives 65 535 at every
// integration time. The time comes down to 25 ms as for any light that
// bright, and the reading ends there, as more than the 140 000 lx that is the
// most the data sheet says the sensor detects ([DS] page 2, "Detectable
// maximum illuminance").
void test_a_sensor_that_counts_all_it_can_is_read_at_25_ms_as_more_than_it_detects(void) {
  Taken taken = take(Counts{{65535}});
  assertSetTo({kEighth100, kEighth50, kEighth25}, taken);
  TEST_ASSERT_TRUE(taken.lux > 140000.0f);
}

// The light may change while a reading is taken: the meter is swung from a
// shadow to the sky. Counts taken at gain 1 or 2 can then be of a bright
// light, and "at lux levels above 100 lux GAIN level 1 and 2 should not be
// used as the sensor becomes non-linear" ([AN] page 5). A steady light never
// gets there: the gain goes past 1/4 only on 100 counts or fewer, which is
// 27 lx. So such counts are no reading, and the brightness is unknown again,
// for which "the application should always start with the lowest gain"
// ([AN] page 9): the reading starts again.
//
// Here the light is dim for the first two sensitivities and bright from the
// third: 3000 counts at gain 1 and 100 ms are 3000 x 0.0672 = 201.6 lx. Begun
// again, 400 counts at gain 1/8 are 400 x 0.5376 = 215.04 lx by the table,
// and with the correction 0.0013 - 0.0934 + 3.7682 + 215.5346 = 219.2107.
void test_more_than_100_lux_at_gain_1_starts_the_reading_again(void) {
  Taken taken = take(Counts{{50, 90, 3000, 400}});
  assertSetTo({kEighth100, kQuarter100, kOne100, kEighth100}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 219.2107f, taken.lux);
}

// And at gain 2: 5000 counts at 100 ms are 5000 x 0.0336 = 168 lx.
void test_more_than_100_lux_at_gain_2_starts_the_reading_again(void) {
  Taken taken = take(Counts{{50, 90, 90, 5000, 400}});
  assertSetTo({kEighth100, kQuarter100, kOne100, kTwo100, kEighth100}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 219.2107f, taken.lux);
}

// The limit is the note's 100 lx. At gain 1 and 100 ms, 1488 counts are
// 1488 x 0.0672 = 99.9936 lx, which is a reading, and 1489 are 100.0608,
// which is not.
void test_100_lux_at_gain_1_is_a_reading_and_a_count_more_is_not(void) {
  Taken taken = take(Counts{{50, 90, 1488}});
  assertSetTo({kEighth100, kQuarter100, kOne100}, taken);
  TEST_ASSERT_EQUAL_FLOAT(99.9936f, taken.lux);

  assertSetTo({kEighth100, kQuarter100, kOne100, kEighth100}, take(Counts{{50, 90, 1489, 400}}));
}

// The flow chart's "ALS > 10 000 cts?" is asked at every gain. At gain 2 and
// 800 ms, 10 000 counts are only 42 lx, so a light that has come up to 60 lx
// since the reading began is within what gain 2 is for, and the chart's own
// answer holds: a shorter time. 60 lx is 60 / 0.0042 = 14 286 counts at
// 800 ms and 60 / 0.0084 = 7143 at 400 ms: 7143 x 0.0084 = 60.0012 lx.
void test_too_many_counts_of_100_lux_or_less_at_gain_2_bring_the_time_down(void) {
  Taken taken = take(Counts{{0, 0, 0, 0, 0, 0, 14286, 7143}});
  assertSetTo({kEighth100, kQuarter100, kOne100, kTwo100, kTwo200, kTwo400, kTwo800, kTwo400},
              taken);
  TEST_ASSERT_EQUAL_FLOAT(60.0012f, taken.lux);
}

// A light that never steadies, a strobe say, could keep a reading starting
// again for ever, and the meter with it. A steady light takes counts at seven
// sensitivities at most, and a light that changes once at twice that, so the
// fourteenth counts end the reading as they stand.
//
// Here the sensor counts 50 at the two low gains and 3000 at gain 1, which
// starts the reading again every third time. The fourteenth is the second of
// a round, at gain 1/4: 50 x 0.2688 = 13.44 lx by the table, and with the
// correction 0.0000 - 0.0000 + 0.0147 + 13.4709 = 13.4856.
void test_a_light_that_never_steadies_ends_the_reading_at_its_fourteenth_counts(void) {
  Taken taken = take([](Sensitivity sensitivity, int) -> uint16_t {
    return sensitivity.gain == Gain::One ? 3000 : 50;
  });
  TEST_ASSERT_EQUAL(14, taken.at.size());
  TEST_ASSERT_TRUE(kQuarter100 == taken.at.back());
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 13.4856f, taken.lux);
}

// The simulator's page and the tests' fake parts have no sensor, and stand one
// in: the counts an ideal sensor would give for a light, which are the sums
// above run backwards. Vishay's example, backwards: its 5581 counts at gain
// 1/4 and 100 ms came to 1658.349 lx (worked above, to more places than the
// note prints), so that light is 5581 counts there.
void test_a_stand_in_sensor_counts_vishays_5581_for_the_light_of_its_example(void) {
  TEST_ASSERT_EQUAL_UINT16(5581, countsFor(1658.349f, kQuarter100));
}

// At gains 1 and 2 there is no correction to undo: 10.0128 lx at gain 1 and
// 100 ms is 10.0128 / 0.0672 = 149 counts, and the floor's 0.063 lx at gain 2
// and 800 ms is 0.063 / 0.0042 = 15.
void test_a_stand_in_sensor_counts_by_the_table_alone_at_gains_1_and_2(void) {
  TEST_ASSERT_EQUAL_UINT16(149, countsFor(10.0128f, kOne100));
  TEST_ASSERT_EQUAL_UINT16(15, countsFor(0.063f, kTwo800));
}

// The sensor's counts are 16 bits: never more than 65 535, and never fewer
// than none. 1000 lx at gain 2 and 800 ms would be 1000 / 0.0042 = 238 095.
void test_a_stand_in_sensor_counts_no_more_than_its_16_bits_hold_and_no_fewer_than_none(void) {
  TEST_ASSERT_EQUAL_UINT16(65535, countsFor(1000.0f, kTwo800));
  TEST_ASSERT_EQUAL_UINT16(65535, countsFor(1.0e9f, kEighth25));
  TEST_ASSERT_EQUAL_UINT16(0, countsFor(0.0f, kEighth100));
  TEST_ASSERT_EQUAL_UINT16(0, countsFor(-5.0f, kTwo800));
}

// The stand-in has a white channel too. Vishay gives no sum for it, only a
// chart: at 100 lx, gain 1 and 100 ms, where the ordinary channel counts
// 100 / 0.0672 = 1488, ten sensors count about 2400 to 3200 on the white
// channel under three kinds of white LED, and about 5200 to 6900 under a
// halogen lamp ([AN] page 14, Fig. 16, read from its bars by eye). "Light
// sources with strong infrared content deliver about > 2 times higher output
// data at the white channel than all other light sources, which show a
// maximum factor of about 2" ([AN] page 14). So the stand-in's is twice its
// ordinary counts, as under a white LED: 10.0128 lx at gain 1 and 100 ms is
// 149 counts, and 298 white.
//
// It is 16 bits as well. 200 lx at gain 2 and 800 ms is 200 / 0.0042 = 47 619
// counts, and twice that is more than 65 535.
void test_a_stand_in_sensors_white_channel_counts_twice_its_ordinary_counts(void) {
  TEST_ASSERT_EQUAL_UINT16(298, whiteCountsFor(10.0128f, kOne100));
  TEST_ASSERT_EQUAL_UINT16(47619, countsFor(200.0f, kTwo800));
  TEST_ASSERT_EQUAL_UINT16(65535, whiteCountsFor(200.0f, kTwo800));
  TEST_ASSERT_EQUAL_UINT16(0, whiteCountsFor(0.0f, kEighth100));
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_a_count_is_worth_the_lux_in_vishays_table_at_every_sensitivity);
  RUN_TEST(test_vishays_worked_example_comes_out_at_its_1658_lux);
  RUN_TEST(test_at_gain_an_eighth_the_lux_has_vishays_correction_for_bright_light);
  RUN_TEST(test_at_gains_1_and_2_the_lux_is_the_counts_by_the_table_uncorrected);
  RUN_TEST(test_setting_the_sensor_turns_power_saving_off_shuts_it_down_and_switches_it_on);
  RUN_TEST(test_each_gain_is_set_by_its_bits_in_the_data_sheet);
  RUN_TEST(test_each_integration_time_is_set_by_its_bits_in_the_data_sheet);
  RUN_TEST(test_the_gain_and_the_time_are_set_in_one_word);
  RUN_TEST(test_the_sensor_is_shut_down_by_bit_0_of_command_code_0);
  RUN_TEST(test_the_sensor_is_at_address_0x10_and_its_counts_are_command_code_4);
  RUN_TEST(test_the_white_channels_counts_are_command_code_5);
  RUN_TEST(test_a_steady_reading_ends_at_one_of_nine_sensitivities);
  RUN_TEST(test_held_at_one_sensitivity_the_first_counts_are_the_reading_whatever_they_are);
  RUN_TEST(test_a_reading_says_the_counts_it_ended_on);
  RUN_TEST(test_each_integration_time_says_its_milliseconds);
  RUN_TEST(test_the_sensor_is_rested_after_a_change_for_its_start_and_1_3_integration_times);
  RUN_TEST(test_fewer_than_15_counts_at_the_most_sensitive_setting_are_too_dark);
  RUN_TEST(test_a_reading_starts_at_gain_an_eighth_and_100_ms_and_ends_there_in_ordinary_light);
  RUN_TEST(test_with_100_counts_or_fewer_the_gain_goes_up_to_a_quarter);
  RUN_TEST(test_still_too_few_the_gain_goes_up_to_1);
  RUN_TEST(test_still_too_few_the_gain_goes_up_to_2);
  RUN_TEST(test_at_gain_2_the_integration_time_goes_up_a_step_at_a_time_to_800_ms);
  RUN_TEST(test_at_the_most_sensitive_setting_the_reading_ends_however_few_the_counts);
  RUN_TEST(test_100_counts_are_too_few_and_101_are_a_reading);
  RUN_TEST(test_with_more_than_10_000_counts_the_integration_time_comes_down_to_50_ms);
  RUN_TEST(test_still_too_many_the_integration_time_comes_down_to_25_ms);
  RUN_TEST(test_10_000_counts_are_a_reading_and_10_001_are_too_many);
  RUN_TEST(test_at_25_ms_the_reading_ends_however_many_the_counts);
  RUN_TEST(test_a_sensor_that_counts_all_it_can_is_read_at_25_ms_as_more_than_it_detects);
  RUN_TEST(test_more_than_100_lux_at_gain_1_starts_the_reading_again);
  RUN_TEST(test_more_than_100_lux_at_gain_2_starts_the_reading_again);
  RUN_TEST(test_100_lux_at_gain_1_is_a_reading_and_a_count_more_is_not);
  RUN_TEST(test_too_many_counts_of_100_lux_or_less_at_gain_2_bring_the_time_down);
  RUN_TEST(test_a_light_that_never_steadies_ends_the_reading_at_its_fourteenth_counts);
  RUN_TEST(test_a_stand_in_sensor_counts_vishays_5581_for_the_light_of_its_example);
  RUN_TEST(test_a_stand_in_sensor_counts_by_the_table_alone_at_gains_1_and_2);
  RUN_TEST(test_a_stand_in_sensor_counts_no_more_than_its_16_bits_hold_and_no_fewer_than_none);
  RUN_TEST(test_a_stand_in_sensors_white_channel_counts_twice_its_ordinary_counts);
  return UNITY_END();
}
