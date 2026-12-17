// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: MIT
// TSYS01 fast temperature and the RTC together: one reading every WAIT_MINUTES, on the minute, asleep in between.
// The STEMMA QT power (and so the TSYS01) is off while it sleeps, as the temperature logger build does.
// Board: Adafruit Feather ESP32-S2 + Adalogger FeatherWing (2922, PCF8523). Libraries: RTClib, BlueRobotics TSYS01

#include <Wire.h>
#include <RTClib.h>
#include "TSYS01.h"
#include <esp_sleep.h>
#include <driver/gpio.h>

#define WAIT_MINUTES 1      // minutes between readings
#define TIME_ZONE    -8     // hours from UTC of the computer that compiles this: sets a new RTC to UTC

RTC_PCF8523 rtc;
RTC_DATA_ATTR uint32_t due = 0;     // the reading's time (kept through the sleep)
TSYS01 fastTempSensor;
int i2cOn = HIGH;

void i2cPower(bool on) {
#if defined(PIN_I2C_POWER)
  gpio_hold_dis((gpio_num_t)PIN_I2C_POWER);
  digitalWrite(PIN_I2C_POWER, on ? i2cOn : !i2cOn);
  if (!on) gpio_hold_en((gpio_num_t)PIN_I2C_POWER);
#endif
}

float sampleFastTemp() {
  if (!fastTempSensor.init()) { Serial.println("  TSYS01 init failed"); return NAN; }
  fastTempSensor.read();
  return fastTempSensor.temperature();
}

void setup() {
  Serial.begin(115200);
  bool wake = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER;
  if (!wake) delay(3000);
#if defined(PIN_I2C_POWER)
  gpio_hold_dis((gpio_num_t)PIN_I2C_POWER);
  pinMode(PIN_I2C_POWER, INPUT); delay(1);
  i2cOn = !digitalRead(PIN_I2C_POWER);             // the rail's on level differs between board revisions
  pinMode(PIN_I2C_POWER, OUTPUT);
#endif
  i2cPower(true); delay(100);
  Wire.begin(); Wire.setClock(100000);

  if (!rtc.begin()) { Serial.println("No RTC: is the Adalogger FeatherWing on?"); while (true) delay(1000); }
  if (rtc.lostPower() || !rtc.initialized()) {
    DateTime c(F(__DATE__), F(__TIME__));
    rtc.adjust(DateTime(c.unixtime() - TIME_ZONE * 3600L)); rtc.start();
    Serial.println("RTC lost power: set to the compile time (UTC)");
  }

  if (wake) while (rtc.now().unixtime() < due) delay(20);   // woken a little early: wait for the RTC's minute
  else Serial.println("=== RTC + TSYS01 test ===");
  DateTime now = rtc.now();
  float t = sampleFastTemp();
  Serial.printf("%s  brFastTemp: %s\n", now.timestamp(DateTime::TIMESTAMP_FULL).c_str(), isnan(t) ? "no reading" : String(t, 3).c_str());

  // to the next WAIT_MINUTES boundary; the ESP32-S2's own timer is only good to a few %, so wake early and wait for the RTC
  uint32_t period = WAIT_MINUTES * 60UL, next = (now.unixtime() / period + 1) * period;
  due = next;
  int32_t s = (int32_t)(next - rtc.now().unixtime());
  uint32_t early = 1 + s / 20;
  if (s > 2) {
    Serial.printf("Next at %s, asleep\n", DateTime(next).timestamp(DateTime::TIMESTAMP_FULL).c_str()); Serial.flush();
    i2cPower(false);
    gpio_deep_sleep_hold_en();
    esp_sleep_enable_timer_wakeup((uint64_t)(s - early) * 1000000ULL);
    esp_deep_sleep_start();
  }
}

void loop() {   // (only if the next minute was under 3 s away: start over at it)
  if (rtc.now().unixtime() >= due) ESP.restart();
  delay(20);
}
