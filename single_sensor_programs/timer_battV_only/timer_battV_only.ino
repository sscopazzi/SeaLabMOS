// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: MIT
// Battery-life test with no sensors: the battery voltage logged to the microSD card, awake or waking on a timer, so the
// draw of each mode can be measured on its own.
//   0  awake, a row every 0.5 s; the NeoPixel shows the battery colour all the time
//   1  a row every minute, asleep in between; the battery colour for 10 s at power-up
//   2  a row every 10 minutes, asleep in between; the battery colour for 10 s at power-up
//   3  charge: no rows, the NeoPixel shows the battery colour all the time
// Battery colours as in the firmware: green 4.0 V and up, cyan 3.6-4.0, yellow 3.5-3.6, purple 3.35-3.5, red 3.2-3.35,
// flashing red under 3.2.
// File: <timestamp>.csv at power-up, columns timestamp,vBat,deviceMode.
// Board: Adafruit Feather ESP32-S2 + Adalogger FeatherWing (2922). Libraries: RTClib, Adafruit NeoPixel, Adafruit MAX1704X,
// Adafruit LC709203F

#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <RTClib.h>
#include <Adafruit_NeoPixel.h>
#include <Adafruit_MAX1704X.h>
#include <Adafruit_LC709203F.h>
#include <esp_sleep.h>

int deviceMode = 0;          // 0, 1, 2 or 3 as above
#define SD_CS_PIN  10        // Adalogger FeatherWing microSD chip select
#define TIME_ZONE  -8        // hours from UTC of the computer that compiles this: sets a new RTC to UTC

RTC_PCF8523 rtc;
Adafruit_NeoPixel pixel(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);
Adafruit_MAX17048 maxGauge;
Adafruit_LC709203F lcGauge;
int gauge = 0;
bool sdOk = false;
RTC_DATA_ATTR char logName[32] = "";   // kept through the sleep
RTC_DATA_ATTR uint32_t due = 0;

float readBattery() {
  if (gauge == 1) return maxGauge.cellVoltage();
  if (gauge == 2) return lcGauge.cellVoltage();
  return NAN;
}
void showBattery(float v) {
  uint32_t c; bool flash = false;
  if (isnan(v)) c = pixel.Color(255, 0, 0);
  else if (v >= 4.0) c = pixel.Color(0, 255, 0);
  else if (v >= 3.6) c = pixel.Color(0, 255, 255);
  else if (v >= 3.5) c = pixel.Color(255, 255, 0);
  else if (v >= 3.35) c = pixel.Color(180, 0, 255);
  else { c = pixel.Color(255, 0, 0); flash = v < 3.2; }
  pixel.setPixelColor(0, (flash && (millis() / 500) % 2) ? 0 : c); pixel.show();
}
void logRow(float v) {
  if (!sdOk || !logName[0]) return;
  File f = SD.open(logName, FILE_APPEND);
  if (!f) { Serial.println("Can't open the log file"); return; }
  f.printf("%s,%.3f,%d\n", rtc.now().timestamp(DateTime::TIMESTAMP_FULL).c_str(), v, deviceMode);
  f.close();
}

void setup() {
  Serial.begin(115200);
  bool wake = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER;
  if (!wake) delay(2000);
#if defined(NEOPIXEL_POWER)
  pinMode(NEOPIXEL_POWER, OUTPUT); digitalWrite(NEOPIXEL_POWER, NEOPIXEL_POWER_ON);
#endif
  pixel.begin(); pixel.setBrightness(20); pixel.show();
#if defined(PIN_I2C_POWER)
  pinMode(PIN_I2C_POWER, INPUT); delay(1);
  bool on = !digitalRead(PIN_I2C_POWER);           // the rail's on level differs between board revisions
  pinMode(PIN_I2C_POWER, OUTPUT); digitalWrite(PIN_I2C_POWER, on); delay(100);
#endif
  Wire.begin();
  if (maxGauge.begin()) gauge = 1; else if (lcGauge.begin()) { gauge = 2; lcGauge.setPackSize(LC709203F_APA_2000MAH); }
  if (!rtc.begin()) Serial.println("No RTC: is the Adalogger FeatherWing on?");
  else if (rtc.lostPower() || !rtc.initialized()) { DateTime c(F(__DATE__), F(__TIME__)); rtc.adjust(DateTime(c.unixtime() - TIME_ZONE * 3600L)); rtc.start(); }
  sdOk = SD.begin(SD_CS_PIN);
  if (!wake) {
    DateTime n = rtc.now();
    snprintf(logName, sizeof(logName), "/%04d-%02d-%02dT%02d-%02d-%02d.csv", n.year(), n.month(), n.day(), n.hour(), n.minute(), n.second());
    if (sdOk && deviceMode != 3) { File f = SD.open(logName, FILE_WRITE); if (f) { f.println("timestamp,vBat,deviceMode"); f.close(); } }
    if (!sdOk) Serial.println("microSD not found: nothing logged");
    Serial.printf("deviceMode %d\n", deviceMode);
    if (deviceMode == 1 || deviceMode == 2) { uint32_t t0 = millis(); while (millis() - t0 < 10000) { showBattery(readBattery()); delay(50); } pixel.clear(); pixel.show(); }
  }
  if (deviceMode == 1 || deviceMode == 2) {
    if (wake) while (rtc.now().unixtime() < due) delay(20);   // woken a little early: wait for the RTC
    float v = readBattery();
    if (wake || due == 0) { logRow(v); Serial.printf("%s vBat %.3f\n", rtc.now().timestamp(DateTime::TIMESTAMP_FULL).c_str(), v); }
    uint32_t period = deviceMode == 1 ? 60 : 600, now = rtc.now().unixtime();
    due = (now / period + 1) * period;
    int32_t s = (int32_t)(due - now); uint32_t early = 1 + s / 20;
    Serial.flush();
    if (s > 2) { esp_sleep_enable_timer_wakeup((uint64_t)(s - early) * 1000000ULL); esp_deep_sleep_start(); }
  }
}

void loop() {
  static uint32_t last = 0;
  if (deviceMode == 1 || deviceMode == 2) { if (rtc.now().unixtime() >= due) ESP.restart(); delay(20); return; }
  float v = readBattery();
  showBattery(v);
  if (deviceMode == 0 && millis() - last >= 500) {
    last = millis();
    logRow(v);
    Serial.printf("Mode 0 | vBat %.3f\n", v);
  }
  delay(20);
}
