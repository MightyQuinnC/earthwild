#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
hw::PlatformProfile profile{};
bool textContains(lv_obj_t* o,const char* text){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),text))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(textContains(lv_obj_get_child(o,i),text))return true;return false;}
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;s.knownRecipeHints=1;sealState(s);const auto before=s;
 profile.learnedHints=(1ull<<8)|(1ull<<49);UiHooks h{};h.learned_hints=[]()->std::uint64_t{return profile.learnedHints;};h.claim_hint=[](unsigned source,unsigned detail){return int(hw::claimDiscovery(profile,*g.s,source,detail));};hw_ui_init(&s,h);assert(npc_hint(6)&&std::strstr(g.noticeText,"Saved to Journal: Breeding Notes."));const auto id=profile.dailyHints[6];const auto learned=profile.learnedHints;close();assert(npc_hint(6)&&profile.learnedHints==learned);close();std::vector<std::uint8_t> bytes;assert(hw::encodePlatformProfile(profile,bytes));hw::PlatformProfile restored{};assert(hw::decodePlatformProfile(bytes.data(),bytes.size(),restored)&&restored.learnedHints==learned);profile=restored;

 open(Panel::Bag);render();assert(!textContains(g.body,"Journal"));open(Panel::Quests);render();assert(textContains(g.body,"Journal")&&journal_attention()&&quest_log_attention()&&!bag_attention());
 command(Command::Open,static_cast<int>(Panel::Journal),0);render();assert(textContains(g.root,"Adventure Log")&&!journal_attention());
 command(Command::JournalChapter,1,0);render();lv_refr_now(d);auto* f=std::fopen("/tmp/ew185-breeding-notes.bgra","wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);assert(textContains(g.root,hw::discoveryHint(id).text)&&textContains(g.root,kRecipes[14].hint)&&!textContains(g.root,kRecipes[1].hint));assert(textContains(g.root,"Breeding Notes")&&textContains(g.root,kRecipes[0].hint)&&!textContains(g.root,"Fern the ranger"));
 command(Command::JournalChapter,2,0);render();assert(!textContains(g.root,hw::discoveryHint(id).text));assert(textContains(g.root,"Gameplay Tips")&&textContains(g.root,"Fern the ranger")&&!textContains(g.root,kRecipes[0].hint));
 journal_swipe(LV_DIR_RIGHT);render();assert(g.journalPage==1);
 journal_swipe(LV_DIR_TOP);assert(g.journalPage==1);
 // Exercise gesture events using LVGL's gesture direction state.
 // Layout inspection also verifies all pages preserve the entire saved State.
 assert(!std::memcmp(&s,&before,sizeof(s)));
 puts("PASS journal page categories, source attribution, learned-only clues and unchanged save bytes");
}
