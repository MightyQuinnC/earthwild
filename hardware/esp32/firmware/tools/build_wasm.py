#!/usr/bin/env python3
"""Compile the handheld C++ game and LVGL UI into a browser WebAssembly build.

Uses a local, explicitly pinned official Emscripten SDK; no serial access,
publishing, ESP-IDF sources, or replacement JavaScript game engine is involved.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess


EMSCRIPTEN_VERSION = "7.0.5"
EMSDK_COMMIT = "5ae2b4675db7bf3f066f9b2c74f6e45837e2c0dd"
UPSTREAM_COMMIT = "0c579737e35d4ae5609d3984dbda51ac113f7dff"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def browser_templates(firmware):
    return {
        "index.html": firmware / "web/index.html",
        "handheld.html": firmware / "web/index.html",
        "play.html": firmware / "web/phone.html",
        "phone.webmanifest": firmware / "web/phone.webmanifest",
    }


def browser_assets(firmware):
    asset_root = firmware.parents[2] / "dist/assets"
    result = {"assets/" + name: asset_root / name
              for name in ["icon.svg", "icon-192.png", "icon-512.png"]}
    result["birthday-export.js"] = firmware / "web/birthday-export.js"
    if (firmware / "web/title-song.js").exists():
        result["title-song.js"] = firmware / "web/title-song.js"
    return result


def render_browser_shells(firmware, output, project_version, source_sha256):
    """Render both front ends against the exact same compiled game/cache ID."""
    rendered = {}
    for name, template in browser_templates(firmware).items():
        text = template.read_text().replace("@@EARTHWILD_BUILD@@", source_sha256[:16])
        text = text.replace("@@EARTHWILD_VERSION@@", project_version)
        if re.search(r"@@EARTHWILD_[A-Z_]+@@", text):
            raise ValueError("Unresolved browser template token in " + str(template))
        if name.endswith(".webmanifest"):
            json.loads(text)
        rendered[name] = text
    assets = {name: source.read_bytes() for name, source in browser_assets(firmware).items()}
    output.mkdir(parents=True, exist_ok=True)
    for name, text in rendered.items():
        (output / name).write_text(text)
    for name, data in assets.items():
        target = output / name
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
    return list(rendered) + list(assets)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    firmware = Path(__file__).resolve().parents[1]
    parser.add_argument("--emsdk", type=Path, default=Path.home() / ".cache/earthwild-wasm/emsdk")
    parser.add_argument("--lvgl", type=Path, default=firmware / "managed_components/lvgl__lvgl")
    parser.add_argument("--output", type=Path, default=firmware / "build-wasm/dist")
    parser.add_argument("--build", type=Path, default=firmware / "build-wasm")
    parser.add_argument("--jobs", type=int, default=min(8, os.cpu_count() or 4))
    parser.add_argument("--compile-only", action="store_true", help="Prepare object files without producing a playable build")
    parser.add_argument("--export", action="append", default=[], help="Additional exported C symbol, with or without leading underscore")
    args = parser.parse_args()
    args.emsdk = args.emsdk.resolve()
    args.lvgl = args.lvgl.resolve()
    args.output = args.output.resolve()
    args.build = args.build.resolve()

    python = args.emsdk / "python/3.13.3_64bit/bin/python3"
    if not python.is_file():
        raise SystemExit("Install and activate the pinned official Emscripten 7.0.5 SDK first.")
    emcc = [str(python), str(args.emsdk / "upstream/emscripten/emcc.py")]
    emxx = [str(python), str(args.emsdk / "upstream/emscripten/em++.py")]
    environment = dict(os.environ)
    environment["EM_CONFIG"] = str(args.emsdk / ".emscripten")
    environment["EM_CACHE"] = str(args.emsdk / "upstream/emscripten/cache")
    version = subprocess.check_output(emcc + ["--version"], env=environment, text=True)
    if not version.startswith("emcc (Emscripten gcc/clang-like replacement + linker emulating GNU ld) " + EMSCRIPTEN_VERSION):
        raise SystemExit("Expected Emscripten " + EMSCRIPTEN_VERSION + "; found " + version.splitlines()[0])

    main_source = firmware / "web/wasm_main.cpp"
    if not main_source.is_file() and not args.compile_only:
        raise SystemExit("Missing handheld browser adapter: " + str(main_source))
    if not (args.lvgl / "lvgl.h").is_file():
        raise SystemExit("Missing pinned LVGL component; prepare the native managed dependencies first.")
    tools = firmware / "ui/tools"
    version_match = re.search(r'set\s*\(\s*PROJECT_VER\s+"([^"]+)"\s*\)', (firmware / "CMakeLists.txt").read_text())
    if not version_match:
        raise SystemExit("Missing project version in firmware/CMakeLists.txt")
    project_version = version_match.group(1)
    common = ["-O2", "-DLV_CONF_INCLUDE_SIMPLE", "-D_POSIX_C_SOURCE=200809L"]
    common += ["-I" + str(p) for p in [tools, firmware / "core", firmware / "ui", firmware / "runtime", args.lvgl]]
    sources = sorted((args.lvgl / "src").rglob("*.c"))
    sources += [firmware / p for p in ["core/hearthwild.cpp", "core/chapter_two.cpp", "core/family_archive.cpp", "ui/hearthwild_ui.cpp", "ui/generated/assets.cpp", "ui/generated/mood-assets.cpp", "ui/generated/player-assets.cpp", "ui/generated/nythera-assets.cpp", "ui/generated/town-assets.cpp",
                                      "runtime/save_journal.cpp", "runtime/archive_blobs.cpp", "runtime/archive_transaction.cpp", "runtime/away_trail.cpp",
                                      "runtime/platform_clock.cpp", "runtime/platform_store.cpp", "runtime/paired_sidecar.cpp", "runtime/player_settings.cpp",
                                      "web/browser_archive.cpp", "web/browser_platform.cpp"]]
    archive_script = firmware / "web/archive-storage.js"
    web_templates = sorted(set(browser_templates(firmware).values()))
    web_assets = list(browser_assets(firmware).values())
    if not args.compile_only:
        for template in web_templates + web_assets:
            if not template.is_file():
                raise SystemExit("Missing browser template: " + str(template))
    if main_source.is_file():
        sources.append(main_source)
    headers = []
    for directory in [args.lvgl, firmware / "core", firmware / "ui", firmware / "runtime", firmware / "web"]:
        headers.extend(p for p in directory.rglob("*") if p.suffix in (".h", ".hpp", ".inc") and p.is_file())
    def source_fingerprint():
        result = hashlib.sha256()
        web_inputs = [p for p in web_templates + web_assets if p.is_file()]
        for source in sorted(set(sources + headers + web_inputs + [firmware / "CMakeLists.txt", archive_script, Path(__file__).resolve()])):
            if source.is_relative_to(args.lvgl):
                label = str(source.relative_to(args.lvgl))
            elif source.is_relative_to(firmware):
                label = str(source.relative_to(firmware))
            else:
                label = str(source.relative_to(firmware.parents[2]))
            result.update(label.encode() + b"\0" + source.read_bytes() + b"\0")
        return result.hexdigest()
    initial_fingerprint = source_fingerprint()
    newest_header = max(p.stat().st_mtime for p in headers)
    args.output.mkdir(parents=True, exist_ok=True)
    objects = args.build / "objects"
    objects.mkdir(parents=True, exist_ok=True)
    compile_key = hashlib.sha256((version + json.dumps(common)).encode()).hexdigest()[:12]

    def compile_one(source):
        name = source.stem + "-" + hashlib.sha256(str(source).encode()).hexdigest()[:12] + "-" + compile_key
        obj = objects / (name + ".o")
        if obj.is_file() and obj.stat().st_mtime > max(source.stat().st_mtime, newest_header):
            return obj
        command = emxx + ["-std=c++17", "-fno-exceptions", "-fno-rtti"] if source.suffix == ".cpp" else emcc + ["-std=c11"]
        result = subprocess.run(command + common + ["-c", str(source), "-o", str(obj)], env=environment,
                                capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(str(source) + "\n" + result.stdout + result.stderr)
        if result.stderr:
            print(result.stderr, end="", flush=True)
        return obj

    print("Compiling " + str(len(sources)) + " current handheld/LVGL sources with Emscripten " + EMSCRIPTEN_VERSION, flush=True)
    with ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
        compiled = list(pool.map(compile_one, sources))
    if args.compile_only:
        print("Prepared object files only; no browser application was produced.")
        return
    exports = ["_main", "_malloc", "_free"]
    exports += [name if name.startswith("_") else "_" + name for name in args.export]
    link = emxx + [str(obj) for obj in compiled] + ["-O2", "--pre-js", str(archive_script), "-o", str(args.output / "earthwild.js"),
        "-sENVIRONMENT=web", "-sFILESYSTEM=0", "-sALLOW_MEMORY_GROWTH=1",
        "-sINITIAL_MEMORY=33554432", "-sMAXIMUM_MEMORY=67108864", "-sSTACK_SIZE=1048576",
        "-sNO_EXIT_RUNTIME=1", "-sASSERTIONS=1", "-sEXPORTED_FUNCTIONS=" + json.dumps(exports),
        "-sDEFAULT_LIBRARY_FUNCS_TO_INCLUDE=" + json.dumps(["$addRunDependency", "$removeRunDependency"]),
        "-sEXPORTED_RUNTIME_METHODS=" + json.dumps(["ccall", "cwrap", "UTF8ToString", "HEAPU8", "addRunDependency", "removeRunDependency"])]
    subprocess.run(link, env=environment, check=True)

    if source_fingerprint() != initial_fingerprint:
        raise SystemExit("Source changed during compilation; rerun before using this browser build.")
    shell_names = render_browser_shells(firmware, args.output, project_version, initial_fingerprint)
    if source_fingerprint() != initial_fingerprint:
        raise SystemExit("Browser templates changed during rendering; rerun before using this build.")
    files = {}
    for name in ["earthwild.js", "earthwild.wasm"] + shell_names:
        file = args.output / name
        files[name] = {"bytes": file.stat().st_size, "sha256": digest(file)}
    report = {"schema": 1, "brand": "Earthwild", "implementation": "handheld-cpp-lvgl",
              "project_version": project_version,
              "emscripten_version": EMSCRIPTEN_VERSION, "emsdk_commit": EMSDK_COMMIT,
              "emscripten_upstream_commit": UPSTREAM_COMMIT, "lvgl_version": "9.3.0",
              "source_sha256": initial_fingerprint, "source_files": len(sources),
              "initial_memory_bytes": 33554432, "maximum_memory_bytes": 67108864,
              "threads": False, "filesystem": False, "physical_hardware_validation": "not-performed",
              "browser_entrypoints": {"device": "handheld.html", "phone": "play.html"},
              "artifacts": files}
    (args.output / "wasm-build-info.json").write_text(json.dumps(report, indent=2) + "\n")
    licenses = args.output / "licenses/LVGL"
    licenses.mkdir(parents=True, exist_ok=True)
    shutil.copy2(args.lvgl / "LICENCE.txt", licenses / "LICENCE.txt")
    font_licenses = args.lvgl / "scripts/built_in_font/font_license"
    if font_licenses.is_dir():
        shutil.copytree(font_licenses, licenses / "font_license", dirs_exist_ok=True)
    print("Built " + str(args.output / "earthwild.js") + " and .wasm; no hardware flashed or site published.")


if __name__ == "__main__":
    main()
