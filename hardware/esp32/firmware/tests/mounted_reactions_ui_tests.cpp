#define main previous_touch_scenarios
#include "touch_controls_ui_tests.cpp"
#undef main
#include "../ui/asset_codec.hpp"
#include <cstdlib>

EntityId reactionMount=0;
void prepare_reaction_mount(State& s,unsigned species,unsigned stage,unsigned sex){
 auto& m=s.monsters[1];m.species=species;m.stage=m.growthShownStage=stage;m.sex=sex;m.level=stage==1?5:stage==2?15:30;
 m.hunger=m.playNeed=20;m.cleanliness=m.bond=80;m.sleeping=m.hibernating=0;m.activeCount=m.passiveCount=0;
 m.spellHistory=m.pendingSpells=m.naturalHistory=m.naturalSpells=0;ensureMonsterPassives(m);m.hp=m.sleepStartHp=stats(m).hp;m.mp=m.sleepStartMp=stats(m).mp;
 std::snprintf(m.nickname,sizeof(m.nickname),"%s",kSpecies[species].name);
}
const lv_image_dsc_t* expected_mood(const Monster& m,art::Mood mood){
 if(m.species>=22)return art::chapterTwoMonster(m.species,m.stage,unsigned(mood));
 return m.species==kSilverdrop?art::silverdrop(m.stage,mood):m.species==20?art::nythera(m.stage,m.sex,mood):art::monster_mood(kSpecies[m.species].id,m.stage,mood);
}
lv_point_t rendered_pixel(lv_obj_t* image,lv_point_t pixel){
 lv_point_t pivot{};lv_image_get_pivot(image,&pivot);lv_area_t box{};lv_obj_get_coords(image,&box);
 lv_point_t point{int(std::lround(box.x1+pivot.x+(pixel.x-pivot.x)*lv_image_get_scale_x(image)/256.0)),int(std::lround(box.y1+pivot.y+(pixel.y-pivot.y)*lv_image_get_scale_y(image)/256.0))};
 lv_obj_transform_point(lv_obj_get_parent(image),&point,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);return point;
}
int main(){
 lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);
 lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);
 lv_display_set_flush_cb(display,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto* pointer=lv_indev_create();lv_indev_set_type(pointer,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(pointer,[](lv_indev_t*,lv_indev_data_t* out){out->point={px,py};out->state=down?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;});
 auto state=createGame(17,720);state.settings.setupComplete=1;state.monsterCount=state.partyCount=state.lineageCount=2;
 state.monsters[1]=state.monsters[0];state.monsters[1].id=state.monsters[1].lineageId=state.nextMonsterId++;state.lineage[1]={state.monsters[1].id,0,0,0};state.party[1]=1;state.featuredSlot=1;
 state.world.inTown=state.world.camp=0;state.world.x=4;state.world.y=3;
 prepare_reaction_mount(state,2,1,0);reactionMount=state.monsters[1].id;sealState(state);
 UiHooks hooks{};hooks.responsive_input=true;hooks.ride_monster=[](){return reactionMount;};hw_ui_init(&state,hooks);g.profileLoaded=true;
 unsigned variants=0,moods=0,guards=0;bool touchedHero=false;
 for(unsigned species=0;species<kSpeciesCount;++species){if(!speciesTravelSkills(species))continue;
  for(unsigned stage=1;stage<=3;++stage)for(unsigned sex=0;sex<(species==20?2u:1u);++sex)for(unsigned avatar=0;avatar<2;++avatar){
   close();g.growthUntil=g.reactionUntil=g.walkingUntil=g.jiggleUntil=g.featureTransitionUntil=0;state.battle={};state.event={};state.world.camp=0;
   prepare_reaction_mount(state,species,stage,sex);sealState(state);g.playerProfile.avatar=avatar;const auto original=state;render();lv_obj_update_layout(g.root);
   #ifdef HW_SD_GRAPHICS
   assert(g.mountedImage&&g.mountedImage==g.riderImage&&g.mountedFrame);
   const auto* pair=static_cast<const lv_image_dsc_t*>(lv_image_get_src(g.mountedImage));
   const auto* expected=species>=22?art::chapterTwoMounted(species,stage,avatar):art::mounted(species,stage,avatar,sex);
   assert(expected&&pair==expected->image);
   // Transparent extra canvas must not steal a click from another companion.
   assert(pair->data[pair->header.stride*pair->header.h]<64);
   auto empty=rendered_pixel(g.mountedImage,{0,0});assert(lv_indev_search_obj(lv_screen_active(),&empty)!=g.riderHit);
   if(!touchedHero){
    lv_point_t head{};bool found=false;
    const unsigned heroLimit=std::min(unsigned(pair->header.h),std::max(unsigned(g.mountedFrame->originY),unsigned(g.mountedFrame->boundsTop+24)));
    for(unsigned y=0;y<heroLimit&&!found;++y)for(unsigned x=0;x<pair->header.w&&!found;++x)if(pair->data[pair->header.stride*pair->header.h+y*pair->header.w+x]>=180){head=rendered_pixel(g.mountedImage,{int(x),int(y)});auto point=head;found=lv_indev_search_obj(lv_screen_active(),&point)==g.riderHit;}
    assert(found);px=head.x;py=head.y;down=true;pump();pump();down=false;pump();assert(g.panel==Panel::Care&&g.selected==1);touchedHero=true;
    close();state=original;g.reactionUntil=g.jiggleUntil=g.featureTransitionUntil=0;render();
   }
   #else
   assert(!g.mountedImage&&g.riderImage);
   #endif
   for(const auto mood:{art::Mood::NotHappy,art::Mood::Sad,art::Mood::Angry}){
    g.reactionMonster=1;g.reaction=static_cast<UiPetExpression>(mood);g.reactionUntil=lv_tick_get()+3200;render();
    assert(!g.mountedImage&&g.riderIndex==1&&g.riderImage&&g.riderImage!=g.petImage);
    assert(lv_image_get_src(g.petImage)==expected_mood(state.monsters[1],mood));
    const auto* frame=static_cast<const lv_image_dsc_t*>(lv_image_get_src(g.petImage));assert(frame&&rider_image_ready(g.petImage));
    if(frame->data[frame->header.stride*frame->header.h+g.riderAnchor.y*frame->header.w+g.riderAnchor.x]<96)std::fprintf(stderr,"unsupported mood seat species=%u stage=%u sex=%u avatar=%u mood=%u seat=%d,%d\n",species,stage,sex,avatar,unsigned(mood),g.riderAnchor.x,g.riderAnchor.y);
    assert(frame->data[frame->header.stride*frame->header.h+g.riderAnchor.y*frame->header.w+g.riderAnchor.x]>=96);
    assert(!std::memcmp(&state,&original,sizeof(state)));++moods;
   }
   g.reactionUntil=0;render();
   #ifdef HW_SD_GRAPHICS
   assert(g.mountedImage);
   #endif
   for(unsigned condition=0;condition<4;++condition){
    state=original;if(condition==0)state.monsters[1].hp=0;else if(condition==1)state.monsters[1].sleeping=1;else if(condition==2)state.monsters[1].hibernating=1;else state.world.camp=1;
    sealState(state);const auto resting=state;render();assert(!g.mountedImage&&!g.riderImage&&g.riderIndex==kNoIndex);assert(!std::memcmp(&state,&resting,sizeof(state)));++guards;
   }
   state=original;++variants;
  }
 }
 #ifdef HW_SD_GRAPHICS
 assert(touchedHero);
 // Simulate removing/unreadable SD artwork after the old objects are gone.
 open(Panel::Map);render();art::trim_mounted_cache(0);art::trimChapterTwoCache(0);setenv("EARTHWILD_SD_FAIL_READ","1",1);close();g.reactionUntil=0;render();assert(!g.mountedImage);
 if(g.riderImage&&!rider_image_ready(g.petImage))assert(lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));
 unsetenv("EARTHWILD_SD_FAIL_READ");render();assert(g.mountedImage);
 if(const auto* prefix=std::getenv("HW_RIDER_CAPTURE")){
  // A town's sign is a root overlay, so ordinary sprite-only bounds tests
  // cannot detect whether it crosses the tall rider's face.
  for(unsigned location=0;location<2;++location){
   close();g.homeTown=g.homeRoom=g.innRoom=false;g.reactionUntil=g.growthUntil=g.featureTransitionUntil=0;
   state.world.x=4;state.world.y=location?1:4;state.world.inTown=state.world.camp=0;state.featuredSlot=1;prepare_reaction_mount(state,12,1,0);g.playerProfile.avatar=1;sealState(state);
   const auto before=state;render();lv_obj_update_layout(g.root);lv_refr_now(display);assert(g.mountedImage&&g.locationSign&&companion_overlay_clear(g.locationSignArea,4)&&!std::memcmp(&state,&before,sizeof(state)));
   char name[256];std::snprintf(name,sizeof(name),"%s-town-%s.bgra",prefix,location?"lanternford":"hearth");auto* out=std::fopen(name,"wb");assert(out);std::fwrite(pixels.data(),1,pixels.size(),out);std::fclose(out);
  }
 }
 #endif
 assert(variants==174&&moods==522&&guards==696);
 std::printf("PASS %u rider variants preserve %u NotHappy/Sad/Angry artwork reactions and %u KO/sleep/hibernation/camp guards; source lookup, extended-head real pointer tap, transparent-padding pass-through, clean missing-SD fallback and byte-exact synthetic saves\n",variants,moods,guards);
}
