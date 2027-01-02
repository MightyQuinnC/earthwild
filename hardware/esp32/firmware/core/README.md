# Earthwild portable native core

This is the C++17 rules implementation, not the board driver or browser engine.
Its resident rules use fixed arrays, integer arithmetic, deterministic xorshift RNG,
and no operating-system APIs. The archive codec uses bounded batch buffers and
growing iterative ancestry frontiers (ESP32 PSRAM) rather than a depth-limited tree. It includes one playable chapter:
20 species, one Baby Dewdrop starter, care, travel, turn-based combat, recruiting,
three town guardians, rebuilding, repeatable quests, an Arena, and breeding.
The original thirteen species are followed by six advanced breed-only species
and the secret unicorn Wishmane, unlocked through an unrelated family pairing.

Run the host checks with:

```sh
sh hardware/esp32/firmware/core/test.sh
```

Compile `hearthwild.cpp`, `family_archive.cpp`, and the raw archive-store adapter
into the application, and include `hearthwild.hpp`.
Static catalog strings are process-lifetime pointers; the saved `State` contains
no pointers. `sizeof(State)` is bounded below 16 KiB (13,848 bytes on the host
toolchain at this revision). Validate loaded bytes before accessing their array
indices. `State.version`, `State.bytes`, semantic validation, and CRC detect
incompatible/corrupt records. The board/storage layer must still provide atomic
checkpoints, migrations, step-receipt deduplication, and RTC validity handling.
Raw POD bytes are this build's save ABI, not a cross-platform trade format.

The six combat stats share an actual maximum of `kStatCap` (100): maximum HP,
maximum MP, attack, defense, magic, and speed. Experience level has a separate
maximum of 100; growth age remains Baby, Young, and Adult for care and breeding.
`stats(monster)` retains the existing species, growth, level, and grade
calculation, then applies passive
bonuses and caps the result. This is a rules limit, not just a shortened display
bar. Current HP/MP, capped recovery, sleep, and opponent combat values use the
same cap. Ordinary Attack uses attack versus defense; spell damage, healing,
shield power, and MP cost are fixed definitions and never scale with level,
Magic, HP, or passives. Kindheart boosts medicine items by 20%, not spell
healing. XP, gold, walking, and other progression counters are not limited to 100.

Current saves use **version 3** (13,848 bytes; 128-byte monsters) for 64-bit
identities, a committed archive head, total owned species counts, and a resident
care cache. The six active spell slots and randomized learning schedules remain.
`legacy_v1.hpp` freezes the original 9,536-byte, 96-byte-monster format, including
its 19-species, 13-recipe, level-30, and four-active-spell bounds.
`legacy_v2.hpp` freezes released 0.1.7's 10,568-byte, 112-byte-monster format.
Both version and exact byte count select a format; old bounds never widen.

Load adapters pass `validateStatePayload(bytes, size)` to their journal loader,
then call `importStatePayload(bytes, size, destination)` **before** advancing time,
running actions, or initializing the UI. These boot-only, non-reentrant APIs use
a frozen-format scratch union plus the current record (24,416 bytes), placed in ESP32 PSRAM
rather than on the main task stack. Version-1 CRC, ancestry, ownership, original four-spell bounds,
and old stat bounds are checked before any translation. Version-2 input uses
its original strict schema validation before widening identities and translating
lineage references. Legacy family generation is reconstructed independently of
breeding stat grade, and migration consumes no RNG. Corrupt data is rejected without changing the live
destination or original source bytes.

Migration preserves all four old active spells in order, infers their natural
versus inherited category from the historical six-spell species plan, retains
forgotten-history source and pending choices, and derives the new learning
schedule from original IDs/lineage/RNG without consuming global RNG. Old learned
spells are grandfathered even before a new scheduled threshold. Newly crossed
unknown thresholds queue rather than replace old choices. It lowers HP/MP and sleep baselines only when above the
new maximum, plus legacy opponent HP/maximum HP/MP above 100. It never heals,
advances RNG, or resets inventory, family, clocks, party, growth ceremonies, or
an in-progress battle. `Changed` means the resealed record must be durably saved
into the separate version-3 bank and activated before gameplay. Keep both old
version-1 and version-2 banks immutable for firmware rollback; the board/browser adapters own
that commit protocol. Valid current records remain byte-identical and request
no extra migration write. `validateState` remains strict for every new save.

## Driving the core

