#pragma once
#include <cstdint>
namespace hw {
constexpr bool updateOffered(std::uint32_t currentBuild,bool currentSd,std::uint32_t nextBuild,bool nextSd){return nextBuild>currentBuild||(nextBuild==currentBuild&&nextSd!=currentSd);}
constexpr bool updateTrack(bool automatic,bool currentSd,bool selectedSd){return automatic?currentSd:selectedSd;}
}
