import assert from 'node:assert/strict';
import {createPetVoice} from '../dist/pet-voice.mjs';
function voice(){
  const instances=[],heard=[],statuses=[],timers=new Map();let next=0;
  class Recognition{constructor(){this.starts=0;this.aborts=0;instances.push(this);}start(){this.starts++;}abort(){this.aborts++;}}
  const controller=createPetVoice({window:{SpeechRecognition:Recognition,isSecureContext:true},onTranscript:text=>heard.push(text),onStatus:s=>statuses.push(s),setTimeout:fn=>{const id=++next;timers.set(id,fn);return id;},clearTimeout:id=>timers.delete(id)});
  const result=(text,isFinal=true)=>({resultIndex:0,results:[Object.assign([{transcript:text}],{isFinal})]});
  return {controller,instances,heard,statuses,timers,result};
}
{
  const b=voice();assert.equal(b.controller.supported,true);assert.equal(b.instances.length,0,'Opening the game must not request microphone access');b.controller.start();const r=b.instances[0];assert.equal(r.starts,1);assert.equal(r.continuous,false);assert.equal(r.interimResults,false);assert.equal(r.lang,'en-US');
  const deliver=r.onresult;r.onresult(b.result('Want to go on a WALK?',false));assert.deepEqual(b.heard,[]);deliver(b.result('Want to go on a WALK?'));deliver(b.result('Are you HUNGRY?'));assert.deepEqual(b.heard,['Want to go on a WALK?']);assert.equal(r.aborts,1);assert.equal(b.timers.size,0);assert.equal(b.controller.status.listening,false);
  console.log('✓ microphone access starts only on request and one final transcript is delivered once');
}
{
  const b=voice();b.controller.start();const old=b.instances[0].onresult;b.controller.stop();old(b.result('WALK'));assert.deepEqual(b.heard,[]);assert.equal(b.controller.status.listening,false);
  b.controller.start();const r=b.instances[1],late=r.onresult;r.onerror({error:'not-allowed'});late(b.result('HUNGRY'));assert.deepEqual(b.heard,[]);assert.match(b.controller.status.message,/not granted/);assert.equal(b.instances.length,2,'Permission denial cannot restart recognition');
  b.controller.start();const deadline=[...b.timers.values()][0];deadline();assert.equal(b.controller.status.listening,false);assert.equal(b.timers.size,0);b.controller.destroy();console.log('✓ cancellation, denial, and time limits prevent late replies and automatic restarts');
}
{
  const b=voice();b.controller.start();b.instances[0].onresult(b.result('x'.repeat(121)));assert.deepEqual(b.heard,[]);assert.match(b.controller.status.message,/120/);
  b.controller.start();b.instances[1].onerror({error:'network'});assert.match(b.controller.status.message,/type or tap/);assert.equal(b.controller.status.listening,false);
  const unsupported=createPetVoice({window:{}});assert.equal(unsupported.supported,false);assert.equal(unsupported.start(),false);unsupported.destroy();
  let attempts=0;const broken=createPetVoice({window:{SpeechRecognition:class{constructor(){attempts++;throw new Error('Unavailable');}},isSecureContext:true}});assert.equal(broken.start(),false);assert.equal(attempts,1);assert.equal(broken.status.listening,false);broken.destroy();
  console.log('✓ unsupported, failed, or oversized speech stays recoverable through text and phrase buttons');
}
