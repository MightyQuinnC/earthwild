# EarthWild 0.1.63 — Livelier companions, quieter idle screen

Awake idle motion runs at twice the former frequency in a 1.2-second burst, pauses for two seconds, gives a short quick jiggle, then rests again. Team members have staggered phases. Walking bobbing is twice as fast; sleep motion and mood reactions remain distinct. Resting poses stay neutral and skip unchanged LVGL rotation/scale/translation writes. Brief jiggles and interactions use a quicker frame interval for readable motion. Existing sprite assets, proportions and transform amplitudes are preserved.

After 15 seconds without input the awake watch dims from 70% to 25% brightness. Activity restores normal brightness. At 60 seconds the screen sleeps; PWR, deliberate shake and meaningful encounter/town events retain their existing wake behavior. Motion sampling and step counting remain active with the display asleep. Held voice input, growth and an OTA download/staged restart retain their sleep inhibitors. Downloads are not interrupted by the new timeout.

CPU frequency settings remain 40 MHz idle and a 240 MHz performance boost. No lower-frequency or deep/light-sleep change is included. These changes reduce idle redraw work and shorten the lit-screen interval; battery runtime improvement still requires physical measurement.

Validation: burst/pause/jiggle pose bounds and staggered timing, 2x motion phase check, exact dim/sleep boundaries and busy inhibition; native LVGL adventure/team/battle and 300-frame mood regressions; shake-to-wake, audio/radio power lifecycle and release identity checks; native watch206 and shared WebAssembly builds. Save structures and gameplay are unchanged. Physical watch brightness, animation preference and battery-life confirmation remain pending after OTA installation.
