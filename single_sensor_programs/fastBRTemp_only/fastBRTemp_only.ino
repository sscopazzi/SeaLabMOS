// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: MIT
// Blue Robotics Celsius fast-response temperature (TSYS01, I2C 0x77), twice a second.
// Board: Adafruit Feather ESP32-S2. Library: BlueRobotics TSYS01

#include <Wire.h>
#include "TSYS01.h"

TSYS01 fastBRTempSensor;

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
  Wire.begin(); Wire.setClock(100000);
  while (!fastBRTempSensor.init()) {
    Serial.println("TSYS01 not found: is it plugged into the STEMMA QT / Qwiic port?");
    delay(2000);
  }
  Serial.println("TSYS01 found");
}

void loop() {
  fastBRTempSensor.read();
  Serial.printf("Temperature: %.3f C\n", fastBRTempSensor.temperature());
  delay(500);
}
