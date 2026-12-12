#pragma once
#include "platform_clock.hpp"
#include "hearthwild_ui.hpp"
namespace hw {
bool fillPlayerSettings(const hearthwild::State&,const PlatformProfile&,
  std::int64_t rawSecond,hearthwild::UiPlayerSettings&);
bool previewPlayerSettings(const PlatformProfile&,std::int64_t rawSecond,
  hearthwild::UiPlayerSettings&);
// Pure candidate-only transform. No clocks/storage/network are changed here.
hearthwild::Result applyPlayerSettings(hearthwild::State&,PlatformProfile&,
  const hearthwild::UiPlayerSettings&,bool finishSetup,std::int64_t rawSecond,
  std::uint64_t actualElapsedSecond);
}
