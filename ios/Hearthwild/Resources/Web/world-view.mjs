import {pixelSpriteFromSource,pixelTileMarkup} from './pixel-art.mjs?v=8.2';
const DIRECTIONS = [
  {id:'north',label:'North',dx:0,dy:-1},
  {id:'east',label:'East',dx:1,dy:0},
  {id:'south',label:'South',dx:0,dy:1},
  {id:'west',label:'West',dx:-1,dy:0}
];
const HABITATS = {
  Greenway:{name:'Greenway',className:'greenway',family:'Grove'},
  Warmstone:{name:'Warmstone',className:'warmstone',family:'Ember'},
  Oddfen:{name:'Oddfen',className:'oddfen',family:'Odd'},
  Clockwork:{name:'Clockwork',className:'clockwork',family:'Gear'}
};
const TYPES = new Set(['home','town','checkpoint','wild','path']);
const TOWN_STAGES = new Set(['dark','lit','restored']);
const escape = value => String(value ?? '').replace(/[&<>"']/g, character => ({
  '&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'
}[character]));
const bounded = (value,min,max,fallback=min) => Number.isFinite(Number(value)) ? Math.max(min,Math.min(max,Number(value))) : fallback;
const coordinate = value => Number.isInteger(value) && value>=0 && value<9 ? value : null;
const positionKey = (x,y) => x+','+y;
const svg = paths => '<svg viewBox="0 0 56 56" fill="none" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true" focusable="false">'+paths+'</svg>';
const ICONS = {
  home:svg('<path d="M13 28h30v20H13Z" fill="#d7c58d" stroke="#29493d" stroke-width="3"/><path d="m8 29 20-17 21 17-5 4-16-13-15 13Z" fill="#63825b" stroke="#29493d" stroke-width="3"/><path d="M24 35h8v13h-8Z" fill="#a78b63" stroke="#29493d" stroke-width="2"/><path d="M16 33h6v7h-6Zm20 0h5v7h-5Z" fill="#f6d58e" stroke="#29493d" stroke-width="1.5"/><path d="M37 13h5v10l-5-4Z" fill="#809071" stroke="#29493d" stroke-width="2"/>'),
  town:svg('<path d="M6 31h19v17H6Zm24-7h21v24H30Z" fill="#ddc999" stroke="#29493d" stroke-width="2.5"/><path d="m3 32 12-12 13 12m-1-7 14-13 13 13" fill="#a78068" stroke="#29493d" stroke-width="3"/><path d="M13 38h5v10h-5Zm24-4h7v14h-7Z" fill="#8b9c73" stroke="#29493d" stroke-width="2"/><path d="M33 28h4v5h-4Zm12 0h4v5h-4Z" fill="#ffe29c" stroke="#29493d" stroke-width="1.5"/><path d="M24 46h6" stroke="#c1b17a" stroke-width="4"/>'),
  checkpoint:svg('<path d="M28 13v33" stroke="#29493d" stroke-width="4"/><path d="M29 14h15l-5 7 5 7H29Z" fill="#edbd70" stroke="#29493d" stroke-width="2.5"/><path d="M15 45h26l4 6H11Z" fill="#a4af8a" stroke="#29493d" stroke-width="2.5"/><circle cx="28" cy="11" r="3" fill="#f5d79b" stroke="#29493d" stroke-width="2"/>'),
  path:svg('<path d="M23 0c-8 13 20 16 12 29-6 10-16 14-13 27" stroke="#7e8c66" stroke-width="17"/><path d="M23 0c-8 13 20 16 12 29-6 10-16 14-13 27" stroke="#d9c496" stroke-width="13"/><path d="m8 17 3-4m34 24 4 2" stroke="#93a77c" stroke-width="3"/>'),
  greenway:svg('<path d="M13 43h30" stroke="#9bab7a" stroke-width="4"/><path d="M17 38v10m20-15v15" stroke="#385342" stroke-width="3"/><path d="m17 8-11 22h5l-7 11h26l-7-11h5Zm20 7-10 19h5l-6 10h24l-7-10h4Z" fill="#7aa775" stroke="#355b44" stroke-width="2.5"/><path d="m17 13-4 10m24-3-3 7" stroke="#a4c18b" stroke-width="2.5"/>'),
  warmstone:svg('<path d="m3 44 17-29 13 20 7-12 14 24Z" fill="#c49b79" stroke="#755d4e" stroke-width="2.5"/><path d="m14 25 6-10 7 11-6-2-4 3Zm21 6 5-8 5 9-6-2Z" fill="#e6c797" stroke="#755d4e" stroke-width="2"/><path d="M8 48h38" stroke="#cfb27f" stroke-width="3"/><path d="M39 46c-5-5 1-8 2-13 6 5 9 13 2 14" fill="#f7c778" stroke="#98714f" stroke-width="1.8"/>'),
  oddfen:svg('<path d="M4 42c9-6 13 5 23 0s17-4 25 1" stroke="#8da5b3" stroke-width="5"/><path d="M16 31v14m25-19v16" stroke="#d1c9a2" stroke-width="5"/><path d="M5 31c1-12 18-17 24 0Zm26-5c3-12 17-12 21 0Z" fill="#b99cbc" stroke="#665d79" stroke-width="2.5"/><circle cx="14" cy="25" r="2.5" fill="#f5dbc4"/><circle cx="23" cy="28" r="2" fill="#f5dbc4"/><circle cx="41" cy="20" r="2" fill="#f5dbc4"/><path d="m7 45-2-8m25 9 2-7m15 9 2-5" stroke="#719b81" stroke-width="2.5"/>'),
  clockwork:svg('<path d="M11 47V25h10v22m14 0V17h11v30" fill="#b5ad8d" stroke="#606b61" stroke-width="2.5"/><path d="M8 25h16v-7H8Zm24-8h17v-7H32Z" fill="#d0bc91" stroke="#606b61" stroke-width="2.5"/><path d="M21 32c5-9 11-9 15 0" stroke="#9da792" stroke-width="7"/><path d="M22 32c4-7 9-7 13 0" stroke="#606b61" stroke-width="2"/><path d="M7 48h42" stroke="#a5ac8c" stroke-width="4"/><path d="m14 31 4 2m20-8 5 2m-29 9 4 1m20-5 5 2" stroke="#7a826e" stroke-width="1.5"/>'),
  cloud:svg('<path d="M7 34c-6-9 4-21 14-18 5-12 25-11 28 4 9 1 12 14 4 19-8 6-36 7-46-5Z" fill="#c3d1c3" stroke="#9cafaa" stroke-width="2"/><path d="M10 30c5-4 11-4 14 0m8-10c6-1 11 2 13 7" stroke="#e0e7d3" stroke-width="2.5"/><path d="M15 43c7 3 17 2 23 0" stroke="#91a99f" stroke-width="2"/>'),
  traveler:svg('<path d="M28 6c-8 0-14 6-14 14 0 11 14 27 14 27s14-16 14-27c0-8-6-14-14-14Z" fill="#f7c778" stroke="#3b5140" stroke-width="3"/><circle cx="28" cy="20" r="7.5" fill="#fff0ba" stroke="#806d47" stroke-width="2"/><path d="M25 18v1m6-1v1m-6 4q3 3 6 0" stroke="#3b5140" stroke-width="2"/>'),
  lock:svg('<path d="M19 25v-6a9 9 0 0 1 18 0v6" stroke="currentColor" stroke-width="4"/><path d="M15 25h26v22H15Z" fill="currentColor"/><circle cx="28" cy="35" r="3" fill="#f4e9c9"/><path d="M28 36v5" stroke="#f4e9c9" stroke-width="2"/>'),
  feather:svg('<path d="M45 8C24 7 10 20 13 37c17 3 31-11 32-29Z" fill="#e9d3a0" stroke="#4e6550" stroke-width="3"/><path d="M9 48 36 21m-15 15-1-10m8 3 10-1" stroke="#4e6550" stroke-width="2.5"/>'),
  lantern:svg('<path d="M18 20h20l-3 26H21Z" fill="currentColor" stroke="#4e6550" stroke-width="3"/><path d="m15 20 13-9 13 9M28 10V5m-6 43h12" stroke="#4e6550" stroke-width="3"/><path d="M28 26v12" stroke="#fff0ba" stroke-width="4"/>'),
  compass:svg('<circle cx="28" cy="28" r="22" fill="#183e35" stroke="#a3b58a" stroke-width="2"/><path d="m28 10 6 18-6 18-6-18Z" fill="#f1c779" stroke="#a3b58a" stroke-width="1.5"/><path d="m10 28 18-6 18 6-18 6Z" fill="#9eb78f" opacity=".65"/><circle cx="28" cy="28" r="3" fill="#f5edcf"/>')
};

