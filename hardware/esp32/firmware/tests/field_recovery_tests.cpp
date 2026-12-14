#include "../core/hearthwild.hpp"
#include "../runtime/platform_clock.hpp"
#include <cassert>
#include <cstring>
#include <vector>
#include <cstdio>
using namespace hearthwild;
int main(){
 auto names=createGame(17,720);const auto id=names.monsters[0].id;const auto original=names;
 assert(renameMonster(names,id,"  Jelly Bean  ")&&!std::strcmp(names.monsters[0].nickname,"Jelly Bean")&&validateState(names));
 assert(names.monsters[0].id==id&&names.monsters[0].hp==original.monsters[0].hp&&names.totalSteps==original.totalSteps);
 auto named=names;assert(!renameMonster(names,id," ")&&!renameMonster(names,id,"this name is much too long")&&!renameMonster(names,id,"bad\nname")&&!renameMonster(names,id+100,"Other"));assert(!std::memcmp(&named,&names,sizeof(names)));
 FamilyNode node{};assert(familyNode(names,id,node)==ArchiveStatus::Ok&&!std::strcmp(node.nickname,"Jelly Bean"));
 State loaded{};assert(importStatePayload(&names,sizeof(names),loaded)&&!std::strcmp(loaded.monsters[0].nickname,"Jelly Bean"));
 // Retirement snapshots use the current name so future lineage keeps it.
 names.monsters[1]=names.monsters[0];names.monsters[1].id=names.monsters[1].lineageId=names.nextMonsterId++;names.monsterCount=names.lineageCount=2;names.lineage[1]={names.monsters[1].id,0,0,1};names.ownedSpecies[0]=2;sealState(names);
 names.monsters[1].hibernating=1;sealState(names);auto retired=names;assert(coldArchive(retired,1));std::uint32_t cursor=0;ArchiveBatch batch{};bool done=false,found=false;
 while(!done){assert(archiveDeltaBatch(names,retired,cursor,batch,done)==ArchiveStatus::Ok);for(unsigned i=0;i<batch.count;++i)if(batch.records[i].kind==ArchiveRecordKind::ColdPet){assert(!std::strcmp(batch.records[i].pet.family.nickname,"Jelly Bean"));found=true;}}assert(found);
 auto s=createGame(17,720);s.world.x=4;s.world.y=5;s.world.revealed[49]=1;s.world.visited[49]=1;s.world.inTown=s.world.camp=0;s.inventory.medicine=s.inventory.ether=4;s.monsters[0].hp=1;s.monsters[0].mp=0;sealState(s);assert(validateState(s));
 const auto hp=stats(s.monsters[0]).hp;assert(act(s,{ActionKind::UseMedicine,0}));assert(s.monsters[0].hp>1&&s.inventory.medicine==3);assert(act(s,{ActionKind::UseEther,0}));assert(s.monsters[0].mp>0&&s.inventory.ether==3);
 s.monsters[0].hp=hp;s.monsters[0].mp=stats(s.monsters[0]).mp;sealState(s);auto before=s;assert(!act(s,{ActionKind::UseMedicine,0}));assert(!act(s,{ActionKind::UseEther,0}));assert(!std::memcmp(&s,&before,sizeof(s)));
 s.monsters[0].hp=0;s.monsters[0].mp=0;sealState(s);before=s;assert(!act(s,{ActionKind::UseMedicine,0})&&!act(s,{ActionKind::UseEther,0}));assert(!std::memcmp(&s,&before,sizeof(s)));
 s.monsters[1]=s.monsters[0];s.monsters[1].id=s.monsters[1].lineageId=s.nextMonsterId++;s.monsters[1].hp=1;s.monsterCount=s.lineageCount=2;s.lineage[1]={s.monsters[1].id,0,0,1};s.ownedSpecies[0]=2;sealState(s);assert(validateState(s));before=s;assert(!act(s,{ActionKind::UseMedicine,1})&&!act(s,{ActionKind::UseEther,1}));assert(!std::memcmp(&s,&before,sizeof(s)));
 hw::PlatformProfile p{};p.chestItems[0]=19;std::vector<std::uint8_t> bytes;assert(hw::encodePlatformProfile(p,bytes)&&bytes[4]==4&&bytes[185]==0);hw::PlatformProfile decoded{};assert(hw::decodePlatformProfile(bytes.data(),bytes.size(),decoded)&&!decoded.linkDevice);p.linkDevice=true;assert(hw::encodePlatformProfile(p,bytes)&&bytes[4]==5&&bytes.size()==192);assert(hw::decodePlatformProfile(bytes.data(),bytes.size(),decoded)&&decoded.linkDevice&&decoded.chestItems[0]==19);
 bytes[185]^=1;auto unchanged=decoded;assert(!hw::decodePlatformProfile(bytes.data(),bytes.size(),decoded)&&!std::memcmp(&decoded,&unchanged,sizeof(decoded)));
 assert(!act(s,{ActionKind::DiscardItem,12,1})&&p.linkDevice);
 puts("PASS field medicine/ether, full/KO/nonparty rejection without spending, unchanged saves; v4 rollback-safe profiles and permanent Link v5 roundtrip/CRC");
}
