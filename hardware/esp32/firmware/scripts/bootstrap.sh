#!/usr/bin/env bash
set -euo pipefail
cache="${HEARTHWILD_TOOLCHAIN_CACHE:-$HOME/.cache/hearthwild-esp32}"
idf="$cache/esp-idf-v5.5.5"
expected="b774170ff46c393eeb5e495ea37936038d3f4f4f"
mkdir -p "$cache"
if [[ ! -d "$idf/.git" ]]; then
  git clone --depth 1 --branch v5.5.5 --recursive --shallow-submodules https://github.com/espressif/esp-idf.git "$idf"
fi
actual="$(git -C "$idf" rev-parse HEAD)"
if [[ "$actual" != "$expected" ]]; then
  echo "Refusing an unexpected ESP-IDF checkout: $actual" >&2
  exit 1
fi
export IDF_TOOLS_PATH="$cache/tools"
"$idf/install.sh" esp32s3
source "$idf/export.sh"
python -m pip install "cmake==3.30.5" "ninja==1.11.1.4"
echo "Earthwild ESP-IDF v5.5.5 tools are ready in $cache. No device was flashed."
