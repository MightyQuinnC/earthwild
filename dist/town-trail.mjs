// Presentation-only follower history. No game state, rewards, randomness, or pathfinding scatter.
const DELTAS=[{x:0,y:1},{x:-1,y:0},{x:1,y:0},{x:0,y:-1}];
const same=(a,b)=>!!a&&!!b&&a.x===b.x&&a.y===b.y;
const key=p=>p.x+','+p.y;
const countOf=count=>Number.isFinite(count)?Math.max(0,Math.min(3,Math.floor(count))):3;
const clonePoint=p=>({x:p.x,y:p.y});
function walkable(scene,p){return !!p&&Number.isInteger(p.x)&&Number.isInteger(p.y)&&p.x>=0&&p.y>=0&&p.x<scene?.width&&p.y<scene?.height&&Array.isArray(scene.tiles)&&scene.tiles.some(tile=>tile.x===p.x&&tile.y===p.y&&tile.walkable===true);}
function positionOf(scene,p){if(walkable(scene,p))return clonePoint(p);if(walkable(scene,scene?.entry))return clonePoint(scene.entry);const tile=Array.isArray(scene?.tiles)?scene.tiles.find(tile=>walkable(scene,tile)):null;return tile?clonePoint(tile):null;}
function neighbors(scene,p,prior){
  const preferred=prior?{x:p.x-prior.x,y:p.y-prior.y}:null;
  const deltas=preferred&&Math.abs(preferred.x)+Math.abs(preferred.y)===1?[preferred,...DELTAS.filter(d=>d.x!==preferred.x||d.y!==preferred.y)]:DELTAS;
  const cells=deltas.map(d=>({x:p.x+d.x,y:p.y+d.y})).filter(next=>walkable(scene,next));
  return cells.length?cells:[clonePoint(p)];
}
function extend(scene,prefix,length){
  const points=prefix.map(clonePoint),needed=length-points.length;if(needed<=0)return points.slice(0,length);
  let best=[],bestScore=-1;
  const search=(path,seen,score)=>{
    if(path.length===needed){if(score>bestScore){bestScore=score;best=path.map(clonePoint);}return;}
    const chain=[...points,...path],tail=chain.at(-1),prior=chain.at(-2);
    for(const next of neighbors(scene,tail,prior)){
      const fresh=!seen.has(key(next)),nextSeen=new Set(seen);nextSeen.add(key(next));
      search([...path,next],nextSeen,score+Number(fresh));
    }
  };
  search([],new Set(points.map(key)),0);return [...points,...best];
}
function validTrail(scene,trail,position){
  if(!trail||trail.townId!==scene?.id||!Array.isArray(trail.points)||trail.points.length<1||trail.points.length>4||!same(trail.points[0],position))return false;
  return trail.points.every((p,index)=>walkable(scene,p)&&(!index||Math.abs(p.x-trail.points[index-1].x)+Math.abs(p.y-trail.points[index-1].y)<=1));
}
function fit(scene,trail,position,count){
  const point=positionOf(scene,position);if(!point)return {townId:scene?.id||null,points:[]};
  return {townId:scene?.id||null,points:extend(scene,validTrail(scene,trail,point)?trail.points:[point],countOf(count)+1)};
}
export function createTownTrail(scene,position,count=3){return fit(scene,null,position,count);}
export function advanceTownTrail(scene,trail,previous,next,count=3){
  const size=countOf(count);
  if(!walkable(scene,previous))return createTownTrail(scene,walkable(scene,next)?next:previous,size);
  const before=positionOf(scene,previous),after=walkable(scene,next)?clonePoint(next):before;
  if(!before||!after)return createTownTrail(scene,after,size);
  const current=fit(scene,trail,before,size),distance=Math.abs(after.x-before.x)+Math.abs(after.y-before.y);
  if(distance===0)return current;
  // Teleports reset the little chain instead of inventing intervening history.
  if(distance!==1)return createTownTrail(scene,after,size);
  return {townId:scene.id,points:[after,...current.points.slice(0,size).map(clonePoint)]};
}
export function getTownFollowers(scene,trail,position,count=3){return fit(scene,trail,position,count).points.slice(1).map(clonePoint);}
