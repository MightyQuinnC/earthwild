import assert from 'node:assert/strict';
import {createGame,reduceGame,parseGame,getWorldView,SPECIES,ROLE_KITS,HABITAT_POOLS} from '../dist/engine.mjs';
import {createWorld,getWorldTile,validWorld} from '../dist/world.mjs';

let passed=0;
function test(name,fn){fn();passed++;console.log('✓ '+name);}
const clone=value=>JSON.parse(JSON.stringify(value));
const action=(state,type,extra={})=>reduceGame(state,{type,...extra});
function starter(seed=1){
  let state=createGame(seed,1700000000000);
  state=action(action(state,'ONBOARD_NEXT'),'ONBOARD_NEXT');
  return action(state,'CHOOSE_STARTER',{speciesId:'GR05'});
}
function walk(state,direction,tiles){
  state=action(state,'SET_DIRECTION',{direction});
  if(!state.world.traveling)state=action(state,'START_JOURNEY');
  return action(state,'ADD_STEPS',{source:'demo',steps:tiles*300});
}
function pause(state){return action(state,'STOP_JOURNEY');}
function gameplay(state){const result=clone(state);delete result.notice;delete result.log;return result;}
function assertSaved(state){assert.ok(validWorld(state.world,state.story));assert.ok(parseGame(JSON.stringify(state)));}
function familyCollection(){
  const state=starter(),base=state.monsters[0];
  for(const speciesId of ['EM01','OD01','GE01']){
    const kit=ROLE_KITS[SPECIES[speciesId].role],id='m'+(++state.seq);
    state.monsters.push({...clone(base),id,speciesId,name:SPECIES[speciesId].name,
      actives:[kit.actives[0]],passives:[kit.passives[0]],history:[kit.actives[0],kit.passives[0]]});
    state.journal.push(speciesId);
  }
  state.journey={unlocked:true,secondCaught:true};return state;
}

test('world generation is deterministic and inspecting it never consumes combat randomness',()=>{
  const state=starter(12345),before=JSON.stringify(state);
  assert.deepEqual(createWorld(12345),createWorld(12345));
  for(let y=0;y<9;y++)for(let x=0;x<9;x++)assert.deepEqual(getWorldTile(12345,x,y),getWorldTile(12345,x,y));
  const first=getWorldView(state);assert.deepEqual(getWorldView(clone(state)),first);
  assert.equal(JSON.stringify(state),before);
  const later=clone(state);later.rng=987654321;assert.deepEqual(getWorldView(later),first);
  assert.notDeepEqual(Array.from({length:81},(_,i)=>getWorldTile(1,i%9,Math.floor(i/9))),
    Array.from({length:81},(_,i)=>getWorldTile(2,i%9,Math.floor(i/9))));
  for(const [x,y]of [[-1,4],[9,4],[4,9],[1.5,2]])assert.equal(getWorldTile(1,x,y),null);
});

test('a new adoption starts at a safe Hearth with one feather and only nearby terrain revealed',()=>{
  const state=starter(),view=getWorldView(state);
  assert.equal(state.items.ZoomFeather,1);assert.equal(state.world.version,1);
  assert.deepEqual([view.x,view.y,view.direction,view.traveling,view.stepRemainder],[4,4,'north',false,0]);
  assert.equal(view.tiles.length,81);assert.equal(view.stepsPerTile,300);
  assert.deepEqual(new Set(state.world.revealed),new Set(['4,4','4,3','5,4','4,5','3,4']));
  assert.deepEqual(state.world.visited,['4,4']);assert.deepEqual(state.world.checkpoints,['4,4']);
  assert.deepEqual(state.world.towns,['4,4']);assert.equal(view.current.type,'home');
  assert.equal(view.current.blocked,false);assert.equal(view.nextRoute.type,'path');assert.equal(view.canSetOff,true);
  const hidden=view.tiles.find(tile=>tile.id==='7,1');
  assert.equal(hidden.type,'unknown');assert.equal(hidden.habitat,null);assert.equal(hidden.revealed,false);
  assertSaved(state);
});

test('travel uses only new credited steps, preserves partial progress when turning, and handles batches',()=>{
  const state=starter(),started=action(state,'START_JOURNEY');
  let next=action(started,'ADD_STEPS',{source:'motion',steps:299});
  assert.deepEqual([next.world.x,next.world.y,next.world.stepRemainder],[4,4,299]);
  next=action(next,'SET_DIRECTION',{direction:'east'});assert.equal(next.world.stepRemainder,299);
  next=action(next,'ADD_STEPS',{source:'motion',steps:1});
  assert.deepEqual([next.world.x,next.world.y,next.world.stepRemainder],[5,4,0]);
  next=action(next,'ADD_STEPS',{source:'demo',steps:650});
  assert.deepEqual([next.world.x,next.world.y,next.world.stepRemainder],[7,4,50]);
  assert.equal(next.totalSteps,950);assert.equal(next.now,state.now);
  assert.deepEqual(next.stepSources,{demo:650,motion:300,native:0});assertSaved(next);
});

