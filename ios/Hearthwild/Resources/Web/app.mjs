import { SPECIES, ABILITIES, PASSIVES, RECIPES, createGame, reduceGame, getStats, getBreedingPreview, getEggProgress, parseGame, GROWTH_STAGES, FOODS, CARE_ITEMS, getGrowth, getMood, STARTERS, getJourney, getWorldView, getStoryView, getPetTalkView, getMapEncounterView } from './engine.mjs?v=8.2';
import { StepTracker } from './motion.mjs?v=8.2';
import { mountPetGame } from './pet-games.mjs?v=8.2';
import { renderOnboarding } from './onboarding.mjs?v=8.2';
import { NativeWalking, isNativeWalkingAvailable } from './native-walking.mjs?v=8.2';
import { renderExpeditionPanel, renderExpeditionReport } from './expedition-view.mjs?v=8.2';
import { renderWorld, renderWorldPlaces, mountWorldMap } from './world-view.mjs?v=8.2';
import { renderStoryPanel, renderStoryJournal } from './story-view.mjs?v=8.2';
import { renderPocketHome, renderPocketNursery, renderPocketArena, pocketSprite } from './pocket-view.mjs?v=8.2';
import { createTownScene, moveTown, getTownInteraction, renderTown, createTownTrail, advanceTownTrail } from './town-view.mjs?v=8.2';
import { pixelSpriteMarkup, pixelSpriteFromSource, pixelItemMarkup, PIXEL_ITEMS } from './pixel-art.mjs?v=8.2';
import { mountDeviceControls } from './device-controls.mjs?v=8.2';
import { renderPetTalk } from './pet-talk-view.mjs?v=8.2';
import { createPetVoice } from './pet-voice.mjs?v=8.2';
import {createEncounterSound,renderMapEncounterPrompt} from './encounter-alert.mjs?v=8.2';

const devicePreview = new URLSearchParams(window.location?.search||'').get('device')==='waveshare';
if(devicePreview)document.body?.classList?.add('device-preview-screen');
const SAVE_KEY = devicePreview?'hearthwild-device-test-v1':'hearthwild-pocket-v1';
const developerTools = window.HearthwildDebug === true;
const ENCOUNTER_PREF_KEY=devicePreview?'hearthwild-device-encounters-v1':'hearthwild-encounters-v1';
let encounterPreferences={waitSeconds:15,sound:true};
try{const saved=JSON.parse(localStorage.getItem(ENCOUNTER_PREF_KEY)||'null');if(saved){if([15,30,60].includes(saved.waitSeconds))encounterPreferences.waitSeconds=saved.waitSeconds;if(typeof saved.sound==='boolean')encounterPreferences.sound=saved.sound;}}catch{}
const app = document.getElementById('app');
const modal = document.getElementById('modal');
const toast = document.getElementById('toast');
const escape = value => String(value ?? '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const number = value => Number(value || 0).toLocaleString();
const percent = value => Math.max(0, Math.min(100, Number(value) || 0));
const art = (id, className = '', alt = '') => Object.hasOwn(PIXEL_ITEMS,id)?pixelItemMarkup(id,{className,name:alt}):/^[A-Z]{2}\d{2}(?:-(?:baby|young))?$/.test(id)?pixelSpriteFromSource('./assets/'+id+'.svg',{name:alt,className}):'<img class="'+className+'" src="./assets/'+escape(id)+'.svg" alt="'+escape(alt)+'" draggable="false">';
const paths = {
  compass:'<circle cx="12" cy="12" r="9"/><path d="m16 8-2.5 5.5L8 16l2.5-5.5Z"/>',
  heart:'<path d="M20.8 4.6a5.4 5.4 0 0 0-7.6 0L12 5.8l-1.2-1.2a5.4 5.4 0 0 0-7.6 7.6L12 21l8.8-8.8a5.4 5.4 0 0 0 0-7.6Z"/>',
  egg:'<path d="M19 14c0 5-3 7-7 7s-7-2-7-7C5 8 9 3 12 3s7 5 7 11Z"/><path d="m6 14 4-2 3 3 5-3"/>',
  swords:'<path d="m4 3 10 10-3 3L2 6V3h2Zm16 0L10 13l3 3 9-10V3h-2ZM5 17l3 3m8-3 3 3M3 21l5-5m13 5-5-5"/>',
  coin:'<circle cx="12" cy="12" r="9"/><path d="m12 6 3 6-3 6-3-6Z"/>',
  meal:'<path d="M3 12h18a9 9 0 0 1-18 0ZM12 3v4m-5-3v3m10-3v3"/>',
  settings:'<path d="m9 3-.7 3-2.7 1L3 6.2l-1 3L4 11v2l-2 1.8 1 3 2.6-.8 2.7 1L9 21h4l.7-3 2.7-1 2.6.8 1-3-2-1.8v-2l2-1.8-1-3-2.6.8-2.7-1L13 3Z"/><circle cx="11" cy="12" r="3"/>',
  ticket:'<path d="M3 5h18v5a2 2 0 0 0 0 4v5H3v-5a2 2 0 0 0 0-4V5Z"/><path d="M15 5v3m0 3v2m0 3v3"/>',
  steps:'<path d="M8 10c-2 0-3-2-3-4s1-4 3-4 3 2 3 4-1 4-3 4Zm8 12c-2 0-3-2-3-4s1-4 3-4 3 2 3 4-1 4-3 4ZM6 13l4 1m4-4 4 1"/>',
  leaf:'<path d="M20 3C8 2 2 7 5 14s13 7 15-11Z"/><path d="M3 21 15 9"/>',
  spark:'<path d="m12 2 2.8 7.2L22 12l-7.2 2.8L12 22l-2.8-7.2L2 12l7.2-2.8L12 2Z"/>',
  shield:'<path d="m12 3 8 3v6c0 5-8 9-8 9s-8-4-8-9V6Z"/><path d="m8 12 3 3 5-6"/>',
  home:'<path d="m3 10 9-7 9 7M5 9v12h14V9M10 21v-7h4v7"/>',
  book:'<path d="M12 5C8 2 3 3 3 3v16s5-1 9 2c4-3 9-2 9-2V3s-5-1-9 2v16"/>',
  info:'<circle cx="12" cy="12" r="9"/><path d="M12 11v6m0-10v1"/>',
  plus:'<path d="M12 5v14M5 12h14"/>',
  moon:'<path d="M20 15A9 9 0 0 1 9 4a9 9 0 1 0 11 11Z"/>',
  sun:'<circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1 1m12 12 1 1M5 19l1-1M18 6l1-1"/>',
  play:'<path d="m9 5 10 7-10 7V5Z"/>',
  check:'<path d="m5 12 4 4L19 6"/>',
  close:'<path d="m6 6 12 12M6 18 18 6"/>',
  bag:'<path d="M5 7h14l2 14H3L5 7Zm4 0V5a3 3 0 0 1 6 0v2"/>',
  wood:'<path d="m5 19 14-14M5 6l13 13M5 6l3-3 13 13-3 3ZM3 17l3 4 4-3"/>',
  save:'<path d="M4 3h14l3 3v15H3V3h1Zm3 0v7h10V3M7 21v-7h10v7"/>',
  download:'<path d="M12 3v12m-5-5 5 5 5-5M4 16v5h16v-5"/>',
  bell:'<path d="M5 16h14l-2-3V9a5 5 0 0 0-10 0v4l-2 3Zm5 3h4"/>',
  merchant:'<path d="M3 9h18L19 3H5L3 9ZM5 10v11h14V10M9 21v-7h6v7"/><path d="M3 9c0 4 4 4 4 0 0 4 5 4 5 0 0 4 5 4 5 0 0 4 4 4 4 0"/>',
};
const icon = name => '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.65" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">'+(paths[name] || paths.spark)+'</svg>';
const btn = (label, action, options = {}) => '<button type="button" class="button '+(options.className||'')+'" data-action="'+action+'" '+(options.attrs||'')+' '+(options.disabled?'disabled':'')+'>'+(options.icon?icon(options.icon):'')+label+'</button>';
let saveError = '';
let state;
try {
  const raw = localStorage.getItem(SAVE_KEY);
  state = raw ? parseGame(raw) : null;
  if (raw && !state) saveError = 'This save could not be read. A new adventure is open; your previous data has not been overwritten. Export it from Settings if needed.';
} catch { saveError = 'Browser storage is unavailable. Export your save before closing this page.'; }
const rawWasInvalid = !!saveError && saveError.startsWith('This save');
state ||= createGame(Date.now() >>> 0);
const ui = { tab:state.battle?'battle':state.world.traveling?'trail':'companions', starterChoice:'', starterName:'', nativeStatus:{available:false,enabled:false,permission:'unknown',status:'idle'}, selectedPet:'', food:'meal', reaction:null, reactionCount:0, aId:'', bId:'', inheritedActives:[], inheritedPassives:[], plans:{}, roundKey:'', motion:{active:false,status:'stopped',message:'Phone step estimate is off.'}, freshSave:rawWasInvalid };
let toastTimer;
let ticker;
let failedToStart = false;
let gameCleanup = null;
let mapCleanup = null;
let deviceControls = null;
let mapBattleTimer=null;
const encounterSound=createEncounterSound({window,enabled:encounterPreferences.sound});
let voiceMonsterId = null;
// The iPhone wrapper has no microphone integration; keep its text controls available.
const petVoice=createPetVoice({window:isNativeWalkingAvailable()?null:window,
  onStatus:status=>{
    const label=document.getElementById('pet-voice-status'),button=document.getElementById('pet-listen-button');
    if(ui.menu==='talk'&&label)label.textContent=status.message;
    if(ui.menu==='talk'&&button){button.textContent=status.listening?'Stop listening':'Listen';button.setAttribute?.('aria-pressed',String(status.listening));}
  },
  onTranscript:text=>sayPetPhrase(text,voiceMonsterId)
});
ui.talkDraft='';
ui.zoom=1;ui.menu=null;ui.townInterior=null;ui.townPosition=null;ui.townTrail=null;
let awayReturnAt = Date.now();

function persist() {
  if (ui.freshSave) return false;
  try { localStorage.setItem(SAVE_KEY, JSON.stringify(state)); saveError = ''; return true; }
  catch { saveError = 'Your browser could not save progress. Export your save in Settings before closing.'; return false; }
}
function notify(message, error = false) {
  if (!message) return;
  toast.textContent = message;
  toast.className = 'toast visible'+(error?' error':'');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => toast.classList.remove('visible'), 4800);
}
function saveEncounterPreferences(){try{localStorage.setItem(ENCOUNTER_PREF_KEY,JSON.stringify(encounterPreferences));}catch{}}
function currentMapEncounter(){return getMapEncounterView({...state,now:Math.max(state.now,Date.now())});}
function maybeStartMapEncounter(previous){
  const added=state.totalSteps-previous.totalSteps;
  if(ui.tab!=='trail'||ui.townInterior||!previous.world.traveling||previous.battle||previous.event||state.battle||state.event||ui.freshSave||!getJourney(state).introComplete||document.visibilityState==='hidden'||added<=0||Math.floor((previous.stepRemainder+added)/300)<1||!state.tickets)return false;
  state=reduceGame(state,{type:'START_MAP_ENCOUNTER',waitSeconds:encounterPreferences.waitSeconds,now:Date.now()});
  const id=state.battle?.id||state.event?.id;
  if(!id)return false;
  if(modal.open)closeModal();
  clearTimeout(toastTimer);toast.classList.remove('visible');
  const played=encounterSound.play(id);
  if(!played&&devicePreview&&encounterPreferences.sound)window.parent?.postMessage?.({type:'hearthwild:encounter-alert',id,enabled:true},window.location.origin);
  return true;
}
function clearMapBattleTimer(){if(mapBattleTimer!==null)clearTimeout(mapBattleTimer);mapBattleTimer=null;}
function updateMapCountdown(){
  const view=currentMapEncounter(),node=document.getElementById('map-encounter-countdown');
  if(node&&view)node.textContent=view.mode==='waiting'?'Auto battle in '+view.remainingSeconds+' s':view.mode==='manual'?'You are in command.':'Auto battle finished. Review the result.';
  const actions=document.getElementById('map-encounter-actions');if(actions&&view?.mode!=='waiting')actions.hidden=true;
}
function syncMapBattleTimer(){
  clearMapBattleTimer();
  const view=currentMapEncounter();
  if(!view||view.mode!=='waiting'||view.status!=='active'||document.visibilityState==='hidden')return;
  const id=view.battleId,delay=Math.max(20,Math.min(1000,view.deadline-Math.max(state.now,Date.now())));
  mapBattleTimer=setTimeout(()=>{
    mapBattleTimer=null;
    const current=currentMapEncounter();
    if(!current||current.battleId!==id||current.mode!=='waiting'||current.status!=='active'||document.visibilityState==='hidden')return;
    if(current.canAuto)dispatch({type:'AUTO_MAP_BATTLE',battleId:id},{quiet:true});
    else{updateMapCountdown();syncMapBattleTimer();}
  },delay);
}
function claimMapBattle(id){
  const view=currentMapEncounter();if(!view||view.mode!=='waiting'||view.status!=='active'||view.battleId!==id)return false;
  clearMapBattleTimer();state=reduceGame(state,{type:'CLAIM_MAP_BATTLE',battleId:id,now:Date.now()});persist();updateMapCountdown();return true;
}
function encounterSettings(){
  showModal('Battle alerts','<p class="pocket-care-meta">Walking on the overworld map can bring an encounter. A wild battle waits for your choice, then fights automatically if you leave it waiting.</p><section class="modal-section"><h3>Time to choose</h3><p class="pocket-care-meta">Applies to the next map encounter. Choose any command to take over a fight.</p><div class="pocket-actions-grid">'+[15,30,60].map(seconds=>btn(seconds+' seconds'+(encounterPreferences.waitSeconds===seconds?' · selected':''),'set-map-wait',{attrs:'data-seconds="'+seconds+'" aria-pressed="'+(encounterPreferences.waitSeconds===seconds)+'"',className:'secondary'})).join('')+'</div></section><section class="modal-section"><h3>Encounter sound</h3><p class="pocket-care-meta">A short chime announces a map encounter. Your browser may need a tap inside the game to enable sound.</p>'+btn(encounterPreferences.sound?'Sound on':'Sound off','toggle-encounter-sound',{icon:'bell',className:'secondary block'})+'</section>');ui.menu='encounter-settings';
}
function dispatch(action, { quiet = false, repaint = true } = {}) {
  try {
    const previous=state;
    state = reduceGame(state, { now: Date.now(), ...action });
    const spawned=action.type==='ADD_STEPS'?maybeStartMapEncounter(previous):false;
    persist();
    if (state.battle?.status === 'active' && (spawned||['EXPLORE','START_MAP_ENCOUNTER','PRACTICE','CHALLENGE_TOWN_BOSS'].includes(action.type))) ui.tab = 'battle';
    if (repaint) render();
    if(spawned&&state.event)menuAdventures();
    if (!quiet&&!spawned) notify(state.notice);
  } catch (error) {
    console.error('Hearthwild action failed', action.type, error);
    notify('That action could not finish. Your saved adventure is still here.', true);
  }
}
const tracker = new StepTracker({
  onSteps: steps => dispatch({type:'ADD_STEPS',steps,source:'motion'}, {quiet:true,repaint:ui.tab==='trail'}),
  onStatus: status => {
    ui.motion = status;
    if (ui.tab === 'trail') render();
    if (['denied','unsupported','paused'].includes(status.status)) notify(status.message);
  }
});

