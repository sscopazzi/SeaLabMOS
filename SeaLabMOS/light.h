// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// Adafruit AS7262 6-channel visible light (I2C 0x49).
#pragma once
#include "Adafruit_AS726x.h"

Adafruit_AS726x ams;

void lightSetup() {
  light_ready = ams.begin(&Wire);
  if (light_ready) { ams.setGain(GAIN_64X); ams.setIntegrationTime(50); }
}
void sampleLight() {
  lt450 = lt500 = lt550 = lt570 = lt600 = lt650 = NAN;
  if (!light_ready) return;
  ams.startMeasurement();
  uint32_t t0 = millis(); while (!ams.dataReady() && millis() - t0 < 500) delay(5);
  if (!ams.dataReady()) return;
  uint16_t v[AS726x_NUM_CHANNELS]; ams.readRawValues(v);
  lt450 = v[AS726x_VIOLET]; lt500 = v[AS726x_BLUE]; lt550 = v[AS726x_GREEN]; lt570 = v[AS726x_YELLOW]; lt600 = v[AS726x_ORANGE]; lt650 = v[AS726x_RED];
}
