import assert from 'node:assert/strict';
import { NativeWalking, isNativeWalkingAvailable } from '../dist/native-walking.mjs';

const original=Object.getOwnPropertyDescriptor(globalThis,'window');
let checks=0;
const installationId='11111111-2222-4333-8444-555555555555';
const credit={receiptId:'receipt-one',installationId,steps:400,totalSteps:400,start:100000,end:200000};
const tick=()=>new Promise(resolve=>setImmediate(resolve));
function fakeWindow(native=true){
  const listeners=new Map(),sent=[];
  const win={
    HearthwildNative:native?{platform:'ios',walking:true}:undefined,
    addEventListener(name,fn){if(!listeners.has(name))listeners.set(name,new Set());listeners.get(name).add(fn);},
    removeEventListener(name,fn){listeners.get(name)?.delete(fn);},
    emit(detail){for(const fn of listeners.get('hearthwild:native-walking')||[])fn({detail});},
    webkit:{messageHandlers:{hearthWalking:{postMessage(body){sent.push(body);if(body.action==='ack')queueMicrotask(()=>win.emit({requestId:body.requestId,status:'enabled',enabled:true}));}}}}
  };
  Object.defineProperty(globalThis,'window',{value:win,configurable:true,writable:true});
  return {win,sent,listeners};
}
async function check(name,fn){await fn();checks++;process.stdout.write('✓ '+name+'\n');}

try{
  await check('ordinary Safari cannot claim native history capability',async()=>{
    fakeWindow(false);assert.equal(isNativeWalkingAvailable(),false);
    const n=new NativeWalking();
    await assert.rejects(n.enable(),/installed Hearthwild iPhone app/);
    n.destroy();
  });
  await check('status and enable use request IDs and real native replies',async()=>{
    const {win,sent}=fakeWindow();assert.equal(isNativeWalkingAvailable(),true);
    const n=new NativeWalking(),promise=n.status();
    assert.equal(sent[0].action,'status');
    win.emit({requestId:sent[0].requestId,status:'disabled',available:true,enabled:false,permission:'notDetermined'});
    assert.equal((await promise).enabled,false);
    const enable=n.enable();assert.equal(sent[1].action,'enable');
    win.emit({requestId:sent[1].requestId,status:'enabled',available:true,enabled:true,permission:'authorized'});
    assert.equal((await enable).enabled,true);n.destroy();
  });
  await check('a credit is acknowledged only after the game callback confirms durable save',async()=>{
    const {win,sent}=fakeWindow();let finishSave;const calls=[];
    const n=new NativeWalking({onCredit:async value=>{calls.push(value);return new Promise(resolve=>{finishSave=resolve;});}});
    win.emit({status:'enabled',credit});await tick();
    assert.equal(calls.length,1);assert.equal(sent.filter(x=>x.action==='ack').length,0);
    finishSave(true);await n.queue;
    assert.deepEqual(calls[0],credit);assert.equal(sent.filter(x=>x.action==='ack').length,1);
    assert.equal(sent.find(x=>x.action==='ack').receiptId,credit.receiptId);n.destroy();
  });
  await check('failed or throwing persistence leaves the native receipt unacknowledged for retry',async()=>{
    const {win,sent}=fakeWindow();let attempts=0;
    const n=new NativeWalking({onCredit:async()=>{attempts++;if(attempts===1)return false;if(attempts===2)throw Error('storage full');return true;}});
    win.emit({credit});await n.queue;assert.equal(sent.length,0);
    win.emit({credit});await n.queue;assert.equal(sent.length,0);
    win.emit({credit});await n.queue;assert.equal(attempts,3);assert.equal(sent.length,1);n.destroy();
  });
  await check('duplicate pending deliveries do not call the game twice in the same session',async()=>{
    const {win,sent}=fakeWindow();let calls=0;
    const n=new NativeWalking({onCredit:async()=>{calls++;return true;}});
    win.emit({credit});win.emit({credit});await n.queue;
    assert.equal(calls,1);assert.equal(sent.filter(x=>x.action==='ack').length,2);n.destroy();
  });
  await check('malformed, negative, or inconsistent credits are never sent to the game',async()=>{
    const {win,sent}=fakeWindow();let calls=0;
    const n=new NativeWalking({onCredit:async()=>{calls++;return true;}});
    for(const bad of [
      {...credit,steps:-1},{...credit,steps:0},{...credit,totalSteps:399},
      {...credit,installationId:'not-a-uuid'},{...credit,receiptId:'<script>'},
      {...credit,end:credit.start-1},{...credit,steps:2.5},{...credit,totalSteps:Infinity}
    ])win.emit({credit:bad});
    await n.queue;assert.equal(calls,0);assert.equal(sent.length,0);n.destroy();
  });
  await check('native permission errors reject requests without fabricating a credit',async()=>{
    const {win,sent}=fakeWindow();let calls=0;
    const n=new NativeWalking({onCredit:async()=>{calls++;return true;}}),request=n.enable();
    const rejected=assert.rejects(request,/not allowed/);
    win.emit({requestId:sent[0].requestId,error:'Motion was not allowed',enabled:false,permission:'denied'});
    await rejected;assert.equal(calls,0);n.destroy();
  });
  await check('destroy removes listeners and rejects unresolved requests safely',async()=>{
    const {win,listeners}=fakeWindow();
    const n=new NativeWalking(),promise=n.sync(),rejected=assert.rejects(promise,/closed/);
    n.destroy();n.destroy();await rejected;
    assert.equal(listeners.get('hearthwild:native-walking').size,0);
    win.emit({credit});
  });
  await check('unresponsive native requests time out with a recoverable message',async()=>{
    fakeWindow();const n=new NativeWalking({timeoutMs:5});
    await assert.rejects(n.sync(),/did not reply/);assert.equal(n.requests.size,0);n.destroy();
  });
  console.log('\n'+checks+' native walking adapter checks passed. No physical iPhone or Core Motion runtime claim.');
}finally{
  if(original)Object.defineProperty(globalThis,'window',original);else delete globalThis.window;
}
