// SPDX-FileCopyrightText: 2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// The deck page: the Feather's own Wi-Fi (SeaLabMOS-<name>, password "sealabmos", http://192.168.4.1).
//   /                 the page (page.h)
//   /api/live         status and the newest readings (JSON)
//   /api/files        the CSV files on the card
//   /dl?f=            download a file
//   /api/plot?f=&c=&n= up to n evenly spaced rows of the columns c (CSV)
//   /api/del          delete a file (POST f)
//   /api/settings     GET: the settings (JSON); POST: save them to settings.txt and restart
//   /api/wifi         POST always=0|1: the always-on Wi-Fi setting, saved, no restart
//   /api/time         POST unix: set the clock
//   /api/tare         POST: a new in-air tare (3 s median)
//   /update           POST: a firmware image (must carry the SeaLabMOS standalone tag)
#pragma once
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include "page.h"

uint32_t nowUnix();
void setClock(uint32_t unix, const char* from);

WebServer web(80);
bool wifiOn = false, webStarted = false;
uint32_t deckUntilMs = 0;
char ssid[40] = "";

bool deckOn() { return wifiOn; }
const char* deckSsid() { return ssid; }

// ----------------------------------------------------------------- helpers
String jsonEsc(const char* s) {
  String o; for (; *s; s++) { if (*s == '"' || *s == '\\') o += '\\'; if ((uint8_t)*s >= 0x20) o += *s; } return o;
}
void jsonNum(String& j, const char* k, float v, int d) {
  char b[48];
  if (isnan(v)) snprintf(b, sizeof(b), "\"%s\":null,", k); else snprintf(b, sizeof(b), "\"%s\":%.*f,", k, d, v);
  j += b;
}
// a file name from the page: one name at the card's root, nothing else
bool argFile(char* out, size_t n) {
  String f = web.arg("f");
  if (!f.length() || f.length() > 60 || f.indexOf('/') >= 0 || f.indexOf('\\') >= 0 || f.indexOf("..") >= 0) return false;
  snprintf(out, n, "/%s", f.c_str());
  return SD.exists(out);
}

// ----------------------------------------------------------------- live
void handleLive() {
  String j = "{";
  char b[300];
  snprintf(b, sizeof(b), "\"name\":\"%s\",\"fw\":\"%s\",\"tag\":\"%s\",\"mode\":\"%s\",\"modeN\":%u,\"sd\":%s,\"rtc\":%s,\"fault\":\"%s\",",
           S.name, FW_VERSION, FW_TAG, MODE_NAMES[S.mode], S.mode, sdOk ? "true" : "false", rtcOk ? "true" : "false", fault ? fault : "");
  j += b;
  snprintf(b, sizeof(b), "\"unix\":%lu,\"up_s\":%lu,\"rows\":%lu,\"file\":\"%s\",", (unsigned long)nowUnix(), (unsigned long)(millis() / 1000),
           (unsigned long)rowsWritten, logName[0] ? logName + 1 : "");
  j += b;
  uint32_t left = S.wifiAlways ? 0 : (deckUntilMs > millis() ? (deckUntilMs - millis()) / 1000 : 0);
  snprintf(b, sizeof(b), "\"wifiAlways\":%s,\"wifiLeft_s\":%lu,\"phones\":%u,", S.wifiAlways ? "true" : "false", (unsigned long)left, WiFi.softAPgetStationNum());
  j += b;
  if (sdOk) { snprintf(b, sizeof(b), "\"sdFreeMB\":%.1f,", (SD.totalBytes() - SD.usedBytes()) / 1048576.0); j += b; }
  readBattery();
  jsonNum(j, "battV", battV, 2);
  jsonNum(j, "pressure_mbar", brPressure, 2); jsonNum(j, "tare_mbar", anyPressure() ? tareMbar : NAN, 2);
  jsonNum(j, "depthTEOS_m", depthTEOS, 3); jsonNum(j, "brDepth", brDepth, 2);
  jsonNum(j, "brFastTemp", brFastTemp, 3); jsonNum(j, "brTemperature", brTemperature, 2);
  jsonNum(j, "dallasTemp", dallasTemp, 2); jsonNum(j, "thermTemp", thermTemp, 2); jsonNum(j, "pt100Temp", pt100Temp, 2);
  bool ecFresh = lastEcMs && millis() - lastEcMs < 5000;   // the newest EZO-EC reading, if it is under 5 s old
  jsonNum(j, "ec", ecFresh ? lastEc : NAN, 1); jsonNum(j, "sal", ecFresh ? lastSal : NAN, 2);
  jsonNum(j, "salPSS78", ecFresh ? lastSP : NAN, 4); jsonNum(j, "rhoInSitu", ecFresh ? lastRho : NAN, 3);
  jsonNum(j, "lt450", lt450, 0); jsonNum(j, "lt650", lt650, 0);
  if (S.gps) { jsonNum(j, "gpsLat", gpsFix ? gpsLat : NAN, 6); jsonNum(j, "gpsLon", gpsFix ? gpsLon : NAN, 6); snprintf(b, sizeof(b), "\"gpsFix\":%s,\"gpsSats\":%u,", gpsFix ? "true" : "false", gpsSats); j += b; }
  snprintf(b, sizeof(b), "\"sensors\":{\"bar02\":%d,\"bar30\":%d,\"bar100\":%d,\"tsys01\":%d,\"dallas\":%d,\"pt100\":%d,\"light\":%d,\"ezo\":%d}",
           S.bar02 ? br02_ready : -1, S.bar30 ? br30_ready : -1, S.bar100 ? br100_ready : -1, S.tsys01 ? tsys_ready : -1,
           S.dallas ? dallas_ready : -1, S.pt100 ? pt100_ready : -1, S.light ? light_ready : -1, S.salinity ? ezo_ready : -1);
  j += b; j += "}";
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", j);
}

