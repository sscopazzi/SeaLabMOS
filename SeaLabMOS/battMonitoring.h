// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// The battery, from the Feather's fuel gauge (MAX17048, or LC709203F on early boards), and the power rails: the STEMMA QT
// (I2C) power, the NeoPixel's power, and the EZO-EC and beacon switched off and held off through deep sleep.
#pragma once
#include <Adafruit_MAX1704X.h>
#include <Adafruit_LC709203F.h>
#include <driver/gpio.h>

Adafruit_MAX17048 maxGauge;
Adafruit_LC709203F lcGauge;
uint8_t gaugeType = 0;                         // 0 none, 1 MAX17048, 2 LC709203F
int i2cPowerOn = HIGH;                         // the I2C rail's on level differs between board revisions

void holdOff(int pin) { gpio_hold_dis((gpio_num_t)pin); pinMode(pin, OUTPUT); digitalWrite(pin, LOW); }

void powerUp() {
  gpio_hold_dis((gpio_num_t)SALINITY_ENABLE_PIN); gpio_hold_dis((gpio_num_t)BEACON_PIN);
#if defined(NEOPIXEL_POWER)
  pinMode(NEOPIXEL_POWER, OUTPUT); digitalWrite(NEOPIXEL_POWER, NEOPIXEL_POWER_ON);
#endif
  pixel.begin(); pixel.setBrightness(20); pixel.clear(); pixel.show();
#if defined(PIN_I2C_POWER)
  gpio_hold_dis((gpio_num_t)PIN_I2C_POWER);
  pinMode(PIN_I2C_POWER, INPUT); delay(1);
  i2cPowerOn = !digitalRead(PIN_I2C_POWER);
  pinMode(PIN_I2C_POWER, OUTPUT); digitalWrite(PIN_I2C_POWER, i2cPowerOn); delay(100);
#endif
}
// before deep sleep: sensors, EZO, beacon and NeoPixel off, held off through the sleep
void powerDown() {
  pixel.clear(); pixel.show();
  digitalWrite(SALINITY_ENABLE_PIN, LOW); gpio_hold_en((gpio_num_t)SALINITY_ENABLE_PIN);
  pinMode(BEACON_PIN, OUTPUT); digitalWrite(BEACON_PIN, LOW); gpio_hold_en((gpio_num_t)BEACON_PIN);
#if defined(PIN_I2C_POWER)
  digitalWrite(PIN_I2C_POWER, !i2cPowerOn); gpio_hold_en((gpio_num_t)PIN_I2C_POWER);
#endif
#if defined(NEOPIXEL_POWER)
  digitalWrite(NEOPIXEL_POWER, !NEOPIXEL_POWER_ON);
#endif
  gpio_deep_sleep_hold_en();
}

void batterySetup() {
  if (maxGauge.begin(&Wire)) gaugeType = 1;
  else if (lcGauge.begin(&Wire)) { gaugeType = 2; lcGauge.setPackSize(LC709203F_APA_2000MAH); }
  if (serialDisplay && !gaugeType) Serial.println("No fuel gauge answered (MAX17048 or LC709203F): battV blank");
}
void readBattery() {
  float v = NAN;
  if (gaugeType == 1) v = maxGauge.cellVoltage();
  else if (gaugeType == 2) v = lcGauge.cellVoltage();
  battV = (v > 2.0f && v < 5.0f) ? v : NAN;
}
