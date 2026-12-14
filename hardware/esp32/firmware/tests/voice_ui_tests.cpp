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
 hw_ui_voice_status(false,"Thinking...");render();assert(!g.listening&&g.voiceOverlay[0]&&!std::strcmp(g.voiceOverlay,"Thinking..."));
 hw_ui_pet_reaction(UiPetExpression::Happy);render();assert(!g.listening&&!g.voiceNotice&&g.panel==Panel::None);
 hw_ui_voice_status(true,"Listening");hw_ui_voice_status(false,nullptr);render();assert(!g.listening&&!g.voiceNotice&&g.panel==Panel::None);
 hw_ui_notice("NPC","A normal conversation.");hw_ui_pet_reaction(UiPetExpression::Happy);render();assert(g.panel==Panel::Dialogue&&!g.voiceNotice&&!std::strcmp(g.noticeText,"A normal conversation."));close();
 open(Panel::Care);hw_ui_voice_status(true,"Listening");hw_ui_pet_reaction(UiPetExpression::Neutral);render();assert(g.panel==Panel::Care&&!g.listening);
 assert(!std::memcmp(&s,&before,sizeof(s)));
 std::puts("PASS BOOT release clears Listening, successful reaction closes only the voice notice, cancellation clears stale text, NPC/menu ownership and all game bytes preserved");
}
