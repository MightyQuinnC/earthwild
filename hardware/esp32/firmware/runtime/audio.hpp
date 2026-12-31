#pragma once
#include <cstddef>
#include <cstdint>
namespace hw {
enum class PetMood : unsigned char;
enum class Sound : std::uint8_t { Error, Happy, Grumpy, Discovery, Growth, Encounter, Stop, Hit, Fire, Magic, Ice, Heal, Hurt, Banter, Blocked=18, Title=19, KitchenDone=20, Zap=21, Poison=22, Shield=23 };
// One shared 16kHz/16bit/mono duplex codec; no continuously processed microphone.
bool audio_init();
void audio_enable(bool);
void audio_play(Sound,unsigned species=0);
void audio_banter(unsigned species,unsigned stage,PetMood mood,unsigned variation);
void audio_stop();
// Request gate is nonblocking; codec setup/teardown stays in the voice worker.
void audio_request_listening(bool);
void audio_set_listening(bool);
bool audio_capture_active();
// Worker-only boundaries; mic mute excludes the cue without discarding speech.
struct VoiceFeedbackResult {bool emitted=false,ready=false;};
VoiceFeedbackResult audio_voice_feedback(bool starting,std::uint32_t token,bool(*valid)(std::uint32_t),void(*silentFeedback)(bool));
void audio_release_voice();
bool audio_voice_reserved();
bool audio_busy();
bool audio_read(std::int16_t* samples,std::size_t count);
}
