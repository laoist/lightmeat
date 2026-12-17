// SPDX-License-Identifier: GPL-3.0-or-later

// The firmware: it stands the real reading button, knob, settings button,
// power switch, sensor, screen and memory behind Parts, for the meter in lib/
// to drive. Everything the meter does, including the order it wakes, reads,
// stores and sleeps in, is in lib/ and tested there (docs/adr/0003,
// docs/adr/0004). This file only reads pins and does what it is asked.
//
// It builds, but it has not yet run on real parts.
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#include <U8g2lib.h>

#include "display.h"
#include "run.h"

namespace {

// Wiring, as in docs/spec-v1.md. Each switch joins its pin to GND when closed.
// The first four pins can wake the board from sleep. The screen and the sensor
// share the board's I2C pins (SDA on D4, SCL on D5).
const uint8_t kReadingButton = D0;
const uint8_t kKnobA = D1;
const uint8_t kKnobB = D3;
const uint8_t kKnobPush = D8;
const uint8_t kWakingPins[] = {kReadingButton, kKnobA, kKnobB, kKnobPush};
// D7 cannot wake the board, and the settings button is not meant to: it is
// only read.
const uint8_t kSettingsButton = D7;
// The power switch's middle leg. Its other two legs are on 3V3 and GND: at GND
// it is off, as a closed control is, and at 3V3 it is on. It can wake the
// board, at a level of its own (docs/adr/0006).
const uint8_t kPowerSwitch = D9;

U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Preferences memory;  // the board's flash, which keeps its contents with no battery

// The sensor is spoken to directly, with no library between: a command code,
// and a 16-bit word with its low byte first. What is sent to it, and what its
// counts mean, are in lib/sensor. Answers whether the sensor took it.
bool writeSensor(const SensorWrite& write) {
  Wire.beginTransmission(kSensorAddress);
  Wire.write(write.command);
  Wire.write(lowByte(write.word));
  Wire.write(highByte(write.word));
  return Wire.endTransmission() == 0;
}

// Reads a 16-bit word from the sensor, in the same exchange as it is asked
// for, with no stop between: two bytes, the low one first. Fewer is no answer.
bool readSensor(uint8_t command, uint16_t& value) {
  Wire.beginTransmission(kSensorAddress);
  Wire.write(command);
  Wire.endTransmission(false);
  bool answered = Wire.requestFrom(kSensorAddress, static_cast<uint8_t>(2)) == 2;
  uint8_t low = Wire.read();
  value = word(Wire.read(), low);
  return answered;
}

Knob knob;
volatile int turned = 0;  // clicks of the knob not yet acted on

bool closed(uint8_t pin) { return digitalRead(pin) == LOW; }

// The knob is followed from an interrupt, so that a quick turn is not missed
// while the screen is being redrawn.
void IRAM_ATTR onKnobTurn() { turned = turned + knob.update(closed(kKnobA), closed(kKnobB)); }

int takeTurned() {
  noInterrupts();
  int clicks = turned;
  turned = 0;
  interrupts();
  return clicks;
}

// Lets a control wake the board. The pull-up that holds its pin high has to
// stay powered through the sleep.
uint64_t waker(uint8_t pin) {
  rtc_gpio_pullup_en(static_cast<gpio_num_t>(pin));
  rtc_gpio_pulldown_dis(static_cast<gpio_num_t>(pin));
  return 1ULL << pin;
}

// What woke the board; nothing after a power-up or reset.
Woke whatWoke() {
  uint32_t causes = esp_sleep_get_wakeup_causes();
  if (causes & BIT(ESP_SLEEP_WAKEUP_EXT0)) return Woke::PowerSwitch;
  if (causes & BIT(ESP_SLEEP_WAKEUP_TIMER)) return Woke::Timer;
  if (esp_sleep_get_ext1_wakeup_status() & (1ULL << kReadingButton)) return Woke::ReadingButton;
  if (causes & BIT(ESP_SLEEP_WAKEUP_EXT1)) return Woke::OtherControl;
  return Woke::PowerUp;
}

class Board final : public Parts {
 public:
  ControlStates controls() override {
    // Each by its name, so that no two can be swapped unseen.
    ControlStates now{};
    now.readingButton = closed(kReadingButton);
    now.knobPush = closed(kKnobPush);
    now.knobA = closed(kKnobA);
    now.knobB = closed(kKnobB);
    now.knobClicks = takeTurned();
    now.settingsButton = closed(kSettingsButton);
    now.switchedOff = closed(kPowerSwitch);
    return now;
  }

