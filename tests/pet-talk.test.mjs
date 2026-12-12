import assert from 'node:assert/strict';
import {createGame,reduceGame,parseGame,getPetTalkView,SPECIES,ROLE_KITS} from '../dist/engine.mjs';
import {PET_PHRASES,PET_LESSONS,PET_EXPRESSIONS,interpretPetText} from '../dist/pet-talk.mjs';
import {createTownScene} from '../dist/town-view.mjs';

let passed=0;
function test(name,fn){fn();passed++;console.log('✓ '+name);}
const clone=value=>JSON.parse(JSON.stringify(value));
const action=(s,type,extra={})=>reduceGame(s,{type,...extra});
const gameplay=s=>{const copy=clone(s);delete copy.talk;delete copy.notice;delete copy.log;return copy;};
const stateExceptNotice=s=>{const copy=clone(s);delete copy.notice;return copy;};
function starter(seed=12345){let s=createGame(seed,1700000000000);s=action(action(s,'ONBOARD_NEXT'),'ONBOARD_NEXT');return action(s,'CHOOSE_STARTER',{speciesId:'GR05'});}
const say=(s,text,monsterId=s.monsters[0]?.id)=>action(s,'TALK_TO_PET',{monsterId,text});
function walk(s,direction,tiles){s=action(s,'SET_DIRECTION',{direction});if(!s.world.traveling)s=action(s,'START_JOURNEY');s=action(s,'ADD_STEPS',{source:'demo',steps:tiles*300});return action(s,'STOP_JOURNEY');}
function assertSaved(s){assert.ok(parseGame(JSON.stringify(s)),'Pet talk must survive save/load.');}

test('walk and hungry are known initially while the phrasebook view is a read-only snapshot',()=>{
  const s=starter(),before=JSON.stringify(s),view=getPetTalkView(s,'m1');assert.deepEqual(s.talk,{version:1,known:['walk','hungry'],last:null});assert.deepEqual(view.known.map(p=>p.id),['walk','hungry']);assert.equal(view.unknownCount,4);assert.equal(view.last,null);assert.equal(view.canTalk,true);
  for(const p of view.known){assert.equal(typeof p.label,'string');assert.equal(typeof p.keyword,'string');assert.equal(typeof p.example,'string');assert.ok(p.examples.length>0);}
  view.known[0].examples.push('changed');assert.equal(JSON.stringify(s),before);assert.equal(getPetTalkView(s,'m999').canTalk,false);assert.equal(getPetTalkView(createGame(1,s.now),'m1').canTalk,false);assertSaved(s);
});

test('ordinary walk and hungry sentences understand capitalization, punctuation, and aliases of one intent',()=>{
  let s=say(starter(),'Would you like a WALK?!');assert.equal(s.talk.last.intentId,'walk');assert.equal(s.talk.last.expression,'excited');
  s=say(s,'Walk, walking, stroll, explore: adventure!');assert.equal(s.talk.last.intentId,'walk');
  s.monsters[0].hunger=85;s=say(s,'Hungry? Some food, a snack to eat?');assert.equal(s.talk.last.intentId,'hungry');assert.equal(s.talk.last.expression,'grumpy');assert.match(s.talk.last.response,/tummy|growl/);assertSaved(s);
});

test('whole-word matching avoids substring surprises and ambiguous sentences discover no new phrase',()=>{
  const s=starter();for(const text of ['sleepwalking','players in the workshop','a washable bathrobe','I wonder about the sky','']){const next=say(s,text);assert.equal(next.talk.last.intentId,null);assert.equal(next.talk.last.expression,'confused');assert.deepEqual(next.talk.known,s.talk.known);assert.match(next.talk.last.response,/little word|walk|hungry/);assertSaved(next);}
  const ambiguous=say(s,'Let’s walk and play, then rest.');assert.equal(ambiguous.talk.last.intentId,null);assert.equal(ambiguous.talk.last.expression,'confused');assert.deepEqual(ambiguous.talk.known,['walk','hungry']);assert.match(ambiguous.talk.last.response,/One little thought/);
  assert.deepEqual(interpretPetText('play a game'),{intentId:'play',ambiguous:false});assert.deepEqual(interpretPetText('play and bath'),{intentId:null,ambiguous:true});
});

