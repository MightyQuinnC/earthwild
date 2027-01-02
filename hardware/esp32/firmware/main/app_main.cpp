#ifdef HW_SD_GRAPHICS
#include "graphics_bootstrap.hpp"
#include "graphics_device.hpp"
#endif
#include "../runtime/encounter_contact.hpp"
#include "../runtime/breeding_gifts.hpp"
#include "link_story.hpp"
#include "overnight_sleep.hpp"
#include "link_runtime.hpp"
#include "link_ble.hpp"
#include <memory>
#include "../runtime/home_supplies.hpp"
#include "../runtime/item_catalog.hpp"
#include "../runtime/riding.hpp"
#include "../runtime/daily_bond.hpp"
#include "../runtime/opening_story.hpp"
#include "../runtime/discovery_hints.hpp"
#include "hw_board.h"
#include "hearthwild.hpp"
#include "chapter_two.hpp"
#include "hearthwild_ui.hpp"
#include "save_journal.hpp"
#include "nvs_store.hpp"
#include "nvs_archive.hpp"
#include "archive_transaction.hpp"
#include "confirmed_checkpoint.hpp"
#include "gui_storage_yield.hpp"
#include <cstdlib>
#include "autosave_policy.hpp"
#include "nvs_platform.hpp"
#include "player_settings.hpp"
#include "step_detector.hpp"
#include "screen_policy.hpp"
#include "lvgl.h"
#include "network.hpp"
#ifdef HW_USB_DIAGNOSTICS
#include "usb_diagnostics.hpp"
#endif
#include "device_memory.hpp"
#include "town_rebuilding.hpp"
#include "esp_flash.h"
#include "esp_image_format.h"
#ifdef HW_SD_GRAPHICS
#include "bsp/esp-bsp.h"
#include "esp_vfs_fat.h"
#endif
#include "audio.hpp"
#include "pet_conversation.hpp"
#include "hw_voice.h"
#include "hw_nearby.h"
#include "nearby_protocol.hpp"
#include "away_trail.hpp"
#include "power_mode.hpp"
#include "link_session.hpp"
#include "factory_reset.hpp"
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <new>
#include <mutex>
#include <type_traits>
#include "../runtime/step_inbox.hpp"
#include "esp_attr.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
// Filesystem and image metadata are sampled once at startup, outside the GUI.
// Opening About only reads this cache and live heap counters.
hw::DeviceMemory deviceMemory;
void sampleDeviceStorage(){
 std::uint32_t flash=0;if(esp_flash_get_size(nullptr,&flash)==ESP_OK)deviceMemory.flash=flash;
 if(const auto* part=esp_ota_get_running_partition()){
  deviceMemory.appCapacity=part->size;
  esp_partition_pos_t pos{part->address,part->size};esp_image_metadata_t image{};
  if(esp_image_get_metadata(&pos,&image)==ESP_OK)deviceMemory.appUsed=image.image_len;
 }
#ifdef HW_SD_GRAPHICS
 deviceMemory.sdGraphics=true;deviceMemory.cardMounted=hw::graphics::mounted();
 if(deviceMemory.cardMounted)deviceMemory.cardSpaceKnown=esp_vfs_fat_info(BSP_SD_MOUNT_POINT,&deviceMemory.cardTotal,&deviceMemory.cardFree)==ESP_OK;
#endif
}
const char* deviceMemoryRow(unsigned row){
 static char text[128];auto snapshot=deviceMemory;
 snapshot.psramFree=heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
 snapshot.psramTotal=heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
 snapshot.ramFree=heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
 snapshot.ramTotal=heap_caps_get_total_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT);
 hw::memoryRow(snapshot,row,text,sizeof(text));return text;
}
using namespace hearthwild;
static_assert(hearthwild_nearby::kSpeciesCount==hearthwild::kSpeciesCount,"Nearby catalog must match the game roster");
constexpr char TAG[]="hearthwild";
#ifdef CONFIG_HW_VOICE_ENGLISH
constexpr bool voiceRequired=true;
#else
constexpr bool voiceRequired=false;
#endif
// Pure task-owned game/save buffers do not need DMA/internal RAM. Keep that
// scarce heap for radio management frames, codecs and driver task stacks.
// NVS receives their bytes through its normal copying API; no ISR uses them.
EXT_RAM_BSS_ATTR State game{},snapshot{};
std::size_t originalPayloadSize=0;
EXT_RAM_BSS_ATTR State candidate{};
alignas(ArchiveBatch) EXT_RAM_BSS_ATTR unsigned char archiveScratchBytes[sizeof(ArchiveBatch)]{};
ArchiveBatch& archiveScratch=*reinterpret_cast<ArchiveBatch*>(&archiveScratchBytes);
std::mutex saveMutex;
static_assert(std::is_trivially_destructible<State>::value,"Boot in-place state construction requires a trivial destructor");
bool playerSettings(UiPlayerSettings&);
Result savePlayerSettings(const UiPlayerSettings&,bool);
hw::NvsStore storage;
hw::SaveJournal journal(storage,kSaveBankVersion);
hw::NvsStore releasedStorage;
hw::SaveJournal releasedJournal(releasedStorage,3);
const hw::SaveJournal* profileSourceJournal=&journal;
bool pendingBankMigration=false;
hw::NvsStore legacyStorage;
hw::SaveJournal legacyJournal(legacyStorage,1);
hw::NvsStore previousStorage;
hw::SaveJournal previousJournal(previousStorage,2);
hw::NvsArchiveBlobStore archiveBlobs;
FamilyArchive familyArchive(archiveBlobs);
hw::NvsPlatformStore platformStorage;
hw::NvsPlatformStore profileStorage,releasedProfileStorage;
hw::PlayerPlatform playerPlatform(profileStorage),releasedPlatform(releasedProfileStorage);
hw::LinkTradeStore linkTrades(platformStorage,archiveBlobs);
std::unique_ptr<hw::LinkRuntime> liveLink;
hw::BirthdayAlbum birthdayAlbum(platformStorage);
hw::PlatformProfile candidateProfile{},snapshotProfile{};
bool platformInitialized=false,platformAvailable=false,rootStorageAvailable=false;
std::int64_t rawFallbackSecond=0,rawFallbackStarted=0;
std::int64_t candidateRawSecond=0,snapshotRawSecond=0,elapsedStarted=0;
bool archiveAvailable=false;
static_assert(kSaveVersion==6 && kSaveBankVersion==4,"Review save-bank migration for a new format");
hw::StepDetector detector;
std::atomic<std::uint32_t> revision{0};
std::atomic<std::uint32_t> savedRevision{0};
std::atomic<bool> displayAwake{true};
std::atomic<bool> screenWakeRequested{false};
std::atomic<bool> powerOffRequested{false},nightRest{false};
std::int64_t nightInteractionUntil=0;
hw::StepInbox motionSteps;
hw::ShakeWake shakeWake;
std::atomic<bool> savesEnabled{false};
bool networkReady=false;
std::uint64_t elapsedBase=0;
std::uint32_t voiceSession=0;
bool voiceHeld=false,voiceUiClearPending=false,voiceHoldHandled=false,voiceErrorPending=false;
char voiceErrorMessage[120]{};
hw_voice_result_t pendingVoiceReply{};bool hasPendingVoiceReply=false;
std::int64_t voiceFinishDeadline=0;
unsigned char voiceMonster=kNoIndex;
bool nearbyReady=false,releaseTrialConfirmed=false,pauseBufferedLinkSteps=false;
std::atomic<bool> factoryResetRequested{false};
hw::LinkSession linkSession;
std::uint64_t linkGreetingDoneMs=0;
nvs_handle_t journalPreferences=0;
std::uint32_t journalReceipt=0;
#ifdef HW_USB_DIAGNOSTICS
std::atomic<unsigned> diagnosticNav{0},diagnosticNavSequence{0};
std::atomic<bool> diagnosticNavAccepted{false};
constexpr const char* diagnosticPages[]={"start","team","bag","settings","map","back"};
#endif
char wifiCaption[160]{},updateCaption[128]{};

