#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hearthwild;
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);
 lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);
 lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;for(unsigned i=0;i<kSpeciesCount;++i)s.catalog[i]=1;sealState(s);const auto before=s;
 UiHooks h{};hw_ui_init(&s,h);g.homeTown=g.homeRoom=true;g.player={5,3};g.panel=Panel::Book;render();lv_obj_update_layout(g.root);
 assert(g.contentPages==(kSpeciesCount+1)/2);
 for(unsigned n=0;n<kSpeciesCount;++n){auto* row=lv_obj_get_child(g.body,n);assert(lv_obj_get_y(row)==int(n/2)*g.contentStride+int(n%2)*(g.contentStride-18)/2);
 unsigned images=0,captions=0;for(unsigned i=0;i<lv_obj_get_child_count(row);++i){auto* child=lv_obj_get_child(row,i);if(lv_obj_check_type(child,&lv_image_class))++images;if(lv_obj_check_type(child,&lv_label_class)){const auto*t=lv_label_get_text(child);if(!std::strcmp(t,"Baby")||!std::strcmp(t,"Young")||!std::strcmp(t,"Adult"))++captions;}}
 assert(images==3+speciesStars(n)&&captions==3);assert(lv_obj_get_y(row)+lv_obj_get_height(row)<=int(n/2+1)*g.contentStride-18);
 }
 lv_refr_now(d);auto*f=std::fopen("/tmp/ew108-dex-grid.bgra","wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);
 assert(content_swipe(LV_DIR_LEFT));assert(g.bodyScroll==g.contentStride);assert(content_swipe(LV_DIR_RIGHT));assert(!g.bodyScroll);
 command(Command::DexInspect,0,0);assert(g.panel==Panel::DexEntry);assert(!std::memcmp(&before,&s,sizeof(s)));
 puts("PASS Dex: two species/page, Baby/Young/Adult columns, fixed swipe pages, collected detail access, unchanged save");
}
