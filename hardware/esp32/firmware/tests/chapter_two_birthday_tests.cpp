#include "../runtime/birthday_memory.hpp"
#include <cassert>
#include <cstdio>
int main(){
 hw::BirthdayMemory m{};m.game={17,29};m.year=2026;m.avatar=1;std::strcpy(m.playerName,"Card Keeper");m.counts[0]=1;m.counts[58*3+2]=2;m.total=3;auto bytes=hw::encodeBirthday(m);hw::BirthdayMemory decoded{};assert(bytes.size()==1480&&hw::decodeBirthday(bytes,decoded)&&decoded.counts[176]==2&&decoded.total==3);
 for(unsigned version=1;version<=3;++version){unsigned count=version==1?60:version==2?63:66,total=48+count*8,crc=total+12;std::vector<std::uint8_t> old(crc+4);std::memcpy(old.data(),"HWBC",4);hw::birthdayPut(old,4,version,2);hw::birthdayPut(old,6,2026,2);hw::birthdayPut(old,8,17,8);hw::birthdayPut(old,16,29,8);old[24]=1;std::memcpy(old.data()+28,m.playerName,20);hw::birthdayPut(old,48+(count-1)*8,4,8);hw::birthdayPut(old,total,4,8);hw::birthdayPut(old,crc,hw::crc32(old.data(),crc),4);const auto exact=old;assert(hw::decodeBirthday(old,decoded)&&decoded.total==4&&decoded.counts[count-1]==4&&decoded.counts[176]==0&&old==exact);auto rewritten=hw::encodeBirthday(decoded);assert(hw::decodeBirthday(rewritten,decoded)&&decoded.total==4);}
 puts("PASS Birthday4 all177 growth counts includingSSR, and immutable birthday1/2/3 decode into expanded catalog");
}
