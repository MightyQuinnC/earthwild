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
 lv_obj_update_layout(g.root);const auto onMount=image_point(mount,g.riderAnchor),onHero=image_point(g.riderImage,g.riderPivot);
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
 const char* prefix=std::getenv("HW_RIDER_CAPTURE");unsigned cases=0,motions=0;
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
   if(speciesTravelSkills(species)&unsigned(RideSkill::Surf))assert(source->data[source->header.stride*source->header.h+g.riderAnchor.y*source->header.w+g.riderAnchor.x]>=96);
   attached(mount);const auto decodes=art::codec::decode_count;const auto normalScale=lv_image_get_scale_x(mount);
   for(int angle:{-80,-20,0,20,80})for(int lift:{-7,5}){
    lv_image_set_rotation(mount,angle);lv_image_set_scale(mount,normalScale+(angle<0?-3:3));lv_obj_set_style_translate_y(mount,lift,0);lv_image_set_rotation(g.riderImage,angle/4);position_rider(mount);attached(mount);++motions;
   }
   assert(art::codec::decode_count==decodes);lv_image_set_rotation(mount,0);lv_image_set_scale(mount,normalScale);lv_obj_set_style_translate_y(mount,0,0);lv_image_set_rotation(g.riderImage,0);position_rider(mount);
   lv_obj_add_flag(mount,LV_OBJ_FLAG_HIDDEN);position_rider(mount);assert(lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));lv_obj_remove_flag(mount,LV_OBJ_FLAG_HIDDEN);position_rider(mount);assert(!lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));
   lv_image_set_src(mount,nullptr);position_rider(mount);assert(lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));safe_image_source(mount,source);position_rider(mount);assert(!lv_obj_has_flag(g.riderImage,LV_OBJ_FLAG_HIDDEN));
   if(rank&&(speciesTravelSkills(species)&unsigned(RideSkill::Surf))){
    state.world.x=4;state.world.y=8;anchorMount=state.monsters[0].id;sealState(state);render();assert(g.riderIndex==1&&g.petIndices[g.petCount-1]==0&&featuredPartySlot(state)==0);
    auto battle=state;battle.encounterTickets=1;battle.completedEncounters=0;sealState(battle);assert(act(battle,{ActionKind::StartEncounter})&&activeBattleSlot(battle)==0);
    state=preserved;anchorMount=state.monsters[1].id;render();
   }else{auto battle=state;battle.encounterTickets=1;battle.completedEncounters=0;sealState(battle);assert(act(battle,{ActionKind::StartEncounter})&&activeBattleSlot(battle)==featuredPartySlot(state));}
   lv_obj_update_layout(g.root);lv_refr_now(display);
   if(prefix&&((speciesTravelSkills(species)&unsigned(RideSkill::Surf))||rank==0)){
    char name[192];std::snprintf(name,sizeof(name),"%s-%02u-%u-%u-%u%s.bgra",prefix,species,stage,avatar,rank,species==20?(sex?"-male":"-female"):"");auto* out=std::fopen(name,"wb");assert(out);std::fwrite(pixels.data(),1,pixels.size(),out);std::fclose(out);
    if(!avatar&&!rank){const auto* frame=static_cast<const lv_image_dsc_t*>(lv_image_get_src(mount));std::snprintf(name,sizeof(name),"%s-%02u-%u.raw",prefix,species,stage);out=std::fopen(name,"wb");assert(out&&frame);std::fwrite(frame->data,1,frame->data_size,out);std::fclose(out);}
   }
   ++cases;
  }
 }
 std::printf("PASS %u rider scenes and %u breathing/walk/jiggle extremes: every mount/stage/avatar/front/rear, aquatic opaque seat support, attached pivots within2px, no clipping or per-frame decoding, hidden/missing mount suppresses hero, automatic fallback preserves battle frontline and byte-exact synthetic saves\n",cases,motions);
}
