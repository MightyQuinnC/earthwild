#define main earlier_touch_tests
#include "touch_controls_ui_tests.cpp"
#undef main
#include "../runtime/item_catalog.hpp"
static hw::PlatformProfile profile{};
static unsigned awardedBeforeBoost=0;
static bool reward_has(lv_obj_t* o,const char* text){if(lv_obj_check_type(o,&lv_label_class)&&std::strcmp(lv_label_get_text(o),text)==0)return true;for(unsigned i=0;i<lv_obj_get_child_count(o);++i)if(reward_has(lv_obj_get_child(o,i),text))return true;return false;}
static void dump_labels(lv_obj_t* o){if(lv_obj_check_type(o,&lv_label_class))std::fprintf(stderr,"LABEL[%s]\n",lv_label_get_text(o));for(unsigned i=0;i<lv_obj_get_child_count(o);++i)dump_labels(lv_obj_get_child(o,i));}
static unsigned gained(const Monster& before,const Monster& after){unsigned value=after.xp;for(unsigned lv=before.level;lv<after.level;++lv)value+=20+10*lv;return value-before.xp;}
static State team(unsigned count){auto s=createGame(17,720);s.settings.setupComplete=1;s.monsterCount=s.lineageCount=s.partyCount=count;s.nextMonsterId=count+1;s.ownedSpecies[0]=count;auto m=s.monsters[0];for(unsigned i=0;i<count;++i){s.monsters[i]=m;s.monsters[i].id=s.monsters[i].lineageId=i+1;s.monsters[i].growthShownStage=s.monsters[i].stage;s.party[i]=i;s.lineage[i]={i+1,0,0,1};}sealState(s);assert(validateState(s));return s;}
int main(){
 lv_init();auto* display=lv_display_create(410,502);lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);std::vector<unsigned char> pixels(410*502*4);lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(display,[](lv_display_t*d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 unsigned scenarios=0;
 for(auto size:{lv_point_t{410,502},lv_point_t{368,448}}){lv_display_set_resolution(display,size.x,size.y);
 for(unsigned depth:{0u,4u,30u})for(unsigned kind=0;kind<7;++kind)for(unsigned count=1;count<=3;++count)for(unsigned boosted=0;boosted<2;++boosted){
  auto s=team(count);for(unsigned i=0;i<count;++i)s.monsters[i].grade=0x80|depth;sealState(s);profile={};profile.xpSteps=boosted?1:0;
  UiHooks hooks{};hooks.dispatch=[](Action a){const auto before=*g.s;auto r=act(*g.s,a);if(r.events&Victory){awardedBeforeBoost=0;for(unsigned i=0;i<g.s->partyCount;++i){unsigned index=g.s->party[i];awardedBeforeBoost+=gained(before.monsters[index],g.s->monsters[index]);}}if(r)hw::applyCatalogProgress(before,*g.s,profile,r);return r;};hooks.boost_steps=[](unsigned i){return hw::catalogBoostSteps(profile,i);};hw_ui_init(&s,hooks);
  dispatch({ActionKind::StartEncounter});auto& b=s.battle;b.phase=BattlePhase::Manual;b.enemySpecies=1;b.enemyLevel=1;b.enemyMaxHp=b.enemyHp=1;b.enemyMp=0;b.enemyDrowsy=1;b.benchCount=0;
  if(kind==1||kind==6){b.guardian=1;b.guardianIndex=0;s.world.townDiscovered[0]=1;if(kind==6){s.world.guardianDefeated[0]=1;s.world.guardianState=0xa8;}}else if(kind==2)b.enemySpecies=kSilverdrop;else if(kind>=3){b.arena=1;b.recruitEligible=0;b.guardianIndex=kind-3;}
  sealState(s);const auto before=s;Result result{};for(unsigned i=0;i<50&&b.phase==BattlePhase::Manual;++i){b.enemyDrowsy=1;sealState(s);result=dispatch({ActionKind::Attack,static_cast<std::uint16_t>(activeBattleSlot(s))});assert(result);}
  assert(b.phase==BattlePhase::Won&&validateState(s));const unsigned pool=kind==6?0:kind==1?35:kind==2?2500:kind>=3?kTownArenas[kind-3].xp:25;
  const unsigned base=awardedBeforeBoost;if(count==1&&kind==0&&depth==4)assert(base==30);if(depth==0)assert(base==pool);assert(result.battleXpBase==base&&result.battleXpMultiplier==(boosted&&base?2:1));unsigned total=0;for(unsigned i=0;i<count;++i)total+=gained(before.monsters[i],s.monsters[i]);assert(total==base*(boosted&&base?2:1)&&result.battleXpTotal==total);
  assert(g.rewardXp==base&&g.rewardXpMultiplier==(boosted&&base?2:1)&&g.rewardXpApplied==total);
  assert(dispatch({ActionKind::DeclineRecruit})); // The real post-battle flow clears combat before rewards.
  // Freeze the reward snapshot: current item state cannot rewrite its history.
  profile.xpSteps=boosted?0:1200;g.levels.count=0;g.growthUntil=0;g.noticeOpen=false;open(Panel::BattleRewards);render();char text[80];if(boosted&&base)std::snprintf(text,sizeof(text),"%u XP x2 = %u XP",base,base*2);else std::snprintf(text,sizeof(text),"%u XP",base);if(!reward_has(g.root,text))std::fprintf(stderr,"missing text: %s case=%u count=%u boost=%u panel=%u setup=%u title=%u\n",text,kind,count,boosted,unsigned(g.panel),unsigned(g.setupActive),unsigned(g.titleDismissed));if(!reward_has(g.root,text))dump_labels(g.root);assert(reward_has(g.root,text));const auto preserved=s;render();assert(!std::memcmp(&preserved,&s,sizeof(s)));
  if(depth==4&&count==1&&boosted&&kind==0){lv_refr_now(display);char path[120];std::snprintf(path,sizeof(path),"/tmp/earthwild-xp148-%d.bgra",size.x);auto* f=std::fopen(path,"wb");assert(f);std::fwrite(pixels.data(),1,unsigned(size.x)*size.y*4,f);std::fclose(f);}
  // Replayed reward processing cannot add XP or alter the recorded multiplier.
  auto duplicate=result;hw::applyCatalogProgress(before,s,profile,duplicate);assert(!std::memcmp(&preserved,&s,sizeof(s)));++scenarios;
 }
 }
 // XP awarded into the level cap is reported honestly, not as extra banked XP.
 {auto s=team(1);s.monsters[0].level=99;s.monsters[0].xp=1000;sealState(s);profile={};profile.xpSteps=1;const auto original=s;
  assert(act(s,{ActionKind::StartEncounter}));s.battle.phase=BattlePhase::Manual;s.battle.enemySpecies=1;s.battle.enemyHp=s.battle.enemyMaxHp=1;s.battle.enemyLevel=1;s.battle.enemyMp=0;s.battle.enemyDrowsy=1;sealState(s);const auto before=s;auto r=act(s,{ActionKind::Attack,0});assert(r.events&Victory);hw::applyCatalogProgress(before,s,profile,r);assert(s.monsters[0].level==100&&r.battleXpBase==10&&r.battleXpTotal==10&&r.battleXpMultiplier==2);assert(gained(original.monsters[0],s.monsters[0])==10);}
 // Walking and stable boosts also double already-adjusted XP exactly once.
 {auto ordinary=team(2);ordinary.partyCount=1;for(unsigned i=0;i<2;++i)ordinary.monsters[i].grade=0x84;sealState(ordinary);auto doubled=ordinary;const auto start=ordinary;hw::PlatformProfile plain{},boost{};boost.xpSteps=1200;
  for(unsigned tile=0;tile<4;++tile){ordinary.encounterPacing=doubled.encounterPacing=0xb000|600;sealState(ordinary);sealState(doubled);assert(hw::catalogAddSteps(ordinary,plain,300));assert(hw::catalogAddSteps(doubled,boost,300));}
  assert(gained(start.monsters[0],doubled.monsters[0])==2*gained(start.monsters[0],ordinary.monsters[0]));assert(gained(start.monsters[1],doubled.monsters[1])==2*gained(start.monsters[1],ordinary.monsters[1]));assert(!boost.xpSteps&&ordinary.totalSteps==doubled.totalSteps);}
 puts("PASS252 real SD/LVGL victory displays: solo/duo/trio, normal/guardian/Silverdrop/three arena pools/guardian rematch, 1x/2x exact awarded XP including20%/150% breeding growth, 1-step active/expired boost snapshot, no duplicate grants, both layouts and read-only rendering");
}