function normalize(view) {
  const source=view&&typeof view==='object'?view:{};
  const x=coordinate(source.x)??4,y=coordinate(source.y)??4;
  const byPosition=new Map();
  if(Array.isArray(source.tiles))for(const tile of source.tiles){
    if(tile&&coordinate(tile.x)!==null&&coordinate(tile.y)!==null)byPosition.set(positionKey(tile.x,tile.y),tile);
  }
  const tiles=[];
  for(let ty=0;ty<9;ty++)for(let tx=0;tx<9;tx++){
    const tile=byPosition.get(positionKey(tx,ty));
    tiles.push(tile?{...tile,x:tx,y:ty}:{id:positionKey(tx,ty),x:tx,y:ty,revealed:false,visited:false});
  }
  const current=source.current&&typeof source.current==='object'?source.current:tiles.find(tile=>tile.x===x&&tile.y===y);
  return {...source,x,y,tiles,current,direction:DIRECTIONS.some(d=>d.id===source.direction)?source.direction:'north',
    checkpoints:Array.isArray(source.checkpoints)?source.checkpoints:[],towns:Array.isArray(source.towns)?source.towns:[]};
}

function tileMarkup(tile,world,restorationLevel){
  const regionRow=Math.min(2,restorationLevel);
  if(!tile.revealed)return '<div class="world-tile world-fog" aria-hidden="true">'+pixelTileMarkup(7,regionRow,'world-terrain')+'</div>';
  const type=TYPES.has(tile.type)?tile.type:'wild',habitat=HABITATS[tile.habitat]||HABITATS.Greenway;
  const here=tile.x===world.x&&tile.y===world.y,gate=tile.requiredFamily&&tile.blocked;
  const townStage=type==='town'&&TOWN_STAGES.has(tile.townStage)?tile.townStage:null;
  const index=type==='wild'?{Greenway:0,Warmstone:1,Oddfen:2,Clockwork:3}[tile.habitat]??0:type==='path'?4:type==='checkpoint'?6:5;
  const row=type==='home'?2:townStage?{dark:0,lit:1,restored:2}[townStage]:regionRow;
  return '<div class="world-tile world-'+habitat.className+' world-type-'+type+(townStage?' world-town-'+townStage:'')+(tile.visited?' world-visited':'')+(here?' world-current':'')+(gate?' world-gated':'')+'" aria-hidden="true">'+pixelTileMarkup(index,row,'world-terrain')+(gate?'<span class="world-gate-mark">'+ICONS.lock+'</span>':'')+(townStage?'<span class="world-town-light">'+ICONS.lantern+'</span>':'')+'</div>';
}

