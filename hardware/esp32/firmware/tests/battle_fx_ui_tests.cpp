#include "../ui/hearthwild_ui.cpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace hearthwild;
std::vector<unsigned char> captured(368*448*4);
std::vector<UiCue> sounds;
unsigned images(lv_obj_t* o){unsigned n=0;if(lv_obj_check_type(o,&lv_image_class)){const auto* source=lv_image_get_src(o);bool scenery=source==&homeExteriorImage||source==&campSceneImage;for(auto* backdrop:worldSceneImageFrames)scenery|=source==backdrop;n=!scenery;}for(unsigned i=0;i<lv_obj_get_child_count(o);++i)n+=images(lv_obj_get_child(o,i));return n;}

int main(){
 lv_init();auto*d=lv_display_create(368,448);std::vector<unsigned char> pixels(368*448*4);lv_display_set_color_format(d,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(d,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(d,[](lv_display_t* d,const lv_area_t* a,unsigned char* p){for(int y=a->y1;y<=a->y2;++y)std::memcpy(captured.data()+(y*368+a->x1)*4,p+(y-a->y1)*(a->x2-a->x1+1)*4,(a->x2-a->x1+1)*4);lv_display_flush_ready(d);});
 for(unsigned scenario=0;scenario<5;++scenario){
  auto s=createGame(17,720);s.settings.setupComplete=1;s.monsters[0].level=50;s.monsters[0].growth=100;s.monsters[0].stage=s.monsters[0].growthShownStage=3;s.monsters[0].hp=stats(s.monsters[0]).hp;s.monsters[0].mp=stats(s.monsters[0]).mp;s.battle={};auto& b=s.battle;b.id=1;s.nextBattleId=2;b.phase=BattlePhase::Manual;b.enemySpecies=2;b.enemyLevel=1;b.enemyHp=b.enemyMaxHp=100;b.round=1;b.reserved[1]=0xd1;
  const unsigned spells[]={255,1,4,5,2};const unsigned spell=spells[scenario];
  if(spell!=255){auto& m=s.monsters[0];m.activeCount=1;m.activeSpells[0]=spell;m.spellHistory=1u<<spell;m.pendingSpells=0;m.naturalHistory=(naturalSpellMask(m.species)&m.spellHistory);m.naturalSpells=m.naturalHistory;if(spell==2)m.hp=15;}
  sealState(s);assert(validateState(s));UiHooks hooks{};hooks.cue=[](UiCue cue,unsigned char){sounds.push_back(cue);};hw_ui_init(&s,hooks);render();assert(images(g.root)==1);
  const auto beforeMenus=s;open(Panel::Items);render();auto* back=lv_obj_get_child(g.root,-1);assert(lv_obj_has_flag(back,LV_OBJ_FLAG_CLICKABLE));command(Command::BattleItem,3,0);render();assert(g.panel==Panel::Targets);back=lv_obj_get_child(g.root,-1);lv_obj_send_event(back,LV_EVENT_CLICKED,nullptr);render();assert(g.panel==Panel::Items);back=lv_obj_get_child(g.root,-1);lv_obj_send_event(back,LV_EVENT_CLICKED,nullptr);render();assert(g.panel==Panel::None&&!std::memcmp(&beforeMenus,&s,sizeof(s)));open(Panel::Spells);render();back=lv_obj_get_child(g.root,-1);lv_obj_send_event(back,LV_EVENT_CLICKED,nullptr);render();assert(g.panel==Panel::None&&!std::memcmp(&beforeMenus,&s,sizeof(s)));
  sounds.clear();command(spell==255?Command::BattleAttack:Command::BattleSpell,spell==255?0:spell,0);render();assert(validateState(s));assert(g.battleFxUntil>lv_tick_get());assert(images(g.root)==1);
  const UiCue expected[]={UiCue::Hit,UiCue::Fire,UiCue::Ice,UiCue::Magic,UiCue::Heal};assert(!sounds.empty()&&sounds[0]==expected[scenario]);
  const auto after=s;const auto cueCount=sounds.size();command(Command::BattleAttack,0,0);assert(!std::memcmp(&s,&after,sizeof(s))&&sounds.size()==cueCount);lv_refr_now(d);if(scenario){char path[96];std::snprintf(path,sizeof(path),"/tmp/earthwild120-effect-%u.bgra",scenario);auto*f=std::fopen(path,"wb");assert(f);std::fwrite(captured.data(),1,captured.size(),f);std::fclose(f);}
  for(unsigned frame=0;frame<12;++frame){lv_tick_inc(16);hw_ui_tick();lv_timer_handler();}
  assert(!std::memcmp(&s,&after,sizeof(s)));const auto expiry=g.battleFxUntil;const auto beforeRedraw=sounds.size();render();assert(g.battleFxUntil==expiry&&sounds.size()==beforeRedraw);auto* enemyBeforeExpiry=g.enemySprite;lv_tick_inc(800);hw_ui_tick();assert(g.enemySprite==enemyBeforeExpiry);assert(!g.battleFxUntil&&!g.battleFx);render();assert(images(g.root)==1);
  const auto quiet=s;s.settings.soundEnabled=0;sealState(s);sounds.clear();const auto bad=dispatch({ActionKind::CastSpell,0,255});assert(!bad&&sounds.empty());s=quiet;
 }
 assert(spell_effect(1)==BattleArt::Fire&&spell_effect(4)==BattleArt::Ice&&spell_effect(3)==BattleArt::Magic);
 std::puts("PASS enemy-only battle view, real hit/cast feedback, matching sound cues, timed cleanup, rejected-command silence and presentation leaves saves unchanged");
}
