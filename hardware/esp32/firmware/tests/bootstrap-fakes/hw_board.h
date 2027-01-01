#pragma once
#include <cstdint>
#define ESP_OK 0
using esp_err_t=int;
enum hw_board_event_type_t{HW_BOARD_BOOT_PRESS,HW_BOARD_BOOT_RELEASE,HW_BOARD_PWR_SHORT,HW_BOARD_PWR_LONG,HW_BOARD_TOUCH_WAKE,HW_BOARD_INPUT_CANCEL,HW_BOARD_A_TAP,HW_BOARD_A_DOWN};
struct hw_board_event_t{hw_board_event_type_t type;std::int64_t monotonic_us;};
struct hw_board_battery_t{bool usb_present=true;};
bool hw_board_gui_lock(unsigned);void hw_board_gui_unlock();int hw_board_battery(hw_board_battery_t*);bool hw_board_poll_event(hw_board_event_t*,unsigned);int hw_board_set_screen_awake(bool);int hw_board_set_screen_dimmed(bool);int hw_board_power_off();

bool hw_board_overnight_maintenance_boot();
