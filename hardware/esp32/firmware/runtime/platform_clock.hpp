#pragma once
#include "hearthwild.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace hw {
struct CalendarTime {
  std::uint16_t year=2026;
  std::uint8_t month=1,day=1,hour=8,minute=0,second=0;
};
bool leapYear(unsigned year);
unsigned monthDays(unsigned year,unsigned month);
bool validCalendar(const CalendarTime&);
bool calendarEpoch(const CalendarTime&,std::int64_t& seconds);
bool epochCalendar(std::int64_t seconds,CalendarTime&);
std::uint8_t timeZoneCount();
const char* timeZoneName(std::uint8_t);
std::uint8_t timeZoneForIana(const char*);
int utcOffsetMinutes(std::uint8_t zone,bool automaticDst,std::int64_t utcSecond);
bool localCalendar(std::int64_t utcSecond,std::uint8_t zone,bool automaticDst,CalendarTime&);
// A skipped spring hour is invalid. An ambiguous autumn hour uses its later,
// standard-time occurrence. Manual clock changes grant no elapsed care.
bool localCalendarUtc(const CalendarTime&,std::uint8_t zone,bool automaticDst,
                       std::int64_t& utcSecond);
bool validMonthDay(unsigned month,unsigned day);
bool normalizePlayerName(const char* input,char (&output)[20]);

enum class ClockSource : std::uint8_t { Rtc=1,Browser=2,Session=3 };
struct PlatformProfile {
  std::uint8_t timeZone=0,automaticDst=1;
  std::uint8_t birthdayMonth=0,birthdayDay=0,setupMonth=0,setupDay=0;
  std::uint8_t avatar=0,configured=0,clockValid=0;
  ClockSource source=ClockSource::Session;
  char playerName[20]="Player";
  std::uint8_t birthdayYears[13]{};
  std::int64_t rawToUtcSecond=0;
  std::int64_t checkpointRawSecond=0,checkpointUtcSecond=0;
  std::int64_t processedUtcMinute=0;
  std::uint64_t checkpointElapsedSecond=0,checkpointLocalMinute=0;
  std::uint64_t clockNonce=0;
  std::uint64_t learnedHints=0;
  std::uint16_t hintDays[8]{}; // local calendar day + 1; zero means never visited
  std::uint8_t dailyHints[8]{};
  std::uint64_t stepDay=0,stepDayBaseline=0;
  bool stepCounterReady=false;
  std::uint16_t chestItems[12]{};
  std::uint32_t lastBondCycle=0; // Normal morning wake cycle + 1; zero means never used.
  bool linkDevice=false; // Permanent, non-discardable Link key item.
  std::uint8_t linkQuest=0,linkLesson=0;
  bool mindlink=false;
  std::uint16_t catalogItems[15]{};
  // Legacy v9/v10 timestamps are accepted only for migration. New gameplay
  // consumes physical accepted steps and never uses clock time for boosts.
  std::uint64_t boostUntil[4]{};
  std::uint16_t stepCharmSteps=0,lureSteps=0,xpSteps=0,quietMistSteps=0;
  std::uint8_t boostSeen=0; // One persistent ever-used bit for each canonical effect.
  hearthwild::EntityId rideMonsterId=0; // Preferred ride; availability is resolved against the live party.
  std::uint32_t itemAwardBattle=0;
  std::uint64_t itemAwardSteps=0;
  std::uint8_t arenaExtras=0;
  std::uint16_t rareBondGifts[3]{}; // 2/3/4-star bag stock; basic gifts keep their original State counter.
};
constexpr std::size_t kPlatformProfileBytes=192;
inline void syncDailySteps(PlatformProfile& p,const hearthwild::State& s){
 const auto day=s.wallMinute/1440;
 if(!p.stepCounterReady||p.stepDay!=day||p.stepDayBaseline>s.totalSteps){p.stepDay=day;p.stepDayBaseline=s.totalSteps;p.stepCounterReady=true;}
}
inline std::uint64_t dailySteps(const PlatformProfile& p,const hearthwild::State& s){
 return p.stepCounterReady&&p.stepDay==s.wallMinute/1440&&s.totalSteps>=p.stepDayBaseline?s.totalSteps-p.stepDayBaseline:0;
}
void migrateLegacyCatalogBoosts(PlatformProfile&);
bool validPlatformProfile(const PlatformProfile&);
bool encodePlatformProfile(const PlatformProfile&,std::vector<std::uint8_t>&);
bool decodePlatformProfile(const void*,std::size_t,PlatformProfile&);
bool validatePlatformPayload(const void*,std::size_t);
bool platformProfileMatchesState(const PlatformProfile&,const hearthwild::State&);
bool birthdayDue(const PlatformProfile&,const CalendarTime& currentLocal);
bool markBirthdayYear(PlatformProfile&,unsigned year);
// Called on a private candidate. Real UTC-minute boundaries alone award care.
// The caller checkpoints the updated processed-minute cursor with State.
hearthwild::Result advancePlatformClock(hearthwild::State&,PlatformProfile&,
  std::int64_t rawSecond,std::uint64_t actualElapsedSecond);
bool stampPlatformCheckpoint(PlatformProfile&,const hearthwild::State&,std::int64_t rawSecond);
}
