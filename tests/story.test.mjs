import assert from 'node:assert/strict';
import {createGame,reduceGame,parseGame,getStoryView,getWorldView,SPECIES,ROLE_KITS,getGrowth} from '../dist/engine.mjs';
import {TOWN_STORIES} from '../dist/story.mjs';

let passed=0;
function test(name,fn){fn();passed++;console.log('✓ '+name);}
const clone=value=>JSON.parse(JSON.stringify(value));
const action=(s,type,extra={})=>reduceGame(s,{type,...extra});
const gameplay=s=>{const result=clone(s);delete result.notice;delete result.log;return result;};
function starter(seed=12345){let s=createGame(seed,1700000000000);s=action(action(s,'ONBOARD_NEXT'),'ONBOARD_NEXT');return action(s,'CHOOSE_STARTER',{speciesId:'GR05'});}
function strong(){const s=starter(),base=s.monsters[0];s.monsters=['GR05','GR02','GE02'].map((speciesId,i)=>{const kit=ROLE_KITS[SPECIES[speciesId].role];return {...clone(base),id:'m'+(i+1),speciesId,name:SPECIES[speciesId].name,level:30,growthXP:100,stage:3,actives:[...kit.actives],passives:[...kit.passives],history:[...kit.actives,...kit.passives]};});s.seq=3;s.party=s.monsters.map(m=>m.id);s.journal=s.monsters.map(m=>m.speciesId);s.journey={unlocked:true,secondCaught:true};s.firstRecruitClaimed=true;s.gold=1000;Object.assign(s.items,{wood:100,stone:100,dust:100,ZoomFeather:20});return s;}
function walk(s,direction,tiles){s=action(s,'SET_DIRECTION',{direction});if(!s.world.traveling)s=action(s,'START_JOURNEY');return action(s,'ADD_STEPS',{source:'demo',steps:tiles*300});}
function arrive(s,id){if(s.world.x!==4||s.world.y!==4)s=action(s,'ZOOM',{tileId:'4,4'});for(const[d,n]of id==='4,1'?[['north',3]]:id==='7,4'?[['east',3]]:[['south',3],['west',2]])s=walk(s,d,n);s=action(s,'STOP_JOURNEY');assert.equal(s.world.x+','+s.world.y,id);return s;}
function fight(s,attackOnly=false){let rounds=0;while(s.battle?.status==='active'&&rounds++<35)s=action(s,'BATTLE_ROUND',{actions:s.battle.allies.filter(f=>f.hp>0).map(f=>({actorId:f.id,abilityId:attackOnly?'attack':f.actives.find(i=>i==='A01'&&f.mp>=3)||f.actives.find(i=>i==='A21'&&f.mp>=5)||'attack'}))});assert.notEqual(s.battle?.status,'active');return s;}
function relight(s,id){s=arrive(s,id);s=fight(action(s,'CHALLENGE_TOWN_BOSS',{townId:id}));assert.equal(s.battle.status,'won');return action(s,'FINISH_BATTLE',{recruit:true});}
function assertSaved(s){assert.ok(parseGame(JSON.stringify(s)),'Story progress must survive save/load.');}

test('three dark Hearths begin a deterministic chapter without consuming combat randomness',()=>{
  const s=starter(),before=JSON.stringify(s),view=getStoryView(s);
  assert.equal(view.regionName,'Bellroot Reach');assert.equal(view.relitCount,0);assert.equal(view.restoredCount,0);assert.equal(view.complete,false);
  assert.deepEqual(view.towns.map(t=>t.id),['4,1','7,4','2,7']);assert.ok(view.towns.every(t=>t.stage==='dark'&&t.level===1&&!t.canChallenge&&!t.guardian.defeated));
  assert.deepEqual(getStoryView(clone(s)),view);assert.equal(JSON.stringify(s),before);assertSaved(s);
});