`createGame(seed, localWallMinute)` makes exactly one Baby with zero spells.
Free Attack remains available while its first natural spell is still unknown. The caller supplies
local wall minutes for the pet schedule and monotonic elapsed seconds for battle
deadlines. `advanceTime` accepts at most seven days per call, rejects backwards
time, and never invents walking. A board that was fully off must not invent
sleep/walking history; the board layer decides which elapsed interval is valid.

`addSteps(state, newAcceptedSteps)` credits genuinely new sensor steps once.
Every 300 steps banks one encounter ticket and supplies. Outdoors, the team
walks in its last selected direction, one tile per 300 steps. Town interiors,
camp, a pending encounter, all-sleeping parties, and a two-second pet interaction
pause movement while still banking earned step rewards. Directional bounds and
family gates prevent invalid travel. First two guardian victories open the third
town; meeting its breeder unlocks breeding before defeating its guardian.

Every mutating API returns a bounded `Result`: error, event flags, optional new
monster ID/count, and a short message. Successful actions reseal the state.
Invalid actions leave it untouched. A failed *eligible* nesting visit is a
successful state-changing action: its food cost and RNG advance are saved, but
there is no baby or permanent pairing. `Born` distinguishes an actual birth.

### Action arguments

| Action | Arguments |
| --- | --- |
| Feed, Play, Wash, Train, GrowthTreat, Sleep, Wake | `a` monster array index |
| Rest | Alias for early Sleep; no instant healing |
| SetDirection | `a` Direction enum value, N/E/S/W = 0/1/2/3 |
| SetCamp | `a` boolean |
| SetParty | `a` trail slot 0–2; `b` monster array index or `kNoIndex` to remove |
| SetHibernation | `a` monster array index, `b` boolean; only at Home |
| EnterTown, LeaveTown, VisitBreeder, ChallengeGuardian, Arena | No arguments; location checked |
| StartEncounter | Spend one banked ticket; a wild fight or explicit-choice event |
| InteractEvent | Claim cache/clue or finish visiting merchant |
| ChooseCommands | Cancel the waiting fight's automatic deadline without taking a turn |
| Attack | `a` party position |
| CastSpell | `a` party position; `b` known Spell enum value |
| BattleTreat | `a` treat tier 0/1/2; `b` acting party position |
| BattleMedicine, BattleEther | `a` acting party position; `b` target party position |
| Run | Attempt retreat before submitting any commands this round |
| Recruit, DeclineRecruit | Resolve or dismiss the completed encounter |
| AckRecruit | Dismiss the durable welcome after a monster actually joins |
| LearnSpell | `a` monster index, `b` pending/history Spell, `c` absolute same-category active slot to replace, or `kNoIndex` to append |
| AcknowledgeGrowth | `a` monster index, `b` growth stage whose ceremony finished |
| Breed | `a`,`b` parent indices; auto-selects eligible inherited spells only if they fit, otherwise requests explicit choices |
| CourtshipGift | `a`,`b` parent indices, at Home or camp |
| BuyFood, BuyMedicine, BuyGift | No arguments; current physical shop or explicit merchant must stock the item |
| BuyEther | Restore magic supply stock for 18 gold; first sold in relit Lanternford |
| UseMedicine, UseEther | `a` owned monster index; consume inventory at Home/camp/inn |
| BuyTreat | `a` tier 0/1/2 |
| RestoreTown | No arguments; relit current town with listed materials |
| AcceptQuest, ClaimQuest | `a` town index 0 Lanternford / 1 Copperbell / 2 Mossmarket |
| SetSleepSchedule | `a` bedtime and `b` wake time, local minutes after midnight |
| SetSound | `a` boolean |
| PetTap | `a` active monster index; bounded find per visited tile |
| Zoom | `a` destination tile index `y*9+x`, visited beacon/home/relit town |

### Shop stock and location

`shopOffer(state, ShopItem)` exposes the same names, prices, and availability
used by the Buy actions. The UI must use these offers rather than a second price
table. Queries never mutate a save. An unavailable item, insufficient gold, full
stack, or invalid treat tier rejects without consuming gold or changing RNG.

| Physical shop | Available stock (gold per item) |
| --- | --- |
| Hearth, the starting home town | Food 8, Meat 12, Medicine 15 |
| Relit Lanternford | Hearth stock, plus Ether 18 |
| Relit Copperbell | Lanternford stock, plus Fine treat 30 and Courtship gift 15 |
| Relit Mossmarket | Copperbell stock, plus Star treat 60 |

