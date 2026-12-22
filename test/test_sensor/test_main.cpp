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
  Reading::Kind kind;           // what became of the reading
  float lux;                    // its light, which only a light has: otherwise no number
};

// Takes one reading from a stand-in sensor: sets it as the rule asks, and
// hands the rule its counts, until the reading is over.
template <class Sensor>
Taken take(const Sensor& sensor) {
  SensorReading reading;
  Taken taken{};
  for (int nth = 0; nth < 1000; nth++) {
    taken.at.push_back(reading.sensitivity());
    if (reading.take(sensor(reading.sensitivity(), nth))) {
      taken.kind = reading.reading().kind();
      taken.lux = reading.reading().lux().value_or(NAN);
      return taken;
    }
  }
  TEST_FAIL_MESSAGE("the reading never ended");
  return taken;
}

// What became of a reading, by name, so that a failure says both.
void assertIs(Reading::Kind expected, Reading::Kind kind) {
  const char* const names[] = {"a light", "too dark", "too bright", "unsteady", "no answer"};
  TEST_ASSERT_EQUAL_STRING(names[static_cast<int>(expected)], names[static_cast<int>(kind)]);
}

// The lux of a reading that is a light. A failure says what it was instead.
float luxOf(Reading reading) {
  assertIs(Reading::Kind::Light, reading.kind());
  return reading.lux().value_or(NAN);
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
// first counts then end the reading, whatever they are, and the sensitivity
// is never changed. A reading by the rule is not held. The rule's questions
// are not asked of them, so the light is what the sums make of the counts.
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
  TEST_ASSERT_EQUAL_FLOAT(0.2016f, luxOf(dark.reading()));

  SensorReading few(kEighth25);
  TEST_ASSERT_TRUE(few.take(3));
  TEST_ASSERT_TRUE(few.sensitivity() == kEighth25);
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 6.4694f, luxOf(few.reading()));

  SensorReading bright(kOne100);
  TEST_ASSERT_TRUE(bright.take(3000));
  TEST_ASSERT_TRUE(bright.sensitivity() == kOne100);
  TEST_ASSERT_EQUAL_FLOAT(201.6f, luxOf(bright.reading()));
}

// Held, the two ends hold as they do by the rule. A sensor held at a
// sensitive setting in ordinary light is full, which is ordinary there: at
// gain 2 and 800 ms all 65 535 counts are 275 lx ([AN] page 5, the table), a
// lit desk. A full count is no light at any sensitivity, so that is too
// bright for the sensitivity it is held at, and no lux is made of it. One
// count fewer is a light: 65 534 x 0.0042 = 275.2428 lx.
//
// And the floor is on the lux, as it is everywhere: 14 counts at gain 2 and
// 800 ms are 0.0588 lx, which is too dark, and 15 are 0.063, which is not.
// At gain 2 and 400 ms a count is 0.0084 lx, so 7 are 0.0588 lx too.
void test_held_a_full_sensor_is_too_bright_and_a_light_under_the_floor_is_too_dark(void) {
  SensorReading full(kTwo800);
  TEST_ASSERT_TRUE(full.take(65535));
  assertIs(Reading::Kind::TooBright, full.reading().kind());
  TEST_ASSERT_FALSE(full.reading().lux().has_value());
  TEST_ASSERT_EQUAL_UINT16(65535, full.counts());  // the counts are still said

  SensorReading aCountShort(kTwo800);
  aCountShort.take(65534);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 275.2428f, luxOf(aCountShort.reading()));

  SensorReading dark(kTwo800);
  dark.take(14);
  assertIs(Reading::Kind::TooDark, dark.reading().kind());
  TEST_ASSERT_FALSE(dark.reading().lux().has_value());
  SensorReading floor(kTwo800);
  floor.take(15);
  TEST_ASSERT_EQUAL_FLOAT(0.063f, luxOf(floor.reading()));

  SensorReading darkAtAnother(kTwo400);
  darkAtAnother.take(7);
  assertIs(Reading::Kind::TooDark, darkAtAnother.reading().kind());
}

