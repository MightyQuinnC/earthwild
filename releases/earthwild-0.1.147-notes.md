# EarthWild SD 0.1.147

Battle rewards now show the XP pool, multiplier and total. A normal boosted win reads **25 XP x2 = 50 XP**; an ordinary win reads **25 XP**. Gold has a separate line. Guardian, Silverdrop and arena rewards use their own actual pools. The result is shared among the carried party as before, with existing personal growth modifiers and the level-100 cap.

The same transaction that awards XP now records transient presentation information. The later reward page uses that snapshot, so expiry or activation of an XP item after the win cannot change the displayed calculation. No new fields are stored in game saves, player profiles or family archives. The XP HUD detail is now named **XP Boost**.

Validation used 84 real SD/LVGL reward scenarios: both 410×502 and 368×448 watch layouts; one-, two- and three-monster parties; ordinary, guardian, Silverdrop and all three arena pools; guardian rematches; ordinary/double XP; active one-step boosts; later expiry/activation; exact awarded party totals; rejected duplicate grants and read-only rendering. The existing level → spell → recruit → reward flow and timed page completion passed. Portable core, migration/calendar/lineage/growth/duel/travel and shared-party XP tests passed. ESP32 production and WebAssembly builds succeeded. All three guides were refreshed and checked; the complete quick-start, affected strategy page and all breeding pages were visually reviewed.

State remains 15,408 bytes and Monster remains 128 bytes. XP amounts, party sharing, item charges, currency, monsters, settings, saves and the SD artwork pack are unchanged. No physical watch was flashed or tested. The card-free 0.1.113 channel is unchanged. Existing players use Settings → Updates; the first-install ZIP is only for new watches.

[Validation](../docs/audits/0.1.147-validation.json) · [Live signed-download verification](../docs/audits/0.1.147-verification.json).