function routeInfo(world,busy){
  const direction=DIRECTIONS.find(item=>item.id===world.direction),tx=world.x+direction.dx,ty=world.y+direction.dy;
  const tile=world.tiles.find(item=>item.x===tx&&item.y===ty),raw=world.nextRoute?.tile||world.nextRoute||tile||null;
  const route=raw&&typeof raw==='object'?{...tile,...raw}:tile,edge=coordinate(tx)===null||coordinate(ty)===null,visible=!edge&&tile?.revealed;
  const blocked=!!route?.blocked;
  const name=edge?'World’s edge':visible?(route?.name||'The trail ahead'):'Cloud cover';
  const reason=busy?'Finish your encounter before traveling.':edge?'Choose another direction to keep exploring.':blocked?(visible?(route?.blockReason||'Bring a '+(route?.requiredFamily||'matching')+' companion.'):'This route is blocked. Choose another path.'):visible&&route?.requiredFamily?route.requiredFamily+' companion ready.':world.traveling?'Your steps carry you '+direction.label.toLowerCase()+'.':'Choose a direction, then set off.';
  return {direction,route,name,reason,blocked,edge,disabled:!!busy||!!world.traveling||edge||blocked};
}

function knownPlaces(world,zoomFeathers,busy){
  const visible=new Map(world.tiles.filter(tile=>tile.revealed&&tile.visited).map(tile=>[positionKey(tile.x,tile.y),tile]));
  const points=[...world.towns,...world.checkpoints].filter(point=>point&&coordinate(point.x)!==null&&coordinate(point.y)!==null&&visible.has(positionKey(point.x,point.y)));
  const unique=new Map(points.map(point=>[positionKey(point.x,point.y),point]));
  if(!unique.size)return '<div class="world-no-places"><h3>A road full of possibilities.</h3><p>Visit a town or checkpoint to remember it. A Zoom feather can bring you back.</p></div>';
  return '<div class="world-place-list">'+[...unique.values()].map(point=>{
    const tile=visible.get(positionKey(point.x,point.y)),here=point.x===world.x&&point.y===world.y;
    const type=TYPES.has(tile.type)?tile.type:'checkpoint',stage=point.townStage||tile.townStage;
    const locked=type==='town'&&(stage==='dark'||point.zoomOpen===false||tile.zoomOpen===false);
    const canZoom=!locked&&!busy&&!here&&point.canZoom!==false&&zoomFeathers>0,name=point.name||tile.name||'A remembered place';
    return '<article class="world-place'+(locked?' world-place-unlit':'')+'"><span class="world-place-symbol">'+(ICONS[type]||ICONS.checkpoint)+'</span><div class="world-place-copy"><p class="world-small-label">'+(type==='home'?'HOME':type==='town'?'TOWN':'CHECKPOINT')+(here?' · HERE':'')+'</p><h3>'+escape(name)+'</h3><p>'+escape(locked?'Relight the town to open supplies and Zoom.':stage==='restored'?'A thriving partnership.':type==='town'?'A place to restock and rebuild.':'A familiar light along the road.')+'</p></div>'+(locked?'<span class="world-place-locked">Lantern unlit</span>':'<button type="button" class="button secondary compact world-zoom-button" data-action="world-zoom" data-tile="'+point.x+','+point.y+'" aria-label="'+escape(here?'Already at '+name:'Use one Zoom feather to travel to '+name)+'"'+(canZoom?'':' disabled')+'>'+(here?'Here':ICONS.feather+'<span>Zoom · 1</span>')+'</button>')+'</article>';
  }).join('')+'</div>';
}

