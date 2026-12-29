#include "../../tests/baby_fixture.hpp"
#include "hearthwild.hpp"
#include "legacy_v2.hpp"
#include "../../runtime/archive_blobs.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
using namespace hearthwild;
namespace {
unsigned checks=0;
void check(bool value,const char* message){++checks;if(!value){std::fprintf(stderr,"FAIL lineage: %s\n",message);std::exit(1);}}
class MemoryStore : public hw::ArchiveBlobStore {
public:
 std::map<std::uint64_t,std::vector<std::uint8_t>> blobs;std::uint64_t next=1;bool full=false,broken=false;std::uint64_t reads=0;
 hw::BlobStatus read(std::uint64_t id,std::vector<std::uint8_t>& out)override{if(broken)return hw::BlobStatus::IoError;++reads;const auto i=blobs.find(id);if(i==blobs.end())return hw::BlobStatus::Missing;out=i->second;return hw::BlobStatus::Ok;}
 hw::BlobStatus reserveSequence(std::uint64_t& out)override{if(full)return hw::BlobStatus::Full;out=next++;return hw::BlobStatus::Ok;}
 hw::BlobStatus writeNew(std::uint64_t id,const std::vector<std::uint8_t>& bytes)override{if(full)return hw::BlobStatus::Full;if(blobs.count(id))return hw::BlobStatus::Exists;blobs[id]=bytes;return hw::BlobStatus::Ok;}
};
ArchiveStatus commit(FamilyArchive& archive,const State* before,State& candidate){
 std::uint32_t cursor=0;bool done=false;ArchiveBatch batch{};auto head=candidate.archiveHead;
 while(!done){const auto status=before?archiveDeltaBatch(*before,candidate,cursor,batch,done):initialArchiveBatch(candidate,cursor,batch,done);if(status!=ArchiveStatus::Ok)return status;if(batch.count){ArchiveRef staged{};const auto appended=archive.appendBatch(candidate.gameUuid,head,batch,staged);if(appended!=ArchiveStatus::Ok)return appended;head=staged;}}
 candidate.archiveHead=head;sealState(candidate);return validateFamilyState(candidate,archive);
}
void home(State& s){s.world.x=4;s.world.y=4;s.world.inTown=0;s.world.camp=1;sealState(s);}
void nursery(State& s){s.world.x=2;s.world.y=7;s.world.inTown=1;s.world.camp=0;s.world.visited[65]=s.world.revealed[65]=1;s.world.guardianDefeated[0]=s.world.guardianDefeated[1]=1;s.world.townDiscovered[0]=s.world.townDiscovered[1]=s.world.townDiscovered[2]=1;s.breederUnlocked=1;sealState(s);}
void adult(Monster& m){if(isEgg(m)){m.hibernating=0;m.conditionTag=0;m.persistentShield=0;m.persistentShieldTurns=0;}m.stage=3;m.growth=100;m.level=1;m.growthShownStage=3;m.sleeping=0;m.hp=stats(m).hp;m.mp=stats(m).mp;}
unsigned founder(State& s,unsigned species,Sex sex){
 const unsigned i=s.monsterCount++;auto& m=s.monsters[i];m={};m.id=s.nextMonsterId++;m.lineageId=m.id;m.species=species;m.sex=static_cast<unsigned>(sex);m.level=1;m.bond=80;m.cleanliness=100;std::snprintf(m.nickname,sizeof(m.nickname),"%s",kSpecies[species].name);std::uint8_t plan[3];naturalSpellPlan(species,plan);for(unsigned n=0;n<3;++n)m.naturalLearnLevels[n]=spellDefinition(plan[n]).minLearnLevel;adult(m);s.lineage[s.lineageCount++]={m.id,0,0,1};++s.ownedSpecies[species];s.catalog[species]=1;sealState(s);return i;
}
std::uint32_t roll(std::uint32_t x){x^=x<<13;x^=x>>17;x^=x<<5;return x?x:1;}
void testLegacyV2(){
 std::string path=__FILE__;path.resize(path.find_last_of("/\\")+1);path+="../../tests/fixtures/state-v2-earthwild-0.1.7.bin";auto* f=std::fopen(path.c_str(),"rb");check(f!=nullptr,"released v2 fixture exists");legacy_v2::State old{};check(std::fread(&old,sizeof(old),1,f)==1,"read exact released v2 bytes");std::fclose(f);const auto original=old;
 check(validateStatePayload(&old,sizeof(old)),"released v2 CRC and graph authenticate");auto current=createBabyFixture();const auto r=importStatePayload(&old,sizeof(old),current);check(bool(r)&&(r.events&Changed)&&current.version==kSaveVersion&&validateState(current),"released v2 imports to strict current schema");check(std::memcmp(&old,&original,sizeof(old))==0,"v2 rollback source remains immutable");check(current.monsters[0].hp==1&&current.monsters[0].mp==4&&current.rng==old.rng&&current.monsterCount==3,"v2 import preserves wounded HP MP RNG and roster");check(current.monsters[0].partnerId==2&&current.monsters[2].lineageId==3&&current.lineage[2].parentA==1&&current.lineage[2].parentB==2&&current.lineage[2].generation==2,"v2 true parents and generation survive");
 MemoryStore storage;FamilyArchive archive(storage);check(commit(archive,nullptr,current)==ArchiveStatus::Ok,"v2 initial archive batches commit");FamilyNode child{},parent{};check(familyNode(current,3,child,&archive)==ArchiveStatus::Ok&&child.generation==2,"v2 resident child ancestry query");check(archive.parents(current.gameUuid,current.archiveHead,1,parent)==ArchiveStatus::Ok&&parent.partnerId==2,"v2 retained lifelong pair visible in archive");
 auto damaged=original;damaged.inventory.gold++;const auto untouched=current;check(!importStatePayload(&damaged,sizeof(damaged),current)&&std::memcmp(&current,&untouched,sizeof(current))==0,"damaged v2 import leaves live v3 unchanged");
}
void testFamilyValidation(){
 MemoryStore storage;FamilyArchive archive(storage);auto s=createBabyFixture(17,720);founder(s,1,Sex::Male);check(validateFamilyState(s,archive)==ArchiveStatus::Missing,"headless state requires initial archive bootstrap");check(commit(archive,nullptr,s)==ArchiveStatus::Ok,"family validation accepts genuine bootstrap");
 const auto reads=storage.reads;check(validateFamilyState(s,archive)==ArchiveStatus::Ok&&storage.reads==reads+storage.blobs.size(),"validation reads each committed batch once independent of resident count");
 auto renamed=s;std::snprintf(renamed.monsters[0].nickname,20,"New nickname");adult(renamed.monsters[0]);sealState(renamed);check(validateFamilyState(renamed,archive)==ArchiveStatus::Ok,"warm nickname age stats can differ from birth snapshot");
 auto wrong=s;wrong.gameUuid.high^=1;sealState(wrong);check(validateFamilyState(wrong,archive)==ArchiveStatus::Corrupt,"UUID mismatch rejects exact prefix");wrong=s;wrong.archiveHead.checksum^=1;sealState(wrong);check(validateFamilyState(wrong,archive)==ArchiveStatus::Corrupt,"wrong head CRC rejects exact prefix");
 wrong=s;wrong.monsters[1].id=wrong.monsters[1].lineageId=wrong.nextMonsterId++;wrong.lineage[1].id=wrong.monsters[1].id;sealState(wrong);check(validateState(wrong)&&validateFamilyState(wrong,archive)==ArchiveStatus::Corrupt,"missing resident birth fails despite valid warm CRC");
 wrong=s;wrong.monsters[1].sex^=1;sealState(wrong);check(validateState(wrong)&&validateFamilyState(wrong,archive)==ArchiveStatus::Ok,"gender may change through blessing without rewriting immutable identity and ancestry");wrong=s;wrong.ownedSpecies[1]++;sealState(wrong);check(validateState(wrong)&&validateFamilyState(wrong,archive)==ArchiveStatus::Corrupt,"invented cold ownership count rejects");
 storage.broken=true;check(validateFamilyState(s,archive)==ArchiveStatus::IoError,"family validation preserves lookup failure status");
}
void testColdAndBondTransactions(){
 MemoryStore storage;FamilyArchive archive(storage);auto s=createBabyFixture(42,720);adult(s.monsters[0]);for(unsigned n=0;n<15;++n)founder(s,1,n%2?Sex::Female:Sex::Male);
 for(unsigned a=0;a<s.monsterCount&&s.affectionCount<kMaxAffection;++a)for(unsigned b=a+1;b<s.monsterCount&&s.affectionCount<kMaxAffection;++b)s.affection[s.affectionCount++]={s.monsters[a].id,s.monsters[b].id,67,0,0};
 sealState(s);check(validateState(s)&&commit(archive,nullptr,s)==ArchiveStatus::Ok,"full96 warm bond cache bootstraps without gameplay cap");
 auto before=s;s.affection[0].value=73;sealState(s);const auto unchangedHead=s.archiveHead;check(commit(archive,&before,s)==ArchiveStatus::Ok&&s.archiveHead.sequence==unchangedHead.sequence,"ordinary warm affection change uses State journal only");
 unsigned a=0,b=0;for(unsigned i=0;i<s.monsterCount&&!b;++i)for(unsigned j=i+1;j<s.monsterCount;++j){bool found=false;for(unsigned n=0;n<s.affectionCount;++n)found=found||(s.affection[n].a==s.monsters[i].id&&s.affection[n].b==s.monsters[j].id);if(!found&&s.monsters[i].sex!=s.monsters[j].sex){a=i;b=j;break;}}
 check(b!=0,"new adult courtship pair exists beyond96 journal entries");s.party[0]=a;s.party[1]=b;s.partyCount=2;s.elapsedSecond=100;s.interactUntilSecond=100;sealState(s);const auto oldBond=s.affection[0];before=s;check(bool(act(s,{ActionKind::PlayFight,static_cast<std::uint16_t>(a),static_cast<std::uint16_t>(b)},&archive))&&s.affectionCount==96,"new friendship evicts warm cache instead of rejecting at96");check(commit(archive,&before,s)==ArchiveStatus::Ok,"evicted current bond snapshot appended atomically");CoupleRecord evicted{};check(archive.getBond(s.gameUuid,s.archiveHead,oldBond.a,oldBond.b,evicted)==ArchiveStatus::Ok&&evicted.affection==73,"evicted bond remembers newest warm affection");
 before=s;auto candidate=s;check(bool(act(candidate,{ActionKind::SetHibernation,15,1},&archive))&&bool(coldArchive(candidate,15)),"awake-to-cold is one uncommitted candidate");check(commit(archive,&before,candidate)==ArchiveStatus::Ok,"awake-to-cold delta synthesizes exact frozen snapshot");PetRecord pet{};check(archive.getPet(s.gameUuid,candidate.archiveHead,before.monsters[15].id,pet)==ArchiveStatus::Ok,"atomic awake archive snapshot retrievable");Monster cold{};std::memcpy(&cold,pet.monster,sizeof(cold));check(cold.hibernating&&cold.hp==before.monsters[15].hp&&cold.bond==before.monsters[15].bond&&(pet.family.flags&FamilyHibernating),"atomic cold conversion preserves stats and marks hibernation");s=candidate;
 storage.broken=true;home(s);s.interactUntilSecond=s.elapsedSecond;sealState(s);const auto untouched=s;check(act(s,{ActionKind::CourtshipGift,static_cast<std::uint16_t>(a),static_cast<std::uint16_t>(b)},&archive).error==Error::Locked&&std::memcmp(&s,&untouched,sizeof(s))==0,"retired direct gift action spends no gifts RNG or affection even with unavailable archive");
}
void testGenerations(){
 MemoryStore storage;FamilyArchive archive(storage);auto s=createBabyFixture(1,720);adult(s.monsters[0]);s.nextMonsterId=70000;sealState(s);check(commit(archive,nullptr,s)==ArchiveStatus::Ok,"bootstrap initial founder");const EntityId root=s.monsters[0].id;EntityId deepParent=0,deepChild=0;
 for(unsigned generation=2;generation<=207;++generation){
  auto before=s;const auto other=founder(s,1,s.monsters[0].sex?Sex::Female:Sex::Male);check(commit(archive,&before,s)==ArchiveStatus::Ok,"append unrelated high64 founder");adult(s.monsters[0]);nursery(s);s.party[0]=0;s.party[1]=static_cast<std::uint8_t>(other);s.partyCount=2;s.inventory.food=100;
  s.affectionCount=1;s.affection[0]={std::min(s.monsters[0].id,s.monsters[other].id),std::max(s.monsters[0].id,s.monsters[other].id),100,0,0};
  for(std::uint32_t seed=1;;++seed)if(roll(seed)%1000<950&&roll(roll(seed))%100!=0){s.rng=seed;break;}
  sealState(s);before=s;const auto born=breed(s,0,static_cast<std::uint8_t>(other),Inheritance{{0,0,0},0,{0},0,true},&archive);check(bool(born)&&born.quantity==1,"real public breeding produces next generation");check(s.monsterCount==3&&s.lineage[2].generation==generation&&(s.monsters[2].grade&0x80)&&breedingDepth(s.monsters[2])<=63,"true generation grows beyond capped stat grade");check(commit(archive,&before,s)==ArchiveStatus::Ok&&validateState(s),"birth couple and canonical ancestry committed");
  deepParent=s.monsters[0].id;deepChild=s.monsters[2].id;
  home(s);adult(s.monsters[2]);s.party[0]=2;s.partyCount=1;s.monsters[0].hibernating=s.monsters[1].hibernating=1;sealState(s);
  before=s;check(bool(coldArchive(s,1)),"archive retained second parent");check(commit(archive,&before,s)==ArchiveStatus::Ok,"cold second parent durably appended");before=s;check(bool(coldArchive(s,0)),"archive retained first parent");check(commit(archive,&before,s)==ArchiveStatus::Ok&&s.monsterCount==1&&s.party[0]==0&&validateState(s),"resident cache recycled without deleting collection");
 }
 check(deepChild>65535&&s.lineage[0].generation==207,"64bit IDs and >192 true generations supported");std::uint64_t owned=0;for(auto n:s.ownedSpecies)owned+=n;check(owned==413&&s.monsterCount==1,"cold parents remain owned beyond64 resident limit");
 bool relatedValue=false;check(archive.related(s.gameUuid,s.archiveHead,root,deepChild,relatedValue)==ArchiveStatus::Ok&&relatedValue,"common ancestry resolves beyond former192 cap");FamilyNode rootNode{},parent{},child{};check(familyNode(s,root,rootNode,&archive)==ArchiveStatus::Ok&&rootNode.generation==1&&(rootNode.flags&FamilyCold),"archived founder remains browsable");check(familyNode(s,deepParent,parent,&archive)==ArchiveStatus::Ok&&parent.generation==206&&parent.partnerId,"archived parents retain generation and lifelong partner");check(familyNode(s,deepChild,child,&archive)==ArchiveStatus::Ok&&child.parentA==deepParent&&child.generation==207,"resident latest child points to cold parents");
 auto wrongDepth=s;wrongDepth.lineage[0].generation++;sealState(wrongDepth);check(validateState(wrongDepth)&&validateFamilyState(wrongDepth,archive)==ArchiveStatus::Corrupt,"canonical deep generation mismatch rejects with cold parents");auto wrongParents=s;wrongParents.lineage[0].parentA=root;sealState(wrongParents);check(validateState(wrongParents)&&validateFamilyState(wrongParents,archive)==ArchiveStatus::Corrupt,"canonical parent mismatch rejects with valid warm CRC");auto understated=s;understated.ownedSpecies[1]--;sealState(understated);check(validateState(understated)&&validateFamilyState(understated,archive)==ArchiveStatus::Corrupt,"cold ownership cannot be understated");
 PetRecord pet{};check(archive.getPet(s.gameUuid,s.archiveHead,root,pet)==ArchiveStatus::Ok,"cold founder full care snapshot retrievable");const auto counts=s.ownedSpecies[0];auto before=s;check(bool(restoreCold(s,pet))&&s.monsterCount==2&&s.monsters[0].id==root&&s.monsters[0].hibernating&&s.ownedSpecies[0]==counts&&s.party[0]==1&&validateState(s),"restore inserts old ID without duplicate ownership or waking pet");check(commit(archive,&before,s)==ArchiveStatus::Ok,"restore commit leaves exact archived head valid");auto wrongPartner=s;wrongPartner.monsters[0].partnerId=0;wrongPartner.monsters[0].bred=0;sealState(wrongPartner);check(validateState(wrongPartner)&&validateFamilyState(wrongPartner,archive)==ArchiveStatus::Corrupt,"cold partner lifetime bond cannot be erased in warm State");const auto duplicate=s;check(!restoreCold(s,pet)&&std::memcmp(&s,&duplicate,sizeof(s))==0,"cannot restore same pet twice");
 before=s;check(bool(coldArchive(s,0)),"rearchive restored founder candidate");storage.full=true;check(commit(archive,&before,s)==ArchiveStatus::Full,"full archive rejects transaction");s=before;check(s.monsterCount==2&&s.monsters[0].id==root&&s.archiveHead.sequence==before.archiveHead.sequence,"caller keeps entire old State when archive full");storage.full=false;
 auto damaged=pet;damaged.monster[0]^=1;const auto untouched=s;check(!restoreCold(s,damaged)&&std::memcmp(&s,&untouched,sizeof(s))==0,"damaged cold payload rejects atomically");
 auto invite=s;invite.battle={};invite.battle.id=1;invite.battle.enemySpecies=1;invite.battle.enemyLevel=1;invite.battle.enemyMaxHp=40;invite.battle.phase=BattlePhase::Won;invite.battle.round=2;invite.battle.recruitEligible=1;for(std::uint32_t seed=1;;++seed)if(roll(seed)%1000==0){invite.rng=seed;break;}sealState(invite);const auto oldCount=invite.ownedSpecies[1];check(bool(act(invite,{ActionKind::Recruit},&archive))&&invite.ownedSpecies[1]==oldCount+1,"hundreds of cold duplicates still allow minimum1-in1000 recruitment");
 storage.broken=true;check(related(s,root,deepChild,&archive),"archive IO error fails closed on kinship");FamilyNode unavailable{};check(familyNode(s,deepParent,unavailable,&archive)==ArchiveStatus::IoError,"missing ancestor is unavailable rather than fake founder");
}
}
int main(){testLegacyV2();testFamilyValidation();testColdAndBondTransactions();testGenerations();std::printf("Earthwild State3 family integration: %u checks passed\n",checks);}
