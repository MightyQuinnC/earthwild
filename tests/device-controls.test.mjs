import assert from 'node:assert/strict';
import {isDevicePreview,mountDeviceControls} from '../dist/device-controls.mjs';

let checks=0;
function check(name,fn){fn();checks++;console.log('✓ '+name);}
class Events{
  constructor(){this.listeners=new Map();}
  addEventListener(type,fn){if(!this.listeners.has(type))this.listeners.set(type,new Set());this.listeners.get(type).add(fn);}
  removeEventListener(type,fn){this.listeners.get(type)?.delete(fn);}
  emit(type,event){for(const fn of this.listeners.get(type)||[])fn(event);}
  get listenerCount(){return [...this.listeners.values()].reduce((n,list)=>n+list.size,0);}
}
class Control{
  constructor(doc,{tag='button',id='',data={},className='',rect={},disabled=false,hidden=false,tabIndex=0,style={},type='text',options=[],selectedIndex=0,onClick,onChange,inMain=true,ancestorHidden=false}={}){
    Object.assign(this,{doc,tagName:tag.toUpperCase(),id,dataset:{...data},className,disabled,hidden,tabIndex,style,type,options:options.map(option=>typeof option==='string'?{value:option}:option),selectedIndex,onClick,onChange,inMain,ancestorHidden});
    this.value=this.options[selectedIndex]?.value||'';this.attrs=new Map();this.rect={left:0,top:0,width:20,height:20,...rect};this.clicks=0;this.changes=[];this.focuses=0;this.classList={contains:name=>this.className.split(/\s+/).includes(name)};
  }
  getAttribute(name){if(name==='class')return this.className;return this.attrs.get(name)??null;}
  hasAttribute(name){return this.attrs.has(name);}
  setAttribute(name,value){this.attrs.set(name,String(value));if(name==='data-device-focused')this.dataset.deviceFocused=String(value);}
  removeAttribute(name){this.attrs.delete(name);if(name==='data-device-focused')delete this.dataset.deviceFocused;}
  closest(selector){if(selector==='main')return this.inMain?this.doc.app:null;if(selector==='[hidden],[inert],[aria-hidden="true"]')return this.ancestorHidden?{}:null;return null;}
  getClientRects(){return this.hidden||this.style.display==='none'?[]:[this.rect];}
  getBoundingClientRect(){return this.rect;}
  focus(){this.focuses++;this.doc.activeElement=this;this.doc.emit('focusin',{target:this});}
  scrollIntoView(){}
  click(){this.clicks++;this.onClick?.();}
  dispatchEvent(event){event.target=this;this.changes.push(event);this.onChange?.(event);return true;}
}
function fixture({href='https://hearth.test/game/?device=waveshare',callbacks={}}={}){
  const doc=new Events();doc.app={items:[],querySelectorAll(){return this.items;}};doc.modal=null;doc.activeElement=null;doc.visibilityState='visible';
  doc.querySelector=()=>doc.modal?.open?doc.modal:null;doc.getElementById=id=>id==='app'?doc.app:[...doc.app.items,...(doc.modal?.items||[])].find(element=>element.id===id)||null;
  const win=new Events();win.location={href,origin:new URL(href).origin};win.sent=[];win.parent={postMessage:(data,targetOrigin)=>win.sent.push({data,targetOrigin})};win.getComputedStyle=element=>({display:'block',visibility:'visible',...element.style});win.Event=class{constructor(type,options){Object.assign(this,{type,...options});}};
  const calls={walk:[],back:0,menu:0,more:0,talkStart:0,talkStop:0,talkCancel:0,directions:[],confirm:0,ready:0,errors:[]};
  const controller=mountDeviceControls({window:win,document:doc,onWalk:steps=>calls.walk.push(steps),onBack:()=>calls.back++,onMenu:()=>calls.menu++,onMore:()=>calls.more++,onTalkStart:()=>calls.talkStart++,onTalkStop:()=>calls.talkStop++,onTalkCancel:()=>calls.talkCancel++,onDirection:direction=>{calls.directions.push(direction);return false;},onConfirm:()=>{calls.confirm++;return false;},onReady:()=>calls.ready++,onError:error=>calls.errors.push(error),...callbacks});
  return {win,doc,calls,controller,add(options={}){const element=new Control(doc,options);doc.app.items.push(element);return element;},modal(items){doc.modal={open:true,items,querySelectorAll(){return this.items;}};},message(data,{origin=win.location.origin,source=win.parent}={}){win.emit('message',{origin,source,data});},command(command){this.message({type:'hearthwild:device-command',command});},key(key,target=doc.activeElement,extra={}){const event={key,target,defaultPrevented:false,preventDefault(){this.defaultPrevented=true;},...extra};doc.emit('keydown',event);return event;}};
}

