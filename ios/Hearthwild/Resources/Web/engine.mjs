// Hearthwild local prototype rules. No accounts, multiplayer, or real-world rewards.
import {createWorld,getWorldView as worldView,getWorldTile,worldTileAccess,advanceWorld,zoomWorld,relightWorldTown,validWorld,WORLD_DIRECTIONS} from './world.mjs?v=8.2';
import {createStory,getStoryView as storyView,TOWN_STORIES,FEATHER_RECIPE,hasTechnology,validStory} from './story.mjs?v=8.2';
import {PET_PHRASES,PET_LESSONS,createPetTalk,interpretPetText,petTalkReply,petTalkView,validPetTalk} from './pet-talk.mjs?v=8.2';
export {PET_PHRASES,PET_LESSONS} from './pet-talk.mjs?v=8.2';
export const SPECIES = {"GR01":{"id":"GR01","family":"Grove","tier":1,"name":"Spriggle","look":"A round field mouse wearing an oversized seed-leaf hood.","role":"support","parents":[],"catalyst":null,"signature":"Sprout Wink"},"GR02":{"id":"GR02","family":"Grove","tier":2,"name":"Mossmellow","look":"A sleepy moss-fleece sheep with tiny mushroom horns.","role":"healer","parents":[],"catalyst":null,"signature":"Mossy Nuzzle"},"GR03":{"id":"GR03","family":"Grove","tier":3,"name":"Bellibloom","look":"A hopping flower creature whose bell-shaped belly gently chimes.","role":"healer","parents":["GR01","GR02"],"catalyst":null,"signature":"Bloom Chime"},"GR04":{"id":"GR04","family":"Grove","tier":4,"name":"Bramblebuck","look":"A lean wooden stag with thorn antlers and a fern mane.","role":"guardian","parents":["GR03","EM02"],"catalyst":"Emberseed","signature":"Bramble Brace"},"EM01":{"id":"EM01","family":"Ember","tier":1,"name":"Wickwyrm","look":"A pocket-sized candle dragon whose flame changes shape with its mood.","role":"caster","parents":[],"catalyst":null,"signature":"Wick Flick"},"EM02":{"id":"EM02","family":"Ember","tier":2,"name":"Coalcoat","look":"A scruffy charcoal cub with warm orange freckles and soot-black paws.","role":"striker","parents":[],"catalyst":null,"signature":"Soot Pounce"},"EM03":{"id":"EM03","family":"Ember","tier":3,"name":"Kilnram","look":"A sturdy ceramic ram with a glowing furnace belly and glazed spiral horns.","role":"guardian","parents":["EM01","EM02"],"catalyst":null,"signature":"Kiln Stance"},"GE01":{"id":"GE01","family":"Gear","tier":1,"name":"Abacrab","look":"A bespectacled brass crab that counts treasures on colorful abacus legs.","role":"support","parents":[],"catalyst":null,"signature":"Counted Cheer"},"GE02":{"id":"GE02","family":"Gear","tier":2,"name":"Bytebat","look":"A tiny mechanical bat with keycap fangs and mismatched glowing eyes.","role":"disruptor","parents":[],"catalyst":null,"signature":"Keycap Rattle"},"OD01":{"id":"OD01","family":"Odd","tier":1,"name":"Socktopus","look":"A grinning octopus made of eight mismatched socks with button eyes.","role":"disruptor","parents":[],"catalyst":null,"signature":"Sock Shuffle"},"OD02":{"id":"OD02","family":"Odd","tier":2,"name":"Turnipunk","look":"A rebellious turnip with a leafy mohawk and pebble-studded root boots.","role":"striker","parents":[],"catalyst":null,"signature":"Root Riot"},"OD03":{"id":"OD03","family":"Odd","tier":3,"name":"Jellyjester","look":"A wobbling jelly comedian in a fruit-peel jester hat.","role":"support","parents":["OD01","OD02"],"catalyst":null,"signature":"Wobble Encore"}};
export const ABILITIES = {"A01":{"id":"A01","name":"Power Pounce","type":"neutral physical","mp":3,"power":42,"target":"one enemy","effect":"Direct damage. This is a learned inheritable ability, separate from universal Attack."},"A02":{"id":"A02","name":"Emberburp","type":"Ember magical","mp":5,"power":32,"target":"one enemy","effect":"Damage; Burn removes 5% of target maximum HP, rounded up, at each of the next two specified burn ticks. Burn cannot stack."},"A03":{"id":"A03","name":"Rime Rattle","type":"Tide magical","mp":4,"power":40,"target":"one enemy","effect":"Damage; Speed −20% through the end of the next round."},"A04":{"id":"A04","name":"Windzip","type":"Gale magical","mp":4,"power":48,"target":"one enemy","effect":"Direct damage."},"A05":{"id":"A05","name":"Briar Grumble","type":"Grove magical","mp":4,"power":36,"target":"one enemy","effect":"Damage; Attack −20% through the end of the next round."},"A06":{"id":"A06","name":"Bolt Bite","type":"Gear physical","mp":4,"power":48,"target":"one enemy","effect":"Direct damage."},"A07":{"id":"A07","name":"Shade Sip","type":"Gloom magical","mp":5,"power":40,"target":"one enemy","effect":"Damage; heal the user for 50% of actual HP damage dealt, rounded down."},"A08":{"id":"A08","name":"Stardrop","type":"Astral magical","mp":4,"power":48,"target":"one enemy","effect":"Direct damage."},"A09":{"id":"A09","name":"Wide Whack","type":"neutral physical","mp":6,"power":24,"target":"all living enemies","effect":"Each enemy is hit separately; no extra power when fewer targets remain."},"A10":{"id":"A10","name":"Comet Confetti","type":"Astral magical","mp":8,"power":28,"target":"all living enemies","effect":"Each enemy is hit separately; no extra power when fewer targets remain."},"A11":{"id":"A11","name":"Armor Peck","type":"neutral physical","mp":5,"power":44,"target":"one enemy","effect":"Use 75% of target Defense for this hit; does not remove buffs or shields."},"A12":{"id":"A12","name":"Last Laugh","type":"neutral physical","mp":6,"power":64,"target":"one enemy","effect":"After damage, the user loses 10% of maximum HP, rounded up; this bypasses all protection and can KO it."},"A13":{"id":"A13","name":"Patchup","type":"healing","mp":6,"healing_power":44,"target":"one living ally","effect":"Restore HP using the healing formula."},"A14":{"id":"A14","name":"Team Soup","type":"healing","mp":10,"healing_power":22,"target":"all living allies","effect":"Heal each ally separately using the healing formula."},"A15":{"id":"A15","name":"Wake Bell","type":"cleanse/healing","mp":4,"healing_power":12,"target":"one living ally","effect":"Remove all negative timed effects, including pending control, then heal. Does not remove control immunity."},"A16":{"id":"A16","name":"Bodyguard","type":"intercept","mp":4,"target":"one other living ally","effect":"Priority action. Until round end, intercept the next single-target damaging action aimed at the chosen ally. Resolve the entire hit and attached effects against the user instead, using the user’s defenses, with direct damage reduced by 35% before Guard/shields. Does not intercept area attacks, non-damaging control, Burn, reflection, recoil or pressure. Consume this protection on the intercepted action even if its damage is fully shielded. A hit redirects at most once; if several Bodyguards protect the same ally, use the first protection established this round. The user cannot select itself."},"A17":{"id":"A17","name":"Shellguard","type":"shield","mp":5,"target":"one living ally","effect":"Shield HP equal to 25% of target maximum HP, rounded down; expires at end of next round. Shield replacement never stacks values."},"A18":{"id":"A18","name":"Rally Hoot","type":"buff","mp":4,"target":"one living ally","effect":"Attack and Magic +20% through end of next round."},"A19":{"id":"A19","name":"Steady Glint","type":"buff","mp":4,"target":"one living ally","effect":"Defense and Resistance +25% through end of next round."},"A20":{"id":"A20","name":"Quickspark","type":"buff","mp":3,"target":"one living ally","effect":"Speed +25% through end of next round; affects initiative starting next round."},"A21":{"id":"A21","name":"Hushpeep","type":"Gloom magical/control","mp":5,"power":24,"target":"one enemy","effect":"Damage now; unless control-immune, Silence during next round prevents MP-cost actions. A blocked action becomes Focus. Also grant shared control immunity through end of round R+3."},"A22":{"id":"A22","name":"Dream Doodle","type":"control","mp":6,"target":"one enemy","effect":"Unless control-immune, Drowsy makes the target skip its action next round. Any direct HP damage taken before that action removes Drowsy; Burn does not. Also grant shared control immunity through end of round R+3. No damage."},"A23":{"id":"A23","name":"Trick Swipe","type":"neutral physical/dispel","mp":4,"power":24,"target":"one enemy","effect":"After damage, remove the target's most recently applied positive timed stat buff or remaining shield. Does not remove passives, control immunity or Guard. No effect to steal or stack."},"A24":{"id":"A24","name":"Recall Bloom","type":"revive","mp":12,"target":"one KO ally","effect":"Restore 30% of target maximum HP, rounded up, and 0 MP. At most one successful revive per team per battle; a failed revive does not consume this team limit. Revived monsters cannot act until the next round."}};
export const PASSIVES = {"P01":{"id":"P01","name":"Stoutheart","effect":"Maximum HP +10%. This is the only stat changed; normalize first, then apply the passive."},"P02":{"id":"P02","name":"Springheel","effect":"Speed +10%, included in the overall +25% positive Speed cap when combined with Quickspark."},"P03":{"id":"P03","name":"Bright Mind","effect":"Magic +10%, included in the overall +25% positive Magic cap when combined with Rally Hoot."},"P04":{"id":"P04","name":"Hard Shell","effect":"Incoming direct physical and magical damage ×0.92 before Guard and shield absorption."},"P05":{"id":"P05","name":"Second Helping","effect":"Healing received +20%; does not boost lifesteal, shield HP or revive."},"P06":{"id":"P06","name":"Pocket Change","effect":"Once per battle, refund 3 MP after the first MP-cost action successfully resolves, capped at 20 MP. Failed or substituted actions do not trigger it."},"P07":{"id":"P07","name":"Last Spark","effect":"Once per battle, after surviving direct HP damage that leaves HP at or below 30% of maximum, restore 4 MP, capped at 20. Does not trigger on recoil, Burn or pressure."},"P08":{"id":"P08","name":"Counterwhisker","effect":"The first two direct physical hits that remove this monster's HP each battle return round(6 × q) damage to the attacker, bypassing Defense and shields. Cannot trigger other effects or loop."}};
export const ROLE_STATS = {"striker":[132,66,48,30,42,48],"guardian":[144,42,66,30,60,30],"caster":[108,30,36,72,60,48],"healer":[120,30,42,60,66,42],"support":[120,36,42,48,54,60],"disruptor":[108,48,36,48,48,66]};
export const ROLE_KITS = {"striker":{"actives":["A01","A06","A11","A12"],"passives":["P01","P08"]},"guardian":{"actives":["A16","A17","A19","A23"],"passives":["P01","P04"]},"caster":{"actives":["A08","A02","A04","A10"],"passives":["P03","P06"]},"healer":{"actives":["A13","A14","A15","A24"],"passives":["P05","P06"]},"support":{"actives":["A18","A09","A20","A07"],"passives":["P02","P06"]},"disruptor":{"actives":["A21","A03","A05","A22"],"passives":["P02","P07"]}};

