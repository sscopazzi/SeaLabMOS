// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: MIT
// Shows each battery colour the SeaLabMOS firmware uses on the NeoPixel, a second each, so they can be told apart:
//   green 4.0 V and up, cyan 3.6-4.0, yellow 3.5-3.6, purple 3.35-3.5, red 3.2-3.35, flashing red under 3.2
// Board: Adafruit Feather ESP32-S2. Library: Adafruit NeoPixel

#include <Adafruit_NeoPixel.h>

Adafruit_NeoPixel pixel(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

const uint32_t colours[] = {
  pixel.Color(0, 255, 0),     // green
  pixel.Color(0, 255, 255),   // cyan
  pixel.Color(255, 255, 0),   // yellow
  pixel.Color(180, 0, 255),   // purple
  pixel.Color(255, 0, 0),     // red
};

void setup() {
#if defined(NEOPIXEL_POWER)
  pinMode(NEOPIXEL_POWER, OUTPUT); digitalWrite(NEOPIXEL_POWER, NEOPIXEL_POWER_ON);
#endif
  pixel.begin();
  pixel.setBrightness(20);   // the firmware's brightness
  pixel.show();
}

void loop() {
  for (uint32_t c : colours) { pixel.setPixelColor(0, c); pixel.show(); delay(1000); }
  for (int i = 0; i < 5; i++) {                     // flashing red
    pixel.setPixelColor(0, colours[4]); pixel.show(); delay(400);
    pixel.clear(); pixel.show(); delay(400);
  }
}