test('town discovery preserves fog integrity while shops and Zoom wait for a guardian victory',()=>{
  let s=arrive(starter(),'4,1'),view=getWorldView(s);assert.equal(view.current.townStage,'dark');assert.equal(view.current.shopOpen,false);assert.equal(view.current.zoomOpen,false);
  assert.ok(s.world.towns.includes('4,1'));assert.ok(!s.world.checkpoints.includes('4,1'));
  assert.deepEqual(gameplay(action(s,'BUY_ITEM',{item:'meal'})),gameplay(s));
  assert.equal(getStoryView(s).currentTown.canChallenge,true);s=action(s,'ZOOM',{tileId:'4,4'});
  assert.deepEqual(gameplay(action(s,'ZOOM',{tileId:'4,1'})),gameplay(s));assertSaved(s);
});

test('a naturally raised Young slime and earned Baby friend can beat Mallow using default Attack',()=>{
  let s=starter();for(let i=0;i<3;i++)s=action(s,'CARE',{monsterId:'m1',kind:'pet'});s=action(s,'FEED',{monsterId:'m1',foodId:'meal'});for(let i=0;i<3;i++)s=action(s,'CARE',{monsterId:'m1',kind:'play'});
  s=action(s,'ADD_STEPS',{source:'demo',steps:1200});s=action(s,'RESOLVE_EXPEDITION',{source:'demo',maxEncounters:4});
  while(s.monsters.length<2){s=action(s,'ADD_STEPS',{steps:300});s=action(s,'RESOLVE_EXPEDITION',{maxEncounters:1});}
  assert.equal(getGrowth(s.monsters[0]).stage,2);assert.equal(s.monsters[1].level,1);assert.equal(s.monsters[1].stage,1);
  s=arrive(s,'4,1');s=action(s,'CHALLENGE_TOWN_BOSS',{townId:'4,1'});assert.equal(s.battle.enemies[0].stage,3);s=fight(s,true);
  assert.equal(s.battle.status,'won');assert.ok(s.battle.round<15);assertSaved(s);
});

test('every guardian is a single manual Adult encounter with no Trail ticket or capture opportunity',()=>{
  for(const id of Object.keys(TOWN_STORIES)){
    const s=arrive(strong(),id),before={tickets:s.tickets,completed:s.completed,wildCount:s.wildCount,monsters:s.monsters.length};
    const next=action(s,'CHALLENGE_TOWN_BOSS',{townId:id});assert.equal(next.battle.townBossId,id);assert.equal(next.battle.enemies.length,1);assert.equal(next.battle.enemies[0].stage,3);assert.equal(next.battle.canRecruit,false);assert.equal(next.battle.ticketBacked,false);assert.equal(next.world.traveling,false);
    assert.deepEqual({tickets:next.tickets,completed:next.completed,wildCount:next.wildCount,monsters:next.monsters.length},before);assertSaved(next);
  }
});

test('a saved pending victory relights once without Trail progress, wild capture, or reward farming',()=>{
  const s=arrive(strong(),'4,1'),before=clone(s);let won=fight(action(s,'CHALLENGE_TOWN_BOSS',{townId:'4,1'}));won=parseGame(JSON.stringify(won));assert.ok(won);
  const next=action(won,'FINISH_BATTLE',{recruit:true}),saved=next.story.towns['4,1'];
  assert.deepEqual(saved,{bossDefeated:true,light:true,projectComplete:false,level:2});assert.equal(next.gold,before.gold+25);assert.equal(next.monsters.length,before.monsters.length);assert.equal(next.completed,before.completed);assert.equal(next.tickets,before.tickets);assert.equal(next.wildCount,before.wildCount);assert.deepEqual(next.recruitFails,before.recruitFails);
  assert.ok(next.world.checkpoints.includes('4,1'));assert.equal(getWorldView(next).current.shopOpen,true);
  assert.deepEqual(gameplay(action(next,'FINISH_BATTLE',{recruit:true})),gameplay(next));assert.deepEqual(gameplay(action(next,'CHALLENGE_TOWN_BOSS',{townId:'4,1'})),gameplay(next));assertSaved(next);
});

