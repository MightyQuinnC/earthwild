#pragma once
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include "family_archive.hpp"

// Portable rules only: no display, radios, filesystem, wall clock, or sensor APIs.
namespace hearthwild {
constexpr std::uint16_t kSaveVersion = 6;
constexpr std::uint8_t kMaxMonsters = 64, kPartySize = 3, kSpeciesCount = 60, kCatalogCapacity = 64, kSilverdrop = 21;
constexpr std::uint8_t kSpellCount = 31, kNaturalSpellLimit = 3, kInheritedSpellLimit = 3, kMaxActiveSpells = 6;
// Six storage entries remain for old saves; gameplay equips at most three.
constexpr std::uint8_t kEquippedSpellLimit=3;
constexpr std::uint16_t kMaxLineage = 64, kMaxAffection = 96;
constexpr std::uint8_t kNoIndex = 255;
constexpr unsigned kNestingFoodCost = 2;
constexpr std::uint16_t kStatCap = 100;
constexpr unsigned kDailyAffectionGain=10;
constexpr std::uint8_t kMaxLevel = 100;
using SpellMask = std::uint32_t;
constexpr unsigned kFertilityBasePermille = 200, kFertilityAffectionPermille = 750;
enum class Family : std::uint8_t { Grove, Ember, Gear, Odd };
enum class Sex : std::uint8_t { Female, Male };
enum class Direction : std::uint8_t { North, East, South, West };
enum class Spell : std::uint8_t { Pounce, Spark, Mend, Shell, Gust, Drowse,
  Rend, Blaze, Heal, Ward, Gale, Slumber, Ravage, Inferno, Renew, Sanctuary,
  Tempest, Dreamfall, VerdantGrace, CinderCrown, ClockworkAegis, Moonlullaby, Hearthwish, CrystalFlare, PearlWard, AstralRequiem, VenomMist, Frostnip, Rally, Wardbreak, Siphon };
enum class SpellEffect : std::uint8_t { Damage, Heal, Shield, Sleep, PartyHeal, Poison, Chill, Rally, Drain };
struct SpellDefinition {
  const char* name; SpellEffect effect;
  std::uint8_t power, mpCost, minLearnLevel, maxLearnLevel, duration, stars;
  bool signature;
};
const SpellDefinition& spellDefinition(std::uint8_t spell);
enum class Passive : std::uint8_t { Stout, Fleet, Kindle, Kindheart, Ironhide, Fierce, DeepWell, Focus, Pickpocket };
constexpr unsigned kPassiveCount=9;
enum class ShopItem : std::uint8_t { Food, Meat, FineTreat, StarTreat, Medicine, Ether, Gift, Revival, Wing, Count };
struct ShopOffer { const char* name; std::uint16_t price; bool available; };
struct ArenaDefinition { const char* name; std::uint8_t level, xp, opponents[3]; std::uint16_t entryFee; const char* prize; };
extern const ArenaDefinition kTownArenas[3];
unsigned arenaClearedMask(const struct State&);
bool arenaCupUnlocked(const struct State&,unsigned cup);
// Species ownership remains bit 0; bits 1-3 remember collected growth stages.
bool dexStageCollected(const struct State&,std::uint8_t species,std::uint8_t stage);
enum class ActionKind : std::uint8_t {
  Feed, Play, Wash, Rest, Train, GrowthTreat, SetDirection, SetParty,
  SetHibernation, EnterTown, LeaveTown, ChallengeGuardian, VisitBreeder,
  Breed, StartEncounter, Attack, CastSpell, BattleTreat, BattleMedicine,
  BattleEther, Run, Recruit, DeclineRecruit, BuyFood, BuyTreat, BuyMedicine,
  RestoreTown, SetSleepSchedule, SetSound, SetCamp, PetTap, Zoom, ChooseCommands,
  CourtshipGift, BuyGift, Sleep, Wake, InteractEvent, Arena, AcceptQuest, ClaimQuest,
  UseMedicine, UseEther, BuyEther, LearnSpell, AcknowledgeGrowth, AckRecruit, DiscardItem, SelectFeatured, SelectReplacement, BuyRevival, UseRevival, BattleRevival, PlayFight, TalkCare, EnterHome, InnRest, BondTime, EngageEvent, LarkTravel, SkipEvent, BlessEgg, HatchEgg, DeclineSpell, SelectSpellLoadout, BuyWing, AutoBattle, ChapterTwo
};
enum class Error : std::uint8_t { None, Invalid, Busy, NeedItem, NeedHome,
  NeedTown, Locked, Capacity, NotAdult, Related, AlreadyPaired, NeedAffection,
  SameSex, Sleeping, NoParty, NoTarget, NotEnoughGold, NeedSpellChoice, NotEnoughMP, ArchiveUnavailable };
enum Event : std::uint32_t { Changed=1, Grew=2, Encounter=4, Victory=8,
  Defeat=16, Recruited=32, Born=64, Twins=128, TownLit=256,
  SleepingChanged=512, Found=1024, ChapterComplete=2048, TrailBlocked=4096, Recovered=8192 };

struct Species {
  const char* id; const char* name; const char* description;
  Family family; Spell spell; std::uint8_t tier, breedOnly;
  std::uint16_t hp, mp, attack, defense, magic, speed, willingness;
};
struct Recipe { std::uint8_t parentA, parentB, child; const char* hint; };
extern const Species kSpecies[kSpeciesCount];
constexpr std::uint8_t kRecipeCount = 15;
constexpr unsigned kEncounterSteps = 900;
extern const Recipe kRecipes[kRecipeCount];

struct Settings {
  std::uint16_t bedMinute, wakeMinute; // local minutes after midnight
  std::uint8_t soundEnabled, setupComplete;
};
struct Monster {
  EntityId id, lineageId, partnerId;
  char nickname[20];
  std::uint8_t species, sex, stage, level, growth, bond, hunger, playNeed;
  std::uint8_t cleanliness, hibernating, bred, grade;
  std::uint16_t hp, mp, xp, sleepStartHp, sleepStartMp;
  std::uint16_t sleepMinutes;
  // Low bytes: existing hunger/play minute clocks. Tagged high bytes: new
  // talking/walking satisfaction. Keeps the 128-byte Monster/archive ABI.
  std::uint16_t awakeHungerMinutes, awakePlayMinutes;
  std::uint64_t wakeLockedUntilMinute;
  std::uint32_t careDay;
  std::uint8_t mealsToday, playsToday, treatsToday, sleeping, earlySleep, arenaToday;
  std::uint8_t activeSpells[kMaxActiveSpells], activeCount, passives[2], passiveCount;
  SpellMask spellHistory, pendingSpells, naturalSpells, naturalHistory;
  std::uint8_t growthShownStage, naturalLearnLevels[kNaturalSpellLimit];
  // Low 20 bits: away minutes. A-tagged high bits: XP tenths and daily affection allowance.
  std::uint32_t masterAwayAwakeMinutes;
  std::uint16_t persistentShield;
  std::uint8_t persistentShieldTurns, conditionTag; // Former trailing padding; tagged.
};
inline unsigned equippedSpellCount(const Monster& m){return m.activeCount<kEquippedSpellLimit?m.activeCount:kEquippedSpellLimit;}

// Permanent memory uses the existing saved spellHistory; equipped slots stay separate.
unsigned spellRequiredLevel(const Monster&,unsigned spell);
bool spellUnlocked(const Monster&,unsigned spell);
void ensureMonsterPassives(Monster&);
void naturalPassivePlan(unsigned species,std::uint8_t out[2]);
const char* speciesCombatRole(unsigned species);
struct CareMeters {unsigned hunger,play,talking,walking,bath,affection;};
CareMeters careMeters(const Monster&);
void restoreCare(Monster&);
// Warm resident cache only; the archive keeps every ancestor permanently.
struct Lineage { EntityId id, parentA, parentB; std::uint64_t generation; };
struct Affection {
  EntityId a, b; std::uint8_t value, reserved;
  std::uint32_t separatedAwakeMinutes;
};
struct Inventory {
  std::uint16_t food, treats[3], medicine, ether, wood, stone, dust, feathers, gifts;
  std::uint16_t revivals; // Former inventory padding; gated by companionRulesTag.
  std::uint32_t gold;
};
struct World {
  std::uint8_t x, y, direction, inTown, camp;
  std::uint8_t guardianState; // Former World padding: A-tag, three recruitment bits, current-rematch bit.
  std::uint16_t stepRemainder;
  std::uint8_t revealed[81], visited[81];
  std::uint8_t townDiscovered[3], guardianDefeated[3], townRestored[3];
  std::uint8_t tileTaps[81], tileFinds[81];
};
// Persistent Chapter Two data; inactive world snapshots never replace Chapter One progress.
struct ChapterProgress {
  World worlds[3];
  std::uint8_t branch,region,everBred,linkOwned,repairAccepted,repairStage,partsFound,magicStable;
  std::uint8_t areaCleared[2],storySteps[2][5],residentWorld[kMaxMonsters];
  std::uint8_t initializedWorlds,bossDefeated,bossRecruited,stableInstalled;
  std::uint8_t surveyFound[2],choices[2];
  std::uint16_t recipeHints;
  std::uint32_t areaWalk[2][5];
};
enum class BattlePhase : std::uint8_t { None, Waiting, Manual, Won, Lost, Fled, EnemyFled };
struct Battle {
  std::uint32_t id;
  std::uint16_t enemyShield;
  std::uint8_t enemySkillFlags,enemySkillTag; // Former pre-clock padding; A6-tagged.
  std::uint64_t autoAtSecond;
  BattlePhase phase;
  std::uint8_t guardian, guardianIndex, enemySpecies, enemyLevel, arena;
  std::uint8_t round, treatsUsed, treatTiers[3], recruitEligible, recruitmentTried;
  std::uint8_t enemyDrowsy, autoControlled, reserved[2];
  std::uint16_t enemyHp, enemyMaxHp, enemyMp;
  std::uint16_t treatBonus, shields[3];
  std::uint8_t shieldRounds[3], enemyControlImmune;
  std::uint8_t commandMask, commands[3], commandArgs[3];
  std::uint8_t benchSpecies[2], benchLevels[2], benchCount; // Former Battle padding.
};
// Guardians/arena keep their adult presentation; wild stages follow levels.
std::uint8_t battleEnemyStage(const Battle& battle);
unsigned enemyShieldStrength(const Battle&);
bool playerDrowsy(const Battle&);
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
extern const char* const kTrailLore[kRecipeCount];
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
  std::uint8_t catalog[kCatalogCapacity], breederUnlocked, sleepy;
  std::uint8_t featuredSlot;
  std::uint32_t companionRulesTag; // Former State3 padding; offsets stay unchanged.
  std::uint32_t arenaProgress; // A120-tagged first-win bits; former pre-Battle padding.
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
  std::uint64_t ownedSpecies[kCatalogCapacity];
  ChapterProgress chapter;
  std::uint32_t crc;
};
static_assert(std::is_trivially_copyable<State>::value, "Save state must be POD");
static_assert(sizeof(Monster)==128 && sizeof(Battle)==64 && sizeof(Inventory)==28,"Preserve per-monster/archive ABI");
static_assert(sizeof(State)<16384,"Bound native save size");
constexpr std::uint32_t kSaveBankVersion=4; // New atomic journal bank retains released State5 roots.
constexpr std::uint32_t kCompanionRulesTag = 0x45574431;
unsigned featuredPartySlot(const State&);
unsigned activeBattleSlot(const State&);
bool needsReplacement(const State&);
bool battleItemUsed(const State&);
unsigned revivalCount(const State&);
constexpr unsigned kInnPrice=10,kInnRestSeconds=600;
bool innResting(const Monster&);
bool innShortRestAvailable(const State&);
bool innOvernightResting(const State&);
unsigned innSecondsRemaining(const State&);
struct Stats { std::uint16_t hp, mp, attack, defense, magic, speed; };
// Tagged grade byte extends the existing POD without moving any saved fields.
bool perfectIVs(const Monster&);
unsigned breedingDepth(const Monster&);
// Tagged nursery state uses existing condition storage; Monster/save/archive ABI stays fixed.
bool isEgg(const Monster&);
bool eggBlessingUsed(const Monster&);
bool eggBlessingAvailable(const State&,const Monster&);
unsigned magicPower(const Monster&,unsigned base);
struct Result;
Result upgradeProgression(State&);
struct Action { ActionKind kind; std::uint16_t a=0, b=0, c=0; };
struct Result {
  Error error; std::uint32_t events; EntityId monsterId;
  std::uint8_t quantity; char message[112];
  // Transient presentation feedback, never serialized into State or archives.
  std::uint8_t battleFeedback=0, battleSpell=kNoIndex, hitSpecies=kNoIndex;
  std::uint16_t damageDealt=0, damageTaken=0;
  std::uint8_t cheerSlot=kNoIndex;
  std::uint16_t battleXpBase=0, battleXpTotal=0;
  std::uint8_t battleXpMultiplier=0; // 0 unknown, 1 ordinary, 2 boosted; never persisted.
  explicit operator bool() const { return error == Error::None; }
};

