// Phone chrome only: the unchanged game lives in the shared native Wasm module.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import vm from 'node:vm';
const html=readFileSync(new URL('../web/phone.html',import.meta.url),'utf8');
const source=html.match(/<script id="phone-shell">([\s\S]*?)<\/script>/)[1];
const manifest=JSON.parse(readFileSync(new URL('../web/phone.webmanifest',import.meta.url),'utf8'));
assert.equal(manifest.start_url,'/play');assert.equal(manifest.scope,'/');
assert(!/localStorage|setItem|removeItem|register\(|\.unregister\(/.test(source));
assert(!/D.pad|BOOT|PWR|physical|bezel/i.test(html));
assert(html.includes('safe-area-inset-top')&&html.includes('safe-area-inset-bottom'));
assert(html.includes('@@EARTHWILD_BUILD@@')&&html.includes('@@EARTHWILD_VERSION@@'));
assert(html.includes('does not count your steps while your phone is locked'));
class Element {
 constructor(id){this.id=id;this.handlers=new Map();this.style={};this.dataset={};this.hidden=false;this.disabled=false;this.open=false;this.textContent='';this.attrs={};this.classes=new Set();this.classList={add:k=>this.classes.add(k),remove:k=>this.classes.delete(k),toggle:(k,on)=>on?this.classes.add(k):this.classes.delete(k)};}
 addEventListener(event,callback){const entries=this.handlers.get(event)||[];entries.push(callback);this.handlers.set(event,entries);}
 fire(event,values={}){for(const cb of this.handlers.get(event)||[])cb({preventDefault(){},...values});}
 setAttribute(k,v){this.attrs[k]=v;}
 getBoundingClientRect(){return this.id==='stage'?{left:0,top:0,width:340,height:420}:{left:10,top:20,width:184,height:224};}
 setPointerCapture(){} releasePointerCapture(){} focus(){this.focused=true;}
 showModal(){this.open=true;}close(){this.open=false;this.fire('close');}
}
function fixture(speech=true){
 const ids=[...html.matchAll(/id="([^\"]+)"/g)].map(m=>m[1]),elements=new Map(ids.map(id=>[id,new Element(id)]));
 const intents=Array.from({length:6},(_,i)=>{const e=new Element('phrase'+i);e.dataset.intent=String(i+1);return e;});
 const close=['phrases','options'].map(id=>{const e=new Element('close-'+id);e.dataset.close=id;return e;});
 const document=new Element('document');document.hidden=false;document.getElementById=id=>elements.get(id);document.querySelectorAll=q=>q==='[data-intent]'?intents:q==='[data-close]'?close:[];document.createElement=tag=>new Element(tag);document.body={appendChild:script=>{document.script=script;}};
 const scope=new Element('window');Object.assign(scope,{document,Math,Number,console});scope.window=scope;
 const sessions=[];class Speech {constructor(){sessions.push(this);}start(){this.started=true;}stop(){this.stopped=true;}abort(){this.aborted=true;}}
 if(speech)scope.SpeechRecognition=Speech;
 vm.runInNewContext(source,scope);
 const calls=[];Object.assign(scope.Module,{_earthwild_pointer:(...v)=>calls.push(['pointer',...v]),_earthwild_listening:v=>calls.push(['listening',v]),_earthwild_talk:v=>calls.push(['talk',v]),_earthwild_power:()=>{calls.push(['power']);scope.earthwildScreen(elements.get('sleep').textContent==='Wake');},_earthwild_test_steps:v=>calls.push(['steps',v]),_earthwild_visible:v=>calls.push(['visible',v])});
 return {scope,document,e:id=>elements.get(id),intents,close,calls,sessions};
}
{
 const f=fixture();f.scope.Module.onRuntimeInitialized();f.e('sleep').onclick();assert.equal(f.e('sleep').textContent,'Wake');
 const before=f.calls.filter(v=>v[0]==='pointer').length;
 f.e('game').fire('pointerdown',{pointerId:77,clientX:102,clientY:132});
 f.e('game').fire('pointermove',{pointerId:77,clientX:140,clientY:180});
 f.e('game').fire('pointerup',{pointerId:77,clientX:140,clientY:180});
 assert.equal(f.e('sleep').textContent,'Sleep');assert.equal(f.calls.filter(v=>v[0]==='pointer').length,before,'wake tap cannot press or swipe through');
 f.e('game').fire('pointerdown',{pointerId:78,clientX:102,clientY:132});f.e('game').fire('pointerup',{pointerId:78,clientX:102,clientY:132});assert.equal(f.calls.filter(v=>v[0]==='pointer').length,before+2);
}

{
 const f=fixture();assert(f.document.script.src.includes('/earthwild.js?build=@@EARTHWILD_BUILD@@'));
 assert(!f.sessions.length);assert.equal(f.e('screen').style.width,'340px');
 f.scope.Module.onRuntimeInitialized();assert.equal(f.e('loading').hidden,true);
 assert.equal(f.e('sleep').textContent,'Sleep');
 f.e('talk').onclick();assert(f.e('phrases').open);assert.equal(f.sessions.length,0,'Talk never requests the microphone');
 f.intents[1].onclick();assert(f.calls.some(v=>v[0]==='talk'&&v[1]===2));assert(!f.e('phrases').open);
 f.e('game').fire('pointerdown',{pointerId:1,clientX:102,clientY:132});
 f.e('game').fire('pointerdown',{pointerId:2,clientX:10,clientY:20});
 f.e('game').fire('pointerup',{pointerId:2,clientX:10,clientY:20});
 assert.deepEqual(f.calls.filter(v=>v[0]==='pointer'),[['pointer',184,224,1]]);
 f.e('game').fire('pointerup',{pointerId:1,clientX:102,clientY:132});
 assert.deepEqual(f.calls.filter(v=>v[0]==='pointer').at(-1),['pointer',184,224,0]);
 f.e('game').fire('pointerdown',{pointerId:3,clientX:102,clientY:132});f.scope.fire('blur');
 assert.deepEqual(f.calls.filter(v=>v[0]==='pointer').at(-1),['pointer',0,0,-1]);
 f.e('sleep').onclick();assert.equal(f.e('sleep').textContent,'Wake');assert(f.e('asleep').hidden===false);assert(f.e('talk').disabled&&f.e('walk300').disabled);
 const steps=f.calls.filter(v=>v[0]==='steps').length;f.e('walk300').onclick();assert.equal(f.calls.filter(v=>v[0]==='steps').length,steps);
 f.e('sleep').onclick();f.e('more').onclick();assert(f.e('options').open);
 f.e('walk300').onclick();assert(!f.e('options').open,'test steps reveal the encounter immediately');f.e('more').onclick();f.e('walk1200').onclick();assert(!f.e('options').open,'both walking overrides close More');assert.deepEqual(f.calls.filter(v=>v[0]==='steps'),[['steps',300],['steps',1200]]);
 f.scope.earthwildBirthdayCapture(true);assert(f.e('sleep').disabled&&f.e('talk').disabled&&f.e('more').disabled&&f.e('walk300').disabled);
 const beforeCapture=f.calls.length;f.e('walk300').onclick();f.e('sleep').onclick();f.e('talk').onclick();f.e('more').onclick();assert.equal(f.calls.length,beforeCapture,'capture never claims ignored input');
 f.scope.earthwildBirthdayCapture(false);assert(!f.e('sleep').disabled&&!f.e('more').disabled);
 f.document.hidden=true;f.document.fire('visibilitychange');assert.deepEqual(f.calls.at(-1),['visible',0]);
 f.document.hidden=false;f.document.fire('visibilitychange');assert.deepEqual(f.calls.at(-1),['visible',1]);
 f.scope.Module.onAbort();assert(f.e('loading').hidden===false&&f.e('sleep').disabled);assert.match(f.e('notice').textContent,/preserved/);
}
{
 const f=fixture();f.scope.Module.onRuntimeInitialized();f.e('talk').onclick();
 f.e('microphone').fire('pointerdown',{pointerId:1});assert.equal(f.sessions.length,1);assert(f.sessions[0].started);
 f.e('microphone').fire('pointerup');f.sessions[0].onresult({results:[[{transcript:'Are you hungry?'}]]});
 assert.deepEqual(f.calls.filter(v=>v[0]==='talk'),[['talk',2]]);assert(!f.e('phrases').open);
 f.e('talk').onclick();f.e('microphone').fire('pointerdown',{pointerId:2});const abandoned=f.sessions[1];f.scope.fire('blur');
 abandoned.onresult({results:[[{transcript:'walk'}]]});assert.equal(f.calls.filter(v=>v[0]==='talk').length,1,'late abandoned speech cannot act');
 f.e('microphone').fire('keydown',{key:' ',repeat:false});const denied=f.sessions[2];denied.onerror({error:'not-allowed'});f.e('microphone').fire('keyup',{key:' '});denied.onend();
 assert.match(f.e('notice').textContent,/not granted/);assert(f.e('notice').classes.has('error'));
}
{
 const f=fixture(false);f.scope.Module.onRuntimeInitialized();f.e('talk').onclick();assert(f.e('microphone').hidden);f.intents[0].onclick();assert.deepEqual(f.calls.filter(v=>v[0]==='talk'),[['talk',1]]);
 f.document.script.onerror();assert(f.e('loading').hidden===false);assert.match(f.e('loading-text').textContent,/Connection interrupted/);
}
console.log('PASS phone shell: responsive fit, native pointer scaling/multitouch/cancel, Sleep/Wake, optional overrides, explicit-only microphone, phrase fallback, permission errors, stale speech guards, visibility and load failures; shared saves untouched');
