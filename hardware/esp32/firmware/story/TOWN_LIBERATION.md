# Town liberation and reconciliation

Status: approved direction from player feedback; gameplay implementation, art, balancing and tests pending.

## Design goal
Towns must visibly and emotionally need saving. A guardian victory must feel consequential, but defeating a boss is not equivalent to earning the trust of the residents. Preserve the established Gondwanaland story, guardian recruitment rules and freedom to progress without completing every optional quest.

## Independent progression
- Trust: earned through distinct conversations and meaningful optional pre-boss quests. Repeated dialogue cannot farm trust.
- Liberation: guardian victory, using the existing guardian milestone.
- Prosperity: rebuilding, post-boss repairs and ongoing community cooperation.

Four presentation stages: hostile (dark, neglected, fearful and hostile residents); hope (partial lights and individual NPC attitude changes); liberated (clear oppressive atmosphere change and outcome-specific reception); thriving (repaired buildings, flowers, activity, mixed human/monster work, improved shops).

## Branching outcomes
Before each guardian challenge, provide optional opportunities to learn individual residents' grievances, meet sympathetic and hostile NPCs, assist with concrete problems and learn the guardian's perspective. Permit a direct boss challenge. Snapshot relevant quest outcomes at victory so skipping quests has meaningful consequences: dialogue, celebration, gifts, merchant offerings and later quest branches differ. Never remove essential story access or permanently prevent basic town restoration. Offer post-boss reconciliation and repair, with some distinct pre-battle moments and bonus rewards missable. Rewards must be awarded once and journaled safely.

## First region examples
- Lanternford: help a hungry household, find a child's keepsake, repair lanterns, assist an injured wild creature, discover Mallow's history of abandonment. Initial shopkeeper distrusts the player's monsters; gratitude and supplies follow practical help. Lantern patterns foreshadow Gondwanaland.
- Copperbell: reconcile competing human and monster inventors, recover workshop tools and records, assist with a damaged machine, learn Ticktock's grievance. Repaired workshop and expanded merchandise lead into the existing Wildlink story.
- Mossmarket: help stranded travelers, resolve a dock dispute, retrieve supplies, prepare shelter and learn Ruckus's protective motives. Improved dock, welcoming market and breeder-related opportunities follow recovery.

## Presentation and rewards
Create clearly differentiated pixel-art palettes and building variants, environmental damage, lights, vegetation and visible resident activity. Update NPC conversations for individual quest outcomes and town state; avoid portraying all humans or all monsters as uniformly malicious. At victory show a short before-to-after transformation with a suitable musical cue and explicit one-time reward summary. High-trust outcomes may offer rare consumables, discounts or new optional requests, but only items actually implemented in the core. Maintain the existing 368x448 handheld layout: permanent four-button header and footer, A interact/confirm, B back/cancel, scrollable center content, no X navigation. Use concise dialogue pages.

## Implementation requirements
Introduce versioned saved per-town quest flags, trust, victory snapshots and reward receipts with migration from current saves that preserves guardian victories, rebuilt towns, family archives and all existing items. Keep repeatable requests distinct from one-time story quests. Implement shared core rules for browser and ESP32; validate reward transactions and all branching outcomes, including skipped quests, failed guardian attempts, re-entry, restart and old-save migration. Do not ship until art and dialogue visibly change on victory and gameplay tests verify rewards and progression.
