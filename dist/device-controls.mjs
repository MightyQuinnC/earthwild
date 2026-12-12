// Browser-only controls for the optional same-origin Waveshare preview iframe.
// This module does not read game state or implement any ESP32 hardware driver.
const DIRECTIONS={up:'north',down:'south',left:'west',right:'east'};
const COMMANDS=new Set([...Object.keys(DIRECTIONS),'confirm','back','menu','more','talk-start','talk-stop','talk-cancel']);
const TARGETS='button,select,input,textarea,a[href],[tabindex]';
const tag=element=>String(element?.tagName||'').toLowerCase();

export function isDevicePreview(win=globalThis.window){
  try{return new URL(win.location.href).searchParams.get('device')==='waveshare'&&/^https?:$/.test(new URL(win.location.href).protocol)&&win.location.origin!=='null';}
  catch{return false;}
}

export function mountDeviceControls({window:win=globalThis.window,document:doc=globalThis.document,onWalk=()=>{},onBack=()=>{},onMenu=()=>{},onMore=onMenu,onTalkStart=()=>{},onTalkStop=()=>{},onTalkCancel=()=>{},onDirection=()=>false,onConfirm=()=>false,onReady=()=>{},onError=()=>{}}={}){
  let destroyed=false,marked=null,lastKey='',heldTalk=false;
  const enabled=!!doc&&isDevicePreview(win);
  const origin=enabled?new URL(win.location.href).origin:'';
  const parent=enabled?win.parent:null;
  const invoke=(fn,...args)=>{
    try{const result=fn(...args);if(result&&typeof result.catch==='function')result.catch(error=>{try{onError(error);}catch{}});return result;}
    catch(error){try{onError(error);}catch{}return false;}
  };
  const endHeldTalk=callback=>{
    if(!heldTalk)return false;
    heldTalk=false;invoke(callback);
    if(enabled&&typeof parent?.postMessage==='function')invoke(()=>parent.postMessage({type:'hearthwild:board-talk-ended'},origin));
    return true;
  };
  const stopHeldTalk=()=>endHeldTalk(onTalkStop),cancelHeldTalk=()=>endHeldTalk(onTalkCancel);
  const clearMarker=()=>{marked?.removeAttribute?.('data-device-focused');marked=null;};
  const dialog=()=>{
    const selector='dialog[open],[role="dialog"][aria-modal="true"]',list=doc.querySelectorAll?[...doc.querySelectorAll(selector)]:[doc.querySelector?.(selector)];
    return list.find(element=>{if(!element||element.hidden||element.inert||element.getAttribute?.('aria-hidden')==='true')return false;const style=win.getComputedStyle?.(element);return !style||style.display!=='none'&&!['hidden','collapse'].includes(style.visibility);})||null;
  };
  const scope=()=>dialog()||doc.getElementById?.('app')||doc;
  function eligible(element){
    if(!element||element.disabled||element.hidden||element.inert||element.tabIndex<0||tag(element)==='input'&&element.type==='hidden')return false;
    if(element.getAttribute?.('aria-disabled')==='true'||element.closest?.('[hidden],[inert],[aria-hidden="true"]'))return false;
    const style=win.getComputedStyle?.(element);if(style&&(style.display==='none'||['hidden','collapse'].includes(style.visibility)))return false;
    if(element.getClientRects&&element.getClientRects().length===0)return false;
    return true;
  }
  const targets=()=>[...(scope().querySelectorAll?.(TARGETS)||[])].filter(eligible);
  function key(element){
    if(element.id)return 'id:'+element.id;
    const data=Object.entries(element.dataset||{}).filter(([name])=>name!=='deviceFocused').sort(([a],[b])=>a.localeCompare(b));
    return JSON.stringify([tag(element),data,String(element.className||'').split(/\s+/).filter(Boolean).sort(),element.getAttribute?.('name')||'',tag(element)==='input'?element.value:'',element.getAttribute?.('aria-label')||'']);
  }
  function focus(element){
    if(!element)return false;
    clearMarker();marked=element;lastKey=key(element);element.setAttribute?.('data-device-focused','true');
    element.focus?.({preventScroll:true});element.scrollIntoView?.({block:'nearest',inline:'nearest'});return true;
  }
  function defaultTarget(list){
    const usable=list.filter(element=>element.dataset?.action!=='close-modal'&&!/^close(?:\s|$)/i.test(element.getAttribute?.('aria-label')||''));
    return usable.find(element=>element.hasAttribute?.('autofocus')||element.hasAttribute?.('data-device-default'))||usable.find(element=>element.classList?.contains('primary'))||usable.find(element=>element.closest?.('main'))||usable[0]||list[0];
  }
  const current=list=>list.includes(doc.activeElement)?doc.activeElement:list.find(element=>lastKey&&key(element)===lastKey)||defaultTarget(list);
  function selectValue(element,command){
    if(tag(element)!=='select'||!['up','down'].includes(command))return false;
    const options=[...(element.options||[])],delta=command==='down'?1:-1;let index=element.selectedIndex;
    if(!Number.isInteger(index)||index<0)index=delta>0?-1:options.length;
    for(index+=delta;index>=0&&index<options.length;index+=delta){
      const option=options[index];if(option.disabled||option.parentElement?.disabled)continue;
      const identity=key(element);element.selectedIndex=index;element.value=option.value;
      const EventClass=win.Event||globalThis.Event;element.dispatchEvent(new EventClass('change',{bubbles:true}));
      // The app may replace its entire screen while handling the change.
      const replacement=targets().find(candidate=>key(candidate)===identity);
      if(replacement)focus(replacement);return true;
    }
    focus(element);return true;
  }
  function navigate(command){
    const list=targets();if(!list.length)return false;
    const explicit=list.includes(doc.activeElement)?doc.activeElement:null,remembered=list.find(element=>lastKey&&key(element)===lastKey);
    const active=explicit||remembered||defaultTarget(list);if(selectValue(active,command))return true;
    if(!explicit&&!remembered)return focus(active);
    const rectangle=active.getBoundingClientRect?.(),center=rectangle?{x:rectangle.left+rectangle.width/2,y:rectangle.top+rectangle.height/2}:null;
    let next=null,best=Infinity;
    if(center)for(const candidate of list){
      if(candidate===active)continue;const rect=candidate.getBoundingClientRect?.();if(!rect)continue;
      const dx=rect.left+rect.width/2-center.x,dy=rect.top+rect.height/2-center.y;
      const forward=command==='up'?-dy:command==='down'?dy:command==='left'?-dx:dx;
      if(forward<=1)continue;const cross=['up','down'].includes(command)?Math.abs(dx):Math.abs(dy),score=forward+cross*2;
      if(score<best){best=score;next=candidate;}
    }
    if(!next){const delta=['up','left'].includes(command)?-1:1,index=list.indexOf(active);next=list[(index+delta+list.length)%list.length];}
    return focus(next);
  }
  function command(value){
    if(destroyed||!enabled||!COMMANDS.has(value))return false;
    if(value==='back'){invoke(onBack);return true;}
    if(value==='menu'){invoke(onMenu);return true;}
    if(value==='more'){invoke(onMore);return true;}
    if(value==='talk-start'){
      if(!heldTalk&&doc.visibilityState!=='hidden'){heldTalk=true;invoke(onTalkStart);}
      return true;
    }
    if(value==='talk-stop'){stopHeldTalk();return true;}
    if(value==='talk-cancel'){cancelHeldTalk();return true;}
    if(Object.hasOwn(DIRECTIONS,value)){
      if(!dialog()&&invoke(onDirection,DIRECTIONS[value])===true)return true;
      return navigate(value);
    }
    const list=targets(),explicit=list.includes(doc.activeElement)?doc.activeElement:null;
    if(!dialog()&&!explicit&&invoke(onConfirm)===true)return true;
    const active=explicit||current(list);if(!active)return false;focus(active);
    if(['select','textarea'].includes(tag(active))||tag(active)==='input'&&!['button','submit','reset','checkbox','radio'].includes(active.type))return true;
    active.click?.();return true;
  }
  const textEditing=element=>!!element&&(element.isContentEditable||tag(element)==='textarea'||tag(element)==='input'&&!['button','submit','reset','checkbox','radio','hidden'].includes(element.type));
  const talkKey=event=>event.key==='Enter'||event.key===' '||event.key==='Spacebar'||event.code==='Space';
  function keyboard(event){
    if(destroyed||event.defaultPrevented||event.isComposing||event.altKey||event.ctrlKey||event.metaKey)return;
    if(heldTalk&&talkKey(event)){event.preventDefault();return;}
    const value={ArrowUp:'up',ArrowDown:'down',ArrowLeft:'left',ArrowRight:'right',Enter:'confirm',Escape:'back'}[event.key];if(!value)return;
    if(value!=='back'&&textEditing(event.target||doc.activeElement))return;
    if(event.repeat&&!Object.hasOwn(DIRECTIONS,value)){event.preventDefault();return;}
    if(command(value))event.preventDefault();
  }
  function keyboardRelease(event){if(!destroyed&&heldTalk&&talkKey(event)){event.preventDefault();stopHeldTalk();}}
  function message(event){
    if(destroyed||event.origin!==origin||event.source!==parent)return;
    const data=event.data;if(!data||typeof data!=='object'||Array.isArray(data))return;
    if(data.type==='hearthwild:device-command')command(data.command);
    else if(data.type==='hearthwild:test-walk'&&(data.steps===300||data.steps===1200))invoke(onWalk,data.steps);
    else if(data.type==='hearthwild:device-request-status')invoke(onReady);
  }
  const pointer=()=>{clearMarker();lastKey='';};
  const changedFocus=event=>{if(marked&&event.target!==marked)clearMarker();};
  const visibility=()=>{if(doc.visibilityState==='hidden')cancelHeldTalk();};
  const blurred=()=>{
    if(doc.visibilityState!=='hidden')try{if(parent?.document?.hasFocus?.()===true)return;}catch{}
    cancelHeldTalk();
  };
  if(enabled){win.addEventListener('message',message);win.addEventListener('blur',blurred);win.addEventListener('pagehide',cancelHeldTalk);doc.addEventListener('keydown',keyboard);doc.addEventListener('keyup',keyboardRelease);doc.addEventListener('pointerdown',pointer);doc.addEventListener('focusin',changedFocus);doc.addEventListener('visibilitychange',visibility);}
  return {
    enabled,
    sendStatus({totalSteps=0,tickets=0,travel='',ready=false}={}){
      if(!enabled||destroyed||!parent||typeof parent.postMessage!=='function')return false;
      const nonnegative=value=>Number.isSafeInteger(value)&&value>=0?value:0;
      try{parent.postMessage({type:'hearthwild:device-status',totalSteps:nonnegative(totalSteps),tickets:nonnegative(tickets),travel:typeof travel==='string'?travel.slice(0,160):'',ready:ready===true},origin);return true;}
      catch(error){try{onError(error);}catch{}return false;}
    },
    destroy(){if(destroyed)return;destroyed=true;cancelHeldTalk();clearMarker();lastKey='';if(enabled){win.removeEventListener('message',message);win.removeEventListener('blur',blurred);win.removeEventListener('pagehide',cancelHeldTalk);doc.removeEventListener('keydown',keyboard);doc.removeEventListener('keyup',keyboardRelease);doc.removeEventListener('pointerdown',pointer);doc.removeEventListener('focusin',changedFocus);doc.removeEventListener('visibilitychange',visibility);}}
  };
}
