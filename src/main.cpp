// The firmware: it connects the reading button, the knob, the sensor and the
// screen to the meter in lib/. Everything the meter does is in lib/ and tested
// there (docs/adr/0003); this file only reads pins, draws and sleeps.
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

#include "display.h"
#include "input.h"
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
const uint8_t kControls[] = {kReadingButton, kKnobA, kKnobB, kKnobPush};

U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Adafruit_VEML7700 sensor;
bool sensorFound = false;
Preferences memory;  // the board's flash, which keeps its contents with no battery

Meter meter = newMeter();
Switch readingButton;
Switch knobPush;
Knob knob;
volatile int turned = 0;  // clicks of the knob not yet acted on
uint32_t lastTouchedMs = 0;

bool closed(uint8_t pin) { return digitalRead(pin) == LOW; }

// The knob is followed from an interrupt, so that a quick turn is not missed
// while the screen is being redrawn or a reading is being taken.
void IRAM_ATTR onKnobTurn() { turned = turned + knob.update(closed(kKnobA), closed(kKnobB)); }

void show(const ScreenText& text) {
  drawScreen(oled.getU8g2(), text);
  oled.sendBuffer();
}

// Takes a reading. The sensor library steps the sensor's sensitivity itself,
// which takes a few seconds in the dark, so the screen says something first.
void read() {
  ScreenText waiting = screenText(meter);
  waiting.large = sensorFound ? "..." : "no sensor";
  waiting.value = waiting.leftover = waiting.reciprocityMark = "";
  show(waiting);
  if (sensorFound) {
    takeReading(meter, sensor.readLux(VEML_LUX_AUTO));
  } else {
    delay(1500);
  }
}

// Stores the meter's state and sleeps until a control is touched. Waking
// restarts the program from setup().
void sleepNow() {
  detachInterrupt(digitalPinToInterrupt(kKnobA));
  detachInterrupt(digitalPinToInterrupt(kKnobB));

  // Flash wears a little with each write, so write only what has changed.
  Saved saved = saveMeter(meter);
  Saved stored;
  if (memory.getBytes("meter", &stored, sizeof stored) != sizeof stored ||
      std::memcmp(&saved, &stored, sizeof saved) != 0) {
    memory.putBytes("meter", &saved, sizeof saved);
  }

  oled.setPowerSave(1);
  if (sensorFound) sensor.enable(false);

  // Wake when any control joins its pin to GND. The pull-ups that hold the
  // pins high have to be kept powered while the board sleeps.
  uint64_t controls = 0;
  for (uint8_t pin : kControls) {
    rtc_gpio_pullup_en(static_cast<gpio_num_t>(pin));
    rtc_gpio_pulldown_dis(static_cast<gpio_num_t>(pin));
    controls |= 1ULL << pin;
  }
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
  esp_sleep_enable_ext1_wakeup_io(controls, ESP_EXT1_WAKEUP_ANY_LOW);
  esp_deep_sleep_start();
}

}  // namespace

void setup() {
  // Which control woke the board; none after a power-up or reset.
  bool wokenByReadingButton = esp_sleep_get_ext1_wakeup_status() & (1ULL << kReadingButton);
  for (uint8_t pin : kControls) {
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

  // The reading button wakes the meter and takes a reading in the same press.
  if (wokenByReadingButton) read();
  show(screenText(meter));

  // The press or turn that woke the meter must do nothing more, so wait for
  // every control to be let go before listening to them.
  for (uint8_t pin : kControls) {
    while (closed(pin)) delay(5);
  }
  attachInterrupt(digitalPinToInterrupt(kKnobA), onKnobTurn, CHANGE);
  attachInterrupt(digitalPinToInterrupt(kKnobB), onKnobTurn, CHANGE);
  lastTouchedMs = millis();
}

void loop() {
  uint32_t now = millis();
  noInterrupts();
  int clicks = turned;
  turned = 0;
  interrupts();
  Press push = knobPush.update(closed(kKnobPush), now);
  Press button = readingButton.update(closed(kReadingButton), now);

  if (clicks != 0) turn(meter, clicks);
  if (push == Press::Click) click(meter);
  if (push == Press::Hold) hold(meter);
  if (button == Press::Down) {
    read();
    now = millis();
  }

  if (clicks != 0 || push != Press::None || button != Press::None) {
    lastTouchedMs = now;
    show(screenText(meter));
  }
  if (dueToSleep(now, lastTouchedMs, meter.sleeps)) sleepNow();
}
