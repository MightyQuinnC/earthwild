import assert from 'node:assert/strict';
import {readFileSync,existsSync} from 'node:fs';
import vm from 'node:vm';
const handlers={},writes=[],matches=[];let online=true,files=[];
const self={location:{origin:'https://hearthwild.example'},registration:{scope:'https://hearthwild.example/'},addEventListener(type,fn){handlers[type]=fn;},skipWaiting(){},clients:{claim(){}}};
const caches={open:async()=>({addAll:async paths=>{files=paths;},put:async(key,response)=>writes.push({key,response})}),match:async key=>{matches.push(key);return {cached:key};}};
const fetch=async request=>{if(!online)throw new Error('Offline');return {ok:true,redirected:false,clone:()=>({from:request.url})};};
vm.runInNewContext(readFileSync(new URL('../dist/sw.js',import.meta.url),'utf8'),{self,caches,fetch,URL});
let installed;handlers.install({waitUntil(promise){installed=promise;}});await installed;
for(const path of files){const name=new URL(path,'https://hearthwild.example/').pathname.slice(1)||'index.html';assert.ok(existsSync(new URL('../dist/'+name,import.meta.url)),'Every offline dependency must exist: '+path);}
assert.ok(files.includes('./handheld.html'));assert.ok(files.some(p=>p.startsWith('./device-controls.mjs')));
async function navigate(path){let response;handlers.fetch({request:{url:'https://hearthwild.example'+path,method:'GET',mode:'navigate'},respondWith(promise){response=promise;}});assert.ok(response,'Navigation should have an offline fallback');return response;}
await navigate('/handheld.html');await navigate('/index.html?device=waveshare');await Promise.resolve();
assert.deepEqual(writes.map(x=>x.key),['./handheld.html','./index.html']);
assert.match(writes[0].response.from,/handheld\.html$/);assert.match(writes[1].response.from,/index\.html\?device=waveshare$/);
online=false;
assert.equal((await navigate('/handheld.html')).cached,'./handheld.html');
assert.equal((await navigate('/index.html?device=waveshare')).cached,'./index.html');
assert.deepEqual(matches,['./handheld.html','./index.html']);
console.log('✓ all offline dependencies exist and handheld/game HTML keep independent online and offline caches');
