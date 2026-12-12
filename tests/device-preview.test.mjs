import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {mountDevicePreview} from '../dist/device-preview.mjs';
class Events{
  listeners=new Map();
  addEventListener(type,fn){if(!this.listeners.has(type))this.listeners.set(type,new Set());this.listeners.get(type).add(fn);}
  removeEventListener(type,fn){this.listeners.get(type)?.delete(fn);}
  emit(type,event={}){for(const fn of this.listeners.get(type)||[])fn(event);}
}
function bench({audio=false,audioState='running'}={}){
  const win=new Events(),doc=new Events(),frame=new Events(),messages=[],intervals=new Map();let next=0,now=0,documentFocused=true;
  const audioContexts=[];
  if(audio){
    const parameter=()=>({setValueAtTime(){},linearRampToValueAtTime(){},exponentialRampToValueAtTime(){}});
    win.AudioContext=class{
      constructor(){this.state=audioState;this.currentTime=0;this.destination={};this.oscillators=[];this.gains=[];this.resumeCalls=0;this.closeCalls=0;audioContexts.push(this);}
      resume(){this.resumeCalls++;this.state='running';return Promise.resolve();}
      close(){this.closeCalls++;this.state='closed';return Promise.resolve();}
      createOscillator(){const node={frequency:parameter(),starts:[],stops:[],disconnects:0,connect(){},start(time){this.starts.push(time);},stop(time){this.stops.push(time);},disconnect(){this.disconnects++;}};this.oscillators.push(node);return node;}
      createGain(){const node={gain:parameter(),disconnects:0,connect(){},disconnect(){this.disconnects++;}};this.gains.push(node);return node;}
    };
  }
  const node=(dataset={})=>{const classes=new Set();return {dataset,disabled:false,textContent:'',attributes:{},captures:[],releases:[],classList:{add:value=>classes.add(value),remove:value=>classes.delete(value),contains:value=>classes.has(value)},setAttribute(key,value){this.attributes[key]=value;},closest(selector){return selector==='button'?this:null;},focus(){doc.activeElement=this;},setPointerCapture(id){this.captures.push(id);},releasePointerCapture(id){this.releases.push(id);}};};
  const step=node({testSteps:'300'}),long=node({testSteps:'1200'}),auto=node({testWalk:'toggle'}),pad=node({deviceCommand:'up'}),pwr=node({boardButton:'power'}),boot=node({boardButton:'boot'});
  const slot={clientWidth:184,style:{setProperty(key,value){this[key]=value;}}};
  const nodes={'game-screen':frame,'screen-slot':slot,'walk-status':node(),'board-status':node(),'board-power':pwr,'board-boot':boot,'auto-walk':auto,'step-total':node(),'encounter-total':node(),'travel-status':node()};
  frame.contentWindow={postMessage(data,origin){messages.push({data,origin});}};
  Object.assign(win,{location:{origin:'https://test.example'},performance:{now:()=>now},setInterval(fn){const id=++next;intervals.set(id,fn);return id;},clearInterval(id){intervals.delete(id);}});
  Object.assign(doc,{visibilityState:'visible',hasFocus:()=>documentFocused,getElementById:id=>nodes[id],querySelectorAll:selector=>selector==='[data-test-steps]'?[step,long]:selector==='[data-device-command]'?[pad]:selector==='[data-board-button]'?[pwr,boot]:[]});
  const app=mountDevicePreview({window:win,document:doc});
  return {app,win,doc,frame,slot,nodes,step,long,auto,pad,pwr,boot,messages,intervals,audioContexts,
    status(data={},extra={}){win.emit('message',{origin:win.location.origin,source:frame.contentWindow,data:{type:'hearthwild:device-status',ready:true,totalSteps:300,tickets:2,travel:'north',...data},...extra});},
    alert(id,data={},extra={}){win.emit('message',{origin:win.location.origin,source:frame.contentWindow,data:{type:'hearthwild:encounter-alert',id,enabled:true,...data},...extra});},
    gesture(type='pointerdown',data={}){doc.emit(type,{isTrusted:true,...data});},
    advance(ms){now+=ms;},setDocumentFocus(value){documentFocused=value;},
    commands(){return messages.filter(message=>message.data.type==='hearthwild:device-command').map(message=>message.data.command);},
    press(target,data={}){doc.emit('pointerdown',{target,pointerId:1,button:0,isTrusted:true,preventDefault(){this.defaultPrevented=true;},...data});},
    release(data={},target=win){target.emit('pointerup',{pointerId:1,preventDefault(){},...data});},
    keyDown(key,target=doc.activeElement,extra={}){doc.emit('keydown',{key,target,isTrusted:true,defaultPrevented:false,preventDefault(){this.defaultPrevented=true;},...extra});},
    keyUp(key,extra={},target=win){target.emit('keyup',{key,preventDefault(){},...extra});},
    talkEnded(extra={}){win.emit('message',{origin:win.location.origin,source:frame.contentWindow,data:{type:'hearthwild:board-talk-ended'},...extra});},
    click(target){doc.emit('click',{target});},tick(){for(const fn of [...intervals.values()])fn();},walks(){return messages.filter(m=>m.data.type==='hearthwild:test-walk').map(m=>m.data.steps);}};
}
{
  const b=bench();assert.equal(b.slot.style['--screen-scale'],'0.5');assert.equal(b.step.disabled,true);
  b.status({}, {origin:'https://foreign.example'});b.status({}, {source:{}});assert.equal(b.step.disabled,true);b.click(b.step);assert.deepEqual(b.walks(),[]);
  b.status();assert.equal(b.step.disabled,false);assert.equal(b.nodes['step-total'].textContent,'300');assert.equal(b.nodes['travel-status'].textContent,'north');
  b.click(b.step);b.click(b.long);b.click({dataset:{testSteps:'999999'},closest(){return this;}});assert.deepEqual(b.walks(),[300,1200]);assert.ok(b.messages.every(m=>m.origin==='https://test.example'));
  b.app.destroy();console.log('✓ only the matching game frame enables bounded walking overrides');
}
{
  const b=bench();b.status();b.click(b.auto);assert.equal(b.intervals.size,1);b.tick();assert.deepEqual(b.walks(),[300]);
  b.status({ready:false});b.tick();b.tick();assert.deepEqual(b.walks(),[300]);assert.equal(b.auto.disabled,false,'A paused auto-walk can still be stopped');
  b.status();b.tick();assert.deepEqual(b.walks(),[300,300]);b.doc.visibilityState='hidden';b.doc.emit('visibilitychange');assert.equal(b.intervals.size,0);assert.equal(b.auto.attributes['aria-pressed'],'false');
  b.click(b.auto);assert.equal(b.intervals.size,0,'Hidden previews cannot accumulate pretend steps');b.app.destroy();console.log('✓ auto-walk pauses during encounters and stops on a hidden page');
}
{
  const b=bench();b.status();b.click(b.auto);b.app.destroy();const count=b.messages.length;b.tick();b.click(b.step);b.win.emit('message',{});b.frame.emit('load');assert.equal(b.messages.length,count);assert.equal(b.intervals.size,0);
  for(const target of [b.win,b.doc,b.frame])assert.ok([...target.listeners.values()].every(list=>list.size===0));
  console.log('✓ closing the preview removes timers and message/control listeners');
}
{
  const b=bench({audio:true});assert.equal(b.audioContexts.length,0);
  b.alert('before-unlock');b.status();b.click(b.step);assert.equal(b.audioContexts.length,0,'Messages and synthetic control clicks cannot create audio output.');
  b.gesture('pointerdown',{isTrusted:false});b.gesture('keydown',{isTrusted:false});assert.equal(b.audioContexts.length,0);
  b.gesture();assert.equal(b.audioContexts.length,1);assert.equal(b.audioContexts[0].oscillators.length,0,'A real pointer only unlocks, it does not chime.');
  b.alert('after-unlock');assert.equal(b.audioContexts[0].oscillators.length,3);b.alert('after-unlock');assert.equal(b.audioContexts[0].oscillators.length,3);
  b.alert('before-unlock');assert.equal(b.audioContexts[0].oscillators.length,3,'An old blocked encounter cannot make a delayed chime.');
  b.app.destroy();console.log('✓ real parent gestures unlock one bounded fallback chime per new encounter');
}
{
  const b=bench({audio:true,audioState:'suspended'});b.gesture('keydown');await Promise.resolve();await Promise.resolve();
  assert.equal(b.audioContexts.length,1);assert.equal(b.audioContexts[0].resumeCalls,1);b.alert('keyboard-unlocked');assert.equal(b.audioContexts[0].oscillators.length,3);
  b.app.destroy();console.log('✓ trusted parent keyboard input resumes the shared output context');
}
{
  const b=bench({audio:true});b.gesture();const context=b.audioContexts[0];
  b.alert('foreign-origin',{}, {origin:'https://foreign.example'});b.alert('foreign-frame',{}, {source:{}});b.alert('muted',{enabled:false});b.alert('missing-preference',{enabled:undefined});
  for(const id of ['', ' ', ' leading', 'trailing ', 'x'.repeat(161), 12, {}, null])b.alert(id);
  assert.equal(context.oscillators.length,0);assert.equal(b.step.disabled,true,'Sound messages cannot change normal host readiness.');
  const status=b.nodes['walk-status'].textContent;b.alert('same-game');assert.equal(context.oscillators.length,3);assert.equal(b.nodes['walk-status'].textContent,status);
  b.app.destroy();console.log('✓ fallback sound requires the exact game origin/source, explicit preference, and bounded ID');
}
{
  const b=bench({audio:true});b.gesture();b.alert('active');const context=b.audioContexts[0];b.app.destroy();b.app.destroy();
  assert.equal(context.closeCalls,1);for(const node of [...context.oscillators,...context.gains])assert.equal(node.disconnects,1);
  const count=context.oscillators.length;b.alert('after-destroy');b.gesture();assert.equal(context.oscillators.length,count);assert.equal(b.audioContexts.length,1);
  for(const target of [b.win,b.doc,b.frame])assert.ok([...target.listeners.values()].every(list=>list.size===0));
  console.log('✓ preview cleanup closes fallback audio and removes gesture/message listeners');
}
{
  const b=bench();assert.equal(b.pwr.disabled,true);assert.equal(b.boot.disabled,true);b.press(b.boot);assert.deepEqual(b.commands(),[]);
  b.status({ready:false,travel:'Meet your first slime'});assert.equal(b.pwr.disabled,false);assert.equal(b.boot.disabled,false);assert.equal(b.step.disabled,true);
  b.press(b.pwr);b.advance(100);b.release();assert.deepEqual(b.commands(),['more']);b.app.destroy();
  console.log('✓ board controls connect independently from walking and intro readiness');
}
{
  const b=bench();b.status();b.press(b.pwr);b.advance(799);b.release();b.click(b.pwr);b.release();assert.deepEqual(b.commands(),['more']);
  b.press(b.pwr);b.advance(800);b.release();b.click(b.pwr);assert.deepEqual(b.commands(),['more']);assert.equal(b.nodes['board-status'].textContent,'Long press reserved for hardware power');assert.equal(b.pwr.attributes['aria-pressed'],'false');
  assert.ok(!b.commands().some(command=>/power|shutdown|off/.test(command)));b.app.destroy();console.log('✓ a short PWR release requests More once while a long hold preserves hardware power');
}
{
  const b=bench();b.status();b.press(b.boot);assert.deepEqual(b.commands(),['talk-start']);assert.equal(b.boot.classList.contains('is-held'),true);assert.deepEqual(b.boot.captures,[1]);
  b.press(b.boot);b.press(b.pwr,{pointerId:2});b.advance(1400);b.release({pointerId:2});assert.deepEqual(b.commands(),['talk-start']);
  b.release();b.click(b.boot);b.release();assert.deepEqual(b.commands(),['talk-start','talk-stop']);assert.equal(b.boot.classList.contains('is-held'),false);assert.deepEqual(b.boot.releases,[1]);b.app.destroy();console.log('✓ BOOT starts on press and finishes once on an outside release without click duplicates');
}
{
  for(const type of ['pointercancel','lostpointercapture']){const b=bench();b.status();b.press(b.boot);b.win.emit(type,{pointerId:1});b.release();assert.deepEqual(b.commands(),['talk-start','talk-cancel']);assert.equal(b.boot.attributes['aria-pressed'],'false');b.app.destroy();}
  console.log('✓ pointer cancellation and lost capture cancel a held talk session');
}
{
  for(const reason of ['blur','pagehide','hidden']){const b=bench();b.status();b.press(b.boot);if(reason==='blur'){b.setDocumentFocus(false);b.win.emit('blur');}else if(reason==='hidden'){b.doc.visibilityState='hidden';b.doc.emit('visibilitychange');}else b.win.emit('pagehide');b.release();assert.deepEqual(b.commands(),['talk-start','talk-cancel']);b.app.destroy();}
  console.log('✓ actual focus loss, page exit, and hiding cancel BOOT recording safely');
}
{
  const b=bench();b.status();b.press(b.boot);b.doc.activeElement=b.frame;b.setDocumentFocus(true);b.win.emit('blur');assert.deepEqual(b.commands(),['talk-start']);assert.equal(b.boot.classList.contains('is-held'),true);
  b.talkEnded({origin:'https://foreign.example'});b.talkEnded({source:{}});assert.equal(b.boot.classList.contains('is-held'),true);
  b.talkEnded();assert.equal(b.boot.classList.contains('is-held'),false);b.release();assert.deepEqual(b.commands(),['talk-start']);b.app.destroy();console.log('✓ moving focus into the game keeps BOOT held until a validated child completion clears it');
}
{
  for(const key of [' ','Enter','Spacebar']){const b=bench();b.status();b.keyDown(key,b.boot);b.keyDown(key,b.boot,{repeat:true});b.keyDown(key,b.boot,{repeat:true});b.keyUp(key==='Enter'?' ':'Enter');assert.deepEqual(b.commands(),['talk-start']);b.keyUp(key);b.click(b.boot);assert.deepEqual(b.commands(),['talk-start','talk-stop']);b.app.destroy();}
  console.log('✓ Space and Enter hold BOOT with repeat guards and one matching key release');
}
{
  const b=bench();b.status();b.keyDown(' ',b.boot);b.doc.activeElement=b.frame;b.talkEnded();b.keyUp(' ');assert.deepEqual(b.commands(),['talk-start']);assert.equal(b.boot.attributes['aria-pressed'],'false');b.app.destroy();console.log('✓ child-handled keyboard release does not echo a second stop command');
}
{
  const b=bench();b.status();b.keyDown('Enter',b.pwr);b.advance(200);b.keyDown('Enter',b.pwr,{repeat:true});b.keyUp('Enter');b.click(b.pwr);assert.deepEqual(b.commands(),['more']);
  b.keyDown(' ',b.pwr);b.advance(900);b.keyUp(' ');assert.deepEqual(b.commands(),['more']);assert.equal(b.nodes['board-status'].textContent,'Long press reserved for hardware power');b.app.destroy();console.log('✓ keyboard PWR obeys the same short/long release policy');
}
{
  const b=bench();b.status();b.press(b.pwr);b.win.emit('pointercancel',{pointerId:1});b.release();b.press(b.boot,{button:2});b.click(b.boot);assert.deepEqual(b.commands(),[]);b.click(b.pad);assert.deepEqual(b.commands(),['up']);b.app.destroy();console.log('✓ cancelled PWR and non-primary BOOT presses cannot create commands; test pad still works');
}
{
  const b=bench();b.status();b.press(b.boot);b.app.destroy();b.app.destroy();assert.deepEqual(b.commands(),['talk-start','talk-cancel']);b.release();b.keyUp(' ');b.talkEnded();assert.deepEqual(b.commands(),['talk-start','talk-cancel']);for(const target of [b.win,b.doc,b.frame])assert.ok([...target.listeners.values()].every(list=>list.size===0));console.log('✓ cleanup cancels an active hold and removes every pointer, key, focus, and message listener');
}
{
  const html=readFileSync(new URL('../dist/handheld.html',import.meta.url),'utf8');assert.match(html,/data-board-button="power"[^>]*disabled><strong>PWR<\/strong><span>Tap: More · Hold: power/);assert.match(html,/data-board-button="boot"[^>]*disabled><strong>BOOT<\/strong><span>Hold to talk/);assert.match(html,/id="board-status"/);assert.match(html,/<details class="advanced-test-controls">/);assert.doesNotMatch(html,/<details class="advanced-test-controls" open/);for(const command of ['up','down','left','right','confirm','back','menu'])assert.match(html,new RegExp('data-device-command="'+command+'"'));console.log('✓ the host presents PWR/BOOT first and keeps the old test pad in collapsed advanced controls');
}
