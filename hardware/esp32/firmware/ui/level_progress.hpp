#pragma once
#include "hearthwild.hpp"
#include <array>
#include <cstring>
namespace hearthwild {
struct LevelNotice{EntityId id=0;char name[20]{};Stats before{},after{};SpellMask skills=0;std::uint8_t from=0,to=0,species=0,stage=0,sex=0;bool announced=false;};
struct LevelWatch{EntityId id=0;Stats values{};SpellMask skills=0;std::uint8_t level=0;};
struct LevelProgress{
 std::array<LevelWatch,kMaxMonsters> seen{};std::array<LevelNotice,kMaxMonsters> notices{};unsigned count=0;
 void seed(const State& s){for(auto& watch:seen)watch={};for(unsigned i=0;i<s.monsterCount;++i){const auto& m=s.monsters[i];seen[i]={m.id,stats(m),m.spellHistory,m.level};}}
 void pop(){if(!count)return;for(unsigned i=1;i<count;++i)notices[i-1]=notices[i];notices[--count]={};}
 bool observe(const State& s){bool changed=false;for(unsigned i=0;i<s.monsterCount;++i){const auto& m=s.monsters[i];const LevelWatch* old=nullptr;for(const auto& watch:seen)if(watch.id==m.id){old=&watch;break;}if(!old||m.level<=old->level||isEgg(m))continue;LevelNotice* notice=nullptr;for(unsigned n=0;n<count;++n)if(notices[n].id==m.id){notice=&notices[n];break;}if(!notice){if(count==notices.size())pop();notice=&notices[count++];*notice={};notice->id=m.id;notice->before=old->values;notice->from=old->level;std::memcpy(notice->name,m.nickname,sizeof(notice->name));}notice->after=stats(m);notice->to=m.level;notice->species=m.species;notice->stage=m.stage;notice->sex=m.sex;notice->skills|=m.spellHistory&~old->skills;changed=true;}seed(s);return changed;}
};
inline std::array<unsigned,6> levelStatValues(const Stats& s){return {s.hp,s.mp,s.attack,s.defense,s.magic,s.speed};}
}
