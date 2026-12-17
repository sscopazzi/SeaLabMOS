// SPDX-FileCopyrightText: 2015 Blue Robotics Inc.
// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: MIT

/* Blue Robotics MS5837 Library Example
-----------------------------------------------------

Title: Blue Robotics MS5837 Library Example

Description: This example demonstrates the MS5837 Library with a connected
sensor. The example reads the sensor and prints the resulting values
to the serial terminal.

Changed for the SeaLabMOS on the Adafruit ESP32-S2 Feather: the STEMMA QT power switched on, printf output.

-------------------------------
The MIT License (MIT)

Copyright (c) 2015 Blue Robotics Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
-------------------------------*/

#include <Wire.h>
#include "MS5837.h"

MS5837 sensor;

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
  while (!sensor.init()) {
    Serial.println("Init failed! Are SDA/SCL connected correctly? Blue Robotics Bar02: white = SDA, green = SCL");
    delay(5000);
  }
  sensor.setModel(MS5837::MS5837_02BA);   // .init() picks the model; this makes sure
  sensor.setFluidDensity(1029);            // kg/m^3 (997 for fresh water, 1029 for seawater)
}

void loop() {
  sensor.read();
  Serial.printf("%.2f mbar | %.2f C | %.3f m\n", sensor.pressure(), sensor.temperature(), sensor.depth());
  delay(1000);
}
