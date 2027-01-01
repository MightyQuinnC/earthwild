// Execute the production EM_JS storage bodies with fake localStorage only.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import vm from 'node:vm';
const root=new URL('../web/',import.meta.url);
const main=readFileSync(new URL('wasm_main.cpp',root),'utf8');
const platform=readFileSync(new URL('browser_platform.cpp',root),'utf8');
const values=new Map();let failKey='',discardKey='';
const localStorage={getItem:k=>values.get(k)??null,setItem:(k,v)=>{if(k===failKey)throw Error('quota');if(k!==discardKey)values.set(k,v);}};
const heap=new Uint8Array(65536);
const scope={localStorage,HEAPU8:heap,UTF8ToString:x=>x,atob,btoa,EarthwildArchiveWriter:{allowed:true}};
vm.createContext(scope);
function bridge(source,name,args){
 const head=new RegExp('EM_JS\\([^,]+,\\s*'+name+',\\s*\\([^)]*\\),\\s*\\{').exec(source);
 assert(head, name+' header');
 const begin=head.index+head[0].length,end=source.indexOf('\n});',begin);
 assert(end>begin,name+' closing body');
 scope[name]=vm.runInContext('(function('+args.join(',')+'){'+source.slice(begin,end)+'\n})',scope);
 return scope[name];
}
const write=bridge(main,'write_record',['slot','data','size']);
const read=bridge(main,'read_record',['format','slot','out','capacity']);
const activate=bridge(main,'commit_bank_ready',[]);
const readReady=bridge(main,'read_bank_ready',['format']);
const journal=bridge(main,'write_journal_receipt',['value']);
const readJournal=bridge(main,'read_journal_receipt',[]);
const pwrite=bridge(platform,'write_platform_value',['prefix','key','bytes','size']);
const pread=bridge(platform,'read_platform_value',['prefix','key','out','capacity']);
values.set('earthwild-current-game-v3-0',btoa('old root'));
values.set('earthwild-current-game-v3-ready','3');
values.set('earthwild-current-game-v3-journal-read','873');
values.set('earthwild-current-game-v3-clock-offset','90');
values.set('earthwild-current-game-v3-brightness','65');
values.set('earthwild-platform-clock-v1-profile_a',btoa('paired old profile'));
values.set('earthwild-platform-clock-v1-birthday-pending',btoa('card'));
values.set('earthwild-platform-clock-v1-link-trade',btoa('trade'));
const originals=new Map(values);
heap.set([5,6,7],16);
assert.equal(write(1,16,3),1);assert(values.has('earthwild-current-game-v4-1'));
assert.equal(read(3,0,64,1024),8);assert.equal(read(4,1,64,1024),3);
assert.equal(pwrite('earthwild-platform-clock-v4-','profile_a',16,3),1);
assert.equal(pread('earthwild-platform-clock-v1-','profile_a',64,1024),18);
assert.equal(readJournal(),873);journal(999);assert.equal(readJournal(),999);
for(const failure of ['throw','discard']){
 if(failure==='throw')failKey='earthwild-current-game-v4-ready';else discardKey='earthwild-current-game-v4-ready';
 assert.equal(activate(),0);assert.equal(readReady(4),0);failKey=discardKey='';
}
assert.equal(activate(),1);assert.equal(readReady(4),1);
assert.equal(values.get('earthwild-current-game-v4-clock-offset'),'90');
assert.equal(values.get('earthwild-current-game-v4-brightness'),'65');
for(const [k,v] of originals)assert.equal(values.get(k),v,'preserved '+k);
scope.EarthwildArchiveWriter.allowed=false;
assert.equal(write(0,16,3),0);assert.equal(pwrite('earthwild-platform-clock-v4-','profile_b',16,3),0);
assert.equal(activate(),0);
console.log('PASS production browser EM_JS v4 root/profile isolation, metadata, interrupted activation, old auxiliary preservation and writer guard');
