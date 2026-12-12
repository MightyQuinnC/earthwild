import {pixelSpriteFromSource,pixelTileMarkup} from './pixel-art.mjs?v=8.2';
import {PET_PHRASES,PET_LESSONS} from './pet-talk.mjs?v=8.2';
import {getTownFollowers} from './town-trail.mjs?v=8.2';
export {createTownTrail,advanceTownTrail,getTownFollowers} from './town-trail.mjs?v=8.2';
const DIRECTIONS={north:{x:0,y:-1,label:'North'},east:{x:1,y:0,label:'East'},south:{x:0,y:1,label:'South'},west:{x:-1,y:0,label:'West'}};
const STAGES=new Set(['dark','lit','restored']);
const escape=value=>String(value??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const CONFIGS={
  '4,1':{name:'Lanternford',theme:'river',guardian:{name:'Mallow',speciesId:'GR02'},shop:'Pip’s provisions',people:[{name:'Nell the lanternmaker',dark:['I shaped lantern frames while Mallow warmed their hearts.','When we stopped listening to each other, our lights went quiet.','Mallow is guarding the north square. Please hear them out.'],lit:['Mallow is warming the lamps again.','Bring wood and stone for a Wayfarer Lantern. We will make it together.'],restored:['Look how the lane glows.','The Wayfarer Lantern makes a shared camp feel warmer.']},{name:'Orin the ferryman',dark:['People and monsters once crossed this river together.','Mallow fears we will leave our partners behind again.'],lit:['The river market is open again.','A battle earns a hearing. Keeping a promise takes everyday care.'],restored:['Paws and boots share the docks again.','One day our little boats may reach farther shores.']}],guardianLines:{dark:['I kept the lantern warm for everyone. Then the promises grew cold.','Show me that a Monster Master still stands beside their companions.'],lit:['Your little team reminded me what trust looks like.','Let us rebuild the lantern together.'],restored:['This light belongs to all of us.','Thank you for making room for an old friend.']}},
  '7,4':{name:'Copperbell',theme:'brass',guardian:{name:'Ticktock',speciesId:'GE02'},shop:'The brass cupboard',people:[{name:'Ada the mechanic',dark:['Ticktock thinks visitors want to steal the old machines.','Those tools were built with a human partner who never came back.','Perhaps working together can feel safe again.'],lit:['Ticktock has opened the workshop.','The Companion Workbench needs wood, stone, and wild dust.'],restored:['The workbench hums with human craft and monster magic.','Now we can weave Zoom Feathers from trail supplies.']},{name:'Bram the bellkeeper',dark:['Our bells kept time for hands, paws, and claws.','Now even the workbench is silent.'],lit:['The bells are ringing again.','A shared workshop will give everyone a place to belong.'],restored:['Listen to that bright little rhythm.','Every bell in Copperbell has more than one maker.']}],guardianLines:{dark:['Those machines are all I have left of my old partner.','If you want our trust, face me with the companions you care for.'],lit:['You did not come to take the machines away.','Help us make this a shared workshop again.'],restored:['We made something useful together.','Perhaps that is how a new promise starts.']}},
  '2,7':{name:'Mossmarket',theme:'marsh',guardian:{name:'Ruckus',speciesId:'OD02'},shop:'The floating pantry',people:[{name:'Essie the dockkeeper',dark:['Ruckus is guarding the last skyship plans.','A captain promised to return for every monster partner. They never did.','Ruckus is not ready to hear another promise yet.'],lit:['Ruckus has let us near the archive.','Help us preserve the skyship blueprint before the mist takes it.'],restored:['The design is safe, and the dock feels like home again.','People and monsters will build the next chapter together.']},{name:'Jun the archivist',dark:['The old dock archive is falling apart.','Its pages remember human craft and monster magic sharing the sky.'],lit:['We found plans for frames, wings, and warm little engines.','Wood, stone, and wild dust will help us save the archive.'],restored:['The blueprint is preserved.','Sailing and flight belong to future chapters. Today we rebuilt the promise.']}],guardianLines:{dark:['Someone promised no partner would be left behind.','Why should I believe a new Monster Master? Show me how your team stands together.'],lit:['You stayed. You listened.','Help us keep the old designs safe for the friends who come next.'],restored:['The plans are safe, and this dock belongs to everyone.','We will meet the horizon together when that chapter comes.']}}
};
const HOME={name:'Hearthwild',theme:'river',guardian:{name:'Mira',speciesId:null},shop:'Hearth supplies',people:[{name:'Nell the gardener',dark:['Small kindness makes a home.'],lit:['The little road always leads home.'],restored:['People and monsters are making this place bloom.']},{name:'Orin the wayfarer',dark:['Every journey begins with one companion.'],lit:['There are lights waiting beyond the clouds.'],restored:['Keep a little room for the next friend.']}],guardianLines:{dark:['A Monster Master begins by listening.'],lit:['You and your companions have a promise to keep.'],restored:['Welcome home. The next little road is waiting.']}};
const PET_LESSON_HINTS={
  wash:'A grubby companion may grumble about bubbles. Check its cleanliness, then choose a gentle wash when it needs one.',
  walk:'An eager bounce means adventure sounds lovely. A tired wobble may be asking for a little rest first.',
  play:'Watch for a mischievous bounce or sleepy wiggles. A good playmate notices when the toy ball should wait.',
  rest:'Even brave monsters need a quiet moment. Listen for a sleepy answer and check their energy before the next adventure.',
  hungry:'A hungry tummy can make a companion grumbly. Listen to its answer, then open Food when you decide it is meal time.',
  praise:'A proud wiggle, a shy smile, even a sleepy little thank-you can say plenty. Kind words are part of learning a creature.'
};
function inside(scene,x,y){return Number.isInteger(x)&&Number.isInteger(y)&&x>=0&&y>=0&&x<scene?.width&&y<scene?.height;}
function tileAt(scene,x,y){return Array.isArray(scene?.tiles)?scene.tiles.find(tile=>tile.x===x&&tile.y===y):null;}
function validPosition(scene,position){const p=position&&inside(scene,position.x,position.y)&&tileAt(scene,position.x,position.y)?.walkable?position:scene?.entry||{x:3,y:6};return {x:p.x,y:p.y};}
function spriteSource(src){return typeof src==='string'&&/^(?:\.\/|\/)?assets\/[A-Z]{2}\d{2}(?:-(?:baby|young))?\.svg(?:\?[A-Za-z0-9_=&.-]+)?$/.test(src)?src:'./assets/GR05-baby.svg';}

export function createTownScene(townId,stage='dark'){
  const id=CONFIGS[townId]?townId:'4,4',config=CONFIGS[townId]||HOME,safeStage=id==='4,4'?'restored':STAGES.has(stage)?stage:'dark';
  const targets=[{id:'guardian',type:id==='4,4'?'npc':'guardian',x:3,y:1,name:config.guardian.name,speciesId:config.guardian.speciesId,dialogue:[...config.guardianLines[safeStage]],action:id==='4,4'?'story':safeStage==='dark'?'guardian':'story'},...config.people.map((person,index)=>({id:'resident-'+index,type:'npc',x:index?5:1,y:index?5:4,name:person.name,dialogue:[...person[safeStage]]})),{id:'shop',type:'shop',x:5,y:3,name:config.shop,dialogue:safeStage==='dark'?['The shop is closed while the town lantern is dark.','Meet '+config.guardian.name+' in the northern square.']:['Warm meals, useful supplies, and a little care for the road.'],...(safeStage!=='dark'?{action:'shop'}:{})},{id:'exit',type:'exit',x:3,y:6,name:'The little road',dialogue:['Ready to return to the world map?'],action:'exit'}];
  if(id==='4,4'){const shop=targets.find(target=>target.type==='shop');shop.action='shop';shop.dialogue=['There is always a little care waiting at home.'];}
  for(const target of targets){
    const phraseId=PET_LESSONS[id]?.[target.id],phrase=PET_PHRASES.find(item=>item.id===phraseId);
    if(target.type!=='npc'||!phrase)continue;
    target.petPhraseLesson={townId:id,targetId:target.id,phraseId};
    target.dialogue.push('A caretaker phrase for you: “'+phrase.example+'”',PET_LESSON_HINTS[phraseId]);
  }
  const tiles=[];for(let y=0;y<7;y++)for(let x=0;x<7;x++){
    let type=x===0||x===6||y===0||y===6?'tree':x===3||y===4||y===5||y===3?'path':'grass';
    if(y===6&&x>=2&&x<=4)type='path';
    if((x<=1||x>=5)&&(y===2||y===3))type='building';
    if(x===3&&y===3)type='well';
    if(x===3&&y===6)type='gate';
    const target=targets.find(item=>item.x===x&&item.y===y),walkable=!['tree','building','well'].includes(type)&&(!target||target.type==='exit');
    tiles.push({id:x+','+y,x,y,type,walkable});
  }
  return {id,name:config.name,stage:safeStage,theme:config.theme,width:7,height:7,entry:{x:3,y:6},tiles,targets,npcs:targets.filter(target=>target.type==='npc'||target.type==='guardian')};
}

export function canTownMove(scene,position,direction){const delta=DIRECTIONS[direction];if(!delta)return false;const point=validPosition(scene,position),next=tileAt(scene,point.x+delta.x,point.y+delta.y);return !!next?.walkable;}
export function moveTown(scene,position,direction){const point=validPosition(scene,position),delta=DIRECTIONS[direction];return canTownMove(scene,point,direction)?{x:point.x+delta.x,y:point.y+delta.y}:point;}
export function getTownInteraction(scene,position){const point=validPosition(scene,position),priority={guardian:0,npc:1,shop:2,exit:3};const targets=(Array.isArray(scene?.targets)?scene.targets:[]).filter(target=>Math.abs(target.x-point.x)+Math.abs(target.y-point.y)<=1).sort((a,b)=>(Math.abs(a.x-point.x)+Math.abs(a.y-point.y))-(Math.abs(b.x-point.x)+Math.abs(b.y-point.y))||priority[a.type]-priority[b.type]);const target=targets[0];return target?{...target,dialogue:[...target.dialogue],...(target.petPhraseLesson?{petPhraseLesson:{...target.petPhraseLesson}}:{})}:null;}

function locationStyle(position,width=1,height=1){return 'left:'+(position.x/7*100)+'%;top:'+(position.y/7*100)+'%;width:'+(width/7*100)+'%;height:'+(height/7*100)+'%';}
function tileArt(tile,stage){
  const row={dark:0,lit:1,restored:2}[stage];
  if(tile.type==='tree')return pixelTileMarkup(0,row,'town-tile-art');
  if(tile.type==='path')return pixelTileMarkup(4,row,'town-tile-art');
  if(tile.type==='well')return pixelTileMarkup(3,0,'town-tile-art','town');
  if(tile.type==='gate')return pixelTileMarkup(stage==='dark'?4:5,0,'town-tile-art','town');
  if(tile.type==='grass'&&stage==='restored')return pixelTileMarkup(7,0,'town-tile-art','town');
  return '';
}
function villagerArt(town,npc,index){
  if(npc.speciesId)return pixelSpriteFromSource(spriteSource('./assets/'+npc.speciesId+'.svg'),{className:'town-guardian-art'});
  const frame=town.id==='7,4'&&index===1?6:town.id==='2,7'&&index===2?7:town.id==='2,7'||index===2?5:4;
  return pixelTileMarkup(frame,1,'town-human','town');
}
export function renderTown(scene,{position,sprites=[],townView,busy=false,trail=null}={}){
  const town=scene&&Array.isArray(scene.tiles)?scene:createTownScene('4,4','restored'),point=validPosition(town,position),interaction=getTownInteraction(town,point);
  const team=(Array.isArray(sprites)?sprites:[]).filter(sprite=>sprite&&typeof sprite==='object').slice(0,3),followers=getTownFollowers(town,trail,point,team.length);
  const stage=STAGES.has(town.stage)?town.stage:'dark',stageLabel=stage==='dark'?'A light waiting to return':stage==='lit'?'Lantern relit':'A thriving partnership';
  const targetName=interaction?.name||'Explore the little streets',prompt=interaction?interaction.type==='guardian'&&stage==='dark'?'Meet the guardian':interaction.type==='shop'?'Visit the shop':interaction.type==='exit'?'Return to the world map':'Talk with '+interaction.name:'Walk beside someone or a doorway to interact.';
  return '<section class="town-view town-stage-'+stage+' town-theme-'+escape(town.theme||'river')+'" aria-label="'+escape(town.name)+' village"><header class="town-hud"><div><p>'+stageLabel+'</p><h1>'+escape(town.name)+'</h1></div><button type="button" class="button secondary compact" data-action="town-exit">Leave</button></header><div class="town-stage"><div class="town-grid" role="group" aria-label="'+escape(town.name)+' village. Your Monster Master is at column '+(point.x+1)+', row '+(point.y+1)+'. Use the direction controls to walk.">'+town.tiles.map(tile=>'<div class="town-cell town-cell-'+escape(tile.type)+'" aria-hidden="true">'+tileArt(tile,stage)+'</div>').join('')+'<span class="town-building town-home" style="'+locationStyle({x:0,y:2},2,2)+'" aria-hidden="true">'+pixelTileMarkup(0,0,'town-building-art','town')+'</span><span class="town-building town-shop" style="'+locationStyle({x:5,y:2},2,2)+'" aria-hidden="true">'+pixelTileMarkup(stage==='dark'?1:2,0,'town-building-art','town')+'</span>'+town.npcs.map((npc,index)=>'<span class="town-person town-person-'+index+'" style="'+locationStyle(npc)+'" aria-hidden="true">'+villagerArt(town,npc,index)+'<i>···</i></span>').join('')+followers.map((location,index)=>'<button type="button" class="town-follower'+(team[index].tapped?' is-tapped':'')+'" style="'+locationStyle(location)+'" data-grid-x="'+location.x+'" data-grid-y="'+location.y+'" data-action="tap-map-monster" data-id="'+escape(team[index].id||'')+'" aria-label="'+escape('Pet '+(team[index].name||'your companion')+' in town')+'"'+(busy?' disabled':'')+'>'+pixelSpriteFromSource(spriteSource(team[index].src),{className:'town-follower-art'})+'</button>').join('')+'<span class="town-master" style="'+locationStyle(point)+'" aria-hidden="true">'+pixelTileMarkup(0,1,'town-master-art','town')+'</span></div></div><footer class="town-controls"><div class="town-dpad" role="group" aria-label="Walk around town">'+Object.entries(DIRECTIONS).map(([direction,details])=>'<button type="button" class="town-direction town-direction-'+direction+'" data-action="town-move" data-direction="'+direction+'" aria-label="Walk '+direction+'"'+(busy||!canTownMove(town,point,direction)?' disabled':'')+'>'+details.label[0]+'</button>').join('')+'<button type="button" class="town-interact" data-action="town-interact"'+(busy||!interaction?' disabled':'')+' aria-label="'+escape(prompt)+'">'+(interaction?.type==='shop'?'Shop':interaction?.type==='exit'?'Leave':'Talk')+'</button></div><div class="town-prompt"><p class="town-prompt-label">'+(interaction?'NEARBY':'YOUR MONSTER MASTER')+'</p><h2>'+escape(targetName)+'</h2><p>'+escape(prompt)+'</p>'+(townView?.level?'<span class="town-level">Town level '+Math.max(1,Math.min(3,Math.floor(Number(townView.level)||1)))+'</span>':'')+'</div></footer></section>';
}