const VERSION=3,DAY=86400000;
const copy=x=>JSON.parse(JSON.stringify(x)), unique=x=>[...new Set(x)], clamp=(n,a,b)=>Math.min(b,Math.max(a,n));
const fail=m=>{throw new Error(m);}, has=(m,p)=>m.passives.includes(p), living=t=>t.filter(m=>m.hp>0);
const mid=(s,i)=>s.monsters.find(m=>m.id===i), ident=(s,p)=>p+(++s.seq);
SPECIES.GR05={id:'GR05',family:'Grove',tier:1,name:'Dewdrop',look:'A mint-green jelly slime with a warm glowing core and tiny expressive eyes.',role:'striker',parents:[],catalyst:null,signature:'Dewdrop Bounce'};
export const STARTERS=[
  {id:'GR05',speciesId:'GR05',name:'Dewdrop',temperament:'One wobbly little beginning',description:'A mint-green baby slime with a warm glowing core, big feelings, and a springy little bounce.'}
];
const NATIVE_ID=/^[A-Fa-f0-9]{8}-[A-Fa-f0-9]{4}-[A-Fa-f0-9]{4}-[A-Fa-f0-9]{4}-[A-Fa-f0-9]{12}$/;
const RECEIPT_ID=/^[A-Za-z0-9:_-]{6,100}$/;
export function getJourney(s){
  const introComplete=!!s.onboarding?.complete,starterId=s.onboarding?.starterId??null;
  const starter=s.monsters.find(m=>m.id===starterId),stage=starter?getGrowth(starter).stage:0;
  const requirements=[
    {id:'growth',label:'Raise your starter to Young',current:stage,target:2,done:stage>=2},
    {id:'bond',label:'Build 65 Bond with your starter',current:starter?.bond??0,target:65,done:(starter?.bond??0)>=65},
    {id:'encounters',label:'Complete three Trail encounters',current:Math.min(s.completed,3),target:3,done:s.completed>=3}
  ];
  const secondCaught=!!s.journey?.secondCaught,unlocked=introComplete&&(!!s.journey?.unlocked||requirements.every(r=>r.done)||secondCaught);
  return {introComplete,legacy:!!s.onboarding?.legacy,starterId,canRecruit:unlocked,unlocked,requirements,secondCaught,
    chapter:!introComplete?'prologue':secondCaught?'growing-hearth':unlocked?'second-companion':'first-friend',
    title:!introComplete?'A little light in the woods':secondCaught?'A Hearth with room to grow':unlocked?'Ready to welcome another': 'One little friend, one big beginning',
    description:!introComplete?'Meet your first companion and begin your story.':secondCaught?'Keep raising your companions. When two reach Adult, a new bloodline can begin.':unlocked?'Your starter trusts you. Win a wild Trail battle to invite your second baby home.':'Raise your starter, earn its trust, and explore together before welcoming another monster.'};
}
function updateJourney(s){
  if(s.onboarding?.complete&&!s.journey.unlocked&&getJourney(s).unlocked){
    s.journey.unlocked=true;
    const message='Mira smiles: your starter trusts you now. Win your next wild Trail battle to welcome a second baby.';
    s.notice=(s.notice+' '+message).trim();s.log.unshift(message);s.log=s.log.slice(0,40);
  }
}
export const BIOMES=['Greenway','Warmstone'];
export const HABITAT_POOLS={Greenway:['GR01','GR02','EM01','EM02','OD01','OD02','GE01','GE02'],Warmstone:['EM01','EM02','OD01','GE01'],Oddfen:['OD01','OD02','GR01','GR02'],Clockwork:['GE01','GE02','OD01','EM02']};
export function getWorldView(state){return worldView(state,SPECIES);}
export function getStoryView(state){return storyView(state,SPECIES);}
export function getPetTalkView(state,monsterId){return petTalkView(state,monsterId);}
export function getMapEncounterView(state){
  const b=state.battle,m=b?.mapEncounter;if(!m)return null;
  const remainingSeconds=Math.max(0,Math.ceil((m.deadline-state.now)/1000));
  return {battleId:b.id,mode:m.mode,deadline:m.deadline,waitSeconds:m.waitSeconds,remainingSeconds,canAuto:b.status==='active'&&m.mode==='waiting'&&remainingSeconds===0,startedAt:m.startedAt,resolvedAt:m.resolvedAt,status:b.status};
}
export function getSecretView(state){const tileId=state.world.x+','+state.world.y,cell=state.secrets.tiles[tileId];return {tileId,taps:cell?.taps||0,found:!!cell?.found,exhausted:!!cell&&(cell.found||cell.taps===8),canTap:state.onboarding.complete&&state.monsters.length>0&&!state.battle&&!state.event&&state.world.visited.includes(tileId),lastFind:state.secrets.lastFind?copy(state.secrets.lastFind):null};}
export const RECIPES=Object.values(SPECIES).filter(s=>s.parents.length).map(s=>({parents:s.parents,speciesId:s.id,catalyst:s.catalyst,cost:s.tier>=4?150:75}));
export const GROWTH_STAGES=[
  {stage:1,name:'Baby',threshold:0,multiplier:.75},
  {stage:2,name:'Young',threshold:40,multiplier:.90},
  {stage:3,name:'Adult',threshold:100,multiplier:1}
];
export const FOODS={
  meal:{id:'meal',name:'Trail meal',price:10,quantity:2,hunger:35,energy:0,growth:6,bond:3,icon:'meal',description:'A familiar meal. Hunger −35 and 6 growth during the first three meals today.'},
  berry:{id:'berry',name:'Sunberry',price:8,quantity:1,hunger:18,energy:5,growth:8,bond:2,icon:'leaf',description:'A little juicy snack. Hunger −18, energy +5, and 8 growth.'},
  stew:{id:'stew',name:'Hearty stew',price:18,quantity:1,hunger:50,energy:15,growth:10,bond:3,icon:'meal',description:'A warm favorite. Hunger −50, energy +15, and 10 growth.'}
};
export const CARE_ITEMS={
  growthTreat:{id:'growthTreat',name:'Growth treat',price:25,quantity:1,growth:10,icon:'spark',description:'Adds 10 growth. At most two growth treats per companion each day.'},
  trainingCharm:{id:'trainingCharm',name:'Training charm',price:20,quantity:1,growth:4,xp:20,icon:'shield',description:'A focused little lesson: 20 battle XP and 4 growth. Two rewarding uses per day.'},
  soap:{id:'soap',name:'Cloud soap',price:8,quantity:1,growth:6,energy:8,icon:'spark',description:'A bubbly bath: cleanliness +60, energy +8, and 6 growth. Two rewarding baths per day.'}
};
const PET_ITEM_IDS=['meal','berry','stew','growthTreat','trainingCharm','soap'];
const GAME_IDS=['berry-catch','memory'];
function freshPetCare(now){return {day:Math.floor(now/DAY),pets:0,washes:0,meals:0,plays:0,arena:0,games:{'berry-catch':0,memory:0},itemUses:{growthTreat:0,trainingCharm:0,soap:0}};}
function freshExpedition(){return {enabled:true,paused:null,reports:[],lastReadId:null};}
function freshSecrets(){return {version:1,tiles:{},lastFind:null};}
function secretPlan(seed,tileId){
  if(tileId==='4,4')return {threshold:4,itemId:'berry',quantity:1};
  const[x,y]=tileId.split(',').map(Number);let n=(seed^Math.imul(x+11,374761393)^Math.imul(y+23,668265263))>>>0;n=Math.imul(n^(n>>>13),1274126177);n=(n^(n>>>16))>>>0;
  if(n%100>=60)return null;
  const roll=(n>>>8)%100,itemId=roll<35?'meal':roll<60?'berry':roll<75?'dust':roll<85?'wood':roll<95?'gold':'ZoomFeather';
  return {threshold:3+(n>>>24)%6,itemId,quantity:itemId==='gold'?5:1};
}
function petCare(s,m){if(!m.petCare||m.petCare.day!==Math.floor(s.now/DAY))m.petCare=freshPetCare(s.now);return m.petCare;}
export function getGrowth(m){const value=clamp(Number(m.growthXP)||0,0,100),stage=value>=100?3:value>=40?2:1,current=GROWTH_STAGES[stage-1],next=GROWTH_STAGES[stage]||null;return {stage,name:current.name,xp:value,nextThreshold:next?.threshold??null,progress:next?(value-current.threshold)/(next.threshold-current.threshold)*100:100,remaining:next?next.threshold-value:0,canBreed:stage===3};}
export function getMood(m){return m.hunger>=70?'grumpy':m.energy<25?'sleepy':m.bond>=80?'affectionate':'playful';}
function grow(m,n){m.growthXP=clamp((m.growthXP||0)+n,0,100);m.stage=getGrowth(m).stage;}
function feed(s,m,foodId){const food=FOODS[foodId];if(!Object.hasOwn(FOODS,foodId)||!food)fail('Choose a food from the pantry.');if(m.hunger<=0)fail(m.name+' is already full. Play a little first.');if(s.items[foodId]<1)fail('You need '+food.name+'. The home stall can help.');const care=petCare(s,m),reward=care.meals<3;s.items[foodId]--;m.hunger=Math.max(0,m.hunger-food.hunger);m.energy=Math.min(100,m.energy+food.energy);if(reward){grow(m,food.growth);m.bond=clamp(m.bond+food.bond,0,100);}care.meals++;m.fedToday=true;note(s,m.name+' enjoyed '+food.name+'. Hunger −'+food.hunger+(reward?' • Growth +'+food.growth:' • A happy full tummy')+'.');}

function rng(s){s.rng=(s.rng+0x6D2B79F5)>>>0;let t=s.rng;t=Math.imul(t^t>>>15,t|1);t^=t+Math.imul(t^t>>>7,t|61);return ((t^t>>>14)>>>0)/4294967296;}
function learnable(role,level){const k=ROLE_KITS[role];return {actives:k.actives.filter((_,i)=>level>=[1,5,10,20][i]),passives:k.passives.filter((_,i)=>level>=[1,15][i])};}
function makeMonster(s,speciesId,level=1,extra={}){const p=SPECIES[speciesId],k=learnable(p.role,level);const m={id:ident(s,'m'),speciesId,name:p.name,level,xp:0,grade:0,bond:60,hunger:22,energy:85,actives:[...k.actives],passives:[...k.passives],history:unique([...k.actives,...k.passives]),pendingSkills:[],growthXP:0,stage:1,cleanliness:75,petCare:freshPetCare(s.now),careDay:Math.floor(s.now/DAY),fedToday:false,playedToday:false,restAt:null,...extra};m.actives=unique(m.actives).slice(0,4);m.passives=unique(m.passives).slice(0,2);m.history=unique([...m.history,...m.actives,...m.passives]);return m;}
export function createGame(seed=742801,now=Date.now()){
  let n=Number(seed);if(!Number.isFinite(n)){n=2166136261;for(const c of String(seed))n=Math.imul(n^c.charCodeAt(0),16777619);}
  return {version:VERSION,rng:(n>>>0)||742801,seq:0,now,createdAt:now,totalSteps:0,stepRemainder:0,stepSources:{demo:0,motion:0,native:0},nativeTotals:{},nativeReceipts:[],tickets:0,completed:0,biome:'Greenway',gold:0,
    items:{meal:0,berry:0,stew:0,growthTreat:0,trainingCharm:0,soap:0,wood:0,stone:0,dust:0,Emberseed:0,ZoomFeather:0},monsters:[],party:[],eggs:[],retired:[],journal:[],battle:null,event:null,lastBattle:null,firstEggMade:false,firstRecruitClaimed:false,wildCount:0,recruitFails:{},gameReceipts:[],
    onboarding:{step:0,complete:false,starterId:null,legacy:false},journey:{unlocked:false,secondCaught:false},expedition:freshExpedition(),world:createWorld((n>>>0)||742801),story:createStory(),secrets:freshSecrets(),talk:createPetTalk(),notice:'',log:['A small light is waiting at the old waystation.'],town:{name:'Hearthwild',residents:1}};
}

