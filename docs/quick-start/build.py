from pathlib import Path
from reportlab.pdfgen import canvas
from reportlab.lib.colors import HexColor, white
from reportlab.lib.pagesizes import letter
from reportlab.platypus import Paragraph
from reportlab.lib.styles import ParagraphStyle
from pypdf import PdfReader
import pypdfium2 as pdf
import json,hashlib
from check import current_version,current_inputs,validate_screenshots

HERE=Path(__file__).resolve().parent
TARGET=HERE/'EarthWild-Chapter-One-Quick-Start.pdf'
VERSION=current_version()
validate_screenshots()
DARK=HexColor('#173c37'); INK=HexColor('#203735'); MUTED=HexColor('#536e66'); GREEN=HexColor('#467c61'); PALE=HexColor('#edf3eb'); LINE=HexColor('#cbd9cf')
c=canvas.Canvas(str(TARGET),pagesize=letter,pageCompression=1)
c.setTitle('EarthWild - Chapter One Quick Start and Controls')
c.setAuthor('EarthWild')
c.setSubject(f'One-page US Letter quick start - watch version {VERSION}')
def text(x,y,s,size=10,font='Helvetica',color=INK):
    c.setFillColor(color);c.setFont(font,size);c.drawString(x,y,s)
def para(x,y,w,s,size=10,leading=13,color=INK,bold=False):
    style=ParagraphStyle('p',fontName='Helvetica-Bold' if bold else 'Helvetica',fontSize=size,leading=leading,textColor=color,spaceAfter=0)
    p=Paragraph(s,style);pw,ph=p.wrap(w,700);p.drawOn(c,x,y-ph);return ph

c.setFillColor(DARK);c.rect(0,714,612,78,fill=1,stroke=0)
c.saveState();t=c.beginText(34,751);t.setFont('Courier-Bold',29);t.setCharSpace(1.1);t.setFillColor(HexColor('#f4ebc9'));t.textOut('EARTHWILD');c.drawText(t);c.restoreState()
text(36,732,'CHAPTER ONE  |  Collect. Care. Explore.',10,'Helvetica',HexColor('#cbded0'))
c.setFillColor(white);c.setFont('Helvetica-Bold',12);c.drawRightString(578,754,'QUICK START')
c.setFont('Helvetica',9.5);c.drawRightString(578,735,f'Watch SD edition | v{VERSION}')
text(34,694,'Start at home. Meet your companion. Follow the trail.',12,'Helvetica-Bold')

col=544/3
for i,(name,title,caption) in enumerate([
    ('adventure','ADVENTURE','Tap a monster for Care / Ride.'),
    ('map','WORLD MAP','Choose your travel direction.'),
    ('stats','MONSTER INFO','Compare your team\'s stats.')]):
    cx=34+col*(i+.5);c.setFillColor(GREEN);c.setFont('Helvetica-Bold',10.5);c.drawCentredString(cx,675,title)
    w=160;h=w*502/410;x=cx-w/2;y=465
    c.setFillColor(DARK);c.roundRect(x-2,y-2,w+4,h+4,5,fill=1,stroke=0)
    c.drawImage(str(HERE/'screenshots'/(name+'.png')),x,y,w,h,mask='auto')
    c.setFillColor(MUTED);c.setFont('Helvetica',9.5);c.drawCentredString(cx,450,caption)

