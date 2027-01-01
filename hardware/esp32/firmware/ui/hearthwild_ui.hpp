#pragma once
#include "family_archive.hpp"
#include "../runtime/link_view.hpp"
#include "../runtime/birthday_memory.hpp"
#include "hearthwild.hpp"

// All calls, including callbacks, run on the LVGL thread with the board's LVGL
// lock held. Hooks perform runtime I/O; this renderer never writes flash itself.
namespace hearthwild {
enum class UiCue : unsigned char { Error, Happy, Grumpy, Discovery, Growth, Encounter, Stop, Hit, Fire, Magic, Ice, Heal, Hurt, BanterHappy, BanterNeutral, BanterSad, BanterAngry, BanterSleeping, Blocked, Title, KitchenDone, Zap, Poison, Shield };
enum class UiPetExpression : unsigned char { Happy, Neutral, Sad, Angry, Sleeping };
// UI drafts are committed by runtime beside State3, never serialized by LVGL.
struct UiPlayerSettings {
  std::uint16_t year = 2026;
  std::uint8_t month = 1, day = 1, hour = 8, minute = 0, timeZone = 0;
  bool automaticDst = true;
  std::uint8_t birthdayMonth = 0, birthdayDay = 0;
  std::uint16_t bedMinute = 22 * 60 + 30, wakeMinute = 6 * 60;
  bool soundEnabled = true;
  bool applyDateTime = false;
  unsigned char avatar = 0; // 0 Boy, 1 Girl
  char playerName[20] = "Player";
  unsigned char setupMonth = 0, setupDay = 0; // Original setup date, read-only.
};
struct UiBattery {
  bool available=false, charging=false;
  int percent=-1;
};
struct UiWifiScan {
  struct Row { char ssid[33]{}; signed char signal=0; bool secured=false; } rows[12]{};
  std::uint32_t revision=0; unsigned char count=0; bool scanning=false, failed=false;
};
struct UiWifiStatus {
  bool enabled=false,connecting=false,connected=false;
  signed char signal=0;
  char ssid[33]{},detail[96]{};
};
struct UiWifiSaved {
  struct Row {char ssid[33]{};bool preferred=false,hidden=false,secured=false;} rows[6]{};
  std::uint32_t revision=0;unsigned char count=0;
};
struct UiHooks {
  SpellPlan (*breed_options)(unsigned char,unsigned char) = nullptr;
  bool show_title=false;
  // Native callbacks enqueue actions; the game loop owns state changes.
  bool responsive_input=false;
  std::uint64_t (*monotonic_us)() = nullptr;
  unsigned (*opening_phase)() = nullptr;
  unsigned (*opening_answer)(unsigned phase) = nullptr;
  Result (*opening_next)(unsigned phase,const char* name) = nullptr;
  bool (*recipe_known)(unsigned recipe) = nullptr;
  Result (*reset_game)() = nullptr;
  const char* (*build_version)() = nullptr;
  unsigned (*link_quest_phase)() = nullptr;
  unsigned (*link_lesson)() = nullptr;
  Result (*link_story)(unsigned action) = nullptr;
  const hw::LinkView* (*link_view)()=nullptr;
  bool (*link_action)(unsigned action,unsigned value)=nullptr;
  bool (*link_owned)() = nullptr;
  const char* (*device_info)() = nullptr;
  const char* (*memory_info)(unsigned row) = nullptr;
  unsigned (*town_repair_stage)(unsigned town) = nullptr;
  Result (*rename_pet)(EntityId, const char*) = nullptr;
  Result (*cook_home)(unsigned recipe) = nullptr;
  unsigned (*chest_count)(unsigned item) = nullptr;
  Result (*chest_transfer)(unsigned item,unsigned quantity,bool deposit) = nullptr;
  std::uint64_t (*daily_steps)() = nullptr;
  std::uint64_t (*learned_hints)() = nullptr;
  int (*claim_hint)(unsigned source, unsigned detail) = nullptr;
  Result (*dispatch)(Action) = nullptr;
  unsigned (*catalog_count)(unsigned item) = nullptr;
  Result (*catalog_use)(unsigned item,unsigned monster) = nullptr;
  Result (*catalog_buy)(unsigned item,unsigned quantity) = nullptr;
  Result (*catalog_discard)(unsigned item,unsigned quantity) = nullptr;
  Result (*shop_sell)(unsigned item,unsigned quantity) = nullptr;
  unsigned (*boost_steps)(unsigned)=nullptr;
  bool (*boost_seen)(unsigned)=nullptr;
  EntityId (*ride_monster)()=nullptr;
  Result (*set_ride_monster)(EntityId)=nullptr;
  unsigned (*bond_gift_count)(unsigned tier) = nullptr;
  Result (*buy_bond_gift)(unsigned tier,unsigned quantity) = nullptr;
  Result (*breed)(unsigned char, unsigned char, const Inheritance &) = nullptr;
  void (*set_clock)(unsigned short hour, unsigned short minute) = nullptr;
  void (*wifi_connect)(const char *ssid, const char *password) = nullptr;
  bool (*wifi_join)(const char *ssid, const char *password) = nullptr;
  void (*check_updates)() = nullptr;
  void (*install_update)() = nullptr;
  bool (*update_sd_selected)() = nullptr;
  bool (*update_select_sd)(bool) = nullptr;
  bool (*update_storage_allowed)(bool) = nullptr;
  bool (*update_available)() = nullptr;
  const char *(*network_status)() = nullptr;
  const char *(*update_status)() = nullptr;
  const char *(*artwork_status)() = nullptr;
  bool (*chapter_artwork_ready)() = nullptr;
  bool (*repair_artwork)() = nullptr;
  void (*cue)(UiCue, unsigned char species) = nullptr;
  void (*touch_feedback)() = nullptr; // Legacy adapter slot; intentionally never called.
  void (*display_sleep)() = nullptr;
  unsigned (*display_brightness)() = nullptr;
  Result (*set_display_brightness)(unsigned percent,bool persist) = nullptr;
  void (*add_test_steps)(unsigned steps) = nullptr;
  bool (*nearby_enabled)() = nullptr;
  bool (*nearby_radio_active)() = nullptr;
  void (*nearby_enable)(bool enabled) = nullptr;
  // Read receipts live beside the game save; they never alter portable State.
  std::uint32_t (*journal_read_receipt)() = nullptr;
  void (*journal_mark_read)(std::uint32_t receipt) = nullptr;
  // Providers bind every query to this game's committed UUID and archive head.
  EntityId (*family_root)(unsigned char residentIndex) = nullptr;
  ArchiveStatus (*family_node)(EntityId id, FamilyNode &out) = nullptr;
  ArchiveStatus (*family_children)(EntityId parent, EntityId after, FamilyNode *rows,
                                   unsigned char capacity, unsigned char &count,
                                   bool &more) = nullptr;
  ArchiveStatus (*stable_cold_page)(EntityId after, FamilyNode *rows, unsigned char capacity,
                                    unsigned char &count, bool &more) = nullptr;
  Result (*archive_pet)(unsigned char residentIndex) = nullptr;
  Result (*restore_pet)(EntityId id) = nullptr;
  // Native boards collect Wi-Fi credentials. Browsers use the phone's internet
  // and must never show or submit a router-password form.
  bool wifi_setup_available = false;
  UiWifiStatus (*wifi_status)() = nullptr;
  UiWifiSaved (*wifi_saved_networks)() = nullptr;
  bool (*wifi_set_enabled)(bool) = nullptr;
  bool (*wifi_connect_saved)(unsigned) = nullptr;
  bool (*wifi_forget_saved)(unsigned) = nullptr;
  bool (*wifi_prefer_saved)(unsigned) = nullptr;
  bool (*wifi_save_network)(const char*,const char*,bool hidden,bool preferred) = nullptr;
  bool (*wifi_connected)() = nullptr;
  const char* (*wifi_saved_ssid)() = nullptr;
  bool (*wifi_reconnect)() = nullptr;
  UiBattery (*battery_status)() = nullptr;
  bool (*wifi_scan)() = nullptr;
  UiWifiScan (*wifi_scan_status)() = nullptr;
  unsigned char (*time_zone_count)() = nullptr;
  const char *(*time_zone_name)(unsigned char index) = nullptr;
  bool (*player_settings)(UiPlayerSettings &out) = nullptr;
  Result (*save_player_settings)(const UiPlayerSettings &settings, bool finishSetup) = nullptr;
  bool (*birthday_due)() = nullptr;
  bool (*birthday_card)(unsigned year, hw::BirthdayMemory &out) = nullptr;
  unsigned (*birthday_years)(std::uint16_t *years, unsigned capacity) = nullptr;
  Result (*acknowledge_birthday)() = nullptr;
  Result (*share_birthday_card)() = nullptr; // Null on devices without PNG export.
  bool (*monster_knocked_out)(EntityId) = nullptr;
  bool (*bond_time_available)() = nullptr;
  Result (*complete_bond_time)(const EntityId*, unsigned count) = nullptr;
  unsigned (*pair_compatibility)(EntityId, EntityId) = nullptr;
  ArchiveStatus (*family_related)(EntityId, EntityId, bool &) = nullptr;
  // Read-only UTC-to-local preview. Only date/time fields may be refreshed.
  bool (*preview_player_settings)(UiPlayerSettings &draft) = nullptr;
};
void hw_ui_init(State *state, UiHooks hooks = {});
// Call periodically under the LVGL lock. Uses lv_tick_get for cosmetic motion;
// the runtime remains responsible for real wall time and game advanceTime.
void hw_ui_tick();
void hw_ui_refresh();
// Refresh newly available scene art without replacing editors or modal controls.
void hw_ui_artwork_ready();
struct UiPerformance {std::uint32_t accepted=0,stale=0,maxCallbackUs=0,maxQueueUs=0,maxCommandUs=0,maxRenderUs=0,renders=0,storageYields=0;};
UiPerformance hw_ui_performance();
#ifdef HW_USB_DIAGNOSTICS
// Temporary on-device UI checks only. Caller owns the GUI lock. Navigation
// clicks existing controls and queues their normal handlers; it never ticks
// the game, enters setup, or exposes labels, names, or network credentials.
bool hw_ui_usb_diagnostic_nav(const char *name);
const char *hw_ui_usb_diagnostic_panel();
bool hw_ui_usb_diagnostic_safe();
enum UiUsbDiagnosticBlock : unsigned {
  UiUsbSurface=1u<<0, // Missing State/root, invalid object, or another active screen.
  UiUsbDisplay=1u<<1, // Display is asleep.
  UiUsbSetupStory=1u<<2, // Setup incomplete/active or opening story active.
  UiUsbNoticeVoice=1u<<3, // Listening, notice, reset or rest confirmation.
  UiUsbGrowthRewards=1u<<4, // Growth/level/reward/recruit flow pending.
  UiUsbBattleEvent=1u<<5, // Battle or walking encounter active.
  UiUsbSleeping=1u<<6, // Party sleeping or bedtime state active.
  UiUsbIo=1u<<7, // Unlocked storage interval active.
  UiUsbInput=1u<<8, // Queued input/contact, gesture latch, or held pointer.
  UiUsbPath=1u<<9, // Town path or arrival interaction pending.
  UiUsbRender=1u<<10, // Dirty scene or requested panel not yet rendered.
  UiUsbNotQueued=1u<<11 // Responsive queued input hook disabled.
};
// Read-only idle-context blockers. A zero mask does not override title/panel
// whitelists or B-history checks. No labels, credentials or entity IDs included.
unsigned hw_ui_usb_diagnostic_blocks();
#endif
// Physical taps use the same guarded action queue as touch controls.
// Caller holds the GUI lock. A held for two seconds is handled by the board.
bool hw_ui_side_button(bool actionA);
void hw_ui_process_input();
bool hw_ui_encounter_contact_pending(std::uint32_t eventId);
bool hw_ui_battle_contact_pending(std::uint32_t battleId);
bool hw_ui_input_busy();
// Caller holds the GUI lock; begin/end bracket an unlocked storage interval.
bool hw_ui_begin_io();
void hw_ui_end_io();
void hw_ui_result(const Result &result);
void hw_ui_notice(const char *title, const char *message);
// Runtime controls the hidden interaction gate; pass nullptr for progress.
// Only actual errors appear over the scene. No microphone is opened by UI.
void hw_ui_voice_status(bool listening, const char *response = nullptr);
// Cosmetic face bubble; preserves the current screen and expires after 2.5s.
void hw_ui_pet_reaction(UiPetExpression expression, unsigned char monster = 255);
// Returns false during interaction, sleep, growth, or an encounter so runtime
// can defer a peer's cosmetic greeting. Does not mutate game state or grant loot.
bool hw_ui_nearby_greeting(unsigned char species, unsigned char stage);
void hw_ui_set_display_awake(bool awake);
bool hw_ui_growth_active();
unsigned char hw_ui_selected_monster();
// Read-only birthday panorama export. Capture canvas x0..367/y0..399 per tile.
// Runtime pauses game mutations during iteration; end restores the preview.
bool hw_ui_birthday_size(std::uint32_t &width, std::uint32_t &height);
bool hw_ui_birthday_render_tile(std::uint32_t offsetY);
void hw_ui_birthday_export_end();
} // namespace hearthwild

namespace hearthwild { void hw_ui_talk_progress(unsigned char index,unsigned previousTalk,unsigned previousAffection); }

struct _lv_obj_t;
namespace hearthwild { void hw_ui_large_keyboard(_lv_obj_t* keyboard); }