check('controls are opt-in and opaque or unrelated URLs do not mount a bridge',()=>{
  for(const href of ['https://hearth.test/game/','https://hearth.test/game/?device=other','file:///game.html?device=waveshare','hearthwild://app/?device=waveshare']){
    const f=fixture({href});assert.equal(isDevicePreview(f.win),false);assert.equal(f.controller.enabled,false);assert.equal(f.win.listenerCount,0);assert.equal(f.doc.listenerCount,0);assert.equal(f.controller.sendStatus({ready:true}),false);for(const command of ['menu','more','talk-start','talk-stop','talk-cancel'])f.command(command);assert.equal(f.calls.menu,0);assert.equal(f.calls.more,0);assert.equal(f.calls.talkStart,0);assert.equal(f.calls.talkStop,0);f.controller.destroy();f.controller.destroy();assert.equal(f.calls.talkCancel,0);
  }
});
check('only the exact parent origin and source may send commands, walking, or status requests',()=>{
  const f=fixture();for(const guard of [{origin:'https://evil.test'},{origin:'https://hearth.test.evil.test'},{source:{}},{source:f.win},{source:null}])for(const data of [{type:'hearthwild:device-command',command:'menu'},{type:'hearthwild:test-walk',steps:300},{type:'hearthwild:device-request-status'}])f.message(data,guard);
  assert.equal(f.calls.menu,0);assert.deepEqual(f.calls.walk,[]);assert.equal(f.calls.ready,0);f.command('menu');f.message({type:'hearthwild:device-request-status'});assert.equal(f.calls.menu,1);assert.equal(f.calls.ready,1);f.controller.destroy();
});
check('walking accepts only the two explicit simulator increments and ignores malformed messages',()=>{
  const f=fixture();for(const steps of [0,1,299,301,1199,1201,-300,50000,'300',null,NaN,Infinity,{},[]])f.message({type:'hearthwild:test-walk',steps});for(const data of [null,[],42,'menu',{type:'wrong',steps:300},{type:'hearthwild:device-command',command:'constructor'},{type:'hearthwild:device-command',command:{}}])f.message(data);
  assert.deepEqual(f.calls.walk,[]);f.message({type:'hearthwild:test-walk',steps:300});f.message({type:'hearthwild:test-walk',steps:1200});assert.deepEqual(f.calls.walk,[300,1200]);f.controller.destroy();
});
check('status uses an exact target origin, bounded plain data, and never creates a message echo',()=>{
  const f=fixture();assert.equal(f.controller.sendStatus({totalSteps:1234,tickets:4,travel:'North · 34 / 300',ready:false}),true);assert.deepEqual(f.win.sent[0],{targetOrigin:'https://hearth.test',data:{type:'hearthwild:device-status',totalSteps:1234,tickets:4,travel:'North · 34 / 300',ready:false}});f.message(f.win.sent[0].data);assert.equal(f.win.sent.length,1);
  f.controller.sendStatus({totalSteps:Infinity,tickets:-1,travel:'x'.repeat(500),ready:'true'});const last=f.win.sent.at(-1).data;assert.equal(last.totalSteps,0);assert.equal(last.tickets,0);assert.equal(last.travel.length,160);assert.equal(last.ready,false);f.controller.destroy();
});
check('directions navigate by geometry and fallback order while skipping unavailable controls',()=>{
  const f=fixture(),left=f.add({id:'left',rect:{left:0,top:0}}),right=f.add({id:'right',rect:{left:50,top:0}}),below=f.add({id:'below',rect:{left:0,top:50}});
  f.add({id:'disabled',disabled:true,rect:{left:25,top:0}});f.add({id:'hidden',hidden:true});f.add({id:'css-hidden',style:{visibility:'hidden'}});f.add({id:'inert',ancestorHidden:true});f.add({id:'unfocusable',tabIndex:-1});left.focus();f.command('right');assert.equal(f.doc.activeElement,right);assert.equal(right.getAttribute('data-device-focused'),'true');f.command('down');assert.equal(f.doc.activeElement,below);f.command('up');assert.equal(f.doc.activeElement,left);
  for(const element of [left,right,below])element.rect={left:0,top:0,width:20,height:20};f.command('right');assert.equal(f.doc.activeElement,right);f.command('left');assert.equal(f.doc.activeElement,left);f.controller.destroy();assert.equal(left.getAttribute('data-device-focused'),null);
});
check('an open modal owns all controls and suppresses underlying game direction and confirm callbacks',()=>{
  const f=fixture(),underlying=f.add({className:'primary'}),close=new Control(f.doc,{data:{action:'close-modal'}}),choice=new Control(f.doc,{className:'primary'});f.modal([close,choice]);underlying.focus();f.command('confirm');assert.equal(choice.clicks,1);assert.equal(underlying.clicks,0);assert.equal(f.calls.confirm,0);f.command('right');assert.equal(f.doc.activeElement,close);assert.deepEqual(f.calls.directions,[]);f.controller.destroy();
});
check('external pad commands advance from remembered focus after the parent blurs the iframe',()=>{
  const f=fixture(),home=new Control(f.doc,{data:{action:'tab',tab:'companions'},rect:{left:0,top:0}}),map=new Control(f.doc,{data:{action:'tab',tab:'trail'},rect:{left:50,top:0}}),body={tagName:'BODY'};f.modal([home,map]);f.doc.activeElement=body;
  f.command('down');assert.equal(f.doc.activeElement,home,'The first command establishes focus');f.doc.activeElement=body;f.command('right');assert.equal(f.doc.activeElement,map,'The next command must advance despite parent focus');assert.equal(map.getAttribute('data-device-focused'),'true');f.doc.activeElement=body;f.command('left');assert.equal(f.doc.activeElement,home);f.controller.destroy();
});
check('a hidden modal does not trap focus or suppress the actual game controls',()=>{
  let directions=0;const f=fixture({callbacks:{onDirection:()=>{directions++;return true;}}});f.add();f.modal([]);f.doc.modal.hidden=true;f.command('up');assert.equal(directions,1);f.controller.destroy();
});
check('game callbacks consume default controls without preventing explicit focused button confirmation',()=>{
  let directions=0,confirm=0;const f=fixture({callbacks:{onDirection:direction=>{assert.equal(direction,'north');directions++;return true;},onConfirm:()=>{confirm++;return true;}}}),button=f.add();f.command('up');assert.equal(directions,1);assert.equal(button.focuses,0);f.command('confirm');assert.equal(confirm,1);assert.equal(button.clicks,0);button.focus();f.command('confirm');assert.equal(confirm,1);assert.equal(button.clicks,1);f.controller.destroy();
});
check('select arrows change one enabled option and restore focus after a bubbling change rerenders the select',()=>{
  const f=fixture(),options=['attack',{value:'disabled',disabled:true},'focus','guard'];let changes=0;
  function move(index=0){return new Control(f.doc,{tag:'select',data:{actor:'m1'},className:'select move-select',options,selectedIndex:index,onChange:event=>{assert.equal(event.bubbles,true);changes++;const replacement=move(event.target.selectedIndex);f.doc.app.items=[replacement,target,round];f.doc.activeElement=null;}});}
  const original=move(),target=new Control(f.doc,{tag:'select',data:{actor:'m1'},className:'select target-select',options:['foe1']}),round=f.add({id:'round'});f.doc.app.items=[original,target,round];original.focus();f.command('down');let selected=f.doc.activeElement;assert.notEqual(selected,original);assert.equal(selected.className,'select move-select');assert.equal(selected.value,'focus');assert.equal(selected.getAttribute('data-device-focused'),'true');assert.equal(original.getAttribute('data-device-focused'),null);f.doc.activeElement={tagName:'BODY'};f.command('down');selected=f.doc.activeElement;assert.equal(selected.value,'guard');assert.equal(changes,2);f.command('confirm');assert.equal(round.clicks,0);assert.equal(selected.clicks,0);f.controller.destroy();
});
check('keyboard commands preserve text editing, consume game keys, and avoid repeated confirmations',()=>{
  const f=fixture(),input=f.add({tag:'input',id:'name'}),button=f.add({id:'button'});input.focus();for(const key of ['ArrowLeft','ArrowDown','Enter'])assert.equal(f.key(key).defaultPrevented,false);assert.equal(input.value,'');assert.equal(button.clicks,0);assert.equal(f.key('Escape').defaultPrevented,true);assert.equal(f.calls.back,1);
  button.focus();assert.equal(f.key('Enter').defaultPrevented,true);assert.equal(button.clicks,1);f.key('Enter',button,{repeat:true});assert.equal(button.clicks,1);assert.equal(f.key('ArrowDown',button,{ctrlKey:true}).defaultPrevented,false);f.key('Escape',button,{isComposing:true});assert.equal(f.calls.back,1);f.controller.destroy();
});
check('Back and Menu work without a walking-ready status and cleanup removes every listener',()=>{
  const f=fixture(),button=f.add();f.controller.sendStatus({ready:false});f.command('back');f.command('menu');assert.equal(f.calls.back,1);assert.equal(f.calls.menu,1);f.command('right');assert.equal(button.getAttribute('data-device-focused'),'true');f.doc.emit('pointerdown',{});assert.equal(button.getAttribute('data-device-focused'),null);f.controller.destroy();f.controller.destroy();assert.equal(f.win.listenerCount,0);assert.equal(f.doc.listenerCount,0);f.command('menu');f.message({type:'hearthwild:test-walk',steps:300});f.key('Escape');assert.equal(f.calls.menu,1);assert.equal(f.calls.back,1);assert.deepEqual(f.calls.walk,[]);assert.equal(f.controller.sendStatus({ready:true}),false);
});
check('a closed parent or callback error is reported once without breaking cleanup',()=>{
  const errors=[],f=fixture({callbacks:{onDirection:()=>{throw new Error('direction failed');},onError:error=>errors.push(error.message)}});const button=f.add();f.command('up');assert.equal(f.doc.activeElement,button);assert.deepEqual(errors,['direction failed']);f.win.parent.postMessage=()=>{throw new Error('parent closed');};assert.equal(f.controller.sendStatus({ready:true}),false);assert.deepEqual(errors,['direction failed','parent closed']);f.controller.destroy();
});

