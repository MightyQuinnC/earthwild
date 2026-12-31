#include "../runtime/item_catalog.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <new>
using namespace hw;using namespace hearthwild;
static bool denyStateSnapshot=false;
void* operator new(std::size_t n,const std::nothrow_t&)noexcept{if(denyStateSnapshot&&n==sizeof(State))return nullptr;return std::malloc(n);}
void operator delete(void* p,const std::nothrow_t&)noexcept{std::free(p);}
static void fixtureSpecies(State& s,unsigned resident,unsigned species){
 auto& m=s.monsters[resident];const unsigned previous=m.species;if(s.ownedSpecies[previous])--s.ownedSpecies[previous];m.species=species;s.catalog[species]=1;++s.ownedSpecies[species];
 m.activeCount=m.passiveCount=0;m.spellHistory=m.pendingSpells=m.naturalHistory=m.naturalSpells=0;
 std::uint8_t planned[kNaturalSpellLimit]{};naturalSpellPlan(species,planned);for(unsigned i=0;i<kNaturalSpellLimit;++i)m.naturalLearnLevels[i]=spellDefinition(planned[i]).minLearnLevel;
 std::snprintf(m.nickname,sizeof(m.nickname),"%s",kSpecies[species].name);m.hp=m.sleepStartHp=stats(m).hp;m.mp=m.sleepStartMp=stats(m).mp;
}
static State ridingFixture(bool waterPartner=false){
 auto s=createGame(17,720);s.settings.setupComplete=1;s.interactUntilSecond=0;fixtureSpecies(s,0,6);s.monsters[0].growthShownStage=s.monsters[0].stage;
 if(waterPartner){auto& m=s.monsters[1];m=s.monsters[0];m.id=m.lineageId=s.nextMonsterId++;s.lineage[s.lineageCount++]={m.id,0,0,1};s.monsterCount=2;s.party[1]=1;s.partyCount=2;++s.ownedSpecies[6];fixtureSpecies(s,1,8);}
 s.world.direction=unsigned(Direction::South);s.encounterPacing=0xb000|600;sealState(s);assert(validateState(s));return s;
}

