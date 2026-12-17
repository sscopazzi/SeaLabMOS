# Releasing firmware

Firmware images are published as attachments to a GitHub release, not committed in the repository. The compiled
SeaLabMOS firmware has LGPL code built into it: the Arduino core for the ESP32 (arduino-esp32, LGPL-2.1-or-later
for its Arduino-derived files) and Adafruit NeoPixel (LGPL-3.0-or-later). The LGPL lets you hand out the compiled
image only if the source of those libraries, at the versions you built with, can be had from the same place. For
this repository, that place is the GitHub release. The firmware's own source, under the GPL, has to be there as well.

## What goes in the release

1. **Tag**: `vX.Y.Z` (semantic versioning, as `FW_VERSION` in `SeaLabMOS/SeaLabMOS.ino` and the top entry of
   `SeaLabMOS/CHANGELOG.md`), on the commit the image was built from. GitHub adds that commit's "Source code"
   archives to the release by itself: they are the firmware's complete source, with `LICENSES/` and
   `THIRD_PARTY_NOTICES.md`.
2. **The image**: `SeaLabMOS_vX.Y.Z.slmos`. Build it in the Arduino IDE with board Adafruit Feather ESP32-S2,
   Partition Scheme "Minimal SPIFFS (1.9MB APP with OTA/190KB SPIFFS)", then Sketch > Export Compiled Binary, and
   rename `build/.../SeaLabMOS.ino.bin` to `SeaLabMOS_vX.Y.Z.slmos`. The deck page installs it (System, Firmware);
   it refuses any image without the SeaLabMOS standalone tag, such as a VMR, WTB or IWB image.
3. **The Arduino core for the ESP32, at the version used**: the source archive of that tag,
   `https://github.com/espressif/arduino-esp32/archive/refs/tags/<version>.zip`, renamed
   `arduino-esp32-<version>.zip`. For 3.3.13 that is
   https://github.com/espressif/arduino-esp32/archive/refs/tags/3.3.13.zip
4. **Adafruit NeoPixel, at the version used**: the source archive of that tag,
   `https://github.com/adafruit/Adafruit_NeoPixel/archive/refs/tags/<version>.zip`, renamed
   `Adafruit_NeoPixel-<version>.zip`. For 1.15.5 that is
   https://github.com/adafruit/Adafruit_NeoPixel/archive/refs/tags/1.15.5.zip
5. **Release notes**: state the following.
   - The board package version and every library version the image was built with (the libraries are listed at
     the top of `SeaLabMOS.ino`, and with their versions in `THIRD_PARTY_NOTICES.md`).
   - That the source of the LGPL libraries is attached, and that the firmware can be rebuilt (with changed
     libraries if you like) in the Arduino IDE from the source archive.
   - How to install it: on the deck page (System, Firmware), or over USB from the Arduino IDE (hold BOOT, tap
     RESET, then Upload).

Keep the release, and its attached sources, up for as long as the image can be downloaded from it.

## Finding the versions

- **Board package**: Tools > Board > Boards Manager, "esp32 by Espressif Systems".
- **Libraries**: Library Manager, Installed. List each one that `THIRD_PARTY_NOTICES.md` names under
  "Compiled into the published firmware".
