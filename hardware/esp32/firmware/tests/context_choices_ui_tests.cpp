#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
using namespace hearthwild;
int main(){
 auto s=createGame(17,720);g.s=&s;g.hooks.cook_home=[](unsigned)->Result{return {};};
 s.inventory.food=0;s.inventory.wood=0;s.inventory.dust=0;s.inventory.treats[0]=0;
 assert(!recipe_ready(0)&&!recipe_ready(1)&&!recipe_ready(2));
 s.inventory.wood=1;s.inventory.treats[0]=1;assert(recipe_ready(0)&&!recipe_ready(1)&&!recipe_ready(2));
 s.inventory.food=60000;assert(!recipe_ready(0)&&!recipe_ready(1));
 s.monsterCount=3;s.partyCount=3;s.party[0]=0;s.party[1]=1;s.party[2]=2;
 for(unsigned i=0;i<3;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=i+1;s.monsters[i].stage=3;s.monsters[i].sex=i?1:0;s.monsters[i].sleeping=0;s.monsters[i].hibernating=0;s.monsters[i].bred=0;s.monsters[i].partnerId=0;}
 s.lineageCount=3;for(unsigned i=0;i<3;++i)s.lineage[i]={i+1,0,0,0};s.nextMonsterId=4;s.archiveHead={};g.choosingMate=false;
 assert(breed_choice(0)&&breed_choice(1));s.monsters[1].bred=1;s.monsters[2].sleeping=1;assert(!breed_choice(0)&&!breed_choice(1));
 s.monsters[1].bred=0;g.parentA=0;g.choosingMate=true;assert(!breed_choice(0)&&breed_choice(1)&&!breed_choice(2));
 s.archiveHead.sequence=1;assert(!breed_choice(1));g.hooks.family_related=[](EntityId,EntityId,bool& kin){kin=false;return ArchiveStatus::Ok;};assert(breed_choice(1));
 const auto before=s;for(unsigned i=0;i<3;++i)breed_choice(i);assert(!std::memcmp(&s,&before,sizeof(s)));
 s.inventory.food=2;g.bagItem=0;s.monsters[0].hunger=0;s.monsters[1].hunger=80;s.monsters[2].sleeping=0;s.monsters[2].hunger=20;
 assert(item_fit(0)<0&&item_fit(1)>item_fit(2));s.partyCount=1;assert(item_fit(1)<0);s.partyCount=3;
 g.bagItem=4;s.inventory.medicine=2;s.monsters[0].hp=0;s.monsters[1].hp=stats(s.monsters[1]).hp;s.monsters[2].hp=1;
 assert(item_fit(0)<0&&item_fit(1)<0&&item_fit(2)>=0);
 g.bagItem=11;s.inventory.revivals=2;assert(item_fit(0)>=0&&item_fit(1)<0);
 g.pendingItem=3;assert(battle_item_fit(3,0)<0&&battle_item_fit(3,1)<0&&battle_item_fit(3,2)>=0);
 assert(battle_item_fit(5,0)>=0&&battle_item_fit(5,1)<0);
 puts("PASS eligible recipe/capacity filtering, mate eligibility and unavailable family records, read-only selection, party-only item targets and need ranking");
}