static State ready(){auto s=createGame(17,720);s.settings.setupComplete=1;sealState(s);return s;}
int main(){
 // Every ongoing consumable shares one of four physical-step counters.
 for(unsigned item=8;item<=13;++item){auto s=ready();PlatformProfile p{};p.catalogItems[item]=2;const unsigned type=item==8?0:(item==9||item==12)?1:(item==10||item==13)?2:3;
  assert(!catalogBoostSeen(p,type)&&!catalogBoostSteps(p,type));assert(catalogUse(s,p,item));assert(p.catalogItems[item]==1&&catalogBoostSteps(p,type)==1200&&catalogBoostSeen(p,type));
  assert(catalogAddSteps(s,p,783,nullptr,true)&&catalogBoostSteps(p,type)==417);assert(catalogUse(s,p,item)&&!p.catalogItems[item]&&catalogBoostSteps(p,type)==1200);
  auto before=p;assert(advanceTime(s,840,7200));assert(!std::memcmp(&p,&before,sizeof(p))&&catalogBoostActive(p,s,type));
  assert(catalogAddSteps(s,p,1199,nullptr,true)&&catalogBoostSteps(p,type)==1&&catalogBoostActive(p,s,type));assert(catalogAddSteps(s,p,1,nullptr,true)&&!catalogBoostSteps(p,type)&&!catalogBoostActive(p,s,type)&&catalogBoostSeen(p,type));
  std::vector<unsigned char> raw;PlatformProfile restored{};assert(encodePlatformProfile(p,raw)&&raw.size()==280&&raw[4]==11);assert(decodePlatformProfile(raw.data(),raw.size(),restored)&&catalogBoostSeen(restored,type)&&!catalogBoostSteps(restored,type));
 }
 // Two item names for the same effect refresh, rather than stack; Quiet Mist replaces encounter boosts.
 auto s=ready();PlatformProfile p{};for(unsigned item=8;item<=14;++item)p.catalogItems[item]=3;
 assert(catalogUse(s,p,9)&&p.lureSteps==1200);assert(catalogAddSteps(s,p,100,nullptr,true)&&p.lureSteps==1100);assert(catalogUse(s,p,12)&&p.lureSteps==1200);
 assert(catalogUse(s,p,11)&&!p.lureSteps&&p.quietMistSteps==1200&&catalogEncounterRate(p,s)==50&&catalogBoostSeen(p,1));assert(catalogUse(s,p,9)&&p.lureSteps==1200&&!p.quietMistSteps&&catalogBoostSeen(p,3));
 assert(catalogUse(s,p,10)&&p.xpSteps==1200);assert(catalogAddSteps(s,p,41,nullptr,true)&&p.xpSteps==1159);assert(catalogUse(s,p,13)&&p.xpSteps==1200);
 // Batched and single physical inputs agree through expiry, including doubled credited steps and XP.
 auto batch=ready();PlatformProfile bp{};bp.catalogItems[8]=bp.catalogItems[12]=bp.catalogItems[13]=1;assert(catalogUse(batch,bp,8)&&catalogUse(batch,bp,12)&&catalogUse(batch,bp,13));auto single=batch;auto sp=bp;
 assert(catalogAddSteps(batch,bp,1201,nullptr,true));for(unsigned i=0;i<1201;++i)assert(catalogAddSteps(single,sp,1,nullptr,true));assert(batch.totalSteps==2401&&batch.totalSteps==single.totalSteps&&!std::memcmp(&batch,&single,sizeof(batch)));
 std::vector<unsigned char>x,y;assert(encodePlatformProfile(bp,x)&&encodePlatformProfile(sp,y)&&x==y);assert(!bp.stepCharmSteps&&!bp.lureSteps&&!bp.xpSteps&&bp.boostSeen==7);
 // A final single physical step is doubled before expiry; the following step is ordinary.
 auto final=ready();PlatformProfile fp{};fp.stepCharmSteps=fp.lureSteps=fp.xpSteps=1;assert(catalogAddSteps(final,fp,2,nullptr,true)&&final.totalSteps==3&&!fp.stepCharmSteps&&!fp.lureSteps&&!fp.xpSteps);
 // Quiet Mist follows the same raw-step budget and batch parity alongside the other independent effects.
 auto quiet=ready();PlatformProfile qp{};qp.stepCharmSteps=qp.xpSteps=qp.quietMistSteps=7;auto quietSingle=quiet;auto qs=qp;assert(catalogAddSteps(quiet,qp,9,nullptr,true));for(unsigned i=0;i<9;++i)assert(catalogAddSteps(quietSingle,qs,1,nullptr,true));assert(!std::memcmp(&quiet,&quietSingle,sizeof(quiet))&&!qp.quietMistSteps);
 // No accepted movement means no expenditure; rejected/zero inputs leave both snapshots alone.
 auto stopped=ready();PlatformProfile tp{};tp.stepCharmSteps=tp.lureSteps=tp.xpSteps=1200;stopped.monsters[stopped.party[0]].sleeping=1;sealState(stopped);const auto original=stopped;const auto profile=tp;
 assert(catalogAddSteps(stopped,tp,10,nullptr,true)&&stopped.totalSteps==original.totalSteps&&!std::memcmp(&tp,&profile,sizeof(tp)));assert(catalogAddSteps(stopped,tp,0));assert(!catalogAddSteps(stopped,tp,2000001)&&!std::memcmp(&stopped,&original,sizeof(stopped))&&!std::memcmp(&tp,&profile,sizeof(tp)));
 // The existing partial balances survive persistence exactly, and invalid packets do not replace output.
 p.lureSteps=619;p.xpSteps=517;p.quietMistSteps=0;assert(encodePlatformProfile(p,x)&&x.size()==280);PlatformProfile loaded{};assert(decodePlatformProfile(x.data(),x.size(),loaded)&&loaded.lureSteps==619&&loaded.xpSteps==517&&loaded.catalogItems[14]==3);const auto good=loaded;x[271]^=1;assert(!decodePlatformProfile(x.data(),x.size(),loaded)&&!std::memcmp(&loaded,&good,sizeof(loaded)));
 // Only an actually mounted Coalcoat doubles map distance; accepted steps and XP are not doubled.
 auto fast=ridingFixture();PlatformProfile fastProfile{};fastProfile.rideMonsterId=fast.monsters[0].id;auto normal=ridingFixture();PlatformProfile normalProfile{};
 assert(activeRideSpeed(fast,fastProfile)==2&&activeRideSpeed(normal,normalProfile)==1);const auto initialXp=fast.monsters[0].xp;
 assert(catalogAddSteps(fast,fastProfile,150)&&fast.world.x==4&&fast.world.y==5&&fast.world.stepRemainder==0&&fast.totalSteps==150&&fast.monsters[0].xp==initialXp);
 assert(catalogAddSteps(normal,normalProfile,150)&&normal.world.x==4&&normal.world.y==4&&normal.world.stepRemainder==150&&normal.totalSteps==150&&normal.monsters[0].xp==initialXp);
 assert(catalogAddSteps(fast,fastProfile,150)&&fast.world.y==6&&fast.totalSteps==300);assert(catalogAddSteps(normal,normalProfile,150)&&normal.world.y==5&&normal.totalSteps==300&&fast.monsters[0].xp==normal.monsters[0].xp);
 // Other mounts retain normal speed, and riding by itself needs no State snapshot allocation.
 auto slow=ridingFixture();fixtureSpecies(slow,0,8);sealState(slow);PlatformProfile slowProfile{};slowProfile.rideMonsterId=slow.monsters[0].id;assert(activeRideSpeed(slow,slowProfile)==1);denyStateSnapshot=true;assert(catalogAddSteps(slow,slowProfile,300)&&slow.world.y==5);auto noSnapshot=ridingFixture();PlatformProfile ns{};ns.rideMonsterId=noSnapshot.monsters[0].id;assert(catalogAddSteps(noSnapshot,ns,150)&&noSnapshot.world.y==5);denyStateSnapshot=false;
 // Arrival at open water switches the selected fast mount to a suitable slower carrier.
 auto shore=ridingFixture(true);shore.world.x=4;shore.world.y=7;shore.world.visited[67]=shore.world.revealed[67]=1;sealState(shore);PlatformProfile shoreProfile{};shoreProfile.rideMonsterId=shore.monsters[0].id;
 assert(activeRideSpeed(shore,shoreProfile)==2);assert(catalogAddSteps(shore,shoreProfile,150)&&shore.world.x==4&&shore.world.y==8&&activeRideSpeed(shore,shoreProfile)==1);const auto atWater=shore.totalSteps;assert(catalogAddSteps(shore,shoreProfile,299)&&shore.world.x==4&&shore.world.y==8);assert(catalogAddSteps(shore,shoreProfile,1)&&shore.world.x==3&&shore.world.y==8&&shore.totalSteps==atWater+300);
 // One sensor batch and per-step delivery agree across terrain switches, encounters, and boost expiry.
 auto mountedBatch=ridingFixture(true);mountedBatch.world.x=4;mountedBatch.world.y=7;mountedBatch.world.visited[67]=mountedBatch.world.revealed[67]=1;sealState(mountedBatch);PlatformProfile mb{};mb.rideMonsterId=mountedBatch.monsters[0].id;mb.stepCharmSteps=mb.lureSteps=mb.xpSteps=1200;auto mountedSingle=mountedBatch;auto ms=mb;
 assert(catalogAddSteps(mountedBatch,mb,1201));for(unsigned i=0;i<1201;++i)assert(catalogAddSteps(mountedSingle,ms,1));assert(!std::memcmp(&mountedBatch,&mountedSingle,sizeof(mountedBatch))&&mountedBatch.totalSteps==2401&&!mb.stepCharmSteps&&!mb.lureSteps&&!mb.xpSteps);assert(encodePlatformProfile(mb,x)&&encodePlatformProfile(ms,y)&&x==y&&mb.rideMonsterId==ms.rideMonsterId&&validateState(mountedBatch));
 // Party recovery and affection are unaffected by the boost conversion.
 auto& m=s.monsters[0];m.hp=1;m.mp=0;m.hunger=m.playNeed=90;m.cleanliness=5;m.awakeHungerMinutes=m.awakePlayMinutes=0x8000;auto love=m.bond;sealState(s);assert(catalogUse(s,p,14,0));auto care=careMeters(m);assert(m.hp==stats(m).hp&&m.mp==stats(m).mp&&care.hunger==100&&care.play==100&&care.talking==100&&care.walking==100&&care.bath==100&&m.bond==love&&validateState(s));
 puts("PASS all six 1200-physical-step consumables, no idle expiry, refresh/shared effects, exact final step, multiplier independence, batch parity, sleeping/rejection preservation, persistent grey/ever-used markers, actual mounted map-only speed, terrain fallback, no ride-only allocation and existing recovery");
}
