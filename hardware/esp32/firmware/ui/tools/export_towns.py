#!/usr/bin/env python3
"""Deterministic crops/format conversion of the original transparent town atlas."""
from pathlib import Path
import hashlib,json
from export_assets import png,alpha_bounds,convert,rle_pixels
fw=Path(__file__).resolve().parents[2];root=fw.parents[2];source=root/'assets/towns/earthwild-town-buildings-v1.png';image=png(source);w,h=image[:2];assert image[2]==4
lines=['// Generated from approved PNG by export_towns.py.','#include "town-assets.h"','#include "../asset_codec.hpp"','#include <new>','namespace hearthwild::art {','namespace {'];records=[]
for i in range(16):
 x,y=i%4*w//4,i//4*h//4;rect=(x,y,(i%4+1)*w//4-x,(i//4+1)*h//4-y);rect=alpha_bounds(image,rect)
 raw=convert(image,rect,72,72,True,True);encoded=rle_pixels(raw,True)
 lines+=['static const unsigned char townPixels'+str(i)+'[]={'+','.join(map(str,encoded))+'};',f'static constexpr codec::Asset townSeed{i}{{townPixels{i},sizeof(townPixels{i}),72,72,true}};']
 records.append({'index':i,'crop':rect,'encoded_bytes':len(encoded),'pixels_sha256':hashlib.sha256(raw).hexdigest()})
groundSource=root/'assets/towns/earthwild-town-grounds-v1.png';ground=png(groundSource);gw,gh=ground[:2]
for n in range(3):
 i=16+n;x=n*gw//3;rect=(x,0,(n+1)*gw//3-x,gh)
 raw=convert(ground,rect,184,160,False,False);encoded=rle_pixels(raw,False)
 lines+=['static const unsigned char townPixels'+str(i)+'[]={'+','.join(map(str,encoded))+'};',f'static constexpr codec::Asset townSeed{i}{{townPixels{i},sizeof(townPixels{i}),184,160,false}};']
 records.append({'index':i,'role':'town-ground','crop':rect,'encoded_bytes':len(encoded),'pixels_sha256':hashlib.sha256(raw).hexdigest()})
# Appended IDs preserve the original nineteen images for existing layouts.
for name,cols,rows,count,size,alpha in [('damaged-buildings-v2',4,4,12,72,True),('monster-buildings-v2',4,6,24,72,True),('materials-v2',4,2,8,48,False),('props-v2',4,2,8,64,True)]:
 sourceFile=root/('assets/towns/earthwild-town-'+name+'.png');atlas=png(sourceFile);aw,ah=atlas[:2]
 for n in range(count):
  i=len(records);x=n%cols*aw//cols;y=n//cols*ah//rows;rect=(x,y,(n%cols+1)*aw//cols-x,(n//cols+1)*ah//rows-y)
  if alpha:rect=alpha_bounds(atlas,rect)
  raw=convert(atlas,rect,size,size,alpha,alpha);encoded=rle_pixels(raw,alpha)
  lines+=['static const unsigned char townPixels'+str(i)+'[]={'+','.join(map(str,encoded))+'};',f'static constexpr codec::Asset townSeed{i}{{townPixels{i},sizeof(townPixels{i}),{size},{size},{str(alpha).lower()}}};']
  records.append({'index':i,'role':name,'source':str(sourceFile.relative_to(root)),'source_sha256':hashlib.sha256(sourceFile.read_bytes()).hexdigest(),'crop':rect,'encoded_bytes':len(encoded),'pixels_sha256':hashlib.sha256(raw).hexdigest()})
