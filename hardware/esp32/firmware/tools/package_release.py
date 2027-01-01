#!/usr/bin/env python3
"""Package a signed HTTPS update without publishing it or touching a device."""
import argparse
import base64
import hashlib
import json
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
from urllib.parse import urlparse
from check_release_identity import check_release_identity


def command(*args):
    return subprocess.run(args, check=True, capture_output=True).stdout


def repair_preflight_index(index, count):
    if len(index)<16 or index[:4]!=b'EWGI': raise ValueError('Invalid graphics index')
    version,total,width=struct.unpack_from('<III',index,4)
    if version!=1 or width!=40 or len(index)!=16+total*40 or not 1<=count<total:
        raise ValueError('Repair preflight must be a nonempty strict prefix')
    result=bytearray(index[:16+count*40]);struct.pack_into('<I',result,8,count)
    return bytes(result)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--board', choices=['1.8','2.06'], default='1.8')
    parser.add_argument('--firmware', required=True, type=Path)
    parser.add_argument('--key', required=True, type=Path)
    parser.add_argument('--version', required=True)
    parser.add_argument('--build', required=True, type=int)
    parser.add_argument('--firmware-url', required=True)
    parser.add_argument('--output', required=True, type=Path)
    parser.add_argument('--repair-preflight-count',type=int,default=0,help='Preflight an already-installed prefix; cached-play firmware validates requested files and repairs its pinned artwork pack in the background')
    parser.add_argument('--storage',choices=['internal','sd'],default='internal')
    parser.add_argument('--graphics-dir', type=Path, help='Prepared SD artwork; never published by this command')
    parser.add_argument('--graphics-base-url', help='Optional separate HTTPS content-addressed artwork host ending in /')
    args = parser.parse_args()
    try:
        check_release_identity(Path(__file__).resolve().parents[1], args.version, args.build)
    except ValueError as error:
        parser.error(str(error))
    public = Path(__file__).resolve().parents[1] / 'runtime/release-public.pem'
    expected = command('openssl', 'pkey', '-pubin', '-in', str(public), '-outform', 'DER')
    actual = command('openssl', 'pkey', '-in', str(args.key), '-pubout', '-outform', 'DER')
    if expected != actual:
        parser.error('Signing key does not match the public key embedded in this game.')
    url = urlparse(args.firmware_url)
    if url.scheme != 'https' or not url.netloc or url.username or url.password or len(args.firmware_url) >= 512:
        parser.error('Use a direct HTTPS download URL without credentials.')
    if not 1 <= args.build <= 0xffffffff or not re.fullmatch(r'[0-9]+\.[0-9]+\.[0-9]+(?:-[A-Za-z0-9.]+)?', args.version) or len(args.version) >= 32:
        parser.error('Invalid build/version.')
    firmware = args.firmware.read_bytes()
    if b'EARTHWILD_USB_DIAGNOSTICS_ENABLED' in firmware:
        parser.error('Diagnostic firmware must not be published. Rebuild with HEARTHWILD_USB_DIAGNOSTICS=OFF.')
    if len(firmware) < 256 or len(firmware) > (0xd00000 if args.board == "2.06" else 0x700000) or firmware[0] != 0xe9 or struct.unpack_from('<I', firmware, 32)[0] != 0xabcd5432:
        parser.error('Use the application .bin, not an archive or merged USB image.')
    if struct.unpack_from('<H', firmware, 12)[0] != 9:
        parser.error('Application image is not for ESP32-S3.')
    embedded_version = firmware[48:80].split(b'\0')[0].decode('ascii')
    embedded_project = firmware[80:112].split(b'\0')[0].decode('ascii')
    if embedded_project != 'hearthwild' or embedded_version != args.version:
        parser.error('Version/project does not match the actual application image.')
    info = {
        'format': 1, 'board': 'waveshare-esp32-s3-touch-amoled-' + args.board,
        'version': args.version, 'build': args.build, 'storage': args.storage,
        'firmware_url': args.firmware_url, 'size': len(firmware),
        'sha256': hashlib.sha256(firmware).hexdigest(),
    }
    if args.graphics_base_url and not args.graphics_dir:
        parser.error('A separate artwork host requires SD graphics.')
    if bool(args.graphics_dir)!=(args.storage=='sd'):
        parser.error('SD storage requires graphics; internal storage must not use graphics-dir.')
    if args.graphics_dir:
        index = (args.graphics_dir / 'graphics-index.bin').read_bytes()
        graphics_hash = hashlib.sha256(index).hexdigest()
        if graphics_hash.encode() not in firmware:
            parser.error('Graphics index does not match the index pinned in the application.')
        graphics_base = args.graphics_base_url or args.firmware_url.rsplit('/', 1)[0] + '/graphics/'
        graphics_origin = urlparse(graphics_base)
        if graphics_origin.scheme != 'https' or not graphics_origin.netloc or graphics_origin.username or graphics_origin.password or graphics_origin.query or graphics_origin.fragment or not graphics_base.endswith('/') or len(graphics_base) >= 400:
            parser.error('Use an HTTPS artwork base URL ending in / without credentials, query or fragment.')
        info.update(graphics_index_url=graphics_base+'index-'+graphics_hash+'.bin', graphics_index_sha256=graphics_hash, graphics_index_size=len(index))

    if args.graphics_dir:
        if len(index)<16 or index[:4]!=b'EWGI': parser.error('Invalid graphics index')
        version,count,record=struct.unpack_from('<III',index,4)
        if version!=1 or not 1<=count<=4096 or record!=40 or len(index)!=16+count*40: parser.error('Invalid graphics index length')
        manifest = json.loads((args.graphics_dir/'graphics-manifest.json').read_text())
        if manifest['index_sha256'] != graphics_hash:
            parser.error('Stale graphics manifest; regenerate the artwork index.')
        for entry in manifest['entries']:
            if not re.fullmatch(r'[0-9a-f]{64}',entry['sha256']): parser.error('Invalid graphics digest')
            name=entry['sha256']+'.bin'; source=args.graphics_dir/'blobs'/name
            data=source.read_bytes()
            if len(data)!=entry['size'] or hashlib.sha256(data).hexdigest()!=entry['sha256']:
                parser.error('An artwork file failed verification: '+name)

        if len(manifest['entries'])!=count: parser.error('Graphics count mismatch')
        for i,entry in enumerate(manifest['entries']):
            ident,size=struct.unpack_from('<II',index,16+i*40)
            digest=index[24+i*40:56+i*40].hex()
            if ident!=i+1 or not 1<=size<=1048576 or size!=entry['size'] or digest!=entry['sha256']: parser.error('Graphics index mismatch')
    repair_index = None
    if args.repair_preflight_count:
        if not args.graphics_dir: parser.error('Repair preflight requires SD graphics')
        try: repair_index=repair_preflight_index(index,args.repair_preflight_count)
        except ValueError as error: parser.error(str(error))
        startup=dict(graphics_index_url=info['graphics_index_url'],graphics_index_sha256=info['graphics_index_sha256'],graphics_index_size=info['graphics_index_size'])
        info.update({'startup_'+key:value for key,value in startup.items()})
        repair_hash=hashlib.sha256(repair_index).hexdigest()
        info.update(graphics_index_url=graphics_base+'index-'+repair_hash+'.bin',graphics_index_sha256=repair_hash,graphics_index_size=len(repair_index),artwork_preparation='finish-after-repair-boot')
    payload = json.dumps(info, separators=(',', ':'), sort_keys=True).encode()
    with tempfile.TemporaryDirectory(prefix='hearthwild-release-') as temp:
        content = Path(temp) / 'payload.json'
        signature = Path(temp) / 'signature.der'
        content.write_bytes(payload)
        command('openssl', 'dgst', '-sha256', '-sign', str(args.key), '-out', str(signature), str(content))
        command('openssl', 'dgst', '-sha256', '-verify', str(public), '-signature', str(signature), str(content))
        envelope = {
            'payload': base64.b64encode(payload).decode('ascii'),
            'signature': base64.b64encode(signature.read_bytes()).decode('ascii'),
        }
    args.output.mkdir(parents=True, exist_ok=True)
    destination = args.output / ('hearthwild-' + args.version + ('-sd' if args.storage=='sd' else '') + '.bin')
    shutil.copyfile(args.firmware, destination)
    (args.output / ('manifest-sd.json' if args.storage=='sd' else 'manifest.json')).write_text(json.dumps(envelope, indent=2) + '\n')
    (args.output / ('release-sd.json' if args.storage=='sd' else 'release.json')).write_text(json.dumps(json.loads(payload), indent=2) + '\n')
    if args.graphics_dir:
        graphics = args.output / 'graphics'; graphics.mkdir(exist_ok=True)
        (graphics / ('index-'+graphics_hash+'.bin')).write_bytes(index)
        if repair_index is not None: (graphics / ('index-'+repair_hash+'.bin')).write_bytes(repair_index)
        for entry in manifest['entries']:
            name=entry['sha256']+'.bin'; shutil.copyfile(args.graphics_dir/'blobs'/name,graphics/name)
        (args.output/'graphics-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')

    print('Packaged and verified signed release in ' + str(args.output))
    print('Not published. Private signing key is not included.')


if __name__ == '__main__':
    main()
