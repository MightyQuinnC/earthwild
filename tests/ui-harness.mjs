/** Minimal DOM/storage harness shared by application integration checks.
 * It exercises registered handlers and persistence, not browser layout or iPhone APIs.
 */
import assert from 'node:assert/strict';
import {createGame,ROLE_KITS,SPECIES,reduceGame} from '../dist/engine.mjs';

const SAVE_KEY='hearthwild-pocket-v1';
const DEVICE_SAVE_KEY='hearthwild-device-test-v1';
const originalGlobals=new Map(['window','document','navigator','localStorage','setInterval','clearInterval','setTimeout','clearTimeout'].map(k=>[k,Object.getOwnPropertyDescriptor(globalThis,k)]));
const originalDateNow=Date.now;
let moduleCount=0;
const decode=s=>String(s).replace(/&quot;/g,'"').replace(/&#39;/g,"'").replace(/&lt;/g,'<').replace(/&gt;/g,'>').replace(/&amp;/g,'&');
const textOnly=s=>decode(String(s).replace(/<[^>]*>/g,' ')).replace(/\s+/g,' ').trim();
function attrs(raw){const out={};for(const m of raw.matchAll(/([:\w-]+)(?:="([^"]*)")?/g))out[m[1]]=decode(m[2]??'');return out;}
function dataFrom(a){return Object.fromEntries(Object.entries(a).filter(([k])=>k.startsWith('data-')).map(([k,v])=>[k.slice(5).replace(/-([a-z])/g,(_,c)=>c.toUpperCase()),v]));}
class FakeElement{
  constructor(owner,id='',attributes={}){this.owner=owner;this.ownerDocument=owner;this.parentRoot=null;this.tagName='';this.id=id;this.attributes=attributes;this.dataset=dataFrom(attributes);this.disabled=Object.hasOwn(attributes,'disabled');this.className=attributes.class||'';this.value=attributes.value||'';this.checked=Object.hasOwn(attributes,'checked');this.open=false;this.listeners=new Map();this._html='';this.textContent='';this.files=[];this.revision=0;this.classList={contains:c=>this.className.split(/\s+/).includes(c),add:c=>{this.className+=' '+c;},remove:c=>{this.className=this.className.split(/\s+/).filter(x=>x!==c).join(' ');}};}
  set innerHTML(value){this._html=String(value);this.revision++;if(this.owner.elements.get(this.id)===this)this.owner.dynamic.clear();else for(const[key,el]of this.owner.dynamic)if(this.contains(el)&&el!==this)this.owner.dynamic.delete(key);}
  get innerHTML(){return this._html;}
  addEventListener(name,fn){if(!this.listeners.has(name))this.listeners.set(name,[]);this.listeners.get(name).push(fn);}
  removeEventListener(name,fn){this.listeners.set(name,(this.listeners.get(name)||[]).filter(x=>x!==fn));}
  closest(selector){if(selector==='button')return this.tagName==='button'?this:null;const m=selector.match(/^\[([^=\]]+)\]$/);return m&&Object.hasOwn(this.attributes,m[1])?this:null;}
  contains(element){for(let node=element;node;node=node.parentRoot)if(node===this)return true;return false;}
  focus(){}
  showModal(){this.open=true;}
  close(){this.open=false;for(const fn of this.listeners.get('close')||[])fn({target:this});}
  querySelector(selector){const m=selector.match(/^\[([^=\]]+)="([^"]+)"\]$/);return m?this.owner.buttons(this).find(el=>el.attributes[m[1]]===m[2])||null:null;}
  click(){for(const fn of this.listeners.get('click')||[])fn({target:this});}
}
class FakeDocument{
  constructor(){this.dynamic=new Map();this.listeners=new Map();this.visibilityState='visible';this.elements=new Map(['app','modal','toast','import-save'].map(id=>[id,new FakeElement(this,id)]));}
  addEventListener(name,fn){if(!this.listeners.has(name))this.listeners.set(name,[]);this.listeners.get(name).push(fn);}
  removeEventListener(name,fn){this.listeners.set(name,(this.listeners.get(name)||[]).filter(x=>x!==fn));}
  getElementById(id){if(this.elements.has(id))return this.elements.get(id);if(this.dynamic.has(id))return this.dynamic.get(id);for(const root of [...this.elements.values(),...this.dynamic.values()]){for(const m of root.innerHTML.matchAll(/<([a-z][\w:-]*)\b([^>]*)>/gi)){const a=attrs(m[2]);if(a.id!==id)continue;const el=new FakeElement(this,id,a),end=root.innerHTML.indexOf('</'+m[1]+'>',m.index+m[0].length);el.tagName=m[1].toLowerCase();el.parentRoot=root;el._html=end<0?'':root.innerHTML.slice(m.index+m[0].length,end);if(el.tagName==='select'){const options=[...el.innerHTML.matchAll(/<option\b([^>]*)>/g)].map(x=>attrs(x[1]));el.value=(options.find(x=>Object.hasOwn(x,'selected'))||options[0]||{}).value||'';}this.dynamic.set(id,el);return el;}}return null;}
  createElement(tag){return new FakeElement(this,tag);}
  buttons(root){const own=[...root.innerHTML.matchAll(/<button\b([^>]*)>([\s\S]*?)<\/button>/g)].map(m=>{const a=attrs(m[1]),el=new FakeElement(this,a.id||'',a);el.tagName='button';el.parentRoot=root;el.textContent=textOnly(m[2]);return el;});return own.concat([...this.dynamic.values()].filter(el=>el.parentRoot===root).flatMap(el=>this.buttons(el)));}
}
class FakeStorage{
  constructor(initial){this.values=new Map(Object.entries(initial));}
  getItem(k){return this.values.get(k)??null;}
  setItem(k,v){this.values.set(k,String(v));}
  removeItem(k){this.values.delete(k);}
}
async function boot(initial=starterFixture(),options={}){
  let clock=options.now;
  let timerClock=0,timerSequence=0;
  const timers=new Map();
  Date.now=clock===undefined?originalDateNow:()=>clock;
  const saveKey=options.device?DEVICE_SAVE_KEY:SAVE_KEY,initialStorage=Object.fromEntries(Object.entries(options.extraStorage||{}).map(([key,value])=>[key,typeof value==='string'?value:JSON.stringify(value)]));
  // Passing null represents a browser with no existing save under the active key.
  if(initial!==null)initialStorage[saveKey]=typeof initial==='string'?initial:JSON.stringify(initial);
  const doc=new FakeDocument(),storage=new FakeStorage(initialStorage),windowListeners=new Map(),parentMessages=[];
  const origin=options.origin||'https://hearthwild.test',search=options.device?'?device=waveshare':'';
  const win={HearthwildDebug:options.developer!==false,isSecureContext:false,location:{href:origin+'/index.html'+search,origin,search},scrollTo(){},addEventListener(k,f){if(!windowListeners.has(k))windowListeners.set(k,[]);windowListeners.get(k).push(f);},removeEventListener(k,f){windowListeners.set(k,(windowListeners.get(k)||[]).filter(x=>x!==f));}};
  if(options.AudioContext)win.AudioContext=options.AudioContext;
  win.parent=options.device?{postMessage(data,targetOrigin){parentMessages.push({data:JSON.parse(JSON.stringify(data)),origin:targetOrigin});}}:win;
  const nativeMessages=[];
  let nativeEnabled=!!options.nativeEnabled,pendingCredit=options.pendingCredit||null;
  const emitNative=payload=>{for(const fn of windowListeners.get('hearthwild:native-walking')||[])fn({detail:payload});};
  if(options.native){
    win.HearthwildNative={platform:'ios',walking:true};
    win.webkit={messageHandlers:{hearthWalking:{postMessage(message){
      nativeMessages.push({...message,savedAtPost:storage.getItem(saveKey)});
      if(message.action==='enable')nativeEnabled=true;
      const payload={requestId:message.requestId,status:'ready',available:true,enabled:nativeEnabled,permission:'authorized'};
      if(message.action==='ack'){
        if(options.nativeAckError)payload.error='The iPhone could not acknowledge this receipt.';
        else if(pendingCredit?.receiptId===message.receiptId)pendingCredit=null;
      }else if(pendingCredit)payload.credit=pendingCredit;
      emitNative(payload);
    }}}};
  }
  const globals={window:win,document:doc,navigator:{},localStorage:storage,setInterval:()=>1,clearInterval:()=>{},setTimeout:(fn,delay=0)=>{const id=++timerSequence;timers.set(id,{fn,at:timerClock+Number(delay)});return id;},clearTimeout:id=>timers.delete(id)};
  for(const[k,v]of Object.entries(globals))Object.defineProperty(globalThis,k,{value:v,configurable:true,writable:true});
  const errors=[],oldError=console.error;
  console.error=(...args)=>errors.push(args.map(String).join(' '));
  try{await import('../dist/app.mjs?ui-smoke='+moduleCount++);}finally{console.error=oldError;}
  const h={
    doc,win,parent:win.parent,storage,saveKey,errors,nativeMessages,parentMessages,app:doc.getElementById('app'),modal:doc.getElementById('modal'),toast:doc.getElementById('toast'),
    state(){return JSON.parse(storage.getItem(saveKey));},
    find(action,data={},root=null){const roots=root?[root]:[this.modal.open?this.modal:this.app];return roots.flatMap(r=>doc.buttons(r)).find(b=>b.dataset.action===action&&Object.entries(data).every(([k,v])=>b.dataset[k]===v));},
    findData(data={},root=null){return doc.buttons(root||(this.modal.open?this.modal:this.app)).find(b=>Object.entries(data).every(([k,v])=>b.dataset[k]===v));},
    async clickElement(el){assert.ok(el,'Rendered control missing');assert.equal(el.disabled,false,'Rendered control disabled: '+JSON.stringify(el.dataset));for(let node=el;node;node=node.parentRoot)for(const fn of node.listeners.get('click')||[])fn({target:el});for(const fn of doc.listeners.get('click')||[])fn({target:el});await Promise.resolve();await Promise.resolve();return el;},
    async click(action,data={},root=null){const el=this.find(action,data,root);assert.ok(el,'Rendered control missing: '+action+' '+JSON.stringify(data));return this.clickElement(el);},
    async clickData(data={},root=null){const el=this.findData(data,root);assert.ok(el,'Rendered control missing: '+JSON.stringify(data));return this.clickElement(el);},
    async drain(){for(let i=0;i<20;i++)await Promise.resolve();},
    async runTimers(milliseconds){const target=timerClock+milliseconds;let count=0;while(true){const next=[...timers].filter(([,timer])=>timer.at<=target).sort((a,b)=>a[1].at-b[1].at)[0];if(!next)break;assert.ok(count++<1000,'Timers should settle');timerClock=next[1].at;timers.delete(next[0]);next[1].fn();await this.drain();}timerClock=target;},
    pendingTimers(){return [...timers].map(([id,timer])=>({id,...timer}));},
    advance(milliseconds){assert.notEqual(clock,undefined,'Use an explicit test clock before advancing time');clock+=milliseconds;return clock;},
    async native(payload){if(payload.credit)pendingCredit=payload.credit;if(typeof payload.enabled==='boolean')nativeEnabled=payload.enabled;emitNative(payload);await this.drain();},
    async message(data,{origin=win.location.origin,source=win.parent}={}){for(const fn of windowListeners.get('message')||[])fn({data,origin,source});await this.drain();},
    async visibility(value){doc.visibilityState=value;for(const fn of doc.listeners.get('visibilitychange')||[])fn({target:doc});await this.drain();},
    async pointer(target=this.app){for(const fn of doc.listeners.get('pointerdown')||[])fn({target});await this.drain();},
    async focus(target){const el=typeof target==='string'?doc.getElementById(target):Object.assign(new FakeElement(doc,target.id||''),target);assert.ok(el,'Missing focus target '+target);doc.activeElement=el;for(const fn of doc.listeners.get('focusin')||[])fn({target:el});await this.drain();return el;},
    async input(id,value){const el=doc.getElementById(id);assert.ok(el,'Missing input '+id);el.value=value;for(const fn of doc.listeners.get('input')||[])fn({target:el});await Promise.resolve();},
    async nav(tab){if(this.modal.open)await this.click('close-modal');await this.click('tab',{tab});},
    async change({id='',className='',dataset={},value='',checked=false}){const el=new FakeElement(doc,id);el.className=className;el.dataset=dataset;el.value=value;el.checked=checked;for(const fn of doc.listeners.get('change')||[])fn({target:el});await Promise.resolve();return el;}
  };
  assert.equal(errors.length,0,'App startup raised an error: '+errors.join('; '));
  assert.doesNotMatch(h.app.innerHTML,/could not open|needs a moment/);
  return h;
}
function starterFixture(speciesId='GR05'){
  let s=createGame(12345,Date.now());s=reduceGame(s,{type:'ONBOARD_NEXT'});s=reduceGame(s,{type:'ONBOARD_NEXT'});return reduceGame(s,{type:'CHOOSE_STARTER',speciesId});
}
function richFixture(){
  const s=starterFixture(),first=s.monsters[0];
  Object.assign(first,{speciesId:'EM01',name:'Wickwyrm',actives:['A08'],passives:['P03'],history:['A08','P03']});
  s.monsters=[first,...['EM02','GR01'].map((speciesId,i)=>{const kit=ROLE_KITS[SPECIES[speciesId].role],m=JSON.parse(JSON.stringify(first));return {...m,id:'m'+(i+2),speciesId,name:SPECIES[speciesId].name,actives:[kit.actives[0]],passives:[kit.passives[0]],history:[kit.actives[0],kit.passives[0]]};})];
  s.seq=3;s.party=s.monsters.map(m=>m.id);s.journal=s.monsters.map(m=>m.speciesId);s.journey={unlocked:true,secondCaught:true};s.gold=180;s.tickets=5;s.items={meal:8,berry:4,stew:2,growthTreat:3,trainingCharm:2,soap:3,wood:15,stone:10,dust:6,Emberseed:1,ZoomFeather:0};
  return s;
}
function adultFixture(){
  const s=richFixture();
  s.monsters.forEach((m,i)=>{m.growthXP=100;m.stage=3;m.level=[10,10,7][i];const kit=ROLE_KITS[SPECIES[m.speciesId].role];m.actives=kit.actives.filter((_,n)=>m.level>=[1,5,10,20][n]);m.passives=kit.passives.filter((_,n)=>m.level>=[1,15][n]);m.history=[...m.actives,...m.passives];});
  return s;
}
function townFixture(direction='north',initial=adultFixture()){
  let s=reduceGame(initial,{type:'SET_DIRECTION',direction});s=reduceGame(s,{type:'START_JOURNEY'});s=reduceGame(s,{type:'ADD_STEPS',source:'demo',steps:900});return reduceGame(s,{type:'STOP_JOURNEY'});
}
function litTownFixture(townId='4,1'){
  let s=townFixture(townId==='7,4'?'east':'north');s=reduceGame(s,{type:'CHALLENGE_TOWN_BOSS',townId});let rounds=0;
  while(s.battle.status==='active'&&rounds++<30)s=reduceGame(s,{type:'BATTLE_ROUND',actions:[]});assert.equal(s.battle.status,'won','Strong fixture should win its real town battle');return reduceGame(s,{type:'FINISH_BATTLE',recruit:false});
}
async function chooseThroughUI(h,speciesId='GR05',nickname=''){
  await h.click('story-next');await h.click('story-next');await h.click('starter-choice',{species:speciesId});if(nickname)await h.input('starter-name',nickname);await h.click('begin-journey');
}

async function finishBattle(h,maxTurns=25){let turns=0;while(h.state().battle?.status==='active'&&turns++<maxTurns)await h.click('battle-round');assert.ok(h.state().battle);assert.notEqual(h.state().battle.status,'active','Battle should resolve');}
async function openOverlay(h,action){if(h.modal.open)await h.click('close-modal');await h.click(action);assert.equal(h.modal.open,true,action+' should open a dialog');}
async function openCare(h,section=''){await openOverlay(h,'menu-care');if(section)await h.click('menu-'+section);}
async function openMore(h,section=''){await openOverlay(h,'menu-more');if(section)await h.click('menu-'+section);}
function restoreGlobals(){
  Date.now=originalDateNow;
  for(const[k,descriptor]of originalGlobals){if(descriptor)Object.defineProperty(globalThis,k,descriptor);else delete globalThis[k];}
}
export {SAVE_KEY,DEVICE_SAVE_KEY,boot,starterFixture,richFixture,adultFixture,townFixture,litTownFixture,chooseThroughUI,finishBattle,openOverlay,openCare,openMore,originalDateNow,restoreGlobals};
