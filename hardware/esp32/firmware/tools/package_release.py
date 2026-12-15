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


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--board', choices=['1.8','2.06'], default='1.8')
    parser.add_argument('--firmware', required=True, type=Path)
    parser.add_argument('--key', required=True, type=Path)
    parser.add_argument('--version', required=True)
    parser.add_argument('--build', required=True, type=int)
    parser.add_argument('--firmware-url', required=True)
    parser.add_argument('--output', required=True, type=Path)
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
    if len(firmware) < 256 or len(firmware) > (0xd00000 if args.board == "2.06" else 0x700000) or firmware[0] != 0xe9 or struct.unpack_from('<I', firmware, 32)[0] != 0xabcd5432:
        parser.error('Use the application .bin, not an archive or merged USB image.')
    if struct.unpack_from('<H', firmware, 12)[0] != 9:
        parser.error('Application image is not for ESP32-S3.')
    embedded_version = firmware[48:80].split(b'\0')[0].decode('ascii')
    embedded_project = firmware[80:112].split(b'\0')[0].decode('ascii')
    if embedded_project != 'hearthwild' or embedded_version != args.version:
        parser.error('Version/project does not match the actual application image.')
    payload = json.dumps({
        'format': 1, 'board': 'waveshare-esp32-s3-touch-amoled-' + args.board,
        'version': args.version, 'build': args.build,
        'firmware_url': args.firmware_url, 'size': len(firmware),
        'sha256': hashlib.sha256(firmware).hexdigest(),
    }, separators=(',', ':'), sort_keys=True).encode()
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
    destination = args.output / ('hearthwild-' + args.version + '.bin')
    shutil.copyfile(args.firmware, destination)
    (args.output / 'manifest.json').write_text(json.dumps(envelope, indent=2) + '\n')
    (args.output / 'release.json').write_text(json.dumps(json.loads(payload), indent=2) + '\n')
    print('Packaged and verified signed release in ' + str(args.output))
    print('Not published. Private signing key is not included.')


if __name__ == '__main__':
    main()
