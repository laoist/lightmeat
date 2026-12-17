// SPDX-License-Identifier: GPL-3.0-or-later

#include <unity.h>

#include <optional>

#include "battery.h"

// What the meter makes of its battery's voltage (lib/meter/battery): the
// voltage from what its pin reads, and whether the battery is low. Behaviour
// is as docs/spec-v1.md, "Wiring" and "Power and memory", describes it. The
// voltages are in millivolts. That the run asks the parts for the pin's, and
// when, is tested in test/test_run, and what the diagnostics screen says of
// each in test/test_diagnostics.

void setUp(void) {}
void tearDown(void) {}

namespace {

// Sixteen samples of the pin: so many of one voltage, and the rest of another.
std::optional<uint16_t> batteryFrom(int count, uint16_t millivolts, uint16_t rest) {
  uint16_t samples[kBatterySamples];
  for (int i = 0; i < kBatterySamples; i++) samples[i] = i < count ? millivolts : rest;
  return batteryFromPin(samples);
}

}  // namespace

// The pin sits at half the battery's voltage, behind two equal resistors, and
// is sampled sixteen times for one voltage: the battery's is the mean of the
// sixteen, doubled. Sixteen of 1935 mV are a battery at 3870 mV. Eight of 1930
// and eight of 1940 have the same mean, and are the same battery. Fifteen of
// 1750 and one of 1751 add up to 28 001, and twice their mean is 3500.125,
// which is cut to 3500.
//
// More than 16 bits of millivolts cannot be a battery, or anything the pin
// reads, and comes out as the most that 16 bits hold.
void test_the_batterys_voltage_is_twice_the_mean_of_sixteen_samples_of_its_pin(void) {
  TEST_ASSERT_EQUAL(16, kBatterySamples);
  TEST_ASSERT_EQUAL(3870, batteryFrom(16, 1935, 0).value_or(0));
  TEST_ASSERT_EQUAL(3870, batteryFrom(8, 1930, 1940).value_or(0));
  TEST_ASSERT_EQUAL(3500, batteryFrom(15, 1750, 1751).value_or(0));
  TEST_ASSERT_EQUAL(4200, batteryFrom(16, 2100, 0).value_or(0));
  TEST_ASSERT_EQUAL(65535, batteryFrom(16, 40000, 0).value_or(0));
}

// A sample of 0 is one the board could not take: its way of reading the pin
// answers 0 for that, and has no other way to say so. With one among the
// sixteen there is no voltage at all. Counted in, it would make a battery
// that is not low into one that is: fifteen samples of 1800 mV are a battery
// at 3600 mV, and with a 0 for the sixteenth twice their mean is 3375. A pin
// that reads nothing every time is no voltage either.
void test_a_sample_of_nothing_among_the_sixteen_leaves_no_voltage(void) {
  TEST_ASSERT_EQUAL(3600, batteryFrom(16, 1800, 0).value_or(0));
  TEST_ASSERT_FALSE(batteryFrom(15, 1800, 0).has_value());
  TEST_ASSERT_FALSE(batteryFrom(1, 0, 1800).has_value());
  TEST_ASSERT_FALSE(batteryFrom(16, 0, 0).has_value());
}

// A battery is low from the first reading under 3.50 V. A new one is not: it
// has not been read.
void test_a_battery_is_low_once_it_reads_under_3500_millivolts(void) {
  Battery battery;
  TEST_ASSERT_FALSE(battery.low());
  TEST_ASSERT_FALSE(battery.millivolts().has_value());

  battery.see(3900);
  TEST_ASSERT_FALSE(battery.low());
  TEST_ASSERT_EQUAL(3900, battery.millivolts().value_or(0));

  battery.see(3499);
  TEST_ASSERT_TRUE(battery.low());
  TEST_ASSERT_EQUAL(3499, battery.millivolts().value_or(0));
}

// A cell at the line does not come and go. Its voltage moves a few millivolts
// with what the screen is lighting, so between going low, under 3.50 V, and
// coming back, at 3.60 V, there is a tenth of a volt in which it stays as it
// was: not low on the way down, and low on the way up.
void test_between_3500_and_3600_millivolts_a_battery_stays_as_it_was(void) {
  Battery battery;
  battery.see(3600);
  TEST_ASSERT_FALSE(battery.low());
  battery.see(3500);  // the line itself is not under it
  TEST_ASSERT_FALSE(battery.low());
  battery.see(3499);
  TEST_ASSERT_TRUE(battery.low());
  // It sags and recovers about the line, and is low all the while.
  for (uint16_t millivolts : {3500, 3495, 3505, 3550, 3599}) {
    battery.see(millivolts);
    TEST_ASSERT_TRUE(battery.low());
  }
  battery.see(3600);
  TEST_ASSERT_FALSE(battery.low());
  // And on the way down again it is not low until it is under the line.
  for (uint16_t millivolts : {3599, 3550, 3501, 3500}) {
    battery.see(millivolts);
    TEST_ASSERT_FALSE(battery.low());
  }
  battery.see(3499);
  TEST_ASSERT_TRUE(battery.low());
}

