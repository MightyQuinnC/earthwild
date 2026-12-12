// Raster game atlases are rendered as frames; original PNG files remain unchanged.
import {MONSTER_FRAMES,MONSTER_SHEETS} from './pixel-frames.mjs?v=8.2';
const esc=v=>String(v??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
export const PIXEL_ATLASES={
  slime:{file:'slime-atlas.png',columns:3,rows:4,species:['GR05']},
  grove:{file:'monsters-grove.png',columns:3,rows:3,species:['GR01','GR02','GR03']},
  ember:{file:'monsters-ember.png',columns:3,rows:3,species:['GR04','EM01','EM02']},
  gear:{file:'monsters-gear.png',columns:3,rows:3,species:['EM03','GE01','GE02']},
  odd:{file:'monsters-odd.png',columns:3,rows:3,species:['OD01','OD02','OD03']},
  terrain:{file:'terrain-atlas.png',columns:8,rows:3},
  town:{file:'town-atlas.png',columns:4,rows:4,logicalColumns:8,logicalRows:2},
  care:{file:'care-atlas.png',columns:4,rows:3}
};
export const PIXEL_ITEMS={egg:0,'egg-cracked':1,'food-meal':2,'food-berry':3,'food-stew':4,'toy-ball':5,soap:6,'item-growth-treat':7,'item-training-charm':8,ZoomFeather:9,coin:10,Emberseed:11};
export function pixelSpriteMarkup({speciesId='GR05',stage=1,name='',className='',pose='idle'}={}){
  const chosen=Object.entries(PIXEL_ATLASES).find(([,a])=>a.species?.includes(speciesId))||['slime',PIXEL_ATLASES.slime];
  const [key,atlas]=chosen,id=atlas.species.includes(speciesId)?speciesId:'GR05';
  const life=Number.isFinite(Number(stage))?Math.max(1,Math.min(3,Math.floor(Number(stage)))):1;
  const safePose=['idle','blink','jiggle','sleepy'].includes(pose)?pose:'idle';
  const x=key==='slime'?life-1:atlas.species.indexOf(id),y=key==='slime'?({idle:0,blink:1,jiggle:0,sleepy:3}[safePose]):life-1;
  const animation=key==='slime'?(safePose==='idle'?' pixel-slime-idle':safePose==='jiggle'?' pixel-slime-jiggle':''):'';
  const frame=MONSTER_FRAMES[id]?.[life-1],sheet=MONSTER_SHEETS[key];
  const cw=frame?.width||100,ch=frame?.height||100,viewBox='0 0 '+cw+' '+ch;
  return '<span class="pixel-sprite '+esc(className)+animation+'" role="img" aria-label="'+esc(name||id)+'" data-species-id="'+id+'" data-stage="'+life+'" data-atlas="'+key+'" data-pose="'+safePose+'"><svg class="pixel-sprite-frame" viewBox="'+viewBox+'" preserveAspectRatio="xMidYMid meet" aria-hidden="true" focusable="false"><svg class="pixel-sprite-crop" x="0" y="0" width="'+cw+'" height="'+ch+'" style="width:'+cw+'px;height:'+ch+'px" viewBox="'+viewBox+'" overflow="hidden"><image class="pixel-sprite-frame-image" href="./assets/pixel/'+atlas.file+'" x="'+(frame?-frame.x:-x*100)+'" y="'+(frame?-frame.y:-y*100)+'" width="'+(sheet?.width||atlas.columns*100)+'" height="'+(sheet?.height||atlas.rows*100)+'" preserveAspectRatio="none"/></svg></svg></span>';
}
export function pixelItemMarkup(id,{className='',name=''}={}){
  if(!Object.hasOwn(PIXEL_ITEMS,id))return '';
  const index=PIXEL_ITEMS[id],atlas=PIXEL_ATLASES.care,x=index%atlas.columns,y=Math.floor(index/atlas.columns);
  return '<span class="pixel-item '+esc(className)+'" role="img" aria-label="'+esc(name||id)+'" data-item-art="'+esc(id)+'"><svg class="pixel-item-frame" viewBox="0 0 100 100" preserveAspectRatio="xMidYMid meet" aria-hidden="true" focusable="false"><svg class="pixel-item-crop" x="0" y="0" width="100" height="100" style="width:100px;height:100px" viewBox="0 0 100 100" overflow="hidden"><image href="./assets/pixel/'+atlas.file+'" x="'+(-x*100)+'" y="'+(-y*100)+'" width="400" height="300" preserveAspectRatio="none"/></svg></svg></span>'; 
}
export function pixelSpriteFromSource(source,{name='',className='',pose='idle'}={}){
  const match=String(source??'').match(/(?:^|\/)([A-Z]{2}\d{2})(?:-(baby|young))?\.svg(?:\?[^#]*)?$/);
  return pixelSpriteMarkup({speciesId:match?.[1]||'GR05',stage:!match||match[2]==='baby'?1:match[2]==='young'?2:3,name,className,pose});
}
export function pixelTileMarkup(index,row,className='',atlas='terrain'){
  const key=atlas==='town'?'town':'terrain',sheet=PIXEL_ATLASES[key];
  const x=Number.isInteger(index)?Math.max(0,Math.min((sheet.logicalColumns||sheet.columns)-1,index)):0,y=Number.isInteger(row)?Math.max(0,Math.min((sheet.logicalRows||sheet.rows)-1,row)):0;
  const flat=y*(sheet.logicalColumns||sheet.columns)+x,frameX=key==='town'?flat%sheet.columns:x,frameY=key==='town'?Math.floor(flat/sheet.columns):y;
  return '<span class="pixel-tile '+esc(className)+'" data-tile-index="'+x+'" data-tile-row="'+y+'" data-frame-x="'+frameX+'" data-frame-y="'+frameY+'" data-atlas="'+key+'" aria-hidden="true" style="background-image:url(\'./assets/pixel/'+sheet.file+'\');background-size:'+sheet.columns*100+'% '+sheet.rows*100+'%;background-position:'+(frameX/(sheet.columns-1)*100)+'% '+(frameY/(sheet.rows-1)*100)+'%"></span>';
}
