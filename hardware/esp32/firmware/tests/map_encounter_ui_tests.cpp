#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 State results[2];unsigned fights=0,finds=0;
 for(unsigned seed=1;seed<=12;++seed)for(unsigned map=0;map<2;++map){
  auto s=createGame(seed,21*60);s.settings.setupComplete=1;s.world.x=3;s.world.y=4;s.world.direction=0;s.world.inTown=s.world.camp=0;s.world.revealed[39]=s.world.visited[39]=1;s.encounterPacing=0xb000|200;s.completedEncounters=seed<=3?0:3;
  for(unsigned i=0;i<s.partyCount;++i){s.monsters[s.party[i]].sleeping=0;s.monsters[s.party[i]].growthShownStage=s.monsters[s.party[i]].stage;}
  sealState(s);hw_ui_init(&s,{});if(map)open(Panel::Map);render();assert(bool(g.mapViewport)==bool(map));
  for(unsigned steps=1;steps<=200;++steps){auto r=addSteps(s,1);assert(r);hw_ui_result(r);lv_tick_inc(20);hw_ui_tick();
   if(steps<200){assert(!(r.events&Encounter)&&s.battle.phase==BattlePhase::None&&s.event.type==EncounterType::None);if(map)assert(g.panel==Panel::Map&&g.mapViewport);}
   else{assert(r.events&Encounter);assert(!g.mapViewport&&validateState(s));
    if(s.battle.phase!=BattlePhase::None){assert(g.panel==Panel::None&&g.enemySprite);++fights;}
    else{assert(s.event.type!=EncounterType::None&&g.panel==Panel::Event);++finds;}
   }
  }
  assert(s.totalSteps==200);results[map]=s;if(map)assert(!std::memcmp(&results[0],&results[1],sizeof(s)));
 }
 auto north=createGame(17,21*60);north.settings.setupComplete=1;north.monsters[0].growthShownStage=north.monsters[0].stage;sealState(north);hw_ui_init(&north,{});open(Panel::Map);render();unsigned northEncounter=0;
 for(unsigned n=1;n<=300;++n){const auto r=addSteps(north,1);assert(r);hw_ui_result(r);lv_tick_inc(20);hw_ui_tick();if(r.events&Encounter){northEncounter=n;break;}assert(g.panel==Panel::Map&&g.mapViewport&&north.battle.phase==BattlePhase::None);}
 assert(northEncounter>=150&&northEncounter<=300&&north.battle.phase==BattlePhase::Waiting&&g.panel==Panel::None&&!g.mapViewport&&g.enemySprite&&validateState(north));
 north.battle.phase=BattlePhase::Won;north.battle.enemyHp=0;sealState(north);hw_ui_tick();lv_tick_inc(1700);hw_ui_tick();assert(north.battle.phase==BattlePhase::None&&north.battle.recruitmentTried);
 assert(fights&&finds);std::printf("PASS map/adventure identical 200-step outcomes for 12 night walks; %u battle screens and %u noncombat events interrupt map, no hidden overlay, valid saves\n",fights,finds);
}
