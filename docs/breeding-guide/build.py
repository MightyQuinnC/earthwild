#!/usr/bin/env python3
"""Illustrated breeding reference; reads released rules, never player saves."""
import hashlib,json,math
from reportlab.pdfgen import canvas
from reportlab.lib.colors import HexColor,white
from reportlab.platypus import Paragraph
from reportlab.lib.styles import ParagraphStyle
from pypdf import PdfReader
import pypdfium2 as pdfium
from catalog import catalog
from locations import C1,chapter_locations
from check import HERE,PDF,RECORD,GUIDE_PAGES,current_inputs,current_version
from skill_reference import skill_reference
from skills_pages import render_skill_pages

PETS,RECIPES,RARE=catalog();VERSION=current_version()
INK,MUTED,GOLD,PALE,LINE,CREAM=map(HexColor,['#193c36','#526c61','#a7772f','#edf3e9','#d3dfd4','#fff7e7'])
C=canvas.Canvas(str(PDF),pagesize=(612,792),pageCompression=1)
C.setTitle('EarthWild - Quick Breeding and Skills Guide');C.setAuthor('EarthWild')
DRAWN_PORTRAITS=[]
CHOICES=[]
for p in PETS:
    mode='grey' if p['breed_only'] else 'color';path=HERE/'profiles'/f"{p['id']:02}-{mode}.png"
    assert path.is_file(),path
    CHOICES.append(dict(id=p['id'],mode=mode,stars=p['stars'],path=str(path.relative_to(HERE))))

def text(x,y,s,size=10,bold=False,color=INK):
    C.setFillColor(color);C.setFont('Helvetica-Bold' if bold else 'Helvetica',size);C.drawString(x,y,s)

def para(x,top,w,s,size=9.6,leading=12):
    p=Paragraph(s,ParagraphStyle('body',fontName='Helvetica',fontSize=size,leading=leading,textColor=INK));_,h=p.wrap(w,700);p.drawOn(C,x,top-h);return h

def stars(cx,y,n):
    for i in range(n):
        x=cx+(i-(n-1)/2)*8.8;p=C.beginPath()
        for j in range(10):
            a=math.pi/2+j*math.pi/5;r=3.3 if j%2==0 else 1.5;pt=(x+r*math.cos(a),y+r*math.sin(a))
            if j==0:p.moveTo(*pt)
            else:p.lineTo(*pt)
        p.close();C.setFillColor(GOLD);C.drawPath(p,fill=1,stroke=0)

def draw_portrait(i,x,y,size):
    C.drawImage(str(HERE/CHOICES[i]['path']),x,y,size,size,mask='auto')
    DRAWN_PORTRAITS.append(dict(page=C.getPageNumber(),id=i,mode=CHOICES[i]['mode']))

def profile(i,cx,y,size):
    draw_portrait(i,cx-size/2,y,size)
    C.setFillColor(INK);C.setFont('Helvetica-Bold',10);C.drawCentredString(cx,y-11,PETS[i]['name']);stars(cx,y-20,PETS[i]['stars'])

def operators(y):
    C.setStrokeColor(MUTED);C.setLineWidth(1.3);C.line(214,y,226,y);C.line(220,y-6,220,y+6);C.line(386,y,405,y)
    p=C.beginPath();p.moveTo(405,y);p.lineTo(399,y+4);p.lineTo(399,y-4);p.close();C.setFillColor(MUTED);C.drawPath(p,fill=1,stroke=0)

