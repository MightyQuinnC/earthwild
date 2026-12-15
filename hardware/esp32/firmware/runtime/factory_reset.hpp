#pragma once
namespace hw {
// Called only after the player confirms the destructive UI warning.
bool requestFactoryReset();
// Run before opening any game/archive/network stores. Resume after power loss.
bool resumeFactoryReset();
}
