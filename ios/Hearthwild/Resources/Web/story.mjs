// Bellroot Reach's first chapter. These projects restore cooperation, not combat stats.
export const TOWN_STORIES={
  '4,1':{id:'4,1',name:'Lanternford',description:'The river lantern has gone dark. Mallow guards the crossing, frightened that people will abandon their old companions again.',guardian:{name:'Mallow',speciesId:'GR02',level:2,description:'An old Mossmellow partner protects the silent lantern. Show Mallow that a Monster Master listens as well as battles.'},gold:25,project:{id:'wayfarer-lantern',name:'Wayfarer Lantern',description:'Restore the lantern that once guided humans and monsters home together.',cost:{wood:4,stone:3,gold:35},reward:'Camp rest restores 50 energy instead of 40, with the same one-minute cooldown.',lore:'The lantern was made by human hands and warmed by monster magic. Its light belonged to both.'}},
  '7,4':{id:'7,4',name:'Copperbell',description:'The workshop bells have stopped. Ticktock keeps everyone away from machines it once built with a human friend.',guardian:{name:'Ticktock',speciesId:'GE02',level:7,description:'A quick Bytebat has mistaken every visitor for a thief. A patient victory can make room for trust again.'},gold:40,project:{id:'companion-workbench',name:'Companion Workbench',description:'Repair a shared workbench and recover the craft of weaving Zoom Feathers.',cost:{wood:8,stone:6,dust:2,gold:65},reward:'Unlock Zoom Feather crafting: two wood, two stone, one dust, and five gold.',lore:'Forgotten tools were shaped for hands, paws, and claws working side by side.'}},
  '2,7':{id:'2,7',name:'Mossmarket',description:'The boardwalk beacon is silent. Ruckus bars the old dock, guarding the last plans for a machine that carried friends above the mist.',guardian:{name:'Ruckus',speciesId:'OD02',level:10,description:'This stubborn Turnipunk remembers a broken promise at the dock. Earn a hearing without taking away its home.'},gold:60,project:{id:'skyship-blueprint',name:'Skyship Blueprint',description:'Reassemble the dock archive and preserve a cooperative skyship design for the future.',cost:{wood:12,stone:10,dust:5,gold:100},reward:'Preserve the skyship blueprint and receive two Zoom Feathers and two growth treats once.',lore:'People built the frames. Monsters lent wind, warmth, and lift. Ships and flying machines may return in later chapters; this blueprint does not unlock flight yet.'}}
};
export const FEATHER_RECIPE={id:'zoom-feather',name:'Zoom Feather',cost:{wood:2,stone:2,dust:1,gold:5}};
export function createStory(litTowns=[]){return {version:1,towns:Object.fromEntries(Object.keys(TOWN_STORIES).map(id=>{const light=litTowns.includes(id);return [id,{bossDefeated:light,light,projectComplete:false,level:light?2:1}];}))};}
export function townStage(story,id){const town=story?.towns?.[id];return town?.projectComplete?'restored':town?.light?'lit':'dark';}
export function hasTechnology(story,id){return !!story?.towns?.[id]?.projectComplete;}
const RESOURCE_NAMES={wood:'Wood',stone:'Stone',dust:'Wild dust',gold:'Gold'};
function costView(state,cost){return Object.entries(cost).map(([itemId,need])=>({itemId,name:RESOURCE_NAMES[itemId]||itemId,need,owned:itemId==='gold'?state.gold:state.items[itemId]||0}));}
export function getStoryView(state,species={}){
  const story=state.story||createStory(),busy=!!(state.battle||state.event),currentId=state.world.x+','+state.world.y;
  const towns=Object.values(TOWN_STORIES).map(town=>{
    const saved=story.towns[town.id],discovered=state.world.towns.includes(town.id),atTown=discovered&&currentId===town.id,cost=costView(state,town.project.cost);
    return {id:town.id,tileId:town.id,name:town.name,discovered,atTown,stage:townStage(story,town.id),level:saved.level,description:saved.projectComplete?town.guardian.name+' and the townsfolk are rebuilding their home together. Their shared craft is working again.':saved.light?town.guardian.name+' has welcomed your companions. The Hearth is bright, and a forgotten project waits for willing hands.':town.description,guardian:{...town.guardian,speciesName:species[town.guardian.speciesId]?.name||town.guardian.speciesId,defeated:saved.bossDefeated},project:{...town.project,cost,complete:saved.projectComplete,canRepair:atTown&&saved.light&&!saved.projectComplete&&!busy&&cost.every(item=>item.owned>=item.need)},canChallenge:atTown&&!saved.bossDefeated&&!busy&&state.party.length>0};
  });
  const relitCount=towns.filter(town=>town.guardian.defeated).length,restoredCount=towns.filter(town=>town.project.complete).length,complete=relitCount===3&&restoredCount===3;
  const technologies=[
    {id:'lantern-camp',name:'Wayfarer Light',description:'A shared lantern makes camp rest restore 50 energy. The one-minute rest cooldown still applies.',unlocked:hasTechnology(story,'4,1'),planned:false},
    {id:'feather-weaving',name:'Companion Craft',description:'Turn two wood, two stone, one dust, and five gold into a Zoom Feather.',unlocked:hasTechnology(story,'7,4'),planned:false},
    {id:'skyship-blueprint',name:'Skyship Blueprint',description:'The recovered design keeps the promise of future ships and flying machines. Flight is planned for a later chapter.',unlocked:hasTechnology(story,'2,7'),planned:true}
  ];
  const cost=costView(state,FEATHER_RECIPE.cost),unlocked=hasTechnology(story,'7,4');
  return {regionName:'Bellroot Reach',chapterTitle:complete?'A light shared by everyone':'The scattered Hearths',objective:complete?'Bellroot Reach remembers how to work together. Raise new companions and keep the Hearths bright.':relitCount<3?'Meet the three town guardians, rebuild their trust, and relight their Hearths.':'Restore the three cooperative projects and preserve the skyship blueprint.',relitCount,restoredCount,complete,currentTown:towns.find(town=>town.atTown)||null,towns,technologies,recipe:{id:FEATHER_RECIPE.id,name:FEATHER_RECIPE.name,cost,unlocked,canCraft:unlocked&&!busy&&cost.every(item=>item.owned>=item.need)}};
}
export function validStory(story,world){
  if(!story||story.version!==1||!story.towns||typeof story.towns!=='object'||Array.isArray(story.towns)||Object.keys(story.towns).length!==3)return false;
  for(const id of Object.keys(TOWN_STORIES)){
    if(!Object.hasOwn(story.towns,id))return false;
    const town=story.towns[id];
    if(!town||typeof town.bossDefeated!=='boolean'||typeof town.light!=='boolean'||typeof town.projectComplete!=='boolean'||!Number.isInteger(town.level)||town.light!==town.bossDefeated||town.projectComplete&&!town.light||town.level!==(town.projectComplete?3:town.light?2:1))return false;
    if(town.light&&!world.towns.includes(id))return false;
    if(world.checkpoints.includes(id)!==town.light)return false;
  }
  return true;
}
