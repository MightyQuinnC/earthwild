/** Device-preview app integration. These checks do not prove browser layout or hardware input. */
import assert from 'node:assert/strict';
import {createGame,reduceGame,getJourney,parseGame} from '../dist/engine.mjs';
import {SAVE_KEY,DEVICE_SAVE_KEY,boot,starterFixture,richFixture,chooseThroughUI,finishBattle,openOverlay,originalDateNow,restoreGlobals} from './ui-harness.mjs';

let checks=0;
async function check(name,fn){try{await fn();checks++;console.log('✓ '+name);}finally{Date.now=originalDateNow;}}
const clone=value=>JSON.parse(JSON.stringify(value));
const walk=(h,steps,security)=>h.message({type:'hearthwild:test-walk',steps},security);
const saved=h=>h.storage.getItem(DEVICE_SAVE_KEY);
function status(h){return h.parentMessages.filter(message=>message.data.type==='hearthwild:device-status').at(-1)?.data;}
async function explore(h){await h.nav('trail');await openOverlay(h,'menu-adventure');await h.click('explore');}
async function finishWalkingEncounter(h){if(h.state().battle){if(h.state().battle.mapEncounter?.mode==='waiting')await h.click('claim-map-battle',{battleId:h.state().battle.id});await finishBattle(h,30);await h.click('finish-battle',{recruit:'false'});}else if(h.state().event){await h.nav('trail');await openOverlay(h,'menu-adventure');await h.click(h.state().event.type==='merchant'?'leave-event':'claim-event');}await h.nav('trail');}
function raisedStarter(){let s=starterFixture();for(let i=0;i<3;i++)s=reduceGame(s,{type:'CARE',monsterId:'m1',kind:'pet'});s=reduceGame(s,{type:'FEED',monsterId:'m1',foodId:'meal'});for(let i=0;i<3;i++)s=reduceGame(s,{type:'CARE',monsterId:'m1',kind:'play'});return reduceGame(s,{type:'CARE',monsterId:'m1',kind:'wash'});}

