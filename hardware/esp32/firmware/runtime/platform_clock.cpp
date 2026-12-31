#include "platform_clock.hpp"
#include "save_journal.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>

namespace hw {
namespace {
enum class Rule : std::uint8_t { None,US,Europe,Sydney,Auckland };
struct Zone {const char* name;const char* iana;int standard;Rule rule;};
// Bounded catalog: the named regions use verified IANA/government rules.
// Unsupported regions can use UTC; this is not a full mutable tz database.
constexpr Zone zones[]={
 {"UTC","Etc/UTC",0,Rule::None},
 {"Pacific (Los Angeles)","America/Los_Angeles",-480,Rule::US},
 {"Mountain (Denver)","America/Denver",-420,Rule::US},
 {"Central (Chicago)","America/Chicago",-360,Rule::US},
 {"Eastern (New York)","America/New_York",-300,Rule::US},
 {"Arizona (Phoenix)","America/Phoenix",-420,Rule::None},
 {"Hawaii (Honolulu)","Pacific/Honolulu",-600,Rule::None},
 {"UK (London)","Europe/London",0,Rule::Europe},
 {"Central Europe (Paris)","Europe/Paris",60,Rule::Europe},
 {"India (Kolkata)","Asia/Kolkata",330,Rule::None},
 {"China (Shanghai)","Asia/Shanghai",480,Rule::None},
 {"Japan (Tokyo)","Asia/Tokyo",540,Rule::None},
 {"Australia (Sydney)","Australia/Sydney",600,Rule::Sydney},
 {"New Zealand (Auckland)","Pacific/Auckland",720,Rule::Auckland},
 {"Alaska (Anchorage)","America/Anchorage",-540,Rule::US},
 {"Atlantic (Halifax)","America/Halifax",-240,Rule::US}
};
bool epochUnchecked(const CalendarTime& t,std::int64_t& value) {
 if(t.year<1970||t.year>2200||!t.month||t.month>12||!t.day||t.day>monthDays(t.year,t.month)||t.hour>23||t.minute>59||t.second>59)return false;
 std::int64_t days=0;
 for(unsigned y=1970;y<t.year;++y)days+=leapYear(y)?366:365;
 for(unsigned m=1;m<t.month;++m)days+=monthDays(t.year,m);
 value=((days+t.day-1)*24+t.hour)*3600+t.minute*60+t.second;return true;
}
unsigned sunday(unsigned year,unsigned month,unsigned occurrence) {
 CalendarTime first{};first.year=year;first.month=month;first.day=1;first.hour=first.minute=first.second=0;
 std::int64_t seconds=0;epochUnchecked(first,seconds);
 const unsigned weekday=(seconds/86400+4)%7;
 if(!occurrence){const unsigned last=monthDays(year,month);return last-((weekday+last-1)%7);}
 return 1+(7-weekday)%7+7*(occurrence-1);
}
std::int64_t transition(unsigned year,unsigned month,unsigned day,unsigned hour,int priorOffset) {
 CalendarTime t{};t.year=year;t.month=month;t.day=day;t.hour=hour;t.minute=t.second=0;
 std::int64_t seconds=0;epochUnchecked(t,seconds);return seconds-priorOffset*60;
}
bool inDst(const Zone& z,std::int64_t utc) {
 CalendarTime localStandard{};
 if(!epochCalendar(utc+z.standard*60,localStandard))return false;
 const unsigned y=localStandard.year;
 if(z.rule==Rule::None)return false;
 std::int64_t start=0,end=0;
 if(z.rule==Rule::US){
  const unsigned sm=y>=2007?3:4,so=y>=2007?2:1,em=y>=2007?11:10,eo=y>=2007?1:0;
  start=transition(y,sm,sunday(y,sm,so),2,z.standard);
  end=transition(y,em,sunday(y,em,eo),2,z.standard+60);
 }else if(z.rule==Rule::Europe){
  start=transition(y,3,sunday(y,3,0),1,0);end=transition(y,10,sunday(y,10,0),1,0);
 }else if(z.rule==Rule::Sydney){
  const unsigned sm=y==2000?8:10,so=y>=2008?1:0;
  const unsigned em=y>=2008||y==2006?4:3,eo=em==4?1:0;
  start=transition(y,sm,sunday(y,sm,so),2,z.standard);
  end=transition(y,em,sunday(y,em,eo),2,z.standard);
 }else{
  const unsigned sm=y>=2007?9:10,so=y>=2007?0:1;
  const unsigned em=y>=2008?4:3,eo=y>=2008?1:3;
  start=transition(y,sm,sunday(y,sm,so),2,z.standard);
  end=transition(y,em,sunday(y,em,eo),2,z.standard);
 }
 return start<end?(utc>=start&&utc<end):(utc>=start||utc<end);
}
bool sameCalendar(const CalendarTime& a,const CalendarTime& b) {
 return a.year==b.year&&a.month==b.month&&a.day==b.day&&a.hour==b.hour&&a.minute==b.minute&&a.second==b.second;
}
void put(std::uint8_t* p,std::uint64_t n,unsigned bytes){for(unsigned i=0;i<bytes;++i)p[i]=n>>(8*i);}
std::uint64_t get(const std::uint8_t* p,unsigned bytes){std::uint64_t n=0;for(unsigned i=0;i<bytes;++i)n|=std::uint64_t(p[i])<<(8*i);return n;}
hearthwild::Result invalidClock(){hearthwild::Result r{};r.error=hearthwild::Error::Invalid;std::snprintf(r.message,sizeof(r.message),"Clock needs review. Your progress is preserved.");return r;}
}
bool leapYear(unsigned y){return y%4==0&&(y%100!=0||y%400==0);}
unsigned monthDays(unsigned y,unsigned m){constexpr unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};return m>=1&&m<=12?days[m-1]+(m==2&&leapYear(y)?1:0):0;}
bool validCalendar(const CalendarTime& t){return t.year>=2000&&t.year<=2099&&t.month>=1&&t.month<=12&&t.day>=1&&t.day<=monthDays(t.year,t.month)&&t.hour<24&&t.minute<60&&t.second<60;}
bool calendarEpoch(const CalendarTime& t,std::int64_t& seconds){return validCalendar(t)&&epochUnchecked(t,seconds);}
bool epochCalendar(std::int64_t seconds,CalendarTime& out){
 if(seconds<0)return false;
 auto days=seconds/86400;unsigned y=1970;
 while(y<=2200&&days>=static_cast<std::int64_t>(leapYear(y)?366:365)){days-=leapYear(y)?366:365;++y;}
 if(y>2200)return false;
 unsigned m=1;while(m<=12&&days>=monthDays(y,m)){days-=monthDays(y,m);++m;}
 CalendarTime t{};t.year=y;t.month=m;t.day=days+1;t.hour=seconds/3600%24;t.minute=seconds/60%60;t.second=seconds%60;out=t;return true;
}
std::uint8_t timeZoneCount(){return sizeof(zones)/sizeof(zones[0]);}
const char* timeZoneName(std::uint8_t n){return n<timeZoneCount()?zones[n].name:"Unknown time zone";}
std::uint8_t timeZoneForIana(const char* value){if(!value)return 255;for(unsigned i=0;i<timeZoneCount();++i)if(std::strcmp(value,zones[i].iana)==0)return i;if(std::strcmp(value,"UTC")==0||std::strcmp(value,"GMT")==0)return 0;return 255;}
int utcOffsetMinutes(std::uint8_t zone,bool automaticDst,std::int64_t utc){return zone<timeZoneCount()?zones[zone].standard+(automaticDst&&inDst(zones[zone],utc)?60:0):0;}
bool localCalendar(std::int64_t utc,std::uint8_t zone,bool dst,CalendarTime& out){return zone<timeZoneCount()&&epochCalendar(utc+utcOffsetMinutes(zone,dst,utc)*60,out);}
bool localCalendarUtc(const CalendarTime& local,std::uint8_t zone,bool dst,std::int64_t& utc){
 std::int64_t civil=0;if(zone>=timeZoneCount()||!calendarEpoch(local,civil))return false;
 const auto standard=civil-zones[zone].standard*60;CalendarTime verify{};
 if(localCalendar(standard,zone,dst,verify)&&sameCalendar(local,verify)){utc=standard;return true;}
 if(dst&&zones[zone].rule!=Rule::None&&localCalendar(standard-3600,zone,dst,verify)&&sameCalendar(local,verify)){utc=standard-3600;return true;}
 return false;
}
bool validMonthDay(unsigned month,unsigned day){return month>=1&&month<=12&&day>=1&&day<=monthDays(2000,month);}
bool normalizePlayerName(const char* input,char (&out)[20]){
 if(!input)return false;
 std::size_t size=0;while(size<20&&input[size])++size;
 if(size==20)return false;
 std::size_t begin=0,end=size;
 while(begin<end&&input[begin]==' ')++begin;
 while(end>begin&&input[end-1]==' ')--end;
 if(begin==end||end-begin>19)return false;
 for(auto i=begin;i<end;++i){const auto c=static_cast<unsigned char>(input[i]);if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==' '||c=='\''||c=='-'||c=='.'))return false;}
 std::memset(out,0,20);std::memcpy(out,input+begin,end-begin);return true;
}
void migrateLegacyCatalogBoosts(PlatformProfile& p){
 std::uint16_t* steps[]={&p.stepCharmSteps,&p.lureSteps,&p.xpSteps,&p.quietMistSteps};
 for(unsigned i=0;i<4;++i){
  // The paired checkpoint tells whether a legacy timer was still active at
  // its last save. Existing physical-step counters always retain their value.
  if(p.boostUntil[i])p.boostSeen|=1u<<i;
  if(!*steps[i]&&p.boostUntil[i]>p.checkpointElapsedSecond)*steps[i]=1200;
  p.boostUntil[i]=0;
  if(*steps[i])p.boostSeen|=1u<<i;
 }
 // Wildcall/Trail Lure and Quiet Mist are mutually exclusive. A surviving
 // positive-encounter step balance takes precedence over legacy quiet time.
 if(p.lureSteps)p.quietMistSteps=0;
}
bool validPlatformProfile(const PlatformProfile& p){
 if(p.linkQuest>4||p.linkLesson>12||(p.linkQuest>=3&&!p.mindlink)||(p.linkQuest==4&&!p.linkDevice))return false;
 if(p.lastBondCycle>1000000000000ull/1440+2)return false;
 for(auto count:p.chestItems)if(count>60000)return false;
 for(auto count:p.rareBondGifts)if(count>60000)return false;
 if(p.stepCharmSteps>1200||p.lureSteps>1200||p.xpSteps>1200||p.quietMistSteps>1200||p.boostSeen>15||(p.lureSteps&&p.quietMistSteps))return false;
 for(auto count:p.catalogItems)if(count>60000)return false;
 for(auto expiry:p.boostUntil)if(expiry>1000000000003600ull)return false;
 if(p.itemAwardSteps>1000000000000ull||p.arenaExtras>7)return false;
 if(p.timeZone>=timeZoneCount()||p.automaticDst>1||p.avatar>1||p.configured>1||p.clockValid>1||static_cast<unsigned>(p.source)<1||static_cast<unsigned>(p.source)>3)return false;
 char normalized[20]{};if(!normalizePlayerName(p.playerName,normalized)||std::memcmp(normalized,p.playerName,20)!=0)return false;
 if(p.configured?(!validMonthDay(p.birthdayMonth,p.birthdayDay)||!validMonthDay(p.setupMonth,p.setupDay)):
   (((p.birthdayMonth||p.birthdayDay)&&!validMonthDay(p.birthdayMonth,p.birthdayDay))||((p.setupMonth||p.setupDay)&&!validMonthDay(p.setupMonth,p.setupDay))))return false;
 if(p.birthdayYears[12]&0xf0)return false;
 if(p.rawToUtcSecond<-5000000000ll||p.rawToUtcSecond>5000000000ll||p.checkpointRawSecond<0||p.checkpointUtcSecond<0||p.checkpointRawSecond>8000000000ll||p.checkpointUtcSecond>8000000000ll||p.checkpointUtcSecond!=p.checkpointRawSecond+p.rawToUtcSecond)return false;
 if(p.processedUtcMinute<0||p.processedUtcMinute!=p.checkpointUtcSecond/60||p.checkpointElapsedSecond>1000000000000000ull||p.checkpointLocalMinute>1000000000000ull)return false;
 const auto local=p.processedUtcMinute+utcOffsetMinutes(p.timeZone,p.automaticDst,p.processedUtcMinute*60);
 if(local<0||p.checkpointLocalMinute!=static_cast<std::uint64_t>(local))return false;
 return true;
}
bool encodePlatformProfile(const PlatformProfile& profile,std::vector<std::uint8_t>& out){
 if(!validPlatformProfile(profile))return false;
 auto p=profile;migrateLegacyCatalogBoosts(p);
 if(!validPlatformProfile(p))return false;
 const bool extended=p.rareBondGifts[0]||p.rareBondGifts[1]||p.rareBondGifts[2];
 bool stepItems=p.stepCharmSteps||p.lureSteps||p.xpSteps||p.quietMistSteps||p.boostSeen||p.catalogItems[12]||p.catalogItems[13]||p.catalogItems[14];
 bool catalog=stepItems||p.rideMonsterId||p.itemAwardBattle||p.itemAwardSteps||p.arenaExtras;for(auto n:p.catalogItems)catalog|=n!=0;
 out.assign(catalog?280:extended?200:kPlatformProfileBytes,0);auto* d=out.data();
 put(d,0x31505745,4);put(d+4,catalog?11:extended?8:(p.linkQuest||p.linkLesson||p.mindlink)?7:p.lastBondCycle?6:p.linkDevice?5:4,2);put(d+6,out.size(),2);
 d[8]=p.timeZone;d[9]=p.automaticDst;d[10]=p.birthdayMonth;d[11]=p.birthdayDay;d[12]=p.setupMonth;d[13]=p.setupDay;d[14]=p.avatar;d[15]=p.configured;d[16]=static_cast<std::uint8_t>(p.source);d[17]=p.clockValid;
 std::memcpy(d+18,p.playerName,20);std::memcpy(d+38,p.birthdayYears,13);
 put(d+51,p.lastBondCycle,4);
 put(d+56,p.rawToUtcSecond,8);put(d+64,p.checkpointRawSecond,8);put(d+72,p.checkpointUtcSecond,8);put(d+80,p.processedUtcMinute,8);put(d+88,p.checkpointElapsedSecond,8);put(d+96,p.checkpointLocalMinute,8);
 put(d+104,p.clockNonce,8);
 put(d+112,p.learnedHints,8);
 for(unsigned i=0;i<8;++i){put(d+120+i*2,p.hintDays[i],2);d[136+i]=p.dailyHints[i];}
 put(d+144,p.stepDay,8);put(d+152,p.stepDayBaseline,8);d[160]=p.stepCounterReady;
 for(unsigned i=0;i<12;++i)put(d+161+i*2,p.chestItems[i],2);
 d[185]=p.linkDevice?1:0;d[186]=p.linkQuest;d[187]=p.mindlink?1:0;d[55]=p.linkLesson;
 if(extended||catalog)for(unsigned i=0;i<3;++i)put(d+188+i*2,p.rareBondGifts[i],2);
 if(catalog){
  for(unsigned i=0;i<12;++i)put(d+196+i*2,p.catalogItems[i],2);
  const std::uint16_t steps[]={p.stepCharmSteps,p.lureSteps,p.xpSteps,p.quietMistSteps};
  for(unsigned i=0;i<4;++i)put(d+220+i*2,steps[i],2);
  d[228]=p.boostSeen;
  put(d+232,p.rideMonsterId,8); // Preferred ride uses existing reserved v11 space.
  put(d+252,p.itemAwardBattle,4);put(d+256,p.itemAwardSteps,8);d[264]=p.arenaExtras;
  for(unsigned i=12;i<15;++i)put(d+265+(i-12)*2,p.catalogItems[i],2);
  // Keep the v10 lure/XP fields as checked mirrors for safe paired-sidecar reuse.
  put(d+271,p.lureSteps,2);put(d+273,p.xpSteps,2);
 }
 put(d+out.size()-4,crc32(d,out.size()-4),4);return true;
}
bool decodePlatformProfile(const void* ptr,std::size_t size,PlatformProfile& out){
 if(!ptr||(size!=kPlatformProfileBytes&&size!=200&&size!=280))return false;
 const auto* d=static_cast<const std::uint8_t*>(ptr);
 if(get(d,4)!=0x31505745||(get(d+4,2)<1||get(d+4,2)>11)||get(d+6,2)!=size||get(d+size-4,4)!=crc32(d,size-4))return false;
 if((get(d+4,2)<=7&&size!=192)||(get(d+4,2)==8&&size!=200)||(get(d+4,2)>=9&&size!=280))return false;
 for(unsigned i=get(d+4,2)>=7?56:get(d+4,2)>=6?55:51;i<56;++i)if(d[i])return false;
 for(unsigned i=get(d+4,2)==1?112:get(d+4,2)==2?144:get(d+4,2)==3?161:get(d+4,2)==4?185:get(d+4,2)>=7?188:186;i<188;++i)if(d[i])return false;
 PlatformProfile p{};if(get(d+4,2)>=6)p.lastBondCycle=get(d+51,4);p.timeZone=d[8];p.automaticDst=d[9];p.birthdayMonth=d[10];p.birthdayDay=d[11];p.setupMonth=d[12];p.setupDay=d[13];p.avatar=d[14];p.configured=d[15];p.source=static_cast<ClockSource>(d[16]);p.clockValid=d[17];
 std::memcpy(p.playerName,d+18,20);std::memcpy(p.birthdayYears,d+38,13);p.rawToUtcSecond=static_cast<std::int64_t>(get(d+56,8));p.checkpointRawSecond=get(d+64,8);p.checkpointUtcSecond=get(d+72,8);p.processedUtcMinute=get(d+80,8);p.checkpointElapsedSecond=get(d+88,8);p.checkpointLocalMinute=get(d+96,8);
 p.clockNonce=get(d+104,8);
 if(get(d+4,2)>=2){p.learnedHints=get(d+112,8);for(unsigned i=0;i<8;++i){p.hintDays[i]=get(d+120+i*2,2);p.dailyHints[i]=d[136+i];if(p.dailyHints[i]>=46)return false;}}
 if(get(d+4,2)>=3){p.stepDay=get(d+144,8);p.stepDayBaseline=get(d+152,8);if(d[160]>1)return false;p.stepCounterReady=d[160];}
 if(get(d+4,2)>=4)for(unsigned i=0;i<12;++i)p.chestItems[i]=get(d+161+i*2,2);
 if(get(d+4,2)>=5){if(d[185]>1)return false;p.linkDevice=d[185];}
 if(get(d+4,2)>=7){if(d[187]>1)return false;p.linkQuest=d[186];p.mindlink=d[187];p.linkLesson=d[55];}
 if(get(d+4,2)>=8){if(d[194]||d[195])return false;for(unsigned i=0;i<3;++i)p.rareBondGifts[i]=get(d+188+i*2,2);}
 if(get(d+4,2)>=9){
  const unsigned version=get(d+4,2);
  for(unsigned i=0;i<12;++i)p.catalogItems[i]=get(d+196+i*2,2);
  if(version==11){
   p.stepCharmSteps=get(d+220,2);p.lureSteps=get(d+222,2);p.xpSteps=get(d+224,2);p.quietMistSteps=get(d+226,2);p.boostSeen=d[228];
   p.rideMonsterId=get(d+232,8);
   for(unsigned i=229;i<232;++i)if(d[i])return false;
   for(unsigned i=240;i<252;++i)if(d[i])return false;
  }else for(unsigned i=0;i<4;++i)p.boostUntil[i]=get(d+220+i*8,8);
  p.itemAwardBattle=get(d+252,4);p.itemAwardSteps=get(d+256,8);p.arenaExtras=d[264];
  if(version>=10){
   for(unsigned i=12;i<15;++i)p.catalogItems[i]=get(d+265+(i-12)*2,2);
   const unsigned lure=get(d+271,2),xp=get(d+273,2);
   if(version==11&&(lure!=p.lureSteps||xp!=p.xpSteps))return false;
   p.lureSteps=lure;p.xpSteps=xp;if(d[275])return false;
  }else for(unsigned i=265;i<276;++i)if(d[i])return false;
  if(!validPlatformProfile(p))return false;
  migrateLegacyCatalogBoosts(p);
 }
 if(!validPlatformProfile(p))return false;
 out=p;return true;
}
bool validatePlatformPayload(const void* p,std::size_t n){PlatformProfile decoded{};return decodePlatformProfile(p,n,decoded);}
bool platformProfileMatchesState(const PlatformProfile& p,const hearthwild::State& s){return validPlatformProfile(p)&&p.itemAwardSteps<=s.totalSteps&&p.checkpointLocalMinute==s.wallMinute&&p.checkpointElapsedSecond==s.elapsedSecond;}
bool birthdayDue(const PlatformProfile& p,const CalendarTime& now){
 if(!p.configured||!validCalendar(now)||!validMonthDay(p.birthdayMonth,p.birthdayDay))return false;
 const unsigned year=now.year-2000;if(p.birthdayYears[year/8]&(1u<<(year%8)))return false;
 const unsigned day=p.birthdayMonth==2&&p.birthdayDay==29&&!leapYear(now.year)?28:p.birthdayDay;
 return now.month==p.birthdayMonth&&now.day==day;
}
bool markBirthdayYear(PlatformProfile& p,unsigned year){if(year<2000||year>2099)return false;year-=2000;p.birthdayYears[year/8]|=1u<<(year%8);return true;}
bool stampPlatformCheckpoint(PlatformProfile& p,const hearthwild::State& s,std::int64_t raw){
 if(raw<0||raw>8000000000ll)return false;
 p.checkpointRawSecond=raw;p.checkpointUtcSecond=raw+p.rawToUtcSecond;p.checkpointElapsedSecond=s.elapsedSecond;p.checkpointLocalMinute=s.wallMinute;return validPlatformProfile(p);
}
hearthwild::Result advancePlatformClock(hearthwild::State& s,PlatformProfile& p,std::int64_t raw,std::uint64_t elapsed){
 using namespace hearthwild;
 if(raw<0||raw>8000000000ll||elapsed<s.elapsedSecond||elapsed>1000000000000000ull||p.timeZone>=timeZoneCount()||p.rawToUtcSecond<-5000000000ll||p.rawToUtcSecond>5000000000ll)return invalidClock();
 const auto utc=raw+p.rawToUtcSecond,target=utc/60;
 if(utc<0||target<p.processedUtcMinute)return invalidClock();
 Result combined{};combined.events=Changed;
 auto localMinute=[&p](std::int64_t minute)->std::uint64_t{return static_cast<std::uint64_t>(minute+utcOffsetMinutes(p.timeZone,p.automaticDst,minute*60));};
 if(target-p.processedUtcMinute>10080){p.processedUtcMinute=target-10080;const auto rebase=rebaseCalendar(s,localMinute(p.processedUtcMinute),s.elapsedSecond);if(!rebase)return rebase;}
 while(p.processedUtcMinute<target){
  const auto next=p.processedUtcMinute+1;const auto beforeNow=static_cast<std::uint64_t>(std::max<std::int64_t>(0,utc-next*60));
  const auto at=std::max(s.elapsedSecond,elapsed>beforeNow?elapsed-beforeNow:0);
  const auto r=advanceCalendarMinute(s,s.wallMinute,localMinute(next),at);if(!r)return r;combined.events|=r.events;++p.processedUtcMinute;
 }
 const auto r=advanceTime(s,s.wallMinute,elapsed);if(!r)return r;combined.events|=r.events;std::snprintf(combined.message,sizeof(combined.message),"Time synchronized.");return combined;
}
}
