#pragma once
#include "assets.h"
namespace hearthwild::art {
enum class Mood : unsigned char { Happy,NotHappy,Sad,Angry,Sleeping,KnockedOut };
const lv_image_dsc_t* monster_mood(const char*,int,Mood);
void release_mood_cache();void trim_mood_cache(unsigned keep);
unsigned mood_cache_frames();
constexpr unsigned mood_frame_count=300;
}
