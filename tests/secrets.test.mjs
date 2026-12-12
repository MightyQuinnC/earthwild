import assert from 'node:assert/strict';
import {createGame,reduceGame,parseGame,getSecretView,SPECIES,ROLE_KITS} from '../dist/engine.mjs';
import {getWorldTile} from '../dist/world.mjs';

let passed=0;
function test(name,fn){fn();passed++;console.log('✓ '+name);}
const clone=value=>JSON.parse(JSON.stringify(value));
const action=(s,type,extra={})=>reduceGame(s,{type,...extra});
const gameplay=s=>{const result=clone(s);delete result.notice;delete result.log;return result;};
function starter(seed=12345,nickname){let s=createGame(seed,1700000000000);s=action(action(s,'ONBOARD_NEXT'),'ONBOARD_NEXT');return action(s,'CHOOSE_STARTER',{speciesId:'GR05',nickname});}
function tap(s,count=1,monsterId=s.monsters[0].id){for(let i=0;i<count;i++)s=action(s,'TAP_MONSTER',{monsterId});return s;}
function walk(s,direction){s=action(s,'SET_DIRECTION',{direction});if(!s.world.traveling)s=action(s,'START_JOURNEY');return action(s,'ADD_STEPS',{steps:300,source:'demo'});}
function assertSaved(s){assert.ok(parseGame(JSON.stringify(s)),'The secret record must survive a save/reload.');}
function familyCollection(){const s=starter(1),base=s.monsters[0];for(const speciesId of ['EM01','OD01','GE01']){const kit=ROLE_KITS[SPECIES[speciesId].role],id='m'+(++s.seq);s.monsters.push({...clone(base),id,speciesId,name:SPECIES[speciesId].name,actives:[kit.actives[0]],passives:[kit.passives[0]],history:[kit.actives[0],kit.passives[0]]});s.journal.push(speciesId);}return s;}
function move(s,direction){const d={north:[0,-1],east:[1,0],south:[0,1],west:[-1,0]}[direction],tile=getWorldTile(s.world.seed,s.world.x+d[0],s.world.y+d[1]),m=tile.requiredFamily?s.monsters.find(monster=>SPECIES[monster.speciesId].family===tile.requiredFamily):s.monsters[0];s=action(s,'SET_PARTY',{ids:[m.id]});return walk(s,direction);}

test('new companions have a bounded empty secret journal and a view with no future-item spoilers',()=>{
  const s=starter(),before=JSON.stringify(s);assert.deepEqual(s.secrets,{version:1,tiles:{},lastFind:null});
  assert.deepEqual(getSecretView(s),{tileId:'4,4',taps:0,found:false,exhausted:false,canTap:true,lastFind:null});assert.equal(JSON.stringify(s),before);assertSaved(s);
});

test('four home jiggles reveal one saved Sunberry without changing care, growth, Bond, steps, or combat randomness',()=>{
  const s=starter(),before=clone(s);let next=tap(s,3);assert.equal(next.items.berry,s.items.berry);assert.equal(next.secrets.lastFind,null);next=parseGame(JSON.stringify(next));assert.ok(next);next=tap(next);
  assert.equal(next.items.berry,s.items.berry+1);assert.deepEqual(next.secrets.tiles['4,4'],{taps:4,found:true});
  assert.deepEqual(next.secrets.lastFind,{id:'secret2',tileId:'4,4',itemId:'berry',quantity:1,monsterId:'m1'});
  for(const key of ['monsters','totalSteps','stepSources','stepRemainder','completed','tickets','gold','rng','world','story','journey'])assert.deepEqual(next[key],before[key],key+' must not change from a jiggle.');
  assert.equal(JSON.stringify(s),JSON.stringify(before));assert.match(next.notice,/Sunberry/);assertSaved(next);
});

test('repeated taps, reloads, and advancing the clock never reroll a found tile or repeat its reward',()=>{
  let s=tap(starter(),4),before=clone(s);s=tap(s,1000);s=parseGame(JSON.stringify(s));s=action(s,'TICK',{now:s.now+86400000*30});s=tap(s,20);
  assert.deepEqual(s.items,before.items);assert.equal(s.gold,before.gold);assert.equal(s.seq,before.seq);assert.equal(s.rng,before.rng);assert.deepEqual(s.secrets,before.secrets);assert.deepEqual(s.monsters,before.monsters);assertSaved(s);
});

