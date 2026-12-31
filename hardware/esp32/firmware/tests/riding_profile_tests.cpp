#include "../runtime/riding.hpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
using namespace hw;
static State companion(unsigned species){
 auto s=createGame(177,720);auto& m=s.monsters[0];m.species=species;s.catalog[species]=15;s.ownedSpecies[species]=1;
 const auto st=stats(m);m.hp=m.sleepStartHp=st.hp;m.mp=m.sleepStartMp=st.mp;sealState(s);assert(validateState(s));return s;
}
int main(){
 auto s=companion(8);PlatformProfile p{};const auto inventory=s.inventory;const auto original=s.monsters[0];
 assert(activeRideResident(s,p)==kNoIndex&&activeRideSpeed(s,p)==1);
 assert(setRideMonster(s,p,s.monsters[0].id)&&p.rideMonsterId==s.monsters[0].id&&s.featuredSlot==0);
 assert(activeRideResident(s,p)==0&&activeRideSpeed(s,p)==1&&validateState(s));
 assert(!std::memcmp(&original,&s.monsters[0],sizeof(original))&&!std::memcmp(&inventory,&s.inventory,sizeof(inventory)));
 std::vector<unsigned char> bytes;assert(encodePlatformProfile(p,bytes));PlatformProfile loaded{};assert(decodePlatformProfile(bytes.data(),bytes.size(),loaded)&&loaded.rideMonsterId==p.rideMonsterId);
 s.world.x=4;s.world.y=8;s.world.revealed[8*9+4]=s.world.visited[8*9+4]=1;sealState(s);assert(validateState(s));const auto water=s;const auto waterProfile=p;
 assert(!setRideMonster(s,p,0)&&!std::memcmp(&water,&s,sizeof(s))&&!std::memcmp(&waterProfile,&p,sizeof(p)));
 p.rideMonsterId=99999;assert(activeRideResident(s,p)==0);
 s.monsters[0].hp=0;sealState(s);assert(activeRideResident(s,p)==kNoIndex&&activeRideSpeed(s,p)==1);
 const auto ko=s;const auto koProfile=p;assert(!setRideMonster(s,p,s.monsters[0].id)&&!std::memcmp(&ko,&s,sizeof(s))&&!std::memcmp(&koProfile,&p,sizeof(p)));
 s=companion(8);s.world.x=7;s.world.y=4;s.world.inTown=1;s.world.townDiscovered[1]=1;s.world.revealed[4*9+7]=s.world.visited[4*9+7]=1;sealState(s);assert(validateState(s));p.rideMonsterId=s.monsters[0].id;
 assert(setRideMonster(s,p,0)&&!p.rideMonsterId);
 s=companion(6);p={};assert(setRideMonster(s,p,s.monsters[0].id)&&activeRideSpeed(s,p)==2);
 s.world.camp=1;sealState(s);assert(activeRideSpeed(s,p)==1);s.world.camp=0;
 s.monsters[0].sleeping=1;sealState(s);assert(activeRideSpeed(s,p)==1);s.monsters[0].sleeping=0;
 s.battle.phase=BattlePhase::Waiting;sealState(s);const auto fighting=s;const auto fightingProfile=p;
 assert(!setRideMonster(s,p,0)&&!std::memcmp(&fighting,&s,sizeof(s))&&!std::memcmp(&fightingProfile,&p,sizeof(p)));
 s=companion(0);p={};const auto plain=s;assert(!setRideMonster(s,p,s.monsters[0].id)&&!std::memcmp(&plain,&s,sizeof(s))&&!p.rideMonsterId);
 puts("PASS persisted preferred ride, atomic featured selection, unchanged monster/inventory, unknown/KO/sleep/battle guards, restricted-ground dismount rejection, safe town dismount and mounted-only Coalcoat2x speed");
}
