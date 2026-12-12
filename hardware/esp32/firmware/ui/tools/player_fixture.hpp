#pragma once
// Disposable profile/owned-roster providers for UI tooling, never production saves.
#include "hearthwild_ui.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>
namespace player_fixture {
using namespace hearthwild;
inline State *state = nullptr;
inline UiPlayerSettings preferences{}, submitted{};
inline bool failRead = false, failSave = false, due = false, failAck = false;
inline unsigned saves = 0, acks = 0, shares = 0, legacyClockCalls = 0;
inline bool submittedFinish = false;
inline std::vector<FamilyNode> cold;
inline void reset(State &s) {
  state = &s;
  preferences = UiPlayerSettings{};
  preferences.year = 2026;
  preferences.month = 12;
  preferences.day = 11;
  preferences.hour = 12;
  preferences.minute = 0;
  preferences.timeZone = 0;
  preferences.bedMinute = s.settings.bedMinute;
  preferences.wakeMinute = s.settings.wakeMinute;
  preferences.soundEnabled = s.settings.soundEnabled;
  std::snprintf(preferences.playerName, sizeof(preferences.playerName), "Ari");
  submitted = {};
  failRead = failSave = due = failAck = false;
  saves = acks = shares = legacyClockCalls = 0;
  submittedFinish = false;
  cold.clear();
}
inline bool get(UiPlayerSettings &out) {
  if (failRead)
    return false;
  out = preferences;
  return true;
}
inline bool preview(UiPlayerSettings &draft) {
  if (!draft.applyDateTime) {
    draft.year = preferences.year;
    draft.month = preferences.month;
    draft.day = preferences.day;
    const int offsets[] = {0, 8, 3};
    draft.hour =
        (preferences.hour + 24 + offsets[draft.timeZone] - offsets[preferences.timeZone]) % 24;
    draft.minute = preferences.minute;
  }
  return !failRead;
}
inline unsigned char zone_count() { return 3; }
inline const char *zone_name(unsigned char i) {
  static const char *names[] = {"Pacific (US)", "UTC", "Eastern (US)"};
  return i < 3 ? names[i] : "Unavailable";
}
inline Result save(const UiPlayerSettings &draft, bool finish) {
  ++saves;
  submitted = draft;
  submittedFinish = finish;
  if (failSave) {
    Result r{};
    r.error = Error::Invalid;
    std::snprintf(r.message, sizeof(r.message), "Settings could not be saved. Try again.");
    return r;
  }
  preferences = draft;
  if (!preferences.setupMonth) {
    preferences.setupMonth = draft.month;
    preferences.setupDay = draft.day;
  }
  if (!preferences.birthdayMonth) {
    preferences.birthdayMonth = preferences.setupMonth;
    preferences.birthdayDay = preferences.setupDay;
  }
  preferences.applyDateTime = false;
  state->settings.bedMinute = draft.bedMinute;
  state->settings.wakeMinute = draft.wakeMinute;
  state->settings.soundEnabled = draft.soundEnabled;
  if (finish)
    state->settings.setupComplete = 1;
  sealState(*state);
  return {Error::None, Changed};
}
inline bool birthday_due() { return due; }
inline Result acknowledge() {
  ++acks;
  if (failAck)
    return {Error::Invalid};
  due = false;
  return {};
}
inline Result share() {
  ++shares;
  return {};
}
inline void legacy_clock(unsigned short, unsigned short) { ++legacyClockCalls; }
inline void add_cold(unsigned count) {
  for (unsigned i = 0; i < count; ++i) {
    FamilyNode n{};
    n.id = (EntityId{1} << 44) + 1001 + i;
    n.generation = 1;
    n.species = i % kSpeciesCount;
    n.stage = 1 + i % 3;
    n.flags = FamilyCold | FamilyHibernating;
    std::snprintf(n.nickname, sizeof(n.nickname), "Dreamer %u", i + 1);
    cold.push_back(n);
    ++state->ownedSpecies[n.species];
    state->catalog[n.species] = 1;
    state->nextMonsterId = n.id + 1;
  }
  sealState(*state);
}
inline ArchiveStatus cold_page(EntityId after, FamilyNode *rows, unsigned char capacity,
                               unsigned char &count, bool &more) {
  count = 0;
  more = false;
  for (const auto &n : cold)
    if (n.id > after) {
      if (count == capacity) {
        more = true;
        break;
      }
      rows[count++] = n;
    }
  return ArchiveStatus::Ok;
}
inline UiHooks hooks(bool native = true) {
  UiHooks h{};
  h.wifi_setup_available = native;
  h.time_zone_count = zone_count;
  h.time_zone_name = zone_name;
  h.player_settings = get;
  h.save_player_settings = save;
  h.birthday_due = birthday_due;
  h.acknowledge_birthday = acknowledge;
  h.share_birthday_card = share;
  h.stable_cold_page = cold_page;
  h.set_clock = legacy_clock;
  h.preview_player_settings = preview;
  return h;
}
} // namespace player_fixture
