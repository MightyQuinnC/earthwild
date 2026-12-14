#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
bool link=false,nearby=true;
lv_obj_t* text(lv_obj_t* o,const char* value){if(lv_obj_check_type(o,&lv_label_class)&&!std::strcmp(lv_label_get_text(o),value))return o;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(auto* r=text(lv_obj_get_child(o,i),value))return r;return nullptr;}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;s.monsters[0].hp=1;s.monsters[0].mp=0;s.inventory.medicine=2;s.world.x=4;s.world.y=5;s.world.revealed[49]=s.world.visited[49]=1;sealState(s);assert(validateState(s));UiHooks h{};h.link_owned=[](){return link;};h.nearby_enabled=[](){return nearby;};h.nearby_enable=[](bool value){nearby=value;};h.device_info=[](){return "Board information";};hw_ui_init(&s,h);const auto before=s;assert(!hw_ui_nearby_greeting(1,1));
 open(Panel::Settings);g.settingsPage=3;render();assert(text(g.root,"Device information")&&!text(g.root,"Nearby players"));open(Panel::Diagnostics);render();assert(text(g.root,"Board information")&&!text(g.root,"+300")&&!text(g.root,"+1,200")&&!text(g.root,"Walking test"));
 for(unsigned i=0;i<5;++i)command(Command::DeveloperNearby,0,0);render();assert(g.panel==Panel::Nearby&&text(g.root,"End session"));command(Command::Nearby,0,0);render();assert(!nearby&&text(g.root,"Start session"));assert(!std::memcmp(&s,&before,sizeof(s)));
 g.developerNearby=false;close();open(Panel::Bag);render();assert(!text(g.root,"Link"));command(Command::LinkOpen,0,0);assert(g.panel==Panel::Bag);
 link=true;render();assert(text(g.root,"Link"));command(Command::LinkOpen,0,0);render();assert(g.panel==Panel::Nearby&&!text(g.root,"Delete"));
 open(Panel::BagGive);g.bagItem=4;render();assert(text(g.root,s.monsters[0].nickname));assert(item_fit(0)>=0);s.monsters[0].hp=0;assert(item_fit(0)<0);g.bagItem=5;assert(item_fit(0)<0);
 puts("PASS no production test walking, secret version-tap Nearby test, explicit ON/OFF, Link-only access and non-deletable bag entry, field-party recovery targets");}
