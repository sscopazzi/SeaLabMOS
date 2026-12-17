# SeaLabMOS™

Open-source oceanographic instruments built from off-the-shelf parts: CTDs, temperature loggers, bottom pressure
recorders and surface floats. This work was presented at MTS Great Lakes in 2025. If curious check out
[my website's page](https://www.sophiescopazzi.com/projects/sealabmos) for some pictures and links to PDFs of papers.

**This repository is the standalone SeaLabMOS**: an instrument that logs on its own, to its own microSD card, and is
read on deck. It holds the firmware, the hardware design, the manuals, the course materials and the papers.

**The wired SeaLabMOS CTD**, which sends live data up its cable to a ship's Vessel Measurement Recorder (VMR), is part
of the VMR and lives in the VMR's repository,
[github.com/sscopazzi/Vessel_Measurement_Recorder](https://github.com/sscopazzi/Vessel_Measurement_Recorder)
(its `SeaLabMOS_WTB/` and `SeaLabMOS_IWB/` folders). Both run on the same ESP32-S2 Feather, sensors and salinity code.

## What's here

| Folder or file | What it is |
| --- | --- |
| `SeaLabMOS/` | The firmware (version 3, ESP32-S2): one image for every system type, set up by `settings.txt` on the card |
| `single_sensor_programs/` | Small sketches that test one sensor or part at a time, on the same hardware |
| `CAD_Files/` | SolidWorks parts and their STL exports: the trays, handle, epoxy ring and other printed parts |
| `Wire_Diagram/` | The KiCad wiring diagram and its PDF |
| `SeaLabMOS_Build_Manual.pdf`, `SeaLabMOS Operating Instructions.pdf`, `SeaLabMOS LED Color Blink Meanings and Troubleshooting Guide.pdf`, `SeaLabMOS_Data_Pipeline.pdf`, `Flying with SeaLabMOS Systems.pdf` | The manuals |
| `Course_Materials/` | The one-week and two-week intensive and fifteen-week course plans, and the soldering kit list |
| `Publications/` | Papers, their figures, data and analysis notebooks |
| `archive/` | Earlier versions, kept as they were: see [Earlier versions](#earlier-versions) |

The ESP32-S2 Feather has the same form factor as the RP2040 Adalogger it replaces, so the CAD parts, the LED meanings
and most of the operating instructions carry over. The manuals and wire diagram at the top level are being updated for
the ESP32-S2; until a document says otherwise it still shows the RP2040 build, whose own copies are kept unchanged in
`archive/v2_RP2040/`. The course materials are not tied to one version of the hardware.

## Current Supported System Types

1. **Traditional CTD**: Salinity, temperature, depth sensors with three variants: 1.5in and 2.0in PVC (~140m) or 2.0in steel pipe (~350m)
2. **Temperature logger**: Temperature only monitoring for a ~few days to ~two weeks, based on system configuration
3. **Bottom Pressure Recorder**: Pressure only for tide measuring, research ongoing for three used in conjunction for wave height and direction
4. **Surface Float**: All sensors optional. Salinity, water temperature, GNSS/location, LED beacon, atmospheric pressure/temperature, light, etc.

<img width="1472" height="903" alt="image" src="https://github.com/user-attachments/assets/9366ae90-1f33-4975-b4c2-4837cd8655a7" />

### Base Datalogger Hardware

| **Name** | **Adafruit Part** # | **What it does** | **Accuracy** | **Cost** |
|------|------------------|---------------|----------|------|
| [Adafruit ESP32-S2 Feather, 4 MB Flash + 2 MB PSRAM, STEMMA QT](https://www.adafruit.com/product/5000) | 5000 | Datalogger, Wi-Fi deck page, battery fuel gauge (MAX17048) | — | \$18 |
| [Adalogger FeatherWing, RTC + SD](https://www.adafruit.com/product/2922) | 2922 | microSD card and real time clock (PCF8523) | can drift ~2 s a day: the GPS or the deck page sets it | \$9 |
| [SD/MicroSD Memory Card (512 MB)](https://www.adafruit.com/product/5252) | 5252 | Data storage | — | \$5 |
| [CR1220 12mm Diameter 3 V Lithium Coin Cell Battery](https://www.adafruit.com/product/380) | 380 | Battery for RTC | — | \$1 |
| [Lithium Ion Battery Pack 3.7 V 2.2 Ah (or 2.5–10 Ah)](https://www.adafruit.com/product/1781) | 1781 (2.2 Ah) | Battery | — | \$10 |
|      |      |      |      |      |
| **Display**     |      |      |      |      |
| [Adafruit FeatherWing 128×64 OLED Display (optional)](https://www.adafruit.com/product/4650) | 4650 | Screen, buttons | — | \$15 |
|      |      |      |      |      |
| **Location**      |      |      |      |      |
| [Mini GPS (PA1010D)](https://www.adafruit.com/product/4415) | 4415 | GPS/GNSS, Time | Testing 10 Hz | \$30 |
| [Ultimate GPS Breakout (PA1616D)](https://www.adafruit.com/product/5440) | 5440 | GPS/GNSS, Time | Testing, 10 Hz | \$30 |
| [External Active GPS Antenna](https://www.adafruit.com/product/960) | 960 | For Ultimate | Testing | \$21.5 |
| [High-strength 'rare earth' magnet](https://www.adafruit.com/product/9) | 9 | Hold antenna | — | \$2.5 |
|      |      |      |      |      |
| **Sensor Cables**      |      |      |      |      |
| [STEMMA QT / Qwiic JST SH 4-pin Cable](https://www.adafruit.com/product/5385) | 5385 | Sensor connection | — | \$1–1.5 |
| [STEMMA QT / Qwiic 5 Port Hub](https://www.adafruit.com/product/5625) | 5625 | Sensor connection | — | \$2.5 |

### Sensors

| **Type** | Part # | Variable | Depth Rating (m) | Response Time | Accuracy | Cost |
|---|---|---|---|---|---|---|
| [Atlas Scientific Mini Conductivity K 1.0 Kit](https://atlas-scientific.com/kits/mini-conductivity-k-1-0-kit/) | — | Conductivity | 353 | 90% in 1 s | 99% in 1 s | \$200 |
| [Waterproof 1-Wire DS18B20](https://www.adafruit.com/product/381) | 381 | Temperature | Not specified | 60% in 12 s, 90% in 31 s | ±0.5 °C | \$15 |
| [DS18B20 Extender](https://www.adafruit.com/product/5971) | 5971 | DS18B20 accessory board | — | — | — | \$— |
| [10K Precision Epoxy Thermistor](https://www.adafruit.com/product/372) | 372 | Temperature | Not specified | 60% in 3 s, 90% in 7 s | ±0.1 – 0.5 °C | \$4 |
| [Platinum RTD Sensor – PT100](https://www.adafruit.com/product/3290) | 3290 | Temperature | Not specified | — | — | \$— |
| [PT100 RTD Amplifier – MAX31865](https://www.adafruit.com/product/3328) | 3328 | Amplifier for PT100 | — | — | — | \$— |
| [Atlas Scientific K 1.0 Kit](https://atlas-scientific.com/kits/mini-conductivity-k-1-0-kit/) | — | Conductivity | 353 | 90% in 1 s | 90% in 1 s | \$200 |
| [Blue Robotics Celsius Fast-Response (TSYS01)](https://bluerobotics.com/store/sensors-cameras/sensors/celsius-sensor-r1/) | — | Temperature | 975 | 3 s (90% in 2 s, measured) | ±0.1 °C | \$70 |
| [Blue Robotics Bar02 / Bar30 / Bar100 (pressure options)](https://bluerobotics.com/product-category/sensors-cameras/sensors/) | — | Pressure | 10m, 300, 1,000m | — | — | \$80, \$90, \$380 |

> *Note:* Response time and accuracy are from manufacturer specs and initial testing. For reduced costs, static deployments may not need a pressure sensor.
> Depth rating for temperature sensors not from Blue Robotics are not specified by manufacturers and depends on sealant/epoxy.

## The firmware (`SeaLabMOS/`)

One image runs every system type. Build it in the Arduino IDE with the esp32 boards package (3.3.x), board
**Adafruit Feather ESP32-S2**, Partition Scheme **Minimal SPIFFS**, and the libraries listed at the top of
`SeaLabMOS.ino`. Released images (`SeaLabMOS_vX.Y.Z.slmos`) are attached to this repository's GitHub releases.

### Modes

| Mode (`mode=`) | deviceMode in the CSV | What it does | NeoPixel at power-up |
| --- | --- | --- | --- |
| `profile` | 0 | Logs as fast as the sensors allow; a new file each power-up | green |
| `short_interval` | 1 | One row every `short_min` minutes (1), on the minute, asleep in between; a file a day | orange |
| `long_interval` | 2 | One row every `long_min` minutes (10), asleep in between; a file a day | yellow |
| `charge` | 3 | No logging: the NeoPixel shows the battery | purple |
| `bpr` | 4 | Bottom pressure recorder: `bpr_hz` rows a second (5) for the first `bpr_min` minutes (20) of each hour, asleep the rest | cyan |
| `pressure` | 5 | Pressure only, as fast as it can; a new file each power-up | white |
| `float` | 6 | GPS surface float: the GPS at 10 Hz with its own time; the file opens once the GPS has the date | fast green, then two red pips every 3 s |

After the mode colour, the timed, bpr and pressure modes show the battery colour for 7 s (green 4.0 V and up, cyan
3.6–4.0, yellow 3.5–3.6, purple 3.35–3.5, red 3.2–3.35, flashing red under 3.2).

### Settings

The defaults are in the CONFIG block at the top of `SeaLabMOS.ino`. A `settings.txt` at the root of the microSD card
overrides them, one `key=value` a line, so one image fits every unit without recompiling. The deck page writes the
whole file; a hand-written one only needs the lines that differ:

```
name=MIS_1
mode=long_interval
long_min=10
salinity=1
tsys01=1
bar30=1
ec_gain=1.0123
```

Keys: `name`, `mode`, `short_min`, `long_min`, `bpr_min`, `bpr_hz`, the sensors fitted (`salinity`, `tsys01`, `bar02`,
`bar30`, `bar100`, `dallas`, `therm`, `pt100`, `light`, `gps`, `beacon`, `display`, each 1 or 0), `ec_gain`, `lat`,
`therm_r`, `tz`, `wifi_min` and `wifi_always`.

### The deck page

The Feather makes its own Wi-Fi, **SeaLabMOS-*name*** (password `sealabmos`); open `http://192.168.4.1`. It is on for
`wifi_min` minutes (10) after power-up or a press of the Feather's BOOT button, and stays on while a phone is joined.
With "Keep Wi-Fi on all the time" ticked, it never goes off, so the data can be looked at as soon as the instrument is
back on deck (Wi-Fi doesn't reach through water, and it costs battery: the Feather then never sleeps). The page shows
the live readings, plots any file on the card (against time, as a profile against depth, or as a GPS track), downloads
and deletes files, changes the settings, sets the clock from the phone, takes a new tare in air and installs firmware.

### The data files

The columns, their names and their order are those of the RP2040 version, so the Data Pipeline reads both. The new
columns are at the end: `pSea_dbar` (pressure less the tare), `salPSS78` (practical salinity worked out on board from
the EZO-EC's conductivity × `ec_gain`, the temperature and the pressure), `rhoInSitu_kgm3` (TEOS-10 in-situ density),
`depthTEOS_m` (TEOS-10 depth at `lat`, or the GPS's latitude), `tare_mbar` (the pressure in air, taken for 10 s after
power-up) and `uptime_ms`. A value not read for a row is left blank: in `profile` mode the EZO-EC gives a
reading about once a second, and only that row carries it. `sal` is the EZO-EC's own salinity, which assumes 25 °C.
The float file keeps its RP2040 columns, with `gpsMs` (the GPS fix's milliseconds) added at the end.

### Pins

| Part | Pin |
| --- | --- |
| microSD (Adalogger FeatherWing) | SPI, CS 10 |
| RTC (Adalogger FeatherWing), TSYS01, Bar02/Bar30, Bar100, AS7262, OLED, fuel gauge | I2C (STEMMA QT, power switched by the firmware) |
| EZO-EC | its TX to RX, its RX to TX (Serial1); power enable A0 |
| EZO-EC, when the GPS FeatherWing has RX and TX | its TX to A2, its RX to A3 |
| GPS FeatherWing | RX, TX |
| DS18B20 | 12 (4.7 k to 3V) |
| Thermistor | A5 (3V → series resistor → A5 → thermistor → GND) |
| MAX31865 (PT100) | SPI, CS A1 |
| Beacon switch | 11 |
| OLED FeatherWing buttons | 9, 6, 5 |

## Earlier versions

`archive/` keeps the earlier versions as they were released. Don't change them: each is a record of that version.

- `archive/v1_SeaLabCTD/`: the first version, SeaLabCTD (2020–2024), with its manual, code, wiring, test data and
  printed parts. Released under CC0 1.0.
- `archive/v2_RP2040/`: the RP2040 version (2025–2026), on the Adafruit Feather RP2040 Adalogger with the DS3231 RTC
  FeatherWing: its firmware (`SeaLabMOS_master_program/`, with its compiled image), single-sensor sketches, manuals,
  wire diagram, CAD and `RELEASING.md`, under the licences they were released with.

## Credits and licences

Designed by Sophie Scopazzi, Aspect Wave LLC.

- Firmware (`SeaLabMOS/`): GPL-3.0-or-later, with an additional permission for the TEOS-10 GSW code it uses
  (`LICENSES/LicenseRef-GSW-additional-permission.txt`). `teos10.c` and `gsw_internal_const.h` are GSW-C, under the
  GSW licence.
- Hardware design (`CAD_Files/`, `Wire_Diagram/`): CERN-OHL-S-2.0
- Single-sensor test sketches and the analysis notebooks: MIT
- Documentation, manuals, course materials, papers and data: CC BY-SA 4.0
- `archive/v2_RP2040/`: as above for each kind of file (its firmware GPL-3.0-or-later)
- `archive/v1_SeaLabCTD/`: CC0 1.0

Each file's licence is in its SPDX header or in `REUSE.toml`. The full texts are in `LICENSES/`, with an overview in
`LICENSE`. Third-party code and documents, including the libraries in the compiled firmware: `THIRD_PARTY_NOTICES.md`.

"SeaLabMOS", "Aspect Wave" and the logo are trademarks of Aspect Wave LLC: see `TRADEMARKS.md`. If you build your own
instrument, you're welcome to say it's based on the SeaLabMOS design. If you distribute one, give it your own name.

Firmware releases, and the library sources each one carries: `RELEASING.md`. Version history: `SeaLabMOS/CHANGELOG.md`.
Contributions: `CONTRIBUTING.md`.
