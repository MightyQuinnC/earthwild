// Browser test bench. Step overrides are sent only to its same-origin game frame.
import {createEncounterSound} from './encounter-alert.mjs?v=8.2';

export function mountDevicePreview({window:win=globalThis.window,document:doc=globalThis.document}={}){
  const frame=doc.getElementById('game-screen'),slot=doc.getElementById('screen-slot');
  if(!frame||!slot)return {destroy(){}};
  const origin=win.location.origin,statusNode=doc.getElementById('walk-status');
  const autoButton=doc.getElementById('auto-walk');
  const parentSound=createEncounterSound({window:win,enabled:true});
  let connected=false,ready=false,auto=false,interval=null,destroyed=false,travel='';
  const number=value=>Number.isSafeInteger(value)&&value>=0?value:0;
  const setText=(id,value)=>{const node=doc.getElementById(id);if(node)node.textContent=String(value);};
  const post=message=>{if(!destroyed)frame.contentWindow?.postMessage(message,origin);};
  const scale=()=>slot.style.setProperty('--screen-scale',String(Math.min(1,Math.max(.1,slot.clientWidth/368))));
  const update=()=>{
    for(const button of doc.querySelectorAll('[data-test-steps]'))button.disabled=!connected||!ready;
    for(const button of doc.querySelectorAll('[data-device-command]'))button.disabled=!connected;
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
  const command=value=>{if(connected&&['up','down','left','right','confirm','back','menu'].includes(value))post({type:'hearthwild:device-command',command:value});};
  const click=event=>{
    const target=event.target?.closest?.('button');if(!target||target.disabled)return;
    if(target.dataset.deviceCommand)command(target.dataset.deviceCommand);
    else if(target.dataset.testSteps)walk(Number(target.dataset.testSteps));
    else if(target.dataset.testWalk==='toggle')toggle();
  };
  const message=event=>{
    if(destroyed||event.origin!==origin||event.source!==frame.contentWindow)return;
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
    if(event.key==='Enter'&&event.target?.closest?.('button,a'))return;
    const value={ArrowUp:'up',ArrowDown:'down',ArrowLeft:'left',ArrowRight:'right',Enter:'confirm',Escape:'back',m:'menu',M:'menu'}[event.key];
    if(!value||event.repeat&&['confirm','menu','back'].includes(value))return;
    event.preventDefault();command(value);
  };
  const request=()=>post({type:'hearthwild:device-request-status'});
  const visibility=()=>{if(doc.visibilityState==='hidden')stop();};
  const unlockSound=event=>{if(!destroyed&&event.isTrusted===true)void parentSound.unlock();};
  doc.addEventListener('click',click);doc.addEventListener('keydown',key);doc.addEventListener('visibilitychange',visibility);
  doc.addEventListener('pointerdown',unlockSound,{capture:true,passive:true});doc.addEventListener('keydown',unlockSound,true);
  win.addEventListener('message',message);win.addEventListener('resize',scale);win.addEventListener('pagehide',stop);frame.addEventListener('load',request);
  const observer=win.ResizeObserver?new win.ResizeObserver(scale):null;observer?.observe(slot);
  scale();update();request();
  return {destroy(){if(destroyed)return;stop();destroyed=true;parentSound.destroy();observer?.disconnect();doc.removeEventListener('click',click);doc.removeEventListener('keydown',key);doc.removeEventListener('visibilitychange',visibility);doc.removeEventListener('pointerdown',unlockSound,true);doc.removeEventListener('keydown',unlockSound,true);win.removeEventListener('message',message);win.removeEventListener('resize',scale);win.removeEventListener('pagehide',stop);frame.removeEventListener('load',request);}};
}
if(typeof window!=='undefined'&&typeof document!=='undefined'&&document.getElementById('game-screen'))mountDevicePreview();
