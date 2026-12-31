#include "../runtime/wifi_profiles.hpp"
#include <cassert>
#include <cstdio>
#include <map>
#include <string>
using namespace hw;
struct Storage {
 std::map<unsigned,std::vector<std::uint8_t>> committed,pending;bool failWrite=false,failCommit=false,failRead=false;
 bool read(unsigned slot,std::vector<std::uint8_t>& out){if(failRead||!committed.count(slot))return false;out=committed[slot];return true;}
 bool write(unsigned slot,const std::vector<std::uint8_t>& bytes){if(failWrite)return false;pending[slot]=bytes;return true;}
 bool commit(){if(failCommit){pending.clear();return false;}for(auto& e:pending)committed[e.first]=e.second;pending.clear();return true;}
};
int main(){
 assert(!wifiFrameHeadroom(4095,2048)&&!wifiFrameHeadroom(4096,2047)&&wifiFrameHeadroom(4096,2048));

 const std::string hex(64,'A');WifiBook raw;assert(raw.save("RawPSK",hex.c_str(),true,true));assert(std::strlen(raw.rows[0].password)==64&&raw.rows[0].password[64]==0);const auto rawBytes=encodeWifiBook(raw,3);assert(rawBytes.size()==608&&rawBytes[3]==1&&rawBytes[45+63]=='A'&&rawBytes[109]==1);
 WifiBook restored;std::uint32_t restoredSeq=0;assert(decodeWifiBook(rawBytes,restored,restoredSeq)&&restoredSeq==3&&std::strlen(restored.rows[0].password)==64&&!std::strcmp(restored.rows[0].password,hex.c_str())&&restored.rows[0].hidden);assert(encodeWifiBook(restored,restoredSeq)==rawBytes);assert(restored.save("RawPSK","",true,true)&&std::strlen(restored.rows[0].password)==64);
 for(unsigned length=1;length<8;++length){const std::string shortKey(length,'x');assert(!raw.save("Bad",shortKey.c_str(),false,false));}assert(!raw.save("Bad",std::string(64,'g').c_str(),false,false)&&!raw.save("Bad",std::string(65,'a').c_str(),false,false));
 auto invalidRaw=rawBytes;invalidRaw[45]='G';const auto invalidCrc=wifiCrc(invalidRaw.data(),604);for(unsigned i=0;i<4;++i)invalidRaw[604+i]=invalidCrc>>(8*i);assert(!decodeWifiBook(invalidRaw,restored,restoredSeq));
 WifiBook oldMistake;assert(oldMistake.importLegacy("Legacy","bad"));const auto oldBytes=encodeWifiBook(oldMistake,7);assert(decodeWifiBook(oldBytes,restored,restoredSeq)&&!std::strcmp(restored.rows[0].password,"bad"));assert(encodeWifiBook(restored,restoredSeq)==oldBytes);assert(!restored.save("Legacy","bad",false,true)&&restored.save("Legacy","",false,true)&&!std::strcmp(restored.rows[0].password,"bad"));assert(restored.save("Legacy","new-key8",false,true));
 assert(raw.save("RawPSK","new-key8",false,true));for(unsigned i=8;i<65;++i)assert(raw.rows[0].password[i]==0);
 WifiPowerPolicy p;assert(!p.enabled());p.enable(true);for(unsigned i=0;i<1000;++i)p.power(false);assert(p.enabled());p.power(true);assert(p.enabled());p.power(false);assert(!p.enabled());p.power(true);assert(p.enabled());p.enable(false);assert(!p.enabled());p.power(true);assert(!p.enabled());p.power(false);p.power(true);assert(p.enabled());
 WifiBook b;assert(b.save("Home","test-secret",false,true));assert(b.save("Home","",true,true)&&!std::strcmp(b.rows[0].password,"test-secret")&&b.rows[0].hidden);assert(b.save("Cafe","",false,false));assert(b.save("Cabin","second-secret",true,false));assert(b.count==3);assert(!b.save("","secret",false,true));assert(!b.save("this-network-name-is-more-than-thirty-two-characters","x",false,false));
 std::array<int,maxSavedWifi> signal;signal.fill(-127);signal[1]=-30;signal[2]=-70;auto order=wifiOrder(b,signal);assert(order[0]==0);b.rows[0].hidden=false;order=wifiOrder(b,signal);assert(order[0]==1&&order[1]==2&&order[2]==0);signal[0]=-80;order=wifiOrder(b,signal);assert(order[0]==0);order=wifiOrder(b,signal,2);assert(order[0]==2);
 auto bytes=encodeWifiBook(b,99);WifiBook decoded;std::uint32_t seq=0;assert(decodeWifiBook(bytes,decoded,seq)&&seq==99&&decoded.count==3&&!std::strcmp(decoded.rows[0].password,"test-secret"));for(unsigned i=0;i<bytes.size();++i){auto bad=bytes;bad[i]^=0x80;assert(!decodeWifiBook(bad,decoded,seq));}
 Storage storage;WifiJournal<Storage> journal(storage);WifiBook boot;assert(!journal.load(boot));assert(journal.save(b));WifiJournal<Storage> reboot(storage);assert(reboot.load(boot)&&boot.count==3);
 auto changed=b;assert(changed.prefer("Cafe"));storage.failWrite=true;assert(!reboot.save(changed));storage.failWrite=false;WifiJournal<Storage> afterWriteFailure(storage);assert(afterWriteFailure.load(boot)&&boot.preferred==0);
 storage.failCommit=true;assert(!reboot.save(changed));storage.failCommit=false;WifiJournal<Storage> afterCommitFailure(storage);assert(afterCommitFailure.load(boot)&&boot.preferred==0);assert(reboot.save(changed));
 // Newest corrupt/incomplete root falls back to the previous valid root.
 auto valid=storage.committed;const unsigned newest=storage.committed.count(1)?1:0;storage.committed[newest].resize(200);WifiJournal<Storage> torn(storage);assert(torn.load(boot)&&boot.count==3);storage.committed=valid;
 for(unsigned cut=0;cut<608;++cut){Storage damaged=storage;damaged.committed[1].resize(cut);WifiJournal<Storage> recover(damaged);assert(recover.load(boot)&&boot.count==3);}
 storage.failRead=true;assert(!reboot.save(b));storage.failRead=false;WifiJournal<Storage> confirmedAfterReboot(storage);assert(confirmedAfterReboot.load(boot)&&boot.count==3);
 assert(b.forget("Home")&&b.count==2&&b.preferred==0);assert(b.forget("Cafe")&&b.forget("Cabin")&&b.count==0&&b.preferred==0);WifiJournal<Storage> forgetWriter(storage);assert(forgetWriter.load(boot));assert(forgetWriter.save(b));WifiJournal<Storage> emptyAfterForget(storage);assert(emptyAfterForget.load(boot)&&!boot.count);for(unsigned i=0;i<6;++i){char n[8];std::snprintf(n,sizeof(n),"N%u",i);assert(b.save(n,"",false,i==5));}assert(!b.save("overflow","",false,false)&&b.count==6&&b.preferred==5);assert(b.forget("N3")&&b.preferred==4);
 puts("PASS schema1/608-byte64hexPSK roundtrip, legacyshorteditable and newshort/nonhex rejection, zeroed replacement; six saved Wi-Fi profiles, hidden/open/preferred/fallback selection, blank-password preservation, all608 CRC corruptions, dual-root write/commit/readback failures and608 interrupted records, restart/forget and USB/manual power policy");
}
