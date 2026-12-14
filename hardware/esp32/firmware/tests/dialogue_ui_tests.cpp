#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace hearthwild;
std::string words(const std::string& s){std::string out;bool space=true;for(char c:s){if(c==' '||c=='\n'||c=='\r'){if(!space)out+=' ';space=true;}else{out+=c;space=false;}}if(!out.empty()&&out.back()==' ')out.pop_back();return out;}
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto before=s;hw_ui_init(&s,{});
 const char* message="They say Gondwanaland welcomed humans and monsters together. Your slime chose to trust you. Follow the old roads, and remember to return. Meals and medicine are in the shop; change companions at the stable across the square. Our friendship will help us rebuild the world, one small kindness at a time. Together we can discover forgotten places and learn why the old machines fell silent.";
 hw_ui_notice("A familiar friend",message);std::string collected;unsigned pages=0;
 for(;;){render();lv_obj_update_layout(g.root);assert(g.panel==Panel::Dialogue);auto*text=lv_obj_get_child(g.body,0);assert(lv_obj_get_style_text_font(text,0)==&lv_font_montserrat_24);assert(lv_obj_get_y(text)+lv_obj_get_height(text)<=lv_obj_get_height(g.body)-40);collected+=g.dialoguePageText;collected+=' ';++pages;assert(pages<15);if(!g.noticeMore)break;const auto prior=g.noticeStart;command(Command::Interact,0,0);assert(g.noticeStart>prior);}
 assert(pages>1&&words(collected)==words(message));command(Command::Interact,0,0);assert(g.panel==Panel::Dialogue);command(Command::Back,0,0);assert(g.panel==Panel::None);assert(!std::memcmp(&s,&before,sizeof(s)));
 hw_ui_notice("Again",message);render();command(Command::Back,0,0);assert(g.panel==Panel::None);
 hw_ui_notice("Short","Hello, friend.");render();assert(!g.noticeMore);lv_refr_now(d);auto*f=std::fopen("/tmp/ew129-dialogue.bgra","wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);
 hw_ui_notice("UTF-8","A friend’s promise is not forgotten. A friend’s kindness brings everyone together again and again.");render();while(g.noticeMore){command(Command::Interact,0,0);render();}assert(g.noticeNext==std::strlen(g.noticeText));
 std::puts("PASS 24px dialogue fits its viewport, complete long-text pagination with A, B closes, fresh/short notices reset, UTF-8 boundaries and unchanged saves");
}