// Held, the most light holds too: the diagnostics screen shows no lux that
// the correction is not fitted for. At gain 1/8 and 25 ms 10 163 counts are
// 99 966.17 lx, and 10 164 are too bright, with their counts still said. Held
// at gain 1/4 and 25 ms, which no steady reading ends at but the rule can
// pass through, it is 20 327 counts, 99 983.61 lx, and 20 328. Both sums are
// worked further down, where the rule is held to the same counts.
void test_held_counts_that_make_more_light_than_the_correction_is_fitted_for_are_too_bright(void) {
  SensorReading most(kEighth25);
  TEST_ASSERT_TRUE(most.take(10163));
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 99966.17f, luxOf(most.reading()));

  SensorReading past(kEighth25);
  TEST_ASSERT_TRUE(past.take(10164));
  assertIs(Reading::Kind::TooBright, past.reading().kind());
  TEST_ASSERT_FALSE(past.reading().lux().has_value());
  TEST_ASSERT_EQUAL_UINT16(10164, past.counts());

  const Sensitivity kQuarter25 = {Gain::Quarter, IntegrationTime::Ms25};
  SensorReading mostAtAQuarter(kQuarter25);
  mostAtAQuarter.take(20327);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 99983.61f, luxOf(mostAtAQuarter.reading()));
  SensorReading pastAtAQuarter(kQuarter25);
  pastAtAQuarter.take(20328);
  assertIs(Reading::Kind::TooBright, pastAtAQuarter.reading().kind());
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
// 10 lx is 19 counts at gain 1/8. Gain 1/4 is passed over: a count more than
// 19 would be 20 x 2 = 40 there, too few again, and at gain 1 it would be
// 20 x 8 = 160, which is enough. 10 / 0.0672 = 149 at gain 1:
// 149 x 0.0672 = 10.0128 lx.
void test_still_too_few_the_gain_goes_up_to_1(void) {
  Taken taken = take(SteadyLight{10.0f});
  assertSetTo({kEighth100, kOne100}, taken);
  TEST_ASSERT_EQUAL_FLOAT(10.0128f, taken.lux);
}

// "If they are still <= 100 counts, increase the gain to 2" ([AN] page 9).
// 5 lx is 9 counts at gain 1/8. A count more would be 10 x 8 = 80 at gain 1,
// still too few, and 10 x 16 = 160 at gain 2. 5 / 0.0336 = 149 there:
// 149 x 0.0336 = 5.0064 lx.
void test_still_too_few_the_gain_goes_up_to_2(void) {
  Taken taken = take(SteadyLight{5.0f});
  assertSetTo({kEighth100, kTwo100}, taken);
  TEST_ASSERT_EQUAL_FLOAT(5.0064f, taken.lux);
}

// "If they are still <= 100 counts, increase the integration time from 100 ms
// to 200 ms, and continue the procedure up to the longest integration time of
// 800 ms" ([AN] page 9). At gain 2 and 100, 200, 400 and 800 ms the sensor
// counts 16, 32, 64 and 128 times what it does at the start.
//
// 2 lx is 2 / 0.5376 = 4 counts at the start. A count more is 5 x 16 = 80 at
// 100 ms and 5 x 32 = 160 at 200 ms, where 2 / 0.0168 = 119: 119 x 0.0168 =
// 1.9992 lx.
// 1 lx is 2 counts: 3 x 32 = 96, and 3 x 64 = 192 at 400 ms, where
// 1 / 0.0084 = 119: 119 x 0.0084 = 0.9996.
// 0.5 lx is 1 count: 2 x 32 = 64, and 2 x 64 = 128 at 400 ms. It might have
// been enough and is not: 0.5 / 0.0084 = 60. So 800 ms is next, with
// 0.5 / 0.0042 = 119: 119 x 0.0042 = 0.4998.
void test_at_gain_2_the_integration_time_goes_up_to_800_ms(void) {
  Taken taken = take(SteadyLight{2.0f});
  assertSetTo({kEighth100, kTwo200}, taken);
  TEST_ASSERT_EQUAL_FLOAT(1.9992f, taken.lux);

  taken = take(SteadyLight{1.0f});
  assertSetTo({kEighth100, kTwo400}, taken);
  TEST_ASSERT_EQUAL_FLOAT(0.9996f, taken.lux);

  taken = take(SteadyLight{0.5f});
  assertSetTo({kEighth100, kTwo400, kTwo800}, taken);
  TEST_ASSERT_EQUAL_FLOAT(0.4998f, taken.lux);
}