test('typing a recognized new phrase discovers it once without touching game rewards or care',()=>{
  let s=starter();const before=gameplay(s);for(const phrase of PET_PHRASES){s=say(s,phrase.example);assert.equal(s.talk.last.intentId,phrase.id);assert.ok(s.talk.known.includes(phrase.id));assert.ok(PET_EXPRESSIONS.includes(s.talk.last.expression));assert.deepEqual(gameplay(s),before);}
  assert.deepEqual(s.talk.known,PET_PHRASES.map(p=>p.id));assert.equal(getPetTalkView(s,'m1').unknownCount,0);s=say(s,'PLAY a game again');assert.equal(s.talk.known.length,6);assertSaved(s);
});

test('hunger, energy, cleanliness, and Bond produce personal expressions without performing care',()=>{
  const base=starter(),hungry=clone(base),tired=clone(base),loved=clone(base),dirty=clone(base);hungry.monsters[0].hunger=90;tired.monsters[0].energy=10;loved.monsters[0].bond=95;dirty.monsters[0].cleanliness=20;
  assert.equal(say(hungry,'walk').talk.last.expression,'grumpy');assert.equal(say(tired,'walk').talk.last.expression,'sleepy');assert.equal(say(tired,'play').talk.last.expression,'sleepy');assert.equal(say(loved,'play').talk.last.expression,'loved');assert.equal(say(dirty,'wash').talk.last.expression,'grumpy');assert.equal(say(tired,'rest').talk.last.expression,'sleepy');assert.equal(say(loved,'good friend').talk.last.expression,'loved');assert.equal(say(hungry,'praise').talk.last.expression,'grumpy');assert.equal(say(tired,'praise').talk.last.expression,'sleepy');
  const full=clone(base);full.monsters[0].hunger=0;assert.match(say(full,'hungry').talk.last.response,/full/);assert.notEqual(say(full,'hungry').talk.last.response,say(hungry,'hungry').talk.last.response);
  for(const s of [hungry,tired,loved,dirty])assert.deepEqual(gameplay(say(s,'food')),gameplay(s));
});

test('all four families have distinct cosmetic walk and play replies',()=>{
  const walks=new Set(),plays=new Set();for(const speciesId of ['GR05','EM01','GE01','OD01']){const s=starter(),m=s.monsters[0],kit=ROLE_KITS[SPECIES[speciesId].role];Object.assign(m,{speciesId,name:SPECIES[speciesId].name,actives:[kit.actives[0]],passives:[kit.passives[0]],history:[kit.actives[0],kit.passives[0]]});s.journal=[speciesId];const next=say(s,'walk');walks.add(next.talk.last.response);plays.add(say(s,'play').talk.last.response);assertSaved(next);}
  assert.equal(walks.size,4);assert.equal(plays.size,4);
});

test('repeated conversation cannot farm resources, secret finds, growth, walking, or automatic feeding',()=>{
  let s=starter();s.monsters[0].hunger=90;s.monsters[0].energy=10;const before=gameplay(s);for(let i=0;i<1000;i++)s=say(s,PET_PHRASES[i%6].example);
  assert.deepEqual(gameplay(s),before);assert.equal(s.monsters[0].hunger,90);assert.equal(s.monsters[0].energy,10);assert.equal(s.totalSteps,0);assert.equal(s.secrets.lastFind,null);assert.equal(s.seq,1);assertSaved(s);
});

