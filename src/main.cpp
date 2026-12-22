// SPDX-License-Identifier: GPL-3.0-or-later

// The firmware: it stands the real reading button, knob, settings button,
// power switch, sensor, battery, screen and memory behind Parts, for the meter
// in lib/ to drive. Everything the meter does, including the order it wakes, reads,
// stores and sleeps in, is in lib/ and tested there (docs/adr/0003,
// docs/adr/0004). This file only reads pins and does what it is asked.
//
// It builds, but it has not yet run on real parts.
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#include <nvs.h>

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
// The pin the battery's voltage is read on. Two equal resistors, from the
// BAT+ pad under the board to this pin and from this pin to GND, put half the
// battery's voltage on it, and a capacitor from the pin to GND holds it there
// while it is read (docs/spec-v1.md, "Wiring"). It is one of the pins of the
// chip's first converter: GPIO 9, ADC1_CH8 (ESP32-S3 data sheet v2.2, Table
// 2-8).
const uint8_t kBattery = D10;

U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Preferences memory;  // the board's flash, which keeps its contents with no battery
const char* const kMemoryName = "lightmeat";

// The sensor is spoken to directly, with no library between: a command code,
// and a 16-bit word with its low byte first. What is sent to it, and what its
// counts mean, are in lib/sensor. Answers whether the sensor took it.
//
// What Wire.write answers is not looked at, here or in readSensor: it only
// puts a byte in the bus's buffer, and fails only when the buffer is full,
// which three bytes do not make it, or the bus has none, as when it never
// started. endTransmission then answers 4, which is looked at (the Arduino
// core for ESP32, 4.0.0: libraries/Wire/src/Wire.cpp).
bool writeSensor(const SensorWrite& write) {
  Wire.beginTransmission(kSensorAddress);
  Wire.write(write.command);
  Wire.write(lowByte(write.word));
  Wire.write(highByte(write.word));
  return Wire.endTransmission() == 0;
}

// Reads a 16-bit word from the sensor, in the same exchange as it is asked
// for, with no stop between: two bytes, the low one first. It is an answer
// only if every step of it was: the choice of which register to read, and
// both bytes. Anything else is no answer, and nothing is made of the bytes.
//
// In the core this is built with, the choice is not sent when it is made.
// endTransmission(false) puts nothing on the bus: it marks the exchange as
// unfinished and answers 0, or 4 when the bus has no buffer to send from.
// requestFrom then sends the choice and reads the bytes as one exchange, and
// gives no bytes if either half of it failed (the Arduino core for ESP32,
// 4.0.0: endTransmission and requestFrom in libraries/Wire/src/Wire.cpp, and
// i2cWriteReadNonStop in cores/esp32/esp32-hal-i2c-ng.c). Both answers are
// looked at all the same, so that this does not lean on how one core happens
// to work: in one that sent the choice at once, a choice the sensor did not
// take would be followed by two bytes of whichever register it was last
// asked for.
bool readSensor(uint8_t command, uint16_t& value) {
  Wire.beginTransmission(kSensorAddress);
  Wire.write(command);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(kSensorAddress, static_cast<uint8_t>(2)) != 2) return false;
  uint8_t low = Wire.read();
  value = word(Wire.read(), low);
  return true;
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

// Sets how a pin is pulled through a sleep: up or not at all, and never down.
// Answers whether the chip took both.
bool pulled(uint8_t pin, bool up) {
  gpio_num_t gpio = static_cast<gpio_num_t>(pin);
  esp_err_t pullUp = up ? rtc_gpio_pullup_en(gpio) : rtc_gpio_pullup_dis(gpio);
  return pullUp == ESP_OK && rtc_gpio_pulldown_dis(gpio) == ESP_OK;
}

