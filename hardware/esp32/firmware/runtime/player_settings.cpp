#include "player_settings.hpp"
#include "opening_story.hpp"
#include <cstdio>
#include <cstring>
namespace hw {
namespace {
hearthwild::Result bad(const char* text){hearthwild::Result r{};r.error=hearthwild::Error::Invalid;std::snprintf(r.message,sizeof(r.message),"%s",text);return r;}
void setCalendar(hearthwild::UiPlayerSettings& out,const CalendarTime& t){out.year=t.year;out.month=t.month;out.day=t.day;out.hour=t.hour;out.minute=t.minute;}
CalendarTime entered(const hearthwild::UiPlayerSettings& in){CalendarTime t{};t.year=in.year;t.month=in.month;t.day=in.day;t.hour=in.hour;t.minute=in.minute;t.second=0;return t;}
}
bool fillPlayerSettings(const hearthwild::State& s,const PlatformProfile& p,std::int64_t raw,hearthwild::UiPlayerSettings& out){
 hearthwild::UiPlayerSettings next{};next.timeZone=p.timeZone;next.automaticDst=p.automaticDst;next.avatar=p.avatar;
 std::memcpy(next.playerName,p.playerName,20);next.birthdayMonth=p.birthdayMonth;next.birthdayDay=p.birthdayDay;next.setupMonth=p.setupMonth;next.setupDay=p.setupDay;
 next.bedMinute=s.settings.bedMinute;next.wakeMinute=s.settings.wakeMinute;next.soundEnabled=s.settings.soundEnabled;
 CalendarTime local{};next.applyDateTime=!p.clockValid;
 if(localCalendar(raw+p.rawToUtcSecond,p.timeZone,p.automaticDst,local)&&validCalendar(local))setCalendar(next,local);
 else next.applyDateTime=true;
 out=next;return true;
}
bool previewPlayerSettings(const PlatformProfile& p,std::int64_t raw,hearthwild::UiPlayerSettings& draft){
 if(draft.applyDateTime)return validCalendar(entered(draft));
 if(!p.clockValid||draft.timeZone>=timeZoneCount())return false;
 CalendarTime local{};if(!localCalendar(raw+p.rawToUtcSecond,draft.timeZone,draft.automaticDst,local)||!validCalendar(local))return false;
 setCalendar(draft,local);return true;
}
hearthwild::Result applyPlayerSettings(hearthwild::State& s,PlatformProfile& p,const hearthwild::UiPlayerSettings& input,bool finish,std::int64_t raw,std::uint64_t elapsed){
 using namespace hearthwild;
 if(raw<0||raw>8000000000ll||elapsed<s.elapsedSecond||elapsed>1000000000000000ull||p.rawToUtcSecond<-5000000000ll||p.rawToUtcSecond>5000000000ll)return bad("Clock needs confirmation before saving settings.");
 char name[20]{};
 if(!normalizePlayerName(input.playerName,name))return bad("Use a name of 1-19 letters, numbers, spaces, - . or '.");
 if(input.avatar>1)return bad("Choose a Boy or Girl avatar.");
 if(input.timeZone>=timeZoneCount())return bad("Choose a supported time zone.");
 if(input.bedMinute>=1440||input.wakeMinute>=1440||input.bedMinute==input.wakeMinute)return bad("Choose different bedtime and wake times.");
 if((input.birthdayMonth||input.birthdayDay)&&!validMonthDay(input.birthdayMonth,input.birthdayDay))return bad("Choose a valid birthday month and day, or leave both blank.");
 std::int64_t utc=raw+p.rawToUtcSecond;
 if(input.applyDateTime){if(!localCalendarUtc(entered(input),input.timeZone,input.automaticDst,utc))return bad("That date/time is invalid or skips at daylight saving.");}
 else if(!p.clockValid)return bad("Set the current local date and time first.");
 CalendarTime local{};if(!localCalendar(utc,input.timeZone,input.automaticDst,local)||!validCalendar(local))return bad("Use a date from 2000 to 2099.");
 PlatformProfile next=p;next.timeZone=input.timeZone;next.automaticDst=input.automaticDst;next.avatar=input.avatar;std::memcpy(next.playerName,name,20);
 next.rawToUtcSecond=utc-raw;next.configured=1;
 if(!validMonthDay(next.setupMonth,next.setupDay)){next.setupMonth=local.month;next.setupDay=local.day;}
 next.birthdayMonth=input.birthdayMonth?input.birthdayMonth:next.setupMonth;
 next.birthdayDay=input.birthdayMonth?input.birthdayDay:next.setupDay;
 const auto minute=static_cast<std::uint64_t>((utc+utcOffsetMinutes(next.timeZone,next.automaticDst,utc)*60)/60);
 // All input checks precede mutation. Rebase changes no needs/recovery/rewards.
 const auto prior=s.settings;
 s.settings.bedMinute=input.bedMinute;s.settings.wakeMinute=input.wakeMinute;s.settings.soundEnabled=input.soundEnabled;
 const auto rebased=rebaseCalendar(s,minute,elapsed);
 if(!rebased){s.settings=prior;sealState(s);return rebased;}
 if(finish){if(!s.settings.setupComplete)beginOpening(next);s.settings.setupComplete=1;if(atHome(s)){s.world.inTown=1;s.world.camp=0;s.world.stepRemainder=0;}}
 next.processedUtcMinute=utc/60;
 sealState(s);p=next;
 Result result{};result.events=Changed;std::snprintf(result.message,sizeof(result.message),"Player settings saved.");return result;
}
}
