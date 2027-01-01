import json
from pathlib import Path
import subprocess
import sys
import tempfile
script=Path(__file__).resolve().parents[1]/'scripts/build_report.py'
for app,boot in [(False,False),(True,False)]:
 with tempfile.TemporaryDirectory() as d:
  p=Path(d);(p/'sdkconfig').write_text('CONFIG_HEARTHWILD_BOARD_WATCH_206=y\nCONFIG_PM_ENABLE=y\n'+('CONFIG_BOOTLOADER_CACHE_32BIT_ADDR_QUAD_FLASH=y\n' if app else ''))
  (p/'project_description.json').write_text(json.dumps({}))
  if boot:
   (p/'bootloader/config').mkdir(parents=True);(p/'bootloader/config/sdkconfig.h').write_text('#define CONFIG_BOOTLOADER_CACHE_32BIT_ADDR_QUAD_FLASH 1\n')
  r=subprocess.run([sys.executable,str(script),str(p)],text=True,capture_output=True)
  assert r.returncode and 'rebuild BOTH app and bootloader' in r.stderr,(r.returncode,r.stderr)
print('PASS release packaging rejects missing application or bootloader high-address support')
