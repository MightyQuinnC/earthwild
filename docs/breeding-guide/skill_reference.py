"""Current natural loadouts and concise player-facing skill explanations."""
import re
from catalog import FW,catalog

TRAVEL = [
 ('Surf','Crosses open water. Example: Abacrab; useful for the southern sea.'),
 ('Climb','Crosses rocky mountains and the Copperbell approach. Example: Abacrab.'),
 ('Dune','Crosses the northern dunes (x1-3, y1-2). Needed for each route\'s second ship part; Wickwyrm knows it.'),
 ('Toxic Walk','Crosses toxic ground, including the northwestern Silverdrop area. Example: Abacrab.')
]
PASSIVE_EFFECTS = [
 'Maximum HP +10%; incoming physical damage -10%, before minimum-hit limits.',
 'Speed +10%; Chill lasts 1 turn instead of the usual 2.',
 'Magic +10%; Blaze, Inferno and Cinder Crown gain another +10% power.',
 'Herb / Battle Tonic used on this monster heal 54 / 84 HP. Its healing spells gain +10%.',
 'Defense +10%; poison loses 5% maximum HP per turn instead of 8%.',
 'Attack +10%; physical attacks and physical skills gain another +10% power.',
 'Maximum MP +15%.',
 'Attack and Magic +5%; one extra turn of repeat-sleep resistance in Link PvP.',
 'Normal wild wins grant +10% gold, rounded down. Living awake party only; no stacking or guardian, arena or PvP bonus.'
]


def spell_effect(i):
    if i==0:return 'Physical attack with priority; uses Attack.'
    if i==1:return 'Lightning damage; +20% against Gear.'
    if i in (2,8,14,18):return 'Heals the caster and cures poison; cannot revive.'
    if i==22:return 'Heals the living party and cures poison; cannot revive.'
    if i in (3,9,15,20,24):return 'Priority temporary shield; replaces old shields. Wind removes it.'
    if i in (4,10,16,29):return 'Removes the enemy shield, then deals magic damage.'
    if i==6:return 'Physical hit; ignores half the usual defense reduction.'
    if i==12:return 'Physical hit; recoil is 25% of damage dealt, leaving at least 1 HP.'
    if i in (7,13,19):return 'Fire damage: +20% vs Grove; Ember resists 20%.'
    if i in (5,11,17,21):return 'Hit + sleep; repeat-sleep resistance. Wild Silverdrop: sleep only, 90% resisted.'
    if i==26:return 'Poison: 3 ticks, 8% max HP (5% with Ironhide). Wild Silverdrop is immune.'
    if i==27:return 'Ice: +20% vs Ember. Chill: Speed -25%, 2 turns (1 with Fleetfoot).'
    if i==28:return 'Physical damage +25% for 2 turns; refreshes, never stacks.'
    if i==30:return 'Magic hit; heals the caster for half the actual damage dealt.'
    return 'Magic damage; scales with the caster\'s Magic.'


def skill_reference():
    pets,_,_=catalog();src=(FW/'core/hearthwild.cpp').read_text()
    ui=(FW/'ui/hearthwild_ui.cpp').read_text()
    names=re.findall(r'"([^"]+)"',ui.split('const char *passive_names[] =')[1].split(';')[0])
    passives=[dict(id=i,name=name,effect=PASSIVE_EFFECTS[i]) for i,name in enumerate(names)]
    spells=[]
    for m in re.finditer(r'\{"([^"]+)",SpellEffect::(\w+),(\d+),(\d+),(\d+),(\d+),(\d+),(\d+),(true|false)\}',src.split('const SpellDefinition spells')[1].split('constexpr std::uint8_t townX')[0]):
        n,e,p,mp,lo,hi,d,rank,sig=m.groups();i=len(spells)
        spells.append(dict(id=i,name=n,effect=e,base=int(p),mp=int(mp),min_level=int(lo),max_level=int(hi),duration=int(d),stars=int(rank),signature=sig=='true',explanation=spell_effect(i)))
    natural=[list(map(int,row.split(','))) for row in re.findall(r'\{([0-9,]+)\}',src.split('plans[kSpeciesCount][3]=')[1].split('};')[0])]
    traits=[list(map(int,row.split(','))) for row in re.findall(r'\{([0-9,]+)\}',src.split('plans[kSpeciesCount][2]=')[1].split('};')[0])]
    expressions=src.split('static constexpr RideSkills skills[kSpeciesCount]={')[1].split('};')[0].replace('\n','').split(',')
    expressions=[x.strip() for x in expressions if x.strip()]
    travel=[]
    for expr in expressions:
        tokens=expr.split('|');assert set(tokens)<={'0','surf','climb','dune','mire'}
        travel.append(['Toxic Walk' if token=='mire' else token.title() for token in tokens if token!='0'])
    assert len(pets)==len(natural)==len(traits)==len(travel)==60
    assert len(spells)==31 and len(passives)==9
    return dict(spells=spells,passives=passives,travel=TRAVEL,natural_spells=natural,natural_passives=traits,travel_by_species=travel)