test('retreat and draw end safely with no rewards and permit a free retry',()=>{
  for(const mode of ['retreat','draw']){
    let s=arrive(starter(),'4,1');s=action(s,'CHALLENGE_TOWN_BOSS',{townId:'4,1'});const baseline={gold:s.gold,completed:s.completed,tickets:s.tickets,monsters:clone(s.monsters)};
    if(mode==='retreat')s=action(s,'RETREAT');else{s.battle.round=30;s=action(s,'BATTLE_ROUND',{actions:s.battle.allies.map(f=>({actorId:f.id,abilityId:'guard'}))});assert.equal(s.battle.status,'draw');s=action(s,'FINISH_BATTLE');}
    assert.equal(s.story.towns['4,1'].light,false);assert.deepEqual({gold:s.gold,completed:s.completed,tickets:s.tickets,monsters:s.monsters},baseline);
    const retry=action(s,'CHALLENGE_TOWN_BOSS',{townId:'4,1'});assert.ok(retry.battle);assert.equal(retry.tickets,s.tickets);assertSaved(retry);
  }
});

test('boss challenges reject remote towns, unknown IDs, and encounters already in progress',()=>{
  const s=starter();for(const townId of ['4,1','__proto__','9,9',null])assert.deepEqual(gameplay(action(s,'CHALLENGE_TOWN_BOSS',{townId})),gameplay(s));
  const busy=action(arrive(strong(),'4,1'),'PRACTICE');assert.deepEqual(gameplay(action(busy,'CHALLENGE_TOWN_BOSS',{townId:'4,1'})),gameplay(busy));
});

test('restoration spends all materials atomically once and advances the town to level three',()=>{
  let s=relight(strong(),'4,1'),before=clone(s);const poor=clone(s);poor.items.stone=2;
  assert.deepEqual(gameplay(action(poor,'REBUILD_TOWN',{townId:'4,1'})),gameplay(poor));
  s=action(s,'REBUILD_TOWN',{townId:'4,1'});assert.equal(s.items.wood,before.items.wood-4);assert.equal(s.items.stone,before.items.stone-3);assert.equal(s.gold,before.gold-35);assert.equal(s.story.towns['4,1'].level,3);assert.equal(getStoryView(s).currentTown.stage,'restored');
  assert.deepEqual(gameplay(action(s,'REBUILD_TOWN',{townId:'4,1'})),gameplay(s));assertSaved(s);
});

test('the restored Wayfarer Lantern improves rest while preserving its cooldown and energy cap',()=>{
  let s=action(relight(strong(),'4,1'),'REBUILD_TOWN',{townId:'4,1'});s.monsters[0].energy=10;s.monsters[0].restAt=null;
  s=action(s,'CARE',{monsterId:'m1',kind:'rest'});assert.equal(s.monsters[0].energy,60);
  assert.deepEqual(gameplay(action(s,'CARE',{monsterId:'m1',kind:'rest'})),gameplay(s));
  s=action(s,'CARE',{monsterId:'m1',kind:'rest',now:s.now+60000});assert.equal(s.monsters[0].energy,100);assertSaved(s);
});

test('the Companion Workbench unlocks resource-bound feather crafting without free retries',()=>{
  let s=arrive(strong(),'7,4');assert.deepEqual(gameplay(action(s,'CRAFT_TECH',{recipeId:'zoom-feather'})),gameplay(s));
  s=action(relight(s,'7,4'),'REBUILD_TOWN',{townId:'7,4'});const before=clone(s),next=action(s,'CRAFT_TECH',{recipeId:'zoom-feather'});
  assert.equal(next.items.ZoomFeather,before.items.ZoomFeather+1);assert.equal(next.items.wood,before.items.wood-2);assert.equal(next.items.stone,before.items.stone-2);assert.equal(next.items.dust,before.items.dust-1);assert.equal(next.gold,before.gold-5);
  const poor=clone(next);poor.items.dust=0;assert.deepEqual(gameplay(action(poor,'CRAFT_TECH',{recipeId:'zoom-feather'})),gameplay(poor));assertSaved(next);
});

