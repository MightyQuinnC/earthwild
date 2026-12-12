#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { uint8_t species, stage; } hw_nearby_greeting_t;
// Initialize once after NVS. Returns false for a compiled-out/unavailable stack.
// Starts disabled; runtime applies its own persisted local preference afterward.
bool hw_nearby_init(void);
void hw_nearby_set_pet(uint8_t species, uint8_t stage);
void hw_nearby_set_enabled(bool enabled);
bool hw_nearby_enabled(void);
// Call only when the runtime is ready to display a cosmetic greeting. No IDs.
bool hw_nearby_poll(hw_nearby_greeting_t* greeting);
#ifdef __cplusplus
}
#endif
