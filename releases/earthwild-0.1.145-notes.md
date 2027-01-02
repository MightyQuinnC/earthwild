# EarthWild SD 0.1.145

Walking and battle rewards are one XP pool shared by the carried party. A normal victory awards 25 XP total: 25 solo, 12/13 with two, or 8/8/9 with three. Indivisible points rotate using the persistent battle ID. A progressing 300-step walking reward is 6 XP total: 6 solo, 3 each with two, or 2 each with three. The divisor is carried party size; KO, sleeping and capped teammates do not funnel extra XP to others. Existing recipient eligibility and personal lineage growth multipliers remain in effect.

Guardian, Silverdrop and arena reward pools use the same rule. Arena screens and victory messages now identify shared XP. Eligible stable residents still receive their independent 10% allowance from the original pool, with existing saved fractional credit; affection is unchanged. XP items double each earned share. No existing levels or XP are deducted.

Validation: actual solo/duo/trio walking and battle actions, exact reward totals and rotating remainders, guardian/Silverdrop/all three arena pools, separate stable allowance, double-XP idempotency, KO behavior, paused travel and save roundtrips. Existing stable, item, physical-step boost, guardian-rematch, combat-progression and native core suites passed. The real recruiting campaign still reaches adulthood and Chapter One completion under shared XP, with a longer activity budget reflecting the slower three-monster growth. Arena touch, level/stat/spell pages and post-battle ordering passed. ESP32 production and WebAssembly builds passed. All three guides were regenerated and checked; the changed XP page and complete quick start and breeding guide were visually reviewed.

No save, profile, family or partition formats changed. The existing SD artwork pack is unchanged. Built-in 0.1.113 is unchanged. This release was verified through automated tests, builds and rendered guides, not a physical watch installation. Existing players use Settings → Updates; first-install ZIPs are for new watches only.

[Live signed-download verification](../docs/audits/0.1.145-verification.json).