test('text bounds and unknown companions are validated atomically while ordinary whitespace is normalized',()=>{
  const s=starter();for(const text of [null,{},[],42,'x'.repeat(121),'walk\0'])assert.deepEqual(stateExceptNotice(say(s,text)),stateExceptNotice(s));
  for(const monsterId of ['m999','__proto__',null])assert.deepEqual(stateExceptNotice(say(s,'walk',monsterId)),stateExceptNotice(s));
  const max=say(s,'walk '+'x'.repeat(115));assert.equal(max.talk.last.text.length,120);assert.equal(max.talk.last.intentId,'walk');assertSaved(max);
  const spaces=say(s,' \t WALK \n ');assert.equal(spaces.talk.last.text,'WALK');assertSaved(spaces);
});

test('opening-story, battle, and event locks preserve conversation and all encounter state',()=>{
  const unopened=createGame(1,1700000000000);assert.deepEqual(stateExceptNotice(say(unopened,'walk','m1')),stateExceptNotice(unopened));
  const battle=action(starter(),'PRACTICE');assert.equal(getPetTalkView(battle,'m1').canTalk,false);assert.deepEqual(stateExceptNotice(say(battle,'play')),stateExceptNotice(battle));
  let event=starter();event.completed=1;event.rng=4;event=action(event,'EXPLORE');assert.ok(event.event);assert.equal(getPetTalkView(event,'m1').canTalk,false);assert.deepEqual(stateExceptNotice(say(event,'hungry')),stateExceptNotice(event));
});

test('every lesson belongs to an actual canonical town resident and its phrase exists',()=>{
  for(const[townId,lessons]of Object.entries(PET_LESSONS)){const scene=createTownScene(townId,'dark');for(const[targetId,phraseId]of Object.entries(lessons)){const npc=scene.targets.find(t=>t.id===targetId);assert.ok(npc&&npc.type==='npc');assert.ok(PET_PHRASES.some(p=>p.id===phraseId));}}
  assert.equal(PET_LESSONS['4,4'],undefined);
});

test('a real visited dark-town neighbor can teach a phrase once without loot or a guardian victory',()=>{
  let s=walk(starter(),'north',3),before=gameplay(s);assert.equal(s.story.towns['4,1'].light,false);s=action(s,'LEARN_PET_PHRASE',{townId:'4,1',targetId:'resident-0'});assert.deepEqual(s.talk.known,['walk','hungry','wash']);assert.deepEqual(gameplay(s),before);assert.match(s.notice,/Bath time/);
  const taught=clone(s);s=action(s,'LEARN_PET_PHRASE',{townId:'4,1',targetId:'resident-0'});assert.deepEqual(s.talk,taught.talk);assert.deepEqual(gameplay(s),before);assertSaved(s);
});

test('remote, invented, nonresident, home, and busy lesson requests cannot unlock language',()=>{
  const s=walk(starter(),'north',3);for(const[townId,targetId]of [['7,4','resident-0'],['4,1','shop'],['4,1','guardian'],['4,1','exit'],['4,1','resident-2'],['4,4','resident-0'],['__proto__','resident-0'],['4,1','__proto__']])assert.deepEqual(stateExceptNotice(action(s,'LEARN_PET_PHRASE',{townId,targetId})),stateExceptNotice(s));
  const busy=action(s,'PRACTICE');assert.deepEqual(stateExceptNotice(action(busy,'LEARN_PET_PHRASE',{townId:'4,1',targetId:'resident-0'})),stateExceptNotice(busy));
});

test('visiting all three towns can teach all six phrases with no automatic unlock on discovery',()=>{
  let s=starter();for(const[townId,route]of [['4,1',[['north',3]]],['7,4',[['east',3]]],['2,7',[['south',3],['west',2]]]]){
    if(s.world.x!==4||s.world.y!==4)s=action(s,'ZOOM',{tileId:'4,4'});const known=[...s.talk.known];for(const[d,n]of route)s=walk(s,d,n);assert.deepEqual(s.talk.known,known);
    for(const targetId of Object.keys(PET_LESSONS[townId])){const before=gameplay(s);s=action(s,'LEARN_PET_PHRASE',{townId,targetId});assert.deepEqual(gameplay(s),before);}
  }
  assert.deepEqual(s.talk.known,PET_PHRASES.map(p=>p.id));assert.equal(getPetTalkView(s,'m1').unknownCount,0);assertSaved(s);
});

