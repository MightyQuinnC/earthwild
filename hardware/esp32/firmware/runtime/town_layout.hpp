#pragma once
#include "hearthwild.hpp"
namespace hw {
struct TownPoint {int x,y;};
inline TownPoint townBuilding(unsigned town,unsigned service){
 static constexpr TownPoint p[3][4]={{{0,0},{5,0},{0,5},{5,5}},{{0,0},{5,5},{0,5},{3,0}},{{0,0},{0,5},{5,5},{1,2}}};return p[town<3?town:0][service<4?service:0];
}
inline TownPoint townApproach(unsigned town,unsigned service){
 static constexpr TownPoint p[3][4]={{{1,2},{5,2},{1,4},{5,4}},{{1,2},{5,4},{1,4},{3,1}},{{2,1},{1,4},{5,4},{2,2}}};return p[town<3?town:0][service<4?service:0];
}
inline bool hearthPassageOpen(const hearthwild::State& s,unsigned area){return area>=1&&area<=3&&s.world.guardianDefeated[area-1];}
inline const char* hearthAreaName(unsigned area){static const char* names[]={"Hearth","North Gardens","East Makers' Lane","West Waterside"};return names[area<4?area:0];}
inline TownPoint hearthGate(unsigned area){return area==1?TownPoint{3,0}:area==2?TownPoint{6,3}:TownPoint{0,3};}
inline TownPoint hearthGateApproach(unsigned area){return area==1?TownPoint{3,1}:area==2?TownPoint{5,3}:TownPoint{1,3};}
inline TownPoint hearthReturn(unsigned area){return area==2?TownPoint{0,3}:area==3?TownPoint{6,3}:TownPoint{3,6};}
}
