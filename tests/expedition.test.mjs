import assert from 'node:assert/strict';
import {createGame,reduceGame,parseGame,getJourney,SPECIES,ROLE_KITS} from '../dist/engine.mjs';

let passed=0;
function test(name,fn){fn();passed++;console.log('✓ '+name);}
const clone=value=>JSON.parse(JSON.stringify(value));
const action=(state,type,extra={})=>reduceGame(state,{type,...extra});
function starter(seed=1){
  let state=createGame(seed,1700000000000);
  state=action(action(state,'ONBOARD_NEXT'),'ONBOARD_NEXT');
  return action(state,'CHOOSE_STARTER',{speciesId:'GR05'});
}
// An established party isolates expedition budgets from the opening's recruiting gate.
function established(seed=1){
  const state=starter(seed),base=state.monsters[0];
  state.monsters=['GR05','EM02','OD02'].map((speciesId,i)=>{
    const kit=ROLE_KITS[SPECIES[speciesId].role];
    return {...clone(base),id:'m'+(i+1),speciesId,name:SPECIES[speciesId].name,
      level:50,growthXP:100,stage:3,actives:[...kit.actives],passives:[...kit.passives],
      history:[...kit.actives,...kit.passives]};
  });
  state.seq=3;state.party=state.monsters.map(m=>m.id);state.journal=state.monsters.map(m=>m.speciesId);
  state.journey={unlocked:true,secondCaught:true};state.onboarding.legacy=true;state.tickets=60;
  return state;
}
function gameplay(state){const result=clone(state);delete result.notice;delete result.log;return result;}
function report(state){assert.ok(state.expedition.reports[0]);return state.expedition.reports[0];}
function assertSaved(state){assert.ok(parseGame(JSON.stringify(state)),'The resulting expedition must survive save/load.');}
function eventFixture(seed){const state=starter(seed);state.completed=1;return state;}

test('new and older v3 adventures receive enabled expedition defaults',()=>{
  const state=starter();
  assert.deepEqual(state.expedition,{enabled:true,paused:null,reports:[],lastReadId:null});
  const old=clone(state);delete old.expedition;
  const loaded=parseGame(JSON.stringify(old));assert.ok(loaded);
  assert.deepEqual(loaded.expedition,state.expedition);
  assert.deepEqual(loaded.monsters,state.monsters);
});

test('seeded expeditions spend exactly their existing encounter budget and reproduce their results',()=>{
  for(const seed of [1,17,742801])for(const budget of [1,7,60]){
    const state=established(seed),input=JSON.stringify(state);
    const next=action(state,'RESOLVE_EXPEDITION',{maxEncounters:budget,source:'native',steps:1800});
    assert.equal(JSON.stringify(state),input,'Resolving an expedition must not mutate its input save.');
    assert.deepEqual(next,action(clone(state),'RESOLVE_EXPEDITION',{maxEncounters:budget,source:'native',steps:1800}));
    const result=report(next);
    assert.equal(result.encounters,budget);assert.equal(result.entries.length,budget);
    assert.equal(next.tickets,state.tickets-budget);assert.equal(next.completed,state.completed+budget);
    assert.equal(next.now,state.now);assert.equal(result.createdAt,state.now);
    assert.equal(next.totalSteps,state.totalSteps);assert.deepEqual(next.stepSources,state.stepSources);
    assert.equal(result.source,'native');assert.equal(result.steps,1800);
    assert.equal(result.totals.gold,next.gold-state.gold);
    assert.deepEqual(result.totals.items,Object.fromEntries(Object.entries(next.items)
      .filter(([id,count])=>count>state.items[id]).map(([id,count])=>[id,count-state.items[id]])));
    assert.equal(result.totals.wins+result.totals.losses+result.totals.draws,
      result.entries.filter(entry=>entry.type==='battle').length);
    assert.equal(result.totals.recruits,next.monsters.length-state.monsters.length);
    assert.equal(next.battle,null);assert.equal(next.event,null);assertSaved(next);
  }
});