Town shopping requires being inside that town after defeating its guardian.
Standing on an unopened town entrance, ordinary trail camps, and dark towns are
not shops. The physical Hearth store uses the existing `atHome` location gate.
Explicit wandering merchants remain available as random encounters; they carry
basic stock plus rare tiers unlocked by the highest relit town. Merchant
purchases are deliberate and leave the encounter open until the player leaves.
Caches and clue encounters never become remote shops. Staple prices stay stable;
farther towns introduce the more powerful, more expensive treat tiers.

Monster IDs and lineage IDs remain stable; party slots reference monster array
indices. There are 64 resident care slots and three active team slots. Total
collection and pedigree depth have no gameplay cap: hibernating companions can
move to the growable cold stable archive while staying owned. Team changes
and hibernation changes happen at Home. New recruits/babies enter the stable,
not the current trail team. Hibernating ownership still counts for recruitment
duplication penalties and family relationships.

## Persistent family archive and cold stable

`State.lineage` is a 64-entry resident cache, not a limit on ancestry. Every birth
gets a permanent 64-bit identity, two parent identities, and true generation
`1 + max(parent generations)` (founders are generation 1). Parents and lifelong
partners remain in the collection. Breeding stat grade still caps at 10 and is
never substituted for family depth. Shared ancestors are checked exactly across
the committed archive, iteratively; unavailable or corrupt ancestors fail closed.

The `FamilyArchive` codec stores immutable linked batches, at most eight typed
records / 4 KiB each, over the runtime's durable blob store. Births must be emitted
in ascending identity order. It authenticates UUID, exact head, batch CRC, parent
references, and generation. A State references one exact committed prefix; an
uncommitted append is invisible. The native backend has finite flash capacity:
storage-full is an explicit failure, never an excuse to truncate old ancestors.

For a new/imported game, page `initialArchiveBatch` from cursor zero until done.
For each candidate action, page `archiveDeltaBatch(before, candidate, ...)`. Append
and read back every batch first, seal the candidate with the final staged head,
then durably journal State3 and publish it. Any failure preserves the old State,
food, RNG, pairing, ownership, and old head. Runtime owns that transaction boundary.
Pass the committed `FamilyArchive` to `act`, `breed`, and `addSteps` when a head
exists. No core action writes storage itself.
Call `validateFamilyState` on accepted version-3 loads and after staging a head
before journaling. It authenticates the entire exact prefix in one streaming
pass, checks resident canonical ancestry and lifetime partners, and compares
all species ownership totals including cold pets. Its bounded batch scratch is
in ESP32 PSRAM, not the caller task stack; invoke under the game lock.

At Home, `coldArchive` removes only an explicitly hibernating non-team resident;
it preserves total ownership and its full monster snapshot. A single candidate
may first set hibernation and then archive it. `restoreCold` inserts the older
identity in order, adjusts resident party indices, preserves frozen needs and
spells, and leaves hibernation on until the player deliberately wakes it. It
never adds duplicate ownership. The 96 pair-bond entries are a warm cache: evicted
and cold-separated bonds are appended as frozen snapshots and reloaded as needed.
Routine warm affection/clock changes stay in the State journal so ordinary pet
care does not fill the permanent family log.

`familyNode`, `parents`, and paged `listChildren`/`listPets` expose the complete
committed pedigree without a UI depth cap. Cold pets continue counting toward
duplicate recruitment penalties; eligible invitations retain at least 1/1000
hidden odds even after many owned copies, so retained parents cannot permanently
exhaust all future unrelated partners.

## Breeding and family

Only an unrelated Adult male and female, together in the trail team at the
Mossmarket breeder, can try. All shared ancestors block a pairing, including
cousins. Parents remain in the collection with reciprocal permanent partner IDs;
each can have only one successful breeding event. Failed eligibility checks do
not spend anything. Valid attempts cost two meals. Fertility is 20% plus 0.75
percentage points per affection point: 20–95%. Affection grows five points per
traveled tile, or twelve per courtship gift. Separation decay begins after 72
awake hours and removes five points per additional awake day; hibernation and
sleep freeze it.

After successful fertility, a separate exact 1/100 roll produces twins. Reserve
two resident nursery spaces before any attempt rolls. Twins share parent
ancestry but have distinct monster and lineage IDs. `breed(..., Inheritance)`
supports explicit choices of up to **three inherited spells and one passive**.
Set `confirmed=true` to submit a deliberate selection, including zero spells;
confirmation never silently falls back to defaults. Parent choices and duplicate
checks happen before food or RNG is consumed. Unconfirmed nonempty selections
return `NeedSpellChoice` without changing the state. Generic pairs preserve the
first parent's species; fourteen explicit recipes override this. Lineage stat
grade increases gradually, capped at 10%.