check('More has a distinct callback and older integrations may fall back to Menu',()=>{
  const f=fixture();f.command('more');assert.equal(f.calls.more,1);assert.equal(f.calls.menu,0);f.command('menu');assert.equal(f.calls.menu,1);assert.equal(f.calls.more,1);f.controller.destroy();
  const old=fixture({callbacks:{onMore:undefined}});old.command('more');assert.equal(old.calls.menu,1);assert.equal(old.calls.more,0);old.controller.destroy();
});
check('hold-to-talk starts once, stops once, and ignores unmatched or late release messages',()=>{
  const f=fixture();for(const command of ['talk-stop','talk-cancel'])f.command(command);assert.equal(f.calls.talkStop,0);assert.equal(f.calls.talkCancel,0);
  f.command('talk-start');f.command('talk-start');assert.equal(f.calls.talkStart,1);f.command('talk-stop');f.command('talk-stop');f.command('talk-cancel');assert.equal(f.calls.talkStop,1);assert.equal(f.calls.talkCancel,0);
  f.command('talk-start');f.command('talk-cancel');f.command('talk-cancel');f.command('talk-stop');assert.equal(f.calls.talkStart,2);assert.equal(f.calls.talkStop,1);assert.equal(f.calls.talkCancel,1);
  f.command('talk-start');f.command('talk-stop');assert.equal(f.calls.talkStart,3);assert.equal(f.calls.talkStop,2);f.controller.destroy();assert.equal(f.calls.talkCancel,1);
});
check('new button commands require the same exact parent origin and source as the existing bridge',()=>{
  const f=fixture(),guards=[{origin:'https://evil.test'},{origin:'https://hearth.test.evil.test'},{source:{}},{source:f.win},{source:null}];
  for(const guard of guards)for(const command of ['more','talk-start','talk-stop','talk-cancel'])f.message({type:'hearthwild:device-command',command},guard);
  assert.equal(f.calls.more,0);assert.equal(f.calls.talkStart,0);assert.equal(f.calls.talkStop,0);assert.equal(f.calls.talkCancel,0);
  f.command('talk-start');for(const guard of guards)for(const command of ['talk-stop','talk-cancel'])f.message({type:'hearthwild:device-command',command},guard);
  assert.equal(f.calls.talkStart,1);assert.equal(f.calls.talkStop,0);assert.equal(f.calls.talkCancel,0);f.command('talk-stop');assert.equal(f.calls.talkStop,1);f.controller.destroy();
});
check('hidden, blur, pagehide, and destroy each cancel a held talk exactly once',()=>{
  for(const lifecycle of ['hidden','blur','pagehide','destroy']){
    const f=fixture();f.command('talk-start');assert.equal(f.calls.talkStart,1);
    if(lifecycle==='hidden'){f.doc.visibilityState='hidden';f.doc.emit('visibilitychange',{});}
    else if(lifecycle==='destroy')f.controller.destroy();
    else f.win.emit(lifecycle,{});
    assert.equal(f.calls.talkCancel,1,lifecycle+' must cancel the held recording');f.doc.visibilityState='hidden';f.doc.emit('visibilitychange',{});f.win.emit('blur',{});f.win.emit('pagehide',{});f.command('talk-cancel');f.command('talk-stop');f.controller.destroy();f.controller.destroy();
    assert.equal(f.calls.talkCancel,1);assert.equal(f.calls.talkStop,0);assert.equal(f.win.listenerCount,0);assert.equal(f.doc.listenerCount,0);
  }
});
check('hidden documents reject new holds and becoming visible permits a fresh explicit press',()=>{
  const f=fixture();f.doc.visibilityState='hidden';f.doc.emit('visibilitychange',{});f.command('talk-start');f.command('talk-stop');assert.equal(f.calls.talkStart,0);assert.equal(f.calls.talkStop,0);assert.equal(f.calls.talkCancel,0);
  f.doc.visibilityState='visible';f.doc.emit('visibilitychange',{});assert.equal(f.calls.talkStart,0);f.command('talk-start');f.doc.emit('visibilitychange',{});assert.equal(f.calls.talkCancel,0);f.command('talk-stop');assert.equal(f.calls.talkStart,1);assert.equal(f.calls.talkStop,1);f.controller.destroy();
});
check('talk callback failures remain bounded and cancellation still removes all listeners',()=>{
  const errors=[],f=fixture({callbacks:{onTalkStart:()=>{throw new Error('start failed');},onTalkStop:()=>{throw new Error('stop failed');},onTalkCancel:()=>{throw new Error('cancel failed');},onMore:()=>{throw new Error('more failed');},onError:error=>errors.push(error.message)}});
  f.command('talk-start');f.command('talk-start');f.command('talk-stop');f.command('talk-stop');f.command('more');assert.deepEqual(errors,['start failed','stop failed','more failed']);f.command('talk-start');f.controller.destroy();f.controller.destroy();assert.deepEqual(errors,['start failed','stop failed','more failed','start failed','cancel failed']);assert.equal(f.win.listenerCount,0);assert.equal(f.doc.listenerCount,0);
});
check('a child Space or Enter release finishes the held session without confirming another control',()=>{
  const f=fixture(),button=f.add();button.focus();
  for(const [key,extra]of [['Enter',{}],[' ',{}],['Spacebar',{}],['Unidentified',{code:'Space'}]]){
    const before=f.calls.talkStop;f.command('talk-start');assert.equal(f.key(key,button,extra).defaultPrevented,true);assert.equal(button.clicks,0);assert.equal(f.calls.confirm,0);
    assert.equal(f.key(key,button,{...extra,repeat:true}).defaultPrevented,true);let prevented=false;const release={key,...extra,preventDefault(){prevented=true;}};f.doc.emit('keyup',release);assert.equal(prevented,true);assert.equal(f.calls.talkStop,before+1);f.doc.emit('keyup',release);f.command('talk-stop');assert.equal(f.calls.talkStop,before+1);
  }
  f.command('talk-start');f.doc.emit('keyup',{key:'ArrowUp',preventDefault(){throw new Error('Unrelated keyup was consumed');}});assert.equal(f.calls.talkStop,4);f.command('talk-cancel');f.controller.destroy();
  const inputFixture=fixture(),input=inputFixture.add({tag:'input'});input.focus();assert.equal(inputFixture.key('Enter').defaultPrevented,false);inputFixture.doc.emit('keyup',{key:'Enter',preventDefault(){throw new Error('Unmatched release was consumed');}});assert.equal(inputFixture.calls.talkStop,0);inputFixture.controller.destroy();
});
check('child blur preserves a hold inside the parent board but cancels actual focus loss safely',()=>{
  const f=fixture();let parentFocused=true;f.win.parent.document={hasFocus:()=>parentFocused};f.command('talk-start');f.win.emit('blur',{});assert.equal(f.calls.talkCancel,0);f.command('talk-stop');assert.equal(f.calls.talkStop,1);
  f.command('talk-start');parentFocused=false;f.win.emit('blur',{});assert.equal(f.calls.talkCancel,1);f.command('talk-stop');assert.equal(f.calls.talkStop,1);
  parentFocused=true;f.command('talk-start');f.doc.visibilityState='hidden';f.win.emit('blur',{});assert.equal(f.calls.talkCancel,2);f.controller.destroy();
  const inaccessible=fixture();Object.defineProperty(inaccessible.win.parent,'document',{get(){throw new Error('Cross-origin parent document');}});inaccessible.command('talk-start');inaccessible.win.emit('blur',{});assert.equal(inaccessible.calls.talkCancel,1);inaccessible.controller.destroy();
});
check('every accepted stop or cancellation notifies only the exact parent once without an echo',()=>{
  const f=fixture();f.command('talk-stop');f.command('talk-cancel');assert.deepEqual(f.win.sent,[]);
  f.command('talk-start');f.command('talk-stop');f.command('talk-stop');assert.deepEqual(f.win.sent,[{data:{type:'hearthwild:board-talk-ended'},targetOrigin:'https://hearth.test'}]);
  f.message(f.win.sent[0].data);assert.equal(f.win.sent.length,1);f.command('talk-start');f.command('talk-cancel');assert.equal(f.win.sent.length,2);f.command('talk-start');f.controller.destroy();assert.equal(f.win.sent.length,3);f.controller.destroy();assert.equal(f.win.sent.length,3);
  const failed=fixture({callbacks:{onTalkStop:()=>{throw new Error('stop failed');}}});failed.command('talk-start');failed.command('talk-stop');assert.equal(failed.calls.errors.length,1);assert.deepEqual(failed.win.sent,[{data:{type:'hearthwild:board-talk-ended'},targetOrigin:'https://hearth.test'}]);failed.controller.destroy();
});

console.log('\n'+checks+' device control checks passed. Browser helper only; no physical device claim.');
