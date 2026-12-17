// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: MIT
// Blue Robotics Bar30 (MS5837-30BA, I2C 0x76): pressure, temperature and depth once a second.
// Board: Adafruit Feather ESP32-S2. Library: BlueRobotics MS5837

#include <Wire.h>
#include "MS5837.h"

MS5837 bar30;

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
  Serial.println("Looking for the Bar30...");
  for (int left = 42; !bar30.init(); left--) {
    Serial.printf("Not found (Bar30: white = SDA, green = SCL). Trying again, %d tries left\n", left);
    if (left <= 0) { Serial.println("Bar30 not found. Stopped."); while (true) delay(1000); }
    delay(1000);
  }
  bar30.setModel(MS5837::MS5837_30BA);
  bar30.setFluidDensity(1029);   // seawater (997 for fresh water)
  Serial.println("Bar30 found");
}

void loop() {
  bar30.read();
  Serial.printf("Pressure %.2f mbar | Temperature %.2f C | Depth %.3f m\n", bar30.pressure(), bar30.temperature(), bar30.depth());
  delay(1000);
}
