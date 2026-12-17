// SPDX-FileCopyrightText: 2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// Settings: the CONFIG defaults, overridden by settings.txt on the microSD card (key=value, one a line, # for comments).
// The deck page writes the whole file; a line left out of a hand-written file keeps the default.
#pragma once

struct Settings {
  char name[24];
  uint8_t mode;
  uint16_t shortMin, longMin, bprMin, bprHz;
  bool salinity, tsys01, bar02, bar30, bar100, dallas, therm, pt100, light, gps, beacon, display;
  float ecGain, lat, thermR;
  int16_t tz;
  uint16_t wifiMin;
  bool wifiAlways;
} S;

#define SETTINGS_FILE "/settings.txt"

void settingsDefaults() {
  strlcpy(S.name, DEF_NAME, sizeof(S.name));
  S.mode = M_PROFILE;
  for (uint8_t i = 0; i < 7; i++) if (!strcmp(DEF_MODE, MODE_NAMES[i])) S.mode = i;
  S.shortMin = DEF_SHORT_MIN; S.longMin = DEF_LONG_MIN; S.bprMin = DEF_BPR_MIN; S.bprHz = DEF_BPR_HZ;
  S.salinity = DEF_SALINITY; S.tsys01 = DEF_TSYS01; S.bar02 = DEF_BAR02; S.bar30 = DEF_BAR30; S.bar100 = DEF_BAR100;
  S.dallas = DEF_DALLAS; S.therm = DEF_THERM; S.pt100 = DEF_PT100; S.light = DEF_LIGHT;
  S.gps = DEF_GPS; S.beacon = DEF_BEACON; S.display = DEF_DISPLAY;
  S.ecGain = DEF_EC_GAIN; S.lat = DEF_LAT; S.thermR = DEF_THERM_R;
  S.tz = DEF_TZ; S.wifiMin = DEF_WIFI_MIN; S.wifiAlways = DEF_WIFI_ALWAYS;
}

// a file name part: letters, digits, - and _ only
void safeName(char* d, size_t n, const char* s) {
  size_t k = 0;
  for (; *s && k < n - 1; s++) if (isalnum((unsigned char)*s) || *s == '-' || *s == '_') d[k++] = *s;
  d[k] = 0;
  if (!k) strlcpy(d, "SEALABMOS", n);
}

struct BoolKey { const char* k; bool* v; };
BoolKey boolKeys[] = {
  {"salinity", &S.salinity}, {"tsys01", &S.tsys01}, {"bar02", &S.bar02}, {"bar30", &S.bar30}, {"bar100", &S.bar100},
  {"dallas", &S.dallas}, {"therm", &S.therm}, {"pt100", &S.pt100}, {"light", &S.light},
  {"gps", &S.gps}, {"beacon", &S.beacon}, {"display", &S.display}, {"wifi_always", &S.wifiAlways}};

// one key=value; false if the key or value is not understood
bool settingSet(const char* k, const char* v) {
  for (auto& b : boolKeys) if (!strcmp(k, b.k)) { *b.v = atoi(v) != 0 || !strcasecmp(v, "true") || !strcasecmp(v, "yes"); return true; }
  long n = atol(v); float f = atof(v);
  if (!strcmp(k, "name")) { char t[24]; safeName(t, sizeof(t), v); strlcpy(S.name, t, sizeof(S.name)); return true; }
  if (!strcmp(k, "mode")) { for (uint8_t i = 0; i < 7; i++) if (!strcmp(v, MODE_NAMES[i])) { S.mode = i; return true; } return false; }
  if (!strcmp(k, "short_min")) { if (n < 1 || n > 1440) return false; S.shortMin = n; return true; }
  if (!strcmp(k, "long_min"))  { if (n < 1 || n > 1440) return false; S.longMin = n; return true; }
  if (!strcmp(k, "bpr_min"))   { if (n < 1 || n > 59) return false; S.bprMin = n; return true; }
  if (!strcmp(k, "bpr_hz"))    { if (n < 1 || n > 10) return false; S.bprHz = n; return true; }
  if (!strcmp(k, "ec_gain"))   { if (!(f > 0.2f && f < 5.0f)) return false; S.ecGain = f; return true; }
  if (!strcmp(k, "lat"))       { if (!(f >= -90 && f <= 90)) return false; S.lat = f; return true; }
  if (!strcmp(k, "therm_r"))   { if (!(f > 100 && f < 1e6)) return false; S.thermR = f; return true; }
  if (!strcmp(k, "tz"))        { if (n < -12 || n > 14) return false; S.tz = n; return true; }
  if (!strcmp(k, "wifi_min"))  { if (n < 1 || n > 240) return false; S.wifiMin = n; return true; }
  return false;
}

void settingsLoad() {
  File f = SD.open(SETTINGS_FILE, FILE_READ);
  if (!f) return;
  char line[96];
  while (f.available()) {
    size_t n = f.readBytesUntil('\n', line, sizeof(line) - 1); line[n] = 0;
    char* c = strchr(line, '#'); if (c) *c = 0;
    char* eq = strchr(line, '='); if (!eq) continue;
    *eq = 0; char* k = line; char* v = eq + 1;
    while (*k == ' ' || *k == '\t') k++;
    for (char* e = k + strlen(k); e > k && (e[-1] == ' ' || e[-1] == '\t'); ) *--e = 0;
    while (*v == ' ' || *v == '\t') v++;
    for (char* e = v + strlen(v); e > v && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r'); ) *--e = 0;
    if (*k && !settingSet(k, v) && serialDisplay) Serial.printf("settings.txt: \"%s=%s\" not understood, default kept\n", k, v);
  }
  f.close();
}

// the whole file, as the deck page saves it
String settingsText() {
  String t = "# SeaLabMOS settings: key=value, one a line. A line left out keeps the firmware's default.\n";
  char b[64];
  t += "name="; t += S.name; t += "\n";
  t += "mode="; t += MODE_NAMES[S.mode]; t += "\n";
  snprintf(b, sizeof(b), "short_min=%u\nlong_min=%u\nbpr_min=%u\nbpr_hz=%u\n", S.shortMin, S.longMin, S.bprMin, S.bprHz); t += b;
  for (auto& k : boolKeys) { t += k.k; t += *k.v ? "=1\n" : "=0\n"; }
  snprintf(b, sizeof(b), "ec_gain=%.5f\nlat=%.4f\n", S.ecGain, S.lat); t += b;
  snprintf(b, sizeof(b), "therm_r=%.1f\n", S.thermR); t += b;
  snprintf(b, sizeof(b), "tz=%d\nwifi_min=%u\n", S.tz, S.wifiMin); t += b;
  return t;
}
bool settingsSave() {
  File f = SD.open(SETTINGS_FILE, FILE_WRITE);
  if (!f) return false;
  String t = settingsText();
  bool ok = f.print(t) == t.length();
  f.close();
  return ok;
}
void settingsPrint() { Serial.print(settingsText()); }
