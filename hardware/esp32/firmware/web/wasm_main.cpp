#include "../runtime/encounter_contact.hpp"
#include "../runtime/breeding_gifts.hpp"
#include "link_story.hpp"
#include "../runtime/home_supplies.hpp"
#include "../runtime/item_catalog.hpp"
#include "../runtime/riding.hpp"
#include "../runtime/daily_bond.hpp"
#include "../runtime/opening_story.hpp"
#include "../runtime/discovery_hints.hpp"
#include "hearthwild.hpp"
#include "chapter_two.hpp"
#include "pet_conversation.hpp"
#include "hearthwild_ui.hpp"
#include "save_journal.hpp"
#include "away_trail.hpp"
#include "archive_transaction.hpp"
#include "confirmed_checkpoint.hpp"
#include "autosave_policy.hpp"
#include "browser_archive.hpp"
#include "browser_platform.hpp"
#include "player_settings.hpp"
#include "birthday_capture.hpp"
#include "lvgl.h"
#include <emscripten.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <vector>

EM_JS(int, browser_can_write, (), {return globalThis.EarthwildArchiveWriter&&globalThis.EarthwildArchiveWriter.allowed?1:0;});
EM_JS(void, browser_storage_reason, (char* out,int capacity), {
  var message=globalThis.EarthwildArchiveWriter&&globalThis.EarthwildArchiveWriter.reason;
  stringToUTF8(message||'Your previous save is preserved. Safe saving is unavailable.',out,capacity);
});
EM_JS(int, reset_browser_game, (), {
  const writer=globalThis.EarthwildArchiveWriter;
  if(!writer||!writer.allowed||typeof globalThis.resetEarthwildStorage!=='function')return 0;
  writer.allowed=false;
  if(!globalThis.resetEarthwildStorage())return 0;
  setTimeout(()=>location.reload(),0);return 1;
});
EM_JS(double, raw_seconds, (), { return Math.floor(Date.now()/1000); });
EM_JS(double, legacy_local_seconds, (), {
  var offset=0;try{var raw=localStorage.getItem('earthwild-current-game-v4-clock-offset');if(raw===null)raw=localStorage.getItem('earthwild-current-game-v3-clock-offset');if(raw===null)raw=localStorage.getItem('earthwild-current-game-v2-clock-offset');if(raw===null)raw=localStorage.getItem('earthwild-clock-offset');var value=Number(raw||0);if(Number.isFinite(value))offset=value;}catch(e){}
  return Math.floor((Date.now()-new Date().getTimezoneOffset()*60000)/1000+offset*60);
});
EM_JS(void, browser_time_zone, (char* out,int capacity), {
  var zone='Etc/UTC';try{zone=Intl.DateTimeFormat().resolvedOptions().timeZone||zone;}catch(e){}
  stringToUTF8(zone,out,capacity);
});
EM_JS(int, request_birthday_export, (), {
  if(typeof window.earthwildExportBirthday!=='function')return 0;
  setTimeout(function(){window.earthwildExportBirthday();},0);return 1;
});
EM_JS(unsigned int, read_journal_receipt, (), {
  try {
    var raw=localStorage.getItem('earthwild-current-game-v4-journal-read');
    if(raw===null)raw=localStorage.getItem('earthwild-current-game-v3-journal-read');
    if(raw===null)raw=localStorage.getItem('earthwild-current-game-v2-journal-read');
    if(raw===null)raw=localStorage.getItem('earthwild-current-game-v1-journal-read');
    var value=raw===null?0:Number(raw);
    return Number.isInteger(value)&&value>=0&&value<=4294967295?value:0;
  } catch(e) { return 0; }
});
EM_JS(void, write_journal_receipt, (unsigned int value), {
  if(!globalThis.EarthwildArchiveWriter||!globalThis.EarthwildArchiveWriter.allowed)return;
  try{localStorage.setItem('earthwild-current-game-v4-journal-read',String(value>>>0));}catch(e){}
});
EM_JS(int, read_bank_ready, (int format), {
  try{var value=localStorage.getItem('earthwild-current-game-v'+format+'-ready');return value===null?0:value===String(format)?1:-1;}catch(e){return -1;}
});
EM_JS(int, commit_bank_ready, (), {
  if(!globalThis.EarthwildArchiveWriter||!globalThis.EarthwildArchiveWriter.allowed)return 0;
  try{
    var key='earthwild-current-game-v4-ready',value=localStorage.getItem(key);
    if(value!==null)return value==='4'?1:0;
    for(var pair of [['earthwild-current-game-v4-clock-offset','earthwild-current-game-v3-clock-offset','earthwild-current-game-v2-clock-offset','earthwild-clock-offset'],['earthwild-current-game-v4-journal-read','earthwild-current-game-v3-journal-read','earthwild-current-game-v2-journal-read','earthwild-current-game-v1-journal-read'],['earthwild-current-game-v4-brightness','earthwild-current-game-v3-brightness']]){
      if(localStorage.getItem(pair[0])===null){var prior=null;for(var i=1;i<pair.length&&prior===null;++i)prior=localStorage.getItem(pair[i]);if(prior!==null)localStorage.setItem(pair[0],prior);}
    }
    localStorage.setItem(key,'4');return localStorage.getItem(key)==='4'?1:0;
  }catch(e){return 0;}
});
EM_JS(int, read_record, (int format,int slot,unsigned char* out,int capacity), {
  try {
    var value=localStorage.getItem('earthwild-current-game-v'+format+'-'+slot);
    if(value===null) return -1;
    var bytes=atob(value);if(bytes.length>capacity) return -2;
    for(var i=0;i<bytes.length;i++) HEAPU8[out+i]=bytes.charCodeAt(i);
    return bytes.length;
  } catch(e) { return -2; }
});
EM_JS(int, write_record, (int slot,const unsigned char* data,int size), {
  if(!globalThis.EarthwildArchiveWriter||!globalThis.EarthwildArchiveWriter.allowed)return 0;
  try {
    var value="";for(var i=0;i<size;i++)value+=String.fromCharCode(HEAPU8[data+i]);
    localStorage.setItem('earthwild-current-game-v4-'+slot,btoa(value));return 1;
  } catch(e) { return 0; }
});
EM_JS(unsigned, browserBrightness, (), {try{var n=Number(localStorage.getItem('earthwild-current-game-v4-brightness')||localStorage.getItem('earthwild-current-game-v3-brightness')||50);return Number.isFinite(n)&&n>=10&&n<=100?n:50;}catch(e){return 50;}});
EM_JS(int, setBrowserBrightness, (unsigned percent,int persist), {try{if(persist)localStorage.setItem('earthwild-current-game-v4-brightness',String(percent));var canvas=document.getElementById('game');if(canvas)canvas.style.filter='brightness('+(percent/50)+')';return 1;}catch(e){return 0;}});
EM_JS(void, paint, (const unsigned char* frame), {
  var canvas=document.getElementById('game');if(!canvas)return;
  var image=globalThis.EarthwildFrame||(globalThis.EarthwildFrame=new ImageData(368,448));
  var out=image.data;
  for(var i=0;i<368*448;i++){var p=i*4;out[p]=HEAPU8[frame+p+2];out[p+1]=HEAPU8[frame+p+1];out[p+2]=HEAPU8[frame+p];out[p+3]=255;}
  canvas.getContext('2d',{alpha:false}).putImageData(image,0,0);
});
EM_JS(void, sound, (int cue,int species), {if(globalThis.earthwildSound)globalThis.earthwildSound(cue,species);});
EM_JS(void, screen_state, (int awake), {if(globalThis.earthwildScreen)globalThis.earthwildScreen(!!awake);});

