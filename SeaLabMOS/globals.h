// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// The values every part shares (the RP2040 version's names), the clock and the NeoPixel. A value not read this row
// is NAN: a blank in the file.
#pragma once
#include <RTClib.h>
#include <Adafruit_NeoPixel.h>

RTC_PCF8523 rtc;              // the Adalogger FeatherWing's clock
Adafruit_NeoPixel pixel(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);
float battV = NAN;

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

bool present(uint8_t a) { Wire.beginTransmission(a); return Wire.endTransmission() == 0; }
bool anyPressure() { return S.bar02 || S.bar30 || S.bar100; }
static int cmpF(const void* a, const void* b) { float x = *(const float*)a, y = *(const float*)b; return x < y ? -1 : x > y; }