text(34,423,'EIGHT BUTTONS. ONE ADVENTURE.',14,'Helvetica-Bold',DARK)
text(34,404,'TOP ROW - LEFT TO RIGHT',8.8,'Helvetica-Bold',GREEN)
text(316,404,'BOTTOM ROW - LEFT TO RIGHT',8.8,'Helvetica-Bold',GREEN)
left=[('TEAM','Stats, 3 spells, combat traits; Ride.'),('BAG','Story, food, meds, ingredients, boosts.'),('QUESTS','Active quests and your journal.'),('GEAR','Settings, saved Wi-Fi and updates.')]
right=[('A','Interact / continue dialogue.'),('TENT','Camp outside towns; disabled in towns.'),('GLOBE','Open the map; choose a direction.'),('B','Back / close. In town, walk to the exit and leave automatically.')]
for i in range(4):
    y=386-i*28
    for x,rows in [(34,left),(316,right)]:
        label,body=rows[i];text(x,y,label,10.7,'Helvetica-Bold',DARK);para(x+58,y+9,202,body,10.1,12.3)
    if i<3:
        c.setStrokeColor(LINE);c.setLineWidth(.4);c.line(34,y-13,294,y-13);c.line(316,y-13,578,y-13)

c.setStrokeColor(LINE);c.setLineWidth(.7);c.line(34,278,578,278)
para(34,271,544,'<b>SWIPE</b> left/right for pages. On Monster Info, swipe up/down to switch teammates.',10.1,13)
para(34,253,544,'<b>TAP</b> towns to walk/interact; dialogue advances. Any touch before battle starts takes command.',10.1,13)
para(34,235,544,'<b>SIDE BUTTONS</b>  <b>PWR:</b> short press to sleep/wake; long press to power down.<br/><b>TALK / BOOT:</b> hold; speak after start beep. Release stops capture with an immediate end beep. Sound OFF: vibrations.',10.1,12)

text(34,198,'YOUR FIRST WALK',14,'Helvetica-Bold',DARK)
steps=[
 'Finish setup; use Caps/Symbols to type. Name your slime, then explore home.',
 'Meet Pip inside Hearth. Open the map, choose North, then use B to leave town.',
 'Walk: 300 steps/tile; mounted Coalcoat: 150. Boosts: 1,200 physical steps.'
]
for i,s in enumerate(steps):
    y=181-i*22;c.setFillColor(GREEN);c.circle(42,y-1,8,fill=1,stroke=0);c.setFillColor(white);c.setFont('Helvetica-Bold',9);c.drawCentredString(42,y-4,str(i+1));para(58,y+5,520,s,10.5,13)

c.setFillColor(PALE);c.roundRect(34,53,544,70,6,fill=1,stroke=0)
text(46,106,'LOOK AFTER YOUR TEAM',10.7,'Helvetica-Bold',DARK)
para(46,95,249,'Herb restores HP; Ether restores MP. KO monsters need a Revival seed or proper rest.',9.7,12)
para(317,95,249,'Reach a bed before bedtime +30 min: sleep is then forced wherever you are. Full-night care: bed 75%, tent 50%, no shelter 0%.',9.7,12)
text(34,40,'Charge before a long walk. Leave plugged in at bedtime for automatic SD updates.',9.2,'Helvetica-Bold',DARK)
text(34,26,'Tap the dark screen to wake. Overnight deep sleep: use PWR. Milestones autosave.',8.6,'Helvetica',MUTED)
c.setFont('Helvetica',8.6);c.drawRightString(578,12,'Print at 100% | US Letter 8.5 x 11 in')
c.showPage();c.save()
r=PdfReader(TARGET);assert len(r.pages)==1;assert tuple(float(v) for v in r.pages[0].mediabox)==(0,0,612,792)
s=r.pages[0].extract_text();assert all(t in s for t in ['BOOT','PWR','QUESTS','300',VERSION,'North'])
(HERE/'.capture-cache').mkdir(exist_ok=True)
doc=pdf.PdfDocument(TARGET);doc[0].render(scale=1.6).to_pil().save(HERE/'.capture-cache'/'EarthWild-Quick-Start-preview.png')
(HERE/'quick-start-validation.json').write_text(json.dumps({'version':VERSION,'pages':1,'page_points':[612,792],'pdf_sha256':hashlib.sha256(TARGET.read_bytes()).hexdigest(),'inputs_sha256':current_inputs()},indent=2)+'\n')
print(TARGET)
print('PASS one page, 612 x 792 pt, current version/controls, three screenshots, rendered preview.')