// ----------------------------------------------------------------- files
void handleFiles() {
  String j = "{\"files\":[";
  bool first = true;
  if (sdOk) {
    File d = SD.open("/");
    for (File f = d.openNextFile(); f; f = d.openNextFile()) {
      String n = f.name(); if (n.startsWith("/")) n = n.substring(1);
      if (!f.isDirectory() && (n.endsWith(".csv") || n.endsWith(".CSV") || n == "settings.txt")) {
        if (!first) j += ","; first = false;
        char b[120]; snprintf(b, sizeof(b), "{\"n\":\"%s\",\"s\":%lu,\"t\":%lu}", jsonEsc(n.c_str()).c_str(), (unsigned long)f.size(), (unsigned long)f.getLastWrite());
        j += b;
      }
      f.close();
      esp_task_wdt_reset();
    }
    d.close();
  }
  j += "]}";
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", j);
}
void handleDownload() {
  char p[72]; if (!argFile(p, sizeof(p))) { web.send(404, "text/plain", "No such file"); return; }
  if (logF && !strcmp(p, logName)) logF.flush();
  File f = SD.open(p, FILE_READ);
  if (!f) { web.send(404, "text/plain", "Can't open it"); return; }
  web.setContentLength(f.size());
  web.sendHeader("Content-Disposition", String("attachment; filename=\"") + (p + 1) + "\"");
  web.send(200, p[strlen(p) - 1] == 't' ? "text/plain" : "text/csv", "");
  static uint8_t buf[4096];
  NetworkClient c = web.client();
  while (f.available() && c.connected()) {
    size_t n = f.read(buf, sizeof(buf));
    if (!n || c.write(buf, n) != n) break;
    esp_task_wdt_reset();
  }
  f.close();
}
void handleDelete() {
  char p[72]; if (!argFile(p, sizeof(p))) { web.send(404, "text/plain", "No such file"); return; }
  if (!strcmp(p, logName) && logF) { web.send(409, "text/plain", "That file is being written now"); return; }
  web.send(SD.remove(p) ? 200 : 500, "text/plain", "ok");
}
// "YYYY-MM-DDThh:mm:ss" -> seconds since 1970, or -1
int64_t isoSeconds(const char* t) {
  int y, mo, d, h, mi, se;
  if (sscanf(t, "%4d-%2d-%2dT%2d:%2d:%2d", &y, &mo, &d, &h, &mi, &se) != 6) return -1;
  y -= mo <= 2; int64_t era = (y >= 0 ? y : y - 399) / 400; int64_t yoe = y - era * 400;
  int64_t doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return (era * 146097 + doe - 719468) * 86400 + h * 3600 + mi * 60 + se;
}
// The columns c (the first being the file's time column) of up to n rows spread evenly in time: for each of n equal
// time bins, the first row in it that has a value for the column need. A bin with no such row sends nothing, so the
// page can show the gap. No c: the header line alone.
void handlePlot() {
  char p[72]; if (!argFile(p, sizeof(p))) { web.send(404, "text/plain", "No such file"); return; }
  if (logF && !strcmp(p, logName)) logF.flush();
  File f = SD.open(p, FILE_READ);
  if (!f) { web.send(404, "text/plain", "Can't open it"); return; }
  int bins = web.hasArg("n") ? constrain(web.arg("n").toInt(), 50, 5000) : 1500;
  String cols = web.arg("c"), need = web.arg("need");
  static char line[700];
  size_t hl = f.readBytesUntil('\n', line, sizeof(line) - 1); line[hl] = 0;
  if (hl && line[hl - 1] == '\r') line[--hl] = 0;
  if (!cols.length()) { f.close(); web.sendHeader("Cache-Control", "no-store"); web.send(200, "text/csv", String(line) + "\n"); return; }
  int idx[12], ni = 0, needIdx = -1; String outHdr;
  {
    char hb[700]; strlcpy(hb, line, sizeof(hb));
    char* names[64]; int nn = 0;
    for (char* t = strtok(hb, ","); t && nn < 64; t = strtok(nullptr, ",")) names[nn++] = t;
    int from = 0;
    while (from <= (int)cols.length() && ni < 12) {
      int c = cols.indexOf(',', from); if (c < 0) c = cols.length();
      String w = cols.substring(from, c); from = c + 1;
      for (int i = 0; i < nn; i++) if (w == names[i]) { idx[ni++] = i; if (outHdr.length()) outHdr += ","; outHdr += w; break; }
      if (c >= (int)cols.length()) break;
    }
    for (int i = 0; i < nn; i++) if (need == names[i]) needIdx = i;
  }
  if (!ni) { f.close(); web.send(400, "text/plain", "None of those columns is in the file"); return; }
  if (needIdx < 0) needIdx = idx[ni - 1];
  // the time span: the first and the last row's time
  size_t firstPos = f.position();
  size_t l1 = f.readBytesUntil('\n', line, sizeof(line) - 1); line[l1] = 0;
  int64_t t0 = isoSeconds(line), t1 = t0;
  if (f.size() > firstPos + 2 * sizeof(line)) f.seek(f.size() - sizeof(line)); else f.seek(firstPos);
  while (f.available()) { size_t n = f.readBytesUntil('\n', line, sizeof(line) - 1); line[n] = 0; int64_t t = isoSeconds(line); if (t >= 0) t1 = t; }
  double binS = (t0 >= 0 && t1 > t0) ? (double)(t1 - t0 + 1) / bins : 0;
  f.seek(firstPos);
  web.setContentLength(CONTENT_LENGTH_UNKNOWN);
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "text/csv", "");
  char hdr[160]; snprintf(hdr, sizeof(hdr), "%s\n", outHdr.c_str());
  String out = hdr; long lastBin = -1; uint32_t row = 0;
  static uint8_t rb[4096]; size_t rn = 0, rp = 0, ll = 0;
  for (;;) {
    if (rp >= rn) { rn = f.read(rb, sizeof(rb)); rp = 0; if (!rn) break; esp_task_wdt_reset(); }
    char ch = rb[rp++];
    if (ch != '\n') { if (ll < sizeof(line) - 1) line[ll++] = ch; continue; }
    line[ll] = 0; if (ll && line[ll - 1] == '\r') line[--ll] = 0;
    size_t len = ll; ll = 0;
    if (!len) continue;
    char* fields[64]; int nf = 0; char* s = line; fields[nf++] = s;
    for (; *s && nf < 64; s++) if (*s == ',') { *s = 0; fields[nf++] = s + 1; }
    if (needIdx >= nf || !*fields[needIdx]) { row++; continue; }
    long b;
    if (binS > 0) { int64_t t = isoSeconds(fields[0]); if (t < 0) { row++; continue; } b = (long)((t - t0) / binS); }
    else b = row;                               // no time in the file: every row
    row++;
    if (b == lastBin) continue;
    lastBin = b;
    for (int i = 0; i < ni; i++) { if (i) out += ","; if (idx[i] < nf) out += fields[idx[i]]; }
    out += "\n";
    if (out.length() > 3000) { web.sendContent(out); out = ""; }
  }
  if (out.length()) web.sendContent(out);
  web.sendContent("");
  f.close();
}