test('default and oversized requested budgets stop at banked tickets without minting walking steps',()=>{
  const state=established();state.tickets=3;
  const next=action(state,'RESOLVE_EXPEDITION');
  assert.equal(report(next).encounters,3);assert.equal(next.tickets,0);
  assert.equal(report(next).source,'demo');assert.equal(report(next).steps,0);
  assert.equal(next.totalSteps,0);assert.deepEqual(next.stepSources,{demo:0,motion:0,native:0});
  const again=action(next,'RESOLVE_EXPEDITION',{steps:2000000});
  assert.deepEqual(gameplay(again),gameplay(next));
});

test('disabled expeditions preserve banked adventures and explicit resume clears a pause',()=>{
  const state=action(established(),'SET_AUTO_EXPEDITION',{enabled:false});
  assert.equal(state.expedition.enabled,false);
  const next=action(state,'RESOLVE_EXPEDITION');assert.deepEqual(gameplay(next),gameplay(state));
  state.expedition.paused='defeat';
  const resumed=action(state,'SET_AUTO_EXPEDITION',{enabled:true});
  assert.equal(resumed.expedition.enabled,true);assert.equal(resumed.expedition.paused,null);
  assert.equal(report(action(resumed,'RESOLVE_EXPEDITION',{maxEncounters:1})).encounters,1);
});

test('manual battles and events remain intact when automatic adventures are requested',()=>{
  const battle=action(established(),'EXPLORE');assert.ok(battle.battle);
  const event=action(eventFixture(4),'EXPLORE');assert.equal(event.event.type,'merchant');
  for(const state of [battle,event]){
    const next=action(state,'RESOLVE_EXPEDITION');
    assert.deepEqual(gameplay(next),gameplay(state));
    assert.equal(next.expedition.reports.length,0);
  }
});

test('automatic encounters claim caches and clues but only converse with merchants',()=>{
  const cases=[{seed:1,type:'items',gold:15,items:{meal:2,wood:2}},
    {seed:4,type:'merchant',gold:0,items:{}},{seed:36,type:'clue',gold:0,items:{dust:2}}];
  for(const expected of cases){
    const state=eventFixture(expected.seed),next=action(state,'RESOLVE_EXPEDITION',{maxEncounters:1});
    const result=report(next);assert.equal(result.entries[0].type,expected.type);
    assert.equal(next.completed,state.completed+1);assert.equal(next.tickets,0);
    assert.equal(next.gold,state.gold+expected.gold);assert.equal(result.totals.gold,expected.gold);
    assert.deepEqual(result.totals.items,expected.items);
    for(const [id,count]of Object.entries(state.items))assert.equal(next.items[id],count+(expected.items[id]||0));
    if(expected.type==='merchant')assert.match(result.entries[0].text,/Mira.*without buying anything/);
    if(expected.type==='clue')assert.match(result.entries[0].text,/Emberseed|Bramblebuck/);
    assert.equal(next.event,null);assertSaved(next);
  }
});

test('a loss stops the current expedition, preserves its remaining tickets, and requires explicit resume',()=>{
  const state=starter(1),companion=state.monsters[0];
  Object.assign(companion,{speciesId:'GR01',name:SPECIES.GR01.name,actives:[],passives:[],history:[]});
  state.onboarding.legacy=true;state.journal=['GR01'];state.completed=3;
  state.journey.unlocked=true;state.firstRecruitClaimed=true;state.tickets=10;
  const next=action(state,'RESOLVE_EXPEDITION'),result=report(next);
  assert.equal(result.pauseReason,'defeat');assert.equal(next.expedition.paused,'defeat');
  assert.equal(result.entries.at(-1).outcome,'lost');assert.equal(result.totals.losses,1);
  assert.equal(result.encounters,5);assert.equal(next.tickets,5);assert.equal(next.monsters.length,1);
  assert.match(result.entries.at(-1).text,/Retreated safely/);
  assert.deepEqual(gameplay(action(next,'RESOLVE_EXPEDITION')),gameplay(next));
  const resumed=action(next,'SET_AUTO_EXPEDITION',{enabled:true});
  assert.equal(resumed.expedition.paused,null);
  assert.equal(action(resumed,'RESOLVE_EXPEDITION',{maxEncounters:1}).expedition.reports.length,2);
  assertSaved(next);
});