// At gain 2 and 800 ms there is nothing more sensitive to go to, so the
// reading ends there however few the counts (Fig. 23: "IT = 4?" yes, "Output
// = LUX_VEML"; the chart's IT is 3 at 800 ms, and 4 is one past it).
//
// 0.2 lx is no counts at the start. One would be 1 x 64 = 64 at 400 ms, still
// too few, so 800 ms is next: 0.2 / 0.0042 = 48 counts, and 48 x 0.0042 =
// 0.2016 lx.
// And 0.05 lx is 12 counts, 0.0504 lx, which is under the floor's 15 counts:
// the reading is too dark, and has no light.
void test_at_the_most_sensitive_setting_the_reading_ends_however_few_the_counts(void) {
  Taken taken = take(SteadyLight{0.2f});
  assertSetTo({kEighth100, kTwo800}, taken);
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_EQUAL_FLOAT(0.2016f, taken.lux);

  taken = take(SteadyLight{0.05f});
  assertSetTo({kEighth100, kTwo800}, taken);
  assertIs(Reading::Kind::TooDark, taken.kind);
}

// The one place the rule leaves Vishay's chart in a steady light: the chart
// tries every step, and the meter passes over those that a count more than it
// saw would still be too few at. The corners of it, from the start, where gain
// 1/4 counts twice as much and gain 1 eight times:
//
//   49 counts  50 x 2 = 100 at gain 1/4, too few: passed over
//   50         51 x 2 = 102: not passed over
//   11         12 x 8 = 96 at gain 1, too few: passed over too
//   12         13 x 8 = 104: not passed over
void test_a_step_is_passed_over_only_where_a_count_more_would_still_be_too_few(void) {
  assertSetTo({kEighth100, kOne100}, take(Counts{{49, 400}}));
  assertSetTo({kEighth100, kQuarter100}, take(Counts{{50, 101}}));
  assertSetTo({kEighth100, kTwo100}, take(Counts{{11, 200}}));
  assertSetTo({kEighth100, kOne100}, take(Counts{{12, 101}}));
}

// A first count that is wrong, none at all in a light that has plenty, sends
// the rule to the most sensitive setting at once. It costs time, and the
// reading is still true:
//
//   40 lx    40 / 0.0042 = 9524 counts at 800 ms, in range: 40.0008 lx
//   60 lx    14 286, too many, and 7143 at 400 ms: 60.0012 lx
//   1000 lx  a full sensor, over 100 lx at gain 2: it starts again, and is
//            1860 counts at gain 1/8, 1074.924 lx (worked above)
void test_a_first_count_of_none_in_a_good_light_still_ends_in_the_true_light(void) {
  auto wrongAtFirst = [](float lux) {
    return take([lux](Sensitivity sensitivity, int nth) -> uint16_t {
      return nth == 0 ? 0 : SteadyLight{lux}(sensitivity, nth);
    });
  };
  Taken taken = wrongAtFirst(40.0f);
  assertSetTo({kEighth100, kTwo800}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 40.0008f, taken.lux);

  taken = wrongAtFirst(60.0f);
  assertSetTo({kEighth100, kTwo800, kTwo400}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.0001f, 60.0012f, taken.lux);

  taken = wrongAtFirst(1000.0f);
  assertSetTo({kEighth100, kTwo800, kEighth100}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 1074.924f, taken.lux);
}

// The floor's two sides, as a reading: 14 counts at gain 2 and 800 ms end it
// as too dark, and 15 as a light of 15 x 0.0042 = 0.063 lx.
void test_a_reading_of_14_counts_at_the_most_sensitive_setting_is_too_dark_and_of_15_is_a_light(
    void) {
  assertIs(Reading::Kind::TooDark, take(Counts{{0, 14}}).kind);

  Taken taken = take(Counts{{0, 15}});
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_EQUAL_FLOAT(0.063f, taken.lux);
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

// At 25 ms there is nothing shorter, so the reading ends there on counts that
// would be too many at any other time (Fig. 23: "IT = -2?" yes, "Calculation
// of Lux_calc"). 10 001 counts are 10 001 x 2.1504 = 21 506.1504 lx by the
// table, and with the correction 128 640.5920 - 93 425.3247 + 37 689.3820 +
// 21 555.6145 = 94 460.26.
void test_at_25_ms_the_reading_ends_on_more_than_10_000_counts(void) {
  Taken taken = take(Counts{{20000, 20000, 10001}});
  assertSetTo({kEighth100, kEighth50, kEighth25}, taken);
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 94460.26f, taken.lux);
}