def header(title,intro,page,columns=None):
    C.bookmarkPage('page-'+str(page));C.addOutlineEntry(title,'page-'+str(page),level=0,closed=False)
    C.setFillColor(INK);C.rect(0,750,612,42,fill=1,stroke=0);text(34,765,'EARTHWILD',18,True,HexColor('#f4ebc9'))
    C.setFont('Helvetica',9);C.setFillColor(white);C.drawRightString(578,767,f'QUICK BREEDING  |  SD {VERSION}')
    text(34,720,title,22,True);assert para(34,706,544,intro,10,13)<=40
    for x,s,color in [(40,'Grey silhouette: breed-only','#536161'),(256,'Full-color portrait: catchable','#71a14e')]:
        C.setFillColor(HexColor(color));C.circle(x,652,4,fill=1,stroke=0);text(x+10,649,s,9,True)
    text(486,649,'Stars: rarity',8.5,color=MUTED)
    C.setStrokeColor(LINE);C.line(34,642,578,642)
    for x,s in (columns if columns is not None else [(128,'PARENT A'),(306,'PARENT B'),(484,'OFFSPRING')]):
        C.setFillColor(MUTED);C.setFont('Helvetica-Bold',7.8);C.drawCentredString(x,631,s)
    text(34,23,'Adult portraits shown. Eggs hatch as Baby Lv 1. Recipe spoilers.',8,color=MUTED)
    C.setFont('Helvetica',8);C.drawRightString(578,23,f'{page} / {GUIDE_PAGES}')

def row(top,recipe,n,height=74,size=44):
    C.setFillColor(PALE if n%2 else HexColor('#f7f8f1'));C.roundRect(34,top-height,544,height-2,5,fill=1,stroke=0);text(44,top-13,f'{n:02}',7.5,True,MUTED)
    y=top-size-6
    for i,x in zip(recipe,(128,306,484)):profile(i,x,y,size)
    operators(y+size/2)

def note(top,s,height=44):
    C.setFillColor(CREAM);C.roundRect(34,top-height,544,height,5,fill=1,stroke=0);assert para(45,top-8,522,s,9,11.5)<=height-12

ORDER=[10,11,12,0,1,2,3,4,5,6,7,8,9,13];assert set(ORDER)==set(range(14))
for page,indexes in enumerate((ORDER[:7],ORDER[7:]),1):
    intro=('Meet Iona in Mossmarket after the first two guardians. Use unrelated adults (Lv 20+), male + female, awake and unpaired. Either species can be either gender. Arrows replace menu/map footers; grey means unavailable. Swipes still work.' if page==1 else 'Continue these family branches with unrelated parents. Grey portraits also apply to breed-only parents, not just the offspring.')
    header('Chapter One / '+('first pairings' if page==1 else 'advanced branches'),intro,page)
    for j,i in enumerate(indexes):row(622-j*76,RECIPES[i],page*7-6+j)
    note(79,'<b>Before confirming:</b> 2 Food per local attempt and room for two nursery residents. Preview the egg first. Successful parents leave permanently; failed attempts keep them.' if page==1 else '<b>Family matters:</b> matching species never overrides ancestry checks. Keep independent founder families for Aurorook, Wishmane and later Link / cross-chapter pairings.',43)
    C.showPage()

for page,title,formulas in [(3,'Chapter Two / moon voyage',RARE[:5]),(4,'Chapter Two / sea voyage',RARE[5:])]:
    header(title,'Earn and install the Magic Stable after the first new settlement. These exact recipes each require a direct Chapter One parent; generic copying cannot replace them.',page)
    for j,r in enumerate(formulas):row(622-j*92,r,(page-3)*5+j+1,89,58)
    note(143,'<b>Keep separate branches.</b> Gravellan carries Orbitoad / Hushmallow ancestry: use an unrelated Hushmallow for Nightsail. Boss Orrastra is catchable.' if page==3 else '<b>Keep separate branches.</b> Veilfin carries Cogglefin ancestry that can overlap Aurorook. Use an unrelated Aurorook for Aurellume. Boss Thaloryn remains catchable.',63)
    para(45,71,522,'Bring old companions through cross-world transfers or as your single passenger. Local breeding uses the installed stable; each voyage keeps its own available residents.',9,11.5);C.showPage()