struct Inheritance {
  std::uint8_t spells[kInheritedSpellLimit], spellCount, passives[1], passiveCount;
  bool confirmed = false;
  std::uint8_t giftTier=0; // Optional single pre-breeding Bond Gift; not persisted in State.
};
struct SpellPlan {
  std::uint8_t childSpecies = kNoIndex, naturalSpells[kNaturalSpellLimit]{};
  SpellMask inheritedMask = 0;
  bool needsSelection = false;
};
void naturalSpellPlan(std::uint8_t species, std::uint8_t out[kNaturalSpellLimit]);
SpellMask naturalSpellMask(std::uint8_t species);
SpellMask naturalHistoryMask(const Monster&);
std::uint8_t speciesStars(std::uint8_t species);
std::uint8_t wildEncounterWeight(std::uint8_t species);
// Actual local habitat/time weight, independent of rarity/star labels.
std::uint8_t wildEncounterWeight(const State&,std::uint8_t species);
bool speciesVisibleInCatalog(const State&, std::uint8_t species);
SpellPlan breedingSpellOptions(const Monster&, const Monster&,unsigned pureA=0,unsigned pureB=0);
SpellPlan breedingSpellOptions(const State&, std::uint8_t parentA, std::uint8_t parentB,const FamilyArchive* archive=nullptr);
unsigned bondGiftBonus(unsigned tier);
unsigned perfectBreedChance(const Monster&,const Monster&,unsigned teamBond,unsigned giftTier=0,bool link=false,unsigned peerGiftTier=0);
bool makeLinkEgg(Monster& out,const Monster& host,const Monster& guest,SpellMask inherited,std::uint64_t seed,unsigned ordinal,std::uint64_t wallMinute,unsigned giftTier=0,unsigned peerGiftTier=0,bool enhanced=false,unsigned pureA=0,unsigned pureB=0,bool crossRoute=false);
State createGame(std::uint32_t seed=742801, std::uint64_t wallMinute=480);
Result act(State&, Action, const FamilyArchive* archive=nullptr);
Result breed(State&, std::uint8_t parentA, std::uint8_t parentB,
             const Inheritance&, const FamilyArchive* archive=nullptr); // explicit bounded inheritance choices
