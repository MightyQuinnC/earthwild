# Earthwild 0.1.20 battle presentation

Only the enemy monster appears in the battle scene, centered at 204 pixels. Both combatants retain their stats and condition cards. The existing knockout replacement comparison still shows the party when needed.

Real resolved attacks shake and briefly highlight the enemy and produce an impact sound. Fire spells add rising orange flames, magic adds violet motes and a soft glow, healing adds green particles, and the existing wind spells use icy-blue gust/shard visuals. No spell names, damage, costs or elemental rules were changed. Incoming damage has its own red border and lower impact sound. Visuals last 720 ms; their overlay is removed without rebuilding or interrupting command buttons. Feedback is transient and is never written to player saves.

Distinct sound patterns are implemented in both browser shells and the native ESP32 audio queue. Existing pet voices, growth music, encounter sound, mute behavior and browser Stop cue 6 remain compatible.

Full host tests passed, as did native LVGL tests exercising real attack/cast results, enemy-only rendering, matching cue selection, expiration cleanup, stable controls, muted/rejected commands, unchanged saved State, and the existing adventure/map/replacement flows. WebAudio tests verify distinct patterns, gain limits, cleanup, suspended/hidden audio, and Stop handling in both phone and handheld shells. Direct live browser playback and physical speaker listening were unavailable.

Review captures: [fire](screenshots/0.1.20/fire.png), [ice-blue wind](screenshots/0.1.20/ice.png), [magic](screenshots/0.1.20/magic.png), [healing](screenshots/0.1.20/heal.png). All use disposable test saves.