header('Special goals / Link and silver','These are exceptions to ordinary local pairings. The same unrelated-adult, opposite-gender and permanent-farewell rules still apply.',5)
SPECIALS=[
 ((19,18,20),'NYTHERA / LINK ONLY','Different players each offer one parent through Link breeding. Each gets one Nythera egg; ordinary local breeding cannot make this dragon.'),
 ((38,56,58),'ASTERUNE / CROSS-ROUTE LINK','A boy-route Nightsail owner and a girl-route Aurellume owner breed through a genuine Link session. Each player receives one five-star Asterune egg.'),
 ((0,0,21),'SILVERDROP / PURE DEWDROP FAMILY','Both unrelated Dewdrop parents need at least nine complete pure breeding generations. Their next egg is Silverdrop. It is also an extremely rare toxic-wastes catch.')]
for j,(r,label,explanation) in enumerate(SPECIALS):
    top=622-j*155;C.setFillColor(PALE);C.roundRect(34,top-146,544,144,5,fill=1,stroke=0);text(46,top-14,label,8.4,True,MUTED)
    for i,x in zip(r,(128,306,484)):profile(i,x,top-78,58)
    operators(top-49);assert para(46,top-107,520,explanation,9,11)<=33
note(154,'<b>Pure means every branch.</b> Every ancestor must be Dewdrop; the shortest branch sets the depth. Ten repeated matings with wild Dewdrops do not satisfy this. Keep the two parent families unrelated.',49)
para(45,94,522,'<b>Link:</b> one Food per player, one eligible party parent each, both confirm. Keep a spare fighter. <b>Perfect IVs:</b> affection and optional breeding gifts improve odds, never guarantee them. A golden egg means perfect IVs, not a species or star rating.',9,11.5)
C.showPage()

header('Where to find / Chapter One','Coordinates are (x,y), exactly as shown in the game: north lowers y; east raises x. Search outside town. These are useful search spots, not guaranteed encounters.',6,[(130,'MONSTER'),(388,'WHERE TO LOOK')])
for j,(i,where) in enumerate(C1):
    top=622-j*39;C.setFillColor(PALE if j%2==0 else HexColor('#f7f8f1'));C.roundRect(34,top-37,544,35,4,fill=1,stroke=0)
    draw_portrait(i,43,top-35,30);text(84,top-18,PETS[i]['name'],10,True);stars(132,top-30,PETS[i]['stars'])
    assert para(233,top-5,333,where,9,11)<=33
note(176,'<b>Encounter times:</b> morning 06:00-09:59; day 10:00-19:59; dusk/night 20:00-05:59 (your configured local clock).<br/><b>Local breeder:</b> Iona, human side of Mossmarket (2,7), after Mallow and Ticktock.<br/><b>Nursery:</b> Hearth stable (4,4) or Mossmarket breeder. <b>Egg blessing:</b> Mossmarket prayer shrine, human side.<br/><b>Link workshop:</b> Neri in Copperbell (7,4). A bred adult Hushmallow teaches Mindlink before the device is built.<br/><b>Access:</b> Abacrab is a catchable Surf / Climb / Toxic Walk carrier; find one on the dry shore first.',137)
C.showPage()

