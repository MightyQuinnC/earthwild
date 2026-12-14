#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hearthwild;
bool safe(int x,int y){int xx=std::min(x,W-1-x),yy=std::min(y,H-1-y);if(xx>=80||yy>=80)return true;return(80-xx)*(80-xx)+(80-yy)*(80-yy)<=80*80;}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>p(410*502*4);lv_display_set_buffers(d,p.data(),nullptr,p.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;s.monsters[0].hunger=90;sealState(s);const auto original=s;UiHooks h{};h.battery_status=[](){return UiBattery{true,false,100};};h.update_available=[](){return true;};hw_ui_init(&s,h);render();lv_obj_update_layout(g.root);assert(g.edgeLayout);unsigned dots=0;
 for(unsigned row=0;row<2;++row){auto*bar=lv_obj_get_child(g.root,row);assert(lv_obj_get_child_count(bar)==4);for(unsigned i=0;i<4;++i){auto*b=lv_obj_get_child(bar,i);assert(lv_obj_get_x(b)==12+int(i)*88&&lv_obj_get_y(b)==(row?4:8)&&lv_obj_get_width(b)==80&&lv_obj_get_height(b)==52);
 const int ox=12+i*88,oy=(row?BOTTOM+4:8);for(unsigned j=0;j<lv_obj_get_child_count(b);++j){auto*c=lv_obj_get_child(b,j);
 if(lv_obj_check_type(c,&lv_image_class)){int cx=ox+lv_obj_get_x(c)+lv_obj_get_width(c)/2,cy=oy+lv_obj_get_y(c)+lv_obj_get_height(c)/2;int half=lv_obj_get_width(c)*lv_image_get_scale(c)/512;for(int x:{cx-half,cx+half-1})for(int y:{cy-half,cy+half-1})assert(safe(x,y));}
 if(lv_obj_get_width(c)==7){++dots;assert(lv_obj_get_x(c)==(i==3?10:66)&&lv_obj_get_y(c)==12);for(int x:{ox+lv_obj_get_x(c),ox+lv_obj_get_x(c)+6})for(int y:{oy+12,oy+18})assert(safe(x,y));}}
 if(i==0||i==3){int corner=(row?2:0)+(i==3?1:0);assert(corner_contains(corner,80,52,40,26));assert(!corner_contains(corner,80,52,i==3?79:0,row?51:0));}
 }}assert(dots>=2);assert(!std::memcmp(&s,&original,sizeof(s)));lv_refr_now(d);auto*f=std::fopen("/tmp/ew149-safe-corners.bgra","wb");assert(f);std::fwrite(p.data(),1,p.size(),f);std::fclose(f);puts("PASS eight inset touch targets, curved fill/hit geometry, icons and care/update dots inside conservative physical corner mask, unchanged play area and saved state");}
