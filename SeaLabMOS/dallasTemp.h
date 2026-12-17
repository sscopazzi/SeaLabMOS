// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// DS18B20 1-Wire temperature, data on DALLAS_PIN with 4.7 k to 3V.
#pragma once
#include <OneWire.h>

OneWire ds(DALLAS_PIN);
byte dallasAddr[8];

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
