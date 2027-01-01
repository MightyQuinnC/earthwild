#pragma once
#include "../core/chapter_two.hpp"
#include <cstdio>
// A synthetic extra wild companion for old all-Dewdrop migration portfolios.
// Frozen fixture bytes remain untouched; actual catchability is exercised by
// desert_salvage_tests through production combat and recruitment.
inline bool addSyntheticDuneCompanion(hearthwild::State& s){
 using namespace hearthwild;
 if(s.monsterCount>=kMaxMonsters||s.lineageCount>=kMaxLineage||!s.partyCount)return false;
 const unsigned index=s.monsterCount++;auto& m=s.monsters[index];m={};m.id=m.lineageId=s.nextMonsterId++;m.species=5;m.stage=m.growthShownStage=m.level=1;m.grade=0x80;m.bond=60;m.hunger=m.playNeed=20;m.cleanliness=80;m.careDay=s.wallMinute/1440;
 std::snprintf(m.nickname,sizeof m.nickname,"%s",kSpecies[m.species].name);std::uint8_t plan[3];naturalSpellPlan(m.species,plan);for(unsigned i=0;i<3;++i)m.naturalLearnLevels[i]=spellDefinition(plan[i]).minLearnLevel;naturalPassivePlan(m.species,m.passives);m.passiveCount=2;const auto st=stats(m);m.hp=m.sleepStartHp=st.hp;m.mp=m.sleepStartMp=st.mp;s.lineage[s.lineageCount++]={m.id,0,0,1};s.catalog[m.species]|=1;++s.ownedSpecies[m.species];chapterResidentAdded(s,index);s.party[s.partyCount-1]=index;sealState(s);return validateState(s);
}