# Six full-resolution, route-aligned district paintings; never crop buildings into terrain.
sourceFile=root/'assets/towns/earthwild-town-district-grounds-v3.png';atlas=png(sourceFile);aw,ah=atlas[:2]
for town in range(3):
 for side in range(2):
  i=len(records);rect=(town*aw//3,side*ah//2,(town+1)*aw//3-town*aw//3,(side+1)*ah//2-side*ah//2)
  raw=convert(atlas,rect,368,314,False,False);encoded=rle_pixels(raw,False)
  lines+=['static const unsigned char townPixels'+str(i)+'[]={'+','.join(map(str,encoded))+'};',f'static constexpr codec::Asset townSeed{i}{{townPixels{i},sizeof(townPixels{i}),368,314,false}};']
  records.append({'index':i,'role':'district-ground-v3','town':town,'monsters':bool(side),'source':str(sourceFile.relative_to(root)),'source_sha256':hashlib.sha256(sourceFile.read_bytes()).hexdigest(),'crop':rect,'encoded_bytes':len(encoded),'pixels_sha256':hashlib.sha256(raw).hexdigest()})
sourceFile=root/'assets/towns/earthwild-town-services-v3.png';atlas=png(sourceFile);aw,ah=atlas[:2]
for n in range(2):
 i=len(records);rect=alpha_bounds(atlas,(n*aw//2,0,(n+1)*aw//2-n*aw//2,ah))
 raw=convert(atlas,rect,64,72,True,True);encoded=rle_pixels(raw,True)
 lines+=['static const unsigned char townPixels'+str(i)+'[]={'+','.join(map(str,encoded))+'};',f'static constexpr codec::Asset townSeed{i}{{townPixels{i},sizeof(townPixels{i}),64,72,true}};']
 records.append({'index':i,'role':'town-service-v3','service':['board','shrine'][n],'source':str(sourceFile.relative_to(root)),'source_sha256':hashlib.sha256(sourceFile.read_bytes()).hexdigest(),'crop':rect,'encoded_bytes':len(encoded),'pixels_sha256':hashlib.sha256(raw).hexdigest()})
sourceFile=root/'assets/world/toxic-wastes.png';atlas=png(sourceFile);aw,ah=atlas[:2];i=len(records);rect=(0,0,aw,ah)
raw=convert(atlas,rect,368,314,False,False);encoded=rle_pixels(raw,False)
lines+=['static const unsigned char townPixels'+str(i)+'[]={'+','.join(map(str,encoded))+'};',f'static constexpr codec::Asset townSeed{i}{{townPixels{i},sizeof(townPixels{i}),368,314,false}};']
records.append({'index':i,'role':'toxic-wastes','source':str(sourceFile.relative_to(root)),'source_sha256':hashlib.sha256(sourceFile.read_bytes()).hexdigest(),'crop':rect,'encoded_bytes':len(encoded),'pixels_sha256':hashlib.sha256(raw).hexdigest()})
sourceFile=root/'assets/items/trail-items-v1.png';atlas=png(sourceFile);aw,ah=atlas[:2]
for n in range(12):
 i=len(records);x=n%4*aw//4;y=n//4*ah//3;rect=alpha_bounds(atlas,(x,y,(n%4+1)*aw//4-x,(n//4+1)*ah//3-y))
 raw=convert(atlas,rect,64,64,True,True);encoded=rle_pixels(raw,True)
 lines+=['static const unsigned char townPixels'+str(i)+'[]={'+','.join(map(str,encoded))+'};',f'static constexpr codec::Asset townSeed{i}{{townPixels{i},sizeof(townPixels{i}),64,64,true}};']
 records.append({'index':i,'role':'catalog-item','item':n,'source':str(sourceFile.relative_to(root)),'source_sha256':hashlib.sha256(sourceFile.read_bytes()).hexdigest(),'crop':rect,'encoded_bytes':len(encoded),'pixels_sha256':hashlib.sha256(raw).hexdigest()})
# Sixteen remaining inventory icons, appended after the original catalog art.
sourceFile=root/'assets/items/core-items-v1.png';atlas=png(sourceFile);aw,ah=atlas[:2]
for n in range(16):
 i=len(records);x=n%4*aw//4;y=n//4*ah//4;rect=alpha_bounds(atlas,(x,y,(n%4+1)*aw//4-x,(n//4+1)*ah//4-y))
 raw=convert(atlas,rect,64,64,True,True);encoded=rle_pixels(raw,True)
 lines+=['static const unsigned char townPixels'+str(i)+'[]={'+','.join(map(str,encoded))+'};',f'static constexpr codec::Asset townSeed{i}{{townPixels{i},sizeof(townPixels{i}),64,64,true}};']
 records.append({'index':i,'role':'inventory-item','item':n if n<15 else 27,'source':str(sourceFile.relative_to(root)),'source_sha256':hashlib.sha256(sourceFile.read_bytes()).hexdigest(),'crop':rect,'encoded_bytes':len(encoded),'pixels_sha256':hashlib.sha256(raw).hexdigest()})
# Original six-effect, four-keyframe atlas. Append IDs so old artwork stays stable.
sourceFile=root/'assets/effects/spell-effects-v1.png';sheet=png(sourceFile);sw,sh=sheet[:2]
for effect in range(6):
 for frame in range(4):
  rect=(effect*sw//6,frame*sh//4,sw//6,sh//4)
  raw=convert(sheet,rect,96,96,True,True);encoded=rle_pixels(raw,3);i=len(records)
  lines+=['static const unsigned char townPixels'+str(i)+'[]={'+','.join(map(str,encoded))+'};',f'static constexpr codec::Asset townSeed{i}{{townPixels{i},sizeof(townPixels{i}),96,96,true}};']
  records.append({'index':i,'role':'spell-effect','effect':effect,'frame':frame,'source':str(sourceFile.relative_to(root)),'source_sha256':hashlib.sha256(sourceFile.read_bytes()).hexdigest(),'crop':rect,'encoded_bytes':len(encoded),'pixels_sha256':hashlib.sha256(raw).hexdigest()})
N=len(records)
lines+=['static const codec::Asset* const townSeeds[]={'+','.join('&townSeed'+str(i)for i in range(N))+'};','static codec::Asset* townAssets=nullptr;',
f'codec::Asset* town_asset(unsigned index){{if(index>={N})return nullptr;if(!townAssets){{',
'#ifdef ESP_PLATFORM',f'void* bytes=heap_caps_malloc(sizeof(codec::Asset)*{N},MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);','#else',f'void* bytes=std::malloc(sizeof(codec::Asset)*{N});','#endif',
f'if(!bytes){{return nullptr;}}townAssets=static_cast<codec::Asset*>(bytes);for(unsigned i=0;i<{N};++i)::new(static_cast<void*>(townAssets+i))codec::Asset(*townSeeds[i]);}}return townAssets+index;}}',
'}','const lv_image_dsc_t* town_frame(unsigned index){auto* a=town_asset(index);return a?codec::image(*a):nullptr;}',
'const lv_image_dsc_t* town_building(unsigned i){return i<16?town_frame(i):nullptr;}',
'const lv_image_dsc_t* town_ground_image(unsigned i){return i<3?town_frame(16+i):nullptr;}',
'const lv_image_dsc_t* town_damaged_building(unsigned i){return i<12?town_frame(19+i):nullptr;}',
'const lv_image_dsc_t* town_monster_building(unsigned town,unsigned i,bool damaged){return town<3&&i<4?town_frame(31+town*8+(damaged?4:0)+i):nullptr;}',
'const lv_image_dsc_t* town_material(unsigned i){return i<8?town_frame(55+i):nullptr;}',
'const lv_image_dsc_t* town_prop(unsigned i){return i<8?town_frame(63+i):nullptr;}',
'const lv_image_dsc_t* catalog_item_image(unsigned i){return i==10||i==13?town_frame(102):i<12?town_frame(80+i):i==12?town_frame(89):i==13?town_frame(90):i==14?town_frame(95):nullptr;}',
'const lv_image_dsc_t* inventory_item_image(unsigned i){return i==25||i==28?town_frame(102):i<15?town_frame(92+i):i<27?town_frame(80+i-15):i==27?town_frame(89):i==28?town_frame(90):i==29?town_frame(95):i==30?town_frame(107):nullptr;}',
'const lv_image_dsc_t* spell_fx_image(unsigned effect,unsigned frame){return effect<6&&frame<4?town_frame(108+effect*4+frame):nullptr;}',
'const lv_image_dsc_t* toxic_landscape(){return town_frame(79);}',
'const lv_image_dsc_t* town_service(unsigned i){return i<2?town_frame(77+i):nullptr;}',
'const lv_image_dsc_t* town_district_ground(unsigned town,bool monsters){return town<3?town_frame(71+town*2+unsigned(monsters)):nullptr;}',
f'void trim_town_cache(unsigned keep){{if(!townAssets){{return;}}codec::Asset* all[{N}];for(unsigned i=0;i<{N};++i)all[i]=townAssets+i;codec::trim_pointers(all,keep);}}','}']
(fw/'ui/generated/town-assets.cpp').write_text('\n'.join(lines)+'\n')
(fw/'ui/generated/town-assets.h').write_text('#pragma once\n#include "lvgl.h"\nnamespace hearthwild::art {\nconst lv_image_dsc_t* town_building(unsigned);\nconst lv_image_dsc_t* town_ground_image(unsigned);\nconst lv_image_dsc_t* town_frame(unsigned);\nconst lv_image_dsc_t* town_damaged_building(unsigned);\nconst lv_image_dsc_t* town_monster_building(unsigned,unsigned,bool);\nconst lv_image_dsc_t* town_material(unsigned);\nconst lv_image_dsc_t* town_prop(unsigned);\nconst lv_image_dsc_t* town_district_ground(unsigned,bool);\nconst lv_image_dsc_t* town_service(unsigned);\nconst lv_image_dsc_t* toxic_landscape();\nconst lv_image_dsc_t* catalog_item_image(unsigned);\nconst lv_image_dsc_t* inventory_item_image(unsigned);\nconst lv_image_dsc_t* spell_fx_image(unsigned,unsigned);\nvoid trim_town_cache(unsigned);\n}\n')
(root/'assets/towns/town-buildings-manifest.json').write_text(json.dumps({'generator':'built-in image_gen','source':str(source.relative_to(root)),'sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'ground_source':str(groundSource.relative_to(root)),'ground_sha256':hashlib.sha256(groundSource.read_bytes()).hexdigest(),'frame_size':72,'frames':records},indent=2)+'\n')
print('Town sprites:',len(records),'frames,',sum(r['encoded_bytes']for r in records),'encoded bytes; PNG masters preserved')
