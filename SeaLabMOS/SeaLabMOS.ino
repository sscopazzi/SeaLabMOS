// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// SeaLabMOS(TM) - the standalone SeaLabMOS CTD and its family of loggers on an Adafruit ESP32-S2 Feather
// Copyright (c) 2025-2026 Aspect Wave LLC. GPL-3.0-or-later with the GSW additional permission: see LICENSE.
// Version: FW_VERSION below. Changes: CHANGELOG.md.
//
// Hardware: Adafruit ESP32-S2 Feather (5000) + Adalogger FeatherWing (2922: microSD and PCF8523 RTC), with the
// sensors fitted for the system type (CTD, temperature logger, bottom pressure recorder, surface float).
// Each data row has the same columns, in the same order, as the RP2040 version's, with the new ones at the end.
//
// Modes (setting "mode", and the deviceMode number in the CSV):
//   profile         0  as fast as the sensors allow, one file per power-up             NeoPixel green
//   short_interval  1  one row every short_min minutes (1), asleep between, daily file  orange
//   long_interval   2  one row every long_min minutes (10), asleep between, daily file  yellow
//   charge          3  no logging: the NeoPixel shows the battery                      purple
//   bpr             4  bottom pressure recorder: bpr_hz for the first bpr_min minutes
//                      of every hour (5 Hz, 20 min), asleep the rest of the hour        cyan
//   pressure        5  pressure only, as fast as it allows, one file per power-up       white
//   float           6  GPS surface float: GPS at 10 Hz, GPS time, its own columns       blue (fast green until GPS time)
//
// Settings: the CONFIG block below holds the defaults. settings.txt on the microSD card, written by the deck page or
// by hand (key=value, one a line), overrides them, so one firmware image fits every unit.
//
// Wi-Fi (the deck page): the Feather's own hotspot, SeaLabMOS-<name>, password "sealabmos", http://192.168.4.1.
// It runs for wifi_min minutes (10) after power-up or a press of the BOOT button, and stays on while a phone is
// joined; with wifi_always=1 it never goes off (and the Feather never sleeps). Live readings, plots of the files,
// downloads, settings, the clock and firmware updates.
//
// Board: Adafruit Feather ESP32-S2 (arduino-esp32 3.3.x), Partition Scheme: Minimal SPIFFS (1.9MB APP with OTA)
// Libraries: RTClib, Adafruit NeoPixel, Adafruit SH110X, Adafruit GFX, Adafruit GPS Library, Adafruit MAX1704X,
//   Adafruit LC709203F, BlueRobotics MS5837, BlueRobotics Keller LD, BlueRobotics TSYS01, OneWire,
//   Adafruit MAX31865, Adafruit AS726x

#define FW_VERSION "3.0.0"      // MAJOR.MINOR.PATCH (semver.org): see CHANGELOG.md
const char FW_TAG[] = "SLMSAVER " FW_VERSION;   // the firmware page refuses an image without this tag (released as SeaLabMOS_vX.Y.Z.slmos)

// ###### CONFIG: the defaults (settings.txt on the card overrides them) ######
#define DEF_NAME         "SEALABMOS_1"   // this unit's name: in the file names, the Wi-Fi name and the deck page
#define DEF_MODE         "profile"       // profile, short_interval, long_interval, charge, bpr, pressure, float
#define DEF_SHORT_MIN    1               // short_interval: minutes between rows
#define DEF_LONG_MIN     10              // long_interval: minutes between rows
#define DEF_BPR_MIN      20              // bpr: minutes sampled at the start of each hour
#define DEF_BPR_HZ       5               // bpr: rows a second while sampling
#define DEF_TZ           -8              // hours from UTC of the computer that compiles this: sets a new RTC to UTC

// sensors fitted (settings: salinity, tsys01, bar02, bar30, bar100, dallas, therm, pt100, light, gps, beacon, display)
#define DEF_SALINITY     true    // Atlas Scientific EZO-EC conductivity (UART)
#define DEF_TSYS01       true    // Blue Robotics Celsius fast-response temperature (TSYS01, I2C 0x77)
#define DEF_BAR02        false   // Blue Robotics Bar02 (MS5837-02BA, I2C 0x76)
#define DEF_BAR30        true    // Blue Robotics Bar30 (MS5837-30BA, I2C 0x76)
#define DEF_BAR100       false   // Blue Robotics Bar100 (Keller LD, I2C 0x40)
#define DEF_DALLAS       false   // DS18B20 1-Wire temperature
#define DEF_THERM        false   // Adafruit 10 k NTC thermistor (372)
#define DEF_PT100        false   // PT100 RTD on an Adafruit MAX31865 (3328)
#define DEF_LIGHT        false   // Adafruit AS7262 6-channel visible light
#define DEF_GPS          false   // Adafruit GPS FeatherWing / PA1616D on the RX and TX pins
#define DEF_BEACON       false   // surface-float LED beacon, through a 3.3 V -> 12 V switch
#define DEF_DISPLAY      false   // Adafruit 128x64 OLED FeatherWing (4650)

