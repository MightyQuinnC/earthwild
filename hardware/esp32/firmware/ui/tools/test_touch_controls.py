#!/usr/bin/env python3
"""Actual LVGL pointer and all-panel geometry tests. Run docs/quick-start/capture.py first to prepare pinned LVGL objects; uses synthetic state only. Optional arguments select other *_ui_tests."""
from pathlib import Path
import hashlib,subprocess,sys,os
fw=Path(__file__).resolve().parents[2];root=fw.parents[2];lvgl=(fw/'managed_components/lvgl__lvgl').resolve();config=fw/'ui/tools/lv_conf.h';cache=root/'docs/quick-start/.capture-cache/objects'
headers=hashlib.sha256(config.read_bytes()+b''.join(p.read_bytes() for p in sorted((lvgl/'src').rglob('*.h')))).digest()
objs=[]
for src in sorted((lvgl/'src').rglob('*.c')):
 key=hashlib.sha256(str(src).encode()+src.read_bytes()+headers).hexdigest()[:16];obj=cache/(src.stem+'-'+key+'.o');assert obj.exists(),obj;objs.append(str(obj))
for name in (sys.argv[1:] or ['side_button_ui_tests','chapter_two_ui_tests','rider_anchor_ui_tests','ride_boost_ui_tests','keyboard_mode_ui_tests','usb_diagnostics_ui_tests','offline_art_ui_tests','corner_safe_ui_tests','voice_ui_tests','wifi_manager_ui_tests','wifi_ui_tests','power_wifi_ui_tests','input_stress_ui_tests','town_spacing_ui_tests','update_storage_ui_tests','coastal_map_ui_tests','passage_touch_ui_tests','town_visibility_ui_tests','town_exit_regression_ui_tests','winding_town_ui_tests','town_layout_ui_tests','wizard_completion_ui_tests','dex_grid_ui_tests','title_cover_ui_tests','level_up_ui_tests','silverdrop_ui_tests','battle_start_ui_tests','arena_town_ui_tests','item_catalog_ui_tests','town_district_ui_tests','bond_completion_ui_tests','encounter_touch_ui_tests','inn_overnight_ui_tests','dex_haptics_ui_tests','map_pan_ui_tests','responsive_input_ui_tests','touch_controls_ui_tests','touch_layout_audit_ui_tests','goodbye_recovery_ui_tests','spell_memory_ui_tests','post_battle_ui_tests']):
 cmd=['clang++','-std=c++17','-O1','-DLV_CONF_INCLUDE_SIMPLE','-I'+str(config.parent),'-I'+str(fw/'ui'),'-I'+str(fw/'core'),'-I'+str(lvgl),str(fw/'tests'/f'{name}.cpp')]+[str(fw/p) for p in ['core/hearthwild.cpp','core/chapter_two.cpp','core/family_archive.cpp','runtime/archive_blobs.cpp','runtime/save_journal.cpp','runtime/platform_clock.cpp','ui/generated/assets.cpp','ui/generated/mood-assets.cpp','ui/generated/player-assets.cpp','ui/generated/nythera-assets.cpp','ui/generated/town-assets.cpp']]+objs+['-o',str(root/'docs/quick-start/.capture-cache'/name)]
 if os.getenv('HW_TEST_COMPACT'):cmd[1:1]=['-DHW_COMPACT_HOME=1','-I'+str(fw/'build-watch206')]
 subprocess.run(cmd,check=True);subprocess.run([str(root/'docs/quick-start/.capture-cache'/name)],check=True)
