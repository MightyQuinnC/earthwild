#!/usr/bin/env python3
"""Release checks for native Chapter Two artwork, integrity and lazy cache."""
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

import export_chapter_two as export


class ChapterTwoArtwork(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.manifest=json.loads((export.OUTPUT/'chapter-two-manifest.json').read_text())
        cls.entries=cls.manifest['entries']

    def test_complete_original_roster_and_lookup_order(self):
        self.assertEqual(self.manifest['append_after'],734)
        self.assertEqual(len(self.entries),666)
        self.assertEqual(len({r['key'] for r in self.entries}),666)
        for species in range(22,59):
            for stage in range(1,4):
                hashes=set()
                for mood in range(5):
                    record=self.entries[(species-22)*15+(stage-1)*5+mood]
                    self.assertEqual((record['species'],record['stage'],record['mood']),(species,stage,mood))
                    hashes.add(record['sha256'])
                self.assertEqual(len(hashes),5,'Five real mood frames required')
        for n,species in enumerate(export.RIDES):
            for avatar in range(2):
                for stage in range(1,4):
                    r=self.entries[555+n*6+avatar*3+stage-1]
                    self.assertEqual((r['species'],r['avatar'],r['stage']),(species,avatar,stage))

    def test_native_bytes_alpha_and_immutable_sources(self):
        sources={}
        for r in self.entries:
            with self.subTest(key=r['key']):
                data=(export.OUTPUT/r['file']).read_bytes()
                self.assertEqual(len(data),r['bytes'])
                self.assertEqual(len(data),r['width']*r['height']*(3 if r['alpha'] else 2))
                self.assertEqual(hashlib.sha256(data).hexdigest(),r['sha256'])
                sources[r['source']]=r['source_sha256']
                if r['alpha']:
                    w,h=r['width'],r['height'];plane=data[w*h*2:]
                    self.assertTrue(any(a>=128 for a in plane))
                    self.assertEqual(max(plane[:w]+plane[-w:]),0)
                    self.assertTrue(all(plane[y*w]==plane[(y+1)*w-1]==0 for y in range(h)))
        for source,expected in sources.items():
            self.assertEqual(export.digest(export.ROOT/source),expected)

    def test_flash_catalog_and_bounded_psram_metadata(self):
        cpp=(export.OUTPUT/'chapter-two-assets.cpp').read_text()
        self.assertIn('static constexpr Meta catalog[]',cpp)
        self.assertIn('static Slot* cache=nullptr',cpp)
        self.assertIn('MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT',cpp)
        self.assertNotIn('static Slot slots[',cpp)
        self.assertEqual(self.manifest['cache_slots'],64)

    def test_native_api_cache_pressure_failure_and_recovery(self):
        compiler=shutil.which('clang++') or shutil.which('g++')
        self.assertIsNotNone(compiler)
        lvgl=export.FW/'managed_components/lvgl__lvgl'
        self.assertTrue((lvgl/'lvgl.h').exists())
        program=r'''
#include "chapter_two_assets.hpp"
#include "asset_codec.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
static unsigned missing=0,failed=0,reads=0;
namespace hw::graphics {
bool isKnownMissing(std::uint16_t id){return id==missing;}
bool read(std::uint16_t id,unsigned char* output,unsigned bytes){++reads;if(id==failed){return false;}std::memset(output,127,bytes);return true;}
}
extern "C" void lv_image_cache_drop(const void*){}
int main(){using namespace hearthwild::art;
 assert(!chapterTwoMonster(21,1,0));assert(!chapterTwoMonster(60,1,0));
 assert(!chapterTwoMonster(22,0,0));assert(!chapterTwoMonster(22,4,0));assert(!chapterTwoMonster(22,1,5));
 assert(!chapterTwoMounted(22,1,0));assert(!chapterTwoMounted(23,1,2));
 assert(!chapterTwoScene(0,0));assert(!chapterTwoScene(1,5));assert(!chapterTwoProp(2,4,3));assert(!chapterTwoNpc(8));
 for(unsigned species=22;species<=59;++species){
  trimChapterTwoCache(0);
  for(int stage=1;stage<=3;++stage){for(unsigned mood=0;mood<5;++mood){auto* p=chapterTwoMonster(species,stage,mood);assert(p&&p->header.w==96&&p->header.h==96&&p->data_size==27648);}}
 }
 trimChapterTwoCache(0);
 // Forty simultaneous birthday monsters fit without internal-RAM catalog arrays.
 for(unsigned i=0;i<40;++i){assert(chapterTwoMonster(22+i/15,int((i%15)/5)+1,i%5));}
 const auto before=reads;assert(chapterTwoMonster(22,1,0));assert(reads==before);
 for(unsigned i=40;i<64;++i){assert(chapterTwoMonster(22+i/15,int((i%15)/5)+1,i%5));}
 assert(!chapterTwoMonster(26,1,4)); //65th unique descriptor: clean cache-full fallback.
 trimChapterTwoCache(0);assert(codec::cached_bytes==0);
 for(unsigned species:{23u,27u,29u,30u,42u,46u,50u,51u,59u}){
  trimChapterTwoCache(0);for(unsigned avatar=0;avatar<2;++avatar){for(int stage=1;stage<=3;++stage){auto* p=chapterTwoMounted(species,stage,avatar);assert(p&&p->image&&p->width==128&&p->height==176&&p->originY==80);}}
 }
 trimChapterTwoCache(0);missing=735;const auto previous=reads;assert(!chapterTwoMonster(22,1,0));assert(reads==previous);missing=0;assert(chapterTwoMonster(22,1,0));
 trimChapterTwoCache(0);failed=735;assert(!chapterTwoMonster(22,1,0));assert(codec::cached_bytes==0);failed=0;assert(chapterTwoMonster(22,1,0));
 for(unsigned world=1;world<=2;++world){for(unsigned region=0;region<5;++region){trimChapterTwoCache(0);assert(chapterTwoScene(world,region));assert(chapterTwoScene(world,region,true));}}
 for(unsigned world=1;world<=2;++world){trimChapterTwoCache(0);for(unsigned kind=0;kind<4;++kind){assert(chapterTwoProp(world,kind));}for(unsigned state=0;state<3;++state){assert(chapterTwoProp(world,4,state));}}
 trimChapterTwoCache(0);for(unsigned id=0;id<8;++id){assert(chapterTwoNpc(id));}
 trimChapterTwoCache(0);assert(codec::cached_bytes==0);puts("PASS570moods54mounts40birthday64slotlimitmissingreadfailureand666lookupcoverage");
}
'''
        with tempfile.TemporaryDirectory(prefix='earthwild-ch2-assets-') as temp:
            source=Path(temp)/'test.cpp';source.write_text(program)
            binary=Path(temp)/'test'
            command=[compiler,'-std=c++17','-Wall','-Wextra','-Werror','-DHW_SD_GRAPHICS',
                     '-DLV_CONF_INCLUDE_SIMPLE','-I'+str(export.FW/'ui/tools'),
                     '-I'+str(export.FW/'ui'),'-I'+str(lvgl),str(source),
                     str(export.OUTPUT/'chapter-two-assets.cpp'),'-o',str(binary)]
            subprocess.run(command,check=True,capture_output=True)
            result=subprocess.run([str(binary)],check=True,text=True,capture_output=True)
            self.assertIn('PASS570moods',result.stdout)
            print(result.stdout.strip())


if __name__=='__main__':
    unittest.main()
