#pragma once
#include "hearthwild.hpp"
namespace hearthwild {
constexpr unsigned kChapterOneSpecies=22,kSkySpecies=22,kSeaSpecies=40,kSsrSpecies=58;
enum class ChapterOp : std::uint8_t { AcceptRepairs,SearchPart,InstallRepair,Travel,Return,SetUpStable,Transfer,Story,ChallengeBoss,Recover,Survey };
struct ChapterArea { const char* name; std::uint8_t x,y,questSteps; const char* npc; const char* hint; };
struct ChapterPart {const char* name;std::uint8_t x,y;const char* quest;};
const ChapterArea& chapterArea(unsigned branch,unsigned index);
const ChapterPart& chapterPart(unsigned branch,unsigned index);
// Canonical survey square plus the same component's pre-140 compatibility site.
bool chapterPartSearchLocation(unsigned branch,unsigned index,unsigned x,unsigned y);
RideSkills chapterPartRequiredSkill(unsigned branch,unsigned index);
const ChapterPart& chapterSurvey(unsigned branch,unsigned index);
unsigned chapterAreaAt(const State&,unsigned x,unsigned y); // 0..4, or kNoIndex
unsigned chapterZone(unsigned x,unsigned y); // Encounter/story district, 0..4.
bool chapterAtBase(const State&);
bool chapterResidentLocal(const State&,unsigned resident);
bool chapterEligible(const State&);
bool chapterBreedingAvailable(const State&);
bool chapterValid(const State&);
Result chapterSyncLegacy(State&,unsigned avatar,bool linkOwned,const FamilyArchive* archive=nullptr);
Result chapterAct(State&,ChapterOp,unsigned value=0,unsigned extra=0,const FamilyArchive* archive=nullptr);
TrailLand chapterLand(unsigned region,unsigned x,unsigned y);
RideSkills chapterTileSkill(unsigned region,unsigned x,unsigned y);
bool chapterCanEnter(const State&,unsigned x,unsigned y);
bool chapterRoad(unsigned x,unsigned y);
unsigned chapterNearbySpecies(const State&,std::uint8_t out[3]);
unsigned chapterEncounterLevel(const State&,unsigned rolledLevel);
void chapterWalked(State&,unsigned steps);
void chapterBattleWon(State&,Result&);
void chapterResidentRemoved(State&,unsigned index);
void chapterResidentAdded(State&,unsigned index);
void chapterResidentInserted(State&,unsigned index);
unsigned chapterBreedSpecies(unsigned a,unsigned b); // kNoIndex if no exact new recipe.
bool chapterRareSpecies(unsigned species);
const Recipe* chapterRecipe(unsigned index); // 10 exact rare recipes.
}
