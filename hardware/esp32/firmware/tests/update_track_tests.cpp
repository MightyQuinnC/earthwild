#include "../runtime/update_track.hpp"
#include <cassert>
#include <initializer_list>
#include <cstdio>
int main(){
 for(bool currentSd:{false,true})for(bool selectedSd:{false,true}){
  assert(hw::updateTrack(true,currentSd,selectedSd)==currentSd);
  assert(hw::updateTrack(false,currentSd,selectedSd)==(currentSd||selectedSd));
  assert(!hw::updateOffered(111,currentSd,110,selectedSd));
  assert(hw::updateOffered(111,currentSd,112,selectedSd));
  assert(hw::updateOffered(111,currentSd,111,selectedSd)==(currentSd!=selectedSd));
 }
 for(bool currentSd:{false,true})for(bool card:{false,true}){assert(hw::updateStorageAllowed(true,currentSd,card)==card);assert(hw::updateStorageAllowed(false,currentSd,card)==(!currentSd&&!card));assert(!card||hw::updateTrack(false,currentSd,false,card));}
 puts("PASS SD-present/SD-installed downgrade protection, card-aware disabled choices; automatic track isolation, same-version migration only when permitted, no downgrade, normal upgrades for both options");
}
