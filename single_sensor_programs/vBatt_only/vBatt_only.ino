// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: MIT
// Battery voltage and % from the ESP32-S2 Feather's fuel gauge (MAX17048, or LC709203F on early boards), twice a second.
// Board: Adafruit Feather ESP32-S2. Libraries: Adafruit MAX1704X, Adafruit LC709203F

#include <Wire.h>
#include <Adafruit_MAX1704X.h>
#include <Adafruit_LC709203F.h>

Adafruit_MAX17048 maxGauge;
Adafruit_LC709203F lcGauge;
int gauge = 0;   // 1 MAX17048, 2 LC709203F

void i2cPowerOn() {
#if defined(PIN_I2C_POWER)
  pinMode(PIN_I2C_POWER, INPUT); delay(1);
  bool on = !digitalRead(PIN_I2C_POWER);          // the rail's on level differs between board revisions
  pinMode(PIN_I2C_POWER, OUTPUT); digitalWrite(PIN_I2C_POWER, on); delay(100);
#endif
}

void setup() {
  Serial.begin(115200); delay(2000);
  i2cPowerOn();
  Wire.begin();
  if (maxGauge.begin()) gauge = 1;
  else if (lcGauge.begin()) { gauge = 2; lcGauge.setPackSize(LC709203F_APA_2000MAH); }
  Serial.println(gauge == 1 ? "MAX17048 found" : gauge == 2 ? "LC709203F found" : "No fuel gauge found: check the board");
}

void loop() {
  if (gauge == 1) Serial.printf("vBatt = %.3f V, %.1f %%\n", maxGauge.cellVoltage(), maxGauge.cellPercent());
  else if (gauge == 2) Serial.printf("vBatt = %.3f V, %.1f %%\n", lcGauge.cellVoltage(), lcGauge.cellPercent());
  delay(500);
}
