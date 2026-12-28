#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
#include <vector>
using namespace hearthwild;
std::vector<unsigned char> frame(368*448*4);
bool text(lv_obj_t* o,const char* s){if(lv_obj_check_type(o,&lv_label_class)&&!std::strcmp(lv_label_get_text(o),s))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(text(lv_obj_get_child(o,i),s))return true;return false;}
int main(){
 lv_init();auto*d=lv_display_create(368,448);std::vector<unsigned char> pixels(frame.size());lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*a,unsigned char*p){for(int y=a->y1;y<=a->y2;++y)std::memcpy(frame.data()+(y*368+a->x1)*4,p+(y-a->y1)*(a->x2-a->x1+1)*4,(a->x2-a->x1+1)*4);lv_display_flush_ready(d);});
 // Every species and growth stage has five distinct, identically sized images.
 for(unsigned species=0;species<kSpeciesCount;++species)for(int stage=1;stage<=3;++stage){
  std::set<unsigned long long> hashes;
  for(int mood=0;mood<5;++mood){auto*im=art::monster_mood(kSpecies[species].id,stage,static_cast<art::Mood>(mood));assert(im&&im->header.w==96&&im->header.h==96&&im->data_size==96*96*3);unsigned long long h=1469598103934665603ull;unsigned opaque=0;for(unsigned p=0;p<im->data_size;++p)h=(h^im->data[p])*1099511628211ull;for(unsigned p=0;p<96*96;++p)opaque+=im->data[96*96*2+p]>128;assert(opaque>200&&opaque<8000);hashes.insert(h);}
  assert(hashes.size()==5);art::release_mood_cache();assert(art::mood_cache_frames()==0);
 }
 auto s=createGame(17,720);s.settings.setupComplete=1;s.world.x=4;s.world.y=4;s.monsterCount=s.partyCount=s.lineageCount=3;
 for(unsigned i=0;i<3;++i){if(i){s.monsters[i]=s.monsters[0];s.monsters[i].id=s.monsters[i].lineageId=s.nextMonsterId++;s.lineage[i]={s.monsters[i].id,0,0,1};}s.party[i]=i;s.monsters[i].growthShownStage=s.monsters[i].stage;s.monsters[i].hp=stats(s.monsters[i]).hp;s.monsters[i].hunger=s.monsters[i].playNeed=10;s.monsters[i].cleanliness=s.monsters[i].bond=90;}
 s.monsters[1].species=1;s.monsters[2].species=8;sealState(s);hw_ui_init(&s,{});
 const auto capture=[&](const char*path){render();lv_refr_now(d);auto*f=std::fopen(path,"wb");assert(f);std::fwrite(frame.data(),1,frame.size(),f);std::fclose(f);};
 for(unsigned mood=0;mood<5;++mood){auto&m=s.monsters[0];m.hunger=m.playNeed=10;m.cleanliness=m.bond=90;m.sleeping=0;m.hp=stats(m).hp;g.reactionUntil=0;if(mood==1)m.hunger=65;if(mood==2)m.hp=1;if(mood==3)m.hunger=95;if(mood==4)m.sleeping=1;assert(static_cast<unsigned>(companion_mood(0))==mood);sealState(s);const auto before=s;char path[80];std::snprintf(path,sizeof(path),"/tmp/earthwild122-mood-%u.bgra",mood);capture(path);assert(!std::memcmp(&s,&before,sizeof(s)));assert(!text(g.root,":)")&&!text(g.root,":(")&&!text(g.root,"Zzz"));assert(art::mood_cache_frames()<=64);}
 s.monsters[0].sleeping=0;s.monsters[0].hunger=10;sealState(s);g.panel=Panel::Map;for(unsigned cell=0;cell<81;++cell)s.world.revealed[cell]=s.world.visited[cell]=1;for(auto& discovered:s.world.townDiscovered)discovered=1;sealState(s);const auto before=s;capture("/tmp/earthwild122-map.bgra");assert(!std::memcmp(&s,&before,sizeof(s)));
 assert(landscape_at(1,2)!=Landscape::Cave&&landscape_at(1,5)!=Landscape::Cave&&landscape_at(7,1)!=Landscape::Castle&&landscape_at(4,7)!=Landscape::Dungeon);
 for(unsigned n=0;n<90;++n){g.panel=n%2?Panel::Care:Panel::None;g.selected=n%3;render();assert(art::mood_cache_frames()<=64);}lv_obj_clean(g.root);art::release_mood_cache();assert(art::mood_cache_frames()==0);
 std::puts("PASS 300 mood frames, distinct expressions, fixed 96px canvases, need/sleep selection, no emoticons, flat navigable map, unchanged state and bounded cache across 90 redraws");
}
