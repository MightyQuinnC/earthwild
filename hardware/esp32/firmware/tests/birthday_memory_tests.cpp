#include "baby_fixture.hpp"
#include "../runtime/birthday_memory.hpp"
#include "../runtime/archive_blobs.hpp"
#include <cassert>
#include <cstdio>
#include <map>
#include <string>
using namespace hearthwild;
struct Store:hw::PlatformStore {
 std::map<std::string,std::vector<std::uint8_t>> data;bool fail=false;
 hw::ReadStatus read(unsigned,std::vector<std::uint8_t>&)override{return hw::ReadStatus::Missing;}
 bool write(unsigned,const std::vector<std::uint8_t>&)override{return false;}
 hw::ReadStatus readValue(const char*k,std::vector<std::uint8_t>&v)override{if(!data.count(k))return hw::ReadStatus::Missing;v=data[k];return hw::ReadStatus::Ok;}
 bool writeValue(const char*k,const std::vector<std::uint8_t>&v)override{if(fail)return false;data[k]=v;return true;}
};
struct Blobs:hw::ArchiveBlobStore {
 std::map<std::uint64_t,std::vector<std::uint8_t>> data;std::uint64_t seq=0;
 hw::BlobStatus read(std::uint64_t id,std::vector<std::uint8_t>&b)override{if(!data.count(id))return hw::BlobStatus::Missing;b=data[id];return hw::BlobStatus::Ok;}
 hw::BlobStatus reserveSequence(std::uint64_t&id)override{id=++seq;return hw::BlobStatus::Ok;}
 hw::BlobStatus writeNew(std::uint64_t id,const std::vector<std::uint8_t>&b)override{data[id]=b;return hw::BlobStatus::Ok;}
};
int main(){
 Store store;hw::BirthdayAlbum album(store);Blobs blobs;FamilyArchive archive(blobs);
 auto s=createBabyFixture(37,720);const auto original=s;hw::PlatformProfile p{};std::snprintf(p.playerName,20,"Quinn");p.avatar=1;
 hw::BirthdayMemory card{},loaded{};assert(hw::captureBirthday(s,archive,p,2026,card)&&card.total==1&&card.counts[s.monsters[0].species*3+s.monsters[0].stage-1]==1);
 auto bytes=hw::encodeBirthday(card);assert(bytes.size()==1480&&hw::decodeBirthday(bytes,loaded)&&loaded.year==2026);bytes[60]^=1;assert(!hw::decodeBirthday(bytes,loaded));
 auto bad=card;bad.total=2;assert(hw::encodeBirthday(bad).empty());bad=card;bad.counts[1]=UINT64_MAX;assert(hw::encodeBirthday(bad).empty());
 store.fail=true;assert(!album.show(card)&&!album.pending(s.gameUuid));store.fail=false;assert(album.show(card)&&album.pending(s.gameUuid)==2026);
 hw::BirthdayAlbum reboot(store);assert(reboot.pending(s.gameUuid)==2026&&reboot.load(s.gameUuid,2026,loaded));
 // A new year/stage/species cannot rewrite the memory of this birthday.
 auto changed=card;changed.counts[0]=0;changed.counts[59]=1;changed.avatar=0;assert(album.keep(changed));assert(album.load(s.gameUuid,2026,loaded)&&loaded.avatar==1&&loaded.counts[59]==0);
 auto next=card;next.year=2027;assert(album.keep(next));std::uint16_t years[100]{};assert(album.years(s.gameUuid,years,100)==2&&years[0]==2027&&years[1]==2026);
 GameUuid other=s.gameUuid;++other.low;assert(!album.load(other,2026,loaded)&&!album.pending(other));
 store.fail=true;assert(!reboot.dismiss(s.gameUuid)&&reboot.pending(s.gameUuid)==2026);store.fail=false;assert(reboot.dismiss(s.gameUuid));hw::BirthdayAlbum afterClose(store);assert(!afterClose.pending(s.gameUuid)&&afterClose.load(s.gameUuid,2026,loaded));
 // A cold resident is included, without bringing it out of the stable.
 ArchiveBatch batch{};batch.count=1;batch.records[0].kind=ArchiveRecordKind::Birth;auto& node=batch.records[0].birth;node.id=100;node.generation=1;node.species=2;node.stage=3;node.sex=1;node.flags=FamilyCold;
 assert(archive.appendBatch(s.gameUuid,{},batch,s.archiveHead)==ArchiveStatus::Ok);++s.ownedSpecies[2];
 assert(hw::captureBirthday(s,archive,p,2028,card)&&card.total==2&&card.counts[8]==1);
 const auto withCold=s;blobs.data.clear();assert(!hw::captureBirthday(s,archive,p,2029,card)&&!std::memcmp(&s,&withCold,sizeof(s)));
 assert(!std::memcmp(&original.monsters,&s.monsters,sizeof(s.monsters)));
 puts("PASS birthday CRC, immutable year/portraits, warm+cold roster, missing archive, storage failures/retry, restart/midnight pending, explicit close, UUID isolation and unchanged monsters");
}
