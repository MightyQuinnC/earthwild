#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
out="${HEARTHWILD_TEST_OUTPUT:-$(mktemp -d -t hearthwild-tests)}"
mkdir -p "$out"
cd "$root"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined tests/side_buttons_tests.cpp -o "$out/side-buttons-tests"
"$out/side-buttons-tests"
python3 tests/side_button_driver_tests.py
python3 tests/test_browser_migration.py
bash tools/test_chapter_two.sh
for suite in spell_memory tactical_battle shop_sell party_xp sandsting pickpocket; do
 clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore "tests/${suite}_tests.cpp" core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp -o "$out/$suite"
 "$out/$suite"
done
clang++ -std=c++17 -Wall -Wextra -Werror tests/device_memory_tests.cpp -o "$out/device-memory-tests"
"$out/device-memory-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -Icore -Iruntime tests/town_rebuilding_tests.cpp core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp -o "$out/town-rebuilding-tests"
"$out/town-rebuilding-tests"
python3 tools/check_release_identity.py
python3 tests/release_identity_tests.py
python3 tests/touch_wake_driver_tests.py
python3 tests/haptic_driver_tests.py
python3 tests/event_feedback_tests.py
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined tests/kitchen_ding_tests.cpp -o "$out/kitchen-ding-tests"
"$out/kitchen-ding-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined tests/title_song_tests.cpp -o "$out/title-song-tests"
"$out/title-song-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror tests/touch_wake_tests.cpp -o "$out/touch-wake-tests"
"$out/touch-wake-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore tests/monster_voice_tests.cpp core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp -o "$out/monster-voice-tests"
"$out/monster-voice-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/overnight_sleep_tests.cpp -o "$out/overnight-sleep-tests"
"$out/overnight-sleep-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/platform_clock.cpp runtime/save_journal.cpp tests/bond_gift_tests.cpp -o "$out/bond-gift-tests"
"$out/bond-gift-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/archive_transaction.cpp runtime/save_journal.cpp tests/breeding_eggs_tests.cpp -o "$out/breeding-eggs-tests"
"$out/breeding-eggs-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/paired_sidecar.cpp runtime/platform_clock.cpp runtime/platform_store.cpp tests/nythera_migration_tests.cpp -o "$out/nythera-migration-tests"
"$out/nythera-migration-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/away_trail.cpp tests/traveler_shop_tests.cpp -o "$out/traveler-shop-tests"
"$out/traveler-shop-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined tests/motion_fifo_tests.cpp runtime/step_detector.cpp -o "$out/motion-fifo-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined tests/motion_recovery_tests.cpp runtime/step_detector.cpp -o "$out/motion-recovery-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/three_spell_tests.cpp -o "$out/three-spell-tests"
"$out/three-spell-tests"
"$out/motion-recovery-tests"
"$out/motion-fifo-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/group_sleep_ko_tests.cpp -o "$out/group-sleep-ko-tests"
"$out/group-sleep-ko-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/platform_clock.cpp runtime/save_journal.cpp tests/bond_time_tests.cpp -o "$out/bond-time-tests"
"$out/bond-time-tests"
clang++ -std=c++17 -Wall -Wextra -Werror tests/sky_light_tests.cpp -o "$out/sky-light-tests"
"$out/sky-light-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/inn_recovery_tests.cpp -o "$out/inn-recovery-tests"
"$out/inn-recovery-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/platform_clock.cpp tests/trail_cookbook_waking_tests.cpp -o "$out/trail-cookbook-waking-tests"
"$out/trail-cookbook-waking-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/care_meter_tests.cpp -o "$out/care-meter-tests"
"$out/care-meter-tests"
clang++ -std=c++17 -Wall -Wextra -Werror tests/idle_motion_screen_tests.cpp -o "$out/idle-motion-screen-tests"
"$out/idle-motion-screen-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/platform_clock.cpp tests/pip_food_tests.cpp -o "$out/pip-food-tests"
"$out/pip-food-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/platform_clock.cpp tests/opening_recipe_tests.cpp -o "$out/opening-recipe-tests"
"$out/opening-recipe-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -Itests/reset-fakes runtime/factory_reset.cpp tests/factory_reset_tests.cpp -o "$out/factory-reset-tests"
"$out/factory-reset-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/zoom_travel_tests.cpp -o "$out/zoom-travel-tests"
"$out/zoom-travel-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/first_recruitment_tests.cpp -o "$out/first-recruitment-tests"
"$out/first-recruitment-tests"
python3 tests/browser_build_tests.py
python3 tests/mood_manifest_tests.py
python3 tests/watch_partition_tests.py
python3 tests/audio_power_tests.py
python3 tests/usb_power_policy_tests.py
python3 tests/radio_power_tests.py
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/wifi_session_tests.cpp -o "$out/wifi-session-tests"
"$out/wifi-session-tests"
python3 tests/link_radio_shutdown_tests.py
clang++ -std=c++17 -Wall -Wextra -Werror tests/link_session_tests.cpp -o "$out/link-session-tests"
"$out/link-session-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -Itests/power-fakes runtime/power_mode.cpp tests/power_mode_tests.cpp -o "$out/power-mode-tests"
"$out/power-mode-tests"
"$out/power-mode-tests" fail
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/away_trail.cpp tests/encounter_spacing_tests.cpp -o "$out/encounter-spacing-tests"
"$out/encounter-spacing-tests"
clang++ -std=c++17 -Wall -Wextra -Werror tests/wifi_retry_tests.cpp -o "$out/wifi-retry-tests"
"$out/wifi-retry-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/archive_transaction.cpp runtime/save_journal.cpp runtime/platform_clock.cpp tests/birthday_memory_tests.cpp -o "$out/birthday-memory-tests"
"$out/birthday-memory-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/save_journal.cpp tests/autosave_policy_tests.cpp -o "$out/autosave-policy-tests"
"$out/autosave-policy-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/pet_conversation_tests.cpp -o "$out/pet-conversation-tests"
"$out/pet-conversation-tests"
sh core/test.sh
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/guardian_rematch_tests.cpp -o "$out/guardian-rematch-tests"
"$out/guardian-rematch-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/combat_progression_tests.cpp -o "$out/combat-progression-tests"
"$out/combat-progression-tests"
sh nearby/test.sh
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined runtime/save_journal.cpp runtime/step_detector.cpp tests/runtime_tests.cpp -o "$out/runtime-tests"
"$out/runtime-tests"
clang++ -std=c++17 -pthread -Wall -Wextra -Werror -fsanitize=undefined runtime/step_detector.cpp tests/step_inbox_tests.cpp -o "$out/step-inbox-tests"
"$out/step-inbox-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -pthread -Icore -Iruntime tests/update_activity_tests.cpp core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/platform_clock.cpp runtime/save_journal.cpp -o "$out/update-activity-tests"
"$out/update-activity-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -Itests/nvs-fakes runtime/nvs_store.cpp tests/nvs_store_tests.cpp -o "$out/nvs-store-tests"
"$out/nvs-store-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -Itests/archive-nvs-fakes runtime/archive_blobs.cpp runtime/nvs_archive.cpp tests/nvs_archive_tests.cpp -o "$out/nvs-archive-tests"
"$out/nvs-archive-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined core/family_archive.cpp runtime/archive_blobs.cpp tests/family_archive_tests.cpp -o "$out/family-archive-tests"
"$out/family-archive-tests"
browser_node="${EARTHWILD_NODE:-$(command -v node || true)}"
if [[ -z "$browser_node" && -x "$HOME/.cache/earthwild-wasm/emsdk/node/24.19.0_64bit/bin/node" ]]; then
  browser_node="$HOME/.cache/earthwild-wasm/emsdk/node/24.19.0_64bit/bin/node"
