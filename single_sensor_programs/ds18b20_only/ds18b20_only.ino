// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: MIT
// DS18B20 / DS18S20 temperature, printed and logged to the Adalogger FeatherWing's microSD card (DALLAS.CSV).
// Sensor wiring (Plugable Terminal Sensor Adapter, pull-up jumper on, or 4.7 k from data to 3V):
//   YELLOW (data) -> 12, RED (VIN) -> 3V, BLACK -> GND
// Board: Adafruit Feather ESP32-S2 + Adalogger FeatherWing (2922, card CS 10). Library: OneWire

#include <OneWire.h>
#include <SPI.h>
#include <SD.h>

// ----------------------- settings -----------------------
bool saveToSD = true;                      // false: serial only
const uint8_t  ONE_WIRE_PIN    = 12;       // DS18B20 data
const uint8_t  SD_CS_PIN       = 10;       // Adalogger FeatherWing microSD chip select
const char     LOG_FILENAME[]  = "/DALLAS.CSV";
const uint32_t LOG_INTERVAL_MS = 1000;     // at least 750 ms (one 12-bit conversion)
// ---------------------------------------------------------

OneWire ds(ONE_WIRE_PIN);
byte addr[8];
bool found = false, sdReady = false;

void findSensor() {
  delay(500); ds.reset_search();
  for (int a = 0; a < 5 && !found; a++) {
    if (ds.search(addr) && OneWire::crc8(addr, 7) == addr[7] && (addr[0] == 0x10 || addr[0] == 0x28)) found = true;
    ds.reset_search(); delay(200);
  }
  if (!found) { Serial.println("DS18B20 not found: check the data wire and the pull-up"); return; }
  Serial.print("DS18B20 at ");
  for (int i = 0; i < 8; i++) Serial.printf("%02X%s", addr[i], i < 7 ? ":" : "\n");
}

float readTemp() {                         // deg C, or NAN
  if (!found) return NAN;
  byte d[9];
  ds.reset(); ds.select(addr); ds.write(0x44);   // convert
  delay(750);
  if (!ds.reset()) return NAN;                   // no presence pulse: unplugged
  ds.select(addr); ds.write(0xBE);               // read the scratchpad
  for (int i = 0; i < 9; i++) d[i] = ds.read();
  if (OneWire::crc8(d, 8) != d[8]) return NAN;
  int16_t raw = (d[1] << 8) | d[0];
  if (addr[0] == 0x10) { raw = raw << 3; if (d[7] == 0x10) raw = (raw & 0xFFF0) + 12 - d[6]; }   // DS18S20: 9-bit, extended
  return raw / 16.0f;
}

void setup() {
  Serial.begin(115200); delay(2000);
  findSensor();
  if (saveToSD) {
    sdReady = SD.begin(SD_CS_PIN);
    if (!sdReady) Serial.println("microSD not found: serial only");
    else {
      bool fresh = !SD.exists(LOG_FILENAME);
      File f = SD.open(LOG_FILENAME, FILE_APPEND);
      if (f) { if (fresh) f.println("millis,temp_C"); f.close(); Serial.printf("Logging to %s\n", LOG_FILENAME + 1); }
      else sdReady = false;
    }
  }
}

void loop() {
  static uint32_t next = 0;
  if ((int32_t)(millis() - next) < 0) return;
  next = millis() + LOG_INTERVAL_MS;
  float t = readTemp();
  Serial.printf("%lu ms  %s\n", (unsigned long)millis(), isnan(t) ? "no reading" : String(t, 4).c_str());
  if (sdReady) {
    File f = SD.open(LOG_FILENAME, FILE_APPEND);   // closed after every row, so a power loss keeps it
    if (f) { f.print(millis()); f.print(','); if (!isnan(t)) f.print(t, 4); f.println(); f.close(); }
  }
}