export function renderWorldPlaces(worldView,{zoomFeathers=0,busy=false}={}){
  const world=normalize(worldView),feathers=Math.floor(bounded(zoomFeathers,0,99999,0));
  return '<section class="world-places"><p class="world-places-intro">'+feathers+' Zoom '+(feathers===1?'feather':'feathers')+'. Each journey uses one feather. Only visited landmarks can bring you back.</p>'+knownPlaces(world,feathers,!!busy)+'</section>';
}

function spriteSource(src){
  return typeof src==='string'&&/^(?:\.\/|\/)?assets\/[A-Z]{2}\d{2}(?:-(?:baby|young))?\.svg(?:\?[A-Za-z0-9_=&.-]+)?$/.test(src)?src:'./assets/GR05-baby.svg';
}

function monsterTeam(sprites,fallback,busy){
  const team=(Array.isArray(sprites)?sprites.filter(monster=>monster&&typeof monster==='object'):[fallback||{}]).slice(0,3);
  const formations=team.length===1?[[50,48,76,80]]:team.length===2?[[28,51,44,66],[72,51,44,66]]:[[50,27,44,44],[26,71,44,44],[74,71,44,44]];
  return '<div class="world-monster-team" data-team-size="'+team.length+'">'+team.map((monster,index)=>{
    const[x,y,width,height]=formations[index],name=monster.name||'Your companion';
    return '<button type="button" class="world-monster'+(monster.tapped?' is-tapped':'')+'" style="left:'+x+'%;top:'+y+'%;width:'+width+'%;height:'+height+'%" data-action="tap-map-monster" data-id="'+escape(monster.id||'')+'" aria-label="'+escape('Pet '+name+' on the trail')+'"'+(busy?' disabled':'')+'><span class="world-monster-shadow"></span>'+pixelSpriteFromSource(spriteSource(monster.src),{className:'world-monster-art'})+'</button>';
  }).join('')+'</div>';
}