#define DEF_EC_GAIN      1.0f    // conductivity cell gain: EC x gain is used for the salinity worked out on board
#define DEF_LAT          45.0f   // latitude for the TEOS-10 depth when there is no GPS fix, degrees
#define DEF_THERM_R      10000.0f// thermistor's series resistor, ohm (measure yours)
#define DEF_WIFI_MIN     10      // deck page: minutes of Wi-Fi after power-up or a BOOT press
#define DEF_WIFI_ALWAYS  false   // deck page always on (the Feather then never sleeps)
bool serialDisplay     = true;   // USB serial prints

// ###### PINS (Adafruit ESP32-S2 Feather) ######
#define SD_CS_PIN        10      // Adalogger FeatherWing microSD chip select, as shipped
#define SALINITY_ENABLE_PIN A0   // EZO-EC power enable
#define EZO_ALT_RX       A2      // the EZO-EC's TX goes here, and its RX to EZO_ALT_TX, when the GPS has the RX/TX pins
#define EZO_ALT_TX       A3
#define DALLAS_PIN       12      // DS18B20 data (4.7 k to 3V)
#define THERMISTOR_PIN   A5      // GPIO8, ADC1: reads with Wi-Fi on
#define PT100_CS_PIN     A1      // MAX31865 chip select (on the SPI pins it shares with the microSD)
#define BEACON_PIN       11      // beacon switch enable
#define BOOT_BUTTON_PIN  0       // the BOOT button: Wi-Fi on again (also wakes it from sleep)
#define BUTTON_A         9       // OLED FeatherWing buttons
#define BUTTON_B         6
#define BUTTON_C         5

// ###### OTHER ######
#define SALINITY_BAUD    9600    // EZO-EC default
#define EZO_BOOT_MS      2000    // EZO power-up before its first command (1200 ms is not enough)
#define WATER_DENSITY    1029    // the Blue Robotics libraries' brDepth (the TEOS-10 depth is in depthTEOS_m)
#define I2C_HZ           100000  // 100 kHz (long sensor leads)
#define WIFI_PASS        "sealabmos"  // open in the source on purpose: it only keeps a casual phone off
#define TARE_BOOT_S      10      // in-air median of the pressure after power-up, as the tare (if it reads 900-1100 mbar)
// ############################################################################################################

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <RTClib.h>
#include <esp_sleep.h>
#include <esp_task_wdt.h>
#include "teos10.h"

// kept through deep sleep
RTC_DATA_ATTR uint32_t keepMagic = 0;
RTC_DATA_ATTR float keepTare = NAN;
RTC_DATA_ATTR uint32_t keepNext = 0;          // the unix second the next row is due (interval and bpr)
RTC_DATA_ATTR uint32_t keepWakes = 0;
#define KEEP_MAGIC 0x534C4D33

bool fromSleep = false;                       // this start is a wake from deep sleep (not a power-up)
bool sdOk = false, rtcOk = false;
const char* fault = nullptr;                  // why it can't log (shown on the deck page and the OLED)

enum Mode : uint8_t { M_PROFILE = 0, M_SHORT = 1, M_LONG = 2, M_CHARGE = 3, M_BPR = 4, M_PRESSURE = 5, M_FLOAT = 6 };
static const char* const MODE_NAMES[] = {"profile", "short_interval", "long_interval", "charge", "bpr", "pressure", "float"};

#include "settings.h"              // the defaults above, and settings.txt on the card
#include "globals.h"               // the shared values, the clock and the NeoPixel
#include "battMonitoring.h"        // the fuel gauge and the power rails
#include "ledDisplay.h"            // NeoPixel colours, the float LED pattern, the beacon
#include "blueRoboticsPressure.h"  // Bar02, Bar30, Bar100, and the tare
#include "blueRoboticsFastTemp.h"  // TSYS01
#include "dallasTemp.h"            // DS18B20
#include "therm.h"                 // thermistor
#include "pt100.h"                 // PT100 on a MAX31865
#include "light.h"                 // AS7262
#include "salinAtlas.h"            // EZO-EC
#include "gps.h"                   // GPS, and the RTC set from it
#include "logfile.h"               // the CSV files
#include "display.h"               // the OLED
#include "deck.h"                  // the deck page (Wi-Fi), with page.h


