#include "../runtime/update_track.hpp"
#include <cassert>
#include <initializer_list>
#include <cstdio>
int main(){
 for(bool currentSd:{false,true})for(bool selectedSd:{false,true}){
  assert(hw::updateTrack(true,currentSd,selectedSd)==currentSd);
  assert(hw::updateTrack(false,currentSd,selectedSd)==selectedSd);
  assert(!hw::updateOffered(111,currentSd,110,selectedSd));
  assert(hw::updateOffered(111,currentSd,112,selectedSd));
  assert(hw::updateOffered(111,currentSd,111,selectedSd)==(currentSd!=selectedSd));
 }
 puts("PASS automatic track isolation, explicit same-version migration/return, no downgrade, normal upgrades for both options");
}
