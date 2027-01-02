#pragma once
#include "lvgl.h"
#include "mounted_assets.hpp"

namespace hearthwild::art {
// SD-only original Chapter Two artwork. Existing Chapter One IDs/pixels stay
// unchanged. All lookup arguments are checked; missing blobs return nullptr.
// species22..58 plus Chapter One desert companion59; stage1=Baby,2=Young,3=Adult;
// mood0=Happy,1=NotHappy,2=Sad,3=Angry,4=Sleeping.
// world1=sky,2=sea; region0..4. town=false adventure, true local ground.
// props:0landing home,1Magic Stable,2breeder/nursery,3egg shrine,
//       4vessel repair(state0=quest1 hull,1=quest2 drive,2=quest3 ready); other props ignore state.
// NPC0Vexa,1Jun Vale,2Oda,3Sella,4Pella,5Ma Tavi,6Rusk Fenn,7Reed.
#ifdef HW_SD_GRAPHICS
const lv_image_dsc_t* chapterTwoMonster(unsigned species, int stage, unsigned mood=0);
const MountedSprite* chapterTwoMounted(unsigned species, int stage, unsigned avatar);
const lv_image_dsc_t* chapterTwoScene(unsigned world, unsigned region, bool town=false);
const lv_image_dsc_t* chapterTwoProp(unsigned world, unsigned kind, unsigned state=0);
const lv_image_dsc_t* chapterTwoNpc(unsigned id);
// Call only after deleting all old objects that referenced these descriptors.
void trimChapterTwoCache(unsigned keep);
#else
inline const lv_image_dsc_t* chapterTwoMonster(unsigned,int,unsigned=0){return nullptr;}
inline const MountedSprite* chapterTwoMounted(unsigned,int,unsigned){return nullptr;}
inline const lv_image_dsc_t* chapterTwoScene(unsigned,unsigned,bool=false){return nullptr;}
inline const lv_image_dsc_t* chapterTwoProp(unsigned,unsigned,unsigned=0){return nullptr;}
inline const lv_image_dsc_t* chapterTwoNpc(unsigned){return nullptr;}
inline void trimChapterTwoCache(unsigned){}
#endif
} // namespace hearthwild::art
