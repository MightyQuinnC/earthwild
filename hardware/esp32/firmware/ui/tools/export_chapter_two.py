#!/usr/bin/env python3
"""Format approved Chapter Two PNG masters into bounded SD-only native assets.

No source artwork is repainted, masked, recolored or rewritten. Components are
isolated across nominal atlas seams; every native pixel samples the original
RGBA using nearest-neighbor/RGB565 conversion. All catalog metadata is const;
only64 lazy codec/cache slots are allocated on demand in PSRAM. This supports
large birthday scenes without a catalog-sized internal-RAM allocation.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct

import export_assets as assets

FW = Path(__file__).resolve().parents[2]
ROOT = FW.parents[2]
SOURCE = ROOT / 'assets/chapter-two'
OUTPUT = FW / 'ui/generated'
RIDES = (23, 27, 29, 30, 42, 46, 50, 51)
FIRST_ID = 735
CACHE_SLOTS = 64
_bounds_cache = {}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def components(image, columns, rows):
    w, h, channels, pixels = image
    if channels != 4:
        raise ValueError('Sprite atlas must retain RGBA')
    zeros = sum(a == 0 for row in pixels for a in row[3::4])
    if zeros < w*h//10:
        raise ValueError('Sprite master lacks clean genuine transparency')
    labels, regions = assets.alpha_components(image)
    counts = Counter(labels)
    rectangles = {}
    for position, label in enumerate(labels):
        if not label:
            continue
        x, y = position % w, position // w
        if label not in rectangles:
            rectangles[label] = [x,y,x+1,y+1]
        else:
            box = rectangles[label]
            box[0],box[1],box[2],box[3] = min(box[0],x),min(box[1],y),max(box[2],x+1),max(box[3],y+1)
    _bounds_cache.clear()
    _bounds_cache[id(labels)] = rectangles
    groups = [set() for _ in range(columns*rows)]
    anchors = []
    # Alpha extraction may trim the canvas and riding rows are taller than
    # ordinary moods. Find the requested number of substantial bodies in each
    # column, then order by vertical position instead of clipping uniform rows.
    for column in range(columns):
        candidates = [(label,cx,cy) for label,cx,cy in regions
                      if min(columns-1,int(cx*columns/w))==column and counts[label]>=80]
        main = sorted(candidates,key=lambda item:counts[item[0]],reverse=True)[:rows]
        if len(main)!=rows:
            raise ValueError('Missing body in atlas column '+str(column))
        for row,(label,cx,cy) in enumerate(sorted(main,key=lambda item:item[2])):
            index=row*columns+column
            groups[index].add(label)
            anchors.append((index,label,cx,cy))
    primary = {label for _,label,_,_ in anchors}
    for label,cx,cy in regions:
        if label in primary or counts[label]<2:
            continue
        box=rectangles[label]
        def distance(anchor):
            _,owner,ax,ay=anchor
            other=rectangles[owner]
            dx=max(other[0]-box[2],box[0]-other[2],0)/(w/columns)
            dy=max(other[1]-box[3],box[1]-other[3],0)/(h/rows)
            return dx*dx+dy*dy+.001*((cx-ax)**2/(w/columns)**2+(cy-ay)**2/(h/rows)**2)
        groups[min(anchors,key=distance)[0]].add(label)
    for index, group in enumerate(groups):
        if not group or sum(counts[n] for n in group) < 80:
            raise ValueError('Missing sprite in atlas cell '+str(index))
    return labels, groups


def bounds(image, labels, group):
    rectangles = _bounds_cache.get(id(labels))
    if rectangles is None:
        return assets.component_bounds(image,labels,group)
    selected=[rectangles[label] for label in group]
    left=max(0,min(b[0] for b in selected)-1)
    top=max(0,min(b[1] for b in selected)-1)
    right=min(image[0],max(b[2] for b in selected)+1)
    bottom=min(image[1],max(b[3] for b in selected)+1)
    return left,top,right-left,bottom-top


def native(image, labels, group, width, height, scale, cx, bottom):
    x, y, sw, sh = bounds(image, labels, group)
    dx = width/2-cx*scale
    dy = height-4-bottom*scale
    if dx+x*scale < 2 or dy+y*scale < 2 or dx+(x+sw)*scale > width-2 or dy+(y+sh)*scale > height-2:
        raise ValueError('Complete sprite exceeds body-preserving native frame')
    colors, alpha = bytearray(), bytearray()
    for py in range(height):
        for px in range(width):
            sx, sy = int((px+.5-dx)/scale), int((py+.5-dy)/scale)
            r = g = b = a = 0
            if 0 <= sx < image[0] and 0 <= sy < image[1]:
                r, g, b, a = assets.pixel(image, sx, sy)
                if a and labels[sy*image[0]+sx] not in group:
                    edge = any(labels[yy*image[0]+xx] in group
                               for yy in range(max(0,sy-1),min(image[1],sy+2))
                               for xx in range(max(0,sx-1),min(image[0],sx+2)))
                    if not edge:
                        a = 0
                if not a:
                    r = g = b = 0
            colors.extend(struct.pack('<H',((r>>3)<<11)|((g>>2)<<5)|(b>>3)))
            alpha.append(a)
    points = [(i%width,i//width) for i,a in enumerate(alpha) if a>=16]
    if not points:
        raise ValueError('Empty native image')
    bb = [min(p[0] for p in points),min(p[1] for p in points),max(p[0] for p in points)+1,max(p[1] for p in points)+1]
    return bytes(colors+alpha), dict(crop=[x,y,sw,sh],alpha_bounds=bb,scale=scale,
                                    source_center=cx,source_baseline=bottom)


def rectangle(image, rect, width, height, alpha=False):
    return assets.convert(image,rect,width,height,alpha,False)


def emit_cpp(output, records):
    # Meta is immutable and emitted to flash; do not create one codec::Asset
    # per catalog frame. Cache entries are initialized only when used.
    lines = ['// Generated by export_chapter_two.py; masters remain unchanged.',
             '#include "chapter_two_assets.hpp"','#include "asset_codec.hpp"',
             '#include <cstdint>','#include <new>','namespace hearthwild::art { namespace {',
             'struct Meta { unsigned bytes; std::uint16_t width,height; bool alpha; std::int16_t left,top,right,bottom; };',
             'static constexpr Meta catalog[]={']
    for r in records:
        bb=r.get('alpha_bounds',[0,0,r['width'],r['height']])
        lines.append('{'+','.join(map(str,[r['bytes'],r['width'],r['height']]))+','+str(r['alpha']).lower()+','+','.join(map(str,bb))+'},')
    lines += ['};','static_assert(sizeof(catalog)/sizeof(catalog[0])==666);',
              'struct Slot { unsigned key=65535; codec::Asset asset{}; MountedSprite view{}; };',
              'static constexpr unsigned slotCount=64;',
              'static Slot* cache=nullptr;',
              'static Slot* slots(){',
              ' if(cache){return cache;}',
              '#ifdef ESP_PLATFORM',
              ' void* memory=heap_caps_malloc(sizeof(Slot)*slotCount,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);',
              '#else',
              ' void* memory=std::malloc(sizeof(Slot)*slotCount);',
              '#endif',
              ' if(!memory){return nullptr;}',
              ' cache=static_cast<Slot*>(memory);',
              ' for(unsigned i=0;i<slotCount;++i){new(cache+i) Slot();}',
              ' return cache;',
              '}',
              'static const lv_image_dsc_t* get(unsigned key,Slot** selected=nullptr){',
              ' if(key>=666){return nullptr;}',
              ' Slot* pool=slots();if(!pool){return nullptr;}Slot* slot=nullptr;',
              ' for(unsigned i=0;i<slotCount;++i){auto& s=pool[i];if(s.key==key){slot=&s;break;}}',
              ' if(!slot){for(unsigned i=0;i<slotCount;++i){auto& s=pool[i];if(!s.asset.decoded){slot=&s;break;}}}',
              ' if(!slot){return nullptr;}',
              ' if(slot->key!=key){const auto& m=catalog[key];slot->key=key;',
              '  slot->asset=codec::Asset(codec::Source::external((key<645?735:737)+key),m.bytes,m.width,m.height,m.alpha,nullptr,{},0,m.alpha?2:1);slot->view={};}',
              ' const auto* image=codec::image(slot->asset);if(!image){return nullptr;}if(selected){*selected=slot;}return image;',
              '}',
              '} // namespace',
              'const lv_image_dsc_t* chapterTwoMonster(unsigned species,int stage,unsigned mood){',
              ' if(species<22||species>59||stage<1||stage>3||mood>4){return nullptr;}',
              ' if(species==59){return get(645+unsigned(stage-1)*5+mood);}',
              ' return get((species-22)*15+unsigned(stage-1)*5+mood);}',
              'const MountedSprite* chapterTwoMounted(unsigned species,int stage,unsigned avatar){',
              ' if(stage<1||stage>3||avatar>1){return nullptr;}',
              ' if(species==59){const unsigned key=660+avatar*3+unsigned(stage-1);Slot* slot=nullptr;const auto* image=get(key,&slot);if(!image){return nullptr;}const auto& m=catalog[key];slot->view={image,16,80,64,128,128,176,m.left,m.top,m.right,m.bottom};return &slot->view;}',
              ' static constexpr unsigned rides[]={23,27,29,30,42,46,50,51};unsigned n=8;for(unsigned i=0;i<8;++i){if(rides[i]==species){n=i;}}if(n==8){return nullptr;}',
              ' const unsigned key=555+n*6+avatar*3+unsigned(stage-1);Slot* slot=nullptr;const auto* image=get(key,&slot);if(!image){return nullptr;}',
              ' const auto& m=catalog[key];slot->view={image,16,80,64,128,128,176,m.left,m.top,m.right,m.bottom};return &slot->view;}',
              'const lv_image_dsc_t* chapterTwoScene(unsigned world,unsigned region,bool town){',
              ' if(world<1||world>2||region>4){return nullptr;}return get(603+((world-1)*5+region)*2+unsigned(town));}',
              'const lv_image_dsc_t* chapterTwoProp(unsigned world,unsigned kind,unsigned state){',
              ' if(world<1||world>2||kind>4){return nullptr;}',
              ' if(kind<4){return get(623+(world-1)*4+kind);}if(state>2){return nullptr;}return get(631+(world-1)*3+state);}',
              'const lv_image_dsc_t* chapterTwoNpc(unsigned id){return id<8?get(637+id):nullptr;}',
              'void trimChapterTwoCache(unsigned keep){if(!cache){return;}codec::Asset* all[64];for(unsigned i=0;i<slotCount;++i){all[i]=&cache[i].asset;}codec::trim_pointers(all,keep);for(unsigned i=0;i<slotCount;++i){auto& s=cache[i];if(!s.asset.decoded){s.key=65535;s.view={};}}}',
              '} // namespace hearthwild::art']
    (output/'chapter-two-assets.cpp').write_text('\n'.join(lines)+'\n')


def build(source=SOURCE, output=OUTPUT):
    source, output=Path(source),Path(output)
    requests=json.loads((source/'source-request-index.json').read_text())['requests']
    if [r['id'] for r in requests]!=list(range(22,59)):
        raise ValueError('Expected all37 original species in canonical order')
    output.mkdir(parents=True,exist_ok=True)
    pixels=output/'chapter-two-pixels';pixels.mkdir(exist_ok=True)
    records=[];mounted=[]
    def add(key,data,width,height,alpha,**meta):
        filename=key.replace('::','-')+('.rgb565a8' if alpha else '.rgb565')
        path=pixels/filename;path.write_bytes(data)
        record=dict(key=key,file='chapter-two-pixels/'+filename,bytes=len(data),sha256=hashlib.sha256(data).hexdigest(),width=width,height=height,alpha=alpha,**meta)
        records.append(record)
        return record
    for req in requests:
        path=source/req['file'];image=assets.png(path)
        labels,groups=components(image,3,req['rows'])
        source_sha=digest(path)
        if req.get('selected_sha256') and req['selected_sha256']!=source_sha:
            raise ValueError('Selected monster master changed: '+req['file'])
        for stage in range(3):
            shapes=[bounds(image,labels,groups[mood*3+stage]) for mood in range(5)]
            maximum=max(max(b[2:]) for b in shapes)
            scale=(60,76,88)[stage]/maximum
            target=None
            for mood in range(5):
                group=groups[mood*3+stage];x,y,w,h=shapes[mood]
                data,meta=native(image,labels,group,96,96,scale,x+w/2,y+h)
                record=add(f'chapter-two::monster-{req["id"]}-{stage+1}-{mood}',data,96,96,True,
                           kind='monster',species=req['id'],stage=stage+1,mood=mood,
                           world=1 if req['id']<40 else 2 if req['id']<58 else 0,
                           source='assets/chapter-two/'+req['file'],source_sha256=source_sha,**meta)
                if mood==0:target=record
            if req['mounted']:
                normal=shapes[0]
                for avatar in range(2):
                    group=groups[(5+avatar)*3+stage]
                    x,y,w,h=bounds(image,labels,group)
                    # The approved design keeps the creature's width from its
                    # unmounted Happy row. Position its base at the same96px
                    # origin, with rider overhead and no whole-pair fitting.
                    cx=x+w/2
                    pair_scale=scale
                    data,meta=native(image,labels,group,128,176,pair_scale,cx,y+h)
                    mounted.append((req,stage,avatar,data,meta,source_sha))
    if len(records)!=555:
        raise ValueError('Expected555 growth/mood frames')
    for req,stage,avatar,data,meta,source_sha in sorted(mounted,key=lambda r:(r[0]['id'],r[2],r[1])):
        add(f'chapter-two::mounted-{req["id"]}-{avatar}-{stage+1}',data,128,176,True,
            kind='mounted',species=req['id'],stage=stage+1,avatar=avatar,
            origin=[16,80],pivot=[64,128],source='assets/chapter-two/'+req['file'],source_sha256=source_sha,**meta)
    if len(records)!=603:
        raise ValueError('Expected48 complete mounted pairs')
    for world in (1,2):
        for region in range(5):
            path=source/'environments'/f'{world}-{region}.png';image=assets.png(path)
            for town in (False,True):
                rect=(0,int(town)*image[1]//2,image[0],image[1]//2)
                data=rectangle(image,rect,368,320,False)
                add(f'chapter-two::scene-{world}-{region}-{int(town)}',data,368,320,False,
                    kind='scene',world=world,region=region,town=town,source=str(path.relative_to(ROOT)),source_sha256=digest(path),crop=rect)
    for world in (1,2):
        path=source/'props/facilities.png';image=assets.png(path)
        labels,groups=components(image,4,2)
        for kind in range(4):
            group=groups[(world-1)*4+kind];x,y,w,h=bounds(image,labels,group)
            data,meta=native(image,labels,group,88,88,80/max(w,h),x+w/2,y+h)
            add(f'chapter-two::prop-{world}-{kind}-0',data,88,88,True,kind='prop',world=world,prop=kind,state=0,source=str(path.relative_to(ROOT)),source_sha256=digest(path),**meta)
    path=source/'props/ship-repairs.png';image=assets.png(path);labels,groups=components(image,3,2)
    for world in (1,2):
        for state in range(3):
            group=groups[(world-1)*3+state];x,y,w,h=bounds(image,labels,group)
            data,meta=native(image,labels,group,112,112,104/max(w,h),x+w/2,y+h)
            add(f'chapter-two::prop-{world}-4-{state}',data,112,112,True,kind='prop',world=world,prop=4,state=state,source=str(path.relative_to(ROOT)),source_sha256=digest(path),**meta)
    path=source/'npcs/locals.png';image=assets.png(path);labels,groups=components(image,2,4)
    for npc in range(8):
        group=groups[npc];x,y,w,h=bounds(image,labels,group)
        data,meta=native(image,labels,group,64,80,min(56/w,72/h),x+w/2,y+h)
        add(f'chapter-two::npc-{npc}',data,64,80,True,kind='npc',npc=npc,source=str(path.relative_to(ROOT)),source_sha256=digest(path),**meta)
    if len(records)!=645:
        raise ValueError('Incomplete Chapter Two asset catalog')
    # Append Sandsting after every original Chapter Two lookup. SD IDs skip
    # the two already released covers, preserving all old cache identities.
    request=json.loads((source.parent/'desert/source-request.json').read_text());path=source.parent/'desert'/request['file'];assert digest(path)==request['selected_sha256'];image=assets.png(path)
    labels,groups=components(image,3,7);source_sha=digest(path);pairs=[]
    for stage in range(3):
        shapes=[bounds(image,labels,groups[mood*3+stage]) for mood in range(5)]
        scale=(60,76,88)[stage]/max(max(b[2:]) for b in shapes)
        for mood in range(5):
            group=groups[mood*3+stage];x,y,w,h=shapes[mood]
            data,meta=native(image,labels,group,96,96,scale,x+w/2,y+h)
            add(f'desert::monster-59-{stage+1}-{mood}',data,96,96,True,kind='monster',species=59,stage=stage+1,mood=mood,world=0,source=str(path.relative_to(ROOT)),source_sha256=source_sha,**meta)
        for avatar in range(2):
            group=groups[(5+avatar)*3+stage];x,y,w,h=bounds(image,labels,group)
            data,meta=native(image,labels,group,128,176,scale,x+w/2,y+h)
            pairs.append((avatar,stage,data,meta))
    for avatar,stage,data,meta in sorted(pairs):
        add(f'desert::mounted-59-{avatar}-{stage+1}',data,128,176,True,kind='mounted',species=59,stage=stage+1,avatar=avatar,origin=[16,80],pivot=[64,128],source=str(path.relative_to(ROOT)),source_sha256=source_sha,**meta)
    if len(records)!=666:raise ValueError('Incomplete original catalog plus Sandsting')
    result=dict(schema=1,append_after=734,entries=records,cache_slots=CACHE_SLOTS,
                cache_metadata_storage='lazy PSRAM allocation; one internal pointer',
                immutable_catalog=True,format='raw RGB565/A8 planes',total_bitmap_bytes=sum(r['bytes'] for r in records))
    (output/'chapter-two-manifest.json').write_text(json.dumps(result,indent=2)+'\n')
    emit_cpp(output,records)
    print(json.dumps(dict(entries=len(records),first_id=FIRST_ID,last_id=FIRST_ID+len(records)+1,bytes=result['total_bitmap_bytes'],cache_slots=CACHE_SLOTS)))
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source',type=Path,default=SOURCE)
    p.add_argument('--output',type=Path,default=OUTPUT)
    a=p.parse_args();build(a.source,a.output)