try{
  await check('a fresh handheld test uses a separate save and leaves the main adventure byte-for-byte intact',async()=>{
    const main=richFixture();main.monsters[0].name='Main keepsake';const mainRaw=JSON.stringify(main);
    let h=await boot(null,{device:true,developer:false,extraStorage:{[SAVE_KEY]:mainRaw}});
    assert.equal(h.saveKey,DEVICE_SAVE_KEY);assert.equal(h.state().onboarding.complete,false);assert.equal(h.state().monsters.length,0);assert.equal(h.storage.getItem(SAVE_KEY),mainRaw);
    await chooseThroughUI(h,'GR05','Pocket Dew');await walk(h,300);await h.click('pet',{id:'m1'});
    const deviceRaw=saved(h),device=h.state();assert.equal(device.monsters[0].name,'Pocket Dew');assert.equal(device.totalSteps,300);assert.equal(device.secrets.tiles['4,4'].taps,1);assert.equal(h.storage.getItem(SAVE_KEY),mainRaw);
    h=await boot(deviceRaw,{device:true,developer:false,extraStorage:{[SAVE_KEY]:mainRaw}});
    assert.equal(h.state().monsters[0].name,'Pocket Dew');assert.equal(h.state().totalSteps,300);assert.equal(h.state().secrets.tiles['4,4'].taps,1);assert.equal(h.storage.getItem(SAVE_KEY),mainRaw);assert.ok(parseGame(saved(h)));
  });

  await check('the normal game keeps its main save and ignores preview walking messages',async()=>{
    const main=starterFixture(),device=reduceGame(starterFixture(),{type:'ADD_STEPS',steps:1200,source:'demo'}),deviceRaw=JSON.stringify(device);
    const h=await boot(main,{developer:false,extraStorage:{[DEVICE_SAVE_KEY]:deviceRaw}}),before=h.storage.getItem(SAVE_KEY);
    assert.equal(h.saveKey,SAVE_KEY);await walk(h,300);assert.equal(h.storage.getItem(SAVE_KEY),before);assert.equal(h.storage.getItem(DEVICE_SAVE_KEY),deviceRaw);assert.equal(h.parentMessages.length,0);
  });

  await check('trusted 300- and 1200-step messages use the real demo ledger, loot, and encounter rules',async()=>{
    const seed=starterFixture(),h=await boot(seed,{device:true,developer:false,now:seed.now});let expected=h.state();
    for(const steps of [300,1200]){expected=reduceGame(expected,{type:'ADD_STEPS',source:'demo',steps,now:seed.now});await walk(h,steps);assert.deepEqual(h.state(),expected);}
    assert.deepEqual(h.state().stepSources,{demo:1500,motion:0,native:0});assert.equal(h.state().tickets,6);assert.equal(h.state().completed,0);assert.equal(h.state().battle,null);assert.equal(h.state().event,null);assert.deepEqual([h.state().world.x,h.state().world.y],[4,4]);
    await h.message({type:'hearthwild:device-request-status'});assert.equal(status(h).ready,true);assert.equal(status(h).totalSteps,1500);assert.equal(status(h).tickets,6);assert.match(status(h).travel,/Camped/);
    assert.ok(h.parentMessages.every(message=>message.origin===h.win.location.origin));assert.ok(parseGame(saved(h)));
  });

  await check('simulated walking moves the virtual party only after Set off and preserves Camp',async()=>{
    const h=await boot(starterFixture(),{device:true,developer:false});await walk(h,300);assert.deepEqual([h.state().world.x,h.state().world.y],[4,4]);
    await h.nav('trail');await h.click('world-direction',{direction:'east'});await h.click('world-start');await walk(h,1200);
    assert.deepEqual([h.state().world.x,h.state().world.y],[8,4]);assert.equal(h.state().world.traveling,false,'The edge stops the route after its four real tiles.');assert.ok(h.state().battle||h.state().event);await finishWalkingEncounter(h);
    await h.click('world-direction',{direction:'west'});await h.click('world-start');await walk(h,300);assert.deepEqual([h.state().world.x,h.state().world.y],[7,4]);assert.ok(h.state().battle||h.state().event);await finishWalkingEncounter(h);assert.match(status(h).travel,/west/);
    await h.click('world-stop');const position=clone(h.state().world);await walk(h,1200);assert.deepEqual(h.state().world,position);assert.equal(h.state().totalSteps,3000);assert.equal(h.state().tickets,9,'Each active map walk spends one earned encounter before returning to camp.');assert.equal(h.state().stepSources.demo,3000);assert.match(status(h).travel,/Camped/);assert.ok(parseGame(saved(h)));
  });

  await check('foreign origins, other senders, invalid envelopes, and arbitrary step amounts cannot credit the test save',async()=>{
    const h=await boot(starterFixture(),{device:true,developer:false}),before=saved(h);
    await walk(h,300,{origin:'https://elsewhere.test'});await walk(h,1200,{source:{postMessage(){}}});
    for(const steps of [-300,0,1,299,301,1500,50000,'300',null,undefined,NaN,Infinity])await walk(h,steps);
    for(const data of [null,[],{},{type:'ADD_STEPS',steps:300},{type:'hearthwild:device-walk',steps:300},{type:'hearthwild:device-command',command:'ADD_STEPS',steps:1200}])await h.message(data);
    assert.equal(saved(h),before);assert.equal(h.state().totalSteps,0);const count=h.parentMessages.length;await h.message({type:'hearthwild:device-request-status'},{origin:'https://elsewhere.test'});await h.message({type:'hearthwild:device-request-status'},{source:{}});assert.equal(h.parentMessages.length,count);
  });

  await check('walking stays paused throughout the opening story and reports an unready screen',async()=>{
    const h=await boot(createGame(12345,1700000000000),{device:true,developer:false,now:1700000000000});let before=saved(h);
    await walk(h,300);await walk(h,1200);assert.equal(saved(h),before);assert.equal(status(h).ready,false);assert.match(status(h).travel,/first slime/);
    await h.click('story-next');before=saved(h);await walk(h,1200);assert.equal(saved(h),before);assert.equal(h.state().onboarding.step,1);assert.equal(h.state().totalSteps,0);assert.equal(h.state().tickets,0);
  });

  await check('walking stays paused during an unfinished turn-based battle or a waiting event',async()=>{
    const battle=reduceGame(starterFixture(),{type:'PRACTICE'});let h=await boot(battle,{device:true,developer:false}),before=saved(h),round=clone(h.state().battle);
    await walk(h,300);await walk(h,1200);await h.runTimers(5000);assert.equal(saved(h),before);assert.deepEqual(h.state().battle,round);assert.equal(status(h).ready,false);assert.match(status(h).travel,/walking paused/);
    let event=starterFixture();event.completed=1;event.rng=4;event=reduceGame(event,{type:'EXPLORE'});assert.ok(event.event);
    h=await boot(event,{device:true,developer:false});before=saved(h);await walk(h,300);await walk(h,1200);assert.equal(saved(h),before);assert.deepEqual(h.state().event,event.event);assert.equal(status(h).ready,false);
  });

  await check('preview steps fund encounters while recruiting still requires three completed outings and an eligible win',async()=>{
    const h=await boot(raisedStarter(),{device:true,developer:false});assert.equal(h.state().monsters[0].stage,2);assert.ok(h.state().monsters[0].bond>=65);assert.equal(getJourney(h.state()).canRecruit,false);
    await walk(h,1200);assert.equal(h.state().completed,0);assert.equal(h.state().monsters.length,1);assert.equal(h.state().battle,null);
    for(let i=0;i<3;i++){
      await explore(h);
      if(h.state().battle){const snapshot=clone(h.state().battle),steps=h.state().totalSteps;await walk(h,300);assert.deepEqual(h.state().battle,snapshot);assert.equal(h.state().totalSteps,steps);assert.equal(h.state().battle.canRecruit,false);await finishBattle(h,30);assert.equal(h.state().battle.status,'won');assert.equal(h.find('finish-battle',{recruit:'true'}),undefined);await h.click('finish-battle',{recruit:'false'});}
      else await h.click(h.state().event.type==='merchant'?'leave-event':'claim-event');
      assert.equal(h.state().completed,i+1);assert.equal(h.state().monsters.length,1);
    }
    assert.equal(getJourney(h.state()).canRecruit,true);
    for(let tries=0;tries<20;tries++){if(!h.state().tickets)await walk(h,300);await explore(h);if(h.state().battle)break;await h.click(h.state().event.type==='merchant'?'leave-event':'claim-event');}
    assert.ok(h.state().battle);assert.equal(h.state().battle.canRecruit,true);assert.equal(h.state().battle.guaranteedRecruit,true);await finishBattle(h,30);assert.equal(h.state().battle.status,'won');await h.click('finish-battle',{recruit:'true'});
    assert.equal(h.state().monsters.length,2);assert.equal(h.state().monsters[1].stage,1);assert.equal(h.state().monsters[1].level,1);assert.equal(h.state().journey.secondCaught,true);assert.ok(parseGame(saved(h)));
  });
  console.log('\n'+checks+' handheld application flows passed. DOM/message/storage checks only.');
}finally{restoreGlobals();}
