"""Read the released catalog; no player state or save files are accessed."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[2]
FW = ROOT / 'hardware/esp32/firmware'


def catalog():
    source = (FW / 'core/hearthwild.cpp').read_text()
    block = source.split('const Species kSpecies')[1].split('const Recipe kRecipes')[0]
    pets = []
    pattern = r'\{"([^"]+)","([^"]+)","([^"]+)",Family::(\w+),(?:Spell::(\w+)|static_cast<Spell>\((\d+)\)),(\d+),(\d+),([^}]+)\}'
    for match in re.finditer(pattern, block):
        key, name, description, family, spell, spell_id, tier, breed_only, stats = match.groups()
        pets.append(dict(id=len(pets), key=key, name=name, tier=int(tier), breed_only=bool(int(breed_only))))
    ranks = list(map(int, re.search(r'static constexpr std::uint8_t stars\[\]=\{([0-9,]+)\}', source).group(1).split(',')))
    assert len(pets) == 59 and len(ranks) == 37
    for pet in pets:
        i = pet['id']
        pet['stars'] = ranks[i-22] if i >= 22 else 4 if i >= 19 else 3 if pet['breed_only'] or i in (2, 9, 11) else 1 if pet['tier'] <= 1 else 2
    recipes = [tuple(map(int, m)) for m in re.findall(r'\{(\d+),(\d+),(\d+),"', source.split('const Recipe kRecipes')[1].split('const QuestDefinition')[0])]
    chapter = (FW / 'core/chapter_two.cpp').read_text()
    rare = [tuple(map(int, m)) for m in re.findall(r'\{(\d+),(\d+),(\d+),"', chapter.split('constexpr Recipe rare[10]=')[1].split('};')[0])]
    assert len(recipes) == 15 and len(rare) == 10
    assert all(not pets[i]['breed_only'] for i in (2, 9, 11, 21, 39, 57))
    assert recipes[-1] == (19, 18, 20)
    return pets, recipes, rare
