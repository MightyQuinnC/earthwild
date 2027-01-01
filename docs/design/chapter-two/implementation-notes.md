# Chapter Two implementation recon

Status: design and read-only source inspection. None of the proposed ship construction, voyages, new regions or 36 new species is implemented or playable. This inspection did not edit the repository, build firmware or access the connected watch. Source paths below are relative to `earthwild-gameplay-release`.

## Exact user gate

Start the ship-restoration sidequest only after **everBred && Link owned**. Do not add all-three-boss, strict Link quest phase, tutorial completion, PvP, trading or a second-watch requirement.

- `runtime/link_story.hpp`: current Link Build succeeds at Neri in lit Copperbell with `linkQuest == 3 && mindlink`, spends 3 Wood, 2 Stone and 1 Magic dust, then sets `linkDevice = true`, `linkQuest = 4`, `linkLesson = 1`.
- `PlatformProfile.linkDevice` is the durable, permanent ownership/completion fact. `linkQuest == 4` records the modern construction quest; `mindlink` records learning Hushmallow's talent. `linkLesson == 12` is only progress through the optional How to use pages.
- Legacy valid profiles may own `linkDevice` while `linkQuest == 0` and `mindlink == false`: ownership existed before the later quest codec. `runtime/platform_clock.cpp::validPlatformProfile` accepts that state. Do not strand these owners by requiring exactly quest4 or a replay of the tutorial.
- `runtime/link_story.hpp::hasBredCompanion` currently checks a resident's lineage parents and then any breed-only species in the persistent catalog. It does not require a current party member. Its resident-index shortcut should not become the only permanent history check.
- Add a migrated, durable `everBred` milestone. Strong historical evidence includes a successful archive couple with children, a bred-parent record/flag, or a local offspring's recorded parents. Resolve archive records by stable EntityId, not the current roster index. Children and departed parents must continue to count. Consult `core/family_archive.hpp` and `runtime/archive_transaction.*`.
- Catalog-only evidence can include a traded bred species, so define that as an intentional generous legacy fallback rather than proof of a locally performed breeding transaction. Existing Link owners should be grandfathered through obsolete breeding prerequisites instead of being forced to repeat them. Future successful local or Link breeding should explicitly set the milestone in its existing atomic transaction.
- `core/hearthwild.cpp::endBattle` emits `ChapterComplete` only after all three guardians are defeated. That is **not the new ship-sidequest gate**. Breeding and the Link can be completed before defeating Ruckus.

## Prepared content that really exists

- `runtime/hero_travel_story.hpp::heroTravelBranch`: avatar0/boy sees Copperbell's spaceship (town1); avatar1/girl sees Mossmarket's submarine (town2). The other wreck is not drawn. Opposite-hero journeys appear only as townspeople's rumors.
- `ui/town_winding.inc` and `ui/hearthwild_ui.cpp`: wrecks already have sprites, separated hit targets, click flash, walking-to-object arrival and the brief broken-wreck observation. They currently only open text; no construction action, ship inventory, launch state or voyage exists.
- Boy hook: Ticktock kept the star charts; Neri is the inventor. Girl hook: Reed remembers the sea routes; the submarine sits on its old cradle. Copperbell's workshop and Mossmarket's dock are the natural campaign hubs. Preserve the silent hero and short two-choice replies established by the opening.
- `runtime/town_rebuilding.hpp`: stage0 unlit; stage1 lit with zero completed goals; stage2 after1 goal; stage3 after7; stage4 after14. These use `State.quests[town].completions`, not calendar weeks. They repair town visuals and open the community hall, **not the ship**. Keep ship project progress separate so existing town goals do not unexpectedly grant a completed vehicle.
- Existing daily requests: Lanternford supplies3 Wood/2 Stone; Copperbell1200 new steps; Mossmarket3 new wild wins. One town reward per local day; prior completions already persist. Use these as optional project support, not an additional undisclosed start gate.
- `runtime/hearth_residents.hpp`: six returning residents unlock in pairs from the three lantern victories. `runtime/town_districts.hpp` already supports human/monster separation, reconciliation and distinctive voices. These can acknowledge the expedition without spoiling Gondwanaland's eventual meaning.
- `runtime/link_story.hpp` provides a useful construction template: candidate State + candidate Profile, validate requirements, spend once, publish atomically. New ship projects should follow this pattern rather than spending supplies from UI callbacks.
- Chapter One map is9×9. Hearth is(4,4); Lanternford(4,1), Copperbell(7,4), Mossmarket(2,7). Southern water and eastern mountains/Climb approach are implemented. Existing companions already permit Surf/Climb/Dune/Mire; do not revoke them or require a new rare mount merely to continue the old map.

## Campaign and onboarding recommendation