test('the tile record is shared by all companions rather than granting one find per monster',()=>{
  let s=familyCollection();s=tap(s,4,'m1');const before=clone(s);for(const m of s.monsters)s=tap(s,12,m.id);
  assert.deepEqual(s.items,before.items);assert.deepEqual(s.secrets,before.secrets);assert.equal(s.seq,before.seq);assertSaved(s);
});

test('jiggles remain separate from the deliberate belly-scratch care action',()=>{
  let s=tap(starter(),8);assert.equal(s.monsters[0].bond,60);assert.equal(s.monsters[0].growthXP,0);assert.equal(s.monsters[0].petCare.pets,0);
  s=action(s,'CARE',{monsterId:'m1',kind:'pet'});assert.equal(s.monsters[0].bond,61);assert.equal(s.monsters[0].growthXP,3);assert.equal(s.monsters[0].petCare.pets,1);assert.equal(s.secrets.tiles['4,4'].taps,4);
});

test('a new visited tile has its own deterministic bounded search, independent of time and combat RNG',()=>{
  let s=walk(tap(starter(),4),'north');const other=clone(s);other.rng=987654321;other.now+=86400000;
  const first=tap(s,8),second=tap(other,8);assert.deepEqual(first.secrets,second.secrets);assert.deepEqual(first.items,second.items);assert.equal(first.gold,second.gold);
  assert.ok(first.secrets.tiles['4,3'].taps<=8);assert.ok(first.secrets.tiles['4,4'].found);assert.equal(first.totalSteps,300);assertSaved(first);
  const returned=action(first,'ZOOM',{tileId:'4,4'}),after=tap(returned,8);assert.deepEqual(after.items,returned.items);assert.deepEqual(after.secrets,returned.secrets);
});

test('unknown monsters, remote cells, unopened stories, and active encounters cannot find secrets',()=>{
  const s=starter();for(const extra of [{monsterId:'__proto__'},{monsterId:'m999'},{monsterId:'m1',cell:'4,3'},{monsterId:'m1',cell:'4,4<script>'},{monsterId:'m1',cell:{x:4,y:4}}])assert.deepEqual(gameplay(action(s,'TAP_MONSTER',extra)),gameplay(s));
  const unopened=createGame(1,s.now);assert.deepEqual(gameplay(action(unopened,'TAP_MONSTER',{monsterId:'m1'})),gameplay(unopened));
  const battle=action(s,'PRACTICE');assert.equal(getSecretView(battle).canTap,false);assert.deepEqual(gameplay(tap(battle)),gameplay(battle));
  const event=clone(s);event.event={id:'event'+(++event.seq),type:'cache',title:'A cache',text:'Supplies wait here.',rewards:{meal:1}};assertSaved(event);assert.equal(getSecretView(event).canTap,false);assert.deepEqual(gameplay(tap(event)),gameplay(event));
});

test('a nickname is only display text and cannot become a secret key or finder identity',()=>{
  const s=tap(starter(1,'<b>__proto__</b>'),4);assert.equal(s.secrets.lastFind.monsterId,'m1');assert.deepEqual(Object.keys(s.secrets.tiles),['4,4']);assert.equal(s.monsters[0].name,'<b>__proto__</b>');assert.equal(Object.prototype.taps,undefined);assertSaved(s);
});

test('all 81 cells can be searched at most once, including empty cells, without expanding the journal',()=>{
  let s=familyCollection();const finds=[],search=()=>{const prior=s.secrets.lastFind?.id;s=tap(s,8);if(s.secrets.lastFind?.id!==prior)finds.push(clone(s.secrets.lastFind));assertSaved(s);};
  search();for(let i=0;i<4;i++)s=move(s,'west');for(let i=0;i<4;i++)s=move(s,'north');
  for(let y=0;y<9;y++){
    search();for(let x=0;x<8;x++){s=move(s,y%2?'west':'east');search();}
    if(y<8)s=move(s,'south');
  }
  assert.equal(Object.keys(s.secrets.tiles).length,81);assert.equal(new Set(finds.map(find=>find.tileId)).size,finds.length);assert.ok(finds.length>0&&finds.length<81);
  const empty=Object.values(s.secrets.tiles).find(cell=>!cell.found);assert.deepEqual(empty,{taps:8,found:false});
  assert.ok(finds.every(find=>['meal','berry','dust','wood','gold','ZoomFeather'].includes(find.itemId)&&find.quantity===(find.itemId==='gold'?5:1)));
  const before=clone(s);s=tap(s,100);assert.deepEqual(s.items,before.items);assert.deepEqual(s.secrets,before.secrets);assert.equal(Object.keys(s.secrets.tiles).length,81);assertSaved(s);
});

