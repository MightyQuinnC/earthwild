# Earthwild 0.1.21 notification dots

Bag attention now reflects unread Journal messages only. Monster care alerts belong to the Monster icon and update alerts to Settings, so unrelated needs cannot leave a read message's bag dot stuck on.

A shared care predicate drives the Monster icon, roster entries, stable links and specific care actions: food for hunger, play for attention/low affection, wash for cleanliness, and stats/abilities for pending spells. Hibernating monsters do not raise care alerts. Parent dots clear when their last associated need is resolved; other outstanding needs keep their own dots. Update installation is marked within Updates and clears with the provider's completed availability state. Existing quest completion and persistent Journal read receipts remain.

Native LVGL regression tests passed for message read/reload, separate icon ownership, partial vs complete care resolution, low affection, spell learning, hibernation, update completion, quest claim, fresh quest reports and unchanged State when reading. Phone shell tests and the WebAssembly build passed. No save schema, game data or read-receipt format changed. Direct live browser testing was unavailable.
