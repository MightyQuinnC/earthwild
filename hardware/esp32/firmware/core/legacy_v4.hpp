#pragma once
#include "hearthwild.hpp"
// Frozen 0.1.106 State4; authenticate before field-wise migration.
namespace hearthwild { namespace legacy_v4 {
struct State {
  std::uint32_t magic;
  std::uint16_t version, bytes;
  std::uint32_t rng, nextBattleId;
  std::uint64_t wallMinute, elapsedSecond, totalSteps;
  std::uint64_t interactUntilSecond;
  std::uint32_t completedEncounters, wildVictories;
  std::uint16_t encounterTickets;
  Settings settings;
  World world;
  Inventory inventory;
  Monster monsters[kMaxMonsters];
  Lineage lineage[kMaxLineage];
  Affection affection[kMaxAffection];
  std::uint16_t lineageCount, affectionCount;
  EntityId nextMonsterId;
  std::uint8_t monsterCount, party[kPartySize], partyCount;
  std::uint8_t catalog[21], breederUnlocked, sleepy;
  std::uint8_t featuredSlot;
  std::uint32_t companionRulesTag; // Former State3 padding; offsets stay unchanged.
  Battle battle;
  WorldEvent event;
  TownQuest quests[3];
  std::uint16_t knownRecipeHints;
  std::uint16_t encounterPacing; // Former padding before reports; B-tag + remaining steps.
  Report reports[5]; std::uint8_t reportCount;
  EntityId pendingRecruitId;
  std::uint64_t savedWallSecond;
  GameUuid gameUuid;
  ArchiveRef archiveHead;
  std::uint64_t ownedSpecies[21];
  std::uint32_t crc;
};
static_assert(sizeof(State)==13864&&offsetof(State,crc)==13856,"Frozen State4 ABI");
}}
