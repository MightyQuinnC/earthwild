#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <vector>
using namespace hearthwild;
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto before=s;hw_ui_init(&s,{});
 const auto pollsBegin=g.performance.renders;auto* pet=g.petImage;
 const char* routine[]={nullptr,"Listening","Listening...","Listening while BOOT is held.",
  "Preparing microphone. Hold BOOT.","Thinking...","Finishing the pet phrase.",
  "I heard a phrase. Release BOOT to see the reply.","Release BOOT to finish.",
  "A pet phrase was recognized offline.","Completed","Heard: Are you hungry?"};
 for(unsigned i=0;i<1000;++i){lv_tick_inc(20);hw_ui_voice_status(true,routine[i%12]);assert(g.listening&&!g.dirty&&!g.voiceOverlay[0]);hw_ui_tick();assert(g.performance.renders==pollsBegin&&g.petImage==pet&&!g.voiceOverlayLabel&&g.panel==Panel::None);}
 hw_ui_voice_status(false,"Thinking...");hw_ui_tick();assert(!g.listening&&!g.voiceOverlay[0]&&!g.voiceOverlayUntil&&!g.dirty&&g.performance.renders==pollsBegin);
 hw_ui_voice_status(true);hw_ui_voice_status(false,nullptr);hw_ui_tick();assert(!g.listening&&!g.voiceNotice&&g.panel==Panel::None&&g.performance.renders==pollsBegin);
 // A lost native completion must not leave invisible interaction gates held.
 hw_ui_voice_status(true);lv_tick_inc(11001);hw_ui_tick();assert(!g.listening&&!g.voiceOverlayUntil&&!g.voiceOverlay[0]&&g.performance.renders==pollsBegin&&g.petImage==pet);
 hw_ui_voice_status(false,"The microphone could not be read. Try again.");assert(g.dirty);render();assert(g.voiceOverlayLabel&&std::strstr(lv_label_get_text(g.voiceOverlayLabel),"could not be read")&&!g.listening);
 const auto errorRenders=g.performance.renders;auto* error=g.voiceOverlayLabel;
 for(unsigned i=0;i<100;++i){hw_ui_voice_status(false,"The microphone could not be read. Try again.");hw_ui_tick();assert(!g.dirty&&g.performance.renders==errorRenders&&g.voiceOverlayLabel==error);}
 hw_ui_voice_status(false,"Listening failed. Try again.");render();assert(std::strstr(g.voiceOverlay,"failed"));
 hw_ui_voice_status(false,"Please try a shorter phrase.");render();assert(std::strstr(g.voiceOverlay,"shorter phrase"));
 char lengthyError[300];std::memset(lengthyError,'x',sizeof(lengthyError)-1);lengthyError[sizeof(lengthyError)-1]=0;
 hw_ui_voice_status(false,lengthyError);render();assert(std::strlen(g.voiceOverlay)==sizeof(g.voiceOverlay)-1);
 hw_ui_voice_status(false,nullptr);render();assert(!g.listening&&!g.voiceOverlay[0]&&!g.voiceOverlayLabel);
 hw_ui_voice_status(true);hw_ui_pet_reaction(UiPetExpression::Happy);render();assert(!g.listening&&!g.voiceNotice&&g.panel==Panel::None&&g.reaction==UiPetExpression::Happy);
 hw_ui_notice("Voice","Legacy listening notice.");g.voiceNotice=true;hw_ui_voice_status(true);render();assert(g.panel==Panel::None&&!g.voiceNotice&&g.listening);hw_ui_voice_status(false);
 hw_ui_notice("NPC","A normal conversation.");hw_ui_pet_reaction(UiPetExpression::Happy);render();assert(g.panel==Panel::Dialogue&&!g.voiceNotice&&!std::strcmp(g.noticeText,"A normal conversation."));close();
 open(Panel::Care);render();const auto careRenders=g.performance.renders;auto* care=g.careBars[3];pet=g.petImages[0];
 hw_ui_voice_status(true,"Preparing microphone. Hold BOOT.");hw_ui_tick();assert(g.panel==Panel::Care&&g.listening&&g.careBars[3]==care&&g.petImages[0]==pet&&g.performance.renders==careRenders);
 hw_ui_voice_status(false,"Finishing the pet phrase.");hw_ui_tick();assert(!g.listening&&g.careBars[3]==care&&g.performance.renders==careRenders);
 hw_ui_talk_progress(0,careMeters(s.monsters[0]).talking,careMeters(s.monsters[0]).affection);hw_ui_pet_reaction(UiPetExpression::Neutral);render();assert(g.panel==Panel::Care&&!g.listening&&g.careBars[3]&&!g.voiceOverlayLabel);
 close();render();assert(g.careBars[3]&&g.talkUntil>lv_tick_get());
 hw_ui_voice_status(true);hw_ui_voice_status(false,"Completed");hw_ui_tick();assert(g.careBars[3]&&!g.listening&&!g.voiceOverlay[0]);
 hw_ui_voice_status(false,"The microphone needs checking.");render();lv_tick_inc(4001);hw_ui_tick();assert(!g.listening&&!g.voiceOverlayUntil&&!g.voiceOverlay[0]&&!g.voiceOverlayLabel);
 assert(!std::memcmp(&s,&before,sizeof(s)));
 std::puts("PASS 1000 changing routine voice polls with zero redraws/text overlays; start/release/cancel/watchdog unlock, visible bounded true errors, error polling preserves objects, monster reactions and Talk care bars retained, NPC/menu ownership and all game bytes preserved");
}