Each species has three distinct planned natural spell types. They unlock by
experience level, independently of growth age. Each newborn stores three random
learning levels inside its spells' fixed bands: early 3–15, middle 16–45, and late
46–100; rare signatures use 66–100 and Hearthwish uses 90–100. The schedule is
rolled once at birth/recruitment, never on level-up or reload. Multi-level XP
gains grant every crossed threshold. Ordinary species plan three stronger fixed
versions of their original spell role; rare species replace the late type with
one exclusive family signature. Wishmane plans Mend, Ward, and Hearthwish.
The separate inherited category holds up to three selected parental spells, for at most six active spells total and no
duplicates. `naturalSpellMask(species)` exposes the full planned natural set.
`breedingSpellOptions(state,a,b)` predicts the child species and ordered natural
types, and excludes **all three future natural spells** and every exclusive
signature from the parental inheritance candidate mask. Parent unions can exceed
three eligible types; `NeedSpellChoice` requires a deliberate selection rather
than silently truncating that pool. Inherited types keep exactly the same fixed
power and MP cost on a Baby as on either parent; no inherited level gate is added.

`Monster.naturalSpells` marks active natural IDs; `naturalHistory` retains the
source of forgotten or pending natural types, including grandfathered IDs outside
the current plan. The remaining active/history IDs are inherited. All masks use
`SpellMask` (32 bits). Remembered types keep their original category.
`LearnSpell` can append while that category has a free slot,
or replace an absolute slot from the same category. It cannot use a natural slot
to bypass the inherited limit or change a sleeping/hibernating companion.
Passives remain limited to two equipped and one chosen inheritance.

| New breed-only species | Pair |
| --- | --- |
| Lanternoodle | Dewdrop + Wickwyrm |
| Cogglefin | Abacrab + Socktopus |
| Hushmallow | Mossmellow + Bytebat |
| Prismantler | Lanternoodle + Cogglefin |
| Orbitoad | Hushmallow + Turnipunk |
| Aurorook | Prismantler + Orbitoad |
| Wishmane (secret) | Hushmallow + unrelated Aurorook |
| Mossmellow (guardian species) | Dewdrop + Spriggle |
| Bytebat (guardian species) | Wickwyrm + Abacrab |
| Turnipunk (guardian species) | Coalcoat + Socktopus |

The final branches can use entirely separate founder lines. Individual ancestry,
rather than species name, determines whether a pair is related.

## Combat and rewards

Each living awake party member submits one action; then the entire round resolves
in speed order. Every wild fight waits fifteen elapsed seconds unless the player
claims commands. Untouched wild fights resolve automatically with the same rules
and leave an adventure report. Finished wild fights return automatically; only
an actual new recruit pauses for a welcome. Guardians and Arena fights have no deadline.
The 23 fixed spell definitions retain original IDs 0–5, append middle/late
versions 6–17, four family signatures 18–21, and secret Hearthwish 22. Basic
spells have one star, middle/late types two, rare signatures three, and Hearthwish
four. Damage tiers are 24/50/90 for 4/10/22 MP; healing is 24/50/90 for 4/10/20
MP. Shields are fixed 18/35/60 for two rounds; sleep spells always skip at most
one action with three-round control immunity. Hearthwish heals living party
members by a fixed 100 for 40 MP and never revives KO companions. Each rare
monster has one signature among its three natural types; signatures cannot be
inherited. Four passives retain HP/speed/Magic bonuses or medicine-only healing.
Manual casts reject insufficient MP before changing commands. Automatic battles
use actual definition costs, avoid useless full-health healing, and fall back to
free Attack when no known spell is affordable/useful, including zero-spell babies.
Run is a speed-based roll; failure grants an enemy turn, including against a
guardian. Defeat preserves ownership and returns the team safely home.

Treats are consumable turn actions. Three tiers contribute decreasing recruitment
bonuses; additional treats remain usable, while their total bonus saturates.
Recruitment is hidden: species willingness, relative team strength, treats, and
all owned copies matter. The tenth copy has at most a 5/1000 chance. Every first
guardian victory offers a lower-odds Baby recruitment opportunity. Breed-only
species never enter wild pools. Catalog entries are awarded only on ownership.
Common one-star habitat candidates have weight 6, versus weight 2 for two-star
rare candidates. Boss/breed-only three-star species and secret four-star Wishmane
have zero wild weight. Immediate habitat hint pools stay unchanged. Wishmane's
catalog entry is hidden until ownership or its breeding hint (bit 13); the hint
reveals only a silhouette, not a collected entry.

