#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <vector>
using namespace hearthwild;
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);const auto before=s;hw_ui_init(&s,{});
 hw_ui_voice_status(true,"Listening while BOOT is held.");render();assert(g.listening&&g.voiceOverlay[0]&&g.panel==Panel::None);
 const auto pollsBegin=g.performance.renders;auto* overlay=g.voiceOverlayLabel;assert(!std::strcmp(g.voiceOverlay,"Listening while BOOT is held."));
 for(unsigned i=0;i<1000;++i){lv_tick_inc(20);hw_ui_voice_status(true,"Listening while BOOT is held.");assert(!g.dirty);hw_ui_tick();assert(g.performance.renders==pollsBegin&&g.voiceOverlayLabel==overlay);}
 hw_ui_voice_status(true,"Release BOOT to finish.");assert(g.dirty&&!std::strcmp(g.voiceOverlay,"Release BOOT to finish."));render();assert(g.voiceOverlayLabel&&!std::strcmp(lv_label_get_text(g.voiceOverlayLabel),"Release BOOT to finish."));
 hw_ui_voice_status(false,"Thinking...");render();assert(!g.listening&&g.voiceOverlay[0]&&!std::strcmp(g.voiceOverlay,"Thinking..."));
 hw_ui_pet_reaction(UiPetExpression::Happy);render();assert(!g.listening&&!g.voiceNotice&&g.panel==Panel::None);
 hw_ui_voice_status(true,"Listening");hw_ui_voice_status(false,nullptr);render();assert(!g.listening&&!g.voiceNotice&&g.panel==Panel::None);
 hw_ui_notice("NPC","A normal conversation.");hw_ui_pet_reaction(UiPetExpression::Happy);render();assert(g.panel==Panel::Dialogue&&!g.voiceNotice&&!std::strcmp(g.noticeText,"A normal conversation."));close();
 open(Panel::Care);hw_ui_voice_status(true,"Listening");hw_ui_pet_reaction(UiPetExpression::Neutral);render();assert(g.panel==Panel::Care&&!g.listening);
 assert(!std::memcmp(&s,&before,sizeof(s)));
 std::puts("PASS 1000 identical voice polls preserve sprites and render count, changed listening status displays; BOOT release clears Listening, successful reaction closes only the voice notice, cancellation clears stale text, NPC/menu ownership and all game bytes preserved");
}
