#!/usr/bin/env python3
"""Render real watch UI with external artwork and verify content hashes.
Only generated, synthetic files are read; no card or player save is touched.
"""
from pathlib import Path
import hashlib,os,subprocess,sys
fw=Path(__file__).resolve().parents[2];root=fw.parents[2];lvgl=(fw/'managed_components/lvgl__lvgl').resolve();config=fw/'ui/tools/lv_conf.h';cache=root/'docs/quick-start/.capture-cache/objects';assets=Path(os.getenv('EARTHWILD_TEST_SD_ASSETS',str(fw/'build-sd-assets')))
if not os.getenv('EARTHWILD_TEST_SD_SKIP_BUILD'):
 subprocess.run([sys.executable,str(fw/'tools/build_graphics_store.py'),'--output',str(assets)],check=True)
headers=hashlib.sha256(config.read_bytes()+b''.join(p.read_bytes() for p in sorted((lvgl/'src').rglob('*.h')))).digest();objs=[]
for src in sorted((lvgl/'src').rglob('*.c')):
 key=hashlib.sha256(str(src).encode()+src.read_bytes()+headers).hexdigest()[:16];obj=cache/(src.stem+'-'+key+'.o');assert obj.exists(),obj;objs.append(str(obj))
for name in (sys.argv[1:] or ['shop_sell_ui_tests','monster_hit_coverage_ui_tests','monster_direct_targets_ui_tests','arrow_navigation_ui_tests','touch_priority_ui_tests','rider_anchor_ui_tests','mounted_reactions_ui_tests','item_catalog_ui_tests','arena_town_ui_tests','town_spacing_ui_tests','update_storage_ui_tests','map_grid_ui_tests','coastal_map_ui_tests','passage_touch_ui_tests','town_visibility_ui_tests','town_exit_regression_ui_tests','winding_town_ui_tests','town_layout_ui_tests','title_cover_ui_tests','silverdrop_ui_tests','touch_controls_ui_tests','touch_layout_audit_ui_tests']):
 command=['clang++','-std=c++17','-O1','-DHW_SD_GRAPHICS=1','-DLV_CONF_INCLUDE_SIMPLE']+['-I'+str(p) for p in [config.parent,fw/'ui',fw/'ui/generated',fw/'runtime',fw/'core',assets,lvgl]]
 
 if name=='graphics_bootstrap_ui_tests':command+=['-I'+str(fw/'tests/bootstrap-fakes')]
 command+=[str(fw/'tests'/f'{name}.cpp')]+[str(fw/p) for p in ['tests/sd_graphics_fake.cpp','core/hearthwild.cpp','core/chapter_two.cpp','core/family_archive.cpp','runtime/archive_blobs.cpp','runtime/save_journal.cpp','runtime/graphics_store.cpp','runtime/platform_clock.cpp']]+[str(assets/'sd-generated'/p) for p in ['assets.cpp','mood-assets.cpp','player-assets.cpp','nythera-assets.cpp','town-assets.cpp','mounted-assets.cpp','chapter-two-assets.cpp']]+objs
 target=root/'docs/quick-start/.capture-cache'/('sd-'+name);command+=['-o',str(target)]
 subprocess.run(command,check=True);env=dict(os.environ,EARTHWILD_SD_BLOBS=str(assets/'blobs'));subprocess.run([str(target)],check=True,env=env)
