// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// Power, battery and lights: the NeoPixel (mode and battery colours, as in the LED guide), the red LED's float pattern,
// the surface-float beacon, the Feather's fuel gauge (MAX17048, or LC709203F on early boards).
//
// Mode colours at power-up (5 blinks): profile green, short_interval orange, long_interval yellow, charge purple,
// bpr cyan, pressure white, float 5 fast green blinks. Unknown: red.
// Battery colours (7 s after the mode blinks; charge mode all the time):
//   4.0 V and up green, 3.6-4.0 cyan, 3.5-3.6 yellow, 3.35-3.5 purple, 3.2-3.35 red, under 3.2 flashing red.
#pragma once
#include <Adafruit_NeoPixel.h>
#include <Adafruit_MAX1704X.h>
#include <Adafruit_LC709203F.h>
#include <driver/gpio.h>

Adafruit_NeoPixel pixel(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);
Adafruit_MAX17048 maxGauge;
Adafruit_LC709203F lcGauge;
uint8_t gaugeType = 0;                         // 0 none, 1 MAX17048, 2 LC709203F
float battV = NAN;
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

uint32_t modeColor(uint8_t m) {
  switch (m) {
    case M_PROFILE:  return pixel.Color(0, 255, 0);
    case M_SHORT:    return pixel.Color(255, 128, 0);
    case M_LONG:     return pixel.Color(255, 255, 0);
    case M_CHARGE:   return pixel.Color(180, 0, 255);
    case M_BPR:      return pixel.Color(0, 255, 255);
    case M_PRESSURE: return pixel.Color(255, 255, 255);
    case M_FLOAT:    return pixel.Color(0, 0, 255);
    default:         return pixel.Color(255, 0, 0);
  }
}
void blinkModeLED(uint8_t m) {
  if (serialDisplay) Serial.printf("Mode: %s (%u)\n", MODE_NAMES[m], m);
  bool fast = m == M_FLOAT;
  uint32_t c = fast ? pixel.Color(0, 255, 0) : modeColor(m);
  for (uint8_t i = 0; i < 5; i++) {
    pixel.setPixelColor(0, c); pixel.show(); delay(fast ? 80 : 250);
    pixel.clear(); pixel.show(); delay(fast ? 80 : 250);
  }
}
uint32_t batteryColor(float v, bool& flash) {
  flash = false;
  if (isnan(v))  return pixel.Color(255, 0, 0);
  if (v >= 4.0f) return pixel.Color(0, 255, 0);
  if (v >= 3.6f) return pixel.Color(0, 255, 255);
  if (v >= 3.5f) return pixel.Color(255, 255, 0);
  if (v >= 3.35f) return pixel.Color(180, 0, 255);
  if (v < 3.2f) flash = true;
  return pixel.Color(255, 0, 0);
}
void batteryLedShow() {
  readBattery();
  bool flash; uint32_t c = batteryColor(battV, flash);
  pixel.setPixelColor(0, (flash && (millis() / 400) % 2) ? 0 : c); pixel.show();
}
void batteryLedForSeconds(uint8_t m, int s) {
  if (m == M_CHARGE || m == M_PROFILE || m == M_FLOAT || S.display) return;   // the timed, bpr and pressure modes, with no OLED
  uint32_t t0 = millis();
  while (millis() - t0 < (uint32_t)s * 1000) { batteryLedShow(); delay(50); }
  pixel.clear(); pixel.show();
}
void redFlash() { pixel.setPixelColor(0, pixel.Color(255, 0, 0)); pixel.show(); delay(500); pixel.clear(); pixel.show(); delay(500); }

// ----- float mode: fast green while it waits for GPS time, then two red pips every 3 s
void floatWaitLED() {
  static uint32_t next = 0; static bool on = false;
  if ((int32_t)(millis() - next) < 0) return;
  on = !on; pixel.setPixelColor(0, on ? pixel.Color(0, 255, 0) : 0); pixel.show(); next = millis() + 80;
}
void floatTickLED() {
  static uint8_t step = 0; static uint32_t next = 0; static bool init = false;
  if (!init) { pinMode(LED_BUILTIN, OUTPUT); digitalWrite(LED_BUILTIN, LOW); pixel.clear(); pixel.show(); init = true; }
  if ((int32_t)(millis() - next) < 0) return;
  static const uint16_t ms[4] = {100, 80, 100, 2720};
  digitalWrite(LED_BUILTIN, (step % 2) == 0 ? HIGH : LOW);
  next = millis() + ms[step]; step = (step + 1) % 4;
}

// ----- beacon: group occulting (3), 0.6 s on / 0.4 s off x3, 5 s on, then 20 s off
void tickBeacon() {
  static bool init = false, on = false; static uint8_t flash = 0, cycle = 0; static uint32_t next = 0;
  if (!init) { holdOff(BEACON_PIN); init = true; next = millis(); }
  uint32_t now = millis();
  if ((int32_t)(now - next) < 0) return;
  if (cycle < 1) {
    if (flash < 3) {
      if (!on) { digitalWrite(BEACON_PIN, HIGH); on = true; next = now + 600; }
      else { digitalWrite(BEACON_PIN, LOW); on = false; next = now + 400; flash++; }
    } else { digitalWrite(BEACON_PIN, HIGH); on = true; next = now + 5000; flash = 0; cycle++; }
  } else { digitalWrite(BEACON_PIN, LOW); on = false; next = now + 20000; cycle = 0; flash = 0; }
}
