import assert from 'node:assert/strict';
import {createEncounterSound,renderMapEncounterPrompt} from '../dist/encounter-alert.mjs';

function audioFixture(options={}){
  const contexts=[],timers=new Map(),statuses=[];
  let nextTimer=0,constructed=0;
  const parameter=()=>({events:[],setValueAtTime(value,time){this.events.push({type:'set',value,time});},linearRampToValueAtTime(value,time){this.events.push({type:'linear',value,time});},exponentialRampToValueAtTime(value,time){this.events.push({type:'exponential',value,time});}});
  class Context{
    constructor(){constructed++;if(options.constructorThrows)throw new Error('blocked');this.state=options.state||'suspended';this.currentTime=10;this.destination={id:'speakers'};this.oscillators=[];this.gains=[];this.resumeCalls=0;this.closeCalls=0;contexts.push(this);}
    resume(){this.resumeCalls++;if(options.resume==='reject')return Promise.reject(new Error('gesture required'));if(options.resume==='pending')return new Promise(resolve=>{this.resolveResume=resolve;});if(options.resume!=='suspended')this.state='running';return Promise.resolve();}
    close(){this.closeCalls++;this.state='closed';return options.closeRejects?Promise.reject(new Error('closed')):Promise.resolve();}
    createOscillator(){const oscillator={frequency:parameter(),connections:[],starts:[],stops:[],disconnects:0,onended:null,connect(node){this.connections.push(node);},start(time){this.starts.push(time);},stop(time){this.stops.push(time);},disconnect(){this.disconnects++;},finish(){this.onended?.();}};this.oscillators.push(oscillator);return oscillator;}
    createGain(){if(options.failGain)throw new Error('no audio memory');const gain={gain:parameter(),connections:[],disconnects:0,connect(node){this.connections.push(node);},disconnect(){this.disconnects++;}};this.gains.push(gain);return gain;}
  }
  const win={setTimeout(callback,delay){timers.set(++nextTimer,{callback,delay});return nextTimer;},clearTimeout(id){timers.delete(id);},get navigator(){throw new Error('Audio output must never ask for microphone permissions.');}};
  if(!options.unsupported)win[options.webkit?'webkitAudioContext':'AudioContext']=Context;
  const sound=createEncounterSound({window:win,enabled:options.enabled!==false,onStatus:status=>{statuses.push(status);if(options.badStatus)throw new Error('UI failure');}});
  return {sound,contexts,timers,statuses,get constructed(){return constructed;},flushTimers(){for(const[id,{callback}]of [...timers]){timers.delete(id);callback();}}};
}
let checks=0;
async function check(name,run){await run();checks++;console.log('✓ '+name);}

