# EarthWild 0.1.38 — eligible choices, best fits first

Cooking lists only recipes whose ingredients are in the bag and whose output fits. Recipes producing supplies in shortest stock appear first; ties retain recipe order. Large ingredient review and Cook confirmation remain. No ingredients are consumed by viewing or sorting.

Breeding choices show only awake adult trail companions that have an unrelated opposite-sex eligible mate. Previously paired/bred and hibernating companions are excluded. Missing family archive information fails closed. Mate lists put the strongest existing team bonds first; ties preserve roster order. The core still validates location, unlocks, nesting food, nursery capacity, lineage and inheritance at confirmation.

Bag item targets remain party-only. Full, fully recovered, sleeping or daily-limited targets are omitted where the selected action cannot help. Feeding prioritizes hunger; recovery prioritizes the largest percentage deficit; growth treats prioritize lower bond. Revival lists contain knocked-out companions only. Recovery items retain home/camp/town restrictions. Battle inventory hides empty supplies and recovery items with no eligible target; recovery targets prioritize need. All list commands retain original monster/item/recipe IDs after sorting; stale item and mate selections are rechecked before dispatch. Explicit confirmation and existing atomic saves remain.

No State, Monster, profile or archive schema changes, no reset and no new backup. Existing monsters, lineage, items and settings are retained. Application-only watch update at 0x20000; save and archive partitions are not written by the installer. Hosted browser demo is unchanged.

Validation: native eligibility/capacity/lineage-unavailable/party-target/ranking tests, no mutation during queries, cooking confirmation and exact costs, large-button layout, home/stable navigation and preservation regressions. Watch206 device firmware builds with UI init stack96 bytes; physical startup is recorded separately.
