#include "../runtime/town_routes.hpp"
#include <cstdio>
#include <algorithm>
#include <cassert>
int main(){setbuf(stdout,nullptr);unsigned failures=0,maxPath=0;for(unsigned t=0;t<3;++t)for(bool side:{false,true})for(bool mixed:{false,true}){
 const auto&r=hw::townRoute(t,side);for(int origin=0;origin<224;++origin){if(!hw::townRouteWalkable(t,side,origin%16,origin/16,mixed,side))continue;int dist[224];std::fill(dist,dist+224,-1);int queue[224],head=0,tail=0;hw::TownPoint start{origin%16,origin/16};
 if(!hw::townRouteWalkable(t,side,start.x,start.y,mixed,side)){std::printf("BLOCKED ENTRY %u/%u (%d,%d)\n",t,side,start.x,start.y);++failures;continue;}
 queue[tail++]=start.y*16+start.x;dist[queue[0]]=0;const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};while(head<tail){int p=queue[head++];for(unsigned d=0;d<4;++d){int x=p%16+dx[d],y=p/16+dy[d];if(!hw::townRouteWalkable(t,side,x,y,mixed,side)||dist[y*16+x]>=0)continue;dist[y*16+x]=dist[p]+1;maxPath=std::max(maxPath,unsigned(dist[p]+1));queue[tail++]=y*16+x;}}
 auto check=[&](hw::TownPoint p,const char* name){if(p.x<0||p.x>15||p.y<0||p.y>13||dist[p.y*16+p.x]<0){std::printf("UNREACHABLE %u/%u mixed%u %s (%d,%d) from(%d,%d)\n",t,side,mixed,name,p.x,p.y,start.x,start.y);++failures;}};
 check(r.entry,"exit/entry");check(r.gateApproach,"passage approach");for(unsigned i=0;i<4;++i)if(!side||i==2)check(r.buildings[i].approach,"building");if(side)check(r.hall.approach,"hall");check(r.gateApproach,"passage");for(auto p:r.npcApproaches)check(p,"NPC");if(mixed)check(r.visitorApproach,"visitor");if(side)check(r.guardianApproach,"guardian");if(!side&&t>0)check(r.wreck.approach,"wreck");if(!side&&t==2)check(r.shrine.approach,"shrine");
 }}
 std::printf("Town routes: %u errors, max entry path %u steps\n",failures,maxPath);assert(!failures);assert(maxPath<49);return 0;}