function rawStats(m){const q=(m.level+20)/50,g=(1+clamp(m.grade||0,0,10)/100)*GROWTH_STAGES[getGrowth(m).stage-1].multiplier*(m.wildling?.5:1),v=ROLE_STATS[SPECIES[m.speciesId].role].map(n=>Math.round(n*q*g));return Object.fromEntries(['hp','attack','defense','magic','resistance','speed'].map((k,i)=>[k,v[i]]));}
export function getStats(m){const st=rawStats(m);if(has(m,'P01'))st.hp=Math.round(st.hp*1.1);if(has(m,'P02'))st.speed=Math.round(st.speed*1.1);if(has(m,'P03'))st.magic=Math.round(st.magic*1.1);return st;}
export function getEggProgress(s,e){const n=Math.max(0,s.completed-e.createdCompleted)+(e.practiceProgress||0);return {completed:Math.min(n,e.requiredEncounters),required:e.requiredEncounters,ready:n>=e.requiredEncounters||s.now>=e.readyAt,minutesRemaining:Math.max(0,Math.ceil((e.readyAt-s.now)/60000))};}
export function getBreedingPreview(s,aId,bId,actives=[],passives=[],legacySpeciesId){const a=mid(s,aId),b=mid(s,bId),p={valid:false,error:'',speciesId:null,species:null,parents:[a,b].filter(Boolean),actives:[],passives:[],cost:0,catalyst:null,grade:0,hatchEncounters:s.firstEggMade?5:1,hatchMinutes:30};if(!a||!b)return {...p,error:'Choose two companions.'};if(aId===bId)return {...p,error:'Choose two different companions.'};const pair=[a.speciesId,b.speciesId].sort().join(','),r=RECIPES.find(x=>[...x.parents].sort().join(',')===pair),sp=r?.speciesId||([a.speciesId,b.speciesId].includes(legacySpeciesId)?legacySpeciesId:a.speciesId),k=learnable(SPECIES[sp].role,1);Object.assign(p,{speciesId:sp,species:SPECIES[sp],catalyst:r?.catalyst||null,grade:Math.min(10,1+Math.floor(((a.grade||0)+(b.grade||0))/2)),cost:s.firstEggMade?(r?.cost||50):0,actives:unique([...k.actives,...actives]),passives:unique([...k.passives,...passives])});if(a.loaner||b.loaner)p.error='Shelter loaners cannot breed.';else if(!getGrowth(a).canBreed||!getGrowth(b).canBreed)p.error='Both parents must reach Adult, stage 3 of 3.';else if(s.battle||s.event)p.error='Finish your current encounter first.';else if(s.eggs.length>=2)p.error='Hatch an egg to free a nursery cradle.';else if(unique(actives).length!==actives.length||actives.length>2||unique(passives).length!==passives.length||passives.length>1)p.error='Choose at most two distinct actives and one passive.';else if(actives.some(i=>!ABILITIES[i]||![...a.actives,...b.actives].includes(i))||passives.some(i=>!PASSIVES[i]||![...a.passives,...b.passives].includes(i)))p.error='Only abilities currently known by a parent can be inherited.';else if(p.actives.length>4||p.passives.length>2)p.error='The child has room for four actives and two passives.';else if(p.catalyst&&!(s.items[p.catalyst]>0))p.error='You need one '+p.catalyst+'.';else if(s.gold<p.cost)p.error='You need more gold for Soulweaving.';else p.valid=true;return p;}
function note(s,m){s.notice=m;s.log.unshift(m);s.log=s.log.slice(0,40);}
function idle(s){if(s.battle||s.event)fail('Finish your current encounter first.');}
function party(s){const p=s.party.map(i=>mid(s,i)).filter(Boolean).slice(0,3);if(!p.length)fail('Choose a party companion or borrow one from the shelter.');return p;}
function refreshEggs(s){for(const e of s.eggs)e.ready=getEggProgress(s,e).ready;}
function xp(m,n){if(m.loaner)return;m.xp+=n;while(m.level<50&&m.xp>=20+10*m.level){m.xp-=20+10*m.level;m.level++;const k=learnable(SPECIES[m.speciesId].role,m.level);for(const i of [...k.actives,...k.passives]){const l=ABILITIES[i]?m.actives:m.passives,max=ABILITIES[i]?4:2;if(!m.history.includes(i)){if(l.length<max){l.push(i);m.history.push(i);}else m.pendingSkills=unique([...m.pendingSkills,i]);}}}if(m.level===50)m.xp=0;}
function wear(s){for(const m of party(s)){if(m.hunger>=80||m.energy<20)m.bond=clamp(m.bond-4,0,100);m.hunger=clamp(m.hunger+4,0,100);m.energy=clamp(m.energy-5,0,100);m.cleanliness=clamp((m.cleanliness??75)-4,0,100);}}
function complete(s,win=false,ids=s.party){s.completed++;for(const i of ids){const m=mid(s,i);if(m){xp(m,win?50:20);grow(m,win?8:4);}}if(s.completed>=10)s.town.residents=Math.max(s.town.residents,2);if(s.completed>=20)s.town.residents=Math.max(s.town.residents,3);if(s.completed>=40)s.town.residents=Math.max(s.town.residents,4);refreshEggs(s);}
function fighter(m,id){const stats=getStats(m);return {id:id||m.id,monsterId:m.id,speciesId:m.speciesId,name:m.name,level:m.level,grade:m.grade,growthXP:m.growthXP,stage:m.stage,wildling:!!m.wildling,stats,hp:stats.hp,mp:20,actives:[...m.actives],passives:[...m.passives],statuses:{},shield:0,shieldUntil:0,guard:false,counterUses:0,refunded:false,sparked:false};}
function startBattle(s,practice=false,speciesId,arena=false){const p=party(s),avg=p.reduce((n,m)=>n+m.level,0)/p.length,level=arena?Math.max(1,Math.round(avg-1)):practice?1:Math.max(1,Math.round(avg-2)),sp=arena?'OD02':practice?'EM01':speciesId||(s.biome==='Warmstone'?'EM02':'GR02'),gentle=!practice&&!getJourney(s).unlocked&&p.length===1,enemy=makeMonster(s,sp,level,{bond:50,wildling:gentle}),e2=(arena||!practice)&&p.length===3&&s.wildCount>4&&rng(s)<.3?makeMonster(s,s.biome==='Warmstone'?'OD02':'GR01',Math.max(1,level-2)):null;s.battle={id:ident(s,'battle'),allies:p.map(m=>fighter(m)),enemies:[fighter(enemy,'foe1'),...(e2?[fighter(e2,'foe2')]:[])],round:1,status:'active',log:[arena?'The little Arena begins. Your companions can gain growth without permanent loss.':practice?'A friendly practice begins. No rewards or permanent losses.':'A wild '+SPECIES[sp].name+' appeared!'],practice,arena,gentle,canRecruit:getJourney(s).canRecruit,ticketBacked:!practice,recruitSpeciesId:sp,recruitLevel:level,partyIds:p.map(m=>m.id),revives:{allies:false,enemies:false},resultApplied:false,guaranteedRecruit:!practice&&getJourney(s).canRecruit&&!s.firstRecruitClaimed};}
const active=(f,k,r)=>f.statuses[k]&&(f.statuses[k].from||0)<=r&&f.statuses[k].until>=r;
function combatStat(f,k,r){const base=rawStats(f)[k];let pos=0,neg=0;if(k==='magic'&&has(f,'P03'))pos=.1;if(k==='speed'&&has(f,'P02'))pos=.1;if(active(f,'rally',r)&&['attack','magic'].includes(k))pos+=.2;if(active(f,'steady',r)&&['defense','resistance'].includes(k))pos+=.25;if(active(f,'quick',r)&&k==='speed')pos+=.25;if(active(f,'attackDown',r)&&k==='attack')neg=.2;if(active(f,'speedDown',r)&&k==='speed')neg=.2;return Math.round(base*(1+Math.min(.25,pos))*(1-neg));}
function affinity(element,f){if(!element||element==='neutral')return 1;const family=SPECIES[f.speciesId].family,beats={Grove:'Tide',Tide:'Ember',Ember:'Grove',Gear:'Gale',Gale:'Gloom',Gloom:'Astral',Astral:'Gear'};return beats[element]===family?1.25:beats[family]===element?.8:1;}
function moveData(i){if(i==='attack')return {id:i,name:'Attack',mp:0,type:'neutral physical',power:32,target:'one enemy'};if(i==='guard')return {id:i,name:'Guard',mp:0,type:'guard',target:'self'};if(i==='focus')return {id:i,name:'Focus',mp:0,type:'resource',target:'self'};return ABILITIES[i]?{...ABILITIES[i]}:null;}
function blog(b,m){b.log.push(m);b.log=b.log.slice(-60);}
const own=(b,f)=>b.allies.includes(f)?b.allies:b.enemies,foes=(b,f)=>b.allies.includes(f)?b.enemies:b.allies;
function heal(a,t,p,r){let n=Math.round(p*(a.level+20)/50*combatStat(a,'magic',r)/(combatStat(a,'magic',r)+40));if(has(t,'P05'))n=Math.round(n*1.2);n=Math.min(t.stats.hp-t.hp,n);t.hp+=n;return n;}
function timed(t,k,r,extra={}){t.statuses[k]={until:r+1,...extra};}
function hit(a,t,m,b,intercept=false){const physical=m.type.includes('physical'),o=combatStat(a,physical?'attack':'magic',b.round);let d=combatStat(t,physical?'defense':'resistance',b.round);if(m.id==='A11')d*=.75;let n=Math.max(1,Math.round(m.power*(a.level+20)/50*o/(o+d)*affinity(m.type.split(' ')[0],t)));if(has(t,'P04'))n*=.92;if(intercept)n*=.65;if(t.guard)n*=.5;n=Math.round(n);const shielded=Math.min(n,t.shield);t.shield-=shielded;const removed=Math.min(t.hp,n-shielded);t.hp=Math.max(0,t.hp-(n-shielded));if(removed>0){delete t.statuses.drowsy;if(physical&&has(t,'P08')&&t.counterUses<2){t.counterUses++;const back=Math.round(6*(t.level+20)/50);a.hp=Math.max(0,a.hp-back);blog(b,t.name+"'s Counterwhisker returned "+back+' damage.');}if(t.hp>0&&t.hp<=t.stats.hp*.3&&has(t,'P07')&&!t.sparked){t.sparked=true;t.mp=Math.min(20,t.mp+4);}}blog(b,a.name+' used '+m.name+': '+removed+' damage to '+t.name+(shielded?' ('+shielded+' shielded)':'')+'.');return removed;}
function ended(b){const a=living(b.allies).length,e=living(b.enemies).length;if(!a&&!e)b.status='draw';else if(!e)b.status='won';else if(!a)b.status='lost';return b.status!=='active';}
function ai(b,a){const hurt=living(own(b,a)).find(f=>f.hp<f.stats.hp*.5),heal=a.actives.find(i=>['A13','A14','A15'].includes(i)&&a.mp>=ABILITIES[i].mp);if(hurt&&heal)return {actorId:a.id,abilityId:heal,targetId:hurt.id};const attacks=a.actives.filter(i=>ABILITIES[i]?.power&&ABILITIES[i].mp<=a.mp&&i!=='A12'),i=attacks.length?attacks[b.round%attacks.length]:'attack',targets=living(foes(b,a));return {actorId:a.id,abilityId:i,targetId:targets[(b.round-1)%targets.length]?.id};}
function resolve(b,a,plan){if(a.hp<=0||a.revivedRound===b.round)return;if(active(a,'drowsy',b.round)){blog(b,a.name+' is drowsy and skips this turn.');return;}let m=moveData(plan.abilityId);if(!m||(!['attack','guard','focus'].includes(m.id)&&!a.actives.includes(m.id)))m=moveData('attack');if((active(a,'silence',b.round)&&m.mp>0)||a.mp<m.mp){blog(b,a.name+' cannot use '+m.name+' and focuses instead.');m=moveData('focus');}const team=own(b,a),enemy=foes(b,a),enemyTarget=m.target.includes('enemy')||m.target.includes('enemies'),ko=m.id==='A24';let t=[...team,...enemy].find(f=>f.id===plan.targetId);if(m.target==='self')t=a;else if(enemyTarget&&(!enemy.includes(t)||t.hp<=0))t=living(enemy)[0];else if(!enemyTarget&&(!team.includes(t)||(ko?t.hp>0:t.hp<=0)||(m.id==='A16'&&t===a)))t=m.id==='A16'?living(team).find(f=>f!==a):ko?team.find(f=>f.hp<=0):a;const side=team===b.allies?'allies':'enemies';if(!t||(ko&&b.revives[side]))m=moveData('focus');a.mp-=m.mp;if(m.id==='focus'){a.mp=Math.min(20,a.mp+3);blog(b,a.name+' focused and restored 3 MP.');return;}if(m.id==='guard'){a.guard=true;blog(b,a.name+' guards against incoming attacks.');return;}if(m.id==='A16'){if(!t.protector)t.protector=a.id;blog(b,a.name+' protects '+t.name+' for this round.');}else if(m.id==='A17'){t.shield=Math.max(t.shield,Math.floor(t.stats.hp*.25));t.shieldUntil=b.round+1;blog(b,a.name+' shielded '+t.name+' ('+t.shield+' shield HP).');}else if(['A18','A19','A20'].includes(m.id)){timed(t,{A18:'rally',A19:'steady',A20:'quick'}[m.id],b.round);blog(b,a.name+' used '+m.name+' on '+t.name+'.');}else if(m.id==='A24'){t.hp=Math.ceil(t.stats.hp*.3);t.mp=0;t.revivedRound=b.round;b.revives[side]=true;blog(b,a.name+' revived '+t.name+' with '+t.hp+' HP.');}else if(m.healing_power){if(m.id==='A15')for(const k of ['burn','attackDown','speedDown','silence','drowsy'])delete t.statuses[k];for(const f of m.id==='A14'?living(team):[t])blog(b,a.name+' used '+m.name+': '+heal(a,f,m.healing_power,b.round)+' HP restored to '+f.name+'.');}else if(m.id==='A22'){if(!active(t,'immune',b.round)){timed(t,'drowsy',b.round,{from:b.round+1});t.statuses.immune={until:b.round+3};blog(b,a.name+' made '+t.name+' drowsy for next round.');}else blog(b,t.name+' resisted Dream Doodle (control immunity).');}else if(m.power){const area=m.target.includes('all living enemies'),targets=area?living(enemy):[t];let drained=0;for(let v of targets){let intercepted=false;if(!area&&v.protector){const protector=team.concat(enemy).find(f=>f.id===v.protector&&f.hp>0);delete v.protector;if(protector){v=protector;intercepted=true;}}drained+=hit(a,v,m,b,intercepted);if(v.hp>0){if(m.id==='A02')timed(v,'burn',b.round);if(m.id==='A03')timed(v,'speedDown',b.round);if(m.id==='A05')timed(v,'attackDown',b.round);if(m.id==='A21'&&!active(v,'immune',b.round)){timed(v,'silence',b.round,{from:b.round+1});v.statuses.immune={until:b.round+3};}if(m.id==='A23'){if(v.shield)v.shield=0;else for(const k of ['quick','steady','rally'])if(v.statuses[k]){delete v.statuses[k];break;}}}}if(m.id==='A12')a.hp=Math.max(0,a.hp-Math.ceil(a.stats.hp*.1));if(m.id==='A07'&&a.hp>0)a.hp=Math.min(a.stats.hp,a.hp+Math.floor(drained*.5));}if(m.mp>0&&has(a,'P06')&&!a.refunded){a.refunded=true;a.mp=Math.min(20,a.mp+3);}}
function round(s,actions){const b=s.battle;if(!b||b.status!=='active')fail('There is no active battle.');if(!Array.isArray(actions))fail("Choose your team's actions.");const ids=new Set(b.allies.map(f=>f.id));if(actions.some(a=>!ids.has(a.actorId))||new Set(actions.map(a=>a.actorId)).size!==actions.length)fail('Choose one action per companion.');const map=new Map(actions.map(a=>[a.actorId,a])),plans=[...living(b.allies).map(a=>({a,p:map.get(a.id)||{actorId:a.id,abilityId:'attack'}})),...living(b.enemies).map(a=>({a,p:ai(b,a)}))],speeds=new Map(plans.map(({a})=>[a.id,combatStat(a,'speed',b.round)]));for(const f of [...b.allies,...b.enemies]){f.guard=false;delete f.protector;}plans.sort((a,c)=>{const priority=Number(['guard','A16'].includes(c.p.abilityId))-Number(['guard','A16'].includes(a.p.abilityId)),speed=speeds.get(c.a.id)-speeds.get(a.a.id);if(priority||speed)return priority||speed;const preferred=b.round%2?b.allies:b.enemies,as=preferred.includes(a.a),cs=preferred.includes(c.a);if(as!==cs)return as?-1:1;return own(b,a.a).indexOf(a.a)-own(b,c.a).indexOf(c.a);});blog(b,'Round '+b.round);for(const {a,p}of plans){resolve(b,a,p);if(ended(b))break;}if(b.status==='active'){const burns=[...b.allies,...b.enemies].filter(f=>f.hp>0&&active(f,'burn',b.round));for(const f of burns){const n=Math.ceil(f.stats.hp*.05);f.hp=Math.max(0,f.hp-n);blog(b,f.name+' took '+n+' Burn damage.');}ended(b);}if(b.status==='active'&&b.round>=30){b.status='draw';blog(b,'Both sides are worn out. The battle ends in a draw.');}if(b.status==='active'){const prior=b.round++;for(const f of [...b.allies,...b.enemies]){for(const [k,e]of Object.entries(f.statuses))if(e.until<=prior)delete f.statuses[k];if(f.shieldUntil<=prior)f.shield=0;if(f.hp>0)f.mp=Math.min(20,f.mp+1);}}else blog(b,{won:'Victory! Your companions stand together.',lost:'Your party retreats safely. No companions were lost.',draw:'A draw. Everyone returns safely.'}[b.status]);note(s,b.status==='active'?'Round '+(b.round-1)+' resolved. Choose your next plan.':b.status==='won'?'Victory! Collect your rewards.':'Battle complete. Return home safely.');}
function finish(s,action){const b=s.battle;if(!b||b.status==='active')fail('Finish the battle first.');if(b.resultApplied)fail('These rewards have already been collected.');b.resultApplied=true;if(b.townBossId){finishTownBoss(s,b);return;}let message='Practice complete. No gold or encounter progress awarded.';if(b.practice){for(const e of s.eggs)if(e.first&&!e.practiceProgress)e.practiceProgress=1;if(b.arena){let rewarded=0;for(const id of b.partyIds){const m=mid(s,id);if(!m)continue;const care=petCare(s,m);if(care.arena<3){grow(m,b.status==='won'?8:4);xp(m,b.status==='won'?10:5);rewarded++;}care.arena++;}message=rewarded?'Arena '+(b.status==='won'?'victory':'complete')+'! Growth +'+(b.status==='won'?8:4)+' for your companions.':'Arena complete. Today’s three growth rewards are finished; you can keep playing.';}}else{complete(s,b.status==='won',b.partyIds);if(b.status==='won'){const gold=20+Math.floor(rng(s)*16);s.gold+=gold;s.items.meal++;message='Victory rewards: '+gold+' gold and one meal.';if(action.recruit&&b.canRecruit&&getJourney(s).canRecruit){const sp=b.recruitSpeciesId,tries=s.recruitFails[sp]||0,chance=.25+(b.allies.every(f=>f.hp>0)?.15:0);if(b.guaranteedRecruit||tries>=5||rng(s)<chance){const m=makeMonster(s,sp,1,{bond:50});s.monsters.push(m);s.journal=unique([...s.journal,sp]);if(s.party.length<3)s.party.push(m.id);s.firstRecruitClaimed=true;s.journey.secondCaught=true;s.journey.unlocked=true;s.recruitFails[sp]=0;message+=' '+m.name+' joined you!';}else{s.recruitFails[sp]=tries+1;message+=' The wild companion wandered on. Try another encounter.';}}}else message='Your companions return safely. No gold or monsters lost.';}s.lastBattle={canRecruit:!!b.canRecruit,status:b.status,practice:b.practice,arena:!!b.arena,rounds:b.round,log:b.log.slice(-20)};s.battle=null;refreshEggs(s);note(s,message);}
function startTownBoss(s,townId){
  idle(s);const town=TOWN_STORIES[townId],saved=s.story.towns[townId];
  if(!town||!saved)fail('Choose a town guardian from the story journal.');
  if(s.world.x+','+s.world.y!==townId||!s.world.towns.includes(townId))fail('Walk to this town before meeting its guardian.');
  if(saved.bossDefeated)fail('This guardian is already your friend. Its Hearth is bright.');
  const companions=party(s);wear(s);s.world.traveling=false;
  const enemy=makeMonster(s,town.guardian.speciesId,town.guardian.level,{name:town.guardian.name,growthXP:100,stage:3});
  if(townId==='4,1'){enemy.actives=['A05','A13'];enemy.history=unique([...enemy.actives,...enemy.passives]);}
  s.battle={id:ident(s,'battle'),townBossId:townId,allies:companions.map(m=>fighter(m)),enemies:[fighter(enemy,'foe1')],round:1,status:'active',log:[town.guardian.name+' guards '+town.name+'’s dark Hearth. Show this old partner that your companions can be trusted.'],practice:false,arena:false,gentle:false,canRecruit:false,ticketBacked:false,recruitSpeciesId:enemy.speciesId,recruitLevel:enemy.level,partyIds:companions.map(m=>m.id),revives:{allies:false,enemies:false},resultApplied:false,guaranteedRecruit:false};
  note(s,town.guardian.name+' is ready. A fair battle may open a conversation.');
}
function finishTownBoss(s,b){
  const town=TOWN_STORIES[b.townBossId],saved=s.story.towns[b.townBossId];let message;
  if(b.status==='won'&&!saved.bossDefeated){
    saved.bossDefeated=true;saved.light=true;saved.level=2;s.gold+=town.gold;
    for(const id of b.partyIds){const m=mid(s,id);if(m){xp(m,25);grow(m,6);}}
    relightWorldTown(s.world,town.id);
    message=town.guardian.name+' lowers their guard. “Perhaps people and monsters can build a home together again.” '+town.name+'’s Hearth is relit! Its shops and Zoom checkpoint are open. '+town.gold+' gold and a little companion growth are saved once.';
  }else message='Your companions return safely. '+town.guardian.name+' still guards '+town.name+'. Care for your team and try again; there is no entry fee.';
  s.lastBattle={townBossId:b.townBossId,canRecruit:false,status:b.status,practice:false,arena:false,rounds:b.round,log:b.log.slice(-20)};s.battle=null;refreshEggs(s);note(s,message);
}
function spendMaterials(s,cost){for(const[id,n]of Object.entries(cost))if((id==='gold'?s.gold:s.items[id]||0)<n)fail('You need more '+(id==='gold'?'gold':id)+' for this project.');for(const[id,n]of Object.entries(cost))if(id==='gold')s.gold-=n;else s.items[id]-=n;}
function validTownBattle(s){
  const b=s.battle;if(!b)return true;if(b.townBossId===undefined)return b.ticketBacked===!b.practice;
  if(typeof b.townBossId!=='string'||!Object.hasOwn(TOWN_STORIES,b.townBossId))return false;
  const town=TOWN_STORIES[b.townBossId],saved=s.story.towns[b.townBossId],enemy=b.enemies[0];
  return !saved.bossDefeated&&s.world.x+','+s.world.y===b.townBossId&&!s.world.traveling&&!b.practice&&!b.arena&&!b.gentle&&!b.ticketBacked&&!b.canRecruit&&!b.guaranteedRecruit&&b.enemies.length===1&&enemy.speciesId===town.guardian.speciesId&&enemy.level===town.guardian.level&&enemy.stage===3&&enemy.growthXP===100&&b.recruitSpeciesId===enemy.speciesId;
}
const MAP_ENCOUNTER_WAITS=[15,30,60];
function mapEncounterClock(s,a){
  if(a.now!==undefined&&(!Number.isFinite(a.now)||a.now<0||a.now>1e15))fail('That encounter time is invalid.');
  return Math.floor(s.now);
}
function claimMapBattle(s,battleId){
  const b=s.battle;
  if(!b||typeof battleId!=='string'||b.id!==battleId||!b.mapEncounter||!validMapEncounter(s)||b.status!=='active'||b.mapEncounter.mode==='auto')fail('That waiting map battle is no longer available.');
  if(b.mapEncounter.mode==='waiting'){b.mapEncounter.mode='manual';note(s,'Your team is waiting for your commands. The automatic battle countdown is stopped.');}
}
function autoMapBattle(s,a){
  const now=mapEncounterClock(s,a),b=s.battle;
  if(a.immediate!==undefined&&typeof a.immediate!=='boolean')fail('Choose whether to battle automatically now.');
  if(!b||typeof a.battleId!=='string'||b.id!==a.battleId||!b.mapEncounter||!validMapEncounter(s)||b.mapEncounter.mode!=='waiting'||b.status!=='active')fail('That waiting map battle is no longer available.');
  if(a.immediate!==true&&now<b.mapEncounter.deadline)fail('Your team is still waiting for your choice.');
  b.mapEncounter.mode='auto';
  for(let turns=0;b.status==='active'&&turns<30;turns++)round(s,living(b.allies).map(f=>ai(b,f)));
  if(b.status==='active')fail('This battle could not resolve safely.');
  b.mapEncounter.resolvedAt=now;
  note(s,b.status==='won'?'Your companions won their automatic battle. Review the result and choose whether to invite the wild companion.':'Your companions finished their automatic battle safely. Review the result before continuing.');
}
function validMapEncounter(s){
  const b=s.battle;if(!b||b.mapEncounter===undefined)return true;
  const m=b.mapEncounter,keys=['version','source','mode','startedAt','deadline','waitSeconds','resolvedAt'];
  if(!m||typeof m!=='object'||Array.isArray(m)||Object.keys(m).length!==keys.length||keys.some(key=>!Object.hasOwn(m,key)))return false;
  if(m.version!==1||m.source!=='map'||!['waiting','manual','auto'].includes(m.mode)||!MAP_ENCOUNTER_WAITS.includes(m.waitSeconds))return false;
  if(b.townBossId!==undefined||b.practice||b.arena||!b.ticketBacked||b.resultApplied!==false||!Number.isSafeInteger(b.round)||b.round<1||b.round>30)return false;
  if(!Number.isSafeInteger(m.startedAt)||m.startedAt<0||m.startedAt>s.now||!Number.isSafeInteger(m.deadline)||m.deadline>1e15||m.deadline!==m.startedAt+m.waitSeconds*1000)return false;
  if(m.mode==='waiting')return b.status==='active'&&b.round===1&&m.resolvedAt===null;
  if(m.mode==='manual')return m.resolvedAt===null;
  return b.status!=='active'&&Number.isSafeInteger(m.resolvedAt)&&m.resolvedAt>=m.startedAt&&m.resolvedAt<=s.now;
}
function resolveExpedition(s,a){
  const max=a.maxEncounters??60,source=a.source??'demo',steps=a.steps??0;
  if(!Number.isInteger(max)||max<1||max>60)fail('Choose between one and 60 banked adventures.');
  if(!['native','demo'].includes(source)||!Number.isSafeInteger(steps)||steps<0||steps>2000000)fail('That expedition walking summary is invalid.');
  if(!s.expedition.enabled){note(s,'Automatic adventures are switched off.');return;}
  if(s.expedition.paused){note(s,'Your companions are resting after their last expedition. Resume automatic adventures when you are ready.');return;}
  if(s.battle||s.event){note(s,'Finish your current encounter before your companions set off on automatic adventures.');return;}
  if(!s.tickets){note(s,'Walk to earn an encounter before your companions set off.');return;}
  party(s);
  const area=getWorldTile(s.world.seed,s.world.x,s.world.y),before={gold:s.gold,items:{...s.items}},report={id:ident(s,'expedition'),createdAt:s.now,source,steps,encounters:0,totals:{wins:0,losses:0,draws:0,recruits:0,gold:0,items:{}},entries:[],pauseReason:null};
  const budget=Math.min(max,s.tickets);
  for(let i=0;i<budget;i++){
    const owned=new Set(s.monsters.map(m=>m.id));
    apply(s,{type:'EXPLORE'});
    let entry;
    if(s.battle){
      const names=s.battle.enemies.map(f=>f.name).join(' and ');
      while(s.battle.status==='active')round(s,living(s.battle.allies).map(f=>ai(s.battle,f)));
      const outcome=s.battle.status,rounds=s.battle.round;
      finish(s,{recruit:true});
      const recruited=s.monsters.find(m=>!owned.has(m.id));
      entry={type:'battle',outcome,rounds,text:outcome==='won'?'Won a '+rounds+'-round battle with '+names+'.':outcome==='lost'?'Retreated safely after '+rounds+' rounds with '+names+'.':'Drew a '+rounds+'-round battle with '+names+'. Everyone returned safely.'};
      report.totals[outcome==='won'?'wins':outcome==='lost'?'losses':'draws']++;
      if(recruited){entry.recruit={id:recruited.id,name:recruited.name,speciesId:recruited.speciesId};entry.text+=' '+recruited.name+' joined your Hearth as a baby!';report.totals.recruits++;}
      if(outcome!=='won'){report.pauseReason=outcome==='lost'?'defeat':'draw';s.expedition.paused=report.pauseReason;}
    }else{
      const event=s.event;
      if(event.type==='merchant'){
        entry={type:'merchant',text:'You chatted with Mira at her wandering stall. “A little care each day helps a companion grow.” You waved goodbye without buying anything.'};
        apply(s,{type:'LEAVE_EVENT'});
      }else{
        entry={type:event.type==='clue'?'clue':'items',text:event.type==='clue'?event.title+': '+event.text:'Found a tucked-away trail cache: 15 gold, two meals, and two wood.'};
        apply(s,{type:'CLAIM_EVENT'});
      }
    }
    entry.text+=' Trail: '+area.name+' ('+area.habitat+').';report.encounters++;report.entries.push(entry);updateJourney(s);
    if(report.pauseReason)break;
  }
  report.totals.gold=s.gold-before.gold;
  for(const[id,n]of Object.entries(s.items))if(n>before.items[id])report.totals.items[id]=n-before.items[id];
  s.expedition.reports.unshift(report);s.expedition.reports=s.expedition.reports.slice(0,5);
  note(s,'Your companions returned from '+report.encounters+' automatic adventure'+(report.encounters===1?'':'s')+'. Read their Trail report.'+(report.pauseReason?' They are resting until you resume automatic adventures.':''));
}
function apply(s,a){if(Number.isFinite(a.now))s.now=Math.max(s.now,a.now);
  if(!s.onboarding.complete&&!['ONBOARD_NEXT','CHOOSE_STARTER','TICK','ADD_STEPS'].includes(a.type))fail('Finish the opening story and choose your one starter first.');
  switch(a.type){
case'ONBOARD_NEXT':if(s.onboarding.complete||s.onboarding.step>=2)fail('Choose the baby who will begin this adventure with you.');s.onboarding.step++;note(s,s.onboarding.step===1?'A lost baby needs a home.':'Choose one little companion.');break;
case'CHOOSE_STARTER':{
  if(s.onboarding.complete||s.onboarding.step!==2||s.monsters.length)fail('Your starter is already chosen, or the story is not ready.');
  if(!STARTERS.some(starter=>starter.speciesId===a.speciesId))fail('Dewdrop, your baby slime, is waiting to meet you.');
  if(a.nickname!==undefined&&(typeof a.nickname!=='string'||a.nickname.trim().length>30))fail('A nickname can be up to 30 characters.');
  const name=typeof a.nickname==='string'&&a.nickname.trim()?a.nickname.trim():SPECIES[a.speciesId].name;
  const m=makeMonster(s,a.speciesId,1,{name,bond:60});s.monsters=[m];s.party=[m.id];s.journal=[m.speciesId];s.onboarding={step:3,complete:true,starterId:m.id,legacy:false};
  s.tickets=Math.min(60,s.tickets+1);s.gold+=60;
  for(const[id,n]of Object.entries({meal:4,berry:2,stew:0,growthTreat:0,trainingCharm:0,soap:1,wood:2,stone:2,dust:0,Emberseed:0,ZoomFeather:1}))s.items[id]=(s.items[id]||0)+n;
  note(s,m.name+' chose you, too. One baby, one little Hearth, and your first Trail encounter.');break;
}
case'TICK':refreshEggs(s);break;
case'SET_AUTO_EXPEDITION':if(typeof a.enabled!=='boolean')fail('Choose whether automatic adventures are enabled.');s.expedition.enabled=a.enabled;if(a.enabled)s.expedition.paused=null;note(s,a.enabled?'Your companions can adventure using walking encounters.':'Automatic adventures are switched off.');break;
case'RESOLVE_EXPEDITION':resolveExpedition(s,a);break;
case'MARK_EXPEDITION_READ':if(typeof a.reportId!=='string'||!s.expedition.reports.some(r=>r.id===a.reportId))fail('Choose a saved Trail report.');s.expedition.lastReadId=a.reportId;note(s,'Trail report read. Welcome home.');break;
case'CHALLENGE_TOWN_BOSS':startTownBoss(s,a.townId);break;
case'REBUILD_TOWN':{
  idle(s);const town=TOWN_STORIES[a.townId],saved=s.story.towns[a.townId];
  if(!town||!saved)fail('Choose one of the three town projects.');
  if(s.world.x+','+s.world.y!==town.id||!s.world.towns.includes(town.id))fail('Visit this town to help with its project.');
  if(!saved.light)fail('Relight this town’s Hearth before rebuilding its cooperative craft.');
  if(saved.projectComplete)fail('This town’s project is already restored.');
  spendMaterials(s,town.project.cost);saved.projectComplete=true;saved.level=3;
  if(town.id==='2,7'){s.items.ZoomFeather+=2;s.items.growthTreat+=2;}
  note(s,town.name+' restored its '+town.project.name+'! '+town.project.reward+' '+town.project.lore);break;
}
case'CRAFT_TECH':idle(s);if(a.recipeId!==FEATHER_RECIPE.id)fail('Choose a recovered crafting recipe.');if(!hasTechnology(s.story,'7,4'))fail('Restore Copperbell’s Companion Workbench to learn feather weaving.');spendMaterials(s,FEATHER_RECIPE.cost);s.items.ZoomFeather++;note(s,'Humans and monsters worked together to weave one Zoom Feather.');break;
case'TALK_TO_PET':{
  idle(s);const m=mid(s,a.monsterId);if(!m)fail('Choose one of your companions to talk to.');
  if(typeof a.text!=='string'||a.text.length>120||/[\u0000-\u0008\u000b\u000c\u000e-\u001f\u007f]/.test(a.text))fail('Use a little phrase of up to 120 characters.');
  const text=a.text.trim().replace(/\s+/g,' '),intent=interpretPetText(text),reply=petTalkReply(m,intent.intentId,SPECIES[m.speciesId].family,getMood(m),intent.ambiguous);
  if(intent.intentId&&!s.talk.known.includes(intent.intentId))s.talk.known=PET_PHRASES.filter(phrase=>s.talk.known.includes(phrase.id)||phrase.id===intent.intentId).map(phrase=>phrase.id);
  s.talk.last={monsterId:m.id,intentId:intent.intentId,text,response:reply.response,expression:reply.expression,at:Math.floor(s.now)};
  note(s,m.name+': '+reply.response);break;
}
case'LEARN_PET_PHRASE':{
  idle(s);
  if(typeof a.townId!=='string'||!Object.hasOwn(PET_LESSONS,a.townId)||typeof a.targetId!=='string'||!Object.hasOwn(PET_LESSONS[a.townId],a.targetId))fail('This neighbor has no pet phrase to teach.');
  if(s.world.x+','+s.world.y!==a.townId||!s.world.visited.includes(a.townId)||!s.world.towns.includes(a.townId))fail('Visit this town and speak with its neighbor to learn their phrase.');
  const id=PET_LESSONS[a.townId][a.targetId],phrase=PET_PHRASES.find(phrase=>phrase.id===id),known=s.talk.known.includes(id);
  if(!known)s.talk.known=PET_PHRASES.filter(phrase=>s.talk.known.includes(phrase.id)||phrase.id===id).map(phrase=>phrase.id);
  note(s,known?'You already know this pet phrase: '+phrase.example:'You learned a pet phrase: '+phrase.example);break;
}
case'TAP_MONSTER':{
  idle(s);const m=mid(s,a.monsterId),tileId=s.world.x+','+s.world.y;
  if(!m)fail('Choose one of your companions to say hello.');
  if(a.cell!==undefined&&a.cell!==tileId)fail('Your companion can only investigate the world tile you are visiting.');
  if(!s.world.visited.includes(tileId))fail('Visit this world tile before looking for a hidden find.');
  const cell=s.secrets.tiles[tileId]||(s.secrets.tiles[tileId]={taps:0,found:false});
  if(!cell.found&&cell.taps<8){
    cell.taps++;const plan=secretPlan(s.world.seed,tileId);
    if(plan&&cell.taps===plan.threshold){
      const previous=plan.itemId==='gold'?s.gold:s.items[plan.itemId];if(previous+plan.quantity>1e9)fail('Your bag is full. Make room for this little find.');
      if(plan.itemId==='gold')s.gold+=plan.quantity;else s.items[plan.itemId]+=plan.quantity;
      cell.found=true;s.secrets.lastFind={id:ident(s,'secret'),tileId,itemId:plan.itemId,quantity:plan.quantity,monsterId:m.id};
      const label=plan.itemId==='gold'?'gold':plan.itemId==='dust'?'wild dust':plan.itemId==='wood'?'wood':plan.itemId==='ZoomFeather'?'Zoom Feather':FOODS[plan.itemId].name;
      note(s,m.name+' found a little secret! '+plan.quantity+' '+label+'.');break;
    }
  }
  note(s,m.name+' does a little jiggle.');break;
}
case'ADD_STEPS':{
  const source=a.source==='native'?'native':a.source==='motion'?'motion':'demo';
  let n=Math.floor(Number(a.steps));
  if(source==='native'){
    if(typeof a.installationId!=='string'||!NATIVE_ID.test(a.installationId)||typeof a.receiptId!=='string'||!RECEIPT_ID.test(a.receiptId))fail('That native walking receipt is invalid.');
    if(!Number.isSafeInteger(a.totalSteps)||a.totalSteps<0||a.totalSteps>1e12||!Number.isSafeInteger(a.steps)||a.steps<0||a.steps>a.totalSteps||a.steps>2000000)fail('That native walking total is invalid.');
    if(!Number.isSafeInteger(a.start)||!Number.isSafeInteger(a.end)||a.start<0||a.end<a.start||a.end>s.now+60000)fail('That native walking interval is invalid.');
    if(s.nativeReceipts.includes(a.receiptId)){note(s,'That native walking receipt is already saved.');break;}
    const known=Object.hasOwn(s.nativeTotals,a.installationId),previous=known?s.nativeTotals[a.installationId]:0;
    n=known?Math.max(0,a.totalSteps-previous):a.steps;
    if(n>2000000)fail('Native walking credit exceeds the supported receipt size.');
    s.nativeTotals[a.installationId]=Math.max(previous,a.totalSteps);s.nativeReceipts.push(a.receiptId);s.nativeReceipts=s.nativeReceipts.slice(-256);
    if(n===0){note(s,'Your iPhone walking total is already up to date.');break;}
  }else if(!Number.isFinite(n)||n<=0||n>50000)fail('Step credit must be between 1 and 50,000.');
  const previousSteps=s.totalSteps;s.stepSources[source]+=n;s.totalSteps+=n;const total=s.stepRemainder+n,earned=Math.floor(total/300),credits=Math.min(60-s.tickets,earned);s.stepRemainder=total%300;s.tickets+=credits;
  for(let i=0;i<earned;i++){const roll=rng(s);s.items[roll<.3?'wood':roll<.55?'stone':roll<.85?'meal':'dust']++;}s.items.dust+=earned-credits;
  const feathers=Math.floor(s.totalSteps/1200)-Math.floor(previousSteps/1200);s.items.ZoomFeather=(s.items.ZoomFeather||0)+feathers;
  const travel=advanceWorld(s.world,n,unique(s.party.map(id=>mid(s,id)).filter(Boolean).map(m=>SPECIES[m.speciesId].family)),s.story);
  const label=source==='native'?'iPhone walking':source==='demo'?'demo':'estimated walking';
  const walking=earned?n+' '+label+' steps: '+credits+' encounters and '+earned+' supplies'+(earned>credits?'; '+(earned-credits)+' overflow dust':'')+'.':n+' '+label+' steps added. '+(300-s.stepRemainder)+' to your next encounter.';
  note(s,walking+(feathers?' Found '+feathers+' Zoom Feather'+(feathers===1?'':'s')+'.':'')+(travel.moved?' Traveled '+travel.moved+' world tile'+(travel.moved===1?'':'s')+'.':'')+(travel.discoveries.length?' Discovered '+travel.discoveries.join(', ')+'.':'')+(travel.blocked||travel.boundary?' '+s.world.log[0]:''));break;
}
case'SET_DIRECTION':idle(s);if(!Object.hasOwn(WORLD_DIRECTIONS,a.direction))fail('Choose north, east, south, or west.');s.world.direction=a.direction;note(s,'Your route now points '+a.direction+'.');break;
case'START_JOURNEY':{idle(s);party(s);if(s.world.traveling)fail('Your companions are already following this route.');const route=getWorldView(s).nextRoute;if(route.blocked)fail(route.blockReason);s.world.traveling=true;note(s,'Set off '+s.world.direction+'. Every 300 new walking steps moves your party one world tile.');break;}
case'STOP_JOURNEY':s.world.traveling=false;note(s,'Your party paused the route. Walking still earns encounters and supplies.');break;
case'ZOOM':{idle(s);if(typeof a.tileId!=='string'||!s.world.checkpoints.includes(a.tileId)||!s.world.visited.includes(a.tileId))fail('Visit a town or checkpoint before using Zoom to return.');if(a.tileId===s.world.x+','+s.world.y)fail('Your party is already at that checkpoint.');const[x,y]=a.tileId.split(',').map(Number),target=worldTileAccess(getWorldTile(s.world.seed,x,y),unique(s.party.map(id=>mid(s,id)).filter(Boolean).map(m=>SPECIES[m.speciesId].family)));if(target.blocked)fail(target.blockReason);if(!(s.items.ZoomFeather>0))fail('You need one Zoom Feather to return to a discovered checkpoint.');s.items.ZoomFeather--;zoomWorld(s.world,a.tileId);note(s,'One Zoom Feather brought you to '+target.name+'.');break;}
case'SET_BIOME':if(!BIOMES.includes(a.biome))fail('Choose Greenway or Warmstone.');s.biome=a.biome;note(s,a.biome+' is your next Trail route.');break;
case'EXPLORE':{idle(s);party(s);if(s.tickets<1)fail('Walk or add a demo walk to earn an encounter.');s.tickets--;wear(s);const roll=s.completed===0?0:rng(s);if(roll<.62){s.wildCount++;const pool=HABITAT_POOLS[getWorldTile(s.world.seed,s.world.x,s.world.y).habitat],sp=!s.firstRecruitClaimed&&getJourney(s).canRecruit?(pool.includes('GR02')?'GR02':pool[0]):!getJourney(s).canRecruit?(pool.includes('EM02')?'EM02':pool.includes('OD02')?'OD02':pool[0]):pool[Math.floor(rng(s)*pool.length)];startBattle(s,false,sp);note(s,'A wild '+SPECIES[sp].name+" appeared. Choose your team's actions.");}else if(roll<.82){s.event={id:ident(s,'event'),type:'cache',title:'A tucked-away trail cache',text:'Someone left supplies beneath a stone cairn.',rewards:{gold:15,meal:2,wood:2}};note(s,'You found a cache. Open it to collect the supplies.');}else if(roll<.95){s.event={id:ident(s,'event'),type:'merchant',title:"Mira's wandering stall",text:'A traveling merchant has warm meals and a rare nursery catalyst.'};note(s,'Mira has opened her traveling stall.');}else{s.event={id:ident(s,'event'),type:'clue',title:"An old breeder's note",text:'A bell-shaped flower and a charcoal cub, with Emberseed, can awaken Bramblebuck.'};note(s,'You found a breeding clue.');}break;}
case'START_MAP_ENCOUNTER':{
  const waitSeconds=a.waitSeconds===undefined?15:a.waitSeconds,startedAt=mapEncounterClock(s,a);
  if(!MAP_ENCOUNTER_WAITS.includes(waitSeconds)||startedAt+waitSeconds*1000>1e15)fail('Choose a 15, 30, or 60 second encounter wait.');
  apply(s,{type:'EXPLORE'});
  if(s.battle)s.battle.mapEncounter={version:1,source:'map',mode:'waiting',startedAt,deadline:startedAt+waitSeconds*1000,waitSeconds,resolvedAt:null};
  break;
}
case'CLAIM_MAP_BATTLE':mapEncounterClock(s,a);claimMapBattle(s,a.battleId);break;
case'AUTO_MAP_BATTLE':autoMapBattle(s,a);break;
case'CLAIM_EVENT':if(!s.event||!['cache','clue'].includes(s.event.type))fail('There is no cache or clue to collect.');if(s.event.rewards)for(const[k,n]of Object.entries(s.event.rewards)){if(k==='gold')s.gold+=n;else s.items[k]=(s.items[k]||0)+n;}if(s.event.type==='clue')s.items.dust+=2;complete(s);s.event=null;note(s,'Encounter complete. Supplies and progress are saved.');break;
case'LEAVE_EVENT':if(!s.event)fail('There is no encounter to close.');complete(s);s.event=null;note(s,'You waved goodbye and continued the trail.');break;
case'BUY_ITEM':{if(s.battle)fail('Finish the battle before shopping.');const place=getWorldTile(s.world.seed,s.world.x,s.world.y);if(place.type==='town'&&!s.story.towns[place.id]?.light)fail('Relight this town’s Hearth before its shops can reopen.');const item=a.item;if(!Object.hasOwn(FOODS,item)&&!Object.hasOwn(CARE_ITEMS,item)&&item!=='Emberseed'&&item!=='ZoomFeather')fail('That item is not stocked.');const product=FOODS[item]||CARE_ITEMS[item]||(item==='ZoomFeather'?{name:'Zoom Feather',price:35,quantity:1}:{name:'Emberseed',price:50,quantity:1});if(s.gold<product.price)fail('You need '+product.price+' gold.');s.gold-=product.price;s.items[item]=(s.items[item]||0)+product.quantity;note(s,'Bought '+product.quantity+' '+product.name+(product.quantity>1?'s':'')+' for '+product.price+' gold.');break;}
case'FEED':{if(s.battle)fail('Feed your companion after this battle.');const m=mid(s,a.monsterId);if(!m)fail('Choose a companion.');feed(s,m,a.foodId||'meal');break;}
case'PET':a.kind='pet';
case'CARE':{if(s.battle)fail('Care actions are available after your battle.');const m=mid(s,a.monsterId);if(!m)fail('Choose a companion.');const care=petCare(s,m);if(m.careDay!==Math.floor(s.now/DAY)){m.careDay=Math.floor(s.now/DAY);m.fedToday=false;m.playedToday=false;}if(a.kind==='feed')feed(s,m,'meal');else if(a.kind==='pet'){const reward=care.pets<3;care.pets++;if(reward){grow(m,3);m.bond=clamp(m.bond+1,0,100);}note(s,m.name+' leans into your hand.'+(reward?' Bond +1 • Growth +3.':' Still a very good companion.'));}else if(a.kind==='wash'){if(m.cleanliness>=100)fail(m.name+' is already squeaky clean.');const reward=care.washes<2;care.washes++;m.cleanliness=Math.min(100,m.cleanliness+30);m.energy=Math.min(100,m.energy+2);if(reward){grow(m,5);m.bond=clamp(m.bond+2,0,100);}note(s,m.name+' splashed in the bath. Cleanliness +30'+(reward?' • Growth +5':'')+'.');}else if(a.kind==='play'){if(m.energy<5)fail(m.name+' needs a little rest before playing.');m.energy-=5;m.hunger=Math.min(100,m.hunger+5);const reward=care.plays<3;care.plays++;m.playedToday=true;if(reward){grow(m,8);m.bond=clamp(m.bond+2,0,100);}note(s,m.name+' bounced through playtime.'+(reward?' Growth +8 • Bond +2.':' More fun, with no extra growth reward today.'));}else if(a.kind==='rest'){if(m.energy>=100)fail(m.name+' is already rested.');if(m.restAt!==null&&s.now-m.restAt<60000)fail(m.name+' is settling down. Try rest again in a minute.');const restored=hasTechnology(s.story,'4,1')?50:40;m.energy=Math.min(100,m.energy+restored);m.restAt=s.now;note(s,m.name+' rested by the Hearth. Energy +'+restored+'.');}else fail('Choose feed, pet, wash, play, or rest.');break;}
case'USE_ITEM':{if(s.battle)fail('Use care items after the battle.');const m=mid(s,a.monsterId),item=a.itemId;if(!m)fail('Choose a companion.');if(!Object.hasOwn(CARE_ITEMS,item))fail('Choose a care item from your bag.');if(s.items[item]<1)fail('You need '+CARE_ITEMS[item].name+'.');const care=petCare(s,m);if(care.itemUses[item]>=2)fail(m.name+' has used '+CARE_ITEMS[item].name+' twice today.');if(item==='growthTreat'&&getGrowth(m).canBreed)fail(m.name+' is fully grown. Save this treat for a baby.');s.items[item]--;care.itemUses[item]++;const product=CARE_ITEMS[item];grow(m,product.growth);if(item==='trainingCharm')xp(m,20);if(item==='soap'){m.cleanliness=Math.min(100,m.cleanliness+60);m.energy=Math.min(100,m.energy+8);}note(s,m.name+' enjoyed '+product.name+'. Growth +'+product.growth+(item==='trainingCharm'?' • XP +20':item==='soap'?' • Cleanliness +60 • Energy +8':'')+'.');break;}
case'GAME_RESULT':{idle(s);const m=mid(s,a.monsterId);if(!m)fail('Choose a companion.');if(!GAME_IDS.includes(a.gameId)||!Number.isFinite(a.score)||a.score<0||a.score>100)fail('That game result is invalid.');if(typeof a.roundId!=='string'||!/^[A-Za-z0-9:_-]{6,100}$/.test(a.roundId))fail('That game round is invalid.');if(s.gameReceipts.includes(a.roundId))fail('That game round has already been rewarded.');if(m.energy<6)fail(m.name+' needs a little rest before another game.');const care=petCare(s,m),reward=care.games[a.gameId]<3,growth=3+Math.floor(a.score/20);m.energy-=6;m.hunger=Math.min(100,m.hunger+6);m.cleanliness=Math.max(0,m.cleanliness-2);care.games[a.gameId]++;s.gameReceipts.push(a.roundId);s.gameReceipts=s.gameReceipts.slice(-200);if(reward){grow(m,growth);m.bond=clamp(m.bond+Math.max(1,Math.floor(a.score/35)),0,100);}note(s,m.name+' scored '+Math.round(a.score)+' in '+(a.gameId==='memory'?'Memory Match':'Berry Catch')+'.'+(reward?' Growth +'+growth+'!':' Today’s growth rewards for this game are finished; keep playing for fun.'));break;}
case'SET_PARTY':idle(s);if(!Array.isArray(a.ids)||a.ids.length<1||a.ids.length>3||unique(a.ids).length!==a.ids.length||a.ids.some(i=>!mid(s,i)))fail('Choose one to three different companions.');s.party=[...a.ids];note(s,'Your traveling party is ready.');break;
case'PRACTICE':idle(s);if(a.arena)wear(s);startBattle(s,true,undefined,!!a.arena);note(s,a.arena?'Arena battle started. First three matches per companion can earn growth.':'Practice battle started. No ticket or rewards.');break;
case'BATTLE_ROUND':if(s.battle?.mapEncounter?.mode==='waiting')claimMapBattle(s,s.battle.id);round(s,a.actions||[]);break;
case'FINISH_BATTLE':finish(s,a);break;
case'RETREAT':if(!s.battle||s.battle.status!=='active')fail('There is no battle to retreat from.');s.battle.status='lost';blog(s.battle,'You chose to retreat safely.');finish(s,{recruit:false});break;
case'BREED':{const p=getBreedingPreview(s,a.aId,a.bId,a.actives||[],a.passives||[],a.legacySpeciesId);if(!p.valid)fail(p.error);const[x,y]=p.parents,ids=[x.id,y.id],first=!s.firstEggMade,e={id:ident(s,'egg'),speciesId:p.speciesId,name:p.species.name,grade:p.grade,actives:p.actives,passives:p.passives,bond:clamp(Math.round((x.bond+y.bond)/2),40,80),parentNames:[x.name,y.name],createdAt:s.now,readyAt:s.now+30*60000,createdCompleted:s.completed,requiredEncounters:first?1:5,practiceProgress:0,first,ready:false};s.gold-=p.cost;if(p.catalyst)s.items[p.catalyst]--;s.retired.push(...p.parents.map(m=>({id:m.id,speciesId:m.speciesId,name:m.name,eggId:e.id})));s.monsters=s.monsters.filter(m=>!ids.includes(m.id));s.party=s.party.filter(i=>!ids.includes(i));if(!s.party.length&&s.monsters.length)s.party=[s.monsters[0].id];s.eggs.push(e);s.firstEggMade=true;note(s,x.name+' and '+y.name+' retired to the sanctuary. Your '+e.name+' egg needs '+e.requiredEncounters+' encounter'+(e.requiredEncounters===1?'':'s')+' or 30 minutes.');break;}
case'HATCH':{const e=s.eggs.find(e=>e.id===a.eggId);if(!e)fail('That egg is no longer in the nursery.');if(!getEggProgress(s,e).ready)fail('This egg needs more encounters or incubation time.');const m=makeMonster(s,e.speciesId,1,{grade:e.grade,bond:e.bond,actives:e.actives,passives:e.passives,hunger:0,energy:100,parentNames:e.parentNames});s.monsters.push(m);s.eggs=s.eggs.filter(x=>x.id!==e.id);if(s.party.length<3)s.party.push(m.id);s.journal=unique([...s.journal,m.speciesId]);note(s,m.name+' hatched! Lineage +'+m.grade+'% PvE stats and your chosen inherited abilities.');break;}
case'LEARN':{idle(s);const m=mid(s,a.monsterId),i=a.abilityId;if(!m)fail('Choose a companion.');const isActive=Boolean(ABILITIES[i]);if(!isActive&&!PASSIVES[i])fail('That ability is unknown.');const k=learnable(SPECIES[m.speciesId].role,m.level),natural=[...k.actives,...k.passives].includes(i);if(!m.history.includes(i)&&!natural)fail('This companion has never learned that ability.');const list=isActive?m.actives:m.passives,max=isActive?4:2;if(list.includes(i))fail('That ability is already equipped.');if(list.length>=max&&(!a.forgetId||!list.includes(a.forgetId)))fail('Choose one '+(isActive?'active ability':'passive')+' to forget first.');if(s.gold<50)fail('Reteaching costs 50 gold.');s.gold-=50;if(a.forgetId){const at=list.indexOf(a.forgetId);if(at>=0)list.splice(at,1);}list.push(i);m.history=unique([...m.history,i]);m.pendingSkills=m.pendingSkills.filter(x=>x!==i);note(s,m.name+' learned '+(ABILITIES[i]||PASSIVES[i]).name+'.');break;}
case'SHELTER':idle(s);if(s.monsters.some(m=>!m.loaner))fail('Your own companions are ready. Choose a party instead.');if(s.monsters.some(m=>m.loaner))fail('A shelter companion is already with you.');{const m=makeMonster(s,'EM02',1,{loaner:true,bond:60});s.monsters.push(m);s.party=[m.id];note(s,'The shelter lent you Coalcoat. It can battle and recruit, but cannot breed.');}break;
default:fail('That action is not available.');}return s;}
export function reduceGame(previous,action={}){const s=copy(previous),before=new Map(s.monsters.map(m=>[m.id,getGrowth(m).stage]));try{const result=apply(s,{...action});updateJourney(result);const grew=result.monsters.filter(m=>before.has(m.id)&&getGrowth(m).stage>before.get(m.id));if(grew.length){const message=grew.map(m=>m.name+' grew into '+getGrowth(m).name+'!').join(' ');result.notice=(result.notice+' '+message).trim();result.log.unshift(message);result.log=result.log.slice(0,40);}return result;}catch(error){return {...copy(previous),notice:error.message||'That action is not available.'};}}