bool validatePayloadVersion(const void* p,std::size_t size,std::uint16_t expected,std::size_t expectedSize) {
  if(!p||size!=expectedSize) return false;
  std::uint16_t version=0;
  std::memcpy(&version,static_cast<const std::uint8_t*>(p)+offsetof(State,version),sizeof(version));
  return version==expected&&validateStatePayload(p,size);
}
bool validatePayload(const void* p,std::size_t size) {
  if((size!=13848&&size!=13864&&size!=13888&&size!=sizeof(State))||!validateStatePayload(p,size))return false;
  if(!archiveAvailable) return true; // Read-only view when the partition is absent.
  if(!importStatePayload(p,size,candidate))return false;
  return hw::verifyFamilyHead(candidate,familyArchive,archiveScratch)==ArchiveStatus::Ok;
}
bool validatePreviousPayload(const void* p,std::size_t size) {return validatePayloadVersion(p,size,2,10568);}
bool validateLegacyPayload(const void* p,std::size_t size) {return validatePayloadVersion(p,size,1,9536);}
void changed() {++revision;}
bool awakeParty() {
  for(unsigned i=0;i<game.partyCount;++i) if(!game.monsters[game.party[i]].sleeping&&!game.monsters[game.party[i]].hibernating) return true;
  return false;
}
Result locked() {Result r{};r.error=Error::Busy;std::snprintf(r.message,sizeof(r.message),"Saved game needs recovery.");return r;}
std::uint64_t actualElapsed() {
  return elapsedBase+static_cast<std::uint64_t>(std::max<std::int64_t>(0,esp_timer_get_time()-elapsedStarted)/1000000);
}
std::int64_t rawClockSecond(hw::PlatformProfile& profile) {
  std::int64_t ms=0;bool valid=false;
  if(profile.source==hw::ClockSource::Rtc&&hw_board_rtc_read(&ms,&valid)==ESP_OK&&valid) {
    rawFallbackSecond=ms/1000;rawFallbackStarted=esp_timer_get_time();return ms/1000;
  }
  if(profile.source==hw::ClockSource::Rtc) {profile.source=hw::ClockSource::Session;profile.clockValid=0;}
  return rawFallbackSecond+std::max<std::int64_t>(0,esp_timer_get_time()-rawFallbackStarted)/1000000;
}
Result synchronizeClock(State& state,hw::PlatformProfile& profile,std::int64_t& raw) {
  const auto contact=hw::protectEncounterContact(state,hw_ui_encounter_contact_pending(state.event.id));
  const auto battleContact=hw::protectBattleContact(state,hw_ui_battle_contact_pending(state.battle.id));
  const auto synchronize=[&]()->Result {
  raw=rawClockSecond(profile);
  if(!state.settings.setupComplete) {
    const auto utc=raw+profile.rawToUtcSecond;
    if(utc<0)return locked();
    const auto local=utc+hw::utcOffsetMinutes(profile.timeZone,profile.automaticDst,utc)*60;
    if(local<0)return locked();
    const auto result=rebaseCalendar(state,local/60,actualElapsed());
    if(result)profile.processedUtcMinute=utc/60;
    return result;
  }
  return hw::advancePlatformClock(state,profile,raw,actualElapsed());
  };
  auto result=synchronize();if(result)result.events|=contact.events|battleContact.events;return result;
}
bool beginCandidate(Result& clock,bool encounterContact=false,bool battleContact=false) {
  if(liveLink&&(liveLink->active()||linkTrades.pending()))return false;
  candidate=game;candidateProfile=playerPlatform.profile();
  const auto contact=hw::protectEncounterContact(candidate,encounterContact);
  const auto battle=hw::protectBattleContact(candidate,battleContact);
  clock=synchronizeClock(candidate,candidateProfile,candidateRawSecond);
  if(clock){clock.events|=contact.events|battle.events;hw::syncDailySteps(candidateProfile,candidate);const auto progression=upgradeProgression(candidate);clock.events|=progression.events;}
  if(!clock) {savesEnabled=false;return false;}
  return true;
}
Result familyFailure(ArchiveStatus status) {
  ESP_LOGW(TAG,"Family transaction rejected: status=%u residents=%u party=%u pending=%u",static_cast<unsigned>(status),game.monsterCount,game.partyCount,static_cast<unsigned>(game.pendingRecruitId!=0));
  Result r{};r.error=status==ArchiveStatus::Full?Error::Capacity:Error::ArchiveUnavailable;
  std::snprintf(r.message,sizeof(r.message),status==ArchiveStatus::Full?
    "Family storage is full. Your companions and history are safe.":
    "Family storage is unavailable. No companions or supplies were changed.");
  return r;
}
// Commit an application's voice target only after the worker accepts it.
// A finishing or unconsumed reply still belongs to its original monster.
bool beginVoiceSession(unsigned char monster){
  if(voiceHeld||voiceFinishDeadline||hasPendingVoiceReply)return false;
  auto candidate=voiceSession+1;if(!candidate)candidate=1;
  if(!hw_voice_start(candidate))return false;
  voiceSession=candidate;voiceMonster=monster;voiceFinishDeadline=0;
  hasPendingVoiceReply=false;voiceHeld=true;return true;
}
bool voiceTargetNearby(const State& state,unsigned index){
 if(index>=state.monsterCount||!chapterResidentLocal(state,index))return false;
 if(atHome(state))return true;
 for(unsigned p=0;p<state.partyCount;++p)if(state.party[p]==index)return true;
 return false;
}
unsigned char resolveVoiceTarget(const State& state,unsigned selected){
 if(voiceTargetNearby(state,selected))return selected;
 // An old roster selection must not make holding A in Adventure a silent no-op.
 if(state.partyCount){const unsigned slot=featuredPartySlot(state);if(slot<state.partyCount&&voiceTargetNearby(state,state.party[slot]))return state.party[slot];}
 return selected<state.monsterCount?selected:0;
}
const char* voiceContextProblem(unsigned selected){
 if(powerOffRequested)return "Powering down. Talk again after waking the watch.";
 if(!displayAwake)return "Wake the screen before talking.";
 if(!savesEnabled)return "Saving is unavailable. Restart before talking.";
 if(!game.settings.setupComplete)return "Finish setup before talking to your companion.";
 if(nightRest)return "Your companions are resting for the night.";
 if(hw::network_update_active())return "Finish the update before talking.";
 if((liveLink&&liveLink->active())||linkTrades.pending())return "Finish your Link interaction before talking.";
 if(game.battle.phase!=BattlePhase::None||game.event.type!=EncounterType::None||game.pendingRecruitId)return "Finish this encounter or welcome first.";
 if(hw_ui_growth_active())return "Finish the growth screen before talking.";
 if(!voiceTargetNearby(game,selected))return "Bring an awake companion with you before talking.";
 if(game.monsters[selected].sleeping||game.monsters[selected].hibernating)return "Your companion is asleep. Talk after it wakes.";
 return nullptr;
}
void voiceIntentErrorCue(){
 // A deliberate >=2s Talk intent may signal rejection. Ordinary taps and keys
 // still never vibrate. A long pulse cannot be mistaken for the ready boundary.
 hw_board_vibrate(100);
 if(game.settings.soundEnabled)hw::audio_play(hw::Sound::Error);
}
void rejectVoiceIntent(const char* text){
 std::snprintf(voiceErrorMessage,sizeof voiceErrorMessage,"%s",text&&*text?text:"Voice is busy. Release A and try again.");
 voiceErrorPending=true;voiceIntentErrorCue();
}
void finishVoiceIntent(){
 if(voiceHeld){
  const bool releasedBeforeReady=hw_voice_status().preparing;
  hw_voice_finish();
  if(releasedBeforeReady)rejectVoiceIntent("Released before ready. Hold A until the cue, then speak.");
  voiceHeld=false;voiceFinishDeadline=esp_timer_get_time()+8000000;voiceUiClearPending=true;
  if(hw_board_gui_lock(20)){hw_ui_voice_status(false,nullptr);voiceUiClearPending=false;hw_board_gui_unlock();}
 }else if(!voiceHoldHandled)rejectVoiceIntent("Hold A until the ready cue, then speak before releasing.");
 voiceHoldHandled=false;
}
// Session boundary only; raw button and keyboard handlers never vibrate.
void voiceBoundaryHaptic(bool starting){if(!nightRest)hw_board_vibrate(starting?60:80);}
void applyEvents(const Result& r) {
  if(r.events&Changed) changed();
  if(nightRest)return;
  if(r.events&(Encounter|Found|Grew|Born|Recruited|TownLit|ChapterComplete|Victory|Defeat|Recovered))screenWakeRequested=true;
  if((r.events&Encounter)&&awakeParty()) {
    hw_board_vibrate(140);
    if(game.settings.soundEnabled)hw::audio_play(hw::Sound::Encounter);
  }
  if(r.events&Recovered)hw_board_vibrate(80);
}
void relockGuiAfterStorage(){if(!hw_board_gui_lock(0))std::abort();}
bool publishCandidate(Result& result,bool durable=false,bool clockRecovery=false,bool archiveStaged=false) {
  if(result&&hw::applyCatalogProgress(game,candidate,candidateProfile,result))durable=true;
  if(result&&hw::grantDiscoveryMilestones(candidate,candidateProfile)){result.events|=Changed;durable=true;}
  if(!result||(result.events&Changed)==0) return static_cast<bool>(result);
  bool appended=false;
  {
  hw::GuiStorageYield displayYield(hw_ui_begin_io,hw_board_gui_unlock,relockGuiAfterStorage,hw_ui_end_io);
  std::lock_guard<std::mutex> guard(saveMutex);
  if(!savesEnabled&&!(clockRecovery&&rootStorageAvailable&&platformAvailable&&playerPlatform.healthy())) {result=locked();return false;}
  durable=durable||hw::checkpointBoundary(game,candidate,result);
  const auto staged=archiveStaged?validateFamilyState(candidate,familyArchive):hw::stageFamilyDelta(game,candidate,familyArchive,archiveScratch,appended);
  appended=appended||archiveStaged;
  if(staged!=ArchiveStatus::Ok) {result=familyFailure(staged);return false;}
  if(appended||durable) {
    const bool prepared=playerPlatform.prepare(candidate,journal,candidateProfile,candidateRawSecond);
    if(clockRecovery&&prepared)savesEnabled=true;
    if(!prepared||!validateState(candidate)||!hw::saveConfirmedCheckpoint(journal,savesEnabled,&candidate,sizeof(candidate))||!playerPlatform.confirm(candidate,journal)) {
      // A failed readback may follow a completed write. Stop this old live
      // branch until boot selects the latest fully verified bundle.
      savesEnabled=false;result=locked();
      std::snprintf(result.message,sizeof(result.message),"Saving could not be confirmed. Restart to recover your preserved family.");
      return false;
    }
  }
  else playerPlatform.profile()=candidateProfile;
  } // Reacquire GUI before publishing the confirmed state or notifying the UI.
  const bool arrived=(game.world.x!=candidate.world.x||game.world.y!=candidate.world.y)&&(atHome(candidate)||currentTown(candidate)>=0);
  game=candidate;nightRest=hw::overnightRest(game);applyEvents(result);if(arrived)screenWakeRequested=true;
  if(appended||durable) {savedRevision=revision.load();}
  return true;
}
Result dispatch(Action action) {
  if(!releaseTrialConfirmed&&(action.kind==ActionKind::BattleTreat||action.kind==ActionKind::BattleMedicine||action.kind==ActionKind::BattleEther||action.kind==ActionKind::BattleRevival))return locked();
  if(!savesEnabled) return locked();
  const auto update=hw::network_status().update;
  if(update==hw::UpdateStage::Downloading||update==hw::UpdateStage::Ready) return locked();
  if(action.kind==ActionKind::SetSleepSchedule&&!game.settings.setupComplete)return locked();
  Result clock{};if(!beginCandidate(clock,action.kind==ActionKind::EngageEvent&&!action.a,action.kind==ActionKind::ChooseCommands))return locked();
  chapterSyncLegacy(candidate,candidateProfile.avatar,candidateProfile.linkDevice,archiveAvailable?&familyArchive:nullptr);
  const auto priorEvent=candidate.event;
  auto r=act(candidate,action,&familyArchive);
  if(r)r.events|=clock.events;
  else {publishCandidate(clock);return r;}
  if(r)chapterSyncLegacy(candidate,candidateProfile.avatar,candidateProfile.linkDevice,archiveAvailable?&familyArchive:nullptr);
  if(action.kind==ActionKind::InteractEvent){const int recipe=hw::claimTrailRecipe(candidateProfile,priorEvent);if(recipe>=0)std::snprintf(r.message,sizeof(r.message),"You found a recipe: Cookbook page %02u - %s. Cook it at home.",recipe+1,hw::homeRecipes[recipe].name);}
  publishCandidate(r,hw::checkpointAction(action.kind));
  hw::audio_enable(game.settings.soundEnabled);
  return r;
}
Result buyBreedingGift(unsigned tier,unsigned quantity){
 Result clock{};if(!beginCandidate(clock))return locked();
 auto r=hw::buyBondGift(candidate,candidateProfile,tier,quantity);if(!r)return r;
 r.events|=clock.events;publishCandidate(r,true);return r;
}
Result breedPair(unsigned char a,unsigned char b,const Inheritance& choices) {
  if(!savesEnabled) return locked();
  const auto update=hw::network_status().update;
  if(update==hw::UpdateStage::Downloading||update==hw::UpdateStage::Ready) return locked();
  Result clock{};if(!beginCandidate(clock))return locked();
  auto r=hw::breedWithGift(candidate,candidateProfile,a,b,choices,&familyArchive);
  if(r)r.events|=clock.events;else {publishCandidate(clock);return r;}
  publishCandidate(r,true);return r;
}
Result linkStoryAction(unsigned action){
 if(!releaseTrialConfirmed)return locked();
 Result clock{};if(!beginCandidate(clock)){Result r{};r.error=Error::Busy;std::snprintf(r.message,sizeof(r.message),"Saving is not ready.");return r;}
 auto r=hw::linkStory(candidate,candidateProfile,static_cast<hw::LinkStoryAction>(action));if(!r)return r;chapterSyncLegacy(candidate,candidateProfile.avatar,candidateProfile.linkDevice,archiveAvailable?&familyArchive:nullptr);r.events|=clock.events;publishCandidate(r,true);return r;
}
void setScreen(bool awake) {
  hw_voice_cancel();voiceHeld=false;voiceFinishDeadline=0;hasPendingVoiceReply=false;
  hw_ui_voice_status(false,nullptr);voiceUiClearPending=false;
  hw_ui_set_display_awake(awake);
  if(!awake) hw::audio_stop();
  if(hw_board_set_screen_awake(awake)==ESP_OK){displayAwake=awake;ESP_LOGI(TAG,"Display %s; step tracking stays active",awake?"awake":"asleep");}
  hw::network_set_idle(!awake);
  if(awake&&lv_display_get_default())lv_display_trigger_activity(lv_display_get_default());
  // Screen sleep does not trigger a special save; gameplay owns checkpoints.
}
bool wakeForVoiceIntent(){
 if(displayAwake)return true;
 if(!hw_board_gui_lock(200)){rejectVoiceIntent("The screen could not wake yet. Release A and try again.");return false;}
 setScreen(true);const bool awake=displayAwake;hw_board_gui_unlock();
 if(!awake){rejectVoiceIntent("The screen could not wake. Release A and try again.");return false;}
 return true;
}
bool addAccepted(unsigned count) {
  if(!count||nightRest||hw::network_update_active()) return true;
  if(!savesEnabled||!game.settings.setupComplete) return false;
  if(hw_ui_growth_active()) game.interactUntilSecond=game.elapsedSecond+2;
  Result clock{};if(!beginCandidate(clock))return false;
  auto r=hw::catalogAddSteps(candidate,candidateProfile,count,&familyArchive,pauseBufferedLinkSteps||linkSession.active()||hw::openingPending(candidateProfile));if(r)r.events|=clock.events;
  if(hw::network_update_active())return true; // Do not publish a candidate overtaken by an update.
  const bool accepted=publishCandidate(r);if(accepted)pauseBufferedLinkSteps=false;hw_ui_result(r);return accepted;
}
// Sensor sampling never waits for the GUI, flash transactions or artwork.
// Only this worker owns the detector; the main loop credits its atomic inbox.
void sampleMotion(){
 if(powerOffRequested||nightRest){detector.reset();shakeWake.reset();return;}
 // Drain every buffered sample with its acquisition time, even if the CPU slept.
 static hw_accel_sample_t samples[64];
 static std::uint64_t updateBoundary=0;
 const auto boundary=hw::network_update_motion_cutoff();
 if(boundary!=updateBoundary){detector.reset();shakeWake.reset();updateBoundary=boundary;}
 for(unsigned batch=0;batch<4;++batch){const unsigned count=hw_board_read_motion_batch(samples,64);if(!count)break;
  for(unsigned i=0;i<count;++i){const auto& sample=samples[i];
   if(hw::network_update_active()||sample.monotonic_us<=hw::network_update_motion_cutoff()){detector.reset();shakeWake.reset();continue;}
   if(sample.discontinuity){detector.reset();shakeWake.reset();}
   if(displayAwake)shakeWake.reset();
   else if(shakeWake.sample(sample.ax_mps2/9.80665f,sample.ay_mps2/9.80665f,sample.az_mps2/9.80665f,sample.monotonic_us/1000))screenWakeRequested=true;
   if(detector.sample(sample.ax_mps2/9.80665f,sample.ay_mps2/9.80665f,sample.az_mps2/9.80665f,sample.monotonic_us/1000))motionSteps.credit();
  }if(count<64)break;
 }
}
void motionTask(void*){
 for(;;){sampleMotion();vTaskDelay(pdMS_TO_TICKS(!displayAwake&&hw_board_motion_buffered()?200:20));}
}

