// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// The sensors, and what is worked out from them. A value that wasn't read this row is NAN (a blank in the file).
#pragma once
#include "MS5837.h"           // Blue Robotics Bar02 / Bar30
#include "KellerLD.h"         // Blue Robotics Bar100
#include "TSYS01.h"           // Blue Robotics Celsius fast-response temperature
#include <OneWire.h>          // DS18B20
#include <Adafruit_MAX31865.h>
#include "Adafruit_AS726x.h"
#include <Adafruit_GPS.h>
#include <WiFi.h>

RTC_PCF8523 rtc;              // the Adalogger FeatherWing's clock

// ----------------------------------------------------------------- values (the RP2040 version's names)
float brPressure = NAN, brTemperature = NAN, brDepth = NAN;   // mbar, deg C, m (the library's, at WATER_DENSITY)
float brFastTemp = NAN, dallasTemp = NAN, thermTemp = NAN, pt100Temp = NAN;
float ec = NAN, sal = NAN, tds = NAN, grav = NAN;            // the EZO-EC's own outputs (sal is its salinity)
float lt450 = NAN, lt500 = NAN, lt550 = NAN, lt570 = NAN, lt600 = NAN, lt650 = NAN;
double gpsLat = NAN, gpsLon = NAN;                       // from the GPS's fixed-point degrees (float would lose about 1 m)
float gpsAlt = NAN, gpsSpeed = NAN, gpsAngle = NAN;       // gpsSpeed m/s
bool gpsFix = false; uint8_t gpsSats = 0;
char gpsTimestamp[20] = "";
// worked out on board
float tareMbar = 1013.25f;                                  // absolute pressure in air
float pSea = NAN, salPSS78 = NAN, rhoInSitu = NAN, depthTEOS = NAN;
// the newest EZO-EC reading and what came from it, for the deck page and the OLED (a profile row only has it about once a second)
float lastEc = NAN, lastSal = NAN, lastSP = NAN, lastRho = NAN; uint32_t lastEcMs = 0;

bool br02_ready = false, br30_ready = false, br100_ready = false, tsys_ready = false;
bool dallas_ready = false, pt100_ready = false, light_ready = false, ezo_ready = false;

MS5837 brSensor02, brSensor30;
KellerLD brSensor100;
TSYS01 brFastTempSensor;
OneWire ds(DALLAS_PIN);
byte dallasAddr[8];
Adafruit_MAX31865 thermo(PT100_CS_PIN, &SPI);
Adafruit_AS726x ams;
Adafruit_GPS GPS(&Serial1);   // the GPS FeatherWing is wired to RX and TX
HardwareSerial* ezoSer = &Serial1;

bool present(uint8_t a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }
bool anyPressure() { return S.bar02 || S.bar30 || S.bar100; }

// ----------------------------------------------------------------- pressure
void brPressureSetup() {
  for (int i = 0; i < 10; i++) {
    if (S.bar02 && !br02_ready && brSensor02.init()) { brSensor02.setModel(MS5837::MS5837_02BA); brSensor02.setFluidDensity(WATER_DENSITY); br02_ready = true; }
    if (S.bar30 && !br30_ready && brSensor30.init()) { brSensor30.setModel(MS5837::MS5837_30BA); brSensor30.setFluidDensity(WATER_DENSITY); br30_ready = true; }
    if (S.bar100 && !br100_ready) { brSensor100.init(); if (brSensor100.isInitialized()) { brSensor100.setFluidDensity(WATER_DENSITY); br100_ready = true; } }
    if ((!S.bar02 || br02_ready) && (!S.bar30 || br30_ready) && (!S.bar100 || br100_ready)) break;
    delay(200);
  }
}
void brPressureSample() {
  brPressure = brTemperature = brDepth = NAN;
  if (br02_ready && present(0x76)) { brSensor02.read(); brPressure = brSensor02.pressure(); brTemperature = brSensor02.temperature(); brDepth = brSensor02.depth(); }
  if (br30_ready && present(0x76)) { brSensor30.read(); brPressure = brSensor30.pressure(); brTemperature = brSensor30.temperature(); brDepth = brSensor30.depth(); }
  if (br100_ready && present(0x40)) { brSensor100.read(); brPressure = brSensor100.pressure(); brTemperature = brSensor100.temperature(); brDepth = brSensor100.depth(); }
  if (!(brPressure > 300 && brPressure < 120000)) brPressure = brTemperature = brDepth = NAN;   // no sensor, or a bad read
}
static int cmpF(const void* a, const void* b) { float x = *(const float*)a, y = *(const float*)b; return x < y ? -1 : x > y; }
// the median of TARE_BOOT_S of pressure after power-up; only if it reads as air (900-1100 mbar)
float takeBootTare() {
  const int n = TARE_BOOT_S * 5; float v[n]; int k = 0;
  for (int i = 0; i < n; i++) { brPressureSample(); if (!isnan(brPressure)) v[k++] = brPressure; delay(200); }
  if (!k) return NAN;
  qsort(v, k, sizeof(float), cmpF);
  float m = v[k / 2];
  if (serialDisplay) Serial.printf("Tare %.2f mbar%s\n", m, (m > 900 && m < 1100) ? "" : " (not air: 1013.25 used)");
  return (m > 900 && m < 1100) ? m : NAN;
}