// Caller supplies actual accepted NEW steps; no elapsed-time walking is invented.
void grantBonusExperience(Monster&, unsigned amount, Result&);
// Already earned XP: do not apply breeding growth again to a doubled share.
void grantExactBonusExperience(Monster&,unsigned,Result&);
unsigned experienceEarned(const Monster& before,const Monster& after);
Result addSteps(State&, std::uint32_t acceptedSteps, const FamilyArchive* archive=nullptr, bool pauseTravel=false, unsigned encounterPercent=100, unsigned travelMultiplier=1);
// Monotonic elapsed seconds controls the 15s encounter deadline. Local wall
// minutes control bedtime; caller handles timezone/RTC validity and persistence.
Result advanceTime(State&, std::uint64_t wallMinute, std::uint64_t elapsedSecond);
// Runtime maps successive REAL UTC minutes to local civil labels. This consumes
// exactly one actual care minute, even across a skipped/repeated DST hour.
// previousLocalMinute must equal State.wallMinute; elapsed seconds stay monotonic.
Result advanceCalendarMinute(State&, std::uint64_t previousLocalMinute,
                             std::uint64_t localMinute, std::uint64_t elapsedSecond);
// Explicit date/zone correction: zero care or rewards. Preserve current sleep
// progress, timer deadlines and used daily caps while relabeling calendar days.
Result rebaseCalendar(State&, std::uint64_t localMinute, std::uint64_t elapsedSecond);
Stats stats(const Monster&);
bool related(const State&, EntityId monsterA, EntityId monsterB, const FamilyArchive* archive=nullptr);
ArchiveStatus familyNode(const State&, EntityId, FamilyNode&, const FamilyArchive* archive=nullptr);
std::uint8_t affection(const State&, EntityId monsterA, EntityId monsterB, const FamilyArchive* archive=nullptr);
// Candidate-only mutations: caller durably appends each batch, then journals the
// candidate with its staged head before publishing it. Old State stays authoritative
// on any archive/storage failure. Cursors start at zero and advance monotonically.
ArchiveStatus initialArchiveBatch(const State&, std::uint32_t& cursor, ArchiveBatch&, bool& done);
ArchiveStatus archiveDeltaBatch(const State& before, const State& candidate, std::uint32_t& cursor, ArchiveBatch&, bool& done);
Result coldArchive(State& candidate, std::uint8_t residentIndex);
Result restoreCold(State& candidate, const PetRecord&);
const char* guardianFoodClue(unsigned town);
const char* guardianFoodClue(const State&);
bool guardianRecruited(const State&, unsigned town);
bool guardianRematch(const State&);
// Nominal victory pool before party sharing and individual level caps.
unsigned battleExperiencePool(const State&);
std::uint8_t guardianSpecies(unsigned town);
bool atHome(const State&);
int currentTown(const State&);
// Query current physical home/town shop or explicit wandering merchant stock.
// Names/prices are stable; unavailable items cannot be bought through act().
ShopOffer shopOffer(const State&, ShopItem);
unsigned shopItemStars(ShopItem);
unsigned shopOwned(const State&,ShopItem);
unsigned shopBuyLimit(const State&,ShopItem);
const char* travelerName(unsigned);
const char* travelerOffer(unsigned);
enum class TrailLand { Meadow, Forest, Mountain, Desert, Water, Town, Toxic };
TrailLand trailLand(unsigned x,unsigned y);
bool isTrailRoad(unsigned x,unsigned y);
// Species-derived travel abilities, separate from the two combat passives.
// No Monster/State bytes or inherited combat traits are repurposed.
enum class RideSkill : std::uint8_t { Surf=1, Climb=2, Dune=4, Mire=8 };
using RideSkills=std::uint8_t;
RideSkills speciesTravelSkills(unsigned species);
unsigned rideSpeedMultiplier(const Monster&);
const char* rideSkillName(RideSkill);
const char* rideSkillDescription(RideSkill);
// Zero means ordinary ground/marked road; canEnterTile also checks story gates.
RideSkills tileRideSkill(unsigned x,unsigned y);
bool canRide(const State&,unsigned residentIndex);
// Resident index, not party slot. Ordinary ground selects only an explicit
// preference; restricted terrain falls back to a suitable healthy carrier.
// All queries are read-only and return kNoIndex when no carrier is available.
std::uint8_t rideCarrierForTile(const State&,unsigned x,unsigned y,EntityId preferred=0);
bool canEnterTile(const State&, std::uint8_t x, std::uint8_t y);
bool canPitchCamp(const State&);
std::uint8_t tileHabitat(std::uint8_t x, std::uint8_t y);
struct SpeciesFieldGuide {std::uint8_t habitats,periods;};
constexpr unsigned kShoreHabitat=1u<<7;
bool isTrailShore(unsigned x,unsigned y);
SpeciesFieldGuide speciesFieldGuide(std::uint8_t species);
// At most three local wild species; caller may show silhouettes without cataloging.
std::uint8_t nearbySpecies(const State&, std::uint8_t out[3]);
std::uint16_t questProgress(const State&, std::uint8_t town);
// Repeated local dates never reopen an already claimed daily request.
bool questRepeatAvailable(const State&, std::uint8_t town);
Result renameMonster(State&, EntityId, const char* name);
void sealState(State&);
bool validateState(const State&);
// One exact committed-prefix pass; bounded PSRAM scratch, non-reentrant.
// Call after staging head and before journaling, and on accepted version3 loads.
ArchiveStatus validateFamilyState(const State&, const FamilyArchive&);
// Loading accepts authentic pre-cap records under their original stat bounds.
// Normalize after loading and before advancing the game; future saves use the
// strict capped validator above. Bad checksums/graphs are never repaired.
bool validateStateForLoad(const State&);
Result normalizeStatCaps(State&);
// Boot-only, non-reentrant raw ingress. Both APIs authenticate the exact v1/v2/v3
// CRC, spell bounds, and graph before translating. No large stack allocation.
// Import leaves destination unchanged on error; Changed means persist into the
// version-3 bank. Version-1/2 records remain untouched for firmware rollback.
bool checkpointPayloadMatches(const void*,std::size_t,const State&);
bool validateStatePayload(const void*, std::size_t);
Result importStatePayload(const void*, std::size_t, State& destination);
} // namespace hearthwild