// ----------------------------------------------------------------- settings, clock, tare
void handleSettingsGet() {
  String j = "{";
  char b[96];
  snprintf(b, sizeof(b), "\"name\":\"%s\",\"mode\":\"%s\",", S.name, MODE_NAMES[S.mode]); j += b;
  snprintf(b, sizeof(b), "\"short_min\":%u,\"long_min\":%u,\"bpr_min\":%u,\"bpr_hz\":%u,", S.shortMin, S.longMin, S.bprMin, S.bprHz); j += b;
  for (auto& k : boolKeys) { snprintf(b, sizeof(b), "\"%s\":%s,", k.k, *k.v ? "true" : "false"); j += b; }
  snprintf(b, sizeof(b), "\"ec_gain\":%.5f,\"lat\":%.4f,\"therm_r\":%.1f,", S.ecGain, S.lat, S.thermR); j += b;
  snprintf(b, sizeof(b), "\"tz\":%d,\"wifi_min\":%u}", S.tz, S.wifiMin); j += b;
  web.sendHeader("Cache-Control", "no-store");
  web.send(200, "application/json", j);
}
void handleSettingsPost() {
  if (!sdOk) { web.send(409, "text/plain", "No microSD card: settings can't be saved"); return; }
  String bad;
  for (int i = 0; i < web.args(); i++) {
    String k = web.argName(i), v = web.arg(i);
    if (k == "plain") continue;
    if (!settingSet(k.c_str(), v.c_str())) { if (bad.length()) bad += ", "; bad += k; }
  }
  if (bad.length()) { web.send(400, "text/plain", "Not saved, out of range: " + bad); settingsDefaults(); settingsLoad(); return; }
  if (!settingsSave()) { web.send(500, "text/plain", "Couldn't write settings.txt"); return; }
  web.send(200, "text/plain", "Saved. Restarting...");
  logClose(); delay(400); ESP.restart();
}
void handleWifi() {
  S.wifiAlways = web.arg("always") == "1";
  bool ok = sdOk && settingsSave();
  if (!S.wifiAlways) deckUntilMs = millis() + (uint32_t)S.wifiMin * 60000UL;
  web.send(ok ? 200 : 500, "text/plain", ok ? "ok" : "Not saved (no microSD card)");
}
void handleTime() {
  uint32_t u = strtoul(web.arg("unix").c_str(), nullptr, 10);
  if (!rtcOk || u < 1700000000UL) { web.send(400, "text/plain", "No RTC, or not a time"); return; }
  setClock(u, "the deck page");
  web.send(200, "text/plain", "ok");
}
void handleTare() {
  if (!anyPressure()) { web.send(409, "text/plain", "No pressure sensor"); return; }
  float v[15]; int k = 0;
  for (int i = 0; i < 15; i++) { brPressureSample(); if (!isnan(brPressure)) v[k++] = brPressure; delay(200); esp_task_wdt_reset(); }
  if (!k) { web.send(500, "text/plain", "No pressure reading"); return; }
  qsort(v, k, sizeof(float), cmpF);
  float m = v[k / 2];
  if (!(m > 900 && m < 1100)) { char t[80]; snprintf(t, sizeof(t), "It reads %.1f mbar: that isn't air. Not taken.", m); web.send(409, "text/plain", t); return; }
  tareMbar = keepTare = m;
  char t[48]; snprintf(t, sizeof(t), "%.2f", m); web.send(200, "text/plain", t);
}