// A meter built without the three parts that bring the battery to the pin, or
// with a joint of theirs open, reads next to nothing there. Under 2.00 V is
// less than any cell that runs the board has, so it is no battery at all, and
// never low: the meter does not warn of a battery it cannot see. A low battery
// that then reads so is no longer said to be low either.
void test_a_reading_under_2000_millivolts_is_no_battery_and_is_never_low(void) {
  Battery battery;
  TEST_ASSERT_FALSE(battery.missing());  // not known to be, before it is read
  battery.see(0);
  TEST_ASSERT_FALSE(battery.low());
  TEST_ASSERT_TRUE(battery.missing());
  TEST_ASSERT_EQUAL(0, battery.millivolts().value_or(9999));
  battery.see(1999);
  TEST_ASSERT_FALSE(battery.low());
  TEST_ASSERT_TRUE(battery.missing());

  // From 2.00 V it is a battery, and one that is low.
  battery.see(2000);
  TEST_ASSERT_TRUE(battery.low());
  TEST_ASSERT_FALSE(battery.missing());
  battery.see(1999);
  TEST_ASSERT_FALSE(battery.low());
  battery.see(3900);
  TEST_ASSERT_FALSE(battery.missing());
}

// A reading that could not be made says nothing of the battery. There is then
// no voltage to show, and the battery is as it was: not low if it was not, as
// a meter whose pin can never be read is for good, and low still if it was.
void test_a_reading_that_could_not_be_made_leaves_the_battery_as_it_was(void) {
  Battery battery;
  TEST_ASSERT_TRUE(battery.awaited());
  battery.see(std::nullopt);
  TEST_ASSERT_FALSE(battery.awaited());
  TEST_ASSERT_FALSE(battery.low());
  TEST_ASSERT_FALSE(battery.millivolts().has_value());
  TEST_ASSERT_FALSE(battery.missing());

  battery.see(3400);
  TEST_ASSERT_TRUE(battery.low());
  battery.see(std::nullopt);
  TEST_ASSERT_TRUE(battery.low());
  TEST_ASSERT_FALSE(battery.millivolts().has_value());

  battery.see(3900);
  TEST_ASSERT_FALSE(battery.low());
  battery.see(std::nullopt);
  TEST_ASSERT_FALSE(battery.low());
}

// While the battery charges the pin reads the cell with the charger on it,
// which is the cell's voltage raised by the charge: 4.20 V at the most, the
// charger's limit (Seeed's data sheet for the board, Table 4-3). That is
// simply a voltage that is not low, so nothing has to tell that a charger is
// there. A low cell put on charge is low until it has taken enough to read
// 3.60 V. Unplugged again, it is not low until it reads under 3.50 V, which a
// cell that was charged for a few minutes does at once.
void test_a_battery_on_charge_is_not_low_once_it_reads_what_a_charge_brings(void) {
  Battery battery;
  battery.see(3400);  // low, and now plugged in
  TEST_ASSERT_TRUE(battery.low());
  battery.see(3480);  // the charge has raised it a little: still low
  TEST_ASSERT_TRUE(battery.low());
  battery.see(3650);
  TEST_ASSERT_FALSE(battery.low());
  battery.see(4200);  // charged
  TEST_ASSERT_FALSE(battery.low());

  battery.see(3650);  // unplugged after a few minutes on charge, and falling back
  TEST_ASSERT_FALSE(battery.low());
  battery.see(3450);
  TEST_ASSERT_TRUE(battery.low());
}

int main(void) {
  UNITY_BEGIN();
  RUN_TEST(test_the_batterys_voltage_is_twice_the_mean_of_sixteen_samples_of_its_pin);
  RUN_TEST(test_a_sample_of_nothing_among_the_sixteen_leaves_no_voltage);
  RUN_TEST(test_a_battery_is_low_once_it_reads_under_3500_millivolts);
  RUN_TEST(test_between_3500_and_3600_millivolts_a_battery_stays_as_it_was);
  RUN_TEST(test_a_reading_under_2000_millivolts_is_no_battery_and_is_never_low);
  RUN_TEST(test_a_reading_that_could_not_be_made_leaves_the_battery_as_it_was);
  RUN_TEST(test_a_battery_on_charge_is_not_low_once_it_reads_what_a_charge_brings);
  return UNITY_END();
}
