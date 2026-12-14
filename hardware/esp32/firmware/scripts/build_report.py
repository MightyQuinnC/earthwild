#!/usr/bin/env python3
"""Record actual build bytes and dependency notices; never accesses serial ports."""
import hashlib
import json
from pathlib import Path
import shutil
import sys

build = Path(sys.argv[1]).resolve()
root = Path(__file__).resolve().parents[1]
config = (build / "sdkconfig").read_text()
description = json.loads((build / "project_description.json").read_text())
watch = "CONFIG_HEARTHWILD_BOARD_WATCH_206=y" in config
# A second watch app slot begins at16MiB. Flash size alone does not enable
# executable mappings there; reject release packages missing either flag.
cache32 = "CONFIG_BOOTLOADER_CACHE_32BIT_ADDR_QUAD_FLASH=y" in config
if watch:
    if "CONFIG_PM_ENABLE=y" not in config:
        raise SystemExit("Watch release requires idle CPU frequency scaling (CONFIG_PM_ENABLE=y)")
    boot_header = build / "bootloader/config/sdkconfig.h"
    if not cache32 or not boot_header.is_file() or "#define CONFIG_BOOTLOADER_CACHE_32BIT_ADDR_QUAD_FLASH 1" not in boot_header.read_text():
        raise SystemExit("Watch OTA slot exceeds16MiB: rebuild BOTH app and bootloader with32-bit quad-flash cache mapping")
    if (build / "bootloader/bootloader.bin").stat().st_size > 0x8000:
        raise SystemExit("Bootloader overlaps the unchanged partition table")
expected_bsp = "waveshare__esp32_s3_touch_amoled_2_06" if watch else "waveshare__esp32_s3_touch_amoled_1_8"
actual_bsps = [name for name in description.get("build_components", []) if name.startswith("waveshare__esp32_s3_touch_amoled_")]
if actual_bsps != [expected_bsp]:
    raise SystemExit("Refusing mixed/wrong BSP firmware: expected " + expected_bsp + "; got " + str(actual_bsps))
compiles = json.loads((build / "compile_commands.json").read_text())
board_compile = next(row["command"] for row in compiles if row["file"].endswith("/board/hw_board.cpp"))
if expected_bsp + "/include" not in board_compile:
    raise SystemExit("Board adapter was compiled with the wrong BSP headers")
stack_files = list((build / "esp-idf/main").rglob("hearthwild_ui.cpp.su"))
if not stack_files:
    raise SystemExit("Native UI stack-usage report missing")
init_frames = [int(row.split("\t")[1]) for path in stack_files for row in path.read_text().splitlines() if "hw_ui_init(" in row]
if not init_frames or max(init_frames) > 2048:
    raise SystemExit("UI initialization exceeds its native stack budget: " + str(init_frames))
artifacts = {}
names = ["hearthwild.bin", "hearthwild.elf", "hw_voice_model.bin",
         "bootloader/bootloader.bin", "partition_table/partition-table.bin"]
names += [path.name for path in build.glob("hearthwild-*-merged.bin")]
for name in names:
    path = build / name
    if path.is_file():
        data = path.read_bytes()
        artifacts[name] = {"bytes": len(data), "sha256": hashlib.sha256(data).hexdigest()}

report = {
    "schema": 1,
    "target": "esp32s3",
    "project_name": description.get("project_name"),
    "project_version": description.get("project_version"),
    "idf_version": "5.5.5",
    "bsp_version": "2.0.1" if "CONFIG_HEARTHWILD_BOARD_WATCH_206=y" in config else "2.0.3",
    "board_expectation": "watch206" if "CONFIG_HEARTHWILD_BOARD_WATCH_206=y" in config else "v1" if "CONFIG_HEARTHWILD_BOARD_V1=y" in config else "v2" if "CONFIG_HEARTHWILD_BOARD_V2=y" in config else "auto",
    "offline_english_decoder": "CONFIG_HW_VOICE_ENGLISH=y" in config,
    "nearby_cosmetic_presence": "CONFIG_HW_NEARBY_BLE=y" in config,
    "model_delivery": "embedded-in-application" if "hw_voice_model.bin" in artifacts else "none",
    "hardware_validation": "not-performed",
    "cpu_frequency_scaling": "CONFIG_PM_ENABLE=y" in config,
    "cache_32bit_quad_flash": cache32,
    "ui_init_stack_bytes": max(init_frames),
    "artifacts": artifacts,
}
(build / "build-info.json").write_text(json.dumps(report, indent=2) + "\n")

notices = build / "dependency-notices"
if notices.is_dir():
    shutil.rmtree(notices)
notices.mkdir()
paths = [Path(path) for path in description.get("build_component_paths", [])
         if path and Path(path).is_absolute()]
idf = Path(description.get("idf_path", ""))
for source in paths:
    if not source.is_dir():
        continue
    # Bundled libraries often keep their notices below the component root.
    # Preserve those paths (including LVGL's British-spelled LICENCE) rather
    # than flattening files with the same name into a single overwritten file.
    for path in source.rglob("*"):
        if not path.is_file() or not path.name.lower().startswith(
                ("license", "licence", "copying", "notice")):
            continue
        destination = notices / source.name / path.relative_to(source)
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, destination)
if idf.is_dir():
    # SDK-wide license; the component loop above covers only built components.
    for path in idf.iterdir():
        if path.is_file() and path.name.lower().startswith(
                ("license", "licence", "copying", "notice")):
            destination = notices / idf.name / path.name
            destination.parent.mkdir(exist_ok=True)
            shutil.copy2(path, destination)
(notices / "README.txt").write_text(
    "License and notice files collected from the SDK and built components.\n"
    "Nested optional modules and test notices may also be included.\n"
    "Original relative paths are retained; this directory is not a license audit.\n")
lock = root / "dependencies.lock"
if lock.is_file():
    shutil.copy2(lock, build / "dependencies.lock")
print("Build byte counts, SHA-256 values, and dependency notices recorded.")
