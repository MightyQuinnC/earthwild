#!/usr/bin/env python3
"""Check rules, portrait classification and release freshness without PDF packages."""
from pathlib import Path
import hashlib
import importlib.util
import json
import re
from catalog import ROOT, FW, catalog
from locations import C1,chapter_locations
from skill_reference import skill_reference

GUIDE_PAGES=13

HERE = Path(__file__).resolve().parent
PDF = HERE / 'EarthWild-Quick-Breeding-Guide.pdf'
RECORD = HERE / 'breeding-guide-validation.json'


def current_version():
    return re.search(r'set\(PROJECT_VER\s+"([^"]+)"\)', (FW / 'CMakeLists.txt').read_text()).group(1)


def current_inputs():
    spec = importlib.util.spec_from_file_location('strategy_freshness', ROOT / 'docs/strategy-guide/check.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    inputs = module.current_inputs()
    paths = list(HERE.glob('*.py')) + list(HERE.glob('*.cpp')) + list((HERE / 'profiles').glob('*.png')) + list((HERE / 'profiles').glob('*.json'))
    for path in paths:
        inputs[str(path.relative_to(ROOT))] = hashlib.sha256(path.read_bytes()).hexdigest()
    return inputs


def main():
    record = json.loads(RECORD.read_text())
    pets, recipes, rare = catalog()
    assert record['version'] == current_version()
    assert record['inputs_sha256'] == current_inputs(), 'Sources or portraits changed; rebuild and visually inspect the guide.'
    assert record['pdf_sha256'] == hashlib.sha256(PDF.read_bytes()).hexdigest()
    assert record['pages'] == GUIDE_PAGES
    assert record['skills'] == json.loads(json.dumps(skill_reference()))
    assert record['locations_chapter_one'] == [list(row) for row in C1]
    assert record['locations_chapter_two'] == json.loads(json.dumps(chapter_locations()))
    assert record['ordinary_chapter_one_recipes'] == [list(r) for r in recipes[:-1]]
    assert record['chapter_two_recipes'] == [list(r) for r in rare]
    assert record['special_recipes'] == [[19, 18, 20], [38, 56, 58], [0, 0, 21]]
    assert len(record['portrait_choices']) == 60
    expected_chapter_two={p['id'] for p in pets if 22<=p['id']<59 and not p['breed_only']}
    drawn_chapter_two=[p for p in record['drawn_portraits'] if p['page']==7]
    assert {p['id'] for p in drawn_chapter_two}==expected_chapter_two
    assert all(p['mode']=='color' for p in drawn_chapter_two)
    assert record['chapter_two_location_embedded_images']==len(expected_chapter_two)
    assert {p['id'] for p in record['drawn_portraits']}==set(range(len(pets)))
    for pet, choice in zip(pets, record['portrait_choices']):
        assert choice['id'] == pet['id']
        assert choice['mode'] == ('grey' if pet['breed_only'] else 'color'), pet['name']
        assert choice['stars'] == pet['stars']
    print('PASS current 13-page guide: breeding, locations, 31 spells, 9 passives, travel and all 60 natural skill plans.')


if __name__ == '__main__':
    main()
