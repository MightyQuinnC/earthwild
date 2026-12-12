// Exercise the actual LVGL input path against disposable portable-core saves.
#include "asset_codec.hpp"
#include "family_fixture.hpp"
#include "generated/player-assets.h"
#include "hearthwild_ui.hpp"
#include "lvgl.h"
#include "player_fixture.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
#include <vector>
using namespace hearthwild;
namespace {
std::vector<unsigned char> buffer(368 * 448 * 4);
bool down = false;
int x = 0, y = 0;
std::uint32_t journalReadReceipt = 0;
unsigned journalReadWrites = 0;
bool updateAvailable = false;
bool wifiConnected = false;
const char *wifiStatusText = "Not connected";
unsigned wifiCalls = 0;
char wifiSubmittedName[33]{}, wifiSubmittedSecret[64]{};
bool wifi_connected() { return wifiConnected; }
const char *wifi_status() { return wifiStatusText; }
void wifi_connect(const char *name, const char *secret) {
  ++wifiCalls;
  std::snprintf(wifiSubmittedName, sizeof(wifiSubmittedName), "%s", name);
  std::snprintf(wifiSubmittedSecret, sizeof(wifiSubmittedSecret), "%s", secret);
}
unsigned breedCalls = 0;
Inheritance selectedInheritance{};
Result capture_inheritance(unsigned char first, unsigned char second, const Inheritance &choice) {
  assert(first == 0 && second == 1);
  selectedInheritance = choice;
  ++breedCalls;
  return {};
}
const char *spell_name(unsigned spell) { return spellDefinition(spell).name; }
void give_six_spells(Monster &m) {
  unsigned char natural[kNaturalSpellLimit];
  naturalSpellPlan(m.species, natural);
  m.activeCount = 0;
  m.naturalSpells = m.naturalHistory = naturalSpellMask(m.species);
  m.spellHistory = 0;
  m.pendingSpells = 0;
  m.level = kMaxLevel;
  for (unsigned i = 0; i < kNaturalSpellLimit; ++i) {
    const auto spell = natural[i];
    m.naturalLearnLevels[i] = spellDefinition(spell).minLearnLevel;
    m.activeSpells[m.activeCount++] = spell;
    m.spellHistory |= 1u << spell;
  }
  for (unsigned spell = 0; spell < kSpellCount && m.activeCount < kMaxActiveSpells; ++spell)
    if (!(m.naturalHistory & (1u << spell)) && !spellDefinition(spell).signature) {
      m.activeSpells[m.activeCount++] = spell;
      m.spellHistory |= 1u << spell;
    }
}
std::uint32_t read_journal_receipt() { return journalReadReceipt; }
void mark_journal_read(std::uint32_t value) {
  journalReadReceipt = value;
  ++journalReadWrites;
}
bool update_available() { return updateAvailable; }
void flush(lv_display_t *d, const lv_area_t *, unsigned char *) { lv_display_flush_ready(d); }
void read(lv_indev_t *, lv_indev_data_t *data) {
  data->state = down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
  data->point.x = x;
  data->point.y = y;
}
void tick(unsigned count = 10) {
  for (unsigned i = 0; i < count; ++i) {
    lv_tick_inc(20);
    hw_ui_tick();
    lv_timer_handler();
  }
}
void tap(int px, int py) {
  x = px;
  y = py;
  down = true;
  tick(5);
  down = false;
  tick(5);
}
void swipe(int fromX, int fromY, int toX, int toY) {
  x = fromX;
  y = fromY;
  down = true;
  tick(4);
  for (int move = 1; move <= 5; ++move) {
    x = fromX + (toX - fromX) * move / 5;
    y = fromY + (toY - fromY) * move / 5;
    tick(2);
  }
  down = false;
  tick(5);
}
void open_home_stable() {
  tap(138, 24);
  tap(174, 267);
  tap(174, 125);
}
State fixture() {
  auto s = createGame(71938, 720);
  s.settings.setupComplete = 1;
  return s;
}
lv_obj_t *find_label(lv_obj_t *root, const char *text) {
  if (lv_obj_check_type(root, &lv_label_class) && !std::strcmp(lv_label_get_text(root), text))
    return root;
  for (unsigned i = 0; i < lv_obj_get_child_count(root); ++i)
    if (auto *found = find_label(lv_obj_get_child(root, i), text))
      return found;
  return nullptr;
}
lv_obj_t *find_text(lv_obj_t *root, const char *text) {
  if (lv_obj_check_type(root, &lv_label_class) && std::strstr(lv_label_get_text(root), text))
    return root;
  for (unsigned i = 0; i < lv_obj_get_child_count(root); ++i)
    if (auto *found = find_text(lv_obj_get_child(root, i), text))
      return found;
  return nullptr;
}
lv_obj_t *find_type(lv_obj_t *root, const lv_obj_class_t *type) {
  if (lv_obj_check_type(root, type))
    return root;
  for (unsigned i = 0; i < lv_obj_get_child_count(root); ++i)
    if (auto *found = find_type(lv_obj_get_child(root, i), type))
      return found;
  return nullptr;
}
lv_obj_t *child_at(lv_obj_t *parent, int px, int py, int width, int height) {
  for (unsigned i = 0; i < lv_obj_get_child_count(parent); ++i) {
    auto *child = lv_obj_get_child(parent, i);
    if (lv_obj_get_x(child) == px && lv_obj_get_y(child) == py &&
        lv_obj_get_width(child) == width && lv_obj_get_height(child) == height)
      return child;
  }
  return nullptr;
}
bool has_dot(lv_obj_t *button) {
  assert(button);
  for (unsigned i = 0; i < lv_obj_get_child_count(button); ++i) {
    auto *child = lv_obj_get_child(button, i);
    if (lv_obj_get_width(child) == 7 && lv_obj_get_height(child) == 7)
      return true;
  }
  return false;
}
lv_obj_t *header_button(int px) {
  auto *header = child_at(lv_screen_active(), 0, 0, 368, 52);
  assert(header);
  return child_at(header, px, 4, 84, 44);
}
lv_obj_t *button_labeled(const char *text) {
  auto *label = find_label(lv_screen_active(), text);
  assert(label);
  return lv_obj_get_parent(label);
}
void tap_label(const char *text) {
  auto *target = button_labeled(text);
  lv_area_t area;
  lv_obj_get_coords(target, &area);
  tap((area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
}
lv_obj_t *reaction_bubble() {
  auto *root = lv_screen_active();
  for (unsigned i = 0; i < lv_obj_get_child_count(root); ++i) {
    auto *child = lv_obj_get_child(root, i);
    if (lv_obj_get_width(child) == 40 && lv_obj_get_height(child) == 36)
      return child;
  }
  return nullptr;
}
lv_obj_t *map_canvas() {
  auto *title = find_label(lv_screen_active(), "Map");
  assert(title);
  auto *body = lv_obj_get_child(lv_obj_get_parent(title), -1);
  auto *viewport = child_at(body, 0, 0, 328, 207);
  assert(viewport);
  return lv_obj_get_child(viewport, 0);
}
lv_obj_t *map_location(lv_obj_t *canvas) {
  for (unsigned i = 0; i < lv_obj_get_child_count(canvas); ++i) {
    auto *child = lv_obj_get_child(canvas, i);
    if (lv_obj_check_type(child, &lv_image_class))
      return child;
  }
  return nullptr;
}
void assert_inside(lv_obj_t *object, const lv_area_t &bounds) {
  lv_area_t area;
  lv_obj_get_coords(object, &area);
  assert(area.x1 >= bounds.x1 && area.y1 >= bounds.y1 && area.x2 <= bounds.x2 &&
         area.y2 <= bounds.y2);
}
void assert_meter(const char *text, unsigned value, int maximum = -1) {
  auto *name = find_label(lv_screen_active(), text);
  assert(name);
  auto *cell = lv_obj_get_parent(name);
  assert(lv_obj_get_width(cell) == 148 && lv_obj_get_height(cell) == 24);
  auto *track = child_at(cell, 0, 16, 148, 6);
  assert(track);
  auto *fill = lv_obj_get_child(track, -1);
  assert(lv_obj_get_width(fill) == static_cast<int>(148 * std::min(100u, value) / 100));
  assert(lv_color_eq(lv_obj_get_style_bg_color(fill, LV_PART_MAIN), lv_color_hex(0xe991b0)));
  assert(lv_obj_get_child_count(track) == (maximum >= 0 ? 2u : 1u));
  if (maximum >= 0)
    assert(lv_obj_get_width(lv_obj_get_child(track, 0)) == 148 * std::min(100, maximum) / 100);
}
void assert_spell_card(lv_obj_t *card, unsigned stars) {
  lv_area_t name{}, detail{};
  auto *title = lv_obj_get_child(card, 0);
  assert(lv_obj_check_type(title, &lv_label_class));
  lv_obj_get_coords(title, &name);
  bool foundDetail = false;
  unsigned badges = 0;
  for (unsigned i = 1; i < lv_obj_get_child_count(card); ++i) {
    auto *child = lv_obj_get_child(card, i);
    if (lv_obj_check_type(child, &lv_label_class)) {
      lv_obj_get_coords(child, &detail);
      foundDetail = true;
      assert(name.y2 < detail.y1);
    } else if (lv_obj_check_type(child, &lv_image_class)) {
      lv_area_t badge;
      lv_obj_get_coords(child, &badge);
      assert(foundDetail && detail.y2 < badge.y1);
      assert(!lv_obj_has_flag(child, LV_OBJ_FLAG_CLICKABLE));
      ++badges;
    }
  }
  assert(foundDetail && badges == stars);
}
State finished(bool eligible, unsigned seed = 1) {
  auto s = fixture();
  s.rng = seed;
  s.world.camp = 0;
  s.world.x = 4;
  s.world.y = 3;
  s.monsters[0].stage = 3;
  s.monsters[0].growth = 100;
  s.monsters[0].growthShownStage = 3;
  s.monsters[0].bond = 80;
  s.completedEncounters = 3;
  s.battle.phase = BattlePhase::Won;
  s.battle.id = 1;
  s.nextBattleId = 2;
  s.battle.enemySpecies = 1;
  s.battle.enemyLevel = 1;
  s.battle.enemyMaxHp = 100;
  s.battle.enemyHp = 0;
  s.battle.round = 3;
  s.battle.recruitEligible = eligible;
  return s;
}
void companions(State &s, unsigned count) {
  for (unsigned i = 1; i < count; ++i) {
    s.monsters[i] = s.monsters[0];
    auto &m = s.monsters[i];
    m.id = i + 1;
    m.lineageId = i + 1;
    m.species = i;
    m.activeCount = 1;
    m.activeSpells[0] = static_cast<unsigned char>(kSpecies[m.species].spell);
    m.naturalSpells = m.spellHistory = 1u << m.activeSpells[0];
    m.naturalHistory = m.spellHistory;
    unsigned char plan[kNaturalSpellLimit];
    naturalSpellPlan(m.species, plan);
    for (unsigned n = 0; n < kNaturalSpellLimit; ++n)
      m.naturalLearnLevels[n] = spellDefinition(plan[n]).minLearnLevel;
    m.pendingSpells = 0;
    std::snprintf(m.nickname, sizeof(m.nickname), "Friend %u", i);
    m.hp = m.sleepStartHp = stats(m).hp;
    m.mp = m.sleepStartMp = stats(m).mp;
    s.catalog[m.species] = 1;
    s.lineage[i] = {static_cast<EntityId>(i + 1), 0, 0, 1};
    ++s.ownedSpecies[m.species];
  }
  s.monsterCount = count;
  s.lineageCount = count;
  s.nextMonsterId = count + 1;
  s.partyCount = std::min(count, 3u);
  for (unsigned i = 0; i < s.partyCount; ++i)
    s.party[i] = i;
}
} // namespace
int main() {
  lv_init();
  auto *display = lv_display_create(368, 448);
  lv_display_set_color_format(display, LV_COLOR_FORMAT_ARGB8888);
  lv_display_set_buffers(display, buffer.data(), nullptr, buffer.size(),
                         LV_DISPLAY_RENDER_MODE_FULL);
  lv_display_set_flush_cb(display, flush);
  auto *pointer = lv_indev_create();
  lv_indev_set_type(pointer, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(pointer, read);
  {
    auto s = fixture();
    s.world.camp = 0;
    hw_ui_init(&s);
    tick();
    const auto checkBars = [] {
      auto *root = lv_screen_active();
      assert(lv_obj_get_scroll_x(root) == 0 && lv_obj_get_scroll_y(root) == 0);
      auto *top = child_at(root, 0, 0, 368, 52);
      auto *bottom = child_at(root, 0, 388, 368, 60);
      assert(top && bottom);
      lv_area_t a, b;
      lv_obj_get_coords(top, &a);
      lv_obj_get_coords(bottom, &b);
      assert(a.y1 == 0 && a.y2 == 51 && b.y1 == 388 && b.y2 == 447);
    };
    // Overscroll at either edge must not carry navigation with the content.
    swipe(180, 80, 180, 350);
    checkBars();
    swipe(180, 350, 180, 80);
    checkBars();
    tap(138, 24);
    tap(174, 267);
    assert(find_label(lv_screen_active(), "Monster List"));
    auto *sheet = lv_obj_get_child(lv_screen_active(), -1);
    auto *body = lv_obj_get_child(sheet, -1);
    swipe(180, 320, 180, 140);
    assert(lv_obj_get_scroll_y(body) > 0);
    checkBars();
    for (unsigned i = 0; i < 6; ++i)
      swipe(180, 140, 180, 320);
    checkBars();
    tap(322, 24);
    assert(find_label(lv_screen_active(), "Settings"));
    checkBars();
    std::puts("PASS: navigation stays fixed during scene drags and panel overscroll; "
              "list content still scrolls and header buttons remain usable");
  }
  {
    auto s = fixture();
    companions(s, 4);
    s.world.camp = 1;
    s.monsters[0].hunger = 70;
    hw_ui_init(&s);
    tick();
    tap(46, 24);
    const auto before = s;
    swipe(50, 222, 150, 222);
    assert(find_label(lv_screen_active(), "Stats") && hw_ui_selected_monster() == 0);
    assert_meter("Bond 60", 60);
    assert_meter("Hunger 70", 70);
    assert_meter("Play need 20", 20);
    assert_meter("Clean 80", 80);
    swipe(150, 210, 150, 110);
    assert(find_label(lv_screen_active(), "Stats") && hw_ui_selected_monster() == 1);
    swipe(150, 210, 150, 110);
    assert(hw_ui_selected_monster() == 2);
    swipe(150, 210, 150, 110);
    assert(hw_ui_selected_monster() == 0);
    swipe(150, 130, 150, 230);
    assert(hw_ui_selected_monster() == 2);
    swipe(250, 210, 150, 210);
    assert(find_label(lv_screen_active(), "Care") && hw_ui_selected_monster() == 2);
    swipe(150, 210, 150, 110);
    assert(find_label(lv_screen_active(), "Care") && hw_ui_selected_monster() == 0);
    swipe(50, 222, 95, 222);
    assert(find_label(lv_screen_active(), "Care") && hw_ui_selected_monster() == 0);
    assert(!std::memcmp(&s, &before, sizeof(State)));
    tap(60, 222);
    assert(s.inventory.food == before.inventory.food - 1 && s.monsters[0].hunger == 35);
    auto single = fixture();
    single.world.camp = 1;
    hw_ui_init(&single);
    tick();
    tap(46, 24);
    swipe(150, 210, 150, 110);
    swipe(150, 130, 150, 230);
    assert(hw_ui_selected_monster() == 0 && find_label(lv_screen_active(), "Care"));
    std::puts("PASS: actual pet swipes open Stats/Care, cycle only the three active companions, "
              "wrap on the same page, keep a single pet selected, and never feed during drags");
  }
  {
    auto s = fixture();
    s.world.camp = 1;
    s.world.townDiscovered[0] = 1;
    s.world.guardianDefeated[0] = 1;
    s.quests[0].accepted = 1;
    s.inventory.wood = 2;
    s.inventory.stone = 2;
    hw_ui_init(&s);
    tick();
    const auto before = s;
    assert(has_dot(header_button(189)));
    tap(230, 24);
    assert(find_label(lv_screen_active(), "Quests"));
    assert(find_label(lv_screen_active(), "Rebuild the town"));
    assert(find_label(lv_screen_active(), "Wood 2 / 3   Stone 2 / 2\n4 / 5 supplies"));
    assert(!find_label(lv_screen_active(), "Copperbell") &&
           !find_label(lv_screen_active(), "Mossmarket"));
    tap(100, 220);
    assert(!std::memcmp(&s, &before, sizeof(State)) && has_dot(header_button(189)));
    s.inventory.wood = 3;
    hw_ui_refresh();
    tick();
    assert(find_label(lv_screen_active(), "Ready: return to Lanternford."));
    s.world.townDiscovered[1] = s.world.guardianDefeated[1] = s.world.townRestored[1] = 1;
    s.quests[1].accepted = 1;
    s.quests[1].startSteps = 300;
    s.totalSteps = 900;
    s.world.townDiscovered[2] = s.world.guardianDefeated[2] = s.world.townRestored[2] = 1;
    s.quests[2].accepted = 1;
    s.quests[2].startVictories = 4;
    s.wildVictories = 6;
    hw_ui_refresh();
    tick();
    assert(find_label(lv_screen_active(), "600 / 1200 new steps"));
    assert(find_label(lv_screen_active(), "2 / 3 wild victories"));
    std::puts("PASS: the dedicated quest envelope shows only discovered story goals and real "
              "accepted progress, keeps task dots, and never accepts or claims remotely");
  }
  {
    auto s = fixture();
    s.world.townDiscovered[0] = s.world.guardianDefeated[0] = s.world.townRestored[0] = 1;
    s.quests[0].completions = 3;
    s.quests[0].accepted = 1;
    hw_ui_init(&s);
    tick();
    tap(230, 24);
    assert(find_label(lv_screen_active(), "Active *"));
    const auto before = s;
    swipe(270, 230, 80, 230);
    assert(find_label(lv_screen_active(), "Completed *"));
    assert(find_text(lv_screen_active(), "Completed 3 times"));
    assert(find_label(lv_screen_active(), "Relight the Hearth - completed"));
    assert(find_label(lv_screen_active(), "Rebuild the town - completed"));
    assert(!std::memcmp(&s, &before, sizeof(State)));
    swipe(80, 230, 270, 230);
    assert(find_label(lv_screen_active(), "Active *"));
    assert(!find_text(lv_screen_active(), "Completed 3 times"));
    tap_label("Completed");
    assert(find_label(lv_screen_active(), "Completed *"));
    hw_ui_init(&s);
    tick();
    tap(230, 24);
    tap_label("Completed");
    assert(find_text(lv_screen_active(), "Completed 3 times"));
    std::puts("PASS: left/right quest swipes and tabs switch active/completed lists; saved repeat counts and story completions survive UI reload without rewards");
  }
  {
    auto s = fixture();
    s.world.camp = 0;
    assert(canPitchCamp(s));
    assert(act(s, {ActionKind::SetCamp, 1}) && s.world.camp);
    assert(act(s, {ActionKind::SetCamp, 0}) && !s.world.camp);
    for (unsigned blocker = 0; blocker < 5; ++blocker) {
      s = fixture(); s.world.camp = 0;
      if (blocker == 0) { s.world.x = 4; s.world.y = 1; }
      if (blocker == 1) s.world.inTown = 1;
      if (blocker == 2) s.event = {EncounterType::Cache, 5, 0};
      if (blocker == 3) s.battle.phase = BattlePhase::Manual;
      if (blocker == 4) s.pendingRecruitId = s.monsters[0].id;
      assert(!canPitchCamp(s));
      const auto before = s;
      assert(!act(s, {ActionKind::SetCamp, 1}));
      assert(!std::memcmp(&s, &before, sizeof(State)));
    }
    s = fixture(); s.world.camp = 0;
    s.world.x = 4; s.world.y = 1;
    hw_ui_init(&s); tick();
    auto *footer = child_at(lv_screen_active(), 0, 388, 368, 60);
    auto *tent = child_at(footer, 97, 7, 84, 44);
    assert(tent && lv_obj_has_state(tent, LV_STATE_DISABLED));
    tap(138, 418); assert(!s.world.camp);
    tap(46, 418); assert(s.world.inTown);
    tap(322, 418); assert(!s.world.inTown);
    s = fixture(); s.world.camp = 0;
    s.event = {EncounterType::Cache, 5, 0};
    hw_ui_init(&s); tick();
    const auto before = s;
    tap(322, 418);
    assert(!std::memcmp(&s, &before, sizeof(State)));
    tap(46, 418);
    assert(s.event.type == EncounterType::Cache);
    assert(!std::memcmp(&s, &before, sizeof(State)));
    std::puts("PASS: camping rejects towns, encounters, combat and recruit interruptions; A enters locally, B exits locally and backs out of events without claiming them");
  }
  {
    for (unsigned place = 0; place < 3; ++place) {
      auto s = fixture();
      s.world.camp = place == 1;
      s.world.inTown = place == 2;
      if (place == 2) {
        s.world.x = 4;
        s.world.y = 1;
        s.world.townDiscovered[0] = 1;
      }
      UiHooks hooks{};
      hooks.update_available = update_available;
      updateAvailable = true;
      hw_ui_init(&s, hooks);
      tick();
      auto *top = child_at(lv_screen_active(), 0, 0, 368, 52);
      auto *bottom = child_at(lv_screen_active(), 0, 388, 368, 60);
      assert(top && bottom && lv_obj_get_child_count(top) == 4 &&
             lv_obj_get_child_count(bottom) == 4);
      assert(has_dot(header_button(281)));
      tap(322, 24);
      assert(find_label(lv_screen_active(), "Settings"));
      assert(has_dot(button_labeled(LV_SYMBOL_DOWNLOAD)));
      tap(324, 80);
      tap(138, 24);
      tap(174, 267);
      assert(find_label(lv_screen_active(), "Monster List"));
      updateAvailable = false;
    }
    std::puts("PASS: Settings stays top-right with update attention in world, camp, and town; "
              "the bestiary is reachable from the fixed satchel");
  }
  {
    for (unsigned corner = 0; corner < 2; ++corner) {
      auto s = fixture();
      s.world.camp = 0;
      s.world.x = s.world.y = corner ? 8 : 0;
      s.world.revealed[s.world.y * 9 + s.world.x] = 1;
      s.world.visited[s.world.y * 9 + s.world.x] = 1;
      hw_ui_init(&s);
      tick();
      tap(230, 418);
      const auto check = [&](int size) {
        auto *canvas = map_canvas();
        assert(lv_obj_get_width(canvas) == size * 9);
        auto *pin = map_location(canvas);
        assert(pin && !lv_obj_has_flag(pin, LV_OBJ_FLAG_CLICKABLE));
        lv_point_t pivot;
        lv_image_get_pivot(pin, &pivot);
        assert(pivot.x == 0 && pivot.y == 0 && !lv_image_get_antialias(pin));
        const auto scale = std::min(512, size * 8);
        assert(lv_image_get_scale(pin) == scale);
        assert(lv_obj_get_x(pin) + 7 * scale / 256 == s.world.x * size + size / 2);
        assert(lv_obj_get_y(pin) + 15 * scale / 256 == s.world.y * size + size / 2);
        assert(lv_obj_get_x(pin) >= 0 && lv_obj_get_y(pin) >= 0);
        assert(lv_obj_get_x(pin) + 16 * scale / 256 <= size * 9 &&
               lv_obj_get_y(pin) + 16 * scale / 256 <= size * 9);
        const auto *art = static_cast<const lv_image_dsc_t *>(lv_image_get_src(pin));
        assert(art && art->header.w == 16 && art->header.h == 16);
        assert(art->data[(4 * 16 + 7) * 4 + 3] == 0);    // Round head's hollow center.
        assert(art->data[(15 * 16 + 7) * 4 + 3] == 255); // Exact tapered tip.
        const auto red = (1 * 16 + 7) * 4;
        assert(art->data[red] == 0x78 && art->data[red + 1] == 0x82 && art->data[red + 2] == 0xef &&
               art->data[red + 3] == 255);
      };
      check(32);
      tap(60, 335);
      check(24);
      for (unsigned i = 0; i < 6; ++i)
        tap(304, 335);
      check(72);
      auto *canvas = map_canvas();
      auto *viewport = lv_obj_get_parent(canvas);
      auto *pin = map_location(canvas);
      lv_area_t before, after;
      lv_obj_get_coords(pin, &before);
      lv_obj_scroll_to(viewport, 160, 220, LV_ANIM_OFF);
      tick();
      const auto sx = lv_obj_get_scroll_x(viewport), sy = lv_obj_get_scroll_y(viewport);
      lv_obj_get_coords(pin, &after);
      assert(before.x1 - after.x1 == sx && before.y1 - after.y1 == sy);
      hw_ui_refresh();
      tick();
      check(72);
      viewport = lv_obj_get_parent(map_canvas());
      assert(lv_obj_get_scroll_x(viewport) == sx && lv_obj_get_scroll_y(viewport) == sy);
    }
    std::puts("PASS: the hollow coral map pin anchors its tip to the current tile at min, "
              "default, and max zoom, stays inside edge tiles, follows pan, and passes taps");
  }
  {
    auto s = fixture();
    s.world.camp = 1;
    s.monsters[0].hunger = 70;
    const auto food = s.inventory.food;
    hw_ui_init(&s);
    tick();
    tap(46, 24);
    tap(63, 222);
    assert(s.inventory.food == food - 1 && s.monsters[0].hunger == 35);
    std::puts("PASS: pet menu feeds its selected companion through a touch event");
  }
  {
    auto s = fixture();
    s.world.camp = 1;
    hw_ui_init(&s);
    tick();
    const char *titles[] = {"Care", "Satchel", "Settings"};
    for (unsigned menu = 0; menu < 3; ++menu) {
      tap(menu == 0 ? 46 : 138, 24);
      if (menu == 2)
        tap(259, 267);
      auto *title = find_label(lv_screen_active(), titles[menu]);
      assert(title);
      auto *frame = lv_obj_get_parent(title);
      const lv_area_t screen{0, 52, 367, 387};
      assert_inside(frame, screen);
      lv_area_t client;
      lv_obj_get_content_coords(frame, &client);
      auto *close = button_labeled("X");
      auto *body = lv_obj_get_child(frame, -1);
      assert_inside(title, client);
      assert_inside(close, client);
      assert_inside(body, client);
      lv_area_t closeArea, bodyArea;
      lv_obj_get_coords(close, &closeArea);
      lv_obj_get_coords(body, &bodyArea);
      assert(client.x2 - closeArea.x2 == 10);
      assert(bodyArea.x1 - client.x1 == 8 && client.x2 - bodyArea.x2 == 8 &&
             client.y2 - bodyArea.y2 == 8);
      for (unsigned i = 0; i < lv_obj_get_child_count(body); ++i) {
        auto *child = lv_obj_get_child(body, i);
        if (!lv_obj_check_type(child, &lv_image_class))
          assert_inside(child, bodyArea);
      }
      tap((closeArea.x1 + closeArea.x2) / 2, (closeArea.y1 + closeArea.y2) / 2);
      assert(!find_label(lv_screen_active(), titles[menu]));
    }
    std::puts("PASS: Care, Satchel, and Settings keep their frame, close button, and controls "
              "inside the screen with symmetric body insets and a working inset close target");
  }
  {
    const unsigned char mouths[3][3] = {{0x21, 0x12, 0x0c}, {0, 0x3f, 0}, {0x0c, 0x12, 0x21}};
    for (unsigned place = 0; place < 3; ++place)
      for (unsigned face = 0; face < 3; ++face) {
        auto s = fixture();
        s.world.camp = place == 1;
        if (place == 1)
          companions(s, 3);
        hw_ui_init(&s);
        tick();
        if (place == 1) {
          tap(280, 290);
          assert(hw_ui_selected_monster() == 2);
        }
        if (place == 2)
          tap(46, 24);
        const auto original = s;
        hw_ui_voice_status(true);
        tick();
        assert(child_at(lv_screen_active(), 54, 60, 260, 40));
        hw_ui_pet_reaction(static_cast<UiPetExpression>(face));
        tick();
        auto *bubble = reaction_bubble();
        assert(bubble && !lv_obj_has_flag(bubble, LV_OBJ_FLAG_CLICKABLE));
        const lv_area_t playArea{4, 56, 363, 383};
        assert_inside(bubble, playArea);
        assert(!child_at(lv_screen_active(), 54, 60, 260, 40));
        for (unsigned i = 0; i < lv_obj_get_child_count(bubble); ++i) {
          auto *pixel = lv_obj_get_child(bubble, i);
          assert(!lv_obj_has_flag(pixel, LV_OBJ_FLAG_CLICKABLE));
          assert(!lv_obj_check_type(pixel, &lv_label_class));
        }
        for (unsigned row = 0; row < 3; ++row)
          for (unsigned column = 0; column < 6; ++column) {
            const bool filled = mouths[face][row] & (1u << (5 - column));
            assert((child_at(bubble, 14 + column * 2, 18 + row * 2, 2, 2) != nullptr) == filled);
          }
        if (place == 2) {
          auto *title = find_label(lv_screen_active(), "Care");
          assert(title);
          lv_area_t client;
          lv_obj_get_content_coords(lv_obj_get_parent(title), &client);
          assert_inside(bubble, client);
        } else
          assert(!child_at(lv_screen_active(), 8, 58, 352, 324));
        assert(!std::memcmp(&s, &original, sizeof(State)));
        tick(100);
        assert(reaction_bubble());
        tick(20);
        assert(!reaction_bubble());
        if (place == 2) {
          assert(find_label(lv_screen_active(), "Care"));
          tap(46, 222);
          assert(find_label(lv_screen_active(), "Care"));
        }
      }
    auto s = fixture();
    hw_ui_init(&s);
    tick();
    hw_ui_voice_status(false, "The microphone needs checking.");
    tick();
    assert(find_label(lv_screen_active(), "The microphone needs checking."));
    std::puts("PASS: all three pixel pet faces stay nonblocking in world, camp, and Care, keep "
              "the current panel, clear listening, expire after 2.5s, and preserve voice errors");
  }
  {
    auto s = fixture();
    s.world.camp = 1;
    s.world.townDiscovered[0] = 1;
    s.world.townRestored[0] = 0;
    s.monsters[0].hunger = 20;
    journalReadReceipt = 0;
    journalReadWrites = 0;
    updateAvailable = false;
    UiHooks hooks{};
    hooks.journal_read_receipt = read_journal_receipt;
    hooks.journal_mark_read = mark_journal_read;
    hooks.update_available = update_available;
    const auto original = s;
    hw_ui_init(&s, hooks);
    tick();
    assert(has_dot(header_button(97)) && !has_dot(header_button(5)));
    tap(138, 24);
    assert(has_dot(button_labeled(LV_SYMBOL_LIST)));
    assert(has_dot(header_button(97)) && journalReadWrites == 0);
    tap(90, 266);
    assert(find_label(lv_screen_active(), "Journal"));
    assert(!has_dot(header_button(97)) && !has_dot(header_button(5)));
    assert(has_dot(header_button(189))); // Unfinished quest work is not unread Journal text.
    assert(journalReadReceipt && journalReadWrites == 1);
    assert(!std::memcmp(&s, &original, sizeof(State)));
    auto restored = s;
    hw_ui_init(&restored, hooks);
    tick();
    assert(!has_dot(header_button(97)) && !has_dot(header_button(5)));
    const auto minute = advanceTime(restored, restored.wallMinute + 1, restored.elapsedSecond + 60);
    assert(minute);
    hw_ui_result(minute);
    tick();
    assert(!has_dot(header_button(97)));
    tap(138, 24);
    assert(!has_dot(button_labeled(LV_SYMBOL_LIST)) && journalReadWrites == 1);
    restored.event.type = EncounterType::Cache;
    restored.event.id = restored.nextBattleId++;
    const auto report = act(restored, {ActionKind::InteractEvent});
    assert(report && restored.reportCount == 1);
    hw_ui_result(report);
    tick();
    assert(has_dot(header_button(97)) && has_dot(button_labeled(LV_SYMBOL_LIST)));
    tap(90, 266);
    assert(!has_dot(header_button(97)) && journalReadWrites == 2);
    tap(324, 80);
    tap(138, 24);
    updateAvailable = true;
    restored.monsters[0].hunger = 70;
    hw_ui_refresh();
    tick();
    assert(has_dot(header_button(97)) && has_dot(header_button(5)));
    assert(!has_dot(button_labeled(LV_SYMBOL_LIST)));
    assert(has_dot(button_labeled(LV_SYMBOL_SETTINGS)));
    auto *bagBody = lv_obj_get_parent(button_labeled(LV_SYMBOL_LIST));
    assert(has_dot(child_at(bagBody, 115, 144, 84, 44)));
    updateAvailable = false;
    restored.monsters[0].hunger = 20;
    hw_ui_refresh();
    tick();
    assert(!has_dot(header_button(97)));
    restored.world.townRestored[0] = 1;
    hw_ui_refresh();
    tick();
    assert(has_dot(header_button(97)) && has_dot(button_labeled(LV_SYMBOL_LIST)));
    tap(90, 266);
    assert(!has_dot(header_button(97)) && journalReadWrites == 3);
    tap(324, 80);
    tap(138, 24);
    for (unsigned i = 1; i < 5; ++i)
      restored.reports[i] = restored.reports[0];
    restored.reportCount = 5;
    hw_ui_refresh();
    tick();
    tap(90, 266);
    assert(!has_dot(header_button(97)) && journalReadWrites == 4);
    tap(324, 80);
    tap(138, 24);
    const auto previous = restored.reports[0];
    restored.event.type = EncounterType::Cache;
    restored.event.id = restored.nextBattleId++;
    const auto repeated = act(restored, {ActionKind::InteractEvent});
    assert(repeated && restored.reportCount == 5);
    assert(!std::strcmp(previous.text, restored.reports[0].text));
    assert(previous.battleId != restored.reports[0].battleId);
    hw_ui_result(repeated);
    tick();
    assert(has_dot(header_button(97)) && has_dot(button_labeled(LV_SYMBOL_LIST)));
    tap(90, 266);
    assert(!has_dot(header_button(97)) && journalReadWrites == 5);
    std::puts("PASS: reading the Journal clears its unread dots across reload, new reports and "
              "town progress restore them, identical reports with new IDs are unread, clock "
              "ticks do not mark notices unread, and care/update dots remain independent");
  }
  {
    auto s = fixture();
    companions(s, 3);
    s.battle.phase = BattlePhase::Manual;
    s.battle.id = 1;
    s.battle.enemySpecies = 1;
    s.battle.enemyHp = s.battle.enemyMaxHp = 100;
    s.battle.enemyLevel = 1;
    s.battle.round = 1;
    hw_ui_init(&s);
    tick();
    for (unsigned i = 0; i < 3; ++i) {
      const auto &m = s.monsters[s.party[i]];
      char status[64];
      std::snprintf(status, sizeof(status), "%s\nHP %u  MP %u", m.nickname, m.hp, m.mp);
      auto *text = find_label(lv_screen_active(), status);
      assert(text);
      auto *card = lv_obj_get_parent(text);
      assert(lv_obj_get_x(card) == static_cast<int>(6 + i * 120) && lv_obj_get_y(card) == 8);
      assert(lv_obj_get_width(card) == 116 && lv_obj_get_height(card) == 52);
    }
    auto *enemyName = find_label(lv_screen_active(), kSpecies[s.battle.enemySpecies].name);
    assert(enemyName);
    assert(lv_obj_get_y(enemyName) == 248 && lv_obj_get_x(enemyName) == 76 &&
           lv_obj_get_width(enemyName) == 216);
    bool enemyBar = false;
    auto *screen = lv_screen_active();
    for (unsigned i = 0; i < lv_obj_get_child_count(screen); ++i) {
      auto *child = lv_obj_get_child(screen, i);
      if (lv_obj_get_y(child) == 230 && lv_obj_get_height(child) == 8 &&
          lv_obj_get_width(child) == 216)
        enemyBar = true;
    }
    assert(enemyBar && lv_obj_get_y(enemyName) > 230 + 8);
    std::puts("PASS: all three party status cards are at the battle top and the enemy name sits "
              "below its HP bar");
    tap(304, 34);
    tap(96, 340);
    assert(s.battle.round == 1 && s.battle.commandMask == 4);
    tap(64, 34);
    tap(96, 340);
    assert(s.battle.round == 1 && s.battle.commandMask == 5);
    tap(184, 34);
    tap(96, 340);
    assert(s.battle.round == 2 && s.battle.commandMask == 0);
    std::puts("PASS: all three top status cards select their actor and each companion chooses "
              "before the round resolves");
  }
  {
    auto s = fixture();
    s.world.camp = 0;
    s.world.townDiscovered[0] = 1;
    s.world.guardianDefeated[0] = 1;
    s.world.visited[13] = s.world.revealed[13] = 1;
    s.inventory.feathers = 2;
    hw_ui_init(&s);
    tick();
    tap(230, 418);
    tap(160, 149);
    assert(s.inventory.feathers == 2 && s.world.x == 4 && s.world.y == 4);
    tap(180, 223);
    assert(s.inventory.feathers == 1 && s.world.x == 4 && s.world.y == 1);
    tap(230, 418);
    tap(160, 245);
    assert(s.inventory.feathers == 1 && s.world.y == 1);
    tap(180, 223);
    assert(s.inventory.feathers == 0 && s.world.x == 4 && s.world.y == 4);
    std::puts("PASS: selecting a town or home waits for an explicit Zoom action before spending a "
              "feather");
  }
  {
    auto s = fixture();
    s.world.x = 4;
    s.world.y = 1;
    s.world.inTown = 1;
    s.world.camp = 0;
    s.world.guardianDefeated[0] = 1;
    s.world.townDiscovered[0] = 1;
    s.inventory.gold = 100;
    const auto food = s.inventory.food;
    const auto steps = s.totalSteps;
    hw_ui_init(&s);
    tick();
    tap(74, 108);
    tick(65);
    assert(s.inventory.food == food && s.totalSteps == steps);
    tap(46, 418);
    tap(174, 120);
    assert(s.inventory.food == food + 1 && s.inventory.gold == 92 && s.totalSteps == steps);
    std::puts("PASS: tapping a shop walks there; Interact is required to enter; town movement "
              "grants no steps");
  }
  {
    auto s = fixture();
    companions(s, 4);
    s.world.x = s.world.y = 4;
    s.world.camp = 1;
    hw_ui_init(&s);
    tick();
    open_home_stable();
    tap(150, 329);
    tap(169, 300);
    tap(72, 211);
    assert(s.partyCount == 3 && s.party[0] == 3);
    tap(169, 300);
    tap(180, 317);
    assert(s.partyCount == 2 && s.party[0] == 1);
    tap(273, 300);
    assert(s.monsters[3].hibernating == 1);
    const auto afterStable = s;
    tap(46, 24);
    assert(hw_ui_selected_monster() != 3 && find_label(lv_screen_active(), "Care"));
    assert(!std::memcmp(&s, &afterStable, sizeof(State)));
    std::puts(
        "PASS: stable swap uses the selected party slot; removal permits explicit hibernation");
  }
  {
    auto s = fixture();
    s.world.camp = 1;
    auto &m = s.monsters[0];
    const auto natural = naturalSpellMask(m.species);
    unsigned naturalCount = 0, inheritedCount = 0, missingNatural = 0, missingInherited = 0;
    m.activeCount = 0;
    m.naturalSpells = 0;
    m.naturalHistory = natural;
    m.spellHistory = natural;
    m.level = kMaxLevel;
    for (unsigned spell = 0; spell < kSpellCount; ++spell) {
      if (natural & (1u << spell)) {
        if (naturalCount++ < 2) {
          m.activeSpells[m.activeCount++] = spell;
          m.naturalSpells |= 1u << spell;
        } else
          missingNatural = spell;
      } else if (!spellDefinition(spell).signature && inheritedCount < 3) {
        m.spellHistory |= 1u << spell;
        if (inheritedCount++ < 2)
          m.activeSpells[m.activeCount++] = spell;
        else
          missingInherited = spell;
      }
    }
    m.pendingSpells = (1u << missingNatural) | (1u << missingInherited);
    hw_ui_init(&s);
    tick();
    open_home_stable();
    tap(150, 131);
    tap(170, 352);
    assert(find_label(lv_screen_active(), "Natural 2 / 3"));
    assert(find_label(lv_screen_active(), "Inherited 2 / 3"));
    char text[48];
    std::snprintf(text, sizeof(text), "%s %s", LV_SYMBOL_PLUS, spell_name(missingNatural));
    tap_label(text);
    assert(m.activeCount == 5 && m.naturalSpells == natural &&
           m.pendingSpells == (1u << missingInherited));
    assert(find_label(lv_screen_active(), "Natural 3 / 3"));
    assert(find_label(lv_screen_active(), "Inherited 2 / 3"));
    std::snprintf(text, sizeof(text), "%s %s", LV_SYMBOL_PLUS, spell_name(missingInherited));
    tap_label(text);
    assert(m.activeCount == 6 && m.naturalSpells == natural && m.pendingSpells == 0);
    assert(find_label(lv_screen_active(), "Natural 3 / 3"));
    assert(find_label(lv_screen_active(), "Inherited 3 / 3"));
    std::puts("PASS: ability categories keep three Natural and three Inherited spells separate, "
              "and learning into each category preserves the other category and all history");
  }
  {
    auto s = fixture();
    s.world.camp = 1;
    hw_ui_init(&s);
    tick();
    const auto before = s;
    assert(hw_ui_nearby_greeting(5, 1));
    tick();
    assert(std::memcmp(&s, &before, sizeof(s)) == 0);
    tap(46, 24);
    assert(!hw_ui_nearby_greeting(6, 1));
    tick(220);
    assert(std::memcmp(&s, &before, sizeof(s)) == 0);
    std::puts("PASS: nearby greetings are cosmetic and defer during menu interactions");
  }
  {
    auto s = fixture();
    s.world.camp = 1;
    auto &m = s.monsters[0];
    m.stage = 3;
    m.growth = 100;
    m.growthShownStage = 1;
    hw_ui_init(&s);
    tick();
    assert(hw_ui_growth_active() && m.growthShownStage == 1);
    tick(100);
    hw_ui_set_display_awake(false);
    tick(500);
    assert(m.growthShownStage == 1 && !hw_ui_growth_active());
    hw_ui_set_display_awake(true);
    tick();
    assert(hw_ui_growth_active() && m.growthShownStage == 1);
    tick(330);
    assert(m.growthShownStage == 2 && hw_ui_growth_active());
    tick(330);
    assert(m.growthShownStage == 3 && !hw_ui_growth_active());
    std::puts("PASS: unseen growth survives display sleep and presents each full stage before "
              "acknowledgment");
  }
  {
    auto s = finished(false);
    hw_ui_init(&s);
    tick(60);
    assert(s.battle.phase == BattlePhase::Won);
    tick(30);
    assert(s.battle.phase == BattlePhase::None && !s.pendingRecruitId && s.monsterCount == 1);
    auto refused = finished(true, 2);
    hw_ui_init(&refused);
    tick(90);
    assert(refused.battle.phase == BattlePhase::None && !refused.pendingRecruitId &&
           refused.monsterCount == 1);
    std::puts("PASS: finished wild battles automatically return after a brief result when "
              "recruitment is unavailable or refused");
  }
  {
    auto s = finished(true, 1);
    hw_ui_init(&s);
    tick(90);
    assert(s.battle.phase == BattlePhase::None && s.pendingRecruitId && s.monsterCount == 2);
    auto restored = s;
    hw_ui_init(&restored);
    tick(200);
    assert(restored.pendingRecruitId == s.pendingRecruitId && restored.monsterCount == 2);
    tap(184, 387);
    assert(!restored.pendingRecruitId && restored.monsterCount == 2);
    std::puts("PASS: an actual recruit pauses at a durable welcome, survives reload without "
              "another roll, and continues only on acknowledgment");
  }
  {
    auto active = finished(false);
    active.battle.phase = BattlePhase::Manual;
    active.battle.enemyHp = 100;
    hw_ui_init(&active);
    tick(200);
    assert(active.battle.phase == BattlePhase::Manual && active.battle.round == 3);
    auto boss = finished(true);
    boss.battle.guardian = 1;
    hw_ui_init(&boss);
    tick(200);
    assert(boss.battle.phase == BattlePhase::Won);
    auto arena = finished(false);
    arena.battle.arena = 1;
    hw_ui_init(&arena);
    tick(200);
    assert(arena.battle.phase == BattlePhase::Won);
    std::puts(
        "PASS: auto-return never advances an active round or completes a guardian or Arena result");
  }
  {
    auto s = fixture();
    s.world.camp = 0;
    hw_ui_init(&s);
    tick();
    tap(138, 418);
    assert(s.world.camp == 1);
    tap(322, 418);
    assert(s.world.camp == 0);
    tap(138, 24);
    assert(find_label(lv_screen_active(), "Satchel"));
    tap(174, 267);
    assert(find_label(lv_screen_active(), "Monster List"));
    tap(322, 418);
    assert(find_label(lv_screen_active(), "Satchel"));
    tap(322, 418);
    assert(!find_label(lv_screen_active(), "Satchel"));
    assert(!s.world.camp);
    const auto unchanged = s;
    tap(322, 418);
    assert(!std::memcmp(&s, &unchanged, sizeof(State)));
    tap(46, 24);
    tap_label("Team & stable");
    assert(find_label(lv_screen_active(), "Stable"));
    tap(322, 418);
    assert(find_label(lv_screen_active(), "Care"));
    swipe(50, 222, 150, 222);
    assert(find_label(lv_screen_active(), "Stats"));
    std::puts("PASS: tent pitches camp, B packs it, bag stays in slot 2, and B walks back through nested panels without teleporting");
  }
  {
    auto s = fixture();
    s.world.camp = 0;
    hw_ui_init(&s);
    tick();
    const auto before = s;
    const int choices[4][2] = {{180, 135}, {272, 202}, {180, 270}, {88, 202}};
    const char *headings[] = {"North", "East", "South", "West"};
    for (unsigned direction = 0; direction < 4; ++direction) {
      tap(230, 418);
      char heading[48];
      std::snprintf(heading, sizeof(heading), "Direction: %s", headings[s.world.direction]);
      tap_label(heading);
      tap(choices[direction][0], choices[direction][1]);
      assert(s.world.direction == direction && s.totalSteps == before.totalSteps &&
             s.world.x == before.world.x && s.world.y == before.world.y);
      auto *footer = child_at(lv_screen_active(), 0, 388, 368, 60);
      assert(footer && lv_obj_get_child_count(footer) == 4);
      assert(find_label(footer, "A") && find_label(footer, "B"));
      assert(!find_label(child_at(lv_screen_active(), 0, 52, 368, 336), LV_SYMBOL_HOME));
    }
    std::puts("PASS: direction selection lives inside the map, preserves location/steps, and leaves B in the last fixed slot");
  }
  {
    auto s = fixture();
    s.world.camp = 1;
    s.inventory.gold = 100;
    const auto food = s.inventory.food;
    hw_ui_init(&s);
    tick();
    tap(138, 24);
    assert(find_label(lv_screen_active(), "Satchel") && !find_label(lv_screen_active(), "Shop"));
    tap(324, 80);
    tap(46, 418);
    assert(s.world.camp && !s.world.inTown && atHome(s));
    tap(74, 108);
    tick(65);
    assert(s.inventory.food == food);
    tap(46, 418);
    assert(find_label(lv_screen_active(), "Shop"));
    assert(find_label(lv_screen_active(), "Food  8 G"));
    assert(!find_label(lv_screen_active(), "Ether  18 G") &&
           !find_label(lv_screen_active(), "Fine treat  30 G"));
    tap(174, 120);
    assert(s.inventory.food == food + 1 && s.inventory.gold == 92);
    tap(324, 80);
    tap(184, 350);
    tick(65);
    tap(322, 418);
    assert(s.world.camp && !s.world.inTown && atHome(s));
    std::puts("PASS: Satchel has no shop shortcut; the Hearth shop requires walking and "
              "Interact, sells only basic stock, and preserves home stable gates");
  }
  {
    auto s = fixture();
    companions(s, 4);
    s.world.camp = 1;
    s.world.x = 3;
    hw_ui_init(&s);
    tick();
    open_home_stable();
    tap(150, 329);
    assert(find_label(lv_screen_active(), "Companion") && hw_ui_selected_monster() == 3);
    const auto original = s;
    swipe(260, 210, 160, 210);
    assert(hw_ui_selected_monster() == 3 && find_label(lv_screen_active(), "Companion"));
    tap(169, 300);
    tap(273, 300);
    assert(!find_label(lv_screen_active(), "Trail companions") && !s.monsters[3].hibernating);
    tap(46, 24);
    assert(find_label(lv_screen_active(), "Care") && hw_ui_selected_monster() == 0);
    assert(!std::memcmp(&s, &original, sizeof(State)));
    std::puts("PASS: Stable is inspectable through the Book away from home, team/hibernation "
              "controls stay home-only, and header Pet returns to an active companion");
  }
  {
    auto s = fixture();
    companions(s, 3);
    s.world.camp = 1;
    for (unsigned i = 0; i < 3; ++i) {
      auto &m = s.monsters[i];
      m.level = 30;
      m.stage = m.growthShownStage = 3;
      m.growth = 100;
      m.hp = i * 50;
      m.mp = i * 10;
      m.hunger = i * 50;
      m.playNeed = i * 50;
      m.cleanliness = i * 50;
    }
    hw_ui_init(&s);
    tick();
    tap(46, 24);
    swipe(50, 222, 150, 222);
    const auto before = s;
    for (unsigned i = 0; i < 3; ++i) {
      assert(hw_ui_selected_monster() == i && find_label(lv_screen_active(), "Stats"));
      assert(find_label(lv_screen_active(), "0 - 100"));
      const auto &m = s.monsters[i];
      const auto st = stats(m);
      char name[64];
      std::snprintf(name, sizeof(name), "HP %u/%u", m.hp, st.hp);
      assert_meter(name, m.hp, st.hp);
      std::snprintf(name, sizeof(name), "MP %u/%u", m.mp, st.mp);
      assert_meter(name, m.mp, st.mp);
      const unsigned values[] = {st.attack, st.defense, st.magic, st.speed};
      const char *names[] = {"ATK", "DEF", "MAG", "SPD"};
      for (unsigned stat = 0; stat < 4; ++stat) {
        std::snprintf(name, sizeof(name), "%s %u", names[stat], values[stat]);
        assert_meter(name, values[stat]);
      }
      std::snprintf(name, sizeof(name), "Hunger %u", m.hunger);
      assert_meter(name, m.hunger);
      std::snprintf(name, sizeof(name), "Play need %u", m.playNeed);
      assert_meter(name, m.playNeed);
      std::snprintf(name, sizeof(name), "Clean %u", m.cleanliness);
      assert_meter(name, m.cleanliness);
      auto *title = find_label(lv_screen_active(), "Stats");
      auto *body = lv_obj_get_child(lv_obj_get_parent(title), -1);
      assert(!lv_obj_has_flag(body, LV_OBJ_FLAG_SCROLLABLE));
      lv_area_t bounds;
      lv_obj_get_content_coords(body, &bounds);
      for (unsigned n = 0; n < lv_obj_get_child_count(body); ++n) {
        auto *child = lv_obj_get_child(body, n);
        if (!lv_obj_check_type(child, &lv_image_class))
          assert_inside(child, bounds);
      }
      swipe(150, 210, 150, 110);
    }
    assert(hw_ui_selected_monster() == 0 && !std::memcmp(&s, &before, sizeof(State)));
    tap(324, 80);
    open_home_stable();
    tap(150, 131);
    const auto st = stats(s.monsters[0]);
    char name[64];
    std::snprintf(name, sizeof(name), "HP 0/%u", st.hp);
    assert_meter(name, 0, st.hp);
    assert(find_label(lv_screen_active(), "Companion"));
    assert(find_label(lv_screen_active(), "0 - 100"));
    std::puts("PASS: shared 0–100 pink stat bars have exact empty/half/full widths, retain HP/MP "
              "current/max and potential extents, compare swiped teammates without save changes, "
              "fit the fixed pet screen, and match Stable inspection");
  }
  {
    auto s = fixture();
    auto &m = s.monsters[0];
    give_six_spells(m);
    s.battle.phase = BattlePhase::Manual;
    s.battle.id = 1;
    s.battle.enemySpecies = 1;
    s.battle.enemyLevel = 1;
    s.battle.enemyHp = s.battle.enemyMaxHp = 100;
    s.battle.round = 1;
    hw_ui_init(&s);
    tick();
    tap(260, 340);
    auto *spellSheet = lv_obj_get_child(lv_screen_active(), -1);
    assert(find_label(spellSheet, "Spells"));
    auto *body = lv_obj_get_child(spellSheet, -1);
    lv_area_t bounds;
    lv_obj_get_content_coords(body, &bounds);
    for (unsigned slot = 0; slot < m.activeCount; ++slot) {
      auto *choice = button_labeled(spell_name(m.activeSpells[slot]));
      assert_inside(choice, bounds);
      assert(lv_obj_get_width(choice) == 156 && lv_obj_get_height(choice) == 68);
      assert_spell_card(choice, spellDefinition(m.activeSpells[slot]).stars);
    }
    const auto mp = m.mp;
    const auto selected = m.activeSpells[m.activeCount - 1];
    tap_label(spell_name(selected));
    assert(s.battle.commands[0] == 1 && s.battle.commandArgs[0] == selected &&
           m.mp == std::min<unsigned>(stats(m).mp, mp - spellDefinition(selected).mpCost + 1));
    std::puts("PASS: all six battle spells fit in a two-column command grid, including the "
              "last spell, and a deliberate touch casts the selected spell");
  }
  {
    for (unsigned keep = 0; keep < 2; ++keep) {
      auto s = fixture();
      companions(s, 2);
      s.world.x = 2;
      s.world.y = 7;
      s.world.inTown = 1;
      s.world.camp = 0;
      s.world.townDiscovered[0] = s.world.townDiscovered[1] = s.world.townDiscovered[2] = 1;
      s.world.guardianDefeated[0] = s.world.guardianDefeated[1] = 1;
      s.breederUnlocked = 1;
      for (unsigned parent = 0; parent < 2; ++parent) {
        auto &m = s.monsters[parent];
        m.stage = m.growthShownStage = 3;
        m.growth = 100;
        m.sex = parent;
        give_six_spells(m);
      }
      const auto before = s;
      const auto plan = breedingSpellOptions(s, 0, 1);
      assert(__builtin_popcount(plan.inheritedMask) >= 3);
      UiHooks hooks{};
      hooks.breed = capture_inheritance;
      breedCalls = 0;
      selectedInheritance = {};
      hw_ui_init(&s, hooks);
      tick();
      open_home_stable();
      tap(150, 131);
      tap(66, 300);
      tap(150, 200);
      tap(265, 321);
      assert(find_label(lv_screen_active(), "Inheritance: 3 + 1"));
      assert(find_label(lv_screen_active(), "Inherited 0 / 3"));
      assert(breedCalls == 0 && !std::memcmp(&s, &before, sizeof(State)));
      SpellMask chosen = 0;
      if (keep)
        for (unsigned spell = 0; spell < kSpellCount; ++spell)
          if ((plan.inheritedMask & (1u << spell)) && __builtin_popcount(chosen) < 3) {
            char text[48];
            std::snprintf(text, sizeof(text), "%s %s", LV_SYMBOL_PLUS, spell_name(spell));
            assert_spell_card(button_labeled(text), spellDefinition(spell).stars);
            tap_label(text);
            chosen |= 1u << spell;
          }
      assert(breedCalls == 0 && !std::memcmp(&s, &before, sizeof(State)));
      auto *inheritanceSheet = lv_obj_get_child(lv_screen_active(), -1);
      lv_obj_scroll_to_y(lv_obj_get_child(inheritanceSheet, -1), 4096, LV_ANIM_OFF);
      tick();
      tap_label(keep ? "Keep selected" : "Keep no spells");
      assert(breedCalls == 1 && selectedInheritance.confirmed);
      assert(selectedInheritance.spellCount == (keep ? 3 : 0));
      unsigned inherited = 0;
      for (unsigned i = 0; i < selectedInheritance.spellCount; ++i)
        inherited |= 1u << selectedInheritance.spells[i];
      assert(inherited == chosen);
    }
    std::puts("PASS: breeding picks up to three inherited spells from the core plan and sends "
              "an explicit confirmation, including intentional zero, before any attempt");
  }
  {
    auto s = fixture();
    auto &m = s.monsters[0];
    assert(m.activeCount == 0);
    const auto before = s;
    hw_ui_init(&s);
    tick();
    tap(46, 24);
    tap(265, 279);
    tap(170, 347);
    assert(find_label(lv_screen_active(), "Natural 0 / 3"));
    assert(find_label(lv_screen_active(), "Inherited 0 / 3"));
    unsigned char planned[kNaturalSpellLimit];
    naturalSpellPlan(m.species, planned);
    for (unsigned i = 0; i < kNaturalSpellLimit; ++i) {
      auto *card = button_labeled(spell_name(planned[i]));
      assert(lv_obj_has_state(card, LV_STATE_DISABLED));
      char text[24];
      std::snprintf(text, sizeof(text), "Lv %u", m.naturalLearnLevels[i]);
      assert(find_label(card, text));
      assert_spell_card(card, spellDefinition(planned[i]).stars);
      tap_label(spell_name(planned[i]));
    }
    assert(!std::memcmp(&s, &before, sizeof(State)));
    hw_ui_init(&s);
    tick();
    s.battle.phase = BattlePhase::Manual;
    s.battle.id = 1;
    s.battle.enemySpecies = 1;
    s.battle.enemyLevel = 1;
    s.battle.enemyHp = s.battle.enemyMaxHp = 100;
    s.battle.round = 1;
    hw_ui_refresh();
    tick();
    tap(260, 340);
    assert(find_label(lv_screen_active(), "No spells yet. Attack is ready."));
    tap(324, 80);
    tap(96, 340);
    assert(m.activeCount == 0 && s.battle.round == 2 && s.battle.enemyHp < 100);
    std::puts("PASS: fresh pets show their saved Natural unlock levels without rerolls, locked "
              "cards cannot teach spells early, and a pet with zero spells can still Attack");
  }
  {
    auto s = fixture();
    auto &m = s.monsters[0];
    give_six_spells(m);
    m.mp = 0;
    s.battle.phase = BattlePhase::Manual;
    s.battle.id = 1;
    s.battle.enemySpecies = 1;
    s.battle.enemyLevel = 1;
    s.battle.enemyHp = s.battle.enemyMaxHp = 100;
    s.battle.round = 1;
    hw_ui_init(&s);
    tick();
    tap(260, 340);
    const auto before = s;
    for (unsigned i = 0; i < m.activeCount; ++i) {
      const auto spell = m.activeSpells[i];
      auto *card = button_labeled(spell_name(spell));
      assert(lv_obj_has_state(card, LV_STATE_DISABLED));
      char cost[24];
      std::snprintf(cost, sizeof(cost), "MP %u", spellDefinition(spell).mpCost);
      assert(find_label(card, cost));
      tap_label(spell_name(spell));
    }
    assert(!std::memcmp(&s, &before, sizeof(State)));
    std::puts("PASS: battle MP labels use fixed spell definitions and unaffordable cards cannot "
              "spend MP, advance a turn, or substitute an attack");
  }
  {
    auto s = fixture();
    auto &m = s.monsters[0];
    s.world.camp = 1;
    m.level = kMaxLevel;
    const unsigned char active[] = {0, 2, 4, 1, 3, 5};
    m.activeCount = 6;
    std::copy(active, active + 6, m.activeSpells);
    m.naturalSpells = (1u << 0) | (1u << 2) | (1u << 4);
    m.naturalHistory = m.naturalSpells | (1u << 6);
    m.spellHistory = 63 | (1u << 6);
    m.pendingSpells = 1u << 6;
    hw_ui_init(&s);
    tick();
    open_home_stable();
    tap(150, 131);
    tap(170, 352);
    const auto rng = s.rng;
    const auto items = s.inventory;
    char text[64];
    std::snprintf(text, sizeof(text), "%s %s", LV_SYMBOL_PLUS, spell_name(6));
    tap_label(text);
    assert(find_label(lv_screen_active(), "Replace a Natural spell"));
    assert(!find_label(lv_screen_active(), spell_name(1)) &&
           !find_label(lv_screen_active(), spell_name(3)) &&
           !find_label(lv_screen_active(), spell_name(5)));
    tap_label(spell_name(4));
    assert(m.activeSpells[2] == 6 && m.activeSpells[3] == 1 && m.activeSpells[4] == 3 &&
           m.activeSpells[5] == 5 && (m.spellHistory & (1u << 4)));
    m.spellHistory |= 1u << 7;
    m.pendingSpells |= 1u << 7;
    hw_ui_refresh();
    tick();
    auto *sheet = lv_obj_get_child(lv_screen_active(), -1);
    lv_obj_scroll_to_y(lv_obj_get_child(sheet, -1), 120, LV_ANIM_OFF);
    tick();
    std::snprintf(text, sizeof(text), "%s %s", LV_SYMBOL_PLUS, spell_name(7));
    tap_label(text);
    assert(find_label(lv_screen_active(), "Replace an Inherited spell"));
    assert(!find_label(lv_screen_active(), spell_name(0)) &&
           !find_label(lv_screen_active(), spell_name(2)) &&
           !find_label(lv_screen_active(), spell_name(6)));
    tap_label(spell_name(3));
    assert(m.activeSpells[4] == 7 && m.naturalSpells == ((1u << 0) | (1u << 2) | (1u << 6)));
    assert(s.rng == rng && !std::memcmp(&items, &s.inventory, sizeof(items)));
    std::puts("PASS: overflow replacement shows only the matching Natural or Inherited slots, "
              "retains forgotten history, preserves the other category, and costs no items/RNG");
  }
  {
    auto s = fixture();
    hw_ui_init(&s);
    tick();
    tap(138, 24);
    tap(174, 267);
    assert(!find_label(lv_screen_active(), "20"));
    s.knownRecipeHints |= 1u << 13;
    hw_ui_refresh();
    tick();
    auto *entry = find_label(lv_screen_active(), "20");
    assert(entry);
    auto *cell = lv_obj_get_parent(entry);
    unsigned images = 0;
    for (unsigned i = 0; i < lv_obj_get_child_count(cell); ++i)
      images += lv_obj_check_type(lv_obj_get_child(cell, i), &lv_image_class);
    assert(images == 5); // One silhouette plus four code-native star badges.
    s = fixture();
    auto &m = s.monsters[0];
    m.species = 19;
    std::snprintf(m.nickname, sizeof(m.nickname), "Wishmane");
    s.catalog[0] = 0;
    s.catalog[19] = 1;
    m.activeCount = 0;
    m.naturalSpells = m.naturalHistory = m.spellHistory = m.pendingSpells = 0;
    unsigned char plan[kNaturalSpellLimit];
    naturalSpellPlan(19, plan);
    for (unsigned i = 0; i < kNaturalSpellLimit; ++i)
      m.naturalLearnLevels[i] = spellDefinition(plan[i]).minLearnLevel;
    hw_ui_init(&s);
    tick();
    tap(46, 24);
    tap(265, 279);
    auto *statsTitle = find_label(lv_screen_active(), "Stats");
    auto *body = lv_obj_get_child(lv_obj_get_parent(statsTitle), -1);
    unsigned rank = 0;
    for (unsigned i = 0; i < lv_obj_get_child_count(body); ++i) {
      auto *child = lv_obj_get_child(body, i);
      if (lv_obj_check_type(child, &lv_image_class)) {
        const auto *source = static_cast<const lv_image_dsc_t *>(lv_image_get_src(child));
        if (source && source->header.w == 16 && source->header.h == 16)
          ++rank;
      }
    }
    assert(rank == 4);
    tap(170, 347);
    auto *hearthwish = button_labeled(spell_name(22));
    assert(lv_obj_has_state(hearthwish, LV_STATE_DISABLED));
    assert_spell_card(hearthwish, 4);
    std::puts("PASS: the secret monster stays hidden until its clue, then shows four pixel "
              "stars; Wishmane Stats and locked Hearthwish retain clear, non-overlapping badges");
  }
  {
    auto s = fixture();
    family_fixture::reset(s);
    hw_ui_init(&s, family_fixture::hooks());
    tick();
    tap(46, 24);
    swipe(50, 222, 150, 222);
    const auto before = s;
    tap_label("Family Tree");
    assert(find_label(lv_screen_active(), "Generation 301"));
    assert(find_label(lv_screen_active(), "Dewdrop") && find_label(lv_screen_active(), "Ember"));
    assert(find_label(lv_screen_active(), "Heir 1") && find_label(lv_screen_active(), "Heir 2"));
    auto *title = find_label(lv_screen_active(), "Family Tree");
    auto *body = lv_obj_get_child(lv_obj_get_parent(title), -1);
    lv_area_t bounds;
    lv_obj_get_coords(body, &bounds);
    for (unsigned i = 0; i < lv_obj_get_child_count(body); ++i)
      assert_inside(lv_obj_get_child(body, i), bounds);
    tap(326, 336); // child page 2
    assert(find_label(lv_screen_active(), "Heir 3") && find_label(lv_screen_active(), "Heir 4"));
    tap(326, 336); // child page 3
    assert(find_label(lv_screen_active(), "Heir 5") && !find_label(lv_screen_active(), "Heir 1"));
    tap(42, 336); // first child page
    assert(find_label(lv_screen_active(), "Heir 1"));
    tap_label("Heir 1");
    assert(find_label(lv_screen_active(), "Generation 302"));
    tap(322, 115); // root
    assert(find_label(lv_screen_active(), "Generation 301"));
    tap_label("Ember");
    assert(find_label(lv_screen_active(), "Generation 1"));
    tap(322, 115);
    tap_label("Founder"); // second parent branch
    assert(find_label(lv_screen_active(), "Generation 1"));
    tap(322, 115);
    // Follow the actual ancestor card repeatedly, well past the former 192-record limit.
    for (unsigned remaining = family_fixture::depth; remaining; --remaining) {
      tap(97, 159);
      char generation[40];
      std::snprintf(generation, sizeof(generation), "Generation %u", remaining);
      assert(find_label(lv_screen_active(), generation));
    }
    assert(find_label(lv_screen_active(), "Founder"));
    assert(!std::memcmp(&s, &before, sizeof(State)));
    tap(322, 115);
    family_fixture::nodes[family_fixture::depth * 2].generation = UINT64_MAX;
    hw_ui_refresh();
    tick();
    auto *generation = find_label(lv_screen_active(), "Generation 18446744073709551615");
    assert(generation);
    assert_inside(generation, bounds);
    assert(lv_obj_get_height(generation) <= 20);
    family_fixture::status = ArchiveStatus::IoError;
    hw_ui_refresh();
    tick();
    assert(find_label(lv_screen_active(), "Family record unavailable."));
    tap(324, 80);
    assert(find_label(lv_screen_active(), "Stats") && hw_ui_selected_monster() == 0);
    assert(!std::memcmp(&s, &before, sizeof(State)));
    std::puts("PASS: Stats opens a read-only Family Tree; 64-bit IDs, both parents, partner, "
              "paged children, root return, and 300 ancestor taps retain every branch without "
              "a depth cap; unavailable records remain honest and Close preserves Stats");
  }
  {
    auto s = fixture();
    companions(s, 4);
    s.world.camp = 1;
    family_fixture::reset(s);
    hw_ui_init(&s, family_fixture::hooks());
    tick();
    open_home_stable();
    auto *stableTitle = find_label(lv_screen_active(), "Stable");
    assert(stableTitle);
    tap(272, 80); // fixed moon tab
    assert(find_label(lv_screen_active(), "Hibernating"));
    assert(find_label(lv_screen_active(), "Sleeper 1") &&
           find_label(lv_screen_active(), "Sleeper 4"));
    tap(308, 347); // cold next page
    assert(find_label(lv_screen_active(), "Sleeper 5") &&
           find_label(lv_screen_active(), "Sleeper 7"));
    const auto before = s;
    tap(100, 123); // inspect a cold pet
    assert(find_label(lv_screen_active(), "Family Tree"));
    assert(find_label(lv_screen_active(), "Sleeper 5") && find_label(lv_screen_active(), "Wake"));
    tap(324, 80);
    assert(find_label(lv_screen_active(), "Hibernating") &&
           find_label(lv_screen_active(), "Sleeper 5"));
    assert(!std::memcmp(&s, &before, sizeof(State)));
    tap(306, 128); // wake from page, carrying the whole 64-bit ID
    assert(family_fixture::restoredId == family_fixture::base + 2005);
    assert(family_fixture::restoreCalls == 1 && hw_ui_selected_monster() == 4);
    assert(find_label(lv_screen_active(), "Companion") &&
           find_label(lv_screen_active(), "Sleeper 5"));
    assert(validateState(s));
    tap_label("Family Tree");
    tap(324, 80);
    assert(find_label(lv_screen_active(), "Companion"));
    // Archive an eligible resident through the runtime hook, not a hidden deletion.
    tap(324, 80);
    open_home_stable();
    tap(100, 307); // fourth resident row
    assert(hw_ui_selected_monster() == 3);
    tap(274, 311); // hibernate
    assert(family_fixture::archivedIndex == 3 && find_label(lv_screen_active(), "Hibernating"));
    assert(s.monsterCount == 4);
    auto away = fixture();
    away.world.x = 4;
    away.world.y = 3;
    away.world.camp = 0;
    family_fixture::reset(away);
    hw_ui_init(&away, family_fixture::hooks());
    tick();
    tap(138, 24);
    tap(174, 267);
    tap(174, 125);
    tap(272, 80);
    assert(find_label(lv_screen_active(), "Hibernating") &&
           !find_label(lv_screen_active(), "Wake"));
    const auto awayBefore = away;
    tap(100, 123);
    assert(find_label(lv_screen_active(), "Family Tree") &&
           !find_label(lv_screen_active(), "Wake"));
    assert(!std::memcmp(&away, &awayBefore, sizeof(State)));
    assert(!family_fixture::restoreCalls);
    std::puts("PASS: the Stable moon tab pages cold companions, inspects their family, restores "
              "the exact 64-bit ID only at home, and routes explicit hibernation through the "
              "archive hook without changing party order; away inspection stays read-only");
  }
  {
    auto s = fixture();
    s.settings.setupComplete = 0;
    sealState(s);
    const auto before = s;
    hw_ui_init(&s);
    tick();
    auto *intro = find_text(lv_screen_active(), "Everyone dreams of Gondwanaland");
    assert(intro && find_text(lv_screen_active(), "one baby slime"));
    assert(find_text(lv_screen_active(), "fear keeps them apart"));
    lv_area_t introBounds;
    lv_obj_get_coords(intro, &introBounds);
    assert(introBounds.y2 < 344 && introBounds.x1 >= 0 && introBounds.x2 < 368);
    assert(!std::memcmp(&s, &before, sizeof(State)));
    tap(184, 372);
    assert(find_label(lv_screen_active(), "First steps: Wi-Fi"));
    assert(!std::memcmp(&s, &before, sizeof(State)));
    const char *stages[3][3] = {{"shutting the gates", "monster makers", "families afraid"},
                                {"mistook its watch", "sharing the work", "heard us out"},
                                {"traveler's sketch", "Wildlink", "willing dragon"}};
    const unsigned coords[3][2] = {{4, 1}, {7, 4}, {2, 7}};
    for (unsigned town = 0; town < 3; ++town)
      for (unsigned stage = 0; stage < 3; ++stage) {
        s = fixture();
        s.world.x = coords[town][0];
        s.world.y = coords[town][1];
        s.world.inTown = 1;
        s.world.camp = 0;
        s.world.townDiscovered[town] = 1;
        for (unsigned t = 0; t < town; ++t)
          s.world.townDiscovered[t] = s.world.guardianDefeated[t] = 1;
        s.world.guardianDefeated[town] = stage > 0;
        s.world.townRestored[town] = stage > 1;
        s.breederUnlocked = town == 2 && stage > 0;
        s.world.visited[s.world.y * 9 + s.world.x] = 1;
        s.world.revealed[s.world.y * 9 + s.world.x] = 1;
        sealState(s);
        const auto original = s;
        hw_ui_init(&s);
        tick();
        tap(184, 218);
        tick(100);    // physically walk beside the guardian square
        tap(46, 418); // Talk, not Interact
        auto *dialogue = find_text(lv_screen_active(), stages[stage][town]);
        assert(dialogue);
        auto *body = lv_obj_get_parent(dialogue);
        lv_area_t area;
        lv_obj_get_coords(body, &area);
        assert_inside(dialogue, area);
        if (town == 1 && stage == 2)
          assert(find_text(lv_screen_active(), "only an idea"));
        assert(!std::memcmp(&s, &original, sizeof(State)));
        tap(324, 80);
        assert(s.battle.phase == BattlePhase::None);
        if (town == 0 && stage == 0) {
          tap(46, 418); // Talk first, then deliberately choose the challenge.
          auto *challenge = button_labeled("Challenge guardian");
          assert(challenge);
          lv_obj_scroll_to_view(challenge, LV_ANIM_OFF);
          tick();
          tap_label("Challenge guardian");
          assert(s.battle.phase == BattlePhase::Manual && s.battle.guardian);
        }
      }
    s = fixture();
    s.world.camp = 1;
    for (unsigned t = 0; t < 3; ++t)
      s.world.townDiscovered[t] = s.world.guardianDefeated[t] = s.world.townRestored[t] = 1;
    s.breederUnlocked = 1;
    sealState(s);
    hw_ui_init(&s);
    tick();
    assert(!find_label(lv_screen_active(), "EARTHWILD"));
    tap(46, 418); // revisit the physical Hearth with a progressed save
    const auto progressed = s;
    tap(184, 218);
    tick(100);
    tap(46, 418);
    assert(find_text(lv_screen_active(), "Gondwanaland welcomed humans and monsters"));
    assert(find_text(lv_screen_active(), "slime chose to trust you"));
    assert(!std::memcmp(&s, &progressed, sizeof(State)));
    tap(324, 80);
    tap(184, 306);
    tick(100);
    tap(46, 418);
    assert(find_text(lv_screen_active(), "Are you HUNGRY?"));
    assert(!std::memcmp(&s, &progressed, sizeof(State)));
    std::puts("PASS: Gondwanaland intro fits before setup; all nine town story stages "
              "follow existing guardian/rebuild progress without changing saves, starting "
              "a fight through Talk, revealing the ending, or unlocking future inventions");
  }
  {
    // Every existing clue keeps its recipe and adds readable lore before the
    // same explicit acknowledgment. No reading action rolls or grants a clue.
    for (unsigned clue = 0; clue < kRecipeCount; ++clue) {
      auto s = fixture();
      s.event.type = EncounterType::Clue;
      s.event.id = 100 + clue;
      s.event.detail = clue;
      sealState(s);
      const auto before = s;
      hw_ui_init(&s);
      tick();
      auto *text = find_text(lv_screen_active(), kRecipes[clue].hint);
      assert(text && std::strstr(lv_label_get_text(text), kTrailLore[clue]));
      lv_area_t area;
      lv_obj_get_coords(text, &area);
      assert(area.y2 < 315); // OK begins at body y212, global y315.
      assert(!std::memcmp(&s, &before, sizeof(State)));
      tap(182, 337);
      assert(s.event.type == EncounterType::None && (s.knownRecipeHints & (1u << clue)));
    }
    const unsigned coordinates[3][2] = {{4, 1}, {7, 4}, {2, 7}};
    for (unsigned town = 0; town < 3; ++town) {
      auto s = fixture();
      s.world.x = coordinates[town][0];
      s.world.y = coordinates[town][1];
      s.world.inTown = 1;
      s.world.townDiscovered[town] = s.world.guardianDefeated[town] = 1;
      s.quests[town].accepted = 1;
      sealState(s);
      const auto before = s;
      hw_ui_init(&s);
      tick();
      tap(184, 306);
      tick(100);
      tap(46, 418);
      auto *description = find_label(lv_screen_active(), kQuests[town].description);
      assert(description);
      lv_area_t area;
      lv_obj_get_coords(description, &area);
      assert(area.y2 < 220); // request progress starts at body y117.
      assert(!std::memcmp(&s, &before, sizeof(State)));
    }
    auto s = fixture();
    s.event.type = EncounterType::Merchant;
    s.event.id = 200;
    sealState(s);
    const auto before = s;
    hw_ui_init(&s);
    tick();
    auto *mira = find_text(lv_screen_active(), "Mira: Every map");
    assert(mira);
    lv_area_t area;
    lv_obj_get_coords(mira, &area);
    assert(area.y2 < 273); // merchant choices start at body y170.
    assert(!std::memcmp(&s, &before, sizeof(State)));
    tap_label("Shop");
    assert(find_label(lv_screen_active(), "Shop"));
    assert(find_label(lv_screen_active(), "Food  8 G"));
    assert(!std::memcmp(&s, &before, sizeof(State)));
    std::puts("PASS: all fourteen discovery notes retain their breeding hint and fit added "
              "Gondwanaland lore above OK; Mira's merchant story preserves the physical shop "
              "and grants no items or new technology merely by reading");
  }
  {
    auto s = fixture();
    UiHooks hooks{};
    hooks.wifi_setup_available = true;
    hooks.wifi_connected = wifi_connected;
    hooks.network_status = wifi_status;
    hooks.wifi_connect = wifi_connect;
    wifiConnected = false;
    wifiCalls = 0;
    wifiStatusText = "Not connected";
    hw_ui_init(&s, hooks);
    tick();
    tap(322, 24);
    tap(90, 128);
    assert(find_label(lv_screen_active(), "Wi-Fi"));
    const auto before = s;
    auto *root = lv_screen_active();
    lv_obj_t *fields[2]{};
    const auto collect = [&](auto &&self, lv_obj_t *object) -> void {
      if (lv_obj_check_type(object, &lv_textarea_class)) {
        if (!fields[0])
          fields[0] = object;
        else
          fields[1] = object;
      }
      for (unsigned i = 0; i < lv_obj_get_child_count(object); ++i)
        self(self, lv_obj_get_child(object, i));
    };
    collect(collect, root);
    assert(fields[0] && fields[1] && lv_textarea_get_password_mode(fields[1]));
    auto *keyboard = find_type(root, &lv_keyboard_class);
    assert(keyboard);
    lv_area_t keyboardBounds{20, 104, 347, 375};
    assert_inside(keyboard, keyboardBounds);
    lv_textarea_set_text(fields[0], "Test network");
    lv_textarea_set_text(fields[1], "test-only-secret");
    tap(80, 166); // edit the masked password field
    auto *originalName = fields[0], *originalSecret = fields[1];
    wifiStatusText = "Joining Test network";
    tick(20);
    assert(!wifiCalls && !std::strcmp(lv_textarea_get_text(originalName), "Test network"));
    assert(!std::strcmp(lv_textarea_get_text(originalSecret), "test-only-secret"));
    tap(302, 166); // actual Join action
    assert(wifiCalls == 1 && !std::strcmp(wifiSubmittedName, "Test network"));
    assert(!std::strcmp(wifiSubmittedSecret, "test-only-secret"));
    assert(find_text(lv_screen_active(), "Credentials submitted"));
    assert(!find_text(lv_screen_active(), "Connected"));
    wifiConnected = true;
    wifiStatusText = "Test network";
    tick(20);
    assert(find_text(lv_screen_active(), "Connected"));
    assert(originalName == fields[0] &&
           !std::strcmp(lv_textarea_get_text(originalSecret), "test-only-secret"));
    hw_ui_refresh();
    tick();
    fields[0] = fields[1] = nullptr;
    collect(collect, root);
    assert(!std::strcmp(lv_textarea_get_text(fields[0]), "Test network"));
    assert(!std::strcmp(lv_textarea_get_text(fields[1]), "test-only-secret"));
    tap_label("Back");
    assert(find_label(lv_screen_active(), "Settings") && !std::memcmp(&s, &before, sizeof(State)));
    auto browser = fixture();
    hooks.wifi_setup_available = false;
    hw_ui_init(&browser, hooks);
    tick();
    tap(322, 24);
    tap(90, 128);
    fields[0] = fields[1] = nullptr;
    collect(collect, lv_screen_active());
    assert(!fields[0] && !fields[1]);
    assert(find_text(lv_screen_active(), "No router password is needed"));
    assert(wifiCalls == 1);
    std::puts("PASS: native Wi-Fi keeps masked input through live connection status and redraws, "
              "submits only on Join without claiming success, and browser Wi-Fi has no credential "
              "fields or submissions; both preserve game progress");
  }
  {
    auto s = fixture();
    s.settings.setupComplete = 0;
    sealState(s);
    player_fixture::reset(s);
    player_fixture::preferences.month = 2;
    player_fixture::preferences.day = 30;
    player_fixture::preferences.bedMinute = player_fixture::preferences.wakeMinute = 360;
    auto hooks = player_fixture::hooks(true);
    hooks.wifi_connect = wifi_connect;
    wifiCalls = 0;
    hw_ui_init(&s, hooks);
    tick();
    const auto before = s;
    tap(184, 372);
    assert(find_label(lv_screen_active(), "First steps: Wi-Fi"));
    tap_label("Not now");
    assert(find_label(lv_screen_active(), "Meet your Master"));
    assert(!player_fixture::saves && !wifiCalls && !s.settings.setupComplete);
    tap_label("Girl");
    lv_obj_t *name = nullptr;
    auto findName = [&](auto &&self, lv_obj_t *root) -> void {
      if (lv_obj_check_type(root, &lv_textarea_class))
        name = root;
      for (unsigned i = 0; i < lv_obj_get_child_count(root); ++i)
        self(self, lv_obj_get_child(root, i));
    };
    findName(findName, lv_screen_active());
    assert(name);
    auto *keyboard = find_type(lv_screen_active(), &lv_keyboard_class);
    assert(keyboard);
    lv_area_t keyboardBounds{0, 0, 367, 389};
    assert_inside(keyboard, keyboardBounds);
    lv_textarea_set_text(name, "");
    tap(65, 260);
    assert(!std::strcmp(lv_textarea_get_text(name), "q")); // real on-screen keyboard tap
    lv_textarea_set_text(name, "  Ari  ");
    tap_label("Next");
    assert(find_label(lv_screen_active(), "Date & time"));
    tap_label("Next");
    assert(find_text(lv_screen_active(), "valid local date"));
    tap(322, 148); // month +: March 30, keeping a valid date
    tap(322, 284); // choose UTC, does not itself edit date/time
    tap_label("Daylight saving: automatic");
    tap_label("Next");
    assert(find_label(lv_screen_active(), "Sleep schedule"));
    tap_label("Next");
    assert(find_text(lv_screen_active(), "different bedtime"));
    tap(322, 130);
    tap_label("Next");
    assert(find_label(lv_screen_active(), "Your birthday"));
    assert(find_label(lv_screen_active(), "Setup date: 03 / 30"));
    tap(322, 138);
    tap_label("Use setup date");
    tap_label("Next");
    assert(find_label(lv_screen_active(), "Ready for the road"));
    tap_label("Sound: on");
    assert(!player_fixture::saves && !wifiCalls && !s.settings.setupComplete);
    player_fixture::failSave = true;
    tap_label("Finish");
    assert(player_fixture::saves == 1 && !s.settings.setupComplete &&
           !std::memcmp(&s, &before, sizeof(State)));
    assert(find_text(lv_screen_active(), "could not be saved"));
    player_fixture::failSave = false;
    tap_label("Finish");
    assert(player_fixture::saves == 2 && s.settings.setupComplete &&
           player_fixture::submittedFinish);
    assert(player_fixture::submitted.avatar == 1 &&
           !std::strcmp(player_fixture::submitted.playerName, "Ari"));
    assert(player_fixture::submitted.birthdayMonth == 0 &&
           player_fixture::submitted.birthdayDay == 0);
    assert(player_fixture::preferences.birthdayMonth == 3 &&
           player_fixture::preferences.birthdayDay == 30);
    assert(player_fixture::submitted.applyDateTime && !player_fixture::submitted.automaticDst);
    assert(player_fixture::submitted.timeZone == 1 && !player_fixture::submitted.soundEnabled);
    assert(!player_fixture::legacyClockCalls && !wifiCalls);
    assert(!std::memcmp(s.monsters, before.monsters, sizeof(s.monsters)) &&
           s.totalSteps == before.totalSteps);
    const auto completed = s;
    const auto savedPrefs = player_fixture::preferences;
    tap(322, 24);
    tap_label("Setup");
    tap_label("Not now");
    tap_label("Next");
    assert(find_label(lv_screen_active(), "Date & time"));
    tap(322, 232);
    tap_label("Cancel");
    assert(find_label(lv_screen_active(), "Settings") &&
           !std::memcmp(&s, &completed, sizeof(State)));
    assert(player_fixture::saves == 2 && player_fixture::preferences.hour == savedPrefs.hour);
    std::puts(
        "PASS: first setup can skip Wi-Fi, drafts "
        "Boy/Girl/name/date/zone/DST/sleep/birthday/sound, "
        "rejects invalid dates and equal sleep times, completes only after successful final save, "
        "defaults blank birthday to setup date, and replay cancellation preserves all progress");
  }
  {
    auto s = fixture();
    player_fixture::reset(s);
    hw_ui_init(&s, player_fixture::hooks(false));
    tick();
    tap(322, 24);
    tap(260, 194);
    assert(find_label(lv_screen_active(), "Date & time"));
    assert(find_label(lv_screen_active(), "12:00"));
    tap(322, 284);
    assert(find_label(lv_screen_active(), "20:00"));
    tap_label("Next");
    tap_label("Next");
    tap_label("Next");
    tap_label("Apply");
    assert(player_fixture::saves == 1 && !player_fixture::submittedFinish);
    assert(!player_fixture::submitted.applyDateTime && player_fixture::submitted.timeZone == 1);
    assert(player_fixture::submitted.hour == 20);
    tap(260, 194);
    tap(322, 232);
    assert(find_label(lv_screen_active(), "20:15"));
    tap(322, 284);
    assert(find_label(lv_screen_active(), "20:15"));
    tap_label("Cancel");
    for (unsigned town = 0; town < 3; ++town) {
      s.world.townDiscovered[town] = s.world.guardianDefeated[town] = s.world.townRestored[town] =
          1;
      s.quests[town].accepted = 0;
      s.quests[town].completions = 1;
      s.quests[town].lastClaimDay = s.wallMinute / 1440 + 1;
    }
    hw_ui_init(&s);
    tick();
    assert(!has_dot(header_button(189)));
    s.quests[0].accepted = 1;
    hw_ui_refresh();
    tick();
    assert(has_dot(header_button(189)));
    std::puts(
        "PASS: zone-only date/time previews match the final displayed local clock without "
        "resetting UTC, manually edited local time survives zone changes, and date folds "
        "do not offer repeatable quest notifications early while active requests remain visible");
  }
  {
    for (unsigned count : {3u, 20u, 40u}) {
      auto s = fixture();
      companions(s, 3);
      player_fixture::reset(s);
      player_fixture::add_cold(count - 3);
      auto hooks = player_fixture::hooks(false);
      player_fixture::preferences.avatar = 1;
      hw_ui_init(&s, hooks);
      tick();
      tap(322, 24);
      const auto before = s;
      tap_label("Birthday");
      assert(find_label(lv_screen_active(), "Happy Birthday!"));
      char total[80];
      std::snprintf(total, sizeof(total), "%u companions, one shared home.", count);
      assert(find_label(lv_screen_active(), total));
      assert(!player_fixture::acks);
      std::uint32_t width = 0, height = 0;
      assert(hw_ui_birthday_size(width, height) && width == 368 &&
             (count <= 20 ? height == 400 : height > 400));
      if (count > 20) {
        swipe(250, 340, 250, 150);
        auto *scroller = child_at(lv_screen_active(), 0, 0, 368, 400);
        assert(scroller && lv_obj_get_scroll_y(scroller) > 0);
        assert(!std::memcmp(&s, &before, sizeof(State)));
      }
      assert(hw_ui_birthday_render_tile(0));
      auto *viewport = child_at(lv_screen_active(), 0, 0, 368, 400);
      assert(viewport);
      auto *canvas = lv_obj_get_child(viewport, 0);
      unsigned petImages = 0, avatarImages = 0;
      for (unsigned i = 0; i < lv_obj_get_child_count(canvas); ++i) {
        auto *image = lv_obj_get_child(canvas, i);
        if (lv_obj_check_type(image, &lv_image_class)) {
          auto *d = static_cast<const lv_image_dsc_t *>(lv_image_get_src(image));
          if (d->header.w == 96)
            ++petImages;
          else if (d->header.w == art::player_frame_width &&
                   d->header.h == art::player_frame_height)
            ++avatarImages;
        }
      }
      assert(avatarImages == 1);
      if (count <= 20)
        assert(petImages == count);
      for (unsigned offset = 400; offset < height; offset += 400)
        assert(hw_ui_birthday_render_tile(offset));
      assert(!hw_ui_birthday_render_tile(height));
      hw_ui_birthday_export_end();
      assert(find_label(lv_screen_active(), "Save PNG"));
      tap_label("Save PNG");
      assert(player_fixture::shares == 1 && !player_fixture::acks &&
             !std::memcmp(&s, &before, sizeof(State)));
      tap_label("Close");
      assert(find_label(lv_screen_active(), "Settings"));
    }
    auto s = fixture();
    player_fixture::reset(s);
    auto hooks = player_fixture::hooks(false);
    player_fixture::due = true;
    hw_ui_init(&s, hooks);
    tick();
    assert(find_label(lv_screen_active(), "Happy Birthday!") && player_fixture::acks == 1);
    tap_label("Close");
    tick();
    assert(!find_label(lv_screen_active(), "Happy Birthday!") && player_fixture::acks == 1);
    s = fixture();
    player_fixture::reset(s);
    player_fixture::due = true;
    s.battle.phase = BattlePhase::Waiting;
    s.battle.enemySpecies = 1;
    s.battle.enemyHp = s.battle.enemyMaxHp = 50;
    hw_ui_init(&s, player_fixture::hooks(false));
    tick();
    assert(!player_fixture::acks);
    assert(!find_label(lv_screen_active(), "Happy Birthday!"));
    std::puts(
        "PASS: birthday cards show exactly 3 or 20 currently owned pets including cold stable "
        "companions around the selected player, page/export all 40 without truncation, keep "
        "controls outside the 400px card, preserve saves, and acknowledge automatic delivery "
        "only after safe visible opening rather than during battle or manual preview");
  }
  {
    const auto before = art::codec::cached_bytes;
    for (unsigned avatar = 0; avatar < art::player_frame_count; ++avatar) {
      const auto *image = art::player(avatar);
      assert(image && image == art::player(avatar) && image->header.cf == LV_COLOR_FORMAT_RGB565A8);
      assert(image->header.w == 64 && image->header.h == 80 && image->data_size == 64 * 80 * 3);
    }
    assert(!art::player(2) && art::codec::cached_bytes == before);
    std::puts("PASS: both anime player sprites are immutable 64x80 RGB565A8 descriptors in flash, "
              "keep 32x40 and 48x60 display footprints, and allocate no decoded asset cache");
  }
  std::puts("All native touch-flow checks passed.");
  std::set<const lv_image_dsc_t *> frames;
  for (const auto &sp : kSpecies)
    for (int stage = 1; stage <= 3; ++stage)
      for (int pose = 0; pose < 4; ++pose) {
        auto *f = art::monster(sp.id, stage, pose);
        assert(f && f->data && f->data_size == 96 * 96 * 3);
        frames.insert(f);
      }
  const char *groups[] = {"terrain", "town", "care"};
  const int counts[] = {24, 16, 12};
  {
    auto s = fixture(); s.wallMinute = 14 * 60 + 7; s.inventory.gold = 321;
    hw_ui_init(&s); tick();
    auto *clock = find_label(lv_screen_active(), "2:07 PM");
    auto *gold = find_label(lv_screen_active(), "Gold 321");
    assert(clock && gold);
    for (auto *overlay : {clock, gold}) {
      assert(lv_obj_get_style_bg_opa(overlay, 0) == LV_OPA_TRANSP);
      assert(lv_obj_get_style_border_width(overlay, 0) == 0);
      assert(!lv_obj_has_flag(overlay, LV_OBJ_FLAG_CLICKABLE));
      assert(lv_obj_get_parent(overlay) == lv_screen_active());
    }
    s.wallMinute++; s.inventory.gold = 400; hw_ui_refresh(); tick();
    assert(find_label(lv_screen_active(), "2:08 PM"));
    assert(find_label(lv_screen_active(), "Gold 400"));
    std::puts("PASS: actual local time and live gold update as transparent borderless text overlays");
  }
  for (int group = 0; group < 3; ++group)
    for (int i = 0; i < counts[group]; ++i) {
      auto *f = art::tile(groups[group], i);
      assert(f && f->data);
      frames.insert(f);
    }
  assert(frames.size() == 3u * kSpeciesCount + 9 + 52 && frames.size() == art::frame_count &&
         art::codec::cached_bytes == art::total_bitmap_bytes);
  std::printf("PASS: all %u compressed frames decode within the exact %u-byte cache budget\n",
              art::frame_count, art::total_bitmap_bytes);
}

