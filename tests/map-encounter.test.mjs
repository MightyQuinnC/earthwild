import assert from 'node:assert/strict';
import {createGame,reduceGame,parseGame,getMapEncounterView,getJourney,SPECIES,ROLE_KITS} from '../dist/engine.mjs';

let passed=0;
function test(name,fn){fn();passed++;console.log('✓ '+name);}
const clone=value=>JSON.parse(JSON.stringify(value));
const act=(s,type,extra={})=>reduceGame(s,{type,...extra});
const gameplay=s=>{const copy=clone(s);delete copy.notice;return copy;};
const saved=s=>{const result=parseGame(JSON.stringify(s));assert.ok(result,'The map encounter must survive save/load.');return result;};
function starter(seed=8){let s=createGame(seed,1700000000000);s=act(act(s,'ONBOARD_NEXT'),'ONBOARD_NEXT');return act(s,'CHOOSE_STARTER',{speciesId:'GR05'});}
function strong(seed=8){
  const s=starter(seed),base=s.monsters[0];
  s.monsters=['GR05','EM02','OD02'].map((speciesId,index)=>{const kit=ROLE_KITS[SPECIES[speciesId].role];return {...clone(base),id:'m'+(index+1),speciesId,name:SPECIES[speciesId].name,level:50,growthXP:100,stage:3,bond:85,actives:[...kit.actives],passives:[...kit.passives],history:[...kit.actives,...kit.passives]};});
  s.seq=3;s.party=s.monsters.map(m=>m.id);s.journal=s.monsters.map(m=>m.speciesId);s.tickets=5;return s;
}
const waiting=(s=starter(),waitSeconds=15)=>act(s,'START_MAP_ENCOUNTER',{waitSeconds});
const auto=(s,extra={})=>act(s,'AUTO_MAP_BATTLE',{battleId:s.battle?.id,...extra});
function guardian(){let s=strong();s=act(s,'SET_DIRECTION',{direction:'north'});s=act(s,'START_JOURNEY');s=act(s,'ADD_STEPS',{source:'demo',steps:900});s=act(s,'STOP_JOURNEY');return act(s,'CHALLENGE_TOWN_BOSS',{townId:'4,1'});}

test('new map encounters reuse exactly one ordinary earned encounter and validate all wait choices',()=>{
  const s=starter(),input=JSON.stringify(s),ordinary=act(s,'EXPLORE');
  for(const waitSeconds of [undefined,15,30,60]){
    const next=act(s,'START_MAP_ENCOUNTER',waitSeconds===undefined?{}:{waitSeconds}),m=next.battle.mapEncounter;
    assert.deepEqual(m,{version:1,source:'map',mode:'waiting',startedAt:s.now,deadline:s.now+(waitSeconds??15)*1000,waitSeconds:waitSeconds??15,resolvedAt:null});
    const withoutMetadata=clone(next);delete withoutMetadata.battle.mapEncounter;assert.deepEqual(withoutMetadata,ordinary);assert.equal(next.tickets,s.tickets-1);assert.equal(next.totalSteps,s.totalSteps);saved(next);
  }
  for(const waitSeconds of [null,0,-15,14,16,45,61,15.5,'15',NaN,Infinity])assert.deepEqual(gameplay(act(s,'START_MAP_ENCOUNTER',{waitSeconds})),gameplay(s));
  assert.equal(JSON.stringify(s),input);
});

test('the read-only countdown survives reload and elapsed time never resolves combat by itself',()=>{
  const s=waiting(starter(),30),before=JSON.stringify(s),view=getMapEncounterView(s);assert.equal(view.remainingSeconds,30);assert.equal(view.canAuto,false);assert.equal(view.mode,'waiting');assert.equal(view.battleId,s.battle.id);
  view.mode='changed';assert.equal(JSON.stringify(s),before);
  let next=saved(act(s,'TICK',{now:s.now+14501}));assert.equal(getMapEncounterView(next).remainingSeconds,16);assert.equal(next.battle.round,1);assert.equal(next.battle.status,'active');
  next=saved(act(next,'TICK',{now:s.battle.mapEncounter.deadline+60000}));assert.equal(getMapEncounterView(next).remainingSeconds,0);assert.equal(getMapEncounterView(next).canAuto,true);assert.equal(next.battle.status,'active');assert.equal(next.completed,s.completed);assert.deepEqual(next.battle.mapEncounter,s.battle.mapEncounter);
  assert.equal(getMapEncounterView(starter()),null);
});