function validIdentityGraph(s){
  if(!Number.isSafeInteger(s.seq)||s.seq<0)return false;
  const owned=new Set(),suffixes=new Set();
  const reference=(value,prefix)=>{
    if(typeof value!=='string'||value.length>24||!new RegExp('^'+prefix+'[1-9][0-9]*$').test(value))return false;
    const n=Number(value.slice(prefix.length));
    return Number.isSafeInteger(n)&&n<=s.seq;
  };
  const primary=(value,prefix)=>{
    if(!reference(value,prefix)||owned.has(value))return false;
    const suffix=Number(value.slice(prefix.length));
    if(suffixes.has(suffix))return false;
    owned.add(value);suffixes.add(suffix);return true;
  };
  for(const m of s.monsters)if(!primary(m.id,'m'))return false;
  for(const r of s.retired)if(!r||!primary(r.id,'m')||!Object.hasOwn(SPECIES,r.speciesId)||typeof r.name!=='string'||!reference(r.eggId,'egg'))return false;
  for(const e of s.eggs)if(!primary(e.id,'egg'))return false;
  for(const r of s.expedition?.reports||[])if(!primary(r?.id,'expedition'))return false;
  if(s.secrets?.lastFind&&!primary(s.secrets.lastFind.id,'secret'))return false;
  if(s.event&&!primary(s.event.id,'event'))return false;
  if(s.battle){
    const b=s.battle;
    if(!primary(b.id,'battle'))return false;
    const fighterIds=new Set();
    for(const f of b.allies){
      if(!reference(f.id,'m')||f.monsterId!==f.id||!s.monsters.some(m=>m.id===f.id)||fighterIds.has(f.id))return false;
      fighterIds.add(f.id);
    }
    for(const f of b.enemies){
      if(!/^foe[12]$/.test(f.id)||fighterIds.has(f.id)||!primary(f.monsterId,'m'))return false;
      fighterIds.add(f.id);
    }
  }
  return true;
}
function migrateSave(s){
  if(s&&[1,2,VERSION].includes(s.version)){
    if(!Object.hasOwn(s,'world'))s.world=createWorld(Number(s.createdAt)||Number(s.now)||1);
    if(s.items&&!Object.hasOwn(s.items,'ZoomFeather'))s.items.ZoomFeather=0;
    if(!Object.hasOwn(s,'story'))s.story=createStory(Array.isArray(s.world?.towns)?s.world.towns:[]);
    if(!Object.hasOwn(s,'secrets'))s.secrets=freshSecrets();
    if(!Object.hasOwn(s,'talk'))s.talk=createPetTalk();
  }
  if(s?.version===VERSION&&!Object.hasOwn(s,'expedition'))s.expedition=freshExpedition();
  if(s?.version===VERSION&&s.onboarding?.complete&&s.onboarding.legacy===false){const starter=[...(s.monsters||[]),...(s.retired||[])].find(m=>m?.id===s.onboarding.starterId);if(starter&&starter.speciesId!=='GR05')s.onboarding.legacy=true;}
  if(!s||![1,2].includes(s.version))return s;
  const oldVersion=s.version;
  if(oldVersion===1){
    s.gameReceipts=[];
    if(!s.items||!Array.isArray(s.monsters))return s;
    for(const id of PET_ITEM_IDS)if(!Object.hasOwn(s.items,id))s.items[id]=0;
    for(const m of s.monsters){m.growthXP=0;m.stage=1;m.cleanliness=75;m.petCare=freshPetCare(s.now);}
    if(s.battle){s.battle.arena=false;for(const f of [...(s.battle.allies||[]),...(s.battle.enemies||[])]){const oldMax=f.stats?.hp||1,ratio=(f.hp||0)/oldMax;f.growthXP=0;f.stage=1;f.stats=getStats(f);f.hp=clamp(Math.round(f.stats.hp*ratio),0,f.stats.hp);}}
  }
  if(!Array.isArray(s.monsters)||!Array.isArray(s.retired))return s;
  s.version=VERSION;
  s.stepSources={...s.stepSources,native:0};s.nativeTotals={};s.nativeReceipts=[];
  s.onboarding={step:3,complete:true,starterId:s.monsters.find(m=>!m.loaner)?.id||s.retired[0]?.id||null,legacy:true};
  s.journey={unlocked:true,secondCaught:!!s.firstRecruitClaimed||s.monsters.filter(m=>!m.loaner).length>=2};
  s.expedition=freshExpedition();
  if(s.battle){s.battle.canRecruit=true;s.battle.gentle=false;}
  s.notice=oldVersion===1?'Your companions now grow from Baby to Young to Adult. Their levels, abilities, and discoveries are kept.':'The new opening starts with one baby. Your existing companions, items, and progress are kept.';
  return s;
}
function validJourneyState(s){
  const o=s.onboarding,j=s.journey;
  if(!o||!Number.isInteger(o.step)||o.step<0||o.step>3||typeof o.complete!=='boolean'||typeof o.legacy!=='boolean'||o.complete!==(o.step===3)||!j||typeof j.unlocked!=='boolean'||typeof j.secondCaught!=='boolean')return false;
  if(o.starterId!==null&&(typeof o.starterId!=='string'||!/^m[1-9][0-9]*$/.test(o.starterId)||Number(o.starterId.slice(1))>s.seq))return false;
  if(!o.complete&&(o.starterId!==null||s.monsters.length||s.party.length||s.eggs.length||s.retired.length||s.completed||s.battle||s.event||j.unlocked||j.secondCaught))return false;
  if(o.complete&&o.starterId===null&&!j.unlocked)return false;
  if(o.starterId!==null&&!s.monsters.some(m=>m.id===o.starterId)&&!s.retired.some(m=>m.id===o.starterId))return false;
  if(j.secondCaught&&!j.unlocked)return false;
  if(!s.nativeTotals||typeof s.nativeTotals!=='object'||Array.isArray(s.nativeTotals)||Object.entries(s.nativeTotals).some(([id,n])=>!NATIVE_ID.test(id)||!Number.isSafeInteger(n)||n<0||n>1e12))return false;
  if(!Array.isArray(s.nativeReceipts)||s.nativeReceipts.some(id=>typeof id!=='string'||!RECEIPT_ID.test(id))||unique(s.nativeReceipts).length!==s.nativeReceipts.length)return false;
  if(!Number.isSafeInteger(s.stepSources.native)||s.stepSources.native<0||s.stepSources.native>1e12)return false;
  if(s.battle&&(typeof s.battle.canRecruit!=='boolean'||typeof s.battle.gentle!=='boolean'))return false;
  return true;
}