test('stopping pauses movement without losing partial progress or ordinary walking rewards',()=>{
  let state=action(starter(),'START_JOURNEY');state=action(state,'ADD_STEPS',{steps:125});
  state=pause(state);const world=clone(state.world),tickets=state.tickets;
  const stopped=action(state,'ADD_STEPS',{steps:600,source:'motion'});
  assert.deepEqual(stopped.world,world);assert.equal(stopped.tickets,tickets+2);
  const resumed=action(action(stopped,'START_JOURNEY'),'ADD_STEPS',{steps:175});
  assert.deepEqual([resumed.world.x,resumed.world.y,resumed.world.stepRemainder],[4,3,0]);
  assert.equal(resumed.totalSteps,900);assertSaved(resumed);
});

test('every world edge safely stops a large batch while all real steps remain credited',()=>{
  for(const [direction,x,y]of [['north',4,0],['east',8,4],['south',4,8],['west',0,4]]){
    const state=walk(starter(),direction,5);
    assert.deepEqual([state.world.x,state.world.y,state.world.traveling,state.world.stepRemainder],[x,y,false,0]);
    assert.equal(state.totalSteps,1500);assert.equal(state.tickets,6);assert.equal(state.items.ZoomFeather,2);
    const view=getWorldView(state);assert.equal(view.nextRoute.type,'edge');assert.equal(view.canSetOff,false);
    assert.equal(action(state,'START_JOURNEY').world.traveling,false);assertSaved(state);
  }
});

test('towns are discovered on arrival while their dark checkpoints await a guardian victory',()=>{
  let state=walk(starter(),'north',2);
  assert.ok(state.world.revealed.includes('4,1'));assert.ok(!state.world.visited.includes('4,1'));
  assert.ok(!state.world.checkpoints.includes('4,1'));assert.ok(!state.world.towns.includes('4,1'));
  state=walk(state,'north',1);
  assert.ok(!state.world.checkpoints.includes('4,1'));assert.ok(state.world.towns.includes('4,1'));assert.equal(getWorldView(state).current.townStage,'dark');
  assert.equal(getWorldView(state).current.name,'Lanternford');assertSaved(state);
  const copper=walk(starter(),'east',3);assert.equal(getWorldView(copper).current.name,'Copperbell');
  assert.ok(copper.world.towns.includes('7,4'));
  const shrine=walk(starter(),'south',3);assert.equal(getWorldView(shrine).current.name,'Mistwell');
  assert.ok(shrine.world.checkpoints.includes('4,7'));assert.ok(!shrine.world.towns.includes('4,7'));
});

test('Zoom spends exactly one feather and changes only location, travel progress, and its local log',()=>{
  let state=walk(starter(),'north',3);state=action(state,'ADD_STEPS',{steps:125});
  const next=action(state,'ZOOM',{tileId:'4,4'});
  assert.deepEqual([next.world.x,next.world.y,next.world.traveling,next.world.stepRemainder],[4,4,false,0]);
  assert.equal(next.items.ZoomFeather,state.items.ZoomFeather-1);
  assert.deepEqual({...next.items,ZoomFeather:state.items.ZoomFeather},state.items);
  for(const key of ['totalSteps','stepSources','tickets','gold','completed','rng','monsters','battle','event','now'])
    assert.deepEqual(next[key],state[key],key+' must not change during Zoom.');
  for(const key of ['visited','revealed','checkpoints','towns'])assert.deepEqual(next.world[key],state.world[key]);
  assertSaved(next);
});

test('Zoom and route changes reject unsafe requests while Stop remains available during an encounter',()=>{
  const revealed=pause(walk(starter(),'north',2));
  for(const tileId of ['4,1','7,7','9,9','4,4<script>',null]){
    const state=tileId==='4,4<script>'?starter():revealed;
    assert.deepEqual(gameplay(action(state,'ZOOM',{tileId})),gameplay(state));
  }
  const home=starter();assert.deepEqual(gameplay(action(home,'ZOOM',{tileId:'4,4'})),gameplay(home));
  const none=walk(starter(),'north',3);none.items.ZoomFeather=0;
  assert.deepEqual(gameplay(action(none,'ZOOM',{tileId:'4,4'})),gameplay(none));
  const battle=action(walk(starter(),'north',3),'EXPLORE');assert.ok(battle.battle);
  for(const type of ['ZOOM','SET_DIRECTION','START_JOURNEY'])
    assert.deepEqual(gameplay(action(battle,type,{tileId:'4,4',direction:'west'})),gameplay(battle));
  const stopped=action(battle,'STOP_JOURNEY');assert.equal(stopped.world.traveling,false);
  assert.deepEqual(stopped.battle,battle.battle);
  for(const direction of ['up','__proto__',null])
    assert.deepEqual(gameplay(action(home,'SET_DIRECTION',{direction})),gameplay(home));
});