// ----------------------------------------------------------------- temperature
void dallasSetup() {
  delay(100); ds.reset_search();
  for (int a = 0; a < 5 && !dallas_ready; a++) {
    if (ds.search(dallasAddr) && OneWire::crc8(dallasAddr, 7) == dallasAddr[7] && (dallasAddr[0] == 0x10 || dallasAddr[0] == 0x28)) dallas_ready = true;
    ds.reset_search(); delay(100);
  }
  if (serialDisplay && !dallas_ready) Serial.println("DS18B20 not found");
}
// non-blocking: a conversion takes 750 ms; the value goes in the row that reads it
uint32_t dallasStartMs = 0; bool dallasBusy = false;
void dallasStart() { ds.reset(); ds.select(dallasAddr); ds.write(0x44); dallasStartMs = millis(); dallasBusy = true; }
bool dallasRead() {
  byte d[9]; ds.reset(); ds.select(dallasAddr); ds.write(0xBE);
  for (int i = 0; i < 9; i++) d[i] = ds.read();
  dallasBusy = false;
  if (OneWire::crc8(d, 8) != d[8]) return false;
  dallasTemp = (int16_t)((d[1] << 8) | d[0]) / 16.0f;
  return true;
}
void dallasSample(bool blocking) {
  dallasTemp = NAN;
  if (!dallas_ready) return;
  if (blocking) { dallasStart(); delay(750); dallasRead(); return; }
  if (!dallasBusy) { dallasStart(); return; }
  if (millis() - dallasStartMs >= 750) { dallasRead(); dallasStart(); }
}
// thermistor: 3V -> series resistor -> pin -> thermistor -> GND
float getThermTemp() {
  float mv = 0; for (int i = 0; i < 20; i++) { mv += analogReadMilliVolts(THERMISTOR_PIN); delay(2); }
  mv /= 20; const float vcc = 3300.0f;
  if (mv <= 1 || mv >= vcc - 1) return NAN;
  float rt = S.thermR * mv / (vcc - mv);
  float invT = 1.0f / (25.0f + 273.15f) + logf(rt / 10000.0f) / 3950.0f;
  return 1.0f / invT - 273.15f;
}
void pt100Setup() {
  pt100_ready = thermo.begin(MAX31865_3WIRE);
  thermo.enable50Hz(false);   // 60 Hz mains filter; true for 50 Hz
  thermo.clearFault();
}
float getPT100Temp() {
  float t = thermo.temperature(100.0, 430.0);   // PT100, 430 ohm reference
  uint8_t f = thermo.readFault(); if (f) { thermo.clearFault(); return NAN; }
  return t;
}

