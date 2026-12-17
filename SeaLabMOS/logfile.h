// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// The CSV files on the microSD card. The columns, their names and order are the RP2040 version's, so the Data Pipeline
// reads both; the columns added since are at the end. A value not read for a row is left blank.
//   profile, pressure:      <name>_YYYY-MM-DDThh-mm-ss.csv, one per power-up
//   timed modes and bpr:    <name>_YYYY-MM-DD.csv, one a day (UTC)
//   float:                  <name>_GPS-YYYY-MM-DDThh-mm-ss.csv, opened once the GPS has the time
#pragma once

const char HEADER[] = "time,deviceMode,battV,ec,sal,tds,dallasTemp,thermTemp,pt100Temp,brFastTemp,lt450,lt500,lt550,lt570,lt600,lt650,"
                      "brPressure,brTemperature,brDepth,gpsLat,gpsLon,gpsAlt,gpsSpeed_ms,gpsFix,gpsSats,"
                      "pSea_dbar,salPSS78,rhoInSitu_kgm3,depthTEOS_m,tare_mbar,uptime_ms";
const char HEADER_FLOAT[] = "gpsTime,gpsFix,gpsSats,gpsLat,gpsLon,gpsSpeed_ms,gpsAngle_deg,gpsAlt_m,battV,gpsMs";

char logName[64] = "";                         // the file being written, from the card's root
File logF; uint32_t lastFlushMs = 0; uint32_t rowsWritten = 0;

void fmtF(char* d, size_t n, float v, int dec) { if (isnan(v)) d[0] = 0; else snprintf(d, n, "%.*f", dec, v); }
void fmtD(char* d, size_t n, double v, int dec) { if (isnan(v)) d[0] = 0; else snprintf(d, n, "%.*f", dec, v); }

// opens (appending) name, writing the header if the file is new
bool logOpen(const char* name, const char* header) {
  if (logF && !strcmp(name, logName)) return true;
  if (logF) logF.close();
  strlcpy(logName, name, sizeof(logName));
  bool fresh = !SD.exists(logName);
  logF = SD.open(logName, FILE_APPEND);
  if (!logF) { if (serialDisplay) Serial.printf("Can't open %s\n", logName); return false; }
  if (fresh || logF.size() == 0) logF.println(header);
  return true;
}
void logClose() { if (logF) { logF.close(); } }
void logFlushIfDue() { if (logF && millis() - lastFlushMs >= 1000) { logF.flush(); lastFlushMs = millis(); } }

void logOpenSession() {                        // profile and pressure: one file per power-up
  char sn[24]; safeName(sn, sizeof(sn), S.name);
  DateTime n = rtc.now(); char name[64];
  snprintf(name, sizeof(name), "/%s_%04d-%02d-%02dT%02d-%02d-%02d.csv", sn, n.year(), n.month(), n.day(), n.hour(), n.minute(), n.second());
  logOpen(name, HEADER);
}
void logOpenDaily(const DateTime& n) {
  char sn[24]; safeName(sn, sizeof(sn), S.name); char name[64];
  snprintf(name, sizeof(name), "/%s_%04d-%02d-%02d.csv", sn, n.year(), n.month(), n.day());
  logOpen(name, HEADER);
}

