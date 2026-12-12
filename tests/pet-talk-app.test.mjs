/** Pet conversation application checks. This harness does not emulate speech services or layout. */
import assert from 'node:assert/strict';
import {PET_PHRASES,getPetTalkView,parseGame,reduceGame} from '../dist/engine.mjs';
import {SAVE_KEY,DEVICE_SAVE_KEY,boot,starterFixture,richFixture,townFixture,openCare,openMore,openOverlay,originalDateNow,restoreGlobals} from './ui-harness.mjs';

let checks=0;
async function check(name,fn){try{await fn();checks++;console.log('✓ '+name);}finally{Date.now=originalDateNow;}}
const phrase=id=>PET_PHRASES.find(item=>item.id===id).phrase;
const escape=text=>String(text).replace(/[&<>"']/g,character=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[character]));
const mechanics=state=>{const {talk,log,notice,...rest}=state;return rest;};
const known=h=>h.state().talk.known;
async function talk(h){await openCare(h);await h.click('menu-talk');assert.equal(h.modal.open,true);}
async function say(h,id){await h.click('say-pet-phrase',{phrase:phrase(id)});}
async function move(h,directions){for(const direction of directions)await h.click('town-move',{direction});}
async function enterTown(h){await h.nav('trail');await h.click('world-enter-town');}
async function enterPhrase(h,text,extra={}){
  await h.input('pet-phrase',text);const target=h.doc.getElementById('pet-phrase');let prevented=false;
  for(const fn of h.doc.listeners.get('keydown')||[])fn({target,key:'Enter',repeat:false,isComposing:false,preventDefault(){prevented=true;},...extra});
  await h.drain();return prevented;
}
function assertReply(h,intentId,monsterId='m1'){
  const last=h.state().talk.last;assert.equal(last.monsterId,monsterId);assert.equal(last.intentId,intentId);assert.ok(last.response.length>0);assert.ok(h.modal.innerHTML.includes(escape(last.response)));assert.match(h.modal.innerHTML,/pet-talk-reply/);assert.ok(parseGame(h.storage.getItem(h.saveKey)));return last;
}

try{
  await check('Care opens a real phrasebook and quick chat changes no care, rewards, or walking progress',async()=>{
    const seed=starterFixture(),h=await boot(seed,{now:seed.now}),before=mechanics(h.state());
    await talk(h);assert.deepEqual(known(h),['walk','hungry']);assert.equal(h.doc.getElementById('pet-phrase').attributes.maxlength,'120');assert.equal(h.find('listen-pet'),undefined,'Unsupported browser speech must remain text-only');
    assert.ok(h.find('say-pet-phrase',{phrase:phrase('walk'),id:'m1'}));assert.ok(h.find('say-pet-phrase',{phrase:phrase('hungry'),id:'m1'}));assert.equal(h.find('say-pet-phrase',{phrase:phrase('wash')}),undefined);
    for(const id of ['walk','hungry','walk','hungry','walk']){await say(h,id);assertReply(h,id);}
    assert.deepEqual(mechanics(h.state()),before);assert.equal(h.state().world.traveling,false);assert.equal(h.state().talk.last.text,phrase('walk'));assert.equal(h.doc.getElementById('pet-phrase').value,'');assert.equal(h.modal.open,true);
  });

  await check('typed phrases produce escaped replies, discover one intent, and respect Enter composition guards',async()=>{
    const seed=starterFixture(),h=await boot(seed,{now:seed.now}),before=mechanics(h.state());await talk(h);
    await h.input('pet-phrase','Hello <b>friend</b>');await h.click('talk-pet',{id:'m1'});assertReply(h,null);assert.equal(h.state().talk.last.expression,'confused');assert.match(h.modal.innerHTML,/Hello &lt;b&gt;friend&lt;\/b&gt;/);assert.doesNotMatch(h.modal.innerHTML,/<b>friend<\/b>/);assert.deepEqual(known(h),['walk','hungry']);
    const prior=h.state().talk.last;assert.equal(await enterPhrase(h,phrase('wash'),{isComposing:true}),false);assert.deepEqual(h.state().talk.last,prior);assert.equal(await enterPhrase(h,phrase('wash'),{repeat:true}),false);assert.deepEqual(h.state().talk.last,prior);
    assert.equal(await enterPhrase(h,phrase('wash')),true);assertReply(h,'wash');assert.deepEqual(known(h),['walk','hungry','wash']);assert.ok(h.find('say-pet-phrase',{phrase:phrase('wash')}));
    await h.input('pet-phrase','Bath time and play a game?');await h.click('talk-pet',{id:'m1'});assertReply(h,null);assert.equal(h.state().talk.last.expression,'confused');assert.deepEqual(known(h),['walk','hungry','wash'],'An ambiguous phrase must not teach another intent');assert.deepEqual(mechanics(h.state()),before);
  });

  await check('talking follows the selected companion and never shows a different pet’s saved reply',async()=>{
    const seed=richFixture(),h=await boot(seed,{now:seed.now}),before=mechanics(h.state());await talk(h);await say(h,'walk');const first=h.state().talk.last;
    await openMore(h,'team');await h.click('choose-pet',{id:'m2'});await talk(h);assert.equal(getPetTalkView(h.state(),'m2').last,null);assert.doesNotMatch(h.modal.innerHTML,/pet-talk-you/);assert.ok(h.find('talk-pet',{id:'m2'}));
    await say(h,'hungry');const second=assertReply(h,'hungry','m2');assert.notEqual(second.monsterId,first.monsterId);
    await openMore(h,'team');await h.click('choose-pet',{id:'m1'});await talk(h);assert.equal(getPetTalkView(h.state(),'m1').last,null);assert.doesNotMatch(h.modal.innerHTML,/pet-talk-you/);assert.ok(h.find('talk-pet',{id:'m1'}));assert.deepEqual(mechanics(h.state()),before);
  });

  await check('a town lesson requires interacting with the adjacent resident and Try only fills the phrase',async()=>{
    const seed=townFixture();let h=await boot(seed,{now:seed.now});await enterTown(h);const before=mechanics(h.state());assert.deepEqual(known(h),['walk','hungry']);
    await h.click('town-interact');assert.ok(h.find('town-exit'));assert.equal(h.find('try-pet-phrase'),undefined);assert.deepEqual(known(h),['walk','hungry']);await h.click('close-modal');
    await openOverlay(h,'story-journal');assert.deepEqual(known(h),['walk','hungry']);await h.click('close-modal');
    await move(h,['north','west','west']);assert.deepEqual(known(h),['walk','hungry'],'Walking next to a resident must not teach automatically');await h.click('town-interact');assert.deepEqual(known(h),['walk','hungry','wash']);assert.equal(h.state().talk.last,null);
    assert.ok(h.find('try-pet-phrase',{phrase:phrase('wash')}));await h.click('try-pet-phrase');assert.equal(h.doc.getElementById('pet-phrase').value,phrase('wash'));assert.equal(h.state().talk.last,null,'Try is a draft, not an automatic conversation');await h.click('talk-pet',{id:'m1'});assertReply(h,'wash');
    const said=h.state().talk.last;await h.click('close-modal');await h.click('town-interact');assert.deepEqual(known(h),['walk','hungry','wash']);assert.deepEqual(h.state().talk.last,said);assert.deepEqual(mechanics(h.state()),before,'NPC lessons and chat must not spend or create resources');
    h=await boot(h.storage.getItem(SAVE_KEY),{now:seed.now});assert.deepEqual(known(h),['walk','hungry','wash']);await talk(h);assertReply(h,'wash');assert.ok(h.find('say-pet-phrase',{phrase:phrase('wash')}));
  });

  await check('different town neighbors teach their own phrases while shops and guardians teach none',async()=>{
    const seed=townFixture('east'),h=await boot(seed,{now:seed.now});await enterTown(h);const before=mechanics(h.state());
    await move(h,['north','east']);assert.deepEqual(known(h),['walk','hungry']);await h.click('town-interact');assert.deepEqual(known(h),['walk','hungry','rest']);assert.ok(h.find('try-pet-phrase',{phrase:phrase('rest')}));assert.equal(h.find('try-pet-phrase',{phrase:phrase('wash')}),undefined);await h.click('close-modal');
    await move(h,['north','north']);await h.click('town-interact');assert.equal(h.find('try-pet-phrase'),undefined);assert.deepEqual(known(h),['walk','hungry','rest']);await h.click('close-modal');
    await move(h,['north','west']);await h.click('town-interact');assert.ok(h.find('story-boss',{town:'7,4'}));assert.equal(h.find('try-pet-phrase'),undefined);assert.deepEqual(known(h),['walk','hungry','rest']);assert.deepEqual(mechanics(h.state()),before);
  });

  await check('an unfinished battle disables chat and a typed stale action cannot advance it',async()=>{
    const seed=reduceGame(starterFixture(),{type:'PRACTICE'}),h=await boot(seed,{now:seed.now}),before=h.state();await openCare(h);assert.equal(h.find('menu-talk').disabled,true);
    await openMore(h,'talk');assert.equal(h.doc.getElementById('pet-phrase').disabled,true);assert.equal(h.find('talk-pet').disabled,true);assert.ok(h.doc.buttons(h.modal).filter(button=>button.dataset.action==='say-pet-phrase').every(button=>button.disabled));
    await enterPhrase(h,phrase('play'));assert.deepEqual(h.state(),before);assert.match(h.toast.textContent,/encounter/i);assert.equal(h.state().talk.last,null);
  });

  await check('a waiting trail event also blocks chat without consuming the event or teaching a phrase',async()=>{
    let seed=starterFixture();seed.completed=1;seed.rng=4;seed=reduceGame(seed,{type:'EXPLORE'});assert.ok(seed.event);const h=await boot(seed,{now:seed.now}),before=h.state();
    await openCare(h);assert.equal(h.find('menu-talk').disabled,true);await openMore(h,'talk');assert.equal(h.find('talk-pet').disabled,true);await enterPhrase(h,phrase('praise'));assert.deepEqual(h.state(),before);assert.equal(h.state().talk.last,null);assert.deepEqual(known(h),['walk','hungry']);
  });

  await check('legacy main and handheld saves gain basic phrases independently and retain their own discoveries',async()=>{
    const main=richFixture(),device=starterFixture();main.monsters[0].name='Main keepsake';device.monsters[0].name='Pocket keepsake';delete main.talk;delete device.talk;const mainRaw=JSON.stringify(main),deviceRaw=JSON.stringify(device);
    let h=await boot(mainRaw,{now:main.now,extraStorage:{[DEVICE_SAVE_KEY]:deviceRaw}});assert.deepEqual(known(h),['walk','hungry']);assert.equal(h.state().monsters.length,3);assert.equal(h.state().monsters[0].name,'Main keepsake');assert.equal(h.storage.getItem(DEVICE_SAVE_KEY),deviceRaw);
    await talk(h);await h.input('pet-phrase',phrase('wash'));await h.click('talk-pet');assertReply(h,'wash');const savedMain=h.storage.getItem(SAVE_KEY);assert.equal(h.storage.getItem(DEVICE_SAVE_KEY),deviceRaw);
    h=await boot(deviceRaw,{device:true,now:device.now,extraStorage:{[SAVE_KEY]:savedMain}});assert.deepEqual(known(h),['walk','hungry']);assert.equal(h.state().monsters.length,1);assert.equal(h.state().monsters[0].name,'Pocket keepsake');await talk(h);await h.input('pet-phrase',phrase('praise'));await h.click('talk-pet');assertReply(h,'praise');assert.equal(h.storage.getItem(SAVE_KEY),savedMain);const savedDevice=h.storage.getItem(DEVICE_SAVE_KEY);
    h=await boot(savedMain,{now:main.now,extraStorage:{[DEVICE_SAVE_KEY]:savedDevice}});assert.deepEqual(known(h),['walk','hungry','wash']);assert.equal(h.storage.getItem(DEVICE_SAVE_KEY),savedDevice);assert.equal(h.state().monsters[0].name,'Main keepsake');assert.ok(parseGame(savedDevice));assert.ok(parseGame(savedMain));
  });

  console.log('\n'+checks+' pet-talk application flows passed. DOM/storage checks only.');
}finally{restoreGlobals();}
