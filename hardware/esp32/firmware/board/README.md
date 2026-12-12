# Earthwild · Waveshare 1.8 board adapter

`hw_board.h` is the hardware boundary. The application owns game mutations,
durable saves, audio sessions, and the decision to shut down. Hardware input
arrives through a 24-entry queue; overflow produces `HW_BOARD_INPUT_CANCEL`.
The application should cancel any held voice session on that event.

The pinned Waveshare BSP starts LVGL 9 and touch. Call `hw_board_gui_lock()` /
`hw_board_gui_unlock()` around LVGL calls outside its worker. Game mutations
share that recursive display lock; durable game-save I/O runs after releasing it.
Both official display revisions use the BSP's touch-address detection and
panel offset handling. `build.sh v1` / `v2` additionally reject a board whose
detected revision differs from that selected expectation. The automatic build
accepts either. No physical panel test has been performed.

`hw_board_set_screen_awake(false)` sets AMOLED brightness to zero and disables
touch input. It leaves the MCU, input task, and accelerometer running so the
application can continue processing steps. This is screen darkness, not ESP32
light/deep sleep. PWR short and long events come from the AXP2101 key-status
registers; no guessed power-button GPIO or press duration is used. BOOT uses
the published GPIO0 input, with 40 ms debounce. Startup download behavior is
still controlled by the ESP32 boot ROM. Save successfully before calling
`hw_board_power_off()`; hardware long-hold behavior is retained as an emergency
power path and can still cut power independently of firmware.

The PMU adapter uses checked I²C operations. It preserves charger current,
charging voltage, temperature monitoring, regulator rails, and existing key
timing. It enables only short/long key IRQ bits and acknowledges observed key
flags. Battery values come from actual PMU status; unavailable values are
reported as unavailable. No battery life or charging-current claim follows
from a successful compilation.

Acceleration is sampled from the onboard QMI8658 through the vendor component.
The accelerometer runs at 62.5 Hz with ±4 g range; the gyroscope is disabled.
The application should poll approximately every 20 ms. Values are m/s² plus a
monotonic timestamp and sensor counter. A read failure or processing gap over
100 ms marks a discontinuity for the detector. There is no autonomous hardware
step counter, FIFO-history import, or deep-sleep counting implemented here.
Accuracy and power must be measured with real walks and ordinary handling.

RTC setup is explicit. Unknown clocks, oscillator-stop, stopped clocks, and
12-hour mode are reported invalid. This adapter stores years relative to 2000
and a marker in the RTC's one-byte RAM after a verified explicit time write.
It does not silently trust the vendor library's 1970 year encoding, which
does not align with the chip's leap-year rule. RTC initialization does not
rewrite the crystal configuration or apply a guessed calibration. The first
setup requires a valid network/manual time source supplied by the application.

Sources used for this adapter:

- [Waveshare board documentation and revision notes](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8)
- [Published board schematic](https://files.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.8/ESP32-S3-Touch-AMOLED-1.8.pdf)
- [Waveshare BSP 2.0.3](https://components.espressif.com/components/waveshare/esp32_s3_touch_amoled_1_8/versions/2.0.3/readme)
- [Official BSP/source components](https://github.com/waveshareteam/Waveshare-ESP32-components)
- [Official board examples](https://github.com/waveshareteam/ESP32-S3-Touch-AMOLED-1.8), reviewed at commit `01fd3200370a4417b257e8a4c185a04ef931342a`
- [AXP2101 datasheet](https://files.waveshare.com/wiki/common/X-power-AXP2101_SWcharge_V1.0.pdf) and the official example's XPowers register definitions
- [NXP PCF85063A datasheet](https://www.nxp.com/docs/en/data-sheet/PCF85063A.pdf), especially calendar access, oscillator stop, and leap-year behavior

Compilation verifies API compatibility, not delivered-board operation. First
hardware checks must include version label, screen/touch coordinates, PWR and
BOOT, battery status, RTC power loss, real steps with the screen dark, save
recovery, audio, and measured current. No hardware was flashed by this task.
