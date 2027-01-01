// Read-only team portraits and a quiet watch face. Navigation changes only
// Context; no party order, featured companion, care meter or save is touched.
const lv_font_t* showcase_clock_font() {
#if LV_FONT_MONTSERRAT_48
  return &lv_font_montserrat_48;
#elif LV_FONT_MONTSERRAT_32
  return &lv_font_montserrat_32;
#else
  return &lv_font_montserrat_24;
#endif
}

void showcase_label_text(lv_obj_t* object, const char* text) {
  if (object && std::strcmp(lv_label_get_text(object), text)) {
    lv_label_set_text(object, text);
  }
}

bool showcase_valid_calendar(const UiPlayerSettings& local) {
  static const unsigned days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = local.year % 4 == 0 && (local.year % 100 != 0 || local.year % 400 == 0);
  const unsigned maximum = local.month >= 1 && local.month <= 12
    ? days[local.month - 1] + unsigned(local.month == 2 && leap) : 0;
  return local.year >= 1970 && local.year <= 9999 && local.day >= 1 && local.day <= maximum;
}

void refresh_watch_face() {
  if (!g.s || (!g.watchTimeLabel && !g.watchDateLabel &&
               !g.footerTimeLabel && !g.footerDateLabel)) {
    return;
  }
  const unsigned minute = g.s->wallMinute % 1440;
  const unsigned hour = minute / 60;
  char time[24], date[56] = "Date unavailable", compactDate[16] = "-- / --";
  std::snprintf(time, sizeof(time), "%u:%02u %s", hour % 12 ? hour % 12 : 12,
                minute % 60, hour < 12 ? "AM" : "PM");
  // The native profile provider reads the RTC over I2C. Cache its calendar
  // across object recreation and never put those reads on every GUI tick.
  const auto now = lv_tick_get();
  if (g.clockCalendarMinute == ~0ull && !g.clockCalendarAttempted &&
      g.profileLoaded && showcase_valid_calendar(g.playerProfile)) {
    // Initialization has just fetched this same current profile for the
    // avatar/settings. Reuse it rather than reading the RTC twice at boot.
    g.clockCalendar = g.playerProfile;
    g.clockCalendarValid = g.clockCalendarAttempted = true;
    g.clockCalendarMinute = g.s->wallMinute;
    g.clockCalendarAttemptAt = now;
  }
  if (g.clockCalendarMinute != g.s->wallMinute) {
    g.clockCalendarMinute = g.s->wallMinute;
    g.clockCalendarAttempted = false;
  }
  const bool retry = !g.clockCalendarAttempted ||
    (!g.clockCalendarValid && std::uint32_t(now - g.clockCalendarAttemptAt) >= 1000);
  if (retry && !ui_pointer_held()) {
    g.clockCalendarAttempted = true;
    g.clockCalendarAttemptAt = now;
    UiPlayerSettings local{};
    g.clockCalendarValid = g.hooks.player_settings && g.hooks.player_settings(local) &&
      showcase_valid_calendar(local);
    if (g.clockCalendarValid) {
      g.clockCalendar = local;
    }
  }
  if (g.clockCalendarValid) {
    const auto& local = g.clockCalendar;
    static const char* const months[] = {"January", "February", "March", "April", "May", "June",
      "July", "August", "September", "October", "November", "December"};
    std::snprintf(date, sizeof(date), "%s %u, %u", months[local.month - 1],
                  unsigned(local.day), unsigned(local.year));
    std::snprintf(compactDate, sizeof(compactDate), "%u / %u", unsigned(local.month), unsigned(local.day));
  }
  showcase_label_text(g.watchTimeLabel, time);
  showcase_label_text(g.watchDateLabel, date);
  showcase_label_text(g.footerTimeLabel, time);
  showcase_label_text(g.footerDateLabel, compactDate);
}

