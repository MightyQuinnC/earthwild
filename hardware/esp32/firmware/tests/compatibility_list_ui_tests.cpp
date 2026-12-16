#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
bool text(lv_obj_t* o,const char* s){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),s))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(text(lv_obj_get_child(o,i),s))return true;return false;}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsterCount=5;
 const char* names[]={"Selected","Low","High","Same","Zero"};
 for(unsigned i=0;i<5;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=i+1;s.monsters[i].sex=i==3?0:1;std::snprintf(s.monsters[i].nickname,20,"%s",names[i]);}
 s.monsters[0].sex=0;sealState(s);const auto before=s;
 UiHooks hooks{};hooks.pair_compatibility=[](EntityId,EntityId b)->unsigned{return b==2?20:b==3?90:b==4?100:0;};hw_ui_init(&s,hooks);
 command(Command::CompatibilityOpen,0,0);render();assert(g.panel==Panel::CompatibilityList);
 assert(text(g.body,"High *")&&text(g.body,"Low *")&&!text(g.body,"Same")&&!text(g.body,"Zero"));
 auto* first=lv_obj_get_child(g.body,1);auto* second=lv_obj_get_child(g.body,2);assert(text(first,"High")&&text(second,"Low"));
 command(Command::CompatibilitySelect,2,0);render();assert(g.panel==Panel::Pair&&!text(g.body,"Gift"));
 command(Command::Back,0,0);render();assert(g.panel==Panel::CompatibilityList);assert(!std::memcmp(&before,&s,sizeof(s)));
 puts("PASS opposite-sex nonzero compatibility sorted descending, juvenile asterisk, read-only save preservation");}
