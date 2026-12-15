// A first program for the board. It is not the finished firmware: nothing reads
// the reading button or the knob yet, because their pins are not decided. It
// proves that everything builds for the board, and on real parts it takes one
// reading at power-up and shows the result.
#include <Arduino.h>
#include <Wire.h>

#include <Adafruit_VEML7700.h>
#include <U8g2lib.h>

#include "display.h"
#include "meter.h"
#include "screen.h"

// The screen and the sensor share the board's I2C pins (SDA on D4, SCL on D5).
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE);
Adafruit_VEML7700 sensor;
Meter meter = newMeter();

void setup() {
  Wire.begin();
  oled.begin();
  // The library steps the sensor's sensitivity itself; in the dark this takes a few seconds.
  if (sensor.begin()) takeReading(meter, sensor.readLux(VEML_LUX_AUTO));
  drawScreen(oled.getU8g2(), screenText(meter));
  oled.sendBuffer();
}

void loop() {}
