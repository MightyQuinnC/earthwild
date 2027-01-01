#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    HW_BOARD_BOOT_PRESS,
    HW_BOARD_BOOT_RELEASE,
    HW_BOARD_PWR_SHORT,
    HW_BOARD_PWR_LONG,
    HW_BOARD_TOUCH_WAKE,
    HW_BOARD_INPUT_CANCEL,
    HW_BOARD_A_TAP,
    HW_BOARD_A_DOWN
} hw_board_event_type_t;
typedef struct { hw_board_event_type_t type; int64_t monotonic_us; } hw_board_event_t;
typedef struct {
    float ax_mps2, ay_mps2, az_mps2;
    int64_t monotonic_us;
    uint32_t sensor_timestamp;
    bool discontinuity;
} hw_accel_sample_t;
typedef struct {
    bool available, present, usb_present, charging;
    int percent; /* -1 means unavailable; no invented battery estimate. */
    uint16_t millivolts;
    bool voltage_valid;
} hw_board_battery_t;
typedef struct {
    bool display_awake, imu_available, rtc_available, pmu_available;
    int revision; /* 1=FT3168, 2=CST820-compatible address. */
    uint32_t dropped_events;
} hw_board_status_t;

/* Starts the official BSP's LVGL/touch worker and a bounded input queue.
 * Game state and persistence remain exclusively owned by the application task. */
esp_err_t hw_board_init(void);
/* Must run before normal board/UI init. Timer wakes poll only RTC/charger. */
void hw_board_overnight_boot(void);
bool hw_board_overnight_user_wake(void);
bool hw_board_overnight_maintenance_boot(void);
esp_err_t hw_board_motion_pause(bool paused);
/* Caller must have committed the sleep checkpoint and stopped radio/audio work. */
esp_err_t hw_board_overnight_sleep(unsigned seconds,bool plugged);
bool hw_board_poll_event(hw_board_event_t *event, uint32_t timeout_ms);
bool hw_board_gui_lock(uint32_t timeout_ms);
void hw_board_gui_unlock(void);
esp_err_t hw_board_set_screen_awake(bool awake);
esp_err_t hw_board_set_screen_dimmed(bool dimmed);
hw_board_status_t hw_board_status(void);
/* Live polling fallback. Buffered batch sampling keeps acquisition timing
 * across automatic MCU light sleep; the accelerometer remains powered. */
esp_err_t hw_board_read_accel(hw_accel_sample_t *sample);
unsigned hw_board_read_motion_batch(hw_accel_sample_t *samples,unsigned capacity);
bool hw_board_motion_buffered(void);
const char* hw_board_motion_state(void);
unsigned hw_board_get_brightness(void);
esp_err_t hw_board_set_brightness(unsigned percent,bool persist);
/* Invalid/unset/stopped RTC returns valid=false. Never seeds a fake calendar. */
esp_err_t hw_board_rtc_read(int64_t *unix_ms, bool *valid);
esp_err_t hw_board_rtc_set(int64_t unix_ms);
esp_err_t hw_board_battery(hw_board_battery_t *battery);
/* Application must first durably save and stop active audio/update work. */
esp_err_t hw_board_power_off(void);
/* Bounded nonblocking pulse; unsupported boards return NOT_SUPPORTED. */
esp_err_t hw_board_vibrate(unsigned duration_ms);
i2c_master_bus_handle_t hw_board_i2c_handle(void);

#ifdef __cplusplus
}
#endif