void logRow() {
  DateTime n = rtc.now();
  bool daily = S.mode == M_SHORT || S.mode == M_LONG || S.mode == M_BPR;
  if (daily) logOpenDaily(n);
  if (!logF) return;
  char row[520], v[24][16];
  int k = 0;
  auto col = [&](float x, int d) { fmtF(v[k], sizeof(v[k]), x, d); return v[k++]; };
  const char* cEc = col(ec, 2); const char* cSal = col(sal, 2); const char* cTds = col(tds, 2);
  const char* cDal = col(dallasTemp, 2); const char* cTh = col(thermTemp, 2); const char* cPt = col(pt100Temp, 2); const char* cBf = col(brFastTemp, 2);
  const char* l1 = col(lt450, 2); const char* l2 = col(lt500, 2); const char* l3 = col(lt550, 2); const char* l4 = col(lt570, 2); const char* l5 = col(lt600, 2); const char* l6 = col(lt650, 2);
  const char* cBp = col(brPressure, 2); const char* cBt = col(brTemperature, 2); const char* cBd = col(brDepth, 2);
  const char* cPs = col(pSea, 4); const char* cSp = col(salPSS78, 4); const char* cRho = col(rhoInSitu, 4); const char* cDt = col(depthTEOS, 3);
  const char* cTare = col(anyPressure() ? tareMbar : NAN, 2);
  char gps[96] = ",,,,,";
  if (S.gps) {
    char la[16], lo[16], al[16], sp[16];
    fmtD(la, sizeof(la), gpsFix ? gpsLat : NAN, 6); fmtD(lo, sizeof(lo), gpsFix ? gpsLon : NAN, 6);
    fmtF(al, sizeof(al), gpsFix ? gpsAlt : NAN, 2); fmtF(sp, sizeof(sp), gpsFix ? gpsSpeed : NAN, 2);
    snprintf(gps, sizeof(gps), "%s,%s,%s,%s,%d,%u", la, lo, al, sp, gpsFix ? 1 : 0, gpsSats);
  }
  char bv[16]; fmtF(bv, sizeof(bv), battV, 2);
  snprintf(row, sizeof(row), "%04d-%02d-%02dT%02d:%02d:%02d,%u,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%lu",
    n.year(), n.month(), n.day(), n.hour(), n.minute(), n.second(), S.mode, bv, cEc, cSal, cTds, cDal, cTh, cPt, cBf,
    l1, l2, l3, l4, l5, l6, cBp, cBt, cBd, gps, cPs, cSp, cRho, cDt, cTare, (unsigned long)millis());
  logF.println(row); rowsWritten++;
  if (daily) logClose();                       // timed modes sleep after each row: closed, nothing waits in a buffer
}

// float mode: the file is opened once the GPS has given the date and time
bool floatOpened = false;
bool floatReady() {
  if (floatOpened) return true;
  if (!gpsTimestampValid()) {
    static uint32_t last = 0;
    if (serialDisplay && millis() - last > 2000) { last = millis(); readBattery(); Serial.printf("Waiting for GPS time... battV %.2f\n", battV); }
    return false;
  }
  char sn[24]; safeName(sn, sizeof(sn), S.name); char name[64];
  snprintf(name, sizeof(name), "/%s_GPS-20%02d-%02d-%02dT%02d-%02d-%02d.csv", sn, GPS.year, GPS.month, GPS.day, GPS.hour, GPS.minute, GPS.seconds);
  floatOpened = logOpen(name, HEADER_FLOAT);
  if (floatOpened && serialDisplay) Serial.printf("Logging to %s\n", name);
  return floatOpened;
}
void logRowFloat() {
  if (!logF) return;
  char row[200], la[16], lo[16], sp[16], an[16], al[16], bv[16];
  fmtD(la, sizeof(la), gpsFix ? gpsLat : NAN, 6); fmtD(lo, sizeof(lo), gpsFix ? gpsLon : NAN, 6);
  fmtF(sp, sizeof(sp), gpsFix ? gpsSpeed : NAN, 2); fmtF(an, sizeof(an), gpsFix ? gpsAngle : NAN, 2);
  fmtF(al, sizeof(al), gpsFix ? gpsAlt : NAN, 1); fmtF(bv, sizeof(bv), battV, 2);
  snprintf(row, sizeof(row), "%s,%d,%u,%s,%s,%s,%s,%s,%s,%u", gpsTimestamp, gpsFix ? 1 : 0, gpsSats, la, lo, sp, an, al, bv, (unsigned)GPS.milliseconds);
  logF.println(row); rowsWritten++;
}
