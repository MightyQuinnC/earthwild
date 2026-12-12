import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import vm from 'node:vm';

const source=readFileSync(new URL('../web/archive-storage.js',import.meta.url),'utf8');
const scope={Uint8Array,atob,btoa};
vm.runInNewContext(source,scope);
const make=scope.createEarthwildArchiveStorage;
const prefix='earthwild-current-archive-v3-';
class Storage {
  values=new Map();writes=0;failRead=false;failWrite=false;discard=false;
  get length(){if(this.failRead)throw Error('read');return this.values.size;}
  key(i){return [...this.values.keys()][i]??null;}
  getItem(k){if(this.failRead)throw Error('read');return this.values.get(k)??null;}
  setItem(k,v){if(this.failWrite){const e=Error('quota');e.name='QuotaExceededError';throw e;}++this.writes;if(!this.discard)this.values.set(k,v);}
}
const store=new Storage(),blobs=make(store);
assert.equal(blobs.highWater().status,0);
assert.equal(blobs.highWater().key,'');
assert.equal(blobs.read('b1').status,1);
assert.equal(blobs.writeNew('b1',new Uint8Array([7])).status,7);
assert.equal(store.writes,0);
assert.equal(blobs.reserve('b1').status,0);
assert.equal(blobs.writeNew('b1',new Uint8Array([7,8,9])).status,0);
assert.deepEqual([...blobs.read('b1').bytes],[7,8,9]);
const original=store.values.get(prefix+'b1');
assert.equal(blobs.writeNew('b1',new Uint8Array([1])).status,6);
assert.equal(store.values.get(prefix+'b1'),original);
assert.equal(blobs.reserve('b1').status,6);
assert.equal(make(store).highWater().key,'b1');
// A successful blob with no journal activation is only an orphan; this layer
// exposes no commit operation and never changes either game-save bank.
assert.equal(blobs.reserve('b2').status,0);
assert.equal(blobs.writeNew('b2',new Uint8Array(4096).fill(222)).status,0);
assert.equal(blobs.read('b2').bytes.length,4096);
const before=store.writes;
assert.equal(blobs.writeNew('b3',new Uint8Array(4097)).status,7);
assert.equal(blobs.writeNew('b3',new Uint8Array()).status,7);
for(const key of ['b0','b01','b-1','bA','b3w5e11264sgsg','b12345678901234','not-a-key'])assert.equal(blobs.reserve(key).status,7,key);
assert.equal(store.writes,before);
assert.equal(blobs.reserve('b3w5e11264sgsf').status,0);
assert.equal(blobs.writeNew('b3w5e11264sgsf',new Uint8Array([255])).status,0);
assert.equal(blobs.highWater().key,'b3w5e11264sgsf');
// Recover the allocation high-water from existing immutable keys if its hint
// was never committed. A lower hint cannot cause an existing key overwrite.
store.values.delete(prefix+'seq-hi');
assert.equal(make(store).highWater().key,'b3w5e11264sgsf');
store.values.set(prefix+'seq-hi','b1');
assert.equal(make(store).highWater().key,'b3w5e11264sgsf');
const broken=new Storage(),bad=make(broken);
broken.values.set(prefix+'b1','bad base64');
assert.equal(bad.read('b1').status,3);
broken.values.set(prefix+'b1',btoa('x'.repeat(4097)));
assert.equal(bad.read('b1').status,3);
broken.values.set(prefix+'b01','eA==');
assert.equal(bad.highWater().status,3);
broken.values.clear();broken.values.set(prefix+'seq-hi','corrupt');
assert.equal(bad.highWater().status,3);
broken.values.clear();broken.failWrite=true;
assert.equal(bad.reserve('b1').status,2);
assert.equal(broken.values.size,0);
broken.failWrite=false;assert.equal(bad.reserve('b1').status,0);
broken.failWrite=true;assert.equal(bad.writeNew('b1',new Uint8Array([4])).status,2);
assert.equal(bad.read('b1').status,1);
broken.failWrite=false;broken.discard=true;
assert.equal(bad.reserve('b2').status,3);
broken.discard=false;assert.equal(bad.reserve('b2').status,0);
broken.discard=true;assert.equal(bad.writeNew('b2',new Uint8Array([4])).status,3);
broken.failRead=true;
assert.equal(bad.highWater().status,4);
assert.equal(bad.read('b1').status,4);
assert.equal(bad.reserve('b3').status,4);
assert([...store.values.keys(),...broken.values.keys()].every(k=>k.startsWith(prefix)));
assert.equal(make(new Storage(),()=>false).reserve('b1').status,5);
const readonly=make(store,()=>false),readWrites=store.writes;
assert.equal(readonly.read('b1').status,0);
assert.equal(readonly.writeNew('b4',new Uint8Array([2])).status,5);
assert.equal(store.writes,readWrites);

// Two simulated tabs share a lock manager. Only one may write, and main's
// run dependency is released exactly once for either granted or denied locks.
let held=false;
const locks={request:async(_name,options,callback)=>{
  assert.equal(options.mode,'exclusive');assert.equal(options.ifAvailable,true);
  if(held)return callback(null);
  held=true;try{return await callback({name:_name});}finally{held=false;}
}};
function tab(navigator={locks}){
 const events=new Map(),dependencies=new Set();let removals=0;
 const s={Uint8Array,atob,btoa,navigator,localStorage:store,Module:{preRun:[]},setTimeout,clearTimeout,
  addEventListener:(type,fn)=>events.set(type,fn),
  addRunDependency:id=>dependencies.add(id),
  removeRunDependency:id=>{assert(dependencies.delete(id));++removals;}};
 vm.runInNewContext(source,s);
 s.Module.preRun[0]();
 return {s,events,dependencies,get removals(){return removals;}};
}
const first=tab(),second=tab();
await Promise.resolve();
assert.equal(first.s.EarthwildArchiveWriter.allowed,true);
assert.equal(second.s.EarthwildArchiveWriter.allowed,false);
assert.match(second.s.EarthwildArchiveWriter.reason,/another tab/);
assert.equal(first.dependencies.size,0);assert.equal(second.dependencies.size,0);
assert.equal(first.removals,1);assert.equal(second.removals,1);
assert.equal(second.s.EarthwildArchiveBlobs.reserve('b4').status,5);
first.events.get('pagehide')();
await Promise.resolve();await Promise.resolve();
assert.equal(first.s.EarthwildArchiveWriter.allowed,false);
assert.equal(held,false);
const unsupported=tab({});
assert.equal(unsupported.s.EarthwildArchiveWriter.allowed,false);
assert.match(unsupported.s.EarthwildArchiveWriter.reason,/Web Locks/);
assert.equal(unsupported.removals,1);
const rejected=tab({locks:{request:()=>Promise.reject(Error('denied'))}});
await new Promise(resolve=>setImmediate(resolve));
assert.equal(rejected.s.EarthwildArchiveWriter.allowed,false);
assert.equal(rejected.removals,1);
console.log('Browser immutable archive blobs: keys, bounds, retries, quota/readback errors, bank isolation passed');
