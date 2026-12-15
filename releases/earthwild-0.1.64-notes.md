# EarthWild 0.1.64 — Monster care and affection

Monster information has separate Stats, Care and Skills pages. Swipe sideways between them; up/down switches team monsters while retaining the information page. Existing rename, lineage, spell management and compatibility remain available.

Care shows six positive 0–100 bars: Hunger (fed), Playtime, Talking, Walking, Bath and Affection toward you. Full is good: hunger/play show satisfaction rather than unmet need. Feeding, play and bathing use existing needs and cleanliness; talking adds 20 satisfaction and actual walking adds one per 30 steps to awake, healthy party monsters. Talking and walking satisfaction gradually decline during awake time, and freeze during sleep/hibernation. Existing affection and care bonuses are retained.

New talking/walking meters start at neutral 50 for existing monsters. Their values persist within tagged unused high bytes of existing care timer fields, retaining minute counters in the low bytes. Monster and State sizes and save version 3 are unchanged. Old untagged saves load without mutation or invented historical activity. Existing monsters, names, inventory, lineage, progress, needs and affection are preserved.

Validation: full host suite including save/lineage/archive, calendar and recovery regressions; dedicated positive-care, decay, action and legacy timer tests; native LVGL watch-fit pages, team switching, finite back navigation and read-only state tests; existing adventure/watch UI regressions; native watch206 and WebAssembly builds. Physical watch interaction confirmation follows OTA installation.