test('automatic combat rejects an early timer, invalid clock, and malformed immediate requests atomically',()=>{
  const s=waiting();
  for(const extra of [{},{now:s.now+14999},{immediate:'true'},{immediate:1},{now:NaN},{now:Infinity},{now:-1},{now:1e15+1}])assert.deepEqual(gameplay(auto(s,extra)),gameplay(s));
  assert.deepEqual(gameplay(act(s,'CLAIM_MAP_BATTLE',{battleId:s.battle.id,now:Infinity})),gameplay(s));
  assert.deepEqual(gameplay(act(s,'START_MAP_ENCOUNTER',{waitSeconds:15,now:Infinity})),gameplay(s));
  const end=starter();end.now=1e15;assert.deepEqual(gameplay(waiting(end)),gameplay(end));
});

test('the deadline uses existing bounded battle AI and keeps the unsaved rewards and result reviewable',()=>{
  const s=waiting(strong()),deadline=s.battle.mapEncounter.deadline,steps=s.totalSteps,input=JSON.stringify(s),next=auto(s,{now:deadline});
  assert.notEqual(next.battle.status,'active');assert.ok(next.battle.round>=1&&next.battle.round<=30);assert.equal(next.battle.mapEncounter.mode,'auto');assert.equal(next.battle.mapEncounter.resolvedAt,deadline);assert.equal(getMapEncounterView(next).canAuto,false);
  assert.equal(next.completed,s.completed);assert.equal(next.gold,s.gold);assert.deepEqual(next.items,s.items);assert.deepEqual(next.monsters,s.monsters);assert.equal(next.totalSteps,steps);assert.equal(next.tickets,s.tickets);assert.deepEqual(next.expedition,s.expedition);assert.equal(next.battle.resultApplied,false);
  assert.deepEqual(next,auto(clone(s),{now:deadline}));assert.equal(JSON.stringify(s),input);saved(next);
});

test('an explicit automatic choice may resolve immediately before its saved deadline',()=>{
  const s=waiting(),next=auto(s,{immediate:true});assert.notEqual(next.battle.status,'active');assert.equal(next.battle.mapEncounter.resolvedAt,s.now);assert.ok(next.battle.mapEncounter.resolvedAt<next.battle.mapEncounter.deadline);assert.equal(next.completed,s.completed);saved(next);
});

test('taking manual control permanently cancels the timer, including after reload or an expired deadline',()=>{
  let s=waiting(starter(),60);s=act(s,'CLAIM_MAP_BATTLE',{battleId:s.battle.id,now:s.now+1000});assert.equal(s.battle.mapEncounter.mode,'manual');assert.equal(s.battle.round,1);s=saved(s);
  const again=act(s,'CLAIM_MAP_BATTLE',{battleId:s.battle.id});assert.deepEqual(again,s);
  const late=act(s,'TICK',{now:s.battle.mapEncounter.deadline+60000});assert.equal(getMapEncounterView(late).canAuto,false);assert.deepEqual(gameplay(auto(late,{immediate:true})),gameplay(late));
  const round=act(late,'BATTLE_ROUND',{actions:[{actorId:'m1',abilityId:'guard'}]});assert.equal(round.battle.mapEncounter.mode,'manual');assert.ok(round.battle.log.some(line=>line.includes('guards against')));saved(round);
  const expired=act(waiting(),'TICK',{now:1700000030000}),claimed=act(expired,'CLAIM_MAP_BATTLE',{battleId:expired.battle.id});assert.equal(claimed.battle.mapEncounter.mode,'manual');assert.deepEqual(gameplay(auto(claimed)),gameplay(claimed));
});

test('an explicit round claims the battle automatically and invalid command plans leave the countdown intact',()=>{
  const s=waiting(),bad=act(s,'BATTLE_ROUND',{actions:[{actorId:'not-your-monster',abilityId:'attack'}]});assert.deepEqual(gameplay(bad),gameplay(s));
  const next=act(s,'BATTLE_ROUND',{actions:[{actorId:'m1',abilityId:'guard'}]});assert.equal(next.battle.mapEncounter.mode,'manual');assert.ok(next.battle.round>1||next.battle.status!=='active');assert.deepEqual(gameplay(auto(next,{immediate:true,now:s.now+60000})),gameplay(next));saved(next);
});

