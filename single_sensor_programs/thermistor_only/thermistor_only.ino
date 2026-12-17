// SPDX-FileCopyrightText: 2011 Limor Fried/ladyada for Adafruit Industries
// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
//
// SPDX-License-Identifier: MIT

// Thermistor Example #3 from the Adafruit Learning System guide on Thermistors
// https://learn.adafruit.com/thermistor/overview by Limor Fried, Adafruit Industries
// MIT License - please keep attribution and consider buying parts from Adafruit
//
// Changed for the SeaLabMOS on the Adafruit ESP32-S2 Feather: A5 (an ADC1 pin, so it reads with Wi-Fi on), read in
// calibrated millivolts. Wiring as in the firmware: 3V -> series resistor -> A5 -> thermistor -> GND.

#define THERMISTORPIN      A5       // GPIO8
#define THERMISTORNOMINAL  10000    // resistance at 25 degrees C
#define TEMPERATURENOMINAL 25       // temperature for the nominal resistance (almost always 25 C)
#define NUMSAMPLES         20       // readings averaged: more is smoother but slower
#define BCOEFFICIENT       3950     // the thermistor's beta coefficient (usually 3000-4000)
#define SERIESRESISTOR     10000    // the series resistor, ohm: measure yours and put its value here
#define VCC_MV             3300.0   // the 3V rail, mV

void setup() {
  Serial.begin(115200); delay(2000);
  analogSetPinAttenuation(THERMISTORPIN, ADC_11db);
}

void loop() {
  float mv = 0;
  for (int i = 0; i < NUMSAMPLES; i++) { mv += analogReadMilliVolts(THERMISTORPIN); delay(10); }
  mv /= NUMSAMPLES;
  if (mv <= 1 || mv >= VCC_MV - 1) { Serial.println("Out of range: check the thermistor and the series resistor"); delay(500); return; }

  float r = SERIESRESISTOR * mv / (VCC_MV - mv);  // the thermistor's resistance
  float steinhart = r / THERMISTORNOMINAL;        // (R/Ro)
  steinhart = log(steinhart);                     // ln(R/Ro)
  steinhart /= BCOEFFICIENT;                      // 1/B * ln(R/Ro)
  steinhart += 1.0 / (TEMPERATURENOMINAL + 273.15); // + (1/To)
  steinhart = 1.0 / steinhart;                    // invert
  steinhart -= 273.15;                            // kelvin to C

  Serial.printf("%.1f mV, %.0f ohm, %.2f C\n", mv, r, steinhart);
  delay(500);
}
