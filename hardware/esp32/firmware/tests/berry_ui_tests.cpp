#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hearthwild;
bool down=false;int px=0,py=0;
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto*input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(input,[](lv_indev_t*,lv_indev_data_t*p){p->point.x=px;p->point.y=py;p->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;s.monsters[0].playNeed=80;sealState(s);const auto before=s;hw_ui_init(&s,{});open(Panel::Games);command(Command::GameStart,0,0);render();lv_obj_update_layout(g.root);
 auto frame=[](){lv_tick_inc(40);lv_timer_handler();hw_ui_tick();};
 // A held press on B must survive several falling-berry timer frames.
 px=342;py=439;down=true;for(int i=0;i<8;++i)frame();down=false;frame();frame();assert(g.panel==Panel::Games);assert(!std::memcmp(&s,&before,sizeof(s)));
 command(Command::GameStart,0,0);render();lv_obj_update_layout(g.root);
 auto* berry=g.berryObject;assert(berry&&lv_obj_get_width(berry)==72);for(int i=0;i<4;++i)frame();assert(g.berryObject==berry); // Movement must not rebuild touch targets.
 for(unsigned score=0;score<3;++score){
   lv_obj_update_layout(g.root);lv_area_t area;lv_obj_get_coords(g.berryObject,&area);const int x=lv_obj_get_x(g.root),y=lv_obj_get_y(g.root),scale=lv_obj_get_style_transform_scale_x(g.root,0);
   px=x+((area.x1-x)+36)*scale/256;py=y+((area.y1-y)+36)*scale/256;down=true;frame();frame();down=false;frame();frame();assert(g.gameScore==int(score+1));
 }
 assert(g.panel==Panel::Care&&s.monsters[0].playNeed<before.monsters[0].playNeed);
 s.monsters[0].hunger=99;sealState(s);const auto& m=s.monsters[0];hw_ui_pet_reaction(UiPetExpression::Angry);assert(companion_mood(0)==art::Mood::Angry);
 hw_ui_pet_reaction(UiPetExpression::Happy);assert(companion_mood(0)==art::Mood::Happy);(void)m;
 command(Command::Back,0,0);render();assert(g.panel!=Panel::Berry&&g.panel!=Panel::Memory);
 const auto plays=s.monsters[0].playsToday;open(Panel::Games);command(Command::GameStart,1,0);render();
 for(unsigned value=0;value<4;++value){for(unsigned i=0;i<8;++i)if(g.memoryCards[i]==value)command(Command::GameCard,i,0);}
 assert(g.panel==Panel::Care&&s.monsters[0].playsToday==plays+1);command(Command::Back,0,0);render();assert(g.panel!=Panel::Memory&&g.panel!=Panel::Berry);
 for(unsigned i=0;i<g.historyCount;++i)assert(g.history[i].panel!=Panel::Berry&&g.history[i].panel!=Panel::Memory);
 open(Panel::Games);command(Command::GameStart,0,0);render();const auto beforeMisses=s;
 for(unsigned i=0;i<600&&g.panel==Panel::Berry;++i)frame();
 assert(g.panel==Panel::Games&&!std::memcmp(&s,&beforeMisses,sizeof(s)));command(Command::Back,0,0);assert(g.panel!=Panel::Berry&&g.panel!=Panel::Memory);
 std::puts("PASS physical scaled touch catches berries once, held B exits, berry target persists between frames, play rewards once and matching happy/angry artwork");
}
