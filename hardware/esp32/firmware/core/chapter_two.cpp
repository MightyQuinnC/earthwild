#include "chapter_two.hpp"
#include <algorithm>
#include <cstring>
#include <cstdio>
namespace hearthwild { namespace {
Result answer(Error e,const char* message,unsigned events=0){Result r{};r.error=e;r.events=events;std::snprintf(r.message,sizeof r.message,"%s",message);return r;}
constexpr ChapterPart parts[2][3]={
 {{"Hull brace",2,4,"A Hull Worth Flying"},{"Navigation lens",2,1,"Follow the Stars"},{"Drive coil",5,3,"Wake the Wayfarer"}},
 {{"Pressure seal",4,6,"Make Her Watertight"},{"Pump assembly",3,2,"Find Her Heartbeat"},{"Ballast valve",3,7,"Hold Her Steady"}}};
constexpr ChapterArea areas[2][5]={
 {{"Driftwake Anchorage",4,6,3,"Captain Vexa","Repair the winch, scout the beacon and restore the cargo trail with Purl."},
 {"Candlemoon",2,4,3,"Jun Vale","Help Jun and Brassica shelter the seedlings before the dust arrives."},
 {"The Glassbelt",6,4,3,"Rill","Find the stranded courier and brace the bridge with the mining crew."},
 {"Hushring Relay",4,2,3,"Archivist Oda","Restore the relay and compare its departure records with your chart."},
 {"The Crown Observatory",4,0,3,"Orrastra","Complete the approach, then face the observatory's proud navigator."}},
 {{"Sunspool Reef",4,6,3,"Captain Rell","Clear the nesting channel, free the boat and recover the harbor seal."},
 {"The Kelp Caravan",2,4,3,"Ma Tavi","Settle the chart claims with Pell and the caravan traders."},
 {"Tinwhistle Wreckfield",6,4,3,"Rusk Fenn","Brace the wreck and guide the stranded salvage crews to safety."},
 {"Emberbell Vents",4,2,3,"Pella","Read the soundings and repair the nursery's pressure instruments."},
 {"The Crown Current",4,0,3,"Thaloryn","Protect the nursery and prove your crew can safeguard the archive."}}};
constexpr Recipe rare[10]={
 {23,8,34,"A meteor shell and counting claws uncover a crystal digger."},
 {29,17,35,"Whistling tusks and an unrelated moon juggler lift heavy stones."},
 {32,7,36,"A courier's comet tail and a kiln heart kindle a brilliant vane."},
 {24,3,37,"A lantern moth and a gentle bell nurture a night garden."},
 {35,15,38,"A stone-ring trickster and an unrelated dusk cloud sail the stars."},
 {46,9,52,"Ribbon fins and keycap wings wake a quick reef hunter."},
 {47,3,53,"A pearl chime and a gentle bell sing through a spiral shell."},
 {51,4,54,"An anchored shell and fern antlers raise a mighty tusked keeper."},
 {48,14,55,"An ink cloak and a brass swimmer hide a deep-water veil."},
 {55,18,56,"A veiled swimmer and an unrelated aurora awaken a radiant ray."}};
bool idle(const State& s){return s.battle.phase==BattlePhase::None&&s.event.type==EncounterType::None&&!s.pendingRecruitId;}
bool atShip(const State& s){return !s.chapter.region&&s.world.inTown&&currentTown(s)==(s.chapter.branch==1?1:2);}
bool partCarrierReady(const State& s,unsigned part){
 const auto required=chapterPartRequiredSkill(s.chapter.branch,part);
 if(!required)return true;
 for(unsigned p=0;p<std::min<unsigned>(s.partyCount,kPartySize);++p){const auto i=s.party[p];if(canRide(s,i)&&(speciesTravelSkills(s.monsters[i].species)&required)==required)return true;}
 return false;
}
void initializeWorld(State& s,unsigned region){auto& w=s.chapter.worlds[region];w={};w.x=4;w.y=7;w.direction=0;w.visited[7*9+4]=1;for(int y=6;y<=8;++y)w.revealed[y*9+4]=1;w.revealed[7*9+3]=w.revealed[7*9+5]=1;s.chapter.initializedWorlds|=1u<<region;}
}
const ChapterArea& chapterArea(unsigned branch,unsigned index){return areas[branch==2?1:0][std::min(index,4u)];}
const ChapterPart& chapterSurvey(unsigned branch,unsigned index){
 static const ChapterPart surveys[2][5]={
 {{"Beacon fittings",5,6,"Driftwake's cargo trail"},{"Vent clamps",2,5,"Shelter the seedlings"},{"Bridge brace",5,4,"Bring the courier home"},{"Relay lens",4,3,"Restore the departure signal"},{"Chart alignment",4,1,"Approach the observatory"}},
 {{"Harbor seal",5,6,"Free the stranded boat"},{"Caravan charter",2,5,"Settle the old chart claims"},{"Salvage cable",5,4,"Guide the mixed convoy"},{"Pressure regulator",4,3,"Protect the nursery"},{"Current soundings",4,1,"Safeguard the archive"}}};
 return surveys[branch==2?1:0][std::min(index,4u)];
}
const ChapterPart& chapterPart(unsigned branch,unsigned index){return parts[branch==2?1:0][std::min(index,2u)];}
bool chapterPartSearchLocation(unsigned branch,unsigned index,unsigned x,unsigned y){
 if((branch!=1&&branch!=2)||index>=3)return false;
 const auto& part=chapterPart(branch,index);
 if(x==part.x&&y==part.y)return true;
 // Retain old journal destinations without adding a second reward or resetting
 // collected bits. The Dune requirement applies to these compatibility sites too.
 return index==1&&(branch==1?(x==3&&y==1):(x==1&&y==6));
}
RideSkills chapterPartRequiredSkill(unsigned branch,unsigned index){return (branch==1||branch==2)&&index==1?unsigned(RideSkill::Dune):0;}
unsigned chapterAreaAt(const State& s,unsigned x,unsigned y){if(!s.chapter.region)return kNoIndex;for(unsigned i=0;i<5;++i){const auto& a=chapterArea(s.chapter.branch,i);if(x==a.x&&y==a.y)return i;}return kNoIndex;}
unsigned chapterZone(unsigned x,unsigned y){return y<=1?4:y<=3?3:y<=5?(x<4?1:2):0;}
bool chapterAtBase(const State& s){return s.chapter.region&&s.world.x==4&&s.world.y==7;}
bool chapterResidentLocal(const State& s,unsigned i){return i<s.monsterCount&&s.chapter.residentWorld[i]==s.chapter.region;}
bool chapterEligible(const State& s){return s.chapter.everBred&&s.chapter.linkOwned&&s.chapter.branch;}
bool chapterBreedingAvailable(const State& s){return chapterAtBase(s)&&(s.chapter.stableInstalled&(1u<<s.chapter.region));}
Result chapterSyncLegacy(State& s,unsigned avatar,bool owned,const FamilyArchive* archive){
 bool changed=false;auto& c=s.chapter;
 if(!c.repairAccepted&&c.branch!=(avatar?2:1)){c.branch=avatar?2:1;changed=true;}
 if(owned&&!c.linkOwned){c.linkOwned=1;changed=true;}
 bool bred=c.everBred||owned;
 for(unsigned i=0;i<s.monsterCount;++i)bred|=s.monsters[i].bred||s.lineage[i].parentA;
 for(unsigned i=0;i<22;++i)bred|=s.catalog[i]&&kSpecies[i].breedOnly;
 if(!bred&&archive&&s.archiveHead.sequence){ArchiveBatch batch{};auto head=s.archiveHead;while(head.sequence&&!bred){ArchiveRef previous{};if(archive->readBatch(s.gameUuid,head,batch,previous)!=ArchiveStatus::Ok)break;for(unsigned i=0;i<batch.count;++i)bred|=(batch.records[i].kind==ArchiveRecordKind::Couple&&batch.records[i].couple.childCount);head=previous;}}
 if(bred&&!c.everBred){c.everBred=1;changed=true;}
 if(changed){sealState(s);}
 return answer(Error::None,"",changed?Changed:0);
}
bool chapterRoad(unsigned x,unsigned y){return x==4||y==4||(y==6&&x>=2&&x<=6);}
TrailLand chapterLand(unsigned region,unsigned x,unsigned y){
 if(x>8||y>8)return TrailLand::Mountain;
 if((x==4&&(y==7||y==6||y==2||y==0))||(y==4&&(x==2||x==6)))return TrailLand::Town;
 if(chapterRoad(x,y))return TrailLand::Meadow;
 if(region==1)return (x<=2&&y>=3)?TrailLand::Forest:(x>=6||y<=2)?TrailLand::Mountain:TrailLand::Meadow;
 if((x==0||x==8)&&y>=6)return TrailLand::Water;
 return (x<=2&&y>=3)?TrailLand::Forest:(x>=6&&y<=5)?TrailLand::Mountain:TrailLand::Meadow;
}
RideSkills chapterTileSkill(unsigned region,unsigned x,unsigned y){if(chapterRoad(x,y))return 0;const auto land=chapterLand(region,x,y);return land==TrailLand::Mountain?unsigned(RideSkill::Climb):land==TrailLand::Water?unsigned(RideSkill::Surf):0;}
bool chapterCanEnter(const State& s,unsigned x,unsigned y){if(!s.chapter.region||s.chapter.region>2)return false;if(x>8||y>8)return false;const unsigned z=chapterZone(x,y);if(z&&!(s.chapter.areaCleared[s.chapter.region-1]&(1u<<(z-1))))return false;return !chapterTileSkill(s.chapter.region,x,y)||rideCarrierForTile(s,x,y)!=kNoIndex;}
unsigned chapterNearbySpecies(const State& s,std::uint8_t out[3]){
 if(!s.chapter.region||!out)return 0;
 static constexpr std::uint8_t pools[2][5][3]={{{22,25,27},{24,28,26},{23,29,32},{31,33,30},{30,31,33}},{{40,41,42},{43,47,48},{45,49,51},{50,46,44},{46,47,51}}};
 const unsigned z=chapterZone(s.world.x,s.world.y);for(unsigned i=0;i<3;++i)out[i]=pools[s.chapter.region-1][z][i];return 3;
}
unsigned chapterEncounterLevel(const State& s,unsigned roll){
 const unsigned zone=chapterZone(s.world.x,s.world.y);unsigned lowest=100;for(unsigned i=0;i<s.partyCount;++i)if(s.monsters[s.party[i]].hp)lowest=std::min(lowest,unsigned(s.monsters[s.party[i]].level));
 return zone?std::min(100u,22u+zone*9u+roll%7):std::max(1u,std::min(lowest,24u)+roll%4-std::min(3u,lowest));
}
void chapterWalked(State& s,unsigned steps){if(!s.chapter.region)return;auto& n=s.chapter.areaWalk[s.chapter.region-1][chapterZone(s.world.x,s.world.y)];n=std::min<std::uint32_t>(1000000u,n+steps);}
void chapterResidentRemoved(State& s,unsigned index){for(unsigned i=index;i+1<s.monsterCount;++i)s.chapter.residentWorld[i]=s.chapter.residentWorld[i+1];if(s.monsterCount)s.chapter.residentWorld[s.monsterCount-1]=0;}
void chapterResidentAdded(State& s,unsigned i){if(i<kMaxMonsters)s.chapter.residentWorld[i]=s.chapter.region;}
void chapterResidentInserted(State& s,unsigned index){for(unsigned i=s.monsterCount;i>index&&i<kMaxMonsters;--i)s.chapter.residentWorld[i]=s.chapter.residentWorld[i-1];s.chapter.residentWorld[index]=s.chapter.region;}
const Recipe* chapterRecipe(unsigned i){return i<10?&rare[i]:nullptr;}
unsigned chapterBreedSpecies(unsigned a,unsigned b){for(const auto& r:rare)if((r.parentA==a&&r.parentB==b)||(r.parentA==b&&r.parentB==a))return r.child;return kNoIndex;}
bool chapterRareSpecies(unsigned s){return s>=22&&speciesStars(s)>=3;}
void chapterBattleWon(State& s,Result& r){if(!s.chapter.region)return;const unsigned boss=s.chapter.region==1?39:57;if(s.battle.enemySpecies==boss&&s.battle.guardian){const bool first=!(s.chapter.bossDefeated&(1u<<s.chapter.region));s.chapter.bossDefeated|=1u<<s.chapter.region;s.chapter.areaCleared[s.chapter.region-1]|=16;s.chapter.storySteps[s.chapter.region-1][4]=3;if(first){r.events|=ChapterComplete;std::snprintf(r.message,sizeof r.message,"The records are safe. A new route toward Gondwanaland awaits.");}}}
bool chapterValid(const State& s){const auto& c=s.chapter;if(c.branch>2||c.region>2||(c.region&&c.branch!=c.region)||c.everBred>1||c.linkOwned>1||c.repairAccepted>1||c.repairStage>3||(c.partsFound&~7u)||(c.magicStable&~6u)||(c.bossDefeated&~6u)||(c.bossRecruited&~c.bossDefeated)||(c.stableInstalled&~c.magicStable)||c.recipeHints>=1024||(c.initializedWorlds&~7u))return false;
 if(c.repairAccepted&&!chapterEligible(s))return false;
 if(c.repairStage&&(!c.repairAccepted||(c.partsFound&((1u<<c.repairStage)-1))!=((1u<<c.repairStage)-1)))return false;
 if(c.region&&(!(c.initializedWorlds&(1u<<c.region))||c.repairStage!=3))return false;
 for(unsigned r=0;r<2;++r){if((c.areaCleared[r]&~31u)||((c.areaCleared[r]+1)&c.areaCleared[r]))return false;for(unsigned a=0;a<5;++a)if(c.storySteps[r][a]>3||c.areaWalk[r][a]>1000000)return false;}
 for(unsigned i=0;i<s.monsterCount;++i)if(c.residentWorld[i]>2||(c.residentWorld[i]&&c.residentWorld[i]!=c.branch))return false;
 for(unsigned p=0;p<s.partyCount;++p)if(!chapterResidentLocal(s,s.party[p]))return false;
 for(unsigned r=0;r<3;++r){if(!(c.initializedWorlds&(1u<<r)))continue;const auto& w=c.worlds[r];if(w.x>8||w.y>8||w.direction>3||w.stepRemainder>=300||w.inTown>1||w.camp>1||!w.visited[w.y*9+w.x]||(!r&&!w.visited[40]))return false;for(unsigned i=0;i<81;++i)if(w.revealed[i]>1||w.visited[i]>1||(w.visited[i]&&!w.revealed[i])||w.tileTaps[i]>8||w.tileFinds[i]>1)return false;}
 return true;
}
Result chapterAct(State& s,ChapterOp op,unsigned value,unsigned extra,const FamilyArchive*){
 auto& c=s.chapter;const auto fail=[](Error e,const char* m){return answer(e,m);};
 if(!idle(s))return fail(Error::Busy,"Finish the current encounter first.");
 switch(op){
 case ChapterOp::AcceptRepairs:if(!chapterEligible(s)||!atShip(s))return fail(Error::Locked,"Visit your ship after breeding and building the Link.");if(c.repairAccepted)return fail(Error::Locked,"The three repair projects are already recorded.");c.repairAccepted=1;break;
 case ChapterOp::SearchPart:{if(!c.repairAccepted||c.region||value>=3)return fail(Error::Locked,"Ask the restoration crew for a survey first.");if(!chapterPartSearchLocation(c.branch,value,s.world.x,s.world.y)||s.world.inTown)return fail(Error::Locked,"Walk to the marked search square first.");if(c.partsFound&(1u<<value))return fail(Error::Locked,"That part is already safe in your bag.");if(!partCarrierReady(s,value))return fail(Error::Locked,"Bring an awake, healthy Dune companion in your party to search the dunes.");c.partsFound|=1u<<value;break;}
 case ChapterOp::InstallRepair:if(!atShip(s)||!c.repairAccepted||c.repairStage>=3||!(c.partsFound&(1u<<c.repairStage)))return fail(Error::NeedItem,"Find the next marked ship component, then return.");++c.repairStage;break;
 case ChapterOp::Travel:case ChapterOp::Return:{const bool returning=op==ChapterOp::Return;if(c.repairStage!=3||(returning?!chapterAtBase(s):!atShip(s)))return fail(Error::Locked,"Board from the ship's fixed home base.");if(value>=s.monsterCount||!chapterResidentLocal(s,value))return fail(Error::Invalid,"Choose one local companion.");auto& m=s.monsters[value];if(!m.hp||m.sleeping||m.hibernating||isEgg(m))return fail(Error::Sleeping,"Choose an awake, healthy passenger.");unsigned to=returning?0:c.branch;c.worlds[c.region]=s.world;c.initializedWorlds|=1u<<c.region;if(!(c.initializedWorlds&(1u<<to)))initializeWorld(s,to);c.region=to;s.world=c.worlds[to];s.world.inTown=to?0:1;s.world.camp=0;s.world.stepRemainder=0;c.residentWorld[value]=to;s.party[0]=value;s.party[1]=s.party[2]=0;s.partyCount=1;s.featuredSlot=0;s.encounterPacing=0;break;}
 case ChapterOp::SetUpStable:if(!chapterAtBase(s)||!(c.areaCleared[c.region-1]&1))return fail(Error::Locked,"Clear the first area before setting up the Magic Stable.");c.stableInstalled|=1u<<c.region;break;
 case ChapterOp::Transfer:{if(!(c.stableInstalled&(1u<<c.branch))||(!chapterAtBase(s)&&!atHome(s))||value>=s.monsterCount||extra>2||(extra&&extra!=c.branch))return fail(Error::Locked,"Use your own linked stable at either base.");for(unsigned p=0;p<s.partyCount;++p)if(s.party[p]==value)return fail(Error::Locked,"Store that companion before transferring.");if(c.residentWorld[value]==extra)return fail(Error::Invalid,"That companion is already there.");c.residentWorld[value]=extra;break;}
 case ChapterOp::Story:{if(!c.region||value>=5||chapterAreaAt(s,s.world.x,s.world.y)!=value)return fail(Error::Locked,"Visit the marked settlement first.");const unsigned ri=c.region-1;if(value&&!(c.areaCleared[ri]&(1u<<(value-1))))return fail(Error::Locked,"Help the previous area first.");auto& step=c.storySteps[ri][value];if(step>=3)return fail(Error::Locked,"This area's story is complete.");if(step&&((step==1&&!(c.surveyFound[ri]&(1u<<value)))||c.areaWalk[ri][value]<step*150u))return fail(Error::Locked,"Explore the local trails and return with your findings.");if(value==4&&step==2)return fail(Error::Locked,"Face the custodian to complete the story.");if(!step){c.areaWalk[ri][value]=0;c.surveyFound[ri]&=~(1u<<value);if(extra&1)c.choices[ri]|=1u<<value;else c.choices[ri]&=~(1u<<value);}
 ++step;if(step==3){c.areaCleared[ri]|=1u<<value;if(value==0)c.magicStable|=1u<<c.region;static constexpr unsigned learned[2][5]={{1,8,6,16,0},{32,320,128,512,0}};c.recipeHints|=learned[ri][value];}break;}
 case ChapterOp::ChallengeBoss:return fail(Error::Invalid,"Use the battle dispatch for the custodian challenge.");
 case ChapterOp::Survey:{if(!c.region||value>=5||c.storySteps[c.region-1][value]!=1)return fail(Error::Locked,"Accept this area's survey first.");const auto& marker=chapterSurvey(c.branch,value);if(s.world.x!=marker.x||s.world.y!=marker.y)return fail(Error::Locked,"Walk to the marked survey site.");if(c.surveyFound[c.region-1]&(1u<<value))return fail(Error::Locked,"These findings are already safe.");c.surveyFound[c.region-1]|=1u<<value;break;}
 case ChapterOp::Recover:if(!chapterAtBase(s))return fail(Error::NeedHome,"Return to the landing camp to recover.");for(unsigned p=0;p<s.partyCount;++p){auto& m=s.monsters[s.party[p]];auto st=stats(m);m.hp=st.hp;m.mp=st.mp;m.persistentShield=m.persistentShieldTurns=m.conditionTag=0;}break;
 default:return fail(Error::Invalid,"Unknown expedition action.");
 }
 sealState(s);return answer(Error::None,"Your expedition progress is saved.",Changed);
}
}