const nativeWalker = new NativeWalking({
  onStatus:payload=>{
    ui.nativeStatus={...ui.nativeStatus,...payload};
    if(ui.tab==='trail'&&getJourney(state).introComplete)render();
  },
  onCredit:async credit=>{
    if(!getJourney(state).introComplete||ui.freshSave||document.visibilityState==='hidden')return false;
    const beforeCredit=state;
    const previous=state.stepSources.native||0;
    const remainder=state.stepRemainder;
    state=reduceGame(state,{type:'ADD_STEPS',source:'native',now:Date.now(),...credit});
    if((state.nativeTotals?.[credit.installationId]??-1)<credit.totalSteps)return false;
    const added=(state.stepSources.native||0)-previous;
    if(added>0&&beforeCredit.world.traveling&&credit.start<awayReturnAt&&state.expedition?.enabled&&!state.expedition.paused){
      const budget=Math.min(state.tickets,Math.floor((remainder+added)/300));
      if(budget>0)state=reduceGame(state,{type:'RESOLVE_EXPEDITION',maxEncounters:budget,steps:added,source:'native',now:Date.now()});
    }
    const spawned=added>0&&credit.start>=awayReturnAt?maybeStartMapEncounter(beforeCredit):false;
    if(spawned&&state.battle)ui.tab='battle';
    const saved=persist();
    if(saved){
      render();
      if(spawned&&state.event)menuAdventures();
      if(added>0&&!spawned)notify('Welcome back. '+number(added)+' iPhone steps brought home.');
      presentReturnJournal();
    }
    return saved;
  }
});
async function refreshNativeWalking() {
  if(!isNativeWalkingAvailable())return;
  try {
    const status=await nativeWalker.status();
    if(status.enabled&&getJourney(state).introComplete)await nativeWalker.sync();
  } catch(error) {
    ui.nativeStatus={...ui.nativeStatus,status:'error',message:error.message};
    if(ui.tab==='trail')render();
  }
}
function screenOffInfo() {
  showModal('The little road, screen off','<section class="modal-section"><h3>On your iPhone</h3><p>Screen-off walking needs the installed Hearthwild iPhone app and Motion & Fitness permission. Your phone records steps while its screen is locked; reopen the game to bring them home.</p></section><section class="modal-section"><h3>In Safari</h3><p>This browser version offers a motion estimate while the screen stays open. Adding the website to your Home Screen does not connect native step history.</p></section><section class="modal-section"><h3>A little practical note</h3><p>The iPhone app can recover up to seven days of recorded walking after you enable it. A fully powered-off phone cannot record new steps.</p></section>'+btn('Back to the trail','close-modal',{className:'primary block'}));
}
function walkingPanel() {
  const native=isNativeWalkingAvailable(),status=ui.nativeStatus,steps=state.stepSources;
  const nativeUnavailable=native&&status.available===false&&status.status!=='idle';
  const label=native?(status.enabled?'iPhone walking is enabled':'Enable iPhone step history'):(ui.motion.active?'Walking estimate on':state.stepRemainder+' / 300 to the next encounter');
  return '<section class="panel walk-panel"><div><div class="eyebrow">YOUR LITTLE ROAD</div><div class="step-number">'+number(state.totalSteps)+'<span>steps credited</span></div><div class="walk-label '+(native&&status.enabled||ui.motion.active?'motion-live':'')+'">'+icon('steps')+escape(label)+'</div><div class="walk-progress" role="progressbar" aria-label="Steps toward next encounter" aria-valuemin="0" aria-valuemax="300" aria-valuenow="'+state.stepRemainder+'"><span style="width:'+percent(state.stepRemainder/3)+'%"></span></div></div><div class="walk-actions">'+(native?btn(nativeUnavailable?'Steps unavailable':status.enabled?'Sync iPhone steps':'Enable walking','native-walk',{icon:'steps',className:'secondary',disabled:nativeUnavailable}):btn(ui.motion.active?'Stop walking':'Start walking','motion',{icon:ui.motion.active?'moon':'steps',className:'secondary'}))+(developerTools?btn('Demo walk +300','demo-walk',{icon:'plus',className:'compact'}):'')+'</div><div class="walk-footnote">'+icon('info')+'<div><p>'+(native?'Once enabled, lock your screen and walk. Reopen Hearthwild to collect your phone’s recorded steps. No GPS is needed.':'Safari estimates steps only while this screen is open. Locked-screen walking needs the installed iPhone app.')+'</p><p>'+number(steps.native||0)+' iPhone · '+number(steps.motion)+' estimated'+(steps.demo>0||developerTools?' · '+number(steps.demo)+' developer steps':'')+'.</p><button type="button" class="small-link" data-action="screen-off-info">How screen-off walking works</button>'+(native&&status.message?'<p>'+escape(status.message)+'</p>':'')+'</div></div></section>';
}
function journeyPanel() {
  const journey=getJourney(state);
  if(state.onboarding.legacy)return '<section class="panel new-opening"><div><div class="eyebrow">A NEW FIRST CHAPTER</div><h2>One little companion. An earned beginning.</h2><p>Your current collection is safe. Start a new adventure to meet Mira and raise Dewdrop, your one little slime.</p></div>'+btn('Try the new opening','reset-confirm',{className:'secondary'})+'</section>';
  if(journey.secondCaught)return '';
  const starter=monster(journey.starterId),ready=journey.canRecruit;
  return '<section class="panel journey-panel '+(ready?'ready':'')+'"><div class="journey-heading"><span class="journey-icon">'+icon(ready?'heart':'book')+'</span><div><div class="eyebrow">MIRA’S FIRST LESSON</div><h2>'+escape(ready?'Ready for another little heart':journey.title)+'</h2><p>'+escape(ready?'Your starter has learned to trust you. Win your next wild encounter to welcome a second Baby.':journey.description)+'</p></div></div>'+(!ready?'<div class="journey-checks">'+journey.requirements.map(r=>'<div class="journey-check '+(r.done?'done':'')+'"><span>'+icon(r.done?'check':r.id==='growth'?'leaf':r.id==='bond'?'heart':'compass')+'</span><div><strong>'+escape(r.label)+'</strong><small>'+(r.id==='growth'?(starter?getGrowth(starter).name:'Baby')+' / Young':Math.min(r.current,r.target)+' / '+r.target)+'</small></div></div>').join('')+'</div>':'')+'<div class="journey-actions">'+btn(ready?'Find our next friend':'Take the little road','tab',{attrs:'data-tab="trail"',className:'compact '+(ready?'primary':'secondary')})+'</div></section>';
}

const monster = id => state.monsters.find(m => m.id === id);
const species = m => SPECIES[m.speciesId] || {name:'Companion',family:'Grove',tier:1,role:'support'};
const party = () => state.party.map(monster).filter(Boolean);
function needMeter(label, value, kind) {
  return '<div class="need-row '+kind+'"><span>'+label+'</span><div class="track"><span style="width:'+percent(value)+'%"></span></div><strong>'+Math.round(value)+'</strong></div>';
}
function shell(content) {
  return '<div class="app-shell"><header class="topbar"><div class="brand">'+art('icon','','')+'<div><div class="brand-name">Hearthwild</div><p>Take the little road home</p></div></div><div class="top-actions"><div class="resources"><span class="resource" aria-label="'+state.gold+' gold">'+icon('coin')+number(state.gold)+'</span><span class="resource" aria-label="'+state.items.meal+' meals">'+icon('meal')+number(state.items.meal)+'</span></div><button id="encounter-sound" type="button" class="icon-button" data-action="toggle-encounter-sound" aria-pressed="'+encounterPreferences.sound+'" aria-label="Encounter sound '+(encounterPreferences.sound?'on':'off')+'">'+icon('bell')+'</button><button type="button" class="icon-button" data-action="story-journal" aria-label="Story journal">'+icon('book')+'</button><button type="button" class="icon-button" data-action="settings" aria-label="Settings and save backup">'+icon('settings')+'</button></div></header><nav class="main-nav" aria-label="Game sections">'+[['trail','compass','Trail'],['companions','heart','Pets'],['nursery','egg','Nursery'],['battle','swords','Arena']].map(([tab,ico,label])=>'<button type="button" class="nav-button '+(ui.tab===tab?'active':'')+'" data-action="tab" data-tab="'+tab+'" aria-current="'+(ui.tab===tab?'page':'false')+'">'+icon(ico)+'<span>'+label+'</span></button>').join('')+'</nav><main class="content">'+(saveError?'<p class="save-warning" role="alert">'+escape(saveError)+'</p>':'')+content+'</main><footer class="footer-note"><span>'+icon('save')+'Saved on this browser · '+state.completed+' encounters</span><span class="version">Slime stories · v0.3</span><button type="button" data-action="help">Field guide</button></footer></div>';
}
function trail() {
  const world=getWorldView(state),story=getStoryView(state),busy=!!(state.battle||state.event);
  const waiting=state.event?eventPanel(state.event):'<section class="panel explore-panel"><div class="explore-top"><span class="ticket-illustration">'+icon('ticket')+'</span><div><h2>'+state.tickets+' little '+(state.tickets===1?'adventure':'adventures')+' waiting</h2><p>Every 300 credited steps earns one encounter and supplies.</p></div></div>'+btn(state.battle?'Return to your battle':state.tickets?'See what’s out there':'Take a walk to earn an encounter',state.battle?'return-battle':'explore',{icon:state.battle?'swords':'compass',className:'primary block',disabled:!state.battle&&!state.tickets})+'</section>';
  return (story.currentTown?renderStoryPanel(story,{busy}):'')+renderWorld(world,{zoomFeathers:state.items.ZoomFeather||0,busy})+(!story.currentTown?renderStoryPanel(story,{busy}):'')+journeyPanel()+'<div class="trail-layout"><div>'+walkingPanel()+renderExpeditionPanel(state.expedition,{native:isNativeWalkingAvailable(),busy,tickets:state.tickets,developer:developerTools})+waiting+'<div class="inventory-strip"><span>'+icon('wood')+state.items.wood+' wood</span><span>'+icon('leaf')+state.items.stone+' stone</span><span>'+icon('spark')+state.items.dust+' dust</span></div></div><aside class="sidebar"><section class="panel paper"><div class="panel-heading"><h2>Your trail team</h2><button type="button" class="small-link" style="color:var(--ink)" data-action="tab" data-tab="companions">Visit</button></div>'+party().map(m=>'<div class="team-mini">'+creatureArt(m,'',m.name)+'<div class="team-mini-details"><div class="name">'+escape(m.name)+'</div><p class="micro">'+escape(species(m).family)+' · '+getGrowth(m).name+' · Lv. '+m.level+'</p><div class="tiny-meter" aria-label="Energy '+m.energy+'"><span style="width:'+percent(m.energy)+'%"></span></div></div></div>').join('')+'<p class="micro" style="margin-top:12px">The types in this team determine which terrain you can cross.</p></section><section class="panel"><div class="side-note"><div class="note-icon">'+icon('egg')+'</div><div><h3>First, a little growing</h3><p>Every companion begins as a Baby. Two Adults can begin a new bloodline when you are ready.</p></div></div>'+btn('Visit the nursery','tab',{attrs:'data-tab="nursery"',className:'compact secondary block'})+'</section><section class="panel"><div class="eyebrow">YOUR CREATURE JOURNAL</div><div class="row" style="justify-content:space-between;margin-top:12px"><h2 style="font-size:2rem">'+state.journal.length+' <span class="subtle">/ '+Object.keys(SPECIES).length+'</span></h2>'+icon('book')+'</div><p class="subtle" style="margin-top:8px">One friendship at a time.</p><button type="button" class="small-link" data-action="journal">Open journal</button></section></aside></div>';
}
function worldShop(){
  const world=getWorldView(state);
  if(!['home','town'].includes(world.current.type)){notify('Visit a discovered town to browse its shops.');return;}
  if(world.current.shopOpen===false){notify('Calm the town guardian and bring back its light before the shops can reopen.');return;}
  showModal(world.current.name+' · Village shop','<p class="subtle">Warm meals, care supplies, and a little magic for the road.</p>'+petShop()+'<section class="modal-section"><h3>Zoom Feather · '+number(state.items.ZoomFeather)+' owned</h3><p>Use one to return to a checkpoint you have visited. It never uncovers a new destination.</p>'+btn('Buy one · 35 gold','buy',{attrs:'data-item="ZoomFeather"',className:'secondary',disabled:state.gold<35||!!state.battle||!!state.event})+'</section>');
}