function validExpeditionState(s){
  const e=s.expedition,integer=(n,min,max)=>Number.isSafeInteger(n)&&n>=min&&n<=max;
  const reportId=id=>typeof id==='string'&&id.length<=24&&/^expedition[1-9][0-9]*$/.test(id)&&integer(Number(id.slice(10)),1,s.seq);
  const pause=value=>value===null||value==='defeat'||value==='draw';
  if(!e||typeof e.enabled!=='boolean'||!pause(e.paused)||!Array.isArray(e.reports)||e.reports.length>5||(e.lastReadId!==null&&!reportId(e.lastReadId)))return false;
  if(unique(e.reports.map(r=>r?.id)).length!==e.reports.length)return false;
  for(const r of e.reports){
    if(!r||!reportId(r.id)||!integer(r.createdAt,0,s.now)||!['native','demo'].includes(r.source)||!integer(r.steps,0,2000000)||!integer(r.encounters,1,60)||!pause(r.pauseReason)||!Array.isArray(r.entries)||r.entries.length!==r.encounters||!r.totals)return false;
    const t=r.totals,counts={wins:0,losses:0,draws:0,recruits:0};
    if(!['wins','losses','draws','recruits'].every(k=>integer(t[k],0,r.encounters))||!integer(t.gold,0,1e9)||!t.items||typeof t.items!=='object'||Array.isArray(t.items)||Object.entries(t.items).some(([id,n])=>![...PET_ITEM_IDS,'wood','stone','dust','Emberseed','ZoomFeather'].includes(id)||!integer(n,1,1e9)))return false;
    for(const entry of r.entries){
      if(!entry||!['battle','items','merchant','clue'].includes(entry.type)||typeof entry.text!=='string'||!entry.text.length||entry.text.length>1000)return false;
      if(entry.type==='battle'){
        if(!['won','lost','draw'].includes(entry.outcome)||!integer(entry.rounds,1,30))return false;
        counts[entry.outcome==='won'?'wins':entry.outcome==='lost'?'losses':'draws']++;
        if(entry.recruit){const m=entry.recruit;if(entry.outcome!=='won'||typeof m.id!=='string'||!/^m[1-9][0-9]*$/.test(m.id)||!integer(Number(m.id.slice(1)),1,s.seq)||![...s.monsters,...s.retired].some(monster=>monster.id===m.id)||!Object.hasOwn(SPECIES,m.speciesId)||typeof m.name!=='string'||!m.name.length||m.name.length>50)return false;counts.recruits++;}
      }else if(entry.outcome!==undefined||entry.rounds!==undefined||entry.recruit!==undefined)return false;
    }
    if(!Object.keys(counts).every(k=>counts[k]===t[k]))return false;
    const last=r.entries.at(-1),expectedPause=last.type==='battle'&&last.outcome!=='won'?(last.outcome==='lost'?'defeat':'draw'):null;
    if(counts.losses+counts.draws>1||r.pauseReason!==expectedPause||((counts.losses||counts.draws)&&expectedPause===null))return false;
  }
  return true;
}