// The most light that is read is the 100 000 lx Vishay measured its sensor to
// and fitted its correction to ([AN] page 10: Fig. 8, Fig. 9 and the words
// under it). That is the light itself, and at the least sensitive setting it
// falls between two counts:
//
//   counts             x       x^4 term      x^3 term     x^2 term       x term           lux
//   10 163   21 854.5152   137 180.3868  -98 039.2795  38 920.2851  21 904.7806   99 966.1730
//   10 164   21 856.6656   137 234.3869  -98 068.2224  38 927.9447  21 906.9359  100 001.0451
//
// So 10 163 counts there are a light, the most a steady light gives, and
// 10 164 are too bright: no lux is made of them, though the sensor is under a
// sixth full. The chart would make a lux of any counts there, and puts a
// question beside it: "Ambient light really >= 200 klx?" (Fig. 23).
void test_at_the_least_sensitive_setting_10_163_counts_are_a_light_and_10_164_are_too_bright(void) {
  Taken taken = take(Counts{{20000, 20000, 10163}});
  assertSetTo({kEighth100, kEighth50, kEighth25}, taken);
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 99966.17f, taken.lux);

  taken = take(Counts{{20000, 20000, 10164}});
  assertSetTo({kEighth100, kEighth50, kEighth25}, taken);
  assertIs(Reading::Kind::TooBright, taken.kind);
  TEST_ASSERT_TRUE(std::isnan(taken.lux));
}

// And so is everything past it, a steady light among them. 30 000 lx by the
// table is 30 000 / 2.1504 = 13 951 counts there, which the formula would make
// 336 917 lx, and 65 534 counts, a count short of full, 212 649 133 lx: both
// were read as lights while only a full sensor was too bright.
void test_past_what_the_correction_is_fitted_for_no_counts_are_a_light(void) {
  Taken taken = take(SteadyLight{30000.0f});
  assertSetTo({kEighth100, kEighth50, kEighth25}, taken);
  assertIs(Reading::Kind::TooBright, taken.kind);

  taken = take(Counts{{65535, 65535, 65534}});
  assertSetTo({kEighth100, kEighth50, kEighth25}, taken);
  assertIs(Reading::Kind::TooBright, taken.kind);
}

// A sensor with more light than its 16 bits can count gives 65 535 at every
// integration time: it is full. All its counts are the most light a setting
// can count, "maximum ... before saturation occurs" ([AN] page 9; page 5, the
// table, "Maximum possible illumination"), so the light is that much or more,
// by an amount nobody knows. The time comes down to 25 ms as for any light
// that bright, and there, at gain 1/8, nothing is less sensitive: the reading
// is too bright, and no lux is made of it. That is 65 535 x 2.1504 = 140 926 lx
// by the table, the data sheet's "Detectable maximum illuminance" of
// 140 000 lx ([DS] page 2), and six times the counts at which the reading is
// too bright already (above).
void test_a_sensor_that_is_full_at_the_least_sensitive_setting_is_too_bright(void) {
  Taken taken = take(Counts{{65535}});
  assertSetTo({kEighth100, kEighth50, kEighth25}, taken);
  assertIs(Reading::Kind::TooBright, taken.kind);
}

// A full sensor is no reading at a setting that has a less sensitive one to
// go to. At gain 1/8 or 1/4 that is a shorter time, as for any counts over
// 10 000. At gain 1 or 2 a full sensor is 275 lx or more by the table, over
// the 100 lx those gains are kept to, so the reading starts again at the least
// gain, as below.
//
// That leaves gain 1/4 at 25 ms, which only a light that changes gets to.
// The most light is the same light there, and a count is half as much, so it
// falls between twice the counts:
//
//   counts             x       x^4 term      x^3 term     x^2 term       x term           lux
//   20 327   21 855.5904   137 207.3848  -98 053.7502  38 924.1148  21 905.8583   99 983.6077
//   20 328   21 856.6656   137 234.3869  -98 068.2224  38 927.9447  21 906.9359  100 001.0451
//
// Past it the reading is too bright there and then. Gain 1/8 is not tried: it
// would count the same light, which is past the most at any setting. A full
// sensor there is 65 535 x 1.0752 = 70 463 lx by the table or more, three
// times past it, and is too bright as well.
//
// Here the light is dim at first and then floods the sensor.
void test_at_gain_a_quarter_and_25_ms_20_327_counts_are_a_light_and_more_are_too_bright(void) {
  const Sensitivity kQuarter50 = {Gain::Quarter, IntegrationTime::Ms50};
  const Sensitivity kQuarter25 = {Gain::Quarter, IntegrationTime::Ms25};
  Taken taken = take(Counts{{50, 65535, 65535, 20327}});
  assertSetTo({kEighth100, kQuarter100, kQuarter50, kQuarter25}, taken);
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 99983.61f, taken.lux);

  for (uint16_t tooMany : {20328, 65535}) {
    taken = take(Counts{{50, 65535, 65535, tooMany}});
    assertSetTo({kEighth100, kQuarter100, kQuarter50, kQuarter25}, taken);
    assertIs(Reading::Kind::TooBright, taken.kind);
  }
}

