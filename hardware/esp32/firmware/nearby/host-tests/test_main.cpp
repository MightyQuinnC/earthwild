#include "nearby_protocol.hpp"
#include "hw_nearby.h"
#include "../../core/hearthwild.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace hearthwild_nearby;
namespace {
unsigned checks=0;
void check(bool yes,const char* message) {
  ++checks;
  if (!yes) { std::fprintf(stderr,"FAIL: %s\n",message); std::exit(1); }
}
void parserChecks() {
  std::uint8_t bytes[32]{};
  const Packet original{0x11223344,18,3};
  check(encode(original,bytes,sizeof(bytes)),"valid packet encodes in legacy advertisement");
  check(bytes[28]==0,"encoder does not write past28 bytes");
  Packet decoded{};
  check(parse(bytes,28,decoded),"advertisement decodes");
  check(decoded.token==original.token&&decoded.species==18&&decoded.stage==3,"little-endian fields round trip");
  check(parse(bytes+3,25,decoded),"service data parses independently of flags order");
  check(!parse(nullptr,28,decoded)&&!parse(bytes,32,decoded),"null and oversized input rejected");
  for (unsigned length=0;length<28;++length) check(!parse(bytes,length,decoded),"every truncation rejected");
  const Packet sentinel{123,4,2};
  for (unsigned mutation=0;mutation<6;++mutation) {
    std::uint8_t bad[31]{}; std::memcpy(bad,bytes,28);
    if(mutation==0)bad[5]^=1;          // Another game's service.
    if(mutation==1)bad[21]=2;          // Future protocol.
    if(mutation==2)bad[22]=kSpeciesCount;         // Unknown catalog entry.
    if(mutation==3)bad[23]=0;
    if(mutation==4)bad[23]=4;
    if(mutation==5)std::memset(bad+24,0,4);
    auto out=sentinel;
    check(!parse(bad,28,out),"invalid UUID/version/catalog/stage/token rejected");
    check(out.token==sentinel.token&&out.species==sentinel.species&&out.stage==sentinel.stage,"failed parse leaves output untouched");
  }
  auto padded=bytes;padded[28]=255;
  check(!parse(padded,29,decoded),"malformed trailing AD field rejected");
  check(!encode({0,0,1},bytes,28)&&!encode({1,kSpeciesCount,1},bytes,28)&&!encode({1,0,4},bytes,28),"invalid transmit values rejected");
  check(!encode(original,nullptr,28)&&!encode(original,bytes,27),"encoder capacity checked");
  // Bounded fuzzing includes unknown AD types, enormous lengths, and zero padding.
  std::uint32_t rng=17;
  for(unsigned n=0;n<4000;++n) {
    for(auto& b:bytes){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;b=rng&255;}
    Packet out{};parse(bytes,n%32,out);
  }
  check(true,"untrusted advertisement fuzz completed");
}
void speciesChecks() {
  static_assert(kSpeciesCount==hearthwild::kSpeciesCount,"Nearby and game catalogs must agree");
  check(kSpeciesCount==59,"all59 game species fit the existing wire catalog");
  for(unsigned species=0;species<kSpeciesCount;++species) for(unsigned stage=1;stage<=3;++stage) {
    std::uint8_t bytes[28]{};Packet decoded{};
    const Packet original{0x12345678,static_cast<std::uint8_t>(species),static_cast<std::uint8_t>(stage)};
    check(encode(original,bytes,sizeof(bytes))&&bytes[21]==1&&bytes[22]==species&&bytes[23]==stage,"every species growth form keeps protocol1 and original field offsets");
    check(parse(bytes,sizeof(bytes),decoded)&&decoded.token==original.token&&decoded.species==species&&decoded.stage==stage,"every species including Wishmane round trips unchanged");
  }
  Tracker wishmane;wishmane.init(1);wishmane.setEnabled(true);Greeting greeting{};
  check(!wishmane.observe({2,19,3},0)&&!wishmane.poll(greeting,0),"Wishmane still needs two separated sightings");
  check(wishmane.observe({2,19,3},750)&&wishmane.poll(greeting,750)&&greeting.species==19&&greeting.stage==3,"Wishmane produces its own cosmetic greeting");
  check(!wishmane.observe({2,19,3},1500)&&!wishmane.poll(greeting,1500),"Wishmane obeys existing cooldown");
  check(!wishmane.observe({2,19,3},60750)&&wishmane.observe({2,19,3},61500)&&wishmane.poll(greeting,61500),"Wishmane re-confirms after a long gap and full cooldown");
  check(!wishmane.observe({3,kSpeciesCount,1},70000)&&!wishmane.observe({3,kSpeciesCount,1},70750)&&!wishmane.poll(greeting,70750),"unknown species remains invalid after two sightings");
}
void cooldownChecks() {
  Tracker t;t.init(1);Greeting g{};const Packet p{2,13,2};
  check(!t.observe(p,0)&&!t.poll(g,0),"disabled tracker ignores peers");
  t.setEnabled(true);
  check(!t.observe({1,0,1},0),"own boot token ignored");
  check(!t.observe({2,kSpeciesCount,1},0),"invalid peer catalog ignored");
  check(!t.observe(p,0)&&!t.poll(g,0),"one sighting never greets");
  check(!t.observe(p,100),"same burst does not count twice");
  check(t.observe(p,750)&&t.poll(g,750),"two separated sightings greet once");
  check(g.species==13&&g.stage==2&&!t.poll(g,750),"public greeting has only pet data and is consumed once");
  for(unsigned time=1000;time<60000;time+=750)check(!t.observe(p,time),"repeated advertisements cannot bypass60 second cooldown");
  check(t.observe(p,60750)&&t.poll(g,60750),"same peer may greet after full cooldown");
  t.setEnabled(false);t.setEnabled(true);
  check(!t.observe(p,61000)&&!t.observe(p,61750),"off/on retains cooldown");
  check(!t.observe(p,60000),"backwards observation time rejected");
  Tracker fresh;fresh.init(1);fresh.setEnabled(true);
  check(!fresh.observe(p,0)&&!fresh.observe(p,40000),"distant isolated sightings are not one encounter");
  check(fresh.observe(p,40750),"fresh second sighting confirms presence");
  check(!fresh.poll(g,100751),"stale queued greeting expires instead of interrupting later play");
  fresh.setEnabled(false);check(!fresh.poll(g,100751),"disable clears pending greetings");
}
void cacheChecks() {
  Tracker t;t.init(1);t.setEnabled(true);Greeting g{};
  for(unsigned i=0;i<8;++i){const Packet p{10+i,static_cast<std::uint8_t>(i),1};const auto at=i*8000;check(!t.observe(p,at),"new peer needs confirmation");check(t.observe(p,at+750)&&t.poll(g,at+750),"bounded peer confirms at global spacing");}
  check(!t.observe({99,4,1},57500)&&!t.observe({99,4,1},58250),"ninth peer cannot evict eight protected cooldowns");
  check(!t.observe({10,0,1},58300)&&!t.observe({10,0,1},59050),"cache churn does not reset first peer cooldown");
  check(t.observe({10,0,1},64750)&&t.poll(g,64750),"expired protected entry can greet later");
  Tracker global;global.init(1);global.setEnabled(true);global.observe({10,0,1},0);global.observe({10,0,1},750);global.poll(g,750);
  global.observe({11,1,1},1000);check(!global.observe({11,1,1},1750),"different peers respect global greeting spacing");
  check(global.observe({11,1,1},8750)&&global.poll(g,8750),"confirmed second peer may greet after spacing");
  Tracker change;change.init(1);change.setEnabled(true);change.observe({12,1,1},0);
  check(!change.observe({12,1,2},750),"changing stage needs two consistent new sightings");
  check(change.observe({12,1,2},1500)&&change.poll(g,1500)&&g.stage==2,"confirmed stage update appears correctly");
}
void disabledAdapterChecks() {
  check(!hw_nearby_init(),"compiled-out adapter unavailable");
  hw_nearby_set_enabled(true);hw_nearby_set_pet(0,1);hw_nearby_greeting_t g{};
  check(!hw_nearby_enabled()&&!hw_nearby_poll(&g)&&!hw_nearby_poll(nullptr),"compiled-out adapter never claims radio support");
}
}
int main(){parserChecks();speciesChecks();cooldownChecks();cacheChecks();disabledAdapterChecks();std::printf("Hearthwild nearby: %u checks passed\n",checks);}