function validSecrets(s){
  const secrets=s.secrets;
  if(!secrets||secrets.version!==1||!secrets.tiles||typeof secrets.tiles!=='object'||Array.isArray(secrets.tiles)||Object.keys(secrets.tiles).length>81)return false;
  let found=0;
  for(const[tileId,cell]of Object.entries(secrets.tiles)){
    if(!/^[0-8],[0-8]$/.test(tileId)||!s.world.visited.includes(tileId)||!cell||!Number.isInteger(cell.taps)||cell.taps<0||cell.taps>8||typeof cell.found!=='boolean')return false;
    const plan=secretPlan(s.world.seed,tileId);
    if(cell.found){if(!plan||cell.taps!==plan.threshold)return false;found++;}
    else if(plan&&cell.taps>=plan.threshold)return false;
  }
  const last=secrets.lastFind;if(last===null)return found===0;
  if(!last||typeof last.id!=='string'||!/^secret[1-9][0-9]*$/.test(last.id)||last.id.length>24||!Number.isSafeInteger(Number(last.id.slice(6)))||Number(last.id.slice(6))>s.seq||!secrets.tiles[last.tileId]?.found)return false;
  const plan=secretPlan(s.world.seed,last.tileId);
  return !!plan&&last.itemId===plan.itemId&&last.quantity===plan.quantity&&typeof last.monsterId==='string'&&[...s.monsters,...s.retired].some(monster=>monster.id===last.monsterId);
}