export function renderWorld(worldView,{zoomFeathers=0,busy=false,sprite={},sprites,zoom=1,restorationLevel=0}={}){
  const world=normalize(worldView),feathers=Math.floor(bounded(zoomFeathers,0,99999,0)),scale=bounded(zoom,.65,3,1);
  const restoration=Math.floor(bounded(restorationLevel,0,3,0));
  const current=world.current||{},habitat=HABITATS[current.habitat]||HABITATS.Greenway;
  const known=world.tiles.filter(tile=>tile.revealed).length,visited=world.tiles.filter(tile=>tile.revealed&&tile.visited).length,route=routeInfo(world,!!busy);
  const stepsPerTile=Math.max(1,Math.floor(bounded(world.stepsPerTile,1,10000,300))),remainder=Math.floor(bounded(world.stepRemainder,0,stepsPerTile-1,0));
  const currentName=current.name||'Hearthwild',px=(world.x+.5)/9*100,py=(world.y+.5)/9*100;
  const mapLabel='Your virtual world: '+known+' of 81 tiles revealed and '+visited+' visited. You are at '+currentName+'. North is at the top.';
  const town=current.type==='town',shop=(current.type==='home'||town)&&current.shopOpen!==false&&current.townStage!=='dark';
  const currentAction=town?'world-enter-town':shop?'world-shop':null,currentActionLabel=town?'Enter town':shop?'Supplies':'';
  return '<section class="world-view world-restoration-'+restoration+'" aria-label="Your own little world"><header class="world-hud"><div class="world-hud-place"><p>'+escape(habitat.name)+(town?' · '+(current.townStage==='dark'?'Lantern unlit':current.townStage==='restored'?'Thriving town':'Town relit'):'')+'</p><h1>'+escape(currentName)+'</h1></div><button type="button" class="world-hud-button world-places-button" data-action="world-places" aria-label="Places and Zoom, '+feathers+' '+(feathers===1?'feather':'feathers')+'">'+ICONS.feather+'<span>'+feathers+'</span></button></header>'+
    '<div class="world-map-viewport" data-world-viewport><div class="world-map-canvas" data-world-canvas data-player-x="'+px+'" data-player-y="'+py+'" data-zoom="'+scale+'" style="--map-zoom:'+scale+';--player-x:'+px+'%;--player-y:'+py+'%;--pan-x:0px;--pan-y:0px"><div class="world-map" role="img" aria-label="'+escape(mapLabel)+'">'+world.tiles.map(tile=>tileMarkup(tile,world,restoration)).join('')+'</div><div class="world-team-anchor" style="left:'+px+'%;top:'+py+'%">'+monsterTeam(sprites,sprite,!!busy)+'</div></div>'+
    '<div class="world-map-zoom" role="group" aria-label="Map zoom"><button type="button" class="world-hud-button" data-action="map-zoom-in" aria-label="Zoom in"'+(scale>=3?' disabled':'')+'>+</button><output data-world-zoom-label aria-label="Map zoom">'+Math.round(scale*100)+'%</output><button type="button" class="world-hud-button" data-action="map-zoom-out" aria-label="Zoom out"'+(scale<=.65?' disabled':'')+'>−</button></div>'+
    '<div class="world-compass" role="group" aria-label="Choose a virtual travel direction">'+DIRECTIONS.map(item=>'<button type="button" class="world-direction world-direction-'+item.id+(item.id===world.direction?' selected':'')+'" data-action="world-direction" data-direction="'+item.id+'" aria-label="Travel '+item.label.toLowerCase()+'" aria-pressed="'+(item.id===world.direction)+'"'+(busy?' disabled':'')+'>'+item.label[0]+'</button>').join('')+'<span class="world-compass-center" aria-hidden="true">'+ICONS.compass+'</span></div>'+
    (currentAction?'<button type="button" class="world-location-action" data-action="'+currentAction+'"'+(busy&&currentAction==='world-shop'?' disabled':'')+'>'+(town?ICONS.lantern:ICONS.home)+'<span>'+currentActionLabel+'</span></button>':'')+'<span class="world-map-hint">Drag to look · Pinch to zoom</span></div>'+
    '<footer class="world-travel-hud"><div class="world-route-line'+(route.blocked||route.edge?' blocked':'')+'"><div><strong>'+route.direction.label+' · '+escape(route.name)+'</strong><p title="'+escape(route.reason)+'">'+escape(route.reason)+'</p></div><span class="world-step-count">'+remainder+' / '+stepsPerTile+'</span></div><div class="world-travel-progress" role="progressbar" aria-label="Steps to the next world tile" aria-valuemin="0" aria-valuemax="'+stepsPerTile+'" aria-valuenow="'+remainder+'"><span style="width:'+(remainder/stepsPerTile*100)+'%"></span></div><div class="world-start-stop"><button type="button" class="button primary" data-action="world-start"'+(route.disabled?' disabled':'')+'>Set off '+route.direction.label.toLowerCase()+'</button><button type="button" class="button secondary" data-action="world-stop"'+(!world.traveling||busy?' disabled':'')+'>Make camp</button></div></footer></section>';
}