test('stale callbacks cannot claim or resolve a newer fight and results cannot be resolved twice',()=>{
  const s=waiting(strong()),oldId=s.battle.id,retreated=act(s,'RETREAT');assert.equal(retreated.battle,null);assert.equal(getMapEncounterView(retreated),null);
  const next=waiting(retreated);assert.ok(next.battle);assert.notEqual(next.battle.id,oldId);
  for(const type of ['AUTO_MAP_BATTLE','CLAIM_MAP_BATTLE'])for(const battleId of [oldId,'battle999',undefined,null])assert.deepEqual(gameplay(act(next,type,{battleId,immediate:true,now:next.now+60000})),gameplay(next));
  const result=auto(next,{immediate:true});assert.deepEqual(gameplay(auto(result,{immediate:true})),gameplay(result));assert.deepEqual(gameplay(act(result,'CLAIM_MAP_BATTLE',{battleId:result.battle.id})),gameplay(result));saved(result);
});

test('normal finish applies a reviewed result once and a locked opening never recruits early',()=>{
  const pending=auto(waiting(),{immediate:true});assert.equal(pending.battle.canRecruit,false);const finished=act(saved(pending),'FINISH_BATTLE',{recruit:true});assert.equal(finished.battle,null);assert.equal(getMapEncounterView(finished),null);assert.equal(finished.completed,pending.completed+1);assert.equal(finished.monsters.length,1);
  assert.deepEqual(gameplay(act(finished,'FINISH_BATTLE',{recruit:true})),gameplay(finished));assert.deepEqual(gameplay(act(finished,'AUTO_MAP_BATTLE',{battleId:pending.battle.id,immediate:true})),gameplay(finished));saved(finished);
});

test('a qualified wild victory still requires the player’s explicit normal recruitment choice',()=>{
  const seed=strong();seed.completed=3;seed.rng=8;assert.equal(getJourney(seed).canRecruit,true);const s=waiting(seed);assert.equal(s.battle.canRecruit,true);assert.equal(s.battle.guaranteedRecruit,true);
  const result=auto(s,{immediate:true});assert.equal(result.battle.status,'won');assert.equal(result.monsters.length,seed.monsters.length);const invited=act(saved(result),'FINISH_BATTLE',{recruit:true});assert.equal(invited.monsters.length,seed.monsters.length+1);assert.equal(invited.monsters.at(-1).stage,1);
  const declined=act(result,'FINISH_BATTLE',{recruit:false});assert.equal(declined.monsters.length,seed.monsters.length);assert.equal(declined.completed,seed.completed+1);saved(invited);saved(declined);
});

test('automatic combat stops at thirty rounds and a draw has no automatic reward or forced finish',()=>{
  const s=waiting(strong());for(const fighter of [...s.battle.allies,...s.battle.enemies]){fighter.stats.hp=10000;fighter.hp=10000;}
  saved(s);const next=auto(s,{immediate:true});assert.equal(next.battle.status,'draw');assert.equal(next.battle.round,30);assert.equal(next.battle.mapEncounter.mode,'auto');assert.equal(next.completed,s.completed);assert.equal(next.gold,s.gold);
  const finished=act(next,'FINISH_BATTLE',{recruit:true});assert.equal(finished.battle,null);assert.equal(finished.gold,s.gold);assert.equal(finished.monsters.length,s.monsters.length);assert.equal(finished.completed,s.completed+1);saved(finished);
});

test('map merchants, caches, and clues are ordinary waiting events without a battle timer or purchases',()=>{
  for(const [seed,type]of [[1,'cache'],[4,'merchant'],[36,'clue']]){
    const s=starter(seed);s.completed=1;const ordinary=act(s,'EXPLORE'),next=waiting(s);assert.equal(next.event.type,type);assert.deepEqual(next,ordinary);assert.equal(next.battle,null);assert.equal(getMapEncounterView(next),null);assert.equal(next.gold,s.gold);assert.deepEqual(next.items,s.items);
    assert.deepEqual(gameplay(act(next,'AUTO_MAP_BATTLE',{battleId:'battle999',now:s.now+60000,immediate:true})),gameplay(next));assert.equal(next.tickets,s.tickets-1);saved(next);
  }
});

