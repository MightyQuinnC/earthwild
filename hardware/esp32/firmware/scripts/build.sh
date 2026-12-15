#!/usr/bin/env bash
set -euo pipefail
revision="${1:-auto}"
case "$revision" in auto|v1|v2|watch206) ;; *) echo "Usage: $0 [auto|v1|v2|watch206]" >&2; exit 2 ;; esac
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
python3 "$root/tools/check_release_identity.py"
cache="${HEARTHWILD_TOOLCHAIN_CACHE:-$HOME/.cache/hearthwild-esp32}"
idf="$cache/esp-idf-v5.5.5"
if [[ ! -f "$idf/export.sh" ]]; then
  echo "Run scripts/bootstrap.sh first." >&2
  exit 1
fi
expected="b774170ff46c393eeb5e495ea37936038d3f4f4f"
if [[ "$(git -C "$idf" rev-parse HEAD)" != "$expected" ]]; then
  echo "ESP-IDF checkout differs from the pinned v5.5.5 build. Run the pinned bootstrap." >&2
  exit 1
fi
export IDF_TOOLS_PATH="$cache/tools"
source "$idf/export.sh"
build="$root/build-$revision"
mkdir -p "$build"
defaults="$root/sdkconfig.defaults"
watch=OFF
if [[ "$revision" == watch206 ]]; then
 defaults="$defaults;$root/sdkconfig.watch206.defaults"; watch=ON
elif [[ "$revision" != auto ]]; then defaults="$defaults;$root/sdkconfig.$revision.defaults"; fi
cd "$root"
idf.py -B "$build" -D "SDKCONFIG=$build/sdkconfig" -D "SDKCONFIG_DEFAULTS=$defaults" -D "HEARTHWILD_WATCH_206=$watch" build
idf.py -B "$build" -D "SDKCONFIG=$build/sdkconfig" merge-bin -o "$build/hearthwild-$revision-merged.bin"
python "$root/scripts/build_report.py" "$build"
echo "Built $build/hearthwild-$revision-merged.bin. No device was flashed."