export function parseGame(serialized){try{if(typeof serialized==='string'&&serialized.length>2000000)return null;const s=migrateSave(typeof serialized==='string'?JSON.parse(serialized):copy(serialized)),finite=(v,min,max)=>Number.isFinite(v)&&v>=min&&v<=max;if(!s||s.version!==VERSION||!Array.isArray(s.monsters)||!Array.isArray(s.party)||!Array.isArray(s.eggs)||!Array.isArray(s.retired)||!Array.isArray(s.journal))return null;if(!finite(s.now,0,1e15)||!finite(s.rng,0,4294967295)||!Number.isInteger(s.seq)||!finite(s.gold,0,1e9)||!finite(s.tickets,0,60)||!finite(s.totalSteps,0,1e12)||!finite(s.stepRemainder,0,299)||!finite(s.completed,0,1e9)||!BIOMES.includes(s.biome))return null;if(!s.stepSources||!finite(s.stepSources.demo,0,1e12)||!finite(s.stepSources.motion,0,1e12)||!s.items||![...PET_ITEM_IDS,'wood','stone','dust','Emberseed','ZoomFeather'].every(k=>finite(s.items[k],0,1e9)))return null;const ids=new Set();for(const m of s.monsters){if(!m||typeof m.id!=='string'||ids.has(m.id)||!Object.hasOwn(SPECIES,m.speciesId)||typeof m.name!=='string'||m.name.length>50)return null;ids.add(m.id);if(!Number.isInteger(m.level)||!finite(m.level,1,50)||!finite(m.grade,0,10)||!finite(m.bond,0,100)||!finite(m.hunger,0,100)||!finite(m.energy,0,100)||!finite(m.xp,0,1e9))return null;if(!Array.isArray(m.actives)||m.actives.length>4||unique(m.actives).length!==m.actives.length||m.actives.some(a=>!Object.hasOwn(ABILITIES,a)))return null;if(!Array.isArray(m.passives)||m.passives.length>2||unique(m.passives).length!==m.passives.length||m.passives.some(a=>!Object.hasOwn(PASSIVES,a)))return null;if(!Array.isArray(m.history)||m.history.some(a=>!Object.hasOwn(ABILITIES,a)&&!Object.hasOwn(PASSIVES,a))||!Array.isArray(m.pendingSkills)||m.pendingSkills.some(i=>!Object.hasOwn(ABILITIES,i)&&!Object.hasOwn(PASSIVES,i))||!Number.isInteger(m.careDay)||typeof m.fedToday!=='boolean'||typeof m.playedToday!=='boolean'||(m.restAt!==null&&!finite(m.restAt,0,1e15)))return null;}if(s.party.length>3||unique(s.party).length!==s.party.length||s.party.some(i=>!ids.has(i))||s.eggs.length>2||s.journal.some(i=>!Object.hasOwn(SPECIES,i)))return null;for(const e of s.eggs)if(!e||!Object.hasOwn(SPECIES,e.speciesId)||!Array.isArray(e.actives)||e.actives.length>4||e.actives.some(i=>!Object.hasOwn(ABILITIES,i))||!Array.isArray(e.passives)||e.passives.length>2||e.passives.some(i=>!Object.hasOwn(PASSIVES,i))||!finite(e.grade,1,10)||!finite(e.readyAt,0,1e15)||!finite(e.createdCompleted,0,s.completed)||!finite(e.requiredEncounters,1,5)||typeof e.id!=='string'||!Array.isArray(e.parentNames)||e.parentNames.length!==2||e.parentNames.some(n=>typeof n!=='string')||!finite(e.createdAt,0,1e15)||!finite(e.bond,0,100)||!finite(e.practiceProgress,0,1))return null;if(s.event&&(!['cache','clue','merchant'].includes(s.event.type)||typeof s.event.id!=='string'||typeof s.event.title!=='string'||typeof s.event.text!=='string'||(s.event.rewards&&Object.entries(s.event.rewards).some(([k,n])=>!['gold',...PET_ITEM_IDS,'wood','stone','dust','Emberseed','ZoomFeather'].includes(k)||!finite(n,0,10000)))))return null;if(s.battle){const b=s.battle;if(!['active','won','lost','draw'].includes(b.status)||!Array.isArray(b.allies)||!Array.isArray(b.enemies)||!b.allies.length||!b.enemies.length||b.allies.length>3||b.enemies.length>2||!Array.isArray(b.log)||!finite(b.round,1,31)||!b.revives||typeof b.revives.allies!=='boolean'||typeof b.revives.enemies!=='boolean'||!Array.isArray(b.partyIds)||b.partyIds.some(i=>!ids.has(i))||b.log.some(m=>typeof m!=='string')||typeof b.practice!=='boolean'||typeof b.ticketBacked!=='boolean'||!Object.hasOwn(SPECIES,b.recruitSpeciesId))return null;for(const f of [...b.allies,...b.enemies])if(!Object.hasOwn(SPECIES,f.speciesId)||!f.stats||!finite(f.hp,0,f.stats.hp)||!finite(f.mp,0,20)||!Array.isArray(f.actives)||!Array.isArray(f.passives)||!f.statuses||typeof f.id!=='string'||typeof f.name!=='string'||!finite(f.level,1,50)||!finite(f.grade,0,10)||!['hp','attack','defense','magic','resistance','speed'].every(k=>finite(f.stats[k],1,10000))||f.actives.length>4||f.actives.some(i=>!Object.hasOwn(ABILITIES,i))||f.passives.length>2||f.passives.some(i=>!Object.hasOwn(PASSIVES,i))||!finite(f.shield,0,10000)||Object.values(f.statuses).some(e=>!e||!finite(e.until,1,35)||(e.from!==undefined&&!finite(e.from,1,35))))return null;}if(!Array.isArray(s.log)||s.log.some(m=>typeof m!=='string')||!s.town||typeof s.town.name!=='string'||!finite(s.town.residents,1,100)||!s.recruitFails||Object.entries(s.recruitFails).some(([k,n])=>!Object.hasOwn(SPECIES,k)||!finite(n,0,6)))return null;if(!validIdentityGraph(s)||!validPetState(s)||!validJourneyState(s)||!validExpeditionState(s)||!validWorld(s.world,s.story)||!validStory(s.story,s.world)||!validTownBattle(s)||!validMapEncounter(s)||!validSecrets(s)||!validPetTalk(s)||!Number.isSafeInteger(s.items.ZoomFeather))return null;s.nativeReceipts=s.nativeReceipts.slice(-256);return s;}catch{return null;}}

