// A small virtual world. Coordinates are game tiles, never GPS positions.
export const WORLD_SIZE=9;
export const STEPS_PER_TILE=300;
export const WORLD_DIRECTIONS={north:{x:0,y:-1},east:{x:1,y:0},south:{x:0,y:1},west:{x:-1,y:0}};
const HOME='4,4';
const LANDMARKS={
  '4,4':{type:'home',name:'Hearthwild',habitat:'Greenway',description:'Your little home Hearth. A warm window, a safe return, and room for new friends.'},
  '4,1':{type:'town',name:'Lanternford',habitat:'Greenway',description:'Lanterns sway above a quiet river market. The townsfolk welcome careful monster keepers.'},
  '7,4':{type:'town',name:'Copperbell',habitat:'Clockwork',description:'A cheerful workshop town where little brass bells ring above the shop doors.'},
  '2,7':{type:'town',name:'Mossmarket',habitat:'Oddfen',description:'A floating boardwalk market full of odd trinkets, soft moss, and improbable stories.'},
  '1,2':{type:'checkpoint',name:'Bellroot Shrine',habitat:'Greenway',description:'An old root arches around a softly chiming bell. Its beacon remembers your visit.'},
  '7,1':{type:'checkpoint',name:'Emberwatch',habitat:'Warmstone',description:'A sheltered lookout above warm red stones. Its beacon shines like a little ember.'},
  '4,7':{type:'checkpoint',name:'Mistwell',habitat:'Oddfen',description:'A stone well glimmers through the marsh mist. Its beacon points the way home.'},
  '7,7':{type:'checkpoint',name:'Brass Beacon',habitat:'Clockwork',description:'A clockwork tower keeps gentle time. Its brass beacon welcomes returning travelers.'},
  '1,5':{type:'checkpoint',name:'Moonbend',habitat:'Oddfen',description:'The path curves around a silver pond. A small beacon waits beneath the willows.'}
};
const WILD_NAMES={Greenway:['Dewmoss Meadow','Whisperleaf Path','Clover Hollow','Dapplewood'],Warmstone:['Sunbaked Steps','Cinder Hollow','Warmstone Rise','Ambercrag'],Oddfen:['Muddle Marsh','Frogwhistle Fen','Wobblewater','Moonmoss Mire'],Clockwork:['Cogflower Fields','Brassgrass Reach','Tinkertop Trail','Keycap Hollow']};
const DESCRIPTIONS={Greenway:'Leafy paths shelter Grove companions and curious little travelers.',Warmstone:'Warm rocks and glowing hollows make a home for Ember monsters.',Oddfen:'Misty pools and crooked boardwalks are home to delightfully odd monsters.',Clockwork:'Brassgrass and forgotten workshops shelter clever Gear companions.'};
const FAMILY_PREFIX={GR:'Grove',EM:'Ember',OD:'Odd',GE:'Gear'};
const isLandmark=tile=>['home','town','checkpoint'].includes(tile.type);
const townLit=(story,id)=>story===undefined||story?.towns?.[id]?.light===true;
const isRoad=(x,y)=>x===4||y===4||(y===1&&x>=4&&x<=7)||(y===7&&x>=2&&x<=7)||(x===1&&y>=2&&y<=5);
const inside=(x,y)=>Number.isInteger(x)&&Number.isInteger(y)&&x>=0&&y>=0&&x<WORLD_SIZE&&y<WORLD_SIZE;
const tileId=(x,y)=>x+','+y;
const unique=list=>[...new Set(list)];
function hash(seed,x,y){let n=(seed^Math.imul(x+1,374761393)^Math.imul(y+1,668265263))>>>0;n=Math.imul(n^(n>>>13),1274126177);return (n^(n>>>16))>>>0;}
function normalizeSeed(value){const n=Number(value);return (Number.isFinite(n)?n>>>0:1)||1;}
function reveal(world,x,y){world.revealed=unique([...world.revealed,tileId(x,y),...Object.values(WORLD_DIRECTIONS).map(d=>({x:x+d.x,y:y+d.y})).filter(p=>inside(p.x,p.y)).map(p=>tileId(p.x,p.y))]);}
function worldNote(world,text){world.log.unshift(text);world.log=world.log.slice(0,12);}
export function createWorld(seed=1){
  const world={version:1,seed:normalizeSeed(seed),x:4,y:4,direction:'north',traveling:false,stepRemainder:0,revealed:[],visited:[HOME],checkpoints:[HOME],towns:[HOME],log:['Your Hearth is the first light on a cloud-covered map.']};
  reveal(world,4,4);return world;
}
export function getWorldTile(seed,x,y){
  if(!inside(x,y))return null;
  const id=tileId(x,y),landmark=LANDMARKS[id],n=hash(normalizeSeed(seed),x,y);
  let habitat=x>=6?(y<=3?'Warmstone':'Clockwork'):y>=6?'Oddfen':'Greenway';
  if(n%7===0)habitat=['Greenway','Warmstone','Oddfen','Clockwork'][(n>>>8)%4];
  const tile=landmark||(isRoad(x,y)?{type:'path',name:'Wayfarer Road',habitat,description:'A clear, friendly road. Any traveling party can follow this route.'}:{type:'wild',name:WILD_NAMES[habitat][(n>>>16)%4],habitat,description:DESCRIPTIONS[habitat]});
  const requiredFamily=tile.type!=='wild'?null:tile.habitat==='Warmstone'?'Ember':tile.habitat==='Oddfen'?'Odd':tile.habitat==='Clockwork'?'Gear':n%3===0?'Grove':null;
  return {id,x,y,...tile,biome:tile.habitat==='Warmstone'?'Warmstone':'Greenway',requiredFamily};
}
export function worldTileAccess(tile,families=[]){const blocked=!!tile.requiredFamily&&!families.includes(tile.requiredFamily);return {...tile,blocked,blockReason:blocked?'Bring a '+tile.requiredFamily+' companion in your traveling party to cross this terrain.':''};}
function townPresentation(tile,state){
  const isTown=tile.type==='town',saved=state.story?.towns?.[tile.id],open=tile.type==='home'||isTown&&townLit(state.story,tile.id);
  const stage=tile.type==='home'?'restored':isTown?(saved?.projectComplete?'restored':open?'lit':'dark'):null;
  const description=!isTown?tile.description:stage==='dark'?'The Hearth at '+tile.name+' is dark. Meet its guardian to reopen the shops and Zoom beacon.':stage==='restored'?tile.description+' Recovered craft brings people and monsters together again.':tile.description+' Its Hearth is bright; the town is ready to rebuild its shared craft.';
  return {...tile,description,townStage:stage,shopOpen:open,zoomOpen:state.world.checkpoints.includes(tile.id)};
}
export function getWorldView(state,speciesCatalog={}){
  const world=state.world||createWorld(1),currentId=tileId(world.x,world.y),current=getWorldTile(world.seed,world.x,world.y),revealed=new Set(world.revealed),visited=new Set(world.visited);
  const families=unique((state.party||[]).map(id=>state.monsters?.find(m=>m.id===id)).filter(Boolean).map(m=>speciesCatalog[m.speciesId]?.family||FAMILY_PREFIX[m.speciesId.slice(0,2)]).filter(Boolean));
  const tiles=[];
  for(let y=0;y<WORLD_SIZE;y++)for(let x=0;x<WORLD_SIZE;x++){
    const id=tileId(x,y),known=revealed.has(id),tile=known?townPresentation(worldTileAccess(getWorldTile(world.seed,x,y),families),state):{id,x,y,type:'unknown',name:'Cloud cover',habitat:null,biome:null,requiredFamily:null,blocked:false,blockReason:'',description:'Walk closer to reveal this part of the virtual world.'};
    tiles.push({...tile,revealed:known,visited:visited.has(id),current:id===currentId});
  }
  const checkpoints=world.checkpoints.map(id=>{const[x,y]=id.split(',').map(Number),tile=townPresentation(getWorldTile(world.seed,x,y),state);return {...tile,canZoom:id!==currentId&&!state.battle&&!state.event&&(state.items?.ZoomFeather||0)>0};});
  const towns=world.towns.map(id=>{const[x,y]=id.split(',').map(Number),tile=townPresentation(getWorldTile(world.seed,x,y),state);return {...tile};});
  const delta=WORLD_DIRECTIONS[world.direction];
  const next=getWorldTile(world.seed,world.x+delta.x,world.y+delta.y),nextRoute=next?{...townPresentation(worldTileAccess(next,families),state),direction:world.direction}:{id:null,type:'edge',name:'World’s edge',requiredFamily:null,blocked:true,blockReason:'Choose another direction to stay inside this little world.',description:'Choose another direction to continue.',direction:world.direction};
  return {size:WORLD_SIZE,width:WORLD_SIZE,height:WORLD_SIZE,x:world.x,y:world.y,direction:world.direction,traveling:world.traveling,stepRemainder:world.stepRemainder,stepsPerTile:STEPS_PER_TILE,current:townPresentation(worldTileAccess(current,families),state),tiles,checkpoints,towns,log:[...world.log],canSetOff:!!next&&!nextRoute.blocked,nextRoute,partyFamilies:families};
}
export function advanceWorld(world,steps,families=[],story){
  const result={moved:0,discoveries:[],boundary:false,blocked:false};
  if(!world.traveling||steps<=0)return result;
  const total=world.stepRemainder+steps,count=Math.floor(total/STEPS_PER_TILE),delta=WORLD_DIRECTIONS[world.direction];
  world.stepRemainder=total%STEPS_PER_TILE;
  for(let i=0;i<count;i++){
    const x=world.x+delta.x,y=world.y+delta.y;
    if(!inside(x,y)){world.traveling=false;world.stepRemainder=0;result.boundary=true;worldNote(world,'The path reaches the edge of this little world. Choose a new direction to continue.');break;}
    const tile=getWorldTile(world.seed,x,y),first=!world.visited.includes(tile.id);
    const access=worldTileAccess(tile,families);
    if(access.blocked){world.traveling=false;world.stepRemainder=0;result.blocked=true;worldNote(world,access.blockReason+' Your walking still earns encounters and supplies.');break;}
    world.x=x;world.y=y;result.moved++;
    world.visited=unique([...world.visited,tile.id]);reveal(world,x,y);
    if(first&&isLandmark(tile)){
      if(tile.type!=='town'||townLit(story,tile.id))world.checkpoints=unique([...world.checkpoints,tile.id]);
      if(tile.type==='home'||tile.type==='town')world.towns=unique([...world.towns,tile.id]);
      result.discoveries.push(tile.name);worldNote(world,tile.type==='town'&&!townLit(story,tile.id)?'Discovered '+tile.name+'. Its Hearth is dark. Meet the guardian to restore its light.':'Discovered '+tile.name+'! Its checkpoint is now open for Zoom.');
    }else worldNote(world,'Reached '+tile.name+'.');
    if(!inside(x+delta.x,y+delta.y)){world.traveling=false;world.stepRemainder=0;result.boundary=true;worldNote(world,'The path reaches the edge of this little world. Choose a new direction to continue.');break;}
  }
  return result;
}
export function zoomWorld(world,id){
  const[x,y]=id.split(',').map(Number);world.x=x;world.y=y;world.traveling=false;world.stepRemainder=0;
  worldNote(world,'Zoom brought you safely to '+getWorldTile(world.seed,x,y).name+'.');
}
export function relightWorldTown(world,id){world.checkpoints=unique([...world.checkpoints,id]);const[x,y]=id.split(',').map(Number);worldNote(world,getWorldTile(world.seed,x,y).name+' is bright again. Its checkpoint is open for Zoom.');}
export function validWorld(world,story){
  const validId=id=>typeof id==='string'&&/^[0-8],[0-8]$/.test(id),array=value=>Array.isArray(value)&&value.length<=81&&unique(value).length===value.length&&value.every(validId);
  if(!world||world.version!==1||!Number.isInteger(world.seed)||world.seed<1||world.seed>4294967295||!inside(world.x,world.y)||!Object.hasOwn(WORLD_DIRECTIONS,world.direction)||typeof world.traveling!=='boolean'||!Number.isInteger(world.stepRemainder)||world.stepRemainder<0||world.stepRemainder>=STEPS_PER_TILE)return false;
  if(!['revealed','visited','checkpoints','towns'].every(key=>array(world[key]))||!world.visited.includes(HOME)||!world.checkpoints.includes(HOME)||!world.towns.includes(HOME)||!world.visited.includes(tileId(world.x,world.y)))return false;
  if(world.visited.some(id=>!world.revealed.includes(id))||world.checkpoints.some(id=>!world.visited.includes(id))||world.towns.some(id=>!world.visited.includes(id)))return false;
  const connected=new Set([HOME]),queue=[HOME];
  while(queue.length){const[x,y]=queue.shift().split(',').map(Number);for(const d of Object.values(WORLD_DIRECTIONS)){const id=tileId(x+d.x,y+d.y);if(world.visited.includes(id)&&!connected.has(id)){connected.add(id);queue.push(id);}}}
  if(connected.size!==world.visited.length)return false;
  for(const id of world.checkpoints){const[x,y]=id.split(',').map(Number),tile=getWorldTile(world.seed,x,y);if(!isLandmark(tile)||tile.type==='town'&&!townLit(story,id))return false;}
  for(const id of world.towns){const[x,y]=id.split(',').map(Number);if(!['home','town'].includes(getWorldTile(world.seed,x,y).type))return false;}
  // Every visited tile reveals its immediate neighbors, and every visited landmark is unlocked.
  const expected=createWorld(world.seed);expected.revealed=[];
  for(const id of world.visited){const[x,y]=id.split(',').map(Number),tile=getWorldTile(world.seed,x,y);reveal(expected,x,y);if(isLandmark(tile)&&(tile.type!=='town'||townLit(story,id))&&!world.checkpoints.includes(id))return false;if(['home','town'].includes(tile.type)&&!world.towns.includes(id))return false;}
  if(expected.revealed.length!==world.revealed.length||expected.revealed.some(id=>!world.revealed.includes(id)))return false;
  return Array.isArray(world.log)&&world.log.length<=12&&world.log.every(text=>typeof text==='string'&&text.length>0&&text.length<=300);
}
