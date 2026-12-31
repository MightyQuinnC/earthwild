# Earthwild offline pet phrases

This build includes an actual ESP-SR 2.6.2 English MultiNet7 decoder and its
packed neural model. It is not a cloud speech service or unrestricted chat.
Acoustic gain, recognition accuracy and walking/noise performance require
device testing. Release receipts distinguish hardware evidence from host tests.

Hold **TALK / BOOT** and wait for the first beep: the microphone is ready,
so begin speaking. Release the button to stop listening and hear the second
beep. The stop cue happens before recognition finishes. With Sound OFF, short
vibrations replace both cues. Ordinary Listening/Thinking text stays hidden
so the companion scene remains visible; genuine failures still show a useful
message. The application matches the returned session ID before applying one
companion response and any successful Talk-care progress. Phrase buttons remain
available if voice is unavailable or unclear.

| Intent | First phrases to try |
| --- | --- |
| Walk | “Want to go on a walk?” / “Want to go for a walk?” |
| Hungry | “Are you hungry?” / “Would you like a snack?” |
| Play | “Want to play?” / “Let’s play a game.” |
| Wash | “Bath time.” / “Time for a bath.” |
| Rest | “Time to rest.” / “Time to sleep.” |
| Praise | “You are a good friend.” / “Good friend.” |

One worker owns the decoder and bounded 16 kHz, 16-bit mono buffers. It uses the
shared audio adapter. The 2.06-inch watch records through its separate ES7210
microphone codec and plays through the ES8311 DAC; ordinary speaker effects
pause during a voice session. There is no
always-on wake-word loop. Outside a held session it does not read or decode new
microphone frames, and the RX DMA capture channel is disabled. The shared codec
remains initialized for speaker output. Recordings are not saved or uploaded.

Repeated starts cannot create concurrent sessions. A hold is limited to ten
seconds; silence or an unclear command produces a retry message. Release stops
new reads, discards an already in-flight read, and may feed at most one second
of synthetic silence to finish the decoder. Cancellation discards the candidate.
At most one result is published, after release, with a stable intent ID. The
shared codec's bounded in-flight read can take up to 100 ms on a failed
device; that is not a measured interaction latency.

The first prototype follows Espressif's public direct-PCM MultiNet test path.
It does not yet run AFE noise suppression or acoustic echo cancellation. A
bounded start warm-up happens before the ready cue, never after it. Actual
ready-cue latency and first-word capture still need physical verification.
Physical testing must cover all
six intents, unknown speech, silence, short/long holds, cancellation, rapid
repetition, speaker playback, background noise, and concurrent screen/step load.

`CONFIG_HW_VOICE_ENGLISH` controls this feature. An excluded or failed decoder
reports unavailable; it never treats recording alone as recognized speech.
The build packs `mn7_en` and its command graph into the application image using
the public `srmodel_load()` API. Model and code therefore move together during
the application's signed update/rollback flow. Actual image sizes are recorded
in `build-*/build-info.json`; both application slots must fit the whole image.
Instruction/rodata copying into PSRAM is disabled so the embedded model and art
are not duplicated there before MultiNet allocates its working memory.

Primary references:

- [Pinned ESP-SR 2.6.2 component](https://components.espressif.com/components/espressif/esp-sr/versions/2.6.2/readme)
- [Official direct MultiNet PCM tests](https://github.com/espressif/esp-sr/blob/master/test_apps/esp-sr-multinet/main/test_multinet.cpp)
- [English command recognition](https://docs.espressif.com/projects/esp-sr/en/latest/esp32s3/speech_command_recognition/README.html)
- [Model memory benchmarks](https://docs.espressif.com/projects/esp-sr/en/latest/esp32s3/benchmark/README.html)