// What the chip says woke the board, each thing it names: nothing after a
// power-up or a reset. Which of them the meter goes by is its own to say
// (whatWoke, in lib/meter/controls.h). Of the controls the chip says only
// that one of them woke it, which is named here as another control, and
// which of their pins were low, where the reading button's is looked for.
WakeCauses wakeCauses() {
  uint32_t reported = esp_sleep_get_wakeup_causes();
  WakeCauses causes{};
  causes.powerSwitch = (reported & BIT(ESP_SLEEP_WAKEUP_EXT0)) != 0;
  causes.timer = (reported & BIT(ESP_SLEEP_WAKEUP_TIMER)) != 0;
  causes.readingButton = (esp_sleep_get_ext1_wakeup_status() & (1ULL << kReadingButton)) != 0;
  causes.otherControl = (reported & BIT(ESP_SLEEP_WAKEUP_EXT1)) != 0;
  return causes;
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
  bool shutSensorDown() override { return writeSensor(kSensorShutDown); }

  // The pin is sampled by the core's analogReadMilliVolts, which sets the pin
  // up as the converter's the first time it is asked, at the widest of the
  // converter's ranges, which is the one that reaches the 2.1 V a full
  // battery puts on the pin, and puts the chip's own calibration to what it
  // reads (the Arduino core for ESP32, 4.0.0: cores/esp32/esp32-hal-adc.c,
  // where the range it starts with is ADC_11db).
  //
  // The core answers 0 whenever it could not sample: for a converter or a
  // calibration it could not set up, and for a conversion that failed (the
  // same file). It has no other way to say so, and the 0 is passed on as it
  // is: what a 0 means, how many samples make a voltage and what the
  // battery's voltage then is are the meter's to say (lib/meter/battery).
  // The core's answer is a signed number and the pin's millivolts are not,
  // so one under 0, which is no voltage the pin has, is passed on as 0 too.
  uint16_t batteryPinMillivolts() override {
    int32_t millivolts = analogReadMilliVolts(kBattery);
    return millivolts > 0 ? millivolts : 0;
  }

  // A dark screen is put out, which is what saves the battery through a
  // sleep: one that is only blank still draws its current. Nothing is drawn
  // for it. The screen is lit again when the board next starts (setup), and
  // the meter shows no other screen between a dark one and its sleep.
  void show(const ScreenText& text) override {
    if (text.dark != Dark::No) {
      oled.setPowerSave(1);
      return;
    }
    drawScreen(oled.getU8g2(), text);
    oled.sendBuffer();
  }

  // Asked of the memory itself and not through Preferences, whose getBytes
  // answers 0 both for no block and for one it could not read (the same core:
  // libraries/Preferences/src/Preferences.cpp). A block longer than there is
  // room for is one of another firmware's, and none of the meter's.
  std::optional<size_t> load(const char* name, void* bytes, size_t length) override {
    nvs_handle_t opened;
    esp_err_t answer = nvs_open(kMemoryName, NVS_READONLY, &opened);
    if (answer == ESP_OK) {
      answer = nvs_get_blob(opened, name, bytes, &length);
      nvs_close(opened);
    }
    if (answer == ESP_OK) return length;
    if (answer == ESP_ERR_NVS_NOT_FOUND || answer == ESP_ERR_NVS_INVALID_LENGTH) return 0;
    return std::nullopt;
  }
  // putBytes answers how many bytes it stored: all of them, or none when the
  // block could not be written or the write could not be made to last, and
  // when the memory was never opened (the Arduino core for ESP32, 4.0.0:
  // libraries/Preferences/src/Preferences.cpp, which answers 0 when
  // nvs_set_blob or nvs_commit refuses). What a store that failed leads to is
  // the meter's to say (Run::store, in lib/).
  bool store(const char* name, const void* bytes, size_t length) override {
    return memory.putBytes(name, bytes, length) == length;
  }

  // Sets the chip to wake by the ways an order names, and answers which of
  // them it armed. Each is a call the chip can refuse, and what to do about
  // one it does refuse is the meter's to say (Run::sleepBy, in lib/): nothing
  // here decides, and nothing here sleeps.
  //
  // What each call answers is Espressif's own account of it, for the ESP-IDF
  // this core carries, v6.1.1: the comments on each in esp_sleep.h and
  // driver/rtc_io.h, as installed with the core, and "Sleep Modes" in its
  // Programming Guide for the ESP32-S3
  // (https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32s3/api-reference/system/sleep_modes.html).
  // Each answers ESP_OK or an error: for a pin that is not one of the chip's
  // RTC pins, GPIO 0 to 21, for a level or an option that is not one, and
  // from the timer for a time out of its range. The pins and the levels here
  // are fixed and are right, and the meter asks for a time of seconds, so
  // none is expected to refuse. The answers are looked at against a pin moved
  // in this file to one that cannot wake the board, and a chip or a core that
  // is not this one. Why it
  // matters is on that page: "It is also possible to enter sleep modes with
  // no wakeup sources configured. In this case, the chip will be in sleep
  // modes indefinitely until external reset is applied."
  Armed arm(const SleepOrder& order) override {
    // Each order is armed afresh. The chip adds an order's pins to those it
    // was given before, so what an order before this one armed is taken away
    // first. Neither answer says anything of this order: the first refuses
    // only when nothing was armed, and the second only a pin that is not one
    // of the chip's RTC pins, and it is given none (esp_sleep.h).
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    esp_sleep_disable_ext1_wakeup_io(0);

    // A control wakes the board by joining its pin to GND. The pull-up that
    // holds its pin high has to stay powered through the sleep, so the
    // controls are armed only if every one of those was taken.
    bool pulledUp = esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON) == ESP_OK;
    uint64_t wakers = 0;
    const struct {
      bool named;
      uint8_t pin;
    } controls[] = {
        {order.readingButton, kReadingButton},
        {order.knobPush,      kKnobPush     },
        {order.knobA,         kKnobA        },
        {order.knobB,         kKnobB        },
    };
    for (const auto& control : controls) {
      if (!control.named) continue;
      pulledUp = pulled(control.pin, true) && pulledUp;
      wakers |= 1ULL << control.pin;
    }
    Armed armed{};
    armed.controls = wakers != 0 && pulledUp &&
                     esp_sleep_enable_ext1_wakeup_io(wakers, ESP_EXT1_WAKEUP_ANY_LOW) == ESP_OK;
    armed.timer = order.wakeAfterSeconds != 0 &&
                  esp_sleep_enable_timer_wakeup(order.wakeAfterSeconds * 1000000ULL) == ESP_OK;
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
    armed.powerSwitch = pulled(kPowerSwitch, !order.switchedOff) &&
                        esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(kPowerSwitch),
                                                     order.switchedOff ? HIGH : LOW) == ESP_OK;
    return armed;
  }

  // Sleeps, to be woken by what was last armed. Waking restarts the program
  // from setup(), so this never returns: esp_deep_sleep_start "does not do a
  // return (no rejection)" (esp_sleep.h).
  //
  // The screen is dark and the sensor shut down by now: the meter has both
  // done before it sleeps (Run::sleepBy, in lib/).
  void sleep() override {
    detachInterrupt(digitalPinToInterrupt(kKnobA));
    detachInterrupt(digitalPinToInterrupt(kKnobB));
    esp_deep_sleep_start();
  }

  // Starts the program again from setup(), as the board's Reset button does:
  // esp_restart "does not return", and what then started the board is not a
  // sleep ending, so wakeCauses names nothing and the meter takes itself to
  // have been powered up. The chip's pins are not reset by it (esp_system.h):
  // setup() sets each afresh, as it does on waking.
  void restart() override { ESP.restart(); }
};

