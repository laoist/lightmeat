// The firmware: it connects the reading button, the knob, the sensor and the
// screen to the meter in lib/. Everything the meter does, including what each
// control does and when the meter stores and sleeps, is in lib/ and tested
// there (docs/adr/0003). This file only reads pins and does what it is asked.
//
// It builds, but it has not yet run on real parts.
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#include <Adafruit_VEML7700.h>
#include <U8g2lib.h>

#include <cstring>

#include "controls.h"
#include "display.h"
#include "meter.h"
#include "saved.h"
#include "screen.h"

namespace {

// Wiring, as in docs/spec-v1.md. Each switch joins its pin to GND when closed.
// All four pins can wake the board from sleep. The screen and the sensor share
// the board's I2C pins (SDA on D4, SCL on D5).
const uint8_t kReadingButton = D0;
const uint8_t kKnobA = D1;
const uint8_t kKnobB = D3;
const uint8_t kKnobPush = D8;
const uint8_t kControlPins[] = {kReadingButton, kKnobA, kKnobB, kKnobPush};

U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Adafruit_VEML7700 sensor;
bool sensorFound = false;
Preferences memory;  // the board's flash, which keeps its contents with no battery

Meter meter = newMeter();
Controls controls;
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

void show(const ScreenText& text) {
  drawScreen(oled.getU8g2(), text);
  oled.sendBuffer();
}

// Takes a reading. The sensor library steps the sensor's sensitivity itself,
// which takes a few seconds in the dark, so the screen says something first.
void read() {
  show(waitingText(meter, sensorFound));
  if (sensorFound) {
    takeReading(meter, sensor.readLux(VEML_LUX_AUTO));
  } else {
    delay(1500);
  }
  takeTurned();  // a click of the push is missed meanwhile, so drop turns too
  readingTaken(controls, millis());
}

// Flash wears a little with each write, so write only what has changed.
void store() {
  Saved saved = saveMeter(meter);
  Saved stored;
  if (memory.getBytes("meter", &stored, sizeof stored) != sizeof stored ||
      std::memcmp(&saved, &stored, sizeof saved) != 0) {
    memory.putBytes("meter", &saved, sizeof saved);
  }
}

// Sleeps until a control is touched. Waking restarts the program from setup().
void sleepNow() {
  detachInterrupt(digitalPinToInterrupt(kKnobA));
  detachInterrupt(digitalPinToInterrupt(kKnobB));
  store();
  oled.setPowerSave(1);
  if (sensorFound) sensor.enable(false);

  // Wake when any control joins its pin to GND. A control that is closed
  // already (a button pressed in a bag) would wake the board at once, so it is
  // left out. The pull-ups that hold the pins high have to stay powered.
  uint64_t wakers = 0;
  for (uint8_t pin : kControlPins) {
    if (closed(pin)) continue;
    rtc_gpio_pullup_en(static_cast<gpio_num_t>(pin));
    rtc_gpio_pulldown_dis(static_cast<gpio_num_t>(pin));
    wakers |= 1ULL << pin;
  }
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
  if (wakers != 0) {
    esp_sleep_enable_ext1_wakeup_io(wakers, ESP_EXT1_WAKEUP_ANY_LOW);
  } else {
    esp_sleep_enable_timer_wakeup(10ULL * 1000 * 1000);  // every control is stuck: look again in 10 s
  }
  esp_deep_sleep_start();
}

}  // namespace

void setup() {
  // Which control woke the board; none after a power-up or reset.
  bool wokenByReadingButton = esp_sleep_get_ext1_wakeup_status() & (1ULL << kReadingButton);
  for (uint8_t pin : kControlPins) {
    rtc_gpio_deinit(static_cast<gpio_num_t>(pin));  // hand the pin back after sleep
    pinMode(pin, INPUT_PULLUP);
  }

  Wire.begin();
  oled.begin();
  sensorFound = sensor.begin();

  // Whatever was stored is checked by restoreMeter; nothing stored gives a new meter.
  memory.begin("lightmeat");
  Saved saved;
  size_t length = memory.getBytes("meter", &saved, sizeof saved);
  meter = restoreMeter(&saved, length);

  attachInterrupt(digitalPinToInterrupt(kKnobA), onKnobTurn, CHANGE);
  attachInterrupt(digitalPinToInterrupt(kKnobB), onKnobTurn, CHANGE);
  controls = wakeControls(millis());

  // The reading button wakes the meter and takes a reading in the same press.
  if (wokenByReadingButton) read();
  show(screenText(meter));
}

void loop() {
  ControlStates now = {closed(kReadingButton), closed(kKnobPush),
                       closed(kKnobA) || closed(kKnobB), takeTurned()};
  Todo todo = useControls(meter, controls, now, millis());

  if (todo.takeReading) read();
  if (todo.redraw || todo.takeReading) show(screenText(meter));
  if (todo.store) store();
  if (todo.sleep) sleepNow();
}
