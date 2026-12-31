#pragma once
#include "platform_clock.hpp"
#include <cstdio>

namespace hw {
inline hearthwild::Result rideError(hearthwild::Error error,const char* message){
 hearthwild::Result r{};r.error=error;std::snprintf(r.message,sizeof(r.message),"%s",message);return r;
}
inline std::uint8_t activeRideResident(const hearthwild::State& s,const PlatformProfile& p){
 using namespace hearthwild;
 if(s.world.inTown||s.world.camp||s.battle.phase!=BattlePhase::None||s.event.type!=EncounterType::None)return kNoIndex;
 return rideCarrierForTile(s,s.world.x,s.world.y,p.rideMonsterId);
}
inline unsigned activeRideSpeed(const hearthwild::State& s,const PlatformProfile& p){
 const auto resident=activeRideResident(s,p);
 return resident<s.monsterCount?hearthwild::rideSpeedMultiplier(s.monsters[resident]):1u;
}
inline hearthwild::Result setRideMonster(hearthwild::State& s,PlatformProfile& p,hearthwild::EntityId id){
 using namespace hearthwild;
 if(s.battle.phase!=BattlePhase::None||s.event.type!=EncounterType::None)
  return rideError(Error::Busy,"Finish this encounter before changing your ride.");
 if(!id){
  if(!s.world.inTown&&!s.world.camp&&!atHome(s)&&tileRideSkill(s.world.x,s.world.y))
   return rideError(Error::Locked,"Reach normal ground before dismounting.");
  p.rideMonsterId=0;auto r=rideError(Error::None,"You are traveling on foot.");r.events=Changed;sealState(s);return r;
 }
 unsigned resident=kNoIndex;
 for(unsigned i=0;i<s.monsterCount;++i)if(s.monsters[i].id==id){resident=i;break;}
 if(resident==kNoIndex||!canRide(s,resident))
  return rideError(Error::Locked,"Choose an awake, healthy riding companion in your party.");
 const auto required=(!s.world.inTown&&!s.world.camp&&!atHome(s))?tileRideSkill(s.world.x,s.world.y):0;
 if(required&&!(speciesTravelSkills(s.monsters[resident].species)&required))
  return rideError(Error::Locked,"This companion cannot carry you on this terrain.");
 unsigned slot=kNoIndex;for(unsigned i=0;i<s.partyCount;++i)if(s.party[i]==resident){slot=i;break;}
 if(slot==kNoIndex)return rideError(Error::Locked,"Only party companions can carry you.");
 auto r=act(s,{ActionKind::SelectFeatured,static_cast<std::uint8_t>(slot)});if(!r)return r;
 p.rideMonsterId=id;r.events|=Changed;
 std::snprintf(r.message,sizeof(r.message),"%s is ready to carry you.%s",s.monsters[resident].nickname,
               rideSpeedMultiplier(s.monsters[resident])==2?" 2x map travel speed.":"");
 sealState(s);return r;
}
} // namespace hw
