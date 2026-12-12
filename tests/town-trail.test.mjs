import assert from 'node:assert/strict';
import {createTownTrail,advanceTownTrail,getTownFollowers} from '../dist/town-trail.mjs';
import {createTownScene,moveTown,renderTown} from '../dist/town-view.mjs';

let passed=0;
function test(name,fn){fn();passed++;console.log('✓ '+name);}
const clone=value=>JSON.parse(JSON.stringify(value));
const distance=(a,b)=>Math.abs(a.x-b.x)+Math.abs(a.y-b.y);
const tile=(scene,p)=>scene.tiles.find(t=>t.x===p.x&&t.y===p.y);
function assertChain(scene,trail,count=3){assert.equal(trail.townId,scene.id);assert.equal(trail.points.length,count+1);for(let i=0;i<trail.points.length;i++){assert.equal(tile(scene,trail.points[i])?.walkable,true);if(i)assert.ok(distance(trail.points[i-1],trail.points[i])<=1);assert.ok(distance(trail.points[0],trail.points[i])<=i);}}
function move(scene,trail,direction,count=3){const previous=trail.points[0],next=moveTown(scene,previous,direction);return advanceTownTrail(scene,trail,previous,next,count);}
function corridor(length){return {id:'corridor-'+length,width:1,height:length,entry:{x:0,y:length-1},tiles:Array.from({length},(_,y)=>({x:0,y,walkable:true}))};}
const sprites=[{id:'m1',name:'Dewdrop',src:'./assets/GR05-baby.svg'},{id:'m2',name:'Buttons',src:'./assets/GE02-young.svg'},{id:'m3',name:'Flame',src:'./assets/EM01.svg'}];

test('each town seeds one bounded connected walkable chain without changing its scene or position',()=>{
  for(const id of ['4,4','4,1','7,4','2,7']){const scene=createTownScene(id),position={...scene.entry},before=JSON.stringify(scene),trail=createTownTrail(scene,position);assertChain(scene,trail);assert.deepEqual(trail.points[0],position);assert.equal(new Set(trail.points.map(p=>p.x+','+p.y)).size,4);assert.equal(JSON.stringify(scene),before);assert.deepEqual(position,scene.entry);assert.deepEqual(createTownTrail(scene,position),trail);}
});

test('a straight walk places every follower in its predecessor’s previous cell',()=>{
  const scene=createTownScene('4,1');let trail=createTownTrail(scene,scene.entry);
  for(const direction of ['north','north']){const before=clone(trail),previous=clone(trail.points[0]);trail=move(scene,trail,direction);assert.deepEqual(trail.points.slice(1),before.points.slice(0,3));assert.deepEqual(trail.points[1],previous);assertChain(scene,trail);}
  assert.deepEqual(trail.points,[{x:3,y:4},{x:3,y:5},{x:3,y:6},{x:2,y:6}]);
});

test('followers take the same corners as the Master instead of cutting toward nearby empty cells',()=>{
  const scene=createTownScene('4,1');let trail=createTownTrail(scene,scene.entry);
  for(const direction of ['north','north','east','north','north']){const before=clone(trail);trail=move(scene,trail,direction);assert.deepEqual(trail.points.slice(1),before.points.slice(0,3));assertChain(scene,trail);}
  assert.deepEqual(trail.points,[{x:4,y:2},{x:4,y:3},{x:4,y:4},{x:3,y:4}]);assert.ok(trail.points.every(p=>!(p.x===3&&p.y===3)),'No follower may cut through the fountain.');
});

test('blocked moves and repeated renders never advance or scatter follower history',()=>{
  const scene=createTownScene('4,1');let trail=move(scene,move(scene,createTownTrail(scene,scene.entry),'north'),'north');const before=clone(trail),snapshot=JSON.stringify(trail);
  for(let i=0;i<20;i++){trail=move(scene,trail,'north');assert.deepEqual(trail,before);assert.deepEqual(getTownFollowers(scene,trail,trail.points[0]),before.points.slice(1));}
  assert.equal(JSON.stringify(before),snapshot);const blocked=advanceTownTrail(scene,trail,trail.points[0],{x:99,y:99});assert.deepEqual(blocked,trail);
});

test('reversing preserves the real train path with temporary overlap rather than teleporting followers',()=>{
  const scene=createTownScene('4,1');let trail=createTownTrail(scene,scene.entry);
  for(const direction of ['north','north','east'])trail=move(scene,trail,direction);
  for(const direction of ['west','east','west','east']){const before=clone(trail);trail=move(scene,trail,direction);assert.deepEqual(trail.points.slice(1),before.points.slice(0,3));assertChain(scene,trail);}
  assert.ok(new Set(trail.points.map(p=>p.x+','+p.y)).size<4,'A reversal should retain its overlapping historical cells.');
  trail=move(scene,trail,'north');trail=move(scene,trail,'north');assertChain(scene,trail);
});

test('a one-tile-wide lane uses a connected queue and two-cell lanes overlap safely',()=>{
  const lane=corridor(4);let trail=createTownTrail(lane,lane.entry);assert.deepEqual(trail.points,[{x:0,y:3},{x:0,y:2},{x:0,y:1},{x:0,y:0}]);
  for(const y of [2,1,0]){const before=clone(trail);trail=advanceTownTrail(lane,trail,before.points[0],{x:0,y});assert.deepEqual(trail.points.slice(1),before.points.slice(0,3));assertChain(lane,trail);}
  const short=corridor(2),seed=createTownTrail(short,short.entry);assertChain(short,seed);assert.ok(seed.points.every(p=>p.x===0&&p.y>=0&&p.y<=1));const reversed=advanceTownTrail(short,seed,{x:0,y:1},{x:0,y:0});assertChain(short,reversed);
});