export function mountWorldMap(container,{onZoom}={}){
  const viewport=container?.matches?.('[data-world-viewport]')?container:container?.querySelector?.('[data-world-viewport]');
  const canvas=viewport?.querySelector('[data-world-canvas]');
  if(!viewport||!canvas)return ()=>{};
  const label=viewport.querySelector('[data-world-zoom-label]'),pointers=new Map();
  const host=viewport.ownerDocument?.defaultView||globalThis;
  let scale=bounded(canvas.dataset.zoom,.65,3,1),pan={x:0,y:0},gesture=null,wheelTimer=null,disposed=false;
  const player={x:bounded(canvas.dataset.playerX,0,100,50)/100,y:bounded(canvas.dataset.playerY,0,100,50)/100};
  let size=504;
  const distance=(a,b)=>Math.hypot(a.x-b.x,a.y-b.y);
  const midpoint=(a,b)=>({x:(a.x+b.x)/2,y:(a.y+b.y)/2});
  const local=point=>{const rect=viewport.getBoundingClientRect();return {x:point.x-rect.left-rect.width/2,y:point.y-rect.top-rect.height/2};};
  function paint(){
    pan.x=bounded(pan.x,-(1-player.x)*size*scale-30,player.x*size*scale+30,0);
    pan.y=bounded(pan.y,-(1-player.y)*size*scale-30,player.y*size*scale+30,0);
    canvas.style.setProperty('--map-zoom',String(scale));canvas.style.setProperty('--pan-x',pan.x+'px');canvas.style.setProperty('--pan-y',pan.y+'px');canvas.dataset.zoom=String(scale);
    if(label)label.textContent=Math.round(scale*100)+'%';
    const zoomIn=viewport.querySelector('[data-action="map-zoom-in"]'),zoomOut=viewport.querySelector('[data-action="map-zoom-out"]');
    if(zoomIn)zoomIn.disabled=scale>=3;if(zoomOut)zoomOut.disabled=scale<=.65;
  }
  function resize(){if(disposed)return;const rect=viewport.getBoundingClientRect();size=bounded(Math.min(rect.width,rect.height)*1.5,320,680,504);canvas.style.setProperty('--world-size',size+'px');paint();}
  function snapshot(){
    const points=[...pointers.values()];
    if(points.length>=2)gesture={type:'pinch',distance:Math.max(1,distance(points[0],points[1])),center:local(midpoint(points[0],points[1])),scale,pan:{...pan}};
    else if(points.length===1)gesture={type:'pan',point:points[0],pan:{...pan}};
    else gesture=null;
  }
  function down(event){
    if(event.target?.closest?.('button,a,input,select')||event.button>0)return;
    event.preventDefault();pointers.set(event.pointerId,{x:event.clientX,y:event.clientY});
    try{viewport.setPointerCapture(event.pointerId);}catch{}
    snapshot();viewport.classList.add('is-panning');
  }
  function move(event){
    if(!pointers.has(event.pointerId)||!gesture)return;
    event.preventDefault();pointers.set(event.pointerId,{x:event.clientX,y:event.clientY});
    const points=[...pointers.values()];
    if(gesture.type==='pinch'&&points.length>=2){
      const center=local(midpoint(points[0],points[1]));scale=bounded(gesture.scale*distance(points[0],points[1])/gesture.distance,.65,3,1);
      const ratio=scale/gesture.scale;pan={x:center.x-(gesture.center.x-gesture.pan.x)*ratio,y:center.y-(gesture.center.y-gesture.pan.y)*ratio};
    }else if(gesture.type==='pan'&&points[0])pan={x:gesture.pan.x+points[0].x-gesture.point.x,y:gesture.pan.y+points[0].y-gesture.point.y};
    paint();
  }
  function up(event){
    if(!pointers.has(event.pointerId))return;
    pointers.delete(event.pointerId);try{viewport.releasePointerCapture(event.pointerId);}catch{}
    snapshot();if(!pointers.size){viewport.classList.remove('is-panning');if(typeof onZoom==='function')onZoom(scale);}
  }
  function wheel(event){
    if(event.target?.closest?.('button,a,input,select'))return;
    event.preventDefault();const center=local({x:event.clientX,y:event.clientY}),next=bounded(scale*Math.exp(-event.deltaY*.002),.65,3,1),ratio=next/scale;
    pan={x:center.x-(center.x-pan.x)*ratio,y:center.y-(center.y-pan.y)*ratio};scale=next;paint();
    if(wheelTimer!==null)host.clearTimeout(wheelTimer);wheelTimer=host.setTimeout(()=>{wheelTimer=null;if(!disposed&&typeof onZoom==='function')onZoom(scale);},140);
  }
  const listeners=[['pointerdown',down],['pointermove',move],['pointerup',up],['pointercancel',up],['lostpointercapture',up],['wheel',wheel]];
  for(const[type,handler]of listeners)viewport.addEventListener(type,handler,{passive:false});
  const observer=typeof host.ResizeObserver==='function'?new host.ResizeObserver(resize):null;
  if(observer)observer.observe(viewport);else host.addEventListener?.('resize',resize);
  resize();
  return ()=>{disposed=true;for(const[type,handler]of listeners)viewport.removeEventListener(type,handler);if(observer)observer.disconnect();else host.removeEventListener?.('resize',resize);if(wheelTimer!==null)host.clearTimeout(wheelTimer);for(const id of pointers.keys())try{viewport.releasePointerCapture(id);}catch{}pointers.clear();viewport.classList.remove('is-panning');};
}