// At gain 2 and 100 ms a full sensor is 65 535 x 0.0336 = 2202 lx by the
// table: the reading starts again at gain 1/8, where 400 counts are 219.2107
// lx (worked below).
void test_a_full_sensor_at_gain_2_starts_the_reading_again(void) {
  Taken taken = take(Counts{{50, 90, 90, 65535, 400}});
  assertSetTo({kEighth100, kQuarter100, kOne100, kTwo100, kEighth100}, taken);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 219.2107f, taken.lux);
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
  Taken taken = take(Counts{{0, 14286, 7143}});
  assertSetTo({kEighth100, kTwo800, kTwo400}, taken);
  TEST_ASSERT_EQUAL_FLOAT(60.0012f, taken.lux);
}

// A light that never steadies, a strobe say, could keep a reading starting
// again for ever, and the meter with it. By Vishay's chart, a step at a time, a
// steady light takes counts at seven sensitivities at most, and a light that
// changes once at twice that, so the fourteenth counts are the last. They are asked what any counts are. Where
// the rule would go on from them there is nowhere left to go, and the reading
// is unsteady: it has no light, and no average of the fourteen is taken.
//
// Here the sensor counts 50 at the two low gains and 3000 at gain 1, which
// starts the reading again every third time. The fourteenth is the second of
// a round, at gain 1/4, and 50 counts there are too few.
void test_a_light_that_never_steadies_ends_the_reading_at_its_fourteenth_counts_as_unsteady(void) {
  Taken taken = take([](Sensitivity sensitivity, int) -> uint16_t {
    return sensitivity.gain == Gain::One ? 3000 : 50;
  });
  TEST_ASSERT_EQUAL(14, taken.at.size());
  TEST_ASSERT_TRUE(kQuarter100 == taken.at.back());
  assertIs(Reading::Kind::Unsteady, taken.kind);
}

namespace {
// Thirteen counts of that light, which bring the rule to gain 1/4 and 100 ms
// for its fourteenth, and then the fourteenth.
Counts fourteenthAtAQuarter(uint16_t fourteenth) {
  return Counts{{50, 50, 3000, 50, 50, 3000, 50, 50, 3000, 50, 50, 3000, 50, fourteenth}};
}
}  // namespace

// The fourteenth counts are a result where they are a fair reading by
// themselves: in range at their own sensitivity, by the rule's own two
// questions. At gain 1/4 and 100 ms that is more than 100 counts and no more
// than 10 000.
//
// 101 counts are 27.1488 lx by the table, and with the correction 27.2711
// (test_readings works it). 10 000 are 2688 lx by the table, and with the
// correction 31.3938 - 182.4166 + 588.7788 + 2694.1824 = 3131.938. 100 are too
// few, and 10 001 too many: the rule would go on, and the reading is unsteady.
// So is a full sensor there.
void test_the_fourteenth_counts_are_a_light_only_in_range_at_their_own_sensitivity(void) {
  assertIs(Reading::Kind::Unsteady, take(fourteenthAtAQuarter(100)).kind);

  Taken taken = take(fourteenthAtAQuarter(101));
  TEST_ASSERT_EQUAL(14, taken.at.size());
  TEST_ASSERT_TRUE(kQuarter100 == taken.at.back());
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_FLOAT_WITHIN(0.001f, 27.2711f, taken.lux);

  taken = take(fourteenthAtAQuarter(10000));
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 3131.938f, taken.lux);

  assertIs(Reading::Kind::Unsteady, take(fourteenthAtAQuarter(10001)).kind);
  assertIs(Reading::Kind::Unsteady, take(fourteenthAtAQuarter(65535)).kind);
}

