#define main prior_touch_scenarios
#include "touch_controls_ui_tests.cpp"
#undef main
#include <cstdlib>
#include "../ui/asset_codec.hpp"

EntityId anchorMount=0;
void anchor_species(State& s,unsigned index,unsigned species,unsigned stage){
 auto& m=s.monsters[index];m.species=species;m.stage=m.growthShownStage=stage;m.level=stage==1?5:stage==2?15:30;
 m.hunger=m.playNeed=20;m.cleanliness=80;m.bond=80;m.activeCount=m.passiveCount=0;
 m.spellHistory=m.pendingSpells=m.naturalHistory=m.naturalSpells=0;ensureMonsterPassives(m);
 m.hp=m.sleepStartHp=stats(m).hp;m.mp=m.sleepStartMp=stats(m).mp;std::snprintf(m.nickname,sizeof(m.nickname),"%s",kSpecies[species].name);
}
lv_point_t image_point(lv_obj_t* image,lv_point_t source){
 lv_point_t pivot{};lv_image_get_pivot(image,&pivot);lv_area_t box;lv_obj_get_coords(image,&box);
 const double radians=lv_image_get_rotation(image)*3.14159265358979323846/1800.0;
 const double dx=(source.x-pivot.x)*lv_image_get_scale_x(image)/256.0,dy=(source.y-pivot.y)*lv_image_get_scale_y(image)/256.0;
 lv_point_t result{int(std::lround(box.x1+pivot.x+dx*std::cos(radians)-dy*std::sin(radians))),int(std::lround(box.y1+pivot.y+dx*std::sin(radians)+dy*std::cos(radians)))};
 lv_obj_transform_point(lv_obj_get_parent(image),&result,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);return result;
}
void attached(lv_obj_t* mount){
 lv_obj_update_layout(g.root);
 if(g.mountedImage==mount){
  assert(g.mountedFrame&&g.riderImage==mount&&mounted_frame_ready(g.mountedFrame));
  const auto& frame=*g.mountedFrame->image;
  lv_point_t top{0,TOP+24},bottom{W,BOTTOM};lv_obj_transform_point(g.root,&top,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);lv_obj_transform_point(g.root,&bottom,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
  // Check actual opaque row edges, not transparent padding of the larger
  // mounted canvas. Rider and monster share this one transform at all times.
  for(unsigned y=0;y<frame.header.h;++y){int left=-1,right=-1;
   for(unsigned x=0;x<frame.header.w;++x)if(frame.data[frame.header.stride*frame.header.h+y*frame.header.w+x]>=96){if(left<0)left=x;right=x;}
   if(left<0)continue;
   for(const int x:{left,right}){const auto pixel=image_point(mount,{x,int(y)});
    if(pixel.x<0||pixel.x>=410||pixel.y<top.y||pixel.y>=bottom.y)std::fprintf(stderr,"mounted clipping species=%u stage=%u avatar=%u sex=%u source=%d,%u pixel=%d,%d scene=%d..%d\n",g.s->monsters[g.riderIndex].species,g.s->monsters[g.riderIndex].stage,g.playerProfile.avatar,g.s->monsters[g.riderIndex].sex,x,y,pixel.x,pixel.y,top.y,bottom.y);
    assert(pixel.x>=0&&pixel.x<410&&pixel.y>=top.y&&pixel.y<bottom.y);
   }
  }
  return;
 }
 const auto onMount=image_point(mount,g.riderAnchor),onHero=image_point(g.riderImage,g.riderPivot);
 assert(std::abs(onMount.x-onHero.x)<=2&&std::abs(onMount.y-onHero.y)<=2);
 // The whole source frame fits, including the hero's head and boots.
 lv_point_t top{0,TOP+24},bottom{W,BOTTOM};lv_obj_transform_point(g.root,&top,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);lv_obj_transform_point(g.root,&bottom,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
 for(const auto p:{lv_point_t{4,4},lv_point_t{92,4},lv_point_t{4,92},lv_point_t{92,92}}){const auto pixel=image_point(g.riderImage,p);assert(pixel.x>=0&&pixel.x<410&&pixel.y>=top.y&&pixel.y<bottom.y);}
}
int main(){
 lv_init();auto* display=lv_display_create(410,502);std::vector<unsigned char> pixels(410*502*4);
 lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);lv_display_set_buffers(display,pixels.data(),nullptr,pixels.size(),LV_DISPLAY_RENDER_MODE_FULL);
 lv_display_set_flush_cb(display,[](lv_display_t* d,const lv_area_t*,unsigned char*){lv_display_flush_ready(d);});
 auto state=createGame(17,720);state.settings.setupComplete=1;state.monsterCount=state.partyCount=state.lineageCount=3;
 for(unsigned i=1;i<3;++i){state.monsters[i]=state.monsters[0];state.monsters[i].id=state.monsters[i].lineageId=state.nextMonsterId++;state.lineage[i]={state.monsters[i].id,0,0,0};}
 for(unsigned i=0;i<3;++i){state.party[i]=i;anchor_species(state,i,0,3);}state.world.x=4;state.world.y=3;state.world.inTown=0;sealState(state);
 UiHooks hooks{};hooks.responsive_input=true;hooks.ride_monster=[](){return anchorMount;};hw_ui_init(&state,hooks);
 #ifdef HW_SD_GRAPHICS
 assert(art::rider(0));setenv("EARTHWILD_SD_FAIL_READ","1",1);anchor_species(state,1,20,2);anchorMount=state.monsters[1].id;sealState(state);render();
 lv_obj_t* missing=nullptr;for(unsigned i=0;i<g.petCount;++i)if(g.petIndices[i]==1)missing=g.petImages[i];
 assert(missing&&lv_obj_has_flag(missing,LV_OBJ_FLAG_HIDDEN)&&g.riderImage&&lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));
 unsetenv("EARTHWILD_SD_FAIL_READ");render();assert(g.riderImage&&!lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));
 #endif
 const char* prefix=std::getenv("HW_RIDER_CAPTURE");unsigned cases=0,motions=0,mountedCases=0,heroTargets=0,limitedMotion=0,townSigns=0;
 for(unsigned species=0;species<kSpeciesCount;++species){if(!speciesTravelSkills(species))continue;
  for(unsigned stage=1;stage<=3;++stage)for(unsigned sex=0;sex<(species==20?2u:1u);++sex)for(unsigned avatar=0;avatar<2;++avatar)for(unsigned rank=0;rank<3;++rank){
   close();g.growthUntil=g.reactionUntil=g.walkingUntil=g.jiggleUntil=g.featureTransitionUntil=0;
   state.battle={};state.event={};state.party[0]=0;state.party[1]=1;state.party[2]=2;
   state.featuredSlot=rank?0:1;if(rank==2){state.party[1]=2;state.party[2]=1;}
   anchor_species(state,1,species,stage);state.monsters[1].sex=sex;anchorMount=state.monsters[1].id;sealState(state);g.profileLoaded=true;g.playerProfile.avatar=avatar;
   const auto preserved=state;render();lv_obj_update_layout(g.root);lv_refr_now(display);
   assert(g.riderIndex==1&&g.riderImage&&featuredPartySlot(state)==(rank?0u:1u));
   assert(g.petIndices[g.petCount-1]==(rank?0u:1u));assert(!std::memcmp(&state,&preserved,sizeof(state)));
   lv_obj_t* mount=nullptr;for(unsigned i=0;i<g.petCount;++i)if(g.petIndices[i]==1)mount=g.petImages[i];assert(mount);
   assert(lv_image_get_scale_x(mount)==(rank?116:168)*256/96);
   const auto* source=static_cast<const lv_image_dsc_t*>(lv_image_get_src(mount));assert(source&&source->header.cf==LV_COLOR_FORMAT_RGB565A8);
   if(g.mountedImage){
    #ifdef HW_SD_GRAPHICS
    assert(g.mountedImage==mount&&g.mountedFrame==(species>=22?art::chapterTwoMounted(species,stage,avatar):art::mounted(species,stage,avatar,sex)));
    if(g.mountedMotion.angle<80){assert(species>=22||(species==12&&stage==1&&avatar==1&&!rank));++limitedMotion;}
    #endif
    ++mountedCases;bool headTouchable=false;
    // The highest visible rider region must route to the companion, including
    // pixels above the former square on the taller poses. Some small stages
    // fit their entire rider inside that square already.
    const unsigned heroLimit=std::min(unsigned(source->header.h),std::max(unsigned(g.mountedFrame->originY),unsigned(g.mountedFrame->boundsTop+24)));
    for(unsigned y=0;y<heroLimit&&!headTouchable;++y)for(unsigned x=0;x<source->header.w&&!headTouchable;++x){
     if(source->data[source->header.stride*source->header.h+y*source->header.w+x]<160)continue;
     auto point=image_point(mount,{int(x),int(y)});auto* target=lv_indev_search_obj(lv_screen_active(),&point);headTouchable=target==g.riderHit;
    }
    if(!headTouchable)std::fprintf(stderr,"missing rider target species=%u stage=%u avatar=%u sex=%u rank=%u\n",species,stage,avatar,sex,rank);
    assert(headTouchable);++heroTargets;
   }else assert(source->data[source->header.stride*source->header.h+g.riderAnchor.y*source->header.w+g.riderAnchor.x]>=96);
   attached(mount);const auto decodes=art::codec::decode_count;const auto normalScale=lv_image_get_scale_x(mount);
   const int margin=g.mountedImage?companion_scale_margin(normalScale):3;
   for(int angle:{-80,-20,0,20,80})for(int scaleDelta:{-margin,margin})for(int lift:{-7,5}){
    int actualAngle=angle,actualLift=lift;unsigned actualScale=normalScale+scaleDelta;constrain_mounted_motion(mount,normalScale,actualAngle,actualScale,actualLift);
    lv_image_set_rotation(mount,actualAngle);lv_image_set_scale(mount,actualScale);lv_obj_set_style_translate_y(mount,actualLift,0);if(g.riderImage!=mount)lv_image_set_rotation(g.riderImage,actualAngle/4);position_rider(mount);attached(mount);++motions;
    if(prefix&&!rank&&angle==80&&scaleDelta==margin&&lift==-7){lv_refr_now(display);char name[192];std::snprintf(name,sizeof(name),"%s-%02u-%u-%u-%u%s-motion.bgra",prefix,species,stage,avatar,rank,species==20?(sex?"-male":"-female"):"");auto* out=std::fopen(name,"wb");assert(out);std::fwrite(pixels.data(),1,pixels.size(),out);std::fclose(out);}
   }
   assert(art::codec::decode_count==decodes);lv_image_set_rotation(mount,0);lv_image_set_scale(mount,normalScale);lv_obj_set_style_translate_y(mount,0,0);lv_image_set_rotation(g.riderImage,0);position_rider(mount);
   lv_obj_add_flag(mount,LV_OBJ_FLAG_HIDDEN);position_rider(mount);assert(lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));lv_obj_remove_flag(mount,LV_OBJ_FLAG_HIDDEN);position_rider(mount);assert(!lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));
   lv_image_set_src(mount,nullptr);position_rider(mount);assert(g.mountedImage==mount?!lv_image_get_src(mount):lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));safe_image_source(mount,source);position_rider(mount);assert(!lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));
   if(rank&&(speciesTravelSkills(species)&unsigned(RideSkill::Surf))){
    state.world.x=4;state.world.y=8;anchorMount=state.monsters[0].id;sealState(state);render();assert(g.riderIndex==1&&g.petIndices[g.petCount-1]==0&&featuredPartySlot(state)==0);
    auto battle=state;battle.encounterTickets=1;battle.completedEncounters=0;sealState(battle);assert(act(battle,{ActionKind::StartEncounter})&&activeBattleSlot(battle)==0);
    state=preserved;anchorMount=state.monsters[1].id;render();
   }else{auto battle=state;battle.encounterTickets=1;battle.completedEncounters=0;sealState(battle);assert(act(battle,{ActionKind::StartEncounter})&&activeBattleSlot(battle)==featuredPartySlot(state));}
   lv_obj_update_layout(g.root);lv_refr_now(display);
   if(prefix){
    for(unsigned i=0;i<g.petCount;++i)if(g.petIndices[i]==1)mount=g.petImages[i];
    char name[192];std::snprintf(name,sizeof(name),"%s-%02u-%u-%u-%u%s.bgra",prefix,species,stage,avatar,rank,species==20?(sex?"-male":"-female"):"");auto* out=std::fopen(name,"wb");assert(out);std::fwrite(pixels.data(),1,pixels.size(),out);std::fclose(out);
    if(!avatar&&!rank){const auto* frame=static_cast<const lv_image_dsc_t*>(lv_image_get_src(mount));std::snprintf(name,sizeof(name),"%s-%02u-%u%s.raw",prefix,species,stage,species==20?(sex?"-male":"-female"):"");out=std::fopen(name,"wb");assert(out&&frame);std::fwrite(frame->data,1,frame->data_size,out);std::fclose(out);}
   }
   #ifdef HW_SD_GRAPHICS
   const auto beforeTown=state;state.world.x=4;state.world.y=1;state.world.inTown=0;sealState(state);const auto townState=state;render();lv_obj_update_layout(g.root);
   assert(g.mountedImage&&g.locationSign&&g.riderIndex==1&&!std::memcmp(&state,&townState,sizeof(state)));
   lv_area_t sign{};lv_obj_get_coords(g.locationSign,&sign);sign.y2+=lv_area_get_height(&g.locationSignArea)-lv_obj_get_height(g.locationSign);lv_obj_get_transformed_area(g.locationSign,&sign,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
   // Independent pixel projection verifies that the sign AND its subtitle do
   // not cover either the mounted pair or the other party members.
   for(unsigned i=0;i<g.petCount;++i){auto* image=g.petImages[i];const auto* source=static_cast<const lv_image_dsc_t*>(lv_image_get_src(image));assert(source);
    for(unsigned y=0;y<source->header.h;++y)for(unsigned x=0;x<source->header.w;++x){if(source->data[source->header.stride*source->header.h+y*source->header.w+x]<96)continue;
     const auto point=image_point(image,{int(x),int(y)});const bool covered=point.x>=sign.x1&&point.x<=sign.x2&&point.y>=sign.y1&&point.y<=sign.y2;
     if(covered)std::fprintf(stderr,"town sign overlap species=%u stage=%u avatar=%u sex=%u rank=%u party=%u pixel=%d,%d\n",species,stage,avatar,sex,rank,i,point.x,point.y);
     assert(!covered);
    }
   }
   if(prefix&&species==12&&stage==1&&avatar==1){lv_refr_now(display);char name[256];std::snprintf(name,sizeof(name),"%s-town-tall-%u.bgra",prefix,rank);auto* out=std::fopen(name,"wb");assert(out);std::fwrite(pixels.data(),1,pixels.size(),out);std::fclose(out);}
   ++townSigns;state=beforeTown;
   #endif
   ++cases;
  }
 }
 #ifdef HW_SD_GRAPHICS
 assert(mountedCases==522&&heroTargets==522&&limitedMotion>=1&&townSigns==522);
 #endif
 std::printf("PASS %u rider scenes (%u unified mounted frames with %u hero tap targets; %u tall-pose motion limit; %u clear town signs) and %u breathing/walk/jiggle extremes: every species/stage/avatar/form/front/rear preserves scale, has no clipping/per-frame decoding/orphan hero, automatic fallback preserves battle frontline and byte-exact synthetic saves\n",cases,mountedCases,heroTargets,limitedMotion,townSigns,motions);
}