test('a simultaneous counterattack draw also pauses safely instead of spending further encounters',()=>{
  const state=starter(10),companion=state.monsters[0],kit=ROLE_KITS.guardian;
  Object.assign(companion,{speciesId:'EM03',name:SPECIES.EM03.name,level:25,
    actives:[...kit.actives],passives:['P04','P08'],history:[...kit.actives,'P04','P08']});
  state.onboarding.legacy=true;state.journal=['EM03'];state.completed=3;
  state.journey.unlocked=true;state.firstRecruitClaimed=true;state.tickets=5;
  const next=action(state,'RESOLVE_EXPEDITION'),result=report(next);
  assert.equal(result.pauseReason,'draw');assert.equal(next.expedition.paused,'draw');
  assert.equal(result.encounters,1);assert.equal(result.totals.draws,1);assert.equal(next.tickets,4);
  assert.equal(result.entries[0].outcome,'draw');assert.equal(result.entries[0].rounds,8);
  assert.equal(result.totals.gold,0);assert.equal(next.monsters.length,1);
  assert.deepEqual(gameplay(action(next,'RESOLVE_EXPEDITION')),gameplay(next));assertSaved(next);
});

test('a locked baby completes an automatic battle without recruiting early',()=>{
  const state=starter(8),next=action(state,'RESOLVE_EXPEDITION');
  assert.equal(report(next).entries[0].outcome,'won');assert.equal(report(next).totals.recruits,0);
  assert.equal(next.monsters.length,1);assert.equal(next.firstRecruitClaimed,false);
  assert.equal(getJourney(next).canRecruit,false);assert.deepEqual(next.recruitFails,{});assertSaved(next);
});

test('the third encounter retains its locked snapshot and the following battle may recruit a baby',()=>{
  const state=starter(8);state.completed=2;state.tickets=2;
  Object.assign(state.monsters[0],{growthXP:40,stage:2,bond:65});
  assert.equal(getJourney(state).canRecruit,false);
  const third=action(state,'RESOLVE_EXPEDITION',{maxEncounters:1});
  assert.equal(third.completed,3);assert.equal(third.monsters.length,1);
  assert.equal(report(third).totals.recruits,0);assert.equal(report(third).entries[0].recruit,undefined);
  assert.equal(getJourney(third).canRecruit,true);assert.equal(third.firstRecruitClaimed,false);
  const fourth=action(third,'RESOLVE_EXPEDITION',{maxEncounters:1}),joined=fourth.monsters[1];
  assert.equal(fourth.completed,4);assert.equal(fourth.monsters.length,2);
  assert.equal(joined.speciesId,'GR02');assert.equal(joined.stage,1);assert.equal(joined.level,1);
  assert.deepEqual(report(fourth).entries[0].recruit,{id:joined.id,name:joined.name,speciesId:joined.speciesId});
  assert.equal(report(fourth).totals.recruits,1);assert.equal(fourth.journey.secondCaught,true);
  // A single report uses one fewer global ID than two separate reports.
  const withoutIds=monsters=>monsters.map(({id,...monster})=>monster);
  assert.deepEqual(withoutIds(action(state,'RESOLVE_EXPEDITION',{maxEncounters:2}).monsters),withoutIds(fourth.monsters));
  assertSaved(fourth);
});

test('reports remain newest first, retain only five, and persist their read marker',()=>{
  let state=established();
  state=action(state,'RESOLVE_EXPEDITION',{maxEncounters:1});
  const first=report(state).id;
  state=action(state,'MARK_EXPEDITION_READ',{reportId:first});assert.equal(state.expedition.lastReadId,first);
  for(let i=0;i<6;i++)state=action(state,'RESOLVE_EXPEDITION',{maxEncounters:1});
  assert.equal(state.expedition.reports.length,5);assert.ok(!state.expedition.reports.some(r=>r.id===first));
  const ids=state.expedition.reports.map(r=>Number(r.id.slice('expedition'.length)));
  assert.deepEqual(ids,[...ids].sort((a,b)=>b-a));
  state=action(state,'MARK_EXPEDITION_READ',{reportId:report(state).id});
  const loaded=parseGame(JSON.stringify(state));assert.ok(loaded);
  assert.deepEqual(loaded.expedition,state.expedition);
  const invalid=action(state,'MARK_EXPEDITION_READ',{reportId:first});
  assert.equal(invalid.expedition.lastReadId,state.expedition.lastReadId);
});