await check('construction, status reads, preference changes, and play never create an AudioContext',async()=>{
  const fixture=audioFixture();assert.equal(fixture.sound.status.state,'locked');assert.equal(fixture.sound.play('battle-locked'),false);
  fixture.sound.setEnabled(false);fixture.sound.setEnabled(true);assert.equal(fixture.constructed,0);
  const status=fixture.sound.status;status.enabled=false;assert.equal(fixture.sound.enabled,true);
  fixture.sound.destroy();
});
await check('unsupported browsers and disabled preferences remain silent without permission calls',async()=>{
  const unsupported=audioFixture({unsupported:true});assert.equal(unsupported.sound.status.supported,false);assert.equal(await unsupported.sound.unlock(),false);assert.equal(unsupported.sound.play('b1'),false);assert.equal(unsupported.constructed,0);
  const muted=audioFixture({enabled:false});assert.equal(await muted.sound.unlock(),false);assert.equal(muted.constructed,0);assert.equal(muted.sound.status.state,'muted');
});
await check('only explicit unlock creates/resumes audio and unlocking itself plays no notes',async()=>{
  const fixture=audioFixture();assert.equal(await fixture.sound.unlock(),true);const context=fixture.contexts[0];assert.equal(fixture.constructed,1);assert.equal(context.resumeCalls,1);assert.equal(context.oscillators.length,0);assert.equal(fixture.sound.status.unlocked,true);assert.equal(fixture.sound.status.state,'ready');assert.equal(fixture.timers.size,0);
  assert.equal(await fixture.sound.unlock(),true);assert.equal(fixture.constructed,1);assert.equal(context.resumeCalls,1);fixture.sound.destroy();
});
await check('one new encounter schedules exactly three quiet square notes inside0.3seconds',async()=>{
  const fixture=audioFixture();await fixture.sound.unlock();const context=fixture.contexts[0];assert.equal(fixture.sound.play('battle-1'),true);assert.equal(context.oscillators.length,3);assert.equal(context.gains.length,3);
  const frequencies=[];for(let index=0;index<3;index++){
    const oscillator=context.oscillators[index],gain=context.gains[index];assert.equal(oscillator.type,'square');assert.deepEqual(oscillator.connections,[gain]);assert.deepEqual(gain.connections,[context.destination]);assert.equal(oscillator.starts.length,1);assert.equal(oscillator.stops.length,1);assert.ok(oscillator.starts[0]>=context.currentTime);assert.ok(oscillator.stops[0]-context.currentTime<=.3);assert.ok(oscillator.stops[0]>oscillator.starts[0]);
    assert.equal(gain.gain.events[0].value,0);assert.equal(gain.gain.events.at(-1).value,0);assert.ok(Math.max(...gain.gain.events.map(event=>event.value))<=.03);assert.ok(gain.gain.events.some(event=>event.type==='linear'));assert.ok(gain.gain.events.some(event=>event.type==='exponential'));frequencies.push(oscillator.frequency.events[0].value);
  }
  assert.ok(frequencies[0]<frequencies[1]&&frequencies[1]<frequencies[2]);fixture.sound.destroy();
});
await check('repainting the same encounter cannot replay its chime',async()=>{
  const fixture=audioFixture();await fixture.sound.unlock();assert.equal(fixture.sound.play('battle-1'),true);assert.equal(fixture.sound.play('battle-1'),false);assert.equal(fixture.contexts[0].oscillators.length,3);assert.equal(fixture.sound.play(''),false);assert.equal(fixture.sound.play(undefined),false);fixture.sound.destroy();
});
await check('completed notes disconnect their oscillators and gain nodes exactly once',async()=>{
  const fixture=audioFixture();await fixture.sound.unlock();fixture.sound.play('battle-1');const context=fixture.contexts[0];for(const oscillator of context.oscillators){oscillator.finish();oscillator.finish();}for(const oscillator of context.oscillators)assert.equal(oscillator.disconnects,1);for(const gain of context.gains)assert.equal(gain.disconnects,1);fixture.sound.destroy();for(const oscillator of context.oscillators)assert.equal(oscillator.disconnects,1);
});
await check('a new chime cancels prior voices rather than stacking an audio queue',async()=>{
  const fixture=audioFixture();await fixture.sound.unlock();fixture.sound.play('battle-1');fixture.sound.play('battle-2');const context=fixture.contexts[0];assert.equal(context.oscillators.length,6);for(const oscillator of context.oscillators.slice(0,3)){assert.equal(oscillator.stops.length,2);assert.equal(oscillator.stops.at(-1),undefined);assert.equal(oscillator.disconnects,1);}assert.equal(context.oscillators.filter(oscillator=>!oscillator.disconnects).length,3);fixture.sound.destroy();
});
await check('muting stops active notes and consumes a silent encounter instead of queueing it',async()=>{
  const fixture=audioFixture();await fixture.sound.unlock();fixture.sound.play('battle-1');fixture.sound.setEnabled(false);for(const oscillator of fixture.contexts[0].oscillators)assert.equal(oscillator.disconnects,1);assert.equal(fixture.sound.enabled,false);assert.equal(fixture.sound.play('battle-muted'),false);fixture.sound.setEnabled(true);assert.equal(fixture.sound.play('battle-muted'),false);assert.equal(fixture.contexts[0].oscillators.length,3);fixture.sound.destroy();
});
await check('an encounter blocked before unlock never becomes a late surprise sound',async()=>{
  const fixture=audioFixture();assert.equal(fixture.sound.play('battle-locked'),false);await fixture.sound.unlock();assert.equal(fixture.sound.play('battle-locked'),false);assert.equal(fixture.contexts[0].oscillators.length,0);assert.equal(fixture.sound.play('battle-next'),true);fixture.sound.destroy();
});
await check('the session receipt set remains bounded and keeps recent encounters deduplicated',async()=>{
  const fixture=audioFixture({enabled:false});for(let id=0;id<=128;id++)assert.equal(fixture.sound.play('battle-'+id),false);fixture.sound.setEnabled(true);await fixture.sound.unlock();assert.equal(fixture.sound.play('battle-128'),false);assert.equal(fixture.sound.play('battle-0'),true);fixture.sound.destroy();
});
await check('WebKit-prefixed output is supported without resuming an already running context',async()=>{
  const fixture=audioFixture({webkit:true,state:'running'});assert.equal(await fixture.sound.unlock(),true);assert.equal(fixture.contexts[0].resumeCalls,0);assert.equal(fixture.sound.play('battle-webkit'),true);fixture.sound.destroy();
});
await check('resume rejection or a still-suspended context resolves safely as blocked',async()=>{
  for(const resume of ['reject','suspended']){const fixture=audioFixture({resume});assert.equal(await fixture.sound.unlock(),false);assert.equal(fixture.sound.status.state,'blocked');assert.equal(fixture.sound.status.unlocked,false);assert.equal(fixture.sound.play('battle-blocked'),false);assert.equal(fixture.timers.size,0);fixture.sound.destroy();}
});
await check('a never-resolving resume is bounded, and simultaneous unlock calls share one attempt',async()=>{
  const fixture=audioFixture({resume:'pending'}),first=fixture.sound.unlock(),second=fixture.sound.unlock();assert.equal(first,second);assert.equal(fixture.contexts[0].resumeCalls,1);assert.equal(fixture.timers.size,1);assert.equal([...fixture.timers.values()][0].delay,800);fixture.flushTimers();assert.equal(await first,false);assert.equal(fixture.sound.status.state,'blocked');fixture.sound.destroy();
});
await check('suspended output is never resumed by an automatic encounter',async()=>{
  const fixture=audioFixture({state:'running'});await fixture.sound.unlock();const context=fixture.contexts[0];context.state='suspended';context.onstatechange();assert.equal(fixture.sound.status.state,'locked');assert.equal(fixture.sound.play('battle-suspended'),false);assert.equal(context.resumeCalls,0);assert.equal(await fixture.sound.unlock(),true);assert.equal(context.resumeCalls,1);fixture.sound.destroy();
});
await check('constructor, node-allocation, and UI callback failures never crash the game',async()=>{
  const blocked=audioFixture({constructorThrows:true});assert.equal(await blocked.sound.unlock(),false);assert.equal(blocked.sound.status.state,'blocked');
  const nodes=audioFixture({state:'running',failGain:true});await nodes.sound.unlock();assert.equal(nodes.sound.play('battle-memory'),false);assert.equal(nodes.contexts[0].oscillators[0].disconnects,1);nodes.sound.destroy();
  const callback=audioFixture({badStatus:true});assert.equal(await callback.sound.unlock(),true);assert.equal(callback.sound.play('battle-ui'),true);assert.doesNotThrow(()=>callback.sound.destroy());
});
await check('destroy cancels pending work, closes output, disconnects notes, and is idempotent',async()=>{
  const fixture=audioFixture({state:'running',closeRejects:true});await fixture.sound.unlock();fixture.sound.play('battle-1');fixture.sound.destroy();fixture.sound.destroy();assert.equal(fixture.contexts[0].closeCalls,1);for(const oscillator of fixture.contexts[0].oscillators)assert.equal(oscillator.disconnects,1);assert.equal(fixture.sound.play('battle-2'),false);assert.equal(await fixture.sound.unlock(),false);assert.equal(fixture.constructed,1);assert.equal(fixture.sound.status.state,'destroyed');
  const pending=audioFixture({resume:'pending'}),unlock=pending.sound.unlock();pending.sound.destroy();assert.equal(await unlock,false);assert.equal(pending.timers.size,0);assert.equal(pending.contexts[0].closeCalls,1);
});
await check('waiting banners use supplied15/30/60second windows and stable update nodes',async()=>{
  for(const waitSeconds of [15,30,60]){const html=renderMapEncounterPrompt({mode:'waiting',remainingSeconds:waitSeconds,waitSeconds,battleId:'battle-1'});assert.match(html,/role="status"/);assert.match(html,new RegExp('id="map-encounter-countdown">Auto battle in '+waitSeconds+' s'));assert.match(html,/id="map-encounter-actions"/);assert.match(html,/data-action="claim-map-battle" data-battle-id="battle-1">Choose commands/);assert.match(html,/data-action="auto-map-battle" data-battle-id="battle-1">Auto battle now/);assert.match(html,new RegExp('data-wait-seconds="'+waitSeconds+'"'));}
});
await check('banner rendering never chooses a timeout or schedules automatic play',async()=>{
  assert.match(renderMapEncounterPrompt({mode:'waiting',remainingSeconds:3.2,waitSeconds:60,battleId:'b'}),/Auto battle in 4 s/);assert.match(renderMapEncounterPrompt({mode:'waiting',remainingSeconds:-3,waitSeconds:15,battleId:'b'}),/Auto battle in 0 s/);assert.doesNotMatch(renderMapEncounterPrompt({mode:'waiting',remainingSeconds:12,waitSeconds:30,battleId:'b'}),/<script|setTimeout|onclick/);
});
await check('manual, automatic, and resolved banners are status-only and cannot restart a timer',async()=>{
  for(const[mode,text]of [['manual','You are in command'],['auto','Auto battle underway'],['resolved','Encounter complete']]){const html=renderMapEncounterPrompt({mode,battleId:'battle-1',remainingSeconds:30,waitSeconds:30});assert.ok(html.includes(text));assert.doesNotMatch(html,/<button|Auto battle in|map-encounter-countdown/);}
});
await check('invalid views stay absent and untrusted encounter identifiers are escaped',async()=>{
  for(const view of [undefined,null,{}, {mode:'waiting'}, {mode:'invalid',battleId:'b'}])assert.equal(renderMapEncounterPrompt(view),'');const html=renderMapEncounterPrompt({mode:'waiting',remainingSeconds:NaN,waitSeconds:Infinity,battleId:'"><script>bad</script>'});assert.match(html,/data-battle-id="&quot;&gt;&lt;script&gt;bad&lt;\/script&gt;"/);assert.match(html,/Auto battle in 0 s/);assert.doesNotMatch(html,/<script>|NaN|Infinity/);
});
console.log('\n'+checks+' encounter sound and prompt checks passed.');
