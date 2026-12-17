// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// Blue Robotics Bar02 and Bar30 (MS5837, I2C 0x76) and Bar100 (Keller LD, I2C 0x40): pressure, temperature, depth,
// and the in-air tare taken after power-up.
#pragma once
#include "MS5837.h"
#include "KellerLD.h"

MS5837 brSensor02, brSensor30;
KellerLD brSensor100;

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