test('known phrases and the selected companion’s last reply persist without leaking a different pet’s reply',()=>{
  let s=say(starter(),'Bath time?');const m=clone(s.monsters[0]);m.id='m'+(++s.seq);m.name='Another little friend';s.monsters.push(m);s= parseGame(JSON.stringify(s));assert.ok(s);assert.equal(getPetTalkView(s,'m1').last.intentId,'wash');assert.equal(getPetTalkView(s,m.id).last,null);assert.equal(getPetTalkView(s,m.id).known.some(p=>p.id==='wash'),true);
  const view=getPetTalkView(s,'m1');view.last.response='Changed';assert.notEqual(s.talk.last.response,'Changed');assertSaved(s);
});

test('old v3 saves gain the basic phrasebook without changing their inventory or existing story',()=>{
  const old=walk(starter(),'north',1),before=gameplay(old);delete old.talk;const s=parseGame(JSON.stringify(old));assert.ok(s);assert.equal(s.version,3);assert.deepEqual(s.talk,{version:1,known:['walk','hungry'],last:null});assert.deepEqual(gameplay(s),before);
});

test('a retired talker remains a valid historical reference after Adult breeding',()=>{
  let s=say(starter(),'good friend'),base=s.monsters[0],kit=ROLE_KITS.healer;s.monsters.push({...clone(base),id:'m'+(++s.seq),speciesId:'GR02',name:SPECIES.GR02.name,actives:[kit.actives[0]],passives:[kit.passives[0]],history:[kit.actives[0],kit.passives[0]]});s.party=s.monsters.map(m=>m.id);s.journal.push('GR02');s.journey={unlocked:true,secondCaught:true};for(const m of s.monsters){m.growthXP=100;m.stage=3;}const last=clone(s.talk.last);s=action(s,'BREED',{aId:s.monsters[0].id,bId:s.monsters[1].id});assert.equal(s.monsters.length,0);assert.ok(s.retired.some(m=>m.id===last.monsterId));assert.deepEqual(s.talk.last,last);assertSaved(s);
});

test('imports reject malformed phrasebooks, fake members, oversized text, and inconsistent reply metadata',()=>{
  const base=say(starter(),'Want to play?');const mutations=[s=>{s.talk=null;},s=>{s.talk.version=2;},s=>{s.talk.extra=1;},s=>{s.talk.known={};},s=>{s.talk.known.push('play');},s=>{s.talk.known.push('__proto__');},s=>{s.talk.known=s.talk.known.filter(id=>id!=='walk');},s=>{s.talk.known=s.talk.known.filter(id=>id!=='hungry');},s=>{s.talk.known=s.talk.known.filter(id=>id!=='play');},s=>{s.talk.last={};},s=>{s.talk.last.extra='x';},s=>{s.talk.last.monsterId='m999';},s=>{s.talk.last.intentId='attack';},s=>{s.talk.last.intentId='walk';},s=>{s.talk.last.intentId=null;},s=>{s.talk.last.text='x'.repeat(121);},s=>{s.talk.last.text=' play ';},s=>{s.talk.last.text='play\0';},s=>{s.talk.last.response='';},s=>{s.talk.last.response='x'.repeat(401);},s=>{s.talk.last.response='hello\0';},s=>{s.talk.last.expression='<img>';},s=>{s.talk.last.at=s.now+1;},s=>{s.talk.last.at=-1;},s=>{s.talk.last.at=1.5;}];
  for(const[index,mutate]of mutations.entries()){const s=clone(base);mutate(s);assert.equal(parseGame(JSON.stringify(s)),null,'Invalid pet-talk mutation '+index+' must fail.');}
  const unknown=say(starter(),'the big sky');unknown.talk.last.expression='happy';assert.equal(parseGame(JSON.stringify(unknown)),null);assertSaved(base);
});

console.log('\n'+passed+' pet phrase checks passed.');