// At gain 1 the fourteenth counts are in range up to the 100 lx the gain is
// kept to: 1488 counts are 99.9936 lx, a light, and 1489 are 100.0608, from
// which the rule would start again.
//
// The fourteenth is at gain 1 here. Two rounds of four end at gain 2 and
// 100 ms, where 5000 counts are 168 lx and start the reading again. A round
// of three ends at gain 1 on 3000 counts. Then gain 1/8, 1/4, and 1.
void test_the_fourteenth_counts_at_gain_1_are_a_light_up_to_100_lux(void) {
  auto fourteenthAtOne = [](uint16_t fourteenth) {
    return Counts{{50, 50, 50, 5000, 50, 50, 50, 5000, 50, 50, 3000, 50, 50, fourteenth}};
  };
  Taken taken = take(fourteenthAtOne(1488));
  TEST_ASSERT_EQUAL(14, taken.at.size());
  TEST_ASSERT_TRUE(kOne100 == taken.at.back());
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_EQUAL_FLOAT(99.9936f, taken.lux);

  assertIs(Reading::Kind::Unsteady, take(fourteenthAtOne(1489)).kind);
}

// And at gain 2, where a count at 100 ms is 0.0336 lx: 2976 counts are
// 99.9936 lx, a light, and 2977 are 100.0272. Two rounds of three and one of
// four, ten counts, and then gain 1/8, 1/4, 1 and 2.
void test_the_fourteenth_counts_at_gain_2_are_a_light_up_to_100_lux(void) {
  auto fourteenthAtTwo = [](uint16_t fourteenth) {
    return Counts{{50, 50, 3000, 50, 50, 3000, 50, 50, 50, 5000, 50, 50, 50, fourteenth}};
  };
  Taken taken = take(fourteenthAtTwo(2976));
  TEST_ASSERT_EQUAL(14, taken.at.size());
  TEST_ASSERT_TRUE(kTwo100 == taken.at.back());
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_EQUAL_FLOAT(99.9936f, taken.lux);

  assertIs(Reading::Kind::Unsteady, take(fourteenthAtTwo(2977)).kind);
}

// At 25 ms nothing is shorter, so more than 10 000 counts are in range, up to
// the most light that is read. At gain 1/4 there, which only a light that
// changes gets to, 10 001 counts are a light, and so are 20 327, of
// 99 983.61 lx (worked above). 20 328 and a full sensor are too bright, at
// the fourteenth counts as at any: nothing is further on from them, so they
// are not unsteady. The same ten counts as above, then 50 at gain 1/8, 20 000
// at gain 1/4 and 100 ms, 20 000 at 50 ms, and the fourteenth at 25 ms.
void test_the_fourteenth_counts_at_gain_a_quarter_and_25_ms_are_a_light_or_too_bright(void) {
  const Sensitivity kQuarter25 = {Gain::Quarter, IntegrationTime::Ms25};
  auto fourteenthAtQuarter25 = [](uint16_t fourteenth) {
    return Counts{{50, 50, 3000, 50, 50, 3000, 50, 50, 50, 5000, 50, 20000, 20000, fourteenth}};
  };
  Taken taken = take(fourteenthAtQuarter25(20327));
  TEST_ASSERT_EQUAL(14, taken.at.size());
  TEST_ASSERT_TRUE(kQuarter25 == taken.at.back());
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 99983.61f, taken.lux);

  assertIs(Reading::Kind::Light, take(fourteenthAtQuarter25(10001)).kind);
  assertIs(Reading::Kind::TooBright, take(fourteenthAtQuarter25(20328)).kind);
  assertIs(Reading::Kind::TooBright, take(fourteenthAtQuarter25(65535)).kind);
}

// The two ends end a reading whatever the try, since nothing is further on
// there.
//
// The dark end. No counts at the start bring the rule to gain 2 and 800 ms,
// where 30 000 counts are 30 000 x 0.0042 = 126 lx and start it again. Six
// rounds of that, a seventh start in the dark, and the fourteenth is at gain 2
// and 800 ms: 14 counts are
// too dark, 15 are a light of 0.063 lx, and 100, too few anywhere else, are
// 100 x 0.0042 = 0.42 lx.
void test_the_fourteenth_counts_at_the_most_sensitive_setting_are_too_dark_or_a_light(void) {
  auto fourteenthAtTwo800 = [](uint16_t fourteenth) {
    return Counts{{0, 30000, 0, 30000, 0, 30000, 0, 30000, 0, 30000, 0, 30000, 0, fourteenth}};
  };
  Taken taken = take(fourteenthAtTwo800(14));
  TEST_ASSERT_EQUAL(14, taken.at.size());
  TEST_ASSERT_TRUE(kTwo800 == taken.at.back());
  assertIs(Reading::Kind::TooDark, taken.kind);

  taken = take(fourteenthAtTwo800(15));
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_EQUAL_FLOAT(0.063f, taken.lux);

  taken = take(fourteenthAtTwo800(100));
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_EQUAL_FLOAT(0.42f, taken.lux);
}

