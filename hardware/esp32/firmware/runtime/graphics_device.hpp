#pragma once
#include "graphics_store.hpp"
namespace hw::graphics {
bool mount();
bool mounted();
bool ready();
bool verifyCurrent(void(*progress)(unsigned,unsigned)=nullptr);
bool faulted();
bool read(std::uint16_t id,unsigned char* output,unsigned size);
// A validated candidate index may be preloaded without changing the current
// firmware's own index, ready flag, cache or saved game.
bool install(const std::vector<Entry>&,Fetch&,void(*progress)(unsigned,unsigned));
bool installCurrent(Fetch&,void(*progress)(unsigned,unsigned));
const char* requiredIndexSha();
const char* lastError();
}
