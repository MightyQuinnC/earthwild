# Earthwild 0.1.26 — watch Wi-Fi and safe layout

The 2.06-inch watch can scan nearby Wi-Fi networks without blocking the game
UI. Scan opens a scrollable list with large network rows, security and signal
indicators. Selecting a network closes the list, hides the network-name field and focuses
password entry in a dedicated screen: a 360×376 logical-pixel keyboard
uses nearly the full safe area, beneath the password and Join controls.
The checkmark returns to Wi-Fi options; Change network reopens the picker.
Rescan, retry, open networks and manual entry for hidden SSIDs remain available.
The ESP32-S3 supports 2.4 GHz networks; captive portals are not implemented.
No credentials are logged or included in release packages.

The seven-column alphabet keyboard replaces twelve narrow keys per row.
Large Caps and Symbols keys remain along the bottom; Symbols cycles through
two pages covering printable password characters. Space is compact; Caps,
Symbols and the checkmark receive more of the control row.
Network/password inputs and Scan/Join buttons are 52 logical pixels tall;
network rows are 62 pixels tall. Main navigation buttons are 56 pixels tall.
The physical 410×502 display reserves at least 24 pixels around the logical
canvas for its rounded corners, with inverse-mapped touch retained.

Host gameplay, save/archive migration, platform/calendar, watch layout, touch,
travel and notification tests pass. A new native UI test exercises asynchronous
scan completion, network selection, password handoff, rescan/back, larger
inputs and unchanged game bytes. Partition tests and the native build pass;
UI initialization retains its 96-byte stack frame.

Save schemas and normal update behavior are unchanged. For this particular
installation the owner explicitly requested a fresh game and then cancelled
the backup. The backup read was stopped; only game_save and family_archive
were reset before application installation. Normal updates must preserve
both partitions. The earlier private factory recovery image remains outside
the repository and distributable package.

The browser demo is unchanged. This release targets the physical
Waveshare ESP32-S3-Touch-AMOLED-2.06 watch.

The final application was checksum-verified at 0x20000 and the watch restarted.
Its fresh startup reached UI ready with setupComplete=0, saves/archive/IMU/audio
healthy and offline voice ESP_OK. Physical router association and subjective
button comfort are awaiting the owner's test.