Board board;
Run run(board);

}  // namespace

void setup() {
  WakeCauses causes = wakeCauses();
  // rtc_gpio_deinit refuses only a pin that is not one of the chip's RTC pins
  // (driver/rtc_io.h), and such a pin was never taken for a sleep, so there
  // is nothing its answer would change.
  for (uint8_t pin : kWakingPins) {
    rtc_gpio_deinit(static_cast<gpio_num_t>(pin));  // hand the pin back after sleep
    pinMode(pin, INPUT_PULLUP);
  }
  pinMode(kSettingsButton, INPUT_PULLUP);
  rtc_gpio_deinit(static_cast<gpio_num_t>(kPowerSwitch));
  pinMode(kPowerSwitch, INPUT_PULLUP);

  // Three parts are started here, and no answer of theirs stops the meter:
  // with any of them missing it still reads its controls and sleeps on time,
  // and waking runs this again. What each answers is from the code built in:
  // the Arduino core for ESP32, 4.0.0, and U8g2, 2.36.18.
  //
  // Wire.begin answers whether the bus was started (libraries/Wire/src/
  // Wire.cpp): false when it could not make its lock or its buffers, or the
  // chip's own I2C driver refused. The screen and the sensor are both on that
  // bus. With no bus every exchange fails, so the meter finds no sensor, and
  // has no screen to say so on.
  //
  // oled.begin always answers true (U8g2lib.h). It sends the screen its
  // settings and never learns whether a screen took them: the call that ends
  // each exchange has its answer dropped inside the library
  // (u8x8_byte_arduino_hw_i2c, in U8x8lib.cpp). So there is nothing to look
  // at, and a screen that did not start cannot say that it did not.
  //
  // memory.begin answers whether the board's memory was opened
  // (libraries/Preferences/src/Preferences.cpp). The memory keeps that answer
  // itself: unopened, it stores nothing, and says so each time it is asked.
  // Opening it to load fails the same way. So the meter starts as new, every
  // store answers that it failed, and the meter does what it does with any store that fails: it
  // tries again, and its diagnostics screen says "Store failed" (lib/meter).
  Wire.begin();
  oled.begin();
  memory.begin(kMemoryName);

  attachInterrupt(digitalPinToInterrupt(kKnobA), onKnobTurn, CHANGE);
  attachInterrupt(digitalPinToInterrupt(kKnobB), onKnobTurn, CHANGE);
  run.start(causes, millis());
}

void loop() { run.step(millis()); }
