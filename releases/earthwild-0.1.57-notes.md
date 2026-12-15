# EarthWild 0.1.57 — Fresh-start repair, animated opening and discoveries

## Reset repair
Reset in 0.1.56 could restart during the initial OTA trial and cause the bootloader to roll back to 0.1.55. Reset now marks a pending OTA image valid before committing a reset request or resuming erasure. A failed firmware confirmation refuses reset without erasing. A previously confirmed reset request left pending by that rollback is completed on this update's first boot. Otherwise installation preserves the current game; Reset Game remains an explicit destructive choice.

## Required new-game opening
After Wi-Fi/player/clock setup, new games wake inside the cottage, greet and name their slime on the large keyboard, walk outside, and meet Pip. Animated sprites and a childhood recollection introduce the Gondwanaland legend without revealing the ending. Pip explains the four header and footer controls and demonstrates choosing North. Every stage and naming are checkpointed with the existing State/profile pair; interruption resumes the stage, and existing configured games are not forced into the opening. Travel pauses during the introduction while accepted steps remain credited.

## Pip and guardians
Pip's optional guide covers home, controls, care, rest, kitchen and setting North without explaining boss recruitment, town-unlock order, breeding or the story twist. His one saved daily route hint follows completed guardians: north, east, southwest, then a vague frontier rumor. Repeating a visit does not reroll the day's hint. Guardians provide distinct cheeky food clues after failed/declined invitations; recruitment odds remain hidden and unchanged.

## Cooking discoveries
Trail Stew and Travel Rations are starter recipes. Glazed Meat (the saved Fine Treat tier) and Star Roast (the saved Star Treat tier) are stronger battle foods. Old item quantities and strengths are retained. Glazed Meat uses two Meat, two Dust and two Wood; Star Roast uses two Glazed Meat, four Dust and three Wood. Advanced recipes must first be found in trail caches/clues or learned from the food trader's daily knowledge. The kitchen lists only known, affordable recipes with available bag space, and retains large controls and best-fit ordering. Recipe knowledge survives restart without changing save/profile byte layouts.

## Text navigation
Large text remains. Tapping narrative boxes advances opening/guardian/NPC/notice pages; tutorial and journal text and other paginated panels also support tap-to-next. Existing choice buttons keep their actions. Tapping the last warning page cannot confirm Reset, sleep, a challenge or any other action; explicit controls and B close/cancel remain.

## Validation and preservation
Simulated OTA trial/confirmation/erase failure and interrupted reset; native LVGL opening, controls, mandatory naming, story resume, paginated taps and reset-cancellation safety; Pip progression, profile round trips, discovered recipe gating, exact cooking ingredients and guardian clues; full host/save/profile/archive suites; native watch206 and shared WebAssembly builds. Native opening frames reviewed at 410x502. No connected watch was flashed or reset during development. Owner OTA, fresh-start and real-touch verification remain pending. Version and installed build are both 57.

Opening progress and recipe knowledge use previously unused high knowledge bits, leaving the 192-byte profile, State3, player/archive partitions and all normal save migration paths unchanged. Unrelated live saves are preserved unless an explicit reset was previously confirmed.