1. On loading an existing save, keep its party, monsters, levels, nicknames, ancestry, inventory, gold, location, exploration, towns, clock, Wi-Fi and pending battle/breeding workflow. Do not replay setup, the opening or create a new starter.
2. Initialize Chapter Two progress to unstarted. Infer/migrate `everBred`, retain permanent Link ownership, and latch the campaign branch from the already-saved avatar when the eligible player accepts the ship quest. Persist that branch; do not derive a running campaign afresh from a mutable appearance setting.
3. Offer the newly eligible quest at Neri/Copperbell for boy or the Mossmarket dock contact for girl. Preserve existing daily hints separately from a clear quest interaction. Legacy eligibility should appear on the next appropriate visit, with no requirement to repeat old milestones.
4. Use an explicit project sequence—survey, parts, monster-assisted work, test, launch—with visible ship changes and checkpointed steps. Existing daily town repairs may continue independently. Deliveries should be repeat-safe and interrupted cutscenes resumable.
5. Keep Chapter One accessible and allow a safe return to the home/stable/desk/cooking ecosystem. Use the three existing party members; new crew abilities should extend routes rather than replace or delete old companions.
6. Define separate18-species rosters and authored1–4-star distributions for the space and sea journeys, each with its own sequence of destinations, NPC motivations and final boss. These are future design requirements, not content hidden in today's code. Continue the search for Gondwanaland without revealing that a shared home is being built through the journey.

## Save, species and region constraints

- `core/hearthwild.hpp`: State schema5,13,888 bytes; Monster128 bytes; resident roster64, party3, lineage warm cache64; species22, catalog capacity24. **36 additional species means58 global species. The current State cannot hold that catalog.** Increasing `kSpeciesCount` alone causes out-of-bounds catalog/ownership access and invalid saves.
- Preserve persistent species IDs0–21. Allocate global IDs22–39 to the18 space species and40–57 to the18 sea species. Both branch builds should know the same registry; using the same IDs for different boy/girl species would corrupt trades and ancestry. A catalog capacity64 leaves modest future room. Catalog/ownership expansion24→64 alone adds approximately360 bytes before other new fields.
- A clean State6 migration is preferable to hiding this expansion in padding. Freeze the exact released State5 layout in a legacy header and add its decoder/importer, including all old IDs, catalog stage bits, ownership counts, RNG/time anchors, current battle/event, nursery/eggs and archive head. Keep Monster128 and archive pet format3 if no new per-monster fields are necessary; `FamilyNode.species` already uses an8-bit ID.
- `main/app_main.cpp::loadGame` currently activates journal schema3 in `game_save/hearthwild_v3`; older banks are `hearthwild_v2` and `hearthwild`. It refuses silent rewind after activation. A new migration bank/namespace should preserve the released v3 roots and matching profile records until the new state is verified. Retain failure recovery rather than treating migration errors as permission to create a fresh game.
- Profile codec versions1–11 support192/200/280-byte payloads. Avatar is already persisted. Some v11 reserved bytes are explicitly required to be zero; do not silently put new story flags there. Either put campaign branch/region/project fields into State6, or introduce a validated profile version and stage it with the game root. `runtime/paired_sidecar.hpp` provides three slots and a2048-byte payload limit; profiles are bound to the full State root identity.
- `World` embeds81-cell explored/visited/find/tap arrays and3-town flags; validators reject x/y outside0..8. Tile lookup, encounter pools, quests, Zoom, map UI and away simulation assume the single map. Add stable region IDs and region-aware lookup. Preserve the entire Chapter One map, and persist each new region's exploration independently. Compact bitsets for new exploration avoid multiplying324-byte legacy World arrays for every destination.
- State has a deliberate16KiB native-size bound; journal transport allows64KiB but that does not remove native scratch/memory constraints. Keep regional definitions static/content data and persist only progress. A large count of complete maps/towns requires deliberate storage design rather than enlarging arrays blindly.
- `speciesStars` currently returns4 for **every species ID>=19**. Replace this with explicit per-species star data before appending new1–4-star monsters. Extend all species-indexed natural spell plans, two-passive plans, encounter habitat/time pools, combat roles, travel skills, Dex/flavor data and rendering tables; omitted array rows can silently default to the wrong behavior.
- Spells currently use a32-bit `SpellMask` with31 entries. Several validators form `(1u << spellCount) - 1`, so even raising the count to32 needs a safe mask fix. Reuse and balance current effects for initial campaign species, or explicitly version/widen spell memory, Link payloads and archive pet formats before adding many spells.
- Breeding recipes/hints currently use15 entries and a16-bit hint mask. NPC knowledge uses a64-bit word, with high bits52–63 already used by opening answers/progress. New campaign journals and breeding formulas need expanded/versioned storage, not collisions with existing bits.
- `runtime/link_runtime.hpp` requires protocol1, content version125, identical species count, spell count and Monster ABI. A58-species watch will reject a22-species peer today. Keep a shared registry across genders and introduce a clear compatible-content handshake; never allow an old peer to misinterpret a new species.

## SD and release constraints

