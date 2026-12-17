#pragma once
#include "platform_clock.hpp"
#include "hearthwild.hpp"
#include <cstdio>
namespace hw {
// Mindlink is Hushmallow's non-combat talent, not an extra equipped spell slot.
constexpr unsigned kMindlinkSpecies=15,kMindlinkAffection=80;
inline bool mindlinkTeacher(const hearthwild::State& s,unsigned i){return i<s.monsterCount&&s.monsters[i].species==kMindlinkSpecies&&!hearthwild::isEgg(s.monsters[i])&&s.lineage[i].parentA&&s.lineage[i].parentB;}
inline int readyMindlinkTeacher(const hearthwild::State& s){for(unsigned slot=0;slot<s.partyCount;++slot){unsigned i=s.party[slot];const auto& m=s.monsters[i];if(mindlinkTeacher(s,i)&&m.level>=20&&m.stage==3&&m.bond>=kMindlinkAffection&&m.hp&&!m.sleeping&&!m.hibernating)return i;}return -1;}
inline bool hasBredCompanion(const hearthwild::State& s){for(unsigned i=0;i<s.monsterCount;++i)if(s.lineage[i].parentA&&s.lineage[i].parentB)return true;for(unsigned i=0;i<hearthwild::kSpeciesCount;++i)if(hearthwild::kSpecies[i].breedOnly&&s.catalog[i])return true;return false;}
enum class LinkStoryAction:unsigned {Accept,Learn,Build,LessonNext,Replay};
inline hearthwild::Result linkStory(hearthwild::State& s,PlatformProfile& p,LinkStoryAction action){
 using namespace hearthwild;Result r{};auto fail=[&](Error e,const char* text){r.error=e;std::snprintf(r.message,sizeof(r.message),"%s",text);return r;};
 if(s.battle.phase!=BattlePhase::None||s.event.type!=EncounterType::None||s.pendingRecruitId)return fail(Error::Busy,"Finish the current encounter first.");
 const bool atNeri=s.world.inTown&&currentTown(s)==1&&s.world.guardianDefeated[1];
 switch(action){
 case LinkStoryAction::Accept:
  if(!atNeri||!hasBredCompanion(s))return fail(Error::Locked,"Visit Neri in Copperbell after raising your first bred companion.");
  if(p.linkQuest||p.linkDevice)return fail(Error::Locked,"Neri's Link project is already in your journal.");
  p.linkQuest=1;std::snprintf(r.message,sizeof(r.message),"Find a Hushmallow, raise it to adulthood and build 80 affection. Neri needs its Mindlink.");break;
 case LinkStoryAction::Learn:
  if(p.linkQuest!=1||readyMindlinkTeacher(s)<0)return fail(Error::Locked,"Bring an awake adult Hushmallow in your party, with 80 affection.");
  p.mindlink=true;p.linkQuest=3;std::snprintf(r.message,sizeof(r.message),"Your companion shares a thought. You learned Mindlink!");break;
 case LinkStoryAction::Build:
  if(!atNeri||p.linkQuest!=3||!p.mindlink)return fail(Error::Locked,"Return to Neri after learning Mindlink.");
  if(s.inventory.wood<3||s.inventory.stone<2||s.inventory.dust<1)return fail(Error::NeedItem,"Neri needs 3 Wood, 2 Stone and 1 Magic dust.");
  s.inventory.wood-=3;s.inventory.stone-=2;--s.inventory.dust;p.linkDevice=true;p.linkQuest=4;p.linkLesson=1;std::snprintf(r.message,sizeof(r.message),"Neri finishes the Link. Your new skill brings it to life.");break;
 case LinkStoryAction::LessonNext:
  if(!p.linkDevice||!p.linkLesson||p.linkLesson>=12)return fail(Error::Locked,"Open your Link's How to use lesson first.");
  ++p.linkLesson;break;
 case LinkStoryAction::Replay:
  if(!p.linkDevice)return fail(Error::Locked,"Build the Link with Neri first.");
  p.linkLesson=1;break;
 default:return fail(Error::Invalid,"Unknown Link lesson.");
 }
 r.events=Changed;sealState(s);return r;
}
}