function eventPanel(event) {
  const isShop = event.type === 'merchant';
  return '<section class="panel event-card"><div class="event-icon">'+icon(isShop?'merchant':event.type==='clue'?'book':'bag')+'</div><div class="eyebrow">TRAIL ENCOUNTER</div><h2 style="margin-top:8px">'+escape(event.title)+'</h2><p>'+escape(event.text)+'</p>'+(isShop?'<div class="merchant-stock"><div class="stock-row"><div><strong>Two trail meals</strong><p>Feed your hungry companions.</p></div>'+btn('Buy 2 · 10 gold','buy',{attrs:'data-item="meal"',className:'compact',disabled:state.gold<10})+'</div><div class="stock-row"><div><strong>Emberseed</strong><p>A catalyst for Bramblebuck.</p></div>'+btn('Buy · 50 gold','buy',{attrs:'data-item="Emberseed"',className:'compact',disabled:state.gold<50})+'</div></div>'+btn('Continue along the trail','leave-event',{className:'secondary block'}):btn(event.type==='clue'?'Keep this discovery':'Collect the supplies','claim-event',{className:'primary block',icon:event.type==='clue'?'book':'bag'}))+'</section>';
}

const FOOD_ART={meal:'food-meal',berry:'food-berry',stew:'food-stew'};
const MOOD_WORDS={grumpy:'A little grumpy',sleepy:'Sleepy little soul',affectionate:'Feeling loved',playful:'Ready for mischief'};
function creatureSrc(m) {
  const stage=getGrowth(m).stage;
  return './assets/'+m.speciesId+(stage===1?'-baby':stage===2?'-young':'')+'.svg';
}
function creatureArt(m,className='',alt='') {
  return pixelSpriteMarkup({speciesId:m.speciesId,stage:getGrowth(m).stage,name:alt||m.name,className:'pet-sprite stage-'+getGrowth(m).stage+' mood-'+getMood(m)+' '+className,pose:getMood(m)==='sleepy'?'sleepy':'idle'});
}
function chosenPet() {
  if(!monster(ui.selectedPet))ui.selectedPet=state.monsters[0]?.id||'';
  return monster(ui.selectedPet);
}
function growthTrack(m) {
  const g=getGrowth(m);
  return '<section class="growth-track" aria-label="'+escape(m.name)+' growth"><div class="growth-stage-labels">'+GROWTH_STAGES.map(stage=>'<span class="'+(g.stage>=stage.stage?'reached':'')+'">'+(g.stage>stage.stage?icon('check'):'<i>'+stage.stage+'</i>')+stage.name+'</span>').join('')+'</div><div class="growth-bar" role="progressbar" aria-label="Growth to '+(g.canBreed?'Adult':g.stage===1?'Young':'Adult')+'" aria-valuenow="'+Math.round(g.progress)+'" aria-valuemin="0" aria-valuemax="100"><span style="width:'+percent(g.progress)+'%"></span></div><p class="micro">'+(g.canBreed?'Adult · Ready to breed':g.remaining+' growth to '+(g.stage===1?'Young':'Adult')+' · '+g.xp+' total growth')+'</p></section>';
}
function reactionText(kind,m,score) {
  const grumpy=getMood(m)==='grumpy',sleepy=getMood(m)==='sleepy';
  const lines={
    pet:grumpy?['Hmph. You may continue.','I am NOT pouting.','Fine. One more little scratch.']:sleepy?['Mmm… five more minutes.','A sleepy little purr.']:['Heehee! That tickles!','Again! Again!','I meant to jiggle like that.','I like you, big human.'],
    feed:grumpy?['Fine. I suppose I WAS hungry.']:['Nom nom. Excellent choice.','A happy tummy wiggle!','For me? You shouldn’t have!'],
    play:['Watch my very important dance.','I have so many little moves!','You are officially my favorite.'],
    wash:['Bubbles! I meant to do that.','Sparkly. Fluffy. Slightly offended.','Nobody saw that splash, right?'],
    rest:['Zzz… do not disturb the tiny royalty.','Just resting my very important eyes.'],
    item:['Ooh! I feel a little bigger inside.','My training montage starts now.','A present? For little old me?'],
    game:['Did you see that? '+Math.round(score||0)+' points!','We make a very good team.','I was magnificent. You helped.']
  };
  const list=lines[kind]||lines.pet;
  return list[ui.reactionCount%list.length];
}
function petInteract(action,kind='pet',score) {
  const before=monster(action.monsterId);
  if(!before)return;
  const previous=JSON.stringify(before),oldStage=getGrowth(before).stage;
  dispatch(action,{quiet:true,repaint:false});
  const after=monster(action.monsterId);
  if(!after)return;
  const changed=previous!==JSON.stringify(after),grew=getGrowth(after).stage>oldStage;
  ui.reactionCount++;
  ui.reaction={id:after.id,kind:grew?'grow':changed?kind:'attitude',message:grew?'Look at me! I’m '+getGrowth(after).name+' now!':changed?reactionText(kind,before,score):state.notice,at:Date.now()};
  render();
  if(grew)notify(state.notice);
}
function petGame(gameId) {
  const m=chosenPet();if(!m)return;
  if(state.battle||state.event){notify('Finish your current encounter before a game.');return;}
  if(m.energy<6){notify(m.name+' needs a little rest before playing.');return;}
  showModal(gameId==='memory'?'Memory Match':'Berry Catch','<div id="pet-game-mount" class="pet-game-mount"></div>');
  gameCleanup=mountPetGame(document.getElementById('pet-game-mount'),{
    gameId,monsterName:m.name,monsterArt:creatureSrc(m),
    onComplete:result=>{
      closeModal();
      petInteract({type:'GAME_RESULT',monsterId:m.id,...result},'game',result.score);
      notify(state.notice);
    },
    onCancel:()=>{closeModal();notify('Game put away. No rewards or penalties.');}
  });
}
function gameCards(m) {
  return '<div class="pet-game-cards">'+[['berry-catch','leaf','Berry Catch','Catch the berry in the right lane. Eight quick rounds.'],['memory','book','Memory Match','Find four matching pairs together.']].map(([game,ico,name,desc])=>'<button type="button" class="pet-game-card" data-action="pet-game" data-game="'+game+'" '+(state.battle||state.event||!m||m.energy<6?'disabled':'')+'><span class="game-card-icon">'+icon(ico)+'</span><span><strong>'+name+'</strong><small>'+desc+'</small></span>'+icon('play')+'</button>').join('')+'</div>';
}
function petShop() {
  const shopBlocked=getWorldView(state).current.shopOpen===false;
  if(shopBlocked)return '<section class="panel pet-shop"><h3>The town is waiting for its light.</h3><p class="subtle">Calm its unruly guardian before the supplies shop can reopen. Your own food and care items still work.</p>'+btn('Find the town guardian','tab',{attrs:'data-tab="trail"',className:'secondary compact'})+'</section>';
  const products=[...Object.values(FOODS),...Object.values(CARE_ITEMS),{id:'Emberseed',name:'Emberseed',price:50,quantity:1,icon:'sun',description:'A catalyst for the Bramblebuck recipe.'}];
  return '<details class="panel pet-shop"><summary>'+icon('merchant')+'Food & care shop<span class="micro">Meals, toys & a little growing magic</span></summary><div class="pet-shop-grid">'+products.map(item=>'<div class="pet-shop-item"><div class="shop-item-top">'+(FOOD_ART[item.id]?art(FOOD_ART[item.id],'food-icon',''):icon(item.icon))+'<strong>'+escape(item.name)+'</strong><span class="tag">×'+(state.items[item.id]||0)+'</span></div><p>'+escape(item.description)+'</p>'+btn((item.quantity>1?item.quantity+' for ':'')+item.price+' gold','buy',{attrs:'data-item="'+item.id+'"',className:'compact secondary block',disabled:!!state.battle||state.gold<item.price})+'</div>').join('')+'</div></details>';
}
function companions() {
  const m=chosenPet();
  if(!m)return '<div class="empty-state">'+art('GR01-baby','','A baby Spriggle')+'<h1>A quiet little hearth</h1><p>The shelter can lend you a baby companion to help find your feet.</p>'+btn('Visit the shelter','shelter',{className:'primary'})+'</div>';
  const g=getGrowth(m),mood=getMood(m),reaction=ui.reaction?.id===m.id&&Date.now()-ui.reaction.at<6500?ui.reaction:null;
  const food=FOODS[ui.food]||FOODS.meal;
  return '<div class="section-head pet-page-heading"><div><div class="eyebrow">LITTLE CREATURES. BIG FEELINGS.</div><h1>At home with '+escape(m.name)+'</h1><p class="subtle">A little attention goes a long way. Tap your companion and say hello.</p></div><span class="tag gold">'+g.name+' · '+g.stage+' of 3</span></div><div class="pet-selector" aria-label="Choose a companion">'+state.monsters.map(other=>'<button type="button" class="pet-choice '+(other.id===m.id?'selected':'')+'" data-action="choose-pet" data-id="'+other.id+'" aria-pressed="'+(other.id===m.id)+'">'+creatureArt(other,'',other.name)+'<span>'+escape(other.name)+'</span><small>'+getGrowth(other).name+'</small></button>').join('')+'</div><div class="pet-home-layout"><div><section class="pet-room mood-'+mood+' '+(reaction?'react-'+reaction.kind:'')+'"><img class="pet-room-background" src="./assets/pet-room.svg" alt="A cozy monster playroom with a warm hearth, bed, and toys"><div class="room-top"><span class="room-label">'+icon('home')+'THE LITTLE HEARTH</span><span class="mood-tag">'+icon(mood==='sleepy'?'moon':mood==='grumpy'?'sun':'heart')+MOOD_WORDS[mood]+'</span></div><div class="pet-thought '+(reaction?'spoken':'')+'" aria-live="polite">'+escape(reaction?.message||(mood==='grumpy'?'Excuse me. This tiny tummy is empty.':mood==='sleepy'?'My eyes are just… resting.':mood==='affectionate'?'My favorite human is home!':'Psst. A little belly scratch?'))+'</div><button type="button" class="pet-body" data-action="pet" data-id="'+m.id+'" aria-label="Pet '+escape(m.name)+'" '+(state.battle?'disabled':'')+'>'+creatureArt(m,'hero-pet',m.name)+'<span class="pet-ground-shadow"></span><span class="pet-effect-burst" aria-hidden="true">'+(reaction?.kind==='feed'?icon('meal'):reaction?.kind==='rest'?'Zzz':icon(reaction?.kind==='wash'?'spark':reaction?.kind==='grow'?'spark':'heart'))+'</span></button><div class="pet-room-caption">'+(reaction?.kind==='grow'?'A new chapter. Same little friend.':'Tap for a little jiggle. Expect a little attitude.')+'</div></section><section class="panel pet-growth-panel"><div class="pet-name-line"><div><h2>'+escape(m.name)+'</h2><p class="subtle">'+escape(species(m).family)+' · '+escape(species(m).role)+' · Battle Lv. '+m.level+'</p></div><button type="button" class="small-link" data-action="details" data-id="'+m.id+'">Stats & abilities</button></div>'+growthTrack(m)+'</section><section class="panel feeding-panel"><div class="panel-heading"><h2>A tiny feast</h2><span class="micro">Choose, then feed</span></div><div class="food-tray">'+Object.values(FOODS).map(f=>'<button type="button" class="food-choice '+(f.id===ui.food?'selected':'')+'" data-action="food-choice" data-food="'+f.id+'" aria-pressed="'+(f.id===ui.food)+'">'+art(FOOD_ART[f.id],'',f.name)+'<strong>'+escape(f.name)+'</strong><span>×'+(state.items[f.id]||0)+'</span></button>').join('')+'</div><p class="subtle food-description">'+escape(food.description)+'</p><p class="micro food-reward-note">The first three meals each day give growth. Later meals still fill a hungry tummy.</p>'+btn('Feed '+escape(food.name),'feed-pet',{icon:'meal',className:'primary block',attrs:'data-id="'+m.id+'"',disabled:!!state.battle||!(state.items[food.id]>0)})+'</section>'+petShop()+'</div><aside class="pet-care-column"><section class="panel"><div class="panel-heading"><h2>How are you, little one?</h2>'+icon('heart')+'</div><div class="need-meters pet-needs">'+needMeter('Bond',m.bond,'bond')+needMeter('Energy',m.energy,'energy')+needMeter('Hunger',m.hunger,'hunger')+needMeter('Clean',m.cleanliness??75,'clean')+'</div><p class="micro">A higher Hunger number means a hungrier little tummy.</p><div class="pet-care-actions">'+btn('Belly scratch','pet',{icon:'heart',attrs:'data-id="'+m.id+'"',disabled:!!state.battle})+btn('Play together','care',{icon:'play',attrs:'data-id="'+m.id+'" data-kind="play"',disabled:!!state.battle})+btn('Wash up','care',{icon:'spark',attrs:'data-id="'+m.id+'" data-kind="wash"',disabled:!!state.battle})+btn('Tuck in','care',{icon:'moon',attrs:'data-id="'+m.id+'" data-kind="rest"',disabled:!!state.battle})+'</div></section><section class="panel"><div class="panel-heading"><h2>Let’s play</h2><span class="tag">Games</span></div>'+gameCards(m)+'<p class="micro" style="margin-top:13px">First three rounds of each game today help your companion grow. You can keep playing for fun.</p></section><section class="panel"><div class="panel-heading"><h2>A little helping hand</h2>'+icon('bag')+'</div><div class="care-item-list">'+Object.values(CARE_ITEMS).map(item=>'<div class="care-item-row"><span class="care-item-symbol">'+icon(item.icon)+'</span><div><strong>'+escape(item.name)+' <span class="micro">×'+(state.items[item.id]||0)+'</span></strong><p>'+escape(item.description)+'</p>'+btn('Use on '+escape(m.name),'use-item',{attrs:'data-id="'+m.id+'" data-item="'+item.id+'"',className:'compact secondary',disabled:!!state.battle||!(state.items[item.id]>0)})+'</div></div>').join('')+'</div></section><section class="panel"><div class="side-note"><div class="note-icon">'+icon('swords')+'</div><h3>Ready for the Arena?</h3><p>Every stage can train. Adults are the only ones who can breed.</p></div>'+btn('Visit the Arena','tab',{attrs:'data-tab="battle"',className:'secondary block',icon:'swords'})+'<button type="button" class="small-link" data-action="party" data-id="'+m.id+'" '+(state.battle?'disabled':'')+'>'+(state.party.includes(m.id)?'Let this companion leave the trail team':'Add this companion to the trail team')+'</button></section></aside></div><p class="subtle pet-away-note">Your companions don’t lose bond just because you are away. Growth comes from what you do together.</p>';
}
function battleView() {
  if(state.battle)return battleCore();
  const m=chosenPet();
  return '<div class="section-head"><div><div class="eyebrow">PLAY. PRACTICE. GROW TOGETHER.</div><h1>The little Arena</h1><p class="subtle">A quick game, a brave little battle, and plenty of room to grow.</p></div><span class="tag gold">Every stage welcome</span></div><div class="arena-layout"><section class="panel arena-pet-panel">'+(m?'<div class="arena-pet-art">'+creatureArt(m,'',m.name)+'</div><h2>'+escape(m.name)+'</h2><p class="subtle">'+getGrowth(m).name+' · '+MOOD_WORDS[getMood(m)]+'</p><label class="eyebrow" for="arena-pet-select" style="display:block;margin:20px 0 8px">PLAY WITH</label><select class="select" id="arena-pet-select" style="width:100%">'+state.monsters.map(other=>'<option value="'+other.id+'" '+(other.id===m.id?'selected':'')+'>'+escape(other.name)+' · '+getGrowth(other).name+'</option>').join('')+'</select>'+growthTrack(m):'<p class="subtle">Visit your pets to choose a companion.</p>')+'</section><div><section class="panel"><div class="panel-heading"><h2>Little games, big grins</h2>'+icon('play')+'</div>'+gameCards(m)+'<p class="subtle" style="margin-top:18px">Games build bond and growth. Results use energy and make your companion a little hungry.</p></section><section class="panel arena-battle-panel"><div class="eyebrow">THE BATTLE ARENA</div><h2>Show them your little roar.</h2><div class="arena-lineup">'+party().map(other=>creatureArt(other,'',other.name)).join('')+'</div><p class="subtle">Your trail team takes on an AI challenger. First three Arena matches per companion each day earn growth; no permanent losses.</p><div class="action-stack" style="margin-top:20px">'+btn('Enter the battle Arena','arena-battle',{icon:'swords',className:'primary',disabled:!party().length||!!state.event})+btn('A friendly practice first','practice',{icon:'shield',className:'secondary',disabled:!party().length||!!state.event})+'</div></section></div></div>';
}