void drainMotion(){const auto ticket=motionSteps.snapshot();if(ticket.count()&&addAccepted(ticket.count()))motionSteps.accept(ticket);}
bool flushSave() {
  if(!savesEnabled) return false;
  std::uint32_t candidateRevision=0;
  if(!hw_board_gui_lock(500)) return false;
  const auto priorMinute=game.wallMinute;Result clock{};
  if(!beginCandidate(clock)) {hw_board_gui_unlock();return false;}
  game=candidate;playerPlatform.profile()=candidateProfile;nightRest=hw::overnightRest(game);
  if(game.wallMinute!=priorMinute||(clock.events&~Changed)) {applyEvents(clock);hw_ui_result(clock);}
  snapshot=game;snapshotProfile=playerPlatform.profile();snapshotRawSecond=candidateRawSecond;
  candidateRevision=revision.load();hw_board_gui_unlock();
  bool saved=false;
  {
    std::lock_guard<std::mutex> guard(saveMutex);
    if(!savesEnabled||revision.load()!=candidateRevision) return false;
    saved=playerPlatform.prepare(snapshot,journal,snapshotProfile,snapshotRawSecond)&&validateState(snapshot)&&hw::saveConfirmedCheckpoint(journal,savesEnabled,&snapshot,sizeof(snapshot))&&playerPlatform.confirm(snapshot,journal,false);
    if(!saved) savesEnabled=false;
    if(saved) savedRevision=candidateRevision;
  }
  if(!saved) {
    ESP_LOGE(TAG,"Checkpoint could not be confirmed; preserving both roots for restart recovery");return false;
  }
  return true;
}
bool initializePlatform() {
  rootStorageAvailable=savesEnabled.load();
  platformAvailable=platformStorage.open(!rootStorageAvailable)&&profileStorage.open(!rootStorageAvailable,"platform_v4");
  if(!rootStorageAvailable||!platformAvailable) {savesEnabled=false;return false;}
  hw::PlatformProfile legacy{};
  legacy.checkpointRawSecond=game.savedWallSecond?game.savedWallSecond:game.wallMinute*60;
  legacy.checkpointUtcSecond=legacy.checkpointRawSecond;
  legacy.processedUtcMinute=game.wallMinute;
  legacy.checkpointLocalMinute=game.wallMinute;
  legacy.checkpointElapsedSecond=game.elapsedSecond;
  std::int64_t rtcMs=0;bool rtcValid=false;
  hw_board_rtc_read(&rtcMs,&rtcValid);
  legacy.source=rtcValid?hw::ClockSource::Rtc:hw::ClockSource::Session;
  legacy.clockValid=rtcValid;
  auto status=hw::PlatformLoad::Recovery;
  if(pendingBankMigration){
    if(!releasedProfileStorage.open(true))return false;
    const auto oldStatus=releasedPlatform.load(game,*profileSourceJournal,legacy,originalPayloadSize?&snapshot:nullptr,originalPayloadSize);
    if(oldStatus!=hw::PlatformLoad::Recovery&&playerPlatform.adoptMigrationProfile(game,releasedPlatform))status=oldStatus;
  }else status=playerPlatform.load(game,journal,legacy,originalPayloadSize?&snapshot:nullptr,originalPayloadSize);
  auto& profile=playerPlatform.profile();
  rawFallbackSecond=profile.checkpointRawSecond;rawFallbackStarted=esp_timer_get_time();
  elapsedBase=game.elapsedSecond;elapsedStarted=esp_timer_get_time();
  if(status==hw::PlatformLoad::Recovery) {platformInitialized=true;savesEnabled=false;return false;}
  // The battery-backed RTC is a raw, unshifted counter. Zone/DST changes never
  // enter this elapsed-time calculation. A failed/backward RTC resumes from a
  // monotonic session without inventing an away interval.
  if(profile.source==hw::ClockSource::Rtc&&rtcValid&&rtcMs/1000>=profile.checkpointRawSecond) {
    rawFallbackSecond=rtcMs/1000;
    if(game.settings.setupComplete)elapsedBase+=static_cast<std::uint64_t>(rtcMs/1000-profile.checkpointRawSecond);
  } else {
    profile.source=hw::ClockSource::Session;profile.clockValid=0;
  }
  platformInitialized=true;
  Result clock{};
  if(!beginCandidate(clock))return false;
  chapterSyncLegacy(candidate,candidateProfile.avatar,candidateProfile.linkDevice,archiveAvailable?&familyArchive:nullptr);
  clock.events|=Changed;
  if(!publishCandidate(clock,true))return false;
  if(!storage.writeFormatReady(kSaveBankVersion)){savesEnabled=false;return false;}pendingBankMigration=false;profileSourceJournal=&journal;originalPayloadSize=0;
  return true;
}
hw::PlatformProfile settingsClock(std::int64_t& raw) {
  auto profile=playerPlatform.profile();raw=rawClockSecond(profile);
  // Network time is a preview/explicit-commit source. It never silently jumps
  // a running game clock or awards care before Finish.
  const auto networkUtc=std::time(nullptr);
  if(!profile.clockValid&&networkReady&&hw::network_status().connected&&networkUtc>=1700000000&&networkUtc<4102444800ll) {
    profile.rawToUtcSecond=networkUtc-raw;profile.clockValid=1;
  }
  return profile;
}
bool playerSettings(UiPlayerSettings& out) {
  if(!platformInitialized||!platformAvailable||!playerPlatform.healthy())return false;
  std::int64_t raw=0;const auto profile=settingsClock(raw);
  const bool filled=hw::fillPlayerSettings(game,profile,raw,out);
  if(playerPlatform.recovering())out.applyDateTime=true;
  return filled;
}
bool previewPlayerSettings(UiPlayerSettings& draft) {
  if(!platformInitialized||!platformAvailable||!playerPlatform.healthy())return false;
  std::int64_t raw=0;const auto profile=settingsClock(raw);
  return hw::previewPlayerSettings(profile,raw,draft);
}
Result savePlayerSettings(const UiPlayerSettings& input,bool finishSetup) {
  if(!rootStorageAvailable||!platformAvailable||!playerPlatform.healthy())return locked();
  esp_ota_img_states_t trial{};
  if(esp_ota_get_state_partition(esp_ota_get_running_partition(),&trial)==ESP_OK&&trial==ESP_OTA_IMG_PENDING_VERIFY) {
    auto result=locked();std::snprintf(result.message,sizeof(result.message),"Startup check is running. Try Finish again in 30 seconds.");return result;
  }
  const auto update=hw::network_status().update;
  if(update==hw::UpdateStage::Downloading||update==hw::UpdateStage::Ready)return locked();
  Result clock{};
  if(playerPlatform.recovering()) {
    if(!input.applyDateTime) {auto r=locked();std::snprintf(r.message,sizeof(r.message),"Confirm the current local date and time to recover the clock.");return r;}
    candidate=game;candidateProfile=playerPlatform.profile();candidateRawSecond=rawClockSecond(candidateProfile);
  } else if(!beginCandidate(clock))return locked();
  // A trusted network preview can initialize an unset clock without changing
  // the RTC until after every input has been checked on the private candidate.
  if(!candidateProfile.clockValid&&!input.applyDateTime)candidateProfile=settingsClock(candidateRawSecond);
  auto result=hw::applyPlayerSettings(candidate,candidateProfile,input,finishSetup,candidateRawSecond,actualElapsed());
  if(!result)return result;
  chapterSyncLegacy(candidate,candidateProfile.avatar,candidateProfile.linkDevice,archiveAvailable?&familyArchive:nullptr);
  result.events|=clock.events;
  const auto targetUtc=candidateRawSecond+candidateProfile.rawToUtcSecond;
  std::int64_t rtcMs=0;bool rtcValid=false;
  hw_board_rtc_read(&rtcMs,&rtcValid);
  if(!rtcValid||playerPlatform.recovering()) {
    // Serialize the durable hardware intent with paired autosaves. Latch the
    // live branch before touching RTC: an older captured flush must not commit
    // or try to confirm against the new pending nonce.
    std::lock_guard<std::mutex> guard(saveMutex);savesEnabled=false;
    const auto nonce=(std::uint64_t(esp_random())<<32)|esp_random();
    // An interrupted first RTC initialization can leave a valid raw RTC and an
    // uncommitted pending marker. An explicit manual retry replaces that nonce
    // before committing its newly paired root; it does not reuse stale care.
    if(!playerPlatform.beginRtcInitialization(game.gameUuid,nonce?nonce:1)||(!rtcValid&&(hw_board_rtc_set(targetUtc*1000)!=ESP_OK||hw_board_rtc_read(&rtcMs,&rtcValid)!=ESP_OK||!rtcValid))) {
      savesEnabled=false;auto r=locked();std::snprintf(r.message,sizeof(r.message),"The clock could not be confirmed. Your game is preserved; retry Setup.");return r;
    }
    candidateProfile.clockNonce=nonce?nonce:1;
  }
  candidateRawSecond=rtcMs/1000;candidateProfile.source=hw::ClockSource::Rtc;candidateProfile.clockValid=1;
  candidateProfile.rawToUtcSecond=targetUtc-candidateRawSecond;
  candidateProfile.processedUtcMinute=targetUtc/60;
  rawFallbackSecond=candidateRawSecond;rawFallbackStarted=esp_timer_get_time();
  if(!publishCandidate(result,true,true))return result;
  hw::audio_enable(game.settings.soundEnabled);return result;
}
Result openingNext(unsigned phase,const char* name){Result clock{};if(!beginCandidate(clock))return hw::homeFailure(Error::Busy,"Saving is not ready yet.");
 auto r=hw::advanceOpening(candidate,candidateProfile,phase,name);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;
}
bool birthdayCalendar(hw::CalendarTime& local) {
  auto p=playerPlatform.profile();const auto raw=rawClockSecond(p);return hw::localCalendar(raw+p.rawToUtcSecond,p.timeZone,p.automaticDst,local);
}
bool birthdayDue() {
  if(!(savesEnabled&&game.settings.setupComplete&&playerPlatform.profile().clockValid))return false;
  if(birthdayAlbum.pending(game.gameUuid))return true;
  hw::CalendarTime local{};return birthdayCalendar(local)&&hw::birthdayDue(playerPlatform.profile(),local);
}
bool birthdayCard(unsigned year,hw::BirthdayMemory& out) {
  if(!(savesEnabled&&game.settings.setupComplete&&playerPlatform.profile().clockValid))return false;
  if(year)return birthdayAlbum.load(game.gameUuid,year,out);
  year=birthdayAlbum.pending(game.gameUuid);
  if(year)return birthdayAlbum.load(game.gameUuid,year,out);
  hw::CalendarTime local{};
  if(!birthdayCalendar(local)||!hw::birthdayDue(playerPlatform.profile(),local))return false;
  if(!birthdayAlbum.load(game.gameUuid,local.year,out)&&!hw::captureBirthday(game,familyArchive,playerPlatform.profile(),local.year,out))return false;
  return birthdayAlbum.show(out);
}
unsigned birthdayYears(std::uint16_t* years,unsigned capacity) {return birthdayAlbum.years(game.gameUuid,years,capacity);}
Result renamePet(EntityId id,const char* name){Result clock{};if(!beginCandidate(clock))return hw::homeFailure(Error::Busy,"Saving is not ready yet.");auto result=renameMonster(candidate,id,name);if(!result)return result;result.events|=clock.events;publishCandidate(result,true);return result;}
Result completeBondTime(const EntityId* ids,unsigned count){Result clock{};if(!beginCandidate(clock))return hw::homeFailure(Error::Busy,"Saving is not ready yet.");auto result=hw::completeBondTime(candidate,candidateProfile,ids,count,&familyArchive);if(!result)return result;result.events|=clock.events;publishCandidate(result,true);return result;}
Result cookHome(unsigned recipe){Result clock{};if(!beginCandidate(clock))return hw::homeFailure(Error::Busy,"Saving is not ready yet.");auto result=hw::cookHome(candidate,candidateProfile,recipe);if(!result)return result;result.events|=clock.events;publishCandidate(result,true);return result;}
Result chestTransfer(unsigned item,unsigned quantity,bool deposit){Result clock{};if(!beginCandidate(clock))return hw::homeFailure(Error::Busy,"Saving is not ready yet.");auto result=hw::transferHome(candidate,candidateProfile,item,quantity,deposit);if(!result)return result;result.events|=clock.events;publishCandidate(result,true);return result;}
Result chooseRideMonster(EntityId id){if(linkSession.active()||!releaseTrialConfirmed||!savesEnabled)return hw::rideError(Error::Busy,"Finish this activity before changing your ride.");const auto update=hw::network_status().update;if(update==hw::UpdateStage::Downloading||update==hw::UpdateStage::Ready)return locked();Result clock{};if(!beginCandidate(clock))return locked();auto r=hw::setRideMonster(candidate,candidateProfile,id);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;}
Result useCatalogItem(unsigned item,unsigned target){if(linkSession.active())return hw::catalogError(Error::Busy,"Finish Link before using items.");Result clock{};if(!beginCandidate(clock))return hw::catalogError(Error::Busy,"Saving is not ready.");auto r=hw::catalogUse(candidate,candidateProfile,item,target);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;}
Result buyCatalogItem(unsigned item,unsigned quantity){Result clock{};if(!beginCandidate(clock))return hw::catalogError(Error::Busy,"Saving is not ready.");auto r=hw::catalogBuy(candidate,candidateProfile,item,quantity);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;}
Result sellShopItem(unsigned item,unsigned quantity){Result clock{};if(!beginCandidate(clock))return hw::catalogError(Error::Busy,"Saving is not ready.");auto r=hw::shopSell(candidate,candidateProfile,item,quantity);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;}
Result discardCatalogItem(unsigned item,unsigned quantity){Result clock{};if(!beginCandidate(clock))return hw::catalogError(Error::Busy,"Saving is not ready.");auto r=hw::catalogDiscard(candidateProfile,item,quantity);if(!r)return r;r.events|=clock.events;publishCandidate(r,true);return r;}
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
  if(!year||!birthdayAlbum.load(game.gameUuid,year,card))return locked();
  Result clock{};if(!beginCandidate(clock))return locked();
  hw::markBirthdayYear(candidateProfile,year);
  clock.events|=Changed;
  if(!publishCandidate(clock,true)||!birthdayAlbum.dismiss(game.gameUuid))return locked();
  return clock;
}