// ----------------------------------------------------------------- clock
uint32_t nowUnix() { return rtcOk ? rtc.now().unixtime() : 0; }
void setRtcCompileTimeUTC() {
  DateTime compiled = DateTime(F(__DATE__), F(__TIME__));
  rtc.adjust(DateTime(compiled.unixtime() - (int32_t)(S.tz * 3600)));
  if (serialDisplay) Serial.println("RTC had lost power: set to the compile time (UTC)");
}
void setClock(uint32_t unix, const char* from) {
  if (!rtcOk || unix < 1700000000UL) return;
  rtc.adjust(DateTime(unix));
  if (serialDisplay) Serial.printf("Clock set from %s\n", from);
}

// ----------------------------------------------------------------- sleep
// The ESP32-S2's own sleep timer is only good to a few %, so it wakes a little early and waits for the RTC's second.
void sleepUntil(uint32_t dueUnix) {
  keepNext = dueUnix;
  uint32_t now = nowUnix();
  if (dueUnix > now + 5) {                     // (closer than that: wait awake)
    logClose();
    displaySleep();
    powerDown();
    uint32_t s = dueUnix - now, early = 1 + s / 20;
    if (serialDisplay) { Serial.printf("Asleep for %lu s\n", (unsigned long)(s - early)); Serial.flush(); }
    esp_sleep_enable_timer_wakeup((uint64_t)(s - early) * 1000000ULL);
    esp_sleep_enable_ext0_wakeup((gpio_num_t)BOOT_BUTTON_PIN, 0);     // BOOT: wake with the deck page on
    esp_deep_sleep_start();
  }
}
// wait (awake) for the RTC to reach a second, servicing the deck page
void waitUntil(uint32_t dueUnix) {
  while (rtcOk && nowUnix() < dueUnix) { deckService(); esp_task_wdt_reset(); delay(20); }
}
uint32_t nextBoundary(uint32_t now, uint32_t periodS) { return (now / periodS + 1) * periodS; }
bool mayDeepSleep() { return !S.wifiAlways && !deckOn(); }

// ----------------------------------------------------------------- the sensors: set up, one row, what is worked out
void sensorsSetup(bool wake) {
  if (anyPressure()) brPressureSetup();
  if (S.tsys01) brFastTempSetup();
  bool pressureOnly = S.mode == M_PRESSURE || S.mode == M_BPR;
  if (S.dallas && !pressureOnly) dallasSetup();
  if (S.pt100 && !pressureOnly) pt100Setup();
  if (S.light && !pressureOnly) lightSetup();
  analogSetPinAttenuation(THERMISTOR_PIN, ADC_11db);
  if (S.salinity && !pressureOnly && S.mode != M_FLOAT && S.mode != M_CHARGE) {
    ezoBegin();
    if (S.mode == M_PROFILE) ezoPowerOnAndSetup(true);   // continuous, about 1 a second; the timed modes power it per row
  }
  if (S.gps) gpsSetup(S.mode == M_FLOAT);
  if (serialDisplay && !wake) {
    Serial.printf("bar02 %s, bar30 %s, bar100 %s, TSYS01 %s, DS18B20 %s, PT100 %s, AS7262 %s, EZO-EC %s\n",
      br02_ready ? "ok" : "-", br30_ready ? "ok" : "-", br100_ready ? "ok" : "-", tsys_ready ? "ok" : "-",
      dallas_ready ? "ok" : "-", pt100_ready ? "ok" : "-", light_ready ? "ok" : "-", ezo_ready ? "ok" : "-");
  }
}
float salinityTemp() {                         // the best in-water temperature fitted
  if (!isnan(brFastTemp)) return brFastTemp;
  if (!isnan(pt100Temp)) return pt100Temp;
  if (!isnan(dallasTemp)) return dallasTemp;
  if (!isnan(thermTemp)) return thermTemp;
  return brTemperature;
}
float latitude() { return (S.gps && gpsFix && !isnan(gpsLat)) ? (float)gpsLat : S.lat; }
void computeDerived() {
  pSea = isnan(brPressure) ? NAN : max(0.0f, (brPressure - tareMbar) / 100.0f);   // mbar -> dbar
  depthTEOS = isnan(pSea) ? NAN : (float)-gsw_z_from_p(pSea, latitude(), 0, 0);
  salPSS78 = rhoInSitu = NAN;
  float t = salinityTemp();
  if (ec > 0 && !isnan(t)) {                  // (a dry cell reads 0: no salinity or density from that)
    double p = isnan(pSea) ? 0.0 : pSea;
    double sp = gsw_sp_from_c((double)ec * S.ecGain / 1000.0, t, p);   // uS/cm -> mS/cm, with the cell's gain
    if (sp >= 0 && sp < 50) {
      double sa = gsw_sr_from_sp(sp), ct = gsw_ct_from_t(sa, t, p);
      salPSS78 = (float)sp; rhoInSitu = (float)gsw_rho(sa, ct, p);
    }
  }
}
void sampleSensors(bool timed) {
  bool pressureOnly = S.mode == M_PRESSURE || S.mode == M_BPR;
  if (anyPressure()) brPressureSample();
  brFastTemp = NAN;
  if (S.tsys01 && !pressureOnly) brFastTempSample();
  if (!pressureOnly) {
    if (S.light) sampleLight();
    thermTemp = S.therm ? getThermTemp() : NAN;
    pt100Temp = pt100_ready ? getPT100Temp() : NAN;
    if (S.dallas) dallasSample(timed);
  }
  ec = sal = tds = grav = NAN; ezoNew = false;
  if (S.salinity && !pressureOnly) {
    if (timed) ezoReadOnce();
    else ezoPoll();
    if (!ezoNew) ec = sal = tds = grav = NAN;  // only the row that got the reading carries it
  }
  computeDerived();
  if (ezoNew) { lastEc = ec; lastSal = sal; lastSP = salPSS78; lastRho = rhoInSitu; lastEcMs = millis(); }
}

