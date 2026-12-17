// SPDX-FileCopyrightText: 2025-2026 Aspect Wave LLC
// SPDX-License-Identifier: MIT
// Atlas Scientific EZO-EC (UART) test, wired as in the SeaLabMOS firmware: Serial1 on the RX and TX pins, power enable A0.
//   PC_PASSTHROUGH  type Atlas commands in the Serial Monitor (Enter sends them) and see the raw replies
//   AUTO_SAMPLE     powers the EZO-EC, then prints each reading (EC, TDS, S, SG as enabled) as it streams in
// Useful commands: i (device info), R (one reading), O,? (outputs on), K,? (cell constant), Cal,dry, Cal,low,n, Cal,high,n
// Board: Adafruit Feather ESP32-S2

#define SALINITY_ENABLE_PIN A0     // EZO-EC power enable
#define SALINITY_BAUD       9600   // EZO-EC default
#define EZO_BOOT_MS         2000   // power-up before its first command (1200 ms is not enough)

#define PC_PASSTHROUGH 1
#define AUTO_SAMPLE    0
#define TEST_MODE      PC_PASSTHROUGH   // <-- AUTO_SAMPLE to watch the readings

String ezoLine, pcLine;

// "ec,tds,sal,grav" when all four outputs are on (O,?); fields that are off are left out by the EZO
void printParsed(const String& s) {
  char b[64]; s.toCharArray(b, sizeof(b));
  const char* names[] = {"f1", "f2", "f3", "f4"};
  int n = 0;
  Serial.print(" PARSED:");
  for (char* t = strtok(b, ","); t && n < 4; t = strtok(nullptr, ","), n++) Serial.printf(" %s=%s", names[n], t);
  Serial.println("   (fields in the order EC, TDS, S, SG of those enabled)");
}

void setup() {
  Serial.begin(115200); delay(3000);
  Serial.println("=== SeaLabMOS EZO-EC test ===");
  Serial1.begin(SALINITY_BAUD);
  pinMode(SALINITY_ENABLE_PIN, OUTPUT);
  Serial.println("Powering on the EZO-EC...");
  digitalWrite(SALINITY_ENABLE_PIN, HIGH);
  delay(EZO_BOOT_MS);
  Serial1.print("L,1\r");   // its LED on: it is alive
  delay(100);
#if TEST_MODE == AUTO_SAMPLE
  Serial1.print("C,2\r");   // a reading every 2 s
  Serial.println("Continuous, a reading every 2 s:");
  Serial.println("time_ms,reading");
#else
  Serial.println("Type Atlas commands (i, R, O,?, Cal,dry ...) and press Enter.");
#endif
}

void loop() {
#if TEST_MODE == PC_PASSTHROUGH
  if (Serial.available()) { pcLine = Serial.readStringUntil('\n'); pcLine.trim(); Serial1.print(pcLine); Serial1.print('\r'); }
#endif
  if (Serial1.available()) {
    ezoLine = Serial1.readStringUntil('\r');
    if (!ezoLine.length()) return;
#if TEST_MODE == AUTO_SAMPLE
    if (isdigit(ezoLine[0])) { Serial.print(millis()); Serial.print(','); Serial.println(ezoLine); }
    else { Serial.print("[EZO] "); Serial.println(ezoLine); }
#else
    Serial.print("RAW: "); Serial.println(ezoLine);
    if (isdigit(ezoLine[0])) printParsed(ezoLine);
#endif
  }
}
