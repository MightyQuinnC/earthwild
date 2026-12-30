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
lines+=['static const codec::Asset* const townSeeds[]={'+','.join('&townSeed'+str(i)for i in range(19))+'};','static codec::Asset* townAssets=nullptr;',
'codec::Asset* town_asset(unsigned index){if(index>=19)return nullptr;if(!townAssets){',
'#ifdef ESP_PLATFORM','void* bytes=heap_caps_malloc(sizeof(codec::Asset)*19,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);','#else','void* bytes=std::malloc(sizeof(codec::Asset)*19);','#endif',
'if(!bytes){return nullptr;}townAssets=static_cast<codec::Asset*>(bytes);for(unsigned i=0;i<19;++i)::new(static_cast<void*>(townAssets+i))codec::Asset(*townSeeds[i]);}return townAssets+index;}',
'}','const lv_image_dsc_t* town_building(unsigned index){auto* a=index<16?town_asset(index):nullptr;return a?codec::image(*a):nullptr;}',
'const lv_image_dsc_t* town_ground_image(unsigned index){auto* a=index<3?town_asset(16+index):nullptr;return a?codec::image(*a):nullptr;}',
'void trim_town_cache(unsigned keep){if(!townAssets){return;}codec::Asset* all[19];for(unsigned i=0;i<19;++i)all[i]=townAssets+i;codec::trim_pointers(all,keep);}','}']
(fw/'ui/generated/town-assets.cpp').write_text('\n'.join(lines)+'\n')
(fw/'ui/generated/town-assets.h').write_text('#pragma once\n#include "lvgl.h"\nnamespace hearthwild::art {\nconst lv_image_dsc_t* town_building(unsigned);\nconst lv_image_dsc_t* town_ground_image(unsigned);\nvoid trim_town_cache(unsigned);\n}\n')
(root/'assets/towns/town-buildings-manifest.json').write_text(json.dumps({'generator':'built-in image_gen','source':str(source.relative_to(root)),'sha256':hashlib.sha256(source.read_bytes()).hexdigest(),'ground_source':str(groundSource.relative_to(root)),'ground_sha256':hashlib.sha256(groundSource.read_bytes()).hexdigest(),'columns':4,'rows':4,'frame_size':72,'frames':records},indent=2)+'\n')
print('Town sprites:',sum(r['encoded_bytes']for r in records),'encoded bytes; PNG master preserved')