// ----------------------------------------------------------------- firmware
// the tag an image must carry, stored scrambled so this sketch's own check can't match itself by accident
static const uint8_t SA_TAG_X[] = {'S' ^ 0x5A, 'L' ^ 0x5A, 'M' ^ 0x5A, 'S' ^ 0x5A, 'A' ^ 0x5A, 'V' ^ 0x5A, 'E' ^ 0x5A, 'R' ^ 0x5A};
bool tagMatch(const uint8_t* p, size_t n, size_t& state) {
  for (size_t i = 0; i < n; i++) {
    uint8_t want = SA_TAG_X[state] ^ 0x5A;
    if (p[i] == want) { if (++state == sizeof(SA_TAG_X)) return true; }
    else state = (p[i] == (uint8_t)(SA_TAG_X[0] ^ 0x5A)) ? 1 : 0;
  }
  return false;
}
size_t upTagState = 0; bool upTagOk = false, upBad = false;
void handleUpdateUpload() {
  HTTPUpload& u = web.upload();
  if (u.status == UPLOAD_FILE_START) {
    upTagState = 0; upTagOk = false; upBad = false; logClose();
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) upBad = true;
  } else if (u.status == UPLOAD_FILE_WRITE) {
    if (upBad) return;
    if (u.totalSize == 0 && u.currentSize && u.buf[0] != 0xE9) { upBad = true; Update.abort(); return; }   // not an ESP32 image
    if (!upTagOk) upTagOk = tagMatch(u.buf, u.currentSize, upTagState);
    if (Update.write(u.buf, u.currentSize) != u.currentSize) { upBad = true; Update.abort(); }
    esp_task_wdt_reset();
  } else if (u.status == UPLOAD_FILE_END) {
    if (!upBad && !upTagOk) { upBad = true; Update.abort(); }
    else if (!upBad && !Update.end(true)) upBad = true;
  } else if (u.status == UPLOAD_FILE_ABORTED) { Update.abort(); upBad = true; }
}
void handleUpdateDone() {
  if (upBad || Update.hasError()) { web.send(400, "text/plain", upTagOk ? "Update failed" : "Not a standalone SeaLabMOS image (.slmos)"); return; }
  web.send(200, "text/plain", "OK, restarting");
  delay(500); ESP.restart();
}