test('restoring all three projects completes the chapter and grants the skyship keepsakes once',()=>{
  let s=strong();for(const id of Object.keys(TOWN_STORIES)){s=relight(s,id);const before=clone(s);s=action(s,'REBUILD_TOWN',{townId:id});if(id==='2,7'){assert.equal(s.items.ZoomFeather,before.items.ZoomFeather+2);assert.equal(s.items.growthTreat,before.items.growthTreat+2);}}
  const view=getStoryView(s);assert.equal(view.relitCount,3);assert.equal(view.restoredCount,3);assert.equal(view.complete,true);assert.ok(view.technologies.every(t=>t.unlocked));assert.equal(view.technologies.find(t=>t.id==='skyship-blueprint').planned,true);
  assert.deepEqual(gameplay(action(s,'REBUILD_TOWN',{townId:'2,7'})),gameplay(s));assertSaved(s);
});

test('legacy town access migrates lit with projects unfinished and awards no guardian loot',()=>{
  const old=arrive(strong(),'4,1');old.world.checkpoints.push('4,1');delete old.story;const before=clone(old),s=parseGame(JSON.stringify(old));assert.ok(s);
  assert.deepEqual(s.story.towns['4,1'],{bossDefeated:true,light:true,projectComplete:false,level:2});assert.deepEqual(s.monsters,before.monsters);assert.deepEqual(s.items,before.items);assert.equal(s.gold,before.gold);assert.equal(s.completed,before.completed);assert.equal(s.story.towns['7,4'].light,false);assert.equal(getWorldView(s).current.shopOpen,true);assertSaved(s);
});

test('automatic expeditions and walking receipts cannot bypass or resolve a manual guardian',()=>{
  let s=arrive(strong(),'4,1');s=action(s,'RESOLVE_EXPEDITION',{maxEncounters:2});assert.equal(s.story.towns['4,1'].light,false);assert.ok(!s.world.checkpoints.includes('4,1'));
  s=action(s,'CHALLENGE_TOWN_BOSS',{townId:'4,1'});const battle=clone(s.battle),position=[s.world.x,s.world.y];
  s=action(s,'ADD_STEPS',{source:'native',steps:600,totalSteps:600,installationId:'11111111-2222-4333-8444-555555555555',receiptId:'story-receipt-1',start:s.now-60000,end:s.now});s=action(s,'RESOLVE_EXPEDITION',{maxEncounters:2,source:'native'});
  assert.deepEqual(s.battle,battle);assert.deepEqual([s.world.x,s.world.y],position);assert.equal(s.story.towns['4,1'].light,false);assertSaved(s);
});

test('story and guardian imports reject inconsistent lights, levels, discoveries, and battle flags',()=>{
  const base=arrive(strong(),'4,1');const mutations=[s=>{s.story=null;},s=>{s.story.version=2;},s=>{delete s.story.towns['7,4'];},s=>{s.story.towns.extra={};},s=>{s.story.towns['4,1'].light=true;},s=>{s.story.towns['4,1'].level=2;},s=>{s.story.towns['4,1'].projectComplete=true;},s=>{s.story.towns['4,1'].bossDefeated='yes';},s=>{s.world.checkpoints.push('4,1');},s=>{s.world.towns=s.world.towns.filter(id=>id!=='4,1');}];
  for(const mutate of mutations){const s=clone(base);mutate(s);assert.equal(parseGame(JSON.stringify(s)),null);}
  const battle=action(base,'CHALLENGE_TOWN_BOSS',{townId:'4,1'});for(const mutate of [s=>{delete s.battle.townBossId;},s=>{s.battle.townBossId='__proto__';},s=>{s.battle.canRecruit=true;},s=>{s.battle.ticketBacked=true;},s=>{s.battle.practice=true;},s=>{s.battle.enemies[0].stage=1;},s=>{s.battle.enemies[0].speciesId='EM01';},s=>{s.world.traveling=true;}]){const s=clone(battle);mutate(s);assert.equal(parseGame(JSON.stringify(s)),null);}
});

console.log('\n'+passed+' town story checks passed.');