// The bright end. Two rounds of four and one of three, eleven counts, and
// then the sensor is flooded: 20 000 counts at gain 1/8 and 100 ms, 20 000 at
// 50 ms, and the fourteenth at 25 ms. Full, or 10 164 counts, it is too
// bright. With 10 163 it is a light, of the 99 966.17 lx worked above.
void test_the_fourteenth_counts_at_the_least_sensitive_setting_are_too_bright_or_a_light(void) {
  auto fourteenthAtEighth25 = [](uint16_t fourteenth) {
    return Counts{{50, 50, 50, 5000, 50, 50, 50, 5000, 50, 50, 3000, 20000, 20000, fourteenth}};
  };
  Taken taken = take(fourteenthAtEighth25(65535));
  TEST_ASSERT_EQUAL(14, taken.at.size());
  TEST_ASSERT_TRUE(kEighth25 == taken.at.back());
  assertIs(Reading::Kind::TooBright, taken.kind);
  assertIs(Reading::Kind::TooBright, take(fourteenthAtEighth25(10164)).kind);

  taken = take(fourteenthAtEighth25(10163));
  assertIs(Reading::Kind::Light, taken.kind);
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 99966.17f, taken.lux);
}

// What became of a reading is one of five, and only a light has a lux. The
// fifth is not the rule's to find: a sensor that does not answer gives no
// counts to ask anything of, and whoever was reading it says so. A reading
// that has been handed no counts has had no answer.
void test_only_a_light_has_a_lux_and_no_answer_is_none_of_the_other_four(void) {
  for (Reading none : {Reading::tooDark(), Reading::tooBright(), Reading::unsteady(),
                       Reading::noAnswer()}) {
    TEST_ASSERT_FALSE(none.lux().has_value());
  }
  assertIs(Reading::Kind::TooDark, Reading::tooDark().kind());
  assertIs(Reading::Kind::TooBright, Reading::tooBright().kind());
  assertIs(Reading::Kind::Unsteady, Reading::unsteady().kind());
  assertIs(Reading::Kind::NoAnswer, Reading::noAnswer().kind());
  assertIs(Reading::Kind::NoAnswer, SensorReading().reading().kind());
}

// A light that did not come straight from the rule, as a test's own, is a
// reading only where the rule could have given it: from the floor's 0.063 lx
// (15 x 0.0042) to the 100 000 lx Vishay measured its sensor to and fitted its
// correction to ([AN] page 10: Fig. 8, "up to 100 klx", Fig. 9, and "good
// linear results up to high lux values even up to around 100 klux"). Anything
// else is no reading at all: 0.0588 lx is 14 counts, and 100 001 lx is past
// what the correction is fitted for. So is the 212 649 133 lx the formula made
// of a count short of full at the least sensitive setting, which was the most
// a reading could be while every count short of full was read.
void test_a_light_from_outside_the_rule_is_a_reading_only_where_the_rule_could_have_given_it(void) {
  TEST_ASSERT_TRUE(Reading::light(862.0f).has_value());
  TEST_ASSERT_EQUAL_FLOAT(862.0f, luxOf(*Reading::light(862.0f)));
  TEST_ASSERT_TRUE(Reading::light(0.0631f).has_value());
  TEST_ASSERT_FALSE(Reading::light(0.0588f).has_value());
  TEST_ASSERT_TRUE(Reading::light(100000.0f).has_value());
  TEST_ASSERT_FALSE(Reading::light(100001.0f).has_value());
  TEST_ASSERT_FALSE(Reading::light(212.64e6f).has_value());
  TEST_ASSERT_FALSE(Reading::light(0.0f).has_value());
  TEST_ASSERT_FALSE(Reading::light(-5.0f).has_value());
  TEST_ASSERT_FALSE(Reading::light(NAN).has_value());
  TEST_ASSERT_FALSE(Reading::light(INFINITY).has_value());
}