After the opening three encounters, the mix is 65% wild, 15% cache, 12% merchant,
and 8% breeding clue. Noncombat encounters wait for an explicit choice; no merchant
purchase is automatic. Arena rewards cannot satisfy walking/fight quests.
Daily town requests consume supplies, count new accepted steps, or count new wild
victories; accepting and claiming are explicit, and duplicate claims are rejected.
Resource thresholds use cumulative steps, so small sensor batches earn the same
supplies as one large credit. Host coverage includes a full first-chapter journey
using public actions without injected levels/stats, plus a feasible all-species
collection with 32 retained family members, including an unrelated Wishmane branch.

## Sleep

Bedtime and wake time are configurable. Pets get sleepy thirty minutes before
bed. Sleep restores missing HP/MP linearly over six hours and wakes the pet by
eight hours, with no immediate re-sleep until its next bedtime. Early Sleep and
early Wake work; early waking has no mood penalty. Forced sleep outdoors costs
three Bond, while Home/camp/town-inn sleep does not. Hunger and play need remain
separate. All-sleeping teams bank steps and queue fights until awake.

## Boundaries

Host tests exercise rules, not physical pedometer accuracy, power, screen layout,
microphone recognition, speaker volume, BLE ownership, or OTA. This core has no
network transport, automatic NPC conversations, or graphics. Rich minigame input
is owned by the UI; its completed Play action has daily growth limits. Breeding
currently creates babies directly, without the web egg-incubation screen. Town
rebuilding uses a compact shared resource model; web technology crafting and its
full spell catalog are not silently claimed as ported. The board/UI/storage
adapters must integrate and physically validate the rules before device delivery.

State3 integration tests additionally grow a real public-action breeding chain
to generation 207 while retaining 413 owned pets and recycling resident slots.
They cover IDs above 65,535, exact deep kinship, cold restore, 96-bond eviction,
atomic awake-to-cold conversion, frozen released-v2 import, and storage failure.

## 0.1.107: Silverdrop and shop tiers

Species 21 is four-star Silverdrop, an exceptionally evasive northwest-only wild
slime. It shares Dewdrop pixel sheets through a cached silver RGB565 palette.
Wild battles use 3 HP, 25% attack / 10% damage-spell hit rates, at most 1 damage,
20% flee chance on enemy turns, and 2,500 party XP per victory. Invitation chance
is capped at 5/1000, including meat. EnemyFled is a terminal checkpoint, not a
loss or victory. Owned Silverdrop uses normal capped four-star progression.

Dewdrop + Dewdrop produces a Silverdrop egg only when BOTH complete ancestral
families are exclusively Dewdrop and their shortest branch has at least nine
breeding generations: the egg is the tenth. Generic breeding depth is not proof.
Preview, local breeding and Link use verified ancestry; missing local records
block the attempt before spending resources. No new permanent lineage limit.

Lanternford sells only one-star items, including Herb (the existing medicine
inventory ID), Meat and Wing. Copperbell and Mossmarket cap at two stars.
Three/four-star merchandise is exclusive to wandering merchants. Revival seeds
cost 250 gold; Star Roast costs 180. Existing inventory is unchanged.

State5 reserves 24 catalog/count slots for 22 live species and authenticates and
migrates frozen State4 (0.1.106), as well as older formats. Monster, archive pet,
journal bank, save partitions and existing item/species IDs remain unchanged.
Birthday card v3 adds the new portraits while decoding v1/v2 cards unchanged.
Level notifications are transient UI observations, not extra saves: actual
before/after stats, newly learned skills, one existing Growth ding and A/tap/B
navigation after battle/egg/growth scenes finish. Pending Keep/Dump stays intact.
The title's lossless LZSS stream decodes to the approved RGB565 CRC, then releases
its RAM after dismissal. No new music or sprite sheets are added.

## Party experience pool

Walking grants a 6-XP party pool per progressing 300 physical steps; battle victories grant one pool (ordinary wild: 25, guardian: 35, Silverdrop: 2,500, arena: the cup reward). Divide by carried party count, not by participating attackers. Rotate indivisible battle points by persistent battle ID; the walking pool divides exactly for one, two or three companions. Existing recipient eligibility and personal lineage growth multipliers still apply. The stable allowance remains 10% of the original pool per eligible resident, with persistent fractional credit, independent of party size. XP boosts apply to earned shares. No save-layout change.
