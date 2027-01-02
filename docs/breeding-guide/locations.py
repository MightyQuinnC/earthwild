"""Curated Chapter One search squares and code-derived Chapter Two zone pools."""
import re
from catalog import FW

C1 = [
 (0, 'Starter at Hearth (4,4); meadow (3,3), any time.'),
 (1, 'Forest (3,4) or meadow (3,3), any time.'),
 (2, 'Forest (3,4), any time. Also Mallow in Lanternford (4,1), Festival Grove.'),
 (5, 'Warm meadow edge (5,4), any time, before Dune is needed. Also northern dunes (x1-3, y1-2) with Dune.'),
 (6, 'Eastern mountains, e.g. (6,4), any time with Climb. Also northern dunes (x1-3, y1-2) with Dune.'),
 (8, 'Dry southern shore (4,7), any time. This square needs no Surf or Climb.'),
 (9, 'Wild at night only: shore (4,7) or eastern mountains. Guardian Ticktock (any time): Copperbell (7,4), Makers Yard.'),
 (10, 'Dry shore (4,7), any time; also the southern sea with Surf.'),
 (11, 'Forest (3,4) or meadow (3,3), any time. Also Ruckus in Mossmarket (2,7), Waterfront.'),
 (59, 'Northern desert, x1-3 / y1-2, any time. Catchable at every growth stage; knows Dune.'),
 (21, 'Northwestern toxic squares (0,0), (1,0), (0,1), any time. Bring Toxic Walk. Extremely rare.')
]
TRAILS = ['South trails: y6-8', 'Southwest: x0-3, y4-5', 'Southeast: x4-8, y4-5', 'North: y2-3', 'Far north: y0-1']


def chapter_locations():
    src = (FW/'core/chapter_two.cpp').read_text()
    block = src.split('constexpr ChapterArea areas')[1].split('constexpr Recipe rare')[0]
    areas = [(name,int(x),int(y)) for name,x,y in re.findall(r'\{"([^"]+)",(\d+),(\d+),3,"[^"]+","[^"]*"\}',block)]
    pools = [tuple(map(int,row)) for row in re.findall(r'\{(\d+),(\d+),(\d+)\}',src.split('pools[2][5][3]=')[1].split(';')[0])]
    assert len(areas)==len(pools)==10
    assert 'y<=1?4:y<=3?3:y<=5?(x<4?1:2):0' in src
    core=(FW/'core/hearthwild.cpp').read_text()
    assert 'hour>=6&&hour<10?0:hour>=10&&hour<20?1:2' in core
    return [[dict(name=areas[r*5+i][0],x=areas[r*5+i][1],y=areas[r*5+i][2],trail=TRAILS[i],species=pools[r*5+i],boss=(39 if r==0 else 57) if i==4 else None) for i in range(5)] for r in range(2)]