fi
if [[ -n "$browser_node" ]]; then
  "$browser_node" tests/reset_storage_tests.mjs
  "$browser_node" tests/browser_archive_tests.mjs
  "$browser_node" tests/phone_shell_tests.mjs
  "$browser_node" tests/battle_sound_tests.mjs
  "$browser_node" tests/title_song_browser_tests.mjs
  "$browser_node" tests/birthday_export_tests.mjs
else
  printf 'Browser archive tests require Node; set EARTHWILD_NODE to run them.\n'
fi
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp tests/game_journal_tests.cpp -o "$out/game-journal-tests"
"$out/game-journal-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp tests/save_migration_tests.cpp -o "$out/save-migration-tests"
"$out/save-migration-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/archive_transaction.cpp tests/archive_transaction_tests.cpp -o "$out/archive-transaction-tests"
"$out/archive-transaction-tests"
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/paired_sidecar.cpp tests/paired_sidecar_tests.cpp -o "$out/paired-sidecar-tests"
"$out/paired-sidecar-tests"
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/platform_clock.cpp tests/platform_clock_tests.cpp -o "$out/platform-clock-tests"
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/platform_clock.cpp tests/discovery_hint_tests.cpp -o "$out/discovery-hint-tests"
"$out/platform-clock-tests"
"$out/discovery-hint-tests"
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/platform_clock.cpp tests/daily_step_tests.cpp -o "$out/daily-step-tests"
"$out/daily-step-tests"
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/platform_clock.cpp tests/home_supplies_tests.cpp -o "$out/home-supplies-tests"
"$out/home-supplies-tests"
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/save_journal.cpp runtime/platform_clock.cpp tests/field_recovery_tests.cpp -o "$out/field-recovery-tests"
"$out/field-recovery-tests"
python3 tests/timezone_reference_tests.py "$out/platform-clock-tests"

clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/paired_sidecar.cpp runtime/platform_clock.cpp runtime/platform_store.cpp tests/platform_store_tests.cpp -o "$out/platform-store-tests"
"$out/platform-store-tests"
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Itests/birthday-capture-fakes -Icore -Iui tests/birthday_capture_tests.cpp -o "$out/birthday-capture-tests"
"$out/birthday-capture-tests"
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime -Iui core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/save_journal.cpp runtime/platform_clock.cpp runtime/player_settings.cpp tests/player_settings_tests.cpp -o "$out/player-settings-tests"
"$out/player-settings-tests"
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Itests/nvs-fakes -Icore runtime/nvs_platform.cpp tests/nvs_platform_tests.cpp -o "$out/nvs-platform-tests"
"$out/nvs-platform-tests"

for test in encounter_contact dex_stage arena_progression battle_turn_budget link_battle link_trade link_multiplayer; do
 clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/archive_transaction.cpp runtime/save_journal.cpp "tests/${test}_tests.cpp" -o "$out/${test}-tests"
 "$out/${test}-tests"
done

clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/platform_clock.cpp runtime/save_journal.cpp tests/link_story_tests.cpp -o "$out/link-story-tests"
"$out/link-story-tests"

for name in state5_migration silverdrop_breeding silverdrop_combat; do
 clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/archive_blobs.cpp runtime/archive_transaction.cpp runtime/save_journal.cpp tests/${name}_tests.cpp -o "$out/${name}-tests"
 "$out/${name}-tests"
done

for name in wild_stage stable_xp affection_pacing; do
 clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/${name}_tests.cpp -o "$out/${name}-tests"
 "$out/${name}-tests"
done

python3 tests/graphics_http_tests.py
clang++ -std=c++17 -Wall -Wextra -Werror tests/update_track_tests.cpp -o "$out/update-track-tests"
"$out/update-track-tests"
clang++ -std=c++17 -Wall -Wextra -Werror -Icore tests/town_routes_tests.cpp -o "$out/town-routes-tests"
"$out/town-routes-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/coastal_map_tests.cpp -o "$out/coastal-map-tests"
"$out/coastal-map-tests"
clang++ -std=c++17 -Wall -Wextra -Werror tests/night_update_policy_tests.cpp -o "$out/night-update-policy-tests"
"$out/night-update-policy-tests"
python3 tests/update_manifest_cache_tests.py

clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime tests/item_catalog_tests.cpp runtime/platform_clock.cpp runtime/save_journal.cpp runtime/archive_blobs.cpp core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp -o "$out/item-catalog-tests"
"$out/item-catalog-tests"

clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore tests/species_balance_tests.cpp core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp -o "$out/species-balance-tests"
"$out/species-balance-tests"

for name in ride_travel habitat_pools ride_speed; do
 clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp tests/${name}_tests.cpp -o "$out/${name}-tests"
 "$out/${name}-tests"
done
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/platform_clock.cpp runtime/save_journal.cpp tests/riding_profile_tests.cpp -o "$out/riding-profile-tests"
"$out/riding-profile-tests"
python3 tests/repair_preflight_tests.py
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Iruntime tests/graphics_store_tests.cpp runtime/graphics_store.cpp runtime/save_journal.cpp -o "$out/graphics-store-tests"
"$out/graphics-store-tests"

# Stability129: allocation pressure, extended gameplay and streaming verification.
for name in item_memory step_items boost_step_migration; do
 clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined -Icore -Iruntime tests/${name}_tests.cpp core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/platform_clock.cpp runtime/save_journal.cpp -o "$out/${name}-tests"
 "$out/${name}-tests"
done
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -Icore tests/stability_soak_tests.cpp core/hearthwild.cpp core/chapter_two.cpp core/family_archive.cpp runtime/save_journal.cpp -o "$out/stability-soak-tests"
"$out/stability-soak-tests"
python3 tests/voice_async_tests.py
python3 tests/voice_intent_tests.py
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined tests/payload_hash_stream_tests.cpp runtime/save_journal.cpp runtime/graphics_store.cpp -o "$out/payload-hash-stream-tests"
"$out/payload-hash-stream-tests"
clang++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=undefined tests/wifi_profiles_tests.cpp -o "$out/wifi-profiles-tests"
"$out/wifi-profiles-tests"

python3 tools/test_graphics_recovery.py

python3 tests/chapter_two_assets_tests.py
