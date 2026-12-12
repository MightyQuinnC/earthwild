#!/usr/bin/env python3
"""Copy the reviewed web game into the native app's offline resource folder."""
from pathlib import Path
import json
import shutil

ios = Path(__file__).resolve().parent
source = ios.parent / "dist"
target = ios / "Hearthwild/Resources/Web"
target.mkdir(parents=True, exist_ok=True)
allowed = {".html", ".css", ".mjs", ".js", ".svg", ".png", ".jpg", ".jpeg", ".json", ".webmanifest"}
planned = {p.relative_to(source) for p in source.rglob("*") if p.is_file() and p.suffix in allowed and p.name != "sw.js"}
for existing in target.rglob("*"):
    if existing.is_file() and existing.relative_to(target) not in planned:
        existing.unlink()
for relative in sorted(planned):
    destination = target / relative
    destination.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source / relative, destination)
assert (target / "index.html").is_file()
assert (target / "native-walking.mjs").is_file()
print(json.dumps({"copied_web_files": len(planned), "resources": str(target), "service_worker": "excluded; native app serves its bundle"}))
