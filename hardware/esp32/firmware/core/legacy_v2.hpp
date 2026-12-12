#pragma once
#include "hearthwild.hpp"
#include <cstddef>
// Frozen released Earthwild0.1.7 format2 layout, extracted from its source ZIP.
// Authenticate original bytes before translation; never change these bounds.
namespace hearthwild { namespace legacy_v2 {
constexpr std::uint16_t kSaveVersion=2;
constexpr std::uint8_t kMaxMonsters=64,kPartySize=3,kSpeciesCount=20;
constexpr std::uint16_t kMaxLineage=192,kMaxAffection=96;
using SpellMask=std::uint32_t;
struct Settings {
  std::uint16_t bedMinute, wakeMinute; // local minutes after midnight
  std::uint8_t soundEnabled, setupComplete;
};
struct Monster {
  std::uint16_t id, lineageId, partnerId;
  char nickname[20];
  std::uint8_t species, sex, stage, level, growth, bond, hunger, playNeed;
  std::uint8_t cleanliness, hibernating, bred, grade;
  std::uint16_t hp, mp, xp, sleepStartHp, sleepStartMp;
  std::uint16_t sleepMinutes, awakeHungerMinutes, awakePlayMinutes;
  std::uint64_t wakeLockedUntilMinute;
  std::uint32_t careDay;
  std::uint8_t mealsToday, playsToday, treatsToday, sleeping, earlySleep, arenaToday;
  std::uint8_t activeSpells[6], activeCount, passives[2], passiveCount;
  SpellMask spellHistory, pendingSpells, naturalSpells, naturalHistory;
  std::uint8_t growthShownStage, naturalLearnLevels[3];
  std::uint32_t masterAwayAwakeMinutes;
};
struct Lineage { std::uint16_t id, parentA, parentB; };
struct Affection {
  std::uint16_t a, b; std::uint8_t value, reserved;
  std::uint32_t separatedAwakeMinutes;
};
struct Inventory {
  std::uint16_t food, treats[3], medicine, ether, wood, stone, dust, feathers, gifts;
  std::uint32_t gold;
};
struct World {
  std::uint8_t x, y, direction, inTown, camp;
  std::uint16_t stepRemainder;
  std::uint8_t revealed[81], visited[81];
  std::uint8_t townDiscovered[3], guardianDefeated[3], townRestored[3];
  std::uint8_t tileTaps[81], tileFinds[81];
};
enum class BattlePhase : std::uint8_t { None, Waiting, Manual, Won, Lost, Fled };
struct Battle {
  std::uint32_t id;
  std::uint64_t autoAtSecond;
  BattlePhase phase;
  std::uint8_t guardian, guardianIndex, enemySpecies, enemyLevel, arena;
  std::uint8_t round, treatsUsed, treatTiers[3], recruitEligible, recruitmentTried;
  std::uint8_t enemyDrowsy, autoControlled, reserved[2];
  std::uint16_t enemyHp, enemyMaxHp, enemyMp;
  std::uint16_t treatBonus, shields[3];
  std::uint8_t shieldRounds[3], enemyControlImmune;
  std::uint8_t commandMask, commands[3], commandArgs[3];
};
struct Report { char text[80]; std::uint32_t battleId; std::uint8_t outcome; };
enum class EncounterType : std::uint8_t { None, Merchant, Cache, Clue };
struct WorldEvent { EncounterType type; std::uint32_t id; std::uint8_t detail; };
struct TownQuest {
  std::uint64_t startSteps;
  std::uint32_t startVictories, lastClaimDay;
  std::uint16_t completions;
  std::uint8_t accepted;
};
struct QuestDefinition {
  const char* name; const char* description;
  std::uint16_t target, goldReward, foodReward;
};
extern const QuestDefinition kQuests[3];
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
  std::uint16_t lineageCount, affectionCount, nextMonsterId;
  std::uint8_t monsterCount, party[kPartySize], partyCount;
  std::uint8_t catalog[kSpeciesCount], breederUnlocked, sleepy;
  Battle battle;
  WorldEvent event;
  TownQuest quests[3];
  std::uint16_t knownRecipeHints;
  Report reports[5]; std::uint8_t reportCount;
  std::uint16_t pendingRecruitId;
  std::uint64_t savedWallSecond;
  std::uint32_t crc;
};

static_assert(sizeof(Monster)==112,"Keep version2 Monster frozen");
static_assert(sizeof(State)==10568,"Keep version2 State frozen");
static_assert(offsetof(State,crc)==10560,"Keep version2 CRC coverage frozen");
} }