// ----------------------------------------------------------------- light (AS7262)
void lightSetup() {
  light_ready = ams.begin(&Wire);
  if (light_ready) { ams.setGain(GAIN_64X); ams.setIntegrationTime(50); }
}
void sampleLight() {
  lt450 = lt500 = lt550 = lt570 = lt600 = lt650 = NAN;
  if (!light_ready) return;
  ams.startMeasurement();
  uint32_t t0 = millis(); while (!ams.dataReady() && millis() - t0 < 500) delay(5);
  if (!ams.dataReady()) return;
  uint16_t v[AS726x_NUM_CHANNELS]; ams.readRawValues(v);
  lt450 = v[AS726x_VIOLET]; lt500 = v[AS726x_BLUE]; lt550 = v[AS726x_GREEN]; lt570 = v[AS726x_YELLOW]; lt600 = v[AS726x_ORANGE]; lt650 = v[AS726x_RED];
}

// ----------------------------------------------------------------- EZO-EC
// It reports its enabled outputs in the order EC, TDS, S, SG; the "O,?" answer says which are on. Temperature
// compensation is left at 25 deg C (T,25), so EC is the conductivity at the water's own temperature, as the salinity
// worked out on board needs. sal is then the EZO's own salinity, reported as if the water were at 25 deg C.
int8_t ezoIdx[4] = {0, -1, -1, -1};          // field number of EC, TDS, S, SG
char ezoLine[64]; uint8_t ezoLen = 0; bool ezoNew = false;
void ezoBegin() {
  if (S.gps) { Serial0.begin(SALINITY_BAUD, SERIAL_8N1, EZO_ALT_RX, EZO_ALT_TX); ezoSer = &Serial0; }   // the GPS has RX/TX
  else { Serial1.begin(SALINITY_BAUD); ezoSer = &Serial1; }
  holdOff(SALINITY_ENABLE_PIN);
}
// a command and its first non-reading answer (up to ms)
bool ezoCmd(const char* c, char* ans, size_t n, uint32_t ms) {
  while (ezoSer->available()) ezoSer->read();
  ezoSer->print(c); ezoSer->print('\r');
  uint32_t t0 = millis(); size_t k = 0;
  while (millis() - t0 < ms) {
    while (ezoSer->available()) {
      char ch = ezoSer->read();
      if (ch == '\r') { ans[k] = 0; if (k) return true; }
      else if (k < n - 1) ans[k++] = ch;
    }
    delay(2);
  }
  ans[k] = 0; return false;
}
void ezoParseOutputs(const char* o) {          // "?O,EC,TDS,S,SG"
  for (int i = 0; i < 4; i++) ezoIdx[i] = -1;
  int f = 0; const char* names[4] = {"EC", "TDS", "S", "SG"};
  char b[48]; strlcpy(b, o, sizeof(b));
  for (char* t = strtok(b, ","); t; t = strtok(nullptr, ",")) {
    if (t[0] == '?') continue;
    for (int i = 0; i < 4; i++) if (!strcmp(t, names[i])) ezoIdx[i] = f;
    f++;
  }
}
void ezoParseReading(const char* line) {
  char b[64]; strlcpy(b, line, sizeof(b));
  float v[4] = {NAN, NAN, NAN, NAN}; int f = 0;
  for (char* t = strtok(b, ","); t && f < 4; t = strtok(nullptr, ","), f++) v[f] = atof(t);
  ec   = ezoIdx[0] >= 0 ? v[ezoIdx[0]] : NAN;
  tds  = ezoIdx[1] >= 0 ? v[ezoIdx[1]] : NAN;
  sal  = ezoIdx[2] >= 0 ? v[ezoIdx[2]] : NAN;
  grav = ezoIdx[3] >= 0 ? v[ezoIdx[3]] : NAN;
  ezoNew = true;
}
void ezoPowerOnAndSetup(bool continuous) {
  digitalWrite(SALINITY_ENABLE_PIN, HIGH);
  delay(EZO_BOOT_MS);
  char a[48];
  ezoCmd("C,0", a, sizeof(a), 600);
  ezo_ready = ezoCmd("T,25", a, sizeof(a), 600) && !strcmp(a, "*OK");
  if (ezoCmd("O,?", a, sizeof(a), 600) && !strncmp(a, "?O,", 3)) ezoParseOutputs(a);
  ezoCmd(continuous ? "L,1" : "L,0", a, sizeof(a), 600);
  if (continuous) ezoCmd("C,1", a, sizeof(a), 600);
  if (serialDisplay && !ezo_ready) Serial.println("EZO-EC did not answer");
}
void ezoPoll() {                               // continuous readings, whole lines only
  while (ezoSer->available()) {
    char ch = ezoSer->read();
    if (ch == '\r' || ch == '\n') {
      if (ezoLen) { ezoLine[ezoLen] = 0; ezoLen = 0; if (isdigit((unsigned char)ezoLine[0])) ezoParseReading(ezoLine); }
    } else if (ezoLen < sizeof(ezoLine) - 1) ezoLine[ezoLen++] = ch;
  }
}
void ezoReadOnce() {                           // interval modes: power on, one reading, power off
  ezoPowerOnAndSetup(false);
  char a[64];
  if (ezoCmd("R", a, sizeof(a), 1500) && isdigit((unsigned char)a[0])) ezoParseReading(a);
  digitalWrite(SALINITY_ENABLE_PIN, LOW);
}

