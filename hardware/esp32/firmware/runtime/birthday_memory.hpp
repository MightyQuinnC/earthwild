#pragma once
#include "platform_store.hpp"
#include "archive_transaction.hpp"
#include <cstring>
#include <limits>

namespace hw {
// A birthday keeps the portraits exactly as collected that year. Independent
// records leave the portable game, family archive, and settings schema intact.
struct BirthdayMemory {
  hearthwild::GameUuid game{};
  std::uint16_t year=0;
  std::uint8_t avatar=0;
  char playerName[20]{};
  std::uint64_t counts[hearthwild::kSpeciesCount * 3]{};
  std::uint64_t total=0;
};
inline void birthdayPut(std::vector<std::uint8_t>& b,unsigned at,std::uint64_t v,unsigned n) {
  for(unsigned i=0;i<n;++i)b[at+i]=static_cast<std::uint8_t>(v>>(8*i));
}
inline std::uint64_t birthdayGet(const std::vector<std::uint8_t>& b,unsigned at,unsigned n) {
  std::uint64_t v=0;for(unsigned i=0;i<n;++i)v|=std::uint64_t(b[at+i])<<(8*i);return v;
}
inline bool validBirthday(const BirthdayMemory& m) {
  if(m.year<2000||m.year>2099||m.avatar>1||(!m.game.low&&!m.game.high))return false;
  char name[20]{};if(!std::memchr(m.playerName,0,20)||!normalizePlayerName(m.playerName,name)||std::memcmp(name,m.playerName,20))return false;
  std::uint64_t total=0;for(auto n:m.counts){if(UINT64_MAX-total<n)return false;total+=n;}return total==m.total;
}
inline std::vector<std::uint8_t> encodeBirthday(const BirthdayMemory& m) {
  if(!validBirthday(m))return {};
  static_assert(hearthwild::kSpeciesCount*3==180,"Birthday5 adds Sandsting without moving old entries");
  const bool expanded=m.counts[177]||m.counts[178]||m.counts[179];
  const unsigned count=expanded?180:177,totalAt=48+count*8,crcAt=totalAt+12;
  std::vector<std::uint8_t> b(crcAt+4,0);std::memcpy(b.data(),"HWBC",4);
  birthdayPut(b,4,expanded?5:4,2);birthdayPut(b,6,m.year,2);birthdayPut(b,8,m.game.low,8);birthdayPut(b,16,m.game.high,8);
  b[24]=m.avatar;std::memcpy(b.data()+28,m.playerName,20);
  for(unsigned i=0;i<count;++i)birthdayPut(b,48+i*8,m.counts[i],8);
  birthdayPut(b,totalAt,m.total,8);birthdayPut(b,crcAt,crc32(b.data(),crcAt),4);return b;
}
inline bool decodeBirthday(const std::vector<std::uint8_t>& b,BirthdayMemory& out) {
  if(b.size()<8||std::memcmp(b.data(),"HWBC",4))return false;
  const auto version=birthdayGet(b,4,2);const unsigned count=version==1?60:version==2?63:version==3?66:version==5?180:177,totalAt=48+count*8,crcAt=totalAt+12;
  if((version!=1&&version!=2&&version!=3&&version!=4&&version!=5)||b.size()!=crcAt+4||birthdayGet(b,crcAt,4)!=crc32(b.data(),crcAt))return false;
  BirthdayMemory m{};m.year=birthdayGet(b,6,2);m.game={birthdayGet(b,8,8),birthdayGet(b,16,8)};m.avatar=b[24];
  std::memcpy(m.playerName,b.data()+28,20);for(unsigned i=0;i<count;++i)m.counts[i]=birthdayGet(b,48+i*8,8);m.total=birthdayGet(b,totalAt,8);
  if(!validBirthday(m))return false;
  out=m;return true;
}
inline void birthdayKey(hearthwild::GameUuid uuid,unsigned year,char (&key)[16]) {
  std::uint64_t h=1469598103934665603ull;
  const std::uint64_t parts[]={uuid.low,uuid.high,year};for(auto p:parts)for(unsigned i=0;i<8;++i){h^=(p>>(i*8))&255;h*=1099511628211ull;}
  key[0]=year?'c':'p';for(unsigned i=1;i<14;++i){key[i]="0123456789abcdefghijklmnopqrstuvwxyz"[h%36];h/=36;}key[14]=0;
}
inline bool birthdaySameGame(const BirthdayMemory& m,hearthwild::GameUuid uuid){return m.game.low==uuid.low&&m.game.high==uuid.high;}
inline bool captureBirthday(const hearthwild::State& s,hearthwild::FamilyArchive& archive,const PlatformProfile& p,unsigned year,BirthdayMemory& out) {
  BirthdayMemory m{};m.game=s.gameUuid;m.year=year;m.avatar=p.avatar;std::memcpy(m.playerName,p.playerName,20);
  auto add=[&](unsigned species,unsigned stage){if(species>=hearthwild::kSpeciesCount||stage<1||stage>3||m.total==UINT64_MAX)return false;++m.counts[species*3+stage-1];++m.total;return true;};
  for(unsigned i=0;i<s.monsterCount;++i)if(!add(s.monsters[i].species,s.monsters[i].stage))return false;
  std::uint64_t expected=0;for(auto n:s.ownedSpecies){if(UINT64_MAX-expected<n)return false;expected+=n;}
  if(expected<m.total)return false;
  hearthwild::EntityId after=0;bool more=expected>m.total;
  while(more){hearthwild::FamilyNode rows[4]{};std::uint8_t n=0;
    if(listColdFamily(s,archive,after,rows,4,n,more,true)!=hearthwild::ArchiveStatus::Ok||n>4||(!n&&more))return false;
    for(unsigned i=0;i<n;++i){if(rows[i].id<=after||!(rows[i].flags&hearthwild::FamilyCold))return false;
      for(unsigned j=0;j<s.monsterCount;++j)if(rows[i].id==s.monsters[j].id)return false;
      after=rows[i].id;if(!add(rows[i].species,rows[i].stage)||m.total>expected)return false;}
  }
  for(unsigned i=0;i<hearthwild::kSpeciesCount;++i)if(m.counts[i*3]+m.counts[i*3+1]+m.counts[i*3+2]!=s.ownedSpecies[i])return false;
  if(!validBirthday(m))return false;
  out=m;return true;
}
class BirthdayAlbum {
  PlatformStore& store_;
  hearthwild::GameUuid cachedGame_{};
  bool pendingLoaded_=false;
  unsigned pending_=0;
public:
  explicit BirthdayAlbum(PlatformStore& s):store_(s){}
  bool load(hearthwild::GameUuid uuid,unsigned year,BirthdayMemory& out) {
    char key[16];birthdayKey(uuid,year,key);std::vector<std::uint8_t>b;
    return store_.readValue(key,b)==ReadStatus::Ok&&decodeBirthday(b,out)&&birthdaySameGame(out,uuid)&&out.year==year;
  }
  bool keep(const BirthdayMemory& m) {
    auto b=encodeBirthday(m);if(b.empty())return false;
    char key[16];birthdayKey(m.game,m.year,key);std::vector<std::uint8_t>old;
    const auto status=store_.readValue(key,old);
    if(status==ReadStatus::Ok){BirthdayMemory stored{};return decodeBirthday(old,stored)&&birthdaySameGame(stored,m.game)&&stored.year==m.year;}
    if(status!=ReadStatus::Missing||!store_.writeValue(key,b))return false;
    std::vector<std::uint8_t>check;return store_.readValue(key,check)==ReadStatus::Ok&&check==b;
  }
  unsigned pending(hearthwild::GameUuid uuid) {
    if(pendingLoaded_&&cachedGame_.low==uuid.low&&cachedGame_.high==uuid.high)return pending_;
    cachedGame_=uuid;pendingLoaded_=true;pending_=0;char key[16];birthdayKey(uuid,0,key);
    std::vector<std::uint8_t>b;BirthdayMemory m{};
    if(store_.readValue(key,b)==ReadStatus::Ok&&decodeBirthday(b,m)&&birthdaySameGame(m,uuid))pending_=m.year;
    return pending_;
  }
  bool show(const BirthdayMemory& m) {
    if(!keep(m))return false;
    BirthdayMemory stored{};if(!load(m.game,m.year,stored))return false;
    char key[16];birthdayKey(m.game,0,key);auto b=encodeBirthday(stored);
    if(!store_.writeValue(key,b))return false;
    std::vector<std::uint8_t>check;if(store_.readValue(key,check)!=ReadStatus::Ok||check!=b)return false;
    cachedGame_=m.game;pendingLoaded_=true;pending_=m.year;return true;
  }
  bool dismiss(hearthwild::GameUuid uuid) {
    char key[16];birthdayKey(uuid,0,key);if(!store_.writeValue(key,{0}))return false;
    cachedGame_=uuid;pendingLoaded_=true;pending_=0;return true;
  }
  unsigned years(hearthwild::GameUuid uuid,std::uint16_t* out,unsigned capacity) {
    unsigned count=0;BirthdayMemory m{};for(unsigned y=2099;y>=2000&&count<capacity;--y)if(load(uuid,y,m))out[count++]=y;return count;
  }
};
} // namespace hw
