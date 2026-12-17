# SeaLabMOS firmware changelog

Newest first. [Semantic Versioning](https://semver.org) (MAJOR.MINOR.PATCH). Version 1 is SeaLabCTD
(`archive/v1_SeaLabCTD/`); version 2 is the RP2040 firmware (`archive/v2_RP2040/`), which had no version numbers.

- **3.0.0** (17 Dec 2026): The firmware on the Adafruit ESP32-S2 Feather with the Adalogger FeatherWing (microSD and
  PCF8523 RTC). Named modes (profile, short_interval, long_interval, charge, bpr, pressure, float), with the deviceMode
  number in the CSV. Settings in `settings.txt` on the card over the firmware's defaults. Deep sleep between rows in
  the timed and bpr modes, on the RTC's minute. The deck page over the Feather's own Wi-Fi: live readings, plots,
  files, settings, clock, tare and firmware updates, on for a set time after power-up or BOOT, or always. Practical
  salinity (PSS-78), TEOS-10 in-situ density and depth worked out on board; the RP2040 columns kept in order, the new
  ones at the end; a value not read in a row left blank. Battery from the Feather's fuel gauge. GPS positions from the
  GPS's fixed-point degrees, and the float file's GPS milliseconds. The RTC set from the GPS when they differ by more
  than 2 s.
