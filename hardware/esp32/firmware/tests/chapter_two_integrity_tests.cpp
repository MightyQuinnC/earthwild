#include "../core/chapter_two.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
using namespace hearthwild;
static unsigned checks;
static void check(bool value,const char* what){++checks;if(!value){std::fprintf(stderr,"FAIL Chapter2 integrity: %s\n",what);std::exit(1);}}
static void place(State& s,unsigned x,unsigned y){s.world.x=x;s.world.y=y;s.world.inTown=s.world.camp=0;s.world.visited[y*9+x]=s.world.revealed[y*9+x]=1;sealState(s);}
static State regional(unsigned branch){
 auto s=createGame(714+branch,720);auto& c=s.chapter;c.branch=c.region=branch;c.everBred=c.linkOwned=c.repairAccepted=1;c.partsFound=7;c.repairStage=3;c.initializedWorlds=1|(1u<<branch);c.worlds[0]=s.world;c.residentWorld[0]=branch;s.world={};place(s,4,7);c.worlds[branch]=s.world;sealState(s);check(validateState(s),"regional fixture valid");return s;
}
static Result unchangedFailure(State& s,Action a){const auto before=s;auto r=act(s,a);check(!r&&!std::memcmp(&before,&s,sizeof s),"rejected action preserves exact state");return r;}
static Result finishBoss(State& s){s.battle.enemyHp=1;s.battle.enemyMp=0;s.battle.enemyDrowsy=1;sealState(s);Result r{};for(unsigned i=0;i<5&&s.battle.phase==BattlePhase::Manual;++i){r=act(s,{ActionKind::Attack,0});check(bool(r),"boss turn resolves");}check(s.battle.phase==BattlePhase::Won&&validateState(s),"boss victory state validates");return r;}
static void rejectInvitation(State& s){
 for(unsigned seed=1;;++seed){unsigned n=seed;n^=n<<13;n^=n>>17;n^=n<<5;if(n%1000>=900){s.rng=seed;break;}}
 sealState(s);auto r=act(s,{ActionKind::Recruit});check(bool(r)&&!(r.events&Recruited)&&s.battle.phase==BattlePhase::None,"deterministic declined invitation resolves");check(!std::strcmp(r.message,guardianFoodClue(s)),"refusal displays the current custodian's clue");check(validateState(s),"declined invitation save validates");
}
static void bosses(unsigned branch){
 auto s=regional(branch);s.chapter.areaCleared[branch-1]=15;for(unsigned i=0;i<4;++i)s.chapter.storySteps[branch-1][i]=3;s.chapter.storySteps[branch-1][4]=2;place(s,4,0);
 const auto gold=s.inventory.gold;const auto xp=s.monsters[0].xp;check(bool(act(s,{ActionKind::ChapterTwo,static_cast<unsigned short>(ChapterOp::ChallengeBoss)})),"first custodian challenge starts");check(!guardianRematch(s),"first challenge is not labeled rematch");check(finishBoss(s).events&ChapterComplete,"first victory announces campaign completion");check(!guardianRematch(s),"first victory remains first-victory presentation");check(s.inventory.gold>gold&&s.monsters[0].xp>xp,"first victory retains gold and XP");
 check(std::strstr(guardianFoodClue(s),branch==1?"Star Roast":"Glazed Meat"),"route-specific preferred cooked food");check(std::strcmp(guardianFoodClue(s),guardianFoodClue(2)),"new custodian never uses Ruckus dialogue");rejectInvitation(s);
 restoreCare(s.monsters[0]);sealState(s);const auto repeatGold=s.inventory.gold;const auto repeatXp=s.monsters[0].xp;check(bool(act(s,{ActionKind::ChapterTwo,static_cast<unsigned short>(ChapterOp::ChallengeBoss)})),"unrecruited custodian remains rematchable");check(guardianRematch(s),"repeat challenge has rematch presentation");check(!(finishBoss(s).events&ChapterComplete),"rematch never repeats campaign completion announcement");check(guardianRematch(s),"repeat victory stays labeled rematch");check(s.inventory.gold==repeatGold&&s.monsters[0].xp==repeatXp,"rematch cannot duplicate first-win gold or XP");rejectInvitation(s);
 // Defeating a custodian must not mark all later normal battles as rematches.
 restoreCare(s.monsters[0]);s.monsters[0].passives[1]=unsigned(Passive::Pickpocket);place(s,3,7);
 const auto wildGold=s.inventory.gold;const auto wildXp=s.monsters[0].xp;
 check(bool(act(s,{ActionKind::StartEncounter})),"wild encounter remains available after custodian");const unsigned base=12+2*s.battle.enemyLevel;
 check(bool(act(s,{ActionKind::ChooseCommands})),"claim post-custodian wild battle");finishBoss(s);
 check(s.inventory.gold==wildGold+base+base/10&&s.monsters[0].xp>wildXp,"post-custodian wild gold, XP and Pickpocket paid normally");
 check(bool(act(s,{ActionKind::DeclineRecruit})),"finish normal encounter");
 const auto id=s.monsters[0].id;place(s,4,7);check(bool(act(s,{ActionKind::ChapterTwo,static_cast<unsigned short>(ChapterOp::Return),0})),"return after rematch");check(!s.chapter.region&&s.monsters[0].id==id&&!s.world.guardianState,"chapter guardian flags never leak into Hearth");
}
static void navigation(unsigned branch){
 auto s=regional(branch);s.inventory.feathers=10;const auto area=chapterArea(branch,0);s.world.visited[area.y*9+area.x]=s.world.revealed[area.y*9+area.x]=1;sealState(s);
 unchangedFailure(s,{ActionKind::Zoom,static_cast<unsigned short>(area.y*9+area.x)});s.chapter.areaCleared[branch-1]=1;s.chapter.storySteps[branch-1][0]=3;sealState(s);const auto before=s.inventory.feathers;
 check(bool(act(s,{ActionKind::Zoom,static_cast<unsigned short>(area.y*9+area.x)}))&&s.inventory.feathers==before-1&&s.world.x==area.x&&s.world.y==area.y,"visited cleared local settlement costs one Wing");
 check(bool(act(s,{ActionKind::Zoom,67}))&&chapterAtBase(s)&&s.inventory.feathers==before-2,"visited landing camp is a Zoom anchor");
 place(s,7,7);place(s,4,7);unchangedFailure(s,{ActionKind::Zoom,70});unchangedFailure(s,{ActionKind::Zoom,81});
 place(s,7,7);check(canPitchCamp(s),"Chapter1 blocked beacon number does not prohibit new-world camp");place(s,8,4);s.chapter.areaCleared[branch-1]=3;s.chapter.storySteps[branch-1][1]=3;sealState(s);check(canPitchCamp(s),"occupied restricted terrain allows emergency camp without carrier");check(bool(act(s,{ActionKind::SetCamp,1}))&&s.world.camp,"emergency camp actually starts");check(validateState(s),"navigation and emergency camp state validates");
}
static void nursery(unsigned branch){
 auto s=regional(branch);Monster egg{};check(makeLinkEgg(egg,s.monsters[0],s.monsters[0],0,556,0,s.wallMinute),"synthetic egg construction");egg.id=egg.lineageId=s.nextMonsterId++;const unsigned index=s.monsterCount++;s.monsters[index]=egg;s.lineage[s.lineageCount++]={egg.id,0,0,1};++s.ownedSpecies[egg.species];s.chapter.residentWorld[index]=branch;sealState(s);check(validateState(s),"nursery fixture valid");
 check(unchangedFailure(s,{ActionKind::HatchEgg,static_cast<unsigned short>(index)}).error==Error::NeedTown,"arrival camp cannot hatch before Magic Stable");s.chapter.areaCleared[branch-1]=1;s.chapter.storySteps[branch-1][0]=3;s.chapter.magicStable=s.chapter.stableInstalled=1u<<branch;s.chapter.residentWorld[index]=0;sealState(s);
 check(unchangedFailure(s,{ActionKind::HatchEgg,static_cast<unsigned short>(index)}).error==Error::Locked,"remote egg cannot hatch");check(unchangedFailure(s,{ActionKind::BlessEgg,static_cast<unsigned short>(index)}).error==Error::Locked,"remote egg cannot receive blessing");s.chapter.residentWorld[index]=branch;sealState(s);check(bool(act(s,{ActionKind::HatchEgg,static_cast<unsigned short>(index)}))&&!isEgg(s.monsters[index])&&s.pendingRecruitId==egg.id,"installed Magic Stable hatches local egg");check(validateState(s),"hatched local egg preserves valid state");
}
int main(){static_assert(sizeof(State)==15408&&sizeof(Monster)==128,"presentation and navigation fixes must preserve save ABI");for(unsigned branch:{1u,2u}){bosses(branch);navigation(branch);nursery(branch);}std::printf("PASS Chapter2 integrity %u checks\n",checks);}
