#pragma once
#include "hearthwild.hpp"
namespace hw {
// Called only with the display asleep. One earned, non-destructive action per
// call; never purchases supplies or takes over a manually claimed battle.
hearthwild::Result continue_away_trail(hearthwild::State&, const hearthwild::FamilyArchive* archive=nullptr);
}