test('an isolated walkable cell keeps the whole train local instead of seeking distant tiles',()=>{
  const scene={id:'island',width:7,height:7,entry:{x:3,y:3},tiles:[{x:3,y:3,walkable:true},{x:6,y:6,walkable:true}]},trail=createTownTrail(scene,scene.entry);assert.deepEqual(trail.points,Array.from({length:4},()=>({x:3,y:3})));assertChain(scene,trail);assert.deepEqual(advanceTownTrail(scene,trail,scene.entry,scene.entry),trail);
});

test('changing party size preserves the leading train and extends only its connected tail',()=>{
  const scene=createTownScene('4,1');let trail=createTownTrail(scene,scene.entry,1);trail=move(scene,move(scene,trail,'north',1),'north',1);const before=clone(trail),followers=getTownFollowers(scene,trail,trail.points[0],3);
  assert.deepEqual(followers[0],before.points[1]);assert.equal(followers.length,3);assert.deepEqual(trail,before);assertChain(scene,{townId:scene.id,points:[trail.points[0],...followers]});
  const next=move(scene,trail,'east',3);assert.deepEqual(next.points.slice(1),[before.points[0],...followers.slice(0,2)]);assertChain(scene,next);assert.deepEqual(getTownFollowers(scene,next,next.points[0],1),[next.points[1]]);
});

test('follower counts remain between zero and three even for excessive or invalid requests',()=>{
  const scene=createTownScene('4,1');for(const[count,expected]of [[0,0],[1,1],[2,2],[3,3],[100,3],[-3,0],[2.9,2],[NaN,3]]){const trail=createTownTrail(scene,scene.entry,count);assert.equal(trail.points.length,expected+1);assert.equal(getTownFollowers(scene,trail,scene.entry,count).length,expected);const advanced=move(scene,trail,'north',count);assertChain(scene,advanced,expected);}
});

test('a new town, teleport, or disconnected trail reseeds a safe local chain',()=>{
  const old=createTownScene('4,1'),town=createTownScene('7,4'),trail=createTownTrail(old,old.entry),position={x:2,y:1};
  assert.deepEqual(getTownFollowers(town,trail,town.entry),createTownTrail(town,town.entry).points.slice(1));
  assert.deepEqual(advanceTownTrail(old,trail,old.entry,position),createTownTrail(old,position));
  assert.deepEqual(getTownFollowers(old,trail,position),createTownTrail(old,position).points.slice(1));
  const broken={townId:old.id,points:[old.entry,{x:4,y:1},{x:2,y:1}]};assert.deepEqual(getTownFollowers(old,broken,old.entry),createTownTrail(old,old.entry).points.slice(1));
  assert.deepEqual(advanceTownTrail(old,trail,null,position),createTownTrail(old,position));
});

test('invalid positions and unusable scenes return bounded safe results',()=>{
  const scene=createTownScene('4,1');for(const trail of [null,{},[],{townId:scene.id,points:[]},{townId:scene.id,points:Array(100).fill(scene.entry)}])assert.deepEqual(getTownFollowers(scene,trail,{x:99,y:99}),createTownTrail(scene,scene.entry).points.slice(1));
  assert.deepEqual(createTownTrail(null,null),{townId:null,points:[]});assert.deepEqual(getTownFollowers(null,null,null),[]);assert.deepEqual(advanceTownTrail(null,null,null,null),{townId:null,points:[]});
});

test('returned points are independent copies and no source trail is mutated',()=>{
  const scene=createTownScene('4,1'),trail=createTownTrail(scene,scene.entry),before=clone(trail),followers=getTownFollowers(scene,trail,scene.entry),advanced=move(scene,trail,'north');followers[0].x=999;advanced.points[1].y=999;assert.deepEqual(trail,before);assert.deepEqual(scene.entry,{x:3,y:6});
});

test('the town renderer uses exact history cells and renders each real companion once',()=>{
  const scene=createTownScene('4,1');let trail=createTownTrail(scene,scene.entry);for(const direction of ['north','north','east','west'])trail=move(scene,trail,direction);
  const html=renderTown(scene,{position:trail.points[0],trail,sprites:[...sprites,{id:'m4',name:'Fourth',src:'./assets/GR01.svg'}]}),locations=[...html.matchAll(/data-grid-x="(\d)" data-grid-y="(\d)" data-action="tap-map-monster"/g)].map(([,x,y])=>({x:Number(x),y:Number(y)}));
  assert.deepEqual(locations,trail.points.slice(1));assert.equal((html.match(/data-action="tap-map-monster"/g)||[]).length,3);for(const sprite of sprites)assert.equal((html.match(new RegExp('data-id="'+sprite.id+'"','g'))||[]).length,1);assert.doesNotMatch(html,/data-id="m4"/);
});

test('a long deterministic route keeps three followers on the immediate historical path around collisions',()=>{
  const scene=createTownScene('2,7');let trail=createTownTrail(scene,scene.entry);const before=JSON.stringify(scene),directions=['north','east','south','west'];
  for(let i=0;i<1000;i++){const previous=clone(trail),direction=directions[(i*13+Math.floor(i/7))%4],next=moveTown(scene,trail.points[0],direction);trail=advanceTownTrail(scene,trail,trail.points[0],next);assertChain(scene,trail);if(distance(next,previous.points[0])===1)assert.deepEqual(trail.points.slice(1),previous.points.slice(0,3));else assert.deepEqual(trail,previous);}
  assert.equal(JSON.stringify(scene),before);
});

console.log('\n'+passed+' town trail checks passed.');
