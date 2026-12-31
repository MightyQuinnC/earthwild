#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>
namespace hw {
constexpr unsigned maxSavedWifi=6;
// Conservative admission budget for ~1.6KiB DMA frames, not a throughput promise.
inline bool wifiFrameHeadroom(std::size_t free,std::size_t largest){return free>=4096&&largest>=2048;}
inline bool wifiHexPsk64(const char* password){for(unsigned i=0;i<64;++i){const char c=password[i];if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;}return true;}
inline bool wifiPersonalPassword(const char* password){if(!password)return false;const auto length=std::strlen(password);return !length||(length>=8&&length<=63)||(length==64&&wifiHexPsk64(password));}
struct WifiCredential {char ssid[33]{},password[65]{};bool hidden=false;};
struct WifiBook {
 std::array<WifiCredential,maxSavedWifi> rows{};std::uint8_t count=0,preferred=0;
 int find(const char* ssid)const{for(unsigned i=0;i<count;++i)if(!std::strcmp(rows[i].ssid,ssid))return int(i);return -1;}
 bool saveImpl(const char* ssid,const char* password,bool hidden,bool prefer,bool legacy){
  if(!ssid||!password||!ssid[0]||std::strlen(ssid)>32||std::strlen(password)>64||(!legacy&&!wifiPersonalPassword(password))||(std::strlen(password)==64&&!wifiHexPsk64(password)))return false;
  int i=find(ssid);if(i<0){if(count==maxSavedWifi)return false;i=count++;std::strcpy(rows[i].ssid,ssid);}
  // An empty editor for an existing network always means keep its secret.
  if(password[0]||!rows[i].password[0]){std::memset(rows[i].password,0,sizeof(rows[i].password));std::strcpy(rows[i].password,password);}
  rows[i].hidden=hidden;if(prefer)preferred=i;return true;
 }
 bool save(const char* ssid,const char* password,bool hidden,bool prefer){return saveImpl(ssid,password,hidden,prefer,false);}
 bool importLegacy(const char* ssid,const char* password){return saveImpl(ssid,password,false,true,true);}
 bool forget(const char* ssid){const int i=find(ssid);if(i<0)return false;for(unsigned j=i+1;j<count;++j)rows[j-1]=rows[j];rows[--count]={};if(preferred>i)--preferred;else if(preferred==i)preferred=0;return true;}
 bool prefer(const char* ssid){const int i=find(ssid);if(i<0)return false;preferred=i;return true;}
};
inline std::uint32_t wifiCrc(const std::uint8_t* p,unsigned n){std::uint32_t c=~0u;while(n--){c^=*p++;for(unsigned i=0;i<8;++i)c=(c>>1)^(0xedb88320u&-(c&1u));}return ~c;}
inline std::vector<std::uint8_t> encodeWifiBook(const WifiBook& b,std::uint32_t seq){
 std::vector<std::uint8_t> out(608,0);out[0]='E';out[1]='W';out[2]='W';out[3]=1;out[4]=b.count;out[5]=b.preferred;
 for(unsigned i=0;i<4;++i)out[8+i]=seq>>(i*8);
 for(unsigned i=0;i<b.count;++i){auto p=out.data()+12+i*98;std::memcpy(p,b.rows[i].ssid,33);std::memcpy(p+33,b.rows[i].password,64);p[97]=b.rows[i].hidden;}
 const auto crc=wifiCrc(out.data(),604);for(unsigned i=0;i<4;++i)out[604+i]=crc>>(i*8);return out;
}
inline bool decodeWifiBook(const std::vector<std::uint8_t>& in,WifiBook& b,std::uint32_t& seq){
 if(in.size()!=608||in[0]!='E'||in[1]!='W'||in[2]!='W'||in[3]!=1||in[4]>maxSavedWifi||(in[4]?in[5]>=in[4]:in[5]!=0)||in[6]||in[7])return false;
 std::uint32_t crc=0;seq=0;for(unsigned i=0;i<4;++i){crc|=std::uint32_t(in[604+i])<<(8*i);seq|=std::uint32_t(in[8+i])<<(8*i);}if(crc!=wifiCrc(in.data(),604))return false;
 WifiBook candidate{};candidate.count=in[4];candidate.preferred=in[5];
 for(unsigned i=0;i<candidate.count;++i){auto p=in.data()+12+i*98;if(!p[0]||!std::memchr(p,0,33)||(!std::memchr(p+33,0,64)&&!wifiHexPsk64(reinterpret_cast<const char*>(p+33)))||p[97]>1)return false;std::memcpy(candidate.rows[i].ssid,p,33);std::memcpy(candidate.rows[i].password,p+33,64);candidate.rows[i].password[64]=0;candidate.rows[i].hidden=p[97];for(unsigned j=0;j<i;++j)if(!std::strcmp(candidate.rows[j].ssid,candidate.rows[i].ssid))return false;}
 b=candidate;return true;
}
// Backend implements read/write/commit. Only the network task uses this journal.
template<class Backend> class WifiJournal {
 Backend& io_;std::uint32_t sequence_=0;unsigned slot_=1;bool loaded_=false;
public:
 explicit WifiJournal(Backend& io):io_(io){}
 bool load(WifiBook& book){bool found=false;for(unsigned slot=0;slot<2;++slot){std::vector<std::uint8_t> data;WifiBook next;std::uint32_t seq=0;if(io_.read(slot,data)&&decodeWifiBook(data,next,seq)&&(!found||std::int32_t(seq-sequence_)>0)){book=next;sequence_=seq;slot_=slot;found=true;}}loaded_=found;return found;}
 bool save(const WifiBook& book){const unsigned next=slot_^1;const auto bytes=encodeWifiBook(book,sequence_+1);if(!io_.write(next,bytes)||!io_.commit())return false;std::vector<std::uint8_t> check;if(!io_.read(next,check)||check!=bytes)return false;slot_=next;++sequence_;loaded_=true;return true;}
 bool loaded()const{return loaded_;}
};
struct WifiPowerPolicy {
 bool external=false,manual=false,disabled=false;
 void power(bool plugged){if(external&&!plugged){manual=false;disabled=false;}if(!external&&plugged)disabled=false;external=plugged;}
 void enable(bool on){manual=on;disabled=!on;}
 bool enabled()const{return manual||(external&&!disabled);}
};
// Ordering does not change or expose credentials. Visible preferred first,
// then strongest available saved networks, hidden profiles, and scan misses.
inline std::array<unsigned,maxSavedWifi> wifiOrder(const WifiBook& b,const std::array<int,maxSavedWifi>& signal,int forced=-1){
 std::array<unsigned,maxSavedWifi> order{};for(unsigned i=0;i<maxSavedWifi;++i)order[i]=i;
 auto score=[&](unsigned i){if(i>=b.count)return -10000;if(int(i)==forced)return 1000;if(i==b.preferred&&(signal[i]>-127||b.rows[i].hidden))return 500;if(signal[i]>-127)return signal[i]+300;if(b.rows[i].hidden)return 100;return i==b.preferred?1:0;};
 std::stable_sort(order.begin(),order.begin()+b.count,[&](unsigned a,unsigned c){return score(a)>score(c);});return order;
}
}
