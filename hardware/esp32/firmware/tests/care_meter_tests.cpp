#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
int main(){
 auto s=createGame(17,20000*1440ull+720);const auto original=s;auto c=careMeters(s.monsters[0]);assert(c.hunger==80&&c.play==80&&c.bath==80&&c.talking==50&&c.walking==50&&c.affection==60);assert(!std::memcmp(&s,&original,sizeof(s)));
 assert(act(s,{ActionKind::Feed,0})&&careMeters(s.monsters[0]).hunger==100);assert(act(s,{ActionKind::Play,0})&&careMeters(s.monsters[0]).play==100);assert(act(s,{ActionKind::Wash,0})&&careMeters(s.monsters[0]).bath==100);
 for(unsigned n=0;n<3;++n)assert(act(s,{ActionKind::TalkCare,0}));assert(careMeters(s.monsters[0]).talking==100&&s.monsters[0].bond>original.monsters[0].bond);
 assert(addSteps(s,300)&&careMeters(s.monsters[0]).walking==60);s.battle={};s.event={};s.world.camp=1;sealState(s);assert(validateState(s));assert(advanceTime(s,s.wallMinute+45,2700));c=careMeters(s.monsters[0]);assert(c.talking==99&&c.walking==59);assert((s.monsters[0].awakeHungerMinutes&255)==15&&(s.monsters[0].awakePlayMinutes&255)==0);
 assert(act(s,{ActionKind::Sleep,0}));const auto resting=careMeters(s.monsters[0]);assert(advanceTime(s,s.wallMinute+60,6300));c=careMeters(s.monsters[0]);assert(c.talking==resting.talking&&c.walking==resting.walking&&validateState(s));auto saved=s;assert(!std::memcmp(&saved,&s,sizeof(s))&&careMeters(saved.monsters[0]).talking==99);
 auto old=createGame(19,720);old.monsters[0].awakeHungerMinutes=20;old.monsters[0].awakePlayMinutes=40;sealState(old);const auto untouched=old;assert(careMeters(old.monsters[0]).talking==50&&careMeters(old.monsters[0]).walking==50&&!std::memcmp(&old,&untouched,sizeof(old)));assert(act(old,{ActionKind::TalkCare,0}));assert((old.monsters[0].awakeHungerMinutes&255)==20);old.world.camp=1;sealState(old);assert(advanceTime(old,730,600));assert(old.monsters[0].hunger==21&&old.monsters[0].playNeed==21&&careMeters(old.monsters[0]).talking==69&&careMeters(old.monsters[0]).walking==49);
 auto bad=old;bad.monsters[0].awakeHungerMinutes=0xff00;sealState(bad);assert(!validateState(bad));
 static_assert(sizeof(Monster)==128&&sizeof(State)==13848,"existing save/archive ABI");
 puts("PASS positive 0-100 care meters, feeding/play/wash/talk/walk progress and affection, legacy clock preservation, slow awake decay, sleep freeze, unchanged viewing and save ABI");
}
