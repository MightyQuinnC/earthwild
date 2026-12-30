#include "../core/hearthwild.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
using namespace hearthwild;
bool oldRoad(unsigned x,unsigned y){return x==4||y==4||(y==1&&x>=4&&x<=7)||(y==7&&x>=2&&x<=7)||(x==1&&y>=2&&y<=5);}
TrailLand oldLand(unsigned x,unsigned y){if((x==4&&(y==1||y==4))||(x==7&&y==4)||(x==2&&y==7)){return TrailLand::Town;}if((x==7&&y==7)||(x==8&&y>=4)){return TrailLand::Water;}const auto h=tileHabitat(x,y);return h==1?(x==8?TrailLand::Mountain:TrailLand::Desert):h==2?TrailLand::Mountain:h==0&&((x+y)%3)?TrailLand::Forest:TrailLand::Meadow;}
bool oldAccess(const State&s,unsigned x,unsigned y){if(x==2&&y==7&&(!s.world.guardianDefeated[0]||!s.world.guardianDefeated[1])){return false;}if(oldRoad(x,y)||(x==1&&y==2)||(x==7&&y==7)){return true;}auto land=oldLand(x,y);if(land==TrailLand::Meadow||land==TrailLand::Forest||land==TrailLand::Town){return true;}auto required=land==TrailLand::Desert?Family::Ember:Family::Gear;for(unsigned n=0;n<s.partyCount;++n){if(kSpecies[s.monsters[s.party[n]].species].family==required){return true;}}return false;}
int main(){unsigned checks=0;for(unsigned mask=0;mask<8;++mask)for(unsigned species:{0u,5u,8u,10u}){
 auto s=createGame(17,720);s.monsters[0].species=species;for(unsigned n=0;n<3;++n){s.world.guardianDefeated[n]=(mask>>n)&1;}s.world.x=2;s.world.y=7;s.world.inTown=1;for(unsigned n=0;n<81;++n){s.world.revealed[n]=n%2;s.world.visited[n]=n%3==0;}sealState(s);const auto before=s;
 for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x){assert(canEnterTile(s,x,y)==oldAccess(s,x,y));++checks;}
 assert(!std::memcmp(&before,&s,sizeof(s)));
 }
 assert(trailLand(2,7)==TrailLand::Town);for(unsigned x=0;x<9;++x){assert(trailLand(x,8)==TrailLand::Water);}bool seen[81]{};unsigned queue[81],head=0,tail=0;queue[tail++]=8*9+2;seen[queue[0]]=true;while(head<tail){auto n=queue[head++];const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};for(unsigned d=0;d<4;++d){int x=n%9+dx[d],y=n/9+dy[d];if(x<0||x>8||y<0||y>8||seen[y*9+x]||trailLand(x,y)!=TrailLand::Water){continue;}seen[y*9+x]=true;queue[tail++]=y*9+x;}}
 assert(seen[4*9+8]&&seen[7*9+7]);
 printf("PASS connected sea immediately south of Mossmarket through eastern water; %u old/new walking permissions identical across every town-unlock/family case; discoveries, coordinates and saved payload unchanged\n",checks);
}
