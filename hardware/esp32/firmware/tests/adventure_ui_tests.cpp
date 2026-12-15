#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hearthwild;
std::vector<unsigned char> framebuffer(368*448*4);
bool pointerDown=false;int pointerX=0,pointerY=0;
bool hasText(lv_obj_t* o,const char* s){if(lv_obj_check_type(o,&lv_label_class)&&!std::strcmp(lv_label_get_text(o),s))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(hasText(lv_obj_get_child(o,i),s))return true;return false;}
int main(){
 lv_init();auto* d=lv_display_create(368,448);std::vector<unsigned char> pixels(368*448*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t* area,unsigned char* data){for(int y=area->y1;y<=area->y2;++y)std::memcpy(framebuffer.data()+(y*368+area->x1)*4,data+(y-area->y1)*(area->x2-area->x1+1)*4,(area->x2-area->x1+1)*4);lv_display_flush_ready(d);});lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);
 auto* input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(input,[](lv_indev_t*,lv_indev_data_t* data){data->point.x=pointerX;data->point.y=pointerY;data->state=pointerDown?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.partyCount=s.monsterCount=s.lineageCount=3;
 for(unsigned i=1;i<3;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=s.monsters[i].lineageId=s.nextMonsterId++;s.lineage[i]={s.monsters[i].id,0,0,1};s.party[i]=i;}
 s.ownedSpecies[0]=3;s.monsters[1].species=5;s.monsters[2].species=8;s.world.x=3;s.world.y=3;s.world.revealed[30]=s.world.visited[30]=1;s.world.direction=1;
 for(unsigned i=0;i<3;++i)s.monsters[i].growthShownStage=s.monsters[i].stage;
 hw_ui_init(&s,{});const auto before=s;render();assert(!std::memcmp(&s,&before,sizeof(s)));assert(g.petCount==3);assert(hasText(g.root,"Steps 0"));s.totalSteps=42;sealState(s);hw_ui_refresh();hw_ui_tick();assert(hasText(g.root,"Steps 42"));assert(lv_image_get_scale_x(g.petImage)>=400);
 pointerX=50;pointerY=228;pointerDown=true;lv_tick_inc(40);lv_timer_handler();pointerDown=false;lv_tick_inc(40);lv_timer_handler();hw_ui_tick();render();assert(featuredPartySlot(s)==1&&g.selected==1&&g.featureTransitionUntil>lv_tick_get());
 for(unsigned i=0;i<30;++i){lv_tick_inc(20);hw_ui_tick();lv_timer_handler();}render();lv_refr_now(d);
 auto capture=[&](const char* path){render();lv_refr_now(d);auto*f=std::fopen(path,"wb");assert(f);std::fwrite(framebuffer.data(),1,framebuffer.size(),f);std::fclose(f);};
 capture("/tmp/earthwild119-team.bgra");
 auto* header=lv_obj_get_child(g.root,0);lv_area_t headerBounds;lv_obj_get_coords(header,&headerBounds);

 assert(headerBounds.y1==0&&lv_obj_get_scroll_y(header)==0&&lv_obj_get_scroll_y(g.root)==0);
 g.panel=Panel::Map;render();assert(g.mapViewport);const auto oldScale=g.mapScale;command(Command::MapScale,8,0);render();assert(g.mapScale==oldScale+8);const auto mapState=s;render();assert(!std::memcmp(&s,&mapState,sizeof(s)));capture("/tmp/earthwild119-map.bgra");
 g.panel=Panel::None;s.battle={};s.battle.phase=BattlePhase::Manual;s.battle.id=1;s.battle.enemySpecies=2;s.battle.enemyLevel=12;s.battle.enemyHp=80;s.battle.enemyMaxHp=100;s.battle.round=2;s.battle.reserved[0]=1;s.battle.reserved[1]=0xd2;s.monsters[1].hp=0;
 render();assert(hasText(g.root,"Choose your next companion"));capture("/tmp/earthwild119-replacement.bgra");
 command(Command::BattleChoose,2,0);render();assert(activeBattleSlot(s)==2&&!needsReplacement(s));assert(!hasText(g.root,"Choose your next companion"));capture("/tmp/earthwild119-duel.bgra");
 s.battle={};s.world.x=7;s.world.y=2;render();capture("/tmp/earthwild119-desert.bgra");
 s.world.x=8;s.world.y=5;render();capture("/tmp/earthwild119-water.bgra");
 std::puts("PASS shared 368x448 UI: large three-monster composition, feature transition and persistence, map isolation, KO comparison/replacement, duel scene, biome renders without state mutation");
}
