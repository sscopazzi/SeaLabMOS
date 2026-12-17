// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// GPS: the Adafruit GPS FeatherWing / PA1616D on RX and TX (1 Hz, or 10 Hz in float mode), and the RTC set from it.
#pragma once
#include <Adafruit_GPS.h>

Adafruit_GPS GPS(&Serial1);   // the GPS FeatherWing is wired to RX and TX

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
