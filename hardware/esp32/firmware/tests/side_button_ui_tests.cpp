#define main prior_touch_scenarios
#include "touch_controls_ui_tests.cpp"
#undef main
unsigned sideDispatched = 0, sideHaptics = 0;

// Exercise the production physical-key entry point and queued LVGL commands.
// All state is synthetic; these navigation checks must never dispatch a save.
int main() {
  assert(!hw_ui_side_button(true));
  assert(!hw_ui_side_button(false));
  lv_init();
  auto* display = lv_display_create(410, 502);
  std::vector<unsigned char> pixels(410 * 502 * 4);
  lv_display_set_color_format(display, LV_COLOR_FORMAT_ARGB8888);
  lv_display_set_buffers(display, pixels.data(), nullptr, pixels.size(), LV_DISPLAY_RENDER_MODE_FULL);
  lv_display_set_flush_cb(display, [](lv_display_t* d, const lv_area_t*, unsigned char*) {
    lv_display_flush_ready(d);
  });
  auto state = createGame(17, 720);
  state.settings.setupComplete = 1;
  state.monsters[0].growthShownStage = state.monsters[0].stage;
  state.world.x = 4;
  state.world.y = 4;
  state.world.inTown = 0;
  sealState(state);
  const auto original = state;
  UiHooks hooks{};
  hooks.responsive_input = true;
  hooks.dispatch = [](Action action) {
    ++sideDispatched;
    return act(*g.s, action);
  };
  hooks.touch_feedback = []() { ++sideHaptics; };
  hw_ui_init(&state, hooks);
  render();
  assert(g.panel == Panel::None && g.displayAwake);
  const auto unchanged = [&]() {
    assert(!std::memcmp(&state, &original, sizeof(state)));
    assert(!sideDispatched && !sideHaptics);
  };
  const auto process = [&]() { hw_ui_process_input(); render(); unchanged(); };

  hw_ui_notice("A long conversation",
    "The northern trail follows the hills beyond the old bridge. Bring a friend, "
    "take a look at the signs and enjoy the view along the way. Some paths are "
    "easier with a monster companion who knows the terrain. The next morning "
    "there will still be time to visit the stable and decide where to travel. "
    "A good adventure leaves room for a surprise and a story to tell at home. "
    "The southern shore has a different view, and the mountains have another. "
    "You can always return here when you want a quiet place to make your plans.");
  render();
  assert(g.panel == Panel::Dialogue && g.noticeMore && g.noticeStart == 0);
  const auto next = g.noticeNext;
  assert(next > 0 && hw_ui_side_button(true));
  assert(g.inputPending && g.pendingInput.command == Command::Interact && g.noticeStart == 0);
  // A second physical event cannot replace the accepted command with Back.
  assert(!hw_ui_side_button(false) && g.pendingInput.command == Command::Interact);
  process();
  assert(g.panel == Panel::Dialogue && g.noticeStart == next);
  unsigned pages = 1;
  while (g.noticeMore) {
    const auto start = g.noticeStart;
    assert(hw_ui_side_button(true));
    process();
    assert(g.panel == Panel::Dialogue && g.noticeStart > start && ++pages < 20);
  }
  // A on the last page remains harmless; B owns closing the conversation.
  assert(hw_ui_side_button(true)); process();
  assert(g.panel == Panel::Dialogue);
  assert(hw_ui_side_button(false)); process();
  assert(g.panel == Panel::None);

  open(Panel::Bag); render();
  assert(hw_ui_side_button(false));
  assert(!hw_ui_side_button(false));
  process();
  assert(g.panel == Panel::None);

  // Storage yields, a dark display and stale render generations reject keys.
  open(Panel::Bag); render();
  assert(hw_ui_begin_io());
  assert(!hw_ui_side_button(true) && !hw_ui_side_button(false) && !g.inputPending);
  hw_ui_process_input();
  assert(g.panel == Panel::Bag);
  hw_ui_end_io();
  assert(hw_ui_side_button(false));
  hw_ui_set_display_awake(false);
  assert(!g.inputPending && !hw_ui_side_button(true) && !hw_ui_side_button(false));
  hw_ui_process_input();
  assert(g.panel == Panel::Bag);
  hw_ui_set_display_awake(true);
  assert(g.panel == Panel::Bag);
  const auto stale = g.performance.stale;
  assert(hw_ui_side_button(false));
  render();
  hw_ui_process_input();
  assert(g.panel == Panel::Bag && g.performance.stale == stale + 1);
  assert(hw_ui_side_button(false)); process();
  assert(g.panel == Panel::None);

  for (unsigned n = 0; n < 100; ++n) {
    open(Panel::Bag); render();
    assert(hw_ui_side_button(false));
    assert(!hw_ui_side_button(true));
    process();
    assert(g.panel == Panel::None);
  }
  unchanged();
  std::printf("PASS physical A advances %u dialogue pages, B closes dialogue/bag, "
              "duplicate/IO/asleep/stale guards, 100 repeated transitions, no haptics or save mutations\n", pages);
}
