# EarthWild SD 0.1.148

Battle rewards show earned party XP, the item multiplier and the total—for example **30 XP x2 = 60 XP** with a bred companion. Gold has its own line. Ordinary, guardian, Silverdrop and arena results use their actual earned amounts. Party sharing and personal breeding growth apply before the displayed item multiplier; a level-100 cap reports the amount actually applied separately.

The payout transaction snapshots these transient display values. Later expiry or activation of an XP item cannot rewrite an earlier result. XP Boost is the HUD detail name. Level, spell, recruit and item-reward pages retain their existing order and completion timing.

Fixed a related calculation error: the extra XP from Incense/Dust no longer reapplies breeding growth. A 30-XP earned share receives exactly 30 additional XP, rather than another growth-amplified share. This correction also covers walking and stable XP. Saved levels and XP are preserved; no earlier awards are removed.

Tests passed for 252 real native SD/LVGL display-and-payout scenarios, including both watch layouts, solo/duo/trio, ordinary/guardian/Silverdrop/all arenas/rematches, ordinary and double XP, 20% and 150% breeding-growth modifiers, boost expiry/activation, exact-once grants and read-only rendering. Additional checks covered level-cap payouts, a four-tile 1,200-step boost with a bred party/stable, the post-battle page sequence and timeout, shared XP, portable core/catalog/calendar/lineage/growth/duel/travel, and native ESP32 plus WebAssembly builds. All three guides were refreshed and checked; the quick start, affected strategy page and all breeding pages were visually reviewed.

State remains 15,408 bytes; Monster remains 128 bytes. No game/profile/family save layout or partition changes. Monsters, levels, XP, inventory, currency, settings and Wi-Fi are retained. The SD artwork pack and Built-in 0.1.113 track are unchanged. No physical watch was flashed or tested. Existing players use Settings → Updates; first-install ZIPs are only for new watches.

[Validation](../docs/audits/0.1.148-validation.json) · [Live signed-download verification](../docs/audits/0.1.148-verification.json).
