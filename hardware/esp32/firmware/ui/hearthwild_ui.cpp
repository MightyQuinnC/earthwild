#include "care_tween.hpp"
#include "../core/chapter_two.hpp"
#include "chapter_two_assets.hpp"
#include "../core/combat_rules.hpp"
#include "../runtime/town_layout.hpp"
#include "../runtime/town_routes.hpp"
#include "../runtime/town_rebuilding.hpp"
#include "../runtime/hero_travel_story.hpp"
#include "generated/town-assets.h"
#include "../runtime/hearth_residents.hpp"
#include "../runtime/link_breeding.hpp"
#include "../runtime/town_districts.hpp"
#include "../runtime/town_dialogue.hpp"
#include "../runtime/link_story.hpp"
#include "companion_motion.hpp"
#include "sky_light.hpp"
#include "../runtime/home_supplies.hpp"
#include "../runtime/item_catalog.hpp"
#include "../runtime/discovery_hints.hpp"
#include "hearthwild_ui.hpp"
#include "wifi_input_validation.hpp"
#include "generated/assets.h"
#include "generated/mood-assets.h"
#include "generated/player-assets.h"
#include "generated/nythera-assets.h"
#include "mounted_assets.hpp"
#include "silverdrop.hpp"
#include "level_progress.hpp"
#include "title_cover.hpp"
#include "lvgl.h"
#include "src/indev/lv_indev_private.h" // Pinned LVGL 9.3 gesture thresholds.
#include "src/core/lv_obj_event_private.h" // Pinned LVGL 9.3 hit-test payload.
#include <algorithm>
#include <cstdlib>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>
#include <type_traits>
#ifdef ESP_PLATFORM
#include "esp_attr.h"
#define HW_UI_PIXEL_CACHE EXT_RAM_BSS_ATTR
#else
#define HW_UI_PIXEL_CACHE
#endif

namespace hearthwild {
bool ui_pointer_held();
namespace {
#ifdef HW_SD_GRAPHICS
#include "sd-generated/home-room.inc"
#elif defined(HW_COMPACT_HOME)
#include "compact-home.inc"
#else
#include "generated/home-room.inc"
#endif
#ifdef HW_SD_GRAPHICS
#include "sd-generated/inn-art.inc"
#elif defined(HW_COMPACT_HOME)
#include "compact-inn.inc"
#else
#include "generated/inn-art.inc"
#endif
#ifdef HW_SD_GRAPHICS
#include "sd-generated/travelers.inc"
#else
#include "generated/travelers.inc"
#endif
#ifdef HW_SD_GRAPHICS
#include "sd-generated/homeExteriorImage.inc"
#else
#include "generated/homeExteriorImage.inc"
#endif
#ifdef HW_SD_GRAPHICS
#include "sd-generated/campSceneImage.inc"
#else
#include "generated/campSceneImage.inc"
#endif
#ifdef HW_SD_GRAPHICS
#include "sd-generated/worldSceneImage.inc"
#else
#include "generated/worldSceneImage.inc"
#endif
#ifdef HW_SD_GRAPHICS
#include "sd-generated/homeYardImage.inc"
#else
#include "generated/homeYardImage.inc"
#endif
#ifdef HW_SD_GRAPHICS
#include "sd-generated/scene-cache.inc"
#endif
constexpr int W = 368, H = 448, TOP = 64, BOTTOM = 378, SCENE_H = BOTTOM - TOP;
constexpr unsigned Ink = 0x172c32, Cream = 0xf7e6b5, Mint = 0xafd5b0, Dark = 0x203638;
enum class Panel {
  None,
  ChapterProject, ChapterPassenger, ChapterBase, ChapterStory, ChapterTransfer, ChapterNursery,
  HearthFriend, HearthGuide, Desk, BirthdayAlbum,
  Rename,
  Nearby,
  Care,
  Roster,
  Monster,
  Bag, BagItems,
  Book,
  Map,
  Directions,
  Settings,
  Clock,
  Wifi,
  Updates,
  CompatibilityList,
  PairChoose,
  Pair,
  Inheritance,
  Shop,
  Journal,
  Dialogue,
  Spells,
  Items,
  Travel,
  Games,
  Playtime, Eating,
  Berry,
  Memory,
  Diagnostics,
  Party,
  Event,
  Quest,
  Arena,
  Targets,
  Abilities,
  ReplaceSpell,
  Quests,
  FamilyTree,
  ColdStable,
  Birthday, BagActions, BagGive, BagDelete, MapInfo, StableKeeper, StableSelect, StableSwap, HomeKitchen, CookRecipe, Cookbook, Inn, Display, HomeChest, ChestAmount, ShopAmount, LarkMap, LarkConfirm, TravelerShow, BreedPreview, Eggs, Egg, EggBlessConfirm, Shrine, LinkQuest, LinkTeach, LinkHowTo, BreedingGifts, SpellDecision, SkillDetail, DexEntry, LevelUp, BattleRewards, WatchFace, Showcase, BoostInfo
};
enum class Icon {
  Pet,
  Roster,
  Bag,
  Book,
  Map,
  Tent,
  Compass,
  Gear,
  Talk,
  Hand,
  Exit,
  Food,
  Play,
  Moon,
  Heart,
  Wash,
  Star,
  Arrow,
  Location,
  Quests,
  Family,
  ActionA, BackB, Town, Accessories,
  Count
};
enum class Command {
  ChapterOpen, ChapterAction, ChapterBoard, ChapterPassenger, ChapterTrack, ChapterStoryNext, ChapterChoice, ChapterTransfer,
  LinkControl, LinkDigit, LinkScreen, GiftSelect, GiftOpen, HearthResidentTap,
  JournalChapter, BagCategory, LinkQuestAccept, LinkLearnStart, LinkLearnConfirm, LinkBuild, LinkLessonNext, LinkLessonReplay,
  BreedProceed, EggSelect, EggBless, EggBlessAccept, EggHatch, ShrineTap,
  Open,
  LinkOpen, DeveloperNearby,
  Close,
  SelectMonster,
  CareAction, PlaytimeStart,
  BagSelect, BagAction, BagTarget, BagQuantity, BagDiscard,
  Direction,
  Camp,
  Enter,
  TownTalk,
  TownInteract,
  TownExit, DistrictDoor, TownVisitorTap,
  TownTap, TownFurnitureTap, TownObjectTap, RenameStart, RenameSave, RenameKey, InnRest, InnService, DisplayAdjust, DisplaySave, DisplaySound, FriendGroom, IntroBack,
  StableService, StableChoose, StableSwapChoose,
  RecipeSelect, CookbookSelect, CookConfirm, ChestMode, ChestSelect, ChestQty, ChestConfirm,
  Party,
  Hibernate,
  CompatibilityOpen, CompatibilitySelect,
  PairChoose,
  Pair,
  Breed,
  SpellToggle,
  PassiveToggle,
  BreedConfirm,
  MapTown,
  MapCheckpoint,
  Zoom,
  MapScale,
  ClockChange,
  ClockSave,
  WifiConnect, WifiReconnect, WifiPasswordEdit, WifiScan, WifiChoose, WifiManual, WifiToggle, WifiSaved, WifiSavedSelect, WifiSavedConnect, WifiSavedPrefer, WifiSavedForget, WifiForgetConfirm, WifiPage,
  UpdateStorage,
  UpdateCheck,
  UpdateInstall, ArtworkRepair,
  Sound,
  ShopBuy, ShopQuantity, ShopConfirm, ShopMode, ShopSell, TravelerAccept, LarkPick, LarkConfirm,
  Challenge,
  Restore,
  VisitBreeder,
  BattleAttack,
  BattleSpell,
  BattleItem,
  BattleRun,
  BattleChoose,
  Recruit,
  Decline,
  PetTap,
  Intro,
  Journal,
  Notice,
  GameStart,
  GameCatch,
  GameCard,
  TestSteps,
  PartySlot,
  PartyRemove,
  Gift,
  InteractEvent,
  AcceptQuest,
  ClaimQuest,
  Arena, ArenaSelect,
  BattleTarget,
  Nearby,
  LearnSpell, SkillInspect, DexInspect,
  ReplaceSpell,
  WakeParty,
  AckRecruit,
  PetMenu,
  HomeTown,
  Navigate,
  Interact,
  Back,
  DailyHint,
  QuestTab,
  FamilyOpen,
  FamilyFocus,
  FamilyRoot,
  FamilyFirst,
  FamilyNext,
  FamilyWake,
  ColdFocus,
  ColdFirst,
  ColdNext,
  ColdWake,
  WifiBack,
  ResetGame,
  MonsterPage,
  OpeningChoice,
  TitleContinue, SpellKeep, SpellDump, LoadoutToggle, LoadoutSave,
  TextNext,
  GuideNorth,
  SetupStart,
  SetupBack,
  SetupNext,
  SetupCancel,
  SetupAdjust,
  SetupDst,
  SetupSound,
  SetupBirthdayDefault,
  SetupAvatar, SetupEdit,
  BirthdayOpen,
  BirthdayClose,
  BirthdayShare,
  HearthGate, HearthCottage, TownWreckTap, TownHallTap,
  BirthdayScroll, EncounterPause, LevelNext, LevelDismiss, BattleAuto, RideToggle, WatchFaceOpen, ShowcaseOpen, ShowcaseNext, BoostInfo, ArrowNavigate
};
enum class SetupStep : unsigned char { Wifi, Profile, Name, Date, Time, Zone, Dst, Sleep, Wake, Birthday, Sound, Ready };
enum class SetupField : unsigned char {
  Hour, Minute, Period, BedHour, BedMinute, BedPeriod, WakeHour, WakeMinute, WakePeriod,
  Year,
  Month,
  Day,
  Clock,
  Zone,
  Bed,
  Wake,
  BirthdayMonth,
  BirthdayDay
};
struct Binding {
  Command command;
  int a, b;
  Panel owner=Panel::None;
};
struct Position {
  int x, y;
};
struct MountedMotionLimit {int angle=80,minimumLift=-7,maximumLift=5;unsigned scaleMargin=3;};
struct MountedPlacement {lv_point_t delta{};MountedMotionLimit motion{};};
struct Context {
  State *s = nullptr;
  unsigned chapterArea=0,chapterStart=0,chapterNext=0,chapterTracked=0,chapterPassenger=kNoIndex,chapterTransferWorld=0;
  bool chapterMore=false,chapterReturning=false,chapterBoardConfirm=false;
  UiHooks hooks{};
  unsigned showcaseSlot=0;
  UiPlayerSettings clockCalendar{};bool clockCalendarValid=false,clockCalendarAttempted=false;
  std::uint64_t clockCalendarMinute=~std::uint64_t(0);std::uint32_t clockCalendarAttemptAt=0;
  lv_obj_t *watchTimeLabel=nullptr,*watchDateLabel=nullptr,*footerTimeLabel=nullptr,*footerDateLabel=nullptr;
  UiPerformance performance{};
  LevelProgress levels{};bool levelSkillsPage=false;
  unsigned renderGeneration=0;
  bool inputPending=false,ioBusy=false,pendingFromIo=false;
  bool gestureClaimed=false;lv_indev_t* gestureInput=nullptr;
  Binding pendingInput{};unsigned pendingGeneration=0;std::uint64_t pendingAt=0;
  std::uint32_t encounterTouchId=0,pendingEventId=0,battleTouchId=0,pendingBattleStartId=0,waitingBattleId=0;
  lv_obj_t* battleTimerLabel=nullptr;
  lv_obj_t* quantityLabel=nullptr;lv_obj_t* totalLabel=nullptr;
  lv_obj_t* batteryLayers[5]{};
  State observed{};
  bool observedValid = false, dirty = true;
  bool displayAwake = true;
  bool resetConfirm = false;
  bool restConfirm = false, overnightRest = false, bedtimeNoticed=false, innShortRestShown=false;
  unsigned restFadeAt = 0;
  unsigned guardianStoryId = 0, guardianStoryPage = 0;
  bool teamPetView = false, petPressMoved = false;
  bool petGestureLatched = false;
  lv_indev_t *petGestureInput = nullptr;
  bool homeTown = false, homeRoom=false, innRoom=false, stableVisit=false;
  lv_obj_t* innTimerLabel=nullptr;
  int stableService=0;EntityId stablePickup=0;
  unsigned recipeIndex=0,chestItem=0,chestQuantity=1;bool chestDeposit=true;Position houseReturn{5,4};
  lv_point_t petPressOrigin{};
  lv_obj_t *root = nullptr;
  lv_obj_t *scene = nullptr;
  lv_obj_t *petImage = nullptr;
  lv_obj_t *petImages[3]{};
  lv_obj_t *petTargets[3]{};
  lv_area_t petTouchBodies[3]{};
  lv_obj_t *petContactTarget=nullptr;
  lv_point_t petContactOrigin{};
  unsigned petContactGeneration=0;
  unsigned char petIndices[3]{}, petCount = 0;
  unsigned petScales[3]{};
  unsigned featureTransitionUntil=0,previousFeaturedSlot=0,sceneFadeUntil=0,walkingUntil=0;
  EntityId previewParentA=0,previewParentB=0;
  unsigned bagCategory=0,breedGiftTier=0;bool giftForLink=false;
  int previousWorldTile=-1;
  unsigned battleFxUntil=0,battleHurtAt=0,battleVictoryAt=0;
  unsigned developerTapAt=0,developerTapCount=0;bool developerNearby=false;
  unsigned char battleFx=0,battleFxSpell=kNoIndex,battleFxSpecies=kNoIndex;
  unsigned battleDamage=0;
  lv_obj_t *enemySprite=nullptr,*battleFxLayer=nullptr,*battleHurtFrame=nullptr;
  unsigned lastPetFrame = 0;
  lv_obj_t *wifiSsid = nullptr;
  lv_obj_t *wifiPassword = nullptr, *wifiStatus = nullptr;
  lv_obj_t *wifiErrorLabel=nullptr,*wifiKeyboard=nullptr;int wifiKeyboardY=0,wifiKeyboardHeight=0;
  lv_keyboard_mode_t wifiSsidMode=LV_KEYBOARD_MODE_TEXT_LOWER,wifiPasswordMode=LV_KEYBOARD_MODE_TEXT_LOWER,playerNameMode=LV_KEYBOARD_MODE_TEXT_LOWER;
  int32_t wifiSsidCursor=LV_TEXTAREA_CURSOR_LAST,wifiPasswordCursor=LV_TEXTAREA_CURSOR_LAST,playerNameCursor=LV_TEXTAREA_CURSOR_LAST;
  lv_obj_t* playerNameKeyboard=nullptr;
  lv_obj_t *artworkStatusLabel=nullptr;unsigned artworkStatusAt=0;
  char wifiName[33]{}, wifiSecret[65]{}, wifiError[80]{};
  unsigned wifiPage=0,wifiView=0,wifiSelected=0;
  bool wifiHidden=false,wifiSecured=false;UiWifiSaved wifiSaved{};UiWifiStatus wifiManagerStatus{};
  bool wifiPicking=false, wifiChosen=false, wifiTyping=false; UiWifiScan wifiScan{};
  bool wifiSubmitted = false, wifiEditingPassword = false, wifiSavedView=false, wifiUseManual=false;
  UiBattery battery{};
  std::uint32_t batteryAt=0;
  lv_obj_t* batteryLabel=nullptr;
  lv_obj_t* boostRow=nullptr,*boostIcons[4]{},*boostLabels[4]{};unsigned boostValues[4]{};bool boostWasSeen[4]{};
  lv_obj_t* stepHud[5]{},*mapDailyHud[5]{},*mapLifetimeHud[5]{};
  lv_obj_t* riderImage=nullptr;unsigned riderIndex=kNoIndex;EntityId renderedRide=0;
  lv_point_t riderAnchor{48,24},riderPivot{48,67};
  lv_obj_t* mountedImage=nullptr;const art::MountedSprite* mountedFrame=nullptr;
  MountedMotionLimit mountedMotion{};
  lv_obj_t* riderHit=nullptr;lv_area_t riderBodyHit{};
  lv_obj_t* locationSign=nullptr;lv_area_t locationSignArea{};
  unsigned wifiStatusAt = 0;
  lv_obj_t *wifiNextLabel = nullptr;
  bool setupActive = false, setupReturning = false, setupLoaded = false;
  SetupStep setupStep = SetupStep::Wifi;
  bool setupSingle=false;
  UiPlayerSettings setupDraft{};
  char setupError[112]{};
  lv_obj_t *playerNameInput = nullptr, *petNameInput=nullptr;
  lv_keyboard_mode_t petKeyboardMode=LV_KEYBOARD_MODE_TEXT_LOWER;
  int32_t petNameCursor=LV_TEXTAREA_CURSOR_LAST;
  EntityId renameId=0;char renameDraft[20]{},renameError[112]{};
  lv_obj_t *townAvatar=nullptr,*townFollowers[3]{},*townObjects[6]{};
  unsigned arrivalReadyAt=0;
  unsigned moveNotBefore=0;bool sleepSceneActive=false;
  UiPlayerSettings playerProfile{};
  bool profileLoaded = false;
  hw::BirthdayMemory birthdayMemory{};
  bool birthdayStored=false;
  std::uint64_t birthdayCount = 0, birthdayFingerprint = 0;
  std::uint32_t birthdayRows = 4, birthdayHeight = 400, birthdayOffset = 0,
                birthdayExportOffset = 0;
  bool birthdayValid = false, birthdayExport = false, birthdayAuto = false,
       birthdayRenderOk = false;
  bool birthdayAcknowledged = false;
  Panel birthdayReturn = Panel::Settings;
  lv_obj_t *birthdayViewport = nullptr, *birthdayCanvas = nullptr, *birthdayShareButton = nullptr;
  bool birthdayAckAttempted = false, birthdayDismissed = false;
  lv_obj_t *eventTimerLabel=nullptr;
  lv_obj_t *body = nullptr, *mapViewport = nullptr, *headerBar=nullptr, *footerBar=nullptr;
  int bodyScroll = 0, mapScrollX = 0, mapScrollY = 0;
  lv_point_t mapPress{}; int mapPanX=0,mapPanY=0; bool mapDragging=false;
  unsigned careBeforeFood=101,careBeforePlay=101,careBeforeBond=101;
  hw::CareTween careTween{};hw::CareValues gameCareBase{},gameCareGoal{};bool carePreview=false;
  lv_obj_t* careBars[4]{},*careLabels[4]{};unsigned careShown[4]{101,101,101,101};EntityId careHudId=0;unsigned careTick=0,talkUntil=0;
  lv_obj_t* bondClips[3][5]{};
  unsigned lastLinkBattleTurn=0;
  unsigned linkUiPage=0,linkRosterPage=0;char linkCode[4]{};
  bool linkSessionActive=false;unsigned char linkStatus=255;
  Panel panel = Panel::None;
  Panel renderedPanel = Panel::None;
  unsigned monsterInfoPage=0;
  struct Navigation { Panel panel; int scroll; unsigned char selected; bool team; };
  std::array<Navigation, 16> history{};
  unsigned historyCount = 0;
  bool completedQuests = false;
  unsigned char selected = 0, parentA = 0, parentB = 0;
  bool choosingMate = false, goodbyeReady = false;
  SpellMask spellMask = 0,loadoutMask=0;EntityId loadoutId=0;
  std::array<EntityId,kMaxMonsters> deferredOwners{};std::array<SpellMask,kMaxMonsters> deferredSpells{};std::array<bool,kMaxMonsters> deferredLoadouts{};std::array<unsigned char,kMaxMonsters> deferredGrowth{};
  unsigned char passiveMask = 0, actor = 0;
  unsigned char pendingItem = 3;
  unsigned bagItem = 0, bagQuantity = 1;
  bool shopSelling=false;unsigned shopItem=0,shopQuantity=1,larkDestination=0,travelerAt=0,travelerEventId=0;bool travelerCompleting=false;
  unsigned char pendingSpell = 0;
  unsigned inspectedSkill = 0;
  unsigned inspectedSpecies = 0;
  EntityId goodbyeId=0; unsigned goodbyeStart=0;char goodbyeError[112]{};
  bool titleDismissed=true,titleMusicStarted=false;
  unsigned openingRendered=0,openingAt=0,openingStart=0,openingNext=0;bool openingMore=false,openingChoices=false;char openingError[112]{};
  unsigned introPage=0;
  bool introShown = false, listening = false, noticeOpen = false, voiceNotice = false;
  bool edgeLayout=false,coverLayout=false,canvasConfigured=false;
  char voiceOverlay[120]{};unsigned voiceOverlayUntil=0;lv_obj_t* voiceOverlayLabel=nullptr;
  char noticeTitle[40]{}, noticeText[1024]{}, dialoguePageText[1024]{};
  unsigned noticeStart=0,noticeNext=0,storyStart=0,storyNext=0;
  bool noticeMore=false,storyMore=false;
  int clock = 480, bed = 22 * 60 + 30, wake = 6 * 60, mapScale = 48;
  unsigned arenaCup=0; bool arenaDetails=false;
  int town = -1, travelTown = 0;
  unsigned hearthArea=0;
  lv_obj_t* hearthGates[4]{};lv_obj_t* hearthCottages[2]{};lv_obj_t* townWreck=nullptr;lv_obj_t* townWreckImage=nullptr;lv_obj_t* townHall=nullptr;
  bool monsterDistrict=false, districtTransition=false;
  lv_obj_t* districtDoor=nullptr;lv_obj_t* districtVisitor=nullptr;
  int travelCell = 40;
  lv_obj_t* townGuardian=nullptr;lv_obj_t* hearthResidents[6]{};
  Position player{3, 6}, followers[3]{{3, 6}, {2, 6}, {1, 6}};
  Position path[49]{};
  enum class Arrival { None, Interact, ExitTown };
  Arrival arrival = Arrival::None;
  int pathCount = 0, pathCursor = 0, townFocus=-1;
  unsigned lastWalk = 0, lastAnimation = 0, jiggleUntil = 0, growthUntil = 0, growthStart = 0;
  unsigned char growthSpecies = 0, growthStage = 1;
  unsigned char growthMonster = 0;
  unsigned lastEventId = 0, dismissedEventId = 0;
  unsigned terminalBattleId = 0, terminalSince = 0;
  unsigned postBattleId=0,postPage=0,postTimerKind=0,postTimerId=0,postTimerAt=0;
  unsigned rewardGold=0,rewardXp=0,rewardItems[30]{},rewardSnapshot[30]{},rewardGoldSnapshot=0;
  bool rewardArena=false,rewardFirst=false;
  std::uint32_t journalReadReceipt = 0;
  unsigned journalPage = 0;
  unsigned settingsPage = 0;
  unsigned brightnessDraft=50,brightnessOriginal=50;bool displaySoundDraft=true;
  lv_obj_t* navigationDock=nullptr;lv_obj_t* navigationViewport=nullptr;std::array<lv_obj_t*,4> navigationButtons{};
  unsigned contentPages=1; int contentStride=1; lv_obj_t* pageLabel=nullptr;
  unsigned greetingUntil = 0;
  unsigned reactionUntil = 0;
  unsigned char reactionMonster = 0;
  UiPetExpression reaction = UiPetExpression::Neutral;
  EntityId familyRoot = 0, familyFocus = 0, familyAfter = 0, familyNext = 0;
  EntityId coldAfter = 0, coldNext = 0;
  std::array<EntityId, 8> familyIds{};
  std::array<EntityId, 4> coldIds{};
  unsigned familyIdCount = 0, coldCount = 0;
  bool familyMore = false, coldMore = false;
  Panel familyReturn = Panel::Monster;
  unsigned char guestSpecies = 0, guestStage = 1;
  int gameScore = 0, gameAttempts = 0, berryX = 0, berryY = 0, berryFloor = 180;
  lv_obj_t* berryObject=nullptr;
  EntityId eatingId=0; unsigned eatingAt=0,eatingPhase=0; bool eatingRefused=false; Panel eatingReturn=Panel::Care;
  unsigned parkLinkCount=0; std::array<unsigned,3> parkLinkValues{};
  unsigned playtimeAt=0;
  bool playtimeCompleting=false,playtimeElapsed=false;
  lv_timer_t* playtimeTimer=nullptr;
  std::array<lv_obj_t*,3> playtimeImages{};
  std::array<EntityId,3> playtimeParty{};
  unsigned gameFrame = 0, gameHideAt = 0;
  int memoryFirst = -1, memorySecond = -1;
  unsigned char memoryCards[8]{0, 1, 2, 3, 0, 1, 2, 3}, memoryMatched = 0;
  std::array<Binding, 512> bindings{};
  unsigned bindingCount = 0;
} g;
unsigned opening_phase(){return g.hooks.opening_phase?g.hooks.opening_phase():0;}
bool opening_active(){const auto phase=opening_phase();return g.s&&g.s->settings.setupComplete&&phase>=1&&phase<=8;}
bool opening_cinematic(){return opening_active()&&opening_phase()!=4;}

// Compact code-native pixel icons. Each row is a 16-bit mask. Art sprites use
// approved raster masters; menu symbols remain crisp at an exact 2x scale.
const unsigned short glyphs[][16] = {
    {0, 0, 0x03c0, 0x0660, 0x0c30, 0x1818, 0x300c, 0x6246, 0x6246, 0x6006, 0x6006, 0x318c, 0x1c38,
     0x0ff0, 0, 0},
    {0, 0x0660, 0x0ff0, 0x0ff0, 0x0660, 0, 0x1998, 0x3ffc, 0x3ffc, 0x1998, 0x0660, 0x0ff0, 0x1ff8,
     0x1ff8, 0, 0},
    {0, 0x03c0, 0x0660, 0x0660, 0x1ff8, 0x300c, 0x300c, 0x324c, 0x324c, 0x33cc, 0x300c, 0x300c,
     0x1ff8, 0, 0, 0},
    // Bestiary: closed book, spine, page edge, and slime cover.
    {0, 0x1ff8, 0x2804, 0x2804, 0x2844, 0x29e4, 0x2ad4, 0x2b34, 0x29e4, 0x2804, 0x2804, 0x3ffc,
     0x2004, 0x3ffc, 0x1ff8, 0},
    // Earth globe: round coast and two distinct land masses.
    {0, 0x03c0, 0x0c30, 0x1e38, 0x3e74, 0x4e7a, 0x473a, 0x4332, 0x4192, 0x41a2, 0x4182, 0x211c,
     0x1218, 0x0c30, 0x03c0, 0},
    // Pitched triangular tent with a central opening.
    {0x0100, 0x0380, 0x0380, 0x03c0, 0x06c0, 0x06e0, 0x0d70, 0x0d30, 0x1ab8, 0x1a9c, 0x344c, 0x344e, 0x6426, 0x6827, 0xffff, 0xffff},
    {0, 0x0180, 0x03c0, 0x07e0, 0x0180, 0x0180, 0x2184, 0x6186, 0xffff, 0x6186, 0x2184, 0x0180,
     0x0180, 0x07e0, 0x03c0, 0x0180},
    // Conventional settings cog: broad flat teeth and a clear circular hub.
    {0x03c0, 0x03c0, 0x3bdc, 0x3ffc, 0x3ffc, 0x1ff8, 0xfc3f, 0xfc3f, 0xfc3f, 0xfc3f, 0x1ff8, 0x3ffc, 0x3ffc, 0x3bdc, 0x03c0, 0x03c0},
    {0, 0, 0x3ffc, 0x6006, 0x4002, 0x4992, 0x4992, 0x4002, 0x6006, 0x3ffc, 0x0600, 0x0c00, 0x1800,
     0, 0, 0},
    {0, 0, 0x0180, 0x0180, 0x0180, 0x0198, 0x01bc, 0x1ffe, 0x3ffe, 0x3ffe, 0x1ffe, 0x0ffc, 0x07f8,
     0, 0, 0},
    {0, 0, 0x3ff0, 0x2010, 0x2010, 0x2010, 0x2010, 0x219e, 0x20ff, 0x219e, 0x2010, 0x2010, 0x3ff0,
     0, 0, 0},
    // Steak: irregular cut with a hollow bone and inner marbling.
    {0,0x07e0,0x1ff8,0x300c,0x6c06,0x5202,0x5202,0x4c02,0x4006,0x610c,0x3228,0x1c70,0x07c0,0,0,0},
    // Game controller: D-pad on the left, action buttons on the right.
    {0,0,0x1ff8,0x2004,0x4002,0x4882,0x5c22,0x4882,0x4012,0x43c2,0x4422,0x4812,0x700e,0,0,0},
    {0, 0x0700, 0x0e00, 0x1c00, 0x3800, 0x3000, 0x7000, 0x7000, 0x7006, 0x700e, 0x381c, 0x3c3c,
     0x1ff8, 0x0ff0, 0x03c0, 0},
    {0, 0, 0x1c38, 0x3e7c, 0x7ffe, 0x7ffe, 0x7ffe, 0x3ffc, 0x1ff8, 0x0ff0, 0x07e0, 0x03c0, 0x0180,
     0, 0, 0},
    // Bath tub with a faucet and two feet.
    {0,0x0e00,0x1100,0x1100,0x1000,0x1000,0x7ffe,0x4002,0x4002,0x2004,0x2004,0x1ff8,0x0810,0x0810,0,0},
    {0, 0x0180, 0x0180, 0x03c0, 0x03c0, 0xffff, 0x7ffe, 0x3ffc, 0x1ff8, 0x1ff8, 0x3c3c, 0x381c,
     0x700e, 0x6006, 0, 0},
    {0, 0, 0x0180, 0x03c0, 0x07e0, 0x0ff0, 0x1ff8, 0x3ffc, 0x0180, 0x0180, 0x0180, 0x0180, 0x0180,
     0, 0, 0},
    // Hollow location pin; its bottom point is pixel (7, 15).
    {0x07c0, 0x1ff0, 0x3ff8, 0x7c7c, 0x783c, 0x783c, 0x7c7c, 0x3ff8, 0x3ff8, 0x1ff0, 0x0fe0, 0x0fe0,
     0x07c0, 0x0380, 0x0380, 0x0100},
    // Sealed envelope for ongoing town quests.
    {0, 0, 0x7ffe, 0x6006, 0x500a, 0x4812, 0x4422, 0x4242, 0x4182, 0x4182, 0x4242, 0x4422, 0x4812,
     0x7ffe, 0, 0},
    // Two parent records join one growing family branch.
    {0, 0x781e, 0x4812, 0x4812, 0x781e, 0x1008, 0x1008, 0x1ff8, 0x0180, 0x0180, 0x07e0, 0x0420,
     0x0420, 0x0420, 0x07e0, 0},
    {0x0,0x7e0,0x7e0,0x1e78,0x1e78,0x1e78,0x1e78,0x1ff8,0x1ff8,0x1e78,0x1e78,0x1e78,0x1e78,0x1e78,0x1e78,0x0},
    {0x0,0x1fe0,0x1fe0,0x1e78,0x1e78,0x1e78,0x1e78,0x1fe0,0x1fe0,0x1e78,0x1e78,0x1e78,0x1e78,0x1fe0,0x1fe0,0x0},
    {0,0,0x0600,0x0f00,0x0f00,0x1f8c,0x3fde,0x3fde,0x3ffe,0x36da,0x36da,0x3ffe,0x36da,0x36da,0x3ffe,0},
    {0,0,0,0,0,0x3c3c,0x4242,0x8181,0x8181,0x8181,0x4242,0x3c3c,0,0,0,0}};

struct IconAsset {
  unsigned char data[16 * 16 * 4]{};
  lv_image_dsc_t d{};
};
// CPU-rendered icon pixels/descriptors need no internal/DMA allocation.
HW_UI_PIXEL_CACHE IconAsset icons[static_cast<int>(Icon::Count)];
HW_UI_PIXEL_CACHE IconAsset directionIcons[4];
HW_UI_PIXEL_CACHE IconAsset bondHearts[2];
#undef HW_UI_PIXEL_CACHE
// Missing optional artwork must not erase a detailed frame already in use.
// A newly created empty image stays invisible, leaving names/hit areas usable.
void safe_image_source(lv_obj_t* image,const void* source){
  if(source&&lv_image_src_get_type(source)==LV_IMAGE_SRC_VARIABLE){const auto* d=static_cast<const lv_image_dsc_t*>(source);if(!d->header.w||!d->header.h||!d->data||!d->data_size)source=nullptr;}
  if(!source){
    if(!lv_image_get_src(image))lv_obj_add_flag(image,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_HIDDEN|LV_OBJ_FLAG_USER_4));
    return;
  }
  lv_image_set_src(image,source);
  if(lv_obj_has_flag(image,LV_OBJ_FLAG_USER_4))lv_obj_remove_flag(image,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_HIDDEN|LV_OBJ_FLAG_USER_4));
}
lv_obj_t *avatar_picture(lv_obj_t *parent, unsigned avatar, int x, int y, int width) {
  auto *image = lv_image_create(parent);
  safe_image_source(image, art::player(avatar == 1 ? 1 : 0));
  lv_image_set_pivot(image, 0, 0);
  lv_image_set_scale(image, width * 256 / art::player_frame_width);
  lv_image_set_antialias(image, false);
  lv_obj_set_pos(image, x, y);
  lv_obj_remove_flag(image, LV_OBJ_FLAG_CLICKABLE);
  return image;
}

void init_icons() {
  for (unsigned n = 0; n < static_cast<unsigned>(Icon::Count); ++n) {
    auto &a = icons[n];
    for (int y = 0; y < 16; ++y)
      for (int x = 0; x < 16; ++x) {
        auto p = (y * 16 + x) * 4;
        unsigned color = Cream;
        if (n == static_cast<unsigned>(Icon::Location)) {
          const auto filled = [&](int px, int py) {
            return px >= 0 && px < 16 && py >= 0 && py < 16 && (glyphs[n][py] & (1u << (15 - px)));
          };
          const bool edge =
              !filled(x - 1, y) || !filled(x + 1, y) || !filled(x, y - 1) || !filled(x, y + 1);
          color = edge ? Ink : 0xef8278;
        }
        a.data[p] = color & 0xff;
        a.data[p + 1] = (color >> 8) & 0xff;
        a.data[p + 2] = color >> 16;
        a.data[p + 3] = (glyphs[n][y] & (1u << (15 - x))) ? 255 : 0;
      }
    a.d.header.magic = LV_IMAGE_HEADER_MAGIC;
    a.d.header.cf = LV_COLOR_FORMAT_ARGB8888;
    a.d.header.w = 16;
    a.d.header.h = 16;
    a.d.header.stride = 64;
    a.d.data = a.data;
    a.d.data_size = sizeof(a.data);
  }
  for(unsigned mode=0;mode<2;++mode){auto& a=bondHearts[mode];a.d=icons[static_cast<unsigned>(Icon::Heart)].d;a.d.data=a.data;
    const auto filled=[](int x,int y){return x>=0&&x<16&&y>=0&&y<16&&(glyphs[static_cast<unsigned>(Icon::Heart)][y]&(1u<<(15-x)));};
    for(int y=0;y<16;++y)for(int x=0;x<16;++x){const unsigned q=(y*16+x)*4;const bool edge=filled(x,y)&&(!filled(x-1,y)||!filled(x+1,y)||!filled(x,y-1)||!filled(x,y+1));const unsigned color=mode?0xef91ad:edge?Cream:Dark;a.data[q]=color&255;a.data[q+1]=(color>>8)&255;a.data[q+2]=color>>16;a.data[q+3]=filled(x,y)?(mode||edge?255:180):0;}
  }
  // Keep the existing menu compass silhouette and its exact pixel grid. Only
  // its palette changes with the saved heading; no rotated/resampled arrows.
  for (unsigned direction = 0; direction < 4; ++direction) {
    auto &a = directionIcons[direction];
    const auto &base = icons[static_cast<int>(Icon::Compass)];
    a.d = base.d;
    a.d.data = a.data;
    for (int y = 0; y < 16; ++y)
      for (int x = 0; x < 16; ++x) {
        const int dx = x * 2 - 15, dy = y * 2 - 16;
        const unsigned arm = std::abs(dx) > std::abs(dy) ? (dx > 0 ? 1 : 3) : (dy > 0 ? 2 : 0);
        const unsigned color = arm == direction ? 0xffd36e : 0x6d806a;
        const auto p = (y * 16 + x) * 4;
        a.data[p] = color & 0xff;
        a.data[p + 1] = (color >> 8) & 0xff;
        a.data[p + 2] = color >> 16;
        a.data[p + 3] = base.data[p + 3];
      }
  }
}
std::uint64_t ui_microseconds(){return g.hooks.monotonic_us?g.hooks.monotonic_us():std::uint64_t(lv_tick_get())*1000;}
void high_water(std::uint32_t& value,std::uint64_t elapsed){value=std::max(value,static_cast<std::uint32_t>(std::min<std::uint64_t>(elapsed,0xffffffffu)));}
struct RenderTiming {std::uint64_t start=ui_microseconds();~RenderTiming(){high_water(g.performance.maxRenderUs,ui_microseconds()-start);}};
void command(Command, int, int);
bool navigation_surface();
bool panel_content_paged();
void draw_navigation();
void refresh_navigation();
bool navigation_command(Command,int,int);
int map_view_height();
bool safe_navigation_command(Command c,int a){
 if(!g.s||!g.displayAwake||g.setupActive||opening_active()||g.s->battle.phase!=BattlePhase::None||g.s->event.type!=EncounterType::None||g.s->pendingRecruitId||g.growthUntil||g.levels.count||g.resetConfirm||g.restConfirm)return false;
 switch(c){
 case Command::Navigate:return a>=0&&a<=4;
 case Command::ArrowNavigate:case Command::MonsterPage:case Command::ShowcaseNext:case Command::ShowcaseOpen:case Command::WatchFaceOpen:
 case Command::WifiPage:case Command::QuestTab:case Command::JournalChapter:return true;
 case Command::Open:{const auto panel=static_cast<Panel>(a);return panel==Panel::Bag||panel==Panel::Book||panel==Panel::Map||panel==Panel::Settings||panel==Panel::Quests||panel==Panel::Roster||panel==Panel::Monster||panel==Panel::MapInfo||panel==Panel::Journal||panel==Panel::HearthGuide||panel==Panel::Cookbook||panel==Panel::BirthdayAlbum||panel==Panel::BoostInfo||panel==Panel::Diagnostics||panel==Panel::Abilities;}
 case Command::Back:case Command::Close:return g.panel!=Panel::None&&g.panel!=Panel::Eating&&g.panel!=Panel::Playtime&&g.panel!=Panel::Display&&g.panel!=Panel::Nearby&&g.panel!=Panel::TravelerShow&&g.panel!=Panel::LarkMap&&g.panel!=Panel::LevelUp&&g.panel!=Panel::BattleRewards&&g.panel!=Panel::Birthday;
 case Command::TextNext:return panel_content_paged()&&g.contentPages>1;
 default:return false;
 }
}
void input_command(Command c,int a=0,int b=0,Panel owner=g.panel){
 if(g.ioBusy&&!safe_navigation_command(c,a))return;
 if(!g.hooks.responsive_input&&!g.ioBusy){command(c,a,b);return;}
 if(g.inputPending)return; // One accepted action; no double-buy/queued stale taps.
 g.pendingEventId=owner==Panel::Event?g.s->event.id:0;
 g.pendingBattleStartId=(c==Command::BattleChoose||c==Command::Interact)&&owner==Panel::None&&g.waitingBattleId==g.s->battle.id?g.waitingBattleId:0;
 g.pendingFromIo=g.ioBusy;g.pendingInput={c,a,b,owner};g.pendingGeneration=g.renderGeneration;g.pendingAt=ui_microseconds();g.inputPending=true;
}
unsigned compatibility_score(unsigned,unsigned);
void leave_opening_room();
void battle_screen_contact(lv_event_t*){
 // Device-level contact includes the scene, status cards, blank areas and margins.
 // It only queues intent; game/clock/storage remain on the gameplay task.
 if(g.s&&g.displayAwake&&g.panel==Panel::None&&g.renderedPanel==Panel::None&&g.waitingBattleId==g.s->battle.id&&g.s->battle.phase==BattlePhase::Waiting&&g.s->elapsedSecond<g.s->battle.autoAtSecond&&!needsReplacement(*g.s))g.battleTouchId=g.s->battle.id;
}
void encounter_contact(lv_event_t*) {
 if(!g.ioBusy&&g.s&&g.panel==Panel::None&&g.renderedPanel==Panel::None&&g.waitingBattleId==g.s->battle.id&&g.s->battle.phase==BattlePhase::Waiting&&g.s->elapsedSecond<g.s->battle.autoAtSecond&&!needsReplacement(*g.s))g.battleTouchId=g.s->battle.id;
 if(!g.ioBusy&&g.s&&g.panel==Panel::Event&&g.renderedPanel==Panel::Event&&g.s->event.type!=EncounterType::None&&g.s->interactUntilSecond&&g.s->elapsedSecond<g.s->interactUntilSecond)
  g.encounterTouchId=g.s->event.id;
}
bool claim_gesture(lv_indev_t* input){
 if(!input||g.ioBusy||(g.gestureClaimed&&g.gestureInput==input))return false;
 g.gestureClaimed=true;g.gestureInput=input;g.inputPending=false;
 g.pendingEventId=g.pendingBattleStartId=0;
 lv_indev_wait_release(input);return true;
}
void pet_contact(lv_event_t* e){
 auto* target=static_cast<lv_obj_t*>(lv_event_get_current_target(e));
 if(lv_event_get_code(e)==LV_EVENT_PRESS_LOST){if(g.petContactTarget==target)g.petContactTarget=nullptr;return;}
 if(auto* input=lv_event_get_indev(e)){g.petContactTarget=target;g.petContactGeneration=g.renderGeneration;lv_indev_get_point(input,&g.petContactOrigin);}
}
void event(lv_event_t *e) {
  const auto started=ui_microseconds();
  if(g.ioBusy){const auto* binding=static_cast<const Binding*>(lv_event_get_user_data(e));if(!binding||!safe_navigation_command(binding->command,binding->a))return;}
  if(lv_event_get_code(e)==LV_EVENT_CLICKED&&g.gestureClaimed&&lv_event_get_indev(e)==g.gestureInput)return;
  if(g.panel==Panel::Map&&g.mapDragging&&lv_event_get_code(e)==LV_EVENT_CLICKED){
    auto* target=static_cast<lv_obj_t*>(lv_event_get_current_target(e));
    if(g.mapViewport&&lv_obj_get_parent(lv_obj_get_parent(target))==g.mapViewport)return;
  }
  if (lv_event_get_code(e) != LV_EVENT_CLICKED && lv_event_get_code(e) != LV_EVENT_PRESSED)
    return;
  // Keep a contact on its original action instead of retargeting a neighbor.
  // Press-lock still permits parent scrolling; clicks outside the original
  // target's visual bounds (plus its existing hit slop) are cancelled.
  if(lv_event_get_code(e)==LV_EVENT_CLICKED){
    if(auto* input=lv_event_get_indev(e)){
      auto* target=static_cast<lv_obj_t*>(lv_event_get_current_target(e));
      lv_point_t point;lv_indev_get_point(input,&point);
      const auto* binding=static_cast<const Binding*>(lv_event_get_user_data(e));
      if(binding->command==Command::PetTap&&g.petContactTarget==target&&g.petContactGeneration==g.renderGeneration){
        // A focus transition can move the complete pair after first contact.
        // Keep that captured companion, while still cancelling a finger drag.
        if(std::abs(point.x-g.petContactOrigin.x)>24||std::abs(point.y-g.petContactOrigin.y)>24)return;
      }else{
        lv_area_t area;lv_obj_get_click_area(target,&area);
        lv_obj_get_transformed_area(target,&area,LV_OBJ_POINT_TRANSFORM_FLAG_RECURSIVE);
        if(point.x<area.x1||point.x>area.x2||point.y<area.y1||point.y>area.y2)return;
      }
    }
  }
  const auto b = *static_cast<Binding *>(lv_event_get_user_data(e));
  if (lv_event_get_code(e) == LV_EVENT_CLICKED && g.teamPetView && g.petPressMoved &&
      (g.panel == Panel::Care || g.panel == Panel::Monster))
    return;
  if(lv_obj_has_state(static_cast<lv_obj_t*>(lv_event_get_current_target(e)),LV_STATE_DISABLED))return;
  input_command(b.command,b.a,b.b,b.owner);
  high_water(g.performance.maxCallbackUs,ui_microseconds()-started);
}
void pet_press_guard(lv_event_t *e) {
  if (!g.teamPetView || (g.panel != Panel::Care && g.panel != Panel::Monster))
    return;
  if (g.petGestureLatched) {
    g.petPressMoved = true;
    return;
  }
  auto *input = lv_event_get_indev(e);
  if (!input)
    return;
  lv_point_t point;
  lv_indev_get_point(input, &point);
  if (lv_event_get_code(e) == LV_EVENT_PRESSED) {
    g.petPressOrigin = point;
    g.petPressMoved = false;
  } else if (std::abs(point.x - g.petPressOrigin.x) > 24 ||
             std::abs(point.y - g.petPressOrigin.y) > 24)
    g.petPressMoved = true;
}
void bind(lv_obj_t *obj, Command c, int a = 0, int b = 0,
          lv_event_code_t eventCode = LV_EVENT_CLICKED) {
  if (g.bindingCount >= g.bindings.size())
    return;
  lv_obj_add_flag(obj,LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_flag(obj,LV_OBJ_FLAG_PRESS_LOCK);
  auto *p = &g.bindings[g.bindingCount++];
  *p = {c, a, b,g.panel};
  lv_obj_add_event_cb(obj, encounter_contact, LV_EVENT_PRESSED, nullptr);
  if(c==Command::PetTap){lv_obj_add_event_cb(obj,pet_contact,LV_EVENT_PRESSED,nullptr);lv_obj_add_event_cb(obj,pet_contact,LV_EVENT_PRESS_LOST,nullptr);}
  lv_obj_add_event_cb(obj, event, eventCode, p);
}
lv_obj_t *box(lv_obj_t *parent, int x, int y, int w, int h, unsigned color, int radius = 0) {
  auto *o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);
  lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(o, radius, 0);
  // Decorative panels, bars and notification dots must not steal button taps.
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);lv_obj_remove_flag(o,LV_OBJ_FLAG_CLICKABLE);
  return o;
}
lv_obj_t *label(lv_obj_t *parent, const char *text, int x, int y, int width,
                unsigned color = Cream) {
  auto *l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_pos(l, x, y);
  lv_obj_set_width(l, width);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
  return l;
}
// Bitmap fonts do not support vector stroke styles. Draw a one-pixel black
// glyph halo explicitly; every layer stays transparent and non-interactive.
lv_obj_t* hud_label(lv_obj_t* parent,const char* text,int x,int y,int width,lv_text_align_t align=LV_TEXT_ALIGN_LEFT){
  // Landscape fades must never dim essential information along with the art.
  if(g.scene&&parent==g.scene){parent=g.root;y+=TOP;}
  static const int offsets[5][2]={{-1,0},{1,0},{0,-1},{0,1},{0,0}};lv_obj_t* foreground=nullptr;
  lv_point_t measured{};lv_text_get_size(&measured,text,&lv_font_montserrat_18,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
  const auto* font=measured.x>width?&lv_font_montserrat_14:&lv_font_montserrat_18;
  for(unsigned i=0;i<5;++i){auto* line=label(parent,text,x+offsets[i][0],y+offsets[i][1],width,i==4?0xffffff:0x000000);
    lv_obj_set_style_text_font(line,font,0);lv_obj_set_style_text_align(line,align,0);
    lv_obj_set_style_bg_opa(line,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(line,0,0);lv_obj_set_style_shadow_width(line,0,0);
    lv_obj_remove_flag(line,LV_OBJ_FLAG_CLICKABLE);if(i==4)foreground=line;
  }
  return foreground;
}
void dot(lv_obj_t *parent, int x, int y) { box(parent, x, y, 7, 7, 0xf07475, 4); }
#include "boost_hud.inc"
EntityId preferred_ride(){return g.hooks.ride_monster?g.hooks.ride_monster():0;}
unsigned current_ride(){
  if(!g.s||g.s->world.inTown||g.homeTown||g.homeRoom||g.innRoom||g.s->world.camp)return kNoIndex;
  return rideCarrierForTile(*g.s,g.s->world.x,g.s->world.y,preferred_ride());
}
bool must_keep_riding(){return g.s&&!g.s->world.inTown&&!g.s->world.camp&&!atHome(*g.s)&&(g.s->chapter.region?chapterTileSkill(g.s->chapter.region,g.s->world.x,g.s->world.y):tileRideSkill(g.s->world.x,g.s->world.y));}
const char* travel_block_reason(unsigned x,unsigned y){
 const auto need=g.s->chapter.region?chapterTileSkill(g.s->chapter.region,x,y):tileRideSkill(x,y);
 if(need&unsigned(RideSkill::Climb))return "These rocky paths need Climb. Catch an Abacrab and choose Ride; any age can carry you. No breeding or Link is needed.";
 if(need&unsigned(RideSkill::Surf))return "Open water needs Surf. Bring an awake, healthy Surf companion in your party and ride across.";
 if(need&unsigned(RideSkill::Dune))return "The desert needs Dune. Bring an awake, healthy Dune companion in your party.";
 if(need&unsigned(RideSkill::Mire))return "The toxic wastes need Mire. Bring an awake, healthy Mire companion in your party.";
 return g.s->chapter.region?"Help the previous settlement to open the next route.":"This route is not open yet. Ask the townspeople about the next lantern.";
}
lv_obj_t *button(lv_obj_t *p, const char *text, int x, int y, int w, int h, Command c, int a = 0,
                 int b = 0, bool attention = false) {
  auto *o = box(p, x, y, w, h, 0x314d4c, 5);
  lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_ext_click_area(o,w>=44&&h>=36?4:0);
  lv_obj_set_style_border_color(o, lv_color_hex(0x72927a), 0);
  lv_obj_set_style_border_width(o, 1, 0);
  lv_obj_set_style_bg_color(o, lv_color_hex(0x557760), LV_STATE_PRESSED);
  auto *l = label(o, text, 4, 0, w - 8);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(l);
  bind(o, c, a, b);
  lv_obj_add_event_cb(o, pet_press_guard, LV_EVENT_PRESSED, nullptr);
  lv_obj_add_event_cb(o, pet_press_guard, LV_EVENT_PRESSING, nullptr);
  lv_obj_add_event_cb(o, pet_press_guard, LV_EVENT_RELEASED, nullptr);
  if (attention)
    dot(o, w - 12, 4);
  return o;
}
lv_obj_t *icon_button(lv_obj_t *p, Icon icon, int x, int y, Command c, int a = 0, int b = 0,
                      bool attention = false) {
  auto *o = button(p, "", x, y, 84, 44, c, a, b, attention);
  auto *im = lv_image_create(o);
  safe_image_source(im, &icons[static_cast<int>(icon)].d);
  lv_image_set_scale(im, 512);
  lv_obj_center(im);
  return o;
}
bool corner_contains(int corner,int width,int height,int x,int y){
  if(x<0||y<0||x>=width||y>=height)return false;
  if(corner&1){x=width-1-x;}
  if(corner&2){y=height-1-y;}
  const int radius=std::min(36,std::min(width-1,height-1));
  const int dx=radius-x,dy=radius-y;
  return x>=radius||y>=radius||dx*dx+dy*dy<=radius*radius;
}
void corner_button_event(lv_event_t* e){
  auto* obj=static_cast<lv_obj_t*>(lv_event_get_target(e));
  const int corner=int(reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(e)))-1;
  lv_area_t area{};lv_obj_get_coords(obj,&area);const int w=lv_area_get_width(&area),h=lv_area_get_height(&area);
  if(lv_event_get_code(e)==LV_EVENT_HIT_TEST){auto* hit=lv_event_get_hit_test_info(e);if(hit&&hit->res)hit->res=corner_contains(corner,w,h,hit->point->x-area.x1,hit->point->y-area.y1);return;}
  if(lv_event_get_code(e)!=LV_EVENT_DRAW_MAIN)return;
  // Pixel-aligned quarter circle; only the outside corner is curved.
  static const int curve[9][2]={{0,52},{1,42},{4,32},{9,23},{15,15},{23,9},{32,4},{42,1},{52,0}};
  const int radius=std::min(36,std::min(w-1,h-1));
  lv_point_precise_t points[12]={{lv_value_precise_t(w-1),0},{lv_value_precise_t(w-1),lv_value_precise_t(h-1)},{0,lv_value_precise_t(h-1)},{0,lv_value_precise_t(radius)}};
  for(unsigned i=1;i<9;++i)points[3+i]={lv_value_precise_t(curve[i][0]*radius/52),lv_value_precise_t(curve[i][1]*radius/52)};
  for(auto& point:points){if(corner&1)point.x=w-1-point.x;if(corner&2)point.y=h-1-point.y;point.x+=area.x1;point.y+=area.y1;}
  auto* layer=lv_event_get_layer(e);
  lv_draw_rect_dsc_t fill;lv_draw_rect_dsc_init(&fill);fill.bg_color=lv_obj_get_style_bg_color(obj,0);fill.bg_opa=LV_OPA_COVER;
  // Opaque pixel rows avoid diagonal triangle seams on transformed displays.
  for(int row=0;row<h;++row){const int cy=(corner&2)?h-1-row:row;
    const int inset=cy<radius?radius-static_cast<int>(std::sqrt(radius*radius-(radius-cy)*(radius-cy))):0;
    lv_area_t span{area.x1+((corner&1)?0:inset),area.y1+row,area.x2-((corner&1)?inset:0),area.y1+row};
    lv_draw_rect(layer,&fill,&span);
  }
  lv_draw_line_dsc_t border;lv_draw_line_dsc_init(&border);border.color=lv_obj_get_style_border_color(obj,0);border.width=1;
  for(unsigned i=0;i<12;++i){border.p1=points[i];border.p2=points[(i+1)%12];lv_draw_line(layer,&border);}
}
void curve_corner_button(lv_obj_t* target,int corner){
  // The root already clips the fill to the glass's outer curve. Keep native
  // solid/pressed fills and draw just the matching outside border here.
  lv_obj_set_style_bg_opa(target,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(target,0,0);lv_obj_set_style_radius(target,0,0);
  lv_obj_add_flag(target,LV_OBJ_FLAG_ADV_HITTEST);
  lv_obj_add_event_cb(target,corner_button_event,LV_EVENT_DRAW_MAIN,reinterpret_cast<void*>(std::uintptr_t(corner+1)));
  lv_obj_add_event_cb(target,corner_button_event,LV_EVENT_HIT_TEST,reinterpret_cast<void*>(std::uintptr_t(corner+1)));
}
void star_badges(lv_obj_t *parent, unsigned count, int x, int y, int size = 12) {
  for (unsigned i = 0; i < std::min(5u, count); ++i) {
    auto *star = lv_image_create(parent);
    safe_image_source(star, &icons[static_cast<int>(Icon::Star)].d);
    lv_image_set_scale(star, size * 256 / 16);
    lv_image_set_antialias(star, false);
    lv_obj_set_pos(star, x + i * (size + 2) + (size - 16) / 2, y + (size - 16) / 2);
    lv_obj_remove_flag(star, LV_OBJ_FLAG_CLICKABLE);
  }
}
void spell_metadata(unsigned spell, char *out, std::size_t capacity) {
  const auto &definition = spellDefinition(spell);
  const char *effect = definition.effect == SpellEffect::Damage      ? "Damage"
                       : definition.effect == SpellEffect::Heal      ? "Heal"
                       : definition.effect == SpellEffect::PartyHeal ? "Heal all"
                       : definition.effect == SpellEffect::Shield    ? "Shield"
                       : definition.effect == SpellEffect::Poison ? "Poison"
                       : definition.effect == SpellEffect::Chill ? "Chill"
                       : definition.effect == SpellEffect::Rally ? "Rally"
                       : definition.effect == SpellEffect::Drain ? "Drain"
                                                                     : "Sleep";
  std::snprintf(out, capacity, "%s %u  MP %u", effect,
                definition.effect == SpellEffect::Sleep ? definition.duration : definition.power,
                definition.mpCost);
}
lv_obj_t *spell_card(lv_obj_t *p, const char *name, const char *detail, unsigned spell, int x,
                     int y, int width, Command c, bool attention = false, int selection = -1) {
  auto *card = button(p, name, x, y, width, 68, c, selection < 0 ? spell : selection, 0, attention);
  auto *title = lv_obj_get_child(card, 0);
  lv_obj_align(title, LV_ALIGN_TOP_LEFT, 4, 4);
  lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
  auto *metadata = label(card, detail, 4, 25, width - 8);
  lv_obj_align(metadata, LV_ALIGN_TOP_LEFT, 4, 25);
  lv_obj_set_style_text_align(metadata, LV_TEXT_ALIGN_CENTER, 0);
  const auto stars = spellDefinition(spell).stars;
  star_badges(card, stars, (width - (stars * 14 - 2)) / 2, 48);
  return card;
}
void direction_button(lv_obj_t *parent) {
  auto *target = icon_button(parent, Icon::Compass, 281, 7, Command::Open,
                             static_cast<int>(Panel::Directions));
  safe_image_source(lv_obj_get_child(target, -1), &directionIcons[g.s->world.direction % 4].d);
}
lv_obj_t *picture(lv_obj_t *parent, unsigned char species, int stage, int x, int y, int size,
                  bool silhouette = false, int pose = 0, bool moodFrame = false,unsigned sex=1) {
  if (species >= kSpeciesCount)
    species = 0;
  auto *image = lv_image_create(parent);
  const auto* source=species>=22?art::chapterTwoMonster(species,stage,moodFrame?std::min(4u,unsigned(pose)):0):species==kSilverdrop?art::silverdrop(stage,moodFrame?static_cast<art::Mood>(pose):art::Mood::Happy):species==20?art::nythera(stage,sex,moodFrame?static_cast<art::Mood>(pose):art::Mood::Happy):moodFrame ? art::monster_mood(kSpecies[species].id, stage, static_cast<art::Mood>(pose)) : art::monster(kSpecies[species].id, stage, pose);
  if(!source)source=species==kSilverdrop?art::silverdrop(stage,art::Mood::Happy):species==20?art::nythera(stage,sex,art::Mood::Happy):art::monster(kSpecies[species].id,stage,0);
  safe_image_source(image,source);
  lv_image_set_antialias(image,false);
  lv_image_set_scale(image, size * 256 / 96);
  lv_obj_set_pos(image, x + (size - 96) / 2, y + (size - 96) / 2);
  if (silhouette) {
    lv_obj_set_style_image_recolor(image, lv_color_hex(0x536161), 0);
    lv_obj_set_style_image_recolor_opa(image, LV_OPA_COVER, 0);
  }
  return image;
}
// Expressions are real per-species artwork, never floating text or body distortion.
art::Mood companion_mood(unsigned index) {
  const auto& m=g.s->monsters[index];
  if(!m.hp)return art::Mood::KnockedOut;
  if(m.sleeping||m.hibernating)return art::Mood::Sleeping;
  if(g.reactionMonster==index&&g.reactionUntil>lv_tick_get())return static_cast<art::Mood>(g.reaction);
  if(m.hp*4<stats(m).hp||m.bond<15)return art::Mood::Sad;
  if(m.hunger>=85||m.playNeed>=90||m.cleanliness<15)return art::Mood::Angry;
  if(m.hunger>=75||m.playNeed>=80||m.bond<30)return art::Mood::Sad;
  if(m.hunger>=60||m.playNeed>=60||m.cleanliness<=25||m.bond<45)return art::Mood::NotHappy;
  return art::Mood::Happy;
}
lv_obj_t* egg_picture(lv_obj_t* parent,int x,int y,int size,bool perfect=false){
 auto* image=box(parent,x,y,size,size,0);lv_obj_set_style_bg_opa(image,LV_OPA_TRANSP,0);lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);
 const int unit=std::max(1,size/16);const char* rows[]={"      XXXX      ","     XCCCCX     ","    XCCCCCCX    ","    XCCMMCCX    ","   XCCCMMCCCX   ","   XCCCCCCCCX   ","  XCCCCCCCCCCX  ","  XCCMMCCCCCCX  "," XCCCMMCCCCCCCX "," XCCCCCCCCMMCCX "," XCCCCCCCCMMCCX "," XCCCCCCCCCCCCX ","  XCCCCCCCCCCX  ","   XCCCCCCCCX   ","    XXXXXXXX    "};
 for(int row=0;row<15;++row)for(int col=0;col<16;++col){char pixel=rows[row][col];if(pixel!=' ')box(image,col*unit,row*unit,unit,unit,pixel=='X'?(perfect?0x9c6822:0x5a6757):pixel=='M'?(perfect?0xfff6bd:0x83b799):(perfect?0xf4c748:0xf9e8bb));}
 if(perfect){
  for(unsigned n=0;n<3;++n){const int sx=(n==0?1:n==1?12:13)*unit,sy=(n==0?3:n==1?1:12)*unit;
   auto* sparkle=box(image,sx,sy,3*unit,3*unit,0);lv_obj_set_style_bg_opa(sparkle,LV_OPA_TRANSP,0);lv_obj_remove_flag(sparkle,LV_OBJ_FLAG_CLICKABLE);
   box(sparkle,unit,0,unit,3*unit,0xfff8ce);box(sparkle,0,unit,3*unit,unit,0xfff8ce);
   lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,sparkle);lv_anim_set_values(&a,100,255);lv_anim_set_duration(&a,500+n*120);lv_anim_set_playback_duration(&a,500);lv_anim_set_delay(&a,n*170);lv_anim_set_repeat_count(&a,LV_ANIM_REPEAT_INFINITE);lv_anim_set_exec_cb(&a,[](void* object,int32_t value){lv_obj_set_style_opa(static_cast<lv_obj_t*>(object),value,0);});lv_anim_start(&a);
  }
 }
 return image;
}
lv_obj_t* companion_picture(lv_obj_t* p,unsigned index,int x,int y,int size){
 const auto& m=g.s->monsters[index];
 if(isEgg(m))return egg_picture(p,x,y,size,perfectIVs(m));
 return picture(p,m.species,m.stage,x,y,size,false,static_cast<int>(companion_mood(index)),true,m.sex);
}
lv_obj_t* recorded_picture(lv_obj_t* parent,const FamilyNode& record,int x,int y,int size){
 for(unsigned i=0;i<g.s->monsterCount;++i)if(g.s->monsters[i].id==record.id)return companion_picture(parent,i,x,y,size);
 const bool ko=g.hooks.monster_knocked_out&&g.hooks.monster_knocked_out(record.id);
 return picture(parent,record.species,record.stage,x,y,size,false,ko?static_cast<int>(art::Mood::KnockedOut):0,ko,record.sex);
}
void cue(UiCue c, unsigned char species = 0) {
  if (g.displayAwake && g.hooks.cue && g.s->settings.soundEnabled)
    g.hooks.cue(c, species);
}
Result dispatch(Action a) {
  auto r = g.hooks.dispatch ? g.hooks.dispatch(a) : act(*g.s, a);
  hw_ui_result(r);
  if (!r)
    cue(UiCue::Error);
  g.dirty = true;
  return r;
}
bool any_battle() { return g.s->battle.phase != BattlePhase::None; }
bool finished_wild() {
  const auto &b = g.s->battle;
  return !b.guardian && !b.arena &&
         (b.phase == BattlePhase::Won || b.phase == BattlePhase::Lost ||
          b.phase == BattlePhase::Fled || b.phase == BattlePhase::EnemyFled);
}
int pending_recruit() {
  if (!g.s->pendingRecruitId)
    return -1;
  for (unsigned i = 0; i < g.s->monsterCount; ++i)
    if (g.s->monsters[i].id == g.s->pendingRecruitId)
      return i;
  return -1;
}
enum CareNotice : unsigned { Hungry=1, WantsPlay=2, NeedsWash=4, NeedsBond=8, PendingSpell=16 };
unsigned care_notices(const Monster& m){
 if(m.hibernating)return 0;
 if(!m.hp||m.sleeping)return (m.pendingSpells||m.activeCount>kEquippedSpellLimit)?PendingSpell:0;
 bool party=false;for(unsigned slot=0;slot<g.s->partyCount;++slot)party|=&g.s->monsters[g.s->party[slot]]==&m;
 return (m.hunger>=60?Hungry:0u)|(m.playNeed>=60?WantsPlay:0u)|
        (m.cleanliness<=25&&g.innRoom&&party?NeedsWash:0u)|(m.bond<25&&m.playsToday<3?NeedsBond:0u)|((m.pendingSpells||m.activeCount>kEquippedSpellLimit)?PendingSpell:0u);
}
bool stable_needs_care() {
 for(unsigned i=0;i<g.s->monsterCount;++i)if(care_notices(g.s->monsters[i]))return true;
 return false;
}
bool needs_care() {for(unsigned i=0;i<g.s->partyCount;++i)if(care_notices(g.s->monsters[g.s->party[i]]))return true;return false;}
void track_pet(lv_obj_t *image, unsigned index) {
  if (g.petCount < 3) {
    g.petScales[g.petCount]=lv_image_get_scale_x(image);
    g.petImages[g.petCount] = image;
    g.petIndices[g.petCount++] = index;
  }
}
std::uint32_t journal_receipt() {
  // Hash the Journal's bounded content, never the moving clock, needs, or save
  // CRC. A town that still needs help is not an unread notice after it is read.
  std::uint32_t hash = 2166136261u;
  bool content = false;
  const auto byte = [&](unsigned char value) { hash = (hash ^ value) * 16777619u; };
  const auto number = [&](std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i)
      byte(static_cast<unsigned char>(value >> (i * 8)));
  };
  if(g.hooks.learned_hints){const auto notes=g.hooks.learned_hints()&(((1ull<<46)-1)|(1ull<<49));if(notes)content=true;for(unsigned i=0;i<8;++i)byte(notes>>(i*8));}
  number(g.s->knownRecipeHints);if(g.s->knownRecipeHints)content=true;
  number(g.s->chapter.recipeHints);number(g.s->chapter.partsFound);number(g.s->chapter.repairStage);if(g.s->chapter.recipeHints||g.s->chapter.repairAccepted)content=true;
  byte(1); // Receipt format version, independent of the game save ABI.
  for (unsigned t = 0; t < 3; ++t) {
    byte(g.s->world.townDiscovered[t]);
    if (g.s->world.townDiscovered[t]) {
      content = true;
      byte(g.s->world.townRestored[t]);
    }
  }
  const auto count = std::min<unsigned>(g.s->reportCount, 5);
  byte(count);
  for (unsigned i = 0; i < count; ++i) {
    content = true;
    const auto &report = g.s->reports[i];
    for (unsigned c = 0; c < sizeof(report.text) && report.text[c]; ++c)
      byte(static_cast<unsigned char>(report.text[c]));
    byte(0);
    number(report.battleId);
    byte(report.outcome);
  }
  // The five-entry log can contain identical repeatable-quest messages. These
  // persisted event stamps distinguish a new claim after the log is full.
  if (count)
    for (const auto &quest : g.s->quests) {
      number(quest.completions);
      number(quest.completions ? quest.lastClaimDay : 0);
    }
  return content ? (hash ? hash : 1) : 0;
}
bool journal_attention() {
  const auto receipt = journal_receipt();
  return receipt && receipt != g.journalReadReceipt;
}
bool bag_attention() {
  return false; // Journal notifications belong to the envelope hub.
}
void read_journal() {
  const auto receipt = journal_receipt();
  if (receipt == g.journalReadReceipt)
    return;
  g.journalReadReceipt = receipt;
  if (g.hooks.journal_mark_read)
    g.hooks.journal_mark_read(receipt);
}
bool quest_attention(int town) {
  if (town < 0 || town > 2 || !g.s->world.guardianDefeated[town])
    return false;
  const auto &q = g.s->quests[town];
  return q.accepted || questRepeatAvailable(*g.s, town);
}
bool quest_log_attention() {return journal_attention();}
const char *town_names[] = {"Lanternford", "Copperbell", "Mossmarket"};
// Existing town milestones change what neighbors have learned; no new quest
// flags, inventions, travel routes, or save mutations are introduced by dialogue.
const char *town_story(unsigned town) {
  static const char *before[] = {
      "Mallow used to win every lantern-festival match. It still calls itself champion. Fern says someone ought to give it a proper challenge. Take the east passage to Festival Grove.",
      "Ticktock kept the workshop running when the makers left. Now it checks everyone's work, including Neri's. You'll find our self-appointed master beyond the east passage, in Makers' Yard.",
      "Ruckus made its name guarding the dock. These days every delivery becomes a strength contest. Iona could use a little peace. Take the east passage to the waterfront; you'll hear it first."};
  static const char *listening[] = {
      "Mallow finally met its match. It insists the lantern ceremony needs a rematch next year. Fern has already started planning; first we need to repair the town.",
      "Ticktock admitted your team was adequate. From Ticktock, that's practically applause. Neri needs supplies to reopen the workshop with room for everyone.",
      "Ruckus is telling everyone about your match. The dock needs repairs before its next grand event. Iona has persuaded it to carry beams instead of challengers."};
  static const char *together[] = {
      "Fern runs the lantern festival again. Mallow introduces itself as founding champion. An old festival sketch shows a matching lantern in Gondwanaland; Copperbell may know more.",
      "The workshop is busy again. Ticktock signs its work in enormous letters; Neri signs beside them. Ask Neri about the instruments when you have a companion from a new family.",
      "The dock is open and Ruckus has an audience again. Orrin found an old skyship log among the cargo. Its route beyond the clouds is incomplete, but the name Gondwanaland is clear."};
  return !g.s->world.guardianDefeated[town] ? before[town]
         : !g.s->world.townRestored[town]   ? listening[town]
                                            : together[town];
}
const char *passive_names[] = {"Stoutheart", "Fleetfoot", "Kindle", "Kindheart", "Ironhide", "Fierce", "Deep Well", "Focus"};
const char *stage_name(unsigned char n) { return n == 1 ? "Baby" : n == 2 ? "Young" : "Adult"; }
const Monster *selected() {
  return g.selected < g.s->monsterCount ? &g.s->monsters[g.selected] : nullptr;
}
bool resident_in_party(unsigned index){for(unsigned i=0;i<g.s->partyCount;++i)if(g.s->party[i]==index)return true;return false;}
bool chapter_base_stable(){return g.s&&g.s->chapter.region&&chapterAtBase(*g.s)&&g.stableVisit;}
bool local_resident(unsigned i){return chapterResidentLocal(*g.s,i);}
bool at_stable(){return g.stableVisit&&((g.homeTown&&!g.homeRoom&&atHome(*g.s))||chapterAtBase(*g.s));}
bool at_desk(){return g.homeRoom&&g.homeTown&&atHome(*g.s)&&std::abs(g.player.x-5)+std::abs(g.player.y-2)<=1;}
void end_link_session(){
  if(g.hooks.link_action){g.hooks.link_action(unsigned(hw::LinkOp::End),0);g.linkSessionActive=false;g.dirty=true;return;}
  if((g.linkSessionActive||(g.hooks.nearby_enabled&&g.hooks.nearby_enabled()))&&g.hooks.nearby_enable)g.hooks.nearby_enable(false);
  g.linkSessionActive=false;g.greetingUntil=0;g.dirty=true;
}
void start_link_session(){
  if(g.hooks.link_action){g.linkUiPage=0;g.linkCode[0]=0;g.linkRosterPage=0;g.dirty=true;return;}
  if(g.panel!=Panel::Nearby)return;
  if(!g.hooks.nearby_enable||!g.hooks.nearby_enabled){cue(UiCue::Error);return;}
  g.hooks.nearby_enable(true);g.linkSessionActive=g.hooks.nearby_enabled();g.linkStatus=255;g.dirty=true;
}
void open(Panel p) {
  if(p==Panel::Shop&&g.panel!=Panel::Shop&&g.panel!=Panel::ShopAmount)g.shopSelling=false;
  if((g.s->battle.phase==BattlePhase::Waiting||g.s->battle.phase==BattlePhase::Manual)&&g.s->battle.arena&&(p==Panel::Items||p==Panel::Targets)){cue(UiCue::Error);return;}
  if(p==Panel::Bag&&g.panel!=Panel::Bag)g.bagCategory=0;
  if(p==Panel::Map&&g.panel!=Panel::Map){g.mapViewport=nullptr;g.mapScrollX=std::max(0,std::min(9*g.mapScale-W,int(g.s->world.x)*g.mapScale+g.mapScale/2-W/2));g.mapScrollY=std::max(0,std::min(9*g.mapScale-map_view_height(),int(g.s->world.y)*g.mapScale+g.mapScale/2-map_view_height()/2));}
  if(p==Panel::Shop&&g.s->event.type==EncounterType::Merchant&&g.s->interactUntilSecond){const auto result=dispatch({ActionKind::EngageEvent});if(!result){hw_ui_notice("Encounter",result.message);return;}}

  if(p==Panel::Display&&g.panel!=Panel::Display){g.brightnessOriginal=g.hooks.display_brightness?g.hooks.display_brightness():50;g.brightnessDraft=g.brightnessOriginal;g.displaySoundDraft=g.s->settings.soundEnabled;}
  if(g.panel==Panel::Birthday&&p!=Panel::Birthday)return;
  if((p==Panel::HearthFriend||p==Panel::HearthGuide)&&(!g.homeTown||g.homeRoom))return;
  if(p==Panel::Nearby&&!(g.hooks.link_owned&&g.hooks.link_owned())&&!g.developerNearby)return;
  if((p==Panel::HomeKitchen||p==Panel::CookRecipe||p==Panel::HomeChest||p==Panel::ChestAmount )&&!g.homeRoom&&!g.innRoom&&!(g.s->chapter.region&&chapterAtBase(*g.s))){cue(UiCue::Error);return;}
  if((p==Panel::Book||p==Panel::DexEntry||p==Panel::Desk||p==Panel::BirthdayAlbum||p==Panel::Cookbook)&&!at_desk()){cue(UiCue::Error);return;}
  if((p==Panel::Roster||p==Panel::ColdStable||p==Panel::Party||p==Panel::StableKeeper||p==Panel::StableSelect||p==Panel::StableSwap)&&!at_stable()){cue(UiCue::Error);return;}
  if(g.panel==Panel::Nearby&&p!=Panel::Nearby)end_link_session();
  if (g.panel != p) {
    if (g.historyCount == g.history.size()) {
      for (unsigned i = 1; i < g.historyCount; ++i) g.history[i - 1] = g.history[i];
      --g.historyCount;
    }
    g.history[g.historyCount++] = {g.panel, g.body ? lv_obj_get_scroll_y(g.body) : 0,
                                  g.selected, g.teamPetView};
    g.bodyScroll = 0;
  }
  if(p==Panel::Monster&&g.panel!=Panel::Monster)g.monsterInfoPage=0;
  g.panel = p;
  if (p == Panel::Journal)
    read_journal();
  g.dirty = true;
}
void close() {
  if(g.panel==Panel::Display&&g.hooks.set_display_brightness)g.hooks.set_display_brightness(g.brightnessOriginal,false);
  if(g.linkSessionActive||g.panel==Panel::Nearby)end_link_session();
  g.stableVisit=false;
  g.chapterBoardConfirm=false;
  g.historyCount = 0;
  g.panel = Panel::None;
  g.noticeOpen = false;
  g.restConfirm = false;
  g.resetConfirm = false;
  g.dirty = true;
}
lv_obj_t *sheet(const char *name) {
  auto *outer = box(g.root, 8, TOP + 6, W - 16, SCENE_H - 12, Ink, 7);
  lv_obj_set_style_border_width(outer, 2, 0);
  lv_obj_set_style_border_color(outer, lv_color_hex(0x7a9a83), 0);
  const bool carePage=g.panel==Panel::Care||g.panel==Panel::Eating||g.panel==Panel::Games||g.panel==Panel::Berry||g.panel==Panel::Memory||g.panel==Panel::Playtime;
  auto* caption=label(outer,carePage?"":name,12,10,g.panel==Panel::Dialogue?320:270);
  if(g.panel==Panel::Dialogue){lv_obj_set_style_text_font(caption,&lv_font_montserrat_18,0);lv_label_set_long_mode(caption,LV_LABEL_LONG_DOT);box(outer,12,41,W-48,1,0x7a9a83);}
  if (g.panel == Panel::Monster && g.monsterInfoPage!=2)
    label(outer, "0 - 100", 204, 10, 84, Mint);
  if (g.panel == Panel::Roster || g.panel == Panel::ColdStable) {
    const bool cold = g.panel == Panel::ColdStable;
    auto *tab = button(outer, "", 236, 3, 52, 40, Command::Open,
                       static_cast<int>(cold ? Panel::Roster : Panel::ColdStable));
    auto *symbol = lv_image_create(tab);
    safe_image_source(symbol, &icons[static_cast<int>(cold ? Icon::Roster : Icon::Moon)].d);
    lv_obj_center(symbol);
  }
  lv_obj_update_layout(outer);
  const int gutter=g.panel==Panel::Dialogue?12:8,bodyTop=g.panel==Panel::Dialogue?54:(g.panel==Panel::Nearby||carePage)?8:43;
  auto *body = box(outer, gutter, bodyTop, lv_obj_get_content_width(outer) - 2 * gutter,
                   lv_obj_get_content_height(outer) - bodyTop - gutter, Ink);
  // Fixed sheets page by gesture; only explicit map/list viewports can pan.
  lv_obj_add_flag(body, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_scroll_dir(body, LV_DIR_NONE);
  lv_obj_set_scrollbar_mode(body, LV_SCROLLBAR_MODE_OFF);
  g.body = body;
  return body;
}
bool party_sleeping();
void refresh_watch_face();
bool showcase_command(Command,int,int);
bool showcase_available();
void draw_side_tabs(){
  for(unsigned i=0;i<2;++i){auto* tab=box(g.root,W-16,i?302:120,16,30,Ink,4);lv_obj_set_style_border_width(tab,1,0);lv_obj_set_style_border_color(tab,lv_color_hex(0x7a9a83),0);auto* glyph=label(tab,i?"B":"A",0,6,16,Cream);lv_obj_set_style_text_font(glyph,&lv_font_montserrat_14,0);lv_obj_set_style_text_align(glyph,LV_TEXT_ALIGN_CENTER,0);lv_obj_remove_flag(tab,LV_OBJ_FLAG_CLICKABLE);lv_obj_remove_flag(glyph,LV_OBJ_FLAG_CLICKABLE);}
}
void draw_bars() {
  auto *top = box(g.root, 0, 0, W, TOP, Ink);g.headerBar=top;
  icon_button(top, Icon::Pet, 5, 4, Command::Navigate, 0, 0, needs_care());
  icon_button(top, Icon::Bag, 97, 4, Command::Navigate, 1, 0, bag_attention());
  icon_button(top, Icon::Quests, 189, 4, Command::Navigate, 2, 0, quest_log_attention());
  icon_button(top, Icon::Gear, 281, 4, Command::Navigate, 3, 0,
              g.hooks.update_available && g.hooks.update_available());
  for(unsigned i=0;i<lv_obj_get_child_count(top);++i){
    auto* target=lv_obj_get_child(top,i);
    if(g.edgeLayout){const int x[]={20,120,186,252},width[]={96,62,62,96};lv_obj_set_pos(target,x[i],14);lv_obj_set_size(target,width[i],50);if(i==0||i==3)curve_corner_button(target,(i==3?1:0));}
    else lv_obj_set_height(target,56);
    for(unsigned j=0;j<lv_obj_get_child_count(target);++j) {
      auto* child=lv_obj_get_child(target,j);
      if(lv_obj_get_width(child)>10){lv_obj_center(child);if(g.edgeLayout&&(i==0||i==3))lv_obj_set_style_translate_x(child,i==0?5:-5,0);}
      else if(g.edgeLayout&&lv_obj_get_width(child)==7)lv_obj_set_pos(child,i==3?12:lv_obj_get_width(target)-18,14);
    }
  }
  if(party_sleeping())for(unsigned i=0;i<3;++i)lv_obj_add_state(lv_obj_get_child(top,i),LV_STATE_DISABLED);
  if(navigation_surface())return;
  auto *bottom = box(g.root, 0, BOTTOM, W, H - BOTTOM, Ink);g.footerBar=bottom;
  auto *clock = icon_button(bottom, Icon::Compass, 5, 7, Command::WatchFaceOpen);
  auto *tent = icon_button(bottom, Icon::Tent, 97, 7, Command::Camp, !g.s->world.camp);
  icon_button(bottom, Icon::Map, 189, 7, Command::Navigate, 4);
  auto *showcase = icon_button(bottom, Icon::Pet, 281, 7, Command::ShowcaseOpen);
  if(party_sleeping())lv_obj_add_state(lv_obj_get_child(bottom,2),LV_STATE_DISABLED);
  for(unsigned i=0;i<lv_obj_get_child_count(bottom);++i){
    auto* target=lv_obj_get_child(bottom,i);
    if(g.edgeLayout){const int x[]={20,120,186,252},width[]={96,62,62,96};lv_obj_set_pos(target,x[i],0);lv_obj_set_size(target,width[i],56);if(i==0||i==3)curve_corner_button(target,2+(i==3?1:0));}
    else {lv_obj_set_y(target,4);lv_obj_set_height(target,56);}
    for(unsigned j=0;j<lv_obj_get_child_count(target);++j){auto* child=lv_obj_get_child(target,j);if(lv_obj_get_width(child)>10){if(g.edgeLayout&&(i==0||i==3)&&lv_obj_check_type(child,&lv_image_class))lv_image_set_scale(child,640);lv_obj_center(child);if(g.edgeLayout&&(i==0||i==3))lv_obj_set_style_translate_x(child,i==0?5:-5,0);}}
  }
  const bool campAllowed = !party_sleeping() && !g.homeTown && !g.s->world.inTown &&
      currentTown(*g.s) < 0 && !any_battle() &&
      g.s->event.type == EncounterType::None && !g.s->pendingRecruitId &&
      (g.s->world.camp || canPitchCamp(*g.s));
  if (!campAllowed) {
    // Explicitly dim the icon as well as its container; image children have
    // their own opacity styles and must not look like an enabled action.
    lv_obj_remove_flag(tent, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(tent, lv_color_hex(0x424747), LV_STATE_DISABLED);
    lv_obj_set_style_border_color(tent, lv_color_hex(0x626767), LV_STATE_DISABLED);
    auto *image = lv_obj_get_child(tent, 1);
    if (image) lv_obj_set_style_image_opa(image, LV_OPA_40, 0);
  }
  const bool previewAllowed=showcase_available();
  for(auto* target:{campAllowed?nullptr:tent,previewAllowed?nullptr:clock,previewAllowed&&g.s->partyCount?nullptr:showcase})if(target){lv_obj_add_state(target,LV_STATE_DISABLED);lv_obj_set_style_opa(target,LV_OPA_40,LV_STATE_DISABLED);}
  // Readable time and date replace the old on-screen A key. The physical A
  // and B hints live on the right edge, without intercepting any touch.
  lv_obj_clean(clock);
  g.footerTimeLabel=label(clock,"",0,7,lv_obj_get_width(clock),Cream);
  g.footerDateLabel=label(clock,"",0,30,lv_obj_get_width(clock),Mint);
  for(auto* text:{g.footerTimeLabel,g.footerDateLabel}){lv_obj_set_style_text_font(text,&lv_font_montserrat_14,0);lv_obj_set_style_text_align(text,LV_TEXT_ALIGN_CENTER,0);}
  refresh_watch_face();
  if(g.panel==Panel::LevelUp||g.growthUntil){for(unsigned i=0;i<lv_obj_get_child_count(top);++i)lv_obj_add_state(lv_obj_get_child(top,i),LV_STATE_DISABLED);lv_obj_add_state(tent,LV_STATE_DISABLED);lv_obj_add_state(lv_obj_get_child(bottom,2),LV_STATE_DISABLED);}
  if (g.s->world.camp && campAllowed)
    lv_obj_set_style_border_color(tent, lv_color_hex(Cream), 0);
}
void tile(lv_obj_t *p, const char *category, int index, int x, int y, int size) {
  auto *d = art::tile(category, index);
  if (!d)
    return;
  auto *im = lv_image_create(p);
  safe_image_source(im, d);
  lv_image_set_scale(im, size * 256 / 48);
  lv_obj_set_pos(im, x + (size - 48) / 2, y + (size - 48) / 2);
}
const char* chapter_species_flavor(unsigned);
bool chapter_ui_command(Command,int,int);
void draw_chapter_scene();
void draw_chapter_panel(lv_obj_t*);
void chapter_search_button();
// Central lookup for enterable overworld locations. Future cave, mountain,
 // dungeon and ruin entrances should register here and in the A-entry dispatcher.
const char *enterable_location_name(const State &state) {
  if(state.chapter.region){if(chapterAtBase(state))return state.chapter.region==1?"Wayfarer Landing":"Lanternwake Landing";const unsigned area=chapterAreaAt(state,state.world.x,state.world.y);return area<5?chapterArea(state.chapter.branch,area).name:nullptr;}
  if (atHome(state)) return "The Hearth";
  const int town = currentTown(state);
  return town >= 0 ? town_names[town] : nullptr;
}
#include "adventure_scene.inc"
void draw_world() {
 if(g.s->chapter.region){draw_chapter_scene();return;}
 scenery(g.scene,SCENE_H);
 draw_companions();
 const auto* location=enterable_location_name(*g.s);
 if(location){
  if(current_ride()!=kNoIndex){
   // Mounted heads can rise through the former centered name plank. Keep the
   // same wooden-sign identity in a clear side area, including rear mounts.
   lv_point_t size{};lv_text_get_size(&size,location,&lv_font_montserrat_14,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
   const int width=std::max(96,std::min(140,int(size.x)+24));
   const int town=currentTown(*g.s);const bool waiting=town>=0&&!g.s->world.guardianDefeated[town]&&!boost_hud_visible();
   const int height=waiting?50:26;lv_area_t area{8,TOP+28,8+width-1,TOP+28+height-1};bool placed=false;
   for(int y=TOP+28;y<=TOP+132&&!placed;y+=8)for(const int x:{8,W-width-8}){
    lv_area_t candidate{x,y,x+width-1,y+height-1};if(!companion_overlay_clear(candidate,6))continue;area=candidate;placed=true;break;
   }
   g.locationSignArea=area;auto* sign=box(g.root,area.x1,area.y1,width,26,0x614631,3);g.locationSign=sign;
   lv_obj_set_style_border_width(sign,1,0);lv_obj_set_style_border_color(sign,lv_color_hex(0xb39560),0);
   box(sign,4,10,3,3,0xc8ab6c,1);box(sign,width-8,10,3,3,0xc8ab6c,1);
   const auto first=lv_obj_get_child_count(sign);hud_label(sign,location,10,4,width-20,LV_TEXT_ALIGN_CENTER);
   for(unsigned i=0;i<5;++i)lv_obj_set_style_text_font(lv_obj_get_child(sign,first+i),&lv_font_montserrat_14,0);
   if(waiting){const auto first=lv_obj_get_child_count(g.root);hud_label(g.root,"Waiting for light",area.x1,area.y1+30,width,LV_TEXT_ALIGN_CENTER);for(unsigned i=0;i<5;++i)lv_obj_set_style_text_font(lv_obj_get_child(g.root,first+i),&lv_font_montserrat_14,0);}
  }else{
   lv_point_t size{};lv_text_get_size(&size,location,&lv_font_montserrat_18,0,0,LV_COORD_MAX,LV_TEXT_FLAG_NONE);
   const int width=std::max(112,std::min(W-32,int(size.x)+32));
   auto* sign=box(g.root,(W-width)/2,TOP+(atHome(*g.s)&&!boost_hud_visible()?28:54),width,34,0x614631,3);
   lv_obj_set_style_border_width(sign,1,0);lv_obj_set_style_border_color(sign,lv_color_hex(0xb39560),0);
   box(sign,4,12,3,3,0xc8ab6c,1);box(sign,width-8,12,3,3,0xc8ab6c,1);
   hud_label(sign,location,10,5,width-20,LV_TEXT_ALIGN_CENTER);
  }
 }
 const char* directions[]={"North","East","South","West"};
 char heading[32];std::snprintf(heading,sizeof(heading),"%s  %u,%u",directions[g.s->world.direction%4],g.s->world.x,g.s->world.y);hud_label(g.scene,heading,W-128,SCENE_H-45,120);
 char steps[40];std::snprintf(steps,sizeof(steps),"Steps %llu",static_cast<unsigned long long>(g.hooks.daily_steps?g.hooks.daily_steps():g.s->totalSteps));
 const unsigned first=lv_obj_get_child_count(g.root);hud_label(g.scene,steps,8,SCENE_H-45,168);for(unsigned i=0;i<5;++i)g.stepHud[i]=lv_obj_get_child(g.root,first+i);
 const int cell=g.s->world.y*9+g.s->world.x;
 if(g.previousWorldTile!=cell){if(g.previousWorldTile>=0)g.walkingUntil=lv_tick_get()+1600;g.previousWorldTile=cell;}
}
void draw_camp(){scenery(g.scene,SCENE_H,true);draw_companions(true);}
bool party_sleeping(){
  if(!g.s||!g.s->partyCount||any_battle())return false;
  for(unsigned i=0;i<g.s->partyCount;++i)if(!g.s->monsters[g.s->party[i]].sleeping)return false;
  return true;
}
void slide_object(lv_obj_t* object,int x,int y,unsigned duration=85){
  if(!object)return;
  lv_obj_update_layout(object);
  lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,object);lv_anim_set_duration(&a,duration);
  lv_anim_set_values(&a,lv_obj_get_x(object),x);lv_anim_set_exec_cb(&a,[](void* p,int32_t v){lv_obj_set_x(static_cast<lv_obj_t*>(p),v);});lv_anim_start(&a);
  lv_anim_set_values(&a,lv_obj_get_y(object),y);lv_anim_set_exec_cb(&a,[](void* p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});lv_anim_start(&a);
}
void town_decoration(lv_obj_t* parent){for(unsigned i=0;i<lv_obj_get_child_count(parent);++i){auto* child=lv_obj_get_child(parent,i);lv_obj_remove_flag(child,LV_OBJ_FLAG_CLICKABLE);town_decoration(child);}}
void town_actor_outline(lv_obj_t* image){
 if(!image||!lv_obj_check_type(image,&lv_image_class)){return;}
 lv_obj_update_layout(image);auto* parent=lv_obj_get_parent(image);lv_point_t pivot;lv_image_get_pivot(image,&pivot);
 const int x=lv_obj_get_x(image),y=lv_obj_get_y(image);
 for(const auto offset:{Position{-2,0},Position{2,0},Position{0,-2},Position{0,2}}){
  auto* edge=lv_image_create(parent);safe_image_source(edge,lv_image_get_src(image));lv_image_set_pivot(edge,pivot.x,pivot.y);lv_image_set_scale_x(edge,lv_image_get_scale_x(image));lv_image_set_scale_y(edge,lv_image_get_scale_y(image));lv_image_set_antialias(edge,false);lv_obj_set_pos(edge,x+offset.x,y+offset.y);lv_obj_set_style_image_recolor(edge,lv_color_hex(0xffefbe),0);lv_obj_set_style_image_recolor_opa(edge,LV_OPA_COVER,0);lv_obj_remove_flag(edge,LV_OBJ_FLAG_CLICKABLE);
 }
 lv_obj_move_foreground(image);
}
void town_reaction(unsigned index){
  if(index>6)return;
  auto* object=index==6?g.townGuardian:g.townObjects[index];if(!object)return;lv_obj_update_layout(object);
  lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,object);lv_anim_set_duration(&a,index<4?45:85);
  const int start=index<4?lv_obj_get_x(object):lv_obj_get_y(object);
  lv_anim_set_values(&a,start,start+(index<4?3:-6));lv_anim_set_playback_duration(&a,index<4?45:85);
  if(index<4)lv_anim_set_repeat_count(&a,2);
  lv_anim_set_exec_cb(&a,index<4?[](void* p,int32_t v){lv_obj_set_x(static_cast<lv_obj_t*>(p),v);}:[](void* p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});lv_anim_start(&a);
}
void draw_sleep_scene(){
  const bool home=g.homeRoom||(atHome(*g.s)&&!g.s->world.camp),first=!g.sleepSceneActive;g.sleepSceneActive=true;
  g.pathCount=g.pathCursor=0;
  if(innSecondsRemaining(*g.s)||g.innRoom){
    auto* background=lv_image_create(g.scene);safe_image_source(background,&innRoomImage);lv_obj_remove_flag(background,LV_OBJ_FLAG_CLICKABLE);
    auto* pillow=box(g.scene,83,66,35,18,0);lv_obj_set_style_bg_opa(pillow,LV_OPA_TRANSP,0);avatar_picture(pillow,g.playerProfile.avatar,0,0,35);
    for(unsigned slot=0;slot<g.s->partyCount;++slot){const unsigned index=g.s->party[slot];auto* pet=companion_picture(g.scene,index,226+slot*32,246,34);track_pet(pet,index);}
  }else if(home){
    auto* background=lv_image_create(g.scene);safe_image_source(background,&homeRoomImage);lv_obj_set_pos(background,0,0);lv_obj_remove_flag(background,LV_OBJ_FLAG_CLICKABLE);
    auto* human=box(g.scene,first?168:80,first?208:65,32,23,0);lv_obj_set_style_bg_opa(human,LV_OPA_TRANSP,0);
    // The quilt in the room artwork covers the body; a clipped portrait rests on the pillow.
    avatar_picture(human,g.playerProfile.avatar,0,0,32);
    if(first)slide_object(human,80,65,850);
    unsigned rugSlot=0;const unsigned featured=featuredPartySlot(*g.s);
    for(unsigned slot=0;slot<g.s->partyCount;++slot){
      const unsigned index=g.s->party[slot];const bool petBed=slot==featured;
      const unsigned rug=petBed?0:rugSlot++;const int x=petBed?251:145+int(rug)*40,y=petBed?191:158+int(rug)*20;
      auto* pet=companion_picture(g.scene,index,first?246+slot*4:x,first?184:y,40);track_pet(pet,index);if(first)slide_object(pet,x-28,y-28,900+slot*100);
    }
  }else{
    scenery(g.scene,SCENE_H,g.s->world.camp);
    const int start=(W-(g.s->partyCount*96-16))/2;
    for(unsigned slot=0;slot<g.s->partyCount;++slot){const unsigned index=g.s->party[slot];auto* pet=companion_picture(g.scene,index,start+slot*96,176,80);track_pet(pet,index);}
  }
  auto* shade=box(g.scene,0,0,W,SCENE_H,0x081724);lv_obj_set_style_bg_opa(shade,LV_OPA_20,0);lv_obj_remove_flag(shade,LV_OBJ_FLAG_CLICKABLE);
  const unsigned innLeft=innSecondsRemaining(*g.s);
  if(innLeft){char text[48];std::snprintf(text,sizeof(text),"Inn rest %u:%02u",innLeft/60,innLeft%60);g.innTimerLabel=hud_label(g.scene,text,60,32,248,LV_TEXT_ALIGN_CENTER);}
  else hud_label(g.scene,"Resting",100,32,168,LV_TEXT_ALIGN_CENTER);
  button(g.scene,innLeft?"Leave rest early":"Wake party",72,g.innRoom?190:260,224,48,Command::WakeParty);
}
Position hearth_resident_position(unsigned id){return id%2?Position{4,3}:Position{2,3};}

bool winding_town(){return g.s->world.inTown&&!g.homeTown&&!g.homeRoom&&!g.innRoom&&currentTown(*g.s)>=0;}
const hw::TownRoute& city_route(){return hw::townRoute(currentTown(*g.s),g.monsterDistrict);}
Position city_position(hw::TownPoint p){return {p.x,p.y};}
Position city_exit(){return city_position(g.monsterDistrict?city_route().gateApproach:city_route().entry);}
Position actor_pixel(Position p,bool hero=false){if(winding_town()){auto q=hw::townPixel({p.x,p.y});return {q.x-(hero?16:22),q.y-(hero?30:40)};}return {p.x*44+(hero?36:30),p.y*44+(hero?14:12)};}
Position resident_at(unsigned i){return winding_town()?city_position(city_route().npcs[i%2]):Position{3,i?4:2};}
Position guardian_position(int town){
 if(winding_town())return city_position(hw::townRoute(town,true).guardian);
 static const Position places[]={{2,1},{4,1},{4,5}};
 return places[town>=0&&town<3?town:0];
}
const char* guardian_greeting(int town){
 static const char* before[]={
 "You brought that little team to challenge me? Wonderful. I was getting bored. The lantern-festival champion accepts!",
 "Try not to damage anything. I finished repairing the last visitor's mistakes. If you want my workshop open, demonstrate some competence.",
 "Finally! Someone who looks harder to knock over than a barrel! Come on, give the dock a show. I'll try not to laugh if you fall over."};
 static const char* after[]={
 "A champion studies the opposition. I've studied you quite enough. Ready for my glorious comeback?",
 "I've revised my assessment of your team. A second trial should tell us whether the first result was an anomaly.",
 "There's my favorite challenger! I told everyone you'd be back. No pressure, but I've promised them a spectacular match."};
 return g.s->world.guardianDefeated[town]?after[town]:before[town];
}
bool town_blocked(int x, int y) {
  if(winding_town()){const unsigned t=currentTown(*g.s);return !hw::townRouteWalkable(t,g.monsterDistrict,x,y,hw::townAtPeace(*g.s,t),g.monsterDistrict&&!guardianRecruited(*g.s,t));}
  if(!g.monsterDistrict&&!g.homeTown&&!g.homeRoom&&!g.innRoom&&currentTown(*g.s)==2&&x==3&&y==0)return true;
  if(g.homeRoom){
    if(x<0||x>6||y<0||y>6)return true;
    if(y==6&&x==3)return false;
    return x==0||x==6||y==0||y==6||((x==1||x==5)&&y<=2)||(x==3&&y==1)||((x==1||x==5)&&y==4);
  }
  if(g.homeTown&&g.hearthArea){
    if(x<0||x>6||y<0||y>6)return true;
    if(((x<=1||x>=5)&&y<=1))return true;
    for(unsigned id=(g.hearthArea-1)*2;id<g.hearthArea*2;++id){auto at=hearth_resident_position(id);if(x==at.x&&y==at.y)return true;}
    return false;
  }
  if(g.homeTown)return x<0||x>6||y<0||y>6||((x<=1||x>=5)&&y>=5)||(x==2&&y==4)||(x==3&&y==0)||(y==3&&(x==0||x==6));
  if(!g.monsterDistrict){const int t=currentTown(*g.s);if((t==1&&x==3&&y==0)||(t==2&&x==1&&y==2))return true;}
  const int town=currentTown(*g.s);
  if(town>=0&&hw::townAtPeace(*g.s,town)&&y==3&&x==(g.monsterDistrict?5:1))return true;
  if(y==3&&x==(g.monsterDistrict?0:6))return true; // Passage hit area, approached from the street.
  return x < 0 || x > 6 || y < 0 || y > 6 || ((x <= 1 || x >= 5) && (y <= 1 || y >= 5)) ||
         (g.homeTown?(x==2&&y==4):(x==3&&(y==2||y==4))) || (g.monsterDistrict && !g.homeTown && currentTown(*g.s)>=0 && x==guardian_position(currentTown(*g.s)).x && y==guardian_position(currentTown(*g.s)).y && !guardianRecruited(*g.s,currentTown(*g.s)));
}
void path_to(Position dest, Context::Arrival arrival=Context::Arrival::None) {
  g.arrival=Context::Arrival::None;g.arrivalReadyAt=0;
  g.pathCount = g.pathCursor = 0;
  if (town_blocked(dest.x, dest.y)) {
    cue(UiCue::Error);
    return;
  }
  const int columns=winding_town()?16:7;
  int prev[224];std::fill(prev,prev+224,-1);
  int queue[224],head=0,tail=0,start=g.player.y*columns+g.player.x,finish=dest.y*columns+dest.x;
  if(start<0||start>=224){cue(UiCue::Error);return;}
  queue[tail++] = start;
  prev[start] = start;
  const Position ds[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
  while (head < tail && prev[finish] < 0) {
    int n = queue[head++];
    for (auto d : ds) {
      int x = n % columns + d.x, y = n / columns + d.y;
      if (town_blocked(x, y))
        continue;
      int at = y * columns + x;
      if (prev[at] >= 0)
        continue;
      prev[at] = n;
      queue[tail++] = at;
    }
  }
  if (prev[finish] < 0) {
    cue(UiCue::Error);
    return;
  }
  Position reverse[49];
  int count = 0;
  for(int at=finish;at!=start;at=prev[at]){if(count>=49){cue(UiCue::Error);return;}reverse[count++]={at%columns,at/columns};}
  for (int i = count - 1; i >= 0; --i)
    g.path[g.pathCount++] = reverse[i];
  g.arrival=arrival;
  g.lastWalk = lv_tick_get();g.moveNotBefore=0;
}
bool at_egg_shrine(){if(g.s->chapter.region)return chapterBreedingAvailable(*g.s);if(winding_town()){const auto p=city_route().shrine.approach;return !g.monsterDistrict&&currentTown(*g.s)==2&&g.player.x==p.x&&g.player.y==p.y;}return !g.monsterDistrict&&!g.homeTown&&!g.homeRoom&&!g.innRoom&&g.s->world.inTown&&currentTown(*g.s)==2&&std::abs(g.player.x-3)+std::abs(g.player.y)<=1;}
bool near(int x, int y) { return std::abs(g.player.x - x) + std::abs(g.player.y - y) <= (winding_town()?2:1); }

void npc_bubble(lv_obj_t* parent,bool quest){
  const unsigned paper=quest?0xf39abc:0xfff8e5,border=0x172c32;
  // A centered pixel balloon, entirely inside its hit area; no negative-position clipping.
  box(parent,12,0,20,2,border);box(parent,10,2,24,14,border);box(parent,12,16,20,2,border);
  box(parent,12,2,20,14,paper);box(parent,20,18,6,2,border);box(parent,20,20,4,2,border);box(parent,20,22,2,2,border);
  box(parent,21,16,4,3,paper);box(parent,21,19,2,2,paper);
  if(quest){box(parent,21,4,2,7,border);box(parent,21,12,2,2,border);}
  else for(unsigned i=0;i<3;++i)box(parent,16+i*5,8,2,2,border);
}
#include "town_scenery.inc"
#include "town_winding.inc"
void draw_town() {
  if(winding_town()){draw_winding_town();return;}
  if(g.homeTown&&g.hearthArea){draw_hearth_neighborhood();return;}
  int t = currentTown(*g.s);
  if (t < 0)
    t = 0;
  if(g.homeTown||(g.town>=0&&g.town%10!=t))g.monsterDistrict=false;
  const int sceneTown = g.homeTown ? -2 : t+(g.monsterDistrict?10:0);
  if (g.town != sceneTown) {
    g.town = sceneTown;
    if(!g.districtTransition){
      g.player = g.monsterDistrict?Position{1,3}:Position{3,6};
      g.followers[0] = {2, 6};g.followers[1] = {2, 5};g.followers[2] = {3, 5};
    }
    if(!g.districtTransition)g.pathCount=g.pathCursor=0;
    g.districtTransition=false;g.townFocus=-1;
  }
  bool lit = g.homeTown || g.s->world.guardianDefeated[t];
  if(g.homeTown){const bool night=g.s->wallMinute%1440<360||g.s->wallMinute%1440>=1200;landscape_picture(g.scene,&homeYardImage,0,0,W,night?72:0);const auto earth=night?0x71674d:0xb6a57b;box(g.scene,169,12,30,308,earth);box(g.scene,30,151,308,30,earth);for(unsigned n=0;n<22;++n)box(g.scene,172+(n*7)%24,18+(n*31)%296,2,2,night?0x8b7c59:0xd2bd88);}
  const unsigned repair=g.homeTown?4:town_repair_stage(t);
  if(!g.homeTown)town_ground(t,repair);
  for(unsigned i=0;i<4;++i){
    if(g.monsterDistrict||(g.homeTown&&i<2))continue;
    const auto at=g.homeTown?Position{i==2?30:250,232}:town_object_position(i);
    const unsigned width=!g.homeTown&&i==3&&t>0?44:88;
    auto* group=box(g.scene,at.x,at.y,width,88,0);lv_obj_set_style_bg_opa(group,LV_OPA_TRANSP,0);lv_obj_add_flag(group,LV_OBJ_FLAG_CLICKABLE);bind(group,Command::TownObjectTap,i);g.townObjects[i]=group;
    if(g.homeTown){if(i==2)town_sprite(group,15,0,0,88);else landscape_picture(group,&homeExteriorImage,0,0,88);}
    else if(i==3)town_board(group,lit,width);
    else town_sprite(group,i==0?t*4:i==1?t*4+1:t==0?2:t==1?7:11,0,0,88,!lit);
    if(!g.homeTown&&repair<3&&i<3){box(group,14,32,48,5,0x725c44);box(group,22,22,5,24,0x967957);}
  }
  if(g.monsterDistrict){
    for(unsigned i=0;i<4;++i){if(i==2||i==1)continue;const auto at=Position{i%2?250:30,i<2?12:232};town_sprite(g.scene,t*4+3,at.x,at.y,88,!lit);}
    auto* arena=box(g.scene,30,232,88,88,0);lv_obj_set_style_bg_opa(arena,LV_OPA_TRANSP,0);lv_obj_add_flag(arena,LV_OBJ_FLAG_CLICKABLE);bind(arena,Command::TownObjectTap,2);g.townObjects[2]=arena;town_sprite(arena,t*4+2,0,0,88,!lit);hud_label(arena,"Arena",4,63,80,LV_TEXT_ALIGN_CENTER);
    if(repair>=4){auto* hall=box(g.scene,250,12,88,88,0);g.townHall=hall;lv_obj_set_style_bg_opa(hall,LV_OPA_TRANSP,0);lv_obj_add_flag(hall,LV_OBJ_FLAG_CLICKABLE);bind(hall,Command::TownHallTap);town_sprite(hall,t*4+3,0,0,88);town_decoration(hall);}
    if(t==2){box(g.scene,32,300,304,14,0x37677d);for(unsigned i=0;i<10;++i)box(g.scene,38+i*30,306,20,2,0x76acb4);}
  }else if(!g.homeTown&&t>0&&hw::heroTravelBranch(g.playerProfile.avatar,t)){
    auto* wreck=box(g.scene,250,12,88,88,0);g.townWreck=wreck;lv_obj_set_style_bg_opa(wreck,LV_OPA_TRANSP,0);lv_obj_add_flag(wreck,LV_OBJ_FLAG_CLICKABLE);bind(wreck,Command::TownWreckTap);
    g.townWreckImage=landscape_picture(wreck,g.s->chapter.repairAccepted&&g.s->chapter.repairStage?art::chapterTwoProp(g.s->chapter.branch,4,g.s->chapter.repairStage-1):art::town_building(t==1?12:13),0,0,88,!lit?95:0);
  }else if(!g.homeTown&&!g.monsterDistrict&&t>0){town_sprite(g.scene,t==1?7:11,250,12,88,!lit);}
  for(unsigned i=0;i<4;++i)if(g.townObjects[i])town_decoration(g.townObjects[i]);
  if(g.homeTown&&!opening_cinematic())hud_label(g.scene,"Stable",30,246,88,LV_TEXT_ALIGN_CENTER);
  for (int y = 0; y < 7; ++y)
    for (int x = 0; x < 7; ++x)
      if (!town_blocked(x, y)) {
        auto *hit = box(g.scene, 30 + x * 44, 12 + y * 44, 44, 44, 0);
        lv_obj_set_style_bg_opa(hit, LV_OPA_TRANSP, 0);
        lv_obj_add_flag(hit, LV_OBJ_FLAG_CLICKABLE);
        bind(hit, Command::TownTap, x, y);
      }
  for(unsigned i=0;i<(g.homeTown?1u:2u);++i){
    const int y=g.homeTown?4:i?4:2,x=g.homeTown?2:3;auto* group=box(g.scene,30+x*44,12+y*44-24,44,68,0);lv_obj_set_style_bg_opa(group,LV_OPA_TRANSP,0);lv_obj_remove_flag(group,LV_OBJ_FLAG_SCROLLABLE);lv_obj_add_flag(group,LV_OBJ_FLAG_OVERFLOW_VISIBLE);lv_obj_add_flag(group,LV_OBJ_FLAG_CLICKABLE);
    g.townObjects[4+i]=group;bind(group,Command::TownObjectTap,4+i);if(g.monsterDistrict)picture(group,hw::monsterResidentSpecies(t,i),3,0,24,44);
    else tile(group,"town",g.homeTown?10:9+i,0,24,44);
    const bool quest=g.monsterDistrict?(!lit&&i==0):!g.homeTown&&(i?(!g.s->world.townRestored[t]||quest_attention(t)):!g.s->world.guardianDefeated[t]);
    npc_bubble(group,quest);town_decoration(group);
  }
  if(g.monsterDistrict&&!g.homeTown&&!guardianRecruited(*g.s,t)){
    const auto guardAt=guardian_position(t);
    auto* guardian=box(g.scene,30+guardAt.x*44,12+guardAt.y*44,44,56,0);lv_obj_set_style_bg_opa(guardian,LV_OPA_TRANSP,0);lv_obj_add_flag(guardian,LV_OBJ_FLAG_OVERFLOW_VISIBLE);lv_obj_add_flag(guardian,LV_OBJ_FLAG_CLICKABLE);bind(guardian,Command::TownObjectTap,6);g.townGuardian=guardian;
    picture(guardian,guardianSpecies(t),3,-6,-10,56);town_decoration(guardian);
  }
  if(!g.monsterDistrict&&!g.homeTown&&t==2){
    auto* shrine=box(g.scene,162,12,44,52,0);lv_obj_set_style_bg_opa(shrine,LV_OPA_TRANSP,0);lv_obj_add_flag(shrine,LV_OBJ_FLAG_CLICKABLE);bind(shrine,Command::ShrineTap);
    box(shrine,16,0,12,4,0xe8d999);box(shrine,10,4,24,4,0x9aa995);box(shrine,4,8,36,4,0xbdc9ae);box(shrine,0,12,44,6,0x70887d);
    box(shrine,6,18,6,26,0xc0cbb1);box(shrine,32,18,6,26,0xc0cbb1);box(shrine,8,18,2,26,0xe8e3bd);box(shrine,32,18,2,26,0xe8e3bd);
    box(shrine,16,20,12,22,0x314c4b);box(shrine,19,26,6,8,0xf3d477);box(shrine,14,36,16,6,0xa7b59d);box(shrine,4,44,36,4,0xbdc9ae);box(shrine,0,48,44,4,0x70887d);
    town_decoration(shrine);
  }
  if(!g.homeTown){
    const int doorX=g.monsterDistrict?30:294;
    auto* passage=box(g.scene,doorX-16,110,76,94,0);g.districtDoor=passage;
    lv_obj_set_style_bg_opa(passage,LV_OPA_TRANSP,0);lv_obj_add_flag(passage,LV_OBJ_FLAG_CLICKABLE);bind(passage,Command::DistrictDoor);
    auto* door=box(passage,16,30,44,52,0x43565a,2);
    box(door,5,5,34,43,0x172d31);box(door,9,9,26,35,lit?0x8fae7c:0x826743);
    if(!lit){box(door,10,12,5,28,0x4b4539);box(door,27,12,5,28,0x4b4539);box(door,10,23,22,4,0xc6ac73);}
    else{box(door,9,9,5,35,0xc3a572);box(door,30,9,5,35,0xc3a572);}
    auto* name=hud_label(g.scene,hw::districtName(t,g.monsterDistrict),t==2&&!g.monsterDistrict?34:68,boost_hud_visible()?55:29,t==2&&!g.monsterDistrict?124:232,LV_TEXT_ALIGN_CENTER);lv_obj_set_style_text_font(name,&lv_font_montserrat_18,0);
    hud_label(passage,g.monsterDistrict?"Town":"Passage",0,7,76,LV_TEXT_ALIGN_CENTER);
    town_decoration(passage);
    if(hw::townAtPeace(*g.s,t)){
      const int x=g.monsterDistrict?5:1;
      auto* visitor=box(g.scene,30+x*44,144,44,44,0);g.districtVisitor=visitor;lv_obj_set_style_bg_opa(visitor,LV_OPA_TRANSP,0);lv_obj_add_flag(visitor,LV_OBJ_FLAG_CLICKABLE);bind(visitor,Command::TownVisitorTap);
      if(g.monsterDistrict)tile(visitor,"town",9,0,0,44);else picture(visitor,hw::monsterResidentSpecies(t,0),3,0,0,44);
    }
  }
  if(!g.homeTown&&repair>0&&repair<4){tile(g.scene,"town",9,38,188,26);picture(g.scene,hw::monsterResidentSpecies(t,0),3,66,188,26);}
  if(g.homeTown&&!opening_cinematic())for(unsigned area=1;area<=3;++area)draw_hearth_gate(area);
  draw_town_party();
  if(g.districtDoor)lv_obj_move_foreground(g.districtDoor);
  for(unsigned i=4;i<6;++i)if(g.townObjects[i])lv_obj_move_foreground(g.townObjects[i]);
}
void draw_inn_room(){
 auto* background=lv_image_create(g.scene);safe_image_source(background,&innRoomImage);lv_obj_remove_flag(background,LV_OBJ_FLAG_CLICKABLE);
 struct Service{int x,y,w,h,id;const char* name;};
 for(const auto& service:{Service{58,52,94,82,0,"Rest"},Service{216,48,116,88,1,"Kitchen"},Service{55,238,86,44,2,"Storage"},Service{224,242,108,42,3,"Care"}}){
  auto* hit=box(g.scene,service.x,service.y,service.w,service.h,0);lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);lv_obj_set_ext_click_area(hit,4);bind(hit,Command::InnService,service.id);
  hud_label(g.scene,service.name,service.x,service.y+service.h-18,service.w,LV_TEXT_ALIGN_CENTER);
 }
 for(unsigned slot=0;slot<g.s->partyCount;++slot){const unsigned index=g.s->party[slot];auto* pet=companion_picture(g.scene,index,120+slot*42,158+((slot%2)?12:0),54);track_pet(pet,index);}
 avatar_picture(g.scene,g.playerProfile.avatar,168,251,34);
 hud_label(g.scene,"Town Inn",102,24,164,LV_TEXT_ALIGN_CENTER);
}
void draw_home_room(){
  auto* background=lv_image_create(g.scene);safe_image_source(background,&homeRoomImage);lv_obj_set_pos(background,0,0);lv_obj_remove_flag(background,LV_OBJ_FLAG_CLICKABLE);
  // Artwork replaces scenery only. Original paths and approach cells remain; furniture taps interact on arrival.
  for(int y=0;y<7;++y)for(int x=0;x<7;++x)if(!town_blocked(x,y)){auto* hit=box(g.scene,30+x*44,12+y*44,44,44,0);lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);bind(hit,Command::TownTap,x,y);}
  struct FurnitureHit{int x,y,w,h,dx,dy;};
  for(const auto& f:{FurnitureHit{72,54,48,88,1,3},FurnitureHit{244,60,80,50,5,3},FurnitureHit{162,56,44,44,3,2},FurnitureHit{74,188,44,40,2,4},FurnitureHit{250,188,52,42,4,4}}){auto* hit=box(g.scene,f.x,f.y,f.w,f.h,0);lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);bind(hit,Command::TownFurnitureTap,f.dx,f.dy);}
  for(int i=int(g.s->partyCount)-1;i>=0;--i){auto at=g.followers[i];auto* hit=box(g.scene,30+at.x*44,12+at.y*44,44,44,0);g.townFollowers[i]=hit;lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);track_pet(companion_picture(hit,g.s->party[i],0,0,40),g.s->party[i]);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);bind(hit,Command::PetTap,g.s->party[i]);}
  g.townAvatar=avatar_picture(g.scene,g.playerProfile.avatar,36+g.player.x*44,14+g.player.y*44,32);
}
unsigned bag_count(unsigned i);
unsigned stored_count(unsigned item){return g.hooks.chest_count?g.hooks.chest_count(item):0;}
unsigned chest_limit(){const unsigned source=g.chestDeposit?bag_count(g.chestItem):stored_count(g.chestItem),dest=g.chestDeposit?stored_count(g.chestItem):bag_count(g.chestItem);return std::min(source,60000u-std::min(60000u,dest));}
void large_text(lv_obj_t* text){lv_obj_set_style_text_font(text,&lv_font_montserrat_18,0);}
bool recipe_ready(unsigned index){
  if(index>=hw::kHomeRecipeCount||!g.hooks.cook_home||!(g.hooks.recipe_known?g.hooks.recipe_known(index):index<2))return false;
  const auto& r=hw::homeRecipes[index];unsigned consumed=0;
  for(unsigned i=0;i<3;++i){if(bag_count(r.item[i])<r.amount[i])return false;if(r.item[i]==r.output)consumed+=r.amount[i];}
  return bag_count(r.output)-consumed+r.quantity<=60000;
}
void inventory_sprite(lv_obj_t* p,unsigned item,int x,int y,unsigned size){landscape_picture(p,art::inventory_item_image(item),x,y,size);}
unsigned shop_bag_id(unsigned item){static const unsigned ids[]={0,1,2,3,4,5,7,11,6};return item<9?ids[item]:item>=200?item-185:item>=102&&item<=104?item-90:30;}
void draw_kitchen(lv_obj_t* p){
  unsigned choices[hw::kHomeRecipeCount],count=0;
  for(unsigned i=0;i<hw::kHomeRecipeCount;++i)if(recipe_ready(i))choices[count++]=i;
  // Prefer the output in shortest supply; ties preserve the familiar recipe order.
  std::stable_sort(choices,choices+count,[](unsigned a,unsigned b){return bag_count(hw::homeRecipes[a].output)<bag_count(hw::homeRecipes[b].output);});
  for(unsigned row=0;row<count;++row){unsigned i=choices[row];const auto& recipe=hw::homeRecipes[i];auto* card=button(p,"",4,row*76,320,68,Command::RecipeSelect,i);inventory_sprite(card,recipe.output,6,8,48);large_text(label(card,recipe.name,64,8,246));char detail[64];std::snprintf(detail,sizeof(detail),"Makes %u %s",recipe.quantity,hw::homeItemNames[recipe.output]);label(card,detail,64,38,246);}
  if(!count)large_text(label(p,"No recipes ready. Bring ingredients from your trips or chest.",8,12,310));
}
void draw_cookbook(lv_obj_t* p){
 unsigned found=0;for(unsigned i=0;i<hw::kHomeRecipeCount;++i)if(g.hooks.recipe_known?g.hooks.recipe_known(i):i<2)++found;
 char count[48];std::snprintf(count,sizeof(count),"Collected %u / %u pages",found,hw::kHomeRecipeCount);large_text(label(p,count,8,0,312));
 for(unsigned i=0;i<hw::kHomeRecipeCount;++i){const bool known=g.hooks.recipe_known?g.hooks.recipe_known(i):i<2;
  char title[64];std::snprintf(title,sizeof(title),"Page %02u - %s",i+1,known?hw::homeRecipes[i].name:"Missing");
  auto* card=button(p,"",4,34+i*76,320,68,Command::CookbookSelect,i);if(known)inventory_sprite(card,hw::homeRecipes[i].output,4,10,44);label(card,title,known?56:10,8,known?252:300);char progress[80];std::snprintf(progress,sizeof(progress),"Map %u%% / %u%% required",hw::revealedMapPercent(*g.s),hw::homeRecipeMapPercent[i]);label(card,known?"Collected":progress,known?56:10,38,known?252:300,Mint);
  if(!known){lv_obj_remove_flag(card,LV_OBJ_FLAG_CLICKABLE);lv_obj_set_style_opa(card,LV_OPA_60,0);}
 }
}
void draw_cook_recipe(lv_obj_t* p){
  const auto& recipe=hw::homeRecipes[std::min(hw::kHomeRecipeCount-1,g.recipeIndex)];large_text(label(p,recipe.name,8,0,312));bool ready=g.hooks.cook_home;unsigned row=0;
  for(unsigned i=0;i<3;++i)if(recipe.amount[i]){const auto have=bag_count(recipe.item[i]);char line[100];std::snprintf(line,sizeof(line),"%s %u   Have %u",hw::homeItemNames[recipe.item[i]],recipe.amount[i],have);inventory_sprite(p,recipe.item[i],8,30+row*32,24);auto* text=label(p,line,42,34+row++*32,276,have>=recipe.amount[i]?Cream:0xf4a59a);large_text(text);ready=ready&&have>=recipe.amount[i];}
  char output[64];std::snprintf(output,sizeof(output),"Makes %u %s",recipe.quantity,hw::homeItemNames[recipe.output]);inventory_sprite(p,recipe.output,8,132,32);large_text(label(p,output,48,138,268));
  auto* cook=button(p,"Cook",4,168,320,62,Command::CookConfirm);lv_obj_set_style_text_font(cook,&lv_font_montserrat_24,0);if(!ready||!recipe_ready(g.recipeIndex)){lv_obj_remove_flag(cook,LV_OBJ_FLAG_CLICKABLE);lv_obj_set_style_opa(cook,LV_OPA_40,0);}
}
void draw_chest(lv_obj_t* p){
  button(p,g.chestDeposit?"Store *":"Store",4,0,156,44,Command::ChestMode,1);button(p,g.chestDeposit?"Take":"Take *",168,0,156,44,Command::ChestMode,0);unsigned row=0;
  for(unsigned i=0;i<12;++i){const unsigned count=g.chestDeposit?bag_count(i):stored_count(i);if(!count)continue;auto* card=button(p,"",4,54+row++*62,320,56,Command::ChestSelect,i);inventory_sprite(card,i,4,4,44);large_text(label(card,hw::homeItemNames[i],56,5,182));char countText[32];std::snprintf(countText,sizeof(countText),"%u",count);large_text(label(card,countText,240,5,72));}
  if(!row)large_text(label(p,g.chestDeposit?"Your bag is empty.":"Your chest is empty.",8,66,310));
}
void draw_chest_amount(lv_obj_t* p){
  large_text(label(p,hw::homeItemNames[g.chestItem],8,0,258));inventory_sprite(p,g.chestItem,276,0,40);char text[96];std::snprintf(text,sizeof(text),"Bag %u   Chest %u",bag_count(g.chestItem),stored_count(g.chestItem));large_text(label(p,text,8,34,310));
  std::snprintf(text,sizeof(text),"Move %u",g.chestQuantity);auto* amount=label(p,text,8,72,310);lv_obj_set_style_text_font(amount,&lv_font_montserrat_24,0);lv_obj_set_style_text_align(amount,LV_TEXT_ALIGN_CENTER,0);
  button(p,"-1",4,112,100,50,Command::ChestQty,-1);button(p,"+1",114,112,100,50,Command::ChestQty,1);button(p,"All",224,112,100,50,Command::ChestQty,0);
  auto* move=button(p,g.chestDeposit?"Store":"Take",4,174,320,56,Command::ChestConfirm);lv_obj_set_style_text_font(move,&lv_font_montserrat_24,0);if(!chest_limit()||!g.hooks.chest_transfer){lv_obj_remove_flag(move,LV_OBJ_FLAG_CLICKABLE);lv_obj_set_style_opa(move,LV_OPA_40,0);}
}
void draw_stable_keeper(lv_obj_t* p){
  tile(p,"town",10,6,0,56);auto* greeting=label(p,"How can I help?",78,12,242);lv_obj_set_style_text_font(greeting,&lv_font_montserrat_18,0);
  const char* options[]={"Pick up","Drop off","Deep sleep","Wake up"};
  for(unsigned i=0;i<4;++i)button(p,options[i],4+(i%2)*164,62+(i/2)*56,156,50,Command::StableService,i);
  if(!g.s->chapter.region||chapterBreedingAvailable(*g.s))button(p,"Egg nursery",4,174,156,50,Command::Open,static_cast<int>(Panel::Eggs));
  button(p,"Monster roster",168,174,156,50,Command::Open,static_cast<int>(Panel::Roster),0,stable_needs_care());
  if(g.s->chapter.stableInstalled&(1u<<g.s->chapter.branch))button(p,"Magic transfer",4,236,320,50,Command::ChapterOpen,5);
}
void draw_stable_select(lv_obj_t* p){
  unsigned count=0;
  for(unsigned i=0;i<g.s->monsterCount;++i){const auto& m=g.s->monsters[i];const bool party=resident_in_party(i);
    const bool eligible=g.stableService==0?!party&&!m.hibernating:g.stableService==1?party:g.stableService==2?!party&&!m.hibernating:bool(m.hibernating);
    if(!eligible||isEgg(m)||!local_resident(i)){continue;}
    auto* row=button(p,"",4,count++*66,320,60,Command::StableChoose,i);
    companion_picture(row,i,3,2,54);label(row,m.nickname,70,7,236);char details[64];std::snprintf(details,sizeof(details),"Lv %u  HP %u/%u",m.level,m.hp,stats(m).hp);label(row,details,70,31,236);
  }
  if(!count)label(p,g.stableService==0?"No companions waiting here.":g.stableService==2?"Drop off a companion first.":g.stableService==3?"No companions sleeping here.":"No trail companions.",8,12,308);
  if(g.stableService==3)button(p,"More sleeping companions",4,std::max(64u,count*66),320,48,Command::Open,static_cast<int>(Panel::ColdStable));
}
void draw_stable_swap(lv_obj_t* p){
  label(p,"Who should stay here?",8,0,310);
  for(unsigned slot=0;slot<g.s->partyCount;++slot){const auto index=g.s->party[slot];auto* row=button(p,"",4,34+slot*66,320,60,Command::StableSwapChoose,slot);companion_picture(row,index,3,2,54);label(row,g.s->monsters[index].nickname,70,17,240);}
}
void heart_meter(lv_obj_t *p, int value, int x, int y, int w) {
  box(p, x, y, w, 8, 0x3b5152, 3);
  box(p, x, y, std::max(2, w * value / 100), 8, 0xe991b0, 3);
}
void gender_symbol(lv_obj_t* parent,unsigned sex,int x,int y){
 const char* male[]={"000001111","000000011","000000101","011101000","100010000","100010000","100010000","011100000","000000000"};
 const char* female[]={"001110000","010001000","010001000","010001000","001110000","000100000","011111000","000100000","000100000"};const bool boy=sex==unsigned(Sex::Male);const auto* pixels=boy?male:female;
 for(int yy=0;yy<9;++yy)for(int xx=0;xx<9;++xx)if(pixels[yy][xx]=='1')box(parent,x+xx*2,y+yy*2,2,2,boy?0x8ccfff:0xf3a3c7);
}
hw::CareValues care_values(const Monster& m){const auto c=careMeters(m);return {c.hunger*1000,c.play*1000,c.affection*1000,c.talking*1000};}
hw::CareValues displayed_care(const Monster& m){return g.careTween.valid&&g.careTween.id==m.id&&(g.carePreview||g.careTween.moving(lv_tick_get()))?g.careTween.sample(lv_tick_get()):care_values(m);}
void tween_to(const Monster& m,hw::CareValues target,unsigned duration){g.careTween.begin(m.id,lv_tick_get(),duration,displayed_care(m),target);}
void care_progress(lv_obj_t* p,const char* name,unsigned value,int x,int y,int w,unsigned slot){
 char text[48];std::snprintf(text,sizeof(text),"%s %u",name,value/1000);auto* t=label(p,text,x,y,w);lv_obj_set_style_text_font(t,&lv_font_montserrat_18,0);
 auto* bar=lv_bar_create(p);lv_obj_set_pos(bar,x,y+24);lv_obj_set_size(bar,w,6);lv_bar_set_range(bar,0,100000);lv_obj_set_style_border_width(bar,0,0);lv_obj_set_style_bg_color(bar,lv_color_hex(0x39545d),0);lv_obj_set_style_bg_color(bar,lv_color_hex(0xe394b2),LV_PART_INDICATOR);lv_bar_set_value(bar,value,LV_ANIM_OFF);
 g.careBars[slot]=bar;g.careLabels[slot]=t;g.careShown[slot]=value/1000;
}
void care_hud(lv_obj_t* p,const Monster& m,bool play=true){
 const auto values=displayed_care(m);g.careHudId=m.id;
 care_progress(p,"Food",values[0],8,0,148,0);care_progress(p,"Affection",values[2],176,0,148,2);
 if(play)care_progress(p,"Play",values[1],8,40,148,1);
 care_progress(p,"Talk",values[3],176,40,148,3);
}
hw::CareValues play_goal(const Monster& m){auto copy=m;copy.playNeed=copy.playNeed>35?copy.playNeed-35:0;copy.hunger=std::min(100u,unsigned(copy.hunger)+5);if(copy.playsToday<3)copy.bond=std::min(100u,unsigned(copy.bond)+2);return care_values(copy);}
void game_care_progress(unsigned done,unsigned total){if(!selected()||!total)return;hw::CareValues target{};for(unsigned i=0;i<4;++i)target[i]=static_cast<unsigned>(std::int64_t(g.gameCareBase[i])+(std::int64_t(g.gameCareGoal[i])-g.gameCareBase[i])*std::min(done,total)/total);tween_to(*selected(),target,600);}
const char* ride_unavailable(unsigned index){
  if(!g.s||index>=g.s->monsterCount)return "Choose a party monster";
  const auto& m=g.s->monsters[index];
  if(isEgg(m))return "This egg must hatch first";
  if(!speciesTravelSkills(m.species))return "No Ride travel ability";
  if(!m.hp)return "Needs revival before riding";
  if(m.sleeping||m.hibernating)return "Wake this monster first";
  bool party=false;for(unsigned i=0;i<g.s->partyCount;++i)party|=g.s->party[i]==index;
  if(!party)return "Move into your party first";
  if(must_keep_riding()){const auto need=tileRideSkill(g.s->world.x,g.s->world.y);if(!(speciesTravelSkills(m.species)&need))return need==unsigned(RideSkill::Climb)?"Climb needed on this path":need==unsigned(RideSkill::Surf)?"Surf needed on this path":need==unsigned(RideSkill::Dune)?"Dune needed on this path":"Mire needed on this path";}
  if(!g.hooks.set_ride_monster)return "Riding is unavailable here";
  return nullptr;
}
void draw_care(lv_obj_t *p) {
  if (!atHome(*g.s)) {
    bool local = false;
    for (unsigned i = 0; i < g.s->partyCount; ++i)
      local |= g.s->party[i] == g.selected;
    if (!local && g.s->partyCount)
      g.selected = g.s->party[0];
  }
  const auto *m = selected();
  if (!m)
    return;
  care_hud(p,*m);
  track_pet(companion_picture(p,g.selected,7,78,56),g.selected);
  if(m->pendingSpells){char text[64];std::snprintf(text,sizeof(text),"%s\nLearn spell",m->nickname);auto* learn=button(p,text,110,80,211,50,Command::Open,static_cast<int>(Panel::Abilities),0,true);lv_obj_set_style_text_font(lv_obj_get_child(learn,0),&lv_font_montserrat_14,0);}
  else{auto* name=label(p,m->nickname,110,86,176);lv_label_set_long_mode(name,LV_LABEL_LONG_DOT);gender_symbol(p,m->sex,302,87);label(p,m->hp?stage_name(m->stage):"KO - needs revival",110,112,200);}
  auto care_button=[&](Icon icon,const char* caption,int x,int y,Command c,int a,bool attention){
    auto* o=button(p,"",x,y,148,44,c,a,0,attention);
    auto* im=lv_image_create(o);safe_image_source(im,&icons[static_cast<int>(icon)].d);lv_image_set_scale(im,384);lv_obj_set_pos(im,66,4);
    auto* name=label(o,caption,4,std::strchr(caption,'\n')?17:25,140);lv_obj_set_style_text_font(name,&lv_font_montserrat_14,0);lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_CENTER,0);return o;
  };
  care_button(Icon::Food,"Food",5,136,Command::CareAction,static_cast<int>(ActionKind::Feed),care_notices(*m)&Hungry);
  care_button(Icon::Play,"Games",173,136,Command::Open,static_cast<int>(Panel::Games),care_notices(*m)&(WantsPlay|NeedsBond));
  const bool bondReady=!g.hooks.bond_time_available||g.hooks.bond_time_available();
  auto* bond=care_button(Icon::Heart,bondReady?"Bond Time":"Bonded today",5,186,Command::PlaytimeStart,0,false);
  if(!bondReady)lv_obj_add_state(bond,LV_STATE_DISABLED);
  if(g.innRoom)care_button(Icon::Wash,"Bath",173,186,Command::CareAction,static_cast<int>(ActionKind::Wash),care_notices(*m)&NeedsWash);
  else { // Future accessories: flowers/hats/glasses, drag to place, then Accept. Not active yet.
    auto* soon=care_button(Icon::Accessories,"Coming soon",173,186,Command::Open,static_cast<int>(Panel::Care),false);lv_obj_add_state(soon,LV_STATE_DISABLED);
  }
  const bool riding=preferred_ride()==m->id||current_ride()==g.selected;
  const char* reason=riding&&must_keep_riding()?"Reach normal ground to dismount":riding?nullptr:ride_unavailable(g.selected);
  char rideText[120];std::snprintf(rideText,sizeof(rideText),"%s%s%s",riding?"Dismount":rideSpeedMultiplier(*m)>1?"Ride - 2x travel":"Ride",reason?" - ":"",reason?reason:"");
  auto* ride=button(p,rideText,5,236,316,44,Command::RideToggle);
  if(reason){lv_obj_add_state(ride,LV_STATE_DISABLED);lv_obj_set_style_text_font(lv_obj_get_child(ride,0),&lv_font_montserrat_14,0);}
}
void stop_bond_time_animation(){
 if(g.playtimeTimer){lv_timer_delete(g.playtimeTimer);g.playtimeTimer=nullptr;}
 for(auto*& image:g.playtimeImages){if(image)lv_anim_delete(image,nullptr);image=nullptr;}
}
void draw_playtime(lv_obj_t* p){
  if(selected())care_hud(p,*selected());
  auto* park=box(p,4,76,320,208,0x8eba70);lv_obj_set_style_radius(park,0,0);lv_obj_set_style_border_width(park,0,0);lv_obj_remove_flag(park,LV_OBJ_FLAG_SCROLLABLE);
  const auto light=skyLighting(g.s->wallMinute%1440,false,false);
  lv_obj_set_style_bg_color(park,lv_color_hex(light.sky),0);
  landscape_picture(park,worldSceneImageFrames[static_cast<unsigned>(Landscape::Meadow)],0,-40,320,light.tint);
  // Pixel bench, flowers and a clear running lawn.
  box(park,116,94,64,8,0xa57749);box(park,116,106,64,8,0xa57749);box(park,122,114,5,12,0x674c39);box(park,170,114,5,12,0x674c39);
  for(unsigned i=0;i<12;++i){int x=8+(i*29)%300,y=212+(i%3)*7;box(park,x,y,3,7,0x4b8150);box(park,x-2,y-2,7,4,i%2?0xf3d5a6:0xe991b0);}
  const unsigned elapsed=lv_tick_get()-g.playtimeAt;
  const unsigned remaining=elapsed<6000&&!g.playtimeElapsed&&!g.playtimeCompleting?6000-elapsed:0;
  auto run=[remaining](lv_obj_t* o,int x,int end,int y,unsigned duration){
    if(remaining<2)return;
    duration=std::min(duration,remaining/2);
    lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,o);lv_anim_set_values(&a,x,end);lv_anim_set_duration(&a,duration);lv_anim_set_playback_duration(&a,duration);lv_anim_set_repeat_count(&a,std::max(1u,remaining/(2*duration)));lv_anim_set_path_cb(&a,lv_anim_path_ease_in_out);lv_anim_set_exec_cb(&a,[](void*p,int32_t v){lv_obj_set_x(static_cast<lv_obj_t*>(p),v);});lv_anim_start(&a);
    const unsigned hop=std::min(140u,remaining/2);lv_anim_set_values(&a,y,y-7);lv_anim_set_duration(&a,hop);lv_anim_set_playback_duration(&a,hop);lv_anim_set_repeat_count(&a,std::max(1u,remaining/(2*hop)));lv_anim_set_exec_cb(&a,[](void*p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});lv_anim_start(&a);
  };
  unsigned indices[3]{},count=0;int xs[3]{},ys[3]{};
  for(auto id:g.playtimeParty)if(id)for(unsigned i=0;i<g.s->monsterCount;++i)if(g.s->monsters[i].id==id&&g.s->monsters[i].hp&&!g.s->monsters[i].sleeping&&!g.s->monsters[i].hibernating){indices[count++]=i;break;}
  g.parkLinkCount=0;
  for(unsigned n=0;n<count;++n){xs[n]=count==1?128:count==2?(n?212:44):n==0?24:n==1?224:124;ys[n]=count==3?(n==2?116:40):82;auto* pet=companion_picture(park,indices[n],xs[n],ys[n],64);g.playtimeImages[n]=pet;run(pet,xs[n],xs[n]+(n%2?-10:10),ys[n],650+n*150);}
  for(unsigned a=0;a<count;++a)for(unsigned b=a+1;b<count;++b){const auto& x=g.s->monsters[indices[a]];const auto& y=g.s->monsters[indices[b]];if(x.sex==y.sex)continue;const unsigned value=compatibility_score(indices[a],indices[b]);g.parkLinkValues[g.parkLinkCount++]=value;
    auto* link=box(park,(xs[a]+xs[b])/2+32-44,(ys[a]+ys[b])/2+24,88,18,0);lv_obj_set_style_bg_opa(link,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(link,0,0);lv_obj_remove_flag(link,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_CLICKABLE));
    const unsigned bondIndex=g.parkLinkCount-1;const unsigned shown=std::min(100u,value+6*std::min(6000u,unsigned(lv_tick_get()-g.playtimeAt))/6000);
    for(unsigned heart=0;heart<5;++heart){auto* empty=lv_image_create(link);safe_image_source(empty,&bondHearts[0].d);lv_obj_set_pos(empty,heart*18,0);const unsigned part=shown>heart*20?std::min(20u,shown-heart*20):0;auto* clip=box(link,heart*18,0,std::max(1u,16*part/20),16,0);g.bondClips[bondIndex][heart]=clip;lv_obj_set_style_bg_opa(clip,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(clip,0,0);lv_obj_set_style_radius(clip,0,0);lv_obj_remove_flag(clip,static_cast<lv_obj_flag_t>(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_CLICKABLE));auto* fill=lv_image_create(clip);safe_image_source(fill,&bondHearts[1].d);if(!part)lv_obj_add_flag(clip,LV_OBJ_FLAG_HIDDEN);}

  }
  hud_label(park,"Team Bond",8,4,180);

}
void draw_eating(lv_obj_t* p){
 unsigned index=kNoIndex;for(unsigned i=0;i<g.s->monsterCount;++i)if(g.s->monsters[i].id==g.eatingId){index=i;break;}if(index==kNoIndex)return;
 const auto& m=g.s->monsters[index];const bool active=m.hp&&!m.sleeping&&!m.hibernating;
 care_hud(p,m,false);
 auto* name=label(p,m.nickname,8,72,312);lv_obj_set_style_text_align(name,LV_TEXT_ALIGN_CENTER,0);
 auto* pet=active?picture(p,m.species,m.stage,96,96,128,false,static_cast<int>(g.eatingRefused||g.eatingPhase<2?art::Mood::NotHappy:art::Mood::Happy),true,m.sex):companion_picture(p,index,96,96,128);
 if(active&&!g.eatingRefused&&g.eatingPhase<2){lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,pet);lv_anim_set_values(&a,96,99);lv_anim_set_duration(&a,140);lv_anim_set_playback_duration(&a,140);lv_anim_set_repeat_count(&a,2);lv_anim_set_exec_cb(&a,[](void*p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});lv_anim_start(&a);}
 box(p,112,236,104,12,0xa8c4be,3);box(p,120,233,88,4,Cream,1);
 if(!g.eatingRefused&&g.eatingPhase<2){auto* food=lv_image_create(p);safe_image_source(food,&icons[static_cast<unsigned>(Icon::Food)].d);lv_image_set_pivot(food,0,0);lv_image_set_scale(food,g.eatingPhase?384:768);lv_obj_set_pos(food,g.eatingPhase?152:140,g.eatingPhase?214:197);}
 char status[64];if(!m.hp)std::snprintf(status,sizeof(status),"Still needs revival");else if(g.eatingRefused)std::snprintf(status,sizeof(status),"Already full - no food used");else if(g.eatingPhase<2)std::snprintf(status,sizeof(status),"Eating...");else std::snprintf(status,sizeof(status),m.hunger?"Fed: %u / 100":"Full! %u / 100",100u-m.hunger);
 auto* result=label(p,status,8,258,312);lv_obj_set_style_text_align(result,LV_TEXT_ALIGN_CENTER,0);

}
bool breed_adult(unsigned i){
  if(i>=g.s->monsterCount||!local_resident(i))return false;
  const auto& m=g.s->monsters[i];return m.stage==3&&!m.hibernating&&!m.sleeping&&!m.bred&&!m.partnerId;
}
bool breed_pair(unsigned a,unsigned b,bool local=true){
  if(a==b||!breed_adult(a)||!breed_adult(b))return false;
  const auto& x=g.s->monsters[a];const auto& y=g.s->monsters[b];if(x.sex==y.sex||(local&&(breedingSpellOptions(x,y).childSpecies==20||breedingSpellOptions(x,y).childSpecies>=kSpeciesCount)))return false;
  bool kin=true;
  if(g.s->archiveHead.sequence)return g.hooks.family_related&&g.hooks.family_related(x.id,y.id,kin)==ArchiveStatus::Ok&&!kin;
  return !related(*g.s,x.id,y.id);
}
bool breed_choice(unsigned i){
  if(g.choosingMate)return breed_pair(g.parentA,i);
  if(!breed_adult(i))return false;
  for(unsigned j=0;j<g.s->monsterCount;++j)if(breed_pair(i,j))return true;
  return false;
}
void draw_roster(lv_obj_t *p, bool choose) {
  unsigned row = 0;
  unsigned choices[kMaxMonsters],count=0;
  for(unsigned i=0;i<g.s->monsterCount;++i)if(local_resident(i)&&(!choose||breed_choice(i)))choices[count++]=i;
  if(choose&&g.choosingMate)std::stable_sort(choices,choices+count,[](unsigned a,unsigned b){return affection(*g.s,g.s->monsters[g.parentA].id,g.s->monsters[a].id)>affection(*g.s,g.s->monsters[g.parentA].id,g.s->monsters[b].id);});
  for(unsigned n=0;n<count;++n){
    const unsigned i=choices[n];
    const auto &m = g.s->monsters[i];
    int y = row++ * 66;
    auto *b = button(p, "", 0, y, 328, 60, choose ? Command::Pair : Command::SelectMonster, i);
    companion_picture(b,i,3,2,56);
    label(b, m.nickname, 69, 6, 245);
    char text[64];
    std::snprintf(text, sizeof(text), "%s  %s %s", stage_name(m.stage),
                  m.sex == static_cast<unsigned char>(Sex::Male) ? "M" : "F",
                  m.hibernating ? "z z" : "");
    label(b, text, 69, 30, 245);
    if (care_notices(m))
      dot(b, 310, 7);
  }
  if (choose && !row) label(p, g.choosingMate ? "No eligible mates in your team." : "No eligible adult pairs in your team.", 8, 12, 310);
}
void stat_bar(lv_obj_t *p, const char *text, unsigned value, int x, int y, int maximum = -1) {
  constexpr int width = 148;
  auto *cell = box(p, x, y, width, 24, Ink);
  lv_obj_set_style_bg_opa(cell, LV_OPA_TRANSP, 0);
  label(cell, text, 0, 0, width);
  auto *track = box(cell, 0, 16, width, 6, 0x3b5152, 3);
  if (maximum >= 0)
    box(track, 0, 0, width * std::min(100, maximum) / 100, 6, 0x708078, 3);
  box(track, 0, 0, width * std::min(100u, value) / 100, 6, 0xe991b0, 3);
}
void draw_monster_heading(lv_obj_t *p) {
  const auto *m = selected();
  if (!m)
    return;
  char text[144];
  auto* portrait=companion_picture(p, g.selected, 4, 0, 48);lv_obj_add_flag(portrait,LV_OBJ_FLAG_CLICKABLE);bind(portrait,Command::PetMenu,g.selected);if(care_notices(*m)&~PendingSpell)dot(portrait,38,2);
  auto *name = label(p, m->nickname, 66, 1, 166);
  lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
  const int nameWidth = lv_text_get_width(m->nickname, std::strlen(m->nickname),
      lv_obj_get_style_text_font(name, 0), lv_obj_get_style_text_letter_space(name, 0));
  const int sexX = 66 + std::min(166, nameWidth) + 5;
  star_badges(p, speciesStars(m->species), 260, 1);
  const bool male=m->sex==static_cast<unsigned char>(Sex::Male);
  // Draw the sex symbol as pixels, independent of font glyph coverage.
  const char *malePixels[]={"000001111","000000011","000000101","011101000","100010000","100010000","100010000","011100000","000000000"};
  const char *femalePixels[]={"001110000","010001000","010001000","010001000","001110000","000100000","011111000","000100000","000100000"};
  const auto *symbol=male?malePixels:femalePixels;
  for(int yy=0;yy<9;++yy) for(int xx=0;xx<9;++xx)
    if(symbol[yy][xx]=='1') box(p,sexX+xx*2,2+yy*2,2,2,male?0x8ccfff:0xf3a3c7);
  std::snprintf(text, sizeof(text), "%s  Lv %u  Line %u%s", stage_name(m->stage), m->level, breedingDepth(*m),m->hp?"":"  KO");
  label(p, text, 66, 25, 250);
}
void profile_bar(lv_obj_t* p,const char* text,unsigned value,int x,int y,int maximum=-1){
 auto* words=label(p,text,x,y,148);lv_obj_set_style_text_font(words,&lv_font_montserrat_18,0);
 box(p,x,y+24,148,8,0x3b5152,3);
 if(maximum>=0)box(p,x,y+24,148*std::min(100,maximum)/100,8,0x708078,3);
 if(value)box(p,x,y+24,148*std::min(100u,value)/100,8,0xe991b0,3);
}
void draw_stat_profile(lv_obj_t* p){
 const auto* m=selected();if(!m)return;const auto st=stats(*m);char text[64];draw_monster_heading(p);
 std::snprintf(text,sizeof(text),"HP %u/%u",m->hp,st.hp);profile_bar(p,text,m->hp,8,62,st.hp);
 std::snprintf(text,sizeof(text),"MP %u/%u",m->mp,st.mp);profile_bar(p,text,m->mp,176,62,st.mp);
 std::snprintf(text,sizeof(text),"ATK %u",st.attack);profile_bar(p,text,st.attack,8,114);
 std::snprintf(text,sizeof(text),"DEF %u",st.defense);profile_bar(p,text,st.defense,176,114);
 std::snprintf(text,sizeof(text),"MAG %u",st.magic);profile_bar(p,text,st.magic,8,166);
 std::snprintf(text,sizeof(text),"SPD %u",st.speed);profile_bar(p,text,st.speed,176,166);
}

void draw_passives(lv_obj_t *p, int y) {
  const auto *m = selected();
  if (!m)
    return;
  char text[100];
  std::snprintf(text, sizeof(text), "%s%s%s",
                m->passiveCount ? passive_names[m->passives[0] % kPassiveCount] : "",
                m->passiveCount > 1 ? " / " : "",
                m->passiveCount > 1 ? passive_names[m->passives[1] % kPassiveCount] : "");
  label(p, text, 8, y, 310);
}
void draw_team_stats(lv_obj_t* p){
 const auto* m=selected();if(!m)return;draw_stat_profile(p);char text[48];std::snprintf(text,sizeof(text),"XP %u",m->xp);label(p,text,8,200,312);draw_passives(p,224);
}
void draw_care_meters(lv_obj_t* p){
 const auto* m=selected();if(!m)return;draw_monster_heading(p);const auto c=careMeters(*m);
 const char* names[]={"Hunger (fed)","Playtime","Talking","Walking","Bath","Affection"};const unsigned values[]={c.hunger,c.play,c.talking,c.walking,c.bath,c.affection};
 for(unsigned i=0;i<6;++i){char text[40];std::snprintf(text,sizeof(text),"%s %u",names[i],values[i]);profile_bar(p,text,values[i],i%2?176:8,62+(i/2)*52);}
 label(p,"Full bars = well cared for",8,218,312,Mint);
}
void draw_monster_menu(lv_obj_t* p){
 const auto* m=selected();if(!m)return;draw_monster_heading(p);
 button(p,"Rename",8,70,148,66,Command::RenameStart,g.selected);
 button(p,"Family",176,70,148,66,Command::FamilyOpen);
 button(p,"Skills",8,154,148,66,Command::Open,static_cast<int>(Panel::Abilities),0,m->pendingSpells!=0||m->activeCount>kEquippedSpellLimit);
 button(p,"Compatibility",176,154,148,66,Command::CompatibilityOpen,g.selected);
}

void draw_egg(lv_obj_t* p);
void draw_monster(lv_obj_t *p) {
 if(selected()&&isEgg(*selected())){draw_egg(p);return;}
 if(g.monsterInfoPage==1)draw_care_meters(p);else if(g.monsterInfoPage==2)draw_monster_menu(p);else draw_team_stats(p);
}
unsigned gift_count(unsigned tier){return g.hooks.bond_gift_count?g.hooks.bond_gift_count(tier):tier==1?g.s->inventory.gifts:0;}
void draw_bond_gifts(lv_obj_t* p,bool link){
 g.giftForLink=link;label(p,"Choose a Bond Gift",8,0,312);
 button(p,"No gift",4,30,320,44,Command::GiftSelect,0);
 unsigned row=0;for(unsigned tier=1;tier<=4;++tier){const auto have=gift_count(tier);if(!have)continue;
  auto* card=button(p,"",4+(row%2)*164,82+(row/2)*74,156,66,Command::GiftSelect,tier);inventory_sprite(card,tier==1?7:10+tier,4,22,32);label(card,hw::bondGiftName(tier),42,2,108);char details[64];const auto bonus=bondGiftBonus(tier);std::snprintf(details,sizeof(details),"%u-star +%u.%02u%%",tier,bonus/100,bonus%100);label(card,details,42,24,108,Mint);std::snprintf(details,sizeof(details),"Owned %u",have);label(card,details,42,44,108,Mint);++row;
 }
 label(p,"Chance only. No guarantee.",8,224,312,Mint);
}
unsigned catalog_count(unsigned item){return g.hooks.catalog_count?g.hooks.catalog_count(item):0;}
ShopOffer ui_shop_offer(unsigned item){return item>=200&&item<200+hw::kCatalogItems?hw::catalogOffer(*g.s,item-200):item>=102&&item<=104?hw::bondGiftOffer(*g.s,item-100):item<unsigned(ShopItem::Count)?shopOffer(*g.s,ShopItem(item)):ShopOffer{"",0,false};}
unsigned ui_shop_owned(unsigned item){return item>=200&&item<200+hw::kCatalogItems?catalog_count(item-200):item>=102&&item<=104?gift_count(item-100):item<unsigned(ShopItem::Count)?shopOwned(*g.s,ShopItem(item)):0;}
unsigned bag_count(unsigned);
unsigned ui_shop_limit(unsigned item){if(g.shopSelling){const auto price=hw::shopSellPrice(item);return price?std::min<unsigned>(bag_count(item),(UINT32_MAX-g.s->inventory.gold)/price):0;}const auto offer=ui_shop_offer(item);return offer.available&&offer.price?std::min(60000u-ui_shop_owned(item),unsigned(g.s->inventory.gold)/offer.price):0;}
const char *bagNames[] = {"Food","Meat","Glazed Meat","Star Roast","Herb","Ether","Wing","Bond Gift","Wood","Stone","Dust","Revival seed","Fine Bond Gift","Rare Bond Gift","Mythic Bond Gift"};
const char *bagDetails[] = {"Reduces hunger.","Give to a wild monster during battle, or use as a growth treat.","Glazed meat with a richer aroma. Offer during battle.","A rare, richly cooked roast. Offer during battle.","Restores missing HP to a party monster anywhere.","Restores missing MP to a party monster anywhere.","Travel to a previously visited eligible destination.","1-star breeding gift. Select just before breeding; improves perfect-IV odds, never guaranteed.","Town rebuilding material.","Town rebuilding material.","Collected crafting material.","Revives a knocked-out party monster with one-third HP.","2-star breeding gift. +0.75 percentage points to perfect-IV odds.","3-star breeding gift. +1.50 percentage points to perfect-IV odds.","4-star breeding gift. +3.00 percentage points to perfect-IV odds. Never a guarantee."};
const char* bag_name(unsigned i){return i<15?bagNames[i]:i<15+hw::kCatalogItems?hw::catalogItems[i-15].name:"";}
const char* bag_detail(unsigned i){return i<15?bagDetails[i]:i<15+hw::kCatalogItems?hw::catalogItems[i-15].detail:"";}
unsigned bag_count(unsigned i) {
  const auto &v = g.s->inventory;
  const unsigned counts[] = {v.food,v.treats[0],v.treats[1],v.treats[2],v.medicine,v.ether,v.feathers,v.gifts,v.wood,v.stone,v.dust,revivalCount(*g.s)};
  return i < 12 ? counts[i] : i<15?gift_count(i-10):i<15+hw::kCatalogItems?catalog_count(i-15):0;
}
// Item rarity is presentation metadata; inventory and save IDs stay unchanged.
constexpr unsigned bagStars[]={1,1,2,3,1,2,1,1,1,1,2,3,2,3,4};
unsigned bag_stars(unsigned i){return i<15?bagStars[i]:i<15+hw::kCatalogItems?hw::catalogItems[i-15].stars:0;}
void item_name(lv_obj_t* p,const char* name,unsigned stars,int x,int y){
 auto* text=label(p,name,x,y,230);lv_obj_set_width(text,LV_SIZE_CONTENT);lv_obj_update_layout(text);
 star_badges(p,stars,x+lv_obj_get_width(text)+6,y+4,12);
}
const char* bagCategories[]={"Story","Food","Meds","Ingredients","Boosts","Coming Soon"};
void draw_bag(lv_obj_t* p){
 for(unsigned category=0;category<6;++category)
  button(p,bagCategories[category],4+(category%2)*166,8+(category/2)*76,152,64,Command::BagCategory,category);
}
void draw_bag_items(lv_obj_t *p) {
 char header[48];std::snprintf(header,sizeof(header),"Gold %lu",static_cast<unsigned long>(g.s->inventory.gold));label(p,header,8,0,312);
 if(g.bagCategory==0){
  unsigned y=34;if(g.hooks.link_owned&&g.hooks.link_owned()){auto* link=button(p,"",4,y,320,54,Command::LinkOpen);inventory_sprite(link,30,4,3,48);item_name(link,"Link",4,62,16);y+=66;}
  if(g.s->chapter.magicStable&(1u<<g.s->chapter.branch)){button(p,"Magic Stable - permanent",4,y,320,54,Command::ChapterOpen,5);y+=66;}
  if(g.s->chapter.repairAccepted)for(unsigned i=g.s->chapter.repairStage;i<3;++i)if(g.s->chapter.partsFound&(1u<<i)){button(p,chapterPart(g.s->chapter.branch,i).name,4,y,320,54,Command::ChapterOpen,0);y+=66;}
  if(y==34){label(p,"No story items yet.",8,44,312);}
  return;
 }
 if(g.bagCategory==5){label(p,"More items are on the way.",8,44,312,Mint);return;}
 static const unsigned groups[]={1,1,1,1,2,2,3,3,3,3,3,2,3,3,3};unsigned row=0;
 if(g.bagCategory==4&&boost_hud_visible()){button(p,"Ongoing item steps",4,34,320,60,Command::BoostInfo);++row;}
 for(unsigned i=0;i<15;++i){if(groups[i]!=g.bagCategory||!bag_count(i))continue;
  auto* card=button(p,"",4,34+row++*72,320,60,Command::BagSelect,i);inventory_sprite(card,i,4,4,48);large_text(label(card,bag_name(i),56,3,240));star_badges(card,bag_stars(i),56,33,10);char count[24];std::snprintf(count,sizeof(count),"x%u",bag_count(i));large_text(label(card,count,252,29,60,Mint));
 }
 for(unsigned i=0;i<hw::kCatalogItems;++i){const auto& item=hw::catalogItems[i];const auto count=catalog_count(i);if(item.category!=g.bagCategory||!count)continue;auto* card=button(p,"",4,34+row++*72,320,60,Command::BagSelect,15+i);landscape_picture(card,art::catalog_item_image(i),4,4,48);large_text(label(card,item.name,56,3,240));star_badges(card,item.stars,56,33,10);char amount[24];std::snprintf(amount,sizeof(amount),"x%u",count);large_text(label(card,amount,252,29,60,Mint));}
 if(!row)label(p,"Nothing in this category yet.",8,44,312,Mint);
}

void draw_bag_action(lv_obj_t *p) {
  char text[80];
  item_name(p,bag_name(g.bagItem),bag_stars(g.bagItem),8,4);
  std::snprintf(text,sizeof(text),"x%u",bag_count(g.bagItem));
  auto* amount=label(p,text,248,4,64);lv_obj_set_style_text_align(amount,LV_TEXT_ALIGN_RIGHT,0);
  auto* detail=label(p,bag_detail(g.bagItem),8,36,230);inventory_sprite(p,g.bagItem,254,38,56);
  if(g.bagItem>=15){const unsigned item=g.bagItem-15;lv_obj_set_width(detail,230);if(item>=8&&item<14&&g.hooks.boost_steps){const unsigned type=item==8?0:(item==9||item==12)?1:(item==10||item==13)?2:3;char steps[64];std::snprintf(steps,sizeof(steps),"Remaining: %u walking steps",g.hooks.boost_steps(type));label(p,steps,8,96,300,Mint);}button(p,(item==7||(item>=8&&item<14))?"Use":"Give",8,128,304,44,Command::BagAction,0);button(p,"Delete",8,184,304,44,Command::BagAction,1);return;}
  if(g.bagItem==7||(g.bagItem>=12&&g.bagItem<15)){label(p,"Select this gift just before breeding.",8,178,304,Mint);return;}
  if(g.bagItem==0||g.bagItem==1||g.bagItem==4||g.bagItem==5||g.bagItem==11)
    button(p,"Give",8,128,304,44,Command::BagAction,0);
  else if(g.bagItem==6)
    button(p,"Use",8,128,304,44,Command::BagAction,0);
  button(p,"Delete",8,184,304,44,Command::BagAction,1);
}
int item_fit(unsigned i){
  if(g.bagItem>=15)return hw::catalogTargetFit(*g.s,g.bagItem-15,i);
  if(i>=g.s->monsterCount||!resident_in_party(i))return -1;
  const auto& m=g.s->monsters[i];if(m.hibernating||!bag_count(g.bagItem))return -1;
  const auto st=stats(m);
  if(g.bagItem==11)return !m.hp?100:-1;
  if(g.bagItem==4||g.bagItem==5){
    if(!m.hp)return -1;
    if(g.bagItem==4)return m.hp&&m.hp<st.hp?int(100u*(st.hp-m.hp)/std::max(1u,unsigned(st.hp))):-1;
    return m.mp<st.mp?int(100u*(st.mp-m.mp)/std::max(1u,unsigned(st.mp))):-1;
  }
  if(m.sleeping)return -1;
  if(g.bagItem==0)return m.hunger?m.hunger:-1;
  if(g.bagItem==1)return m.treatsToday<2?100-m.bond:-1;
  return -1;
}
void draw_bag_give(lv_obj_t *p) {
  label(p,"Give to which monster?",8,0,310);
  unsigned choices[3],count=0;
  for(unsigned slot=0;slot<g.s->partyCount;++slot){unsigned i=g.s->party[slot];if(item_fit(i)>=0)choices[count++]=i;}
  std::stable_sort(choices,choices+count,[](unsigned a,unsigned b){return item_fit(a)>item_fit(b);});
  for(unsigned row=0;row<count;++row){unsigned i=choices[row];const auto& m=g.s->monsters[i];
    auto *entry=button(p,"",4,32+row*64,320,58,Command::BagTarget,i);
    picture(entry,m.species,m.stage,4,2,52,false,static_cast<int>(companion_mood(i)),true,m.sex);label(entry,m.nickname,66,18,246);
  }
  if(!count)label(p,"No eligible companions for this item here.",8,40,310);
}
void draw_bag_delete(lv_obj_t *p) {
  char text[96];
  std::snprintf(text,sizeof(text),"Delete %u of %u %s?",g.bagQuantity,bag_count(g.bagItem),bag_name(g.bagItem));
  g.quantityLabel=label(p,text,8,8,310);
  button(p,"-",8,64,70,44,Command::BagQuantity,-1);
  button(p,"+",242,64,70,44,Command::BagQuantity,1);
  button(p,"All",96,64,128,44,Command::BagQuantity,0);
  button(p,"Confirm Delete",8,132,304,44,Command::BagDiscard);
  label(p,"B: Cancel",8,184,304,Mint);
}
void draw_book(lv_obj_t *p) {
  lv_obj_update_layout(p);
  const int stride=std::max(1,int(lv_obj_get_content_height(p)));
  const int rowHeight=std::max(1,(stride-18)/2);
  const int width=lv_obj_get_content_width(p),column=width/3;
  unsigned visible=0;
  for(unsigned id=0;id<kSpeciesCount;++id){
    if(!speciesVisibleInCatalog(*g.s,id))continue;
    const unsigned page=visible/2,row=visible%2;++visible;
    auto* entry=box(p,0,page*stride+row*rowHeight,width,rowHeight-4,0x2b4545,4);
    char name[64];std::snprintf(name,sizeof(name),"%02u  %s",id+1,g.s->catalog[id]?kSpecies[id].name:"???");
    auto* title=label(entry,name,6,2,width-12);lv_obj_set_width(title,LV_SIZE_CONTENT);lv_obj_update_layout(title);if(g.s->catalog[id])star_badges(entry,speciesStars(id),12+lv_obj_get_width(title),5,10);
    const int size=std::max(1,std::min(86,rowHeight-46));
    for(unsigned stage=1;stage<=3;++stage){
      const bool collected=dexStageCollected(*g.s,id,stage);
      const int x=int(stage-1)*column;
      picture(entry,id,stage,x+(column-size)/2,24,size,!collected);
      auto* caption=label(entry,stage==1?"Baby":stage==2?"Young":"Adult",x,24+size,column,collected?Cream:Mint);
      lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);
    }
    if(g.s->catalog[id])bind(entry,Command::DexInspect,id);
  }
}
const char* dex_flavor(unsigned id){
 static const char* const text[]={
 "Dewdrop saves its brightest glow for familiar faces. A happy one leaves tiny rings of light on the floor.",
 "Spriggle carefully folds a fresh leaf each morning. It pretends the leaf is a helmet whenever anyone is watching.",
 "Mossmellow lets tired friends lean against its fleece. Its mushrooms tilt toward whoever needs company most.",
 "Bellibloom chimes softly when someone returns home. No two of its welcome songs are quite alike.",
 "Bramblebuck carries fallen seeds in its antlers. It pauses on long journeys to plant them beside the trail.",
 "Wickwyrm tries to look fierce, then sneezes a spark. It is terribly proud when someone calls the spark impressive.",
 "Coalcoat warms cold stones for its friends to sit on. It always saves the warmest one for itself.",
 "Kilnram sleeps beside unfinished pottery. By morning, even the smallest clay cup is warm to the touch.",
 "Abacrab counts everything except the favors it does for friends. Those, it insists, do not belong on an abacus.",
 "Bytebat rehearses little clicks before joining a conversation. Its ears twitch whenever a new idea surprises it.",
 "Socktopus borrows socks that have lost their partners. It believes every lonely thing deserves another chance.",
 "Turnipunk sticks out its leafy fringe when embarrassed. Beneath the swagger, it remembers every small kindness.",
 "Jellyjester rehearses a grand bow before every performance. Applaud too early and it starts the whole act again.",
 "Lanternoodle dims its glow when a companion falls asleep. On a dark road, it always bounds a little closer.",
 "Cogglefin proudly displays every polished bead. It will trade the shiniest one for a story it has never heard.",
 "Hushmallow settles where arguments have gone quiet. Friends often find themselves speaking more gently around it.",
 "Prismantler tilts its antlers to scatter color across the ground. Young companions chase the colors as it walks.",
 "Orbitoad gives each of its pebble moons a name. It notices immediately if someone has rearranged their orbits.",
 "Aurorook makes room beneath its wings without being asked. Its crown glows softly when the whole flock is safe.",
 "Wishmane listens patiently to wishes whispered in secret. It never repeats them, even to its closest friends.",
 "Nythera polishes its crystal armor beneath the stars. The smallest friendly touch makes its grand, solemn pose wobble.",
 "Silverdrop flashes through the northwestern toxic wastes like a coin in moonlight. A patient team may land a lucky hit; very few persuade one to stay."
 };
 if(id<sizeof(text)/sizeof(*text)){return text[id];}
 return chapter_species_flavor(id);
}
void draw_dex_entry(lv_obj_t* p){
 const unsigned id=g.inspectedSpecies;
 if(id>=kSpeciesCount||!g.s->catalog[id]||!at_desk()){label(p,"This entry has not been collected.",4,12,316);return;}
 const auto& species=kSpecies[id];
 for(unsigned stage=1;stage<=3;++stage){
  const bool collected=dexStageCollected(*g.s,id,stage);
  const int x=4+int(stage-1)*108;picture(p,id,stage,x,8,96,!collected);
  auto* caption=label(p,stage==1?"Baby":stage==2?"Young":"Adult",x,110,100,collected?Cream:Mint);lv_obj_set_style_text_align(caption,LV_TEXT_ALIGN_CENTER,0);
 }
 auto* name=label(p,species.name,4,146,316);large_text(name);lv_obj_set_width(name,LV_SIZE_CONTENT);lv_obj_update_layout(name);star_badges(p,speciesStars(id),12+lv_obj_get_width(name),150,14);
 label(p,species.description,4,218,316,Mint);
 label(p,dex_flavor(id),4,294,316);
 static const char* const families[]={"Grove","Ember","Gear","Odd"};char text[160];
 std::snprintf(text,sizeof(text),"%s | %s",families[unsigned(species.family)],speciesCombatRole(id));label(p,text,4,420,316);
 std::snprintf(text,sizeof(text),"Dex no. %02u | %u star%s",id+1,speciesStars(id),speciesStars(id)==1?"":"s");label(p,text,4,462,316);
 const auto guide=speciesFieldGuide(id);
 if(guide.habitats){
  static const char* const lands[]={"Grasslands","Forest","Mountains","Desert","Water","Town","Toxic wastes","Shoreline"};std::snprintf(text,sizeof(text),"Habitat: ");
  for(unsigned i=0;i<8;++i){if(guide.habitats&(1u<<i)){const auto n=std::strlen(text);std::snprintf(text+n,sizeof(text)-n,"%s%s",n>9?", ":"",lands[i]);}}
  label(p,text,4,520,316);
  std::snprintf(text,sizeof(text),"Active: ");static const char* const times[]={"Morning","Day","Dusk / night"};
  for(unsigned i=0;i<3;++i){if(guide.periods&(1u<<i)){const auto n=std::strlen(text);std::snprintf(text+n,sizeof(text)-n,"%s%s",n>8?", ":"",times[i]);}}
  label(p,text,4,608,316);
 }else label(p,species.breedOnly?"Found through breeding.":"A town guardian; not a normal wild encounter.",4,520,316,Mint);
 // Do not reveal undiscovered parents, special formulas or future species.
 label(p,"A species record stays here even after a companion leaves your team.",4,716,316,Mint);
}
#include "world_map.inc"
void draw_map(lv_obj_t *p) {
  auto* viewport=map_viewport(p,0,map_hud_height(),W,map_view_height());
  g.mapViewport=viewport;
  lv_obj_add_event_cb(viewport,map_pan,LV_EVENT_ALL,nullptr);
  auto* canvas=box(viewport,0,0,9*g.mapScale,9*g.mapScale,MapFog);
  for(unsigned cell=0;cell<81;++cell)draw_map_tile(canvas,cell,g.mapScale,false);
  const int controls=SCENE_H-50;
  lv_obj_set_ext_click_area(button(p,"-",6,controls,44,44,Command::MapScale,-8),0);
  lv_obj_set_ext_click_area(button(p,"+",164,controls,44,44,Command::MapScale,8),0);
  lv_obj_set_ext_click_area(button(p,"Nearby",214,controls,148,44,Command::Open,static_cast<int>(Panel::MapInfo)),0);
  const char* headings[]={"North","East","South","West"};char text[72];
  std::snprintf(text,sizeof(text),"%s",headings[g.s->world.direction%4]);
  auto* direction=button(p,text,54,controls,106,44,Command::Open,static_cast<int>(Panel::Directions));
  lv_obj_set_ext_click_area(direction,0);lv_obj_set_style_text_font(direction,&lv_font_montserrat_18,0);lv_obj_set_style_text_color(direction,lv_color_hex(0xffffff),0);
  std::snprintf(text,sizeof(text),"Today: %llu steps",static_cast<unsigned long long>(g.hooks.daily_steps?g.hooks.daily_steps():0));
  unsigned first=lv_obj_get_child_count(p);hud_label(p,text,8,2,W-16);for(unsigned i=0;i<5;++i)g.mapDailyHud[i]=lv_obj_get_child(p,first+i);
  std::snprintf(text,sizeof(text),"Lifetime: %llu steps",static_cast<unsigned long long>(g.s->totalSteps));
  first=lv_obj_get_child_count(p);hud_label(p,text,8,28,W-16);for(unsigned i=0;i<5;++i)g.mapLifetimeHud[i]=lv_obj_get_child(p,first+i);
  draw_boost_hud(p,54);
}
void draw_map_info(lv_obj_t *p) {
  const bool boosts=boost_hud_visible();if(boosts)draw_boost_hud(p,0);
  char text[64];
  std::snprintf(text, sizeof(text), "Current square: %u, %u",
      static_cast<unsigned>(g.s->world.x), static_cast<unsigned>(g.s->world.y));
  label(p, text, 8, boosts?32:0, 310, Mint);
  if (g.s->world.inTown || currentTown(*g.s)>=0 || atHome(*g.s)) {
    auto* detail=label(p, "Town / home tile. See local trail species below.", 8, boosts?56:23, 310);if(boosts)lv_obj_set_style_text_font(detail,&lv_font_montserrat_14,0);
  } else {
    auto* detail=label(p, "Wild monsters on this square", 8, boosts?56:23, 310);if(boosts)lv_obj_set_style_text_font(detail,&lv_font_montserrat_14,0);
  }
  unsigned char local[3]{};
  const unsigned n = g.s->chapter.region?chapterNearbySpecies(*g.s,local):nearbySpecies(*g.s, local);
  for (unsigned i=0; i<n; ++i) {
    const unsigned species=local[i];
    const bool known=g.s->catalog[species];
    const int y=boosts?96+i*50:65+i*58;
    auto *entry=box(p, 4, y, 320, boosts?46:54, 0x294443, 4);
    picture(entry, species, 3, 4, 2, boosts?40:48, !known);
    auto* name=label(entry, known?kSpecies[species].name:"Undiscovered", 64, 5, 250);if(boosts)lv_obj_set_style_text_font(name,&lv_font_montserrat_14,0);
    if (known) star_badges(entry, speciesStars(species), 64, 28);
    else label(entry, "Unknown species", 64, 28, 245, Mint);
  }
}
unsigned compatibility_score(unsigned a, unsigned b) {
  const auto x=g.s->monsters[a].id, y=g.s->monsters[b].id;
  return g.hooks.pair_compatibility ? g.hooks.pair_compatibility(x,y) : affection(*g.s,x,y);
}
void draw_compatibility_list(lv_obj_t* p) {
  if(g.parentA>=g.s->monsterCount)return;
  struct Candidate {unsigned index, score;};
  Candidate choices[kMaxMonsters]; unsigned count=0;
  for(unsigned i=0;i<g.s->monsterCount;++i) {
    if(!local_resident(i)||i==g.parentA||g.s->monsters[i].sex==g.s->monsters[g.parentA].sex)continue;
    const unsigned score=compatibility_score(g.parentA,i);
    if(score)choices[count++]={i,score};
  }
  std::stable_sort(choices,choices+count,[](const Candidate&a,const Candidate&b){return a.score>b.score;});
  label(p,"* Not ready to breed",8,0,310);
  if(!count)label(p,"No compatible bonds yet.",8,48,310);
  for(unsigned n=0;n<count;++n) {
    const auto& c=choices[n]; const auto& m=g.s->monsters[c.index];
    char text[96];std::snprintf(text,sizeof(text),"%s%s\nCompatibility %u / 100",m.nickname,breed_pair(g.parentA,c.index)?"":" *",c.score);
    auto* card=button(p,text,8,32+n*72,310,66,Command::CompatibilitySelect,c.index);
    (void)card;
  }
}
void draw_pair(lv_obj_t *p) {
  if (g.parentA >= g.s->monsterCount || g.parentB >= g.s->monsterCount)
    return;
  const auto &a = g.s->monsters[g.parentA];
  const auto &b = g.s->monsters[g.parentB];
  auto *first = companion_picture(p,g.parentA,12,8,100);
  auto *second = companion_picture(p,g.parentB,218,8,100);
  auto *heart = lv_image_create(p);
  safe_image_source(heart, &icons[static_cast<int>(Icon::Heart)].d);
  lv_image_set_scale(heart, 512);
  lv_obj_set_pos(heart, 156, 44);
  heart_meter(p, compatibility_score(g.parentA, g.parentB), 28, 125, 272);
  label(p, a.nickname, 8, 105, 130);
  label(p, b.nickname, 198, 105, 130);
  bool kin = false;
  const auto status = g.s->archiveHead.sequence
      ? (g.hooks.family_related ? g.hooks.family_related(a.id, b.id, kin) : ArchiveStatus::Unsupported)
      : (kin = related(*g.s, a.id, b.id), ArchiveStatus::Ok);
  if (status != ArchiveStatus::Ok) {
    label(p, "Family records unavailable. Try again.", 12, 153, 304);
    return;
  }
  const bool paired = a.bred || b.bred;
  const bool thisCouple = a.partnerId == b.id && b.partnerId == a.id;
  label(p,
        kin      ? LV_SYMBOL_WARNING
        : paired ? (thisCouple ? LV_SYMBOL_OK : LV_SYMBOL_CLOSE)
                 : LV_SYMBOL_SHUFFLE,
        147, 153, 80);
  if (kin || (paired && !thisCouple)) {
    lv_image_set_rotation(first, -100);
    lv_image_set_rotation(second, 100);
  }
  if (g.s->breederUnlocked && g.s->world.inTown && currentTown(*g.s) == 2 && !kin && !paired && breed_pair(g.parentA,g.parentB))
    button(p, LV_SYMBOL_PLUS, 174, 196, 146, 43, Command::Breed);

  if(breedingSpellOptions(a,b).childSpecies==20)label(p,"Nythera: use Link > Breed with a friend.",8,252,312);
}
unsigned link_quest(){return g.hooks.link_quest_phase?g.hooks.link_quest_phase():0;}
void draw_link_quest(lv_obj_t* p){
 const unsigned phase=link_quest();label(p,"Neri's workshop",8,0,312,Mint);
 if(!phase){label(p,"A machine can carry a signal. But a thought needs someone who knows how to listen. Will you help me finish the Link?",8,36,312);button(p,"Help Neri",4,172,320,52,Command::LinkQuestAccept);}
 else if(phase<3){label(p,"Raise an adult Hushmallow from breeding. Bring it in your party with 80 affection, awake and healthy. It can teach you Mindlink.",8,34,312);auto* teach=button(p,"Learn from my monster",4,172,320,52,Command::LinkLearnStart);if(hw::readyMindlinkTeacher(*g.s)<0)lv_obj_add_state(teach,LV_STATE_DISABLED);}
 else if(phase==3){label(p,"You learned Mindlink! Neri can build the device with 3 Wood, 2 Stone and 1 Magic dust.",8,36,312);button(p,"Build the Link",4,172,320,52,Command::LinkBuild);}
 else{label(p,"Your Link is ready. Your companion taught you the skill; you keep it even when it leaves your party.",8,36,312);button(p,"How to use my Link",4,172,320,52,Command::LinkLessonReplay);}
}
void draw_link_teach(lv_obj_t* p){
 const int teacher=hw::readyMindlinkTeacher(*g.s);if(teacher<0){label(p,"Bring an awake adult Hushmallow with 80 affection.",8,32,312);return;}
 avatar_picture(p,g.playerProfile.avatar,36,8,72);companion_picture(p,teacher,190,0,96);label(p,"A warm thought reaches you. Your companion patiently shows you how to answer.",8,112,312);button(p,"Learn Mindlink",4,184,320,48,Command::LinkLearnConfirm);
}
void draw_link_effects(lv_obj_t* p);
void draw_link_live(lv_obj_t* p){
 using hw::LinkOp;using hw::LinkPage;
 const auto* v=g.hooks.link_view?g.hooks.link_view():nullptr;
 auto action=[&](const char* text,int x,int y,int w,LinkOp op,unsigned value=0){return button(p,text,x,y,w,48,Command::LinkControl,unsigned(op),value);};
 if(!v){label(p,"Watch-to-watch Link is available on the handheld. This phone preview cannot connect to a watch.",8,18,312);return;}
 if(g.linkUiPage==90){label(p,"Leave this Link session?",8,12,312);label(p,"A confirmed trade or breeding stays saved for recovery.",8,64,312);action("Leave",4,160,156,LinkOp::End);button(p,"Stay",172,160,152,48,Command::LinkScreen,0);return;}
 const bool idle=v->page==LinkPage::Closed||v->page==LinkPage::Result||v->page==LinkPage::Error;
 if(idle&&g.linkUiPage==1){
  char text[32];std::snprintf(text,sizeof(text),"Code: %c %c %c",g.linkCode[0]?g.linkCode[0]:'_',g.linkCode[1]?g.linkCode[1]:'_',g.linkCode[2]?g.linkCode[2]:'_');label(p,text,38,0,280);
  for(unsigned i=0;i<9;++i){char digit[2]={char('1'+i),0};button(p,digit,4+(i%3)*108,45+(i/3)*52,104,46,Command::LinkDigit,i+1);}
  button(p,"Clear",4,201,104,46,Command::LinkDigit,10);button(p,"0",112,201,104,46,Command::LinkDigit,0);auto* join=button(p,"Join",220,201,104,46,Command::LinkDigit,11);if(std::strlen(g.linkCode)!=3)lv_obj_add_state(join,LV_STATE_DISABLED);return;
 }
 if(idle){label(p,v->page==LinkPage::Closed?"Link":v->detail,8,8,312);action("Create Link",4,110,320,LinkOp::Host);button(p,"Join Link",4,170,320,48,Command::LinkScreen,1);button(p,"How to use",4,230,320,44,Command::Open,static_cast<int>(Panel::LinkHowTo));return;}
 switch(v->page){
 case LinkPage::Hosting:{char code[16];std::snprintf(code,sizeof(code),"%03u",v->code);label(p,"Your Link code",8,8,312);auto* n=label(p,code,78,52,240);lv_obj_set_style_text_font(n,&lv_font_montserrat_24,0);label(p,"Your friend chooses Join Link and enters these three numbers.",8,116,312);label(p,"B cancels. Code expires after 2 minutes.",8,224,312,Mint);break;}
 case LinkPage::Joining:label(p,"Finding your friend...",8,24,312);label(p,"Keep the watches nearby. B cancels.",8,108,312);break;
 case LinkPage::HostApproval:label(p,v->peer,8,8,312);label(p,"Allow this player to connect?",8,58,312);action("Accept",4,158,156,LinkOp::AcceptPeer);action("Decline",172,158,152,LinkOp::Decline);break;
 case LinkPage::WaitingApproval:label(p,v->peer,8,8,312);label(p,"Waiting for the host to accept...",8,78,312);break;
 case LinkPage::Ready:label(p,v->peer,8,8,312);if(v->hosting){action("Battle",4,76,320,LinkOp::InviteBattle);action("Trade",4,138,320,LinkOp::InviteTrade);action("Breed",4,198,320,LinkOp::InviteBreed);}else label(p,"Connected! Your friend can invite you to battle, trade or breed.",8,78,312);label(p,"B ends Link and switches Bluetooth off.",8,262,312,Mint);break;
 case LinkPage::Invitation:label(p,v->detail,8,14,312);if(!v->hosting){action("Accept",4,176,156,LinkOp::AcceptInvite);action("Decline",172,176,152,LinkOp::Decline);}break;
 case LinkPage::Battle:{const auto& b=v->battle;const auto& mine=b.team[v->side][b.active[v->side]].monster;const auto& enemy=b.team[1-v->side][b.active[1-v->side]].monster;
  if(b.replacing[v->side]||g.linkUiPage==3){label(p,"Choose your next monster",8,0,312);for(unsigned i=0;i<b.count[v->side];++i){const auto& m=b.team[v->side][i].monster;char text[80];std::snprintf(text,sizeof(text),"%s Lv%u HP%u%s",m.nickname,m.level,m.hp,m.hp?"":" KO");auto* choice=action("",4,42+i*66,320,b.replacing[v->side]?LinkOp::Replace:LinkOp::Switch,i);label(choice,text,56,12,250);picture(choice,m.species,m.stage,6,0,44,false,-1,false,m.sex);if(!m.hp||(!b.replacing[v->side]&&i==b.active[v->side]))lv_obj_add_state(choice,LV_STATE_DISABLED);}return;}
  if(g.linkUiPage==2){char title[48];std::snprintf(title,sizeof(title),"Spells - MP %u",mine.mp);label(p,title,8,0,312);for(unsigned i=0;i<equippedSpellCount(mine);++i){const unsigned spell=mine.activeSpells[i];const auto& def=spellDefinition(spell);char text[80];std::snprintf(text,sizeof(text),"%s %u MP",def.name,def.mpCost);auto* cast=action(text,4,38+i*62,320,LinkOp::Spell,spell);lv_obj_set_height(cast,54);if(!spellUnlocked(mine,spell)||mine.mp<def.mpCost||b.chosen[v->side])lv_obj_add_state(cast,LV_STATE_DISABLED);}return;}
  char title[72];std::snprintf(title,sizeof(title),"%s Lv%u HP%u",enemy.nickname,enemy.level,enemy.hp);label(p,title,8,0,312);heart_meter(p,enemy.hp*100/std::max(1u,unsigned(stats(enemy).hp)),8,31,312);g.enemySprite=picture(p,enemy.species,enemy.stage,80,42,154,false,-1,false,enemy.sex);draw_link_effects(p);
  std::snprintf(title,sizeof(title),"%s HP%u MP%u",mine.nickname,mine.hp,mine.mp);label(p,title,8,200,312);
  if(b.chosen[v->side]||b.replacing[1-v->side])label(p,"Waiting for your friend...",8,242,312);else{action("Attack",4,234,100,LinkOp::Attack);button(p,"Spells",114,234,100,48,Command::LinkScreen,2);button(p,"Switch",224,234,100,48,Command::LinkScreen,3);}break;}
 case LinkPage::TradeSelect:{label(p,v->breeding?"Choose your adult parent":v->hasLocalOffer?"Offer sent. Waiting...":"Choose a monster to offer",8,0,312);unsigned ids[kMaxMonsters],count=0;for(unsigned i=0;i<g.s->monsterCount;++i){const auto& m=g.s->monsters[i];if(!local_resident(i))continue;if(v->breeding?(hw::linkBreedEligible(*g.s,i)&&(!v->hasPeerOffer||m.sex!=v->peerOffer.sex)):!isEgg(m)&&!m.bred&&!m.partnerId&&!m.sleeping&&!m.hibernating&&m.hp)ids[count++]=i;}
  for(unsigned n=g.linkRosterPage*3;n<std::min(count,g.linkRosterPage*3+3);++n){const auto& m=g.s->monsters[ids[n]];char text[64];std::snprintf(text,sizeof(text),"%s %s Lv%u",m.nickname,m.sex==unsigned(Sex::Male)?"M":"F",m.level);auto* row=action(text,4,44+(n%3)*62,320,LinkOp::Offer,ids[n]);companion_picture(row,ids[n],4,0,44);}
  if(!count)label(p,v->breeding?"Bring an awake adult in your team and 1 Food. Keep a backup fighter, or use a home/nursery.":"No available companions to trade.",8,74,312);
  if(count>3)button(p,"Next page",4,236,320,44,Command::LinkScreen,10+((g.linkRosterPage+1)*3<count?g.linkRosterPage+1:0));
  break;}
 case LinkPage::TradeReview:{
  if(v->breeding){
    if(g.linkUiPage==6){draw_bond_gifts(p,true);break;}
    if(g.linkUiPage==5){
      unsigned ids[kSpellCount],count=0,selected=0;for(unsigned spell=0;spell<kSpellCount;++spell){if(v->availableInherited&(1u<<spell))ids[count++]=spell;if(v->inherited&(1u<<spell))++selected;}
      char title[48];std::snprintf(title,sizeof(title),"Your egg: %u / 3 spells",selected);label(p,title,8,0,312);
      if(g.linkRosterPage*3>=count)g.linkRosterPage=0;
      for(unsigned n=g.linkRosterPage*3;n<std::min(count,g.linkRosterPage*3+3);++n){const auto spell=ids[n];char text[80];std::snprintf(text,sizeof(text),"%s %s",v->inherited&(1u<<spell)?"+":"-",spellDefinition(spell).name);auto* choice=action(text,4,42+(n%3)*54,320,LinkOp::SelectInherited,spell);if(v->localConfirmed)lv_obj_add_state(choice,LV_STATE_DISABLED);}
      if(!count)label(p,"No inheritable spells from these parents. Your egg still learns its three natural spells.",8,48,312);
      if(count>3)button(p,"Next page",4,220,156,44,Command::LinkScreen,100+((g.linkRosterPage+1)*3<count?g.linkRosterPage+1:0));
      auto* done=action("Done",172,220,152,LinkOp::ReviewInherited);lv_obj_set_height(done,44);break;
    }
    label(p,"Your parent",8,0,132);label(p,"Their parent",176,0,130);gender_symbol(p,v->localOffer.sex,140,2);gender_symbol(p,v->peerOffer.sex,306,2);
    picture(p,v->localOffer.species,3,34,26,64,false,-1,false,v->localOffer.sex);picture(p,v->peerOffer.species,3,202,26,64,false,-1,false,v->peerOffer.sex);
    auto* ownName=label(p,v->localOffer.nickname,8,91,152);lv_obj_set_height(ownName,22);lv_label_set_long_mode(ownName,LV_LABEL_LONG_DOT);
    auto* peerName=label(p,v->peerOffer.nickname,176,91,152);lv_obj_set_height(peerName,22);lv_label_set_long_mode(peerName,LV_LABEL_LONG_DOT);
    if(!v->breedValid){label(p,v->detail,8,140,312);action("Change parent",4,232,320,LinkOp::ChangeOffer);break;}
    char result[80];std::snprintf(result,sizeof(result),"%s egg%s",v->childSpecies<kSpeciesCount?kSpecies[v->childSpecies].name:"Unknown",v->childSpecies<kSpeciesCount&&g.s->catalog[v->childSpecies]?" (Known)":" (New)");label(p,result,8,113,312);
    char gifts[80],odds[80];std::snprintf(gifts,sizeof(gifts),"Your gift: %u-star   Friend: %u-star",v->giftTier,v->peerGiftTier);label(p,gifts,8,135,312);
    label(p,"Parents leave forever. 1 Food each.",8,155,312);
    const auto chance=perfectBreedChance(v->localOffer,v->peerOffer,0,v->giftTier,true,v->peerGiftTier);std::snprintf(odds,sizeof(odds),"Perfect IV: %u.%02u%% per egg",chance/100,chance%100);label(p,odds,8,175,312,Mint);
    auto* gift=button(p,"Bond Gift",4,196,156,38,Command::LinkScreen,6);if(v->localConfirmed)lv_obj_add_state(gift,LV_STATE_DISABLED);
    button(p,"Choose spells",172,196,152,38,Command::LinkScreen,5);
    auto* confirm=action(v->localConfirmed?"Confirmed":"Confirm",4,240,156,LinkOp::ConfirmTrade);lv_obj_set_height(confirm,38);if(!v->breedValid||v->localConfirmed||(v->needsSpellChoice&&!v->spellsReviewed))lv_obj_add_state(confirm,LV_STATE_DISABLED);
    auto* change=action("Change parent",172,240,152,LinkOp::ChangeOffer);lv_obj_set_height(change,38);if(v->localConfirmed)lv_obj_add_state(change,LV_STATE_DISABLED);
    break;
  }
  if(g.linkUiPage==4){const auto a=stats(v->localOffer),b=stats(v->peerOffer);char t[160];std::snprintf(t,sizeof(t),"Yours / Theirs\nHP %u / %u   MP %u / %u\nATK %u / %u DEF %u / %u\nMAG %u / %u SPD %u / %u",a.hp,b.hp,a.mp,b.mp,a.attack,b.attack,a.defense,b.defense,a.magic,b.magic,a.speed,b.speed);label(p,t,8,8,312);button(p,"Back to exchange",4,224,320,48,Command::LinkScreen,0);break;}
  label(p,"You give         You get",8,0,312);picture(p,v->localOffer.species,v->localOffer.stage,30,28,100,false,-1,false,v->localOffer.sex);picture(p,v->peerOffer.species,v->peerOffer.stage,195,28,100,false,-1,false,v->peerOffer.sex);char t[80];std::snprintf(t,sizeof(t),"%s %s Lv%u",v->localOffer.nickname,v->localOffer.sex==unsigned(Sex::Male)?"M":"F",v->localOffer.level);label(p,t,8,136,312);std::snprintf(t,sizeof(t),"For %s %s Lv%u",v->peerOffer.nickname,v->peerOffer.sex==unsigned(Sex::Male)?"M":"F",v->peerOffer.level);label(p,t,8,165,312);button(p,"Compare stats",4,202,156,44,Command::LinkScreen,4);auto* yes=action(v->localConfirmed?"Confirmed":"Confirm",172,202,152,LinkOp::ConfirmTrade);if(v->localConfirmed)lv_obj_add_state(yes,LV_STATE_DISABLED);label(p,"Both confirm = final. B cancels before exchange.",8,254,312,Mint);break;}
 case LinkPage::Recovering:label(p,"Saving the exchange",8,12,312);label(p,v->detail,8,70,312);label(p,"Keep both watches on. B closes for now; reconnect to recover.",8,174,312,Mint);break;
 default:label(p,v->detail,8,20,312);break;
 }
}
void draw_link_howto(lv_obj_t* p){
 const unsigned page=std::min(4u,g.linkUiPage);
 const char* lessons[]={"Open Bag > Story > Link. One player taps Create Link. The other taps Join Link and enters the same three numbers.","Keep both watches nearby. The host sees the joining player's name and taps Accept. B ends Link and turns Bluetooth off.","The host chooses Battle; the friend accepts. Your featured monster leads. Choose one attack or spell each turn. No items. Choose a replacement after a knockout.","For Trade, both choose a monster. Compare stats and review the pair. Both must Confirm. Then the exchange is final and saved. If interrupted, reconnect with that same player to finish.","For Breed, each player offers one unrelated adult of opposite gender. Bring 1 Food each. Review the species, choose up to three inherited spells, then both confirm. Parents leave forever; one egg is saved on each watch. Nythera needs Wishmane + Aurorook here."};
 label(p,lessons[page],8,12,312);if(page<4)button(p,"Next",4,196,320,48,Command::LinkScreen,page+1);else button(p,"Try my Link",4,196,320,48,Command::LinkOpen);
}
void draw_breed_preview(lv_obj_t* p){
 const auto plan=(g.hooks.breed_options?g.hooks.breed_options(g.parentA,g.parentB):breedingSpellOptions(*g.s,g.parentA,g.parentB));if(plan.childSpecies>=kSpeciesCount){label(p,"Family records are unavailable. Nothing was spent. B: Back",8,30,312);return;}
 egg_picture(p,132,0,64);label(p,kSpecies[plan.childSpecies].name,8,72,312);
 label(p,g.s->catalog[plan.childSpecies]?"Previously collected":"New to your Dex!",8,102,312,Mint);
 label(p,"2 Food per attempt. Parents leave only when an egg is laid.",8,134,312);
 button(p,"Continue",4,182,320,48,Command::BreedProceed);
}
void draw_eggs(lv_obj_t* p,int offset=0){
 unsigned row=0;for(unsigned i=0;i<g.s->monsterCount;++i){const auto& egg=g.s->monsters[i];if(!isEgg(egg)||!local_resident(i))continue;
  auto* card=button(p,"",4,offset+row++*72,320,66,Command::EggSelect,i);egg_picture(card,4,6,48,perfectIVs(egg));label(card,kSpecies[egg.species].name,64,5,226);label(card,eggBlessingAvailable(*g.s,egg)?"Blessing available":"Come back tomorrow",64,33,226,Mint);
 }
 if(!row)label(p,"No eggs in your nursery yet.",8,offset+24,312);
}
void draw_egg(lv_obj_t* p){
 if(g.selected>=g.s->monsterCount||!isEgg(g.s->monsters[g.selected]))return;
 const auto& egg=g.s->monsters[g.selected];
 egg_picture(p,132,0,64,perfectIVs(egg));label(p,kSpecies[egg.species].name,8,72,260);gender_symbol(p,egg.sex,300,74);
 label(p,!eggBlessingAvailable(*g.s,egg)?"Today's attempt is used.\nCome back tomorrow, or hatch now.":"Daily blessing: 50% chance to change gender. One free prayer per egg per day at the Mossmarket shrine.",8,106,312);
 auto* bless=button(p,"Pray",4,176,156,52,Command::EggBless);if(!eggBlessingAvailable(*g.s,egg)||!at_egg_shrine()){lv_obj_remove_flag(bless,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_state(bless,LV_STATE_DISABLED);}
 button(p,"Hatch egg",168,176,156,52,Command::EggHatch);
}
void draw_inheritance(lv_obj_t *p) {
  if (g.parentA >= g.s->monsterCount || g.parentB >= g.s->monsterCount)
    return;
  const auto plan = (g.hooks.breed_options?g.hooks.breed_options(g.parentA,g.parentB):breedingSpellOptions(*g.s,g.parentA,g.parentB));
  bool passives[kPassiveCount]{};
  for (auto index : {g.parentA, g.parentB}) {
    auto &m = g.s->monsters[index];
    for (unsigned i = 0; i < m.passiveCount; ++i)
      if (m.passives[i] < kPassiveCount)
        passives[m.passives[i]] = true;
  }
  char caption[40];
  std::snprintf(caption, sizeof(caption), "Inherited %u / %u", __builtin_popcount(g.spellMask),
                kInheritedSpellLimit);
  label(p, caption, 8, 0, 310);
  int y = 0;
  for (unsigned i = 0; i < kSpellCount; ++i)
    if (plan.inheritedMask & (1u << i)) {
      char n[40];
      std::snprintf(n, sizeof(n), "%s %s", g.spellMask & (1u << i) ? LV_SYMBOL_OK : LV_SYMBOL_PLUS,
                    spellDefinition(i).name);
      char detail[64];
      spell_metadata(i, detail, sizeof(detail));
      spell_card(p, n, detail, i, 2 + (y % 2) * 164, 24 + (y / 2) * 74, 158, Command::SpellToggle);
      ++y;
    }
  if (!y)
    label(p, "No inherited spells available.", 8, 27, 310);
  int row = 24 + std::max(1, (y + 1) / 2) * 74 + 4;
  std::snprintf(caption, sizeof(caption), "Passive %u / 1", __builtin_popcount(g.passiveMask));
  label(p, caption, 8, row, 310);
  row += 24;
  int passive = 0;
  for (int i = 0; i < int(kPassiveCount); ++i)
    if (passives[i]) {
      char n[40];
      std::snprintf(n, sizeof(n), "%s %s",
                    g.passiveMask & (1u << i) ? LV_SYMBOL_OK : LV_SYMBOL_PLUS, passive_names[i]);
      button(p, n, 2 + (passive % 2) * 164, row + (passive / 2) * 48, 158, 42,
             Command::PassiveToggle, i);
      ++passive;
    }
  row += ((passive + 1) / 2) * 48;
  char giftText[64];std::snprintf(giftText,sizeof(giftText),"Gift: %s",hw::bondGiftName(g.breedGiftTier));button(p,giftText,4,row+4,320,44,Command::GiftOpen);row+=52;
  button(p, g.spellMask ? "Keep selected" : "Keep no spells", 50, row + 4, 228, 44,
         Command::BreedConfirm);
}
void draw_clock(lv_obj_t *p) {
  int vals[] = {g.clock, g.bed, g.wake};
  const char *captions[] = {"Clock", "Bedtime", "Wake"};
  char text[32];
  for (int i = 0; i < 3; ++i) {
    label(p, captions[i], 6, i * 66 + 3, 120);
    std::snprintf(text, sizeof(text), "%02d:%02d", vals[i] / 60, vals[i] % 60);
    label(p, text, 124, i * 66 + 3, 90);
    button(p, "-", 222, i * 66, 46, 44, Command::ClockChange, i, -15);
    button(p, "+", 278, i * 66, 46, 44, Command::ClockChange, i, 15);
  }
  button(p, LV_SYMBOL_OK, 76, 205, 176, 42, Command::ClockSave);
}
void capture_wifi_input();
void keyboard_event(lv_event_t *e) {
  if(g.ioBusy)return;
  auto *keyboard = static_cast<lv_obj_t *>(lv_event_get_user_data(e));
  if (lv_event_get_code(e) == LV_EVENT_FOCUSED) {
    auto *target = static_cast<lv_obj_t *>(lv_event_get_target(e));
    capture_wifi_input();
    g.wifiEditingPassword = target == g.wifiPassword;
    lv_keyboard_set_textarea(keyboard, target);
    lv_keyboard_set_mode(keyboard,g.wifiEditingPassword?g.wifiPasswordMode:g.wifiSsidMode);
  }
}
void capture_wifi_input() {
  if(g.wifiKeyboard){const auto mode=lv_keyboard_get_mode(g.wifiKeyboard);const auto* target=lv_keyboard_get_textarea(g.wifiKeyboard);if(target==g.wifiSsid)g.wifiSsidMode=mode;else if(target==g.wifiPassword)g.wifiPasswordMode=mode;}
  if (g.wifiSsid){
    std::snprintf(g.wifiName, sizeof(g.wifiName), "%s", lv_textarea_get_text(g.wifiSsid));
    g.wifiSsidCursor=lv_textarea_get_cursor_pos(g.wifiSsid);
  }
  if (g.wifiPassword){
    std::snprintf(g.wifiSecret, sizeof(g.wifiSecret), "%s", lv_textarea_get_text(g.wifiPassword));
    g.wifiPasswordCursor=lv_textarea_get_cursor_pos(g.wifiPassword);
  }
}
void forget_wifi_input() {
  std::memset(g.wifiName, 0, sizeof(g.wifiName));
  std::memset(g.wifiSecret, 0, sizeof(g.wifiSecret));
  g.wifiSubmitted = g.wifiEditingPassword = false;
  g.wifiPicking=g.wifiChosen=g.wifiTyping=g.wifiSavedView=g.wifiUseManual=false;
  g.wifiView=g.wifiPage=0;g.wifiHidden=false;
  g.wifiSecured=false;g.wifiError[0]=0;
  g.wifiSsidMode=g.wifiPasswordMode=LV_KEYBOARD_MODE_TEXT_LOWER;g.wifiSsidCursor=g.wifiPasswordCursor=LV_TEXTAREA_CURSOR_LAST;
}
int wifi_saved_index(const char* name){
  if(!g.hooks.wifi_saved_networks)return -1;
  const auto saved=g.hooks.wifi_saved_networks();
  for(unsigned i=0;i<saved.count;++i)if(!std::strcmp(saved.rows[i].ssid,name))return int(i);
  return -1;
}
void wifi_input_reject(const char* error){
  std::snprintf(g.wifiError,sizeof(g.wifiError),"%s",error);
  g.wifiSubmitted=false;
  // Error feedback must not recreate an editor or lose its active key/focus.
  // Reserve a small message strip by resizing the existing keyboard in place.
  if(g.wifiPassword&&g.wifiKeyboard&&lv_obj_is_valid(g.wifiPassword)&&lv_obj_is_valid(g.wifiKeyboard)){
    if(!g.wifiErrorLabel){g.wifiErrorLabel=label(lv_obj_get_parent(g.wifiKeyboard),"",0,g.wifiKeyboardY,g.wifiTyping&&!g.hooks.wifi_status?360:328,0xf4a59a);lv_obj_set_style_text_font(g.wifiErrorLabel,&lv_font_montserrat_14,0);lv_obj_set_height(g.wifiErrorLabel,36);lv_label_set_long_mode(g.wifiErrorLabel,LV_LABEL_LONG_WRAP);}
    lv_label_set_text(g.wifiErrorLabel,g.wifiError);
    lv_obj_set_y(g.wifiKeyboard,g.wifiKeyboardY+40);lv_obj_set_height(g.wifiKeyboard,g.wifiKeyboardHeight-40);
  }else g.dirty=true;
  cue(UiCue::Error);
}
void update_wifi_status() {
  if (!g.wifiStatus)
    return;
  char text[176];
  if (!g.hooks.wifi_setup_available)
    std::snprintf(text, sizeof(text), "Internet is managed by your phone.");
  else {
    const bool connected = g.hooks.wifi_connected && g.hooks.wifi_connected();
    const char *detail = g.hooks.network_status ? g.hooks.network_status() : "";
    std::snprintf(text, sizeof(text), "%s%s%s",
                  connected         ? "Connected"
                  : g.wifiSubmitted ? "Credentials submitted"
                                    : "Wi-Fi optional",
                  detail && *detail ? "\n" : "", detail ? detail : "");
  }
  if(g.hooks.wifi_status){
    const auto status=g.hooks.wifi_status();
    std::snprintf(text,sizeof(text),"%s%s%s",status.enabled?(status.connected?"Connected: ":status.connecting?"Connecting: ":"Wi-Fi on"):"Wi-Fi off",status.enabled&&(status.connected||status.connecting)?status.ssid:"",status.connected?(status.signal>=-60?" | Strong":status.signal>=-75?" | Good":" | Weak"):"");
    if(!g.wifiTyping&&!g.wifiPicking&&(status.enabled!=g.wifiManagerStatus.enabled||(g.wifiView==0&&(status.connecting!=g.wifiManagerStatus.connecting||status.connected!=g.wifiManagerStatus.connected||std::strcmp(status.detail,g.wifiManagerStatus.detail)))))g.dirty=true;
    g.wifiManagerStatus=status;
  }else if(g.wifiSavedView&&g.hooks.network_status)std::snprintf(text,sizeof(text),"%s",g.hooks.network_status());
  if (std::strcmp(lv_label_get_text(g.wifiStatus), text))
    lv_label_set_text(g.wifiStatus, text);
  if (g.wifiNextLabel) {
    const bool connected = g.hooks.wifi_connected && g.hooks.wifi_connected();
    const bool saved=g.hooks.wifi_saved_ssid&&g.hooks.wifi_saved_ssid()[0];
    const char *next = !g.hooks.wifi_setup_available || connected || saved ? "Continue" : "Not now";
    if (std::strcmp(lv_label_get_text(g.wifiNextLabel), next))
      lv_label_set_text(g.wifiNextLabel, next);
  }
}
void configure_large_keyboard(lv_obj_t* kb) {
  lv_obj_set_style_pad_all(kb,2,0);
  lv_obj_set_style_pad_row(kb,4,0);lv_obj_set_style_pad_column(kb,4,0);
#if LV_FONT_MONTSERRAT_18
  lv_obj_set_style_text_font(kb,&lv_font_montserrat_18,LV_PART_ITEMS);
#endif
  // Seven letters across instead of twelve tiny keys on a watch.
  static const char* lower[]={"a","b","c","d","e","f","g","\n","h","i","j","k","l","m","n","\n","o","p","q","r","s","t","u","\n","v","w","x","y","z",LV_SYMBOL_BACKSPACE,"\n","Caps","Symbols"," ",LV_SYMBOL_OK,""};
  static const char* upper[]={"A","B","C","D","E","F","G","\n","H","I","J","K","L","M","N","\n","O","P","Q","R","S","T","U","\n","V","W","X","Y","Z",LV_SYMBOL_BACKSPACE,"\n","Caps","Symbols"," ",LV_SYMBOL_OK,""};
  static const char* symbols[]={"0","1","2","3","4","5","6","\n","7","8","9","!","@","#","$","\n","%","^","&","*","(",")","-","\n","_","+","=","/",".",",","?","\n",LV_SYMBOL_BACKSPACE,"\n","Caps","Symbols"," ",LV_SYMBOL_OK,""};
  static const char* moreSymbols[]={"[","]","{","}",":",";","\"","\n","'","\\","<",">","|","~","`","\n",LV_SYMBOL_BACKSPACE,"\n","Caps","Symbols"," ",LV_SYMBOL_OK,""};
  static lv_buttonmatrix_ctrl_t letterControls[64], symbolControls[64], extraControls[64];
  for(auto& c:letterControls)c=static_cast<lv_buttonmatrix_ctrl_t>(1);
  letterControls[27]=static_cast<lv_buttonmatrix_ctrl_t>(3);
  letterControls[28]=static_cast<lv_buttonmatrix_ctrl_t>(3);
  letterControls[29]=static_cast<lv_buttonmatrix_ctrl_t>(1);
  letterControls[30]=static_cast<lv_buttonmatrix_ctrl_t>(2);
  for(auto& c:symbolControls)c=static_cast<lv_buttonmatrix_ctrl_t>(1);
  symbolControls[29]=static_cast<lv_buttonmatrix_ctrl_t>(3);
  symbolControls[30]=static_cast<lv_buttonmatrix_ctrl_t>(3);
  symbolControls[31]=static_cast<lv_buttonmatrix_ctrl_t>(1);
  symbolControls[32]=static_cast<lv_buttonmatrix_ctrl_t>(2);
  for(auto& c:extraControls)c=static_cast<lv_buttonmatrix_ctrl_t>(1);
  extraControls[15]=static_cast<lv_buttonmatrix_ctrl_t>(3);
  extraControls[16]=static_cast<lv_buttonmatrix_ctrl_t>(3);
  extraControls[17]=static_cast<lv_buttonmatrix_ctrl_t>(1);
  extraControls[18]=static_cast<lv_buttonmatrix_ctrl_t>(2);
  // A key is accepted on release exactly once, like every ordinary button.
  for(auto* map:{letterControls,symbolControls,extraControls})for(unsigned i=0;i<64;++i)map[i]=static_cast<lv_buttonmatrix_ctrl_t>(map[i]|LV_BUTTONMATRIX_CTRL_CLICK_TRIG|LV_BUTTONMATRIX_CTRL_NO_REPEAT);
  lv_keyboard_set_map(kb,LV_KEYBOARD_MODE_TEXT_LOWER,lower,letterControls);
  lv_keyboard_set_map(kb,LV_KEYBOARD_MODE_TEXT_UPPER,upper,letterControls);
  lv_keyboard_set_map(kb,LV_KEYBOARD_MODE_SPECIAL,symbols,symbolControls);
  lv_keyboard_set_map(kb,LV_KEYBOARD_MODE_USER_1,moreSymbols,extraControls);
  lv_obj_remove_event_cb(kb,lv_keyboard_def_event_cb);
  lv_obj_add_event_cb(kb,[](lv_event_t* e){
    if(g.ioBusy)return;
    auto* keyboard=static_cast<lv_obj_t*>(lv_event_get_target(e));
    const auto selected=lv_buttonmatrix_get_selected_button(keyboard);
    if(selected==LV_BUTTONMATRIX_BUTTON_NONE||lv_obj_has_state(keyboard,LV_STATE_DISABLED)||lv_buttonmatrix_has_button_ctrl(keyboard,selected,LV_BUTTONMATRIX_CTRL_DISABLED))return;
    const char* key=lv_buttonmatrix_get_button_text(keyboard,selected);
    const auto mode=lv_keyboard_get_mode(keyboard);
    if(!std::strcmp(key,"Caps")){
      lv_keyboard_set_mode(keyboard,mode==LV_KEYBOARD_MODE_TEXT_UPPER?LV_KEYBOARD_MODE_TEXT_LOWER:LV_KEYBOARD_MODE_TEXT_UPPER);return;
    }
    if(!std::strcmp(key,"Symbols")){
      lv_keyboard_set_mode(keyboard,mode==LV_KEYBOARD_MODE_SPECIAL?LV_KEYBOARD_MODE_USER_1:LV_KEYBOARD_MODE_SPECIAL);return;
    }
    if(!std::strcmp(key,LV_SYMBOL_OK)&&g.wifiTyping){
      capture_wifi_input();
      if(g.hooks.wifi_status&&g.wifiUseManual&&!g.wifiEditingPassword){
       if(!g.wifiName[0])return;
       g.wifiChosen=true;g.wifiEditingPassword=true;g.wifiSecret[0]=0;
      }else g.wifiTyping=false;
      g.dirty=true;return;
    }
    if(!std::strcmp(key,LV_SYMBOL_OK)&&g.setupActive&&g.setupStep==SetupStep::Name){input_command(Command::SetupNext);return;}
    lv_keyboard_def_event_cb(e);
  },LV_EVENT_VALUE_CHANGED,nullptr);
}
void draw_rename(){
  box(g.root,0,0,W,H,Ink);
  auto* heading=label(g.root,"Name your monster",32,8,304);lv_obj_set_style_text_font(heading,&lv_font_montserrat_24,0);
  g.petNameInput=lv_textarea_create(g.root);lv_obj_set_pos(g.petNameInput,20,40);
  lv_textarea_set_one_line(g.petNameInput,true);lv_obj_set_size(g.petNameInput,328,50);
  lv_obj_set_style_text_font(g.petNameInput,&lv_font_montserrat_24,0);
  lv_textarea_set_max_length(g.petNameInput,19);lv_textarea_set_text(g.petNameInput,g.renameDraft);
  const char* oldName="Monster name";for(unsigned i=0;i<g.s->monsterCount;++i)if(g.s->monsters[i].id==g.renameId){oldName=g.s->monsters[i].nickname;break;}
  lv_textarea_set_placeholder_text(g.petNameInput,oldName);lv_textarea_set_cursor_pos(g.petNameInput,g.petNameCursor);
  auto* help=label(g.root,*g.renameError?g.renameError:"19 letters max - Clear to start again",20,96,328,*g.renameError?0xf4a59a:Mint);lv_obj_set_style_text_font(help,&lv_font_montserrat_14,0);
  // Plain independent touch buttons write straight to the active name field.
  // They do not depend on the shared Wi-Fi keyboard's textarea binding/maps.
  const char* keys=g.petKeyboardMode==LV_KEYBOARD_MODE_TEXT_UPPER?"ABCDEFGHIJKLMNOPQRSTUVWXYZ":g.petKeyboardMode==LV_KEYBOARD_MODE_SPECIAL?"0123456789!?@#%&()-_+.,'/:":"abcdefghijklmnopqrstuvwxyz";
  for(unsigned i=0;i<26;++i){char key[2]={keys[i],0};auto* k=button(g.root,key,16+(i%7)*48,120+(i/7)*48,44,44,Command::RenameKey,keys[i]);lv_obj_set_style_text_font(k,&lv_font_montserrat_24,0);}
  button(g.root,"Del",256,264,44,44,Command::RenameKey,258);
  auto* space=button(g.root,"Space",304,264,48,44,Command::RenameKey,32);lv_obj_set_style_text_font(lv_obj_get_child(space,0),&lv_font_montserrat_14,0);lv_obj_set_width(lv_obj_get_child(space,0),44);
  button(g.root,g.petKeyboardMode==LV_KEYBOARD_MODE_TEXT_UPPER?"Caps ON":"Caps",16,318,108,48,Command::RenameKey,256);
  button(g.root,g.petKeyboardMode==LV_KEYBOARD_MODE_SPECIAL?"Letters":"Symbols",130,318,108,48,Command::RenameKey,257);
  button(g.root,"Clear",244,318,108,48,Command::RenameKey,259);
  if(!(opening_active()&&opening_phase()==3))button(g.root,"Cancel",32,382,144,50,Command::Back);
  button(g.root,"Save",192,382,144,50,Command::RenameSave);
}

void wifi_swipe(lv_dir_t dir){
  if(g.hooks.wifi_status&&g.wifiView==1&&!g.wifiPicking){const unsigned pages=std::max(1u,(g.wifiSaved.count+2u)/3u);g.wifiPage=(g.wifiPage+(dir==LV_DIR_LEFT?1:pages-1))%pages;g.dirty=true;return;}
  if(!g.wifiPicking||(dir!=LV_DIR_LEFT&&dir!=LV_DIR_RIGHT))return;
  const unsigned pages=std::max(1u,(g.wifiScan.count+2u)/3u);
  g.wifiPage=(g.wifiPage+(dir==LV_DIR_LEFT?1:pages-1))%pages;g.dirty=true;
}
void wifi_gesture(lv_event_t* e){
  if(g.ioBusy)return;
  auto* input=lv_event_get_indev(e);if(!input)return;
  const auto dir=lv_indev_get_gesture_dir(input);
  if(dir!=LV_DIR_LEFT&&dir!=LV_DIR_RIGHT)return;
  if(claim_gesture(input))wifi_swipe(dir);
}
bool draw_managed_wifi(lv_obj_t* p){
 if(!g.hooks.wifi_status||g.wifiTyping||g.wifiChosen||g.wifiUseManual||g.wifiPicking)return false;
 const auto status=g.hooks.wifi_status();g.wifiManagerStatus=status;
 g.wifiSaved=g.hooks.wifi_saved_networks?g.hooks.wifi_saved_networks():UiWifiSaved{};
 if(g.wifiView==1){
  lv_obj_add_flag(p,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_event_cb(p,wifi_gesture,LV_EVENT_GESTURE,nullptr);lv_obj_remove_flag(p,LV_OBJ_FLAG_GESTURE_BUBBLE);
  const unsigned pages=std::max(1u,(g.wifiSaved.count+2u)/3u);g.wifiPage=std::min(g.wifiPage,pages-1);
  if(!g.wifiSaved.count)label(p,"No saved networks. Add one or scan.",4,10,312);
  for(unsigned i=g.wifiPage*3;i<g.wifiSaved.count&&i<(g.wifiPage+1)*3;++i){const auto& row=g.wifiSaved.rows[i];char text[96];std::snprintf(text,sizeof(text),"%s\n%s%s",row.ssid,row.preferred?"Preferred":"Saved",row.hidden?" | Hidden":"");auto* item=button(p,text,0,(i%3)*72,324,64,Command::WifiSavedSelect,i);lv_obj_set_style_text_font(lv_obj_get_child(item,0),&lv_font_montserrat_14,0);}
  char text[32];std::snprintf(text,sizeof(text),"Saved %u / %u",g.wifiPage+1,pages);label(p,text,88,258,156,Mint);
  return true;
 }
 if(g.wifiView==2||g.wifiView==3){
  if(g.wifiSelected>=g.wifiSaved.count){g.wifiView=1;g.dirty=true;return true;}
  const auto& row=g.wifiSaved.rows[g.wifiSelected];label(p,row.ssid,4,0,316,Mint);
  if(g.wifiView==3){label(p,"Forget this network? Its saved password will be removed.",4,48,316);button(p,"Forget",0,150,154,58,Command::WifiForgetConfirm);button(p,"Keep",170,150,154,58,Command::WifiSavedSelect,g.wifiSelected);return true;}
  button(p,"Connect",0,48,324,54,Command::WifiSavedConnect);
  button(p,row.preferred?"Preferred network":"Make preferred",0,110,324,54,Command::WifiSavedPrefer);
  button(p,"Edit password",0,172,324,54,Command::WifiPasswordEdit);
  button(p,"Forget network",0,234,324,54,Command::WifiSavedForget);return true;
 }
 char detail[144];std::snprintf(detail,sizeof(detail),"%s",status.detail[0]?status.detail:status.enabled?"Choose a saved network or scan.":"Wi-Fi is off to save battery.");auto* message=label(p,detail,2,0,320,Mint);lv_obj_set_height(message,68);lv_label_set_long_mode(message,LV_LABEL_LONG_WRAP);
 button(p,status.enabled?"Wi-Fi: On":"Wi-Fi: Off",0,76,324,52,Command::WifiToggle);
 button(p,"Available networks",0,136,324,52,Command::WifiScan);
 button(p,"Saved networks",0,196,324,52,Command::WifiSaved);
 button(p,"Add / hidden network",0,256,324,52,Command::WifiManual);return true;
}
void draw_wifi(lv_obj_t *p) {
  if (!g.hooks.wifi_setup_available) {
    label(
        p,
        "Earthwild uses your phone's internet connection. Connect in your phone's Settings.\n\n"
        "No router password is needed here. You can keep playing offline once the game is loaded.",
        8, 18, 312);
    return;
  }
  if(draw_managed_wifi(p))return;
  const char* saved=g.hooks.wifi_saved_ssid?g.hooks.wifi_saved_ssid():"";
  if(!g.hooks.wifi_status&&!g.wifiPicking&&!g.wifiTyping&&!g.wifiChosen&&!g.wifiUseManual&&saved&&*saved){
    g.wifiSavedView=true;
    label(p,saved,6,8,310,Mint);
    label(p,"Password saved. Reconnects automatically.",6,46,310);
    g.wifiStatus=label(p,g.hooks.network_status?g.hooks.network_status():"",6,76,310,Mint);
    lv_obj_set_style_text_font(g.wifiStatus,&lv_font_montserrat_14,0);
    lv_obj_set_height(g.wifiStatus,34);
    button(p,"Reconnect",0,116,324,58,Command::WifiReconnect);
    button(p,"Change password",0,184,324,58,Command::WifiPasswordEdit);
    button(p,"Other network",0,252,324,58,Command::WifiScan);
    return;
  }
  g.wifiSavedView=false;
  if(g.wifiPicking && g.hooks.wifi_scan_status) {
    g.wifiScan=g.hooks.wifi_scan_status();
    button(p,g.wifiScan.scanning?"Scanning...":"Scan again",0,0,158,52,Command::WifiScan);
    button(p,"Type name",166,0,158,52,Command::WifiManual);
    auto* list=box(p,0,60,328,228,Ink);lv_obj_add_flag(list,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(list,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scroll_dir(list,LV_DIR_NONE);
    lv_obj_remove_flag(list,LV_OBJ_FLAG_GESTURE_BUBBLE);lv_obj_add_event_cb(list,wifi_gesture,LV_EVENT_GESTURE,nullptr);
    const unsigned pages=std::max(1u,(g.wifiScan.count+2u)/3u);g.wifiPage=std::min(g.wifiPage,pages-1);
    char page[32];std::snprintf(page,sizeof(page),"Networks %u / %u",g.wifiPage+1,pages);label(list,page,4,206,310,Mint);
    if(!g.wifiScan.count)label(list,g.wifiScan.scanning?"Finding networks...":g.wifiScan.failed?"Scan failed. Try again.":"No networks found.",8,16,308);
    for(unsigned i=g.wifiPage*3;i<g.wifiScan.count&&i<(g.wifiPage+1)*3;++i){
      const auto& row=g.wifiScan.rows[i];char text[100];
      std::snprintf(text,sizeof(text),"%s\n%s | %s",row.ssid,row.secured?"Secured":"Open",row.signal>=-60?"Strong":row.signal>=-75?"Good":"Weak");
      auto* item=button(list,text,0,(i%3)*68,310,62,Command::WifiChoose,i);lv_obj_set_style_text_font(lv_obj_get_child(item,0),&lv_font_montserrat_14,0);
    }
    return;
  }
  if(!g.wifiChosen){
  g.wifiSsid = lv_textarea_create(p);
  lv_obj_set_pos(g.wifiSsid, 3, 0);
  lv_obj_set_size(g.wifiSsid, 236, 52);
  if(g.hooks.wifi_scan&&!(g.hooks.wifi_status&&g.wifiTyping&&!g.wifiEditingPassword))button(p,"Scan",246,0,77,52,Command::WifiScan);
  lv_textarea_set_one_line(g.wifiSsid, true);
  lv_obj_set_height(g.wifiSsid,52);
  lv_textarea_set_max_length(g.wifiSsid, 32);
  lv_textarea_set_placeholder_text(g.wifiSsid, "Wi-Fi name");
  lv_textarea_set_text(g.wifiSsid, g.wifiName);
  lv_textarea_set_cursor_pos(g.wifiSsid,g.wifiSsidCursor);
  }
  if(g.hooks.wifi_status&&g.wifiTyping&&!g.wifiEditingPassword){
    lv_obj_set_pos(g.wifiSsid,0,0);lv_obj_set_size(g.wifiSsid,240,56);
    /* Physical B supplies Back. */
    auto* kb=lv_keyboard_create(p);g.wifiKeyboard=kb;lv_obj_set_align(kb,LV_ALIGN_TOP_LEFT);lv_obj_set_pos(kb,0,64);lv_obj_set_size(kb,328,336);configure_large_keyboard(kb);lv_keyboard_set_mode(kb,g.wifiSsidMode);lv_keyboard_set_textarea(kb,g.wifiSsid);return;
  }
  g.wifiPassword = lv_textarea_create(p);
  lv_obj_set_pos(g.wifiPassword, g.wifiTyping?0:3, g.wifiChosen?0:60);
  lv_obj_set_size(g.wifiPassword, g.wifiTyping?(g.hooks.wifi_status?240:270):236, 52);
  lv_textarea_set_one_line(g.wifiPassword, true);
  lv_obj_set_height(g.wifiPassword,g.wifiTyping?56:52);
  lv_textarea_set_password_mode(g.wifiPassword, true);
  lv_textarea_set_max_length(g.wifiPassword, 64);
  lv_textarea_set_placeholder_text(g.wifiPassword, "Password");
  lv_textarea_set_text(g.wifiPassword, g.wifiSecret);
  lv_textarea_set_cursor_pos(g.wifiPassword,g.wifiPasswordCursor);
  // Physical B returns from typing; no on-screen letter key.
  if(!g.hooks.wifi_status||!g.wifiTyping)button(p, "Join", g.wifiTyping?278:246, g.wifiChosen?0:60, g.wifiTyping?82:77, g.wifiTyping?56:52, Command::WifiConnect);
  auto *kb = lv_keyboard_create(p);
  g.wifiKeyboard=kb;
  lv_obj_set_align(kb, LV_ALIGN_TOP_LEFT);
  const int keyboardY=g.wifiTyping?64:g.wifiChosen?60:118;
  g.wifiKeyboardY=keyboardY;g.wifiKeyboardHeight=g.wifiTyping?(g.hooks.wifi_status?336:376):g.wifiChosen?252:194;
  const int errorHeight=g.wifiError[0]?40:0;
  if(errorHeight){g.wifiErrorLabel=label(p,g.wifiError,0,keyboardY,g.wifiTyping&&!g.hooks.wifi_status?360:328,0xf4a59a);lv_obj_set_style_text_font(g.wifiErrorLabel,&lv_font_montserrat_14,0);lv_obj_set_height(g.wifiErrorLabel,36);lv_label_set_long_mode(g.wifiErrorLabel,LV_LABEL_LONG_WRAP);}
  lv_obj_set_pos(kb, 0, keyboardY+errorHeight);
  lv_obj_set_size(kb, g.wifiTyping?(g.hooks.wifi_status?328:360):328,g.wifiKeyboardHeight-errorHeight);
  configure_large_keyboard(kb);
  lv_keyboard_set_mode(kb,g.wifiEditingPassword?g.wifiPasswordMode:g.wifiSsidMode);
  lv_keyboard_set_textarea(kb, g.wifiEditingPassword ? g.wifiPassword : g.wifiSsid);
  if(g.wifiSsid)lv_obj_add_event_cb(g.wifiSsid, keyboard_event, LV_EVENT_FOCUSED, kb);
  lv_obj_add_event_cb(g.wifiPassword, keyboard_event, LV_EVENT_FOCUSED, kb);
}
void draw_wifi_screen(bool setup = false) {
  box(g.root, 0, 0, W, H, Ink);
  if(g.wifiTyping&&!g.wifiPicking){
    auto* body=g.hooks.wifi_status?box(g.root,20,24,328,400,Ink):box(g.root,4,4,360,440,Ink);draw_wifi(body);return;
  }
  label(g.root, "Wi-Fi", 16, 18, 190);
  if(g.wifiChosen&&!g.wifiPicking)button(g.root,"Change network",218,8,130,52,Command::WifiScan);
  g.wifiStatus = label(g.root, "", 16, 52, g.wifiChosen?190:336, Mint);
  lv_obj_set_height(g.wifiStatus, 24);
  lv_label_set_long_mode(g.wifiStatus, LV_LABEL_LONG_CLIP);
  update_wifi_status();
  auto *body = box(g.root, 20, 78, 328, navigation_surface()?296:312, Ink);
  draw_wifi(body);
  if (setup) {
    /* Physical B supplies Back. */
    auto *next = button(g.root, g.hooks.wifi_setup_available ? "Not now" : "Continue", navigation_surface()?218:5, navigation_surface()?8:395,
                        navigation_surface()?130:152, 44, Command::SetupNext);
    g.wifiNextLabel = lv_obj_get_child(next, 0);
    update_wifi_status();
  }
}
unsigned month_days(unsigned year, unsigned month) {
  static const unsigned days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (!month || month > 12)
    return 0;
  return days[month - 1] + (month == 2 && (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)));
}
void begin_setup(SetupStep step = SetupStep::Wifi) {
  g.setupDraft = UiPlayerSettings{};
  g.setupDraft.bedMinute = g.s->settings.bedMinute;
  g.setupDraft.wakeMinute = g.s->settings.wakeMinute;
  g.setupDraft.soundEnabled = g.s->settings.soundEnabled;
  g.setupLoaded = g.hooks.player_settings && g.hooks.player_settings(g.setupDraft);
  if(!g.s->settings.setupComplete||step==SetupStep::Name)g.setupDraft.playerName[0]=0;
  g.setupActive = true;
  g.setupSingle=false;
  g.setupReturning = g.s->settings.setupComplete;
  g.setupStep = step;
  g.setupError[0] = 0;
  if (!g.setupLoaded)
    std::snprintf(g.setupError, sizeof(g.setupError),
                  "Date settings unavailable. Try again from Settings.");
  forget_wifi_input();
  g.wifiSsid = g.wifiPassword = nullptr;
  g.panel = Panel::None;
  g.dirty = true;
}
bool preview_setup_clock() {
  if (g.setupDraft.applyDateTime)
    return true;
  if (g.hooks.preview_player_settings && g.hooks.preview_player_settings(g.setupDraft))
    return true;
  std::snprintf(g.setupError, sizeof(g.setupError),
                "Clock preview unavailable. Set the local time to continue.");
  return false;
}
void setup_value(const char *name,const char *value,int y,SetupField field,int increment=1) {
  label(g.root,name,12,y,320,Mint);
  auto* minus=button(g.root,"-",8,y+24,76,56,Command::SetupAdjust,static_cast<int>(field),-increment);
  (void)minus;
  auto* number=label(g.root,value,90,y+37,184);
  lv_obj_set_style_text_align(number,LV_TEXT_ALIGN_CENTER,0);
#if LV_FONT_MONTSERRAT_24
  lv_obj_set_style_text_font(number,&lv_font_montserrat_24,0);
#endif
  button(g.root,"+",282,y+24,76,56,Command::SetupAdjust,static_cast<int>(field),increment);
}
void setup_time(unsigned minute,SetupField hour,SetupField minutes,SetupField period) {
  char text[24];const unsigned h=minute/60;
  std::snprintf(text,sizeof(text),"%u",h%12?h%12:12);setup_value("Hour",text,92,hour);
  std::snprintf(text,sizeof(text),"%02u",minute%60);setup_value("Minute",text,184,minutes);
  setup_value("AM / PM",h>=12?"PM":"AM",276,period);
}
void draw_setup() {
  if(g.setupStep==SetupStep::Wifi){draw_wifi_screen(true);return;}
  box(g.root,0,0,W,H,Ink);auto& draft=g.setupDraft;char text[80];
  if(g.setupStep==SetupStep::Name){
    button(g.root,"Back",4,4,64,56,Command::Back);
    g.playerNameInput=lv_textarea_create(g.root);lv_obj_set_pos(g.playerNameInput,76,4);
    lv_textarea_set_one_line(g.playerNameInput,true);lv_obj_set_size(g.playerNameInput,204,56);
    lv_textarea_set_max_length(g.playerNameInput,19);
    lv_textarea_set_placeholder_text(g.playerNameInput,*g.setupError?"Enter your name":"Your name");
    lv_textarea_set_text(g.playerNameInput,draft.playerName);
    lv_textarea_set_cursor_pos(g.playerNameInput,g.playerNameCursor);
    if(*g.setupError)lv_obj_set_style_border_color(g.playerNameInput,lv_color_hex(0xf07475),0);
    button(g.root,g.setupSingle?"Save":"Next",288,4,76,56,Command::SetupNext);
    auto* kb=lv_keyboard_create(g.root);g.playerNameKeyboard=kb;lv_obj_set_align(kb,LV_ALIGN_TOP_LEFT);lv_obj_set_pos(kb,4,68);lv_obj_set_size(kb,360,376);
    configure_large_keyboard(kb);lv_keyboard_set_mode(kb,g.playerNameMode);lv_keyboard_set_textarea(kb,g.playerNameInput);return;
  }
  const char* titles[]={"Wi-Fi","Choose your character","Your name","Today's date","Local time","Time zone","Daylight saving","Bedtime","Wake-up time","Your birthday","Sound","Ready for adventure"};
  label(g.root,titles[static_cast<unsigned>(g.setupStep)],12,16,344);
  label(g.root,*g.setupError?g.setupError:"",12,50,344,0xf3b9a0);
  switch(g.setupStep){
  case SetupStep::Profile:{
    for(unsigned i=0;i<2;++i){
      auto* card=button(g.root,"",8+i*180,92,172,272,Command::SetupAvatar,i);
      avatar_picture(card,i,6,8,160);label(card,i?"Girl":"Boy",12,232,148);
      if(draft.avatar==i){lv_obj_set_style_border_color(card,lv_color_hex(Cream),0);lv_obj_set_style_border_width(card,3,0);}
    }break;
  }
  case SetupStep::Date:
    std::snprintf(text,sizeof(text),"%u",draft.year);setup_value("Year",text,92,SetupField::Year);
    std::snprintf(text,sizeof(text),"%02u",draft.month);setup_value("Month",text,184,SetupField::Month);
    std::snprintf(text,sizeof(text),"%02u",draft.day);setup_value("Day",text,276,SetupField::Day);break;
  case SetupStep::Time:setup_time(draft.hour*60+draft.minute,SetupField::Hour,SetupField::Minute,SetupField::Period);break;
  case SetupStep::Zone:{
    const char* zone=g.hooks.time_zone_name?g.hooks.time_zone_name(draft.timeZone):"Unavailable";
    label(g.root,zone?zone:"Unavailable",16,130,336);
    button(g.root,"Previous",8,230,172,72,Command::SetupAdjust,static_cast<int>(SetupField::Zone),-1);
    button(g.root,"Next zone",188,230,172,72,Command::SetupAdjust,static_cast<int>(SetupField::Zone),1);break;
  }
  case SetupStep::Dst:
    button(g.root,draft.automaticDst?"Automatic  " LV_SYMBOL_OK:"Automatic",8,126,352,84,Command::SetupDst);
    label(g.root,"Adjust the clock automatically when daylight saving changes.",16,244,336);break;
  case SetupStep::Sleep:setup_time(draft.bedMinute,SetupField::BedHour,SetupField::BedMinute,SetupField::BedPeriod);break;
  case SetupStep::Wake:setup_time(draft.wakeMinute,SetupField::WakeHour,SetupField::WakeMinute,SetupField::WakePeriod);break;
  case SetupStep::Birthday:
    std::snprintf(text,sizeof(text),draft.birthdayMonth?"%02u":"--",draft.birthdayMonth);setup_value("Month",text,104,SetupField::BirthdayMonth);
    std::snprintf(text,sizeof(text),draft.birthdayDay?"%02u":"--",draft.birthdayDay);setup_value("Day",text,208,SetupField::BirthdayDay);
    button(g.root,"Use setup date",8,314,352,58,Command::SetupBirthdayDefault);break;
  case SetupStep::Sound:
    button(g.root,draft.soundEnabled?"Sound on  " LV_SYMBOL_OK:"Sound off",8,140,352,84,Command::SetupSound);break;
  default:
    avatar_picture(g.root,draft.avatar,142,92,84);
    label(g.root,"Your adventure saves as you play.\nPWR: sleep. Hold PWR: power off.\nHold BOOT to talk.",16,274,336);break;
  }
  button(g.root,"Back",8,384,104,56,Command::Back);
  button(g.root,g.setupSingle?"Save":g.setupStep==SetupStep::Ready?"Finish":"Next",180,384,180,56,Command::SetupNext);
}
std::uint64_t birthday_fingerprint() {
  if(g.birthdayStored)return (static_cast<std::uint64_t>(g.birthdayMemory.year)<<32)^g.birthdayMemory.total;
  std::uint64_t hash = 1469598103934665603ull;
  const auto part = [&](const void *data, std::size_t size) {
    const auto *bytes = static_cast<const unsigned char *>(data);
    for (std::size_t i = 0; i < size; ++i) {
      hash ^= bytes[i];
      hash *= 1099511628211ull;
    }
  };
  part(&g.s->gameUuid, sizeof(g.s->gameUuid));
  part(&g.s->archiveHead, sizeof(g.s->archiveHead));
  part(g.s->ownedSpecies, sizeof(g.s->ownedSpecies));
  part(&g.s->monsterCount, 1);
  for (unsigned i = 0; i < g.s->monsterCount; ++i) {
    const auto &m = g.s->monsters[i];
    part(&m.id, sizeof(m.id));
    part(&m.species, 1);
    part(&m.stage, 1);
    part(m.nickname, sizeof(m.nickname));
  }
  return hash;
}
bool prepare_birthday() {
  g.birthdayValid = false;
  g.birthdayRows = 4;
  g.birthdayHeight = 400;
  g.birthdayCount = g.birthdayStored ? g.birthdayMemory.total : g.s->monsterCount;
  std::uint64_t expected = 0;
  for (const auto count : g.s->ownedSpecies) {
    if (UINT64_MAX - expected < count)
      return false;
    expected += count;
  }
  if(g.birthdayStored)expected=g.birthdayCount;
  if (expected < g.birthdayCount)
    return false;
  if (expected > g.birthdayCount) {
    if (!g.hooks.stable_cold_page)
      return false;
    EntityId after = 0;
    bool more = true;
    while (more) {
      FamilyNode page[4];
      unsigned char count = 0;
      if (g.hooks.stable_cold_page(after, page, 4, count, more) != ArchiveStatus::Ok || count > 4 ||
          (more && !count))
        return false;
      for (unsigned i = 0; i < count; ++i) {
        if (page[i].id <= after || !(page[i].flags & FamilyCold) ||
            page[i].species >= kSpeciesCount || page[i].stage < 1 || page[i].stage > 3)
          return false;
        for (unsigned resident = 0; resident < g.s->monsterCount; ++resident)
          if (g.s->monsters[resident].id == page[i].id)
            return false;
        after = page[i].id;
        if (++g.birthdayCount > expected)
          return false;
      }
    }
  }
  if (g.birthdayCount != expected || g.birthdayCount > (UINT32_MAX - 136ull) / 64 * 6 - 4)
    return false;
  g.birthdayRows =
      static_cast<std::uint32_t>(std::max<std::uint64_t>(4, (g.birthdayCount + 9) / 6));
  g.birthdayHeight = std::max<std::uint32_t>(400, g.birthdayRows * 64 + 136);
  if (g.birthdayHeight > 0x1fffffff)
    return false; // LVGL's finite coordinate range.
  g.birthdayFingerprint = birthday_fingerprint();
  g.birthdayValid = true;
  return true;
}
void open_birthday(bool automatic, unsigned year=0) {
  if(!automatic&&!at_desk()){cue(UiCue::Error);return;}
  g.birthdayStored=false;
  if(g.hooks.birthday_card){
    if(!g.hooks.birthday_card(year,g.birthdayMemory)){cue(UiCue::Error);return;}
    g.birthdayStored=true;
  }
  g.birthdayReturn = g.panel;
  if (g.birthdayReturn == Panel::Birthday)
    g.birthdayReturn = Panel::Settings;
  g.birthdayAuto = automatic;
  g.birthdayRenderOk = false;
  g.birthdayAcknowledged = g.birthdayAckAttempted = false;
  g.birthdayOffset = g.birthdayExportOffset = 0;
  g.birthdayExport = false;
  if (g.hooks.player_settings)
    g.profileLoaded = g.hooks.player_settings(g.playerProfile);
  if(g.birthdayStored){g.playerProfile.avatar=g.birthdayMemory.avatar;std::memcpy(g.playerProfile.playerName,g.birthdayMemory.playerName,20);}
  prepare_birthday();
  if (!g.profileLoaded)
    g.birthdayValid = false;
  open(Panel::Birthday);
}
struct BirthdayCursor {
  EntityId after = 0;
  std::uint64_t ordinal = 0;
  FamilyNode page[4]{};
  unsigned char count = 0;
  bool more = true;
  bool get(std::uint64_t index, FamilyNode &out) {
    if(g.birthdayStored){for(unsigned i=0;i<60;++i){if(index<g.birthdayMemory.counts[i]){out={};out.species=i/3;out.stage=i%3+1;return true;}index-=g.birthdayMemory.counts[i];}return false;}
    if (index < g.s->monsterCount) {
      const auto &m = g.s->monsters[index];
      out = {};
      out.id = m.id;
      out.species = m.species;
      out.stage = m.stage;
      out.sex = m.sex;
      std::memcpy(out.nickname, m.nickname, sizeof(out.nickname));
      return true;
    }
    index -= g.s->monsterCount;
    while (!count || index >= ordinal + count) {
      if (!more || !g.hooks.stable_cold_page)
        return false;
      ordinal += count;
      const EntityId previous = after;
      if (g.hooks.stable_cold_page(after, page, 4, count, more) != ArchiveStatus::Ok || count > 4 ||
          (!count && more))
        return false;
      if (!count)
        return false;
      for (unsigned i = 0; i < count; ++i) {
        if (page[i].id <= after || !(page[i].flags & FamilyCold))
          return false;
        after = page[i].id;
      }
      if (after <= previous)
        return false;
    }
    if (index < ordinal)
      return false;
    out = page[index - ordinal];
    return out.species < kSpeciesCount && out.stage >= 1 && out.stage <= 3;
  }
};
void birthday_cell(std::uint64_t index, unsigned &column, unsigned &row) {
  if (g.birthdayCount <= 6) {
    static const unsigned positions[6][2] = {{2, 0}, {0, 1}, {5, 1}, {1, 3}, {4, 3}, {3, 0}};
    column = positions[index][0];
    row = positions[index][1];
    return;
  }
  std::uint64_t cell = index;
  const std::uint64_t center = (g.birthdayRows - 2) / 2;
  if (cell >= center * 6 + 2)
    cell += 2;
  if (cell >= (center + 1) * 6 + 2)
    cell += 2;
  column = cell % 6;
  row = cell / 6;
}
bool draw_birthday_content(lv_obj_t *canvas, std::uint32_t offset, bool exportTile) {
  lv_obj_clean(canvas);
  const int shift = exportTile ? static_cast<int>(offset) : 0;
  char headingText[48];
  if(g.birthdayStored)std::snprintf(headingText,sizeof(headingText),"Happy Birthday!  %u",g.birthdayMemory.year);
  else std::snprintf(headingText,sizeof(headingText),"Happy Birthday!");
  auto *heading = label(canvas, headingText, 20, 20 - shift, 328);
  lv_obj_set_style_text_align(heading, LV_TEXT_ALIGN_CENTER, 0);
  if (!g.birthdayValid || g.birthdayFingerprint != birthday_fingerprint()) {
    label(canvas,
          "Your companions are safe.\nThe full party could not be loaded.\nPlease try again.", 28,
          130 - shift, 312, Mint);
    return false;
  }
  // Pixel party decorations stay in gutters outside every portrait/name slot.
  box(canvas, 16, 48 - shift, 336, 2, 0x6b8b71);
  const unsigned partyColors[] = {0xe991b0, 0xe6c477, 0x8bbcaf, 0xb2a0d2};
  for (unsigned flag = 0; flag < 9; ++flag)
    for (unsigned row = 0; row < 5; ++row)
      box(canvas, 24 + flag * 36 + row, 50 + row - shift, 10 - row * 2, 1, partyColors[flag % 4]);
  const unsigned firstRow = offset > 80 ? (offset - 80) / 64 : 0;
  const unsigned lastRow = std::min<std::uint32_t>(g.birthdayRows, (offset + 400) / 64 + 1);
  for (unsigned row = firstRow; row < lastRow; ++row) {
    const int y = 88 + row * 64 - shift;
    box(canvas, 6, y, 3, 3, partyColors[row % 4]);
    box(canvas, 8, y + 5, 2, 3, partyColors[(row + 1) % 4]);
    box(canvas, 357, y + 16, 3, 3, partyColors[(row + 2) % 4]);
    box(canvas, 355, y + 21, 2, 3, partyColors[(row + 3) % 4]);
  }
  const int cake = static_cast<int>(g.birthdayHeight) - 74 - shift;
  for (unsigned candle = 0; candle < 3; ++candle) {
    box(canvas, 174 + candle * 8, cake, 2, 3, 0xe6c477);
    box(canvas, 174 + candle * 8, cake + 4, 2, 8, 0x8bbcaf);
  }
  box(canvas, 170, cake + 12, 28, 4, Cream);
  box(canvas, 170, cake + 16, 28, 14, 0xe991b0);
  box(canvas, 174, cake + 16, 3, 4, Cream);
  box(canvas, 187, cake + 16, 3, 4, Cream);
  box(canvas, 166, cake + 30, 36, 3, Cream);
  const unsigned centerRow = (g.birthdayRows - 2) / 2;
  const int playerY = 72 + centerRow * 64;
  avatar_picture(canvas, g.playerProfile.avatar, 160, playerY + 8 - shift, 48);
  auto *name = label(canvas, g.playerProfile.playerName, 128, playerY + 78 - shift, 112);
  lv_obj_set_style_text_align(name, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_height(name, 38);
  lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
  BirthdayCursor cursor;
  const auto pet = [&](std::uint64_t index) {
    unsigned col, row;
    birthday_cell(index, col, row);
    const int y = 72 + row * 64;
    if (y + 48 < static_cast<int>(offset) || y >= static_cast<int>(offset) + 400)
      return true;
    FamilyNode node{};
    if (!cursor.get(index, node))
      return false;
    const int x = g.birthdayCount <= 6 && index == 0 ? 160 : 20 + col * 56;
    picture(canvas, node.species, node.stage, x, y - shift, 48);
    return true;
  };
  if (g.birthdayCount <= 6) {
    for (std::uint64_t i = 0; i < g.birthdayCount; ++i)
      if (!pet(i))
        return false;
  } else {
    const unsigned first = offset > 120 ? (offset - 120) / 64 : 0;
    const unsigned last = std::min<std::uint32_t>(g.birthdayRows, (offset + 400) / 64 + 1);
    for (unsigned row = first; row < last; ++row)
      for (unsigned col = 0; col < 6; ++col) {
        if ((row == centerRow || row == centerRow + 1) && (col == 2 || col == 3))
          continue;
        std::uint64_t cell = static_cast<std::uint64_t>(row) * 6 + col, index = cell;
        if (cell > centerRow * 6 + 3)
          index -= 2;
        if (cell > (centerRow + 1) * 6 + 3)
          index -= 2;
        if (index < g.birthdayCount && !pet(index))
          return false;
      }
  }
  char text[64];
  std::snprintf(text, sizeof(text), "%llu companions, one shared home.",
                static_cast<unsigned long long>(g.birthdayCount));
  auto *wish = label(canvas, text, 16, g.birthdayHeight - 30 - shift, 336, Mint);
  lv_obj_set_style_text_align(wish, LV_TEXT_ALIGN_CENTER, 0);
  return true;
}
void birthday_scroll_event(lv_event_t*){
 if(g.ioBusy||g.birthdayExport||!g.birthdayViewport)return;
 const auto height=std::min<unsigned>(g.birthdayHeight,lv_obj_get_height(g.birthdayViewport));
 const auto offset=std::min<unsigned>(g.birthdayHeight-height,std::max<int>(0,lv_obj_get_scroll_y(g.birthdayViewport)));
 if(offset!=g.birthdayOffset){g.birthdayOffset=offset;g.dirty=true;}
}
void draw_birthday() {
  box(g.root, 0, 0, W, H, Ink);
  const int liveHeight=g.birthdayExport?400:g.hooks.share_birthday_card?326:374;
  auto *viewport = box(g.root, 0, 0, 368, liveHeight, 0x17352f);
  g.birthdayViewport = viewport;
  const unsigned offset = g.birthdayExport ? g.birthdayExportOffset : g.birthdayOffset;
  auto *canvas = box(viewport, 0, 0, 368, g.birthdayExport ? 400 : g.birthdayHeight, 0x17352f);
  g.birthdayCanvas = canvas;
  g.birthdayRenderOk = draw_birthday_content(canvas, offset, g.birthdayExport);
  if (!g.birthdayExport && g.birthdayHeight > unsigned(liveHeight)) {
    lv_obj_add_flag(viewport, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(viewport, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(viewport, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_scroll_to_y(viewport, g.birthdayOffset, LV_ANIM_OFF);
    lv_obj_add_event_cb(viewport,birthday_scroll_event,LV_EVENT_SCROLL,nullptr);
  }
  // Physical B closes the card.
  g.birthdayShareButton = nullptr;
  if (g.hooks.share_birthday_card && !g.birthdayExport) {
    g.birthdayShareButton = button(g.root, "Save PNG", 108, 330, 152, 44, Command::BirthdayShare);
    if (!g.birthdayRenderOk)
      lv_obj_add_state(g.birthdayShareButton, LV_STATE_DISABLED);
  }
}
void draw_settings(lv_obj_t* p) {
  char page[40];std::snprintf(page,sizeof(page),"Settings %u / 3",g.settingsPage+1);
  label(p,page,4,0,320,Mint);
  const SetupStep steps[]={SetupStep::Name,SetupStep::Date,SetupStep::Time,SetupStep::Zone,SetupStep::Dst,SetupStep::Sleep,SetupStep::Wake,SetupStep::Sound};
  const char* names[]={"Player name","Today's date","Time / AM / PM","Time zone","Daylight saving","Bedtime","Wake-up time","Sound"};
  for(unsigned row=0;row<4;++row){const unsigned option=g.settingsPage*4+row;const int y=30+row*54;
    if(option==0)button(p,"Wi-Fi",3,y,320,48,Command::Open,static_cast<int>(Panel::Wifi));
    else if(option==8)button(p,"Brightness & sound",3,y,320,48,Command::Open,static_cast<int>(Panel::Display));
    else if(option<=8)button(p,names[option-1],3,y,320,48,Command::SetupEdit,static_cast<int>(steps[option-1]));
    else if(option==9)button(p,"Updates",3,y,320,48,Command::Open,static_cast<int>(Panel::Updates),0,g.hooks.update_available&&g.hooks.update_available());
    else if(option==10)button(p,"Device information",3,y,320,48,Command::Open,static_cast<int>(Panel::Diagnostics));
    else if(option==11)button(p,"Reset Game",3,y,320,48,Command::ResetGame);
  }
}
void draw_journal(lv_obj_t *p) {
  lv_obj_add_flag(p,LV_OBJ_FLAG_CLICKABLE);bind(p,Command::TextNext);
  static const char* pages[]={"Adventure Log  1/3","Breeding Notes  2/3","Gameplay Tips  3/3"};
  const char* chapters[]={"Log","Breeding","Tips"};
  for(unsigned chapter=0;chapter<3;++chapter)button(p,chapters[chapter],4+chapter*108,0,104,40,Command::JournalChapter,chapter);
  box(p,4+g.journalPage*108,42,104,3,Mint);
  label(p,pages[g.journalPage],8,52,305,Mint);
  int y = 90;
  if(g.journalPage){
    const auto learned=g.hooks.learned_hints?g.hooks.learned_hints():0;
    bool any=false;
    for(unsigned id=0;id<47;++id){
      const bool recipe=id>=32;
      if(hw::isBreedingHint(id)!=(g.journalPage==1))continue;
      if(!(learned&(1ull<<(recipe?hw::breedingHintBit(id-32):id)))&&!(recipe&&(g.s->knownRecipeHints&(1u<<(id-32)))))continue;
      const auto h=hw::discoveryHint(id);
      auto* entry=box(p,4,y,320,1,Ink);lv_obj_set_style_bg_opa(entry,LV_OPA_TRANSP,0);lv_obj_remove_flag(entry,LV_OBJ_FLAG_CLICKABLE);
      label(entry,recipe?"Discovered pairing":h.speaker,4,0,305,Mint);
      auto* note=label(entry,h.text,4,28,305);lv_obj_update_layout(note);
      const int height=28+lv_obj_get_height(note)+16;lv_obj_set_height(entry,height);y+=height+10;any=true;
    }
    if(g.journalPage==1)for(unsigned recipe=0;recipe<10;++recipe)if(g.s->chapter.recipeHints&(1u<<recipe)){
      const auto* clue=chapterRecipe(recipe);if(!clue)continue;auto* entry=box(p,4,y,320,1,Ink);lv_obj_set_style_bg_opa(entry,LV_OPA_TRANSP,0);label(entry,"New-world pairing clue",4,0,305,Mint);auto* note=label(entry,clue->hint,4,28,305);lv_obj_update_layout(note);const int height=28+lv_obj_get_height(note)+16;lv_obj_set_height(entry,height);y+=height+10;any=true;
    }
    if(!any)label(p,g.journalPage==1?"Breeding advice and pairing clues are saved here automatically as you discover them.":"Meet people to collect useful advice.",8,y,305);
    return;
  }
  char text[128];
  for (int t = 0; t < 3; ++t) {
    if (!g.s->world.townDiscovered[t])
      continue;
    std::snprintf(text, sizeof(text), "%s: %s", town_names[t],
                  g.s->world.townRestored[t]?"Rebuilt":g.s->world.guardianDefeated[t]?"Lantern lit":"Not yet relit");
    label(p, text, 8, y, 305);
    y += 34;
  }
  for (unsigned i = 0; i < g.s->reportCount && i < 5; ++i) {
    label(p, g.s->reports[i].text, 8, y, 305);
    y += 64;
  }
}
void draw_quests(lv_obj_t *p) {
  button(p, "Active", 4, 0, 102, 40, Command::QuestTab, 0);
  button(p, "Completed", 112, 0, 102, 40, Command::QuestTab, 1);
  button(p,"Journal",220,0,104,40,Command::Open,static_cast<int>(Panel::Journal),0,journal_attention());
  box(p,g.completedQuests?112:4,42,102,3,Mint);
  int y = 52;
  if(g.s->chapter.region&&!g.completedQuests){for(unsigned area=0;area<5;++area)if(!(g.s->chapter.areaCleared[g.s->chapter.region-1]&(1u<<area))){button(p,chapterArea(g.s->chapter.branch,area).name,4,y,320,48,Command::ChapterOpen,10+area);y+=60;break;}}
  if(chapterEligible(*g.s)&&((g.s->chapter.repairStage==3)==g.completedQuests)){button(p,g.s->chapter.repairStage==3?"Voyage project - ready":"The voyage project",4,y,320,48,Command::ChapterOpen,0);y+=60;}
  if(link_quest()&&((link_quest()==4)==g.completedQuests)){button(p,link_quest()==4?"Link project - completed":"The Link project",4,y,320,48,Command::Open,static_cast<int>(Panel::LinkQuest));y+=60;}
  if (g.completedQuests) {
    char text[144];
    for (unsigned town = 0; town < 3; ++town) {
      const auto &q = g.s->quests[town];
      if (!g.s->world.guardianDefeated[town] && !g.s->world.townRestored[town] && !q.completions)
        continue;
      label(p, town_names[town], 8, y, 308, Mint);
      y += 28;
      if (g.s->world.guardianDefeated[town]) {
        label(p, "Relight the Hearth - completed", 10, y, 304);
        y += 40;
      }
      if (g.s->world.townRestored[town]) {
        label(p, "Rebuild the town - completed", 10, y, 304);
        y += 40;
      }
      if (q.completions) {
        std::snprintf(text, sizeof(text), "%s\nCompleted %u time%s", kQuests[town].name,
                      q.completions, q.completions == 1 ? "" : "s");
        label(p, text, 10, y, 304);
        y += 68;
      }
    }
    if (y == 52) label(p, "No completed quests yet.", 10, y, 304, Mint);
    return;
  }
  char text[144];
  for (unsigned town = 0; town < 3; ++town) {
    if (!g.s->world.townDiscovered[town])
      continue;
    label(p, town_names[town], 8, y, 308, Mint);
    y += 28;
    if (!g.s->world.guardianDefeated[town]) {
      auto *card = box(p, 4, y, 320, 78, 0x2b4545, 4);
      label(card, "Relight the Hearth", 10, 8, 286);
      label(card, "Win a fair guardian challenge.", 10, 36, 296);

      y += 88;
    } else if (!g.s->world.townRestored[town]) {
      const unsigned wood = 4 + 4 * town, stone = 3 + 3 * town, gold = 35 + 30 * town;
      const auto &items = g.s->inventory;
      const bool ready = items.wood >= wood && items.stone >= stone && items.gold >= gold;
      auto *card = box(p, 4, y, 320, 122, 0x2b4545, 4);
      label(card, "Rebuild the town", 10, 8, 286);
      std::snprintf(text, sizeof(text), "Wood %u / %u   Stone %u / %u\nGold %lu / %u", items.wood,
                    wood, items.stone, stone, static_cast<unsigned long>(items.gold), gold);
      label(card, text, 10, 36, 296);
      label(card, ready ? "Ready: return to the town." : "Gather supplies, then return.", 10, 90,
            296);

      y += 132;
    }
    const auto &q = g.s->quests[town];
    if (q.accepted) {
      const auto &definition = kQuests[town];
      const auto progress = questProgress(*g.s, town);
      auto *card = box(p, 4, y, 320, 156, 0x2b4545, 4);
      label(card, definition.name, 10, 8, 286);
      label(card, definition.description, 10, 34, 296);
      if (town == 0)
        std::snprintf(text, sizeof(text), "Wood %u / 3   Stone %u / 2\n%u / %u supplies",
                      g.s->inventory.wood, g.s->inventory.stone, progress, definition.target);
      else
        std::snprintf(text, sizeof(text), "%u / %u %s", progress, definition.target,
                      town == 1 ? "new steps" : "wild victories");
      label(card, text, 10, 82, 296);
      if (progress >= definition.target)
        std::snprintf(text, sizeof(text), "Ready: return to %s.", town_names[town]);
      else
        std::snprintf(text, sizeof(text), "In progress");
      label(card, text, 10, 122, 296);

      y += 166;
    } else if (g.s->world.guardianDefeated[town]) {
      const bool available = questRepeatAvailable(*g.s, town);
      auto *card = box(p, 4, y, 320, 78, 0x2b4545, 4);
      label(card, available ? "A town request awaits" : "More requests tomorrow", 10, 8, 286);
      label(card, available ? "Visit the town noticeboard." : "Your neighbors thank you.", 10, 36,
            296);
      y += 88;
    }
    y += 8;
  }
  if (y == 52)
    label(p, "Seek Gondwanaland.\nFollow the trail and listen in towns.", 10, y, 304);
}
void draw_level_up(lv_obj_t* p){
 if(!g.levels.count){label(p,"Your team is ready.",8,20,310);return;}
 const auto& n=g.levels.notices[0];char text[100];
 if(!g.levelSkillsPage){
  picture(p,n.species,n.stage,0,0,72,false,0,true,n.sex);
  large_text(label(p,n.name,84,0,234));std::snprintf(text,sizeof(text),"Level %u > %u",n.from,n.to);auto* level=label(p,text,84,34,234,Mint);lv_obj_set_style_text_font(level,&lv_font_montserrat_24,0);
  const auto before=levelStatValues(n.before),after=levelStatValues(n.after);const char* keys[]={"HP","MP","ATK","DEF","MAG","SPD"};
  for(unsigned i=0;i<6;++i){std::snprintf(text,sizeof(text),"%s  %u > %u\n%+d",keys[i],before[i],after[i],int(after[i])-int(before[i]));auto* value=label(p,text,4+(i%2)*164,78+(i/2)*45,160);lv_obj_set_style_text_font(value,&lv_font_montserrat_18,0);}
  label(p,n.skills?"New skills! A / Tap: View":"A / Tap: Continue",4,216,316,Mint);
 }else{
  large_text(label(p,"New skills",4,0,312));unsigned row=0;
  for(unsigned spell=0;spell<kSpellCount;++spell)if(n.skills&(1u<<spell)){const auto& def=spellDefinition(spell);std::snprintf(text,sizeof(text),"%s   MP %u",def.name,def.mpCost);large_text(label(p,text,4,40+row*56,312));std::snprintf(text,sizeof(text),"Power %u - saved in spell memory",def.power);label(p,text,4,68+row++*56,312,Mint);}
  label(p,"A / Tap: Continue",4,218,312,Mint);
 }
 bind(p,Command::LevelNext);
}
unsigned reward_pages(){unsigned count=0;for(unsigned n:g.rewardItems)if(n)++count;return std::max(1u,(count+1)/2);}
void draw_battle_rewards(lv_obj_t* p){
 char text[100];std::snprintf(text,sizeof(text),"Gold +%u | Base XP %u",g.rewardGold,g.rewardXp);large_text(label(p,text,4,4,316));
 label(p,g.rewardArena?(g.rewardFirst?"First-clear prizes":"Replay: first prizes already claimed"):"All rewards are kept automatically",4,34,316,Mint);
 unsigned row=0,visible=0;for(unsigned item=0;item<30;++item)if(g.rewardItems[item]){const unsigned n=row++;if(n/2!=g.postPage)continue;auto* card=box(p,4,74+visible++*70,316,62,0x2b4545,4);inventory_sprite(card,item,4,6,48);std::snprintf(text,sizeof(text),"%s x%u",bag_name(item),g.rewardItems[item]);large_text(label(card,text,58,5,250));star_badges(card,bag_stars(item),58,35,10);}
 if(!visible)label(p,g.rewardArena?"XP earned. No additional item prizes.":"Your adventure progress is saved.",4,96,316);
 std::snprintf(text,sizeof(text),"%u / %u   Tap / A: Next   B: Close",g.postPage+1,reward_pages());label(p,text,4,222,316,Mint);bind(p,Command::TextNext);
}
void draw_shop(lv_obj_t *p) {
  char text[100];std::snprintf(text,sizeof(text),"Gold %lu",static_cast<unsigned long>(g.s->inventory.gold));large_text(label(p,text,8,0,312));int row=0;
  button(p,g.shopSelling?"Buy supplies":"Sell items",4,32,320,48,Command::ShopMode);
  if(g.shopSelling){for(unsigned item=0;item<15+hw::kCatalogItems;++item){const auto count=bag_count(item);if(!count||!hw::shopSellPrice(item))continue;auto* card=button(p,"",4,96+row++*68,320,56,Command::ShopSell,item);inventory_sprite(card,item,4,3,46);item_name(card,bag_name(item),bag_stars(item),56,2);std::snprintf(text,sizeof(text),"Have %u | Sell %u G each",count,hw::shopSellPrice(item));label(card,text,56,30,258,Mint);}if(!row)label(p,"No supplies to sell.",8,100,312);return;}
  for(unsigned item=0;item<unsigned(ShopItem::Count);++item){const auto offer=shopOffer(*g.s,ShopItem(item));if(!offer.available)continue;
    auto* card=button(p,"",4,96+row++*68,320,56,Command::ShopBuy,item);inventory_sprite(card,shop_bag_id(item),4,3,46);label(card,offer.name,56,2,196);star_badges(card,item<100?shopItemStars(ShopItem(item)):item-100,260,8,12);std::snprintf(text,sizeof(text),"%u G each    Have %u",offer.price,shopOwned(*g.s,ShopItem(item)));label(card,text,56,30,258,Mint);
  }
  if(g.hooks.buy_bond_gift)for(unsigned tier=2;tier<=4;++tier){const auto offer=hw::bondGiftOffer(*g.s,tier);if(!offer.available)continue;auto* card=button(p,"",4,96+row++*68,320,56,Command::ShopBuy,100+tier);inventory_sprite(card,shop_bag_id(100+tier),4,3,46);label(card,offer.name,56,2,196);star_badges(card,tier,260,8,12);std::snprintf(text,sizeof(text),"%u G each    Have %u",offer.price,gift_count(tier));label(card,text,56,30,258,Mint);}
  if(g.hooks.catalog_buy)for(unsigned item=0;item<hw::kCatalogItems;++item){const auto offer=hw::catalogOffer(*g.s,item);if(!offer.available)continue;auto* card=button(p,"",4,96+row++*68,320,56,Command::ShopBuy,200+item);inventory_sprite(card,shop_bag_id(200+item),4,3,46);label(card,offer.name,56,1,196);star_badges(card,hw::catalogItems[item].stars,258,5,10);std::snprintf(text,sizeof(text),"%u G | Have %u",offer.price,catalog_count(item));large_text(label(card,text,56,29,240,Mint));}
  if(!row)large_text(label(p,"Visit a town shop.",8,42,304));
}
void draw_shop_amount(lv_obj_t* p){
 const auto item=g.shopItem;const auto offer=g.shopSelling?ShopOffer{bag_name(item),std::uint16_t(hw::shopSellPrice(item)),true}:ui_shop_offer(item);const auto limit=ui_shop_limit(item);g.shopQuantity=limit?std::min(g.shopQuantity,limit):1;char text[100];
 large_text(label(p,offer.name,8,0,258));inventory_sprite(p,g.shopSelling?item:shop_bag_id(item),276,0,40);std::snprintf(text,sizeof(text),"Gold %lu   Have %u",static_cast<unsigned long>(g.s->inventory.gold),(g.shopSelling?bag_count(item):ui_shop_owned(item)));large_text(label(p,text,8,30,312));
 std::snprintf(text,sizeof(text),"How many?  %u",g.shopQuantity);auto* count=label(p,text,8,63,312);g.quantityLabel=count;lv_obj_set_style_text_font(count,&lv_font_montserrat_24,0);
 button(p,"-",4,99,100,48,Command::ShopQuantity,-1);button(p,"+",114,99,100,48,Command::ShopQuantity,1);button(p,"Max",224,99,100,48,Command::ShopQuantity,0);
 std::snprintf(text,sizeof(text),"%u G each   Total %u G",offer.price,offer.price*g.shopQuantity);g.totalLabel=label(p,text,8,153,312);large_text(g.totalLabel);
 auto* buy=button(p,limit?(g.shopSelling?"Sell":"Buy"):"No gold / space / stock",4,180,320,48,Command::ShopConfirm);if(!limit)lv_obj_add_state(buy,LV_STATE_DISABLED);
}
void draw_lark_map(lv_obj_t* p){
 label(p,"Drag map. X = cannot travel",4,0,320,Mint);
 auto* viewport=map_viewport(p,4,28,320,212);g.navigationViewport=viewport;
 lv_obj_add_flag(viewport,LV_OBJ_FLAG_SCROLLABLE);
 for(unsigned cell=0;cell<81;++cell)draw_map_tile(viewport,cell,48,true);
 lv_obj_update_layout(viewport);lv_obj_scroll_to(viewport,std::max(0,int(g.s->world.x)*48-138),std::max(0,int(g.s->world.y)*48-84),LV_ANIM_OFF);
}
void draw_lark_confirm(lv_obj_t* p){char text[120];std::snprintf(text,sizeof(text),"Travel to square %u, %u?",g.larkDestination%9,g.larkDestination/9);large_text(label(p,text,8,24,310));label(p,g.s->world.revealed[g.larkDestination]?"A revealed destination.":"An unexplored destination.",8,72,310,Mint);button(p,"Travel with Lark",4,132,320,66,Command::LarkConfirm);label(p,"B: Choose another square",8,210,310,Mint);}
void draw_family_tree(lv_obj_t *p) {
  lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
  g.familyIdCount = 0;
  g.familyMore = false;
  g.familyNext = 0;
  FamilyNode focus;
  if (!g.familyFocus || !g.hooks.family_node ||
      g.hooks.family_node(g.familyFocus, focus) != ArchiveStatus::Ok || focus.id != g.familyFocus) {
    label(p, "Family record unavailable.", 8, 12, 310);
    return;
  }
  char text[64];
  std::snprintf(text, sizeof(text), "Generation %llu",
                static_cast<unsigned long long>(focus.generation));
  label(p, text, 6, 2, 250, Mint);
  if (focus.parentA || focus.parentB) {
    if (focus.parentA)
      box(p, 77, 88, 2, 12, 0x6d806a);
    if (focus.parentB)
      box(p, 249, 88, 2, 12, 0x6d806a);
    const int left = focus.parentA ? 78 : 166, right = focus.parentB ? 250 : 166;
    box(p, left, 98, right - left + 1, 2, 0x6d806a);
    box(p, 165, 98, 2, 8, 0x6d806a);
  } else {
    auto *symbol = lv_image_create(p);
    safe_image_source(symbol, &icons[static_cast<int>(Icon::Family)].d);
    lv_image_set_scale(symbol, 512);
    lv_obj_set_pos(symbol, 158, 44);
    auto *founder = label(p, "Founder", 104, 78, 124, Mint);
    lv_obj_set_style_text_align(founder, LV_TEXT_ALIGN_CENTER, 0);
  }
  const auto node = [&](EntityId id, int x, int y, int w, int h, bool selectedNode) {
    if (!id)
      return;
    FamilyNode record;
    const bool ok = selectedNode
                        ? (record = focus, true)
                        : g.hooks.family_node(id, record) == ArchiveStatus::Ok && record.id == id;
    if (g.familyIdCount >= g.familyIds.size())
      return;
    const auto index = g.familyIdCount++;
    g.familyIds[index] = id;
    auto *card = button(p, "", x, y, w, h, Command::FamilyFocus, index);
    lv_obj_set_style_bg_color(card, lv_color_hex(selectedNode ? 0x48694e : 0x2b4545), 0);
    if (selectedNode)
      lv_obj_remove_flag(card, LV_OBJ_FLAG_CLICKABLE);
    if (!ok) {
      auto *missing = label(card, "Record unavailable", 4, 8, w - 8, Mint);
      lv_obj_set_style_text_align(missing, LV_TEXT_ALIGN_CENTER, 0);
      return;
    }
    const int size = h >= 80 ? 56 : h >= 66 ? 42 : 34;
    if (record.species < kSpeciesCount && record.stage >= 1 && record.stage <= 3)
      recorded_picture(card,record,(w-size)/2,2,size);
    char name[24];
    std::snprintf(name, sizeof(name), "%.*s", static_cast<int>(sizeof(record.nickname)),
                  record.nickname);
    auto *caption = label(card, name, 4, h - 19, w - 8);
    lv_obj_set_height(caption, 16);
    lv_label_set_long_mode(caption, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(caption, LV_TEXT_ALIGN_CENTER, 0);
    if (record.flags & FamilyDeparted)
      label(card, LV_SYMBOL_RIGHT, w - 14, 2, 10, Mint);
    else if (record.flags & (FamilyCold | FamilyHibernating))
      label(card, "z", w - 14, 2, 10, Mint);
  };
  node(focus.parentA, 4, 24, 148, 66, false);
  node(focus.parentB, 176, 24, 148, 66, false);
  node(focus.id, 111, 104, 110, 82, true);
  if (focus.partnerId) {
    box(p, 221, 144, 31, 2, 0x6d806a);
    auto *heart = lv_image_create(p);
    safe_image_source(heart, &icons[static_cast<int>(Icon::Heart)].d);
    lv_obj_set_pos(heart, 233, 136);
    label(p, "Partner", 252, 90, 72, Mint);
    node(focus.partnerId, 252, 108, 72, 70, false);
  }
  if (focus.flags & FamilyDeparted)label(p,"Departed",252,180,72,Mint);
  if ((focus.flags & FamilyCold) && !(focus.flags & FamilyDeparted) && at_stable() && g.hooks.restore_pet) {
    auto *wake = button(p, "Wake", 256, 180, 68, 40, Command::FamilyWake);
    lv_obj_set_ext_click_area(wake, 2);
  }
  auto *children = label(p, "Children", 104, 188, 124, Mint);
  lv_obj_set_style_text_align(children, LV_TEXT_ALIGN_CENTER, 0);
  FamilyNode rows[2];
  unsigned char count = 0;
  bool more = false;
  const auto status = g.hooks.family_children
                          ? g.hooks.family_children(focus.id, g.familyAfter, rows, 2, count, more)
                          : ArchiveStatus::Unsupported;
  if (status == ArchiveStatus::Ok && count <= 2) {
    for (unsigned i = 0; i < count; ++i)
      node(rows[i].id, 50 + i * 104, 206, 96, 58, false);
    if (count)
      g.familyNext = rows[count - 1].id;
    g.familyMore = more && count;
    if (!count)
      label(p, "No children yet", 110, 220, 152, Mint);
  } else
    label(p, "Records unavailable", 84, 220, 220, Mint);
  if (g.familyAfter)
    button(p, LV_SYMBOL_PREV, 4, 213, 40, 44, Command::FamilyFirst);
  if (g.familyMore)
    button(p, LV_SYMBOL_NEXT, 288, 213, 40, 44, Command::FamilyNext);
}
void draw_cold_stable(lv_obj_t *p) {
  lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
  g.coldCount = 0;
  g.coldNext = 0;
  g.coldMore = false;
  FamilyNode rows[4];
  unsigned char count = 0;
  bool more = false;
  const auto status = g.hooks.stable_cold_page
                          ? g.hooks.stable_cold_page(g.coldAfter, rows, 3, count, more)
                          : ArchiveStatus::Unsupported;
  if (status != ArchiveStatus::Ok || count > 3) {
    label(p, "Stable records unavailable.", 8, 12, 310);
    return;
  }
  for (unsigned i = 0; i < count; ++i) {
    const auto &record = rows[i];
    g.coldIds[g.coldCount++] = record.id;
    auto *card = button(p, "", 0, i * 54, atHome(*g.s) ? 246 : 328, 50, Command::ColdFocus, i);
    if (record.species < kSpeciesCount && record.stage >= 1 && record.stage <= 3)
      recorded_picture(card,record,3,3,40);
    char name[24], generation[48];
    std::snprintf(name, sizeof(name), "%.*s", static_cast<int>(sizeof(record.nickname)),
                  record.nickname);
    auto *caption = label(card, name, 52, 5, atHome(*g.s) ? 184 : 260);
    lv_obj_set_height(caption, 16);
    lv_label_set_long_mode(caption, LV_LABEL_LONG_DOT);
    std::snprintf(generation, sizeof(generation), "Gen %llu",
                  static_cast<unsigned long long>(record.generation));
    auto *depth = label(card, generation, 52, 28, atHome(*g.s) ? 184 : 260, Mint);
    lv_obj_set_height(depth, 16);
    lv_label_set_long_mode(depth, LV_LABEL_LONG_DOT);
    if (at_stable() && g.hooks.restore_pet)
      button(p, "Wake", 256, i * 54 + 3, 68, 44, Command::ColdWake, i);
  }
  if (count)
    g.coldNext = rows[count - 1].id;
  g.coldMore = more && count;
  if (!count)
    label(p, "No hibernating companions.", 8, 12, 310);
  if (g.coldAfter)
    button(p, LV_SYMBOL_PREV, 4, 190, 68, 40, Command::ColdFirst);
  if (g.coldMore)
    button(p, LV_SYMBOL_NEXT, 256, 190, 68, 40, Command::ColdNext);
}
void draw_spells(lv_obj_t *p) {
  if (g.actor >= g.s->partyCount)
    return;
  auto &m = g.s->monsters[g.s->party[g.actor]];
  unsigned row = 0;
  for (unsigned i = 0; i < equippedSpellCount(m); ++i) {
    unsigned sp = m.activeSpells[i];
    if (sp < kSpellCount) {
      char detail[40];
      std::snprintf(detail, sizeof(detail), "MP %u", spellDefinition(sp).mpCost);
      auto *card = spell_card(p, spellDefinition(sp).name, detail, sp, 4 + (row % 2) * 164,
                              (row / 2) * 74, 156, Command::BattleSpell);
      if (!spellUnlocked(m,sp)||m.mp < spellDefinition(sp).mpCost) {
        lv_obj_add_state(card, LV_STATE_DISABLED);
        lv_obj_set_style_opa(card, 145, LV_STATE_DISABLED);
      }
      ++row;
    }
  }
  if (!row)
    label(p, "No spells yet. Attack is ready.", 8, 10, 310);
}
void draw_abilities(lv_obj_t *p) {
 const auto* m=selected();if(!m)return;
 if(m->activeCount>kEquippedSpellLimit){
  if(g.loadoutId!=m->id){g.loadoutId=m->id;g.loadoutMask=0;for(unsigned i=0;i<kEquippedSpellLimit;++i)g.loadoutMask|=1u<<m->activeSpells[i];}
  large_text(label(p,"Equip up to 3; memory keeps all",4,0,320,Mint));
  for(unsigned i=0;i<m->activeCount;++i){const auto spell=m->activeSpells[i];char text[64];std::snprintf(text,sizeof(text),"%s %s",g.loadoutMask&(1u<<spell)?LV_SYMBOL_OK:"",spellDefinition(spell).name);button(p,text,4+(i%2)*164,24+(i/2)*64,156,56,Command::LoadoutToggle,spell);}
  button(p,"Equip chosen spells",4,212,320,40,Command::LoadoutSave);return;
 }
 char header[64];std::snprintf(header,sizeof(header),"Spell memory - %u / 3 equipped",equippedSpellCount(*m));label(p,header,4,0,320,Mint);unsigned row=0;
 for(unsigned spell=0;spell<kSpellCount;++spell)if(m->spellHistory&(1u<<spell)){
  bool equipped=false;for(unsigned i=0;i<equippedSpellCount(*m);++i)equipped|=m->activeSpells[i]==spell;
  char detail[80];if(!spellUnlocked(*m,spell))std::snprintf(detail,sizeof(detail),"Locked - %s, Lv %u",spellRequiredLevel(*m,spell)>=20?"Adult":spellRequiredLevel(*m,spell)>=10?"Young":"Baby",spellRequiredLevel(*m,spell));else std::snprintf(detail,sizeof(detail),"%s - MP %u",equipped?"Equipped":"In memory",spellDefinition(spell).mpCost);
  spell_card(p,spellDefinition(spell).name,detail,spell,4,28+row++*74,316,Command::SkillInspect,(m->pendingSpells&(1u<<spell))!=0);
 }
 for(unsigned i=0;i<m->passiveCount;++i)if(m->passives[i]<kPassiveCount)button(p,passive_names[m->passives[i]],4,28+row++*74,316,68,Command::SkillInspect,kSpellCount+m->passives[i]);
 const auto travel=speciesTravelSkills(m->species);
 if(travel){button(p,rideSpeedMultiplier(*m)>1?"Ride - 2x travel":"Ride - travel passive",4,28+row++*74,316,68,Command::SkillInspect,kSpellCount+kPassiveCount);for(unsigned i=0;i<4;++i)if(travel&(1u<<i)){char text[72];std::snprintf(text,sizeof(text),"%s - travel passive",rideSkillName(static_cast<RideSkill>(1u<<i)));button(p,text,4,28+row++*74,316,68,Command::SkillInspect,kSpellCount+kPassiveCount+1+i);}}
 if(!row)label(p,"No remembered spells yet.",8,40,310);

}
const char* skill_flavor(unsigned skill){
 static const char* const flavor[]={
 "A fearless little leap with a surprisingly firm landing.","A bright spark dances between eager paws.","A small kindness closes a painful wound.","A cozy shell turns courage into cover.","A playful breeze suddenly finds its strength.","Heavy eyelids follow a drifting whisper.","A practiced strike leaves no room to hesitate.","A hungry flame leaps toward its mark.","Warm light stitches strength back together.","An unseen wall answers a companion's resolve.","The wind gathers itself into a single fierce rush.","A quiet dream interrupts the noise of battle.","Wild determination becomes a devastating blow.","A roaring blaze fills the air with fierce light.","Fresh strength blooms where weariness had settled.","A sheltered circle holds back the coming storm.","Restless winds answer a thunderous call.","A deep dream pulls at the edges of waking.","The grove lends its oldest, gentlest kindness.","A crown of living embers burns with royal pride.","Patient gears turn to raise a tireless defense.","A moonlit melody invites the world to grow quiet.","One heartfelt wish reaches every standing friend.","Crystal light erupts in a dazzling burst.","A pearl-bright veil shelters its cherished bearer.","Distant stars answer a dragon's final refrain.",
 "A mischievous green mist makes patience a dangerous opponent.","A crisp little snowflake steals the hurry from rushing feet.","A brave cry turns a quiet companion into a determined striker.","A ringing pulse scatters even a carefully woven ward.","A violet thread borrows a little strength from a rival.",
 "A steady heart stands firm when the road turns rough.","Quick feet are always ready for the next adventure.","A little inner fire makes every spell shine brighter.","A caring nature finds extra comfort in medicine.","A sturdy hide turns hard knocks aside.","Bold strikes carry the weight of fierce resolve.","A deep inner reserve sustains the longest journey.","A focused mind balances strength and magic."};
 static_assert(sizeof(flavor)/sizeof(*flavor)==kSpellCount+kPassiveCount,"Describe every skill");
 return skill<kSpellCount+kPassiveCount?flavor[skill]:"";
}
void draw_skill_detail(lv_obj_t* p){
 const auto* m=selected();if(!m)return;const unsigned skill=g.inspectedSkill;
 if(skill>=kSpellCount+kPassiveCount){
  const unsigned travel=skill-(kSpellCount+kPassiveCount);if(travel>4||!speciesTravelSkills(m->species))return;
  large_text(label(p,travel?rideSkillName(static_cast<RideSkill>(1u<<(travel-1))):"Ride",4,0,316));
  label(p,travel?rideSkillDescription(static_cast<RideSkill>(1u<<(travel-1))):"A trusted companion carries you along the trail. Tap this monster, then choose Ride.",4,48,316,Mint);
  label(p,"Travel passive - no MP or spell slot",4,146,316);
  label(p,"Works at every growth stage. The carrier must be awake, alive and in your party.",4,190,316);
  if(travel==2)label(p,"Abacrab can climb the eastern mountains. It is an ordinary wild catch; breeding and Link are not required.",4,264,316,Mint);
  else label(p,"Choose Ride from Care. On restricted ground, an available capable teammate carries you automatically. Return to normal ground to dismount.",4,264,316,Mint);
  if(rideSpeedMultiplier(*m)>1)label(p,"2x map travel: 150 physical steps per tile without a step item. Item charges and walking XP still use physical steps.",4,362,316,Mint);
  return;
 }
 const bool passive=skill>=kSpellCount;
 large_text(label(p,passive?passive_names[skill-kSpellCount]:spellDefinition(skill).name,4,0,316));
 label(p,skill_flavor(skill),4,46,316,Mint);
 char text[160];
 if(passive){
  static const char* const effects[]={"Max HP +10%; physical damage received -10%.","Speed +10%; Chill lasts 1 turn instead of 2.","Magic +10%; fire damage +10%.","Healing medicines +20%; healing spells +10%. Revival rates are unchanged.","Defense +10%; poison deals 5% max HP instead of 8%.","Attack +10%; physical damage +10%.","Max MP +15% before the stat cap.","Attack and Magic +5% before the stat cap."};
  label(p,"Passive - always active, no MP cost",4,146,316);
  label(p,effects[skill-kSpellCount],4,190,316);return;
 }
 const auto& def=spellDefinition(skill);spell_metadata(skill,text,sizeof(text));label(p,text,4,146,316);
 std::snprintf(text,sizeof(text),"%u star%s%s",def.stars,def.stars==1?"":"s",def.signature?" - signature spell":"");label(p,text,4,184,316,Mint);
 const unsigned power=magicPower(*m,def.power);
 const char* target=def.effect==SpellEffect::Heal?"Self":def.effect==SpellEffect::PartyHeal?"Standing party members":def.effect==SpellEffect::Shield||def.effect==SpellEffect::Rally?"Self":"One enemy";
 std::snprintf(text,sizeof(text),"Target: %s",target);label(p,text,4,244,316);
 std::snprintf(text,sizeof(text),"Power %u | %s %u",def.power,physicalSpell(skill)?"Attack":"Magic",physicalSpell(skill)?stats(*m).attack:stats(*m).magic);label(p,text,4,286,316);
 const unsigned actual=def.effect==SpellEffect::Poison?8:def.effect==SpellEffect::Rally?25:def.effect==SpellEffect::Shield?std::min(100u,power):def.effect==SpellEffect::Heal||def.effect==SpellEffect::PartyHeal?tacticalHealing(def.power,stats(*m).magic,passiveMask(*m),stats(*m).hp):physicalSpell(skill)?stats(*m).attack*(80+def.power)/100:power;
 std::snprintf(text,sizeof(text),"With this monster: %u %s",actual,def.effect==SpellEffect::Heal||def.effect==SpellEffect::PartyHeal?"HP restored":def.effect==SpellEffect::Shield?"damage absorbed":def.effect==SpellEffect::Poison?"percent HP per turn":def.effect==SpellEffect::Rally?"percent physical boost":"power before defense / counters");label(p,text,4,344,316);
 label(p,tacticalDescription(skill),4,402,316,Mint);

 if(def.duration){std::snprintf(text,sizeof(text),"Duration: %u turn%s",def.duration,def.duration==1?"":"s");label(p,text,4,488,316);}
 std::snprintf(text,sizeof(text),"Learn level range: %u-%u",def.minLearnLevel,def.maxLearnLevel);label(p,text,4,530,316);
 bool equipped=false;for(unsigned i=0;i<equippedSpellCount(*m);++i)equipped|=m->activeSpells[i]==skill;
 if(m->spellHistory&(1u<<skill)){
  if(!spellUnlocked(*m,skill)){std::snprintf(text,sizeof(text),"In memory - unlocks at Lv %u",spellRequiredLevel(*m,skill));label(p,text,4,104,316,Mint);}
  else if(equipped)label(p,"Equipped - remembered permanently",4,104,316,Mint);
  else button(p,"Equip spell",4,98,316,42,Command::LearnSpell,skill);
 }
}
int battle_item_fit(unsigned item,unsigned slot){
  if(slot>=g.s->partyCount)return -1;
  if(item>=100)return hw::catalogTargetFit(*g.s,item-100,g.s->party[slot]);
  const auto& m=g.s->monsters[g.s->party[slot]];if(m.hibernating)return -1;
  if(item==5)return !m.hp?100:-1;
  if(!m.hp)return -1;
  const auto st=stats(m);
  if(item==3)return m.hp<st.hp?int(100u*(st.hp-m.hp)/std::max(1u,unsigned(st.hp))):-1;
  if(item==4)return m.mp<st.mp?int(100u*(st.mp-m.mp)/std::max(1u,unsigned(st.mp))):-1;
  return -1;
}
void draw_items(lv_obj_t *p) {
  if(g.s->battle.arena){label(p,"Arena rules: no items. B returns to Attack or Spells.",8,16,310);return;}
  if(battleItemUsed(*g.s)){label(p,"One item already used. B returns to Attack or Spells.",8,16,310);return;}
  const char *names[] = {"Meat", "Glazed Meat", "Star Roast", "Herb", "Ether", "Revival seed"};
  unsigned values[] = {g.s->inventory.treats[0], g.s->inventory.treats[1], g.s->inventory.treats[2],
                       g.s->inventory.medicine, g.s->inventory.ether, revivalCount(*g.s)};
  char text[48];
  unsigned row=0;
  for (int i = 0; i < 6; ++i) {
    if(!values[i]){continue;}
    if(i>=3){bool needed=false;for(unsigned slot=0;slot<g.s->partyCount;++slot)needed|=battle_item_fit(i,slot)>=0;if(!needed)continue;}
    std::snprintf(text, sizeof(text), "%s  %u", names[i], values[i]);
    auto* card=button(p,"",4,row++*60,320,48,Command::BattleItem,i);static const unsigned ids[]={1,2,3,4,5,11};inventory_sprite(card,ids[i],4,4,40);label(card,text,52,13,258);
  }
  for(unsigned i=2;i<=7;++i){if(!catalog_count(i))continue;bool fit=false;for(unsigned slot=0;slot<g.s->partyCount;++slot)fit|=hw::catalogTargetFit(*g.s,i,g.s->party[slot])>=0;if(!fit)continue;std::snprintf(text,sizeof(text),"%s  %u",hw::catalogItems[i].name,catalog_count(i));auto* card=button(p,"",4,row++*60,320,48,Command::BattleItem,100+i);inventory_sprite(card,15+i,4,4,40);label(card,text,52,13,258);}
  if(!row)label(p,"Your battle supplies are empty.",8,12,310);
}
void draw_quest(lv_obj_t *p) {
  const int t = currentTown(*g.s);
  if (t < 0)
    return;
  const auto &q = g.s->quests[t];
  const auto &def = kQuests[t];
  label(p, def.name, 8, 4, 310);
  label(p, def.description, 8, 35, 310);
  char n[80];
  std::snprintf(n, sizeof(n), "%u / %u     %u G", questProgress(*g.s, t), def.target,
                def.goldReward);
  label(p, n, 8, 117, 310);
  label(p,q.accepted?(questProgress(*g.s,t)>=def.target?"Ready to claim":"In progress"):questRepeatAvailable(*g.s,t)?"Not started":"Reward claimed. More tomorrow.",8,150,310,Mint);
  if (!q.accepted && questRepeatAvailable(*g.s, t))
    button(p, "Accept request", 12, 183, 304, 48, Command::AcceptQuest, t, 0, true);
  if (q.accepted && questProgress(*g.s, t) >= def.target)
    button(p, "Claim reward", 12, 183, 304, 48, Command::ClaimQuest, t, 0, true);
  if (g.s->world.guardianDefeated[t] && !g.s->world.townRestored[t])
    button(p, "Deliver project supplies", 12, 243, 304, 44, Command::Restore);
  button(p,"Talk",12,300,304,44,Command::DailyHint,3+t*2);
  char repair[180];const auto stage=town_repair_stage(t);std::snprintf(repair,sizeof(repair),"Town goals: %u\n%s%s",q.completions,hw::townRepairName(stage),stage<4?"\nDaily goals help rebuild the town.":"\nThe community keeps growing.");label(p,repair,8,360,310,Mint);

}
void draw_event(lv_obj_t *p) {
 if(g.s->event.type==EncounterType::None)return;
 bind(p,Command::EncounterPause);
 const bool merchant=g.s->event.type==EncounterType::Merchant,traveler=g.s->event.type==EncounterType::Clue;
 if(traveler||merchant){const unsigned who=traveler?g.s->event.detail%5:1;auto* image=lv_image_create(p);safe_image_source(image,travelerImages[who]);lv_obj_set_pos(image,0,24);lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);large_text(label(p,merchant?"Traveling supplier":travelerName(who),120,28,200));label(p,merchant?"Fresh supplies for the road. Take a look?":travelerOffer(who),120,78,200);auto* accept=button(p,merchant?"Shop":who==3?"Choose destination":"Accept",4,164,320,80,merchant?Command::Open:Command::TravelerAccept,merchant?int(Panel::Shop):0);lv_obj_set_ext_click_area(accept,10);}
 else{tile(p,"care",10,126,24,76);large_text(label(p,"A roadside supply cache",8,110,310));auto* collect=button(p,"Collect",4,164,320,80,Command::InteractEvent);lv_obj_set_ext_click_area(collect,10);}
 char timer[64];if(g.s->interactUntilSecond)std::snprintf(timer,sizeof(timer),"Touch to pause: %llus",static_cast<unsigned long long>(g.s->interactUntilSecond>g.s->elapsedSecond?g.s->interactUntilSecond-g.s->elapsedSecond:0));else std::snprintf(timer,sizeof(timer),"Take your time");g.eventTimerLabel=label(p,timer,8,0,310,Mint);
}
void draw_berry(lv_obj_t *p) {
  if(selected())care_hud(p,*selected());
  for (int i = 0; i < 3; ++i) {
    auto *im = lv_image_create(p);
    safe_image_source(im, &icons[static_cast<int>(Icon::Heart)].d);
    lv_obj_set_pos(im, 124 + i * 28, 80);
    if (i >= g.gameScore)
      lv_obj_set_style_opa(im, 70, 0);
  }
  lv_obj_update_layout(p);g.berryFloor=std::max(90,int(lv_obj_get_content_height(p))-76);
  auto *berry = box(p, g.berryX, g.berryY, 72, 72, 0);g.berryObject=berry;
  lv_obj_set_style_bg_opa(berry, LV_OPA_TRANSP, 0);
  tile(berry, "care", 3, 12, 12, 48);
  lv_obj_add_flag(berry, LV_OBJ_FLAG_CLICKABLE);
  bind(berry, Command::GameCatch, 0, 0, LV_EVENT_PRESSED);
  box(p, 105, 222, 118, 13, 0x91a070, 5);
  box(p, 119, 235, 90, 10, 0x627d5e, 4);
}
void draw_memory(lv_obj_t *p) {
  if(selected())care_hud(p,*selected());
  const int item[] = {2, 3, 5, 6};
  for (int i = 0; i < 8; ++i) {
    int x = (i % 4) * 82, y = (i / 4) * 88 + 92;
    auto *card = button(p, "", x, y, 76, 76, Command::GameCard, i);
    if ((g.memoryMatched & (1u << i)) || i == g.memoryFirst || i == g.memorySecond)
      tile(card, "care", item[g.memoryCards[i]], 14, 14, 48);
    else {
      auto *im = lv_image_create(card);
      safe_image_source(im, &icons[static_cast<int>(Icon::Star)].d);
      lv_image_set_scale(im, 512);
      lv_obj_center(im);
    }
    if (g.memoryMatched & (1u << i))
      lv_obj_set_style_bg_color(card, lv_color_hex(0x708c62), 0);
  }
}
bool cycle_party_monster(lv_dir_t direction){
  if(!g.s||!g.s->partyCount||(direction!=LV_DIR_TOP&&direction!=LV_DIR_BOTTOM))return false;
  unsigned position=0;
  for(unsigned i=0;i<g.s->partyCount;++i)if(g.s->party[i]==g.selected)position=i;
  position=(position+(direction==LV_DIR_TOP?1:g.s->partyCount-1))%g.s->partyCount;
  g.selected=g.s->party[position];g.bodyScroll=0;g.body=nullptr;g.dirty=true;return true;
}
bool monster_page_swipe(lv_dir_t direction){
 if(direction!=LV_DIR_LEFT&&direction!=LV_DIR_RIGHT)return false;
 if(g.panel==Panel::Care&&g.teamPetView){open(Panel::Monster);g.monsterInfoPage=direction==LV_DIR_RIGHT?0:2;g.dirty=true;return true;}
 if(g.panel!=Panel::Monster)return false;
 const int next=int(g.monsterInfoPage)+(direction==LV_DIR_RIGHT?1:-1);
 g.monsterInfoPage=(next+3)%3;g.bodyScroll=0;g.body=nullptr;g.dirty=true;return true;
}
void pet_gesture(lv_event_t *e) {
  if(g.ioBusy)return;
  if (!g.s || (g.panel!=Panel::Monster&&(!g.teamPetView||g.panel!=Panel::Care)))
    return;
  auto *input = lv_event_get_indev(e);
  if (!input)
    return;
  const auto direction = lv_indev_get_gesture_dir(input);
  if (direction != LV_DIR_RIGHT && direction != LV_DIR_LEFT && direction != LV_DIR_TOP &&
      direction != LV_DIR_BOTTOM)
    return;
  if(!claim_gesture(input))return;
  if (g.petGestureLatched)
    return;
  g.petGestureLatched = true;
  g.petGestureInput = input;
  g.petPressMoved = true;
  if (direction==LV_DIR_RIGHT||direction==LV_DIR_LEFT)monster_page_swipe(direction);
  else if(g.teamPetView)cycle_party_monster(direction);
}
bool content_swipe(lv_dir_t dir){
  if((dir!=LV_DIR_LEFT&&dir!=LV_DIR_RIGHT)||g.contentPages<2)return false;
  const unsigned page=std::min(g.contentPages-1,unsigned(std::max(0,g.bodyScroll)/g.contentStride));
  const unsigned next=(page+(dir==LV_DIR_LEFT?1:g.contentPages-1))%g.contentPages;
  g.bodyScroll=next*g.contentStride;
  if(g.pageLabel){char text[24];std::snprintf(text,sizeof(text),"%u / %u",next+1,g.contentPages);lv_label_set_text(g.pageLabel,text);}
  if(g.body)lv_obj_scroll_to_y(g.body,g.bodyScroll,LV_ANIM_OFF);
  return true;
}
void content_gesture(lv_event_t* e){
  if(g.ioBusy)return;
  auto* input=lv_event_get_indev(e);if(!input)return;
  const auto dir=lv_indev_get_gesture_dir(input);
  if(dir==LV_DIR_LEFT||dir==LV_DIR_RIGHT){if(claim_gesture(input))content_swipe(dir);}
  else if(g.panel==Panel::Monster&&g.s->partyCount&&(dir==LV_DIR_TOP||dir==LV_DIR_BOTTOM)){
    if(claim_gesture(input))cycle_party_monster(dir);
  }
}
void paginate_content(lv_obj_t* p){
  lv_obj_update_layout(p);g.contentStride=std::max(1,int(lv_obj_get_content_height(p)));
  const int usable=std::max(1,g.contentStride-18);
  struct Row{lv_obj_t* obj;int y,h;};static std::array<Row,128> rows;
  const unsigned count=std::min<unsigned>(rows.size(),lv_obj_get_child_count(p));
  for(unsigned i=0;i<count;++i){auto* child=lv_obj_get_child(p,i);rows[i]={child,int(lv_obj_get_y(child)),int(lv_obj_get_height(child))};}
  std::sort(rows.begin(),rows.begin()+count,[](const Row& a,const Row& b){return a.y<b.y;});
  int offset=0,last=0;
  for(unsigned i=0;i<count;){unsigned end=i+1;int bottom=rows[i].y+rows[i].h;
    while(end<count&&rows[end].y<bottom){bottom=std::max(bottom,rows[end].y+rows[end].h);++end;}
    const int y=rows[i].y+offset,height=bottom-rows[i].y;
    if(height<=usable&&y%g.contentStride+height>usable)offset+=g.contentStride-y%g.contentStride;
    for(unsigned n=i;n<end;++n)lv_obj_set_y(rows[n].obj,rows[n].y+offset);
    last=std::max(last,bottom+offset);i=end;
  }
  g.contentPages=std::max(1,(last+g.contentStride-1)/g.contentStride);
  // The spacer gives the final page a complete viewport, avoiding a clamped
  // partial scroll that would expose the bottom of the previous page.
  if(g.contentPages>1){auto* spacer=box(p,0,g.contentPages*g.contentStride-1,1,1,Ink);lv_obj_set_style_bg_opa(spacer,LV_OPA_TRANSP,0);}
  lv_obj_remove_flag(p,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scroll_dir(p,LV_DIR_NONE);
  g.bodyScroll=std::min<unsigned>(g.contentPages-1,std::max(0,g.bodyScroll)/g.contentStride)*g.contentStride;
  if(g.contentPages>1){char text[24];std::snprintf(text,sizeof(text),"%u / %u",unsigned(g.bodyScroll/g.contentStride)+1,g.contentPages);
    auto* outer=lv_obj_get_parent(p);g.pageLabel=label(outer,text,250,lv_obj_get_height(outer)-24,70,Mint);}
}
void settings_swipe(lv_dir_t dir){
  if(g.panel!=Panel::Settings||(dir!=LV_DIR_LEFT&&dir!=LV_DIR_RIGHT))return;
  g.settingsPage=(g.settingsPage+(dir==LV_DIR_LEFT?1:2))%3;
  g.bodyScroll=0;g.dirty=true;
}
void settings_gesture(lv_event_t* e){
  if(g.ioBusy)return;
  auto* input=lv_event_get_indev(e);if(!input)return;
  const auto dir=lv_indev_get_gesture_dir(input);
  if(dir!=LV_DIR_LEFT&&dir!=LV_DIR_RIGHT)return;
  if(claim_gesture(input))settings_swipe(dir);
}
void journal_swipe(lv_dir_t dir){
  if(g.panel!=Panel::Journal||(dir!=LV_DIR_LEFT&&dir!=LV_DIR_RIGHT))return;
  const unsigned page=unsigned(std::max(0,g.bodyScroll)/g.contentStride);
  if(g.contentPages>1&&((dir==LV_DIR_LEFT&&page+1<g.contentPages)||(dir==LV_DIR_RIGHT&&page>0))){content_swipe(dir);return;}
  g.journalPage=(g.journalPage+(dir==LV_DIR_LEFT?1:2))%3;
  g.bodyScroll=0;g.body=nullptr;g.dirty=true;
}
void journal_gesture(lv_event_t *e) {
  if(g.ioBusy)return;
  if(g.panel!=Panel::Journal)return;
  auto* input=lv_event_get_indev(e);if(!input)return;
  const auto dir=lv_indev_get_gesture_dir(input);
  if(dir!=LV_DIR_LEFT&&dir!=LV_DIR_RIGHT)return;
  if(claim_gesture(input))journal_swipe(dir);
}
void quest_gesture(lv_event_t *e) {
  if(g.ioBusy)return;
  if (g.panel != Panel::Quests) return;
  auto *input = lv_event_get_indev(e);
  if (!input) return;
  const auto direction = lv_indev_get_gesture_dir(input);
  if (direction != LV_DIR_LEFT && direction != LV_DIR_RIGHT) return;
  if(!claim_gesture(input))return;
  const unsigned page=unsigned(std::max(0,g.bodyScroll)/g.contentStride);
  if(g.contentPages>1&&((direction==LV_DIR_LEFT&&page+1<g.contentPages)||(direction==LV_DIR_RIGHT&&page>0))){content_swipe(direction);return;}
  command(Command::QuestTab, direction == LV_DIR_LEFT ? 1 : 0, 0);
}
const lv_font_t* dialogue_font(){
#if LV_FONT_MONTSERRAT_24
  return &lv_font_montserrat_24;
#else
  return LV_FONT_DEFAULT;
#endif
}
const char* dialogue_page(const char* text,unsigned start,int width,int height,unsigned& next){
  const unsigned length=std::strlen(text);start=std::min(start,length);
  while(start<length&&(text[start]==' '||text[start]=='\n'||text[start]=='\r'))++start;
  unsigned end=start,best=start,lastBreak=start;
  while(end<length){
    ++end;while(end<length&&(static_cast<unsigned char>(text[end])&0xc0)==0x80)++end;
    const unsigned count=end-start;
    if(count>=sizeof(g.dialoguePageText))break;
    std::memcpy(g.dialoguePageText,text+start,count);g.dialoguePageText[count]=0;
    lv_point_t size{};lv_text_get_size(&size,g.dialoguePageText,dialogue_font(),0,4,width,LV_TEXT_FLAG_NONE);
    if(size.y>height)break;
    best=end;if(text[end-1]==' '||text[end-1]=='\n')lastBreak=end;
  }
  unsigned cut=best;
  if(best<length&&lastBreak>start)cut=lastBreak;
  if(cut==start&&start<length){cut=start+1;while(cut<length&&(static_cast<unsigned char>(text[cut])&0xc0)==0x80)++cut;}
  const unsigned count=cut-start;std::memcpy(g.dialoguePageText,text+start,count);g.dialoguePageText[count]=0;
  next=cut;while(next<length&&(text[next]==' '||text[next]=='\n'||text[next]=='\r'))++next;
  return g.dialoguePageText;
}
#include "chapter_two_ui.inc"
#include "companion_showcase.inc"
#include "arrow_navigation.inc"
void draw_panel() {
  if(g.panel==Panel::Map){
    g.petCount=0;auto* p=box(g.root,0,TOP,W,SCENE_H,Dark);g.body=p;draw_map(p);
    lv_obj_update_layout(g.mapViewport);lv_obj_scroll_to(g.mapViewport,g.mapScrollX,g.mapScrollY,LV_ANIM_OFF);
    return;
  }
  if (g.panel == Panel::None)
    return;
  g.petCount = 0;
  const char *title = "";
  switch (g.panel) {
  case Panel::BoostInfo:title="Ongoing items";break;
  case Panel::ChapterProject:title="The voyage project";break;
  case Panel::ChapterPassenger:title="One companion aboard";break;
  case Panel::ChapterBase:title="Landing base";break;
  case Panel::ChapterStory:title=chapterArea(g.s->chapter.branch,g.chapterArea).npc;break;
  case Panel::ChapterTransfer:title="Magic Stable";break;
  case Panel::ChapterNursery:title="Nursery and shrine";break;
  case Panel::HearthFriend: title="Pip the keeper";break;
  case Panel::HearthGuide: title="Pip's guide";break;
  case Panel::Eating:
    title = "Mealtime";
    break;
  case Panel::Care:
    title = "Care";
    break;
  case Panel::Roster:
    title = "Stable";
    break;
  case Panel::Monster:
    title = g.monsterInfoPage==0?"Stats 1/3":g.monsterInfoPage==1?"Care 2/3":"Menu 3/3";
    break;
  case Panel::BagActions: title = "Item actions"; break;
  case Panel::BagGive: title = "Give item"; break;
  case Panel::BagDelete: title = "Discard item"; break;
  case Panel::BagItems:title=bagCategories[g.bagCategory];break;
  case Panel::Bag:
    title = "Item Bag";
    break;
  case Panel::HomeKitchen:title="Kitchen";break;
  case Panel::CookRecipe:title="Cooking";break;
  case Panel::Cookbook:title="Cookbook";break;
  case Panel::Inn:title="Mara - Inn";break;
  case Panel::Display:title="Brightness & sound";break;
  case Panel::HomeChest:title="Storage chest";break;
  case Panel::ChestAmount:title="Move supplies";break;
  case Panel::StableKeeper:title="Stable keeper";break;
  case Panel::StableSelect:title=g.stableService==0?"Pick up":g.stableService==1?"Drop off":g.stableService==2?"Deep sleep":"Wake up";break;
  case Panel::StableSwap:title="Change companions";break;
  case Panel::Desk:title="Your desk";break;
  case Panel::BirthdayAlbum:title="Birthday cards";break;
  case Panel::DexEntry:title="Monster record";break;
  case Panel::LevelUp:title="Level up!";break;
  case Panel::Book:
    title = "Monster Dex";
    break;
  case Panel::MapInfo: title = "Local monsters"; break;
  case Panel::Map:
    title = "Map";
    break;
  case Panel::Directions:
    title = "";
    break;
  case Panel::Settings:
    title = "Settings";
    break;
  case Panel::Clock:
    title = "Daily rhythm";
    break;
  case Panel::Wifi:
    title = "Wi-Fi";
    break;
  case Panel::Updates:
    title = "Updates";
    break;
  case Panel::CompatibilityList:
    title = "Compatibility: highest first";
    break;
  case Panel::PairChoose:
    title = g.choosingMate ? "Select a mate" : "Select a monster to breed";
    break;
  case Panel::Pair:
    title = "Compatibility";
    break;
  case Panel::BreedPreview:title="Offspring preview";break;
  case Panel::LinkQuest:title="The Link project";break;
  case Panel::LinkTeach:title="Your monster teaches you";break;
  case Panel::LinkHowTo:title="Link - How to use";break;
  case Panel::Shrine:title="Prayer shrine";break;
  case Panel::Eggs:title="Egg nursery";break;
  case Panel::Egg:title="Your egg";break;
  case Panel::EggBlessConfirm:title="Today's egg blessing";break;
  case Panel::BreedingGifts:title="Breeding gifts";break;
  case Panel::Inheritance:
    title = "Inheritance: 3 + 1";
    break;
  case Panel::ShopAmount:title=g.shopSelling?"Sell supplies":"Buy supplies";break;
  case Panel::TravelerShow:title="A blessing for the road";break;
  case Panel::LarkMap:title="Lark - Choose destination";break;
  case Panel::LarkConfirm:title="Lark - Travel";break;
  case Panel::Shop:
    title = "Shop";
    break;
  case Panel::Journal:
    title = "Journal";
    break;
  case Panel::Quests:
    title = "Quests";
    break;
  case Panel::FamilyTree:
    title = "Family Tree";
    break;
  case Panel::ColdStable:
    title = "Hibernating";
    break;
  case Panel::Spells:
    title = "Skills";
    break;
  case Panel::Items:
    title = "Items";
    break;
  case Panel::Travel:
    if(g.s->chapter.region){const unsigned area=chapterAreaAt(*g.s,g.travelCell%9,g.travelCell/9);title=g.travelCell==67?"Landing base":area<5?chapterArea(g.s->chapter.branch,area).name:"Checkpoint";}else title = g.travelTown >= 0 ? town_names[g.travelTown] : g.travelCell == 40 ? "Home" : "Checkpoint";
    break;
  case Panel::Playtime:
    title = "Bond Time";
    break;
  case Panel::Games:
    title = "Games";
    break;
  case Panel::Berry:
    title = "";
    break;
  case Panel::Memory:
    title = "";
    break;
  case Panel::Nearby:
    title = "";break;
  case Panel::Diagnostics:
    title = "Device information";
    break;
  case Panel::Party:
    title = "Trail companions";
    break;
  case Panel::Event:
    title = g.s->event.type == EncounterType::Merchant ? "A wandering merchant"
            : g.s->event.type == EncounterType::Clue   ? "A trail traveler"
                                                       : "A tucked-away cache";
    break;
  case Panel::Quest:
    title = "Town request";
    break;
  case Panel::Arena:
    title = "Arena";
    break;
  case Panel::Targets:
    title = "Companion";
    break;
  case Panel::BattleRewards:title=g.rewardArena?"Arena victory":"Rewards";break;
  case Panel::SpellDecision:title="Spell memory";break;
  case Panel::Abilities:
    title = "Skills";
    break;
  case Panel::SkillDetail:title="Skill details";break;
  case Panel::ReplaceSpell:title="Replace an old spell";break;
  case Panel::Dialogue:
    title = g.noticeTitle;
    break;
  default:
    break;
  }
  auto *p = sheet(title);
  switch (g.panel) {
  case Panel::BoostInfo:draw_boost_details(p);break;
  case Panel::ChapterProject:case Panel::ChapterPassenger:case Panel::ChapterBase:case Panel::ChapterStory:case Panel::ChapterTransfer:case Panel::ChapterNursery:draw_chapter_panel(p);break;
  case Panel::HearthFriend:{
    auto* hello=label(p,"Welcome home! I'll look after the stable.",8,4,312);lv_obj_set_style_text_font(hello,&lv_font_montserrat_18,0);
    button(p,"Guide",4,88,152,64,Command::Open,static_cast<int>(Panel::HearthGuide));
    button(p,"Bathe party",168,88,152,64,Command::FriendGroom);
    button(p,"Care",4,164,152,64,Command::PetMenu);
    button(p,"Today's hint",168,164,152,64,Command::DailyHint,0);
    break;
  }
  case Panel::HearthGuide:{
    const char* titles[]={"Welcome home","Top buttons","Bottom controls","Heading north","Living companions","A good night's sleep","Your kitchen"};
    const char* lessons[]={
      "I'll tend the stable while you explore. Your cottage has a bed, kitchen, chest and Monster Dex at the desk. Come home whenever you like.",
      "The four top buttons open your monster team, item bag, quests and Settings. Start with your team to check how your companions are doing.",
      "Adventure bottom: clock, tent, map and team showcase. Menus use arrows: left/right turn pages; up/down browse monsters or move the map view. Grey arrows are inactive. Swipes still work. Side A interacts; B goes back. A/B edge tabs mark those keys.",
      "I've heard of something north. Open the globe map and choose North. Leave town, then walk to follow that road.",
      "Tap a companion for care. Feed, groom or play. Hold the A/TALK side key for two seconds; wait for the ready beep or vibration, then speak. Release to finish. Try asking, Are you hungry?",
      "Your bed and outdoor camps are safe places to rest. Six hours restores health and magic. Use A to wake your team, then B to pack up an outdoor camp.",
      "Your kitchen only lists recipes you have ingredients for. Bring home supplies from your trips and try combining them. Some smells might turn a few heads!"};
    for(unsigned page=0;page<7;++page){auto* card=box(p,0,page*240,320,224,Ink);lv_obj_add_flag(card,LV_OBJ_FLAG_CLICKABLE);bind(card,Command::TextNext);auto* title=label(card,titles[page],4,2,312);lv_obj_set_style_text_font(title,&lv_font_montserrat_18,0);auto* body=label(card,lessons[page],4,36,312);lv_obj_set_style_text_font(body,&lv_font_montserrat_18,0);if(page==3){lv_obj_set_width(body,312);button(card,"Show me North",4,162,304,52,Command::GuideNorth);}}

    break;
  }
  case Panel::Care:
    draw_care(p);
    break;
  case Panel::HomeKitchen:draw_kitchen(p);break;
  case Panel::CookRecipe:draw_cook_recipe(p);break;
  case Panel::Display:{
    char value[40];std::snprintf(value,sizeof(value),"Brightness %u%%",g.brightnessDraft);auto* words=label(p,value,8,4,312);lv_obj_set_style_text_font(words,&lv_font_montserrat_24,0);
    box(p,8,43,312,10,0x3b5152,3);box(p,8,43,312*g.brightnessDraft/100,10,0xe991b0,3);
    button(p,"-",4,68,154,52,Command::DisplayAdjust,-10);button(p,"+",170,68,154,52,Command::DisplayAdjust,10);
    button(p,g.displaySoundDraft?"Sound on":"Sound off",4,132,320,44,Command::DisplaySound);
    button(p,"Save",4,188,320,44,Command::DisplaySave);break;
  }
  case Panel::Cookbook:draw_cookbook(p);break;
  case Panel::Inn:{
    g.innShortRestShown=innShortRestAvailable(*g.s);
    auto* words=label(p,"Choose your stay",8,4,312);lv_obj_set_style_text_font(words,&lv_font_montserrat_24,0);
    large_text(label(p,"10 gold per stay",8,39,312,Mint));
    int y=72;
    if(g.innShortRestShown){
      auto* shortRest=button(p,"",4,y,320,68,Command::InnRest,0);large_text(label(shortRest,"Rest - 10 minutes",12,5,296));label(shortRest,"HP / MP / KO; care unchanged",12,36,296,Mint);y+=80;
    }
    auto* overnight=button(p,"",4,y,320,68,Command::InnRest,1);large_text(label(overnight,"Sleep overnight",12,5,296));label(overnight,"Full night: 75% care",12,36,296,Mint);
    if(!g.innShortRestShown)label(p,"Short rests closed until morning.",8,y+80,312,Mint);
    break;
  }
  case Panel::HomeChest:draw_chest(p);break;
  case Panel::ChestAmount:draw_chest_amount(p);break;
  case Panel::StableKeeper:draw_stable_keeper(p);break;
  case Panel::StableSelect:draw_stable_select(p);break;
  case Panel::StableSwap:draw_stable_swap(p);break;
  case Panel::Roster:
    draw_roster(p, false);
    break;
  case Panel::Monster:
    draw_monster(p);
    break;
  case Panel::BreedingGifts:draw_bond_gifts(p,false);break;
  case Panel::BagActions: draw_bag_action(p); break;
  case Panel::BagGive: draw_bag_give(p); break;
  case Panel::BagDelete: draw_bag_delete(p); break;
  case Panel::BagItems:draw_bag_items(p);break;
  case Panel::Bag:
    draw_bag(p);
    break;
  case Panel::Desk:
    button(p,"Monster Dex",4,8,318,64,Command::Open,static_cast<int>(Panel::Book));
    button(p,"Birthday cards",4,84,318,64,Command::Open,static_cast<int>(Panel::BirthdayAlbum));
    button(p,"Cookbook",4,160,318,64,Command::Open,static_cast<int>(Panel::Cookbook));
    break;
  case Panel::BirthdayAlbum:{
    std::uint16_t years[100]{};
    const unsigned n=g.hooks.birthday_years?g.hooks.birthday_years(years,100):0;
    if(!n)label(p,"Your birthday memories will be kept here.",8,20,310,Mint);
    for(unsigned i=0;i<n;++i){char text[64];hw::BirthdayMemory card{};
      if(g.hooks.birthday_card&&g.hooks.birthday_card(years[i],card))std::snprintf(text,sizeof(text),"%u  -  %llu monsters",years[i],static_cast<unsigned long long>(card.total));
      else std::snprintf(text,sizeof(text),"%u",years[i]);
      button(p,text,4,8+i*76,318,64,Command::BirthdayOpen,years[i]);}
    break;
  }
  case Panel::DexEntry:draw_dex_entry(p);break;
  case Panel::LevelUp:draw_level_up(p);break;
  case Panel::Book:
    draw_book(p);
    break;
  case Panel::MapInfo: draw_map_info(p); break;
  case Panel::Map:
    draw_map(p);
    break;
  case Panel::Directions:
    button(p, LV_SYMBOL_UP, 122, 5, 84, 58, Command::Direction, 0);
    button(p, LV_SYMBOL_RIGHT, 214, 72, 84, 58, Command::Direction, 1);
    button(p, LV_SYMBOL_DOWN, 122, 140, 84, 58, Command::Direction, 2);
    button(p, LV_SYMBOL_LEFT, 30, 72, 84, 58, Command::Direction, 3);
    {auto* hint=label(p,"Eastern mountain paths need Climb. A wild Abacrab can carry you at any age.",8,208,312,Mint);lv_obj_set_style_text_font(hint,&lv_font_montserrat_14,0);}
    break;
  case Panel::Settings:
    draw_settings(p);
    break;
  case Panel::Clock:
    draw_clock(p);
    break;
  case Panel::Wifi:
    draw_wifi(p);
    break;
  case Panel::Updates:
    if (g.hooks.update_status)
      label(p, g.hooks.update_status(), 8, 6, 310);
    if(g.hooks.update_select_sd){const bool sd=g.hooks.update_sd_selected&&g.hooks.update_sd_selected();auto* internal=button(p,sd?"Built-in":"Built-in *",6,92,145,56,Command::UpdateStorage,0);auto* external=button(p,sd?"microSD *":"microSD",173,92,145,56,Command::UpdateStorage,1);if(g.hooks.update_storage_allowed){for(auto* choice:{internal,external}){lv_obj_set_style_bg_color(choice,lv_color_hex(0x424747),LV_STATE_DISABLED);lv_obj_set_style_border_color(choice,lv_color_hex(0x626767),LV_STATE_DISABLED);lv_obj_set_style_opa(choice,LV_OPA_40,LV_STATE_DISABLED);}if(!g.hooks.update_storage_allowed(false))lv_obj_add_state(internal,LV_STATE_DISABLED);if(!g.hooks.update_storage_allowed(true))lv_obj_add_state(external,LV_STATE_DISABLED);}}
    button(p, LV_SYMBOL_REFRESH, 6, 160, 145, 48, Command::UpdateCheck);
    if (g.hooks.update_available && g.hooks.update_available())
      button(p, LV_SYMBOL_DOWNLOAD, 173, 160, 145, 48, Command::UpdateInstall, 0, 0, true);
    if(g.hooks.artwork_status){const auto* status=g.hooks.artwork_status();if(status&&status[0]){g.artworkStatusLabel=label(p,status,8,224,310,Mint);lv_obj_set_style_text_font(g.artworkStatusLabel,&lv_font_montserrat_14,0);lv_obj_set_height(g.artworkStatusLabel,52);if(g.hooks.repair_artwork)button(p,"Repair artwork",6,284,312,48,Command::ArtworkRepair);}}
    break;
  case Panel::CompatibilityList:
    draw_compatibility_list(p);
    break;
  case Panel::PairChoose:
    draw_roster(p, true);
    break;
  case Panel::Pair:
    draw_pair(p);
    break;
  case Panel::BreedPreview:draw_breed_preview(p);break;
  case Panel::LinkQuest:draw_link_quest(p);break;
  case Panel::LinkTeach:draw_link_teach(p);break;
  case Panel::LinkHowTo:draw_link_howto(p);break;
  case Panel::Shrine:label(p,"Free prayers. One try per egg per day. Choose an egg.",8,0,312);draw_eggs(p,56);break;
  case Panel::Eggs:draw_eggs(p);break;
  case Panel::Egg:draw_egg(p);break;
  case Panel::EggBlessConfirm:
    label(p,"Try to change this egg's gender?\n50% chance. One attempt today; try again tomorrow.",8,16,312);
    button(p,"Pray - free",4,170,320,60,Command::EggBlessAccept);break;
  case Panel::Inheritance:
    draw_inheritance(p);
    break;
  case Panel::TravelerShow:{const unsigned who=g.s->event.detail%5;auto* image=lv_image_create(p);safe_image_source(image,travelerImages[who]);lv_obj_set_pos(image,108,20);lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);lv_anim_t anim;lv_anim_init(&anim);lv_anim_set_var(&anim,image);lv_anim_set_values(&anim,who==0?96:108,who==0?120:111);lv_anim_set_duration(&anim,who==0?260:600);lv_anim_set_playback_duration(&anim,who==0?260:600);lv_anim_set_repeat_count(&anim,who==0?5:2);lv_anim_set_exec_cb(&anim,[](void*p,int32_t x){lv_obj_set_x(static_cast<lv_obj_t*>(p),x);});lv_anim_start(&anim);large_text(label(p,who==0?"Mira dances for your party":"Wizzle raises his staff...",8,195,312));bind(p,Command::InteractEvent);break;}
  case Panel::ShopAmount:draw_shop_amount(p);break;
  case Panel::LarkMap:draw_lark_map(p);break;
  case Panel::LarkConfirm:draw_lark_confirm(p);break;
  case Panel::Shop:
    draw_shop(p);
    break;
  case Panel::Journal:
    draw_journal(p);
    break;
  case Panel::Quests:
    draw_quests(p);
    break;
  case Panel::FamilyTree:
    draw_family_tree(p);
    break;
  case Panel::ColdStable:
    draw_cold_stable(p);
    break;
  case Panel::Spells:
    draw_spells(p);
    break;
  case Panel::Items:
    draw_items(p);
    break;
  case Panel::Travel:
    if (g.travelTown >= 0 && currentTown(*g.s) == g.travelTown && !g.s->world.inTown)
      button(p, "Enter town", 60, 90, 208, 64, Command::Enter);
    else if ((g.travelTown < 0 || g.s->world.guardianDefeated[g.travelTown]) &&
             g.s->inventory.feathers && g.travelCell >= 0 && g.travelCell < 81 &&
             g.s->world.visited[g.travelCell] && g.travelCell != g.s->world.y*9+g.s->world.x)
      button(p, "Zoom (1 Wing)", 60, 90, 208, 64, Command::Zoom, g.travelCell);
    else
      label(p, "Destination unavailable", 20, 90, 290);
    break;
  case Panel::Eating:
    draw_eating(p);
    break;
  case Panel::Playtime:
    draw_playtime(p);
    break;
  case Panel::Games:
    if(selected())care_hud(p,*selected());
    button(p, LV_SYMBOL_CHARGE, 12, 100, 140, 146, Command::GameStart, 0);
    tile(p, "care", 3, 58, 143, 48);
    button(p, LV_SYMBOL_SHUFFLE, 176, 100, 140, 146, Command::GameStart, 1);
    break;
  case Panel::Berry:
    draw_berry(p);
    break;
  case Panel::Memory:
    draw_memory(p);
    break;
  case Panel::Nearby: {
    if(g.hooks.link_view){draw_link_live(p);break;}
    const bool owned=g.hooks.link_owned&&g.hooks.link_owned();
    if(!owned&&!g.developerNearby){label(p,"",8,8,310);break;}
    const bool on=g.hooks.nearby_enabled&&g.hooks.nearby_enabled();
    label(p,g.developerNearby&&!owned?"Nearby test":"Link",8,8,310);
    const bool radio=g.hooks.nearby_radio_active&&g.hooks.nearby_radio_active();
    button(p,on?"End session":"Start session",4,32,320,56,Command::Nearby);
    const bool greeting=g.greetingUntil>lv_tick_get();
    label(p,on?(greeting?"Companion found!":"Searching for a nearby Link..."):radio?"Shutting down Bluetooth...":"Session ended. Bluetooth off.",8,102,310);
    if(on&&greeting){picture(p,g.guestSpecies,g.guestStage,120,132,80);}
    else if(on)label(p,"B cancels. Search ends after 2 minutes.",8,156,310,Mint);
    label(p,"PvP: no items. One attack or spell per turn.",8,222,310,Mint);
    break;
  }
  case Panel::Diagnostics: {
    char versionText[64];std::snprintf(versionText,sizeof(versionText),"EarthWild - Chapter 1\n%s",g.hooks.build_version?g.hooks.build_version():"");
    auto* version=button(p,versionText,4,6,320,52,Command::DeveloperNearby);
    (void)version;
    int infoY=76;
    if(g.hooks.memory_info){
      for(unsigned row=0;row<5;++row){
        const auto* text=g.hooks.memory_info(row);
        if(text&&text[0]){label(p,text,8,infoY,310);infoY+=70;}
      }
    }
    label(p,g.hooks.device_info?g.hooks.device_info():"Device information",8,infoY,310);
    break;
  }
  case Panel::Party:
    for (unsigned i = 0; i < 3; ++i) {
      char n[40];
      std::snprintf(n, sizeof(n), "%u", i + 1);
      button(p, n, 7 + i * 108, 48, 98, 125, Command::PartySlot, i);
      if (i < g.s->partyCount) {
        companion_picture(p,g.s->party[i],7+i*108,66,96);
      }
    }
    for (unsigned i = 0; i < g.s->partyCount; ++i)
      if (g.s->party[i] == g.selected)
        button(p, LV_SYMBOL_MINUS, 86, 195, 156, 42, Command::PartyRemove, i);
    break;
  case Panel::Dialogue:{
    lv_obj_add_flag(p,LV_OBJ_FLAG_CLICKABLE);bind(p,Command::TextNext);
    lv_obj_update_layout(p);lv_obj_remove_flag(p,LV_OBJ_FLAG_SCROLLABLE);
    const int town=currentTown(*g.s),height=lv_obj_get_content_height(p),width=lv_obj_get_content_width(p)-16;
    const bool challenge=g.monsterDistrict&&g.townFocus==6&&town>=0&&g.s->world.inTown&&!g.homeTown&&near(guardian_position(currentTown(*g.s)).x,guardian_position(currentTown(*g.s)).y)&&!guardianRecruited(*g.s,town);
    const bool breeder=!g.monsterDistrict&&town==2&&g.s->world.inTown&&near(3,2)&&g.s->breederUnlocked;
    const int reserve=challenge||breeder?102:42;g.bodyScroll=0;lv_obj_scroll_to_y(p,0,LV_ANIM_OFF);
    auto* text=label(p,dialogue_page(g.noticeText,g.noticeStart,width,std::max(28,height-reserve),g.noticeNext),8,0,width);
    lv_obj_set_style_text_font(text,dialogue_font(),0);lv_obj_set_style_text_line_space(text,4,0);
    g.noticeMore=g.noticeNext<std::strlen(g.noticeText);
    auto* controls=label(p,g.noticeMore?"Tap / A: Next   B: Close":"B: Close",8,height-26,width,Mint);lv_obj_set_style_text_font(controls,&lv_font_montserrat_18,0);
    if(!g.noticeMore){
      if(challenge)button(p,g.s->world.guardianDefeated[town]?"Rematch guardian":"Challenge guardian",8,height-98,width,56,Command::Challenge);
      else if(breeder){button(p,"Choose parents",8,height-98,width/2-4,56,Command::PairChoose,g.selected);button(p,"Egg nursery",12+width/2,height-98,width/2-4,56,Command::Open,static_cast<int>(Panel::Eggs));}
    }
    break;
  }
  case Panel::Event:
    draw_event(p);
    break;
  case Panel::Quest:
    draw_quest(p);
    break;
  case Panel::Arena:{
    if(currentTown(*g.s)!=0||!g.monsterDistrict){label(p,"Visit Lanternford's monster-side arena.",8,12,312);break;}
    char words[120];const bool lit=g.s->world.guardianDefeated[0];
    std::snprintf(words,sizeof(words),"%sGold %u | No items",lit?"":"Unlit | ",static_cast<unsigned>(g.s->inventory.gold));large_text(label(p,words,8,6,312,Mint));
    if(!g.arenaDetails){
      for(unsigned tier=0;tier<3;++tier){const auto& cup=kTownArenas[tier];const bool unlocked=lit&&arenaCupUnlocked(*g.s,tier);std::snprintf(words,sizeof(words),"%s%s\n%s%u gold",cup.name,(arenaClearedMask(*g.s)&(1u<<tier))?" - Won":"",unlocked?"Entry: ":"Locked | Entry: ",cup.entryFee);auto* choice=button(p,words,4,38+int(tier)*64,320,52,Command::ArenaSelect,tier);if(!unlocked)lv_obj_add_state(choice,LV_STATE_DISABLED);}

    }else{const auto& cup=kTownArenas[g.arenaCup];large_text(label(p,cup.name,8,38,312));std::snprintf(words,sizeof(words),"3 opponents | Level %u\nWin: %u XP per companion",cup.level,cup.xp);large_text(label(p,words,8,70,312));std::snprintf(words,sizeof(words),"%s%s",(arenaClearedMask(*g.s)&(1u<<g.arenaCup))?"Prize claimed:\n":"First prize:\n",cup.prize);large_text(label(p,words,8,124,312,Mint));std::snprintf(words,sizeof(words),"Enter - %u gold",cup.entryFee);auto* enter=button(p,words,4,180,320,48,Command::Arena);if(g.s->inventory.gold<cup.entryFee)lv_obj_add_state(enter,LV_STATE_DISABLED);}
    break;
  }
  case Panel::Targets:{
    unsigned choices[3],count=0;
    for(unsigned slot=0;slot<g.s->partyCount;++slot)if(battle_item_fit(g.pendingItem,slot)>=0)choices[count++]=slot;
    std::stable_sort(choices,choices+count,[](unsigned a,unsigned b){return battle_item_fit(g.pendingItem,a)>battle_item_fit(g.pendingItem,b);});
    for(unsigned row=0;row<count;++row){const unsigned slot=choices[row];const auto& m=g.s->monsters[g.s->party[slot]];char n[64];std::snprintf(n,sizeof(n),"%s  HP %u  MP %u",m.nickname,m.hp,m.mp);button(p,n,8,row*75,312,65,Command::BattleTarget,slot);}
    if(!count)label(p,"No companions need this item.",8,12,310);
    break;
  }
  case Panel::SkillDetail:draw_skill_detail(p);break;
  case Panel::Abilities:
    draw_abilities(p);
    break;
  case Panel::BattleRewards:draw_battle_rewards(p);break;
  case Panel::SpellDecision:{if(!selected()||g.pendingSpell>=kSpellCount)break;large_text(label(p,spellDefinition(g.pendingSpell).name,8,12,310));label(p,selected()->activeCount>=kEquippedSpellLimit?"Equip: choose a slot to replace.":"Equip this remembered spell?",8,68,310);button(p,"Equip",4,124,152,64,Command::SpellKeep);button(p,"Store",168,124,152,64,Command::SpellDump);label(p,"B: decide later",8,212,310,Mint);break;}
  case Panel::ReplaceSpell:
    if(const auto* m=selected()){label(p,spellDefinition(g.pendingSpell).name,8,0,310,Mint);for(unsigned i=0;i<equippedSpellCount(*m);++i){char detail[64];spell_metadata(m->activeSpells[i],detail,sizeof(detail));spell_card(p,spellDefinition(m->activeSpells[i]).name,detail,m->activeSpells[i],4,30+i*74,316,Command::ReplaceSpell,false,i);}}
    break;
  default:
    break;
  }
  if (g.panel==Panel::Monster || (g.teamPetView&&g.panel==Panel::Care)) {
    auto *outer = lv_obj_get_parent(p);
    lv_obj_remove_flag(outer, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(outer, pet_gesture, LV_EVENT_GESTURE, nullptr);
    lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(p, LV_DIR_NONE);
  }
  if(g.panel==Panel::Settings||g.panel==Panel::Map){
    lv_obj_remove_flag(p,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scroll_dir(p,LV_DIR_NONE);
    if(g.panel==Panel::Settings){
      auto* outer=lv_obj_get_parent(p);lv_obj_remove_flag(outer,LV_OBJ_FLAG_GESTURE_BUBBLE);
      lv_obj_add_event_cb(outer,settings_gesture,LV_EVENT_GESTURE,nullptr);
    }
  }
  if(g.panel==Panel::Journal){
    auto* outer=lv_obj_get_parent(p);
    lv_obj_remove_flag(outer,LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(outer,journal_gesture,LV_EVENT_GESTURE,nullptr);
  }
  if (g.panel == Panel::Quests) {
    auto *outer = lv_obj_get_parent(p);
    lv_obj_remove_flag(outer, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_add_event_cb(outer, quest_gesture, LV_EVENT_GESTURE, nullptr);
  }
  const bool paged=panel_content_paged();
  g.contentPages=1;g.pageLabel=nullptr;
  if(paged){paginate_content(p);
    if(g.panel!=Panel::Journal&&g.panel!=Panel::HearthGuide&&g.panel!=Panel::BagItems){lv_obj_add_flag(p,LV_OBJ_FLAG_CLICKABLE);bind(p,Command::TextNext);}
    if(g.panel!=Panel::Journal&&g.panel!=Panel::Quests){auto* outer=lv_obj_get_parent(p);lv_obj_remove_flag(outer,LV_OBJ_FLAG_GESTURE_BUBBLE);lv_obj_add_event_cb(outer,content_gesture,LV_EVENT_GESTURE,nullptr);}
  }
  if(arrow_surface()==ArrowSurface::Scroll){g.navigationViewport=p;lv_obj_add_flag(p,LV_OBJ_FLAG_SCROLLABLE);lv_obj_set_scroll_dir(p,LV_DIR_VER);}
  lv_obj_update_layout(p);
  lv_obj_scroll_to_y(p, g.bodyScroll, LV_ANIM_OFF);
  if (g.mapViewport) {
    lv_obj_update_layout(g.mapViewport);
    lv_obj_scroll_to(g.mapViewport, g.mapScrollX, g.mapScrollY, LV_ANIM_OFF);
  }
}
bool guardian_story_pending() {
  const auto &b = g.s->battle;
  return b.guardian && !guardianRematch(*g.s) && b.guardianIndex < 3 && b.phase == BattlePhase::Won &&
         (g.guardianStoryId != b.id || g.guardianStoryPage < 6);
}
void draw_guardian_story() {
  const auto &b = g.s->battle;
  if (g.guardianStoryId != b.id) {
    g.guardianStoryId = b.id;
    g.guardianStoryPage = 0;g.storyStart=g.storyNext=0;g.storyMore=false;
  }
  const unsigned t = b.guardianIndex, page = g.guardianStoryPage;
  static const char *guardianLines[3][3] = {
    {"Well! That was almost worthy of my festival days. Almost.",
     "They used to cheer when I won. Somewhere along the way, I stopped letting anyone else have a turn.",
     "Light the lantern. Tell Fern the festival is back. And tell her I'm entering."},
    {"Unexpected. Your companions coordinated without a single written instruction.",
     "I kept this workshop alive alone. I assumed that made everyone else unnecessary. An imprecise conclusion, apparently.",
     "Neri may have the other bench. I'll supervise. Occasionally. Bring the supplies and we'll reopen."},
    {"HA! Now THAT was a match! Did everyone see that last move?",
     "I started these contests to keep trouble off the dock. Then I started enjoying the applause. Perhaps a little too much.",
     "Help us mend the dock. Next time, we invite the whole town. You're on my team if we try the barrel race!"}
  };
  static const char *heroLines[3][2] = {
    {"Your companion raises its head. Mallow straightens up and returns the look.","You offer a hand. Mallow makes a great show of accepting it."},
    {"You glance from Ticktock to the empty workbench.","You pull a second stool up to the bench. Ticktock moves it half an inch, then nods."},
    {"Your companions crowd around Ruckus, still buzzing from the match.","You point to the damaged beams. Ruckus hoists one with an enormous grin."}
  };
  const char *guardianNames[]={"Mallow","Ticktock","Ruckus"};
  const char *restored[]={"Fern rings the festival bell. Mallow takes a bow before anyone starts clapping.","Neri opens the workshop shutters. Ticktock immediately adjusts them. Work begins.","Ruckus shoulders another beam. This time, the dock cheers for the builders."};
  box(g.root, 0, 0, W, H, Ink);
  // Keep the familiar header/footer geometry. Navigation is locked until the
  // story is complete; only the normal A position advances the dialogue.
  draw_bars();
  auto *top=lv_obj_get_child(g.root,1);
  auto *bottom=lv_obj_get_child(g.root,2);
  if(top) lv_obj_add_state(top,LV_STATE_DISABLED);
  if(bottom) {
    for(int i=0;i<4;++i) {
      auto *control=lv_obj_get_child(bottom,i);
      if(!control) continue;
      if(i==0) {
        lv_obj_remove_state(control,LV_STATE_DISABLED);
        lv_obj_set_style_opa(control,LV_OPA_COVER,0);
      } else lv_obj_add_state(control,LV_STATE_DISABLED);
    }
  }
  auto *scene=box(g.root,0,TOP,W,SCENE_H,page==5?0x475e45:0x26343e);
  tile(scene,"town",page==5?2:1,144,14,80);
  avatar_picture(scene,g.playerProfile.avatar,42,104,64);
  picture(scene,b.enemySpecies,3,208,65,112,false,0);
  if(g.s->partyCount) {
    companion_picture(scene,g.s->party[featuredPartySlot(*g.s)],112,128,48);
  }
  auto *dialogue=box(scene,8,146,W-16,164,Ink,5);lv_obj_add_flag(dialogue,LV_OBJ_FLAG_CLICKABLE);bind(dialogue,Command::TextNext);
  const bool boss=page==0||page==2||page==4;
  const char *speaker=page==5?town_names[t]:boss?guardianNames[t]:"";
  const char *line=page==5?restored[t]:boss?guardianLines[t][page/2]:heroLines[t][page/2];
  label(dialogue,speaker,10,7,330,0xffd67a);
  auto* story=label(dialogue,dialogue_page(line,g.storyStart,330,112,g.storyNext),10,34,330);
  lv_obj_set_style_text_font(story,dialogue_font(),0);lv_obj_set_style_text_line_space(story,4,0);
  g.storyMore=g.storyNext<std::strlen(line);
  char progress[48];
  if(page==5) std::snprintf(progress,sizeof(progress),"Victory reward: %u gold",30+25*t);
  else std::snprintf(progress,sizeof(progress),"%u / 6",page+1);
  label(scene,progress,10,SCENE_H-18,340,Mint);
}
#include "battle_effects.inc"
void draw_link_effects(lv_obj_t* p){draw_battle_effects(p);}
void draw_battle() {
  auto &b = g.s->battle;
  g.actor=activeBattleSlot(*g.s);
  auto* stage=box(g.root,0,0,W,305,Ink);
  scenery(stage,305);
  const auto& own=g.s->monsters[g.s->party[g.actor]];
  g.enemySprite=picture(stage,b.enemySpecies,battleEnemyStage(b),82,98,204,false,b.enemyHp?0:static_cast<int>(art::Mood::KnockedOut),!b.enemyHp);
  const auto combat_status=[&](int x,const char* name,unsigned level,unsigned hp,unsigned maxHp,unsigned mp,const char* state){
    auto* card=box(g.root,x,8,172,82,Ink,5);lv_obj_set_style_bg_opa(card,LV_OPA_80,0);
    char line[80];std::snprintf(line,sizeof(line),"Lv %u  HP %u/%u",level,hp,maxHp);label(card,line,6,5,164);
    box(card,6,27,158,5,0x3b5152,2);box(card,6,27,std::max(1u,158*hp/std::max(1u,maxHp)),5,hp?0xb6d28e:0xe29199,2);
    auto* n=label(card,name,6,36,164);lv_label_set_long_mode(n,LV_LABEL_LONG_DOT);
    std::snprintf(line,sizeof(line),"MP %u%s%s",mp,state[0]?"  ":"",state);label(card,line,6,58,164,Mint);
  };
  combat_status(8,own.nickname,own.level,own.hp,stats(own).hp,own.mp,!own.hp?"KO":playerDrowsy(b)?"Drowsy":poisonTurns(b.shieldRounds[g.actor])?"Poison":chillTurns(b.shieldRounds[g.actor])?"Chill":rallyTurns(b.shieldRounds[g.actor])?"Rally":b.shields[g.actor]?"Shield":own.sleeping?"Asleep":"Ready");
  combat_status(188,kSpecies[b.enemySpecies].name,b.enemyLevel,b.enemyHp,b.enemyMaxHp,b.enemyMp,(b.enemyDrowsy&1)?"Drowsy":poisonTurns(b.enemyDrowsy)?"Poison":chillTurns(b.enemyDrowsy)?"Chill":rallyTurns(b.enemyDrowsy)?"Rally":enemyShieldStrength(b)?"Shield":b.enemyControlImmune?"Resist":"Ready");
  draw_battle_effects(stage);
  if(g.panel!=Panel::None)return; // Submenus own the input surface; never leave Run underneath B.
  auto *commandBox = box(g.root, 8, 305, 352, 135, Ink, 4);
  lv_obj_set_style_border_width(commandBox, 2, 0);
  lv_obj_set_style_border_color(commandBox, lv_color_hex(Cream), 0);
  if(needsReplacement(*g.s)){
    bool awake=false;for(unsigned slot=0;slot<g.s->partyCount;++slot){const auto& m=g.s->monsters[g.s->party[slot]];awake|=m.hp&&!m.sleeping;}
    if(!awake){label(commandBox,"Your companions are sleeping.",12,10,320);button(commandBox,"Wake",92,54,166,54,Command::WakeParty);return;}
    lv_obj_set_pos(commandBox,8,96);lv_obj_set_size(commandBox,352,344);
    label(commandBox,"Choose your next companion",10,10,330);
    for(unsigned slot=0;slot<g.s->partyCount;++slot){const auto& m=g.s->monsters[g.s->party[slot]];
      auto* row=button(commandBox,"",8,43+slot*94,334,88,Command::BattleChoose,slot);
      picture(row,m.species,m.stage,3,6,74,false,static_cast<int>(companion_mood(g.s->party[slot])),true,m.sex);
      char info[96];std::snprintf(info,sizeof(info),"%s\nLv %u  HP %u\n%s",m.nickname,m.level,m.hp,!m.hp?"KO":m.sleeping?"Asleep":"Ready");label(row,info,88,12,236);
      if(!m.hp||m.sleeping||m.hibernating){lv_obj_remove_flag(row,LV_OBJ_FLAG_CLICKABLE);lv_obj_set_style_opa(row,105,0);}
    }
    return;
  }
  bool allAsleep = true;
  for (unsigned i = 0; i < g.s->partyCount; ++i)
    allAsleep &= g.s->monsters[g.s->party[i]].sleeping;
  if (allAsleep && (b.phase == BattlePhase::Waiting || b.phase == BattlePhase::Manual)) {
    label(commandBox, "Your companions are sleeping.", 12, 10, 320);
    button(commandBox, "Wake", 92, 54, 166, 54, Command::WakeParty);
  } else if (finished_wild()) {
    label(commandBox,
          b.phase == BattlePhase::Won    ? "Victory!"
          : b.phase == BattlePhase::EnemyFled ? "Silverdrop darted away!"
          : b.phase == BattlePhase::Fled ? "You escaped."
                                         : "Your party needs rest.",
          12, 10, 320);
    label(commandBox, "Returning to the trail...", 12, 60, 320);
  } else if (b.phase == BattlePhase::Won) {
    label(commandBox, "Victory", 12, 10, 320);
    if (b.recruitEligible) {
      button(commandBox, "Invite", 12, 54, 150, 54, Command::Recruit);
      button(commandBox, "Leave", 185, 54, 150, 54, Command::Decline);
    } else
      button(commandBox, LV_SYMBOL_OK, 92, 54, 166, 54, Command::Decline);
  } else if (b.phase == BattlePhase::Lost || b.phase == BattlePhase::Fled) {
    label(commandBox, b.phase == BattlePhase::Lost ? "Your party needs rest." : "You escaped.", 12,
          10, 320);
    button(commandBox, LV_SYMBOL_OK, 92, 54, 166, 54, Command::Decline);
  } else if (b.phase == BattlePhase::Waiting) {
    char n[80];
    unsigned remain = b.autoAtSecond > g.s->elapsedSecond
                          ? static_cast<unsigned>(b.autoAtSecond - g.s->elapsedSecond)
                          : 0;
    std::snprintf(n, sizeof(n), b.autoControlled?"Auto battle   %us":"Encounter   %us", remain);
    g.waitingBattleId=b.id;g.battleTimerLabel=label(commandBox,n,12,8,325);
    auto* takeCommand=button(commandBox,"Commands",12,42,320,80,Command::BattleChoose,activeBattleSlot(*g.s));lv_obj_set_ext_click_area(takeCommand,10);
  } else {
    button(commandBox, "Attack", 8, 8, 164, 52, Command::BattleAttack);
    button(commandBox, "Spells", 180, 8, 164, 52, Command::Open, static_cast<int>(Panel::Spells));
    if(b.arena)label(commandBox,"No items",8,86,108,Mint);
    else {auto* items=button(commandBox, "Items", 8, 72, 108, 52, Command::Open, static_cast<int>(Panel::Items));
      if(battleItemUsed(*g.s))lv_obj_add_state(items,LV_STATE_DISABLED);}
    button(commandBox,"Auto",122,72,108,52,Command::BattleAuto);
    button(commandBox, "Run", 236, 72, 108, 52, Command::BattleRun);
  }
}
void draw_welcome(unsigned index) {
  const auto &m = g.s->monsters[index];
  const auto &lineage=g.s->lineage[index];int pa=-1,pb=-1;
  for(unsigned i=0;i<g.s->monsterCount;++i){if(g.s->monsters[i].id==lineage.parentA)pa=i;if(g.s->monsters[i].id==lineage.parentB)pb=i;}
  FamilyNode archivedA{},archivedB{};const bool archivedParents=isEgg(m)&&pa<0&&pb<0&&g.hooks.family_node&&g.hooks.family_node(lineage.parentA,archivedA)==ArchiveStatus::Ok&&g.hooks.family_node(lineage.parentB,archivedB)==ArchiveStatus::Ok;
  if((pa>=0&&pb>=0&&g.s->monsters[pa].bred&&g.s->monsters[pb].bred)||archivedParents){
    if(g.goodbyeId!=m.id){g.goodbyeId=m.id;g.goodbyeStart=lv_tick_get();g.goodbyeReady=false;g.goodbyeError[0]=0;}
    const unsigned elapsed=lv_tick_get()-g.goodbyeStart,progress=std::min(6000u,elapsed);
    box(g.root,0,0,W,H,Ink);label(g.root,"A new beginning",100,30,250);
    auto* a=pa>=0?companion_picture(g.root,pa,30-static_cast<int>(progress/70),110,110):picture(g.root,archivedA.species,archivedA.stage,30-static_cast<int>(progress/70),110,110,false,-1,false,archivedA.sex);
    auto* b=pb>=0?companion_picture(g.root,pb,228+progress/70,110,110):picture(g.root,archivedB.species,archivedB.stage,228+progress/70,110,110,false,-1,false,archivedB.sex);
    lv_obj_set_style_opa(a,255-progress*200/6000,0);lv_obj_set_style_opa(b,255-progress*200/6000,0);
    if(isEgg(m))egg_picture(g.root,136,245,96,perfectIVs(m));else picture(g.root,m.species,m.stage,136,245,96,false,0,false,m.sex);
    label(g.root,"Goodbye, little one.\nOur story lives on in you.",55,65,290);
    label(g.root,"Your parents begin a new adventure.\nTheir story stays in your family tree.",30,342,310);
    // Animate existing objects; never decode/rebuild three sprites every frame.
    if(progress<6000){
      for(unsigned i=0;i<2;++i){auto* object=i?b:a;lv_anim_t move;lv_anim_init(&move);lv_anim_set_var(&move,object);lv_anim_set_values(&move,lv_obj_get_x(object),i?313:-55);lv_anim_set_duration(&move,6000-progress);lv_anim_set_exec_cb(&move,[](void*p,int32_t x){lv_obj_set_x(static_cast<lv_obj_t*>(p),x);});lv_anim_start(&move);
        lv_anim_t fade;lv_anim_init(&fade);lv_anim_set_var(&fade,object);lv_anim_set_values(&fade,255-progress*200/6000,55);lv_anim_set_duration(&fade,6000-progress);lv_anim_set_exec_cb(&fade,[](void*p,int32_t opacity){lv_obj_set_style_opa(static_cast<lv_obj_t*>(p),opacity,0);});lv_anim_start(&fade);}
    }
    if(elapsed>=6500)g.goodbyeReady=true;
    if(g.goodbyeError[0]){auto* error=label(g.root,g.goodbyeError,60,152,248,0xf4a59a);lv_obj_set_style_text_font(error,&lv_font_montserrat_14,0);}
    if(g.goodbyeReady){if(!isEgg(m))button(g.root,"Name",8,395,168,42,Command::RenameStart,index);button(g.root,g.goodbyeError[0]?"Try again":"Continue",isEgg(m)?24:192,386,isEgg(m)?320:152,50,Command::AckRecruit);}
    return;
  }
  g.selected = index;
  box(g.root, 0, 0, W, H, Ink);
  label(g.root, "A new friend", 104, 35, 220);
  companion_picture(g.root,static_cast<unsigned>(&m-g.s->monsters),100,103,168);
  label(g.root, m.nickname, 80, 283, 250);
  label(g.root, "Joined your stable", 95, 313, 240);
  button(g.root,"Name",8,359,168,56,Command::RenameStart,index);
  button(g.root, "Continue", 192, 359, 168, 56, Command::AckRecruit);
}
void draw_intro() {
  box(g.root,0,0,W,H,Ink);
  auto* room=lv_image_create(g.root);safe_image_source(room,&homeRoomImage);lv_obj_set_pos(room,0,48);lv_obj_remove_flag(room,LV_OBJ_FLAG_CLICKABLE);
  tile(g.root,"town",10,48,90,80);picture(g.root,0,1,220,91,88);
  label(g.root,"Welcome to Hearth",60,20,280);
  auto* dialogue=box(g.root,12,190,344,174,Ink,5);lv_obj_add_flag(dialogue,LV_OBJ_FLAG_CLICKABLE);bind(dialogue,Command::TextNext);lv_obj_set_style_bg_opa(dialogue,LV_OPA_90,0);
  const char* lines[]={"Hey! I've heard of something to the north. First, let's get you ready!","Top buttons: your monster team, bag, quests and Settings. Tap a button to open it, and swipe left or right to change pages.","Bottom buttons: clock, tent, map and team showcase. A and B are the side keys for interact and Back. Choose North on the map, leave town and walk!"};
  auto* text=label(dialogue,lines[std::min(2u,g.introPage)],10,12,324);lv_obj_set_style_text_font(text,&lv_font_montserrat_18,0);
  if(g.introPage)button(g.root,"Back",12,380,84,56,Command::IntroBack);
  char page[16];std::snprintf(page,sizeof(page),"%u / 3",g.introPage+1);label(g.root,page,156,397,70);
  button(g.root,"Continue",244,380,112,56,Command::Intro);
}
unsigned title_route(){return g.s->settings.setupComplete&&g.s->chapter.region>=1&&g.s->chapter.region<=2&&(g.s->chapter.initializedWorlds&(1u<<g.s->chapter.region))?g.s->chapter.region:0;}
void draw_title(){
 const auto route=title_route();const auto* cover=art::title_cover(route);auto* image=lv_image_create(g.root);safe_image_source(image,cover);lv_obj_set_pos(image,0,0);lv_obj_remove_flag(image,LV_OBJ_FLAG_CLICKABLE);
 if(!cover){auto* title=label(g.root,"EARTHWILD",40,120,288,Cream);lv_obj_set_style_text_font(title,dialogue_font(),0);lv_obj_set_style_text_align(title,LV_TEXT_ALIGN_CENTER,0);auto* chapter=label(g.root,route?"CHAPTER 2":"CHAPTER 1",60,166,248,Mint);lv_obj_set_style_text_align(chapter,LV_TEXT_ALIGN_CENTER,0);}
 auto* prompt=box(g.root,68,H-48,232,30,Ink,8);lv_obj_set_style_bg_opa(prompt,LV_OPA_80,0);label(prompt,g.s->settings.setupComplete?"Tap to continue":"Tap to begin",20,5,210,Cream);
 auto* hit=box(g.root,0,0,W,H,Ink);lv_obj_set_style_bg_opa(hit,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(hit,0,0);lv_obj_add_flag(hit,LV_OBJ_FLAG_CLICKABLE);bind(hit,Command::TitleContinue);
}
void begin_opening_room(){
 g.openingRendered=4;g.homeTown=g.homeRoom=true;g.player={3,4};g.followers[0]={2,4};g.followers[1]={2,5};g.followers[2]={1,5};g.pathCount=g.pathCursor=0;g.town=-2;g.dirty=true;
}
void leave_opening_room(){
 if(!g.hooks.opening_next)return;
 const auto r=g.hooks.opening_next(4,nullptr);
 if(!r){hw_ui_notice("Saved game",r.message);return;}
 g.homeRoom=false;g.homeTown=true;g.player={3,4};g.followers[0]={3,5};g.pathCount=g.pathCursor=0;g.town=-2;g.dirty=true;
}

void opening_motion(lv_obj_t* object,int from,int to,bool horizontal,unsigned duration,bool repeat=false){
 lv_anim_t a;lv_anim_init(&a);lv_anim_set_var(&a,object);lv_anim_set_values(&a,from,to);lv_anim_set_duration(&a,duration);
 lv_anim_set_exec_cb(&a,horizontal?+[](void*p,int32_t v){lv_obj_set_x(static_cast<lv_obj_t*>(p),v);}: +[](void*p,int32_t v){lv_obj_set_y(static_cast<lv_obj_t*>(p),v);});
 lv_anim_set_path_cb(&a,lv_anim_path_ease_in_out);if(repeat){lv_anim_set_playback_duration(&a,duration);lv_anim_set_repeat_count(&a,LV_ANIM_REPEAT_INFINITE);}lv_anim_start(&a);
}
void draw_opening(){
 const unsigned phase=opening_phase();const bool first=g.openingRendered!=phase;
 if(first){g.openingRendered=phase;g.openingAt=lv_tick_get();g.openingStart=g.openingNext=0;g.openingMore=false;g.openingChoices=false;g.openingError[0]=0;if(phase>=5){g.homeRoom=false;g.homeTown=true;g.player={3,4};g.followers[0]={3,5};g.pathCount=g.pathCursor=0;g.town=-2;}}
 if(phase==3){
  if(first){g.panel=Panel::Rename;g.renameId=g.s->monsters[g.s->party[0]].id;g.renameDraft[0]=0;g.renameError[0]=0;}
  draw_rename();return;
 }
 g.panel=Panel::None;box(g.root,0,0,W,H,Ink);draw_bars();
 auto* scene=box(g.root,0,TOP,W,SCENE_H,Ink);g.scene=scene;
 if(phase<=2){
  landscape_picture(scene,&homeRoomImage,0,0,W,0);
  auto* human=avatar_picture(scene,g.playerProfile.avatar,phase==1?86:68,phase==1?60:86,64);
  if(phase==1)opening_motion(human,60,84,false,1500);
  const auto& m=g.s->monsters[g.s->party[0]];
  auto* pet=picture(scene,m.species,m.stage,196,88,80,false,static_cast<int>(UiPetExpression::Happy),true);opening_motion(pet,88,82,false,900,true);
 }else{
  // Use the actual town path/stable and its grounded actor positions, rather
  // than floating actors over the exterior adventure illustration.
  auto* townScene=box(scene,0,-100,W,SCENE_H+100,Ink);
  g.scene=townScene;draw_town();g.scene=scene;
  if(phase==6)label(scene,"Years ago...",16,8,320,0xffd67a);
 }
 const auto& starter=g.s->monsters[g.s->party[0]];
 const bool male=starter.sex==static_cast<unsigned char>(Sex::Male);
 const char* subject=male?"He":"She";const char* object=male?"him":"her";
 char greeting[160],middle[640]{},reply[128];
 std::snprintf(greeting,sizeof(greeting),"You wake at home. A little %s slime is waiting nearby.",male?"male":"female");

 const unsigned firstAnswer=g.hooks.opening_answer?g.hooks.opening_answer(5):0;
 const unsigned routeAnswer=g.hooks.opening_answer?g.hooks.opening_answer(6):0;
 if(firstAnswer)std::snprintf(reply,sizeof(reply),"%s seems to have made up %s mind!",subject,male?"his":"her");
 else std::snprintf(reply,sizeof(reply),"Found %s in your room? Already making %sself at home!",object,object);
 std::snprintf(middle,sizeof(middle),"%s Remember when we were kids, listening to stories about Gondwanaland? Humans and monsters living together... You always said you'd find it someday.",reply);
 const char* north=routeAnswer?"I'd start with the town to the north. I've heard something about that way. Someone there might know more. I'll tend the stable while you're away. Come home and tell me what you find.":"I've heard something about the town to the north. Someone there might know more. I'll tend the stable while you're away. Come home and tell me what you find.";
 const char* lines[]={"",greeting,"Your slime bounces over to greet you. What shall we call this new friend?","","","Morning! You must be exhausted after getting that place ready. The stable's finished - just like we planned. Who's this little friend?",middle,north,north};
 if(g.openingChoices&&(phase==5||phase==6)){
  auto* choice=box(scene,8,SCENE_H-222,W-16,214,Ink,5);
  label(choice,phase==5?"Pip: Who's this little friend?":"Setting off at last?",10,8,320,0xffd67a);
  char first[128],second[128];
  const auto& pet=g.s->monsters[g.s->party[0]];
  if(phase==5){std::snprintf(first,sizeof(first),"This is %s. I found %s in my room.",pet.nickname,object);std::snprintf(second,sizeof(second),"%s. %s seems to have adopted me.",pet.nickname,subject);}
  else{std::snprintf(first,sizeof(first),"I'm ready to look.");std::snprintf(second,sizeof(second),"Where should I start?");}
  for(unsigned option=0;option<2;++option){auto* reply=button(choice,"",8,42+option*80,320,72,Command::OpeningChoice,option);auto* words=label(reply,option?second:first,10,8,296);lv_obj_set_style_text_font(words,&lv_font_montserrat_18,0);}
  return;
 }
 auto* dialogue=box(scene,8,SCENE_H-145,W-16,137,Ink,5);lv_obj_add_flag(dialogue,LV_OBJ_FLAG_CLICKABLE);bind(dialogue,Command::TextNext);lv_obj_set_style_bg_opa(dialogue,LV_OPA_90,0);
 label(dialogue,phase<=4?"A new day":"Pip",10,5,320,0xffd67a);
 const char* line=*g.openingError?g.openingError:lines[phase];
 auto* words=label(dialogue,dialogue_page(line,g.openingStart,324,94,g.openingNext),10,31,324);lv_obj_set_style_text_font(words,dialogue_font(),0);g.openingMore=g.openingNext<std::strlen(line);
 label(scene,"Tap / A: Continue",12,SCENE_H-18,320,Mint);
}

void draw_growth() {
  auto* backdrop=box(g.root, 0, 0, W, H, 0x152b32);bind(backdrop,Command::TextNext);draw_bars();
  label(g.root, "", 0, 0, 1);
  auto elapsed = lv_tick_get() - g.growthStart;
  int stage = elapsed < 2600 ? std::max(1, static_cast<int>(g.growthStage) - 1) : g.growthStage;
  auto *im = picture(g.root, g.growthSpecies, stage, 104, 118, 160);
  int pulse = elapsed < 2600 ? static_cast<int>(std::sin(elapsed * 0.014) * 12) : 0;
  lv_image_set_scale(im, (160 + pulse) * 256 / 96);
  for (int i = 0; i < 12; ++i) {
    double angle = i * 0.523598 + elapsed * 0.001;
    int x = 184 + static_cast<int>(std::cos(angle) * 118),
        y = 205 + static_cast<int>(std::sin(angle) * 118);
    box(g.root, x, y, 5, 5, i % 2 ? Cream : Mint);
  }
  if (elapsed > 3000)
    label(g.root, stage_name(g.growthStage), 146, 332, 160);
  label(g.root,"Tap / A: Continue",88,355,220,Mint);
}

void layout_watch_canvas(){
  const int pw=lv_display_get_horizontal_resolution(nullptr),ph=lv_display_get_vertical_resolution(nullptr);
  if(pw!=410||ph!=502)return;
  const bool edge=g.s->settings.setupComplete&&!g.setupActive&&g.panel!=Panel::Birthday&&g.panel!=Panel::Wifi&&g.panel!=Panel::Rename&&!(opening_active()&&opening_phase()==3)&&
    !g.growthUntil&&pending_recruit()<0&&(!any_battle()||guardian_story_pending());
  const bool cover=!g.titleDismissed;
  if(g.canvasConfigured&&edge==g.edgeLayout&&cover==g.coverLayout)return;
  g.edgeLayout=edge;g.coverLayout=cover;g.canvasConfigured=true;const int inset=edge?0:24;
  // Only the cover bleeds to the physical screen edge. Round up and crop its
  // tiny aspect-ratio excess instead of letterboxing it inside setup margins.
  const int scale=cover?std::max((pw*256+W-1)/W,(ph*256+H-1)/H):
    std::min((pw-2*inset)*256/W,(ph-2*inset)*256/H);
  lv_obj_set_style_transform_scale(g.root,scale,0);lv_obj_set_pos(g.root,(pw-W*scale/256)/2,(ph-H*scale/256)/2);
  lv_obj_set_style_radius(g.root,edge&&!cover?52:0,0);lv_obj_set_style_clip_corner(g.root,edge&&!cover,0);
}
void draw_battery_hud(){
  g.batteryLabel=nullptr;
  if(!g.hooks.battery_status)return;
  if(g.battery.available&&g.battery.charging){
    auto* body=box(g.root,163,TOP+7,30,16,Cream,0);lv_obj_set_style_bg_opa(body,LV_OPA_TRANSP,0);
    lv_obj_set_style_border_color(body,lv_color_hex(Cream),0);lv_obj_set_style_border_width(body,2,0);
    box(g.root,193,TOP+11,3,8,Cream);
    // Pixel lightning bolt inside the battery; distinct from the settings gear.
    box(g.root,177,TOP+9,5,5,Cream);box(g.root,174,TOP+13,7,4,Cream);box(g.root,176,TOP+16,4,5,Cream);
  }else{
    char text[12];if(g.battery.available&&g.battery.percent>=0&&g.battery.percent<=100)std::snprintf(text,sizeof(text),"%d%%",g.battery.percent);
    else std::snprintf(text,sizeof(text),"--%%");
    const auto first=lv_obj_get_child_count(g.root);
    g.batteryLabel=hud_label(g.root,text,148,TOP+3,72,LV_TEXT_ALIGN_CENTER);
    for(unsigned i=0;i<5;++i)g.batteryLayers[i]=lv_obj_get_child(g.root,first+i);
  }
}
void render() {
  RenderTiming timing;++g.performance.renders;++g.renderGeneration;
  if (!g.s || !g.root)
    return;
  g.battleTimerLabel=nullptr;g.waitingBattleId=0;
  g.watchTimeLabel=g.watchDateLabel=g.footerTimeLabel=g.footerDateLabel=nullptr;
  g.batteryLabel=nullptr;for(auto& layer:g.batteryLayers)layer=nullptr;g.quantityLabel=g.totalLabel=nullptr;
  g.boostRow=nullptr;for(auto*& icon:g.boostIcons)icon=nullptr;for(auto*& text:g.boostLabels)text=nullptr;
  for(auto*& text:g.stepHud)text=nullptr;
  for(auto*& text:g.mapDailyHud)text=nullptr;
  for(auto*& text:g.mapLifetimeHud)text=nullptr;
  g.riderImage=g.mountedImage=g.riderHit=g.locationSign=nullptr;g.mountedFrame=nullptr;g.riderIndex=kNoIndex;g.renderedRide=preferred_ride();
  g.dirty = false;
  for(auto* input=lv_indev_get_next(nullptr);input;input=lv_indev_get_next(input))if(lv_indev_get_type(input)==LV_INDEV_TYPE_POINTER)lv_indev_set_scroll_limit(input,g.panel==Panel::Map?8:20);
  layout_watch_canvas();g.voiceOverlayLabel=nullptr;g.innTimerLabel=nullptr;g.eventTimerLabel=nullptr;
  if(!g.s->world.inTown)g.innRoom=false;
  if(!g.s->world.inTown)g.monsterDistrict=false;
  if (!atHome(*g.s)){g.hearthArea=0;g.homeTown=false;g.homeRoom=false;if(!chapterAtBase(*g.s))g.stableVisit=false;}
  g.bindingCount = 0;
  g.observed = *g.s;
  g.observedValid = true;
  g.petImage = nullptr;
  g.petCount = 0;
  for(auto*& target:g.petTargets)target=nullptr;
  g.petContactTarget=nullptr;
  if (g.body && g.panel == g.renderedPanel)
    g.bodyScroll = lv_obj_get_scroll_y(g.body);
  if (g.mapViewport) {
    g.mapScrollX = lv_obj_get_scroll_x(g.mapViewport);
    g.mapScrollY = lv_obj_get_scroll_y(g.mapViewport);
  }
  capture_wifi_input();
  if (g.playerNameInput){
    std::snprintf(g.setupDraft.playerName, sizeof(g.setupDraft.playerName), "%s",
                  lv_textarea_get_text(g.playerNameInput));
    g.playerNameCursor=lv_textarea_get_cursor_pos(g.playerNameInput);
    if(g.playerNameKeyboard)g.playerNameMode=lv_keyboard_get_mode(g.playerNameKeyboard);
  }
  if(g.petNameInput){std::snprintf(g.renameDraft,sizeof(g.renameDraft),"%s",lv_textarea_get_text(g.petNameInput));g.petNameCursor=lv_textarea_get_cursor_pos(g.petNameInput);}
  for(auto& bar:g.careBars)bar=nullptr;
  for(auto& text:g.careLabels)text=nullptr;
  for(auto& row:g.bondClips)for(auto& clip:row)clip=nullptr;
  g.playtimeImages.fill(nullptr);
  for(auto& gate:g.hearthGates){gate=nullptr;}
  for(auto& house:g.hearthCottages){house=nullptr;}
  g.townWreck=g.townWreckImage=g.townHall=nullptr;
  g.petNameInput=nullptr;g.townGuardian=nullptr;g.districtDoor=g.districtVisitor=nullptr;for(auto& resident:g.hearthResidents)resident=nullptr;g.townAvatar=nullptr;for(auto& p:g.townFollowers)p=nullptr;for(auto& p:g.townObjects)p=nullptr;
  g.enemySprite=nullptr;g.battleFxLayer=nullptr;g.battleHurtFrame=nullptr;g.berryObject=nullptr;
  lv_obj_clean(g.root);
  g.scene=nullptr;
  if(g.titleDismissed)art::release_title();
  #ifdef HW_SD_GRAPHICS
  trim_sd_scenes(2);
  #endif
  art::trim_town_cache(8);art::trim_silver_cache(3);art::trim_mood_cache(24);art::trim_nythera_cache(6);
  art::trimChapterTwoCache(4);
  art::trim_mounted_cache(1); // The previous object's tree is gone; no live descriptor is evicted.
  g.playerNameInput = g.playerNameKeyboard = nullptr;
  g.birthdayViewport = g.birthdayCanvas = g.birthdayShareButton = nullptr;
  g.body = g.mapViewport = nullptr;
  g.navigationDock=g.navigationViewport=nullptr;g.navigationButtons.fill(nullptr);
  g.headerBar=g.footerBar=nullptr;
  g.wifiSsid = g.wifiPassword = g.wifiStatus = g.wifiNextLabel = g.wifiErrorLabel = g.wifiKeyboard = nullptr;g.artworkStatusLabel=nullptr;
  if(!g.titleDismissed){draw_title();return;}
  if (g.setupActive) {
    draw_setup();draw_navigation();draw_side_tabs();
    g.observed = *g.s;
    g.observedValid = true;
    return;
  }
  if(opening_cinematic()){draw_opening();return;}
  if(opening_active()&&opening_phase()==4&&g.openingRendered!=4)begin_opening_room();
  if (g.panel == Panel::Birthday) {
    draw_birthday();draw_navigation();draw_side_tabs();
    g.observed = *g.s;
    g.observedValid = true;
    return;
  }
  if (g.panel == Panel::Wifi) {
    draw_wifi_screen();draw_navigation();draw_side_tabs();
    g.observed = *g.s;
    g.observedValid = true;
    return;
  }
  if(g.panel==Panel::Rename){draw_rename();draw_side_tabs();g.observed=*g.s;g.observedValid=true;return;}
  if (const int recruit = pending_recruit(); recruit >= 0 && g.s->settings.setupComplete) {
    g.growthUntil = g.growthStart = 0;
    draw_welcome(recruit);
    return;
  }
  if (g.growthUntil&&g.panel!=Panel::LevelUp) {
    draw_growth();
    return;
  }
  if (!g.s->settings.setupComplete && !g.introShown) {
    draw_intro();
    if (g.panel == Panel::Dialogue)
      draw_panel();
    return;
  }
  if((g.panel==Panel::WatchFace||g.panel==Panel::Showcase||g.panel==Panel::BoostInfo)&&(any_battle()||g.s->event.type!=EncounterType::None||g.levels.count)){g.panel=Panel::None;g.historyCount=0;g.body=nullptr;}
  if (g.s->event.type != EncounterType::None &&
      (g.s->event.id != g.lastEventId || (g.panel == Panel::None && g.s->event.id != g.dismissedEventId))) {
    g.lastEventId = g.s->event.id;
    g.panel = Panel::Event;
  }
  if (guardian_story_pending()&&g.panel!=Panel::LevelUp) {
    g.growthUntil = g.growthStart = 0;
    draw_guardian_story();
    return;
  }
  if(!any_battle()&&(g.panel==Panel::WatchFace||g.panel==Panel::Showcase)){
    if(g.panel==Panel::WatchFace)draw_watch_face();else draw_showcase();
    draw_navigation();draw_side_tabs();lv_obj_invalidate(g.root);g.renderedPanel=g.panel;return;
  }
  if (any_battle())
    draw_battle();
  else {
    draw_bars();
    g.scene = g.panel==Panel::Map?nullptr:box(g.root,0,TOP,W,SCENE_H,Dark);
    if(g.panel==Panel::Map){}
    else if(party_sleeping())draw_sleep_scene();
    else if(g.innRoom)draw_inn_room();
    else if(g.homeRoom)
      draw_home_room();
    else if(g.s->chapter.region)draw_chapter_scene();
    else if (g.s->world.inTown || g.homeTown)
      draw_town();
    else if (g.s->world.camp)
      draw_camp();
    else
      draw_world();
  }
  if(!any_battle()&&g.scene)chapter_search_button();
  draw_panel();
  draw_navigation();
  if(!any_battle()){if(g.headerBar)lv_obj_move_foreground(g.headerBar);if(g.footerBar)lv_obj_move_foreground(g.footerBar);}
  // Keep the exploration HUD above the scene without moving its touch targets.
  if (!any_battle() && g.panel == Panel::None) {
    char timeText[24], goldText[32];
    const unsigned minute = g.s->wallMinute % 1440;
    const unsigned hour = minute / 60;
    std::snprintf(timeText, sizeof(timeText), "%u:%02u %s",
                  hour % 12 ? hour % 12 : 12, minute % 60, hour < 12 ? "AM" : "PM");
    std::snprintf(goldText, sizeof(goldText), "Gold %lu",
                  static_cast<unsigned long>(g.s->inventory.gold));
    hud_label(g.root,timeText,8,TOP+3,136);
    hud_label(g.root,goldText,222,TOP+3,W-230,LV_TEXT_ALIGN_RIGHT);
    draw_battery_hud();
    draw_boost_hud(g.root,TOP+26);
  }
  draw_side_tabs();
  g.renderedPanel = g.panel;

  if (g.greetingUntil > lv_tick_get() && g.panel == Panel::None && !any_battle()) {
    auto *guest = box(g.root, 255, TOP + 15, 98, 108, 0x35514c, 7);
    picture(guest, g.guestSpecies, g.guestStage, 1, 0, 96);
    auto *heart = lv_image_create(guest);
    safe_image_source(heart, &icons[static_cast<int>(Icon::Heart)].d);
    lv_obj_set_pos(heart, 75, 86);
  }
  if(g.talkUntil>lv_tick_get()&&g.panel==Panel::None&&selected()){
    auto* tray=box(g.root,8,TOP+28,W-16,46,Ink,4);lv_obj_set_style_bg_opa(tray,LV_OPA_70,0);g.careHudId=selected()->id;care_progress(tray,"Talk",displayed_care(*selected())[3],8,0,W-32,3);
  }
  if(g.voiceOverlay[0]&&lv_tick_get()<g.voiceOverlayUntil){
    for(unsigned layer=0;layer<2;++layer){
      auto* text=label(g.root,g.voiceOverlay,16+(layer?0:1),(g.talkUntil>lv_tick_get()?TOP+80:TOP+28)+(layer?0:1),W-32,layer?Cream:Ink);
      lv_obj_set_style_text_font(text,dialogue_font(),0);lv_obj_set_style_text_align(text,LV_TEXT_ALIGN_CENTER,0);
      lv_obj_set_style_bg_opa(text,LV_OPA_TRANSP,0);lv_obj_remove_flag(text,LV_OBJ_FLAG_CLICKABLE);
      if(layer)g.voiceOverlayLabel=text;
    }
  }
  g.observed = *g.s;
  g.observedValid = true;
}
void resident_notice(int town,unsigned resident,bool monsters){
  if(town<0||town>2)return;
  const bool peace=hw::townAtPeace(*g.s,town);
  const unsigned source=2+town*2+resident%2;
  const char* name=monsters?hw::monsterResidentName(town,resident):hw::discoveryHint(source*4).speaker;
  const char* story=monsters?hw::monsterDistrictStory(town,resident,peace):hw::townConversation(*g.s,source);
  const char* companion=g.s->partyCount?g.s->monsters[g.s->party[featuredPartySlot(*g.s)]].nickname:"";
  char words[900];
  std::snprintf(words,sizeof(words),"%s%s%s%s\n\n%s",!monsters&&*companion?companion:"",!monsters&&*companion?"? ":"",g.s->partyCount?hw::residentReaction(town,monsters,peace,resident):"A traveler? You came alone.","",story);
  if(!monsters){const auto used=std::strlen(words);std::snprintf(words+used,sizeof(words)-used,"\n\n%s",hw::townTravelLesson(source));}
  hw_ui_notice(name,words);
}
void change_district(){
  if(g.homeTown||g.homeRoom||g.innRoom||!g.s->world.inTown||currentTown(*g.s)<0||party_sleeping())return;
  g.monsterDistrict=!g.monsterDistrict;g.districtTransition=true;g.arrival=Context::Arrival::None;g.pathCount=g.pathCursor=0;g.townFocus=-1;g.town=-1;
  g.player=city_position(city_route().gateApproach);
  for(auto& follower:g.followers){follower=g.player;}close();g.dirty=true;
}
bool npc_hint(unsigned source){
  if(!g.hooks.claim_hint)return false;
  const int id=g.hooks.claim_hint(source,0);
  if(id<0){cue(UiCue::Error);return true;}
  const auto h=hw::discoveryHint(id);
  char conversation[768];std::snprintf(conversation,sizeof(conversation),"%s\n\n%s\n\n%s",source>=2?hw::residentReaction((source-2)/2,false,hw::townAtPeace(*g.s,(source-2)/2),source%2):"",hw::townConversation(*g.s,source),h.text);
  if(const auto* lesson=hw::townTravelLesson(source);*lesson){const auto used=std::strlen(conversation);std::snprintf(conversation+used,sizeof(conversation)-used,"\n\n%s",lesson);}
  if(const auto* branch=hw::heroTravelHint(g.playerProfile.avatar,source);*branch){const auto used=std::strlen(conversation);std::snprintf(conversation+used,sizeof(conversation)-used,"\n\n%s",branch);}
  if(hw::isBreedingHint(id)){const auto used=std::strlen(conversation);std::snprintf(conversation+used,sizeof(conversation)-used,"\n\nSaved to Journal: Breeding Notes.");}
  hw_ui_notice(h.speaker,conversation);return true;
}
void talk() {
  if (g.homeTown) {
    if(g.hearthArea){cue(UiCue::Error);return;}
    if(near(2,4))open(Panel::HearthFriend);else cue(UiCue::Error);
    return;
  }
  int t = currentTown(*g.s);
  if (t < 0) {
    cue(UiCue::Error);
    return;
  }
  const auto npc0=resident_at(0),npc1=resident_at(1);
  if(g.monsterDistrict){
    if(near(npc0.x,npc0.y))resident_notice(t,0,true);else if(near(npc1.x,npc1.y))resident_notice(t,1,true);else cue(UiCue::Error);
    return;
  }
  if (near(npc0.x,npc0.y)) {
    if (!g.s->world.guardianDefeated[t]) {
      resident_notice(t,0,false);
    } else if (t == 2 && !g.s->breederUnlocked) {
      auto r = dispatch({ActionKind::VisitBreeder});
      if (r)
        hw_ui_notice("The breeder", "Travel builds affection. Adults from unrelated families may "
                                    "choose one lifelong partner. Their child carries the family "
                                    "forward. Visit the stable heart to compare companions.");
    } else if(npc_hint(2+t*2)){
      // Character-specific daily knowledge; plot and unlocks take priority.
    } else if (t == 2 && (g.s->completedEncounters & 1u)) {
      // Keep the breeder's existing rotating family clues between story visits.
      hw_ui_notice("The breeder", "Complete more Monster Dex entries to uncover breeding recipes.");
    } else {
      hw_ui_notice(t == 1 && g.s->world.townRestored[t] ? "Neri" : town_names[t], town_story(t));
    }
  } else if (near(npc1.x,npc1.y)) {
    if (!g.s->world.guardianDefeated[t])
      resident_notice(t,1,false);
    else
      open(Panel::Quest);
  } else
    cue(UiCue::Error);
  g.dirty = true;
}
void interact() {
  if(g.pathCursor<g.pathCount)return;
  if(g.homeTown&&!g.homeRoom&&g.townFocus>=30&&g.townFocus<=33){
    const unsigned area=g.townFocus-30;
    if(!area&&g.hearthArea){change_hearth_area(0);return;}
    if(area&&hw::hearthPassageOpen(*g.s,area)){change_hearth_area(area);return;}
    static const char* towns[]={"","Lanternford","Copperbell","Mossmarket"};char words[120];std::snprintf(words,sizeof(words),"The passage is closed. Relight %s's lantern to welcome new neighbours.",towns[area]);hw_ui_notice("Hearth passage",words);return;
  }
  if(g.homeTown&&g.hearthArea&&g.townFocus>=40&&g.townFocus<42){const unsigned id=(g.hearthArea-1)*2+g.townFocus-40;char words[120];std::snprintf(words,sizeof(words),"%s has made a home here. The neighbourhood is growing.",hw::hearthResidentName(id));hw_ui_notice("A new home",words);return;}
  if(!g.homeTown&&g.townFocus==12&&g.townWreck&&chapterEligible(*g.s)){open(Panel::ChapterProject);return;}
  if(!g.homeTown&&g.townFocus==12&&g.townWreck){hw_ui_notice(currentTown(*g.s)==1?"Broken spaceship":"Broken submarine",hw::wreckObservation(g.playerProfile.avatar,currentTown(*g.s)));return;}
  if(!g.homeTown&&g.townFocus==13){hw_ui_notice("Community hall","Built together, one daily goal at a time. Humans and monsters finally have a place to share their plans.");return;}
  if(at_egg_shrine()&&(g.townFocus==7||g.townFocus<0)){g.townFocus=-1;open(Panel::Shrine);return;}
  if(g.innRoom){open(Panel::Inn);return;}
  if(g.homeTown&&!g.homeRoom&&g.townFocus>=20&&g.townFocus<26){const unsigned id=g.townFocus-20;const auto at=hearth_resident_position(id);if(hw::hearthResidentPresent(*g.s,id)&&near(at.x,at.y)){hw_ui_notice(hw::hearthResidentName(id),hw::hearthResidentDialogue(*g.s,id));return;}}
  if(!g.homeTown&&!g.homeRoom&&g.s->world.inTown&&g.townFocus==10&&near(city_route().gateApproach.x,city_route().gateApproach.y)){change_district();return;}
  if(!g.homeTown&&!g.homeRoom&&g.s->world.inTown&&g.townFocus==11&&near(city_route().visitorApproach.x,city_route().visitorApproach.y)){
    const int t=currentTown(*g.s);const bool human=g.monsterDistrict;
    hw_ui_notice(human?(t==0?"Fern":t==1?"Neri":"Iona"):hw::monsterResidentName(t,0),human?"I used to stop at the passage. Now I come through to visit. Your companions are welcome on either side, too.":"I came through to see the town for myself. Your human can walk with us. You'd better come too!");return;
  }
  if(g.pathCursor<g.pathCount){cue(UiCue::Error);return;}
  if(!g.homeRoom&&g.townFocus>=4&&g.townFocus<6){
    const bool adjacent=g.homeTown?g.townFocus==4&&near(2,4):near(resident_at(g.townFocus-4).x,resident_at(g.townFocus-4).y);
    if(adjacent){talk();return;}
  }
  const int guardianTown=currentTown(*g.s);
  if(g.monsterDistrict&&!g.homeRoom&&!g.homeTown&&guardianTown>=0&&g.s->world.inTown&&near(guardian_position(currentTown(*g.s)).x,guardian_position(currentTown(*g.s)).y)&&!guardianRecruited(*g.s,guardianTown)){
    static const char* names[]={"Mallow","Ticktock","Ruckus"};
    g.townFocus=6;hw_ui_notice(names[guardianTown],guardian_greeting(guardianTown));return;
  }
  if(g.homeRoom){
    if(opening_active()&&opening_phase()==4&&g.player.x==3&&g.player.y==6){leave_opening_room();return;}
    if(g.player.x==3&&g.player.y==2)open(Panel::HomeKitchen);
    else if(g.player.x==2&&g.player.y==4)open(Panel::HomeChest);
    else if(g.player.x==4&&g.player.y==4)command(Command::PetMenu,0,0);
    else if(near(5,2))open(Panel::Desk);
    else if(near(1,2)){
      for(unsigned i=0;i<g.s->partyCount;++i){const auto index=g.s->party[i];if(!g.s->monsters[index].sleeping){auto result=dispatch({ActionKind::Rest,index,1});if(!result){hw_ui_notice("Bedtime",result.message);return;}}}
      g.dirty=true;
    }else cue(UiCue::Error);
    return;
  }
  if (g.homeTown) {
    if(g.hearthArea){talk();return;}
    if(near(1,4)){g.teamPetView=false;g.stableVisit=true;open(Panel::StableKeeper);}
    else if(near(5,4)){
      g.houseReturn=g.player;g.homeRoom=true;g.stableVisit=false;g.player={3,5};
      g.followers[0]={2,5};g.followers[1]={1,5};g.followers[2]={2,4};g.pathCount=g.pathCursor=0;g.dirty=true;
    }else talk();
    return;
  }
  int t = currentTown(*g.s);
  if (t < 0 || t >= 3)
    return;
  if(g.monsterDistrict){if(g.townFocus==2&&t==0){g.arenaDetails=false;open(Panel::Arena);}else if(g.townFocus>=0&&g.townFocus<4){hw_ui_notice("A monster home",t==0?"Leaf roofs and warm roots. We built these homes around the old grove.":t==1?"Stone keeps the heat in. Copper carries it between our workshops.":"Shells turn away the sea wind. Come back when the tide is low.");}else{talk();}return;}
  if(g.townFocus==0){if(g.s->world.guardianDefeated[t])open(Panel::Shop);else cue(UiCue::Error);return;}
  if(g.townFocus==1){g.houseReturn=g.player;g.innRoom=true;g.player={3,5};g.pathCount=g.pathCursor=0;g.dirty=true;return;}
  if(g.townFocus==3){if(g.s->world.guardianDefeated[t])open(Panel::Quest);else hw_ui_notice("Notice board",town_story(t));return;}

  if (g.townFocus<0&&near(town_object_approach(0).x,town_object_approach(0).y)) {
    if (g.s->world.guardianDefeated[t])
      open(Panel::Shop);
    else
      cue(UiCue::Error);
  } else if (g.townFocus<0&&near(town_object_approach(1).x,town_object_approach(1).y)) {
    g.houseReturn=g.player;g.innRoom=true;g.player={3,5};g.pathCount=g.pathCursor=0;g.dirty=true;
  } else if (!winding_town()&&near(3, 2)) {
    talk();
  } else if (!winding_town()&&near(3, 4)) {
    talk();
  } else if (g.townFocus==2||near(town_object_approach(2).x,town_object_approach(2).y)) {
    if (t == 2) {
      const bool first = !g.s->breederUnlocked;
      auto r = dispatch({ActionKind::VisitBreeder});
      if (r) {
        if (first)
          hw_ui_notice("The breeder",
                       "Two companions grow close on the road. When they are Adults, bring an "
                       "unrelated male and female here. Each couple has one lifelong nest. Their "
                       "child inherits your chosen spells.");
        else
          command(Command::PairChoose, 0, 0);
      }
    } else if (t == 0)
      hw_ui_notice("Festival steward",g.s->world.guardianDefeated[0]?"The Festival Cup is across the passage in Festival Grove. Your companions can earn experience in the arena.":"The monsters keep their arena across the passage, in Festival Grove. Their tournament opens when our lantern is lit.");
    else if(t==1&&g.s->world.guardianDefeated[1]&&hw::hasBredCompanion(*g.s))open(Panel::LinkQuest);
    else
      hw_ui_notice(t == 1 ? "Neri" : town_names[t],
                   t == 1 ? town_story(t)
                          : "Travelers search for Gondwanaland, a land where humans and monsters "
                            "belonged together. Every old map disagrees. Start with the lantern; "
                            "our neighbors might remember something the maps forgot.");
  } else if (near(town_object_approach(3).x,town_object_approach(3).y)) {
    if (g.s->world.guardianDefeated[t])open(Panel::Quest);
    else hw_ui_notice("Notice board",town_story(t));
  } else
    cue(UiCue::Error);
}
void next_actor() { g.actor=activeBattleSlot(*g.s); }
bool model_changed() {
  if (!g.observedValid)
    return true;
  const auto *a = reinterpret_cast<const unsigned char *>(g.s);
  const auto *b = reinterpret_cast<const unsigned char *>(&g.observed);
  constexpr auto start = offsetof(State, elapsedSecond), end = start + sizeof(State::elapsedSecond),
                 size = offsetof(State, crc);
  if (std::memcmp(a, b, start) || std::memcmp(a + end, b + end, size - end))
    return true;
  return (g.s->battle.phase == BattlePhase::Waiting) &&
         g.s->elapsedSecond != g.observed.elapsedSecond;
}
bool stable_exploration_view(){
 if(!g.s||!g.observedValid||g.renderedPanel!=g.panel||(g.panel!=Panel::None&&g.panel!=Panel::Map)||g.setupActive||!g.titleDismissed||opening_active()||g.listening||g.growthUntil||g.levels.count||g.s->pendingRecruitId||any_battle()||g.s->event.type!=EncounterType::None)return false;
 const auto& a=*g.s;const auto& b=g.observed;
 if(a.wallMinute!=b.wallMinute||a.partyCount!=b.partyCount||a.featuredSlot!=b.featuredSlot||a.monsterCount!=b.monsterCount||a.sleepy!=b.sleepy||a.breederUnlocked!=b.breederUnlocked||a.knownRecipeHints!=b.knownRecipeHints||a.reportCount!=b.reportCount||std::memcmp(a.party,b.party,sizeof(a.party))||std::memcmp(&a.settings,&b.settings,sizeof(a.settings))||std::memcmp(&a.inventory,&b.inventory,sizeof(a.inventory))||std::memcmp(a.catalog,b.catalog,sizeof(a.catalog))||std::memcmp(a.quests,b.quests,sizeof(a.quests))||std::memcmp(a.reports,b.reports,sizeof(a.reports)))return false;
 World first=a.world,second=b.world;first.stepRemainder=second.stepRemainder=0;if(std::memcmp(&first,&second,sizeof(first)))return false;
 for(unsigned i=0;i<3;++i)if((questProgress(a,i)>=kQuests[i].target)!=(questProgress(b,i)>=kQuests[i].target))return false;
 if(std::memcmp(&a.chapter,&b.chapter,sizeof(a.chapter)))return false;
 if(g.panel==Panel::None&&(g.renderedRide!=preferred_ride()||g.riderIndex!=current_ride()))return false;
 for(unsigned slot=0;slot<a.partyCount;++slot){const unsigned index=a.party[slot];Monster current=a.monsters[index],old=b.monsters[index];
  // Walking XP/progress and tagged satisfaction clocks do not alter these
  // scene sprites. Levels, forms, HP, mood thresholds, names and skills do.
  current.xp=old.xp=0;current.growth=old.growth=0;current.awakeHungerMinutes=old.awakeHungerMinutes=0;current.awakePlayMinutes=old.awakePlayMinutes=0;current.masterAwayAwakeMinutes=old.masterAwayAwakeMinutes=0;
  if(std::memcmp(&current,&old,sizeof(current)))return false;
 }
 return true;
}
bool stable_waiting_battle_view(){
 if(!g.s||g.panel!=Panel::None||g.renderedPanel!=Panel::None||!g.observedValid||!g.battleTimerLabel||g.waitingBattleId!=g.s->battle.id||g.s->battle.phase!=BattlePhase::Waiting||needsReplacement(*g.s)||g.s->partyCount!=g.observed.partyCount||std::memcmp(g.s->party,g.observed.party,sizeof(g.s->party))||std::memcmp(&g.s->battle,&g.observed.battle,sizeof(Battle)))return false;
 const auto slot=activeBattleSlot(*g.s);const auto& now=g.s->monsters[g.s->party[slot]];const auto& old=g.observed.monsters[g.observed.party[slot]];
 return now.id==old.id&&now.hp==old.hp&&now.mp==old.mp&&now.sleeping==old.sleeping;
}
bool stable_encounter_view(){
 return g.s&&g.panel==Panel::Event&&g.renderedPanel==Panel::Event&&g.body&&g.observedValid&&
   g.s->event.type!=EncounterType::None&&g.s->event.type==g.observed.event.type&&
   g.s->event.id==g.observed.event.id&&g.s->event.detail==g.observed.event.detail;
}
void restore_archived_pet(EntityId id) {
  if (!id || !at_stable() || !g.hooks.restore_pet) {
    cue(UiCue::Error);
    return;
  }
  const auto result = g.hooks.restore_pet(id);
  hw_ui_result(result);
  if (!result) {
    cue(UiCue::Error);
    return;
  }
  g.teamPetView = false;
  for (unsigned i = 0; i < g.s->monsterCount; ++i)
    if (g.s->monsters[i].id == id) {
      g.selected = i;
      open(Panel::Monster);
      return;
    }
  open(Panel::Roster);
}
void finish_pet_game(Panel destination){
  if(g.panel==Panel::Playtime){stop_bond_time_animation();g.playtimeParty.fill(0);g.playtimeCompleting=g.playtimeElapsed=false;g.parkLinkCount=0;}
  // Completed boards must never become a Back destination.
  unsigned kept=0;
  for(unsigned i=0;i<g.historyCount;++i){const auto panel=g.history[i].panel;
    if(panel!=Panel::BagActions&&panel!=Panel::BagGive&&panel!=Panel::BagDelete&&panel!=Panel::Eating&&panel!=Panel::Berry&&panel!=Panel::Memory&&panel!=Panel::Playtime&&panel!=Panel::Games&&panel!=destination)g.history[kept++]=g.history[i];
  }
  if(g.carePreview&&selected()){const auto shown=displayed_care(*selected());g.carePreview=false;g.careTween.begin(selected()->id,lv_tick_get(),400,shown,care_values(*selected()));}
  g.historyCount=kept;g.gameHideAt=0;g.berryObject=nullptr;
  g.panel=destination;g.bodyScroll=0;g.body=nullptr;g.dirty=true;
}
void finish_eating(){
 const auto destination=g.eatingReturn;
 if(destination==Panel::BagItems){unsigned kept=0;for(unsigned i=0;i<g.historyCount;++i)if(g.history[i].panel!=Panel::BagActions&&g.history[i].panel!=Panel::BagGive)g.history[kept++]=g.history[i];g.historyCount=kept;}
 finish_pet_game(destination);g.eatingId=0;
}
bool feed_scene(unsigned index,Panel destination,int catalog=-1){
 if(g.panel==Panel::Eating||index>=g.s->monsterCount||any_battle()||g.s->event.type!=EncounterType::None||g.s->pendingRecruitId)return false;
 const auto& m=g.s->monsters[index];const bool refused=catalog<0&&!m.sleeping&&!m.hibernating&&!m.hunger;
 const auto before=care_values(m);
 if(!refused){const auto r=catalog>=0&&g.hooks.catalog_use?g.hooks.catalog_use(catalog,index):dispatch({ActionKind::Feed,static_cast<unsigned short>(index)});if(!r)return false;}
 g.carePreview=false;g.careTween.begin(m.id,lv_tick_get(),3200,before,care_values(m));
 g.eatingId=m.id;g.eatingAt=lv_tick_get();g.eatingPhase=refused?2:0;g.eatingRefused=refused;g.eatingReturn=destination;g.selected=index;open(Panel::Eating);return true;
}
void remember_deferrals(unsigned index){
 const auto id=g.s->monsters[index].id;
 if(g.deferredOwners[index]!=id){g.deferredOwners[index]=id;g.deferredSpells[index]=0;g.deferredLoadouts[index]=false;g.deferredGrowth[index]=0;}
}
void finish_growth(){
 if(!g.growthUntil)return;
 const auto index=g.growthMonster,stage=g.growthStage;
 g.growthUntil=g.growthStart=0;g.dirty=true;
 const auto r=dispatch({ActionKind::AcknowledgeGrowth,index,stage});
 if(!r){if(index<g.s->monsterCount){remember_deferrals(index);g.deferredGrowth[index]|=1u<<stage;}hw_ui_notice("Growth",r.message);}
}
void finish_traveler(){
 if(g.travelerCompleting)return;
 const auto id=g.travelerEventId;g.travelerEventId=0;
 if(!id||id!=g.s->event.id||g.s->event.type!=EncounterType::Clue){close();return;}
 const bool wizard=g.s->event.detail%5==4;
 // Disarm the timer and its Back destination before a confirmed save can yield.
 g.travelerCompleting=true;g.panel=Panel::None;g.historyCount=0;g.body=nullptr;g.bodyScroll=0;
 const auto r=dispatch({ActionKind::InteractEvent});
 close();g.travelerCompleting=false;
 if(!r||!wizard||!g.levels.count)hw_ui_notice("On the trail",r.message);
}
void command(Command c, int a, int b) {
  if(!g.titleDismissed){
    if(c==Command::TitleContinue||c==Command::Interact||c==Command::TextNext){if(g.titleMusicStarted)cue(UiCue::Stop);g.titleDismissed=true;if(!g.s->settings.setupComplete){g.introShown=true;begin_setup();}g.dirty=true;}
    return;
  }
  if(c==Command::TitleContinue)return;
  if(g.growthUntil&&g.panel!=Panel::LevelUp&&(c==Command::Interact||c==Command::Back||c==Command::TextNext)){finish_growth();return;}
  if(g.s->pendingRecruitId&&g.panel!=Panel::Rename&&(c==Command::Interact||c==Command::Back||c==Command::TextNext)){
    if(g.goodbyeId==g.s->pendingRecruitId&&!g.goodbyeReady)return;
    c=Command::AckRecruit;
  }
  if(opening_active()&&opening_phase()==4&&g.homeRoom&&g.panel==Panel::None&&c==Command::Back){if(g.player.x==3&&g.player.y==6)leave_opening_room();else path_to({3,6});return;}
  if(g.panel==Panel::BattleRewards&&(c==Command::TextNext||c==Command::Interact||c==Command::Back||c==Command::Close)){
    if(c==Command::Back||c==Command::Close||++g.postPage>=reward_pages()){g.postBattleId=0;g.postPage=0;g.postTimerKind=0;close();}else{g.postTimerKind=0;g.dirty=true;}return;
  }
  if(g.panel==Panel::LevelUp&&c!=Command::Interact&&c!=Command::Back&&c!=Command::LevelNext&&c!=Command::LevelDismiss&&c!=Command::TextNext)return;
  if(chapter_ui_command(c,a,b))return;
  const bool textAdvance=c==Command::TextNext;
  if(textAdvance){
    if(g.panel==Panel::LevelUp){command(Command::LevelNext,0,0);return;}
    if(opening_cinematic()){
      if(opening_phase()==3||g.openingChoices)return;
      c=Command::Interact;
    }else if(guardian_story_pending())c=Command::Interact;
    else if(g.panel==Panel::Dialogue){if(!g.noticeMore)return;c=Command::Interact;}
    else if(!g.s->settings.setupComplete&&!g.introShown)c=Command::Intro;
    else if(g.panel==Panel::HearthGuide){content_swipe(LV_DIR_LEFT);return;}
    else if(g.panel==Panel::Journal){journal_swipe(LV_DIR_LEFT);return;}
    else if(g.contentPages>1&&g.body){content_swipe(LV_DIR_LEFT);return;}
    else return;
  }
  if(opening_cinematic()&&!g.setupActive){
    const unsigned phase=opening_phase();
    if(phase==3){if(c!=Command::RenameSave&&c!=Command::RenameKey)return;}
    else{
      if(c==Command::OpeningChoice){
        if(!g.openingChoices||(phase!=5&&phase!=6)||a<0||a>1)return;
        const char* reply=a?"1":"0";const auto r=g.hooks.opening_next(phase,reply);
        if(!r){std::snprintf(g.openingError,sizeof(g.openingError),"%s",r.message);}else g.openingChoices=false;
        g.dirty=true;return;
      }
      if(c!=Command::Interact||g.openingChoices)return;
      if(!textAdvance&&(phase==1||phase==4)&&lv_tick_get()-g.openingAt<1500)return;
      if(g.openingMore){g.openingStart=g.openingNext;g.dirty=true;return;}
      if((phase==5||phase==6)&&!*g.openingError){g.openingChoices=true;g.dirty=true;return;}
      const auto r=g.hooks.opening_next?g.hooks.opening_next(phase,nullptr):Result{};
      if(!r){std::snprintf(g.openingError,sizeof(g.openingError),"%s",r.message);g.openingStart=0;}
      else{g.openingError[0]=0;if(phase==2)cue(UiCue::Happy);if(phase>=7){g.homeTown=true;g.homeRoom=false;g.player={3,4};g.pathCount=g.pathCursor=0;close();}}
      g.dirty=true;return;
    }
  }
  if (guardian_story_pending()&&g.panel!=Panel::LevelUp) {
    if (c == Command::Interact) {
      if (g.guardianStoryId != g.s->battle.id) {g.guardianStoryId=g.s->battle.id;g.guardianStoryPage=0;g.storyStart=g.storyNext=0;g.storyMore=false;}
      if(g.storyMore){g.storyStart=g.storyNext;}
      else if(g.guardianStoryPage<6){++g.guardianStoryPage;g.storyStart=g.storyNext=0;}
      g.dirty=true;
    }
    return;
  }
  if (g.growthUntil&&g.panel!=Panel::LevelUp)
    return;
  if (g.resetConfirm && c != Command::Interact && c != Command::Back && c != Command::Close) return;
  if (g.restConfirm && c != Command::Interact && c != Command::Back && c != Command::Close) return;
  if(navigation_command(c,a,b))return;
  if(showcase_command(c,a,b))return;
  const bool battleCommand=c==Command::BattleAttack||c==Command::BattleSpell||c==Command::BattleItem||c==Command::BattleTarget||c==Command::BattleRun;
  (void)battleCommand; // Spell art never locks the command buttons.
  switch (c) {
  case Command::BoostInfo:if(!any_battle()&&g.s->event.type==EncounterType::None&&!g.noticeOpen&&!g.growthUntil&&!g.s->pendingRecruitId&&(g.panel==Panel::None||g.panel==Panel::Map||g.panel==Panel::MapInfo||(g.panel==Panel::BagItems&&g.bagCategory==4)))open(Panel::BoostInfo);break;
  case Command::MonsterPage:open(Panel::Monster);g.monsterInfoPage=std::min(2,std::max(0,a));g.dirty=true;break;
  case Command::RenameStart:
    if(a>=0&&a<g.s->monsterCount&&g.hooks.rename_pet){g.renameId=g.s->monsters[a].id;g.renameDraft[0]=0;g.renameError[0]=0;g.petKeyboardMode=LV_KEYBOARD_MODE_TEXT_LOWER;g.petNameCursor=LV_TEXTAREA_CURSOR_LAST;open(Panel::Rename);}break;
  case Command::DisplayAdjust:{
    if(g.panel!=Panel::Display)break;
    const unsigned value=std::max(10,std::min(100,int(g.brightnessDraft)+a));
    if(g.hooks.set_display_brightness){const auto result=g.hooks.set_display_brightness(value,false);if(!result){hw_ui_notice("Brightness",result.message);break;}}
    g.brightnessDraft=value;g.dirty=true;break;
  }
  case Command::DisplaySound:if(g.panel==Panel::Display){g.displaySoundDraft=!g.displaySoundDraft;g.dirty=true;}break;
  case Command::DisplaySave:{
    if(g.panel!=Panel::Display)break;
    const auto sound=dispatch({ActionKind::SetSound,static_cast<unsigned short>(g.displaySoundDraft)});if(!sound){hw_ui_notice("Sound",sound.message);break;}
    if(g.hooks.set_display_brightness){const auto result=g.hooks.set_display_brightness(g.brightnessDraft,true);if(!result){hw_ui_notice("Brightness",result.message);break;}}
    g.brightnessOriginal=g.brightnessDraft;command(Command::Back,0,0);break;
  }
  case Command::InnService:{
    if(!g.innRoom||!g.s->world.inTown)break;
    if(a==0)open(Panel::Inn);else if(a==1)open(Panel::HomeKitchen);else if(a==2)open(Panel::HomeChest);else if(a==3)command(Command::PetMenu,0,0);break;
  }
  case Command::InnRest:{
    if(g.panel!=Panel::Inn||!g.s->world.inTown||g.homeTown||currentTown(*g.s)<0||(!g.innRoom&&!near(town_object_approach(1).x,town_object_approach(1).y)))break;
    {const auto result=dispatch({ActionKind::InnRest,static_cast<unsigned short>(a)});if(!result){hw_ui_notice("Mara - Inn",result.message);break;}}
    close();break;
  }
  case Command::RenameKey:{
    if(g.panel!=Panel::Rename||!g.petNameInput)break;
    if(a==256){g.petKeyboardMode=g.petKeyboardMode==LV_KEYBOARD_MODE_TEXT_UPPER?LV_KEYBOARD_MODE_TEXT_LOWER:LV_KEYBOARD_MODE_TEXT_UPPER;g.dirty=true;}
    else if(a==257){g.petKeyboardMode=g.petKeyboardMode==LV_KEYBOARD_MODE_SPECIAL?LV_KEYBOARD_MODE_TEXT_LOWER:LV_KEYBOARD_MODE_SPECIAL;g.dirty=true;}
    else if(a==258)lv_textarea_delete_char(g.petNameInput);
    else if(a==259)lv_textarea_set_text(g.petNameInput,"");
    else if(a>=32&&a<=126)lv_textarea_add_char(g.petNameInput,a);
    std::snprintf(g.renameDraft,sizeof(g.renameDraft),"%s",lv_textarea_get_text(g.petNameInput));g.petNameCursor=lv_textarea_get_cursor_pos(g.petNameInput);if(*g.renameError)g.dirty=true;g.renameError[0]=0;
    break;
  }
  case Command::RenameSave:{
    if(g.panel!=Panel::Rename||!g.petNameInput||!g.hooks.rename_pet)break;
    const bool openingName=opening_active()&&opening_phase()==3;
    const auto r=openingName?g.hooks.opening_next(3,lv_textarea_get_text(g.petNameInput)):g.hooks.rename_pet(g.renameId,lv_textarea_get_text(g.petNameInput));
    if(r){g.petNameInput=nullptr;if(openingName)close();else command(Command::Back,0,0);cue(UiCue::Happy);}else{std::snprintf(g.renameError,sizeof(g.renameError),"%s",r.message);g.dirty=true;}break;
  }
  case Command::GiftOpen:g.giftForLink=false;open(Panel::BreedingGifts);break;
  case Command::GiftSelect:
    if(a<0||a>4||(a&&!gift_count(a)))break;
    if(g.giftForLink){if(g.hooks.link_action&&g.hooks.link_action(unsigned(hw::LinkOp::SetGiftTier),a)){g.linkUiPage=0;g.dirty=true;}}
    else{g.breedGiftTier=a;command(Command::Back,0,0);}break;
  case Command::LinkScreen:if(a>=100){g.linkRosterPage=a-100;g.linkUiPage=5;}else if(a>=10){g.linkRosterPage=a-10;g.linkUiPage=0;}else{g.linkUiPage=a;if(a==5)g.linkRosterPage=0;}g.dirty=true;break;
  case Command::LinkDigit:{if(a==10)g.linkCode[0]=0;else if(a==11&&std::strlen(g.linkCode)==3){if(g.hooks.link_action&&g.hooks.link_action(unsigned(hw::LinkOp::Join),std::strtoul(g.linkCode,nullptr,10)))g.linkUiPage=0;}else if(a<10&&std::strlen(g.linkCode)<3){const auto len=std::strlen(g.linkCode);g.linkCode[len]='0'+a;g.linkCode[len+1]=0;}g.dirty=true;break;}
  case Command::LinkControl:if(g.hooks.link_action){if(g.hooks.link_action(a,b)){g.linkUiPage=a==unsigned(hw::LinkOp::SelectInherited)?5:0;if(a==unsigned(hw::LinkOp::ChangeOffer))g.linkRosterPage=0;g.dirty=true;}else cue(UiCue::Error);}break;
  case Command::LinkOpen:
    if(g.hooks.link_owned&&g.hooks.link_owned()){open(Panel::Nearby);start_link_session();}
    break;
  case Command::DeveloperNearby:{
    if(g.panel!=Panel::Diagnostics)break;
    const auto now=lv_tick_get();if(now-g.developerTapAt>3000)g.developerTapCount=0;g.developerTapAt=now;
    if(++g.developerTapCount>=5){g.developerTapCount=0;g.developerNearby=true;open(Panel::Nearby);start_link_session();}break;
  }
  case Command::Navigate:
    if(party_sleeping()&&a!=3)break;
    close();
    if(a==0&&!g.s->partyCount){open(Panel::Eggs);break;}
    if (a == 0) {g.selected=g.s->party[featuredPartySlot(*g.s)];for(unsigned slot=0;slot<g.s->partyCount;++slot)if(care_notices(g.s->monsters[g.s->party[slot]])){g.selected=g.s->party[slot];break;}g.teamPetView=true;open(Panel::Monster);g.monsterInfoPage=(g.s->monsters[g.selected].pendingSpells||g.s->monsters[g.selected].activeCount>kEquippedSpellLimit)?2:0;}
    else open(a == 1 ? Panel::Bag : a == 2 ? Panel::Quests : a == 3 ? Panel::Settings : Panel::Map);
    break;
  case Command::FriendGroom:{
    if(g.panel!=Panel::HearthFriend||!g.homeTown||g.homeRoom)break;
    bool helped=false;for(unsigned slot=0;slot<g.s->partyCount;++slot){const auto i=g.s->party[slot];const auto& m=g.s->monsters[i];if(!m.sleeping&&!m.hibernating&&m.cleanliness<100)helped=dispatch({ActionKind::Wash,i})||helped;}
    hw_ui_notice("Pip",helped?"A little grooming helps. Bring them back whenever they need attention.":"Everyone is tidy, or sleeping peacefully. Let them rest.");break;
  }
  case Command::DailyHint:
    npc_hint(a);break;
  case Command::QuestTab:
    if (g.completedQuests != (a != 0)) {
      g.completedQuests = a != 0;
      g.bodyScroll = 0;
      if (g.body) lv_obj_scroll_to_y(g.body, 0, LV_ANIM_OFF);
      g.dirty = true;
    }
    break;
  case Command::LevelNext:
    if(g.panel!=Panel::LevelUp||!g.levels.count)break;
    if(!g.levelSkillsPage&&g.levels.notices[0].skills){g.levelSkillsPage=true;g.dirty=true;break;}
    [[fallthrough]];
  case Command::LevelDismiss:
    if(g.panel==Panel::LevelUp){const auto notice=g.levels.notices[0];for(unsigned i=0;i<g.s->monsterCount;++i)if(g.s->monsters[i].id==notice.id)for(unsigned spell=0;spell<kSpellCount;++spell)if((notice.skills&(1u<<spell))&&(g.s->monsters[i].pendingSpells&(1u<<spell)))dispatch({ActionKind::DeclineSpell,static_cast<unsigned short>(i),static_cast<unsigned short>(spell)});g.levels.pop();g.levelSkillsPage=false;g.panel=Panel::None;g.historyCount=0;g.body=nullptr;g.bodyScroll=0;g.dirty=true;}break;
  case Command::Interact:
    if(g.panel==Panel::TravelerShow){finish_traveler();break;}
    if(g.panel==Panel::LevelUp){command(Command::LevelNext,0,0);break;}
    if(g.panel==Panel::None&&any_battle()){if(g.s->battle.phase==BattlePhase::Waiting||(g.waitingBattleId==g.s->battle.id&&g.s->battle.phase==BattlePhase::Manual))command(Command::BattleChoose,activeBattleSlot(*g.s),0);break;}
    if(g.panel==Panel::FamilyTree){command(Command::FamilyRoot,0,0);break;}
    if(g.panel==Panel::Dialogue&&g.noticeMore){g.noticeStart=g.noticeNext;g.bodyScroll=0;g.body=nullptr;g.dirty=true;break;}
    if (g.resetConfirm && g.panel == Panel::Dialogue) {
      g.resetConfirm=false;
      Result r{};if(g.hooks.reset_game)r=g.hooks.reset_game();else{r.error=Error::Locked;std::snprintf(r.message,sizeof(r.message),"Reset is unavailable on this device.");}
      if(r)hw_ui_notice("Reset Game","Resetting all player data. Please wait.");
      else hw_ui_notice("Reset Game",r.message);
      break;
    }
    if (g.restConfirm && g.panel == Panel::Dialogue) {
      close();
      if (!canPitchCamp(*g.s)) break;
      for (unsigned i = 0; i < g.s->partyCount; ++i) {
        const auto &m = g.s->monsters[g.s->party[i]];
        if (m.hibernating) {
          hw_ui_notice("Rest", "Wake hibernating companions at the stable first.");
          return;
        }
      }
      if (!dispatch({ActionKind::SetCamp, 1})) break;
      for (unsigned i = 0; i < g.s->partyCount; ++i) {
        const auto index = g.s->party[i];
        if (!g.s->monsters[index].sleeping && !dispatch({ActionKind::Sleep, index})) {
          hw_ui_notice("Rest", "A companion could not sleep.");
          return;
        }
      }
      g.overnightRest = true;
      g.restFadeAt = 0;
      g.dirty = true;
    } else if (g.panel == Panel::Dialogue) { /* B owns closing dialogue. */ }
    else if (g.panel == Panel::Event) {
      if (g.s->event.type == EncounterType::Merchant) open(Panel::Shop);
      else if(g.s->event.type==EncounterType::Clue)command(Command::TravelerAccept,0,0);
      else command(Command::InteractEvent, 0, 0);
    } else if (g.panel == Panel::None) {
      if(party_sleeping()){command(Command::WakeParty,0,0);break;}
      if (g.s->event.type != EncounterType::None) { g.dismissedEventId = 0; open(Panel::Event); }
      else if (g.homeTown || g.s->world.inTown) interact();
      else if (atHome(*g.s)) command(Command::HomeTown, 0, 0);
      else if (currentTown(*g.s) >= 0) command(Command::Enter, 0, 0);
      else if (g.s->world.camp) command(Command::PetMenu, 0, 0);
    }
    break;
  case Command::Back:
    if(g.panel==Panel::Arena&&g.arenaDetails){g.arenaDetails=false;g.dirty=true;break;}
    if(g.panel==Panel::LevelUp){command(Command::LevelDismiss,0,0);break;}
    if(g.panel==Panel::SpellDecision&&g.selected<kMaxMonsters){g.deferredOwners[g.selected]=g.s->monsters[g.selected].id;g.deferredSpells[g.selected]|=1u<<g.pendingSpell;}
    if(g.panel==Panel::Abilities&&selected()&&selected()->activeCount>kEquippedSpellLimit){g.deferredOwners[g.selected]=selected()->id;g.deferredLoadouts[g.selected]=true;}
    if(g.panel==Panel::TravelerShow){command(Command::InteractEvent,0,0);break;}
    if(g.panel==Panel::LarkMap){dispatch({ActionKind::EngageEvent,1});g.panel=Panel::Event;g.historyCount=0;g.body=nullptr;g.bodyScroll=0;g.dirty=true;break;}
    if(g.panel==Panel::Shop&&g.s->event.type==EncounterType::Merchant){dispatch({ActionKind::EngageEvent,1});g.panel=Panel::Event;g.historyCount=0;g.body=nullptr;g.bodyScroll=0;g.dirty=true;break;}
    if(g.panel==Panel::Eating){finish_eating();break;}
    if(g.panel==Panel::Playtime){finish_pet_game(Panel::Care);break;}
    if(g.panel==Panel::Display&&g.hooks.set_display_brightness)g.hooks.set_display_brightness(g.brightnessOriginal,false);
    if(g.resetConfirm){close();open(Panel::Settings);break;}
    if(g.panel==Panel::Nearby&&g.hooks.link_view){const auto* v=g.hooks.link_view();if(g.linkUiPage){g.linkUiPage=0;g.dirty=true;break;}if(v&&v->page==hw::LinkPage::Battle){g.linkUiPage=90;g.dirty=true;break;}end_link_session();close();break;}
    if(g.panel==Panel::Nearby)end_link_session();
    if(g.wifiTyping){capture_wifi_input();g.wifiTyping=false;g.dirty=true;break;}
    if(g.wifiPicking){g.wifiPicking=false;g.dirty=true;break;}
    if (g.panel == Panel::PairChoose && g.choosingMate) {
      g.choosingMate = false; g.bodyScroll = 0; g.body = nullptr; g.dirty = true; break;
    }
    if (g.setupActive) { command(Command::SetupBack, 0, 0); break; }
    if (g.panel == Panel::Birthday) { command(Command::BirthdayClose, 0, 0); break; }
    if (g.panel == Panel::Wifi) { command(Command::WifiBack, 0, 0); break; }
    if (!g.s->settings.setupComplete && g.panel == Panel::Clock) break;
    if (g.restConfirm) { close(); break; }
    if (g.panel != Panel::None) {
      if (g.panel == Panel::Event) {
        dispatch({ActionKind::SkipEvent});close();
        break;
      }
      if (g.historyCount) {
        const auto previous = g.history[--g.historyCount];
        g.panel = previous.panel;
        g.selected = previous.selected;
        g.teamPetView = previous.team;
        g.bodyScroll = previous.scroll;
        if(previous.panel==Panel::None)g.stableVisit=false;
        g.body = nullptr; // Do not capture the departing panel's scroll during render.
        g.dirty = true;
      } else close();
    } else if(party_sleeping()){break;}
    else if(g.homeTown&&!g.homeRoom&&g.hearthArea){g.townFocus=30;path_to(hearth_return(),Context::Arrival::Interact);}
    else if(g.monsterDistrict){g.townFocus=-1;path_to(city_exit(),Context::Arrival::ExitTown);}
    else if(g.innRoom){g.innRoom=false;g.player=g.houseReturn;g.pathCount=g.pathCursor=0;g.dirty=true;}
    else if(g.homeRoom){
      g.homeRoom=false;g.player=g.houseReturn;g.followers[0]={4,4};g.followers[1]={4,3};g.followers[2]={5,3};g.pathCount=g.pathCursor=0;g.town=-2;g.dirty=true;
    } else if (g.homeTown || g.s->world.inTown) {
      g.townFocus=-1;path_to(winding_town()?city_exit():Position{3,6},Context::Arrival::ExitTown);
    } else if (g.s->world.camp) command(Command::Camp, 0, 0);
    break;
  case Command::FamilyOpen:
    if (selected()) {
      g.familyRoot = g.familyFocus = g.hooks.family_root ? g.hooks.family_root(g.selected) : 0;
      g.familyAfter = 0;
      g.familyReturn = Panel::Monster;
      open(Panel::FamilyTree);
    }
    break;
  case Command::FamilyFocus:
    if (a >= 0 && static_cast<unsigned>(a) < g.familyIdCount) {
      g.familyFocus = g.familyIds[a];
      g.familyAfter = 0;
      g.dirty = true;
    }
    break;
  case Command::FamilyRoot:
    g.familyFocus = g.familyRoot;
    g.familyAfter = 0;
    g.dirty = true;
    break;
  case Command::FamilyFirst:
    g.familyAfter = 0;
    g.dirty = true;
    break;
  case Command::FamilyNext:
    if (g.familyMore && g.familyNext && g.familyNext != g.familyAfter) {
      g.familyAfter = g.familyNext;
      g.dirty = true;
    }
    break;
  case Command::FamilyWake:
    restore_archived_pet(g.familyFocus);
    break;
  case Command::ColdFocus:
    if (a >= 0 && static_cast<unsigned>(a) < g.coldCount) {
      g.familyRoot = g.familyFocus = g.coldIds[a];
      g.familyAfter = 0;
      g.familyReturn = Panel::ColdStable;
      open(Panel::FamilyTree);
    }
    break;
  case Command::ColdFirst:
    g.coldAfter = 0;
    g.dirty = true;
    break;
  case Command::ColdNext:
    if (g.coldMore && g.coldNext && g.coldNext != g.coldAfter) {
      g.coldAfter = g.coldNext;
      g.dirty = true;
    }
    break;
  case Command::ColdWake:
    if (a >= 0 && static_cast<unsigned>(a) < g.coldCount)
      restore_archived_pet(g.coldIds[a]);
    break;
  case Command::HomeTown:
    if (atHome(*g.s) && dispatch({ActionKind::EnterHome})) {
      g.homeTown = true;
      close();
    }
    break;
  case Command::PetMenu: {
    g.teamPetView = true;
    bool active = false;
    for (unsigned i = 0; i < g.s->partyCount; ++i)
      active |= g.s->party[i] == g.selected;
    if (!active && g.s->partyCount)
      g.selected = g.s->party[0];
    open(Panel::Care);
    break;
  }
  case Command::Open:
    if (a == static_cast<int>(Panel::ColdStable) && g.panel != Panel::FamilyTree)
      g.coldAfter = 0;
    if (a == static_cast<int>(Panel::Clock)) {
      begin_setup(SetupStep::Date);
      break;
    }
    open(static_cast<Panel>(a));
    if (a == static_cast<int>(Panel::Roster)) g.teamPetView = false;
    break;
  case Command::Close:
    if (g.panel == Panel::FamilyTree) {
      open(g.familyReturn);
      break;
    }
    if (g.panel == Panel::ColdStable) {
      open(Panel::Roster);
      break;
    }
    if (!g.s->settings.setupComplete && g.panel == Panel::Clock)
      break;
    if (g.panel == Panel::Event) {
      dispatch({ActionKind::InteractEvent});
    }
    close();
    break;
  case Command::IntroBack:
    if(g.introPage){--g.introPage;}g.dirty=true;break;
  case Command::Intro:
    if(g.introPage<2){++g.introPage;g.dirty=true;break;}
    g.introShown = true;
    begin_setup();
    break;
  case Command::SelectMonster:
    g.teamPetView = false;
    g.selected = a;
    open(Panel::Monster);
    break;
  case Command::BagSelect:
    if(a>=0&&a<int(15+hw::kCatalogItems)&&bag_count(a)){g.bagItem=a;open(Panel::BagActions);}
    break;
  case Command::BagAction:
    if(!bag_count(g.bagItem)||g.bagItem==7||(g.bagItem>=12&&g.bagItem<15)) break;
    if(g.bagItem>=15){if(a==1){g.bagQuantity=1;open(Panel::BagDelete);}else if(g.bagItem>=22&&g.bagItem!=29){if(g.hooks.catalog_use){const auto r=g.hooks.catalog_use(g.bagItem-15,255);hw_ui_result(r);if(r)finish_pet_game(Panel::BagItems);else hw_ui_notice("Item",r.message);}}else open(Panel::BagGive);break;}
    if(a==1){g.bagQuantity=1;open(Panel::BagDelete);}
    else if(g.bagItem==6) open(Panel::Map);
    else if(g.bagItem==7) command(Command::PairChoose, 0, 0);
    else open(Panel::BagGive);
    break;
  case Command::BagTarget: {
    bool inParty=false;
    for(unsigned j=0;j<g.s->partyCount;++j) inParty|=g.s->party[j]==a;
    if(a<0||a>=g.s->monsterCount||!inParty||item_fit(a)<0) {cue(UiCue::Error);break;}
    if(g.bagItem>=15){if(g.bagItem<17){feed_scene(a,Panel::BagItems,g.bagItem-15);break;}if(g.hooks.catalog_use){const auto r=g.hooks.catalog_use(g.bagItem-15,a);hw_ui_result(r);if(r)finish_pet_game(Panel::BagItems);else hw_ui_notice("Item",r.message);}break;}
    const auto kind=g.bagItem==11?ActionKind::UseRevival:g.bagItem==0?ActionKind::Feed:g.bagItem==1?ActionKind::GrowthTreat:g.bagItem==4?ActionKind::UseMedicine:ActionKind::UseEther;
    if(kind==ActionKind::Feed){feed_scene(a,Panel::BagItems);break;}
    const auto result=dispatch({kind,static_cast<unsigned short>(a)});
    if(result) {finish_pet_game(Panel::BagItems);}
    else hw_ui_notice("Item",result.message);
    break;
  }
  case Command::BagQuantity:
    if(!a) g.bagQuantity=bag_count(g.bagItem);
    else if(a>0&&g.bagQuantity<bag_count(g.bagItem)) ++g.bagQuantity;
    else if(a<0&&g.bagQuantity>1) --g.bagQuantity;
    if(g.quantityLabel){char text[96];std::snprintf(text,sizeof(text),"Delete %u of %u %s?",g.bagQuantity,bag_count(g.bagItem),bag_name(g.bagItem));lv_label_set_text(g.quantityLabel,text);}else g.dirty=true;
    break;
  case Command::BagDiscard:
    if(g.bagItem>=15){if(g.hooks.catalog_discard){const auto r=g.hooks.catalog_discard(g.bagItem-15,g.bagQuantity);hw_ui_result(r);if(r)finish_pet_game(Panel::BagItems);else hw_ui_notice("Item",r.message);}break;}
    if(dispatch({ActionKind::DiscardItem,static_cast<unsigned short>(g.bagItem),static_cast<unsigned short>(g.bagQuantity)})){finish_pet_game(Panel::BagItems);}
    break;
  case Command::PlaytimeStart:{
    if(g.panel==Panel::Playtime)return;
    if(g.hooks.bond_time_available&&!g.hooks.bond_time_available()){hw_ui_notice("Bond Time","Come back at the next normal morning wake-up.");break;}
    if(any_battle()||g.s->event.type!=EncounterType::None)break;
    g.playtimeParty.fill(0);unsigned count=0;
    for(unsigned slot=0;slot<g.s->partyCount&&count<3;++slot){const auto& m=g.s->monsters[g.s->party[slot]];if(m.hp&&!m.sleeping&&!m.hibernating)g.playtimeParty[count++]=m.id;}
    if(!count){hw_ui_notice("Bond Time","Your companions need to be awake and well enough to play.");break;}
    stop_bond_time_animation();g.playtimeCompleting=g.playtimeElapsed=false;
    g.playtimeAt=lv_tick_get();
    // The LVGL task ends the visual loop independently of the game task.
    // Never run gameplay or storage from this callback.
    g.playtimeTimer=lv_timer_create([](lv_timer_t*){g.playtimeTimer=nullptr;g.playtimeElapsed=true;stop_bond_time_animation();if(g.panel==Panel::Playtime)g.dirty=true;},6000,nullptr);
    if(g.playtimeTimer)lv_timer_set_repeat_count(g.playtimeTimer,1);
    if(selected()){g.carePreview=true;g.careTween.begin(selected()->id,g.playtimeAt,6000,care_values(*selected()),play_goal(*selected()));}open(Panel::Playtime);break;
  }
  case Command::CareAction:
    if(a==static_cast<int>(ActionKind::Feed)){feed_scene(g.selected,Panel::Care);break;}
    if(a==static_cast<int>(ActionKind::Wash)&&!g.innRoom){hw_ui_notice("Bath","Visit Pip in Hearth or use the bath at an inn.");break;}
    if (a == static_cast<int>(ActionKind::Play))
      open(Panel::Games);
    else
      dispatch({static_cast<ActionKind>(a), g.selected});
    break;
  case Command::Direction:
    dispatch({ActionKind::SetDirection, static_cast<unsigned short>(a)});
    close();
    break;
  case Command::Camp:
    if (g.homeTown || g.s->world.inTown || any_battle() ||
        g.s->event.type != EncounterType::None || g.s->pendingRecruitId ||
        (a && !canPitchCamp(*g.s))) break;
    if (a) {
      hw_ui_notice("Rest for the night", "Are you sure you want to rest for the night?\n\nA: Yes    B: No");
      g.restConfirm = true;
    } else if (dispatch({ActionKind::SetCamp, 0})) close();
    break;
  case Command::Enter:
    if (dispatch({ActionKind::EnterTown})) { g.monsterDistrict=false;g.town = -1; close(); }
    break;
  case Command::HearthGate:{
    if(!g.homeTown||g.homeRoom||party_sleeping()||a<0||a>3||(!a&&!g.hearthArea)||(a&&g.hearthArea))break;
    if(g.hearthGates[a]){town_flash(lv_obj_get_child(g.hearthGates[a],0));}g.townFocus=30+a;auto p=a?hw::hearthGateApproach(a):hw::hearthReturn(g.hearthArea);path_to({p.x,p.y},Context::Arrival::Interact);break;
  }
  case Command::HearthCottage:
    if(g.homeTown&&g.hearthArea&&!g.homeRoom&&!party_sleeping()&&a>=0&&a<2){g.townFocus=40+a;town_flash(lv_obj_get_child(g.hearthCottages[a],0));path_to({a?5:1,2},Context::Arrival::Interact);}break;
  case Command::TownWreckTap:
    if(!g.homeTown&&!g.monsterDistrict&&g.townWreck&&!party_sleeping()){g.townFocus=12;town_flash(g.townWreckImage);path_to(city_position(city_route().wreck.approach),Context::Arrival::Interact);g.moveNotBefore=lv_tick_get()+160;}break;
  case Command::TownHallTap:
    if(g.townHall&&!party_sleeping()){g.townFocus=13;town_flash(lv_obj_get_child(g.townHall,0));path_to(city_position(city_route().hall.approach),Context::Arrival::Interact);}break;
  case Command::HearthResidentTap:{
    if(!g.homeTown||!g.hearthArea||unsigned(a)/2+1!=g.hearthArea||g.homeRoom||party_sleeping()||a<0||a>=6||!hw::hearthResidentPresent(*g.s,a))break;
    g.townFocus=20+a;const auto at=hearth_resident_position(a);
    path_to({at.x,at.y+1},Context::Arrival::Interact);break;
  }
  case Command::DistrictDoor:
    if(g.homeTown||g.homeRoom||g.innRoom||!g.s->world.inTown||party_sleeping())break;
    if(g.districtDoor){town_flash(lv_obj_get_child(g.districtDoor,0));}g.townFocus=10;
    path_to(city_position(city_route().gateApproach),Context::Arrival::Interact);break;
  case Command::TownVisitorTap:
    if(!g.s->world.inTown||g.homeTown||!hw::townAtPeace(*g.s,currentTown(*g.s)))break;
    g.townFocus=11;
    path_to(city_position(city_route().visitorApproach),Context::Arrival::Interact);break;
  case Command::TownObjectTap:{
    if(party_sleeping()||a<0||a>6||(g.homeTown&&(a<2||a==5))){break;}g.townFocus=a;
    if(winding_town()){
      if(g.monsterDistrict&&a<4&&a!=2){g.townFocus=-1;break;}
      if(a==6&&!g.townGuardian){break;}
      const auto& r=city_route();const auto at=a==6?r.guardianApproach:a>=4?r.npcApproaches[a-4]:r.buildings[a].approach;
      town_reaction(a);path_to(city_position(at),Context::Arrival::Interact);g.moveNotBefore=lv_tick_get()+120;break;
    }
    if(a==6){if(g.monsterDistrict&&g.townGuardian){town_reaction(6);const auto pos=guardian_position(currentTown(*g.s));path_to({pos.x,pos.y==1?2:4},Context::Arrival::Interact);g.moveNotBefore=lv_tick_get()+180;}break;}
    if(g.homeTown&&a==4){town_reaction(4);path_to({3,4},Context::Arrival::Interact);g.moveNotBefore=lv_tick_get()+180;break;}
    const Position destinations[]={{1,2},{5,2},{1,4},{5,4},{4,2},{4,4}};
    if(g.monsterDistrict&&a<4&&a!=2){g.townFocus=-1;break;}
    town_reaction(a);path_to(!g.homeTown&&!g.monsterDistrict&&a<4?town_object_approach(a):destinations[a],Context::Arrival::Interact);g.moveNotBefore=lv_tick_get()+180;break;
  }
  case Command::TownFurnitureTap:
    if(party_sleeping()||!g.homeRoom)break;
    g.townFocus=-1;path_to({a,b},Context::Arrival::Interact);break;
  case Command::TownTap:
    if(party_sleeping())break;
    if(g.homeTown&&!g.homeRoom){
      if(g.hearthArea){const auto p=hearth_return();if(a==p.x&&b==p.y){command(Command::HearthGate,0,0);break;}}
      else{bool gate=false;for(unsigned area=1;area<=3;++area){auto p=hw::hearthGate(area);if(a==p.x&&b==p.y){command(Command::HearthGate,area,0);gate=true;break;}}if(gate)break;}
    }
    if(winding_town()){const auto e=city_exit();g.townFocus=-1;g.moveNotBefore=0;path_to({a,b},!g.monsterDistrict&&a==e.x&&b==e.y?Context::Arrival::ExitTown:Context::Arrival::None);break;}
    g.townFocus=-1;g.moveNotBefore=0;path_to({a,b},!g.homeRoom&&!g.innRoom&&!g.monsterDistrict&&!g.hearthArea&&a==3&&b==6?Context::Arrival::ExitTown:Context::Arrival::None);
    break;
  case Command::CookbookSelect:
    if(!at_desk()||a<0||a>=static_cast<int>(hw::kHomeRecipeCount)||!(g.hooks.recipe_known?g.hooks.recipe_known(a):a<2)){cue(UiCue::Error);break;}g.recipeIndex=a;open(Panel::CookRecipe);break;
  case Command::RecipeSelect:
    if((!g.homeRoom&&!g.innRoom)||a<0||a>=static_cast<int>(hw::kHomeRecipeCount)||!recipe_ready(a)){cue(UiCue::Error);break;}g.recipeIndex=a;open(Panel::CookRecipe);break;
  case Command::CookConfirm:{
    if((!g.homeRoom&&!g.innRoom)||g.recipeIndex>=hw::kHomeRecipeCount||!g.hooks.cook_home){cue(UiCue::Error);break;}
    const auto result=g.hooks.cook_home(g.recipeIndex);if(result){g.historyCount=0;g.panel=Panel::HomeKitchen;g.body=nullptr;g.bodyScroll=0;g.dirty=true;cue(UiCue::KitchenDone);}hw_ui_notice("Kitchen",result.message);break;
  }
  case Command::ChestMode:g.chestDeposit=a!=0;g.bodyScroll=0;g.body=nullptr;g.dirty=true;break;
  case Command::ChestSelect:
    if((!g.homeRoom&&!g.innRoom)||a<0||a>=12){cue(UiCue::Error);break;}g.chestItem=a;g.chestQuantity=1;if(!chest_limit()){hw_ui_notice("Chest","There is no room for more of that supply.");break;}open(Panel::ChestAmount);break;
  case Command::ChestQty:
    if(!g.homeRoom&&!g.innRoom)break;
    g.chestQuantity=a==0?chest_limit():unsigned(std::max(1,std::min(int(chest_limit()),int(g.chestQuantity)+a)));g.dirty=true;break;
  case Command::ChestConfirm:{
    if((!g.homeRoom&&!g.innRoom)||!g.hooks.chest_transfer){cue(UiCue::Error);break;}
    const auto result=g.hooks.chest_transfer(g.chestItem,g.chestQuantity,g.chestDeposit);if(result){g.historyCount=0;g.panel=Panel::HomeChest;g.body=nullptr;g.bodyScroll=0;g.dirty=true;}hw_ui_notice("Chest",result.message);break;
  }
  case Command::StableService:
    if(!at_stable()||a<0||a>3){cue(UiCue::Error);break;}
    g.stableService=a;g.bodyScroll=0;g.body=nullptr;g.coldAfter=0;
    if(a==3){bool residentSleeping=false;for(unsigned i=0;i<g.s->monsterCount;++i)residentSleeping|=bool(g.s->monsters[i].hibernating)&&local_resident(i);if(!residentSleeping){open(Panel::ColdStable);break;}}
    open(Panel::StableSelect);break;
  case Command::StableChoose:{
    if(!at_stable()||a<0||a>=g.s->monsterCount||!local_resident(a)){cue(UiCue::Error);break;}
    const bool party=resident_in_party(a);char name[20];std::snprintf(name,sizeof(name),"%s",g.s->monsters[a].nickname);Result result{};
    if(g.stableService==0){
      if(party||g.s->monsters[a].hibernating){cue(UiCue::Error);break;}
      if(g.s->partyCount==kPartySize){g.stablePickup=g.s->monsters[a].id;open(Panel::StableSwap);break;}
      result=dispatch({ActionKind::SetParty,g.s->partyCount,static_cast<unsigned short>(a)});
    }else if(g.stableService==1){
      if(!party){cue(UiCue::Error);break;}unsigned slot=0;for(unsigned i=0;i<g.s->partyCount;++i)if(g.s->party[i]==a)slot=i;
      result=dispatch({ActionKind::SetParty,static_cast<unsigned short>(slot),kNoIndex});
    }else if(g.stableService==2){
      if(party||g.s->monsters[a].hibernating){cue(UiCue::Error);break;}
      result=g.hooks.archive_pet?g.hooks.archive_pet(a):dispatch({ActionKind::SetHibernation,static_cast<unsigned short>(a),1});
    }else result=dispatch({ActionKind::SetHibernation,static_cast<unsigned short>(a),0});
    if(!result){hw_ui_notice("Stable keeper",result.message);break;}
    g.historyCount=0;g.panel=Panel::StableKeeper;g.body=nullptr;g.bodyScroll=0;g.selected=g.s->party[0];g.dirty=true;
    char text[96];std::snprintf(text,sizeof(text),"%s %s",name,g.stableService==0?"is coming with you.":g.stableService==1?"will stay here.":g.stableService==2?"is safe in deep sleep.":"is out of deep sleep.");hw_ui_notice("Stable keeper",text);break;
  }
  case Command::StableSwapChoose:{
    unsigned incoming=0;while(incoming<g.s->monsterCount&&g.s->monsters[incoming].id!=g.stablePickup)++incoming;
    if(!at_stable()||a<0||a>=g.s->partyCount||incoming>=g.s->monsterCount||!local_resident(incoming)||resident_in_party(incoming)||g.s->monsters[incoming].hibernating){cue(UiCue::Error);break;}
    const auto result=dispatch({ActionKind::SetParty,static_cast<unsigned short>(a),static_cast<unsigned short>(incoming)});
    if(!result){hw_ui_notice("Stable keeper",result.message);break;}
    g.historyCount=0;g.panel=Panel::StableKeeper;g.body=nullptr;g.bodyScroll=0;g.selected=g.s->party[a];g.dirty=true;hw_ui_notice("Stable keeper","Your companions are ready. The other monster will stay here with me.");break;
  }

  case Command::TownTalk:
    talk();
    break;
  case Command::Restore:
    dispatch({ActionKind::RestoreTown});
    break;
  case Command::Challenge:
    if(!g.monsterDistrict||currentTown(*g.s)<0||!near(guardian_position(currentTown(*g.s)).x,guardian_position(currentTown(*g.s)).y)){cue(UiCue::Error);break;}
    if (dispatch({ActionKind::ChallengeGuardian})) close();
    break;
  case Command::TownInteract:
    interact();
    break;
  case Command::TownExit:{
    if(g.monsterDistrict){change_district();break;}
    const auto exit=winding_town()?city_exit():Position{3,6};
    if (near(exit.x,exit.y)) {
      if (dispatch({ActionKind::LeaveTown})) {
        g.homeTown = false;
        g.town = -1;
        close();
      }
    } else
      cue(UiCue::Error);
    break;}
  case Command::Party:
    if(!at_stable()){cue(UiCue::Error);break;}
    g.selected = a;
    open(Panel::Party);
    break;
  case Command::PartySlot:
    if(!at_stable()){cue(UiCue::Error);break;}
    dispatch({ActionKind::SetParty, static_cast<unsigned short>(a),
              static_cast<unsigned short>(g.selected)});
    open(Panel::Monster);
    break;
  case Command::PartyRemove:
    if(!at_stable()){cue(UiCue::Error);break;}
    dispatch({ActionKind::SetParty, static_cast<unsigned short>(a), kNoIndex});
    open(Panel::Monster);
    break;
  case Command::Hibernate:
    if(!at_stable()){cue(UiCue::Error);break;}
    if (b && g.hooks.archive_pet) {
      const auto result = g.hooks.archive_pet(static_cast<unsigned char>(a));
      hw_ui_result(result);
      if (result) {
        g.coldAfter = 0;
        if (g.s->partyCount)
          g.selected = g.s->party[0];
        open(Panel::ColdStable);
      } else
        cue(UiCue::Error);
    } else
      dispatch({ActionKind::SetHibernation, static_cast<unsigned short>(a),
                static_cast<unsigned short>(b)});
    break;
  case Command::CompatibilityOpen:
    g.parentA=a;
    open(Panel::CompatibilityList);
    break;
  case Command::CompatibilitySelect:
    if(a>=0&&static_cast<unsigned>(a)<g.s->monsterCount&&static_cast<unsigned>(a)!=g.parentA&&g.s->monsters[a].sex!=g.s->monsters[g.parentA].sex&&compatibility_score(g.parentA,a)>0){g.parentB=a;open(Panel::Pair);}
    break;
  case Command::PairChoose:
    g.choosingMate = false;
    g.parentA = a;
    open(Panel::PairChoose);
    break;
  case Command::Pair:
    if (a < 0 || !breed_choice(static_cast<unsigned>(a))) { cue(UiCue::Error); break; }
    if (!g.choosingMate) {
      g.parentA = a;
      g.choosingMate = true;
      g.bodyScroll = 0;
      g.body = nullptr;
      g.dirty = true;
    } else if (g.parentA < g.s->monsterCount && a != g.parentA &&
               g.s->monsters[a].sex != g.s->monsters[g.parentA].sex) {
      g.parentB = a;
      open(Panel::Pair);
    } else cue(UiCue::Error);
    break;
  case Command::Breed:
    g.spellMask = g.passiveMask = 0;g.breedGiftTier=0;
    g.previewParentA=g.previewParentB=0;open(Panel::BreedPreview);
    break;
  case Command::BreedProceed:
    if(g.panel!=Panel::BreedPreview||!breed_pair(g.parentA,g.parentB))break;
    g.previewParentA=g.s->monsters[g.parentA].id;g.previewParentB=g.s->monsters[g.parentB].id;open(Panel::Inheritance);break;
  case Command::JournalChapter:if(g.panel==Panel::Journal&&a>=0&&a<3){g.journalPage=a;g.bodyScroll=0;g.body=nullptr;g.dirty=true;}break;
  case Command::BagCategory:if(g.panel==Panel::Bag&&a>=0&&a<6){g.bagCategory=a;open(Panel::BagItems);}break;
  case Command::LinkQuestAccept:case Command::LinkLearnConfirm:case Command::LinkBuild:case Command::LinkLessonReplay:{
    if(!g.hooks.link_story)break;
    const unsigned action=c==Command::LinkQuestAccept?0:c==Command::LinkLearnConfirm?1:c==Command::LinkBuild?2:4;
    const auto result=g.hooks.link_story(action);if(!result){hw_ui_notice("Link project",result.message);break;}
    open(c==Command::LinkBuild||c==Command::LinkLessonReplay?Panel::LinkHowTo:Panel::LinkQuest);if(result.message[0])hw_ui_notice(c==Command::LinkLearnConfirm?"Mindlink learned":"Neri",result.message);break;
  }
  case Command::LinkLearnStart:if(hw::readyMindlinkTeacher(*g.s)>=0)open(Panel::LinkTeach);break;
  case Command::LinkLessonNext:if(g.hooks.link_story)g.hooks.link_story(3);g.dirty=true;break;
  case Command::ShrineTap:
    if(!party_sleeping()&&!g.homeTown&&!g.homeRoom&&g.s->world.inTown&&currentTown(*g.s)==2){g.townFocus=7;path_to(winding_town()?city_position(city_route().shrine.approach):Position{3,1},Context::Arrival::Interact);g.moveNotBefore=lv_tick_get()+100;}break;
  case Command::EggSelect:
    if(a>=0&&static_cast<unsigned>(a)<g.s->monsterCount&&isEgg(g.s->monsters[a])){g.selected=a;open(Panel::Egg);}break;
  case Command::EggBless:
    if(g.panel==Panel::Egg&&at_egg_shrine())open(Panel::EggBlessConfirm);
    break;
  case Command::EggBlessAccept:{
    if(g.panel!=Panel::EggBlessConfirm||!at_egg_shrine())break;
    const auto r=dispatch({ActionKind::BlessEgg,g.selected});close();open(Panel::Egg);hw_ui_notice("Egg blessing",r.message);break;
  }
  case Command::EggHatch:
    if(g.panel==Panel::Egg){const auto r=dispatch({ActionKind::HatchEgg,g.selected});if(r)close();else hw_ui_notice("Egg nursery",r.message);}break;
  case Command::Gift:cue(UiCue::Error);break;
  case Command::SpellToggle: {
    auto mask = g.spellMask ^ (1u << a);
    if (__builtin_popcount(mask) <= kInheritedSpellLimit)
      g.spellMask = mask;
    else
      cue(UiCue::Error);
    g.dirty = true;
    break;
  }
  case Command::PassiveToggle:
    g.passiveMask = g.passiveMask & (1u << a) ? 0 : 1u << a;
    g.dirty = true;
    break;
  case Command::BreedConfirm: {
    if(g.panel!=Panel::Inheritance||g.parentA>=g.s->monsterCount||g.parentB>=g.s->monsterCount||g.previewParentA!=g.s->monsters[g.parentA].id||g.previewParentB!=g.s->monsters[g.parentB].id){cue(UiCue::Error);break;}
    Inheritance inherit{};
    inherit.confirmed = true;inherit.giftTier=g.breedGiftTier;
    for (unsigned i = 0; i < kSpellCount; ++i)
      if (g.spellMask & (1u << i))
        inherit.spells[inherit.spellCount++] = i;
    for (unsigned i = 0; i < kPassiveCount; ++i)
      if (g.passiveMask & (1u << i))
        inherit.passives[inherit.passiveCount++] = i;
    auto r = g.hooks.breed ? g.hooks.breed(g.parentA, g.parentB, inherit)
                           : breed(*g.s, g.parentA, g.parentB, inherit);
    hw_ui_result(r);
    if (r) {
      close();
      if(!(r.events&Born))hw_ui_notice("Breeding",r.message);
    } else
      cue(UiCue::Error);
    break;
  }
  case Command::MapTown:
    g.travelTown = a;
    {
      const int cells[] = {13, 43, 65};
      g.travelCell = cells[a];
    }
    open(Panel::Travel);
    break;
  case Command::MapCheckpoint:
    g.travelTown = -1;
    g.travelCell = a;
    open(Panel::Travel);
    break;
  case Command::Zoom: {
    if(a>=0&&a<81&&!canEnterTile(*g.s,a%9,a/9)){hw_ui_notice("Travel",travel_block_reason(a%9,a/9));break;}
    const auto result = dispatch({ActionKind::Zoom, static_cast<unsigned short>(a)});
    if (result) {
      g.homeTown=g.homeRoom=false;g.town=-1;g.pathCount=g.pathCursor=0;
      g.overnightRest=g.sleepSceneActive=false;g.restFadeAt=0;close();
    }
    else hw_ui_notice("Wing", result.message);
    break;
  }
  case Command::MapScale:
    {const int old=g.mapScale;const int next=std::max(24,std::min(72,old+a));
      const int x=g.mapViewport?lv_obj_get_scroll_x(g.mapViewport):g.mapScrollX;
      const int y=g.mapViewport?lv_obj_get_scroll_y(g.mapViewport):g.mapScrollY;
      g.mapScrollX=std::max(0,std::min(9*next-W,(x+W/2)*next/old-W/2));
      g.mapScrollY=std::max(0,std::min(9*next-map_view_height(),(y+map_view_height()/2)*next/old-map_view_height()/2));
      g.mapScale=next;g.mapViewport=nullptr;}
    g.dirty = true;
    break;
  case Command::ClockChange: {
    int *values[] = {&g.clock, &g.bed, &g.wake};
    *values[a] = (*values[a] + b + 1440) % 1440;
    g.dirty = true;
    break;
  }
  case Command::ClockSave:
    if (g.bed == g.wake) {
      cue(UiCue::Error);
      break;
    }
    if (dispatch({ActionKind::SetSleepSchedule, static_cast<unsigned short>(g.bed),
                  static_cast<unsigned short>(g.wake)})) {
      if (g.hooks.set_clock)
        g.hooks.set_clock(g.clock / 60, g.clock % 60);
      close();
    }
    break;
  case Command::BirthdayOpen:
    open_birthday(false,a);
    break;
  case Command::BirthdayClose:
    if (g.birthdayAuto && g.hooks.acknowledge_birthday && !g.hooks.acknowledge_birthday()) {cue(UiCue::Error);break;}
    if (g.birthdayAuto)g.birthdayDismissed = true;
    if(g.hooks.player_settings)g.profileLoaded=g.hooks.player_settings(g.playerProfile);
    g.birthdayExport = false;
    if(g.historyCount&&g.history[g.historyCount-1].panel==g.birthdayReturn)--g.historyCount;
    g.panel=g.birthdayReturn;g.body=nullptr;g.bodyScroll=0;g.dirty=true;
    break;
  case Command::BirthdayShare:
    if (g.birthdayRenderOk && g.hooks.share_birthday_card) {
      const auto result = g.hooks.share_birthday_card();
      if (!result)
        cue(UiCue::Error);
    }
    break;
  case Command::BirthdayScroll:
    if (g.birthdayViewport && g.birthdayCanvas && !g.birthdayExport) {
      g.birthdayOffset = std::min<std::uint32_t>(g.birthdayHeight - std::min<unsigned>(g.birthdayHeight,lv_obj_get_height(g.birthdayViewport)),
                                                 static_cast<std::uint32_t>(std::max<std::int32_t>(
                                                     0, lv_obj_get_scroll_y(g.birthdayViewport))));
      g.birthdayRenderOk = draw_birthday_content(g.birthdayCanvas, g.birthdayOffset, false);
      if (g.birthdayShareButton && !g.birthdayRenderOk)
        lv_obj_add_state(g.birthdayShareButton, LV_STATE_DISABLED);
    }
    break;
  case Command::ResetGame:
    if(g.panel!=Panel::Settings)break;
    hw_ui_notice("Erase all data?","All monsters, progress, family history, birthday cards, player settings and saved Wi-Fi passwords will be lost. This cannot be undone.\n\nA: Erase all data\nB: Cancel");
    g.resetConfirm=true;
    break;
  case Command::GuideNorth:
    if(g.panel==Panel::HearthGuide&&g.homeTown&&!g.homeRoom&&dispatch({ActionKind::SetDirection,0}))open(Panel::Map);
    break;
  case Command::SetupStart:
    begin_setup();
    break;
  case Command::SetupCancel:
    if (g.setupReturning) {
      g.setupActive = false;
      forget_wifi_input();
      g.wifiSsid = g.wifiPassword = nullptr;
      open(Panel::Settings);
    }
    break;
  case Command::SetupEdit:
    begin_setup(static_cast<SetupStep>(a));g.setupSingle=true;break;
  case Command::SetupBack:
    g.setupError[0] = 0;
    if(g.setupSingle){g.setupActive=false;open(Panel::Settings);break;}
    if (g.setupStep == SetupStep::Wifi) {
      if (g.setupReturning) {
        g.setupActive = false;
        open(Panel::Settings);
      } else {
        g.setupActive = false;
        g.introShown = false;
        close();
      }
    } else {
      g.setupStep = static_cast<SetupStep>(static_cast<unsigned>(g.setupStep) - 1);
      g.dirty = true;
    }
    forget_wifi_input();
    g.wifiSsid = g.wifiPassword = nullptr;
    break;
  case Command::SetupNext: {
    auto &draft = g.setupDraft;
    g.setupError[0] = 0;
    if ((g.setupStep == SetupStep::Date || g.setupStep == SetupStep::Time || g.setupStep == SetupStep::Birthday ||
         g.setupStep == SetupStep::Ready) &&
        !preview_setup_clock()) {
      g.setupStep = SetupStep::Time;
      g.dirty = true;
      cue(UiCue::Error);
      break;
    }
    if (g.playerNameInput) {
      std::snprintf(draft.playerName, sizeof(draft.playerName), "%s",
                    lv_textarea_get_text(g.playerNameInput));
      g.playerNameInput = nullptr;
    }
    const auto reject = [&](SetupStep step, const char *message) {
      g.setupStep = step;
      std::snprintf(g.setupError, sizeof(g.setupError), "%s", message);
      g.dirty = true;
      cue(UiCue::Error);
    };
    if (g.setupStep == SetupStep::Name || g.setupStep == SetupStep::Ready) {
      char *first = draft.playerName;
      while (*first == ' ')
        ++first;
      std::size_t length = std::strlen(first);
      while (length && first[length - 1] == ' ')
        --length;
      std::memmove(draft.playerName, first, length);
      draft.playerName[length] = 0;
      if (!length || draft.avatar > 1) {
        reject(SetupStep::Name, "Choose a name for your adventure.");
        break;
      }
    }
    if (g.setupStep == SetupStep::Date || g.setupStep == SetupStep::Time || g.setupStep == SetupStep::Ready) {
      if (draft.year < 2000 || draft.year > 2099 || !draft.month || draft.month > 12 ||
          !draft.day || draft.day > month_days(draft.year, draft.month) || draft.hour > 23 ||
          draft.minute > 59) {
        reject(SetupStep::Time, "Choose a valid local date and time.");
        break;
      }
    }
    if ((g.setupStep == SetupStep::Sleep && g.setupSingle) || g.setupStep == SetupStep::Wake || g.setupStep == SetupStep::Ready) {
      if (draft.bedMinute >= 1440 || draft.wakeMinute >= 1440 ||
          draft.bedMinute == draft.wakeMinute) {
        reject(g.setupStep==SetupStep::Wake?SetupStep::Wake:SetupStep::Sleep, "Choose different bedtime and wake times.");
        break;
      }
    }
    if (g.setupStep == SetupStep::Birthday || g.setupStep == SetupStep::Ready) {
      if ((draft.birthdayMonth || draft.birthdayDay) &&
          (!draft.birthdayMonth || draft.birthdayMonth > 12 || !draft.birthdayDay ||
           draft.birthdayDay > month_days(2000, draft.birthdayMonth))) {
        reject(SetupStep::Birthday, "Choose a valid month and day, or use the setup date.");
        break;
      }
    }
    if (g.setupStep != SetupStep::Ready && !g.setupSingle) {
      g.setupStep = static_cast<SetupStep>(static_cast<unsigned>(g.setupStep) + 1);
      forget_wifi_input();
      g.wifiSsid = g.wifiPassword = nullptr;
      g.dirty = true;
      break;
    }
    if (!g.setupLoaded || !g.hooks.save_player_settings) {
      reject(SetupStep::Ready, "Settings unavailable. Please try again.");
      break;
    }
    const auto result = g.hooks.save_player_settings(draft, !g.setupReturning);
    hw_ui_result(result);
    if (!result || (!g.setupReturning && !g.s->settings.setupComplete)) {
      reject(SetupStep::Ready,
             *result.message ? result.message : "Could not save settings. Try again.");
      break;
    }
    g.setupActive = false;
    if (g.hooks.player_settings)
      g.profileLoaded = g.hooks.player_settings(g.playerProfile);
    forget_wifi_input();
    if (g.setupReturning)
      open(Panel::Settings);
    else{
      close();if(atHome(*g.s)){g.homeTown=g.homeRoom=true;g.player={3,5};g.followers[0]={2,5};g.followers[1]={1,5};g.followers[2]={2,4};g.town=-2;}
    }
    break;
  }
  case Command::SetupAdjust: {
    auto &d = g.setupDraft;
    g.setupError[0] = 0;
    const auto wrap = [](int value, int low, int high, int delta) {
      const int count = high - low + 1;
      if (count <= 0)
        return low;
      return low + ((value - low + delta) % count + count) % count;
    };
    switch (static_cast<SetupField>(a)) {
    case SetupField::Hour:case SetupField::Minute:case SetupField::Period:
    case SetupField::BedHour:case SetupField::BedMinute:case SetupField::BedPeriod:
    case SetupField::WakeHour:case SetupField::WakeMinute:case SetupField::WakePeriod:{
      const auto field=static_cast<SetupField>(a);
      const bool bed=field==SetupField::BedHour||field==SetupField::BedMinute||field==SetupField::BedPeriod;
      const bool wake=field==SetupField::WakeHour||field==SetupField::WakeMinute||field==SetupField::WakePeriod;
      unsigned total=bed?d.bedMinute:wake?d.wakeMinute:d.hour*60+d.minute;
      int h=total/60,m=total%60;
      if(field==SetupField::Period||field==SetupField::BedPeriod||field==SetupField::WakePeriod)h=(h+12)%24;
      else if(field==SetupField::Minute||field==SetupField::BedMinute||field==SetupField::WakeMinute)m=wrap(m,0,59,b);
      else h=(h/12)*12+wrap(h%12,0,11,b);
      total=h*60+m;
      if(bed)d.bedMinute=total;else if(wake)d.wakeMinute=total;else{d.hour=h;d.minute=m;d.applyDateTime=true;}
      break;
    }
    case SetupField::Year:
      d.year = wrap(d.year, 2000, 2099, b);
      d.applyDateTime = true;
      break;
    case SetupField::Month:
      d.month = wrap(d.month, 1, 12, b);
      d.applyDateTime = true;
      break;
    case SetupField::Day:
      d.day = wrap(d.day, 1, month_days(d.year, d.month), b);
      d.applyDateTime = true;
      break;
    case SetupField::Clock: {
      const int minute = wrap(d.hour * 60 + d.minute, 0, 1439, b);
      d.hour = minute / 60;
      d.minute = minute % 60;
      d.applyDateTime = true;
      break;
    }
    case SetupField::Zone: {
      const unsigned count = g.hooks.time_zone_count ? g.hooks.time_zone_count() : 0;
      if (count) {
        d.timeZone = wrap(d.timeZone, 0, count - 1, b);
        preview_setup_clock();
      }
      break;
    }
    case SetupField::Bed:
      d.bedMinute = wrap(d.bedMinute, 0, 1439, b);
      break;
    case SetupField::Wake:
      d.wakeMinute = wrap(d.wakeMinute, 0, 1439, b);
      break;
    case SetupField::BirthdayMonth:
    case SetupField::BirthdayDay:
      if (!d.birthdayMonth || !d.birthdayDay) {
        d.birthdayMonth = d.month;
        d.birthdayDay = d.day;
      }
      if (static_cast<SetupField>(a) == SetupField::BirthdayMonth)
        d.birthdayMonth = wrap(d.birthdayMonth, 1, 12, b);
      else
        d.birthdayDay = wrap(d.birthdayDay, 1, month_days(2000, d.birthdayMonth), b);
      d.birthdayDay = std::min<unsigned>(d.birthdayDay, month_days(2000, d.birthdayMonth));
      break;
    }
    if (d.month && d.month <= 12)
      d.day = std::min<unsigned>(d.day, month_days(d.year, d.month));
    g.dirty = true;
    break;
  }
  case Command::SetupAvatar:
    g.setupDraft.avatar = a == 1 ? 1 : 0;
    if(g.setupActive&&!g.setupSingle)g.setupStep=SetupStep::Name;
    g.dirty = true;
    break;
  case Command::SetupDst:
    g.setupDraft.automaticDst = !g.setupDraft.automaticDst;
    g.setupError[0] = 0;
    preview_setup_clock();
    g.dirty = true;
    break;
  case Command::SetupSound:
    g.setupDraft.soundEnabled = !g.setupDraft.soundEnabled;
    g.dirty = true;
    break;
  case Command::SetupBirthdayDefault:
    g.setupDraft.birthdayMonth = g.setupDraft.birthdayDay = 0;
    g.dirty = true;
    break;
  case Command::WifiScan:
    capture_wifi_input();g.wifiError[0]=0;g.wifiSavedView=false;g.wifiPicking=true;g.wifiPage=0;
    if(g.hooks.wifi_scan)g.hooks.wifi_scan();
    g.dirty=true;break;
  case Command::WifiManual:
    g.wifiPicking=false;g.wifiChosen=false;g.wifiUseManual=true;g.wifiView=0;g.wifiSecured=false;g.wifiError[0]=0;
    if(g.hooks.wifi_status){g.wifiTyping=true;g.wifiEditingPassword=false;g.wifiHidden=true;g.wifiName[0]=g.wifiSecret[0]=0;}g.dirty=true;break;
  case Command::WifiChoose:
    if(a>=0 && a<g.wifiScan.count){
      g.wifiUseManual=false;g.wifiHidden=false;g.wifiSecured=g.wifiScan.rows[a].secured;g.wifiError[0]=0;
      std::snprintf(g.wifiName,sizeof(g.wifiName),"%s",g.wifiScan.rows[a].ssid);
      std::memset(g.wifiSecret,0,sizeof(g.wifiSecret));g.wifiEditingPassword=true;
      g.wifiPicking=false;g.wifiChosen=true;g.wifiTyping=true;g.dirty=true;
      if(g.hooks.wifi_saved_networks&&g.hooks.wifi_connect_saved){const int saved=wifi_saved_index(g.wifiName);if(saved>=0){if(g.hooks.wifi_connect_saved(unsigned(saved))){g.wifiChosen=g.wifiTyping=false;g.wifiSubmitted=true;g.wifiView=0;}else wifi_input_reject("Request busy. Password kept. Try again.");}}
      const char* saved=g.hooks.wifi_saved_ssid?g.hooks.wifi_saved_ssid():"";
      if(!g.hooks.wifi_status&&saved&&*saved&&!std::strcmp(saved,g.wifiName)&&g.hooks.wifi_reconnect){
        g.hooks.wifi_reconnect();g.wifiChosen=g.wifiTyping=false;g.wifiSubmitted=true;
      }
    }
    break;
  case Command::WifiReconnect:
    if(!g.hooks.wifi_reconnect||!g.hooks.wifi_reconnect())cue(UiCue::Error);
    else g.wifiSubmitted=true;
    g.dirty=true;break;
  case Command::WifiToggle:
    if(g.hooks.wifi_status&&g.hooks.wifi_set_enabled&&!g.hooks.wifi_set_enabled(!g.hooks.wifi_status().enabled))cue(UiCue::Error);
    g.dirty=true;break;
  case Command::WifiSaved:g.wifiView=1;g.wifiPage=0;g.wifiPicking=g.wifiTyping=g.wifiChosen=g.wifiUseManual=false;g.dirty=true;break;
  case Command::WifiSavedSelect:g.wifiSelected=a;g.wifiView=2;g.dirty=true;break;
  case Command::WifiSavedConnect:if(g.hooks.wifi_connect_saved&&!g.hooks.wifi_connect_saved(g.wifiSelected))cue(UiCue::Error);g.wifiView=0;g.dirty=true;break;
  case Command::WifiSavedPrefer:if(g.hooks.wifi_prefer_saved&&!g.hooks.wifi_prefer_saved(g.wifiSelected))cue(UiCue::Error);g.dirty=true;break;
  case Command::WifiSavedForget:g.wifiView=3;g.dirty=true;break;
  case Command::WifiForgetConfirm:if(g.hooks.wifi_forget_saved&&!g.hooks.wifi_forget_saved(g.wifiSelected))cue(UiCue::Error);g.wifiView=1;g.dirty=true;break;
  case Command::WifiPage:wifi_swipe(a<0?LV_DIR_RIGHT:LV_DIR_LEFT);break;
  case Command::WifiPasswordEdit:{
    if(g.hooks.wifi_status&&g.wifiView==2&&g.wifiSelected<g.wifiSaved.count){const auto& row=g.wifiSaved.rows[g.wifiSelected];std::snprintf(g.wifiName,sizeof(g.wifiName),"%s",row.ssid);g.wifiHidden=row.hidden;g.wifiSecured=row.secured;g.wifiSecret[0]=g.wifiError[0]=0;g.wifiUseManual=false;g.wifiChosen=g.wifiTyping=g.wifiEditingPassword=true;g.wifiSavedView=false;g.dirty=true;break;}
    const char* saved=g.hooks.wifi_saved_ssid?g.hooks.wifi_saved_ssid():"";
    if(!saved||!*saved)break;
    std::snprintf(g.wifiName,sizeof(g.wifiName),"%s",saved);std::memset(g.wifiSecret,0,sizeof(g.wifiSecret));
    g.wifiSecured=true;g.wifiError[0]=0;
    g.wifiChosen=g.wifiTyping=g.wifiEditingPassword=true;g.wifiSavedView=false;g.dirty=true;break;
  }
  case Command::WifiConnect:
    if (g.hooks.wifi_setup_available && (g.hooks.wifi_save_network||g.hooks.wifi_join||g.hooks.wifi_connect) && g.wifiPassword &&
        (g.wifiChosen?g.wifiName[0]:(g.wifiSsid&&*lv_textarea_get_text(g.wifiSsid)))) {
      capture_wifi_input();
      const int savedIndex=wifi_saved_index(g.wifiName);
      const char* legacySaved=g.hooks.wifi_saved_ssid?g.hooks.wifi_saved_ssid():"";
      const bool existing=savedIndex>=0||(legacySaved&&*legacySaved&&!std::strcmp(legacySaved,g.wifiName));
      if(const auto* error=hw::wifiInputPasswordError(g.wifiSecret,g.wifiSecured&&!existing)){wifi_input_reject(error);break;}
      g.wifiError[0]=0;
      if(!g.wifiSecret[0]&&savedIndex>=0&&g.hooks.wifi_connect_saved){if(!g.hooks.wifi_connect_saved(unsigned(savedIndex))){wifi_input_reject("Request busy. Password kept. Try again.");break;}}
      else if(!g.wifiSecret[0]&&existing&&g.hooks.wifi_reconnect){if(!g.hooks.wifi_reconnect()){wifi_input_reject("Request busy. Password kept. Try again.");break;}}
      else if(g.hooks.wifi_save_network){if(!g.hooks.wifi_save_network(g.wifiName,g.wifiSecret,g.wifiHidden,true)){wifi_input_reject("Request busy. Password kept. Try again.");break;}}
      else if(g.hooks.wifi_join){if(!g.hooks.wifi_join(g.wifiName,g.wifiSecret)){wifi_input_reject("Request busy. Password kept. Try again.");break;}}
      else g.hooks.wifi_connect(g.wifiName, g.wifiSecret);
      g.wifiSubmitted = true;
      g.wifiTyping=false;
      if(g.hooks.wifi_status){g.wifiChosen=g.wifiUseManual=false;g.wifiView=0;std::memset(g.wifiSecret,0,sizeof(g.wifiSecret));g.wifiSsid=g.wifiPassword=nullptr;}
      const char* saved=g.hooks.wifi_saved_ssid?g.hooks.wifi_saved_ssid():"";
      if(saved&&*saved&&!std::strcmp(saved,g.wifiName)){g.wifiChosen=false;std::memset(g.wifiSecret,0,sizeof(g.wifiSecret));g.wifiSsid=g.wifiPassword=nullptr;}
      g.dirty=true;
      update_wifi_status();
    } else
      cue(UiCue::Error);
    break;
  case Command::WifiBack:
    g.wifiError[0]=0;
    if(g.hooks.wifi_status&&(g.wifiView||g.wifiPicking||g.wifiChosen||g.wifiTyping||g.wifiUseManual)){
      capture_wifi_input();g.wifiSsid=g.wifiPassword=nullptr;g.wifiTyping=g.wifiChosen=g.wifiUseManual=g.wifiPicking=false;
      if(g.wifiView==3)g.wifiView=2;else if(g.wifiView==2)g.wifiView=1;else g.wifiView=0;g.dirty=true;break;
    }
    forget_wifi_input();
    // Do not copy cleared fields back during the next redraw.
    g.wifiSsid = g.wifiPassword = nullptr;
    open(Panel::Settings);
    break;
  case Command::ArtworkRepair:
    if(g.hooks.repair_artwork&&!g.hooks.repair_artwork())cue(UiCue::Error);
    g.dirty=true;break;
  case Command::UpdateStorage:
    if(g.hooks.update_select_sd&&(!g.hooks.update_storage_allowed||g.hooks.update_storage_allowed(a!=0))){g.hooks.update_select_sd(a!=0);}
    g.dirty=true;break;
  case Command::UpdateCheck:
    if (g.hooks.check_updates)
      g.hooks.check_updates();
    g.dirty = true;
    break;
  case Command::UpdateInstall:
    if (g.hooks.install_update)
      g.hooks.install_update();
    g.dirty = true;
    break;
  case Command::Sound:
    dispatch({ActionKind::SetSound, static_cast<unsigned short>(!g.s->settings.soundEnabled)});
    break;
  case Command::Nearby:
    if(!(g.hooks.link_owned&&g.hooks.link_owned())&&!g.developerNearby)break;
    if(g.hooks.nearby_enabled&&g.hooks.nearby_enabled())end_link_session();else start_link_session();
    break;
  case Command::ShopMode:
    if(g.panel!=Panel::Shop)break;
    g.shopSelling=!g.shopSelling;g.bodyScroll=0;if(g.body)lv_obj_scroll_to_y(g.body,0,LV_ANIM_OFF);g.dirty=true;break;
  case Command::ShopSell:
    if(g.panel!=Panel::Shop||!g.shopSelling||a<0||!bag_count(a)||!hw::shopSellPrice(a))break;
    g.shopItem=a;g.shopQuantity=1;open(Panel::ShopAmount);break;
  case Command::ShopBuy:
    if(a<0||!ui_shop_offer(a).available)break;
    g.shopItem=a;g.shopQuantity=1;open(Panel::ShopAmount);break;
  case Command::ShopQuantity:{const auto limit=ui_shop_limit(g.shopItem);if(!limit)break;g.shopQuantity=a==0?limit:std::min(limit,unsigned(std::max(1,int(g.shopQuantity)+a)));if(g.quantityLabel&&g.totalLabel){char text[100];std::snprintf(text,sizeof(text),"How many?  %u",g.shopQuantity);lv_label_set_text(g.quantityLabel,text);const auto offer=g.shopSelling?ShopOffer{bag_name(g.shopItem),std::uint16_t(hw::shopSellPrice(g.shopItem)),true}:ui_shop_offer(g.shopItem);std::snprintf(text,sizeof(text),"%u G each   Total %u G",offer.price,offer.price*g.shopQuantity);lv_label_set_text(g.totalLabel,text);}else g.dirty=true;break;}
  case Command::ShopConfirm:{if(g.panel!=Panel::ShopAmount||!ui_shop_limit(g.shopItem))break;const unsigned item=g.shopItem;if(g.shopSelling){if(!g.hooks.shop_sell){hw_ui_notice("Shop","Selling is unavailable.");break;}const auto r=g.hooks.shop_sell(item,g.shopQuantity);hw_ui_result(r);if(r){g.panel=Panel::Shop;g.historyCount=0;g.body=nullptr;g.bodyScroll=0;g.dirty=true;hw_ui_notice("Sold",r.message);}else hw_ui_notice("Shop",r.message);break;}if(item>=200&&item<200+hw::kCatalogItems){if(g.hooks.catalog_buy){const auto r=g.hooks.catalog_buy(item-200,g.shopQuantity);hw_ui_result(r);if(r){g.panel=Panel::Shop;g.historyCount=0;g.body=nullptr;g.bodyScroll=0;g.dirty=true;}else hw_ui_notice("Shop",r.message);}break;}if(item>=102&&item<=104){if(g.hooks.buy_bond_gift){const auto r=g.hooks.buy_bond_gift(item-100,g.shopQuantity);if(r){g.panel=Panel::Shop;g.historyCount=0;g.body=nullptr;g.dirty=true;}else hw_ui_notice("Shop",r.message);}break;}const auto action=item==0?ActionKind::BuyFood:item==4?ActionKind::BuyMedicine:item==5?ActionKind::BuyEther:item==6?ActionKind::BuyGift:item==7?ActionKind::BuyRevival:item==8?ActionKind::BuyWing:ActionKind::BuyTreat;
    const auto r=dispatch({action,static_cast<unsigned short>(item>=1&&item<=3?item-1:0),static_cast<unsigned short>(g.shopQuantity)});if(r){g.panel=Panel::Shop;g.historyCount=0;g.body=nullptr;g.bodyScroll=0;g.dirty=true;cue(UiCue::Discovery);}else hw_ui_notice("Shop",r.message);break;}
  case Command::EncounterPause:
    if(g.panel==Panel::Event&&g.s->event.type!=EncounterType::None&&g.s->interactUntilSecond){const auto result=dispatch({ActionKind::EngageEvent});if(!result)hw_ui_notice("Encounter",result.message);}break;
  case Command::TravelerAccept:{
    if(g.s->event.type!=EncounterType::Clue)break;
    const unsigned who=g.s->event.detail%5;
    if(who==3||who==0||who==4){const auto result=dispatch({ActionKind::EngageEvent});if(!result){hw_ui_notice("Encounter",result.message);break;}if(who==3)open(Panel::LarkMap);else{g.travelerAt=lv_tick_get();g.travelerEventId=g.s->event.id;g.travelerCompleting=false;open(Panel::TravelerShow);}}
    else {command(Command::InteractEvent,0,0);}
    break;
  }
  case Command::LarkPick:
    if(g.panel!=Panel::LarkMap||a<0||a>=81)break;
    if(!canEnterTile(*g.s,a%9,a/9)){hw_ui_notice("Travel",travel_block_reason(a%9,a/9));break;}if(unsigned(a)==g.s->world.y*9+g.s->world.x){cue(UiCue::Error);break;}g.larkDestination=a;open(Panel::LarkConfirm);break;
  case Command::LarkConfirm:{if(g.panel!=Panel::LarkConfirm)break;const auto r=dispatch({ActionKind::LarkTravel,static_cast<unsigned short>(g.larkDestination)});if(r){g.homeTown=g.homeRoom=g.innRoom=false;g.town=-1;close();hw_ui_notice("Lark",r.message);}else hw_ui_notice("Lark",r.message);break;}
  case Command::DexInspect:
    if(a>=0&&a<int(kSpeciesCount)&&g.s->catalog[a]&&at_desk()){g.inspectedSpecies=a;open(Panel::DexEntry);}break;
  case Command::SkillInspect:
    if(a>=0&&a<int(kSpellCount+kPassiveCount+5)){if(a<int(kSpellCount)&&selected()&&(selected()->pendingSpells&(1u<<a)))dispatch({ActionKind::DeclineSpell,g.selected,static_cast<unsigned short>(a)});if(a>=int(kSpellCount+kPassiveCount)&&(!selected()||!speciesTravelSkills(selected()->species)||(a>int(kSpellCount+kPassiveCount)&&!(speciesTravelSkills(selected()->species)&(1u<<(a-kSpellCount-kPassiveCount-1))))))break;g.inspectedSkill=a;open(Panel::SkillDetail);}break;
  case Command::RideToggle:{
    const auto* m=selected();if(!m||any_battle())break;
    const bool riding=preferred_ride()==m->id||current_ride()==g.selected;
    if((riding&&must_keep_riding())||(!riding&&ride_unavailable(g.selected))||!g.hooks.set_ride_monster){cue(UiCue::Error);break;}
    const auto result=g.hooks.set_ride_monster(riding?0:m->id);hw_ui_result(result);
    if(result){close();g.walkingUntil=lv_tick_get()+1500;}else hw_ui_notice("Ride",result.message);
    break;
  }
  case Command::LearnSpell:
    g.pendingSpell=a;if(selected()&&selected()->activeCount>kEquippedSpellLimit)open(Panel::Abilities);else open(Panel::SpellDecision);break;
  case Command::SpellKeep:
    if(const auto* m=selected()){if(m->activeCount>=kEquippedSpellLimit)open(Panel::ReplaceSpell);else if(dispatch({ActionKind::LearnSpell,g.selected,g.pendingSpell,kNoIndex})){g.historyCount=0;g.panel=Panel::Abilities;g.body=nullptr;g.bodyScroll=0;g.dirty=true;}}break;
  case Command::SpellDump:
    if(selected()&&(!(selected()->pendingSpells&(1u<<g.pendingSpell))||dispatch({ActionKind::DeclineSpell,g.selected,g.pendingSpell}))){g.historyCount=0;g.panel=Panel::Abilities;g.body=nullptr;g.bodyScroll=0;g.dirty=true;}break;
  case Command::ReplaceSpell:
    if(dispatch({ActionKind::LearnSpell,g.selected,g.pendingSpell,static_cast<unsigned short>(a)})){g.historyCount=0;g.panel=Panel::Abilities;g.body=nullptr;g.bodyScroll=0;g.dirty=true;}break;
  case Command::LoadoutToggle:{const auto next=g.loadoutMask^(1u<<a);if(__builtin_popcount(next)<=kEquippedSpellLimit){g.loadoutMask=next;g.dirty=true;}else cue(UiCue::Error);break;}
  case Command::LoadoutSave:
    if(dispatch({ActionKind::SelectSpellLoadout,g.selected,static_cast<unsigned short>(g.loadoutMask),static_cast<unsigned short>(g.loadoutMask>>16)})){g.loadoutId=0;g.dirty=true;}break;
  case Command::InteractEvent:{
    if(g.panel==Panel::TravelerShow){finish_traveler();break;}
    const auto r=dispatch({ActionKind::InteractEvent});close();
    if(r)hw_ui_notice("On the trail",r.message);
    break;
  }
  case Command::AcceptQuest:
    dispatch({ActionKind::AcceptQuest, static_cast<unsigned short>(a)});
    break;
  case Command::ClaimQuest:{
    const auto claimed=dispatch({ActionKind::ClaimQuest,static_cast<unsigned short>(a)});
    if(claimed&&a>=0&&a<3){char message[96];std::snprintf(message,sizeof(message),"Received %u gold and %u Food.",kQuests[a].goldReward,kQuests[a].foodReward);hw_ui_notice("Reward claimed",message);}
    break;
  }
  case Command::ArenaSelect:
    if(g.panel==Panel::Arena&&currentTown(*g.s)==0&&g.monsterDistrict&&a>=0&&a<3&&g.s->world.guardianDefeated[0]&&arenaCupUnlocked(*g.s,a)){g.arenaCup=a;g.arenaDetails=true;g.dirty=true;}break;
  case Command::Arena:{
    if(g.panel!=Panel::Arena||!g.monsterDistrict||!g.s->world.inTown)break;
    const auto result=dispatch({ActionKind::Arena,static_cast<std::uint16_t>(g.arenaCup)});if(result)close();else hw_ui_notice("Arena",result.message);
    break;
  }
  case Command::BattleChoose:{
    Result chosen{};
    if(g.s->battle.phase==BattlePhase::Waiting&&!needsReplacement(*g.s))chosen=dispatch({ActionKind::ChooseCommands});
    else if(needsReplacement(*g.s))chosen=dispatch({ActionKind::SelectReplacement,static_cast<unsigned short>(a)});
    if(!chosen){hw_ui_notice("Battle",chosen.message);break;}
    g.actor=activeBattleSlot(*g.s);close();break;
  }
  case Command::BattleAuto:if(dispatch({ActionKind::AutoBattle}))close();break;
  case Command::BattleAttack:
    dispatch({ActionKind::Attack, g.actor});
    next_actor();
    break;
  case Command::BattleSpell:
    dispatch({ActionKind::CastSpell, g.actor, static_cast<unsigned short>(a)});
    next_actor();
    close();
    break;
  case Command::BattleItem:
    if(a>=100){if(a==107&&g.hooks.catalog_use){const auto r=g.hooks.catalog_use(7,255);hw_ui_result(r);if(r){next_actor();close();}else hw_ui_notice("Item",r.message);}else{g.pendingItem=a;open(Panel::Targets);}break;}
    if (a < 3) {
      dispatch({ActionKind::BattleTreat, static_cast<unsigned short>(a), g.actor});
      next_actor();
      close();
    } else {
      g.pendingItem = a;
      open(Panel::Targets);
    }
    break;
  case Command::BattleTarget:
    if(a<0||battle_item_fit(g.pendingItem,a)<0){cue(UiCue::Error);break;}
    if(g.pendingItem>=100){if(g.hooks.catalog_use){const auto r=g.hooks.catalog_use(g.pendingItem-100,g.s->party[a]);hw_ui_result(r);if(r){next_actor();close();}else hw_ui_notice("Item",r.message);}break;}
    dispatch({g.pendingItem == 5 ? ActionKind::BattleRevival : g.pendingItem == 3 ? ActionKind::BattleMedicine : ActionKind::BattleEther, g.actor,
              static_cast<unsigned short>(a)});
    next_actor();
    close();
    break;
  case Command::BattleRun:
    if(g.panel!=Panel::None)break;
    dispatch({ActionKind::Run});
    close();
    break;
  case Command::WakeParty:
    g.overnightRest=false;g.restFadeAt=0;g.sleepSceneActive=false;
    for (unsigned i = 0; i < g.s->partyCount; ++i)
      if (g.s->monsters[g.s->party[i]].sleeping)
        dispatch({ActionKind::Wake, g.s->party[i]});
    close();
    break;
  case Command::Recruit:{
    const bool guardian=g.s->battle.guardian;const char* foodClue=guardianFoodClue(*g.s);
    const auto r=dispatch({ActionKind::Recruit});close();
    if(r&&guardian&&!(r.events&Recruited))hw_ui_notice("The guardian",foodClue);
    break;
  }
  case Command::AckRecruit:{
    const bool egg=g.s->pendingRecruitId&&pending_recruit()>=0&&isEgg(g.s->monsters[pending_recruit()]);
    const auto result=dispatch({ActionKind::AckRecruit});
    if(!result){std::snprintf(g.goodbyeError,sizeof(g.goodbyeError),"%s",result.message[0]?result.message:"Could not save. Tap Try again.");g.goodbyeReady=true;g.dirty=true;break;}
    g.goodbyeId=0;g.goodbyeStart=0;g.goodbyeReady=false;g.goodbyeError[0]=0;
    g.selected = g.s->partyCount ? g.s->party[0] : 0;
    close();if(egg)open(Panel::Eggs);
    break;
  }
  case Command::Decline:{
    const bool guardian=g.s->battle.guardian&&g.s->battle.phase==BattlePhase::Won;const char* foodClue=guardianFoodClue(*g.s);
    const auto r=dispatch({ActionKind::DeclineRecruit});close();
    if(r&&guardian)hw_ui_notice("The guardian",foodClue);
    break;
  }
  case Command::PetTap:
    if(a<0||static_cast<unsigned>(a)>=g.s->monsterCount||any_battle())break;
    {bool member=false;for(unsigned slot=0;slot<g.s->partyCount;++slot)member|=g.s->party[slot]==a;if(!member)break;}
    if(!g.s->monsters[a].hp||g.s->monsters[a].sleeping||g.s->monsters[a].hibernating){g.selected=a;command(Command::PetMenu,0,0);break;}
    if(!any_battle()&&(!g.s->world.inTown&&!g.homeTown)){
      for(unsigned slot=0;slot<g.s->partyCount;++slot)if(g.s->party[slot]==a&&slot!=featuredPartySlot(*g.s)){
        g.previousFeaturedSlot=featuredPartySlot(*g.s);g.featureTransitionUntil=lv_tick_get()+430;
        dispatch({ActionKind::SelectFeatured,static_cast<unsigned short>(slot)});
      }
    }
    g.selected = a;
    g.jiggleUntil = lv_tick_get() + 700;
    dispatch({ActionKind::PetTap, static_cast<unsigned short>(a)});
    {const auto mood=companion_mood(a);
     hw_ui_pet_reaction(static_cast<UiPetExpression>(mood),a);
     cue(static_cast<UiCue>(13+static_cast<unsigned>(mood)),g.s->monsters[a].species);}
    command(Command::PetMenu,0,0);
    break;
  case Command::GameStart:
    if(!selected()||!selected()->hp||selected()->sleeping||selected()->hibernating){hw_ui_notice("Play","Your companion needs to be awake and healthy enough to play.");break;}
    if(selected()){g.gameCareBase=care_values(*selected());g.gameCareGoal=play_goal(*selected());g.carePreview=true;g.careTween.begin(selected()->id,lv_tick_get(),0,g.gameCareBase,g.gameCareBase);}
    g.gameScore = g.gameAttempts = 0;
    g.berryX = 34 + (lv_tick_get() % 220);
    g.berryY = 104;
    g.gameFrame = lv_tick_get();
    g.memoryFirst = g.memorySecond = -1;
    g.memoryMatched = 0;
    g.gameHideAt = 0;
    for (int i = 0; i < 8; ++i)
      g.memoryCards[i] = i % 4;
    for (int i = 7; i > 0; --i) {
      int j = (lv_tick_get() / 7 + i * 13) % (i + 1);
      std::swap(g.memoryCards[i], g.memoryCards[j]);
    }
    open(a ? Panel::Memory : Panel::Berry);
    break;
  case Command::GameCatch:
    if (g.panel != Panel::Berry)
      break;
    ++g.gameScore;game_care_progress(g.gameScore,3);
    ++g.gameAttempts;
    if (g.gameScore >= 3) {
      dispatch({ActionKind::Play, g.selected});
      finish_pet_game(Panel::Care);
      cue(UiCue::Happy, g.s->monsters[g.selected].species);
    } else {
      g.berryY = 104;
      g.berryX = 34 + ((lv_tick_get() + g.gameAttempts * 41) % 220);
      g.dirty = true;
    }
    break;
  case Command::GameCard:
    if (g.panel != Panel::Memory || g.gameHideAt || (g.memoryMatched & (1u << a)) ||
        g.memoryFirst == a)
      break;
    if (g.memoryFirst < 0)
      g.memoryFirst = a;
    else {
      g.memorySecond = a;
      if (g.memoryCards[g.memoryFirst] == g.memoryCards[a]) {
        g.memoryMatched |= (1u << g.memoryFirst) | (1u << a);
        g.memoryFirst = g.memorySecond = -1;
        ++g.gameScore;game_care_progress(g.gameScore,4);
        if (g.gameScore >= 4) {
          dispatch({ActionKind::Play, g.selected});
          finish_pet_game(Panel::Care);
          cue(UiCue::Happy, g.s->monsters[g.selected].species);
        }
      } else
        g.gameHideAt = lv_tick_get() + 750;
    }
    g.dirty = true;
    break;
  case Command::TestSteps:
    if (g.hooks.add_test_steps)
      g.hooks.add_test_steps(a);
    g.dirty = true;
    break;
  default:
    break;
  }
}
} // namespace

void hw_ui_init(State *state, UiHooks hooks) {
  stop_bond_time_animation();
  if(g.linkSessionActive)end_link_session();
  auto *previous = g.root ? lv_obj_get_screen(g.root) : nullptr;
  static_assert(std::is_trivially_destructible<Context>::value, "Review context resource cleanup before changing initialization.");
  ::new (static_cast<void *>(&g)) Context{}; // No large stack temporary on the MCU.
  g.s = state;
  for(auto* input=lv_indev_get_next(nullptr);input;input=lv_indev_get_next(input))if(lv_indev_get_type(input)==LV_INDEV_TYPE_POINTER){if(auto* timer=lv_indev_get_read_timer(input))lv_timer_set_period(timer,10);lv_indev_set_scroll_limit(input,20);input->gesture_limit=32;input->gesture_min_velocity=0;}
  if(state&&state->world.inTown&&(innSecondsRemaining(*state)||innOvernightResting(*state))){g.innRoom=true;g.houseReturn={5,3};}
  if(state&&state->settings.setupComplete&&atHome(*state)&&state->world.inTown){g.homeTown=g.homeRoom=true;g.player={3,5};g.followers[0]={2,5};g.followers[1]={1,5};g.followers[2]={2,4};g.town=-2;}
  if(state&&state->partyCount)g.selected=state->party[featuredPartySlot(*state)];
  g.hooks = hooks;g.titleDismissed=!hooks.show_title;
  if(state){for(unsigned i=0;i<30;++i)g.rewardSnapshot[i]=bag_count(i);g.rewardGoldSnapshot=state->inventory.gold;}
  if(state)g.levels.seed(*state);
  for(auto* input=lv_indev_get_next(nullptr);input;input=lv_indev_get_next(input))if(lv_indev_get_type(input)==LV_INDEV_TYPE_POINTER){lv_indev_remove_event_cb_with_user_data(input,battle_screen_contact,nullptr);lv_indev_add_event_cb(input,battle_screen_contact,LV_EVENT_PRESSED,nullptr);}

  if (hooks.journal_read_receipt)
    g.journalReadReceipt = hooks.journal_read_receipt();
  g.dirty = true;
  init_icons();
  if(hooks.battery_status){g.battery=hooks.battery_status();g.batteryAt=lv_tick_get();}
  if (hooks.player_settings)
    g.profileLoaded = hooks.player_settings(g.playerProfile);
  auto *surface=lv_obj_create(nullptr);
  g.root=surface;
  const int physicalW=lv_display_get_horizontal_resolution(nullptr),physicalH=lv_display_get_vertical_resolution(nullptr);
  if(physicalW!=W||physicalH!=H){
    lv_obj_remove_style_all(surface);lv_obj_remove_flag(surface,LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(surface,lv_color_hex(Ink),0);lv_obj_set_style_bg_opa(surface,LV_OPA_COVER,0);
    g.root=lv_obj_create(surface);
  }
  lv_obj_remove_style_all(g.root);
  // Only content viewports scroll. Never let a drag at their edge move the
  // screen itself and carry the persistent navigation out of reach.
  lv_obj_remove_flag(g.root, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(g.root, LV_DIR_NONE);
  lv_obj_set_scrollbar_mode(g.root, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_size(g.root, W, H);
  lv_obj_set_style_bg_color(g.root, lv_color_hex(Ink), 0);
  lv_obj_set_style_bg_opa(g.root, LV_OPA_COVER, 0);
  lv_obj_set_style_text_color(g.root, lv_color_hex(Cream), 0);
  if(g.root!=surface){
    // The 2.06-inch watch has strongly rounded physical corners.
    const int inset=(physicalW==410&&physicalH==502)?24:0;
    const int scale=std::min((physicalW-2*inset)*256/W,(physicalH-2*inset)*256/H);
    lv_obj_set_style_transform_pivot_x(g.root,0,0);lv_obj_set_style_transform_pivot_y(g.root,0,0);
    lv_obj_set_style_transform_scale(g.root,scale,0);
    lv_obj_set_pos(g.root,(physicalW-W*scale/256)/2,(physicalH-H*scale/256)/2);
  }
  lv_screen_load(surface);
  if (previous)
    lv_obj_delete(previous);
  if (state)
    next_actor();
  if(state&&!state->settings.setupComplete&&hooks.opening_phase){g.introShown=true;if(!hooks.show_title)begin_setup();}
  render();
}
void hw_ui_refresh() {
  // Network/progress and Link notifications are cosmetic while typing. Keep
  // the actual editor, selected key map and cursor alive until it is closed.
  if(g.wifiSsid||g.wifiPassword||g.playerNameInput||g.petNameInput)return;
  g.dirty = true;
}
void hw_ui_artwork_ready(){
  if(g.s&&g.displayAwake&&!g.titleDismissed){g.dirty=true;return;}
  if(g.s&&g.displayAwake&&g.titleDismissed&&!g.setupActive&&!opening_active()&&g.panel==Panel::None&&!g.listening&&!g.growthUntil&&!g.s->pendingRecruitId&&g.s->battle.phase==BattlePhase::None)g.dirty=true;
}
UiPerformance hw_ui_performance(){return g.performance;}
#ifdef HW_USB_DIAGNOSTICS
bool ui_pointer_held();
unsigned hw_ui_usb_diagnostic_blocks(){
  unsigned blocks=0;
  const bool validRoot=g.root&&lv_obj_is_valid(g.root);
  if(!g.s||!validRoot||(validRoot&&lv_obj_get_screen(g.root)!=lv_screen_active()))blocks|=UiUsbSurface;
  if(!g.displayAwake)blocks|=UiUsbDisplay;
  if(g.setupActive||(g.s&&(!g.s->settings.setupComplete||opening_active())))blocks|=UiUsbSetupStory;
  if(g.listening||g.noticeOpen||g.resetConfirm||g.restConfirm)blocks|=UiUsbNoticeVoice;
  if(g.growthUntil||g.levels.count||g.postBattleId||(g.s&&g.s->pendingRecruitId))blocks|=UiUsbGrowthRewards;
  if(g.s&&(any_battle()||g.s->event.type!=EncounterType::None))blocks|=UiUsbBattleEvent;
  if(g.s&&(party_sleeping()||g.s->sleepy))blocks|=UiUsbSleeping;
  if(g.ioBusy)blocks|=UiUsbIo;
  if(g.inputPending||g.encounterTouchId||g.battleTouchId||g.gestureClaimed||g.petGestureLatched||(validRoot&&ui_pointer_held()))blocks|=UiUsbInput;
  if(g.pathCursor!=g.pathCount||g.arrival!=Context::Arrival::None)blocks|=UiUsbPath;
  if(g.dirty||g.renderedPanel!=g.panel)blocks|=UiUsbRender;
  if(!g.hooks.responsive_input)blocks|=UiUsbNotQueued;
  return blocks;
}
namespace {
bool usb_diagnostic_idle_context(){
  return g.s&&g.root&&lv_obj_is_valid(g.root)&&
    lv_obj_get_screen(g.root)==lv_screen_active()&&g.displayAwake&&
    g.hooks.responsive_input&&g.s->settings.setupComplete&&!g.setupActive&&
    !opening_active()&&!g.listening&&!g.noticeOpen&&!g.resetConfirm&&!g.restConfirm&&
    !g.growthUntil&&!g.levels.count&&!g.postBattleId&&!g.s->pendingRecruitId&&
    !any_battle()&&g.s->event.type==EncounterType::None&&!party_sleeping()&&
    !g.s->sleepy&&!g.ioBusy&&!g.inputPending&&!g.encounterTouchId&&!g.battleTouchId&&
    !g.gestureClaimed&&!g.petGestureLatched&&!ui_pointer_held()&&
    g.pathCursor==g.pathCount&&g.arrival==Context::Arrival::None&&
    !g.dirty&&g.renderedPanel==g.panel;
}
bool usb_diagnostic_test_panel(Panel panel){
  return panel==Panel::Monster||panel==Panel::Bag||panel==Panel::Settings||panel==Panel::Map;
}
lv_obj_t* usb_diagnostic_control(lv_obj_t* object,Command command,int a){
  if(!object||lv_obj_has_flag(object,LV_OBJ_FLAG_HIDDEN)||lv_obj_has_state(object,LV_STATE_DISABLED))return nullptr;
  for(unsigned i=0;i<lv_obj_get_event_count(object);++i){
    auto* descriptor=lv_obj_get_event_dsc(object,i);
    if(lv_event_dsc_get_cb(descriptor)!=event)continue;
    const auto* binding=static_cast<const Binding*>(lv_event_dsc_get_user_data(descriptor));
    if(binding&&binding->command==command&&binding->a==a&&binding->owner==g.panel)return object;
  }
  for(unsigned i=0;i<lv_obj_get_child_count(object);++i)
    if(auto* found=usb_diagnostic_control(lv_obj_get_child(object,i),command,a))return found;
  return nullptr;
}
}
bool hw_ui_usb_diagnostic_safe(){
  return usb_diagnostic_idle_context()&&g.titleDismissed&&
    (g.panel==Panel::None||usb_diagnostic_test_panel(g.panel));
}
bool hw_ui_usb_diagnostic_nav(const char* name){
  if(!name)return false;
  Command action=Command::Navigate;int argument=0;
  if(!std::strcmp(name,"start")){
    if(!usb_diagnostic_idle_context()||g.titleDismissed||g.panel!=Panel::None)return false;
    action=Command::TitleContinue;
  }else{
    if(!hw_ui_usb_diagnostic_safe())return false;
    if(!std::strcmp(name,"team")){if(!g.s->partyCount)return false;argument=0;}
    else if(!std::strcmp(name,"bag"))argument=1;
    else if(!std::strcmp(name,"settings"))argument=3;
    else if(!std::strcmp(name,"map"))argument=4;
    else if(!std::strcmp(name,"back")){
      // B on adventure can walk out of town or stop camping. Only close a
      // read-only test page whose complete history is the adventure screen.
      if(!usb_diagnostic_test_panel(g.panel)||g.historyCount!=1||g.history[0].panel!=Panel::None)return false;
      action=Command::Back;
    }else return false;
  }
  if(action==Command::Back)return hw_ui_side_button(false);
  auto* target=usb_diagnostic_control(g.root,action,argument);
  if(!target)return false;
  lv_obj_send_event(target,LV_EVENT_CLICKED,nullptr);
  return g.inputPending&&g.pendingInput.command==action&&g.pendingInput.a==argument;
}
const char* hw_ui_usb_diagnostic_panel(){
  if(!g.s||!g.root)return "uninitialized";
  if(!g.titleDismissed)return "title";
  if(g.setupActive)return "setup";
  if(g.growthUntil)return "growth";
  if(any_battle())return "battle";
  if(opening_active())return "opening";
  switch(g.panel){
    case Panel::None:return "adventure";
    case Panel::Monster:return "team";
    case Panel::Bag:return "bag";
    case Panel::Settings:return "settings";
    case Panel::Map:return "map";
#define HW_USB_PANEL_NAME(name) case Panel::name:return #name;
    HW_USB_PANEL_NAME(ChapterProject) HW_USB_PANEL_NAME(ChapterPassenger) HW_USB_PANEL_NAME(ChapterBase) HW_USB_PANEL_NAME(ChapterStory) HW_USB_PANEL_NAME(ChapterTransfer) HW_USB_PANEL_NAME(ChapterNursery)
    HW_USB_PANEL_NAME(HearthFriend) HW_USB_PANEL_NAME(HearthGuide) HW_USB_PANEL_NAME(Desk) HW_USB_PANEL_NAME(BirthdayAlbum)
    HW_USB_PANEL_NAME(Rename) HW_USB_PANEL_NAME(Nearby) HW_USB_PANEL_NAME(Care) HW_USB_PANEL_NAME(Roster)
    HW_USB_PANEL_NAME(BagItems) HW_USB_PANEL_NAME(Book) HW_USB_PANEL_NAME(Directions) HW_USB_PANEL_NAME(Clock)
    HW_USB_PANEL_NAME(Wifi) HW_USB_PANEL_NAME(Updates) HW_USB_PANEL_NAME(CompatibilityList) HW_USB_PANEL_NAME(PairChoose)
    HW_USB_PANEL_NAME(Pair) HW_USB_PANEL_NAME(Inheritance) HW_USB_PANEL_NAME(Shop) HW_USB_PANEL_NAME(Journal)
    HW_USB_PANEL_NAME(Dialogue) HW_USB_PANEL_NAME(Spells) HW_USB_PANEL_NAME(Items) HW_USB_PANEL_NAME(Travel)
    HW_USB_PANEL_NAME(Games) HW_USB_PANEL_NAME(Playtime) HW_USB_PANEL_NAME(Eating) HW_USB_PANEL_NAME(Berry)
    HW_USB_PANEL_NAME(Memory) HW_USB_PANEL_NAME(Diagnostics) HW_USB_PANEL_NAME(Party) HW_USB_PANEL_NAME(Event)
    HW_USB_PANEL_NAME(Quest) HW_USB_PANEL_NAME(Arena) HW_USB_PANEL_NAME(Targets) HW_USB_PANEL_NAME(Abilities)
    HW_USB_PANEL_NAME(ReplaceSpell) HW_USB_PANEL_NAME(Quests) HW_USB_PANEL_NAME(FamilyTree) HW_USB_PANEL_NAME(ColdStable)
    HW_USB_PANEL_NAME(Birthday) HW_USB_PANEL_NAME(BagActions) HW_USB_PANEL_NAME(BagGive) HW_USB_PANEL_NAME(BagDelete)
    HW_USB_PANEL_NAME(MapInfo) HW_USB_PANEL_NAME(StableKeeper) HW_USB_PANEL_NAME(StableSelect) HW_USB_PANEL_NAME(StableSwap)
    HW_USB_PANEL_NAME(HomeKitchen) HW_USB_PANEL_NAME(CookRecipe) HW_USB_PANEL_NAME(Cookbook) HW_USB_PANEL_NAME(Inn)
    HW_USB_PANEL_NAME(Display) HW_USB_PANEL_NAME(HomeChest) HW_USB_PANEL_NAME(ChestAmount) HW_USB_PANEL_NAME(ShopAmount)
    HW_USB_PANEL_NAME(LarkMap) HW_USB_PANEL_NAME(LarkConfirm) HW_USB_PANEL_NAME(TravelerShow) HW_USB_PANEL_NAME(BreedPreview)
    HW_USB_PANEL_NAME(Eggs) HW_USB_PANEL_NAME(Egg) HW_USB_PANEL_NAME(EggBlessConfirm) HW_USB_PANEL_NAME(Shrine)
    HW_USB_PANEL_NAME(LinkQuest) HW_USB_PANEL_NAME(LinkTeach) HW_USB_PANEL_NAME(LinkHowTo) HW_USB_PANEL_NAME(BreedingGifts)
    HW_USB_PANEL_NAME(SpellDecision) HW_USB_PANEL_NAME(SkillDetail) HW_USB_PANEL_NAME(DexEntry) HW_USB_PANEL_NAME(LevelUp)
    HW_USB_PANEL_NAME(BattleRewards)
#undef HW_USB_PANEL_NAME
  }
  return "unknown";
}
#endif
bool hw_ui_encounter_contact_pending(std::uint32_t eventId){return g.s&&eventId&&g.encounterTouchId==eventId&&g.panel==Panel::Event&&g.s->event.id==eventId;}
bool hw_ui_battle_contact_pending(std::uint32_t battleId){return g.s&&battleId&&g.battleTouchId==battleId&&g.panel==Panel::None&&g.s->battle.id==battleId;}
bool hw_ui_side_button(bool actionA){
 if(!g.s||!g.root||!g.displayAwake||g.inputPending)return false;
 if(g.ioBusy&&(actionA||!safe_navigation_command(Command::Back,0)))return false;
 input_command(actionA?Command::Interact:Command::Back);
 return true;
}
void hw_ui_process_input(){
 if(!g.s||!g.displayAwake||g.ioBusy)return;
 const auto battleContact=g.battleTouchId;g.battleTouchId=0;
 if(battleContact&&g.panel==Panel::None&&g.s->battle.id==battleContact&&g.s->battle.phase==BattlePhase::Waiting&&!needsReplacement(*g.s)){
  const auto claimed=dispatch({ActionKind::ChooseCommands});if(!claimed)hw_ui_notice("Battle",claimed.message);
 }
 const auto contact=g.encounterTouchId;g.encounterTouchId=0;
 if(contact&&g.panel==Panel::Event&&g.s->event.id==contact&&g.s->event.type!=EncounterType::None&&g.s->interactUntilSecond){
  const auto paused=dispatch({ActionKind::EngageEvent});if(!paused)hw_ui_notice("Encounter",paused.message);
 }
 if(!g.inputPending)return;
 const auto binding=g.pendingInput;const bool fromIo=g.pendingFromIo;g.pendingFromIo=false;const auto generation=g.pendingGeneration;const auto acceptedAt=g.pendingAt;const auto eventId=g.pendingEventId;const auto battleStartId=g.pendingBattleStartId;g.inputPending=false;
 if(fromIo&&!safe_navigation_command(binding.command,binding.a)){++g.performance.stale;return;}
 const bool offerAction=binding.command==Command::TravelerAccept||binding.command==Command::InteractEvent||binding.command==Command::EncounterPause||binding.command==Command::Interact||binding.command==Command::Back||(binding.command==Command::Open&&binding.a==int(Panel::Shop));
 const bool sameOffer=offerAction&&eventId&&binding.owner==Panel::Event&&g.panel==Panel::Event&&g.s->event.id==eventId&&g.s->event.type!=EncounterType::None;
 const bool savedWifiAction=binding.owner==Panel::Wifi&&g.hooks.wifi_saved_networks&&(binding.command==Command::WifiSavedSelect||binding.command==Command::WifiSavedConnect||binding.command==Command::WifiSavedPrefer||binding.command==Command::WifiSavedForget||binding.command==Command::WifiForgetConfirm||binding.command==Command::WifiPasswordEdit);
 if(savedWifiAction&&g.hooks.wifi_saved_networks().revision!=g.wifiSaved.revision){g.wifiView=1;g.dirty=true;++g.performance.stale;return;}
 const bool sameBattleStart=battleStartId&&(binding.command==Command::BattleChoose||binding.command==Command::Interact)&&binding.owner==Panel::None&&g.panel==Panel::None&&g.s->battle.id==battleStartId&&(g.s->battle.phase==BattlePhase::Waiting||g.s->battle.phase==BattlePhase::Manual)&&!needsReplacement(*g.s);
 if((generation!=g.renderGeneration&&!sameOffer&&!sameBattleStart)||binding.owner!=g.panel){++g.performance.stale;return;}
 const auto started=ui_microseconds();high_water(g.performance.maxQueueUs,started-acceptedAt);++g.performance.accepted;
 if(sameBattleStart)command(Command::BattleChoose,binding.a,binding.b);else command(binding.command,binding.a,binding.b);
 high_water(g.performance.maxCommandUs,ui_microseconds()-started);
}
bool hw_ui_begin_io(){
 if(!g.s||!g.root||!g.hooks.responsive_input||g.ioBusy)return false;
 g.ioBusy=true;++g.performance.storageYields;

 return true;
}
void hw_ui_end_io(){g.ioBusy=false;}

bool ui_pointer_held(){
  for(auto* input=lv_indev_get_next(nullptr);input;input=lv_indev_get_next(input))
    if(lv_indev_get_type(input)==LV_INDEV_TYPE_POINTER&&lv_indev_get_state(input)==LV_INDEV_STATE_PRESSED)return true;
  return false;
}
bool hw_ui_input_busy(){return g.ioBusy||g.inputPending||ui_pointer_held()||(g.displayAwake&&lv_display_get_inactive_time(nullptr)<200);}
bool information_due(unsigned kind,unsigned id,unsigned now){
 if(g.postTimerKind!=kind||g.postTimerId!=id){g.postTimerKind=kind;g.postTimerId=id;g.postTimerAt=now;return false;}
 if(ui_pointer_held()){g.postTimerAt=now;return false;}
 return now-g.postTimerAt>=5000;
}
void post_battle_tick(unsigned now){
 if(!g.postBattleId)return;
 if(g.panel==Panel::Rename){g.postTimerKind=0;return;}
 if(g.panel==Panel::Dialogue){if(information_due(5,g.noticeStart,now)){if(g.noticeMore)command(Command::Interact,0,0);else close();}return;}
 if(g.panel==Panel::BattleRewards){if(information_due(4,g.postPage,now))command(Command::Interact,0,0);return;}
 if(g.levels.count&&(g.panel==Panel::None||g.panel==Panel::LevelUp)){
  if(g.panel!=Panel::LevelUp){g.panel=Panel::LevelUp;g.historyCount=0;g.body=nullptr;g.bodyScroll=0;g.levelSkillsPage=false;g.dirty=true;auto& n=g.levels.notices[0];if(!n.announced){n.announced=true;cue(UiCue::Growth,n.species);}}
  if(information_due(1,unsigned(g.levels.notices[0].id)*2+g.levelSkillsPage,now)){command(Command::LevelNext,0,0);}
  return;
 }
 if(g.growthUntil)return;
 if(guardian_story_pending()){if(information_due(2,g.guardianStoryPage*1024+g.storyStart,now))command(Command::Interact,0,0);return;}
 const int recruit=pending_recruit();
 if(recruit>=0){if(isEgg(g.s->monsters[recruit]))return;if(information_due(3,unsigned(g.s->pendingRecruitId),now)){command(Command::AckRecruit,0,0);if(g.goodbyeError[0])g.postBattleId=0;}return;}
 if(g.panel!=Panel::None)return;
 if(g.s->battle.phase==BattlePhase::Won){
  const auto& b=g.s->battle;const bool invite=!b.arena&&b.recruitEligible&&!b.recruitmentTried&&g.s->monsterCount<kMaxMonsters&&g.s->lineageCount<kMaxLineage;
  const bool guardian=b.guardian;const char* foodClue=guardianFoodClue(*g.s);
  const auto r=dispatch({invite?ActionKind::Recruit:ActionKind::DeclineRecruit});if(!r){g.postBattleId=0;hw_ui_notice("Battle",r.message);}else if(invite&&!(r.events&Recruited)){hw_ui_notice("Invitation",guardian?foodClue:r.message);}
  g.postTimerKind=0;return;
 }
 if(!any_battle()){g.postPage=0;g.postTimerKind=0;open(Panel::BattleRewards);}
}
void hw_ui_tick() {
  if(g.ioBusy||g.travelerCompleting)return;
  hw_ui_process_input();
  if(g.s&&g.panel==Panel::Inn&&g.innShortRestShown!=innShortRestAvailable(*g.s))g.dirty=true;
  if(g.s&&g.goodbyeId==g.s->pendingRecruitId&&g.goodbyeId&&!g.goodbyeReady&&lv_tick_get()-g.goodbyeStart>=6500){g.goodbyeReady=true;g.dirty=true;}
  if (!g.s || !g.displayAwake)
    return;
  refresh_navigation();
  if(!g.s->sleepy)g.bedtimeNoticed=false;
  if(g.s->sleepy&&!party_sleeping()&&!g.bedtimeNoticed&&g.s->settings.setupComplete&&!g.setupActive&&g.titleDismissed&&g.panel==Panel::None&&!opening_active()){g.bedtimeNoticed=true;char words[128];const auto elapsed=(g.s->wallMinute%1440+1440-g.s->settings.bedMinute)%1440;std::snprintf(words,sizeof(words),"You have %u minutes to reach your bed. Then your companions will sleep wherever you are.",unsigned(elapsed<30?30-elapsed:0));hw_ui_notice("Bedtime",words);}

  if(!g.titleDismissed){if(!g.titleMusicStarted&&g.s->settings.soundEnabled&&g.hooks.cue){g.titleMusicStarted=true;cue(UiCue::Title);}if(g.dirty)render();return;}
  if(opening_cinematic()&&!g.setupActive){if((g.dirty||g.openingRendered!=opening_phase())&&!ui_pointer_held())render();return;}
  if(g.gestureClaimed&&g.gestureInput&&lv_indev_get_state(g.gestureInput)==LV_INDEV_STATE_RELEASED){g.gestureClaimed=false;g.gestureInput=nullptr;}
  if (g.petGestureLatched && g.petGestureInput &&
      lv_indev_get_state(g.petGestureInput) == LV_INDEV_STATE_RELEASED)
    g.petGestureLatched = false;
  auto now = lv_tick_get();
  patch_boost_hud();
  const bool exploring=g.titleDismissed&&!g.setupActive&&!opening_active()&&!g.growthUntil&&!g.levels.count&&!g.listening&&!g.s->pendingRecruitId&&!any_battle();
  if(exploring&&(g.panel==Panel::None||g.panel==Panel::Map||g.panel==Panel::MapInfo)&&!g.boostRow&&boost_hud_visible())g.dirty=true;
  if(exploring&&g.panel==Panel::None&&g.renderedRide!=preferred_ride())g.dirty=true;
  char walking[64];const auto today=g.hooks.daily_steps?g.hooks.daily_steps():g.s->totalSteps;
  std::snprintf(walking,sizeof(walking),"Steps %llu",static_cast<unsigned long long>(today));for(auto* text:g.stepHud)if(text&&std::strcmp(lv_label_get_text(text),walking))lv_label_set_text(text,walking);
  std::snprintf(walking,sizeof(walking),"Today: %llu steps",static_cast<unsigned long long>(today));for(auto* text:g.mapDailyHud)if(text&&std::strcmp(lv_label_get_text(text),walking))lv_label_set_text(text,walking);
  std::snprintf(walking,sizeof(walking),"Lifetime: %llu steps",static_cast<unsigned long long>(g.s->totalSteps));for(auto* text:g.mapLifetimeHud)if(text&&std::strcmp(lv_label_get_text(text),walking))lv_label_set_text(text,walking);
  post_battle_tick(now);
  if(g.panel==Panel::TravelerShow&&(g.s->event.id!=g.travelerEventId||g.s->event.type==EncounterType::None||now-g.travelerAt>=3000))finish_traveler();
  if(g.panel==Panel::Eating){const unsigned elapsed=now-g.eatingAt;if(elapsed>=(g.eatingRefused?2200u:3200u))finish_eating();else {const unsigned phase=g.eatingRefused?2:std::min(2u,elapsed/800);if(phase!=g.eatingPhase){g.eatingPhase=phase;g.dirty=true;}}}
  if(g.panel==Panel::Playtime&&!g.playtimeCompleting&&(g.playtimeElapsed||now-g.playtimeAt>=6000)){
    // Disarm before any hook can yield/re-enter; IDs must survive GUI updates.
    g.playtimeCompleting=true;const auto participants=g.playtimeParty;
    stop_bond_time_animation();g.playtimeParty.fill(0);g.parkLinkCount=0;
    Result result{};
    if(g.hooks.complete_bond_time){unsigned count=0;for(auto id:participants)if(id)++count;result=g.hooks.complete_bond_time(participants.data(),count);}
    else for(auto id:participants){if(!result)break;if(id)for(unsigned i=0;i<g.s->monsterCount;++i)if(g.s->monsters[i].id==id){const auto& m=g.s->monsters[i];if(m.hp&&!m.sleeping&&!m.hibernating)result=dispatch({ActionKind::Play,static_cast<unsigned short>(i)});break;}}
    finish_pet_game(Panel::Care);hw_ui_result(result);
    if(!result)hw_ui_notice("Bond Time",result.message);
  }
  if(!g.hooks.link_view&&g.linkSessionActive&&g.panel!=Panel::Nearby)end_link_session();
  if(g.panel==Panel::Nearby&&!g.hooks.link_view){
    const bool on=g.hooks.nearby_enabled&&g.hooks.nearby_enabled();
    const unsigned status=(on?1u:0u)|((g.hooks.nearby_radio_active&&g.hooks.nearby_radio_active())?2u:0u);
    if(!on)g.linkSessionActive=false;
    if(status!=g.linkStatus){g.linkStatus=status;g.dirty=true;}
  }
  if(g.panel==Panel::Nearby&&g.hooks.link_view){const auto* v=g.hooks.link_view();if(v&&v->page==hw::LinkPage::Battle){const auto& b=v->battle;if(b.turn!=g.lastLinkBattleTurn){if(g.lastLinkBattleTurn&&b.turn>1){const auto spell=b.lastSpell[v->side];g.battleFx=(b.lastDamage[v->side]?1:0)|(b.lastDamage[1-v->side]?2:0)|(spell<kSpellCount?4:0);g.battleFxSpell=spell;g.battleFxSpecies=b.team[1-v->side][b.active[1-v->side]].monster.species;g.battleDamage=b.lastDamage[v->side];g.battleFxUntil=now+480;const auto art=spell_effect(spell);cue(spell<kSpellCount?(art==BattleArt::Fire?UiCue::Fire:art==BattleArt::Ice?UiCue::Ice:art==BattleArt::Heal?UiCue::Heal:art==BattleArt::Zap?UiCue::Zap:art==BattleArt::Poison?UiCue::Poison:art==BattleArt::Shield?UiCue::Shield:UiCue::Magic):UiCue::Hit);g.dirty=true;}g.lastLinkBattleTurn=b.turn;}}else g.lastLinkBattleTurn=0;}
  if(g.hooks.battery_status&&now-g.batteryAt>=5000){
    g.batteryAt=now;const auto b=g.hooks.battery_status();
    if(b.available!=g.battery.available||b.charging!=g.battery.charging||b.percent!=g.battery.percent){
      const bool patch=g.batteryLabel&&!b.charging&&!g.battery.charging&&b.available==g.battery.available;
      g.battery=b;if(patch){char text[12];if(b.available&&b.percent>=0&&b.percent<=100)std::snprintf(text,sizeof(text),"%d%%",b.percent);else std::snprintf(text,sizeof(text),"--%%");for(auto* layer:g.batteryLayers)if(layer)lv_label_set_text(layer,text);}
      else if(g.panel==Panel::None&&!g.setupActive)g.dirty=true;
    }
  }
  if(g.voiceOverlayUntil&&static_cast<std::int32_t>(now-g.voiceOverlayUntil)>=0){
    const bool visible=g.voiceOverlay[0];g.voiceOverlayUntil=0;g.voiceOverlay[0]=0;g.listening=false;
    if(visible)g.dirty=true;
  }
  if(g.battleHurtAt&&now>=g.battleHurtAt){g.battleHurtAt=0;cue(UiCue::Hurt);}
  if(g.battleVictoryAt&&now>=g.battleVictoryAt){g.battleVictoryAt=0;if(g.s->partyCount)cue(UiCue::Happy,g.s->monsters[g.s->party[featuredPartySlot(*g.s)]].species);}
  if(g.battleFxUntil&&now>=g.battleFxUntil){g.battleFxUntil=0;g.battleFx=0;if(g.battleFxLayer){lv_obj_delete(g.battleFxLayer);g.battleFxLayer=nullptr;}if(g.battleHurtFrame){lv_obj_delete(g.battleHurtFrame);g.battleHurtFrame=nullptr;}}
  if(!party_sleeping()){g.sleepSceneActive=false;g.overnightRest=false;}
  else if(!g.sleepSceneActive&&!g.setupActive&&g.panel!=Panel::Settings&&g.panel!=Panel::Clock&&g.panel!=Panel::Wifi&&g.panel!=Panel::Updates&&g.panel!=Panel::Diagnostics&&g.panel!=Panel::Rename&&g.panel!=Panel::Birthday){close();}
  const bool birthdayDue = !opening_active()&&g.hooks.birthday_due && g.hooks.birthday_due();
  if (!birthdayDue)
    g.birthdayDismissed = false;
  if (birthdayDue && !g.birthdayDismissed && !g.setupActive && g.s->settings.setupComplete &&
      g.panel == Panel::None && !g.growthUntil && !g.listening && !g.s->pendingRecruitId &&
      !any_battle() && g.s->event.type == EncounterType::None)
    open_birthday(true);
  if((g.panel==Panel::Updates||g.panel==Panel::ChapterProject)&&g.artworkStatusLabel&&g.hooks.artwork_status&&now-g.artworkStatusAt>=250){g.artworkStatusAt=now;const auto* text=g.hooks.artwork_status();if(std::strcmp(lv_label_get_text(g.artworkStatusLabel),text?text:""))lv_label_set_text(g.artworkStatusLabel,text?text:"");}
  if(g.panel==Panel::ChapterProject&&g.artworkStatusLabel&&g.hooks.chapter_artwork_ready&&g.hooks.chapter_artwork_ready())g.dirty=true;
  if (g.wifiStatus && now - g.wifiStatusAt >= 250) {
    g.wifiStatusAt = now;
    update_wifi_status();
    if(g.wifiPicking&&g.hooks.wifi_scan_status&&g.hooks.wifi_scan_status().revision!=g.wifiScan.revision)g.dirty=true;
    if(g.hooks.wifi_saved_networks&&!g.wifiTyping&&g.hooks.wifi_saved_networks().revision!=g.wifiSaved.revision)g.dirty=true;
  }
  if (finished_wild() && !g.s->pendingRecruitId&&!g.postBattleId) {
    if (g.terminalBattleId != g.s->battle.id) {
      g.terminalBattleId = g.s->battle.id;
      g.terminalSince = now;
    }
    if (now - g.terminalSince >= 1600) {
      const auto &b = g.s->battle;
      const bool invite = b.phase == BattlePhase::Won && b.recruitEligible && !b.recruitmentTried &&
                          g.s->monsterCount < kMaxMonsters && g.s->lineageCount < kMaxLineage;
      const auto r = dispatch({invite ? ActionKind::Recruit : ActionKind::DeclineRecruit});
      g.terminalBattleId = 0;
      g.terminalSince = now;
      g.panel = Panel::None;
      if (r.events & Recruited) {
        if (const int index = pending_recruit(); index >= 0)
          cue(UiCue::Happy, g.s->monsters[index].species);
      }
    }
  } else
    g.terminalBattleId = 0;
  if (g.greetingUntil && now >= g.greetingUntil) {
    g.greetingUntil = 0;
    g.dirty = true;
  }
  if (g.reactionUntil && now >= g.reactionUntil) {
    g.reactionUntil = 0;
    g.dirty = true;
  }
  if (g.panel == Panel::Berry && !ui_pointer_held() && now - g.gameFrame >= 100) {
    g.gameFrame = now;
    g.berryY += 5;
    if (g.berryY > g.berryFloor) {
      ++g.gameAttempts;
      g.berryY = 104;
      g.berryX = 34 + ((now + g.gameAttempts * 41) % 220);
      if (g.gameAttempts >= 6) {
        finish_pet_game(Panel::Games);
        cue(UiCue::Grumpy, g.s->monsters[g.selected].species);
      }
    }
    if(g.panel==Panel::Berry&&g.berryObject)lv_obj_set_pos(g.berryObject,g.berryX,g.berryY);
  }
  if (g.panel == Panel::Memory && g.gameHideAt && now >= g.gameHideAt) {
    g.gameHideAt = 0;
    g.memoryFirst = g.memorySecond = -1;
    g.dirty = true;
  }
  if (g.growthUntil) {
    if (now-g.growthStart>=6500) {
      finish_growth();
    } else if (now - g.lastAnimation >= 80) {
      g.lastAnimation = now;
      g.dirty = true;
    }
  }
  const auto phase = g.s->battle.phase;
  if (!g.growthUntil && g.s->event.type==EncounterType::None && !g.s->pendingRecruitId && !finished_wild() && !guardian_story_pending() && g.s->settings.setupComplete &&
      !g.listening && !g.setupActive && g.panel != Panel::Birthday && g.panel != Panel::Clock &&
      g.panel != Panel::Wifi && g.panel != Panel::Dialogue && g.panel != Panel::LevelUp && phase != BattlePhase::Waiting &&
      phase != BattlePhase::Manual) {
    for (unsigned i = 0; i < g.s->monsterCount; ++i) {
      const auto &m = g.s->monsters[i];
      remember_deferrals(i);
      const unsigned nextStage=std::max(1u,unsigned(m.growthShownStage))+1;
      if (!m.hibernating && !m.sleeping && m.stage>=nextStage && !(g.deferredGrowth[i]&(1u<<nextStage))) {
        g.growthMonster = i;
        g.growthSpecies = m.species;
        g.growthStage = nextStage;
        g.growthStart = now;
        g.growthUntil = now + 6500;if(!g.growthUntil)g.growthUntil=1;
        g.panel = Panel::None;
        g.dirty = true;
        cue(UiCue::Growth, m.species);
        break;
      }
    }
  }
  if (!party_sleeping() && g.panel==Panel::None && g.pathCursor < g.pathCount && now>=g.moveNotBefore && now - g.lastWalk >= (winding_town()?48u:95u)) {
    g.lastWalk = now;
    for (int i = 2; i > 0; --i)
      g.followers[i] = g.followers[i - 1];
    g.followers[0] = g.player;
    g.player = g.path[g.pathCursor++];
    if(g.pathCursor==g.pathCount)g.arrivalReadyAt=now+(winding_town()?45:85);
    if(opening_active()&&opening_phase()==4&&g.homeRoom&&g.player.x==3&&g.player.y==6){leave_opening_room();}
    if(g.townAvatar){
      const auto hero=actor_pixel(g.player,true);slide_object(g.townAvatar,hero.x,hero.y,winding_town()?45:85);
      for(unsigned i=0;i<g.s->partyCount;++i){const auto pet=actor_pixel(g.followers[i]);slide_object(g.townFollowers[i],pet.x,pet.y,winding_town()?45:85);}
    }else g.dirty=true;
  }
  if(!party_sleeping()&&g.panel==Panel::None&&g.pathCursor==g.pathCount&&g.arrival!=Context::Arrival::None&&now>=g.moveNotBefore&&now>=g.arrivalReadyAt){
    const auto arrival=g.arrival;g.arrival=Context::Arrival::None;
    if(arrival==Context::Arrival::Interact)interact();
    else if(g.monsterDistrict){change_district();path_to(city_exit(),Context::Arrival::ExitTown);}
    else command(Command::TownExit,0,0);
  }
  if(now-g.careTick>=50){g.careTick=now;
    for(unsigned index=0;index<g.s->monsterCount;++index)if(g.s->monsters[index].id==g.careHudId){const auto values=displayed_care(g.s->monsters[index]);static const char* names[]={"Food","Play","Affection","Talk"};for(unsigned i=0;i<4;++i)if(g.careBars[i]){lv_bar_set_value(g.careBars[i],values[i],LV_ANIM_OFF);if(g.careLabels[i]&&g.careShown[i]!=values[i]/1000){char words[48];std::snprintf(words,sizeof(words),"%s %u",names[i],values[i]/1000);lv_label_set_text(g.careLabels[i],words);g.careShown[i]=values[i]/1000;}}break;}
    if(g.panel==Panel::Playtime)for(unsigned pair=0;pair<g.parkLinkCount;++pair){const unsigned value=std::min(100u,g.parkLinkValues[pair]+6*std::min(6000u,unsigned(now-g.playtimeAt))/6000);for(unsigned heart=0;heart<5;++heart)if(auto* clip=g.bondClips[pair][heart]){const unsigned part=value>heart*20?std::min(20u,value-heart*20):0;lv_obj_set_width(clip,std::max(1u,16*part/20));if(part)lv_obj_remove_flag(clip,LV_OBJ_FLAG_HIDDEN);else lv_obj_add_flag(clip,LV_OBJ_FLAG_HIDDEN);}}
  }
  if(g.talkUntil&&now>=g.talkUntil){g.talkUntil=0;g.dirty=true;}
  if(g.innTimerLabel){const unsigned left=innSecondsRemaining(*g.s);char text[48];std::snprintf(text,sizeof(text),"Inn rest %u:%02u",left/60,left%60);if(std::strcmp(lv_label_get_text(g.innTimerLabel),text))lv_label_set_text(g.innTimerLabel,text);}
  if(g.eventTimerLabel){char timer[64];if(g.s->interactUntilSecond)std::snprintf(timer,sizeof(timer),"Touch to pause: %llus",static_cast<unsigned long long>(g.s->interactUntilSecond>g.s->elapsedSecond?g.s->interactUntilSecond-g.s->elapsedSecond:0));else std::snprintf(timer,sizeof(timer),"Take your time");if(std::strcmp(lv_label_get_text(g.eventTimerLabel),timer))lv_label_set_text(g.eventTimerLabel,timer);}
  if(g.battleTimerLabel&&g.panel==Panel::None&&g.waitingBattleId==g.s->battle.id){char text[80];if(g.s->battle.phase==BattlePhase::Manual)std::snprintf(text,sizeof(text),"Manual control");else std::snprintf(text,sizeof(text),"Encounter   %llus",static_cast<unsigned long long>(g.s->battle.autoAtSecond>g.s->elapsedSecond?g.s->battle.autoAtSecond-g.s->elapsedSecond:0));if(std::strcmp(lv_label_get_text(g.battleTimerLabel),text))lv_label_set_text(g.battleTimerLabel,text);}
  if(g.levels.count&&g.panel==Panel::None&&!g.growthUntil&&!g.s->pendingRecruitId&&!any_battle()&&g.s->event.type==EncounterType::None&&g.s->settings.setupComplete&&!g.setupActive&&!opening_active()&&!g.listening&&!party_sleeping()){
   open(Panel::LevelUp);g.levelSkillsPage=false;auto& notice=g.levels.notices[0];if(!notice.announced){notice.announced=true;cue(UiCue::Growth,notice.species);}
  }
  if(g.panel==Panel::None&&!g.growthUntil&&!g.s->pendingRecruitId&&!any_battle()&&g.s->event.type==EncounterType::None&&!g.setupActive&&!opening_active()&&!g.listening&&!ui_pointer_held()){
    for(unsigned slot=0;slot<g.s->partyCount;++slot){const auto index=g.s->party[slot];const auto& m=g.s->monsters[index];remember_deferrals(index);if(m.sleeping||m.hibernating)continue;if(m.activeCount>kEquippedSpellLimit&&!g.deferredLoadouts[index]){g.selected=index;open(Panel::Abilities);break;}}

  }
  refresh_watch_face();
  bool changed = model_changed();
  // Footsteps, care drift and the clock do not change a waiting traveler's
  // controls. Preserve its objects; only the countdown label updates in place.
  if(stable_encounter_view()||stable_waiting_battle_view()){g.observed=*g.s;g.dirty=false;changed=false;}
  else if(stable_exploration_view()||boost_details_live()||((g.panel==Panel::WatchFace||g.panel==Panel::Showcase)&&!any_battle()&&g.s->event.type==EncounterType::None&&!g.s->pendingRecruitId&&!g.levels.count&&!g.growthUntil)){g.observed=*g.s;changed=false;}
  if (changed && !g.setupActive && g.panel != Panel::Wifi && g.panel != Panel::Clock)
    g.dirty = true;
  // Keep the touched LVGL objects alive until the physical release. Deleting
  // them mid-swipe resets the input device and can recognize one swipe twice.
  if (g.dirty && !g.petGestureLatched && !ui_pointer_held())
    render();
  bool quickMotion=g.jiggleUntil>now||g.reactionUntil>now||g.walkingUntil>now;
  for(unsigned i=0;i<g.petCount&&!quickMotion;++i)quickMotion=companionIdleMotion(now,i).jiggle;
  if (!ui_pointer_held()&&!g.inputPending&&now - g.lastPetFrame >= (quickMotion?40u:80u)) {
    g.lastPetFrame = now;
    for (unsigned i = 0; i < g.petCount; ++i) {
      const auto &m = g.s->monsters[g.petIndices[i]];
      const auto idle=companionIdleMotion(now,i);
      const bool walking=now<g.walkingUntil;
      const bool jiggle = g.jiggleUntil > now && g.petIndices[i] == g.selected;
      int angle=m.sleeping?static_cast<int>(std::sin(now*.001+i)*12):idle.angle;
      double scale=m.sleeping?1+std::sin(now*.002+i)*.008:idle.scale;
      int lift=m.sleeping?0:idle.lift;
      if(walking&&!m.sleeping){angle=std::sin(now*.004+i)*12;scale=1+std::sin(now*.004+i)*.014;lift=std::sin(now*.036+i)*5;}
      if(jiggle)angle=static_cast<int>(std::sin(now*.05)*80);
      const bool reacting=g.reactionUntil>now&&g.petIndices[i]==g.reactionMonster;
      if(reacting){
        if(g.reaction==UiPetExpression::Angry)angle=static_cast<int>(std::sin(now*.06)*45);
        else if(g.reaction==UiPetExpression::Happy)angle=static_cast<int>(std::sin(now*.025)*20);
        else angle=0;
        if(g.reaction==UiPetExpression::Happy)lift=-static_cast<int>(std::abs(std::sin(now*.018))*7);else if(g.reaction==UiPetExpression::Sad)lift=2;else lift=0;
      }
      if(!m.hp){angle=0;scale=1;lift=0;}
      auto targetScale=static_cast<unsigned>(g.petScales[i]*scale);
      constrain_mounted_motion(g.petImages[i],g.petScales[i],angle,targetScale,lift);
      // Paused poses must not keep invalidating and repainting the sprite.
      if(lv_image_get_rotation(g.petImages[i])!=angle)lv_image_set_rotation(g.petImages[i],angle);
      if(lv_image_get_scale_x(g.petImages[i])!=static_cast<int>(targetScale))lv_image_set_scale(g.petImages[i],targetScale);
      if(lv_obj_get_style_translate_y(g.petImages[i],LV_PART_MAIN)!=lift)lv_obj_set_style_translate_y(g.petImages[i],lift,0);
      if(g.riderImage&&g.riderImage!=g.mountedImage&&g.petIndices[i]==g.riderIndex){if(lv_image_get_rotation(g.riderImage)!=angle/4)lv_image_set_rotation(g.riderImage,angle/4);position_rider(g.petImages[i]);}
    }
  }
}
void hw_ui_result(const Result &r) {
  if (!g.s)
    return;
  if(r.events&Victory){
    g.postBattleId=g.s->battle.id;g.postPage=g.postTimerKind=0;g.rewardGold=g.s->inventory.gold>g.rewardGoldSnapshot?g.s->inventory.gold-g.rewardGoldSnapshot:0;
    g.rewardArena=g.s->battle.arena;g.rewardFirst=g.rewardArena&&g.s->battle.recruitmentTried;
    g.rewardXp=g.rewardArena?kTownArenas[g.s->battle.guardianIndex].xp:g.s->battle.guardian?35:g.s->battle.enemySpecies==kSilverdrop?2500:25;
    for(unsigned i=0;i<30;++i){const unsigned count=bag_count(i);g.rewardItems[i]=count>g.rewardSnapshot[i]?count-g.rewardSnapshot[i]:0;}
  }
  for(unsigned i=0;i<30;++i){g.rewardSnapshot[i]=bag_count(i);}
  g.rewardGoldSnapshot=g.s->inventory.gold;
  if(g.levels.observe(*g.s)&&g.panel==Panel::LevelUp)g.dirty=true;
  if(r.battleFeedback&&any_battle()){
    g.battleFx=r.battleFeedback;g.battleFxSpell=r.battleSpell;g.battleFxSpecies=r.hitSpecies;
    g.battleDamage=r.damageDealt;g.battleFxUntil=lv_tick_get()+480;
    const auto kind=spell_effect(r.battleSpell);
    if(r.battleFeedback&4)cue(kind==BattleArt::Fire?UiCue::Fire:kind==BattleArt::Ice?UiCue::Ice:kind==BattleArt::Heal?UiCue::Heal:kind==BattleArt::Strike?UiCue::Hit:kind==BattleArt::Zap?UiCue::Zap:kind==BattleArt::Poison?UiCue::Poison:kind==BattleArt::Shield?UiCue::Shield:UiCue::Magic);
    else if(r.battleFeedback&1)cue(UiCue::Hit);
    else if(r.battleFeedback&8)cue(UiCue::Error);
    if(r.battleFeedback&2)g.battleHurtAt=lv_tick_get()+((r.battleFeedback&5)?280:1);
  }
  if(g.lastEventId&&g.s->event.type==EncounterType::None&&(g.panel==Panel::Event||g.panel==Panel::LarkMap||g.panel==Panel::LarkConfirm||g.panel==Panel::ShopAmount||g.panel==Panel::Shop)){g.panel=Panel::None;g.historyCount=0;g.body=nullptr;g.bodyScroll=0;g.dirty=true;}
  if(g.lastEventId&&g.s->event.type==EncounterType::None){g.lastEventId=0;if((r.events&Found)&&r.message[0])hw_ui_notice("On the trail",r.message);}
  if(stable_encounter_view()||stable_waiting_battle_view()||stable_exploration_view()||boost_details_live())g.observed=*g.s;else g.dirty = g.dirty || model_changed();
  if((r.events&Encounter)&&g.linkSessionActive)end_link_session();
  if ((r.events & Encounter) && g.panel!=Panel::Birthday)
    g.panel = Panel::None;
  if (r.events & Found) {cue(UiCue::Discovery);hw_ui_pet_reaction(UiPetExpression::Happy);}
  if (r.events & Victory) {g.selected=g.s->party[featuredPartySlot(*g.s)];if(r.battleFeedback)g.battleVictoryAt=lv_tick_get()+760;else cue(UiCue::Happy,g.s->monsters[g.selected].species);hw_ui_pet_reaction(UiPetExpression::Happy);}
}
void hw_ui_notice(const char *title, const char *message) {
  if(g.panel==Panel::Birthday)return;
  g.resetConfirm=false;
  g.voiceNotice=false;g.noticeStart=g.noticeNext=0;g.noticeMore=false;
  std::snprintf(g.noticeTitle, sizeof(g.noticeTitle), "%s", title ? title : "");
  std::snprintf(g.noticeText, sizeof(g.noticeText), "%s", message ? message : "");
  open(Panel::Dialogue);g.bodyScroll=0;g.body=nullptr;
}
void dismiss_voice_notice() {
  if(g.voiceNotice&&g.panel==Panel::Dialogue){
    if(g.historyCount){const auto previous=g.history[--g.historyCount];g.panel=previous.panel;g.selected=previous.selected;g.teamPetView=previous.team;g.bodyScroll=previous.scroll;g.body=nullptr;}
    else close();
    g.dirty=true;
  }
  g.voiceNotice=false;
}
void hw_ui_talk_progress(unsigned char index,unsigned previousTalk,unsigned previousAffection){
 if(!g.s||index>=g.s->monsterCount)return;
 const auto& m=g.s->monsters[index];auto before=care_values(m);before[3]=std::min(100u,previousTalk)*1000;before[2]=std::min(100u,previousAffection)*1000;
 g.carePreview=false;g.careTween.begin(m.id,lv_tick_get(),1800,before,care_values(m));g.selected=index;g.talkUntil=lv_tick_get()+4000;g.dirty=true;
}
bool routine_voice_status(const char* response){
  if(!response||!*response)return true;
  // Adapters send nullptr for ordinary progress. Recognize the previous
  // adapter's exact progress messages too, without hiding genuine failures.
  static const char* const routine[]={"Listening","Listening...","Listening while BOOT is held.",
    "Listening time is over. Release BOOT to finish.","Preparing","Preparing...",
    "Preparing microphone. Hold BOOT.","Thinking","Thinking...","Finishing the pet phrase.",
    "Release BOOT to finish.","I heard a phrase. Release BOOT to see the reply.",
    "A pet phrase was recognized offline.","Hold BOOT and say one pet phrase.",
    "Loading offline pet phrases.","Completed","Completed.","Complete","Done","Finished"};
  for(const auto* text:routine)if(!std::strcmp(response,text))return true;
  return !std::strncmp(response,"Heard: ",7)||!std::strncmp(response,"I heard: ",9);
}
void hw_ui_voice_status(bool listening,const char* response){
  char text[sizeof(g.voiceOverlay)]{};
  if(!routine_voice_status(response))std::snprintf(text,sizeof(text),"%s",response);
  const bool changed=std::strcmp(g.voiceOverlay,text)!=0;
  dismiss_voice_notice();g.listening=listening;
  std::memcpy(g.voiceOverlay,text,sizeof(text));
  // A hidden watchdog still releases the interaction gate if an adapter
  // disappears. Normal start/release/poll calls never replace scene objects.
  g.voiceOverlayUntil=listening?lv_tick_get()+11000:text[0]?lv_tick_get()+4000:0;
  if(changed)g.dirty=true;
}
void hw_ui_pet_reaction(UiPetExpression expression, unsigned char monster) {
  g.listening = false;g.voiceOverlay[0]=0;g.voiceOverlayUntil=0;
  dismiss_voice_notice();
  g.reaction = static_cast<unsigned>(expression) <= static_cast<unsigned>(UiPetExpression::Sleeping)
                   ? expression
                   : UiPetExpression::Neutral;
  g.reactionMonster = monster<g.s->monsterCount?monster:hw_ui_selected_monster();
  g.reactionUntil = lv_tick_get() + 3200;
  g.dirty = true;
}
bool hw_ui_nearby_greeting(unsigned char species, unsigned char stage) {
  if(!(g.hooks.link_owned&&g.hooks.link_owned())&&!g.developerNearby)return false;
  if (!g.s || !g.displayAwake || !g.s->settings.setupComplete || (g.panel != Panel::Nearby || !g.linkSessionActive) ||
      g.growthUntil || g.listening || g.s->pendingRecruitId || any_battle() ||
      g.s->event.type != EncounterType::None || g.greetingUntil > lv_tick_get())
    return false;
  bool awake = false;
  for (unsigned i = 0; i < g.s->partyCount; ++i)
    awake |= !g.s->monsters[g.s->party[i]].sleeping;
  if (!awake || species >= kSpeciesCount || stage < 1 || stage > 3)
    return false;
  g.guestSpecies = species;
  g.guestStage = stage;
  g.greetingUntil = lv_tick_get() + 4000;
  g.dirty = true;
  return true;
}
void hw_ui_set_display_awake(bool awake) {
  if(!awake)g.inputPending=false;
  g.displayAwake = awake;
  if (!awake) {
    if(g.linkSessionActive)end_link_session();
    g.battleHurtAt=g.battleVictoryAt=0;
    g.growthUntil = 0;
    g.growthStart = 0;
    g.greetingUntil = 0;
    g.reactionUntil = 0;
  } else {
    g.lastPetFrame = g.gameFrame = g.lastWalk = lv_tick_get();
    g.dirty = true;
    // Prepare the current scene while AMOLED brightness is still zero.
    if(g.s&&g.root)render();
  }
}
bool hw_ui_growth_active() { return g.displayAwake && g.growthUntil != 0; }
unsigned char hw_ui_selected_monster() {
  if (!g.s)
    return 0;
  if(g.panel==Panel::Showcase&&g.s->partyCount){const auto i=g.s->party[g.showcaseSlot%g.s->partyCount];if(i<g.s->monsterCount)return i;}
  return g.selected < g.s->monsterCount ? g.selected : g.s->partyCount ? g.s->party[0] : 0;
}
bool hw_ui_birthday_size(std::uint32_t &width, std::uint32_t &height) {
  width = height = 0;
  if (!g.s || g.panel != Panel::Birthday || !g.birthdayValid ||
      g.birthdayFingerprint != birthday_fingerprint())
    return false;
  width = 368;
  height = g.birthdayHeight;
  return true;
}
bool hw_ui_birthday_render_tile(std::uint32_t offsetY) {
  if (!g.s || g.panel != Panel::Birthday || !g.birthdayValid || offsetY >= g.birthdayHeight ||
      g.birthdayFingerprint != birthday_fingerprint())
    return false;
  g.birthdayExport = true;
  g.birthdayExportOffset = offsetY;
  g.dirty = true;
  render();
  lv_refr_now(nullptr);
  return g.birthdayRenderOk;
}
void hw_ui_birthday_export_end() {
  if (!g.s || g.panel != Panel::Birthday)
    return;
  g.birthdayExport = false;
  g.dirty = true;
  render();
  lv_refr_now(nullptr);
}
} // namespace hearthwild


namespace hearthwild { void hw_ui_large_keyboard(lv_obj_t* keyboard){configure_large_keyboard(keyboard);} }