test('invalid expedition commands leave tickets, rewards, time, and report history unchanged',()=>{
  const state=established();
  const commands=[...[0,-1,61,1.5,'2'].map(maxEncounters=>({maxEncounters})),
    ...[-1,2000001,1.5,'300'].map(steps=>({steps})),{source:'motion'},{source:'unknown'}];
  for(const command of commands)assert.deepEqual(gameplay(action(state,'RESOLVE_EXPEDITION',command)),gameplay(state));
  for(const enabled of [0,1,'true',null])
    assert.deepEqual(gameplay(action(state,'SET_AUTO_EXPEDITION',{enabled})),gameplay(state));
});

test('import rejects malformed expedition reports and strict report limits',()=>{
  const valid=action(established(),'RESOLVE_EXPEDITION',{maxEncounters:1});assertSaved(valid);
  const mutations=[
    s=>{s.expedition=null;},s=>{s.expedition.enabled='true';},s=>{s.expedition.paused='sleepy';},
    s=>{s.expedition.reports={};},s=>{s.expedition.lastReadId='expedition999999';},
    s=>{s.expedition.reports.push(clone(s.expedition.reports[0]));},
    s=>{report(s).id='expedition0';},s=>{report(s).id='expedition999999';},
    s=>{report(s).createdAt=s.now+1;},s=>{report(s).source='motion';},
    s=>{report(s).steps=-1;},s=>{report(s).steps=2000001;},s=>{report(s).steps=1.5;},
    s=>{report(s).encounters=0;},s=>{report(s).encounters=61;},s=>{report(s).entries=[];},
    s=>{report(s).totals.wins=0;},s=>{report(s).totals.losses=-1;},s=>{report(s).totals.recruits=0;},
    s=>{report(s).totals.gold=-1;},s=>{report(s).totals.items={wood:0};},
    s=>{report(s).totals.items={invented:1};},s=>{report(s).entries[0].text='';},
    s=>{report(s).entries[0].text='x'.repeat(1001);},s=>{report(s).entries[0].type='purchase';},
    s=>{report(s).entries[0].outcome='victory';},s=>{report(s).entries[0].rounds=31;},
    s=>{report(s).entries[0].recruit.id='m999999';},s=>{report(s).entries[0].recruit.speciesId='unknown';},
    s=>{report(s).pauseReason='defeat';}
  ];
  mutations.forEach((mutate,index)=>{const invalid=clone(valid);mutate(invalid);
    assert.equal(parseGame(JSON.stringify(invalid)),null,'Malformed report mutation '+index+' must be rejected.');});
  const event=action(eventFixture(1),'RESOLVE_EXPEDITION',{maxEncounters:1});
  for(const property of ['outcome','rounds','recruit']){
    const invalid=clone(event);report(invalid).entries[0][property]=property==='rounds'?1:'won';
    assert.equal(parseGame(JSON.stringify(invalid)),null,'Nonbattle entries must not carry '+property+'.');
  }
  let six=established();const savedReports=[];
  for(let i=0;i<6;i++){
    six=action(six,'RESOLVE_EXPEDITION',{maxEncounters:1});savedReports.unshift(clone(report(six)));
  }
  six.expedition.reports=savedReports;
  assert.equal(parseGame(JSON.stringify(six)),null,'Six otherwise valid, distinct reports exceed the history limit.');
  const sixtyOne=action(established(),'RESOLVE_EXPEDITION');
  report(sixtyOne).encounters=61;
  report(sixtyOne).entries.push({type:'merchant',text:'Chatted with Mira and continued without a purchase.'});
  assert.equal(parseGame(JSON.stringify(sixtyOne)),null,'A consistent 61-entry report exceeds the encounter limit.');
});

console.log('\n'+passed+' automatic expedition checks passed.');
