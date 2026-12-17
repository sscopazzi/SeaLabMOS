// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// The optional OLED FeatherWing (Adafruit 4650, SH1107 128x64): live readings twice a second, off while asleep.
#pragma once
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

Adafruit_SH1107 display(64, 128, &Wire);
bool displayOk = false;
bool deckOn();
const char* deckSsid();

void displaySetup(bool wake) {
  displayOk = present(0x3C) && display.begin(0x3C, true);
  if (!displayOk) return;
  display.setRotation(1); display.setTextSize(1); display.setTextColor(SH110X_WHITE);
  display.clearDisplay(); display.setCursor(0, 0);
  if (!wake) { display.println("SeaLabMOS " FW_VERSION); display.println(S.name); display.println(MODE_NAMES[S.mode]); }
  display.display();
}
void displaySleep() {
  if (!displayOk) return;
  display.clearDisplay(); display.display();
  Wire.beginTransmission(0x3C); Wire.write((uint8_t)0x00); Wire.write((uint8_t)0xAE); Wire.endTransmission();   // power-save
}
void displayFault(const char* why) {
  static uint32_t last = 0;
  if (!displayOk || millis() - last < 1000) return;
  last = millis();
  display.clearDisplay(); display.setCursor(0, 0);
  display.println("SeaLabMOS: CAN'T LOG"); display.println(why);
  if (deckOn()) { display.println(); display.println(deckSsid()); display.println("http://192.168.4.1"); }
  display.display();
}
void displayLive() {
  static uint32_t last = 0;
  if (!displayOk || millis() - last < 500) return;
  last = millis();
  display.clearDisplay(); display.setCursor(0, 0);
  char b[24];
  if (rtcOk) { DateTime n = rtc.now(); snprintf(b, sizeof(b), "%02d:%02d:%02d %s", n.hour(), n.minute(), n.second(), MODE_NAMES[S.mode]); display.println(b); }
  else display.println(MODE_NAMES[S.mode]);
  auto line = [&](const char* k, float v, int d) { if (isnan(v)) return; char t[24]; snprintf(t, sizeof(t), "%-6s %.*f", k, d, v); display.println(t); };
  line("battV", battV, 2);
  line("depth", depthTEOS, 2);
  line("T", brFastTemp, 3);
  bool ecFresh = lastEcMs && millis() - lastEcMs < 5000;
  line("SP", ecFresh ? lastSP : NAN, 3);
  line("rho", ecFresh ? lastRho : NAN, 2);
  line("dallas", dallasTemp, 2);
  line("therm", thermTemp, 2);
  line("PT100", pt100Temp, 2);
  if (S.gps) { snprintf(b, sizeof(b), "GPS %s %u sats", gpsFix ? "fix" : "no fix", gpsSats); display.println(b); }
  if (deckOn()) display.println(deckSsid());
  display.display();
}