// ----------------------------------------------------------------- GPS
void gpsSetup(bool tenHz) {
  GPS.begin(9600);
  if (tenHz) {
    GPS.sendCommand(PMTK_SET_BAUD_57600); delay(100);
    Serial1.end(); delay(10); GPS.begin(57600); delay(100);
  }
  GPS.sendCommand(PMTK_SET_NMEA_OUTPUT_RMCGGA); delay(100);
  GPS.sendCommand(tenHz ? PMTK_SET_NMEA_UPDATE_10HZ : PMTK_SET_NMEA_UPDATE_1HZ); delay(100);
}
bool gpsNewFix = false;
bool gpsTimestampValid() { return GPS.year >= 26 && GPS.year < 80 && GPS.month >= 1 && GPS.month <= 12 && GPS.day >= 1 && GPS.day <= 31; }
void gpsPoll() {
  for (int i = 0; i < 256 && GPS.available(); i++) {
    GPS.read();
    if (!GPS.newNMEAreceived() || !GPS.parse(GPS.lastNMEA())) continue;
    gpsFix = GPS.fix; gpsSats = GPS.satellites;
    if (gpsTimestampValid()) snprintf(gpsTimestamp, sizeof(gpsTimestamp), "20%02d-%02d-%02dT%02d:%02d:%02d", GPS.year, GPS.month, GPS.day, GPS.hour, GPS.minute, GPS.seconds);
    if (GPS.fix) {
      gpsLat = GPS.latitude_fixed / 1e7; gpsLon = GPS.longitude_fixed / 1e7;   // signed (S and W negative)
      gpsAlt = GPS.altitude; gpsSpeed = GPS.speed * 0.514444f; gpsAngle = GPS.angle;
      gpsNewFix = true;
    }
  }
}
bool gpsHasNewFix() { if (gpsNewFix) { gpsNewFix = false; return true; } return false; }
// the RTC from GPS time, when they differ by more than 2 s (checked once a minute)
void gpsSetClock() {
  static uint32_t last = 0;
  if (millis() - last < 60000 || !GPS.fix || !gpsTimestampValid()) return;
  last = millis();
  DateTime g(2000 + GPS.year, GPS.month, GPS.day, GPS.hour, GPS.minute, GPS.seconds);
  int32_t d = (int32_t)(g.unixtime() - rtc.now().unixtime());
  if (abs(d) > 2) { rtc.adjust(g); if (serialDisplay) Serial.printf("RTC set from GPS (was %ld s off)\n", (long)d); }
}

// ----------------------------------------------------------------- setup and one row
void sensorsSetup(bool wake) {
  if (anyPressure()) brPressureSetup();
  if (S.tsys01) { tsys_ready = present(0x77) && brFastTempSensor.init(); if (serialDisplay && !tsys_ready) Serial.println("TSYS01 not found"); }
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
  if (tsys_ready && !pressureOnly && present(0x77)) { brFastTempSensor.read(); float t = brFastTempSensor.temperature(); brFastTemp = (t > -5 && t < 60) ? t : NAN; }
  if (S.tsys01 && pressureOnly) brFastTemp = NAN;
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