test('manual legacy encounters, practice, Arena, and story guardians never gain or accept map automation',()=>{
  const legacy=act(starter(),'EXPLORE');for(const s of [legacy,act(starter(),'PRACTICE'),act(starter(),'PRACTICE',{arena:true}),guardian()]){
    assert.ok(s.battle);assert.equal(s.battle.mapEncounter,undefined);assert.equal(getMapEncounterView(s),null);const loaded=saved(s);assert.equal(loaded.battle.mapEncounter,undefined);
    for(const type of ['AUTO_MAP_BATTLE','CLAIM_MAP_BATTLE'])assert.deepEqual(gameplay(act(s,type,{battleId:s.battle.id,now:s.now+60000,immediate:true})),gameplay(s));
    assert.deepEqual(gameplay(waiting(s)),gameplay(s));
  }
  const forged=clone(legacy);forged.battle.mapEncounter=clone(waiting().battle.mapEncounter);assert.ok(parseGame(JSON.stringify(forged)),'A well-formed wild battle may carry a valid map record.');
  for(const state of [act(starter(),'PRACTICE'),act(starter(),'PRACTICE',{arena:true}),guardian()]){state.battle.mapEncounter=clone(waiting().battle.mapEncounter);assert.equal(parseGame(JSON.stringify(state)),null);assert.deepEqual(gameplay(auto(state,{immediate:true})),gameplay(state));}
});

test('imports reject malformed, inconsistent, or forged map battle metadata',()=>{
  const valid=waiting(),mutations=[
    s=>{s.battle.mapEncounter=null;},s=>{s.battle.mapEncounter=[];},s=>{s.battle.mapEncounter={};},
    s=>{s.battle.mapEncounter.version=2;},s=>{s.battle.mapEncounter.source='native';},s=>{s.battle.mapEncounter.mode='resolved';},
    s=>{s.battle.mapEncounter.waitSeconds='15';},s=>{s.battle.mapEncounter.waitSeconds=45;},s=>{s.battle.mapEncounter.deadline++;},
    s=>{s.battle.mapEncounter.startedAt=-1;},s=>{s.battle.mapEncounter.startedAt+=0.5;},s=>{s.battle.mapEncounter.startedAt=s.now+1;s.battle.mapEncounter.deadline=s.now+15001;},
    s=>{s.battle.mapEncounter.deadline=1e15+1;},s=>{s.battle.mapEncounter.resolvedAt=s.now;},s=>{s.battle.mapEncounter.extra=true;},
    s=>{delete s.battle.mapEncounter.source;},s=>{s.battle.mapEncounter.mode='auto';},s=>{s.battle.round=2;},
    s=>{s.battle.resultApplied=true;},s=>{s.battle.ticketBacked=false;},s=>{s.battle.practice=true;},s=>{s.battle.arena=true;}
  ];
  for(const mutation of mutations){const changed=clone(valid);mutation(changed);assert.equal(parseGame(JSON.stringify(changed)),null);}
  const result=auto(valid,{immediate:true});saved(result);
  for(const resolvedAt of [null,-1,result.battle.mapEncounter.startedAt-1,result.now+1,1.5]){const changed=clone(result);changed.battle.mapEncounter.resolvedAt=resolvedAt;assert.equal(parseGame(JSON.stringify(changed)),null);}
  const manual=act(valid,'CLAIM_MAP_BATTLE',{battleId:valid.battle.id});manual.battle.mapEncounter.resolvedAt=manual.now;assert.equal(parseGame(JSON.stringify(manual)),null);
});

test('missing tickets, companions, or an unfinished opening never create a map countdown or spend resources',()=>{
  const empty=starter();empty.tickets=0;const noParty=starter();noParty.party=[];
  for(const s of [empty,noParty,createGame(1,1700000000000)])assert.deepEqual(gameplay(waiting(s)),gameplay(s));
  const busy=act(starter(4),'EXPLORE');assert.deepEqual(gameplay(waiting(busy)),gameplay(busy));assert.equal(getMapEncounterView(createGame(1,1700000000000)),null);
});

console.log('\n'+passed+' timed map encounter checks passed. Engine/save checks only.');
