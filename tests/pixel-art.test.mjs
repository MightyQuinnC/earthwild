import assert from 'node:assert/strict';
import {readFileSync,readdirSync} from 'node:fs';
import {inflateSync} from 'node:zlib';
import {PIXEL_ATLASES,PIXEL_ITEMS,pixelSpriteMarkup,pixelSpriteFromSource,pixelTileMarkup,pixelItemMarkup} from '../dist/pixel-art.mjs';
import {MONSTER_FRAMES,MONSTER_SHEETS} from '../dist/pixel-frames.mjs';
import {SPECIES} from '../dist/engine.mjs';
import {pocketSprite} from '../dist/pocket-view.mjs';

let checks=0;
function check(name,fn){fn();checks++;console.log('✓ '+name);}
const attributes=markup=>Object.fromEntries([...markup.matchAll(/([\w-]+)="([^"\n]*)"/g)].map(match=>[match[1],match[2]]));
const pngCache=new Map();
const close=(actual,expected,label)=>assert.ok(Math.abs(actual-expected)<0.00001,label+': '+actual+' vs '+expected);
function spriteFrame(markup){
  const outer=attributes(markup.match(/^<span\b[^>]*>/)?.[0]||''),svg=attributes(markup.match(/<svg\b[^>]*>/)?.[0]||''),image=attributes(markup.match(/<image\b[^>]*>/)?.[0]||'');
  const atlas=PIXEL_ATLASES[outer['data-atlas']];assert.ok(atlas,'A sprite must use a registered atlas');assert.equal(image.href,'./assets/pixel/'+atlas.file);assert.equal(svg.preserveAspectRatio,'xMidYMid meet');const info=pngInfo(atlas.file),box=svg.viewBox.split(/\s+/).map(Number);assert.equal(box.length,4);assert.ok(box.every(Number.isFinite));assert.ok(box[2]>0&&box[3]>0);
  const scaleX=Number(image.width)/info.width,scaleY=Number(image.height)/info.height;assert.ok(scaleX>0&&scaleY>0);close(scaleX,scaleY,'Source image must retain its aspect ratio');
  const frame={x:(box[0]-Number(image.x))/scaleX,y:(box[1]-Number(image.y))/scaleY,width:box[2]/scaleX,height:box[3]/scaleY};for(const value of Object.values(frame))assert.ok(Number.isFinite(value));assert.ok(frame.x>=0&&frame.y>=0);assert.ok(frame.x+frame.width<=info.width+.00001&&frame.y+frame.height<=info.height+.00001);
  assert.doesNotMatch(markup,/<(?:path|rect|circle|ellipse|polygon|text)\b/i,'Monster art must use the raster image, not a painted substitute');return {outer,atlas,frame,x:frame.x/(info.width/atlas.columns),y:frame.y/(info.height/atlas.rows)};
}
function pngInfo(file){
  if(pngCache.has(file))return pngCache.get(file);
  const bytes=readFileSync(new URL('../dist/assets/pixel/'+file,import.meta.url));assert.deepEqual([...bytes.subarray(0,8)],[137,80,78,71,13,10,26,10],file+' must be a PNG');assert.equal(bytes.toString('ascii',12,16),'IHDR');assert.equal(bytes.readUInt32BE(8),13);
  const info={width:bytes.readUInt32BE(16),height:bytes.readUInt32BE(20),depth:bytes[24],colorType:bytes[25],interlace:bytes[28],idat:[]};assert.ok(info.width>0&&info.width<=4096&&info.height>0&&info.height<=4096,file+' has bounded dimensions');let ended=false;
  for(let offset=8;offset<bytes.length;){const length=bytes.readUInt32BE(offset),type=bytes.toString('ascii',offset+4,offset+8),end=offset+12+length;assert.ok(end<=bytes.length,file+' chunk must fit the file');if(type==='IDAT')info.idat.push(bytes.subarray(offset+8,offset+8+length));if(type==='IEND'){ended=true;break;}offset=end;}
  assert.ok(ended&&info.idat.length,file+' must contain image data and an end chunk');pngCache.set(file,info);return info;
}
function frameAlpha(info,frames){
  // Generated transparent atlases are 8-bit RGBA PNGs; decode their scanline
  // filters here so a nominal alpha channel full of opaque pixels cannot pass.
  assert.equal(info.depth,8);assert.equal(info.colorType,6,'Transparent sprite atlases require real RGBA pixels');assert.equal(info.interlace,0);const stride=info.width*4,raw=inflateSync(Buffer.concat(info.idat),{maxOutputLength:(stride+1)*info.height});assert.equal(raw.length,(stride+1)*info.height);
  const alpha=new Uint8Array(info.width*info.height);let previous=Buffer.alloc(stride),offset=0;
  const paeth=(a,b,c)=>{const p=a+b-c,pa=Math.abs(p-a),pb=Math.abs(p-b),pc=Math.abs(p-c);return pa<=pb&&pa<=pc?a:pb<=pc?b:c;};
  for(let y=0;y<info.height;y++){
    const filter=raw[offset++],row=Buffer.allocUnsafe(stride);assert.ok(filter<=4,'PNG filter must be valid');for(let x=0;x<stride;x++){const left=x>=4?row[x-4]:0,up=previous[x],upperLeft=x>=4?previous[x-4]:0,predictor=filter===0?0:filter===1?left:filter===2?up:filter===3?Math.floor((left+up)/2):paeth(left,up,upperLeft);row[x]=(raw[offset++]+predictor)&255;}
    for(let x=0;x<info.width;x++)alpha[y*info.width+x]=row[x*4+3];previous=row;
  }
  const visible=new Uint32Array(frames.length),clear=new Uint32Array(frames.length);frames.forEach((frame,index)=>{for(let y=Math.ceil(frame.y);y<frame.y+frame.height;y++)for(let x=Math.ceil(frame.x);x<frame.x+frame.width;x++){const value=alpha[y*info.width+x];if(value>0)visible[index]++;if(value===0)clear[index]++;}});
  return {visible,clear};
}

check('all thirteen species appear exactly once in the monster atlas catalog',()=>{
  const ids=Object.values(PIXEL_ATLASES).flatMap(atlas=>atlas.species||[]);assert.equal(ids.length,13);assert.equal(new Set(ids).size,13);assert.deepEqual([...ids].sort(),Object.keys(SPECIES).sort());
});
check('exact monster crops cover all twelve non-slime species and stay within the original PNGs',()=>{
  assert.deepEqual(Object.keys(MONSTER_FRAMES).sort(),Object.keys(SPECIES).filter(id=>id!=='GR05').sort());assert.deepEqual(Object.keys(MONSTER_SHEETS).sort(),['ember','gear','grove','odd']);
  for(const[key,sheet]of Object.entries(MONSTER_SHEETS)){const atlas=PIXEL_ATLASES[key],info=pngInfo(atlas.file);assert.deepEqual(sheet,{width:info.width,height:info.height});for(const id of atlas.species){const frames=MONSTER_FRAMES[id];assert.equal(frames.length,3);assert.equal(new Set(frames.map(frame=>JSON.stringify(frame))).size,3);for(const frame of frames){assert.ok(Object.values(frame).every(Number.isInteger));assert.ok(frame.x>=0&&frame.y>=0&&frame.width>0&&frame.height>0);assert.ok(frame.x+frame.width<=sheet.width&&frame.y+frame.height<=sheet.height,id+' must remain in its PNG');}}}
});
check('every species has a correct bounded Baby, Young, and Adult raster frame',()=>{
  for(const speciesId of Object.keys(SPECIES))for(const stage of [1,2,3]){
    const markup=pixelSpriteMarkup({speciesId,stage,name:SPECIES[speciesId].name}),{outer,frame,x,y}=spriteFrame(markup);assert.equal(outer['data-species-id'],speciesId);assert.equal(Number(outer['data-stage']),stage);assert.equal(outer.role,'img');assert.equal(outer['aria-label'],SPECIES[speciesId].name);
    if(speciesId==='GR05'){close(x,stage-1,'Slime stage column');close(y,0,'Slime idle row');}else for(const[key,value]of Object.entries(MONSTER_FRAMES[speciesId][stage-1]))close(frame[key],value,speciesId+' stage '+stage+' crop '+key);
    assert.doesNotMatch(markup,/href="[^\"]*\.svg/);
  }
});
check('sprites have a bounded inner viewport so letterboxing cannot show neighboring atlas frames',()=>{
  for(const speciesId of Object.keys(SPECIES))for(const stage of [1,2,3]){
    const markup=pixelSpriteMarkup({speciesId,stage}),frame=MONSTER_FRAMES[speciesId]?.[stage-1]||{width:100,height:100};
    const crop=attributes(markup.match(/<svg class="pixel-sprite-crop"[^>]*>/)[0]);
    assert.equal(crop.overflow,'hidden');assert.equal(crop.x,'0');assert.equal(crop.y,'0');
    assert.equal(Number(crop.width),frame.width);assert.equal(Number(crop.height),frame.height);
    assert.equal(crop.viewBox,'0 0 '+frame.width+' '+frame.height);
  }
});
check('slime poses stay within the same growth column and use bounded pose rows',()=>{
  for(const stage of [1,2,3])for(const[pose,row]of [['idle',0],['blink',1],['jiggle',0],['sleepy',3]]){const{outer,x,y}=spriteFrame(pixelSpriteMarkup({speciesId:'GR05',stage,pose}));close(x,stage-1,'Slime growth column');close(y,row,'Slime pose row');assert.equal(outer['data-pose'],pose);}
  assert.equal(spriteFrame(pixelSpriteMarkup({pose:'bad'})).outer['data-pose'],'idle');
});
check('legacy SVG source tokens preserve the saved species and growth while rendering PNG frames',()=>{
  for(const speciesId of Object.keys(SPECIES))for(const[stage,growthXP,suffix]of [[1,0,'-baby'],[2,40,'-young'],[3,100,'']]){
    const token=pocketSprite({speciesId,growthXP,stage});assert.equal(token,'./assets/'+speciesId+suffix+'.svg');
    for(const source of [token,token+'?v=5']){const{outer}=spriteFrame(pixelSpriteFromSource(source,{name:'A remembered friend'}));assert.equal(outer['data-species-id'],speciesId);assert.equal(Number(outer['data-stage']),stage);}
  }
});
check('invalid sprite inputs fall back safely and growth always stays within the three stages',()=>{
  for(const stage of [-Infinity,-9,0,1.9,2.9,4,Infinity,NaN,'not a stage',null]){const{outer}=spriteFrame(pixelSpriteMarkup({speciesId:'<script>bad</script>',stage}));assert.equal(outer['data-species-id'],'GR05');assert.ok([1,2,3].includes(Number(outer['data-stage'])));}
  for(const source of ['',null,'javascript:alert(1)','https://example.com/evil.png','<img src=x onerror="bad">']){const markup=pixelSpriteFromSource(source);spriteFrame(markup);assert.doesNotMatch(markup,/<script|<img|javascript:|https:\/\//);}
});
check('untrusted sprite labels and classes stay escaped inside their attributes',()=>{
  const unsafe='\"><img src=x onerror="bad">\'&',markup=pixelSpriteMarkup({name:unsafe,className:unsafe,pose:unsafe}),{outer}=spriteFrame(markup);
  assert.doesNotMatch(markup,/<img|<script| onerror="/);assert.ok(Object.keys(outer).every(key=>['aria-label','class','role'].includes(key)||key.startsWith('data-')));assert.match(outer['aria-label'],/&quot;&gt;&lt;img/);assert.match(outer['aria-label'],/&#39;&amp;/);assert.match(outer.class,/&quot;&gt;&lt;img/);assert.equal(outer['data-pose'],'idle');
});
check('terrain and town logical tile grids map to distinct bounded physical frames',()=>{
  for(const key of ['terrain','town']){
    const atlas=PIXEL_ATLASES[key],columns=atlas.logicalColumns||atlas.columns,rows=atlas.logicalRows||atlas.rows,seen=new Set();
    assert.equal(columns,8);assert.equal(rows,key==='town'?2:3);
    assert.deepEqual([atlas.columns,atlas.rows],key==='town'?[4,4]:[8,3]);
    for(let row=0;row<rows;row++)for(let column=0;column<columns;column++){
      const markup=pixelTileMarkup(column,row,'tile',key),a=attributes(markup),x=Number(a['data-frame-x']??column),y=Number(a['data-frame-y']??row);assert.equal(a['data-atlas'],key);assert.equal(Number(a['data-tile-index']),column);assert.equal(Number(a['data-tile-row']),row);assert.ok(x>=0&&x<atlas.columns);assert.ok(y>=0&&y<atlas.rows);assert.ok(Number.isInteger(x)&&Number.isInteger(y));assert.equal(y*atlas.columns+x,row*columns+column);assert.ok(markup.includes('./assets/pixel/'+atlas.file));assert.doesNotMatch(markup,/NaN|Infinity|<svg|<path/);seen.add(x+','+y);
    }
    assert.equal(seen.size,columns*rows,'Every logical tile needs its own image frame');
  }
});
check('tile indices clamp without allowing arbitrary atlas URLs or HTML injection',()=>{
  for(const key of ['terrain','town','https://example.com/evil.png'])for(const[column,row]of [[-1,-10],[999,999],[1.5,0.5],[NaN,Infinity],['2','1']]){
    const markup=pixelTileMarkup(column,row,'\"><script>bad</script>',key),a=attributes(markup),atlas=PIXEL_ATLASES[a['data-atlas']];assert.ok(['terrain','town'].includes(a['data-atlas']));assert.ok(Number(a['data-tile-index'])>=0&&Number(a['data-tile-index'])<(atlas.logicalColumns||atlas.columns));assert.ok(Number(a['data-tile-row'])>=0&&Number(a['data-tile-row'])<(atlas.logicalRows||atlas.rows));assert.doesNotMatch(markup,/<script|https:\/\/|NaN|Infinity/);assert.match(a.class,/&quot;&gt;&lt;script&gt;/);
  }
});
check('care items map to twelve distinct bounded raster frames and keep untrusted labels escaped',()=>{
  const ids=['egg','egg-cracked','food-meal','food-berry','food-stew','toy-ball','soap','item-growth-treat','item-training-charm','ZoomFeather','coin','Emberseed'],atlas=PIXEL_ATLASES.care,seen=new Set();assert.deepEqual(Object.keys(PIXEL_ITEMS).sort(),[...ids].sort());
  ids.forEach((id,index)=>{const markup=pixelItemMarkup(id,{name:id}),outer=attributes(markup.match(/^<span\b[^>]*>/)[0]),image=attributes(markup.match(/<image\b[^>]*>/)[0]),x=Math.abs(Number(image.x))/100,y=Math.abs(Number(image.y))/100;assert.equal(PIXEL_ITEMS[id],index);assert.equal(outer['data-item-art'],id);assert.equal(outer['aria-label'],id);assert.equal(image.href,'./assets/pixel/'+atlas.file);assert.ok(Number.isInteger(x)&&x>=0&&x<atlas.columns&&Number.isInteger(y)&&y>=0&&y<atlas.rows);assert.equal(y*atlas.columns+x,index);assert.doesNotMatch(markup,/href="[^\"]*\.svg|<path|<circle/);seen.add(x+','+y);});assert.equal(seen.size,12);
  for(const id of ['unknown','constructor','__proto__','https://example.com/a.png'])assert.equal(pixelItemMarkup(id),'');const escaped=pixelItemMarkup('food-berry',{name:'\"><script>bad</script>',className:'\" onclick="bad'});assert.doesNotMatch(escaped,/<script| onclick="/);assert.match(escaped,/aria-label="&quot;&gt;&lt;script&gt;/);
});
check('the game does not require remote Google Fonts to draw its screens',()=>{
  const root=new URL('../dist/',import.meta.url),files=['index.html',...readdirSync(root).filter(name=>name.endsWith('.css'))];
  for(const file of files)assert.doesNotMatch(readFileSync(new URL(file,root),'utf8'),/fonts\.(?:googleapis|gstatic)\.com/i,file+' must work without fetching Google Fonts');
});
check('every registered PNG exists with dimensions matching its physical atlas aspect ratio',()=>{
  for(const[key,atlas]of Object.entries(PIXEL_ATLASES)){const info=pngInfo(atlas.file);assert.equal(info.width*atlas.rows,info.height*atlas.columns,key+' cells should be square');}
  pngInfo('pet-room.png');
});
check('every transparent atlas frame contains visible art and real transparent padding',()=>{
  for(const[key,atlas]of Object.entries(PIXEL_ATLASES).filter(([key])=>key!=='terrain')){
    const info=pngInfo(atlas.file),frames=MONSTER_SHEETS[key]?atlas.species.flatMap(id=>MONSTER_FRAMES[id]):Array.from({length:atlas.columns*atlas.rows},(_,index)=>({x:index%atlas.columns*info.width/atlas.columns,y:Math.floor(index/atlas.columns)*info.height/atlas.rows,width:info.width/atlas.columns,height:info.height/atlas.rows}));
    const alpha=frameAlpha(info,frames);for(let frame=0;frame<alpha.visible.length;frame++){assert.ok(alpha.visible[frame]>0,key+' frame '+frame+' must contain artwork');assert.ok(alpha.clear[frame]>0,key+' frame '+frame+' must contain transparent pixels');}
  }
});

console.log('\n'+checks+' pixel art contract checks passed.');
