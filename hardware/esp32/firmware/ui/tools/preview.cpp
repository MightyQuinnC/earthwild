// Headless LVGL visual review. No device or user save is touched.
#include "family_fixture.hpp"
#include "hearthwild_ui.hpp"
#include "lvgl.h"
#include "player_fixture.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace {
std::vector<unsigned char> frame(368 * 448 * 4), draw_buffer(368 * 448 * 4);
bool pressed = false;
int px = 0, py = 0;
void flush(lv_display_t *display, const lv_area_t *area, unsigned char *pixels) {
  for (int y = area->y1; y <= area->y2; ++y) {
    int bytes = (area->x2 - area->x1 + 1) * 4;
    std::memcpy(frame.data() + (y * 368 + area->x1) * 4, pixels + (y - area->y1) * bytes, bytes);
  }
  lv_display_flush_ready(display);
}
void read(lv_indev_t *, lv_indev_data_t *d) {
  d->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
  d->point.x = px;
  d->point.y = py;
}
void tick(int count = 10) {
  for (int i = 0; i < count; ++i) {
    lv_tick_inc(20);
    hearthwild::hw_ui_tick();
    lv_timer_handler();
  }
}
void tap(int x, int y) {
  px = x;
  py = y;
  pressed = true;
  tick(5);
  pressed = false;
  tick(5);
}
void give_six_spells(hearthwild::Monster &m) {
  using namespace hearthwild;
  unsigned char natural[kNaturalSpellLimit];
  naturalSpellPlan(m.species, natural);
  m.activeCount = 0;
  m.naturalSpells = m.naturalHistory = naturalSpellMask(m.species);
  m.spellHistory = m.pendingSpells = 0;
  m.level = kMaxLevel;
  for (unsigned i = 0; i < kNaturalSpellLimit; ++i) {
    m.activeSpells[m.activeCount++] = natural[i];
    m.spellHistory |= 1u << natural[i];
    m.naturalLearnLevels[i] = spellDefinition(natural[i]).minLearnLevel;
  }
  for (unsigned spell = 0; spell < kSpellCount && m.activeCount < kMaxActiveSpells; ++spell)
    if (!(m.naturalHistory & (1u << spell)) && !spellDefinition(spell).signature) {
      m.activeSpells[m.activeCount++] = spell;
      m.spellHistory |= 1u << spell;
    }
}
} // namespace
int main(int argc, char **argv) {
  if (argc < 3) {
    std::fprintf(stderr,
                 "Usage: preview OUTPUT.bgra camp|world|town|battle|book|care|roster|settings\n");
    return 2;
  }
  lv_init();
  auto *d = lv_display_create(368, 448);
  lv_display_set_color_format(d, LV_COLOR_FORMAT_ARGB8888);
  lv_display_set_buffers(d, draw_buffer.data(), nullptr, draw_buffer.size(),
                         LV_DISPLAY_RENDER_MODE_FULL);
  lv_display_set_flush_cb(d, flush);
  auto *input = lv_indev_create();
  lv_indev_set_type(input, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(input, read);
  auto state = hearthwild::createGame(78324, 12 * 60);
  state.settings.setupComplete = 1;
  std::string mode = argv[2];
  const bool story = mode.rfind("story-", 0) == 0;
  const bool setup = mode.rfind("setup-", 0) == 0;
  const bool birthday = mode.rfind("birthday-", 0) == 0;
  if (setup)
    state.settings.setupComplete = 0;
  if (birthday) {
    for (unsigned i = 1; i < 3; ++i) {
      state.monsters[i] = state.monsters[0];
      auto &m = state.monsters[i];
      m.id = m.lineageId = i + 1;
      m.species = i;
      std::snprintf(m.nickname, sizeof(m.nickname), "%s", hearthwild::kSpecies[i].name);
      m.hp = m.sleepStartHp = hearthwild::stats(m).hp;
      m.mp = m.sleepStartMp = hearthwild::stats(m).mp;
      unsigned char plan[hearthwild::kNaturalSpellLimit];
      hearthwild::naturalSpellPlan(i, plan);
      for (unsigned n = 0; n < hearthwild::kNaturalSpellLimit; ++n)
        m.naturalLearnLevels[n] = hearthwild::spellDefinition(plan[n]).minLearnLevel;
      state.lineage[i] = {m.id, 0, 0, 1};
      state.party[i] = i;
      ++state.ownedSpecies[i];
      state.catalog[i] = 1;
    }
    state.monsterCount = state.partyCount = state.lineageCount = 3;
    state.nextMonsterId = 4;
  }
  const bool request = mode.rfind("request-", 0) == 0;
  if (mode == "intro")
    state.settings.setupComplete = 0;
  if (story || request) {
    const unsigned town = mode.find("copper") != std::string::npos ? 1
                          : mode.find("moss") != std::string::npos ? 2
                                                                   : 0;
    const unsigned coordinates[3][2] = {{4, 1}, {7, 4}, {2, 7}};
    state.world.x = coordinates[town][0];
    state.world.y = coordinates[town][1];
    state.world.inTown = 1;
    state.world.townDiscovered[town] = 1;
    for (unsigned t = 0; t < town; ++t)
      state.world.townDiscovered[t] = state.world.guardianDefeated[t] = 1;
    state.world.guardianDefeated[town] = mode.find("dark") == std::string::npos;
    state.world.townRestored[town] = request || mode.find("rebuilt") != std::string::npos;
    if (request) {
      state.quests[town].accepted = 1;
      state.inventory.wood = 2;
      state.inventory.stone = 1;
      state.totalSteps = 600;
      state.wildVictories = 2;
    }
    state.breederUnlocked = town == 2 && state.world.guardianDefeated[town];
  }
  if (mode == "clue" || mode == "merchant") {
    state.event.type =
        mode == "clue" ? hearthwild::EncounterType::Clue : hearthwild::EncounterType::Merchant;
    state.event.id = 1;
    state.event.detail = 0;
  }
  if (mode == "home-story")
    state.world.camp = 1;
  const bool wish = mode == "wishmane" || mode == "wishmane-stats" || mode == "wishmane-spells";
  if (wish) {
    state.world.camp = 1;
    for (auto &entry : state.catalog)
      entry = 0;
    state.catalog[19] = 1;
    auto &m = state.monsters[0];
    m.species = 19;
    std::snprintf(m.nickname, sizeof(m.nickname), "Wishmane");
    m.activeCount = 0;
    m.naturalSpells = m.spellHistory = m.pendingSpells = 0;
    m.naturalHistory = 0;
    unsigned char plan[hearthwild::kNaturalSpellLimit];
    hearthwild::naturalSpellPlan(19, plan);
    for (unsigned i = 0; i < hearthwild::kNaturalSpellLimit; ++i) {
      const auto &definition = hearthwild::spellDefinition(plan[i]);
      m.naturalLearnLevels[i] = (definition.minLearnLevel + definition.maxLearnLevel) / 2;
    }
    if (mode == "wishmane") {
      state.monsterCount = state.lineageCount = state.partyCount = 3;
      state.nextMonsterId = 4;
      for (unsigned i = 1; i < 3; ++i) {
        state.monsters[i] = m;
        state.monsters[i].id = state.monsters[i].lineageId = i + 1;
        state.monsters[i].stage = state.monsters[i].growthShownStage = i + 1;
        state.monsters[i].growth = i == 1 ? 40 : 100;
        state.party[i] = i;
        state.lineage[i] = {static_cast<hearthwild::EntityId>(i + 1), 0, 0, 1};
      }
    }
    for (unsigned i = 0; i < state.monsterCount; ++i) {
      const auto attributes = hearthwild::stats(state.monsters[i]);
      state.monsters[i].hp = attributes.hp;
      state.monsters[i].mp = attributes.mp;
    }
  }
  const bool inheritance = mode == "inheritance" || mode == "inheritance-none";
  if (mode == "spells" || mode == "battle-spells" || inheritance)
    give_six_spells(state.monsters[0]);
  if (inheritance) {
    state.monsters[1] = state.monsters[0];
    state.monsters[1].id = state.monsters[1].lineageId = 2;
    state.monsters[1].species = 1;
    give_six_spells(state.monsters[1]);
    std::snprintf(state.monsters[1].nickname, sizeof(state.monsters[1].nickname), "Spriggle");
    state.monsters[1].passives[0] = 1;
    state.monsterCount = state.lineageCount = state.partyCount = 2;
    state.party[1] = 1;
    state.nextMonsterId = 3;
    state.lineage[1] = {2, 0, 0, 1};
    state.catalog[1] = 1;
    for (unsigned parent = 0; parent < 2; ++parent) {
      state.monsters[parent].stage = state.monsters[parent].growthShownStage = 3;
      state.monsters[parent].growth = 100;
      state.monsters[parent].sex = parent;
    }
    state.world.x = 2;
    state.world.y = 7;
    state.world.inTown = 1;
    state.world.visited[65] = state.world.revealed[65] = 1;
    state.world.townDiscovered[0] = state.world.townDiscovered[1] = state.world.townDiscovered[2] =
        1;
    state.world.guardianDefeated[0] = state.world.guardianDefeated[1] = state.breederUnlocked = 1;
  }
  if (mode == "hearth" || mode == "hearth-shop")
    state.world.camp = 1;
  if (mode == "quests" || mode == "quests-story") {
    state.world.townDiscovered[0] = 1;
    if (mode == "quests") {
      state.world.guardianDefeated[0] = state.world.townRestored[0] = 1;
      state.quests[0].accepted = 1;
      state.inventory.wood = 2;
      state.inventory.stone = 1;
    }
  }
  if (mode == "camp")
    state.world.camp = 1;
  if (mode == "world")
    state.world.camp = 0;
  const bool map = mode == "map" || mode == "map-min" || mode == "map-max";
  if (map) {
    state.world.camp = 0;
    for (unsigned y = 1; y < 8; ++y)
      for (unsigned x = 1; x < 8; ++x)
        state.world.revealed[y * 9 + x] = 1;
    for (auto &town : state.world.townDiscovered)
      town = 1;
  }
  if (mode == "town") {
    state.world.x = 4;
    state.world.y = 1;
    state.world.inTown = 1;
    state.world.camp = 0;
    state.world.townDiscovered[0] = 1;
  }
  if (mode == "battle" || mode == "battle-party" || mode == "battle-spells" ||
      mode == "battle-empty") {
    state.battle.phase = hearthwild::BattlePhase::Manual;
    state.battle.enemySpecies = 1;
    state.battle.enemyLevel = 2;
    state.battle.enemyHp = state.battle.enemyMaxHp = 100;
  }
  if (mode == "victory" || mode == "welcome") {
    state.monsters[0].stage = 3;
    state.monsters[0].growth = 100;
    state.monsters[0].growthShownStage = 3;
    state.monsters[0].bond = 80;
    state.completedEncounters = 3;
    state.battle.phase = hearthwild::BattlePhase::Won;
    state.battle.id = 1;
    state.nextBattleId = 2;
    state.battle.enemySpecies = 1;
    state.battle.enemyLevel = 1;
    state.battle.enemyMaxHp = 100;
    state.battle.enemyHp = 0;
    state.battle.round = 3;
    if (mode == "welcome") {
      state.rng = 1;
      state.battle.recruitEligible = 1;
      hearthwild::act(state, {hearthwild::ActionKind::Recruit});
    }
  }
  if (mode == "battle-party") {
    for (unsigned i = 1; i < 3; ++i) {
      state.monsters[i] = state.monsters[0];
      state.monsters[i].id = i + 1;
      state.monsters[i].species = i;
      std::snprintf(state.monsters[i].nickname, sizeof(state.monsters[i].nickname), "%s",
                    hearthwild::kSpecies[i].name);
      state.party[i] = i;
    }
    state.partyCount = state.monsterCount = 3;
  }
  if (mode == "breeding-art")
    for (auto &entry : state.catalog)
      entry = 1;
  hearthwild::UiHooks hooks{};
  if (setup || birthday || mode == "wifi-native" || mode == "wifi-phone" ||
      mode == "avatar-girl-town") {
    player_fixture::reset(state);
    const bool native = mode.find("phone") == std::string::npos;
    hooks = player_fixture::hooks(native);
    if (mode.find("girl") != std::string::npos || mode == "birthday-20")
      player_fixture::preferences.avatar = 1;
    if (birthday)
      player_fixture::add_cold(mode.find("40") != std::string::npos   ? 37
                               : mode.find("20") != std::string::npos ? 17
                                                                      : 0);
    if (mode == "avatar-girl-town") {
      state.world.x = 4;
      state.world.y = 1;
      state.world.inTown = 1;
      state.world.townDiscovered[0] = state.world.guardianDefeated[0] = 1;
    }
  }
  const bool family = mode == "family" || mode == "family-founder" || mode == "family-deep" ||
                      mode == "cold-stable" || mode == "cold-stable-away";
  if (family) {
    family_fixture::reset(state);
    hooks = family_fixture::hooks();
    if (mode == "family-deep")
      family_fixture::nodes[family_fixture::depth * 2].generation = UINT64_MAX;
    if (mode == "cold-stable-away") {
      state.world.y = 3;
      state.world.camp = 0;
    }
  }
  hearthwild::hw_ui_init(&state, hooks);
  tick();
  if (setup) {
    tap(184, 372);
    unsigned advances = mode.find("ready") != std::string::npos      ? 5
                        : mode.find("birthday") != std::string::npos ? 4
                        : mode.find("sleep") != std::string::npos    ? 3
                        : mode.find("clock") != std::string::npos    ? 2
                        : mode.find("profile") != std::string::npos  ? 1
                                                                     : 0;
    for (unsigned i = 0; i < advances; ++i)
      tap(276, 411);
  }
  if (birthday) {
    tap(322, 24);
    tap(270, 324);
    if (mode == "birthday-40-last")
      hearthwild::hw_ui_birthday_render_tile(400);
  }
  if (mode == "wifi-native" || mode == "wifi-phone") {
    tap(322, 24);
    tap(90, 128);
  }
  if (request) {
    tap(184, 306);
    tick(100);
    tap(46, 418);
  }
  if (story) {
    tap(184, 218);
    tick(100);
    tap(46, 418);
  }
  if (mode == "home-story") {
    tap(300, 100);
    tap(184, 218);
    tick(100);
    tap(46, 418);
  }
  if (mode == "family" || mode == "family-founder" || mode == "family-deep") {
    tap(46, 24);
    tap(265, 279);
    tap(265, 347);
    if (mode == "family-founder")
      for (unsigned i = 0; i < family_fixture::depth; ++i)
        tap(97, 159);
  }
  if (mode == "cold-stable" || mode == "cold-stable-away") {
    tap(46, 418);
    tap(174, 125);
    tap(272, 80);
  }
  if (mode == "book")
    tap(46, 418);
  if (mode == "care" || mode == "reaction-care")
    tap(46, 24);
  if (mode == "reaction" || mode == "reaction-care" || mode == "reaction-neutral" ||
      mode == "reaction-sad")
    hearthwild::hw_ui_pet_reaction(mode == "reaction-neutral" ? hearthwild::UiPetExpression::Neutral
                                   : mode == "reaction-sad"   ? hearthwild::UiPetExpression::Sad
                                                              : hearthwild::UiPetExpression::Happy);
  if (mode == "roster" || mode == "companion") {
    tap(46, 418);
    tap(174, 125);
    if (mode == "companion")
      tap(150, 131);
  }
  if (mode == "quests" || mode == "quests-story")
    tap(138, 24);
  if (mode == "stats" || mode == "spells" || mode == "spell-locked" || mode == "wishmane-stats" ||
      mode == "wishmane-spells") {
    tap(46, 24);
    tap(265, 279);
    if (mode == "spells" || mode == "spell-locked" || mode == "wishmane-spells")
      tap(170, 347);
  }
  if (mode == "battle-spells" || mode == "battle-empty")
    tap(260, 340);
  if (inheritance) {
    tap(230, 24);
    tap(174, 267);
    tap(174, 125);
    tap(150, 131);
    tap(66, 300);
    tap(150, 200);
    tap(265, 321);
    if (mode == "inheritance") {
      const auto plan = hearthwild::breedingSpellOptions(state, 0, 1);
      unsigned pick = 0;
      for (unsigned spell = 0; spell < hearthwild::kSpellCount; ++spell)
        if (plan.inheritedMask & (1u << spell)) {
          if (pick < 3) {
            tap(100 + (pick % 2) * 164, 161 + (pick / 2) * 74);
            ++pick;
          }
        }
    }
  }
  if (mode == "hearth" || mode == "hearth-shop") {
    tap(300, 100);
    if (mode == "hearth-shop") {
      tap(74, 108);
      tick(65);
      tap(138, 418);
    }
  }
  if (mode == "settings") {
    tap(322, 24);
  }
  if (mode == "breeding-art") {
    tap(46, 418);
    auto *sheet = lv_obj_get_child(lv_screen_active(), -1);
    auto *body = lv_obj_get_child(sheet, -1);
    lv_obj_scroll_to_y(body, 448, LV_ANIM_OFF);
  }
  if (map) {
    tap(230, 418);
    int scale = 32;
    if (mode == "map-min") {
      tap(60, 335);
      scale = 24;
    }
    if (mode == "map-max") {
      for (unsigned i = 0; i < 5; ++i)
        tap(304, 335);
      scale = 72;
    }
    auto *sheet = lv_obj_get_child(lv_screen_active(), -1);
    auto *body = lv_obj_get_child(sheet, -1);
    auto *viewport = lv_obj_get_child(body, 0);
    lv_obj_scroll_to(viewport, std::max(0, state.world.x * scale + scale / 2 - 164),
                     std::max(0, state.world.y * scale + scale / 2 - 103), LV_ANIM_OFF);
  }
  if (mode == "memory" || mode == "berry") {
    tap(46, 24);
    tap(163, 223);
    tap(mode == "memory" ? 262 : 98, 218);
  }
  tick(20);
  auto *file = std::fopen(argv[1], "wb");
  if (!file) {
    std::perror(argv[1]);
    return 3;
  }
  auto bytes = std::fwrite(frame.data(), 1, frame.size(), file);
  std::fclose(file);
  return bytes == frame.size() ? 0 : 4;
}
