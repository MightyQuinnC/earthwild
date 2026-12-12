/** App/message/timer integration, not rendered layout, actual audio, or iPhone sensor testing. */
import assert from 'node:assert/strict';
import {createGame,reduceGame,parseGame} from '../dist/engine.mjs';
import {boot,DEVICE_SAVE_KEY,adultFixture,townFixture,finishBattle,openMore,openOverlay,originalDateNow,restoreGlobals} from './ui-harness.mjs';

let checks=0;
async function check(name,fn){try{await fn();checks++;console.log('✓ '+name);}finally{Date.now=originalDateNow;}}
const clone=value=>JSON.parse(JSON.stringify(value));
const PREF='hearthwild-encounters-v1',DEVICE_PREF='hearthwild-device-encounters-v1';
const action=(s,type,extra={})=>reduceGame(s,{type,...extra});
function starter(seed=8){let s=createGame(seed,1700000000000);s=action(action(s,'ONBOARD_NEXT'),'ONBOARD_NEXT');return action(s,'CHOOSE_STARTER',{speciesId:'GR05'});}
async function credit(h,steps=300){if(h.saveKey===DEVICE_SAVE_KEY)await h.message({type:'hearthwild:test-walk',steps});else{assert.equal(steps,300);await openMore(h,'walking');await h.click('demo-walk');if(h.modal.open&&!h.state().event)await h.click('close-modal');}}
async function setOff(h){await h.nav('trail');await h.click('world-direction',{direction:h.state().world.x>=7?'west':'east'});await h.click('world-start');}
async function waiting({device=false,waitSeconds=15,AudioContext,initial=starter()}={}){const pref=device?DEVICE_PREF:PREF,h=await boot(initial,{device,now:initial.now,AudioContext,extraStorage:{[pref]:{waitSeconds,sound:true}}});await setOff(h);await credit(h);assert.ok(h.state().battle?.mapEncounter,'A real walking battle should be waiting.');return h;}
async function elapse(h,milliseconds){let remaining=milliseconds;while(remaining>0){const amount=Math.min(remaining,1000);h.advance(amount);await h.runTimers(amount);remaining-=amount;}}
function audioRecorder(){const calls={contexts:0,notes:0};class AudioContext{constructor(){calls.contexts++;this.state='running';this.currentTime=0;this.destination={};}createOscillator(){return {frequency:{setValueAtTime(){}},connect(){},disconnect(){},start(){calls.notes++;},stop(){}};}createGain(){return {gain:{setValueAtTime(){},linearRampToValueAtTime(){},exponentialRampToValueAtTime(){}},connect(){},disconnect(){}};}close(){this.state='closed';return Promise.resolve();}}return {calls,AudioContext};}
function save(h){return h.storage.getItem(h.saveKey);}
function eventSeed(type){for(let seed=1;seed<=100;seed++){const s=starter(seed);s.completed=1;const next=action(action(s,'ADD_STEPS',{steps:300,source:'demo'}),'START_MAP_ENCOUNTER');if(next.event?.type===type)return s;}throw new Error('Missing deterministic event fixture: '+type);}
async function finishCurrent(h){if(h.state().battle){if(h.state().battle.mapEncounter?.mode==='waiting')await h.click('claim-map-battle',{battleId:h.state().battle.id});await finishBattle(h,30);await h.click('finish-battle',{recruit:'false'});}else if(h.state().event){await h.nav('trail');await openOverlay(h,'menu-adventure');await h.click(h.state().event.type==='merchant'?'leave-event':'claim-event');}await h.nav('trail');}
async function nextMapBattle(h){for(let i=0;i<20;i++){await h.nav('trail');if(!h.state().world.traveling)await setOff(h);await credit(h);if(h.state().battle)return;if(h.state().event)await finishCurrent(h);}throw new Error('The fixture should reach a wild map battle.');}
function followers(h){return [...h.app.innerHTML.matchAll(/data-grid-x="(\d)" data-grid-y="(\d)" data-action="tap-map-monster"/g)].map(([,x,y])=>({x:Number(x),y:Number(y)}));}

