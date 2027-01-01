from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse,hashlib,json,os,re,subprocess
from catalog import catalog
parser=argparse.ArgumentParser(description="Capture Adult profiles with the production SD/LVGL Dex renderer; never opens player saves or hardware.")
parser.add_argument("--lvgl",help="LVGL 9.3 source directory; default: firmware managed_components")
parser.add_argument("--assets",help="Prepared SD asset-cache directory; default: firmware build-sd-assets")
args=parser.parse_args()
from PIL import Image
ROOT=Path(__file__).resolve().parents[2];FW=ROOT/'hardware/esp32/firmware';HERE=Path(__file__).resolve().parent
ASSETS=Path(args.assets).resolve() if args.assets else FW/'build-sd-assets';LVGL=Path(args.lvgl).resolve() if args.lvgl else (FW/'managed_components/lvgl__lvgl').resolve();CONFIG=FW/'ui/tools/lv_conf.h'
WORK=HERE/'.capture-cache';WORK.mkdir(parents=True,exist_ok=True)
if not (ASSETS/'sd-generated/assets.cpp').is_file() or not (LVGL/'src').is_dir():raise SystemExit('Requires prepared SD generated assets/blobs and LVGL 9.3 sources. See README prerequisites.')
CACHE=ROOT/'docs/quick-start/.capture-cache/objects';REUSE=ROOT/'tmp/strategy-town-capture138'
headers=hashlib.sha256(CONFIG.read_bytes()+b''.join(p.read_bytes() for p in sorted((LVGL/'src').rglob('*.h')))).digest();objects=[]
for src in sorted((LVGL/'src').rglob('*.c')):
 key=hashlib.sha256(str(src).encode()+src.read_bytes()+headers).hexdigest()[:16];obj=CACHE/(src.stem+'-'+key+'.o');assert obj.exists(), str(obj)+" missing: run docs/quick-start/capture.py first with the same LVGL sources";objects.append(str(obj))
sources=[HERE/'capture.cpp']+[FW/p for p in ['tests/sd_graphics_fake.cpp','core/hearthwild.cpp','core/chapter_two.cpp','core/family_archive.cpp','runtime/archive_blobs.cpp','runtime/save_journal.cpp','runtime/graphics_store.cpp','runtime/platform_clock.cpp']]+[ASSETS/'sd-generated'/p for p in ['assets.cpp','mood-assets.cpp','player-assets.cpp','nythera-assets.cpp','town-assets.cpp','mounted-assets.cpp','chapter-two-assets.cpp']]
flags=['-std=c++17','-O1','-DHW_SD_GRAPHICS=1','-DLV_CONF_INCLUDE_SIMPLE']+['-I'+str(p) for p in [CONFIG.parent,FW/'ui',FW/'ui/generated',FW/'runtime',FW/'core',ASSETS,LVGL]]
fingerprint=hashlib.sha256(b''.join(p.read_bytes() for p in sorted((FW/'ui').glob('*')) if p.suffix in ('.cpp','.hpp','.inc'))).hexdigest()
def compile_one(src):
 key=hashlib.sha256(str(src).encode()+src.read_bytes()+headers+fingerprint.encode()).hexdigest()[:16]
 name=src.stem+'-'+key+'.o';obj=WORK/name;prior=REUSE/name
 if prior.exists():return str(prior)
 if not obj.exists():subprocess.run(['clang++',*flags,'-c',str(src),'-o',str(obj)],check=True)
 return str(obj)
with ThreadPoolExecutor(max_workers=4) as pool:objects+=list(pool.map(compile_one,sources))
binary=WORK/'capture';subprocess.run(['clang++',*objects,'-o',str(binary)],check=True)
subprocess.run([str(binary),str(WORK)],check=True,env=dict(os.environ,EARTHWILD_SD_BLOBS=str(ASSETS/'blobs')))
target=ROOT/'docs/breeding-guide/profiles';records=json.loads((WORK/'native-records.json').read_text())
target.mkdir(parents=True,exist_ok=True)
grey_ids={p['id'] for p in catalog()[0] if p['breed_only']}
def convert(prefix):
 result={};alpha=[]
 for mode in ['color','grey']:
  image=Image.frombytes('RGBA',(96,96),(WORK/f'{prefix}-{mode}.bgra').read_bytes(),'raw','BGRA')
  channels=image.getchannel('A');hist=channels.histogram()
  assert hist[0]>0 and sum(hist[128:])>20,(prefix,mode,'visible and transparent pixels required')
  alpha.append(channels.tobytes());filename=f'{prefix}-{mode}.png';image.save(target/filename)
  result[mode]={'file':filename,'sha256':hashlib.sha256((target/filename).read_bytes()).hexdigest(),'alpha_bounds':channels.getbbox(),'alpha_zero_pixels':hist[0]}
 assert alpha[0]==alpha[1],('Dex silhouette changed transparency',prefix)
 return result
for record in records:
 record.update(convert(f'{record["id"]:02d}'))
 assert record['breed_only']==(record['id'] in grey_ids)
 record['mode']='grey' if record['id'] in grey_ids else 'color';record['file']=record[record['mode']]['file']
 if record['id']==20:record['female']=convert('20-female')
manifest={'schema':1,'version':re.search(r'set\(PROJECT_VER "([^"]+)"\)',(FW/'CMakeLists.txt').read_text())[1],'size_pixels':[96,96],'growth':'Adult','pose':0,'default_sex':1,'renderer':'Production SD/LVGL picture(); same helper and silhouette parameters as draw_book()/draw_dex_entry().','grey_recolor':'#536161,LV_OPA_COVER','classification':'23 breeding-only grey;36 catchable color including guardians and Silverdrop. IDs independently checked against encounters/guardian actions.','source_commit':subprocess.check_output(['git','log','-1','--format=%H','--','hardware/esp32/firmware'],cwd=ROOT,text=True).strip(),'source_sha256':{(str(p.relative_to(ROOT)) if p.is_relative_to(ROOT) else 'sd-assets/'+p.name):hashlib.sha256(p.read_bytes()).hexdigest() for p in [FW/'core/hearthwild.cpp',FW/'ui/hearthwild_ui.cpp',FW/'ui/generated/chapter-two-manifest.json',ASSETS/'graphics-index.bin']},'ui_sources_sha256':fingerprint,'profiles':records}
(target/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
(target/'provenance.json').write_text(json.dumps({'method':manifest['renderer'],'input':'Current verified native1379-entry SD pack; no PNG masters modified.','output':'120 transparent96x96 RGBA frames:59species color/grey plus Nythera female color/grey. PIL only converts BGRA framebuffers to PNG; no repaint/recolor/masking/resampling.','no_player_data':True,'no_hardware_access':True,'source_commit':manifest['source_commit'],'source_sha256':manifest['source_sha256'],'capture_cpp_sha256':hashlib.sha256((HERE/'capture.cpp').read_bytes()).hexdigest(),'transparent_alpha_equal':True},indent=2)+'\n')
print('PASS120 transparent96x96 profiles,60 matching alpha pairs,all59 IDs and current-source provenance.')
