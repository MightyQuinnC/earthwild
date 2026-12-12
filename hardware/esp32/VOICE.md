# Earthwild pet language and offline voice

Status: the native voice component and English model are implemented and included
in ESP32 cross-builds. The pinned versions are ESP-IDF 5.5.5, ESP-SR 2.6.2, and the
English MultiNet7 quantized model. This is real decoder/model integration, not a
text box presented as a microphone. No physical microphone test, phrase-accuracy
measurement, or delivered-board audio test has occurred yet.

Earthwild has six small English intents. A recognized phrase produces a scripted
response/expression and an optional pet sound. Feeding, washing, playing, walking,
breeding, and ownership retain their own deliberate controls. There is no offline
chat model, unrestricted transcription, cloud voice dependency, or spoken-answer
synthesis in this native feature.

## Hold BOOT to talk

Hold BOOT during normal play, say one short phrase, then release. Listening is
visible while held. Release stops new microphone reads and permits at most one
result for that session. Silence, unclear speech, cancellation, or unavailable
hardware gives a retry/manual-input path rather than inventing recognition.

The application checks the selected companion/context and the returned session
ID. It does not apply a stale result from a previous hold. A sleeping/hibernating
companion, battle, growth ceremony, dark display, or disallowed context cannot
start ordinary pet speech. Power/display transitions cancel unfinished capture.

**PWR short sleeps/wakes the display while step processing continues. PWR long
requests save then power off.** Neither gesture opens More. BOOT-at-power-on
keeps its ESP32 download-mode function. Real delivered-board button behavior and
timing remain to be verified. [Waveshare controls](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8#onboard-resources).

## Compiled vocabulary

| Intent | First phrases to try |
| --- | --- |
| Walk | Want to go on a walk? / Want to go for a walk? / Let's go for a walk. |
| Hungry | Are you hungry? / Would you like a snack? |
| Play | Want to play? / Let's play a game. |
| Wash | Bath time. / Time for a bath. |
| Rest | Time to rest. / Time to sleep. |
| Praise | You are a good friend. / You're a good friend. / Good friend. |

The registered grammar is in [hw_voice.cpp](firmware/voice/hw_voice.cpp). Stable
intent IDs are returned to the runtime; punctuation/case in this table describes
what to say, not a promise that arbitrary paraphrases will match. Town dialogue
currently offers hunger/walking hints and breeding clues. The old browser's six
named NPC lesson/phrasebook system is historical reference data, not a claim that
all its saved progression has been ported to the native device.

## Current capture and recognition path

```text
BOOT hold / accepted session ID
  → shared ES8311 codec and bounded mono PCM frames
  → English MultiNet7 direct-PCM decoder
  → at most one candidate intent
BOOT release
  → stop capture and discard a read that completed after release
  → bounded decoder finishing silence if needed
  → publish one session-matched result
  → cosmetic words/expression/pet cue
```

One worker owns the decoder. It checks 16 kHz signed 16-bit mono input and the model's
frame size, clears old decoder state for each hold, discards a bounded start
warm-up, and does not accumulate audio history. Holds are capped at ten seconds.
On release, an already in-flight codec read is discarded; decoder finishing may
use at most one second of synthetic silence without new microphone capture.
Cancellation discards the candidate. Outside a held session, RX DMA capture is
disabled and no new frames are read/decoded; the shared codec can remain available
for speaker output. Speaker cues pause while listening.

The implementation follows Espressif's public [direct MultiNet PCM test
path](https://github.com/espressif/esp-sr/blob/master/test_apps/esp-sr-multinet/main/test_multinet.cpp).
It **does not currently run AFE noise suppression, acoustic echo cancellation,
or an always-on WakeNet loop**. The broader [English command-recognition
guide](https://docs.espressif.com/projects/esp-sr/en/latest/esp32s3/speech_command_recognition/README.html)
also documents the AFE/wake-activated application path; that is a different
pipeline, not a component silently present in this build. Direct-PCM recognition
quality, warm-up/first-word capture, gain, accents, and walking noise must be
measured with the actual microphone.

The local code neither saves raw recordings nor uploads them. One bounded
in-flight codec read can take up to 100 ms on a failed device; this is a code
boundary, not measured user latency. See [implementation details](firmware/voice/README.md).

## Board audio and model delivery

Waveshare documents the ES8311 codec, microphone, and speaker for this exact
1.8-inch board. Its capture/playback example and the delivered revision's
schematic are the acceptance baseline. Do not substitute a similar board's mic
array or pin map. [Board resources](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8),
[official ESP-IDF examples](https://docs.waveshare.com/ESP32-S3-Touch-AMOLED-1.8/ESP-IDF#example).

`CONFIG_HW_VOICE_ENGLISH` and
`CONFIG_SR_MN_EN_MULTINET7_QUANT` select the current feature. The build packs
`mn7_en` plus its command graph into the application and loads it through
`srmodel_load()`. Code, art, rules, and the compatible model therefore share one
release/rollback unit in each of the two 7 MiB app slots. There is no separate live
model partition or mutable asset bank in the current layout. Both complete
images must fit; PSRAM cannot provide extra persistent flash capacity.
[Current OTA layout](OTA.md#flash-and-content-budget).

Instruction/rodata copying into PSRAM is disabled in the current profile, so the
whole embedded model/art is not duplicated there before the decoder allocates
working memory. Measure actual internal RAM, PSRAM, codec/DMA/display buffers,
texture cache, radio load, and CPU/sensor scheduling together. Espressif's
[benchmarks](https://docs.espressif.com/projects/esp-sr/en/latest/esp32s3/benchmark/README.html)
are reference configurations, not Earthwild battery, distance, accuracy, or
response-time measurements.

## Browser input and future speech

The old browser prototype's optional `SpeechRecognition`/`webkitSpeechRecognition`
Listen feature is separate. Its platform/service may process audio remotely;
permission and availability are browser-controlled. It does not validate the
Waveshare microphone or native offline decoder. [Web Speech API](https://webaudio.github.io/web-speech-api/).

Hands-free wake words, a spoken Earthwild wake model, AFE processing, richer NPC
lesson progression, and general conversation are future work. A custom wake word
requires its own model/process; teaching a phrase in an NPC dialogue does not
train one. No always-listening battery behavior or custom wake-word provisioning
is implemented. [WakeNet](https://docs.espressif.com/projects/esp-sr/en/latest/esp32s3/wake_word_engine/README.html).

## Device acceptance

All items below remain physical acceptance work:

- Verify codec capture/playback format, gain, clipping, channel order, mute, volume, and delivered-revision wiring.
- BOOT hold/release gives one session; test silence, short/long holds, bounce, cancellation, rapid repetition, and stale audio/results.
- PWR short darkens/wakes without stopping step processing; long requests power off without a stray short action; BOOT startup still enters download mode.
- Try all six intents and listed variants with different speakers, accents, movement, background noise, and initial codec settling.
- Check speaker feedback, unknown speech, repeated frames, and timeout boundaries; unclear input must not guess a gameplay action.
- Verify manual fallback, visible listening state, and no hidden microphone reads after release/off/cancel.
- Run voice with display, step sampling, Wi-Fi, and BLE enabled; record heap/PSRAM pressure, latency, sensor gaps, and current.
- Install/roll back the bundled model with its application and confirm the previous compatible version and pet save remain usable.

Compilation proves that decoder/model integration builds. Only these real-board
checks establish whether the held voice interaction works well on the delivered
hardware.