// The fake parts, which the tests and the simulator's page run the meter on,
// have no sensor, and stand one in: the counts an ideal sensor would give for a light, which are the sums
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
  RUN_TEST(test_held_a_full_sensor_is_too_bright_and_a_light_under_the_floor_is_too_dark);
  RUN_TEST(test_held_counts_that_make_more_light_than_the_correction_is_fitted_for_are_too_bright);
  RUN_TEST(test_a_reading_says_the_counts_it_ended_on);
  RUN_TEST(test_each_integration_time_says_its_milliseconds);
  RUN_TEST(test_the_sensor_is_rested_after_a_change_for_its_start_and_1_3_integration_times);
  RUN_TEST(test_fewer_than_15_counts_at_the_most_sensitive_setting_are_too_dark);
  RUN_TEST(test_a_reading_starts_at_gain_an_eighth_and_100_ms_and_ends_there_in_ordinary_light);
  RUN_TEST(test_with_100_counts_or_fewer_the_gain_goes_up_to_a_quarter);
  RUN_TEST(test_still_too_few_the_gain_goes_up_to_1);
  RUN_TEST(test_still_too_few_the_gain_goes_up_to_2);
  RUN_TEST(test_at_gain_2_the_integration_time_goes_up_to_800_ms);
  RUN_TEST(test_at_the_most_sensitive_setting_the_reading_ends_however_few_the_counts);
  RUN_TEST(test_a_step_is_passed_over_only_where_a_count_more_would_still_be_too_few);
  RUN_TEST(test_a_first_count_of_none_in_a_good_light_still_ends_in_the_true_light);
  RUN_TEST(test_a_reading_of_14_counts_at_the_most_sensitive_setting_is_too_dark_and_of_15_is_a_light);
  RUN_TEST(test_100_counts_are_too_few_and_101_are_a_reading);
  RUN_TEST(test_with_more_than_10_000_counts_the_integration_time_comes_down_to_50_ms);
  RUN_TEST(test_still_too_many_the_integration_time_comes_down_to_25_ms);
  RUN_TEST(test_10_000_counts_are_a_reading_and_10_001_are_too_many);
  RUN_TEST(test_at_25_ms_the_reading_ends_on_more_than_10_000_counts);
  RUN_TEST(test_at_the_least_sensitive_setting_10_163_counts_are_a_light_and_10_164_are_too_bright);
  RUN_TEST(test_past_what_the_correction_is_fitted_for_no_counts_are_a_light);
  RUN_TEST(test_a_sensor_that_is_full_at_the_least_sensitive_setting_is_too_bright);
  RUN_TEST(test_at_gain_a_quarter_and_25_ms_20_327_counts_are_a_light_and_more_are_too_bright);
  RUN_TEST(test_a_full_sensor_at_gain_2_starts_the_reading_again);
  RUN_TEST(test_more_than_100_lux_at_gain_1_starts_the_reading_again);
  RUN_TEST(test_more_than_100_lux_at_gain_2_starts_the_reading_again);
  RUN_TEST(test_100_lux_at_gain_1_is_a_reading_and_a_count_more_is_not);
  RUN_TEST(test_too_many_counts_of_100_lux_or_less_at_gain_2_bring_the_time_down);
  RUN_TEST(test_a_light_that_never_steadies_ends_the_reading_at_its_fourteenth_counts_as_unsteady);
  RUN_TEST(test_the_fourteenth_counts_are_a_light_only_in_range_at_their_own_sensitivity);
  RUN_TEST(test_the_fourteenth_counts_at_gain_1_are_a_light_up_to_100_lux);
  RUN_TEST(test_the_fourteenth_counts_at_gain_2_are_a_light_up_to_100_lux);
  RUN_TEST(test_the_fourteenth_counts_at_gain_a_quarter_and_25_ms_are_a_light_or_too_bright);
  RUN_TEST(test_the_fourteenth_counts_at_the_most_sensitive_setting_are_too_dark_or_a_light);
  RUN_TEST(test_the_fourteenth_counts_at_the_least_sensitive_setting_are_too_bright_or_a_light);
  RUN_TEST(test_only_a_light_has_a_lux_and_no_answer_is_none_of_the_other_four);
  RUN_TEST(test_a_light_from_outside_the_rule_is_a_reading_only_where_the_rule_could_have_given_it);
  RUN_TEST(test_a_stand_in_sensor_counts_vishays_5581_for_the_light_of_its_example);
  RUN_TEST(test_a_stand_in_sensor_counts_by_the_table_alone_at_gains_1_and_2);
  RUN_TEST(test_a_stand_in_sensor_counts_no_more_than_its_16_bits_hold_and_no_fewer_than_none);
  RUN_TEST(test_a_stand_in_sensors_white_channel_counts_twice_its_ordinary_counts);
  return UNITY_END();
}
