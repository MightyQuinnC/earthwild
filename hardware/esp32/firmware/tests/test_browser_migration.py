#!/usr/bin/env python3
"""Host-execute the real browser adapter against synthetic localStorage bridges."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

firmware = Path(__file__).resolve().parents[1]
sources = [
    'core/hearthwild.cpp', 'core/chapter_two.cpp', 'core/family_archive.cpp',
    'runtime/archive_blobs.cpp', 'runtime/archive_transaction.cpp',
    'runtime/save_journal.cpp', 'runtime/paired_sidecar.cpp',
    'runtime/platform_clock.cpp', 'runtime/platform_store.cpp',
    'web/browser_archive.cpp', 'web/browser_platform.cpp',
    'tests/browser_migration_tests.cpp',
]
with tempfile.TemporaryDirectory(prefix='earthwild-browser-migration-') as temp:
    binary = Path(temp) / 'browser-migration-tests'
    command = [os.environ.get('CXX', 'clang++'), '-std=c++17', '-O1',
               '-Wall', '-Wextra', '-Werror', '-Wno-unused-function',
               '-Wno-misleading-indentation', '-ffunction-sections',
               '-fdata-sections', '-fsanitize=undefined',
               '-DLV_CONF_INCLUDE_SIMPLE']
    command += ['-I' + str(firmware / p) for p in [
        'tests/browser_adapter_stubs', 'core', 'runtime', 'ui', 'ui/tools',
        'managed_components/lvgl__lvgl']]
    command += [str(firmware / p) for p in sources]
    command += ['-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
                '-o', str(binary)]
    subprocess.run(command, check=True)
    for scenario in ['success', 'profile-fail', 'root-fail', 'confirm-fail',
                     'activation-fail', 'activated-corrupt']:
        subprocess.run([str(binary), scenario], check=True)
subprocess.run(['node', str(firmware / 'tests/browser_bank_bridge_tests.mjs')], check=True)
