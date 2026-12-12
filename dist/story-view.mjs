import {pixelSpriteMarkup} from './pixel-art.mjs?v=8.2';
const escape=value=>String(value??'').replace(/[&<>"']/g,character=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[character]));
const count=value=>Number.isFinite(Number(value))?Math.max(0,Math.floor(Number(value))):0;
const stageOf=town=>town?.stage==='restored'||town?.restored||town?.project?.complete?'restored':town?.stage==='lit'||town?.lit||town?.guardian?.defeated?'lit':'dark';
const atTown=town=>!!(town?.atTown||town?.current);
const knownTown=town=>!!(town?.discovered||atTown(town));
const safeSpecies=value=>typeof value==='string'&&/^[A-Z]{2}[0-9]{2}$/.test(value)?value:null;
const labelOf=stage=>stage==='restored'?'Thriving together':stage==='lit'?'Lantern relit':'Lantern unlit';
const MATERIAL_NAMES={wood:'Wood',stone:'Stone',dust:'Moon dust',gold:'Gold'};

function normalize(storyView){
  const story=storyView&&typeof storyView==='object'?storyView:{};
  const towns=(Array.isArray(story.towns)?story.towns:[]).filter(town=>town&&typeof town==='object');
  return {...story,towns,technologies:(Array.isArray(story.technologies)?story.technologies:[]).filter(tech=>tech&&typeof tech==='object')};
}

function townScene(stage){
  const glow=stage!=='dark',restored=stage==='restored';
  return '<svg class="story-town-scene" viewBox="0 0 156 104" fill="none" aria-hidden="true" focusable="false">'+
    '<path d="M4 87c28-11 50-7 73-5s45-9 75 4" stroke="#537759" stroke-width="8" stroke-linecap="round"/>'+
    (glow?'<circle cx="78" cy="34" r="31" fill="#f7c778" opacity=".08"/><circle cx="78" cy="34" r="22" fill="#f7c778" opacity=".09"/>':'')+
    '<path d="M17 58h31v27H17Zm90-5h33v32h-33Z" fill="'+(restored?'#abc18b':'#708b77')+'" stroke="#b6c49b" stroke-width="2"/>'+
    '<path d="m11 59 22-22 22 22m47-5 22-21 23 21" fill="'+(restored?'#a58265':'#567b66')+'" stroke="#b6c49b" stroke-width="2.5" stroke-linejoin="round"/>'+
    '<path d="M29 69h9v16h-9Zm91-5h9v21h-9Z" fill="#254b41"/>'+
    '<path d="M78 18v63M65 84h26" stroke="#b9bc8f" stroke-width="3" stroke-linecap="round"/>'+
    '<path d="M68 26h20l-3 23H71Z" fill="'+(glow?'#f7c778':'#718477')+'" stroke="#c3bd91" stroke-width="2.5"/><path d="m66 25 12-8 12 8" stroke="#c3bd91" stroke-width="2.5" stroke-linejoin="round"/>'+
    '<path d="M23 63h5v8h-5Zm16 0h4v8h-4Zm72-4h5v7h-5Zm21 0h4v7h-4Z" fill="'+(glow?'#f5d593':'#3d6556')+'"/>'+
    (restored?'<path d="M12 37c29-10 38 7 58-2m17 0c22-10 40 1 59-8" stroke="#c0c49a" stroke-width="1.5"/><path d="m20 35 4 10 5-11m15 1 4 10 5-8m45-6 5 10 5-10m15-1 5 8 5-10" fill="#edc788"/><path d="M53 88c-2-12 0-16 6-18m-6 11c6-1 8-5 8-8" stroke="#a8c58b" stroke-width="3" stroke-linecap="round"/><path d="M95 88c-3-4-3-8 1-10 6-2 11 1 11 7 1 3-8 5-12 3Z" fill="#a7dca6" stroke="#d7e1b3" stroke-width="1.5"/><path d="M98 83v1m5-1v1" stroke="#31554a" stroke-width="1.5"/>':'')+
    '</svg>';
}

function costsFor(project){
  if(Array.isArray(project?.cost))return project.cost.filter(item=>item&&typeof item==='object');
  if(project?.cost&&typeof project.cost==='object')return Object.entries(project.cost).map(([itemId,need])=>({itemId,need,owned:project.owned?.[itemId]||0}));
  return [];
}

function projectCosts(project){
  const costs=costsFor(project);
  if(!costs.length)return '';
  return '<ul class="story-materials" aria-label="Restoration materials">'+costs.map(item=>{
    const owned=count(item.owned),need=count(item.need??item.amount),name=item.name||MATERIAL_NAMES[item.itemId]||item.itemId||'Materials';
    return '<li class="'+(owned>=need?'ready':'needed')+'"><span>'+escape(name)+'</span><strong>'+owned+' / '+need+'</strong></li>';
  }).join('')+'</ul>';
}

function guardian(town,{busy=false}={}){
  const boss=town.guardian||{},speciesId=safeSpecies(boss.speciesId),here=atTown(town);
  return '<div class="story-guardian">'+(speciesId?pixelSpriteMarkup({speciesId,stage:3,name:boss.speciesName||'Town guardian',className:'guardian-pixel'}):'')+
    '<div><p class="story-kicker">AN UNSETTLED GUARDIAN</p><h3>'+escape(boss.name||'An old companion')+'</h3><p>'+escape(boss.description||'A frightened guardian is keeping the town lantern dark. Show it how people and monsters can work together.')+'</p>'+
    (boss.level?'<p class="story-boss-level">'+escape(boss.speciesName||'Guardian')+' · Level '+count(boss.level)+'</p>':'')+'</div></div>'+
    (here?'<button type="button" class="button primary story-action" data-action="story-boss" data-town="'+escape(town.id)+'"'+(busy||town.canChallenge===false?' disabled':'')+'>Challenge the guardian</button>':'<p class="story-location-note">Travel to '+escape(town.name||'this town')+' to meet its guardian.</p>')+
    '<p class="story-gentle-note">Win its trust in a turn-based battle. A guardian is an old partner with a story to tell.</p>';
}

function project(town,{busy=false}={}){
  const craft=town.project||{},complete=stageOf(town)==='restored';
  return '<div class="story-project"><p class="story-kicker">'+(complete?'A PROMISE REBUILT':'BUILD SOMETHING TOGETHER')+'</p><h3>'+escape(craft.name||'The town restoration')+'</h3><p>'+escape(complete?(craft.lore||craft.description||'Human craft and monster magic are working together again.'):(craft.description||'Bring materials from the trail and help the town flourish.'))+'</p>'+
    (complete?'':projectCosts(craft))+
    (craft.reward?'<p class="story-project-reward"><strong>'+(complete?'Rediscovered: ':'Restores: ')+'</strong>'+escape(craft.reward)+'</p>':'')+
    (!complete&&atTown(town)?'<button type="button" class="button primary story-action" data-action="story-repair" data-town="'+escape(town.id)+'"'+(busy||!craft.canRepair?' disabled':'')+'>Restore '+escape(craft.name||'the town')+'</button>':!complete?'<p class="story-location-note">Return to '+escape(town.name||'this town')+' with your materials.</p>':'<p class="story-restored-note">The lantern is bright. People and monsters are building side by side.</p>')+'</div>';
}

function townCard(town,index,options){
  const known=knownTown(town),stage=stageOf(town),title=known?town.name:'A town beyond the clouds';
  const description=stage==='restored'?'A shared home for people and monsters, alive with light and useful craft.':stage==='lit'?'The lantern shines again. People and monsters can rest, trade, and rebuild together.':town.description||'A little town with a light worth bringing back.';
  if(!known)return '<article class="story-town-card undiscovered"><div class="story-town-heading"><span class="story-chapter-number">0'+(index+1)+'</span><div><p class="story-kicker">ANOTHER LIGHT TO FIND</p><h3>'+escape(title)+'</h3></div></div><p>Follow the roads and lift the clouds. Somewhere, an old partnership is waiting to begin again.</p></article>';
  return '<article class="story-town-card story-stage-'+stage+'"><div class="story-town-heading">'+townScene(stage)+'<div><p class="story-kicker">'+(atTown(town)?'YOU ARE HERE · ':'CHAPTER '+(index+1)+' · ')+escape(labelOf(stage).toUpperCase())+'</p><h3>'+escape(title)+'</h3><p>'+escape(description)+'</p><span class="story-town-level">Town level '+count(town.level||(stage==='restored'?3:stage==='lit'?2:1))+'</span></div></div>'+
    (stage!=='dark'&&town.guardian?.name?'<p class="story-returned-partner">'+escape(town.guardian.name)+' is helping the town feel like home again.</p>':'')+
    '<ol class="story-town-steps" aria-label="Town restoration"><li class="'+(stage!=='dark'?'complete':'current')+'">Befriend guardian</li><li class="'+(stage!=='dark'?'complete':'')+'">Relight town</li><li class="'+(stage==='restored'?'complete':stage==='lit'?'current':'')+'">Rebuild together</li></ol>'+
    (stage==='dark'?guardian(town,options):project(town,options))+'</article>';
}

function objectiveText(story){
  if(typeof story.objective==='string')return story.objective;
  return story.objective?.text||story.objective?.description||'Raise your slime, follow the little roads, and help people and monsters find their way back to each other.';
}

export function renderStoryPanel(storyView,{busy=false}={}){
  const story=normalize(storyView),relit=count(story.relitCount??story.towns.filter(t=>stageOf(t)!=='dark').length),restored=count(story.restoredCount??story.towns.filter(t=>stageOf(t)==='restored').length);
  const current=story.currentTown||story.towns.find(atTown);
  return '<section class="panel story-panel" aria-labelledby="story-panel-title"><div class="story-panel-heading"><div><p class="eyebrow">THE MONSTER MASTER’S PROMISE</p><h2 id="story-panel-title">'+escape(story.chapterTitle||'Bring the lights back.')+'</h2></div><button type="button" class="small-link" data-action="story-journal">Story journal</button></div><p class="story-objective">'+escape(objectiveText(story))+'</p>'+
    '<div class="story-region-progress"><span><strong>'+relit+' / '+(story.towns.length||3)+'</strong> town lights</span><span><strong>'+restored+' / '+(story.towns.length||3)+'</strong> partnerships rebuilt</span></div>'+
    (current&&knownTown(current)?'<div class="story-current-town">'+townCard(current,Math.max(0,story.towns.findIndex(t=>t.id===current.id)),{busy})+'</div>':'')+'</section>';
}

export function renderStoryJournal(storyView,{busy=false}={}){
  const story=normalize(storyView),technologies=story.technologies.filter(tech=>tech.unlocked);
  return '<div class="story-journal"><header class="story-journal-intro"><p class="eyebrow">'+escape(story.regionName||'BELLROOT REACH')+'</p><h2>A promise worth keeping.</h2><p>People brought craft. Monsters brought magic. Together they made lanterns, workshops, and marvelous machines. When trust broke, the towns grew quiet.</p><p>A Monster Master helps that partnership return. Your first little slime is proof that it can.</p></header>'+
    '<div class="story-town-list">'+story.towns.map((town,index)=>townCard(town,index,{busy})).join('')+'</div>'+
    '<section class="story-technologies"><p class="story-kicker">CRAFT & COMPANIONSHIP</p><h3>Things we can make together.</h3>'+
    (technologies.length?'<ul>'+technologies.map(tech=>'<li><strong>'+escape(tech.name)+'</strong>'+(tech.planned?'<span class="story-future-tag">Future chapter</span>':'')+'<p>'+escape(tech.description||'A little piece of the old partnership, brought back to life.')+'</p></li>').join('')+'</ul>':'<p>Restore the towns to rediscover the tools their people and monster partners once made.</p>')+
    (story.recipe?.unlocked?'<div class="story-craft"><p class="story-kicker">THE RESTORED WORKBENCH</p><h3>Craft a '+escape(story.recipe.name||'Zoom Feather')+'</h3><p>Old mechanisms and a touch of monster magic make a little shortcut home.</p>'+projectCosts(story.recipe)+'<button type="button" class="button primary story-action" data-action="story-craft" data-recipe="'+escape(story.recipe.id||'zoom-feather')+'"'+(busy||!story.recipe.canCraft?' disabled':'')+'>Craft '+escape(story.recipe.name||'Zoom Feather')+'</button></div>':'')+'</section>'+
    '<section class="story-horizon"><p class="story-kicker">BEYOND THIS FIRST REGION</p><h3>One day, the sky.</h3><p>The old stories speak of ships and flying machines built by people and monsters together. This region holds the first clues. Sailing, flight, and distant regions belong to future chapters.</p></section></div>';
}