header('Where to find / Chapter Two','Each voyage has a separate map. These wild pools work at every time of day. Finish each area to open the next; look on the surrounding trails, not inside a town.',7,[(163,'MOON / BOY ROUTE'),(445,'SEA / GIRL ROUTE')])
CHAPTER_LOCATIONS=chapter_locations()
for r,areas in enumerate(CHAPTER_LOCATIONS):
    x=34+r*282
    for j,a in enumerate(areas):
        top=622-j*91;C.setFillColor(PALE if j%2==0 else HexColor('#f7f8f1'));height=98 if a['boss'] is not None else 87;C.roundRect(x,top-height,262,height-2,5,fill=1,stroke=0)
        text(x+10,top-16,f"{a['name']} ({a['x']},{a['y']})",9.7,True)
        text(x+10,top-31,a['trail'],8.5,color=MUTED)
        members=list(a['species'])+([a['boss']] if a['boss'] is not None else [])
        pitch=252/len(members)
        for slot,i in enumerate(members):
            cx=x+5+pitch*(slot+.5)
            draw_portrait(i,cx-15,top-68,30)
            C.setFillColor(INK);C.setFont('Helvetica-Bold',8);C.drawCentredString(cx,top-80,PETS[i]['name'])
            if i==a['boss']:
                C.setFillColor(GOLD);C.setFont('Helvetica-Bold',7);C.drawCentredString(cx,top-91,'GUARDIAN')
note(158,'<b>Magic Stable / breeding / nursery / blessing:</b> return to your landing base (4,7) and install the stable after clearing the first settlement: Driftwake Anchorage on the moon, or Sunspool Reef under the sea.<br/><b>Directions:</b> the area labels give settlement coordinates; the trail ranges give the encounter zone. Original-world coordinates do not carry over. Side paths may require Climb or Surf.<br/><b>Final guardians:</b> Orrastra and Thaloryn are catchable story encounters at (4,0), not members of the random wild pools. Complete the approach and return for rematches until recruited.',108)
C.showPage()
SKILLS=skill_reference()
render_skill_pages(globals(),SKILLS)
C.save()

reader=PdfReader(PDF);assert len(reader.pages)==GUIDE_PAGES
for p in reader.pages:assert tuple(float(x) for x in p.mediabox)==(0,0,612,792)
all_text='\n'.join(p.extract_text() for p in reader.pages)
for r in RECIPES+RARE+[(38,56,58),(0,0,21)]:
    for i in r:assert PETS[i]['name'] in all_text
for p in PETS:
    if not p['breed_only']:assert p['name'] in all_text
chapter_two_portraits={p['id'] for p in DRAWN_PORTRAITS if p['page']==7}
expected_chapter_two={p['id'] for p in PETS if 22<=p['id']<59 and not p['breed_only']}
assert chapter_two_portraits==expected_chapter_two
# Inspect the PDF itself, not merely the available input files or names.
assert len(reader.pages[6].images)==len(expected_chapter_two)
assert all(p['mode']=='color' for p in DRAWN_PORTRAITS if p['page']==7)
assert {p['id'] for p in DRAWN_PORTRAITS}==set(range(len(PETS)))
for skill in SKILLS['spells']+SKILLS['passives']:
    assert skill['name'] in all_text
for page,ids in [(11,set(range(22))|{59}),(12,set(range(22,40))),(13,set(range(40,59)))]:
    assert {p['id'] for p in DRAWN_PORTRAITS if p['page']==page}==ids
preview=HERE/'.preview';preview.mkdir(exist_ok=True)
doc=pdfium.PdfDocument(PDF)
for j,p in enumerate(doc):p.render(scale=1.5).to_pil().save(preview/f'page-{j+1}.png')
record=dict(version=VERSION,pages=GUIDE_PAGES,page_points=[612,792],ordinary_chapter_one_recipes=RECIPES[:-1],chapter_two_recipes=RARE,special_recipes=[s[0] for s in SPECIALS],portrait_choices=CHOICES,drawn_portraits=DRAWN_PORTRAITS,skills=SKILLS,chapter_two_location_embedded_images=len(reader.pages[6].images),locations_chapter_one=C1,locations_chapter_two=CHAPTER_LOCATIONS,inputs_sha256=current_inputs(),pdf_sha256=hashlib.sha256(PDF.read_bytes()).hexdigest(),no_player_data_accessed=True)
RECORD.write_text(json.dumps(record,indent=2)+'\n');print(PDF);print('PASS 13 Letter pages, breeding/locations/skill definitions and all60 natural loadouts; all pages rendered for review.')