void setClock(unsigned short hour,unsigned short minute) {
  UiPlayerSettings settings{};
  if(!playerSettings(settings)||hour>23||minute>59)return;
  settings.hour=hour;settings.minute=minute;settings.applyDateTime=true;
  const auto result=savePlayerSettings(settings,false);
  if(!result)hw_ui_notice("Clock",result.message);
}
void cue(UiCue value,unsigned char species) {
  if(value==UiCue::Discovery||value==UiCue::KitchenDone)hw_board_vibrate(70);
  if(value==UiCue::Growth)hw_board_vibrate(180);
  if(static_cast<unsigned>(value)>=13&&static_cast<unsigned>(value)<=17){
    static unsigned variant=0;const auto index=hw_ui_selected_monster();
    hw::audio_banter(species,index<game.monsterCount?game.monsters[index].stage:2,static_cast<hw::PetMood>(static_cast<unsigned>(value)-13),variant++%4);
  }else hw::audio_play(static_cast<hw::Sound>(value),species);
}
bool connectWifi(const char* ssid,const char* password) {
  return networkReady&&hw::network_connect(ssid,password);
}
const char* wifiStatus() {
  const auto net=hw::network_status();
  std::snprintf(wifiCaption,sizeof(wifiCaption),"%s%s%s",net.connected?"Wi-Fi: ":net.configured?(net.radioActive?"Wi-Fi session: ":"Saved / radio off: "):"Wi-Fi not set",net.configured?net.ssid:"",networkReady?"":" (unavailable)");
  if(net.wifiDetail[0])std::snprintf(wifiCaption,sizeof(wifiCaption),"%s",net.wifiDetail);
  return wifiCaption;
}
const char* updateStatus() {
  auto net=hw::network_status();
  if(net.update==hw::UpdateStage::Downloading) std::snprintf(updateCaption,sizeof(updateCaption),"%s %u%%",net.detail,net.percent);
  else std::snprintf(updateCaption,sizeof(updateCaption),"%s%s%s",net.detail,net.version[0]?"\n":"",net.version);
  return updateCaption;
}
void installUpdate() {
  if(!releaseTrialConfirmed||!savesEnabled||(liveLink&&liveLink->active())||linkTrades.pending()||game.battle.phase!=BattlePhase::None||!hw::network_install_update()) hw::audio_play(hw::Sound::Error);
}
bool applySavedTrade(){
 if(!savesEnabled||!linkTrades.healthy())return false;
 const auto escrow=linkTrades.value();if(escrow.phase==hw::TradePhase::Applied)return true;
 hw::LinkPassport incoming;if(!linkTrades.incoming(incoming))return false;
 candidate=game;candidateProfile=playerPlatform.profile();candidateRawSecond=candidateProfile.checkpointRawSecond;
 if(!(escrow.breeding?hw::applyLinkBreeding(candidate,familyArchive,archiveScratch,escrow,incoming,&candidateProfile):hw::applyLinkTrade(candidate,familyArchive,archiveScratch,escrow,incoming)))return false;
 Result result{};result.events=Changed;
 if(!publishCandidate(result,true,false,true))return false;
 return linkTrades.applied();
}
bool abortSavedTrade(){
 if(!savesEnabled||linkTrades.value().phase!=hw::TradePhase::Prepared)return false;
 const auto e=linkTrades.value();TradeReceipt receipt{};const auto prior=familyArchive.tradeReceipt(game.gameUuid,game.archiveHead,e.tx,receipt);
 if(prior==ArchiveStatus::Ok)return !receipt.incoming&&linkTrades.abort();
 if(prior!=ArchiveStatus::Missing)return false;
 candidate=game;candidateProfile=playerPlatform.profile();candidateRawSecond=candidateProfile.checkpointRawSecond;archiveScratch.count=1;archiveScratch.records[0]=ArchiveRecord{};archiveScratch.records[0].kind=ArchiveRecordKind::Trade;archiveScratch.records[0].trade={e.tx,e.outgoing,0};ArchiveRef next{};
 if(familyArchive.appendBatch(game.gameUuid,game.archiveHead,archiveScratch,next)!=ArchiveStatus::Ok)return false;
 candidate.archiveHead=next;sealState(candidate);Result r{};r.events=Changed;return publishCandidate(r,true,false,true)&&linkTrades.abort();
}
void initializeLink(){
 if(!linkTrades.load(game.gameUuid)){savesEnabled=false;ESP_LOGE(TAG,"Link trade log needs recovery; game saves retained");return;}
 hw::LinkIo io;
 io.start=[](bool host,unsigned code){pauseBufferedLinkSteps=true;if(!nearbyReady)nearbyReady=hw_nearby_init();if(!nearbyReady)return false;const auto& m=game.monsters[game.partyCount?game.party[featuredPartySlot(game)]:0];hw_nearby_set_pet(m.species,m.stage);return hw_link::start(host,code);};
 io.maxAncestors=[](){return std::min(8192u,unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)/512));};
 io.stop=[](){hw_link::stop();};io.send=hw_link::send;io.receive=hw_link::receive;io.drained=hw_link::idle;
 io.connection=[](){auto status=hw_link::status();return status.phase==hw_link::Phase::Connected?1u:status.phase==hw_link::Phase::Failed||status.phase==hw_link::Phase::Disconnected?2u:0u;};
 io.pending=[](){return linkTrades.pending();};io.escrow=[](){return linkTrades.value();};
 io.prepare=[](GameUuid peer,GameUuid tx,EntityId id,bool host,const std::vector<std::uint8_t>& bytes){return savesEnabled&&linkTrades.prepare(game.gameUuid,peer,tx,id,host,bytes);};
 io.prepareChapterBreed=[](GameUuid peer,GameUuid tx,EntityId id,bool host,const std::vector<std::uint8_t>& bytes,SpellMask inherited,unsigned giftTier,unsigned peerGiftTier,unsigned hostBranch,unsigned guestBranch){unsigned index=0;while(index<game.monsterCount&&game.monsters[index].id!=id)++index;if(!savesEnabled||!hw::linkBreedEligible(game,index)||((host?hostBranch:guestBranch)!=game.chapter.branch)||(giftTier&&!hw::bondGiftCount(game,playerPlatform.profile(),giftTier)))return false;hw::LinkPassport local,remote;if(!hw::exportPassport(game,familyArchive,index,local)||!hw::decodePassport(bytes,remote)||hw::linkBreedPairReason(host?local:remote,host?remote:local,hostBranch,guestBranch))return false;return linkTrades.prepareBreeding(game.gameUuid,peer,tx,id,host,bytes,inherited,giftTier,peerGiftTier,hostBranch,guestBranch);};
 io.commit=[](){return linkTrades.decision();};io.apply=applySavedTrade;io.abort=abortSavedTrade;
 io.receipt=[](GameUuid tx){TradeReceipt receipt{};auto status=familyArchive.tradeReceipt(game.gameUuid,game.archiveHead,tx,receipt);return status==ArchiveStatus::Ok?unsigned(receipt.incoming?hw::TradePhase::Applied:hw::TradePhase::Aborted):0u;};
 liveLink=std::make_unique<hw::LinkRuntime>(game,playerPlatform.profile(),familyArchive,std::move(io));
}
bool linkAction(unsigned action,unsigned value){
 if(!liveLink||!savesEnabled||!linkTrades.healthy()||!releaseTrialConfirmed)return false;
 if(action==unsigned(hw::LinkOp::Host)||action==unsigned(hw::LinkOp::Join)){
  if(!linkTrades.pending()){Result r{};if(!beginCandidate(r)||!publishCandidate(r,true))return false;}
  if(action==unsigned(hw::LinkOp::Host))value=esp_random()%1000;
 }
 return liveLink->action(static_cast<hw::LinkOp>(action),value,esp_timer_get_time()/1000,(std::uint64_t(esp_random())<<32)|esp_random());
}
hw::PetConversation petConversation;
void nearbyEnable(bool yes) {
  if(yes&&!nearbyReady)nearbyReady=hw_nearby_init();
  if(!nearbyReady) {if(yes)hw::audio_play(hw::Sound::Error);return;}
  if(yes){const auto& lead=game.monsters[game.party[0]];hw_nearby_set_pet(lead.species,lead.stage);}
  hw_nearby_set_enabled(yes);
  if(yes)linkSession.begin(esp_timer_get_time()/1000);else linkSession.complete();
  linkGreetingDoneMs=0;
}
std::uint32_t journalReadReceipt() { return journalReceipt; }
bool saveJournalReceipt(std::uint32_t receipt) {
  if(!savesEnabled||!journalPreferences) return false;
  esp_err_t error=ESP_OK;
  {hw::GuiStorageYield displayYield(hw_ui_begin_io,hw_board_gui_unlock,relockGuiAfterStorage,hw_ui_end_io);
   error=nvs_set_u32(journalPreferences,"read_hash",receipt);
   if(error==ESP_OK) error=nvs_commit(journalPreferences);
  }
  if(error!=ESP_OK) {
    ESP_LOGW(TAG,"Journal read marker was not saved: %s",esp_err_to_name(error));
    return false;
  }
  journalReceipt=receipt;
  return true;
}
void journalMarkRead(std::uint32_t receipt) {
  // Content hashes are opaque, not ordered counters. Avoid another flash write
  // when the same journal is opened repeatedly.
  if(receipt!=journalReceipt) saveJournalReceipt(receipt);
}
EntityId familyRoot(unsigned char index) {return index<game.monsterCount?game.monsters[index].id:0;}
ArchiveStatus familyNodeView(EntityId id,FamilyNode& out) {return familyNode(game,id,out,archiveAvailable?&familyArchive:nullptr);}
ArchiveStatus familyChildren(EntityId parent,EntityId after,FamilyNode* rows,unsigned char capacity,unsigned char& count,bool& more) {
  count=0;more=false;
  if(!archiveAvailable) return ArchiveStatus::Unsupported;
  const auto status=familyArchive.listChildren(game.gameUuid,game.archiveHead,parent,after,rows,capacity,count,more);
  if(status!=ArchiveStatus::Ok) return status;
  for(unsigned i=0;i<count;++i) {FamilyNode current{};if(familyNode(game,rows[i].id,current,&familyArchive)==ArchiveStatus::Ok)rows[i]=current;}
  return ArchiveStatus::Ok;
}
ArchiveStatus coldPage(EntityId after,FamilyNode* rows,unsigned char capacity,unsigned char& count,bool& more) {
  if(!archiveAvailable) {count=0;more=false;return ArchiveStatus::Unsupported;}
  return hw::listColdFamily(game,familyArchive,after,rows,capacity,count,more);
}
bool familyMayMutate() {
  const auto update=hw::network_status().update;
  return savesEnabled&&update!=hw::UpdateStage::Downloading&&update!=hw::UpdateStage::Ready;
}
Result archivePet(unsigned char index) {
  if(!familyMayMutate()) return locked();
  Result clock{};if(!beginCandidate(clock))return locked();
  auto result=act(candidate,{ActionKind::SetHibernation,index,1},&familyArchive);
  if(result) result=coldArchive(candidate,index);
  if(result)result.events|=clock.events;
  publishCandidate(result,true);return result;
}
Result restorePet(EntityId id) {
  if(!familyMayMutate()) return locked();
  PetRecord pet{};const auto status=familyArchive.getPet(game.gameUuid,game.archiveHead,id,pet);
  if(status!=ArchiveStatus::Ok) return familyFailure(status);
  Result clock{};if(!beginCandidate(clock))return locked();
  auto result=restoreCold(candidate,pet);
  if(result) {
    unsigned index=0;while(index<candidate.monsterCount&&candidate.monsters[index].id!=id)++index;
    if(index==candidate.monsterCount) return familyFailure(ArchiveStatus::Corrupt);
    const auto wake=act(candidate,{ActionKind::SetHibernation,static_cast<std::uint16_t>(index),0},&familyArchive);
    if(!wake) return wake;
  }
  if(result)result.events|=clock.events;
  publishCandidate(result,true);return result;
}
void initJournalReceipt(bool freshGame) {
  journalReceipt=0;
  if(!savesEnabled) return;
  const auto opened=nvs_open_from_partition("game_save","journal_ui_v3",NVS_READWRITE,&journalPreferences);
  if(opened!=ESP_OK) {
    ESP_LOGW(TAG,"Journal read marker unavailable: %s",esp_err_to_name(opened));
    return;
  }
  if(freshGame) { saveJournalReceipt(0);return; }
  std::uint32_t receipt=0;
  const auto loaded=nvs_get_u32(journalPreferences,"read_hash",&receipt);
  if(loaded==ESP_OK) journalReceipt=receipt;
  else if(loaded==ESP_ERR_NVS_NOT_FOUND) {
    nvs_handle_t prior=0;
    if(nvs_open_from_partition("game_save","journal_ui",NVS_READONLY,&prior)==ESP_OK) {
      if(nvs_get_u32(prior,"read_hash",&receipt)==ESP_OK) saveJournalReceipt(receipt);
      nvs_close(prior);
    }
  }
  else if(loaded!=ESP_ERR_NVS_NOT_FOUND) ESP_LOGW(TAG,"Journal read marker could not be loaded: %s",esp_err_to_name(loaded));
}
bool loadedRecord(hw::LoadStatus value) {return value==hw::LoadStatus::Loaded||value==hw::LoadStatus::Recovered;}
hw::LoadStatus loadGame(std::uint64_t initialMinute,bool& freshGame) {
  using hw::LoadStatus;
  freshGame=false;savesEnabled=false;pendingBankMigration=false;profileSourceJournal=&journal;originalPayloadSize=0;
  // A volatile recovery view only; this placeholder is never checkpointed.
  ::new (static_cast<void*>(&game)) State(createGame(1,480));
  archiveAvailable=archiveBlobs.open()==hw::BlobStatus::Ok;
  if(!storage.open("hearthwild_v4",!archiveAvailable)) return LoadStatus::IoError;
  std::uint32_t readySchema=0;
  const auto marker=storage.readFormatReady(readySchema);
  std::size_t bytes=0;
  const auto current=journal.load(&snapshot,sizeof(snapshot),bytes,validatePayload);
  if(loadedRecord(current)) {
    const auto imported=importStatePayload(&snapshot,bytes,game);
    if(!imported||!validateState(game)) return LoadStatus::Corrupt;
    if(!archiveAvailable) return LoadStatus::IoError;
    if(marker==hw::ReadStatus::Error||(marker==hw::ReadStatus::Ok&&readySchema!=kSaveBankVersion)) return LoadStatus::IoError;
    originalPayloadSize=bytes; // Do not write a migrated root without its paired clock/profile.
    // initializePlatform verifies the paired profile before closing activation.
    savesEnabled=true;return current;
  }
  // Once activated, a v3 bank never silently falls back to pre-upgrade progress.
  if(marker!=hw::ReadStatus::Missing) return marker==hw::ReadStatus::Error?LoadStatus::IoError:LoadStatus::Corrupt;
  if(current==LoadStatus::IoError) return current;
  if(!releasedStorage.open("hearthwild_v3",true))return LoadStatus::IoError;
  std::uint32_t releasedSchema=0;const auto releasedMarker=releasedStorage.readFormatReady(releasedSchema);
  const auto released=releasedJournal.load(&snapshot,sizeof(snapshot),bytes,validatePayload);
  if(loadedRecord(released)){
    if(!importStatePayload(&snapshot,bytes,game)||!validateState(game))return LoadStatus::Corrupt;
    if(!archiveAvailable||releasedMarker==hw::ReadStatus::Error||(releasedMarker==hw::ReadStatus::Ok&&releasedSchema!=3))return LoadStatus::IoError;
    // Verify the released paired profile before staging a v4 root. Both v3
    // records and its complete platform namespace remain byte-identical.
    originalPayloadSize=bytes;profileSourceJournal=&releasedJournal;pendingBankMigration=true;savesEnabled=true;return released;
  }
  if(releasedMarker!=hw::ReadStatus::Missing)return releasedMarker==hw::ReadStatus::Error?LoadStatus::IoError:LoadStatus::Corrupt;
  if(released==LoadStatus::IoError)return released;
  if(!previousStorage.open("hearthwild_v2",true)) return LoadStatus::IoError;
  std::uint32_t previousSchema=0;
  const auto previousMarker=previousStorage.readFormatReady(previousSchema);
  const auto previous=previousJournal.load(&snapshot,sizeof(snapshot),bytes,validatePreviousPayload);
  bool recovered=current==LoadStatus::Corrupt||released==LoadStatus::Corrupt||previous==LoadStatus::Recovered;
  if(loadedRecord(previous)) {
    const auto imported=importStatePayload(&snapshot,bytes,game);
    if(!imported||!validateState(game)) return LoadStatus::Corrupt;
    if(previousMarker==hw::ReadStatus::Error||(previousMarker==hw::ReadStatus::Ok&&previousSchema!=2)) return LoadStatus::IoError;
  } else {
    // Preserve the old v2 activation policy too: corruption after activation is
    // a recovery error, never permission to rewind even further to v1.
    if(previousMarker!=hw::ReadStatus::Missing) return previousMarker==hw::ReadStatus::Error?LoadStatus::IoError:LoadStatus::Corrupt;
    if(previous==LoadStatus::IoError) return previous;
    if(!legacyStorage.open("hearthwild",true)) return LoadStatus::IoError;
    const auto legacy=legacyJournal.load(&snapshot,sizeof(snapshot),bytes,validateLegacyPayload);
    if(loadedRecord(legacy)) {
      const auto imported=importStatePayload(&snapshot,bytes,game);
      if(!imported||!validateState(game)) return LoadStatus::Corrupt;
      recovered=recovered||legacy==LoadStatus::Recovered;
    } else if(current==LoadStatus::Empty&&released==LoadStatus::Empty&&previous==LoadStatus::Empty&&legacy==LoadStatus::Empty) {
      ::new (static_cast<void*>(&game)) State(createGame(esp_random()?:1,initialMinute));
      game.settings.setupComplete=0;game.settings.bedMinute=22*60+30;sealState(game);freshGame=true;
    } else return legacy==LoadStatus::Empty?LoadStatus::Corrupt:legacy;
  }
  if(!archiveAvailable) return LoadStatus::IoError;
  candidate=game;
  if(hw::stageInitialFamily(candidate,familyArchive,archiveScratch)!=ArchiveStatus::Ok||!validateState(candidate)) return LoadStatus::IoError;
  // The archive is durable before the root, and the verified root before the
  // activation marker. Clock/RNG anchors are preserved during migration.
  if(!journal.save(&candidate,sizeof(candidate))) return LoadStatus::IoError;
  game=candidate;savesEnabled=true;
  return recovered?LoadStatus::Recovered:freshGame?LoadStatus::Empty:LoadStatus::Loaded;
}
}

