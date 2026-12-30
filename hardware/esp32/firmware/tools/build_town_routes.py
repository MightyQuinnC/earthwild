#!/usr/bin/env python3
"""Compile town geometry; never reads a player save or rewrites PNG masters."""
from pathlib import Path
import json
fw=Path(__file__).resolve().parents[1];root=fw.parents[2];data=json.loads((root/'assets/towns/layouts-v2.json').read_text())
def pt(p):return '{'+','.join(map(str,p))+'}'
def place(p):return '{'+','.join(str(p[k])for k in ['x','y','w','h'])+','+pt(p['approach'])+'}'
s=['#pragma once','#include "town_layout.hpp"','#include <algorithm>','#include <cstdint>','namespace hw {','struct TownPlace{int x,y,w,h;TownPoint approach;};','struct TownEdge{TownPoint a,b;};','struct TownRoute{TownPlace buildings[4],hall,wreck,shrine,passage;TownPoint npcs[2],npcApproaches[2],visitor,visitorApproach,guardian,guardianApproach,entry,gate,gateApproach;unsigned edgeCount;TownEdge edges[32];};','inline constexpr TownRoute townRoutes[]={']
for L in data['layouts']:
 assert len(L['roads'])<=32
 parts=['{'+','.join(place(v)for v in L['buildings'])+'}',place(L['hall']),place(L['wreck']),place(L['shrine']),place(L['passage']),'{'+','.join(pt(v)for v in L['npcs'])+'}','{'+','.join(pt(v)for v in L['npc_approaches'])+'}']
 parts += [pt(L[k])for k in ['visitor','visitor_approach','guardian','guardian_approach','entry','gate','gate_approach']]
 parts += [str(len(L['roads'])),'{'+','.join('{'+pt(a)+','+pt(b)+'}' for a,b in L['roads'])+'}']
 s.append('{'+','.join(parts)+'},')
s+=['};','inline const TownRoute& townRoute(unsigned town,bool monsters){return townRoutes[(town<3?town:0)*2+(monsters?1:0)];}',
'inline TownPoint townPixel(TownPoint p){return {19+p.x*22,14+p.y*22};}',
'inline float townSegmentDistance2(int x,int y,TownEdge edge){const auto a=townPixel(edge.a),b=townPixel(edge.b);const int dx=b.x-a.x,dy=b.y-a.y;const float t=std::max(0.f,std::min(1.f,float((x-a.x)*dx+(y-a.y)*dy)/float(std::max(1,dx*dx+dy*dy))));const float px=a.x+t*dx,py=a.y+t*dy;return (x-px)*(x-px)+(y-py)*(y-py);}',
'inline bool townStreet(const TownRoute& r,int x,int y){for(unsigned i=0;i<r.edgeCount;++i)if(townSegmentDistance2(x,y,r.edges[i])<=23*23)return true;return false;}',
'inline bool townInside(TownPlace r,TownPoint p){return r.w&&r.h&&p.x>=r.x&&p.x<r.x+r.w&&p.y>=r.y&&p.y<r.y+r.h;}',
'inline bool townRouteWalkable(unsigned town,bool monsters,int x,int y,bool visitor,bool guardian){if(x<0||x>=16||y<0||y>=14)return false;const auto& r=townRoute(town,monsters);const auto p=townPixel({x,y});if(!townStreet(r,p.x,p.y))return false;for(unsigned i=0;i<4;++i)if((!monsters||(i==2&&town==0))&&townInside(r.buildings[i],p))return false;if((monsters&&townInside(r.hall,p))||townInside(r.wreck,p)||townInside(r.shrine,p))return false;for(auto n:r.npcs)if(n.x==x&&n.y==y)return false;if(visitor&&r.visitor.x==x&&r.visitor.y==y)return false;if(guardian&&r.guardian.x==x&&r.guardian.y==y)return false;return true;}',
'}']
(fw/'runtime/town_routes.hpp').write_text('\n'.join(s)+'\n');print('Generated six explicit winding-town route plans')
