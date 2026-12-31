#include "../runtime/update_activity.hpp"
#include "../runtime/item_catalog.hpp"
#include <cassert>
#include <cstring>
#include <thread>
#include <cstdio>
using namespace hw;using namespace hearthwild;
int main(){
 StepInbox inbox;UpdateActivity gate;gate.bind(inbox);inbox.credit();inbox.credit();const auto stale=inbox.snapshot();assert(stale.count()==2);
 gate.begin(1000000);assert(gate.paused()&&!inbox.pending());for(unsigned i=0;i<500;++i)inbox.credit();assert(!inbox.pending()&&!gate.acceptsSample(1500000));
 gate.finish(2000000);assert(!gate.paused()&&!gate.acceptsSample(1999999)&&!gate.acceptsSample(2000000)&&gate.acceptsSample(2000001));
 inbox.credit();inbox.accept(stale);assert(inbox.pending()==1);const auto fresh=inbox.snapshot();inbox.credit();inbox.accept(fresh);assert(inbox.pending()==1);inbox.accept(inbox.snapshot());assert(!inbox.pending());
 gate.begin(3000000);gate.finish(4000000,true);assert(gate.paused());inbox.credit();assert(!inbox.pending());gate.finish(5000000);assert(gate.acceptsSample(5000001)&&!gate.acceptsSample(4999999));
 auto s=createGame(17,720);s.settings.setupComplete=1;sealState(s);PlatformProfile profile{};profile.lureSteps=profile.xpSteps=1200;const auto original=s;const auto beforeProfile=profile;
 gate.begin(6000000);for(unsigned i=0;i<5000;++i){if(gate.acceptsSample(6000000+i))inbox.credit();const auto ticket=inbox.snapshot();if(ticket.count()&&!gate.paused())catalogAddSteps(s,profile,ticket.count());inbox.accept(ticket);}
 assert(!std::memcmp(&s,&original,sizeof(s))&&!std::memcmp(&profile,&beforeProfile,sizeof(profile)));
 gate.finish(7000000);assert(!inbox.pending());inbox.credit();const auto ticket=inbox.snapshot();assert(catalogAddSteps(s,profile,ticket.count(),nullptr,true));inbox.accept(ticket);assert(s.totalSteps==original.totalSteps+1&&profile.lureSteps==1199&&profile.xpSteps==1199);
 for(unsigned i=0;i<1000;++i){inbox.credit();const auto old=inbox.snapshot();std::thread transition([&](){inbox.setPaused(true);inbox.credit();inbox.setPaused(false);inbox.credit();});transition.join();inbox.accept(old);assert(inbox.pending()==1);inbox.accept(inbox.snapshot());}
 puts("PASS update pause: no steps, XP, movement, encounters or boost use; timestamped FIFO exclusion, failed/check resume, Ready hold, stale-ticket concurrency and fresh-step recovery");
}