extern "C" void app_main() {
  vTaskPrioritySet(nullptr,4); // Input dispatch/game integrity precede rendering, audio and networking.
  hw_board_overnight_boot();
  hw::power_init();
  (void)std::time(nullptr); // Initialize the small libc clock lock before radio/model allocations.
  const auto nvsStatus=nvs_flash_init();
  if(nvsStatus==ESP_OK)ESP_ERROR_CHECK(hw::resumeFactoryReset()?ESP_OK:ESP_FAIL);
  ESP_ERROR_CHECK(hw_board_init());
  #ifdef HW_SD_GRAPHICS
  hw::network_bind_motion_steps(motionSteps);
  if(nvsStatus==ESP_OK)networkReady=hw::network_init();
  hw::graphics_bootstrap(networkReady);
  #endif
  sampleDeviceStorage();
  ::new (static_cast<void*>(&archiveScratchBytes)) ArchiveBatch;
  std::int64_t rtcMs=0;bool rtcValid=false;
  hw_board_rtc_read(&rtcMs,&rtcValid);
  bool freshGame=false;
  const auto loaded=loadGame(rtcValid?rtcMs/60000:480,freshGame);
  initJournalReceipt(freshGame);
  initializePlatform();
  nightRest=hw::overnightRest(game);
  if(hw_board_overnight_user_wake())nightInteractionUntil=esp_timer_get_time()+90000000;
  initializeLink();
  {esp_ota_img_states_t initialOta{};releaseTrialConfirmed=esp_ota_get_state_partition(esp_ota_get_running_partition(),&initialOta)!=ESP_OK||initialOta!=ESP_OTA_IMG_PENDING_VERIFY;}
  const bool audioReady=hw::audio_init();hw::audio_enable(game.settings.soundEnabled);
  hw_voice_set_silent_feedback(voiceBoundaryHaptic);
  const auto voiceInit=hw_voice_init();
  ESP_LOGI(TAG,"Earthwild %s: board=%d saves=%d archive=%d IMU=%d audio=%d voice=%s",esp_app_get_description()->version,hw_board_status().revision,static_cast<int>(savesEnabled.load()),static_cast<int>(archiveAvailable),hw_board_status().imu_available,audioReady,esp_err_to_name(voiceInit));
  ESP_LOGI(TAG,"Save health: schema=%u residents=%u party=%u lifetime_steps=%llu archive_root=%llu",unsigned(game.version),unsigned(game.monsterCount),unsigned(game.partyCount),static_cast<unsigned long long>(game.totalSteps),static_cast<unsigned long long>(game.archiveHead.sequence));
  if(nvsStatus==ESP_OK&&!networkReady) networkReady=hw::network_init();
  // Link sessions never resume automatically after restart.
  ESP_LOGI(TAG,"UI memory: internal=%u largest=%u PSRAM=%u",static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL|MALLOC_CAP_8BIT)),static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));
  while(!hw_board_gui_lock(1000)) {
    ESP_LOGW(TAG,"Waiting for the display lock before creating the game UI");
    vTaskDelay(pdMS_TO_TICKS(50));
  }
  {
    UiHooks hooks{};hooks.responsive_input=true;hooks.monotonic_us=[]()->std::uint64_t{return esp_timer_get_time();};hooks.show_title=true;hooks.dispatch=dispatch;hooks.breed=breedPair;hooks.breed_options=[](unsigned char a,unsigned char b){return breedingSpellOptions(game,a,b,archiveAvailable?&familyArchive:nullptr);};hooks.set_clock=setClock;
    hooks.artwork_status=[]()->const char*{
#ifdef HW_SD_GRAPHICS
      static char text[160]{};
      if(hw::graphics::complete())return "";
      const auto status=hw::network_status();
      if(status.artworkRepairing)std::snprintf(text,sizeof(text),"Repairing artwork %u%%. Cached art works.",status.artworkPercent);
      else if(hw::graphics::missingCount())std::snprintf(text,sizeof(text),"Some artwork is offline. %s",status.connected?"Repair is available.":"Connect Wi-Fi to repair.");
      else std::snprintf(text,sizeof(text),"Artwork check pending. Cached art works.");
      return text;
#else
      return "";
#endif
    };
    hooks.chapter_artwork_ready=[](){
#ifdef HW_SD_GRAPHICS
      return hw::graphics::complete();
#else
      return false;
#endif
    };
    hooks.repair_artwork=[](){return networkReady&&hw::network_repair_graphics();};
    hooks.wifi_status=[](){const auto in=hw::network_status();UiWifiStatus out{};out.enabled=in.wifiEnabled;out.connecting=in.connecting;out.connected=in.connected;out.signal=in.signal;std::memcpy(out.ssid,in.ssid,sizeof(out.ssid));std::memcpy(out.detail,in.wifiDetail,sizeof(out.detail));return out;};
    hooks.wifi_saved_networks=[](){const auto in=hw::network_saved_networks();UiWifiSaved out{};out.count=in.count;out.revision=in.revision;for(unsigned i=0;i<in.count&&i<6;++i){std::memcpy(out.rows[i].ssid,in.rows[i].ssid,33);out.rows[i].preferred=in.rows[i].preferred;out.rows[i].hidden=in.rows[i].hidden;out.rows[i].secured=in.rows[i].secured;}return out;};
    hooks.wifi_set_enabled=hw::network_set_enabled;hooks.wifi_connect_saved=hw::network_connect_saved;hooks.wifi_forget_saved=hw::network_forget_saved;hooks.wifi_prefer_saved=hw::network_prefer_saved;hooks.wifi_save_network=[](const char* ssid,const char* password,bool hidden,bool preferred){return hw::network_save_network(ssid,password,hidden,preferred);};
    hooks.wifi_join=connectWifi;hooks.check_updates=[](){hw::network_check_update();};hooks.install_update=installUpdate;
    hooks.update_available=[](){return hw::network_status().update==hw::UpdateStage::Available;};
    hooks.update_sd_selected=hw::network_sd_selected;hooks.update_select_sd=hw::network_select_sd;hooks.update_storage_allowed=hw::network_storage_allowed;hooks.network_status=wifiStatus;hooks.update_status=updateStatus;hooks.cue=cue;
    hooks.display_brightness=[](){return hw_board_get_brightness();};hooks.set_display_brightness=[](unsigned percent,bool persist){esp_err_t status; if(persist){hw::GuiStorageYield displayYield(hw_ui_begin_io,hw_board_gui_unlock,relockGuiAfterStorage,hw_ui_end_io);status=hw_board_set_brightness(percent,true);}else status=hw_board_set_brightness(percent,false);return status==ESP_OK?Result{}:hw::homeFailure(Error::Invalid,"Brightness could not be saved. Try again.");};
    hooks.display_sleep=[](){setScreen(false);};
    hooks.reset_game=[](){Result r{};if(linkTrades.pending()){r.error=Error::Busy;std::snprintf(r.message,sizeof(r.message),"Reconnect your Link to resolve the saved trade first.");return r;}const auto updating=hw::network_status().update;
      if(updating==hw::UpdateStage::Downloading||updating==hw::UpdateStage::Ready){r.error=Error::Busy;std::snprintf(r.message,sizeof(r.message),"Finish the update before resetting.");return r;}
      if(!hw::requestFactoryReset()){r.error=Error::Busy;std::snprintf(r.message,sizeof(r.message),"Could not confirm reset. Please restart and try again.");return r;}
      savesEnabled=false;factoryResetRequested=true;return r;};
    hooks.build_version=[]()->const char*{return esp_app_get_description()->version;};
    hooks.link_quest_phase=[](){return unsigned(playerPlatform.profile().linkQuest);};hooks.link_lesson=[](){return unsigned(playerPlatform.profile().linkLesson);};hooks.link_story=linkStoryAction;hooks.link_owned=[](){return playerPlatform.profile().linkDevice;};
    hooks.memory_info=deviceMemoryRow;
    hooks.town_repair_stage=[](unsigned t){return hw::townRepairStage(game,t);};
    hooks.device_info=[]()->const char*{static char info[224];std::snprintf(info,sizeof(info),"Waveshare 2.06 AMOLED\n32 MB flash / 8 MB PSRAM\nMotion: %s\nIdle light sleep: %s\nBrightness: %u%%\nAutosaves %s",hw_board_motion_state(),hw::power_sleep_supported()&&hw_board_motion_buffered()?"Ready":"Inhibited",hw_board_get_brightness(),savesEnabled?"ready":"unavailable");return info;};
    hooks.link_view=[]()->const hw::LinkView*{return liveLink?&liveLink->view():nullptr;};hooks.link_action=linkAction;
    hooks.nearby_enabled=hw_nearby_enabled;hooks.nearby_enable=nearbyEnable;hooks.nearby_radio_active=hw_nearby_radio_active;
    hooks.journal_read_receipt=journalReadReceipt;hooks.journal_mark_read=journalMarkRead;
    hooks.family_root=familyRoot;hooks.family_node=familyNodeView;hooks.family_children=familyChildren;
    hooks.monster_knocked_out=[](EntityId id){PetRecord pet{};if(!archiveAvailable||familyArchive.getPet(game.gameUuid,game.archiveHead,id,pet)!=ArchiveStatus::Ok||pet.format!=kArchivePetFormat||pet.monsterBytes!=sizeof(Monster))return false;Monster m{};std::memcpy(&m,pet.monster,sizeof(m));return m.id==id&&!m.hp;};
    hooks.pair_compatibility=[](EntityId a,EntityId b)->unsigned{return affection(game,a,b,&familyArchive);};
    hooks.family_related=[](EntityId a,EntityId b,bool& kin){return archiveAvailable?familyArchive.related(game.gameUuid,game.archiveHead,a,b,kin):ArchiveStatus::IoError;};
    hooks.stable_cold_page=coldPage;hooks.archive_pet=archivePet;hooks.restore_pet=restorePet;
    hooks.battery_status=[](){hw_board_battery_t b{};UiBattery out{};
      if(hw_board_battery(&b)==ESP_OK&&b.available&&b.present){out.available=true;out.charging=b.charging;out.percent=b.percent;}
      return out;};
    hooks.wifi_saved_ssid=[]()->const char*{static char ssid[33]{};const auto status=hw::network_status();std::memcpy(ssid,status.ssid,sizeof(ssid));return status.configured?ssid:"";};
    hooks.wifi_reconnect=[](){return networkReady&&hw::network_reconnect();};
    hooks.wifi_setup_available=true;hooks.wifi_connected=[](){return networkReady&&hw::network_status().connected;};
    hooks.wifi_scan=[](){return networkReady&&hw::network_scan();};
    hooks.wifi_scan_status=[](){UiWifiScan out{};auto in=hw::network_scan_status();out.revision=in.revision;out.count=in.count;out.scanning=in.scanning;out.failed=in.failed;for(unsigned i=0;i<in.count;++i){std::memcpy(out.rows[i].ssid,in.rows[i].ssid,33);out.rows[i].signal=in.rows[i].signal;out.rows[i].secured=in.rows[i].secured;}return out;};
    hooks.time_zone_count=hw::timeZoneCount;hooks.time_zone_name=hw::timeZoneName;
    hooks.player_settings=playerSettings;hooks.save_player_settings=savePlayerSettings;
    hooks.preview_player_settings=previewPlayerSettings;
    hooks.opening_phase=[](){return hw::openingPhase(playerPlatform.profile());};hooks.opening_answer=[](unsigned phase){return hw::openingAnswer(playerPlatform.profile(),phase);};hooks.opening_next=openingNext;hooks.recipe_known=[](unsigned recipe){return hw::homeRecipeKnown(playerPlatform.profile(),recipe);};
    hooks.catalog_count=[](unsigned i)->unsigned{return i<hw::kCatalogItems?playerPlatform.profile().catalogItems[i]:0;};hooks.catalog_use=useCatalogItem;hooks.catalog_buy=buyCatalogItem;hooks.catalog_discard=discardCatalogItem;hooks.shop_sell=sellShopItem;hooks.boost_steps=[](unsigned i){return hw::catalogBoostSteps(playerPlatform.profile(),i);};hooks.boost_seen=[](unsigned i){return hw::catalogBoostSeen(playerPlatform.profile(),i);};hooks.ride_monster=[](){return playerPlatform.profile().rideMonsterId;};hooks.set_ride_monster=chooseRideMonster;
    hooks.bond_gift_count=[](unsigned tier){return hw::bondGiftCount(game,playerPlatform.profile(),tier);};hooks.buy_bond_gift=buyBreedingGift;hooks.rename_pet=renamePet;hooks.cook_home=cookHome;hooks.bond_time_available=[](){return hw::bondTimeAvailable(playerPlatform.profile(),game);};hooks.complete_bond_time=completeBondTime;hooks.chest_count=[](unsigned item)->unsigned{return item<12?playerPlatform.profile().chestItems[item]:0;};hooks.chest_transfer=chestTransfer;
    hooks.daily_steps=[](){return hw::dailySteps(playerPlatform.profile(),game);};
    hooks.learned_hints=[](){return playerPlatform.profile().learnedHints&(((1ull<<46)-1)|(1ull<<49));};hooks.claim_hint=claimHint;
    hooks.birthday_due=birthdayDue;hooks.birthday_card=birthdayCard;hooks.birthday_years=birthdayYears;hooks.acknowledge_birthday=acknowledgeBirthday;
    hw_ui_init(&game,hooks);
#ifdef HW_SD_GRAPHICS
    hw::graphics_bootstrap_finish();
#endif
    ESP_LOGI(TAG,"Earthwild UI ready: setupComplete=%u",static_cast<unsigned>(game.settings.setupComplete));
    setScreen(!nightRest||hw_board_overnight_user_wake());
    if(!nightRest)hw_board_vibrate(90); // Startup event, never a raw button pulse or overnight maintenance alert.
    if(!savesEnabled) hw_ui_notice("Save recovery","Your saved game could not be loaded safely. It has been preserved. Do not erase the device.");
    else if(loaded==hw::LoadStatus::Recovered) hw_ui_notice("Recovered","Your previous complete autosave was recovered.");
    hw_board_gui_unlock();
  }
  std::int64_t lastTick=0,lastSaveAttempt=0,nightStarted=0;bool trialConfirmed=false;bool motionPausedForNight=false;
  const bool motionTaskStarted=xTaskCreate(motionTask,"hw_motion",3072,nullptr,5,nullptr)==pdPASS;
  if(!motionTaskStarted)ESP_LOGE(TAG,"Motion task unavailable; using main-loop fallback");
  hw_nearby_greeting_t pendingGreeting{};bool hasGreeting=false;