test('feathers arrive at each 1200 newly credited steps and are also sold for 35 gold',()=>{
  let state=starter();state=action(state,'ADD_STEPS',{steps:1199});assert.equal(state.items.ZoomFeather,1);
  state=action(state,'ADD_STEPS',{steps:1});assert.equal(state.items.ZoomFeather,2);
  state=action(state,'ADD_STEPS',{steps:2400});assert.equal(state.items.ZoomFeather,4);
  assert.deepEqual([state.world.x,state.world.y],[4,4]);
  const bought=action(state,'BUY_ITEM',{item:'ZoomFeather'});
  assert.equal(bought.gold,state.gold-35);assert.equal(bought.items.ZoomFeather,state.items.ZoomFeather+1);
  assert.deepEqual(gameplay(action(bought,'BUY_ITEM',{item:'ZoomFeather'})),gameplay(bought));assertSaved(bought);
});

test('all four terrain requirements count only companions in the active traveling party',()=>{
  const cases=[{family:'Ember',id:'m2',route:[['east',2]],direction:'north',target:'6,3'},
    {family:'Gear',id:'m4',route:[['east',2]],direction:'south',target:'6,5'},
    {family:'Odd',id:'m3',route:[['south',2]],direction:'west',target:'3,6'},
    {family:'Grove',id:'m1',route:[['north',1]],direction:'east',target:'5,3'}];
  for(const fixture of cases){
    let state=familyCollection();
    for(const [direction,tiles]of fixture.route)state=walk(state,direction,tiles);
    state=pause(state);state=action(state,'SET_PARTY',{ids:[fixture.family==='Grove'?'m4':'m1']});
    state=action(state,'SET_DIRECTION',{direction:fixture.direction});
    const view=getWorldView(state);assert.equal(view.nextRoute.id,fixture.target);
    assert.equal(view.nextRoute.requiredFamily,fixture.family);assert.equal(view.nextRoute.blocked,true);
    assert.equal(view.canSetOff,false);assert.match(view.nextRoute.blockReason,new RegExp(fixture.family));
    assert.deepEqual(gameplay(action(state,'START_JOURNEY')),gameplay(state));
    state=action(state,'SET_PARTY',{ids:[fixture.id]});assert.equal(getWorldView(state).nextRoute.blocked,false);
    state=walk(state,fixture.direction,1);assert.equal(state.world.x+','+state.world.y,fixture.target);
    assertSaved(state);
  }
});

test('a route batch stops before blocked terrain while keeping all credited steps and supplies',()=>{
  let state=walk(starter(),'north',1);state=action(state,'SET_DIRECTION',{direction:'east'});
  assert.equal(getWorldView(state).nextRoute.blocked,false);
  const next=action(state,'ADD_STEPS',{steps:2400});
  assert.deepEqual([next.world.x,next.world.y,next.world.traveling,next.world.stepRemainder],[5,3,false,0]);
  assert.equal(next.totalSteps,state.totalSteps+2400);assert.equal(next.tickets,state.tickets+8);
  assert.equal(next.items.ZoomFeather,state.items.ZoomFeather+2);assert.equal(next.battle,null);assert.equal(next.event,null);
  assert.ok(!next.world.visited.includes('6,3'));assert.match(next.world.log[0],/Ember.*still earns encounters/);
  assertSaved(next);
});

test('safe roads reach every habitat and encounters use the current region instead of the old biome toggle',()=>{
  const destinations=[['Greenway',[]],['Warmstone',[['north',3],['east',3]]],
    ['Oddfen',[['south',3]]],['Clockwork',[['east',3]]]];
  for(const [habitat,route]of destinations){
    let state=starter();for(const [direction,tiles]of route)state=walk(state,direction,tiles);
    assert.equal(getWorldView(state).current.habitat,habitat);assertSaved(state);
    state=pause(state);state.journey.unlocked=true;state.firstRecruitClaimed=true;
    state=action(state,'SET_BIOME',{biome:habitat==='Warmstone'?'Greenway':'Warmstone'});
    const seen=new Set();
    for(let seed=1;seed<=100;seed++){
      const sample=clone(state);sample.rng=seed;
      const battle=action(sample,'EXPLORE').battle;assert.ok(battle);
      assert.ok(HABITAT_POOLS[habitat].includes(battle.recruitSpeciesId));seen.add(battle.recruitSpeciesId);
    }
    assert.deepEqual(seen,new Set(HABITAT_POOLS[habitat]));
    if(habitat==='Greenway')assert.deepEqual(new Set([...seen].map(id=>SPECIES[id].family)),new Set(['Grove','Ember','Odd','Gear']));
  }
});

