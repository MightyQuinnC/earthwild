#!/usr/bin/env bash
set -euo pipefail
firmware_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
site_output="${1:-$firmware_root/../../../dist}"
python_bin="${HEARTHWILD_BUILD_PYTHON:-python3}"
"$python_bin" "$firmware_root/tools/build_wasm.py" --output "$site_output"
printf 'Built Earthwild device and phone pages with the same WebAssembly game and cache version.\n'