try{
  await check('main and handheld walking open only one earned map encounter and chime once per new encounter',async()=>{
    for(const device of [false,true]){
      const audio=audioRecorder(),s=starter(),h=await boot(s,{device,now:s.now,AudioContext:audio.AudioContext});await h.pointer();await setOff(h);const before=h.state();await credit(h,device?1200:300);
      const pending=h.state(),id=pending.battle.id;assert.equal(pending.battle.mapEncounter.mode,'waiting');assert.equal(pending.battle.round,1);assert.equal(pending.completed,0);assert.equal(pending.tickets,before.tickets+(device?4:1)-1);assert.equal(pending.wildCount,before.wildCount+1);assert.equal(pending.expedition.reports.length,0);assert.equal(audio.calls.notes,3);assert.equal(audio.calls.contexts,1);assert.equal(h.toast.classList.contains('visible'),false,'An old toast must not cover the countdown.');
      await h.nav('battle');await h.click('battle-log');await h.click('close-modal');await h.pointer();assert.equal(h.state().battle.id,id);assert.equal(audio.calls.notes,3);assert.ok(parseGame(save(h)));
    }
  });

  await check('a sound-blocked handheld sends one parent alert and muting prevents future alert requests',async()=>{
    const h=await waiting({device:true}),alerts=()=>h.parentMessages.filter(message=>message.data.type==='hearthwild:encounter-alert');assert.equal(alerts().length,1);assert.equal(alerts()[0].data.id,h.state().battle.id);assert.equal(alerts()[0].origin,h.win.location.origin);
    await h.nav('battle');await h.click('battle-log');await h.click('close-modal');assert.equal(alerts().length,1);await h.click('toggle-encounter-sound');assert.equal(JSON.parse(h.storage.getItem(DEVICE_PREF)).sound,false);await finishCurrent(h);await nextMapBattle(h);assert.equal(alerts().length,1);
  });

  await check('Home, camp, and a town interior bank steps without starting map encounters',async()=>{
    const traveling=action(starter(),'START_JOURNEY');let h=await boot(traveling,{device:true,now:traveling.now});await h.nav('companions');assert.equal(h.state().world.traveling,false);await credit(h);assert.equal(h.state().battle,null);assert.equal(h.state().event,null);assert.equal(h.state().tickets,2);
    h=await boot(starter(),{device:true,now:1700000000000});await h.nav('trail');await credit(h);assert.equal(h.state().battle,null);assert.equal(h.state().event,null);assert.equal(h.state().world.traveling,false);
    const town=townFixture('north',adultFixture());h=await boot(town,{device:true,now:town.now});await h.nav('trail');await h.click('world-enter-town');const before=h.state();await credit(h);assert.equal(h.state().battle,null);assert.equal(h.state().event,null);assert.equal(h.state().tickets,before.tickets+1);assert.equal(h.state().totalSteps,before.totalSteps+300);assert.match(h.app.innerHTML,/town-view/);
  });

  await check('leaving Map for Home, Breed, Arena, or Camp banks away steps without an expedition',async()=>{
    for(const destination of ['companions','nursery','battle','camp']){
      const s=starter(),h=await boot(s,{native:true,nativeEnabled:true,now:s.now});await setOff(h);
      if(destination==='camp')await h.click('world-stop');else await h.nav(destination);
      const before=h.state();assert.equal(before.world.traveling,false);h.advance(60000);
      const receipt={receiptId:'map-camped-'+destination,installationId:'44444444-2222-4333-8444-555555555555',steps:600,totalSteps:600,start:s.now-1000,end:s.now+60000};await h.native({status:'ready',enabled:true,credit:receipt});
      const after=h.state();assert.equal(after.totalSteps,before.totalSteps+600);assert.equal(after.stepSources.native,600);assert.equal(after.tickets,before.tickets+2);assert.equal(after.world.traveling,false);assert.equal(after.world.x,before.world.x);assert.equal(after.world.y,before.world.y);assert.equal(after.world.stepRemainder,before.world.stepRemainder);assert.equal(after.battle,null);assert.equal(after.event,null);assert.equal(after.completed,before.completed);assert.equal(after.gold,before.gold);assert.deepEqual(after.monsters,before.monsters);assert.equal(after.expedition.reports.length,0);assert.equal(h.modal.open,false);
      const ack=h.nativeMessages.filter(message=>message.action==='ack').at(-1);assert.ok(ack);assert.equal(JSON.parse(ack.savedAtPost).tickets,after.tickets);assert.equal(JSON.parse(ack.savedAtPost).expedition.reports.length,0);
      await h.native({status:'ready',enabled:true,credit:receipt});assert.deepEqual(h.state(),after);assert.ok(parseGame(save(h)));
    }
  });

  await check('a saved active journey resumes on Map and handheld Back camps before returning Home',async()=>{
    for(const device of [false,true]){
      const s=action(starter(),'START_JOURNEY'),h=await boot(s,{device,now:s.now});assert.match(h.app.innerHTML,/world-map-viewport/);assert.equal(h.state().world.traveling,true);assert.ok(h.find('world-stop'));
      if(device){await h.message({type:'hearthwild:device-command',command:'back'});assert.equal(h.state().world.traveling,false);assert.doesNotMatch(h.app.innerHTML,/world-map-viewport/);await credit(h);assert.equal(h.state().battle,null);assert.equal(h.state().event,null);assert.equal(h.state().tickets,s.tickets+1);assert.equal(h.state().expedition.reports.length,0);}
    }
  });

  await check('a walking cache, merchant, or clue waits for an explicit decision and never receives a battle timer',async()=>{
    for(const type of ['cache','merchant','clue']){
      const s=eventSeed(type),h=await boot(s,{device:true,now:s.now});await setOff(h);await credit(h);const before=h.state();assert.equal(before.event.type,type);assert.equal(before.battle,null);assert.equal(h.modal.open,true);assert.equal(h.find('auto-map-battle'),undefined);
      await elapse(h,60000);assert.deepEqual(h.state(),before);assert.equal(h.state().completed,s.completed);assert.equal(h.state().gold,s.gold);
    }
  });

  await check('15, 30, and 60 second saved waits resolve combat at expiry but leave rewards for review',async()=>{
    for(const waitSeconds of [15,30,60]){
      const h=await waiting({waitSeconds}),before=h.state(),m=before.battle.mapEncounter;assert.equal(m.waitSeconds,waitSeconds);assert.equal(m.deadline-m.startedAt,waitSeconds*1000);assert.equal(h.find('battle-round'),undefined,'Waiting presents the clear takeover choice first.');
      await elapse(h,waitSeconds*1000-1);assert.equal(h.state().battle.status,'active');assert.equal(h.state().battle.round,1);await elapse(h,1);
      const after=h.state();assert.notEqual(after.battle.status,'active');assert.equal(after.battle.mapEncounter.mode,'auto');assert.equal(after.battle.resultApplied,false);assert.equal(after.gold,before.gold);assert.deepEqual(after.items,before.items);assert.deepEqual(after.monsters,before.monsters);assert.equal(after.completed,before.completed);assert.equal(after.tickets,before.tickets);assert.ok(h.find('finish-battle',{recruit:'false'}));assert.match(h.app.innerHTML,/Encounter complete/);assert.doesNotMatch(h.app.innerHTML,/Auto battle underway|companions are taking their turns/);assert.equal(h.toast.classList.contains('visible'),false);assert.ok(parseGame(save(h)));
      const result=clone(after.battle);await elapse(h,60000);assert.deepEqual(h.state().battle,result);await h.click('finish-battle',{recruit:'false'});assert.equal(h.state().completed,before.completed+1);
    }
  });

  await check('Choose commands, command changes, focus, and Fight permanently take manual control',async()=>{
    for(const how of ['button','command','focus','fight']){
      const h=await waiting(),before=h.state(),stale=h.pendingTimers().find(timer=>timer.at<=1000)?.fn;assert.equal(typeof stale,'function');
      if(how==='button'||how==='fight')await h.click('claim-map-battle',{battleId:before.battle.id});
      if(how==='command')await h.change({className:'move-select',dataset:{actor:'m1'},value:'guard'});
      if(how==='focus')await h.focus({id:'queued-move-m1',className:'move-select',dataset:{actor:'m1'}});
      if(how==='fight')await h.click('battle-round');
      assert.equal(h.state().battle.mapEncounter.mode,'manual');if(how!=='fight')assert.equal(h.state().battle.round,1);
      const manual=clone(h.state().battle);await elapse(h,60000);await stale();await h.drain();assert.deepEqual(h.state().battle,manual);assert.equal(h.state().gold,before.gold);assert.equal(h.state().completed,before.completed);assert.ok(parseGame(save(h)));
    }
  });

  await check('a stale timer from a finished fight cannot resolve the next encounter',async()=>{
    const h=await waiting({device:true}),oldId=h.state().battle.id,stale=h.pendingTimers().find(timer=>timer.at<=1000).fn;await finishCurrent(h);await nextMapBattle(h);assert.notEqual(h.state().battle.id,oldId);const next=clone(h.state().battle);await stale();await h.drain();assert.deepEqual(h.state().battle,next);assert.equal(h.state().battle.mapEncounter.mode,'waiting');
  });

  await check('changed wait preferences affect the next encounter and persist separately for main and handheld saves',async()=>{
    for(const device of [false,true]){
      let h=await waiting({device}),first=clone(h.state().battle.mapEncounter),key=device?DEVICE_PREF:PREF,other=device?PREF:DEVICE_PREF;h.storage.setItem(other,JSON.stringify({waitSeconds:60,sound:false}));const untouched=h.storage.getItem(other);
      await openMore(h);await h.click('menu-encounter-settings');await h.click('set-map-wait',{seconds:'30'});assert.equal(JSON.parse(h.storage.getItem(key)).waitSeconds,30);assert.equal(h.storage.getItem(other),untouched);assert.deepEqual(h.state().battle.mapEncounter,first);await h.click('close-modal');
      const raw=save(h),prefs=h.storage.getItem(key),now=Date.now();h=await boot(raw,{device,now,extraStorage:{[key]:prefs,[other]:untouched}});assert.deepEqual(h.state().battle.mapEncounter,first);await finishCurrent(h);await nextMapBattle(h);assert.equal(h.state().battle.mapEncounter.waitSeconds,30);assert.equal(h.state().battle.mapEncounter.deadline-h.state().battle.mapEncounter.startedAt,30000);assert.equal(h.storage.getItem(other),untouched);
    }
  });

  await check('hidden pages stop callbacks and resolve an expired saved deadline only after returning visible',async()=>{
    const h=await waiting(),before=clone(h.state().battle);await h.visibility('hidden');await elapse(h,60000);assert.deepEqual(h.state().battle,before);await h.visibility('visible');await elapse(h,20);assert.equal(h.state().battle.mapEncounter.mode,'auto');assert.notEqual(h.state().battle.status,'active');assert.equal(h.state().completed,0);
  });

  await check('reloading retains the original remaining deadline and never grants a fresh countdown',async()=>{
    let h=await waiting({waitSeconds:30});await elapse(h,10000);const raw=save(h),deadline=h.state().battle.mapEncounter.deadline;h=await boot(raw,{now:1700000010000});assert.equal(h.state().battle.mapEncounter.deadline,deadline);await elapse(h,19999);assert.equal(h.state().battle.status,'active');await elapse(h,1);assert.equal(h.state().battle.mapEncounter.mode,'auto');
  });

  await check('native foreground credits cross 299→300 once, persist before ACK, and ignore receipt replay',async()=>{
    const s=starter(),h=await boot(s,{native:true,nativeEnabled:true,now:s.now});await setOff(h);const install='11111111-2222-4333-8444-555555555555';h.advance(1000);
    const first={receiptId:'map-live-0001',installationId:install,steps:299,totalSteps:299,start:s.now,end:s.now+1000};await h.native({status:'ready',enabled:true,credit:first});assert.equal(h.state().battle,null);assert.equal(h.state().stepRemainder,299);h.advance(1000);
    const second={...first,receiptId:'map-live-0002',steps:1,totalSteps:300,start:s.now+1000,end:s.now+2000};await h.native({status:'ready',enabled:true,credit:second});const battle=clone(h.state().battle);assert.equal(battle.mapEncounter.mode,'waiting');assert.equal(h.state().stepSources.native,300);assert.equal(h.state().expedition.reports.length,0);
    const ack=h.nativeMessages.filter(message=>message.action==='ack').at(-1),durable=JSON.parse(ack.savedAtPost);assert.equal(durable.battle.id,battle.id);assert.equal(durable.battle.mapEncounter.mode,'waiting');await h.native({status:'ready',enabled:true,credit:second});assert.deepEqual(h.state().battle,battle);assert.equal(h.state().stepSources.native,300);
  });

  await check('away receipts keep their expedition journal and never create a waiting foreground battle',async()=>{
    const s=starter(),h=await boot(s,{native:true,nativeEnabled:true,now:s.now});await setOff(h);h.advance(60000);const credit={receiptId:'map-away-0001',installationId:'22222222-2222-4333-8444-555555555555',steps:600,totalSteps:600,start:s.now-1000,end:s.now+60000};await h.native({status:'ready',enabled:true,credit});assert.equal(h.state().battle,null);assert.equal(h.state().event,null);assert.equal(h.state().expedition.reports.length,1);assert.equal(h.state().expedition.reports[0].encounters,2);assert.equal(h.state().completed,2);assert.equal(h.find('claim-map-battle'),undefined);assert.match(h.modal.innerHTML,/While you were away/);
  });

  await check('a claimed map fight survives an away receipt without being replaced or auto-resolved',async()=>{
    const s=starter(),h=await boot(s,{native:true,nativeEnabled:true,now:s.now});await setOff(h);h.advance(1000);await h.native({status:'ready',enabled:true,credit:{receiptId:'map-preserve-0001',installationId:'33333333-2222-4333-8444-555555555555',steps:300,totalSteps:300,start:s.now,end:s.now+1000}});await h.click('claim-map-battle',{battleId:h.state().battle.id});const before=clone(h.state().battle);h.advance(60000);await h.native({status:'ready',enabled:true,credit:{receiptId:'map-preserve-0002',installationId:'33333333-2222-4333-8444-555555555555',steps:600,totalSteps:900,start:s.now-1,end:s.now+61000}});await h.runTimers(60000);assert.deepEqual(h.state().battle,before);assert.equal(h.state().expedition.reports.length,0);assert.equal(h.state().stepSources.native,900);assert.equal(h.state().tickets,3);
  });

  await check('actual town movement shifts the three rendered followers through corners, blocks, and reversals',async()=>{
    const s=townFixture(),h=await boot(s,{now:s.now});await h.nav('trail');await h.click('world-enter-town');let master={x:3,y:6},prior=followers(h);assert.equal(prior.length,3);
    for(const[direction,next]of [['north',{x:3,y:5}],['north',{x:3,y:4}],['east',{x:4,y:4}],['west',{x:3,y:4}],['east',{x:4,y:4}],['north',{x:4,y:3}]]){await h.click('town-move',{direction});const after=followers(h);assert.deepEqual(after,[master,...prior.slice(0,2)]);master=next;prior=after;}
    assert.equal(h.find('town-move',{direction:'west'}).disabled,true);const snapshot=clone(prior);await h.click('menu-more');await h.click('close-modal');assert.deepEqual(followers(h),snapshot);assert.equal(h.state().totalSteps,s.totalSteps);assert.equal(h.state().completed,s.completed);assert.equal(h.state().tickets,s.tickets);
  });

  console.log('\n'+checks+' map encounter application flows passed.');
}finally{restoreGlobals();}
