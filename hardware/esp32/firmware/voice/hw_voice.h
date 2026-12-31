#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

enum {
    HW_VOICE_UNKNOWN = 0,
    HW_VOICE_WALK = 1,
    HW_VOICE_HUNGRY = 2,
    HW_VOICE_PLAY = 3,
    HW_VOICE_WASH = 4,
    HW_VOICE_REST = 5,
    HW_VOICE_PRAISE = 6
};

typedef struct {
    uint32_t session_id;
    uint8_t intent_id;
    float confidence;
    bool recognized;
    bool canceled;
    char message[120];
} hw_voice_result_t;

typedef struct {
    bool available;
    bool initialized;
    bool preparing;
    bool listening;
    bool finishing;
    uint32_t session_id;
    char message[120];
} hw_voice_status_t;

/* Optional offline English command experiment. Physical microphone gain,
 * recognition accuracy, noise tolerance, and simultaneous UI/step load still
 * require tests on the delivered board. This is not unrestricted transcription.
 * The model and every MultiNet call are owned by one bounded worker task.
 */
esp_err_t hw_voice_init(void);
/* Invoked by the worker only for a Sound-OFF session boundary. */
void hw_voice_set_silent_feedback(void (*callback)(bool starting));
bool hw_voice_start(uint32_t session_id);
/* End capture and publish at most one result after bounded decoder completion.
 * At most one already-started codec read can remain in flight (codec timeout
 * 100ms); its data is discarded after finish/cancel. No further read is issued.
 */
void hw_voice_finish(void);
void hw_voice_cancel(void);
// True only after the worker has closed capture; use before deep power-off.
bool hw_voice_quiescent(void);
/* One-result mailbox; a new session or cancellation discards an old result.
 * The application must match session_id before applying any cosmetic intent.
 */
bool hw_voice_poll(hw_voice_result_t *result);
hw_voice_status_t hw_voice_status(void);

#ifdef __cplusplus
}
#endif
