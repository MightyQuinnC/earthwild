#include "../runtime/platform_clock.hpp"
#include "../runtime/save_journal.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>
using namespace hw;
using namespace hearthwild;
namespace {
unsigned checks=0;
void check(bool value,const char* label){++checks;if(!value){std::fprintf(stderr,"Clock check failed: %s\n",label);std::abort();}}
CalendarTime date(unsigned y,unsigned m,unsigned d,unsigned h=0,unsigned n=0,unsigned s=0){CalendarTime c{};c.year=y;c.month=m;c.day=d;c.hour=h;c.minute=n;c.second=s;return c;}
std::int64_t epoch(CalendarTime t){std::int64_t n=0;check(calendarEpoch(t,n),"valid UTC test date");return n;}
PlatformProfile profile(std::int64_t utc,const State& state){PlatformProfile p{};p.timeZone=1;p.configured=1;p.clockValid=1;p.source=ClockSource::Browser;p.birthdayMonth=2;p.birthdayDay=29;p.setupMonth=12;p.setupDay=11;p.processedUtcMinute=utc/60;check(stampPlatformCheckpoint(p,state,utc),"stamp valid profile checkpoint");return p;}
void localEquals(std::int64_t utc,unsigned zone,CalendarTime expected){CalendarTime got{};check(localCalendar(utc,zone,true,got),"UTC maps to local calendar");check(got.year==expected.year&&got.month==expected.month&&got.day==expected.day&&got.hour==expected.hour&&got.minute==expected.minute&&got.second==expected.second,"local transition matches official boundary");}
}
int main(int argc,char** argv){
 if(argc>1&&std::string(argv[1])=="--offsets"){std::int64_t utc=0;unsigned zone=0;while(std::cin>>utc>>zone)std::cout<<utcOffsetMinutes(zone,true,utc)<<'\n';return 0;}
 check(timeZoneCount()==16&&timeZoneForIana("America/Los_Angeles")==1&&timeZoneForIana("not/a/zone")==255,"bounded labeled catalog and unknown region");
 check(validCalendar(date(2000,2,29))&&!validCalendar(date(2026,2,29))&&!validCalendar(date(2100,1,1)),"date leap years and hardware range");
 check(validMonthDay(2,29)&&!validMonthDay(2,30)&&!validMonthDay(0,0),"birthday leap day independent of birth year");
 for(unsigned year=2000;year<=2099;++year)for(unsigned month=1;month<=12;++month){const auto last=monthDays(year,month);CalendarTime c{};const auto n=epoch(date(year,month,last,23,59,59));check(epochCalendar(n,c)&&c.year==year&&c.month==month&&c.day==last&&c.hour==23&&c.minute==59&&c.second==59,"Gregorian century roundtrip");}
 const auto spring=epoch(date(2026,3,8,10));localEquals(spring-1,1,date(2026,3,8,1,59,59));localEquals(spring,1,date(2026,3,8,3));
 const auto fall=epoch(date(2026,11,1,9));localEquals(fall-1,1,date(2026,11,1,1,59,59));localEquals(fall,1,date(2026,11,1,1));
 std::int64_t chosen=0;check(!localCalendarUtc(date(2026,3,8,2,30),1,true,chosen),"spring nonexistent time rejected");
 check(localCalendarUtc(date(2026,11,1,1,30),1,true,chosen)&&chosen==fall+1800,"repeated time chooses standard occurrence");
 check(localCalendarUtc(date(2026,3,8,2,30),1,false,chosen)&&utcOffsetMinutes(1,false,chosen)==-480,"manual DST off uses standard offset");
 localEquals(epoch(date(2026,3,29,1)),8,date(2026,3,29,3));localEquals(epoch(date(2026,10,25,1)),8,date(2026,10,25,2));
 localEquals(epoch(date(2026,10,3,16)),12,date(2026,10,4,3));localEquals(epoch(date(2026,4,4,16)),12,date(2026,4,5,2));
 localEquals(epoch(date(2026,9,26,14)),13,date(2026,9,27,3));localEquals(epoch(date(2026,4,4,14)),13,date(2026,4,5,2));
 check(utcOffsetMinutes(9,true,spring)==330&&utcOffsetMinutes(5,true,spring)==-420,"fixed half-hour and no-DST region");
 char name[20]{};check(normalizePlayerName(" Anne-Marie ",name)&&std::strcmp(name,"Anne-Marie")==0,"name trims safely");
 check(!normalizePlayerName("",name)&&!normalizePlayerName(" A\nB",name)&&!normalizePlayerName("<script>",name)&&!normalizePlayerName("Andr\xc3\xa9",name),"unsupported/control names rejected");
 char tooLong[20];std::memset(tooLong,'X',20);check(!normalizePlayerName(tooLong,name),"unterminated bounded name rejected");
 static State state{};state=createGame(3,spring/60-481);const auto utc=spring-30;state.wallMinute=(utc-8*3600)/60;state.elapsedSecond=1000;sealState(state);
 auto p=profile(utc,state);p.avatar=1;std::strcpy(p.playerName,"Anne-Marie");
 std::vector<std::uint8_t> bytes;check(encodePlatformProfile(p,bytes)&&bytes.size()==192,"fixed portable sidecar codec");PlatformProfile decoded{};
 check(decodePlatformProfile(bytes.data(),bytes.size(),decoded)&&decoded.avatar==1&&std::strcmp(decoded.playerName,p.playerName)==0&&decoded.checkpointRawSecond==utc,"sidecar roundtrip retains private profile/clock fields");
 const auto before=decoded;bytes[20]^=1;check(!decodePlatformProfile(bytes.data(),bytes.size(),decoded)&&std::memcmp(&before,&decoded,sizeof(decoded))==0,"bad CRC leaves output unchanged");bytes[20]^=1;
 check(!decodePlatformProfile(bytes.data(),bytes.size()-1,decoded),"wrong format byte count rejected");
 check(birthdayDue(p,date(2027,2,28))&&!birthdayDue(p,date(2027,3,1))&&!birthdayDue(p,date(2028,2,28))&&birthdayDue(p,date(2028,2,29)),"Feb29 observed Feb28 in common years and exact leap day");
 check(markBirthdayYear(p,2027)&&!birthdayDue(p,date(2027,2,28))&&birthdayDue(p,date(2028,2,29)),"year delivery acknowledgment persists independently");
 check(markBirthdayYear(p,2099)&&!birthdayDue(p,date(2027,2,28))&&!birthdayDue(p,date(2099,2,28)),"date toggling cannot replay an already marked year");
 check(encodePlatformProfile(p,bytes)&&decodePlatformProfile(bytes.data(),bytes.size(),decoded)&&!birthdayDue(decoded,date(2027,2,28)),"annual bitmap survives serialization");
 auto& pet=state.monsters[0];pet.sleeping=1;pet.sleepMinutes=119;pet.hp=1;pet.sleepStartHp=1;pet.sleepStartMp=pet.mp;state.settings.bedMinute=22*60+30;state.settings.wakeMinute=6*60;sealState(state);
 p=profile(utc,state);const auto rng=state.rng;const auto steps=state.totalSteps;
 check(bool(advancePlatformClock(state,p,utc+60,1060))&&pet.sleepMinutes==120,"spring skips civil hour without free sleep recovery");
 check(state.wallMinute==static_cast<std::uint64_t>((spring+30-7*3600)/60)&&state.elapsedSecond==1060&&state.rng==rng&&state.totalSteps==steps,"spring calendar advances but elapsed/steps/RNG stay actual");
 const auto minutes=pet.sleepMinutes;check(bool(advancePlatformClock(state,p,utc+60,1060))&&pet.sleepMinutes==minutes,"same UTC boundary cannot be credited twice");
 const auto old=state;check(!advancePlatformClock(state,p,utc-60,1061)&&std::memcmp(&old,&state,sizeof(state))==0,"backward raw clock fails without mutation");
 state=createGame(4,fall/60-421);state.wallMinute=(fall-30-7*3600)/60;state.elapsedSecond=5000;state.settings.bedMinute=22*60+30;state.settings.wakeMinute=6*60;
 state.monsters[0].sleeping=1;state.monsters[0].sleepMinutes=150;state.monsters[0].hp=1;state.monsters[0].sleepStartHp=1;sealState(state);p=profile(fall-30,state);
 check(bool(advancePlatformClock(state,p,fall+30,5060))&&state.monsters[0].sleepMinutes==151,"fall repeated hour does not freeze or restart sleep");
 std::printf("Platform calendar/profile: %u checks passed\n",checks);
}
