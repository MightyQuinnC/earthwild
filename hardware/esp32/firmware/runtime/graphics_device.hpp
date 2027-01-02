#pragma once
#include "graphics_store.hpp"
namespace hw::graphics {
bool mount();
bool mounted();
// Render-ready is independent of full-pack completeness. Missing optional art
// uses the UI fallback and can be repaired later without blocking the game.
bool ready();
void enableOffline();
bool complete();
bool needsRepair();
unsigned missingCount();
unsigned contentRevision();
// Worker-only: recheck failed SD files without enabling Wi-Fi or blocking UI.
unsigned recheckMissing(bool(*continueWork)()=nullptr);
bool isKnownMissing(std::uint16_t id);
bool verifyCurrent(void(*progress)(unsigned,unsigned)=nullptr);
void cancelVerification();
bool faulted();
bool read(std::uint16_t id,unsigned char* output,unsigned size);
// A validated candidate index may be preloaded without changing the current
// firmware's own index, ready flag, cache or saved game.
bool install(const std::vector<Entry>&,Fetch&,void(*progress)(unsigned,unsigned));
bool installCurrent(Fetch&,void(*progress)(unsigned,unsigned),bool(*continueWork)()=nullptr);
const char* requiredIndexSha();
const char* lastError();
}