function ensureParents() {
  if (!monster(ui.aId)) ui.aId=state.monsters[0]?.id||'';
  if (!monster(ui.bId)||ui.aId===ui.bId) ui.bId=state.monsters.find(m=>m.id!==ui.aId)?.id||'';
}
function nursery() {
  ensureParents();
  const a=monster(ui.aId),b=monster(ui.bId);
  const preview = a&&b?getBreedingPreview(state,a.id,b.id,ui.inheritedActives,ui.inheritedPassives):null;
  const options = (chosen, other) => state.monsters.map(m=>'<option value="'+m.id+'" '+(m.id===chosen?'selected':'')+' '+''+'>'+escape(m.name)+' · '+getGrowth(m).name+'</option>').join('');
  const skills = [...new Set([...(a?.actives||[]),...(b?.actives||[])])];
  const traits = [...new Set([...(a?.passives||[]),...(b?.passives||[])])];
  return '<div class="section-head"><div><div class="eyebrow">SOULWEAVING</div><h1>The little nursery</h1><p class="subtle">Two stories become a new beginning. Choose the abilities your next companion will carry.</p></div><span class="tag gold">4 active + 2 passive</span></div><div class="nursery-layout"><div><section class="panel">'+(a&&b?'<div class="parent-pair"><div class="parent-choice">'+creatureArt(a,'',a.name)+'<label for="parent-a" class="eyebrow">FIRST PARENT</label><select class="select" id="parent-a">'+options(a.id,b.id)+'</select></div><span class="pair-symbol">+</span><div class="parent-choice">'+creatureArt(b,'',b.name)+'<label for="parent-b" class="eyebrow">SECOND PARENT</label><select class="select" id="parent-b">'+options(b.id,a.id)+'</select></div></div>'+(preview?.speciesId?'<div class="weave-preview">'+art(preview.speciesId+'-baby','pet-sprite',preview.species?.name)+'<div><div class="eyebrow">YOUR NEW BLOODLINE</div><h3>'+escape(preview.species?.name||SPECIES[preview.speciesId]?.name)+'</h3><p class="subtle">Baby · Level 1 · Lineage +'+preview.grade+'%</p><p class="micro">'+(preview.cost?preview.cost+' gold':'First egg is on the house')+(preview.catalyst?' · '+escape(preview.catalyst):'')+'</p></div></div>':'')+'<section class="inheritance"><h3>Abilities to carry over</h3><p class="subtle">Choose up to two active abilities and one passive.</p><div class="skill-options">'+skills.map(id=>'<label class="skill-choice"><input type="checkbox" data-inherit="active" value="'+id+'" '+(ui.inheritedActives.includes(id)?'checked':'')+' '+(!ui.inheritedActives.includes(id)&&ui.inheritedActives.length>=2?'disabled':'')+'><span>'+escape(ABILITIES[id]?.name||id)+'</span></label>').join('')+'</div><div class="skill-options">'+traits.map(id=>'<label class="skill-choice"><input type="checkbox" data-inherit="passive" value="'+id+'" '+(ui.inheritedPassives.includes(id)?'checked':'')+' '+(!ui.inheritedPassives.includes(id)&&ui.inheritedPassives.length>=1?'disabled':'')+'><span>'+escape(PASSIVES[id]?.name||id)+'</span></label>').join('')+'</div></section><div class="notice-inline '+(preview?.valid?'':'warning')+'">'+icon('info')+'<p>'+(preview?.valid?'Both parents retire to your lineage book. The egg keeps your chosen skills and a capped stat bonus.':escape(preview?.error||'Choose two eligible companions.'))+'</p></div>'+btn('Weave this egg','breed-preview',{icon:'egg',className:'primary block',disabled:!preview?.valid||!!state.battle}):'<div class="empty-state" style="border:0;padding:20px 0">'+art('GR02','','Mossmellow')+'<h2>A little more company</h2><p>You need two Adult companions in stage 3. Keep exploring to find a new parent.</p>'+btn('Return to the trail','tab',{attrs:'data-tab="trail"',className:'primary'})+'</div>')+'</section><section class="panel recipes-panel"><div class="panel-heading"><h2>Recipes worth a little wonder</h2>'+icon('book')+'</div><div class="recipe-list">'+RECIPES.map(r=>'<div class="recipe-row">'+art(r.speciesId,'',SPECIES[r.speciesId]?.name)+'<div><strong>'+escape(SPECIES[r.speciesId]?.name)+'</strong><p>'+r.parents.map(id=>escape(SPECIES[id]?.name)).join(' + ')+(r.catalyst?' + '+escape(r.catalyst):'')+'</p></div></div>').join('')+'</div><p class="micro" style="margin-top:13px">Other pairings make a legacy egg of the first parent’s species. Merchants carry Emberseed.</p></section></div><aside><section class="panel"><div class="panel-heading"><h2>Eggs at the hearth</h2><span class="tag">'+state.eggs.length+' / 2</span></div>'+(state.eggs.length?state.eggs.map(egg=>eggCard(egg)).join('<hr style="border:0;border-top:1px solid var(--line);margin:20px 0">'):'<div class="egg-card"><div class="egg-art"></div><div><h3>A warm place to begin</h3><p class="subtle">Your first egg hatches after one completed encounter or practice battle.</p></div></div>')+'</section>'+(state.retired.length?'<section class="panel" style="margin-top:18px"><div class="eyebrow">THE LINEAGE SANCTUARY</div><p class="subtle" style="margin-top:10px">'+state.retired.length+' retired '+(state.retired.length===1?'parent':'parents')+' live on in your companions’ stories.</p></section>':'')+'</aside></div>';
}
function eggCard(egg) {
  const progress = getEggProgress(state,egg);
  return '<article class="egg-card">'+pixelItemMarkup(progress.ready?'egg-cracked':'egg',{className:'egg-art '+(progress.ready?'ready':''),name:'Monster egg'})+'<div><h3>'+escape(egg.name||SPECIES[egg.speciesId]?.name)+' egg</h3><p class="subtle">'+(progress.ready?'A little someone is ready to meet you.':progress.completed+' / '+progress.required+' adventures · or '+Math.ceil(progress.minutesRemaining)+' min')+'</p><div class="egg-progress"><span style="width:'+(progress.ready?100:percent(progress.completed/Math.max(1,progress.required)*100))+'%"></span></div>'+btn(progress.ready?'Meet your companion':'Hatching soon','hatch',{attrs:'data-id="'+egg.id+'"',className:'primary compact block',disabled:!progress.ready})+'</div></article>';
}
function fighterCard(f, enemy=false) {
  return '<div class="fighter '+(f.hp<=0?'ko':'')+'">'+creatureArt(f,'',f.name)+'<p class="fighter-name">'+escape(f.name)+'</p><div class="hp-row"><span>Lv. '+f.level+'</span><span>'+Math.max(0,f.hp)+' / '+f.stats.hp+' HP</span></div><div class="hp-track" aria-label="'+escape(f.name)+' health '+f.hp+' of '+f.stats.hp+'"><span style="width:'+percent(f.hp/f.stats.hp*100)+'%"></span></div>'+(!enemy?'<p class="micro" style="margin-top:5px">'+f.mp+' / 20 MP</p>':'')+'</div>';
}
function actionDescription(id) {
  if(id==='attack')return {name:'Attack',mp:0,target:'one enemy',effect:'A dependable physical attack.'};
  if(id==='guard')return {name:'Guard',mp:0,target:'self',effect:'Halve direct damage this round.'};
  if(id==='focus')return {name:'Focus',mp:0,target:'self',effect:'Restore 3 MP.'};
  return ABILITIES[id] || {name:id,mp:0,target:'one enemy'};
}
function targetsFor(ability,actor,battle) {
  const target=ability.target||'one enemy';
  if(target.includes('self'))return [actor];
  if(target.includes('KO'))return battle.allies.filter(f=>f.hp<=0);
  if(target.includes('ally')||target.includes('allies'))return battle.allies.filter(f=>f.hp>0&&(!target.includes('other')||f.id!==actor.id));
  return battle.enemies.filter(f=>f.hp>0);
}
function syncPlans(battle) {
  const key=battle.round+':'+battle.allies.map(f=>f.id).join(',');
  if(ui.roundKey!==key){ui.roundKey=key;ui.plans={};}
  for(const actor of battle.allies.filter(f=>f.hp>0)){
    const plan=ui.plans[actor.id]||{abilityId:'attack',targetId:''};
    const targets=targetsFor(actionDescription(plan.abilityId),actor,battle);
    if(!targets.some(f=>f.id===plan.targetId)) plan.targetId=targets[0]?.id||'';
    ui.plans[actor.id]=plan;
  }
}
function battleCore() {
  const battle=state.battle;
  if(!battle)return '<section class="battle-empty"><div><div class="eyebrow">A LITTLE COURAGE GOES A LONG WAY</div><h1>Small creatures.<br>Big adventures.</h1><p class="subtle" style="margin:18px 0 24px;max-width:430px">Choose one command for each companion, then let speed decide the round. Practice is a safe way to discover your team’s rhythm.</p><div class="action-stack">'+btn('Start a practice battle','practice',{icon:'swords',className:'primary',disabled:!party().length})+btn('Find a wild encounter','tab',{attrs:'data-tab="trail"',className:'secondary'})+'</div><div class="notice-inline">'+icon('info')+'<p>This prototype battles AI. Friend battles, chat, trading, and permanent defection come later.</p></div></div><div class="battle-empty-art">'+art('EM01','','Wickwyrm')+art('OD01','','Socktopus')+'</div></section>';
  syncPlans(battle);
  const active=battle.status==='active';
  const townBoss=battle.townBossId?getStoryView(state).towns.find(t=>t.id===battle.townBossId):null;
  const recruitLocked=battle.status==='won'&&!battle.practice&&!battle.townBossId&&!(battle.canRecruit&&getJourney(state).canRecruit);
  return '<section><div class="section-head"><div><div class="eyebrow">'+(townBoss?'TOWN GUARDIAN':battle.arena?'BATTLE ARENA':battle.practice?'TRAINING YARD':'WILD ENCOUNTER')+'</div><h1>'+(active?'A little friendly fire.':battle.status==='won'?'That’s the spirit.':'A story to learn from.')+'</h1></div><span class="tag">'+(townBoss?escape(townBoss.name):battle.arena?'Growth training':battle.practice?'Safe practice':'Trail battle')+'</span></div><div class="battle-stage"><div class="battle-head"><span>'+icon('compass')+'</span><span>'+escape(townBoss?.name||state.biome)+' · Round '+battle.round+'</span><span>AI opponent</span></div><div class="enemy-party">'+battle.enemies.map(f=>fighterCard(f,true)).join('')+'</div></div><div class="battle-lower"><div class="ally-party">'+battle.allies.map(f=>fighterCard(f)).join('')+'</div><div class="battle-console"><div>'+(active?'<div class="round-heading"><h2>Make your plan</h2><span class="micro">One action per companion</span></div><div class="plan-list">'+battle.allies.filter(f=>f.hp>0).map(actor=>{
    const plan=ui.plans[actor.id],ability=actionDescription(plan.abilityId),targets=targetsFor(ability,actor,battle);
    return '<div class="plan-row"><label for="move-'+actor.id+'">'+escape(actor.name)+'</label><select class="select move-select" id="move-'+actor.id+'" data-actor="'+actor.id+'" aria-label="'+escape(actor.name)+' command">'+['attack',...actor.actives,'guard','focus'].map(id=>{const a=actionDescription(id);return '<option value="'+id+'" '+(plan.abilityId===id?'selected':'')+' '+(a.mp>actor.mp?'disabled':'')+'>'+escape(a.name)+(a.mp?' · '+a.mp+' MP':'')+'</option>';}).join('')+'</select><select class="select target-select" data-actor="'+actor.id+'" aria-label="'+escape(actor.name)+' target">'+(targets.length?targets.map(f=>'<option value="'+f.id+'" '+(f.id===plan.targetId?'selected':'')+'>'+escape(f.name)+'</option>').join(''):'<option value="">No target</option>')+'</select></div>';
  }).join('')+'</div><div class="battle-submit">'+btn('Fight','battle-round',{icon:'play',className:'primary block'})+'</div>'+btn('Retreat safely','retreat-preview',{className:'secondary block'})+'<p class="micro" style="margin-top:10px">Guard acts first. Other actions resolve by speed. Focus restores MP.</p>':'<div class="result-banner"><h2>'+(battle.status==='won'?'A well-earned victory':battle.status==='draw'?'A perfect tie':'Time to regroup')+'</h2><p class="subtle">'+(townBoss&&battle.status==='won'?'The guardian is calm. Together, you can bring the light back to '+escape(townBoss.name)+'.':battle.practice?'Your companions are safe.':battle.status==='won'?'Bring your discoveries home.':'Your companions return home safely. Care for them and try again.')+'</p></div>'+(recruitLocked?'<div class="recruit-lock"><p class="subtle">Your starter is still learning. Raise it to Young, build 65 Bond, and finish three Trail encounters before recruiting another Baby.</p></div>':'')+(battle.status==='won'&&!battle.practice&&!battle.townBossId&&battle.recruitSpeciesId&&battle.canRecruit&&getJourney(state).canRecruit?'<div class="action-stack">'+btn('Invite '+escape(SPECIES[battle.recruitSpeciesId]?.name||'your new friend')+' home','finish-battle',{icon:'heart',attrs:'data-recruit="true"',className:'primary block'})+btn('Continue without recruiting','finish-battle',{attrs:'data-recruit="false"',className:'secondary block'})+'</div>':btn(townBoss&&battle.status==='won'?'Relight '+escape(townBoss.name):'Return to the trail','finish-battle',{attrs:'data-recruit="false"',className:'primary block'})))+'</div><div class="battle-log" aria-live="polite" aria-label="Battle messages"><h3>From the battlefield</h3>'+battle.log.slice(-10).reverse().map(line=>'<p class="log-entry">'+escape(line)+'</p>').join('')+'</div></div></div></section>';
}
function pocketHeaderAndFooter(content){
  return '<div class="app-shell pocket-shell"><header class="pocket-header"><div class="pocket-brand">'+art('icon','','')+'<span>Hearthwild</span></div><div class="pocket-header-actions"><span class="pocket-resource" aria-label="'+state.gold+' gold">'+icon('coin')+number(state.gold)+'</span><button id="encounter-sound" type="button" class="icon-button" data-action="toggle-encounter-sound" aria-pressed="'+encounterPreferences.sound+'" aria-label="Encounter sound '+(encounterPreferences.sound?'on':'off')+'">'+icon('bell')+'</button><button type="button" class="icon-button" data-action="story-journal" aria-label="Story journal">'+icon('book')+'</button><button type="button" class="icon-button" data-action="menu-more" aria-label="More menus">'+icon('bag')+'</button></div></header><main class="pocket-screen">'+(saveError?'<p class="pocket-save-warning" role="alert">'+escape(saveError)+'</p>':'')+content+'</main><nav class="pocket-nav" aria-label="Game sections">'+[['companions','home','Home'],['trail','compass','Map'],['care','heart','Care'],['nursery','egg','Breed'],['battle','swords','Arena']].map(([tab,ico,label])=>'<button type="button" class="'+(tab==='care'?'pocket-care':ui.tab===tab?'active':'')+'" data-action="'+(tab==='care'?'menu-care':'tab')+'" '+(tab!=='care'?'data-tab="'+tab+'"':'')+' aria-current="'+(ui.tab===tab?'page':'false')+'">'+icon(ico)+'<span>'+label+'</span></button>').join('')+'</nav></div>';
}
function tapCompanion(id){
  const m=monster(id);if(!m)return;
  const previous=state.secrets?.lastFind?.id;
  dispatch({type:'TAP_MONSTER',monsterId:id},{quiet:true,repaint:false});
  const found=state.secrets?.lastFind?.id&&state.secrets.lastFind.id!==previous;
  ui.reactionCount++;
  ui.reaction={id,kind:'pet',message:found?state.notice:reactionText('pet',m),at:Date.now()};
  render();if(found)notify(state.notice);
}
function compactTrail(){
  const view=getWorldView(state),story=getStoryView(state),busy=!!(state.battle||state.event),members=party().slice(0,3);
  const sprites=members.map(m=>({id:m.id,src:pocketSprite(m),name:m.name,tapped:ui.reaction?.id===m.id&&Date.now()-ui.reaction.at<1500}));
  if(ui.townInterior&&view.current.id===ui.townInterior&&story.currentTown){
    const scene=createTownScene(ui.townInterior,story.currentTown.stage);
    ui.townPosition ||= scene.entry;
    ui.townTrail ||= createTownTrail(scene,ui.townPosition,sprites.length);
    return renderTown(scene,{position:ui.townPosition,trail:ui.townTrail,sprites,townView:story.currentTown,busy});
  }
  ui.townInterior=null;ui.townPosition=null;ui.townTrail=null;
  const native=isNativeWalkingAvailable(),walking=native?ui.nativeStatus.enabled:ui.motion.active;
  return '<section class="pocket-map">'+renderWorld(view,{zoomFeathers:state.items.ZoomFeather||0,busy,sprites,zoom:ui.zoom,restorationLevel:story.relitCount})+'<div class="pocket-map-bar">'+btn(walking?(native?'Sync steps':'Walking on'):'Walking',native?'native-walk':'motion',{icon:'steps',className:'compact secondary'})+btn('Places','world-places',{icon:'home',className:'compact secondary'})+btn(state.battle?'Battle':state.tickets+' encounters','menu-adventure',{icon:'swords',className:'compact secondary'})+'</div></section>';
}
function compactBattle(){
  const b=state.battle;if(!b)return renderPocketArena(state,{monster:chosenPet()});
  syncPlans(b);
  const mapEncounter=currentMapEncounter(),waiting=mapEncounter?.mode==='waiting'&&b.status==='active';
  const town=b.townBossId?getStoryView(state).towns.find(t=>t.id===b.townBossId):null;
  const allyCard=f=>'<div class="pocket-ally">'+art(f.speciesId+(f.stage===1?'-baby':f.stage===2?'-young':''),'',f.name)+'<div><strong>'+escape(f.name)+'</strong><div class="pocket-combat-bar" aria-label="'+escape(f.name)+' health '+f.hp+' of '+f.stats.hp+'"><i style="width:'+percent(f.hp/f.stats.hp*100)+'%"></i></div><small>'+f.hp+' HP · '+f.mp+' MP</small></div></div>';
  let controls='';
  if(b.status==='active')controls='<div class="pocket-battle-plans">'+b.allies.filter(f=>f.hp>0).map(f=>{
    const plan=ui.plans[f.id],targets=targetsFor(actionDescription(plan.abilityId),f,b);
    return '<div class="pocket-plan"><label for="move-'+f.id+'">'+escape(f.name)+'</label><select id="move-'+f.id+'" class="select move-select" data-actor="'+f.id+'" aria-label="'+escape(f.name)+' command">'+['attack',...f.actives,'guard','focus'].map(id=>{const a=actionDescription(id);return '<option value="'+id+'" '+(plan.abilityId===id?'selected':'')+' '+(a.mp>f.mp?'disabled':'')+'>'+escape(a.name)+(a.mp?' · '+a.mp:'')+'</option>';}).join('')+'</select><select class="select target-select" data-actor="'+f.id+'" aria-label="'+escape(f.name)+' target">'+targets.map(t=>'<option value="'+t.id+'" '+(t.id===plan.targetId?'selected':'')+'>'+escape(t.name)+'</option>').join('')+'</select></div>';
  }).join('')+'</div><div class="pocket-battle-controls">'+btn('Fight','battle-round',{icon:'play',className:'primary'})+btn('Retreat','retreat-preview',{className:'secondary'})+'</div>';
  else{
    const canInvite=!town&&b.status==='won'&&!b.practice&&b.canRecruit&&getJourney(state).canRecruit;
    controls='<div class="pocket-battle-result"><h2>'+(b.status==='won'?'Victory!':b.status==='draw'?'A draw':'Home, safe and sound')+'</h2><p>'+(town&&b.status==='won'?'The guardian is calm. Bring the light back.':b.status==='won'?'A little courage goes a long way.':'A little care, then try again.')+'</p>'+(canInvite?'<div class="action-stack">'+btn('Invite '+escape(SPECIES[b.recruitSpeciesId]?.name),'finish-battle',{attrs:'data-recruit="true"',className:'primary'})+btn('Continue without recruiting','finish-battle',{attrs:'data-recruit="false"',className:'secondary'})+'</div>':btn(town&&b.status==='won'?'Relight '+escape(town.name):'Return to the trail','finish-battle',{attrs:'data-recruit="false"',className:'primary'}))+'</div>';
  }
  if(waiting)controls='<div class="pocket-battle-controls">'+btn('Retreat','retreat-preview',{className:'secondary'})+'</div>';
  return '<section class="pocket-battle '+(mapEncounter?'has-map-encounter':'')+'"><div class="pocket-battle-top">'+(mapEncounter?.mode==='manual'?'':renderMapEncounterPrompt(mapEncounter&&mapEncounter.status!=='active'?{...mapEncounter,mode:'resolved'}:mapEncounter))+'<div class="pocket-battle-heading"><strong>'+(town?'Town guardian · '+escape(town.name):b.arena?'Battle Arena':b.practice?'Friendly practice':'Wild encounter')+' · '+b.round+(mapEncounter?.mode==='manual'?' · Manual':'')+'</strong><button type="button" class="small-link" data-action="battle-log">Battle log</button></div></div><div class="pocket-enemies">'+b.enemies.map(f=>'<div class="pocket-enemy">'+art(f.speciesId+(f.stage===1?'-baby':f.stage===2?'-young':''),'',f.name)+'<strong>'+escape(f.name)+'</strong><div class="pocket-combat-bar"><i style="width:'+percent(f.hp/f.stats.hp*100)+'%"></i></div><span>'+f.hp+' / '+f.stats.hp+' HP</span></div>').join('')+'</div><div class="pocket-allies">'+b.allies.map(allyCard).join('')+'</div><div>'+controls+'</div></section>';
}
function menuTalk(){
  const m=chosenPet();if(!m)return;
  const view=getPetTalkView(state,m.id);
  showModal('Talk to '+m.name,renderPetTalk(view,{monster:m,draft:ui.talkDraft,voice:petVoice.status}));ui.menu='talk';
}
function sayPetPhrase(text,id){
  if(typeof text!=='string'||!text.trim()||text.length>120){notify('Try one short phrase, up to 120 characters.');return;}
  const m=monster(id||chosenPet()?.id);if(!m)return;
  if(!getPetTalkView(state,m.id).canTalk){notify('Finish your encounter before a quiet chat.');return;}
  dispatch({type:'TALK_TO_PET',monsterId:m.id,text},{quiet:true,repaint:false});
  const last=state.talk?.last;
  if(last?.monsterId===m.id){
    ui.reaction={id:m.id,kind:({happy:'pet',excited:'play',grumpy:'attitude',sleepy:'rest',confused:'attitude',loved:'pet'}[last.expression]||'attitude'),message:last.response,at:Date.now()};
  }
  ui.selectedPet=m.id;ui.talkDraft='';render();menuTalk();
}
function stopPetVoice(){petVoice.stop();voiceMonsterId=null;}
function menuCare(){
  const m=chosenPet();if(!m)return;
  const busy=!!(state.battle||state.event);
  showModal('Care for '+m.name,'<p class="pocket-care-meta">'+getGrowth(m).name+' · Bond '+m.bond+' · Energy '+m.energy+'<br>Choose a little moment together.</p><div class="pocket-actions-grid">'+btn('Talk','menu-talk',{icon:'heart',disabled:busy})+btn('Food','menu-food',{icon:'meal',disabled:busy})+btn('Belly scratch','care',{icon:'heart',attrs:'data-id="'+m.id+'" data-kind="pet"',disabled:busy})+btn('Wash','care',{icon:'spark',attrs:'data-id="'+m.id+'" data-kind="wash"',disabled:busy})+btn('Play','care',{icon:'play',attrs:'data-id="'+m.id+'" data-kind="play"',disabled:busy})+btn('Rest','care',{icon:'moon',attrs:'data-id="'+m.id+'" data-kind="rest"',disabled:busy})+btn('Games','menu-games',{icon:'leaf',disabled:busy})+'</div><div class="pocket-overlay-actions">'+btn('Items','menu-items',{icon:'bag'})+btn('Stats & skills','details',{icon:'book',attrs:'data-id="'+m.id+'"'})+'</div>');ui.menu='care';
}
function menuFood(){
  const m=chosenPet();if(!m)return;
  const f=FOODS[ui.food]||FOODS.meal;
  showModal('A tiny feast','<div class="food-tray">'+Object.values(FOODS).map(food=>'<button type="button" class="food-choice '+(food.id===ui.food?'selected':'')+'" data-action="food-choice" data-food="'+food.id+'" aria-pressed="'+(food.id===ui.food)+'">'+art(FOOD_ART[food.id],'',food.name)+'<strong>'+escape(food.name)+'</strong><span>×'+state.items[food.id]+'</span></button>').join('')+'</div><p class="food-description subtle">'+escape(f.description)+'</p>'+btn('Feed '+escape(f.name),'feed-pet',{attrs:'data-id="'+m.id+'"',className:'primary block',disabled:!!state.battle||!!state.event||!state.items[f.id]})+'<div class="pocket-overlay-actions">'+btn('Food shop','menu-shop',{icon:'merchant',className:'secondary'})+'</div>');ui.menu='food';
}
function menuItems(){
  const m=chosenPet();if(!m)return;
  showModal('Your little bag',Object.values(CARE_ITEMS).map(item=>'<section class="pocket-item-row"><div><strong>'+escape(item.name)+'</strong><span>×'+state.items[item.id]+'</span></div><p>'+escape(item.description)+'</p>'+btn('Use on '+escape(m.name),'use-item',{attrs:'data-id="'+m.id+'" data-item="'+item.id+'"',className:'secondary compact',disabled:!!state.battle||!!state.event||!state.items[item.id]})+'</section>').join('')+'<section class="pocket-item-row"><div><strong>Trail materials</strong><span>'+state.items.wood+' wood · '+state.items.stone+' stone</span></div><p>'+state.items.dust+' dust · '+state.items.ZoomFeather+' Zoom Feathers</p></section>'+btn('Supplies shop','menu-shop',{icon:'merchant',className:'secondary block'}));ui.menu='items';
}
function menuGames(){const m=chosenPet();showModal('Play together',gameCards(m)+'<p class="micro" style="margin-top:15px">The first three rounds of each game today help your companion grow.</p>');ui.menu='games';}
function menuTeam(){showModal('Your companions','<p class="pocket-care-meta">Three companions fit on your trail team. Others can rest at home.</p>'+state.monsters.map(m=>'<section class="pocket-team-card">'+creatureArt(m,'',m.name)+'<div><h3>'+escape(m.name)+'</h3><p>'+getGrowth(m).name+' · '+escape(species(m).family)+' · Lv. '+m.level+'</p><div class="row">'+btn('Visit','choose-pet',{attrs:'data-id="'+m.id+'"',className:'secondary compact'})+btn(state.party.includes(m.id)?'Rest at home':'Join team','party',{attrs:'data-id="'+m.id+'"',className:'secondary compact',disabled:!!state.battle||!!state.event||!state.party.includes(m.id)&&state.party.length>=3})+'</div></div></section>').join(''));ui.menu='team';}
function menuMore(){showModal('Your little world','<div class="pocket-actions-grid">'+btn('Companions','menu-team',{icon:'heart'})+btn('Talk','menu-talk',{icon:'heart'})+btn('First friendship','menu-journey',{icon:'leaf'})+btn('Bag','menu-items',{icon:'bag'})+btn('Story','story-journal',{icon:'book'})+btn('Places','world-places',{icon:'compass'})+btn('Battle alerts','menu-encounter-settings',{icon:'bell'})+btn('Save & settings','settings',{icon:'save'})+btn('How to play','help',{icon:'info'})+'</div><div class="pocket-overlay-actions">'+btn('Creature journal','journal',{className:'secondary'})+btn('Walking','menu-walking',{className:'secondary',icon:'steps'})+'</div>');ui.menu='more';}
function menuBreeding(){showModal('Parents & inheritance',nursery());ui.menu='breeding';}
function menuAdventures(){showModal('Along the little road',journeyPanel()+(state.event?eventPanel(state.event):'<p class="pocket-care-meta">'+state.tickets+' little adventures waiting. Each 300 steps earns one.</p>'+btn(state.battle?'Return to battle':state.tickets?'See what’s out there':'Walk to find an encounter',state.battle?'return-battle':'explore',{icon:'swords',className:'primary block',disabled:!state.battle&&!state.tickets}))+renderExpeditionPanel(state.expedition,{native:isNativeWalkingAvailable(),busy:!!(state.battle||state.event),tickets:state.tickets,developer:developerTools}));ui.menu='adventure';}
function enterTown(){const view=getWorldView(state);if(view.current.type!=='town'||state.battle||state.event){notify('Finish your encounter, then enter a discovered town.');return;}dispatch({type:'STOP_JOURNEY'},{quiet:true,repaint:false});ui.townInterior=view.current.id;const scene=createTownScene(ui.townInterior,getStoryView(state).currentTown.stage);ui.townPosition=scene.entry;ui.townTrail=createTownTrail(scene,scene.entry,party().length);ui.tab='trail';render();}
function townInteraction(){
  const town=getStoryView(state).currentTown;if(!town||!ui.townInterior)return;
  const scene=createTownScene(town.id,town.stage),target=getTownInteraction(scene,ui.townPosition||scene.entry);if(!target)return;
  if(target.petPhraseLesson)dispatch({type:'LEARN_PET_PHRASE',townId:town.id,targetId:target.id},{quiet:true,repaint:false});
  let actions=btn('Thanks','close-modal',{className:'secondary block'});
  if(target.petPhraseLesson){
    const phrase=getPetTalkView(state,chosenPet()?.id).known.find(item=>item.id===target.petPhraseLesson.phraseId);
    if(phrase)actions=btn('Try this with your pet','try-pet-phrase',{attrs:'data-phrase="'+escape(phrase.phrase)+'"',className:'primary block'})+actions;
  }
  if(target.type==='shop')actions=town.stage==='dark'?btn('Meet the guardian','story-journal',{className:'primary block'}):btn('Browse supplies','world-shop',{className:'primary block'});
  if(target.type==='guardian')actions=town.stage==='dark'?btn('Challenge the guardian','story-boss',{attrs:'data-town="'+town.id+'"',className:'primary block'}):btn('Help the town rebuild','story-journal',{className:'primary block'});
  if(target.type==='exit')actions=btn('Leave town','town-exit',{className:'primary block'});
  showModal(target.name,(target.dialogue||[]).map(line=>'<p class="pocket-care-meta">'+escape(line)+'</p>').join('')+actions);
}
function render() {
  if(failedToStart)return;
  syncMapBattleTimer();
  reportDeviceStatus();
  if(mapCleanup){mapCleanup();mapCleanup=null;}
  if(!getJourney(state).introComplete){
    app.innerHTML=(saveError?'<div class="opening-save-warning save-warning" role="alert">'+escape(saveError)+btn('Save options','settings',{className:'compact secondary'})+'</div>':'')+renderOnboarding({step:state.onboarding.step,starters:STARTERS,selectedSpeciesId:ui.starterChoice,nickname:ui.starterName});
    return;
  }
  const body=ui.tab==='companions'?renderPocketHome(state,{monster:chosenPet(),reaction:ui.reaction}):ui.tab==='nursery'?renderPocketNursery(state):ui.tab==='battle'?compactBattle():compactTrail();
  app.innerHTML=pocketHeaderAndFooter(body);
  if(ui.tab==='trail'&&!ui.townInterior)mapCleanup=mountWorldMap(app,{onZoom:zoom=>{ui.zoom=zoom;}});
  if(modal.open&&ui.menu==='breeding')menuBreeding();
}
function expeditionJournal(reportId) {
  const reports=state.expedition?.reports||[],report=reports.find(r=>r.id===reportId)||reports[0];
  if(report){state=reduceGame(state,{type:'MARK_EXPEDITION_READ',reportId:report.id});persist();render();}
  showModal('While you were away',renderExpeditionReport(report)+(reports.length>1?'<div class="expedition-history">'+reports.map((r,i)=>btn(i===0?'Latest trip':'Earlier trip '+(i+1),'expedition-journal',{attrs:'data-report="'+escape(r.id)+'"',className:'secondary compact'})).join('')+'</div>':'')+btn('Back to my little friend','close-modal',{className:'primary block',attrs:'style="margin-top:22px"'}));
}
function presentReturnJournal(){
  const latest=state.expedition?.reports[0];
  if(latest&&latest.id!==state.expedition.lastReadId&&!modal.open&&document.visibilityState!=='hidden')expeditionJournal(latest.id);
}
function runExpedition({demo=false}={}){
  if(demo&&!developerTools)return;
  if(state.battle||state.event){notify('Finish your open encounter before sending your team out.');return;}
  if(!state.expedition.enabled||state.expedition.paused){notify('Turn on or resume Auto trail before sending your team out.');return;}
  let steps=0,budget=state.tickets;
  if(demo){const before=state.totalSteps,remainder=state.stepRemainder;state=reduceGame(state,{type:'ADD_STEPS',steps:900,source:'demo',now:Date.now()});steps=state.totalSteps-before;budget=Math.min(state.tickets,Math.floor((remainder+steps)/300));}
  const prior=state.expedition?.reports[0]?.id;
  state=reduceGame(state,{type:'RESOLVE_EXPEDITION',maxEncounters:Math.min(60,budget),source:demo?'demo':isNativeWalkingAvailable()?'native':'demo',steps,now:Date.now()});
  const saved=persist();render();notify(state.notice);
  if(saved&&state.expedition?.reports[0]?.id!==prior)expeditionJournal();
}
function showModal(title,content) {
  stopPetVoice();
  ui.menu=null;
  const cleanup=gameCleanup;gameCleanup=null;if(cleanup)cleanup();
  modal.innerHTML='<div class="modal-inner"><div class="modal-head"><h2 id="modal-title">'+escape(title)+'</h2><button type="button" class="icon-button" data-action="close-modal" aria-label="Close dialog">'+icon('close')+'</button></div><div class="modal-body">'+content+'</div></div>';
  if(!modal.open)modal.showModal();
}
function closeModal(){stopPetVoice();ui.menu=null;const cleanup=gameCleanup;gameCleanup=null;if(cleanup)cleanup();modal.close();}
function selectGameTab(tab){
  if(tab!=='trail'&&!state.battle&&state.world.traveling){state=reduceGame(state,{type:'STOP_JOURNEY',now:Date.now()});persist();}
  ui.tab=tab;
}
function reportDeviceStatus(){
  if(!devicePreview)return;
  const world=getWorldView(state),intro=getJourney(state).introComplete,busy=!!(state.battle||state.event);
  deviceControls?.sendStatus({totalSteps:state.totalSteps,tickets:state.tickets,ready:intro&&!busy&&!ui.freshSave,travel:!intro?'Meet your first slime':busy?'Encounter open · walking paused':world.traveling?world.direction+' · '+world.stepRemainder+' / 300':'Camped · choose a direction on Map'});
}
function deviceMenu(){
  if(!getJourney(state).introComplete)return;
  const inTown=!!ui.townInterior,current=getStoryView(state).currentTown;
  showModal('Pocket controls','<div class="pocket-actions-grid">'+[['companions','Home'],['trail','Map'],['nursery','Breed'],['battle','Arena']].map(([tab,label])=>btn(label,'tab',{attrs:'data-tab="'+tab+'"'})).join('')+btn('Care','menu-care')+btn('Talk','menu-talk')+btn('Encounters','menu-adventure')+(current&&!inTown?btn('Enter town','world-enter-town'):'')+(inTown?btn('Leave town','town-exit'):'')+btn('Places & Zoom','world-places')+btn('More','menu-more')+'</div>');
}
function deviceDirection(direction){
  if(!getJourney(state).introComplete||ui.tab!=='trail'||state.battle||state.event)return false;
  if(ui.townInterior)handleAction('town-move',{dataset:{direction}});
  else dispatch({type:'SET_DIRECTION',direction},{quiet:true});
  return true;
}
function deviceConfirm(){
  if(!getJourney(state).introComplete)return false;
  if(ui.tab==='companions'){tapCompanion(chosenPet()?.id);return true;}
  if(ui.tab==='trail'&&!state.battle&&!state.event){
    if(ui.townInterior)townInteraction();
    else dispatch({type:getWorldView(state).traveling?'STOP_JOURNEY':'START_JOURNEY'});
    return true;
  }
  return false;
}
function deviceBack(){
  if(modal.open){closeModal();return;}
  if(ui.townInterior){handleAction('town-exit',{dataset:{}});return;}
  if(!getJourney(state).introComplete)return;
  selectGameTab(state.battle?'battle':'companions');render();
}
function deviceWalk(steps){
  if(!devicePreview||![300,1200].includes(steps)||!getJourney(state).introComplete||state.battle||state.event||ui.freshSave){reportDeviceStatus();return;}
  dispatch({type:'ADD_STEPS',steps,source:'demo'},{quiet:true});
}
function storyJournal(){showModal('The story of Bellroot Reach',renderStoryJournal(getStoryView(state)));}
function settings() {
  showModal('A little housekeeping','<p class="subtle">Your adventure is saved on this browser. Keep a backup before clearing browser data or switching phones.</p><section class="modal-section" style="margin-top:18px"><h3>Save and restore</h3><p>Export a save file to carry this adventure between devices. Saves do not sync to an account.</p><div class="modal-actions">'+btn('Export save','export',{icon:'download'})+btn('Import save','import',{className:'secondary'})+'</div></section><section class="modal-section"><h3>Put Hearthwild on your phone</h3><p>Open the game in Safari or Chrome, use your browser’s Share or menu button, then choose Add to Home Screen when available.</p></section><section class="modal-section"><h3>Walking with Hearthwild</h3><p>Start walking asks for motion access on supported phones. Steps are estimates while this screen is visible. Safari has a foreground estimate. The native iPhone app can read recorded steps when you return; it requires Motion & Fitness permission.</p></section><section class="modal-section"><h3>Our story</h3><p>You are a Monster Master, restoring the bond between people and monsters. Relight towns and help neighbors rediscover what they can create together.</p>'+btn('Open story journal','story-journal',{icon:'book',className:'secondary'})+'</section><section class="modal-section"><h3>A fresh start</h3><p>Starting over replaces this browser’s local adventure. Export a backup first.</p>'+btn('Start a new adventure','reset-confirm',{className:'danger secondary'})+'</section>');
}
function help() {
  showModal('Your pocket field guide','<section class="modal-section"><h3>1 · Take the little road</h3><p>Meet Dewdrop, your Baby slime, through Mira’s opening story. Your first Trail encounter is on the house; earn the next ones by walking. On Map, choose a direction and Set off, then walk. The iPhone app collects recorded steps when you return; Safari supports a foreground estimate. Every 300 credited steps earns an encounter and supplies. With Auto trail on in the iPhone app, walking while away resolves automatically when you return. Open Encounters on Map to read your return journals. Visit beacons to unlock Zoom. Towns must be relit before their shops and Zoom checkpoint reopen. Wild terrain may need Grove, Ember, Odd, or Gear companions in your active team.</p></section><section class="modal-section"><h3>2 · Care for your companions</h3><p>Use Care for food, a belly scratch, washing, play, or rest. Tapping the slime itself makes it jiggle and can uncover a hidden item. Needs and bond change how they move and react. Care, games, and Arena play earn growth. A higher Hunger number means a hungrier companion. Your bond never drops because you are away.</p></section><section class="modal-section"><h3>3 · Weave a new bloodline</h3><p>Your first companion is earned through the opening story. Raise it to Young, build 65 Bond, and complete three Trail encounters before another Baby can join. Only Adults can breed. Open Breed, then Parents & inheritance, to choose up to two active skills and one passive. Both parents retire permanently in this local save. A practice win helps the first egg hatch.</p></section><section class="modal-section"><h3>4 · Battle with a plan</h3><p>Play Berry Catch or Memory Match with a companion, or enter the battle Arena. In battle, choose each companion’s action and target, then play the round. Guard reduces damage, Focus restores MP, and abilities spend MP. This first version uses AI opponents and protects your companions from permanent battle loss.</p></section><section class="modal-section"><h3>5 · Bring the light back</h3><p>In a dark town, challenge its unruly guardian in a turn-based battle. Victory restores the town’s light, shops, and Zoom checkpoint. Help rebuild with saved materials to make the town flourish and recover forgotten technology. Your story journal tracks the region’s towns and discoveries.</p></section><section class="modal-section"><h3>Keep your story</h3><p>Progress stays on this browser. Export your save in Settings to move it to another device. The installed iPhone app reads step history when you return. Auto trail resolves encounters and keeps a return journal. Friend battles, trading, and town building are future features.</p></section>');
}
function details(id) {
  const m=monster(id);if(!m)return;
  const stats=getStats(m);
  const learned=[...new Set([...(m.history?.actives||[]),...(m.history?.passives||[]),...(Array.isArray(m.history)?m.history:[]),...(m.pendingSkills||[])])];
  showModal(m.name,creatureArt(m,'detail-art',species(m).look)+'<p class="subtle">'+escape(species(m).look)+'</p><div class="stat-grid">'+Object.entries(stats).map(([key,value])=>'<div class="stat-box"><span>'+escape(key==='hp'?'HP':key[0].toUpperCase()+key.slice(1))+'</span><strong>'+value+'</strong></div>').join('')+'</div><section class="modal-section" style="margin-top:18px"><h3>Active abilities · '+m.actives.length+' / 4</h3><div class="ability-list">'+m.actives.map(skill=>abilityDetail(skill)).join('')+'</div></section><section class="modal-section"><h3>Passives · '+m.passives.length+' / 2</h3><div class="ability-list">'+m.passives.map(skill=>abilityDetail(skill,true)).join('')+'</div></section><section class="modal-section"><h3>Training and remembered skills</h3><p>Learn an available level-up skill or restore a remembered one for 50 gold. If all slots are full, choose a skill to forget.</p><div class="skill-options">'+learned.filter(skill=>!m.actives.includes(skill)&&!m.passives.includes(skill)).map(skill=>btn(escape(ABILITIES[skill]?.name||PASSIVES[skill]?.name||skill),'learn-preview',{attrs:'data-id="'+m.id+'" data-skill="'+skill+'"',className:'compact',disabled:!!state.battle||state.gold<50})).join('')+'</div><p class="micro" style="margin-top:10px">Universal Attack, Guard, and Focus never use an ability slot.</p></section>');
}
function abilityDetail(id, passive=false) {
  const a=passive?PASSIVES[id]:ABILITIES[id];if(!a)return'';
  return '<div class="ability-detail"><strong>'+escape(a.name)+(!passive?' · '+a.mp+' MP':'')+'</strong><p>'+escape(a.effect||a.description||'')+'</p></div>';
}
function breedingConfirmation() {
  ensureParents();
  const preview=getBreedingPreview(state,ui.aId,ui.bId,ui.inheritedActives,ui.inheritedPassives);
  if(!preview.valid){notify(preview.error,true);return;}
  showModal('A new beginning',art(preview.speciesId+'-baby','detail-art pet-sprite',preview.species?.name)+'<h3 style="text-align:center;margin-bottom:14px">'+escape(preview.species?.name)+' · Lineage +'+preview.grade+'%</h3><p class="subtle">'+escape(preview.parents.map(m=>m.name).join(' and '))+' will retire permanently to your lineage book. They will no longer battle or breed. Your egg always hatches as a Baby at level 1.</p><div class="ability-list"><div class="ability-detail"><strong>Egg abilities</strong><p>'+preview.actives.map(id=>escape(ABILITIES[id]?.name||id)).join(', ')+'</p><p>'+preview.passives.map(id=>escape(PASSIVES[id]?.name||id)).join(', ')+'</p></div></div><p class="notice-inline warning">'+icon('info')+'<span>'+(preview.cost?preview.cost+' gold':'No gold cost for your first egg')+(preview.catalyst?' and '+escape(preview.catalyst):'')+'. This retirement cannot be undone in this save.</span></p><div class="action-stack">'+btn('Retire parents & weave egg','breed-confirm',{icon:'egg',className:'primary block'})+btn('Keep my companions together','close-modal',{className:'secondary block'})+'</div>');
}
function journal() {
  showModal('Creature journal','<p class="subtle">'+state.journal.length+' of '+Object.keys(SPECIES).length+' species discovered. Your discoveries stay recorded after breeding.</p><div class="recipe-list" style="margin-top:20px">'+Object.values(SPECIES).map(s=>'<div class="recipe-row">'+art(s.id,'',s.name)+'<div><strong>'+escape(s.name)+'</strong><p>'+escape(s.family)+' · '+escape(s.role)+' · '+(state.journal.includes(s.id)?'Discovered':'Yet to meet')+'</p></div></div>').join('')+'</div>');
}
function exportSave() {
  let content=JSON.stringify(state,null,2);
  if(ui.freshSave){try{content=localStorage.getItem(SAVE_KEY)||content;}catch{}}
  const url=URL.createObjectURL(new Blob([content],{type:'application/json'}));
  const a=document.createElement('a');a.href=url;a.download='hearthwild-save-'+new Date().toISOString().slice(0,10)+'.json';a.click();setTimeout(()=>URL.revokeObjectURL(url),1000);
  notify('Save exported. Keep it somewhere safe.');
}
function learnPreview(id,skill) {
  const m=monster(id);if(!m)return;
  const passive=!!PASSIVES[skill],known=passive?m.passives:m.actives,limit=passive?2:4;
  showModal('Choose what to remember','<p class="subtle">'+escape(m.name)+' can learn '+escape(ABILITIES[skill]?.name||PASSIVES[skill]?.name)+' for 50 gold.'+(known.length>=limit?' Choose an ability to forget first.':' There is room to learn it.')+'</p>'+(known.length>=limit?'<label for="forget-skill" class="eyebrow" style="display:block;margin:18px 0 7px">FORGET AN ABILITY</label><select id="forget-skill" class="select" style="width:100%">'+known.map(a=>'<option value="'+a+'">'+escape(ABILITIES[a]?.name||PASSIVES[a]?.name)+'</option>').join('')+'</select>':'')+'<div class="action-stack" style="margin-top:20px">'+btn('Learn · 50 gold','learn-confirm',{attrs:'data-id="'+id+'" data-skill="'+skill+'"',className:'primary'})+'</div>');
}
async function handleAction(action, target) {
  switch(action) {
    case 'tab': if(modal.open)closeModal();selectGameTab(target.dataset.tab);render();break;
    case 'claim-map-battle':claimMapBattle(target.dataset.battleId);render();break;
    case 'auto-map-battle':dispatch({type:'AUTO_MAP_BATTLE',battleId:target.dataset.battleId,immediate:true},{quiet:true});break;
    case 'menu-encounter-settings':encounterSettings();break;
    case 'set-map-wait':{
      const seconds=Number(target.dataset.seconds);if([15,30,60].includes(seconds)){encounterPreferences.waitSeconds=seconds;saveEncounterPreferences();encounterSettings();}break;
    }
    case 'toggle-encounter-sound':{
      if(encounterPreferences.sound&&encounterSound.status.supported&&!encounterSound.status.unlocked){await encounterSound.unlock();}
      else{encounterPreferences.sound=!encounterPreferences.sound;encounterSound.setEnabled(encounterPreferences.sound);if(encounterPreferences.sound)await encounterSound.unlock();saveEncounterPreferences();}
      render();if(ui.menu==='encounter-settings')encounterSettings();break;
    }
    case 'menu-talk':ui.talkDraft='';menuTalk();break;
    case 'try-pet-phrase':ui.talkDraft=target.dataset.phrase||'';menuTalk();break;
    case 'talk-pet':sayPetPhrase(document.getElementById('pet-phrase')?.value??ui.talkDraft,target.dataset.id);break;
    case 'say-pet-phrase':sayPetPhrase(target.dataset.phrase,target.dataset.id);break;
    case 'listen-pet':{
      const m=monster(target.dataset.id);if(!m||!getPetTalkView(state,m.id).canTalk)break;
      if(petVoice.status.listening)stopPetVoice();else{voiceMonsterId=m.id;petVoice.start();}break;
    }
    case 'menu-care':menuCare();break;
    case 'menu-food':menuFood();break;
    case 'menu-items':menuItems();break;
    case 'menu-games':menuGames();break;
    case 'menu-team':menuTeam();break;
    case 'menu-more':menuMore();break;
    case 'menu-breeding':menuBreeding();break;
    case 'menu-shop':showModal('Supplies',petShop());ui.menu='shop';break;
    case 'menu-walking':showModal('Your little road',walkingPanel());ui.menu='walking';break;
    case 'menu-adventure':menuAdventures();break;
    case 'menu-journey':showModal('One little friendship',journeyPanel()||'<p class="subtle">Your first companion has earned a friend. Keep growing together.</p>');break;
    case 'world-places':showModal('Places you know',renderWorldPlaces(getWorldView(state),{zoomFeathers:state.items.ZoomFeather||0,busy:!!(state.battle||state.event)}));break;
    case 'world-enter-town':enterTown();break;
    case 'town-exit':if(modal.open)closeModal();ui.townInterior=null;ui.townPosition=null;ui.townTrail=null;ui.tab='trail';render();break;
    case 'town-move':{
      const town=getStoryView(state).currentTown;
      if(!town||!ui.townInterior||state.battle||state.event)break;
      const scene=createTownScene(town.id,town.stage),previous=ui.townPosition||scene.entry,next=moveTown(scene,previous,target.dataset.direction);
      ui.townTrail=advanceTownTrail(scene,ui.townTrail,previous,next,party().length);ui.townPosition=next;render();break;
    }
    case 'town-interact':townInteraction();break;
    case 'map-zoom-in':ui.zoom=Math.min(3,Math.round((ui.zoom+.25)*100)/100);render();break;
    case 'map-zoom-out':ui.zoom=Math.max(.65,Math.round((ui.zoom-.25)*100)/100);render();break;
    case 'tap-map-monster':tapCompanion(target.dataset.id||party()[0]?.id);break;
    case 'battle-log':showModal('From the battlefield','<div class="battle-log">'+(state.battle?.log||state.lastBattle?.log||[]).map(line=>'<p class="log-entry">'+escape(line)+'</p>').join('')+'</div>');break;
    case 'lineage':showModal('Your lineage book',state.retired.length?'<p class="subtle">'+state.retired.map(m=>escape(m.name||SPECIES[m.speciesId]?.name||'An old companion')).join(' · ')+'</p>':'<p class="subtle">Your retired parents and future bloodlines will be remembered here.</p>');break;

    case 'choose-pet':if(modal.open)closeModal();ui.selectedPet=target.dataset.id;ui.reaction=null;selectGameTab('companions');render();break;
    case 'food-choice':ui.food=target.dataset.food;if(modal.open&&ui.menu==='food')menuFood();else render();break;
    case 'feed-pet':if(modal.open)closeModal();petInteract({type:'FEED',monsterId:target.dataset.id,foodId:ui.food},'feed');break;
    case 'pet':tapCompanion(target.dataset.id);break;
    case 'use-item':if(modal.open)closeModal();petInteract({type:'USE_ITEM',monsterId:target.dataset.id,itemId:target.dataset.item},target.dataset.item==='soap'?'wash':'item');break;
    case 'pet-game':petGame(target.dataset.game);break;
    case 'arena-battle':if(modal.open)closeModal();dispatch({type:'PRACTICE',arena:true});break;


    case 'story-next':dispatch({type:'ONBOARD_NEXT'},{quiet:true});window.scrollTo({top:0,behavior:'instant'});break;
    case 'starter-choice':ui.starterChoice=target.dataset.species;render();break;
    case 'begin-journey':{
      ui.starterName=document.getElementById('starter-name')?.value??ui.starterName;
      dispatch({type:'CHOOSE_STARTER',speciesId:ui.starterChoice||(STARTERS.length===1?STARTERS[0].speciesId:''),nickname:ui.starterName},{quiet:true});
      ui.selectedPet=state.onboarding.starterId||'';
      ui.tab='companions';render();window.scrollTo({top:0,behavior:'instant'});
      await refreshNativeWalking();break;
    }
    case 'screen-off-info':screenOffInfo();break;
    case 'world-direction':dispatch({type:'SET_DIRECTION',direction:target.dataset.direction},{quiet:true});break;
    case 'world-start':dispatch({type:'START_JOURNEY'});break;
    case 'world-stop':dispatch({type:'STOP_JOURNEY'});break;
    case 'world-zoom':if(modal.open)closeModal();ui.townInterior=null;ui.townPosition=null;ui.townTrail=null;dispatch({type:'ZOOM',tileId:target.dataset.tile});break;
    case 'world-shop':worldShop();break;
    case 'story-journal':storyJournal();break;
    case 'story-boss':if(modal.open)closeModal();dispatch({type:'CHALLENGE_TOWN_BOSS',townId:target.dataset.town});window.scrollTo({top:0,behavior:'instant'});break;
    case 'story-repair':dispatch({type:'REBUILD_TOWN',townId:target.dataset.town});if(modal.open)storyJournal();break;
    case 'story-craft':dispatch({type:'CRAFT_TECH',recipeId:target.dataset.recipe||'zoom-feather'});if(modal.open)storyJournal();break;
    case 'toggle-expedition':dispatch({type:'SET_AUTO_EXPEDITION',enabled:!state.expedition.enabled});if(modal.open&&ui.menu==='adventure')menuAdventures();break;
    case 'resume-expedition':dispatch({type:'SET_AUTO_EXPEDITION',enabled:true});if(modal.open&&ui.menu==='adventure')menuAdventures();break;
    case 'expedition-journal':expeditionJournal(target.dataset.report);break;
    case 'demo-expedition':runExpedition({demo:true});break;
    case 'resolve-expedition':runExpedition();break;
    case 'native-walk':{
      if(!isNativeWalkingAvailable()){screenOffInfo();break;}
      tracker.stop();
      try{if(ui.nativeStatus.enabled)await nativeWalker.sync();else await nativeWalker.enable();}
      catch(error){notify(error.message,true);}
      render();break;
    }

    case 'settings': settings();break;
    case 'help': help();break;
    case 'journal': journal();break;
    case 'close-modal': closeModal();break;
    case 'demo-walk': if(developerTools)dispatch({type:'ADD_STEPS',steps:300,source:'demo'});break;
    case 'motion':
      if(tracker.active){tracker.stop();render();}
      else await tracker.start();
      break;
    case 'explore': if(modal.open)closeModal();if(state.battle){ui.tab='battle';render();}else{dispatch({type:'EXPLORE'});if(state.event)menuAdventures();}break;
    case 'return-battle': if(modal.open)closeModal();ui.tab='battle';render();break;
    case 'claim-event':if(modal.open)closeModal();dispatch({type:'CLAIM_EVENT'});break;
    case 'leave-event':if(modal.open)closeModal();dispatch({type:'LEAVE_EVENT'});break;
    case 'buy':dispatch({type:'BUY_ITEM',item:target.dataset.item});if(modal.open){if(target.dataset.item==='ZoomFeather')worldShop();else{showModal('Supplies',petShop());ui.menu='shop';}}break;
    case 'care':if(modal.open)closeModal();petInteract({type:'CARE',monsterId:target.dataset.id,kind:target.dataset.kind},target.dataset.kind);break;
    case 'party':{
      const id=target.dataset.id;
      const ids=state.party.includes(id)?state.party.filter(x=>x!==id):[...state.party,id];
      if(ids.length>3){notify('There is room for three companions on the trail. Let someone rest first.');break;}
      dispatch({type:'SET_PARTY',ids});if(modal.open)menuTeam();break;
    }
    case 'details':details(target.dataset.id);break;
    case 'breed-preview':breedingConfirmation();break;
    case 'breed-confirm':closeModal();dispatch({type:'BREED',aId:ui.aId,bId:ui.bId,actives:ui.inheritedActives,passives:ui.inheritedPassives});ui.inheritedActives=[];ui.inheritedPassives=[];render();break;
    case 'hatch':dispatch({type:'HATCH',eggId:target.dataset.id});break;
    case 'practice':if(modal.open)closeModal();dispatch({type:'PRACTICE'});break;
    case 'retreat-preview':showModal('Return to the Hearth?','<p class="subtle">Your party will return safely. You will not earn victory loot or recruit a monster from this battle.</p><div class="action-stack" style="margin-top:20px">'+btn('Retreat safely','retreat-confirm',{className:'primary'})+btn('Keep battling','close-modal',{className:'secondary'})+'</div>');break;
    case 'retreat-confirm':closeModal();dispatch({type:'RETREAT'});ui.tab='trail';render();break;
    case 'battle-round':{
      if(!state.battle)return;
      claimMapBattle(state.battle.id);
      syncPlans(state.battle);
      const actions=state.battle.allies.filter(f=>f.hp>0).map(f=>({actorId:f.id,...ui.plans[f.id]}));
      dispatch({type:'BATTLE_ROUND',actions});break;
    }
    case 'finish-battle':{
      const bossId=state.battle?.townBossId,won=state.battle?.status==='won';
      dispatch({type:'FINISH_BATTLE',recruit:target.dataset.recruit==='true'});
      ui.tab=bossId?'trail':state.eggs.some(e=>getEggProgress(state,e).ready)?'nursery':'trail';render();
      if(bossId&&won&&state.story?.towns[bossId]?.light){
        const town=getStoryView(state).towns.find(t=>t.id===bossId);
        showModal('Light returns to '+(town?.name||'the town'),'<p class="subtle">'+escape(state.notice)+'</p>'+renderStoryPanel(getStoryView(state),{busy:false})+btn('Walk through the relit town','close-modal',{className:'primary block'}));
      }
      break;
    }
    case 'shelter':dispatch({type:'SHELTER'});break;
    case 'export':exportSave();break;
    case 'import':document.getElementById('import-save').click();break;
    case 'reset-confirm':showModal('Start a new adventure?','<p class="subtle">This starts the new story with one Baby and replaces this browser’s current team, eggs, and progress. Export your current adventure first if you want to keep it.</p><div class="action-stack" style="margin-top:20px">'+btn('Export my save','export',{icon:'download'})+btn('Replace this adventure','reset',{className:'danger'})+btn('Keep playing','close-modal',{className:'secondary'})+'</div>');break;
    case 'reset': ui.starterChoice='';ui.starterName='';tracker.stop();closeModal();state=createGame(Date.now()>>>0);ui.townInterior=null;ui.townPosition=null;ui.townTrail=null;ui.freshSave=false;ui.tab='companions';ui.selectedPet='';ui.aId='';ui.bId='';ui.inheritedActives=[];ui.inheritedPassives=[];persist();render();notify('A new little road begins.');break;
    case 'learn-preview':learnPreview(target.dataset.id,target.dataset.skill);break;
    case 'learn-confirm':{
      const forgetId=document.getElementById('forget-skill')?.value;
      closeModal();dispatch({type:'LEARN',monsterId:target.dataset.id,abilityId:target.dataset.skill,forgetId});break;
    }
  }
}
document.addEventListener('click',event=>{
  const target=event.target.closest('[data-action]');
  if(!target||target.disabled)return;
  handleAction(target.dataset.action,target).catch(error=>{console.error(error);notify('That action could not finish. Please try again.',true);});
});
document.addEventListener('pointerdown',()=>{encounterSound.unlock();},{passive:true});
document.addEventListener('focusin',event=>{if(event.target?.classList?.contains('move-select')||event.target?.classList?.contains('target-select'))claimMapBattle(state.battle?.id);});
document.addEventListener('input',event=>{if(event.target.id==='starter-name')ui.starterName=event.target.value;if(event.target.id==='pet-phrase')ui.talkDraft=event.target.value;});
document.addEventListener('keydown',event=>{
  encounterSound.unlock();
  if(event.target?.id==='pet-phrase'&&event.key==='Enter'&&!event.isComposing&&!event.repeat){event.preventDefault();sayPetPhrase(event.target.value,chosenPet()?.id);}
});
document.addEventListener('change',event=>{
  const target=event.target;
  if(target.id==='arena-pet-select'){ui.selectedPet=target.value;render();}
  if(target.id==='biome-select')dispatch({type:'SET_BIOME',biome:target.value});
  if(target.id==='parent-a'||target.id==='parent-b'){
    const side=target.id==='parent-a'?'aId':'bId',other=side==='aId'?'bId':'aId',previous=ui[side];
    ui[side]=target.value;
    if(ui[other]===target.value)ui[other]=previous;
    ui.inheritedActives=[];ui.inheritedPassives=[];render();
  }
  if(target.dataset.inherit){
    const key=target.dataset.inherit==='active'?'inheritedActives':'inheritedPassives';
    ui[key]=target.checked?[...ui[key],target.value]:ui[key].filter(id=>id!==target.value);
    render();
  }
  if(target.classList.contains('move-select')){
    claimMapBattle(state.battle?.id);
    const plan=ui.plans[target.dataset.actor];if(plan){plan.abilityId=target.value;plan.targetId='';render();}
  }
  if(target.classList.contains('target-select')){
    claimMapBattle(state.battle?.id);
    const plan=ui.plans[target.dataset.actor];if(plan)plan.targetId=target.value;
  }
});
document.getElementById('import-save').addEventListener('change',async event=>{
  const file=event.target.files[0];event.target.value='';if(!file)return;
  if(file.size>2*1024*1024){notify('That file is too large to be a Hearthwild save.',true);return;}
  try {
    const imported=parseGame(await file.text());
    if(!imported){notify('That is not a valid Hearthwild prototype save.',true);return;}
    showModal('Restore this adventure?','<p class="subtle">This replaces this browser’s current adventure with '+imported.monsters.length+' companions and '+number(imported.totalSteps)+' credited steps from your backup.</p><div class="action-stack" style="margin-top:20px">'+btn('Restore this save','restore-confirm',{className:'primary'})+btn('Keep current adventure','close-modal',{className:'secondary'})+'</div>');
    const restoreButton=modal.querySelector('[data-action="restore-confirm"]');
    restoreButton.addEventListener('click',()=>{tracker.stop();state=imported;ui.townInterior=null;ui.townPosition=null;ui.townTrail=null;ui.freshSave=false;ui.aId='';ui.bId='';ui.selectedPet='';ui.tab=state.battle?'battle':state.world.traveling?'trail':'companions';ui.inheritedActives=[];ui.inheritedPassives=[];closeModal();persist();render();notify('Your adventure is home again.');},{once:true});
  } catch { notify('The save file could not be read.',true); }
});
modal.addEventListener('close',()=>{stopPetVoice();const cleanup=gameCleanup;gameCleanup=null;if(cleanup)cleanup();});
window.addEventListener('pagehide',()=>{stopPetVoice();clearMapBattleTimer();persist();});
document.addEventListener('visibilitychange',()=>{if(document.visibilityState==='hidden'){stopPetVoice();clearMapBattleTimer();persist();}else{syncMapBattleTimer();awayReturnAt=Date.now();refreshNativeWalking();presentReturnJournal();}});
try {
  state=reduceGame(state,{type:'TICK',now:Date.now()});
  deviceControls=mountDeviceControls({window,document,onWalk:deviceWalk,onBack:deviceBack,onMenu:deviceMenu,onDirection:deviceDirection,onConfirm:deviceConfirm,onReady:reportDeviceStatus});
  render();
  if(!ui.freshSave)persist();
  refreshNativeWalking();
  ticker=setInterval(()=>dispatch({type:'TICK'},{quiet:true,repaint:ui.tab==='nursery'}),15000);
  if(!isNativeWalkingAvailable()&&'serviceWorker' in navigator&&window.isSecureContext)navigator.serviceWorker.register('./sw.js').catch(()=>{});
} catch(error) {
  failedToStart=true;console.error(error);
  app.innerHTML='<div class="loading"><h1>Your trail needs a moment.</h1><p>The game could not open. Reload this page to try again.</p><button class="button primary" onclick="location.reload()">Reload Hearthwild</button></div>';
}
