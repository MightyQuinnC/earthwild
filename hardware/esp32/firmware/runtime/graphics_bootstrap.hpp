#pragma once
namespace hw {
// Runs before opening any saved-game store. Only the card and explicit Wi-Fi
// settings are written. No game simulation, reset or save migration occurs here.
void graphics_bootstrap(bool networkAvailable);
// Explicit repair/help remains optional; B always returns to offline play.
void graphics_bootstrap_help(bool networkAvailable);
// Release the loading screen only after the real UI is visible (GUI lock held).
void graphics_bootstrap_finish();
}