  // There is a sensor if something answers at its address, asked each time.
  bool hasSensor() override {
    Wire.beginTransmission(kSensorAddress);
    return Wire.endTransmission() == 0;
  }
  bool setSensor(Sensitivity sensitivity) override {
    bool taken = true;
    for (const SensorWrite& write : writesToSet(sensitivity)) taken &= writeSensor(write);
    return taken;
  }
  bool sensorCounts(uint16_t& counts) override {
    return readSensor(kSensorCountsCommand, counts);
  }
  bool sensorWhiteCounts(uint16_t& counts) override {
    return readSensor(kSensorWhiteCountsCommand, counts);
  }

  void show(const ScreenText& text) override {
    drawScreen(oled.getU8g2(), text);
    oled.sendBuffer();
  }

  size_t load(const char* name, void* bytes, size_t length) override {
    return memory.getBytes(name, bytes, length);
  }
  bool store(const char* name, const void* bytes, size_t length) override {
    return memory.putBytes(name, bytes, length) == length;
  }

  // Waking restarts the program from setup(), so this never returns.
  void sleep(const SleepOrder& order) override {
    detachInterrupt(digitalPinToInterrupt(kKnobA));
    detachInterrupt(digitalPinToInterrupt(kKnobB));
    oled.setPowerSave(1);
    writeSensor(kSensorShutDown);

    // A control wakes the board by joining its pin to GND.
    uint64_t wakers = 0;
    if (order.readingButton) wakers |= waker(kReadingButton);
    if (order.knobPush) wakers |= waker(kKnobPush);
    if (order.knobA) wakers |= waker(kKnobA);
    if (order.knobB) wakers |= waker(kKnobB);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    if (wakers != 0) esp_sleep_enable_ext1_wakeup_io(wakers, ESP_EXT1_WAKEUP_ANY_LOW);
    if (order.wakeAfterSeconds != 0) {
      esp_sleep_enable_timer_wakeup(order.wakeAfterSeconds * 1000000ULL);
    }
    // The power switch wakes the board by being moved from where the meter
    // last saw it: to 3V3 from off, to GND from on. The controls wake it
    // together on one level, so the switch has the chip's other way of waking
    // on a pin, which watches one pin for a level of its own.
    //
    // The switch holds its pin one way or the other, so the pin needs no
    // pull-up. It has the board's all the same while the switch is at 3V3,
    // where a pull-up draws nothing, so that a board with nothing on the pin
    // takes itself to be switched on. Through an off it has none: at GND a
    // pull-up would draw current for as long as the meter stayed off.
    gpio_num_t powerSwitch = static_cast<gpio_num_t>(kPowerSwitch);
    if (order.switchedOff) {
      rtc_gpio_pullup_dis(powerSwitch);
    } else {
      rtc_gpio_pullup_en(powerSwitch);
    }
    rtc_gpio_pulldown_dis(powerSwitch);
    esp_sleep_enable_ext0_wakeup(powerSwitch, order.switchedOff ? HIGH : LOW);
    esp_deep_sleep_start();
  }
};

Board board;
Run run(board);

}  // namespace

void setup() {
  Woke woke = whatWoke();
  for (uint8_t pin : kWakingPins) {
    rtc_gpio_deinit(static_cast<gpio_num_t>(pin));  // hand the pin back after sleep
    pinMode(pin, INPUT_PULLUP);
  }
  pinMode(kSettingsButton, INPUT_PULLUP);
  rtc_gpio_deinit(static_cast<gpio_num_t>(kPowerSwitch));
  pinMode(kPowerSwitch, INPUT_PULLUP);

  Wire.begin();
  oled.begin();
  memory.begin("lightmeat");

  attachInterrupt(digitalPinToInterrupt(kKnobA), onKnobTurn, CHANGE);
  attachInterrupt(digitalPinToInterrupt(kKnobB), onKnobTurn, CHANGE);
  run.start(woke, millis());
}

void loop() { run.step(millis()); }