void serialPrintValues() {
  char t[24] = "";
  if (rtcOk) { DateTime n = rtc.now(); snprintf(t, sizeof(t), "%04d-%02d-%02dT%02d:%02d:%02d", n.year(), n.month(), n.day(), n.hour(), n.minute(), n.second()); }
  Serial.printf("%s battV %.2f", t, battV);
  if (!isnan(brPressure)) Serial.printf(" p %.2f mbar depth %.3f m", brPressure, depthTEOS);
  if (!isnan(brFastTemp)) Serial.printf(" T %.3f", brFastTemp);
  if (!isnan(ec)) Serial.printf(" EC %.1f S(EZO) %.2f SP %.4f rho %.3f", ec, sal, salPSS78, rhoInSitu);
  if (!isnan(dallasTemp)) Serial.printf(" dallas %.2f", dallasTemp);
  if (!isnan(thermTemp)) Serial.printf(" therm %.2f", thermTemp);
  if (!isnan(pt100Temp)) Serial.printf(" PT100 %.2f", pt100Temp);
  if (!isnan(lt450)) Serial.printf(" light %.0f/%.0f/%.0f/%.0f/%.0f/%.0f", lt450, lt500, lt550, lt570, lt600, lt650);
  if (S.gps) Serial.printf(" GPS %s %.6f %.6f %u sats", gpsFix ? "fix" : "no fix", gpsLat, gpsLon, gpsSats);
  Serial.println();
}
void serialPrintFloat() {
  Serial.printf("%s %s %.6f %.6f %.3f m/s %.1f deg %u sats battV %.2f\n", gpsTimestamp, gpsFix ? "FIX" : "NO-FIX", gpsLat, gpsLon, gpsSpeed, gpsAngle, gpsSats, battV);
}

// ----------------------------------------------------------------- one row
void sampleAndLog() {
  sampleSensors(S.mode == M_SHORT || S.mode == M_LONG);
  readBattery();
  logRow();
  if (serialDisplay) serialPrintValues();
  displayLive();
}

