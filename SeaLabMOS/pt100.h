// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// PT100 RTD on an Adafruit MAX31865 (3328), on the SPI pins it shares with the microSD, chip select PT100_CS_PIN.
#pragma once
#include <Adafruit_MAX31865.h>

Adafruit_MAX31865 thermo(PT100_CS_PIN, &SPI);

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