function validPetState(s){
  const integer=(v,max=1000000)=>Number.isInteger(v)&&v>=0&&v<=max;
  if(!Array.isArray(s.gameReceipts)||s.gameReceipts.length>200||s.gameReceipts.some(id=>typeof id!=='string'||!/^[A-Za-z0-9:_-]{6,100}$/.test(id))||unique(s.gameReceipts).length!==s.gameReceipts.length)return false;
  for(const m of s.monsters){
    const c=m.petCare;
    if(!Number.isFinite(m.growthXP)||m.growthXP<0||m.growthXP>100||m.stage!==getGrowth(m).stage||!Number.isFinite(m.cleanliness)||m.cleanliness<0||m.cleanliness>100||!c||!integer(c.day,1e9)||!['pets','washes','meals','plays','arena'].every(k=>integer(c[k]))||!c.games||!c.itemUses||!GAME_IDS.every(k=>integer(c.games[k]))||!Object.keys(CARE_ITEMS).every(k=>integer(c.itemUses[k],2)))return false;
  }
  if(s.battle){if(typeof s.battle.arena!=='boolean')return false;for(const f of [...s.battle.allies,...s.battle.enemies])if(!Number.isFinite(f.growthXP)||f.growthXP<0||f.growthXP>100||f.stage!==getGrowth(f).stage)return false;}
  return true;
}
