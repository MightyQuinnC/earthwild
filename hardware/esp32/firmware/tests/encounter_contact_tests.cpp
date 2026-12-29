#include "../runtime/encounter_contact.hpp"
#include "../runtime/autosave_policy.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hearthwild;
State offer(){auto s=createGame(17,720);s.settings.setupComplete=1;s.event={EncounterType::Cache,s.nextBattleId++,0};s.interactUntilSecond=15;s.elapsedSecond=14;sealState(s);return s;}
int main(){auto untouched=offer();const auto gold=untouched.inventory.gold;assert(advanceTime(untouched,untouched.wallMinute,20));assert(untouched.event.type==EncounterType::None&&untouched.inventory.gold==gold);
 auto touched=offer();const auto before=touched;assert(hw::protectEncounterContact(touched,true));assert(!hw::checkpointAction(ActionKind::EngageEvent)&&!hw::checkpointBoundary(before,touched,Result{}));assert(!touched.interactUntilSecond&&touched.inventory.gold==gold&&touched.completedEncounters==before.completedEncounters&&!std::memcmp(touched.monsters,before.monsters,sizeof(touched.monsters)));assert(advanceTime(touched,touched.wallMinute,20));assert(touched.event.type==EncounterType::Cache);assert(act(touched,{ActionKind::InteractEvent}));assert(touched.inventory.gold==gold+15);const auto collected=touched;assert(!act(touched,{ActionKind::InteractEvent})&&!std::memcmp(&touched,&collected,sizeof(touched)));
 auto expired=offer();expired.elapsedSecond=15;sealState(expired);const auto expiredBefore=expired;assert(hw::protectEncounterContact(expired,true)&&!std::memcmp(&expired,&expiredBefore,sizeof(expired)));assert(advanceTime(expired,expired.wallMinute,20)&&expired.event.type==EncounterType::None);
 auto absent=offer();const auto absentBefore=absent;assert(hw::protectEncounterContact(absent,false)&&!std::memcmp(&absent,&absentBefore,sizeof(absent)));auto skipped=offer();assert(hw::protectEncounterContact(skipped,true));assert(act(skipped,{ActionKind::SkipEvent}));assert(skipped.event.type==EncounterType::None&&skipped.inventory.gold==gold);
 puts("PASS real clock catch-up expires untouched offers but protects timely contact; no reward/monster mutation on pause, exact-once collection, expired/no-contact rejection and skipped freebies lost");}
