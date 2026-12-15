#include "../ui/hearthwild_ui.cpp"
#include "../runtime/opening_story.hpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
State* model;hw::PlatformProfile profile;
bool text(lv_obj_t*o,const char*value){if(lv_obj_check_type(o,&lv_label_class)&&std::strstr(lv_label_get_text(o),value))return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(text(lv_obj_get_child(o,i),value))return true;return false;}
int main(){lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char>pixels(410*502*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
for(unsigned female=0;female<2;++female){auto s=createGame(17,720);model=&s;s.settings.setupComplete=1;s.world.inTown=1;s.monsters[0].sex=static_cast<unsigned char>(female?Sex::Female:Sex::Male);s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);profile={};hw::beginOpening(profile);UiHooks h{};h.show_title=true;h.opening_phase=[](){return hw::openingPhase(profile);};h.opening_answer=[](unsigned phase){return hw::openingAnswer(profile,phase);};h.opening_next=[](unsigned phase,const char*name){return hw::advanceOpening(*model,profile,phase,name);};h.rename_pet=[](EntityId id,const char*name){return renameMonster(*model,id,name);};hw_ui_init(&s,h);render();assert(!g.titleDismissed&&text(g.root,"Tap to continue"));command(Command::TitleContinue,0,0);
for(unsigned phase=1;phase<=7;++phase){render();assert(hw::openingPhase(profile)==phase);
if(phase==3){assert(g.petNameInput);lv_textarea_set_text(g.petNameInput,"Pebble");command(Command::RenameSave,0,0);}
else if(phase==4){assert(g.homeRoom&&s.world.inTown);command(Command::TownTap,4,5);assert(g.pathCount>0&&hw::openingPhase(profile)==4);command(Command::TownTap,3,6);for(unsigned i=0;i<25&&hw::openingPhase(profile)==4;++i){lv_tick_inc(150);hw_ui_tick();}assert(!g.homeRoom&&s.world.inTown);}
else{if(phase==1)assert(text(g.root,female?"female":"male"));if(phase==5&&!female){lv_refr_now(d);auto*f=std::fopen("/tmp/ew159-pip-narrative.bgra","wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);assert(!text(g.root,"Stable")&&!text(g.root,"Home"));}lv_tick_inc(1600);unsigned pages=0;while(g.openingMore){assert(++pages<16);command(Command::TextNext,0,0);render();}command(Command::TextNext,0,0);render();
if(phase==5||phase==6){assert(g.openingChoices&&hw::openingPhase(profile)==phase);assert(text(g.root,phase==5?(female?"found her":"found him"):"Where should I start?"));command(Command::Interact,0,0);assert(hw::openingPhase(profile)==phase);command(Command::OpeningChoice,2,0);assert(hw::openingPhase(profile)==phase);lv_refr_now(d);if(!female){char path[96];std::snprintf(path,sizeof(path),"/tmp/ew158-opening-%u.bgra",phase);auto*f=std::fopen(path,"wb");assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);}command(Command::OpeningChoice,female,0);}}
assert(hw::openingPhase(profile)==(phase==7?9:phase+1));}
assert(!opening_active()&&s.world.inTown&&!std::strcmp(s.monsters[0].nickname,"Pebble")&&validateState(s));assert(hw::openingAnswer(profile,5)==female&&hw::openingAnswer(profile,6)==female);hw_ui_init(&s,h);render();assert(!opening_active());}
puts("PASS cover, free room exit inside Hearth, two explicit choices, persisted answers, male/female introductions and matching pronouns, tap paging and no forced travel");}
