#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
State* live=nullptr;unsigned exits=0;
bool contains(lv_obj_t* o,const char* t){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),t))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(contains(lv_obj_get_child(o,i),t))return true;return false;}
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);live=&s;s.world.x=4;s.world.y=1;s.world.inTown=1;s.world.revealed[13]=s.world.visited[13]=s.world.townDiscovered[0]=1;s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);UiHooks h{};h.dispatch=[](Action a){if(a.kind==ActionKind::LeaveTown)++exits;return act(*live,a);};hw_ui_init(&s,h);g.homeTown=false;g.homeRoom=false;render();command(Command::TownTap,3,5);command(Command::Interact,0,0);assert(!exits&&s.world.inTown);
 g.player={3,5};g.pathCursor=g.pathCount;const auto before=s;command(Command::Interact,0,0);render();assert(!exits&&s.world.inTown&&g.panel==Panel::Dialogue);while(g.noticeMore){command(Command::Interact,0,0);render();}assert(contains(g.root,"B: Close")&&!contains(g.root,"A: Close")&&!contains(g.root,"A: Exit"));command(Command::Interact,0,0);assert(g.panel==Panel::Dialogue&&!exits);command(Command::Back,0,0);assert(g.panel==Panel::None&&s.world.inTown&&!exits&&!std::memcmp(&s,&before,sizeof(s)));
 g.player={3,6};command(Command::Interact,0,0);assert(!exits&&s.world.inTown);command(Command::Back,0,0);lv_tick_inc(100);hw_ui_tick();assert(exits==1&&!s.world.inTown);
 s.world.x=4;s.world.y=1;s.world.inTown=1;s.world.townDiscovered[0]=1;s.world.revealed[13]=s.world.visited[13]=1;sealState(s);g.town=-1;render();g.player={3,6};command(Command::Interact,0,0);assert(exits==1&&s.world.inTown);command(Command::Back,0,0);lv_tick_inc(100);hw_ui_tick();assert(exits==2&&!s.world.inTown);
 render();lv_obj_update_layout(g.root);bool signFound=false;for(unsigned i=0;i<lv_obj_get_child_count(g.root);++i){auto* child=lv_obj_get_child(g.root,i);if((lv_color_to_u32(lv_obj_get_style_bg_color(child,0))&0xffffff)==0x614631){assert(lv_obj_get_height(child)==34&&contains(child,"Lanternford")&&lv_obj_get_y(child)==TOP+54);signFound=true;}}assert(signFound&&!contains(g.root,"A: Enter"));lv_refr_now(d);auto* shot=std::fopen("/tmp/ew134-hud.bgra","wb");assert(shot);std::fwrite(pixels.data(),1,pixels.size(),shot);std::fclose(shot);
 for(int corner=0;corner<4;++corner){assert(corner_contains(corner,89,64,44,32));const int x=(corner&1)?87:1,y=(corner&2)?62:1;assert(!corner_contains(corner,89,64,x,y));}
 auto* top=g.headerBar;auto* left=lv_obj_get_child(top,0);assert(lv_obj_has_flag(left,LV_OBJ_FLAG_ADV_HITTEST));lv_area_t bounds{};lv_obj_get_coords(left,&bounds);lv_point_t clipped{bounds.x1+1,bounds.y1+1},inside{bounds.x1+44,bounds.y1+32};assert(!lv_obj_hit_test(left,&clipped)&&lv_obj_hit_test(left,&inside));
 // Check the bitmap outline itself: white foreground, black halo, no box or hit target.
 auto* parent=box(g.root,0,TOP,368,64,0xffffff);auto* foreground=hud_label(parent,"11:59 PM",8,8,160);lv_obj_update_layout(parent);assert(lv_obj_get_child_count(parent)==5&&lv_obj_get_style_text_font(foreground,0)==&lv_font_montserrat_18);for(unsigned i=0;i<5;++i){auto* o=lv_obj_get_child(parent,i);assert(lv_obj_get_style_bg_opa(o,0)==LV_OPA_TRANSP&&!lv_obj_has_flag(o,LV_OBJ_FLAG_CLICKABLE));assert((lv_color_to_u32(lv_obj_get_style_text_color(o,0))&0xffffff)==(i==4?0xffffffu:0u));assert(lv_obj_get_height(o)<=24);}
 lv_refr_now(d);assert(validateState(s));puts("PASS entrance NPC never exits on A, walking cannot trigger early exit, final dialogue only closes on B, town gate uses B, high-contrast 18px transparent outlined HUD");
}
