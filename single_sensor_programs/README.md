# Single-sensor programs (ESP32-S2)

Small sketches that test one part of a SeaLabMOS at a time, on the same hardware as the firmware in `SeaLabMOS/`:
an Adafruit ESP32-S2 Feather (5000) with the Adalogger FeatherWing (2922: microSD and PCF8523 RTC), and the same pins.
Use them to check a sensor before it goes into a build, or to find which part of a build is not answering.

| Sketch | What it tests | Pins and parts |
|---|---|---|
| `vBatt_only` | The Feather's battery fuel gauge: voltage and % | MAX17048 (or LC709203F on early boards), I2C |
| `LED_charge_colors_only` | The NeoPixel's battery colours, in turn | NeoPixel |
| `fastBRTemp_only` | Blue Robotics Celsius fast-response temperature (TSYS01) | I2C 0x77 (STEMMA QT) |
| `bar02_only`, `bar30_only`, `bar100_only` | Blue Robotics pressure sensors | I2C 0x76 (Bar02, Bar30), 0x40 (Bar100) |
| `thermistor_only` | Adafruit 10 k NTC thermistor (372) | A5, 10 k series resistor to 3V |
| `ds18b20_only` | DS18B20 1-Wire temperature, logged to the microSD card | data on 12 (4.7 k to 3V), card CS 10 |
| `atlasScientific` | Atlas Scientific EZO-EC: type its commands, or read it every 2 s | Serial1 (RX, TX), power enable A0 |
| `AS7343` | Adafruit AS7343 14-channel spectral sensor, to the Serial Monitor or Plotter | I2C 0x39 |
| `tempLogger_BR` | The TSYS01 and the RTC together: a reading every few minutes, asleep in between | I2C, PCF8523 |
| `timer_battV_only` | Battery life: the battery voltage logged, awake or waking on a timer | fuel gauge, PCF8523, microSD |

Board: Adafruit Feather ESP32-S2 (arduino-esp32 3.3.x). The STEMMA QT connector's power is switched on pin `PIN_I2C_POWER`;
each sketch turns it on first.