- Existing734 content-addressed art entries must remain byte-identical with stable IDs. `tools/build_graphics_store.py` currently assigns old tables then appends mounted IDs609–734. Inserting new monster arrays into the earlier reversed array loops can renumber released assets. Add a separate Chapter Two table after734 or introduce a tested stable-ID ledger.
- `runtime/graphics_store.hpp`:4096 entries, maximum1MiB per decoded asset.36 species ×3 growth stages ×5 moods is540 base frames. If all36 ride, two heroes add216 unified mounted frames. That is roughly756 new sprite entries before scenery/effects, below the index limit; actual art scope still needs approval.
- `ui/asset_codec.hpp::runtime_bitmap_budget` currently derives from total bitmap catalog size. Do not let adding a large catalog implicitly permit more decoded RAM than the watch has. Use a fixed physical budget and scene-safe cache eviction; preload only active assets and perform no SD reads during animation.
- Essential region/quest state and saves should remain internal. SD carries artwork/audio. Missing or interrupted asset downloads must produce a usable fallback/retry flow rather than trapping an existing save at a blank loading screen. Prepare each campaign's required asset subset before enabling launch.
- Keep the existing card-free track unchanged unless the owner explicitly requests otherwise. Do not flash/build/publish Chapter Two while the current135 watch operation is active. An isolated development worktree is appropriate once the design and migration plan are accepted.

## Required qualification before a future release

Use frozen v1–v5 save fixtures, both hero branches, early/mid/late Chapter One progress, no-longer-resident offspring/parents, legacy Link-only profiles, pending egg/goodbye/recruit/battle/spell choices, save interruption and OTA rollback. Verify old exploration, inventory, party health, family history and credentials survive. Prove ship deliveries/rewards cannot duplicate, regions return safely, new species stay globally stable across Link peers, and missing-card/partial-download recovery works. Refresh strategy/quick-start guides only alongside implemented content and mark future plans clearly.


## Later expedition decisions that supersede earlier travel wording

The ship carries one monster per crossing. The initial new region has its own fog map and a fixed landing base; other Chapter One monsters stay home. Party size after local recruitment remains three. The player keeps the existing shared inventory and gold and can return home anytime from the landing base. Clearing the first new area/town grants the permanent, offline Magic Stable for own-monster transfers between Hearth and the new base. Transfer moves a stable EntityId and its unchanged data; it does not copy monsters. Keep the initial local care/storage facility distinct from the cross-world upgrade. Ship capacity stays one even after the stable is unlocked.

Persist monster base assignment for resident and archived pets, local party choices, the first-area completion flag and the Magic Stable unlock in the migrated state. Shared bag/gold must not be duplicated into two independently spendable wallets. Magic transfer must be transactional with paired game/profile/archive roots. It must survive interruption without a lost or duplicated monster.

Ship component searches use dedicated quest IDs/collected bits, not ordinary tileFinds flags. Previously explored tiles and prior one-time item finds must not block required components. A collected part is a permanent Story item until fitted; fitting and milestone progress commit together. Map pins clear after collection. Full region terrain remains under fog until explored, even when a quest supplies a target marker.


The Magic Stable unlock bundles own-monster cross-world transfers, local breeding/nursery and egg blessings after first-area completion. Reuse the existing free per-egg daily blessing bookkeeping; migrating or transferring an egg must not clear its already-used daily attempt. Breeding eligibility considers local availability, and parent movement/consumption, offspring creation, inherited memories and family archive roots must remain one safe transaction.

Chapter Two needs explicit regional encounter budgets stronger than Chapter One, including the one-companion pre-stable opening and higher danger deeper inland. Do not implement this solely through the old ID>=19 four-star shortcut or an unrestricted party-matching loop. Preserve the selected companion's real progress, the authored 1–4-star distribution and normal captured/boss-recruit statistics.


## Rare offspring and shared SSR additions

The new non-boss3/4-star species are produced only by the ten approved direct-Chapter-One-parent formulas. Orrastra and Thaloryn remain catchable discovery exceptions. Guard every breeding preview/commit, including Link, against the old default child=firstParent fallback cloning a rare species without an approved recipe. The two later recipes need unrelated Hushmallow/Aurorook families; do not relax ancestry protection.

Append one SSR at ID58, bringing the shared registry to59species. It is5stars and has3growthforms, separate from the36 route species. It can only be produced by Nightsail+Aurellume in a real cross-route boy/girl Link session, with one egg per player. Regular breeding and SSR-parent fallback cannot create it. Negotiate persisted campaign branch, compatible content and ancestry-origin identity through Link; currentHello has no campaign branch. Keep normal parent eligibility/consumption and atomic two-egg settlement.

Five-star rarity needs an explicit stat potential entry: currentcalculatedStats targets[5] access would exceed its4-star table. Normalstatcap100 and perfect-IV metadata remain separate. Goldstars/goldeneggs requireactualperfectIVs; SSRstatusalone cannot set them.

Three repair quests per route replace the previous five-quest layout. Each has one map-salvage component and a visible installation milestone; QuestThree includes its controlled trial. No additional fourth test quest or automatic weekly timer.