namespace {
using namespace hearthwild;
static_assert(kSaveVersion==6 && kSaveBankVersion==4,"Review browser save banks for a new format");
State game{},candidate{},loadedPayload{};
std::size_t originalPayloadSize=0;
ArchiveBatch archiveScratch{};
hw::BrowserArchiveBlobStore archiveBlobs;
FamilyArchive familyArchive(archiveBlobs);
hw::BrowserPlatformStore platformStorage; // Birthday/Link auxiliary values retain their existing namespace.
hw::BrowserPlatformStore profileStorage("earthwild-platform-clock-v4-");
hw::BrowserPlatformStore releasedProfileStorage("earthwild-platform-clock-v1-",true);
hw::PlayerPlatform playerPlatform(profileStorage),releasedPlatform(releasedProfileStorage);
hw::BirthdayAlbum birthdayAlbum(platformStorage);
hw::PlatformProfile candidateProfile{};
hw::BirthdayCapture birthdayCapture;
bool archiveAvailable=false,rootAvailable=false,platformInitialized=false;
bool storageOk=false,recoveryNoticePending=false;
char recoveryMessage[256]="Your saved game is preserved. Safe saving is unavailable.";
struct BrowserStore : hw::RecordStore {
  explicit BrowserStore(unsigned value=4):format(value){}
  unsigned format;
  hw::ReadStatus read(unsigned n,std::vector<std::uint8_t>& out) override {
    out.resize(hw::SaveJournal::kMaxPayload+32);
    const int count=read_record(format,n,out.data(),out.size());
    if(count<0){out.clear();return count==-1?hw::ReadStatus::Missing:hw::ReadStatus::Error;}
    out.resize(count);return hw::ReadStatus::Ok;
  }
  bool write(unsigned n,const std::vector<std::uint8_t>& bytes) override {
    return format==4&&write_record(n,bytes.data(),bytes.size())!=0;
  }
} storage,releasedStorage(3),previousStorage(2),legacyStorage(1);
hw::SaveJournal saves(storage,kSaveBankVersion),releasedSaves(releasedStorage,3),previousSaves(previousStorage,2),legacySaves(legacyStorage,1);
const hw::SaveJournal* profileSourceJournal=&saves;
bool pendingBankMigration=false;
std::vector<unsigned char> pixels(368*448*4),buffer(368*448*4);
bool pressed=false,pressLatched=false,powerAwake=true,visible=true;
int pointerX=0,pointerY=0;
double started=0,lastFrame=0,lastSecond=0,rawSampleAt=0;
std::int64_t rawSample=0,candidateRawSecond=0;
std::uint64_t elapsedBase=0;
bool clockCorrection=false;
void failStorage(const char* message) {
  storageOk=false;recoveryNoticePending=true;
  std::snprintf(recoveryMessage,sizeof(recoveryMessage),"%s",message);
}
Result rejected(const char* message=nullptr) {
  Result r{};r.error=Error::Busy;
  std::snprintf(r.message,sizeof(r.message),"%s",message?message:"Saving is unavailable. Your saved game is preserved.");
  return r;
}
Result familyFailure(ArchiveStatus status) {
  return rejected(status==ArchiveStatus::Full?"Family storage is full. Your companions and history are safe.":
                  "Family storage is unavailable. Your companions and supplies were not changed.");
}
bool mayMutate() {return storageOk&&browser_can_write()&&!birthdayCapture.active();}
bool rawNow(std::int64_t& out) {
  const double value=raw_seconds();
  if(!std::isfinite(value)||value<0||value>8000000000.0)return false;
  out=static_cast<std::int64_t>(value);return true;
}
std::uint64_t actualElapsed() {
  const auto seconds=static_cast<std::uint64_t>(std::max(0.0,(emscripten_get_now()-started)/1000));
  return seconds>1000000000000000ull-elapsedBase?1000000000000000ull:elapsedBase+seconds;
}
bool validVersion(const void* data,std::size_t size,unsigned expected) {
  if(!data||size<6)return false;
  std::uint16_t version=0;
  std::memcpy(&version,static_cast<const unsigned char*>(data)+offsetof(State,version),sizeof(version));
  return version==expected&&validateStatePayload(data,size);
}
bool validCurrent(const void* data,std::size_t size) {
  if((size!=13848&&size!=13864&&size!=13888&&size!=sizeof(State))||!validateStatePayload(data,size))return false;
  if(!archiveAvailable)return true; // A preserved read-only recovery view.
  if(!importStatePayload(data,size,candidate))return false;
  return hw::verifyFamilyHead(candidate,familyArchive,archiveScratch)==ArchiveStatus::Ok;
}
bool validPrevious(const void* p,std::size_t n){return n==10568&&validVersion(p,n,2);}
bool validLegacy(const void* p,std::size_t n){return n==9536&&validVersion(p,n,1);}
bool loadedRecord(hw::LoadStatus value){return value==hw::LoadStatus::Loaded||value==hw::LoadStatus::Recovered;}
unsigned browserZone() {
  char name[80]{};browser_time_zone(name,sizeof(name));
  const auto zone=hw::timeZoneForIana(name);return zone<hw::timeZoneCount()?zone:0;
}
bool civilToUtc(std::int64_t civil,unsigned zone,std::int64_t& utc) {
  hw::CalendarTime date{};
  return hw::epochCalendar(civil,date)&&hw::validCalendar(date)&&
         hw::localCalendarUtc(date,zone,true,utc);
}
hw::PlatformProfile legacySeed(const State& state,std::int64_t raw) {
  hw::PlatformProfile p{};p.timeZone=browserZone();p.automaticDst=1;
  p.source=hw::ClockSource::Browser;p.clockValid=1;
  std::int64_t utc=raw;
  civilToUtc(static_cast<std::int64_t>(state.wallMinute)*60,p.timeZone,utc);
  p.rawToUtcSecond=utc-raw;p.processedUtcMinute=utc/60;
  // This seed is never an activation. Legacy migration explicitly rebases it
  // before staging; a Ready load ignores it in favor of the exact paired sidecar.
  p.checkpointRawSecond=raw;p.checkpointUtcSecond=utc;
  p.checkpointElapsedSecond=state.elapsedSecond;p.checkpointLocalMinute=state.wallMinute;
  return p;
}
bool loadBase(bool& fresh,bool& currentRoot,bool& normalized) {
  fresh=currentRoot=normalized=false;rootAvailable=false;pendingBankMigration=false;profileSourceJournal=&saves;originalPayloadSize=0;
  std::int64_t raw=0;if(!rawNow(raw))return false;
  const auto zone=browserZone();
  const auto civil=raw+hw::utcOffsetMinutes(zone,true,raw)*60;
  game=createGame(1,std::max<std::int64_t>(0,civil/60));
  archiveAvailable=archiveBlobs.open()==hw::BlobStatus::Ok;
  const int activated=read_bank_ready(4);
  std::size_t size=0;
  const auto current=saves.load(&loadedPayload,sizeof(loadedPayload),size,validCurrent);
  if(loadedRecord(current)) {
    const auto imported=importStatePayload(&loadedPayload,size,game);
    if(!imported||!validateState(game)||!archiveAvailable||activated<0)return false;
    originalPayloadSize=size;normalized=imported.events&Changed;currentRoot=true;rootAvailable=true;return true;
  }
  if(activated!=0||current==hw::LoadStatus::IoError)return false;
  const int releasedActivated=read_bank_ready(3);
  const auto released=releasedSaves.load(&loadedPayload,sizeof(loadedPayload),size,validCurrent);
  if(loadedRecord(released)) {
    const auto imported=importStatePayload(&loadedPayload,size,game);
    if(!imported||!validateState(game)||!archiveAvailable||releasedActivated<0)return false;
    // Authenticate the exact released payload/profile before staging any v4
    // record. The old roots, clock markers and auxiliary values stay intact.
    originalPayloadSize=size;normalized=imported.events&Changed;
    pendingBankMigration=true;profileSourceJournal=&releasedSaves;rootAvailable=true;return true;
  }
  if(releasedActivated!=0||released==hw::LoadStatus::IoError)return false;
  const int previousActivated=read_bank_ready(2);
  const auto previous=previousSaves.load(&loadedPayload,sizeof(loadedPayload),size,validPrevious);
  if(loadedRecord(previous)) {
    if(!importStatePayload(&loadedPayload,size,game)||!validateState(game)||previousActivated<0)return false;
  } else {
    if(previousActivated!=0||previous==hw::LoadStatus::IoError)return false;
    const auto old=legacySaves.load(&loadedPayload,sizeof(loadedPayload),size,validLegacy);
    if(loadedRecord(old)) {
      if(!importStatePayload(&loadedPayload,size,game)||!validateState(game))return false;
    } else if(current==hw::LoadStatus::Empty&&released==hw::LoadStatus::Empty&&previous==hw::LoadStatus::Empty&&old==hw::LoadStatus::Empty) {
      game=createGame(static_cast<unsigned>(raw)|1,std::max<std::int64_t>(0,civil/60));
      game.settings.setupComplete=0;game.settings.bedMinute=22*60+30;sealState(game);fresh=true;
    } else return false;
  }
  if(!archiveAvailable||!browser_can_write())return false;
  candidate=game;
  if(hw::stageInitialFamily(candidate,familyArchive,archiveScratch)!=ArchiveStatus::Ok||!validateState(candidate))return false;
  // The unchanged game/schema migration first creates a recoverable base root.
  // No care, setup or profile edits are published until the paired checkpoint.
  bool enabled=true;
  if(!hw::saveConfirmedCheckpoint(saves,enabled,&candidate,sizeof(candidate)))return false;
  game=candidate;rootAvailable=true;return true;
}
Result synchronizeClock(State& state,hw::PlatformProfile& profile,std::int64_t& raw) {
  const auto contact=hw::protectEncounterContact(state,hw_ui_encounter_contact_pending(state.event.id));
  const auto battleContact=hw::protectBattleContact(state,hw_ui_battle_contact_pending(state.battle.id));
  const auto synchronize=[&]()->Result {
  if(!rawNow(raw))return rejected("Clock unavailable. Your saved progress is preserved.");
  const double now=emscripten_get_now();
  const auto expected=rawSample+static_cast<std::int64_t>(std::max(0.0,(now-rawSampleAt)/1000));
  const bool jump=rawSampleAt>0&&std::llabs(raw-expected)>3;
  rawSample=raw;rawSampleAt=now;
  const auto utc=raw+profile.rawToUtcSecond;
  if(utc<0)return rejected("Clock needs review. Your progress is preserved.");
  const auto civil=utc+hw::utcOffsetMinutes(profile.timeZone,profile.automaticDst,utc)*60;
  if(civil<0)return rejected("Clock needs review. Your progress is preserved.");
  clockCorrection=jump||utc/60<profile.processedUtcMinute;
  if(!state.settings.setupComplete||clockCorrection) {
    const auto r=rebaseCalendar(state,civil/60,actualElapsed());
    if(r)profile.processedUtcMinute=utc/60;
    return r;
  }
  return hw::advancePlatformClock(state,profile,raw,actualElapsed());
  };
  auto result=synchronize();if(result)result.events|=contact.events|battleContact.events;return result;
}
bool beginCandidate(Result& clock,bool encounterContact=false,bool battleContact=false) {
  if(!mayMutate())return false;
  candidate=game;candidateProfile=playerPlatform.profile();
  const auto contact=hw::protectEncounterContact(candidate,encounterContact);
  const auto battle=hw::protectBattleContact(candidate,battleContact);
  clock=synchronizeClock(candidate,candidateProfile,candidateRawSecond);
  if(clock){clock.events|=contact.events|battle.events;hw::syncDailySteps(candidateProfile,candidate);const auto progression=upgradeProgression(candidate);clock.events|=progression.events;}
  if(!clock){failStorage(clock.message);return false;}
  return true;
}
void effects(const Result& r){if((r.events&Encounter)&&game.settings.soundEnabled)sound(5,0);}
bool publishCandidate(Result& r,bool durable=true) {
  if(r){const auto synced=chapterSyncLegacy(candidate,candidateProfile.avatar,candidateProfile.linkDevice,archiveAvailable?&familyArchive:nullptr);r.events|=synced.events;}
  if(r&&hw::applyCatalogProgress(game,candidate,candidateProfile,r))durable=true;
  if(r&&hw::grantDiscoveryMilestones(candidate,candidateProfile)){r.events|=Changed;durable=true;}
  if(!r||(r.events&Changed)==0)return static_cast<bool>(r);
  if(!mayMutate()){r=rejected();return false;}
  bool appended=false;
  const auto staged=hw::stageFamilyDelta(game,candidate,familyArchive,archiveScratch,appended);
  if(staged!=ArchiveStatus::Ok){r=familyFailure(staged);return false;}
  if(durable||appended||hw::checkpointBoundary(game,candidate,r)) {
    if(!playerPlatform.prepare(candidate,saves,candidateProfile,candidateRawSecond)||!validateState(candidate)||
       !hw::saveConfirmedCheckpoint(saves,storageOk,&candidate,sizeof(candidate))||
       !playerPlatform.confirm(candidate,saves)) {
      failStorage("Saving could not be confirmed. Reload to recover your preserved family.");
      r=rejected(recoveryMessage);return false;
    }
  } else playerPlatform.profile()=candidateProfile;
  game=candidate;effects(r);return true;
}
void loadGame() {
  storageOk=false;platformInitialized=false;
  bool fresh=false,currentRoot=false,normalized=false;
  if(!loadBase(fresh,currentRoot,normalized))return;
  std::int64_t raw=0;if(!rawNow(raw))return;
  const auto seed=legacySeed(game,raw);
  // SHA identity authenticates the exact journal payload before normalization.
  auto status=hw::PlatformLoad::Recovery;
  if(pendingBankMigration) {
    const auto prior=releasedPlatform.load(game,*profileSourceJournal,seed,&loadedPayload,originalPayloadSize);
    if(prior!=hw::PlatformLoad::Recovery&&playerPlatform.adoptMigrationProfile(game,releasedPlatform))status=prior;
  } else status=playerPlatform.load(game,saves,seed,currentRoot?&loadedPayload:nullptr,currentRoot?originalPayloadSize:0);
  platformInitialized=true;
  if(status==hw::PlatformLoad::Recovery){failStorage("Your player settings or clock need recovery. The latest game is preserved.");return;}
  if(!browser_can_write())return;
  elapsedBase=game.elapsedSecond;started=emscripten_get_now();rawSample=raw;rawSampleAt=started;
  candidate=game;candidateProfile=playerPlatform.profile();candidateRawSecond=raw;
  if(status==hw::PlatformLoad::Legacy) {
    // One-time .10 migration intentionally grants no offline care: old clock
    // values were civil time, not a reliable elapsed UTC anchor.
    std::int64_t utc=raw;
    const auto displayed=static_cast<std::int64_t>(legacy_local_seconds());
    if(!fresh)civilToUtc(displayed,candidateProfile.timeZone,utc);
    candidateProfile.rawToUtcSecond=utc-raw;candidateProfile.processedUtcMinute=utc/60;
    candidateProfile.source=hw::ClockSource::Browser;candidateProfile.clockValid=1;
    const auto civil=utc+hw::utcOffsetMinutes(candidateProfile.timeZone,candidateProfile.automaticDst,utc)*60;
    if(!rebaseCalendar(candidate,civil/60,game.elapsedSecond))return;
  } else {
    const auto &profile=playerPlatform.profile();
    if(raw>=profile.checkpointRawSecond) {
      const auto away=static_cast<std::uint64_t>(raw-profile.checkpointRawSecond);
      if(away>1000000000000000ull-elapsedBase)return;
      elapsedBase+=away;
    }
    auto clock=synchronizeClock(candidate,candidateProfile,candidateRawSecond);
    if(!clock){failStorage(clock.message);return;}
  }
  chapterSyncLegacy(candidate,candidateProfile.avatar,candidateProfile.linkDevice,archiveAvailable?&familyArchive:nullptr);
  // Every upgraded checkpoint is sidecar -> verified game root -> marker.
  // Failed/uncertain writes freeze this branch rather than retrying stale RAM.
  if(!playerPlatform.prepare(candidate,saves,candidateProfile,candidateRawSecond)||!validateState(candidate)) {
    failStorage("Player settings could not be staged. Your previous game is preserved.");return;
  }
  storageOk=true;
  if(!hw::saveConfirmedCheckpoint(saves,storageOk,&candidate,sizeof(candidate))||!playerPlatform.confirm(candidate,saves)) {
    failStorage("The new clock checkpoint could not be confirmed. Reload to recover safely.");return;
  }
  game=candidate;
  if(!commit_bank_ready()){failStorage("Game activation could not be confirmed. Reload to recover safely.");return;}
  pendingBankMigration=false;profileSourceJournal=&saves;originalPayloadSize=0;
  if(fresh)write_journal_receipt(0);
  recoveryNoticePending=false;
  (void)normalized;
}
bool clockNeedsSave(const hw::PlatformProfile& previous,const Result& clock) {
  (void)previous;return clockCorrection||(clock.events&~Changed);
}
Result dispatch(Action action) {
  if(!mayMutate()||(action.kind==ActionKind::SetSleepSchedule&&!game.settings.setupComplete))return rejected();
  const auto prior=playerPlatform.profile();Result clock{};
  if(!beginCandidate(clock,action.kind==ActionKind::EngageEvent&&!action.a,action.kind==ActionKind::ChooseCommands))return rejected();
  const auto priorEvent=candidate.event;
  chapterSyncLegacy(candidate,candidateProfile.avatar,candidateProfile.linkDevice,archiveAvailable?&familyArchive:nullptr);
  auto r=act(candidate,action,&familyArchive);
  if(!r){publishCandidate(clock,clockNeedsSave(prior,clock));return r;}
  if(action.kind==ActionKind::InteractEvent){const int recipe=hw::claimTrailRecipe(candidateProfile,priorEvent);if(recipe>=0)std::snprintf(r.message,sizeof(r.message),"You found a recipe: Cookbook page %02u - %s. Cook it at home.",recipe+1,hw::homeRecipes[recipe].name);}
  r.events|=clock.events;publishCandidate(r,hw::checkpointAction(action.kind));return r;
}
Result linkStoryAction(unsigned action){
 Result clock{};if(!beginCandidate(clock)){Result r{};r.error=Error::Busy;std::snprintf(r.message,sizeof(r.message),"Saving is not ready.");return r;}
 auto r=hw::linkStory(candidate,candidateProfile,static_cast<hw::LinkStoryAction>(action));if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;
}
Result buyBreedingGift(unsigned tier,unsigned quantity){
 Result clock{};if(!beginCandidate(clock))return rejected();
 auto r=hw::buyBondGift(candidate,candidateProfile,tier,quantity);if(!r)return r;
 r.events|=clock.events;publishCandidate(r,true);return r;
}
Result breedPair(unsigned char a,unsigned char b,const Inheritance& inherited) {
  Result clock{};if(!beginCandidate(clock))return rejected();
  auto r=hw::breedWithGift(candidate,candidateProfile,a,b,inherited,&familyArchive);
  if(!r){publishCandidate(clock);return r;}r.events|=clock.events;publishCandidate(r);return r;
}
void addStepsForTest(unsigned count) {
  if(!mayMutate()||!game.settings.setupComplete)return;
  Result clock{};if(!beginCandidate(clock))return;
  auto r=hw::catalogAddSteps(candidate,candidateProfile,count,&familyArchive,hw::openingPending(candidateProfile));r.events|=clock.events;
  publishCandidate(r,false);hw_ui_result(r);
}
EntityId familyRoot(unsigned char index){return index<game.monsterCount?game.monsters[index].id:0;}
ArchiveStatus familyNodeView(EntityId id,FamilyNode& out){return familyNode(game,id,out,archiveAvailable?&familyArchive:nullptr);}
ArchiveStatus familyChildren(EntityId parent,EntityId after,FamilyNode* rows,unsigned char capacity,unsigned char& count,bool& more) {
  count=0;more=false;if(!archiveAvailable)return ArchiveStatus::Unsupported;
  const auto status=familyArchive.listChildren(game.gameUuid,game.archiveHead,parent,after,rows,capacity,count,more);
  if(status!=ArchiveStatus::Ok)return status;
  for(unsigned i=0;i<count;++i){FamilyNode current{};if(familyNode(game,rows[i].id,current,&familyArchive)==ArchiveStatus::Ok)rows[i]=current;}
  return ArchiveStatus::Ok;
}
ArchiveStatus coldPage(EntityId after,FamilyNode* rows,unsigned char capacity,unsigned char& count,bool& more) {
  if(!archiveAvailable){count=0;more=false;return ArchiveStatus::Unsupported;}
  return hw::listColdFamily(game,familyArchive,after,rows,capacity,count,more);
}
Result archivePet(unsigned char index) {
  Result clock{};if(!beginCandidate(clock))return rejected();
  auto r=act(candidate,{ActionKind::SetHibernation,index,1},&familyArchive);
  if(r)r=coldArchive(candidate,index);
  if(r)r.events|=clock.events;publishCandidate(r);return r;
}
Result restorePet(EntityId id) {
  Result clock{};if(!beginCandidate(clock))return rejected();
  PetRecord pet{};const auto status=familyArchive.getPet(game.gameUuid,game.archiveHead,id,pet);
  if(status!=ArchiveStatus::Ok)return familyFailure(status);
  auto r=restoreCold(candidate,pet);
  if(r){unsigned index=0;while(index<candidate.monsterCount&&candidate.monsters[index].id!=id)++index;
    if(index==candidate.monsterCount)return familyFailure(ArchiveStatus::Corrupt);
    const auto wake=act(candidate,{ActionKind::SetHibernation,static_cast<std::uint16_t>(index),0},&familyArchive);
    if(!wake)return wake;r.events|=clock.events;}
  publishCandidate(r);return r;
}
bool playerSettings(UiPlayerSettings& out) {
  std::int64_t raw=0;
  return platformInitialized&&playerPlatform.healthy()&&!playerPlatform.recovering()&&rawNow(raw)&&
         hw::fillPlayerSettings(game,playerPlatform.profile(),raw,out);
}
bool previewPlayer(UiPlayerSettings& draft) {
  std::int64_t raw=0;
  return platformInitialized&&playerPlatform.healthy()&&rawNow(raw)&&
         hw::previewPlayerSettings(playerPlatform.profile(),raw,draft);
}
Result savePlayerSettings(const UiPlayerSettings& draft,bool finish) {
  Result clock{};if(!beginCandidate(clock))return rejected();
  auto r=hw::applyPlayerSettings(candidate,candidateProfile,draft,finish,candidateRawSecond,actualElapsed());
  if(!r){publishCandidate(clock);return r;}r.events|=clock.events;publishCandidate(r);return r;
}
Result openingNext(unsigned phase,const char* name){Result clock{};if(!beginCandidate(clock))return hw::homeFailure(Error::Busy,"Saving is not ready yet.");
 auto r=hw::advanceOpening(candidate,candidateProfile,phase,name);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;
}
bool birthdayCalendar(hw::CalendarTime& local) {
  const auto& p=playerPlatform.profile();std::int64_t raw=0;return rawNow(raw)&&hw::localCalendar(raw+p.rawToUtcSecond,p.timeZone,p.automaticDst,local);
}
bool birthdayDue() {
  if(!(storageOk&&platformInitialized&&!birthdayCapture.active()&&game.settings.setupComplete))return false;
  if(birthdayAlbum.pending(game.gameUuid))return true;
  hw::CalendarTime local{};return birthdayCalendar(local)&&hw::birthdayDue(playerPlatform.profile(),local);
}
bool birthdayCard(unsigned year,hw::BirthdayMemory& out) {
  if(!(storageOk&&platformInitialized&&!birthdayCapture.active()&&game.settings.setupComplete))return false;
  if(year)return birthdayAlbum.load(game.gameUuid,year,out);
  year=birthdayAlbum.pending(game.gameUuid);
  if(year)return birthdayAlbum.load(game.gameUuid,year,out);
  hw::CalendarTime local{};
  if(!birthdayCalendar(local)||!hw::birthdayDue(playerPlatform.profile(),local))return false;
  if(!birthdayAlbum.load(game.gameUuid,local.year,out)&&!hw::captureBirthday(game,familyArchive,playerPlatform.profile(),local.year,out))return false;
  return birthdayAlbum.show(out);
}
unsigned birthdayYears(std::uint16_t* years,unsigned capacity) {return birthdayAlbum.years(game.gameUuid,years,capacity);}
Result chooseRideMonster(EntityId id){Result clock{};if(!beginCandidate(clock))return hw::rideError(Error::Busy,"Saving is not ready.");auto r=hw::setRideMonster(candidate,candidateProfile,id);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;}
Result useCatalogItem(unsigned item,unsigned target){Result clock{};if(!beginCandidate(clock))return hw::catalogError(Error::Busy,"Saving is not ready.");auto r=hw::catalogUse(candidate,candidateProfile,item,target);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;}
Result buyCatalogItem(unsigned item,unsigned quantity){Result clock{};if(!beginCandidate(clock))return hw::catalogError(Error::Busy,"Saving is not ready.");auto r=hw::catalogBuy(candidate,candidateProfile,item,quantity);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;}
Result sellShopItem(unsigned item,unsigned quantity){Result clock{};if(!beginCandidate(clock))return hw::catalogError(Error::Busy,"Saving is not ready.");auto r=hw::shopSell(candidate,candidateProfile,item,quantity);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;}
Result discardCatalogItem(unsigned item,unsigned quantity){Result clock{};if(!beginCandidate(clock))return hw::catalogError(Error::Busy,"Saving is not ready.");auto r=hw::catalogDiscard(candidateProfile,item,quantity);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;}
Result renamePet(EntityId id,const char* name){Result clock{};if(!beginCandidate(clock))return hw::homeFailure(Error::Busy,"Saving is not ready yet.");auto result=renameMonster(candidate,id,name);if(!result)return result;result.events|=clock.events;publishCandidate(result,true);return result;}
Result completeBondTime(const EntityId* ids,unsigned count){Result clock{};if(!beginCandidate(clock))return hw::homeFailure(Error::Busy,"Saving is not ready yet.");auto result=hw::completeBondTime(candidate,candidateProfile,ids,count,&familyArchive);if(!result)return result;result.events|=clock.events;publishCandidate(result,true);return result;}
Result cookHome(unsigned recipe){Result clock{};if(!beginCandidate(clock))return hw::homeFailure(Error::Busy,"Saving is not ready yet.");auto result=hw::cookHome(candidate,candidateProfile,recipe);if(!result)return result;result.events|=clock.events;publishCandidate(result,true);return result;}
Result chestTransfer(unsigned item,unsigned quantity,bool deposit){Result clock{};if(!beginCandidate(clock))return hw::homeFailure(Error::Busy,"Saving is not ready yet.");auto result=hw::transferHome(candidate,candidateProfile,item,quantity,deposit);if(!result)return result;result.events|=clock.events;publishCandidate(result,true);return result;}
int claimHint(unsigned source,unsigned detail) {
  Result clock{};if(!beginCandidate(clock))return -1;
  const unsigned id=hw::claimDiscovery(candidateProfile,candidate,source,detail);
  clock.events|=Changed;
  if(!publishCandidate(clock,true))return -1;
  return static_cast<int>(id);
}
Result acknowledgeBirthday() {
  const unsigned year=birthdayAlbum.pending(game.gameUuid);
  hw::BirthdayMemory card{};
  if(!year||!birthdayAlbum.load(game.gameUuid,year,card))return rejected();
  Result clock{};if(!beginCandidate(clock))return rejected();
  hw::markBirthdayYear(candidateProfile,year);
  clock.events|=Changed;
  if(!publishCandidate(clock)||!birthdayAlbum.dismiss(game.gameUuid))return rejected();
  return clock;
}
Result shareBirthday() {
  if(birthdayCapture.active()||!request_birthday_export())return rejected("Card sharing is unavailable. Your monsters are safe.");
  return {};
}
void screen(bool awake){powerAwake=awake;hw_ui_set_display_awake(powerAwake&&visible);screen_state(powerAwake&&visible);if(!awake)sound(6,0);}
void flush(lv_display_t* display,const lv_area_t* area,unsigned char* bytes) {
  for(int y=area->y1;y<=area->y2;++y){const auto count=(area->x2-area->x1+1)*4;std::memcpy(pixels.data()+(y*368+area->x1)*4,bytes+(y-area->y1)*count,count);}
  if(lv_display_flush_is_last(display))paint(pixels.data());lv_display_flush_ready(display);
}
void readTouch(lv_indev_t*,lv_indev_data_t* data) {
  const bool active=powerAwake&&visible&&!birthdayCapture.active();
  const bool latched=pressLatched&&active;
  data->state=(pressed||latched)&&active?LV_INDEV_STATE_PRESSED:LV_INDEV_STATE_RELEASED;
  data->point={static_cast<lv_coord_t>(pointerX),static_cast<lv_coord_t>(pointerY)};
  data->continue_reading=latched&&!pressed;pressLatched=false;
}
void tick() {
  const double now=emscripten_get_now();
  lv_tick_inc(static_cast<unsigned>(std::min(100.0,std::max(0.0,now-lastFrame))));lastFrame=now;
  if(birthdayCapture.active()){lv_timer_handler();return;}
  if(storageOk&&!browser_can_write())failStorage("This tab no longer owns the save lock. Reload to resume safely.");
  if(recoveryNoticePending){hw_ui_notice("Saved game",recoveryMessage);recoveryNoticePending=false;}
  if(now-lastSecond>=1000&&storageOk) {
    lastSecond=now;const auto prior=playerPlatform.profile();Result clock{};
    if(beginCandidate(clock)){publishCandidate(clock,clockNeedsSave(prior,clock));hw_ui_result(clock);}
    if(!powerAwake&&storageOk){Result time{};if(beginCandidate(time)){auto away=hw::continue_away_trail(candidate,&familyArchive);away.events|=time.events;publishCandidate(away,false);hw_ui_result(away);}}
  }
  hw_ui_tick();lv_timer_handler();
}
} // namespace
extern "C" {
EMSCRIPTEN_KEEPALIVE void earthwild_pointer(int x,int y,int down) {
  if(birthdayCapture.active()||down<0){pressed=pressLatched=false;return;}
  pointerX=std::max(0,std::min(367,x));pointerY=std::max(0,std::min(447,y));
  if(down&&!pressed)pressLatched=true;pressed=down!=0;
}
EMSCRIPTEN_KEEPALIVE void earthwild_power(){if(!birthdayCapture.active())screen(!powerAwake);}
EMSCRIPTEN_KEEPALIVE void earthwild_visible(int yes) {
  if(!yes&&birthdayCapture.active())birthdayCapture.end();
  visible=yes!=0;pressed=pressLatched=false;hw_ui_set_display_awake(powerAwake&&visible);if(!visible)sound(6,0);
}
EMSCRIPTEN_KEEPALIVE void earthwild_test_steps(int n){if(!birthdayCapture.active()&&(n==300||n==1200))addStepsForTest(n);}
EMSCRIPTEN_KEEPALIVE void earthwild_talk(int intent) {
  if(birthdayCapture.active())return;
  hw_ui_voice_status(false);
  const auto index=hw_ui_selected_monster();
  if(!game.settings.setupComplete||game.battle.phase!=BattlePhase::None||index>=game.monsterCount||game.monsters[index].sleeping||game.monsters[index].hibernating||hw_ui_growth_active())return;
  static hw::PetConversation conversation;
  const auto& pet=game.monsters[index];const auto reply=conversation.ask(pet,intent,game.elapsedSecond);
  const auto beforeTalk=careMeters(game.monsters[index]);const auto talked=dispatch({ActionKind::TalkCare,index});if(talked)hw_ui_talk_progress(index,beforeTalk.talking,beforeTalk.affection);
  hw_ui_pet_reaction(static_cast<UiPetExpression>(reply.mood),index);
  if(game.settings.soundEnabled)sound(13+static_cast<int>(reply.mood),pet.species);

}
EMSCRIPTEN_KEEPALIVE void earthwild_listening(int yes){if(!birthdayCapture.active())hw_ui_voice_status(yes!=0);}
EMSCRIPTEN_KEEPALIVE int earthwild_birthday_export_begin() {
  if(!powerAwake||!visible)return 0;pressed=pressLatched=false;return birthdayCapture.begin();
}
EMSCRIPTEN_KEEPALIVE int earthwild_birthday_export_tile(int offset){return offset>=0&&powerAwake&&visible&&birthdayCapture.tile(static_cast<unsigned>(offset))?1:0;}
EMSCRIPTEN_KEEPALIVE void earthwild_birthday_export_end(){birthdayCapture.end();}
EMSCRIPTEN_KEEPALIVE const char* earthwild_status() {
  static char result[256];std::snprintf(result,sizeof(result),"{\"version\":\"0.1.146\",\"species\":%u,\"steps\":%llu,\"monsters\":%u,\"awake\":%s,\"saved\":%s,\"setup\":%s}",static_cast<unsigned>(kSpeciesCount),static_cast<unsigned long long>(game.totalSteps),game.monsterCount,powerAwake?"true":"false",storageOk?"true":"false",game.settings.setupComplete?"true":"false");return result;
}
}
#ifndef EARTHWILD_BROWSER_ADAPTER_TEST
int main() {
  started=lastFrame=lastSecond=emscripten_get_now();loadGame();
  started=lastFrame=lastSecond=emscripten_get_now();
  lv_init();auto* display=lv_display_create(368,448);lv_display_set_color_format(display,LV_COLOR_FORMAT_ARGB8888);
  lv_display_set_buffers(display,buffer.data(),nullptr,buffer.size(),LV_DISPLAY_RENDER_MODE_FULL);lv_display_set_flush_cb(display,flush);
  auto* input=lv_indev_create();lv_indev_set_type(input,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(input,readTouch);
  UiHooks hooks{};hooks.responsive_input=true;hooks.show_title=true;hooks.reset_game=[](){Result r{};if(!browser_can_write()){r.error=Error::Busy;std::snprintf(r.message,sizeof(r.message),"This tab cannot reset saved data safely.");return r;}
    storageOk=false;if(!reset_browser_game()){r.error=Error::Busy;std::snprintf(r.message,sizeof(r.message),"Reset interrupted. Reload to finish resetting.");}return r;};hooks.dispatch=dispatch;hooks.breed=breedPair;hooks.breed_options=[](unsigned char a,unsigned char b){return breedingSpellOptions(game,a,b,archiveAvailable?&familyArchive:nullptr);};hooks.add_test_steps=addStepsForTest;
  hooks.journal_read_receipt=read_journal_receipt;hooks.journal_mark_read=[](std::uint32_t receipt){if(mayMutate())write_journal_receipt(receipt);};
  hooks.family_root=familyRoot;hooks.family_node=familyNodeView;hooks.family_children=familyChildren;
    hooks.monster_knocked_out=[](EntityId id){PetRecord pet{};if(!archiveAvailable||familyArchive.getPet(game.gameUuid,game.archiveHead,id,pet)!=ArchiveStatus::Ok||pet.format!=kArchivePetFormat||pet.monsterBytes!=sizeof(Monster))return false;Monster m{};std::memcpy(&m,pet.monster,sizeof(m));return m.id==id&&!m.hp;};
    hooks.pair_compatibility=[](EntityId a,EntityId b)->unsigned{return affection(game,a,b,&familyArchive);};
    hooks.family_related=[](EntityId a,EntityId b,bool& kin){return archiveAvailable?familyArchive.related(game.gameUuid,game.archiveHead,a,b,kin):ArchiveStatus::IoError;};
  hooks.stable_cold_page=coldPage;hooks.archive_pet=archivePet;hooks.restore_pet=restorePet;
  hooks.wifi_setup_available=false;
  hooks.chapter_artwork_ready=[](){return false;};
  hooks.time_zone_count=hw::timeZoneCount;hooks.time_zone_name=hw::timeZoneName;
  hooks.player_settings=playerSettings;hooks.preview_player_settings=previewPlayer;hooks.save_player_settings=savePlayerSettings;
  hooks.opening_phase=[](){return hw::openingPhase(playerPlatform.profile());};hooks.opening_answer=[](unsigned phase){return hw::openingAnswer(playerPlatform.profile(),phase);};hooks.opening_next=openingNext;hooks.recipe_known=[](unsigned recipe){return hw::homeRecipeKnown(playerPlatform.profile(),recipe);};
    hooks.catalog_count=[](unsigned i)->unsigned{return i<hw::kCatalogItems?playerPlatform.profile().catalogItems[i]:0;};hooks.catalog_use=useCatalogItem;hooks.catalog_buy=buyCatalogItem;hooks.catalog_discard=discardCatalogItem;hooks.shop_sell=sellShopItem;hooks.boost_steps=[](unsigned i){return hw::catalogBoostSteps(playerPlatform.profile(),i);};hooks.boost_seen=[](unsigned i){return hw::catalogBoostSeen(playerPlatform.profile(),i);};hooks.ride_monster=[](){return playerPlatform.profile().rideMonsterId;};hooks.set_ride_monster=chooseRideMonster;
    hooks.bond_gift_count=[](unsigned tier){return hw::bondGiftCount(game,playerPlatform.profile(),tier);};hooks.buy_bond_gift=buyBreedingGift;hooks.rename_pet=renamePet;hooks.cook_home=cookHome;hooks.bond_time_available=[](){return hw::bondTimeAvailable(playerPlatform.profile(),game);};hooks.complete_bond_time=completeBondTime;hooks.chest_count=[](unsigned item)->unsigned{return item<12?playerPlatform.profile().chestItems[item]:0;};hooks.chest_transfer=chestTransfer;
    hooks.daily_steps=[](){return hw::dailySteps(playerPlatform.profile(),game);};
    hooks.learned_hints=[](){return playerPlatform.profile().learnedHints&(((1ull<<46)-1)|(1ull<<49));};hooks.claim_hint=claimHint;
    hooks.birthday_due=birthdayDue;hooks.birthday_card=birthdayCard;hooks.birthday_years=birthdayYears;hooks.acknowledge_birthday=acknowledgeBirthday;hooks.share_birthday_card=shareBirthday;
  hooks.set_clock=[](unsigned short h,unsigned short m){UiPlayerSettings settings{};if(h<24&&m<60&&playerSettings(settings)){settings.hour=h;settings.minute=m;settings.applyDateTime=true;savePlayerSettings(settings,false);}};
  hooks.cue=[](UiCue cue,unsigned char species){sound(static_cast<int>(cue),species);};hooks.display_sleep=[](){screen(false);};
  hooks.display_brightness=[](){return browserBrightness();};hooks.set_display_brightness=[](unsigned percent,bool persist){return setBrowserBrightness(percent,persist)?Result{}:hw::homeFailure(Error::Invalid,"Brightness could not be saved.");};
  hooks.network_status=[](){return "Internet is managed by your phone.";};hooks.build_version=[](){return "0.1.146";};hooks.link_quest_phase=[](){return unsigned(playerPlatform.profile().linkQuest);};hooks.link_lesson=[](){return unsigned(playerPlatform.profile().linkLesson);};hooks.link_story=linkStoryAction;hooks.link_owned=[](){return playerPlatform.profile().linkDevice;};hooks.update_status=[](){return "Current handheld game · 0.1.146";};
  hooks.check_updates=[](){hw_ui_notice("Updates","This browser loads the current published handheld build.");};
  hooks.link_view=[]()->const hw::LinkView*{return nullptr;};hooks.link_action=[](unsigned,unsigned){return false;};
  hooks.nearby_enabled=[](){return false;};hooks.nearby_enable=[](bool){hw_ui_notice("Nearby","Nearby pet greetings use Bluetooth on your handheld devices.");};
  setBrowserBrightness(browserBrightness(),false);hw_ui_init(&game,hooks);
  if(!storageOk){if(!browser_can_write())browser_storage_reason(recoveryMessage,sizeof(recoveryMessage));hw_ui_notice("Saved game",recoveryMessage);recoveryNoticePending=false;}
  emscripten_set_main_loop(tick,0,1);return 0;
}
#endif
