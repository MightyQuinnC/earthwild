namespace hearthwild { bool ui_pointer_held(); }
#define main previous_touch_scenarios
#include "touch_controls_ui_tests.cpp"
#undef main

static unsigned showcaseDispatches = 0, showcaseHaptics = 0;
static unsigned calendarReads = 0;
static bool dateAvailable = true;
static UiPlayerSettings dateValue{};
static lv_obj_t* text_is(lv_obj_t* object, const char* text) {
  if (lv_obj_check_type(object, &lv_label_class) && !std::strcmp(lv_label_get_text(object), text)) return object;
  for (unsigned n = 0; n < lv_obj_get_child_count(object); ++n)
    if (auto* found = text_is(lv_obj_get_child(object, n), text)) return found;
  return nullptr;
}
static lv_obj_t* portrait_in(lv_obj_t* object) {
  if (lv_obj_check_type(object, &lv_image_class)) return object;
  for (unsigned n = 0; n < lv_obj_get_child_count(object); ++n)
    if (auto* found = portrait_in(lv_obj_get_child(object, n))) return found;
  return nullptr;
}
static void snapshot(lv_display_t* display, const std::vector<unsigned char>& pixels, const char* name, unsigned width) {
  const char* folder = std::getenv("EARTHWILD_SHOWCASE_SCREENSHOTS");
  if (!folder) return;
  lv_obj_invalidate(lv_screen_active());
  lv_refr_now(display);
  char path[512]; std::snprintf(path, sizeof(path), "%s/%s-%u.bgra", folder, name, width);
  auto* output = std::fopen(path, "wb"); assert(output);
  const auto bytes = width * unsigned(lv_display_get_vertical_resolution(display)) * 4;
  assert(bytes <= pixels.size() && std::fwrite(pixels.data(), 1, bytes, output) == bytes);
  std::fclose(output);
}
static void swipe(bool left) {
  hw_ui_tick();
  const auto read_pointer = []() { lv_tick_inc(20); lv_timer_handler(); };
  lv_obj_update_layout(g.root);
  auto* canvas = lv_obj_get_child(g.root, 0);
  lv_area_t area; lv_obj_get_coords(canvas, &area);
  lv_obj_get_transformed_area(canvas, &area, LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
  px = area.x1 + (area.x2 - area.x1) * (left ? 3 : 1) / 4;
  py = (area.y1 + area.y2) / 2; down = true; read_pointer();
  for (unsigned step = 0; step < 8; ++step) { px += left ? -12 : 12; read_pointer(); }
  down = false; read_pointer();
}
int main() {
  lv_init(); auto* display = lv_display_create(410, 502);
  std::vector<unsigned char> pixels(410 * 502 * 4);
  lv_display_set_color_format(display, LV_COLOR_FORMAT_ARGB8888);
  lv_display_set_buffers(display, pixels.data(), nullptr, pixels.size(), LV_DISPLAY_RENDER_MODE_FULL);
  lv_display_set_flush_cb(display, [](lv_display_t* d, const lv_area_t*, unsigned char*) { lv_display_flush_ready(d); });
  auto* input = lv_indev_create(); lv_indev_set_type(input, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(input, [](lv_indev_t*, lv_indev_data_t* value) { value->point = {px, py}; value->state = down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED; });
  auto state = createGame(59, 720); state.settings.setupComplete = 1;
  state.monsters[0].growthShownStage = state.monsters[0].stage;
  for (unsigned n = 1; n < 4; ++n) { state.monsters[n] = state.monsters[0]; state.monsters[n].id = state.monsters[n].lineageId = n + 1; state.lineage[n] = {n + 1, 0, 0, 1}; }
  state.monsterCount = state.lineageCount = 4; state.nextMonsterId = 5; state.ownedSpecies[0] = 4;
  state.partyCount = 3; state.party[0] = 2; state.party[1] = 0; state.party[2] = 1; state.featuredSlot = 1;
  const char* names[] = {"Willow", "Pebble", "Sprig", "Stable only"};
  for (unsigned n = 0; n < 4; ++n) std::snprintf(state.monsters[n].nickname, sizeof(state.monsters[n].nickname), "%s", names[n]);
  state.monsters[1].sleeping = 1; state.monsters[2].hunger = 90;
  state.world.x = state.world.y = 4; state.world.inTown = 0; sealState(state);
  const State original = state;
  dateValue.year = 2028; dateValue.month = 2; dateValue.day = 29;
  UiHooks hooks{}; hooks.responsive_input = true;
  hooks.dispatch = [](Action action) { ++showcaseDispatches; return act(*g.s, action); };
  hooks.touch_feedback = []() { ++showcaseHaptics; };
  hooks.player_settings = [](UiPlayerSettings& out) { ++calendarReads; if (!dateAvailable) return false; out = dateValue; return true; };
  const auto initialReads = calendarReads;
  hw_ui_init(&state, hooks); render(); const auto selectedBefore = g.selected;
  assert(calendarReads == initialReads + 1); // Reuse the fresh initialization profile.
  const auto unchanged = [&]() { assert(!std::memcmp(&state, &original, sizeof(state))); assert(!showcaseDispatches && !showcaseHaptics && g.selected == selectedBefore); };
  for (const unsigned width : {410u, 368u}) {
    lv_display_set_resolution(display, width, width == 410 ? 502 : 448);
    lv_display_set_buffers(display, pixels.data(), nullptr, width * (width == 410 ? 502 : 448) * 4, LV_DISPLAY_RENDER_MODE_FULL);
    hw_ui_init(&state, hooks); render();
    command(Command::ShowcaseOpen, 0, 0); render();
    assert(g.panel == Panel::Showcase && !g.headerBar && !g.footerBar && !g.showcaseSlot);
    auto* coming = text_is(g.root, "Accessories: Coming soon");
    assert(coming && lv_obj_has_state(lv_obj_get_parent(coming), LV_STATE_DISABLED));
    assert(!lv_obj_has_flag(lv_obj_get_parent(coming), LV_OBJ_FLAG_CLICKABLE));
    for (unsigned n = 0; n < 3; ++n) {
      const unsigned index = original.party[n];
      assert(g.showcaseSlot == n && text_is(g.root, original.monsters[index].nickname));
      assert(hw_ui_selected_monster() == index);
      assert(!text_is(g.root, "Stable only") && !find(g.root, Command::PetTap));
      auto* portrait = portrait_in(g.root); assert(portrait && !lv_obj_has_flag(portrait, LV_OBJ_FLAG_CLICKABLE));
      assert(lv_image_get_scale_x(portrait) == 260 * 256 / 96 && lv_image_get_scale_x(portrait) == lv_image_get_scale_y(portrait));
      const auto* expected = art::monster_mood(kSpecies[original.monsters[index].species].id, original.monsters[index].stage, companion_mood(index));
      assert(lv_image_get_src(portrait) == expected);
      lv_obj_update_layout(g.root);
      assert(expected->header.cf == LV_COLOR_FORMAT_RGB565A8);
      const auto* alpha = expected->data + expected->header.stride * expected->header.h;
      const double scale = double(lv_image_get_scale_y(portrait)) / 256;
      lv_point_t pivot{}; lv_image_get_pivot(portrait, &pivot);
      for (unsigned y = 0; y < expected->header.h; ++y) for (unsigned x = 0; x < expected->header.w; ++x) if (alpha[y * expected->header.w + x] >= 128) {
        const auto top = lv_obj_get_y(portrait) + pivot.y + (int(y) - pivot.y) * scale;
        const auto bottom = lv_obj_get_y(portrait) + pivot.y + (int(y + 1) - pivot.y) * scale;
        assert(top >= 96 && bottom < 358);
      }
      if (!n) snapshot(display, pixels, "showcase", width);
      tap(portrait); assert(!g.inputPending && g.panel == Panel::Showcase);
      swipe(true); assert(g.inputPending && g.pendingInput.command == Command::ShowcaseNext);
      const auto accepted = g.performance.accepted; hw_ui_process_input(); render();
      assert(g.performance.accepted == accepted + 1 && g.showcaseSlot == (n + 1) % 3); unchanged();
    }
    swipe(false); hw_ui_process_input(); render(); assert(g.showcaseSlot == 2 && text_is(g.root, "Pebble"));
    assert(hw_ui_side_button(false)); hw_ui_process_input(); render(); assert(g.panel == Panel::None); unchanged();
    command(Command::WatchFaceOpen, 0, 0); render();
    assert(g.panel == Panel::WatchFace && !g.headerBar && !g.footerBar);
    assert(text_is(g.root, "A") && text_is(g.root, "B"));
    assert(g.watchTimeLabel && g.watchDateLabel && text_is(g.root, "February 29, 2028") && text_is(g.root, "12:00 PM"));
    snapshot(display, pixels, "watch-face", width);
    auto* time = g.watchTimeLabel; auto* date = g.watchDateLabel; const auto renders = g.performance.renders;
    refresh_watch_face(); assert(g.watchTimeLabel == time && g.watchDateLabel == date && g.performance.renders == renders);
    dateAvailable = false; ++state.wallMinute; refresh_watch_face(); assert(!std::strcmp(lv_label_get_text(date), "Date unavailable"));
    dateAvailable = true; dateValue.year = 2100; ++state.wallMinute; refresh_watch_face(); assert(!std::strcmp(lv_label_get_text(date), "Date unavailable"));
    dateValue.year = 2000; ++state.wallMinute; refresh_watch_face(); assert(!std::strcmp(lv_label_get_text(date), "February 29, 2000"));
    dateValue.year = 2028; state = original; assert(hw_ui_side_button(false)); hw_ui_process_input(); render(); assert(g.panel == Panel::None); unchanged();
  }
  // Public command admission matches the disabled footer, including direct or
  // stale requests. Modal/critical game work always takes priority.
  const auto rejected = [&]() {
    const auto panel = g.panel;
    const auto slot = g.showcaseSlot;
    assert(!showcase_available());
    assert(showcase_command(Command::ShowcaseOpen, 0, 0));
    assert(showcase_command(Command::WatchFaceOpen, 0, 0));
    assert(g.panel == panel && g.showcaseSlot == slot);
  };
  for (const auto panel : {Panel::Dialogue, Panel::Pair, Panel::Rename, Panel::Updates, Panel::Event, Panel::Nearby}) {
    g.panel = panel; rejected();
  }
  g.panel = Panel::None;
  g.setupActive = true; rejected(); g.setupActive = false;
  g.growthUntil = lv_tick_get() + 500; rejected(); g.growthUntil = 0;
  g.levels.count = 1; rejected(); g.levels.count = 0;
  g.noticeOpen = true; rejected(); g.noticeOpen = false;
  g.listening = true; rejected(); g.listening = false;
  g.resetConfirm = true; rejected(); g.resetConfirm = false;
  g.restConfirm = true; rejected(); g.restConfirm = false;
  g.ioBusy = true; rejected(); g.ioBusy = false;
  g.inputPending = true; rejected(); g.inputPending = false;
  g.displayAwake = false; rejected(); g.displayAwake = true;
  state.settings.setupComplete = 0; rejected(); state = original;
  state.pendingRecruitId = state.monsters[0].id; rejected(); state = original;
  state.event = {EncounterType::Clue, 77, 1}; rejected(); state = original;
  state.battle.phase = BattlePhase::Waiting; rejected(); state = original;
  sealState(state); hw_ui_init(&state, hooks); render();
  command(Command::ShowcaseOpen, 0, 0); render(); assert(g.panel == Panel::Showcase);
  state.event = {EncounterType::Clue, 77, 1}; state.interactUntilSecond = state.elapsedSecond + 15; sealState(state);
  const State eventArrival = state; hw_ui_tick();
  assert(g.panel != Panel::Showcase && g.panel != Panel::WatchFace && !std::memcmp(&state, &eventArrival, sizeof(state)));
  state = original; hw_ui_init(&state, hooks); render();
  command(Command::WatchFaceOpen, 0, 0); render(); assert(g.panel == Panel::WatchFace);
  state.battle.phase = BattlePhase::Waiting; state.battle.id = 78; state.battle.enemySpecies = 0;
  state.battle.enemyHp = 10; state.battle.autoAtSecond = state.elapsedSecond + 15; sealState(state);
  const State battleArrival = state; hw_ui_tick();
  assert(g.panel != Panel::Showcase && g.panel != Panel::WatchFace && !std::memcmp(&state, &battleArrival, sizeof(state)));
  state = original; hw_ui_init(&state, hooks); render(); unchanged();
  assert(g.footerTimeLabel && g.footerDateLabel);
  assert(!std::strcmp(lv_label_get_text(g.footerTimeLabel), "12:00 PM") && !std::strcmp(lv_label_get_text(g.footerDateLabel), "2 / 29"));
  state.wallMinute = 13 * 60 + 7; sealState(state); const auto clockChange = state;
  auto* footer = g.footerTimeLabel; const auto renders = g.performance.renders; refresh_watch_face();
  assert(g.footerTimeLabel == footer && g.performance.renders == renders && !std::strcmp(lv_label_get_text(footer), "1:07 PM"));
  assert(!std::memcmp(&state, &clockChange, sizeof(state)) && !showcaseDispatches && !showcaseHaptics);
  // Ten thousand real UI ticks and 100 forced object recreations in the same
  // game minute must reuse the cached calendar, with no RTC provider calls.
  const auto cachedReads = calendarReads;
  for (unsigned tick = 0; tick < 10000; ++tick) {
    lv_tick_inc(1); hw_ui_tick();
    if (tick % 100 == 0) render();
  }
  assert(calendarReads == cachedReads && !std::strcmp(lv_label_get_text(g.footerDateLabel), "2 / 29"));
  assert(!std::memcmp(&state, &clockChange, sizeof(state)));
  ++state.wallMinute; refresh_watch_face(); assert(calendarReads == cachedReads + 1);
  state.wallMinute += 1440; dateValue.month = 3; dateValue.day = 1;
  refresh_watch_face(); assert(calendarReads == cachedReads + 2 && !std::strcmp(lv_label_get_text(g.footerDateLabel), "3 / 1"));
  dateValue.month = 2; dateValue.day = 29; dateValue.year = 2100; ++state.wallMinute;
  refresh_watch_face(); const auto invalidReads = calendarReads;
  for (unsigned tick = 0; tick < 10000; ++tick) refresh_watch_face();
  assert(calendarReads == invalidReads && !g.clockCalendarValid);
  lv_tick_inc(999); refresh_watch_face(); assert(calendarReads == invalidReads);
  lv_tick_inc(1); refresh_watch_face(); assert(calendarReads == invalidReads + 1 && !g.clockCalendarValid);
  dateValue.year = 2000; lv_tick_inc(1000); refresh_watch_face();
  assert(calendarReads == invalidReads + 2 && g.clockCalendarValid && !std::strcmp(lv_label_get_text(g.footerDateLabel), "2 / 29"));
  // A new minute during an active finger contact defers I2C until release.
  px = 10; py = 100; down = true; lv_tick_inc(20); lv_timer_handler(); assert(ui_pointer_held());
  ++state.wallMinute; const auto heldReads = calendarReads; refresh_watch_face(); assert(calendarReads == heldReads);
  down = false; lv_tick_inc(20); lv_timer_handler(); assert(!ui_pointer_held());
  refresh_watch_face(); assert(calendarReads == heldReads + 1);
  assert(!showcaseDispatches && !showcaseHaptics);
  puts("PASS actual team-only showcase, 260px moods with reserved arrow footer, selected query/swipes/B, disabled accessories, both resolutions, priority interruptions, calendar cache: 10000 ticks + 100 redraws without RTC calls, full-minute refresh, 1s invalid-date retry, held-touch deferral, leap dates and zero featured/party/care/save/haptic mutations");
}
