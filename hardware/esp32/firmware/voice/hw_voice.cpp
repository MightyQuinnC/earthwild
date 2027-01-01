#include "hw_voice.h"
#include "sdkconfig.h"
#include <cstdio>
#include <cstring>

#if defined(CONFIG_HW_VOICE_ENGLISH) && CONFIG_HW_VOICE_ENGLISH

#include <cmath>
#include "audio.hpp"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mn_iface.h"
#include "esp_mn_models.h"
#include "esp_mn_speech_commands.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "model_path.h"

extern const uint8_t voice_model_start[] asm("_binary_hw_voice_model_bin_start");
extern const uint8_t voice_model_end[] asm("_binary_hw_voice_model_bin_end");

namespace {
constexpr char TAG[] = "hw_voice";
constexpr int kRecognitionMs = 6000;
constexpr int64_t kMaximumHoldUs = 10000000;
constexpr unsigned kTailSamples = 16000; // At most one second of decoder silence.
enum class Request { Idle, Starting, Hold, Finish, Cancel };
portMUX_TYPE state_lock = portMUX_INITIALIZER_UNLOCKED;
Request request = Request::Idle;
uint32_t generation = 0;
bool attempted = false, startup_timed_out = false, has_result = false;
hw_voice_status_t status{};
hw_voice_result_t pending_result{};
esp_err_t startup_result = ESP_ERR_INVALID_STATE;
SemaphoreHandle_t startup_done = nullptr;
TaskHandle_t worker = nullptr;
void (*silent_feedback)(bool)=nullptr;
const esp_mn_iface_t *multinet = nullptr;
model_iface_data_t *model_data = nullptr;
srmodel_list_t *models = nullptr;
int16_t *pcm = nullptr;
int chunk_samples = 0;
bool commands_allocated = false;

struct Phrase { int id; const char *text; };
// Stable IDs match the game's six saved pet intents. Sentence punctuation is
// omitted because the model's runtime English grapheme converter expects words.
constexpr Phrase phrases[] = {
    {HW_VOICE_WALK, "want to go on a walk"},
    {HW_VOICE_WALK, "want to go for a walk"},
    {HW_VOICE_WALK, "lets go for a walk"},
    {HW_VOICE_HUNGRY, "are you hungry"},
    {HW_VOICE_HUNGRY, "would you like a snack"},
    {HW_VOICE_PLAY, "want to play"},
    {HW_VOICE_PLAY, "lets play a game"},
    {HW_VOICE_WASH, "bath time"},
    {HW_VOICE_WASH, "time for a bath"},
    {HW_VOICE_REST, "time to rest"},
    {HW_VOICE_REST, "time to sleep"},
    {HW_VOICE_PRAISE, "you are a good friend"},
    {HW_VOICE_PRAISE, "youre a good friend"},
    {HW_VOICE_PRAISE, "good friend"}
};

void message(char *destination, const char *text) {
    std::snprintf(destination, 120, "%s", text);
}
Request current(uint32_t token) {
    portENTER_CRITICAL(&state_lock);
    const Request result = generation == token ? request : Request::Cancel;
    portEXIT_CRITICAL(&state_lock);
    return result;
}
void session_message(uint32_t token, const char *text) {
    portENTER_CRITICAL(&state_lock);
    if (generation == token) message(status.message, text);
    portEXIT_CRITICAL(&state_lock);
}
void cleanup_model() {
    if (commands_allocated) { esp_mn_commands_free(); commands_allocated = false; }
    if (model_data && multinet) multinet->destroy(model_data);
    model_data = nullptr;
    if (pcm) heap_caps_free(pcm);
    pcm = nullptr;
    if (models) esp_srmodel_deinit(models);
    models = nullptr;
}
esp_err_t initialize_model() {
    const uintptr_t first = reinterpret_cast<uintptr_t>(voice_model_start);
    const uintptr_t last = reinterpret_cast<uintptr_t>(voice_model_end);
    if (last <= first || last - first < 128) return ESP_ERR_INVALID_SIZE;
    models = srmodel_load(voice_model_start);
    if (!models) return ESP_ERR_NO_MEM;
    char *name = esp_srmodel_filter(models, ESP_MN_PREFIX, ESP_MN_ENGLISH);
    if (!name || std::strcmp(name, "mn7_en") != 0) return ESP_ERR_NOT_FOUND;
    multinet = esp_mn_handle_from_name(name);
    if (!multinet) return ESP_ERR_NOT_SUPPORTED;
    model_data = multinet->create(name, kRecognitionMs);
    if (!model_data) return ESP_ERR_NO_MEM;
    if (multinet->get_samp_rate(model_data) != 16000) return ESP_ERR_INVALID_STATE;
    chunk_samples = multinet->get_samp_chunksize(model_data);
    if (chunk_samples < 160 || chunk_samples > 2048) return ESP_ERR_INVALID_SIZE;
    pcm = static_cast<int16_t *>(heap_caps_aligned_alloc(16, chunk_samples * sizeof(int16_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if (!pcm) return ESP_ERR_NO_MEM;
    esp_err_t result = esp_mn_commands_alloc(multinet, model_data);
    if (result != ESP_OK) return result;
    commands_allocated = true;
    for (const auto &phrase : phrases) {
        result = esp_mn_commands_add(phrase.id, phrase.text);
        if (result != ESP_OK) return result;
    }
    if (esp_mn_commands_update() != nullptr) return ESP_ERR_INVALID_ARG;
    if (!hw::audio_init()) return ESP_FAIL;
    ESP_LOGI(TAG, "Offline MN7 English ready: %d-sample frames, %u model bytes", chunk_samples, static_cast<unsigned>(last - first));
    return ESP_OK;
}
bool detect(hw_voice_result_t &candidate) {
    const esp_mn_state_t state = multinet->detect(model_data, pcm);
    if (state == ESP_MN_STATE_DETECTING) return false;
    if (state == ESP_MN_STATE_DETECTED) {
        const esp_mn_results_t *result = multinet->get_results(model_data);
        if (result && result->num > 0 && result->command_id[0] >= HW_VOICE_WALK && result->command_id[0] <= HW_VOICE_PRAISE && std::isfinite(result->prob[0]) && result->prob[0] >= 0.0f && result->prob[0] <= 1.0f) {
            candidate.intent_id = static_cast<uint8_t>(result->command_id[0]);
            candidate.confidence = result->prob[0];
            candidate.recognized = true;
            message(candidate.message, "A pet phrase was recognized offline.");
        }
    }
    return true; // DETECTED or TIMEOUT closes this one-command window.
}
bool starting_current(uint32_t token){return current(token)==Request::Starting;}
bool finishing_current(uint32_t token){return current(token)==Request::Finish;}
void (*feedback_hook())(bool){portENTER_CRITICAL(&state_lock);auto callback=silent_feedback;portEXIT_CRITICAL(&state_lock);return callback;}
void worker_finish(uint32_t token,const char* text){
    portENTER_CRITICAL(&state_lock);
    if(generation==token&&(request==Request::Hold||request==Request::Starting)){request=Request::Finish;status.preparing=status.listening=false;status.finishing=true;message(status.message,text);}
    portEXIT_CRITICAL(&state_lock);
}
void run_session(uint32_t token,uint32_t session_id,bool feedback_started,bool startup_failed=false){
    hw_voice_result_t result{};result.session_id=session_id;
    message(result.message,startup_failed?"The microphone could not start. Try again.":"I could not make out a phrase. Hold BOOT and try again.");
    const int64_t started=esp_timer_get_time();
    bool failed=startup_failed,closed=false,had_audio=false,timed_out=false;
    unsigned frames=0,maximumPeak=0;int64_t lastLevelAt=started;
    multinet->clean(model_data);
    // Warmup and ready feedback are complete: retain the first spoken frame.
    while(current(token)==Request::Hold){
        if(esp_timer_get_time()-started>=kMaximumHoldUs){timed_out=true;closed=true;worker_finish(token,"");break;}
        if(closed){ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(25));continue;}
        const bool captured=hw::audio_read(pcm,static_cast<size_t>(chunk_samples));
        if(current(token)!=Request::Hold)break;
        if(!captured){failed=true;message(result.message,"The microphone could not be read. Try again.");worker_finish(token,result.message);break;}
        had_audio=true;++frames;unsigned peak=0,sum=0;
        for(int i=0;i<chunk_samples;++i){const unsigned level=pcm[i]<0?-static_cast<int>(pcm[i]):pcm[i];if(level>peak)peak=level;sum+=level;}
        if(peak>maximumPeak)maximumPeak=peak;
        const auto now=esp_timer_get_time();
        if(now-lastLevelAt>=1000000){lastLevelAt=now;ESP_LOGI(TAG,"session=%u mic frames=%u peak=%u mean=%u",static_cast<unsigned>(session_id),frames,peak,sum/static_cast<unsigned>(chunk_samples));}
        closed=detect(result);vTaskDelay(1);
    }
    // Capture closes before end feedback and before decoder-tail processing.
    hw::audio_set_listening(false);
    if(feedback_started&&current(token)==Request::Finish){
        const auto end=hw::audio_voice_feedback(false,token,finishing_current,feedback_hook());
        if(!end.ready&&current(token)==Request::Finish){
            // A failed stop sound must never discard successfully captured
            // speech. Fall back to the session haptic if nothing was emitted.
            if(!end.emitted){const auto fallback=feedback_hook();if(fallback&&finishing_current(token))fallback(false);}
            ESP_LOGW(TAG,"session=%u stop feedback unavailable",static_cast<unsigned>(session_id));
        }
    }
    if(current(token)==Request::Finish&&had_audio&&!closed&&!failed&&!timed_out){
        std::memset(pcm,0,chunk_samples*sizeof(int16_t));
        for(unsigned samples=0;samples<kTailSamples&&current(token)==Request::Finish;samples+=static_cast<unsigned>(chunk_samples)){if(detect(result))break;vTaskDelay(1);}
    }
    if(!feedback_started&&!failed){result.canceled=true;result.recognized=false;message(result.message,"");}
    multinet->clean(model_data);hw::audio_release_voice();
    ESP_LOGI(TAG,"session=%u completed frames=%u peak=%u recognized=%d intent=%u failed=%d",static_cast<unsigned>(session_id),frames,maximumPeak,static_cast<int>(result.recognized),result.intent_id,static_cast<int>(failed));
    portENTER_CRITICAL(&state_lock);
    if(generation==token&&(request==Request::Finish||request==Request::Cancel)){
        if(request==Request::Cancel){result.recognized=false;result.canceled=true;result.intent_id=HW_VOICE_UNKNOWN;result.confidence=0;message(result.message,"");}
        pending_result=result;has_result=true;request=Request::Idle;status.preparing=status.listening=status.finishing=false;message(status.message,result.message);
    }
    portEXIT_CRITICAL(&state_lock);
}
// Codec calls may wait for an in-flight DMA chunk or I2C. Only this
// background worker performs them; BOOT/sleep callbacks only post requests.
void service_request(){
    portENTER_CRITICAL(&state_lock);const Request next=request;const uint32_t token=generation,id=status.session_id;portEXIT_CRITICAL(&state_lock);
    bool feedback_started=false,startup_failed=false;
    if(next==Request::Starting&&starting_current(token)){
        hw::audio_set_listening(true);
        bool ready=hw::audio_capture_active();
        // Settling precedes the ready cue; never discard post-beep speech.
        for(unsigned frame=0;ready&&frame<3&&starting_current(token);++frame)ready=hw::audio_read(pcm,static_cast<size_t>(chunk_samples));
        if(ready&&starting_current(token)){
            const auto feedback=hw::audio_voice_feedback(true,token,starting_current,feedback_hook());
            feedback_started=feedback.emitted;ready=feedback.ready;
        }
        portENTER_CRITICAL(&state_lock);const bool active=generation==token&&request==Request::Starting;
        if(active&&ready){request=Request::Hold;status.preparing=status.finishing=false;status.listening=true;message(status.message,"");}
        else if(active){request=Request::Finish;startup_failed=true;status.preparing=status.listening=false;status.finishing=true;message(status.message,"The microphone could not start. Try again.");}
        portEXIT_CRITICAL(&state_lock);
        if(!active||!ready)hw::audio_set_listening(false);
    }
    const auto pending=current(token);
    if(pending==Request::Hold||pending==Request::Finish||pending==Request::Cancel)run_session(token,id,feedback_started,startup_failed);
}

void voice_worker(void *) {
    const esp_err_t result = initialize_model();
    portENTER_CRITICAL(&state_lock);
    startup_result = startup_timed_out ? ESP_ERR_TIMEOUT : result;
    const bool ready = startup_result == ESP_OK;
    status.available = status.initialized = ready;
    message(status.message, ready ? "Hold BOOT and say one pet phrase." : "Offline voice is unavailable. Use a phrase button.");
    portEXIT_CRITICAL(&state_lock);
    if (!ready) cleanup_model();
    xSemaphoreGive(startup_done);
    if (!ready) { vTaskDelete(nullptr); return; }
    for (;;) {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        service_request();
    }
}
}

extern "C" esp_err_t hw_voice_init(void) {
    portENTER_CRITICAL(&state_lock);
    if (attempted) {
        const esp_err_t previous = startup_result;
        portEXIT_CRITICAL(&state_lock);
        return previous;
    }
    attempted = true;
    message(status.message, "Loading offline pet phrases.");
    portEXIT_CRITICAL(&state_lock);
    startup_done = xSemaphoreCreateBinary();
    if (!startup_done || xTaskCreatePinnedToCore(voice_worker, "pet_voice", 8192, nullptr, 2, &worker, 1) != pdPASS) {
        if (startup_done) vSemaphoreDelete(startup_done);
        startup_done = nullptr;
        portENTER_CRITICAL(&state_lock);
        startup_result = ESP_ERR_NO_MEM;
        message(status.message, "There is not enough memory for offline voice.");
        portEXIT_CRITICAL(&state_lock);
        return ESP_ERR_NO_MEM;
    }
    if (xSemaphoreTake(startup_done, pdMS_TO_TICKS(15000)) != pdTRUE) {
        portENTER_CRITICAL(&state_lock);
        // The worker can have completed immediately before signaling the
        // semaphore. Accept that completed initialization rather than racing it
        // into a contradictory unavailable message.
        if (startup_result == ESP_OK && status.initialized) {
            portEXIT_CRITICAL(&state_lock);
            return ESP_OK;
        }
        startup_timed_out = true;
        startup_result = ESP_ERR_TIMEOUT;
        status.available = status.initialized = false;
        message(status.message, "Offline voice did not start. Use a phrase button.");
        portEXIT_CRITICAL(&state_lock);
        return ESP_ERR_TIMEOUT;
    }
    // Keep this one tiny semaphore for the task lifetime: initialization timeout
    // recovery must never signal a deleted synchronization object.
    portENTER_CRITICAL(&state_lock);
    const esp_err_t result = startup_result;
    portEXIT_CRITICAL(&state_lock);
    return result;
}
extern "C" void hw_voice_set_silent_feedback(void (*callback)(bool)){portENTER_CRITICAL(&state_lock);silent_feedback=callback;portEXIT_CRITICAL(&state_lock);}
extern "C" bool hw_voice_start(uint32_t session_id) {
    if (!session_id) return false;
    portENTER_CRITICAL(&state_lock);
    if (!status.initialized || !status.available || request != Request::Idle || has_result) { portEXIT_CRITICAL(&state_lock); return false; }
    if (++generation == 0) ++generation;
    request = Request::Starting;
    has_result = false;
    status.session_id = session_id;
    status.preparing=true;status.listening = status.finishing = false;
    message(status.message, "");
    portEXIT_CRITICAL(&state_lock);
    hw::audio_request_listening(true);
    xTaskNotifyGive(worker);
    return true;
}
extern "C" void hw_voice_finish(void) {
    portENTER_CRITICAL(&state_lock);
    const bool active = request == Request::Hold || request == Request::Starting;
    if (active) {
        request = Request::Finish;
        status.preparing=status.listening = false;
        status.finishing = true;
        message(status.message, "");
    }
    portEXIT_CRITICAL(&state_lock);
    if (active) { ESP_LOGI(TAG,"finish requested");hw::audio_request_listening(false); xTaskNotifyGive(worker); }
}
extern "C" void hw_voice_cancel(void) {
    portENTER_CRITICAL(&state_lock);
    has_result = false;
    const bool active = request != Request::Idle;
    if (active) {
        request = Request::Cancel;
        status.preparing=status.listening = status.finishing = false;
        message(status.message, "");
    }
    portEXIT_CRITICAL(&state_lock);
    if (active) { hw::audio_request_listening(false); xTaskNotifyGive(worker); }
}
extern "C" bool hw_voice_quiescent(void) {
    portENTER_CRITICAL(&state_lock);const bool idle=request==Request::Idle;portEXIT_CRITICAL(&state_lock);
    return idle&&!hw::audio_capture_active()&&!hw::audio_voice_reserved();
}
extern "C" bool hw_voice_poll(hw_voice_result_t *result) {
    if (!result) return false;
    portENTER_CRITICAL(&state_lock);
    const bool ready = has_result;
    if (ready) { *result = pending_result; has_result = false; }
    portEXIT_CRITICAL(&state_lock);
    return ready;
}
extern "C" hw_voice_status_t hw_voice_status(void) {
    portENTER_CRITICAL(&state_lock);
    const hw_voice_status_t copy = status;
    portEXIT_CRITICAL(&state_lock);
    return copy;
}

#else

extern "C" esp_err_t hw_voice_init(void) { return ESP_ERR_NOT_SUPPORTED; }
extern "C" void hw_voice_set_silent_feedback(void (*)(bool)) {}
extern "C" bool hw_voice_start(uint32_t) { return false; }
extern "C" void hw_voice_finish(void) {}
extern "C" void hw_voice_cancel(void) {}
extern "C" bool hw_voice_quiescent(void) { return true; }
extern "C" bool hw_voice_poll(hw_voice_result_t *) { return false; }
extern "C" hw_voice_status_t hw_voice_status(void) {
    hw_voice_status_t status{};
    std::snprintf(status.message, sizeof(status.message), "%s", "Offline voice is not included in this build. Choose a phrase.");
    return status;
}

#endif
