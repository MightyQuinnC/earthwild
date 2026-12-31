#include "../runtime/item_catalog.hpp"
#include "../runtime/save_journal.hpp"
#include <array>
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace hw;using namespace hearthwild;
static void put(std::uint8_t* p,std::uint64_t value,unsigned size){for(unsigned i=0;i<size;++i)p[i]=value>>(i*8);}
static void seal(std::vector<std::uint8_t>& raw){put(raw.data()+raw.size()-4,crc32(raw.data(),raw.size()-4),4);}
static PlatformProfile profile(const State& s){PlatformProfile p{};std::snprintf(p.playerName,sizeof(p.playerName),"Save Walker");p.checkpointRawSecond=p.checkpointUtcSecond=s.wallMinute*60;p.processedUtcMinute=p.checkpointLocalMinute=s.wallMinute;p.checkpointElapsedSecond=s.elapsedSecond;p.chestItems[3]=31;p.rareBondGifts[2]=7;p.catalogItems[7]=19;p.learnedHints=13;p.linkDevice=true;return p;}
// Synthetic old-version packets: version-specific fields and the original CRC.
static std::vector<std::uint8_t> legacy(const PlatformProfile& p,unsigned version,const std::array<std::uint64_t,4>& until){
 std::vector<std::uint8_t> raw;assert(encodePlatformProfile(p,raw)&&raw.size()==280);put(raw.data()+4,version,2);std::memset(raw.data()+220,0,32);for(unsigned i=0;i<4;++i)put(raw.data()+220+i*8,until[i],8);if(version==9)std::memset(raw.data()+265,0,11);seal(raw);return raw;
}
int main(){
 auto game=createGame(72,720);game.settings.setupComplete=1;game.elapsedSecond=1000;sealState(game);const auto original=game;
 // Active old timers become full budgets; old expired timestamps only mark ever-used.
 auto p=profile(game);p.catalogItems[0]=4;p.catalogItems[8]=2;p.catalogItems[10]=3;const auto raw9=legacy(p,9,{1300,900,1600,0});PlatformProfile decoded{};
 assert(decodePlatformProfile(raw9.data(),raw9.size(),decoded)&&decoded.stepCharmSteps==1200&&decoded.lureSteps==0&&decoded.xpSteps==1200&&decoded.quietMistSteps==0&&decoded.boostSeen==7);
 for(auto expiry:decoded.boostUntil)assert(!expiry);
 assert(decoded.catalogItems[0]==4&&decoded.catalogItems[8]==2&&decoded.catalogItems[10]==3&&decoded.catalogItems[7]==19&&decoded.chestItems[3]==31&&decoded.rareBondGifts[2]==7&&decoded.learnedHints==13&&decoded.linkDevice&&!std::strcmp(decoded.playerName,"Save Walker"));
 assert(platformProfileMatchesState(decoded,game)&&!std::memcmp(&game,&original,sizeof(game)));
 // A v10 physical balance takes precedence over any active timer for the same effect.
 p=profile(game);p.catalogItems[12]=5;p.catalogItems[13]=6;p.catalogItems[14]=7;p.lureSteps=619;p.xpSteps=517;const auto raw10=legacy(p,10,{1400,1500,1600,0});
 assert(decodePlatformProfile(raw10.data(),raw10.size(),decoded)&&decoded.stepCharmSteps==1200&&decoded.lureSteps==619&&decoded.xpSteps==517&&decoded.catalogItems[12]==5&&decoded.catalogItems[13]==6&&decoded.catalogItems[14]==7&&decoded.boostSeen==7);
 std::vector<std::uint8_t> latest;assert(encodePlatformProfile(decoded,latest)&&latest.size()==280&&latest[4]==11);PlatformProfile reboot{};assert(decodePlatformProfile(latest.data(),latest.size(),reboot)&&reboot.lureSteps==619&&reboot.xpSteps==517&&reboot.stepCharmSteps==1200&&reboot.boostSeen==7&&platformProfileMatchesState(reboot,game));
 // No elapsed-time update can spend the newly converted balance.
 game.elapsedSecond+=999999;sealState(game);for(unsigned type=0;type<3;++type)assert(catalogBoostActive(reboot,game,type));assert(catalogAddSteps(game,reboot,1,nullptr,true)&&reboot.stepCharmSteps==1199&&reboot.lureSteps==618&&reboot.xpSteps==516);
 // Legacy Quiet Mist receives the same physical-step conversion and remains an independent seen type.
 const auto quietRaw=legacy(profile(original),9,{0,0,0,1600});assert(decodePlatformProfile(quietRaw.data(),quietRaw.size(),decoded)&&decoded.quietMistSteps==1200&&decoded.boostSeen==8&&catalogEncounterRate(decoded,game)==50);
 // An entirely expired legacy set stays inactive and grey after a v11 round trip.
 const auto expired=legacy(profile(original),9,{1000,999,998,997});assert(decodePlatformProfile(expired.data(),expired.size(),decoded)&&decoded.boostSeen==15);for(unsigned type=0;type<4;++type)assert(!catalogBoostActive(decoded,game,type)&&catalogBoostSeen(decoded,type));assert(encodePlatformProfile(decoded,latest)&&latest[4]==11&&decodePlatformProfile(latest.data(),latest.size(),reboot)&&reboot.boostSeen==15);
 // v11 reserved bytes, marker bits, step limits, duplicate mirrors and CRC all validate before replacement.
 const auto good=reboot;auto corrupt=latest;corrupt[229]=1;seal(corrupt);assert(!decodePlatformProfile(corrupt.data(),corrupt.size(),reboot));corrupt=latest;corrupt[228]=16;seal(corrupt);assert(!decodePlatformProfile(corrupt.data(),corrupt.size(),reboot));corrupt=latest;put(corrupt.data()+220,1201,2);seal(corrupt);assert(!decodePlatformProfile(corrupt.data(),corrupt.size(),reboot));corrupt=latest;put(corrupt.data()+271,1,2);seal(corrupt);assert(!decodePlatformProfile(corrupt.data(),corrupt.size(),reboot));corrupt=latest;corrupt[200]^=1;assert(!decodePlatformProfile(corrupt.data(),corrupt.size(),reboot));assert(!std::memcmp(&reboot,&good,sizeof(reboot)));
 // Preferred ride persistence uses only v11 reserved bytes and accepts stale IDs.
 PlatformProfile rideOnly{};rideOnly.rideMonsterId=0xfedcba9876543210ull;assert(validPlatformProfile(rideOnly)&&encodePlatformProfile(rideOnly,latest)&&latest.size()==280&&latest[4]==11);assert(decodePlatformProfile(latest.data(),latest.size(),reboot)&&reboot.rideMonsterId==rideOnly.rideMonsterId&&reboot.boostSeen==0);for(unsigned type=0;type<4;++type)assert(!catalogBoostSeen(reboot,type));rideOnly.rideMonsterId=0;assert(encodePlatformProfile(rideOnly,latest)&&latest.size()==192);
 // Older no-catalog packets still retain their original compact sizes and fields.
 PlatformProfile empty{};assert(encodePlatformProfile(empty,latest)&&latest.size()==192&&decodePlatformProfile(latest.data(),latest.size(),reboot));empty.rareBondGifts[1]=5;assert(encodePlatformProfile(empty,latest)&&latest.size()==200&&decodePlatformProfile(latest.data(),latest.size(),reboot)&&reboot.rareBondGifts[1]==5);
 puts("PASS v9/v10 boost migration, exact partial step-counter preservation, inactive grey markers, v11 280-byte round trip, untouched inventory/monsters/profile identity, strict reserved/mirror/CRC validation, old compact profiles");
}
