// Browser test bench. Step overrides are sent only to its same-origin game frame.
import {createEncounterSound} from './encounter-alert.mjs?v=8.2';

export function mountDevicePreview({window:win=globalThis.window,document:doc=globalThis.document}={}){
  const frame=doc.getElementById('game-screen'),slot=doc.getElementById('screen-slot');
  if(!frame||!slot)return {destroy(){}};
  const origin=win.location.origin,statusNode=doc.getElementById('walk-status');
  const autoButton=doc.getElementById('auto-walk');
  const parentSound=createEncounterSound({window:win,enabled:true});
  let connected=false,ready=false,auto=false,interval=null,destroyed=false,travel='';
  let heldBoardButton=null;
  const powerHoldMs=800; // Browser illustration only, not the board's power threshold.
  const clock=()=>typeof win.performance?.now==='function'?win.performance.now():Date.now();
  const number=value=>Number.isSafeInteger(value)&&value>=0?value:0;
  const setText=(id,value)=>{const node=doc.getElementById(id);if(node)node.textContent=String(value);};
  const post=message=>{if(!destroyed)frame.contentWindow?.postMessage(message,origin);};
  const scale=()=>slot.style.setProperty('--screen-scale',String(Math.min(1,Math.max(.1,slot.clientWidth/368))));
  const update=()=>{
    for(const button of doc.querySelectorAll('[data-test-steps]'))button.disabled=!connected||!ready;
    for(const button of doc.querySelectorAll('[data-device-command]'))button.disabled=!connected;
    for(const button of doc.querySelectorAll('[data-board-button]'))button.disabled=!connected;
    const boardStatus=doc.getElementById('board-status');
    if(boardStatus&&!connected)boardStatus.textContent='Connecting board controls…';
    else if(boardStatus&&(!boardStatus.textContent||boardStatus.textContent==='Connecting board controls…'))boardStatus.textContent='Tap PWR for More. Hold BOOT to talk.';
    if(autoButton){autoButton.disabled=!connected||(!ready&&!auto);autoButton.setAttribute('aria-pressed',String(auto));autoButton.textContent=auto?'Stop auto-walk':'Start auto-walk';}
    if(statusNode)statusNode.textContent=!connected?'Connecting your pocket pet…':!ready?(travel==='Meet your first slime'?'Meet your slime first to start walking.':auto?'Auto-walk paused. Finish your current encounter.':'Walking pauses while an encounter is open.'):auto?'Auto-walk on · +300 steps every 2 seconds.':'Walking override ready. Choose a direction and Set off on Map to travel.';
  };
  const stop=()=>{auto=false;if(interval!==null)win.clearInterval(interval);interval=null;update();};
  const walk=steps=>{if(connected&&ready&&[300,1200].includes(steps))post({type:'hearthwild:test-walk',steps});};
  const toggle=()=>{
    if(auto){stop();return;}
    if(!connected||!ready||doc.visibilityState==='hidden')return;
    auto=true;interval=win.setInterval(()=>{if(doc.visibilityState==='hidden'){stop();return;}walk(300);},2000);update();
  };
  const command=value=>{if(connected&&['up','down','left','right','confirm','back','menu','more','talk-start','talk-stop','talk-cancel'].includes(value))post({type:'hearthwild:device-command',command:value});};
  const boardKey=key=>key==='Spacebar'||key==='Space'?' ':key;
  function beginBoardHold(button,source,details={}){
    const kind=button?.dataset?.boardButton;
    if(destroyed||heldBoardButton||!connected||button.disabled||doc.visibilityState==='hidden'||!['power','boot'].includes(kind))return false;
    heldBoardButton={button,kind,source,startedAt:clock(),...details};
    button.classList?.add('is-held');button.setAttribute('aria-pressed','true');
    try{button.focus?.({preventScroll:true});}catch{}
    if(source==='pointer')try{button.setPointerCapture?.(details.pointerId);}catch{}
    if(kind==='boot'){setText('board-status','BOOT held: talk requested. Release to finish.');command('talk-start');}
    else setText('board-status','Release for More. A long hold is reserved for hardware power.');
    return true;
  }
  function endBoardHold({cancelled=false,notify=true}={}){
    const held=heldBoardButton;if(!held)return;
    heldBoardButton=null;
    held.button.classList?.remove('is-held');held.button.setAttribute('aria-pressed','false');
    if(held.source==='pointer')try{held.button.releasePointerCapture?.(held.pointerId);}catch{}
    if(held.kind==='boot'){
      if(notify)command(cancelled?'talk-cancel':'talk-stop');
      setText('board-status',cancelled?'Talk cancelled. Hold BOOT to try again.':'Talk finished. Hold BOOT to talk again.');
    }else if(cancelled)setText('board-status','PWR hold cancelled. Hardware power is unchanged.');
    else if(clock()-held.startedAt>=powerHoldMs)setText('board-status','Long press reserved for hardware power');
    else{command('more');setText('board-status','PWR tapped: More requested.');}
  }
  const boardPointerDown=event=>{
    const button=event.target?.closest?.('button');
    if(!button?.dataset?.boardButton||event.button>0)return;
    event.preventDefault?.();beginBoardHold(button,'pointer',{pointerId:event.pointerId});
  };
  const boardPointerUp=event=>{if(heldBoardButton?.source==='pointer'&&event.pointerId===heldBoardButton.pointerId)endBoardHold();};
  const boardPointerCancel=event=>{if(heldBoardButton?.source==='pointer'&&event.pointerId===heldBoardButton.pointerId)endBoardHold({cancelled:true});};
  const boardKeyUp=event=>{
    if(heldBoardButton?.source!=='keyboard'||boardKey(event.key)!==heldBoardButton.key)return;
    event.preventDefault?.();endBoardHold();
  };
  const cancelBoardHold=()=>endBoardHold({cancelled:true});
  const blur=()=>{try{if(doc.hasFocus?.())return;}catch{}cancelBoardHold();};
  const click=event=>{
    const target=event.target?.closest?.('button');if(!target||target.disabled)return;
    if(target.dataset.boardButton){event.preventDefault?.();return;}
    if(target.dataset.deviceCommand)command(target.dataset.deviceCommand);
    else if(target.dataset.testSteps)walk(Number(target.dataset.testSteps));
    else if(target.dataset.testWalk==='toggle')toggle();
  };
  const message=event=>{
    if(destroyed||event.origin!==origin||event.source!==frame.contentWindow)return;
    if(event.data?.type==='hearthwild:board-talk-ended'){
      if(heldBoardButton?.kind==='boot')endBoardHold({notify:false});
      return;
    }
    if(event.data?.type==='hearthwild:encounter-alert'){
      const id=event.data.id;
      if(event.data.enabled===true&&typeof id==='string'&&id.length>0&&id.length<=160&&id.trim()===id){
        parentSound.setEnabled(true);parentSound.play(id);
      }
      return;
    }
    if(event.data?.type!=='hearthwild:device-status')return;
    connected=true;ready=event.data.ready===true;travel=typeof event.data.travel==='string'?event.data.travel:'';
    setText('step-total',number(event.data.totalSteps).toLocaleString());
    setText('encounter-total',number(event.data.tickets).toLocaleString());
    setText('travel-status',typeof event.data.travel==='string'?event.data.travel.slice(0,160):'Make camp');
    update();
  };
  const key=event=>{
    if(event.defaultPrevented||event.ctrlKey||event.metaKey||event.altKey)return;
    if(event.target?.closest?.('input,textarea,select,[contenteditable="true"]'))return;
    const button=event.target?.closest?.('button'),pressedKey=boardKey(event.key);
    if(button?.dataset?.boardButton&&[' ','Enter'].includes(pressedKey)){
      event.preventDefault();if(!event.repeat)beginBoardHold(button,'keyboard',{key:pressedKey});return;
    }
    if(event.key==='Enter'&&event.target?.closest?.('button,a'))return;
    const value={ArrowUp:'up',ArrowDown:'down',ArrowLeft:'left',ArrowRight:'right',Enter:'confirm',Escape:'back',m:'menu',M:'menu'}[event.key];
    if(!value||event.repeat&&['confirm','menu','back'].includes(value))return;
    event.preventDefault();command(value);
  };
  const request=()=>post({type:'hearthwild:device-request-status'});
  const visibility=()=>{if(doc.visibilityState==='hidden'){cancelBoardHold();stop();}};
  const pagehide=()=>{cancelBoardHold();stop();};
  const unlockSound=event=>{if(!destroyed&&event.isTrusted===true)void parentSound.unlock();};
  doc.addEventListener('click',click);doc.addEventListener('keydown',key);doc.addEventListener('visibilitychange',visibility);
  doc.addEventListener('pointerdown',unlockSound,{capture:true,passive:true});doc.addEventListener('keydown',unlockSound,true);
  doc.addEventListener('pointerdown',boardPointerDown,{capture:true});
  for(const target of [doc,win]){target.addEventListener('pointerup',boardPointerUp,true);target.addEventListener('pointercancel',boardPointerCancel,true);target.addEventListener('lostpointercapture',boardPointerCancel,true);target.addEventListener('keyup',boardKeyUp,true);}
  win.addEventListener('message',message);win.addEventListener('resize',scale);win.addEventListener('pagehide',pagehide);win.addEventListener('blur',blur);frame.addEventListener('load',request);
  const observer=win.ResizeObserver?new win.ResizeObserver(scale):null;observer?.observe(slot);
  scale();update();request();
  return {destroy(){if(destroyed)return;cancelBoardHold();stop();destroyed=true;parentSound.destroy();observer?.disconnect();doc.removeEventListener('click',click);doc.removeEventListener('keydown',key);doc.removeEventListener('visibilitychange',visibility);doc.removeEventListener('pointerdown',unlockSound,true);doc.removeEventListener('keydown',unlockSound,true);doc.removeEventListener('pointerdown',boardPointerDown,true);for(const target of [doc,win]){target.removeEventListener('pointerup',boardPointerUp,true);target.removeEventListener('pointercancel',boardPointerCancel,true);target.removeEventListener('lostpointercapture',boardPointerCancel,true);target.removeEventListener('keyup',boardKeyUp,true);}win.removeEventListener('message',message);win.removeEventListener('resize',scale);win.removeEventListener('pagehide',pagehide);win.removeEventListener('blur',blur);frame.removeEventListener('load',request);}};
}
if(typeof window!=='undefined'&&typeof document!=='undefined'&&document.getElementById('game-screen'))mountDevicePreview();
