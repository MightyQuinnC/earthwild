# Earthwild 0.1.29 — maximum volume and readable dialogue

The speaker's output-volume setting is raised from 25 to 100, retaining the
existing Sound on/off preference and bounded PCM amplitudes. Microphone gain
is unchanged.

The on-watch 0.1.28 diagnostic test captured successful Hungry (intent 2) and
Walk (intent 1) commands, microphone frames and proper BOOT release. The owner
reported that the interaction was working. One earlier recognized result had
been consumed while the display lock was unavailable, leaving its notice
unchanged. The game now retains a received voice reply until it can acquire
the GUI lock and apply the expression and audio. A newer voice session or
cancellation discards the old pending result, rather than replaying it later.

All 0.1.28 mood/banter, berry catching, completed-game history and large A/B
changes are retained. No State/profile format, save partition, Wi-Fi credential
or player setup changes are made. Normal updates preserve existing settings;
only new devices or explicit resets start fresh setup. No backup or reset is
part of this installation. The OTA release counter is 29; feed publication and
end-to-end OTA/rollback testing remain separate. The hosted web demo is unchanged.

Validation: native firmware compilation and artifact/package hash agreement;
0.1.28's full host/conversation/PCM and native UI regression results remain
applicable to the unchanged gameplay, synthesis and rendering code. Physical
spoken recognition was observed before this narrow handoff/volume fix; subjective
speaker loudness remains for owner testing.

Dialogue now uses the device's 24-pixel font, with measured, word-boundary
pages sized to its viewport. A advances long notices and closes the last page;
B closes at any time. Guardian story text uses the same larger type and
continues within a story segment before advancing to the next speaker. Long
notices retain up to 1,023 bytes rather than truncating at 255. Native review
configuration enables the same font, and regression tests check fitting,
complete text traversal, short-message resets, UTF-8 boundaries and unchanged
saves. A 410×502 dialogue render was inspected.

Extra Home/close navigation controls are removed. The family tree returns to
the selected root through footer A and exits with B. Town map markers use a
settlement skyline instead of the legacy Home glyph; travel targets remain
unchanged. Battle recruitment uses a clear Leave command rather than an X.
Native navigation tests verify root/exit controls and unchanged save bytes.

Final installation completed after the interrupted attempt: application hash
verified, watch restarted, and 0.1.29 reached UI ready with setupComplete=1,
healthy saves/archive/IMU/audio and voice ESP_OK. No startup panic was observed.
The earlier user-confirmed voice test remains distinct from final-volume and
new-navigation subjective testing.