void draw_watch_face() {
  auto* face = box(g.root, 0, 0, W, H, Ink);
  auto* title = label(face, "EARTHWILD", 44, 113, W - 88, Mint);
  lv_obj_set_style_text_font(title, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
  g.watchTimeLabel = label(face, "", 28, 177, W - 56, Cream);
  lv_obj_set_style_text_font(g.watchTimeLabel, showcase_clock_font(), 0);
  lv_obj_set_style_text_align(g.watchTimeLabel, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(g.watchTimeLabel, LV_LABEL_LONG_CLIP);
#if !LV_FONT_MONTSERRAT_48 && !LV_FONT_MONTSERRAT_32
  // The compact host/watch font set retains a large, readable clock without
  // bundling another font atlas. Its transformed bounds stay inside 24..344.
  lv_obj_set_x(g.watchTimeLabel, 104);
  lv_obj_set_width(g.watchTimeLabel, 160);
  lv_obj_set_style_transform_pivot_x(g.watchTimeLabel, 80, 0);
  lv_obj_set_style_transform_pivot_y(g.watchTimeLabel, 14, 0);
  lv_obj_set_style_transform_scale(g.watchTimeLabel, 512, 0);
#endif
  g.watchDateLabel = label(face, "", 24, 239, W - 48, Mint);
  lv_obj_set_style_text_font(g.watchDateLabel, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_align(g.watchDateLabel, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(g.watchDateLabel, LV_LABEL_LONG_CLIP);
  box(face, 116, 286, 136, 2, 0x456461);
  refresh_watch_face();
}

unsigned showcase_count() {
  return g.s ? std::min<unsigned>(g.s->partyCount, kPartySize) : 0;
}

bool showcase_state_ready() {
  return g.s && g.root && g.displayAwake && g.titleDismissed &&
    g.s->settings.setupComplete && !g.setupActive && !opening_active() &&
    !g.growthUntil && !g.levels.count && !g.s->pendingRecruitId &&
    !g.noticeOpen && !g.listening && !g.resetConfirm && !g.restConfirm &&
    !g.ioBusy && !g.inputPending && !any_battle() &&
    g.s->event.type == EncounterType::None;
}

bool showcase_available() {
  return showcase_state_ready() &&
    (g.panel == Panel::None || g.panel == Panel::Map || g.panel == Panel::Monster ||
     g.panel == Panel::Bag || g.panel == Panel::BagItems || g.panel == Panel::Settings ||
     g.panel == Panel::Care || g.panel == Panel::Roster);
}

void showcase_gesture(lv_event_t* event) {
  if (lv_event_get_code(event) != LV_EVENT_GESTURE || !g.s || !g.displayAwake ||
      g.ioBusy || g.panel != Panel::Showcase || showcase_count() < 2) {
    return;
  }
  auto* input = lv_event_get_indev(event);
  if (!input) {
    return;
  }
  const auto direction = lv_indev_get_gesture_dir(input);
  if ((direction != LV_DIR_LEFT && direction != LV_DIR_RIGHT) || !claim_gesture(input)) {
    return;
  }
  lv_event_stop_bubbling(event);
  input_command(Command::ShowcaseNext, direction == LV_DIR_LEFT ? 1 : -1);
}

void draw_showcase() {
  auto* canvas = box(g.root, 0, 0, W, H, Ink);
  lv_obj_add_flag(canvas, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(canvas, LV_OBJ_FLAG_GESTURE_BUBBLE);
  lv_obj_add_event_cb(canvas, showcase_gesture, LV_EVENT_GESTURE, nullptr);
  const unsigned count = showcase_count();
  if (count) {
    g.showcaseSlot %= count;
  }
  char page[40];
  if (count) {
    std::snprintf(page, sizeof(page), "YOUR TEAM   %u / %u", g.showcaseSlot + 1, count);
  } else {
    std::snprintf(page, sizeof(page), "YOUR TEAM");
  }
  auto* heading = label(canvas, page, 64, 18, W - 128, Mint);
  lv_obj_set_style_text_font(heading, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_align(heading, LV_TEXT_ALIGN_CENTER, 0);
  auto* accessories = box(canvas, 56, 358, W - 112, 18, 0x293e42, 4);
  lv_obj_add_state(accessories, LV_STATE_DISABLED);
  auto* coming = label(accessories, "Accessories: Coming soon", 4, 1, W - 120, 0x899b98);
  lv_obj_set_style_text_font(coming, &lv_font_montserrat_14, 0);
  lv_obj_set_style_text_align(coming, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(coming, LV_LABEL_LONG_CLIP);
  if (!count) {
    auto* empty = label(canvas, "Your companions will appear here.", 36, 188, W - 72, Cream);
    lv_obj_set_style_text_font(empty, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_align(empty, LV_TEXT_ALIGN_CENTER, 0);
    return;
  }
  const unsigned index = g.s->party[g.showcaseSlot];
  if (index >= g.s->monsterCount) {
    auto* unavailable = label(canvas, "Companion unavailable", 36, 188, W - 72, Cream);
    lv_obj_set_style_text_font(unavailable, &lv_font_montserrat_18, 0);
    lv_obj_set_style_text_align(unavailable, LV_TEXT_ALIGN_CENTER, 0);
    return;
  }
  const auto& monster = g.s->monsters[index];
  const char* species = monster.species < kSpeciesCount ? kSpecies[monster.species].name : "Companion";
  auto* name = label(canvas, monster.nickname[0] ? monster.nickname : species, 32, 43, W - 64, Cream);
  lv_obj_set_style_text_font(name, &lv_font_montserrat_24, 0);
  lv_obj_set_style_text_align(name, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
  char detail[80];
  std::snprintf(detail, sizeof(detail), "%s  -  %s", species,
                monster.sex == unsigned(Sex::Male) ? "Male" : "Female");
  auto* subtitle = label(canvas, detail, 24, 74, W - 48, Mint);
  lv_obj_set_style_text_font(subtitle, &lv_font_montserrat_18, 0);
  lv_obj_set_style_text_align(subtitle, LV_TEXT_ALIGN_CENTER, 0);
  lv_label_set_long_mode(subtitle, LV_LABEL_LONG_DOT);
  auto* portrait = companion_picture(canvas, index, 54, 98, 260);
  lv_obj_remove_flag(portrait, LV_OBJ_FLAG_CLICKABLE);
  // This deliberately has no PetTap binding. The disabled style placeholder
  // has no command binding either: it cannot accidentally equip or edit.
}

bool showcase_command(Command command, int direction, int) {
  if (command == Command::ShowcaseOpen) {
    if (!showcase_available() || !showcase_count()) {
      return true;
    }
    g.showcaseSlot = 0;
    open(Panel::Showcase);
    return true;
  }
  if (command == Command::WatchFaceOpen) {
    if (!showcase_available()) {
      return true;
    }
    open(Panel::WatchFace);
    return true;
  }
  if (command != Command::ShowcaseNext) {
    return false;
  }
  const unsigned count = showcase_count();
  if (g.panel == Panel::Showcase && count > 1 && showcase_state_ready()) {
    g.showcaseSlot = (g.showcaseSlot % count + (direction < 0 ? count - 1 : 1)) % count;
    g.dirty = true;
  }
  return true;
}
