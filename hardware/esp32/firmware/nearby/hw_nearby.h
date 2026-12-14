#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { uint8_t species, stage; } hw_nearby_greeting_t;
// Prepare the lazy session manager. The controller starts only on enable.
// Disable asynchronously stops/deinitializes the host and controller.
bool hw_nearby_init(void);
void hw_nearby_set_pet(uint8_t species, uint8_t stage);
void hw_nearby_set_enabled(bool enabled);
bool hw_nearby_enabled(void);
bool hw_nearby_radio_active(void);
// Call only when the runtime is ready to display a cosmetic greeting. No IDs.
bool hw_nearby_poll(hw_nearby_greeting_t* greeting);
#ifdef __cplusplus
}
#endif