test('native receipt retries and old high water marks cannot move the party or award feathers twice',()=>{
  let state=action(starter(),'START_JOURNEY');
  const installationId='11111111-2222-4333-8444-555555555555';
  const credit=(s,extra={})=>action(s,'ADD_STEPS',{source:'native',installationId,receiptId:'world-receipt-1',
    steps:600,totalSteps:600,start:s.now-60000,end:s.now,...extra});
  state=credit(state);assert.deepEqual([state.world.x,state.world.y],[4,2]);
  const snapshot=s=>({world:s.world,items:s.items,tickets:s.tickets,totalSteps:s.totalSteps,rng:s.rng,stepSources:s.stepSources});
  assert.deepEqual(snapshot(credit(state)),snapshot(state));
  assert.deepEqual(snapshot(credit(state,{receiptId:'world-receipt-2'})),snapshot(state));
  const next=credit(state,{receiptId:'world-receipt-3',steps:600,totalSteps:1200});
  assert.deepEqual([next.world.x,next.world.y],[4,0]);assert.equal(next.items.ZoomFeather,2);
  assert.equal(next.totalSteps,1200);assert.deepEqual(snapshot(credit(next,{receiptId:'world-receipt-old',steps:100,totalSteps:900})),snapshot(next));
  assertSaved(next);
});

test('older v3 saves migrate to a valid local world without gifting feathers or changing existing progress',()=>{
  const old=action(starter(),'ADD_STEPS',{steps:1500}),before=clone(old);
  delete old.world;delete old.items.ZoomFeather;
  const next=parseGame(JSON.stringify(old));assert.ok(next);assert.equal(next.items.ZoomFeather,0);
  assert.deepEqual(next.world.visited,['4,4']);assert.deepEqual(next.monsters,before.monsters);
  assert.equal(next.totalSteps,before.totalSteps);assert.equal(next.tickets,before.tickets);
  assert.equal(next.rng,before.rng);assertSaved(next);
});

test('imports reject unsafe coordinates, forged discoveries, disconnected visits, and invalid world counters',()=>{
  const valid=starter();
  const mutations=[s=>{s.world=null;},s=>{s.world.version=2;},s=>{s.world.seed=0;},
    s=>{s.world.seed=4294967296;},s=>{s.world.seed=1.5;},s=>{s.world.x=-1;},s=>{s.world.y=9;},
    s=>{s.world.x=4.5;},s=>{s.world.direction='__proto__';},s=>{s.world.direction='up';},
    s=>{s.world.traveling=1;},s=>{s.world.stepRemainder=-1;},s=>{s.world.stepRemainder=300;},
    s=>{s.world.stepRemainder=0.5;},s=>{s.world.visited.push('4,4');},s=>{s.world.revealed.push('9,4');},
    s=>{s.world.revealed.push('04,4');},s=>{s.world.revealed.push('0,0');},
    s=>{s.world.revealed=s.world.revealed.filter(id=>id!=='4,3');},s=>{s.world.visited=[];},
    s=>{s.world.checkpoints=[];},s=>{s.world.towns=[];},s=>{s.world.checkpoints.push('4,1');},
    s=>{s.world.visited.push('4,3');s.world.checkpoints.push('4,3');},
    s=>{s.world.x=4;s.world.y=3;},s=>{s.world.log=[''];},s=>{s.world.log=[3];},
    s=>{s.world.log=['x'.repeat(301)];},s=>{s.world.log=Array(13).fill('Still walking.');},
    s=>{s.items.ZoomFeather=-1;},s=>{s.items.ZoomFeather=1.5;}];
  mutations.forEach((mutate,index)=>{const next=clone(valid);mutate(next);
    assert.equal(parseGame(JSON.stringify(next)),null,'Invalid world mutation '+index+' must be rejected.');});
  const town=walk(starter(),'north',3);town.world.checkpoints=town.world.checkpoints.filter(id=>id!=='4,1');
  town.world.towns=town.world.towns.filter(id=>id!=='4,1');assert.equal(parseGame(JSON.stringify(town)),null);
  const checkpoint=walk(starter(),'south',3);checkpoint.world.towns.push('4,7');
  assert.equal(parseGame(JSON.stringify(checkpoint)),null);
  const disconnected=starter();disconnected.world.visited.push('8,8');
  disconnected.world.revealed.push('8,8','7,8','8,7');
  assert.equal(parseGame(JSON.stringify(disconnected)),null,'A remote tile cannot be visited without a connected trail.');
});

console.log('\n'+passed+' world travel checks passed.');
