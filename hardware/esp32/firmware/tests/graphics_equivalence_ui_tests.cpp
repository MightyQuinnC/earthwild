#define main prior_touch_tests
#include "touch_controls_ui_tests.cpp"
#undef main
int main(){lv_init();
#ifdef HW_SD_GRAPHICS
 auto* out=std::fopen("/tmp/ew108-sd-pixels.txt","wb");
#else
 auto* out=std::fopen("/tmp/ew108-embedded-pixels.txt","wb");
#endif
 assert(out);unsigned count=0;auto emit=[&](const char* key,const lv_image_dsc_t* image){assert(image&&image->data);std::fprintf(out,"%s %u %u %u %u %u\n",key,unsigned(image->header.cf),unsigned(image->header.w),unsigned(image->header.h),unsigned(image->data_size),hw::crc32(image->data,image->data_size));++count;};char key[96];
 for(unsigned species=0;species<kSpeciesCount;++species)for(unsigned stage=1;stage<=3;++stage){for(unsigned pose=0;pose<4;++pose){std::snprintf(key,sizeof(key),"monster-%u-%u-%u",species,stage,pose);emit(key,art::monster(kSpecies[species].id,stage,pose));}for(unsigned mood=0;mood<5;++mood){std::snprintf(key,sizeof(key),"mood-%u-%u-%u",species,stage,mood);emit(key,art::monster_mood(kSpecies[species].id,stage,art::Mood(mood)));art::trim_mood_cache(0);art::trim_nythera_cache(0);art::trim_silver_cache(0);}}
 for(unsigned sex=0;sex<2;++sex)for(unsigned stage=1;stage<=3;++stage)for(unsigned mood=0;mood<5;++mood){std::snprintf(key,sizeof(key),"nythera-%u-%u-%u",sex,stage,mood);emit(key,art::nythera(stage,sex,art::Mood(mood)));art::trim_nythera_cache(0);}
 for(auto category:{"terrain","town","care"})for(unsigned i=0;i<64;++i)if(auto* image=art::tile(category,i)){std::snprintf(key,sizeof(key),"%s-%u",category,i);emit(key,image);}
 for(unsigned i=0;i<2;++i){std::snprintf(key,sizeof(key),"player-%u",i);emit(key,art::player(i));}
 auto trim=[](){
#ifdef HW_SD_GRAPHICS
 trim_sd_scenes(0);
#endif
 };
#define SCENE(name) emit(#name,&name);trim()
 SCENE(homeRoomImage);SCENE(innRoomImage);SCENE(innExteriorImage);SCENE(homeExteriorImage);SCENE(campSceneImage);SCENE(homeYardImage);
 for(unsigned i=0;i<9;++i){std::snprintf(key,sizeof(key),"world-%u",i);emit(key,worldSceneImageFrames[i]);trim();}
 for(unsigned i=0;i<5;++i){std::snprintf(key,sizeof(key),"traveler-%u",i);emit(key,travelerImages[i]);trim();}
 for(unsigned i=0;i<16;++i){std::snprintf(key,sizeof(key),"town-building-%u",i);emit(key,art::town_building(i));art::trim_town_cache(0);}
 for(unsigned i=0;i<3;++i){std::snprintf(key,sizeof(key),"town-ground-%u",i);emit(key,art::town_ground_image(i));art::trim_town_cache(0);}
 for(unsigned i=19;i<132;++i){std::snprintf(key,sizeof(key),"town-new-%u",i);emit(key,art::town_frame(i));art::trim_town_cache(0);}
 emit("title",art::title_cover());art::release_title();std::fclose(out);std::printf("PASS %u image dimensions/formats/pixel CRC records written for embedded-vs-SD comparison\n",count);}