// ----------------------------------------------------------------- setup
void setup() {
  fromSleep = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_TIMER;
  bool bootPressed = esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_EXT0;
  if (keepMagic != KEEP_MAGIC) { keepMagic = KEEP_MAGIC; keepTare = NAN; keepNext = 0; keepWakes = 0; fromSleep = false; }
  if (fromSleep) keepWakes++;
  if (serialDisplay) { Serial.begin(115200); if (!fromSleep) delay(1500); Serial.printf("\n%s %s\n", FW_TAG, fromSleep ? "(wake)" : ""); }

  powerUp();                                   // NeoPixel and the I2C rail
  Wire.begin(); Wire.setClock(I2C_HZ); delay(20);
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);

  // the card first: settings.txt can change everything after it
  pinMode(PT100_CS_PIN, OUTPUT); digitalWrite(PT100_CS_PIN, HIGH);   // a MAX31865 on the same SPI pins stays off the bus
  SPI.begin();
  sdOk = SD.begin(SD_CS_PIN, SPI, 4000000);
  settingsDefaults();
  if (sdOk) settingsLoad();
  if (serialDisplay && !fromSleep) settingsPrint();

  rtcOk = rtc.begin(&Wire);                    // float mode logs GPS time and doesn't need it
  if (rtcOk && (rtc.lostPower() || !rtc.initialized())) { setRtcCompileTimeUTC(); rtc.start(); }

  if (S.display && (!fromSleep || bootPressed || S.wifiAlways)) displaySetup(fromSleep);   // timed modes: dark when they wake to log
  if (!fromSleep) { blinkModeLED(S.mode); }
  batterySetup();

  if (!sdOk) fault = "no microSD card";
  else if (!rtcOk && S.mode != M_FLOAT) fault = "no RTC (Adalogger FeatherWing)";
  if (serialDisplay && fault) Serial.printf("FAULT: %s\n", fault);

  sensorsSetup(fromSleep);
  if (!fromSleep) {
    if (S.mode != M_FLOAT && S.mode != M_CHARGE && anyPressure()) keepTare = takeBootTare();
    batteryLedForSeconds(S.mode, 7);         // the battery colour for 7 s (charge mode: all the time)
  }
  tareMbar = isnan(keepTare) ? 1013.25f : keepTare;

  // the deck page: after a power-up, a BOOT press, or always
  if (!fromSleep || bootPressed || S.wifiAlways) deckStart();

  esp_task_wdt_config_t wc = {.timeout_ms = 15000, .idle_core_mask = 0, .trigger_panic = true};
  esp_task_wdt_reconfigure(&wc); esp_task_wdt_add(NULL);

  if (fault) return;
  if (S.mode == M_PROFILE || S.mode == M_PRESSURE) logOpenSession();
  if (S.mode == M_SHORT || S.mode == M_LONG) {
    uint32_t period = 60UL * (S.mode == M_SHORT ? S.shortMin : S.longMin), now = nowUnix();
    if (!fromSleep || !keepNext || keepNext + period < now) keepNext = nextBoundary(now, period);   // first row on an even boundary
  }
}

// ----------------------------------------------------------------- modes
void runProfile() {                            // profile and pressure: as fast as it goes
  sampleAndLog();
  if (S.beacon) tickBeacon();
}
void runInterval() {
  uint32_t period = 60UL * (S.mode == M_SHORT ? S.shortMin : S.longMin);
  if (nowUnix() < keepNext) {                  // not due: sleep, or wait awake while the deck page is on
    if (mayDeepSleep()) sleepUntil(keepNext);
    waitUntil(keepNext);
    if (nowUnix() < keepNext) return;
  }
  sampleAndLog();
  keepNext = nextBoundary(nowUnix(), period);
}
void runBpr() {
  uint32_t now = nowUnix(), hour = now - now % 3600, end = hour + 60UL * S.bprMin;
  if (now >= end) {                            // outside the window: until the top of the next hour
    if (mayDeepSleep()) sleepUntil(hour + 3600);
    waitUntil(hour + 3600);
    return;
  }
  static uint32_t nextMs = 0;
  if ((int32_t)(millis() - nextMs) < 0) return;
  nextMs = millis() + 1000 / max(1, (int)S.bprHz);
  sampleAndLog();
}
void runCharge() { batteryLedShow(); delay(200); }
void runFloat() {
  if (!floatReady()) { floatWaitLED(); return; }
  floatTickLED();
  if (S.beacon) tickBeacon();
  if (gpsHasNewFix()) { readBattery(); logRowFloat(); if (serialDisplay) serialPrintFloat(); displayLive(); }
}

void loop() {
  esp_task_wdt_reset();
  deckService();
  if (S.gps) gpsPoll();
  if (fault) { redFlash(); displayFault(fault); return; }
  switch (S.mode) {
    case M_PROFILE: case M_PRESSURE: runProfile(); break;
    case M_SHORT: case M_LONG: runInterval(); break;
    case M_BPR: runBpr(); break;
    case M_CHARGE: runCharge(); break;
    case M_FLOAT: runFloat(); break;
  }
  if (S.gps && rtcOk) gpsSetClock();
  logFlushIfDue();
}