#ifdef HW_USB_DIAGNOSTICS
  hw::UsbDiagnosticHooks diagnosticHooks{};
  diagnosticHooks.snapshot=[](char* output,unsigned capacity){
    if(!hw_board_gui_lock(50))return false;
    hw::PayloadHasher collection;
    for(unsigned i=0;i<game.monsterCount;++i){const auto& m=game.monsters[i];collection.update(&m.id,sizeof(m.id));collection.update(&m.lineageId,sizeof(m.lineageId));collection.update(m.nickname,sizeof(m.nickname));collection.update(&m.species,4);collection.update(&m.bred,2);collection.update(m.activeSpells,sizeof(m.activeSpells));collection.update(&m.activeCount,1);collection.update(m.passives,sizeof(m.passives));collection.update(&m.passiveCount,1);collection.update(&m.spellHistory,sizeof(m.spellHistory));}
    const auto digest=collection.finish();char signature[65]{};for(unsigned i=0;i<digest.size();++i)std::snprintf(signature+2*i,3,"%02x",digest[i]);
    const auto perf=hw_ui_performance();
    const int n=std::snprintf(output,capacity,"{\"valid\":%s,\"saving\":%s,\"residents\":%u,\"party\":%u,\"steps\":%llu,\"archive_root\":%llu,\"inventory_crc\":%lu,\"collection\":\"%s\",\"x\":%u,\"y\":%u,\"panel\":\"%s\",\"night\":%s,\"sleepy\":%u,\"awake_party\":%s,\"battle\":%u,\"event\":%u,\"clock_minute\":%u,\"nav_id\":%u,\"nav_pending\":%s,\"nav_accepted\":%s,\"ui_safe\":%s,\"ui_blocks\":%u,\"actions\":%lu,\"stale\":%lu,\"renders\":%lu,\"callback_us\":%lu,\"queue_us\":%lu,\"action_us\":%lu,\"render_us\":%lu}",validateState(game)?"true":"false",savesEnabled?"true":"false",unsigned(game.monsterCount),unsigned(game.partyCount),static_cast<unsigned long long>(game.totalSteps),static_cast<unsigned long long>(game.archiveHead.sequence),static_cast<unsigned long>(hw::crc32(&game.inventory,sizeof(game.inventory))),signature,unsigned(game.world.x),unsigned(game.world.y),hw_ui_usb_diagnostic_panel(),nightRest?"true":"false",unsigned(game.sleepy),awakeParty()?"true":"false",unsigned(game.battle.phase),unsigned(game.event.type),unsigned(game.wallMinute%1440),diagnosticNavSequence.load(),diagnosticNav?"true":"false",diagnosticNavAccepted?"true":"false",hw_ui_usb_diagnostic_safe()?"true":"false",hw_ui_usb_diagnostic_blocks(),static_cast<unsigned long>(perf.accepted),static_cast<unsigned long>(perf.stale),static_cast<unsigned long>(perf.renders),static_cast<unsigned long>(perf.maxCallbackUs),static_cast<unsigned long>(perf.maxQueueUs),static_cast<unsigned long>(perf.maxCommandUs),static_cast<unsigned long>(perf.maxRenderUs));
    hw_board_gui_unlock();return n>0&&unsigned(n)<capacity;
  };
  diagnosticHooks.navigate=[](const char* page){unsigned code=0;for(unsigned i=0;i<6;++i)if(!std::strcmp(page,diagnosticPages[i]))code=i+1;if(!code)return false;unsigned expected=0;if(!diagnosticNav.compare_exchange_strong(expected,7))return false;++diagnosticNavSequence;diagnosticNavAccepted=false;diagnosticNav=code;return true;};
  diagnosticHooks.install=[](){if(!hw_board_gui_lock(50))return false;const bool safe=releaseTrialConfirmed&&savesEnabled&&!(liveLink&&liveLink->active())&&!linkTrades.pending()&&game.battle.phase==BattlePhase::None;const bool accepted=safe&&hw::network_install_update(false);hw_board_gui_unlock();return accepted;};
  if(!hw::usb_diagnostics_start(diagnosticHooks))ESP_LOGW(TAG,"USB qualification console unavailable");
