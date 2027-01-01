# Install EarthWild on the Waveshare 2.06-inch watch

This guide covers **EarthWild 0.1.144, microSD edition**, with Chapters One and Two, on the **Waveshare ESP32-S3-Touch-AMOLED-2.06**. EarthWild is an ESP-IDF/C++ application: there is **no main `.ino`** to open in Arduino. Its entry point is [app_main.cpp](../../hardware/esp32/firmware/main/app_main.cpp).

## New watch or existing game?

| Your watch | Installation method |
| --- | --- |
| New watch with factory firmware and no EarthWild game to keep | Use the first-install ZIP and a USB data cable, following this guide. |
| Already playing EarthWild | Use **Settings → Updates** on the watch. Keep your monsters and saves. |

**The first-install image replaces factory firmware and settings. It is not a save-preserving upgrade.** Existing players must not flash it, erase the watch, or choose Reset Game to update. Normal OTA updates do not require a computer or USB data connection.

## Hardware, battery and card

Use the exact **ESP32-S3-Touch-AMOLED-2.06** model: ESP32-S3R8, 32 MB flash, 8 MB PSRAM and a 410 × 502 display. Other Waveshare screen sizes need different firmware. [Official board specifications](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.06#features)

You also need a USB-C **data** cable, a computer with Python 3.10 or later, internet access, a 2.4 GHz Wi-Fi network and a microSD card. A charge-only cable cannot install firmware.

### Battery

Use the supplied battery or a replacement explicitly matched to this board by Waveshare or the supplier. Waveshare specifies a **3.7 V lithium battery with an MX1.25 interface**, and charging through USB-C. Check that the pack fits the case. This guide does not prescribe an unverified mAh capacity or connector pin orientation. [Official power and battery specification](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.06#features)

1. Turn the watch off and unplug USB before opening the case or connecting the battery.
2. Follow the manufacturer's assembly video for this exact model. Support the board and protect the fragile internal flex cables; do not separate the case by pulling its wires. [Waveshare battery assembly instructions and video](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.06/Instructions-For-Use#development-board-battery-assembly-guide)
3. Confirm the battery's positive/negative connections match the board and manufacturer diagram. Plug fit or wire color alone is not proof of polarity. Have the supplier confirm an uncertain replacement before connecting it.
4. Seat the plug gently by its plastic housing. Close the case without trapping leads or compressing the cell.
5. Charge through the watch's USB-C port. EarthWild shows a charging symbol while charging and battery percentage when unplugged. Charge before a long walk or outing.

### microSD

**A 16 GB or 32 GB FAT32 microSD card is the recommended EarthWild setup.** This is a project recommendation, not a claim about the board's maximum card capacity. Waveshare documents the onboard TF/microSD slot. [Official peripheral reference](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.06#peripheral-quick-reference)

Insert the card while the watch is off. **If it is already FAT32, leave it formatted as it is.** Existing EarthWild cards and cached artwork can be reused. Do not format a working card as part of an update.

For a new card with another filesystem, save anything you need from it, then format **that card only** as FAT32 on your computer. Formatting deletes its contents; EarthWild never formats cards automatically.

A blank FAT32 card is sufficient. You do not need to copy source PNGs or firmware onto it: the watch downloads and verifies its artwork after Wi-Fi connects. The complete current artwork pack is about 43 MB. Keep the card inserted during play and power off before removing it. Monsters, saves, family history, settings, Wi-Fi and sound remain in internal flash.

## First install: ready-made ZIP

1. Download [EarthWild 0.1.144 SD first-install ZIP](../../releases/EarthWild-0.1.144-watch206-sd-first-install.zip?raw=true). Extract it completely and open a terminal in the extracted `EarthWild-0.1.144-watch206-sd-first-install` folder. Read its included `FLASH.md`.
2. Install [Python 3.10 or later](https://www.python.org/downloads/) if needed, then install the specified flashing tool:

   ```sh
   python3 -m pip install esptool==4.14.0
   ```

   Windows uses `py` instead of `python3`. If macOS/Linux reports an externally managed Python environment, run these commands in the extracted folder, then continue in that terminal:

   ```sh
   python3 -m venv .venv
   source .venv/bin/activate
   python -m pip install esptool==4.14.0
   ```

   Do not use `sudo pip`.

3. Verify the image without accessing any watch:

   ```sh
   python3 flash.py --check
   ```

   It must report that the image and embedded application are verified. The ZIP includes `CHECKSUMS.sha256`, `install-manifest.json`, build information and dependency notices.

4. Connect the watch directly to the computer using the USB data cable. List ports:

   ```sh
   python3 -m serial.tools.list_ports
   ```

   Typical names are `/dev/cu.usbmodem...` on macOS, `/dev/ttyACM0` on Linux and `COM5` on Windows. Use the actual port shown for your watch. Close other serial monitors.

5. If the port does not appear, power the watch off, hold **BOOT**, connect USB/power it on while BOOT is held, then release BOOT when the port appears. Waveshare documents holding BOOT during USB connection to enter download mode. [Official USB download instructions](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.06/Instructions-For-Use#-usb-download-precautions-important)

6. **New watch only:** run the installer with your actual port and the explicit new-watch confirmation:

   ```sh
   # macOS example: replace the port with yours.
   python3 flash.py --new-watch --port /dev/cu.usbmodemYOUR_PORT

   # Linux example:
   python3 flash.py --new-watch --port /dev/ttyACM0
   ```

   Windows example:

   ```powershell
   py flash.py --new-watch --port COM5
   ```

   On macOS/Linux, `bash flash.sh --new-watch --port YOUR_PORT` is equivalent. Both `--new-watch` and `--port` are required. Do not add an erase command or change offsets.

7. Keep USB connected until writing and verification finish successfully. Release both buttons and restart the watch if necessary. Waveshare recommends a power cycle after download. [Official download instructions](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-2.06/Instructions-For-Use#-usb-download-precautions-important)

The merged image is written at `0x0`: bootloader at `0x0`, partition table at `0x8000`, initial OTA metadata at `0xf000` and application at `0x20000`. The English speech model is embedded in the application. **Do not flash a separate factory speech-model image or old model partition.** The ZIP contains no player's save or Wi-Fi credentials. Its offsets and hashes were verified offline; this does not claim a physical flash test of this package.

## First boot and artwork

1. Complete EarthWild's setup. Choose your Wi-Fi network and enter its password on the watch. The large keyboard provides Caps/Symbols, and saved networks retain their passwords.
2. Keep USB power connected and the FAT32 card inserted during the initial artwork download. Some graphics may use a fallback until files are ready. Connected external power can start background artwork repair automatically.
3. To request it manually, open **Gear → Updates → Repair artwork**. Verified files are retained if a download is interrupted. If the card is not detected, turn off, reseat it and check FAT32; do not erase a working card or reset the game.
4. Confirm **0.1.144** and microSD/card information in Device information. Tap a monster, open the map, return with physical B and take a short walk to check that steps increase.

Prepare the full artwork pack before first boarding into Chapter Two. Cached artwork works offline. The [one-page controls guide](../quick-start/EarthWild-Chapter-One-Quick-Start.pdf) explains your first walk; the [full strategy guide](../strategy-guide/EarthWild-Chapter-One-Strategy-Guide.pdf) contains spoilers.

## Later updates: keep your game

Use **Gear → Updates → microSD → Check → Download**. Keep the card installed and preferably connect power. The SD track prevents selecting the older Built-in release. Compatible signed application updates retain monsters, ancestry, progress, settings and saved networks; artwork is checked and repaired separately. Plugged-in bedtime updates can install automatically when gameplay is safe.

The first-install ZIP is never the normal update method. Wired recovery of an existing game needs a procedure for that exact installation, preserving its saved-data regions.

## Advanced source-build reference

The ZIP requires no ESP-IDF setup. For developers, [scripts/bootstrap.sh](../../hardware/esp32/firmware/scripts/bootstrap.sh) pins ESP-IDF 5.5.5. The 2.06-inch SD build requires all of:

```text
HEARTHWILD_WATCH_206=ON
HEARTHWILD_SD_GRAPHICS=ON
HEARTHWILD_USB_DIAGNOSTICS=OFF
SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.watch206.defaults
```

Use a separate SDKCONFIG/build directory. `auto` selects another board, and `scripts/build.sh watch206` does not supply the SD flag. The watch defaults select its 32 MB partition map and required 32-bit bootloader flash mapping. The voice component embeds the English model in the application; no separate speech-model flash is needed. `idf.py merge-bin` produces a first-install merged image; [scripts/build_report.py](../../hardware/esp32/firmware/scripts/build_report.py) checks the built BSP, flash-mapping flags and artifact sizes.

Source builds also require the pinned board components and checked-in generated assets. Some historical dependency metadata contains machine-local paths, so these notes are not a clean-checkout build guarantee. End users should use the verified prebuilt ZIP; ordinary installed games obtain publisher-signed updates through the watch.