// ----------------------------------------------------------------- Wi-Fi on and off
void deckStart() {
  char sn[24]; safeName(sn, sizeof(sn), S.name);
  snprintf(ssid, sizeof(ssid), "SeaLabMOS-%s", sn);
  if (!wifiOn) { WiFi.mode(WIFI_AP); wifiOn = WiFi.softAP(ssid, WIFI_PASS); }
  deckUntilMs = millis() + (uint32_t)S.wifiMin * 60000UL;
  if (!webStarted && wifiOn) {
    web.on("/", HTTP_GET, [] { web.sendHeader("Cache-Control", "no-store"); web.send_P(200, "text/html", PAGE_HTML); });
    web.on("/api/live", HTTP_GET, handleLive);
    web.on("/api/files", HTTP_GET, handleFiles);
    web.on("/dl", HTTP_GET, handleDownload);
    web.on("/api/plot", HTTP_GET, handlePlot);
    web.on("/api/del", HTTP_POST, handleDelete);
    web.on("/api/settings", HTTP_GET, handleSettingsGet);
    web.on("/api/settings", HTTP_POST, handleSettingsPost);
    web.on("/api/wifi", HTTP_POST, handleWifi);
    web.on("/api/time", HTTP_POST, handleTime);
    web.on("/api/tare", HTTP_POST, handleTare);
    web.on("/update", HTTP_POST, handleUpdateDone, handleUpdateUpload);
    web.onNotFound([] { web.send(404, "text/plain", "Not found"); });
    web.begin(); webStarted = true;
  }
  if (serialDisplay) Serial.printf("Deck page: Wi-Fi %s, password %s, http://192.168.4.1\n", ssid, WIFI_PASS);
}
void deckStop() {
  if (!wifiOn) return;
  WiFi.softAPdisconnect(true); WiFi.mode(WIFI_OFF); wifiOn = false;
  if (serialDisplay) Serial.println("Deck page off (Wi-Fi off)");
}
void deckService() {
  static uint32_t bootDown = 0;
  if (digitalRead(BOOT_BUTTON_PIN) == LOW) { if (!bootDown) bootDown = millis(); }
  else if (bootDown) { if (millis() - bootDown > 50) deckStart(); bootDown = 0; }
  if (!wifiOn) return;
  web.handleClient();
  if (!S.wifiAlways && (int32_t)(millis() - deckUntilMs) > 0) {
    if (WiFi.softAPgetStationNum() > 0) deckUntilMs = millis() + 60000UL;   // a phone is on: a minute more
    else deckStop();
  }
}