#endif
  std::int64_t greetingAt=0;
  unsigned char advertisedSpecies=255,advertisedStage=255;
  hw::UpdateStage previousUpdate=hw::UpdateStage::Unconfigured;
  unsigned previousUpdatePercent=~0u;char previousUpdateDetail[96]{};
  for(;;) {
    #ifdef HW_SD_GRAPHICS
    // Missing optional artwork uses cached/fallback frames; never restart a saved game into a download loop.
    static bool artworkComplete=false;static unsigned artworkRevision=0;
    const bool completeNow=hw::graphics::complete();
    const unsigned revisionNow=hw::graphics::contentRevision();
    if((completeNow!=artworkComplete||revisionNow!=artworkRevision)&&hw_board_gui_lock(20)){artworkComplete=completeNow;artworkRevision=revisionNow;hw_ui_artwork_ready();hw_board_gui_unlock();}
    #endif
    if(factoryResetRequested)esp_restart();
    if(hw::network_update_active()&&(voiceHeld||voiceFinishDeadline||hasPendingVoiceReply)){hw_voice_cancel();voiceHeld=false;voiceFinishDeadline=0;hasPendingVoiceReply=false;voiceUiClearPending=true;}
    const auto micros=esp_timer_get_time();
    // Prioritize released touch actions before clock/motion/background work.
    if(hw_board_gui_lock(20)){hw_ui_process_input();hw_board_gui_unlock();}
#ifdef HW_USB_DIAGNOSTICS
    const auto diagnosticPage=diagnosticNav.load();
    if(diagnosticPage>=1&&diagnosticPage<=6&&hw_board_gui_lock(50)){diagnosticNav=7;if(!displayAwake)setScreen(true);diagnosticNavAccepted=hw_ui_usb_diagnostic_nav(diagnosticPages[diagnosticPage-1]);diagnosticNav=0;hw_board_gui_unlock();}
#endif
    if(nightRest!=motionPausedForNight&&hw_board_motion_pause(nightRest)==ESP_OK)motionPausedForNight=nightRest.load();
    if(!motionTaskStarted)sampleMotion();
    if(motionSteps.pending()&&hw_board_gui_lock(50)) {
      drainMotion();hw_board_gui_unlock();
    }
    if(!powerOffRequested&&!nightRest&&screenWakeRequested&&hw_board_gui_lock(20)){screenWakeRequested=false;if(!displayAwake)setScreen(true);else if(lv_display_get_default())lv_display_trigger_activity(lv_display_get_default());hw_board_gui_unlock();}
    hw_board_event_t input{};
    while(hw_board_poll_event(&input,0)) {
      if(powerOffRequested)continue;
      if(hw_board_gui_lock(20)){if(lv_display_get_default())lv_display_trigger_activity(lv_display_get_default());hw_board_gui_unlock();}
      if(nightRest)nightInteractionUntil=micros+90000000;
      if(input.type==HW_BOARD_TOUCH_WAKE){
        voiceHoldHandled=false;
        if(!displayAwake&&hw_board_gui_lock(200)){setScreen(true);hw_board_gui_unlock();}
      } else if(input.type==HW_BOARD_A_DOWN) {
        voiceHoldHandled=false;
        continue; // Press activity prevents the 30s idle sleep during the 2s hold.
      } else if(input.type==HW_BOARD_PWR_SHORT||input.type==HW_BOARD_A_TAP) {
        if(hw_board_gui_lock(200)) {
          if(!displayAwake)setScreen(true); // Wake consumes this tap.
          else hw_ui_side_button(input.type==HW_BOARD_A_TAP);
          hw_board_gui_unlock();
        }
      } else if(input.type==HW_BOARD_PWR_LONG) {
        hw_voice_cancel();voiceHeld=false;voiceFinishDeadline=0;hasPendingVoiceReply=false;voiceUiClearPending=true;nearbyEnable(false);
        if(motionSteps.pending()&&hw_board_gui_lock(200)) {drainMotion();hw_board_gui_unlock();}
        powerOffRequested=true; // Drain pending progress before acknowledging shutdown.
      } else if(input.type==HW_BOARD_BOOT_PRESS) {
        voiceHoldHandled=true;
        // A normal dark-screen A press wakes immediately and keeps its timer.
        // Recover a delayed wake here, then admit the actual held intent.
        if(!wakeForVoiceIntent())continue;
        unsigned char selectedMonster=0;const char* problem=nullptr;
        if(hw_board_gui_lock(200)){
          selectedMonster=resolveVoiceTarget(game,hw_ui_selected_monster());
          problem=voiceContextProblem(selectedMonster);
          hw_board_gui_unlock();
        }else problem="The screen is busy. Release A and try again.";
        if(problem){rejectVoiceIntent(problem);continue;}
        const auto beforeVoice=hw_voice_status();
        if(!beforeVoice.initialized||!beforeVoice.available){rejectVoiceIntent("Offline voice is unavailable. Try again after restarting.");continue;}
        const bool accepted=beginVoiceSession(selectedMonster);
        ESP_LOGI(TAG,"Voice start: session=%u accepted=%d",static_cast<unsigned>(voiceSession),static_cast<int>(accepted));
        if(!accepted){rejectVoiceIntent("Voice is still finishing. Release A, wait a moment and try again.");continue;}
        voiceErrorPending=false;
        // Do not delay a queued release behind a render while capture prepares.
        if(hw_board_gui_lock(20)){
          const auto status=hw_voice_status();hw_ui_voice_status(voiceHeld&&(status.preparing||status.listening),nullptr);hw_board_gui_unlock();
        }
      } else if(input.type==HW_BOARD_BOOT_RELEASE) {
        ESP_LOGI(TAG,"BOOT up: session=%u held=%d",static_cast<unsigned>(voiceSession),static_cast<int>(voiceHeld));
        finishVoiceIntent();
      }
      else {hw_voice_cancel();voiceHeld=false;voiceFinishDeadline=0;hasPendingVoiceReply=false;voiceUiClearPending=true;if(hw_board_gui_lock(100)){hw_ui_voice_status(false,nullptr);voiceUiClearPending=false;hw_board_gui_unlock();}}
    }
    hw_voice_result_t received{};
    while(hw_voice_poll(&received)) {
      if(received.session_id!=voiceSession)continue;
      voiceHeld=false;voiceFinishDeadline=0;voiceUiClearPending=true;
      if(received.canceled)continue;
      pendingVoiceReply=received;hasPendingVoiceReply=true;
      ESP_LOGI(TAG,"Voice reply: session=%u recognized=%d intent=%u confidence=%.2f",static_cast<unsigned>(received.session_id),static_cast<int>(received.recognized),received.intent_id,static_cast<double>(received.confidence));
    }
    // LVGL can be busy decoding a sprite or flushing a frame. Keep the reply
    // until the lock is available instead of consuming and silently dropping it.
    if(hasPendingVoiceReply&&hw_board_gui_lock(100)) {
      const auto& spoken=pendingVoiceReply;
      if(spoken.session_id==voiceSession){
        hw_ui_voice_status(false,nullptr);voiceUiClearPending=false;
        if(spoken.recognized&&voiceMonster<game.monsterCount){
          const auto reply=petConversation.ask(game.monsters[voiceMonster],spoken.intent_id,actualElapsed());
          const auto beforeTalk=careMeters(game.monsters[voiceMonster]);const auto talked=dispatch({ActionKind::TalkCare,voiceMonster});if(talked)hw_ui_talk_progress(voiceMonster,beforeTalk.talking,beforeTalk.affection);
          const auto& m=game.monsters[voiceMonster];
          ESP_LOGI(TAG,"Pet reply: species=%u mood=%u",m.species,static_cast<unsigned>(reply.mood));
          hw_ui_pet_reaction(static_cast<UiPetExpression>(reply.mood),voiceMonster);
          hw::audio_banter(m.species,m.stage,reply.mood,reply.variation);
        }else{hw_ui_voice_status(false,spoken.message);voiceIntentErrorCue();}
      }
      hasPendingVoiceReply=false;hw_board_gui_unlock();
    }
    if(voiceFinishDeadline&&micros>=voiceFinishDeadline){
      voiceFinishDeadline=0;hw_voice_cancel();
      ESP_LOGW(TAG,"Voice finish timed out: session=%u",static_cast<unsigned>(voiceSession));
      if(hw_board_gui_lock(100)){hw_ui_voice_status(false,"Please try a shorter phrase.");hw_board_gui_unlock();}
    }
    if(micros-lastTick>=1000000) {
      lastTick=micros;
      if(savesEnabled&&hw_board_gui_lock(100)) {
        if(!powerOffRequested&&game.settings.setupComplete) {
          const auto previousMinute=game.wallMinute;Result clock{};
          if(beginCandidate(clock)) {
            // Preserve subminute timing without writing flash every second.
            if(candidate.wallMinute!=previousMinute||(clock.events&~Changed))publishCandidate(clock);
            else {game=candidate;playerPlatform.profile()=candidateProfile;nightRest=hw::overnightRest(game);}
            hw_ui_result(clock);
            if(!displayAwake&&!hw::network_update_active()) {
              candidate=game;candidateProfile=playerPlatform.profile();
              auto away=hw::continue_away_trail(candidate,&familyArchive);publishCandidate(away);hw_ui_result(away);
            }
          }
        }
        const auto& lead=game.monsters[game.party[0]];
        if(lead.species!=advertisedSpecies||lead.stage!=advertisedStage) {
          hw_nearby_set_pet(lead.species,lead.stage);advertisedSpecies=lead.species;advertisedStage=lead.stage;
        }
        if(networkReady&&!powerOffRequested&&game.settings.setupComplete&&playerPlatform.profile().clockValid){hw_board_battery_t power{};const bool powerKnown=hw_board_battery(&power)==ESP_OK;const bool plugged=power.usb_present;const bool safe=releaseTrialConfirmed&&game.battle.phase==BattlePhase::None&&game.event.type==EncounterType::None&&!game.pendingRecruitId&&!hw_ui_growth_active()&&!(liveLink&&liveLink->active())&&!linkTrades.pending()&&savesEnabled;if(powerKnown)hw::network_tick(game.wallMinute,game.settings.bedMinute,game.settings.wakeMinute,!displayAwake,plugged,safe,nightRest);}
        hw_board_gui_unlock();
      }
      if(networkReady){hw_board_battery_t external{};if(hw_board_battery(&external)==ESP_OK)hw::network_observe_power(external.usb_present);}
      const auto network=hw::network_status();
#ifdef HW_SD_GRAPHICS
      static std::int64_t repairAttemptAt=0;
      if(networkReady&&!powerOffRequested&&!hw::graphics::complete()&&micros>=repairAttemptAt&&(network.connected||hw::graphics::missingCount())){repairAttemptAt=micros+(hw::network_repair_graphics()?60000000:1000000);}
#endif
      if((network.update!=previousUpdate||network.percent!=previousUpdatePercent||std::strcmp(network.detail,previousUpdateDetail))&&hw_board_gui_lock(100)) {hw_ui_refresh();hw_board_gui_unlock();previousUpdate=network.update;previousUpdatePercent=network.percent;std::snprintf(previousUpdateDetail,sizeof(previousUpdateDetail),"%s",network.detail);}
    }
    if(hw_board_gui_lock(20)) {
      if(liveLink){static unsigned lastLinkRevision=0;liveLink->tick(micros/1000);if(lastLinkRevision!=liveLink->view().revision){lastLinkRevision=liveLink->view().revision;hw_ui_refresh();}}
      if(voiceUiClearPending){hw_ui_voice_status(false,nullptr);voiceUiClearPending=false;}
      if(voiceErrorPending){hw_ui_voice_status(false,voiceErrorMessage);voiceErrorPending=false;}
      if(voiceHeld){const auto voice=hw_voice_status();const bool capturing=voice.session_id==voiceSession&&(voice.preparing||voice.listening);hw_ui_voice_status(capturing,capturing?nullptr:voice.message[0]?voice.message:nullptr);}
      hw_ui_tick();const auto updating=hw::network_status().update;
      if(displayAwake&&lv_display_get_default()){
        const bool busy=(liveLink&&liveLink->active())||voiceHeld||hw_ui_growth_active()||powerOffRequested||updating==hw::UpdateStage::Downloading||updating==hw::UpdateStage::Ready;
        const auto idleMode=hw::screenIdleMode(lv_display_get_inactive_time(lv_display_get_default()),busy);
        if(idleMode==hw::ScreenIdleMode::Sleep)setScreen(false);
        else hw_board_set_screen_dimmed(idleMode==hw::ScreenIdleMode::Dim);
      }
      hw_board_gui_unlock();
    }
    const auto linkNow=static_cast<std::uint64_t>(micros/1000);
    if(!hw_link::active()&&linkSession.active()&&(linkSession.expired(linkNow)||(linkGreetingDoneMs&&linkNow>=linkGreetingDoneMs)||!hw_nearby_enabled())){nearbyEnable(false);hasGreeting=false;}
    if(!hw_link::active()&&nearbyReady&&linkSession.active()&&displayAwake&&hw_nearby_enabled()) {
      if(linkSession.phase==hw::LinkSession::Phase::Searching&&!hasGreeting&&hw_nearby_poll(&pendingGreeting)) {hasGreeting=true;greetingAt=micros;}
      if(hasGreeting&&micros-greetingAt>60000000) hasGreeting=false;
      if(hasGreeting&&hw_board_gui_lock(20)) {
        if(hw_ui_nearby_greeting(pendingGreeting.species,pendingGreeting.stage)) {
          linkSession.interacting();linkGreetingDoneMs=linkNow+4000;
          hw::audio_play(hw::Sound::Happy,pendingGreeting.species);hasGreeting=false;
        }
        hw_board_gui_unlock();
      }
    } else hasGreeting=false;
    if(hw::shutdownCheckpointDue(powerOffRequested,revision.load(),savedRevision.load(),micros,lastSaveAttempt)) {
      lastSaveAttempt=micros;flushSave();
    }
    if(powerOffRequested&&hw_board_gui_lock(100)) {
      if(hw_voice_quiescent()&&hw::powerOffReady(true,motionSteps.pending()!=0,savesEnabled,revision.load(),savedRevision.load())) {
        nearbyEnable(false);hw::audio_enable(false);hw_board_power_off();
      } else if(!savesEnabled) {powerOffRequested=false;hw::audio_play(hw::Sound::Error);}
      hw_board_gui_unlock();
    }
    if(!(liveLink&&liveLink->active())&&!linkTrades.pending()&&hw::network_status().update==hw::UpdateStage::Ready&&hw_voice_quiescent()&&!motionSteps.pending()&&flushSave()&&savedRevision==revision&&hw::network_activate_update()) esp_restart();
    if(!trialConfirmed&&micros>=30000000) {
      esp_ota_img_states_t otaState{};
      const bool pending=esp_ota_get_state_partition(esp_ota_get_running_partition(),&otaState)==ESP_OK&&otaState==ESP_OTA_IMG_PENDING_VERIFY;
      if(!pending) trialConfirmed=releaseTrialConfirmed=true;
      else if(!savesEnabled||!hw_board_status().imu_available||(voiceRequired&&voiceInit!=ESP_OK)) {
        esp_ota_mark_app_invalid_rollback_and_reboot();
      } else {
        // Firmware acceptance is a one-time checkpoint, not a periodic timer.
        if(savedRevision!=revision)flushSave();
        if(savedRevision==revision&&esp_ota_mark_app_valid_cancel_rollback()==ESP_OK)trialConfirmed=releaseTrialConfirmed=true;
      }
    }
    if(nightRest&&!powerOffRequested){
      if(!nightStarted)nightStarted=micros;
      if(micros-nightStarted>=8000000&&micros>=nightInteractionUntil&&hw_board_gui_lock(100)){
        if(displayAwake)setScreen(false);
        // Deep sleep can only follow an already confirmed gameplay checkpoint.
        const auto remaining=hw::overnightRemaining(game);hw_board_battery_t power{};
        const bool powerKnown=hw_board_battery(&power)==ESP_OK;
        if(networkReady&&powerKnown)hw::network_tick(game.wallMinute,game.settings.bedMinute,game.settings.wakeMinute,true,power.usb_present,game.battle.phase==BattlePhase::None&&game.event.type==EncounterType::None&&!game.pendingRecruitId&&releaseTrialConfirmed&&savesEnabled&&!(liveLink&&liveLink->active())&&!linkTrades.pending(),true);
        const auto update=hw::network_status();
        const bool networkBusy=update.update==hw::UpdateStage::Checking||update.update==hw::UpdateStage::Downloading||update.update==hw::UpdateStage::Ready;
        const bool safe=releaseTrialConfirmed&&savesEnabled&&remaining&&playerPlatform.profile().clockValid&&playerPlatform.profile().source==hw::ClockSource::Rtc&&!(liveLink&&liveLink->active())&&!linkTrades.pending()&&!networkBusy&&!voiceHeld&&hw_voice_quiescent()&&!hw::audio_busy();
        if(safe&&flushSave()&&nightRest&&playerPlatform.profile().clockValid&&playerPlatform.profile().source==hw::ClockSource::Rtc&&savedRevision==revision&&hw::network_prepare_deep_sleep()){
          nearbyEnable(false);hw::audio_enable(false);
          const auto sleepResult=hw_board_overnight_sleep(hw::overnightRemainingMapped(game,candidateRawSecond,[](std::int64_t raw){const auto& profile=playerPlatform.profile();const auto utc=raw+profile.rawToUtcSecond;return std::uint64_t(utc/60+hw::utcOffsetMinutes(profile.timeZone,profile.automaticDst,utc));}),powerKnown&&power.usb_present);
          ESP_LOGW(TAG,"Overnight deep sleep did not start: %s",esp_err_to_name(sleepResult));
          nightInteractionUntil=micros+60000000;
        }
        hw_board_gui_unlock();
      }
    }else nightStarted=0;
    static std::int64_t lastUiReport=0;
    if(displayAwake&&micros-lastUiReport>=60000000&&hw_board_gui_lock(20)){
      const auto perf=hw_ui_performance();lastUiReport=micros;hw_board_gui_unlock();
      ESP_LOGI(TAG,"UI us: callback=%lu queue=%lu action=%lu render=%lu actions=%lu stale=%lu renders=%lu storageYields=%lu",static_cast<unsigned long>(perf.maxCallbackUs),static_cast<unsigned long>(perf.maxQueueUs),static_cast<unsigned long>(perf.maxCommandUs),static_cast<unsigned long>(perf.maxRenderUs),static_cast<unsigned long>(perf.accepted),static_cast<unsigned long>(perf.stale),static_cast<unsigned long>(perf.renders),static_cast<unsigned long>(perf.storageYields));
    }
    hw::network_set_idle(!displayAwake);
    const auto powerUpdate=hw::network_status().update;
    hw::power_set_motion_ready(hw_board_motion_buffered());
    hw::power_set_active(hw::needsPerformance(displayAwake,voiceHeld||voiceFinishDeadline,hw::audio_busy(),(liveLink&&liveLink->active())||linkSession.active()||powerUpdate==hw::UpdateStage::Checking||powerUpdate==hw::UpdateStage::Downloading||powerUpdate==hw::UpdateStage::Ready));
    vTaskDelay(pdMS_TO_TICKS(displayAwake||voiceHeld||voiceFinishDeadline?20:100));
  }
}
