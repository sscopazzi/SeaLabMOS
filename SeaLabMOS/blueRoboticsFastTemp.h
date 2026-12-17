// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: GPL-3.0-or-later WITH LicenseRef-GSW-additional-permission
// Blue Robotics Celsius fast-response temperature (TSYS01, I2C 0x77).
#pragma once
#include "TSYS01.h"

TSYS01 brFastTempSensor;

void brFastTempSetup() {
  tsys_ready = present(0x77) && brFastTempSensor.init();
  if (serialDisplay && !tsys_ready) Serial.println("TSYS01 not found");
}
void brFastTempSample() {
  brFastTemp = NAN;
  if (!tsys_ready || !present(0x77)) return;
  brFastTempSensor.read();
  float t = brFastTempSensor.temperature();
  brFastTemp = (t > -5 && t < 60) ? t : NAN;
}