test('a full bag leaves the entire find unclaimed until there is room',()=>{
  let s=tap(starter(),3);s.items.berry=1e9;const before=clone(s);s=tap(s);assert.deepEqual(gameplay(s),gameplay(before));
  s.items.berry--;s=tap(s);assert.equal(s.items.berry,1e9);assert.equal(s.secrets.tiles['4,4'].found,true);assertSaved(s);
});

test('older saves receive empty secret records without granting items or changing their progress',()=>{
  const old=walk(starter(),'north'),before=clone(old);delete old.secrets;const s=parseGame(JSON.stringify(old));assert.ok(s);assert.deepEqual(s.secrets,{version:1,tiles:{},lastFind:null});
  for(const key of ['monsters','items','gold','completed','totalSteps','rng','world','story'])assert.deepEqual(s[key],before[key]);assertSaved(s);
});

test('a saved find remains valid after its finder retires through breeding',()=>{
  let s=tap(starter(),4),base=s.monsters[0],kit=ROLE_KITS.healer;
  s.monsters.push({...clone(base),id:'m'+(++s.seq),speciesId:'GR02',name:SPECIES.GR02.name,actives:[kit.actives[0]],passives:[kit.passives[0]],history:[kit.actives[0],kit.passives[0]]});s.party=s.monsters.map(m=>m.id);s.journal.push('GR02');s.journey={unlocked:true,secondCaught:true};
  for(const m of s.monsters){m.growthXP=100;m.stage=3;}
  const receipt=clone(s.secrets.lastFind);s=action(s,'BREED',{aId:s.monsters[0].id,bId:s.monsters[1].id});
  assert.equal(s.monsters.length,0);assert.ok(s.retired.some(m=>m.id===receipt.monsterId));assert.deepEqual(s.secrets.lastFind,receipt);assertSaved(s);
});

test('imports reject impossible searches, forged rewards, unsafe IDs, and receipt collisions',()=>{
  const empty=starter(),found=tap(empty,4);const mutations=[s=>{s.secrets=null;},s=>{s.secrets.version=2;},s=>{s.secrets.tiles=[];},s=>{s.secrets.tiles['9,9']={taps:1,found:false};},s=>{s.secrets.tiles['04,4']={taps:1,found:false};},s=>{s.secrets.tiles['4,3']={taps:1,found:false};},s=>{s.secrets.tiles['4,4'].taps=9;},s=>{s.secrets.tiles['4,4'].taps=-1;},s=>{s.secrets.tiles['4,4'].taps=3.5;},s=>{s.secrets.tiles['4,4'].taps=3;},s=>{s.secrets.tiles['4,4'].found='yes';},s=>{s.secrets.tiles['4,4'].found=false;},s=>{s.secrets.lastFind=null;},s=>{s.secrets.lastFind.itemId='growthTreat';},s=>{s.secrets.lastFind.quantity=2;},s=>{s.secrets.lastFind.monsterId='m999';},s=>{s.secrets.lastFind.tileId='4,3';},s=>{s.secrets.lastFind.id='secret1';},s=>{s.secrets.lastFind.id='secret999';},s=>{s.secrets.lastFind.id='<img>';},s=>{s.secrets.lastFind.quantity=-1;}];
  for(const[at,mutate]of mutations.entries()){const s=clone(found);mutate(s);assert.equal(parseGame(JSON.stringify(s)),null,'Invalid secret mutation '+at+' must be rejected.');}
  const premature=clone(empty);premature.secrets.tiles['4,4']={taps:4,found:false};assert.equal(parseGame(JSON.stringify(premature)),null);assertSaved(found);
});

console.log('\n'+passed+' hidden-find checks passed.');
