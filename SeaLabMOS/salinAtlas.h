// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// Atlas Scientific EZO-EC conductivity (UART), powered through SALINITY_ENABLE_PIN.
// It reports its enabled outputs in the order EC, TDS, S, SG; the "O,?" answer says which are on. Temperature
// compensation is left at 25 deg C (T,25), so EC is the conductivity at the water's own temperature, as the salinity
// worked out on board needs. sal is then the EZO's own salinity, reported as if the water were at 25 deg C.
#pragma once

HardwareSerial* ezoSer = &Serial1;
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
