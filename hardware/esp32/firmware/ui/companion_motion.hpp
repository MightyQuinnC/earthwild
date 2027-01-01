#pragma once
#include <cstdint>
namespace hearthwild {
struct IdleMotion {int angle=0,lift=0;float scale=1;bool jiggle=false;};
// Companions rest in a fixed pose until explicitly tapped.
inline IdleMotion companionIdleMotion(std::uint32_t,unsigned){return {};}
}
