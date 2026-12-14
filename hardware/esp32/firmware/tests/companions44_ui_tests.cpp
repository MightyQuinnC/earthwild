#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
int main(){
 lv_init();auto*d=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;sealState(s);assert(validateState(s));
 UiHooks h{};h.dispatch=[](Action a){return act(*g.s,a);};h.rename_pet=[](EntityId id,const char* name){return renameMonster(*g.s,id,name);};hw_ui_init(&s,h);
 command(Command::RenameStart,0,0);render();assert(g.panel==Panel::Rename&&g.petNameInput);lv_textarea_set_text(g.petNameInput,"  Jelly Bean  ");command(Command::RenameSave,0,0);assert(!std::strcmp(s.monsters[0].nickname,"Jelly Bean")&&validateState(s));render();
 command(Command::RenameStart,0,0);render();lv_textarea_set_text(g.petNameInput,"Other name");command(Command::Back,0,0);render();assert(!std::strcmp(s.monsters[0].nickname,"Jelly Bean"));
 // Town reactions run before the first step, while logical positions and followers remain correct.
 close();g.homeTown=true;g.town=-1;render();auto* avatar=g.townAvatar;assert(avatar&&!g.townObjects[0]&&!g.townObjects[1]&&!g.townObjects[5]&&g.townObjects[2]&&g.townObjects[3]&&g.townObjects[4]);const auto start=g.player;
 command(Command::TownObjectTap,4,0);assert(g.pathCount>0&&g.pathCursor==0&&g.player.x==start.x&&g.player.y==start.y);lv_tick_inc(100);hw_ui_tick();assert(g.pathCursor==0);lv_tick_inc(100);hw_ui_tick();assert(g.pathCursor==1&&g.townAvatar==avatar); // no whole-scene rebuild
 for(int i=0;i<20;++i){lv_tick_inc(100);hw_ui_tick();lv_timer_handler();}assert(g.player.x==3&&g.player.y==4);
 // A sleeping party stays asleep when the display wakes; no movement or accidental B exit.
 g.homeRoom=true;g.player={1,3};g.pathCount=g.pathCursor=0;assert(act(s,{ActionKind::Rest,0}));render();assert(party_sleeping()&&g.sleepSceneActive&&g.petCount==1);const auto before=s;hw_ui_set_display_awake(false);hw_ui_set_display_awake(true);render();assert(!std::memcmp(&before,&s,sizeof(s)));command(Command::Back,0,0);assert(g.homeRoom&&party_sleeping());command(Command::TownTap,3,6);assert(g.pathCount==0);command(Command::WakeParty,0,0);assert(!s.monsters[0].sleeping&&validateState(s));
 s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].growthShownStage=s.monsters[0].stage;
 for(unsigned i=1;i<3;++i){s.monsters[i]=s.monsters[0];s.monsters[i].id=s.monsters[i].lineageId=s.nextMonsterId++;s.lineage[i]={s.monsters[i].id,0,0,1};s.party[i]=i;}s.monsterCount=s.lineageCount=s.partyCount=3;s.ownedSpecies[0]=3;sealState(s);assert(validateState(s));assert(act(s,{ActionKind::SelectFeatured,1}));for(unsigned i=0;i<3;++i)assert(act(s,{ActionKind::Rest,static_cast<unsigned short>(i)}));
 g.sleepSceneActive=false;g.homeRoom=g.homeTown=true;close();render();for(unsigned i=0;i<16;++i){lv_tick_inc(100);lv_timer_handler();}lv_obj_update_layout(g.root);
 assert(g.petCount==3&&g.petIndices[1]==s.party[1]);assert(lv_obj_get_x(g.petImages[1])==223&&lv_obj_get_y(g.petImages[1])==163);assert(lv_obj_get_x(g.petImages[0])==117&&lv_obj_get_x(g.petImages[2])==157);assert(validateState(s));
 puts("PASS monster naming/save/cancel, delayed NPC feedback, smooth town movement without rebuild, home sleep scene, display-only wake and B safety");
}
