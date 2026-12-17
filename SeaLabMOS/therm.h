// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// Adafruit 10 k NTC thermistor (372): 3V -> series resistor -> THERMISTOR_PIN -> thermistor -> GND.
#pragma once

float getThermTemp() {
  float mv = 0; for (int i = 0; i < 20; i++) { mv += analogReadMilliVolts(THERMISTOR_PIN); delay(2); }
  mv /= 20; const float vcc = 3300.0f;
  if (mv <= 1 || mv >= vcc - 1) return NAN;
  float rt = S.thermR * mv / (vcc - mv);
  float invT = 1.0f / (25.0f + 273.15f) + logf(rt / 10000.0f) / 3950.0f;
  return 1.0f / invT - 273.15f;
}
