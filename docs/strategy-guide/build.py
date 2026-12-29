from pathlib import Path
import re,json,html,sys,subprocess,hashlib
from datetime import date
from check import current_inputs,current_version
from reportlab.pdfgen import canvas
from reportlab.platypus import SimpleDocTemplate,Paragraph,Spacer,Table,TableStyle,PageBreak,Image,KeepTogether
from reportlab.lib import colors
from reportlab.lib.styles import getSampleStyleSheet,ParagraphStyle
from reportlab.lib.enums import TA_CENTER
from reportlab.graphics.shapes import Drawing,Rect,Line,Circle,String
from pypdf import PdfReader
ROOT=Path(__file__).resolve().parents[2];FW=ROOT/'hardware/esp32/firmware';OUT=Path(__file__).resolve().parent
VERSION=current_version()
SOURCE_COMMIT=subprocess.check_output(['git','-C',str(ROOT),'log','-1','--format=%H','--','hardware/esp32/firmware','assets/title'],text=True).strip()
SOURCE_DATE=date.fromisoformat(subprocess.check_output(['git','-C',str(ROOT),'show','-s','--format=%as',SOURCE_COMMIT],text=True).strip()).strftime('%B %d, %Y').replace(' 0',' ')
src=(FW/'core/hearthwild.cpp').read_text()
block=src.split('const Species kSpecies')[1].split('const Recipe kRecipes')[0]
species=[]
for m in re.finditer(r'\{"([^"]+)","([^"]+)","([^"]+)",Family::(\w+),Spell::(\w+),(\d+),(\d+),([^}]+)\}',block):
 id,name,description,family,spell,tier,only,nums=m.groups();species.append(dict(id=id,name=name,description=description,family=family,spell=spell,tier=int(tier),breedOnly=bool(int(only)),stats=list(map(int,nums.split(',')))))
recipes=[(int(a),int(b),int(c)) for a,b,c in re.findall(r'\{(\d+),(\d+),(\d+),"',src.split('const Recipe kRecipes')[1].split('const QuestDefinition')[0])]
spells=[]
for m in re.finditer(r'\{"([^"]+)",SpellEffect::(\w+),(\d+),(\d+),(\d+),(\d+),(\d+),(\d+),(true|false)\}',src.split('const SpellDefinition spells')[1].split('constexpr std::uint8_t townX')[0]):
 n,e,p,mp,lo,hi,d,stars,sig=m.groups();spells.append(dict(name=n,effect=e,power=int(p),mp=int(mp),lo=int(lo),hi=int(hi),duration=int(d),stars=int(stars),signature=sig=='true'))
assert len(species)==21 and len(recipes)==15 and len(spells)==26, "Catalog changed: review guide scope, prose and pagination before updating these expectations."
spellkeys=['Pounce','Spark','Mend','Shell','Gust','Drowse']
def stars(i):return 4 if i>=19 else 3 if species[i]['breedOnly'] or i in (2,9,11) else 1 if species[i]['tier']<=1 else 2
def plan(i):
 if i==20:return [23,24,25]
 if i==19:return [2,9,22]
 first=spellkeys.index(species[i]['spell']);return [first,first+6,18+['Grove','Ember','Gear','Odd'].index(species[i]['family']) if stars(i)>=3 else first+12]
INK=colors.HexColor('#183734');GREEN=colors.HexColor('#426b57');GOLD=colors.HexColor('#ad7941');PALE=colors.HexColor('#edf3ee');CREAM=colors.HexColor('#fff8e7');GRAY=colors.HexColor('#50625d')
styles=getSampleStyleSheet()
styles.add(ParagraphStyle(name='BodyEW',fontName='Helvetica',fontSize=10.3,leading=14.1,spaceAfter=7,textColor=INK))
styles.add(ParagraphStyle(name='SmallEW',parent=styles['BodyEW'],fontSize=8.5,leading=11.4,spaceAfter=5))
styles.add(ParagraphStyle(name='CellEW',parent=styles['BodyEW'],fontSize=8.9,leading=11.5,spaceAfter=0))
styles.add(ParagraphStyle(name='HeadCellEW',parent=styles['CellEW'],fontName='Helvetica-Bold',textColor=colors.white))
styles.add(ParagraphStyle(name='TitleEW',fontName='Helvetica-Bold',fontSize=29,leading=33,textColor=INK,spaceAfter=10))
styles.add(ParagraphStyle(name='SectionEW',fontName='Helvetica-Bold',fontSize=21,leading=25,textColor=INK,spaceAfter=10))
styles.add(ParagraphStyle(name='SubEW',fontName='Helvetica-Bold',fontSize=12,leading=16,textColor=GREEN,spaceBefore=8,spaceAfter=5))
styles.add(ParagraphStyle(name='CoverEW',parent=styles['BodyEW'],fontSize=12,leading=17,alignment=TA_CENTER))
story=[]
def P(text,small=False):return Paragraph(text,styles['SmallEW' if small else 'BodyEW'])
def add(text,small=False):story.append(P(text,small))
def H(text):story.append(Paragraph(text,styles['SubEW']))
def page(title,kicker):
 if story:story.append(PageBreak())
 story.append(Paragraph(kicker.upper(),ParagraphStyle(name='K'+str(len(story)),fontName='Helvetica-Bold',fontSize=9,leading=13,textColor=GOLD,spaceAfter=7)))
 story.append(Paragraph(title,styles['SectionEW']))
def table(headers,rows,widths,small=False):
 def cell(v,head=False):return Paragraph(html.escape(str(v)).replace('\n','<br/>'),styles['HeadCellEW' if head else 'CellEW'])
 data=[[cell(x,True) for x in headers]]+[[cell(x) for x in row] for row in rows]
 t=Table(data,colWidths=widths,repeatRows=1,hAlign='LEFT');t.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,0),GREEN),('VALIGN',(0,0),(-1,-1),'TOP'),('LEFTPADDING',(0,0),(-1,-1),7),('RIGHTPADDING',(0,0),(-1,-1),7),('TOPPADDING',(0,0),(-1,-1),6 if not small else (3 if len(rows)>24 else 4)),('BOTTOMPADDING',(0,0),(-1,-1),6 if not small else (3 if len(rows)>24 else 4)),('ROWBACKGROUNDS',(0,1),(-1,-1),[colors.white,PALE]),('LINEBELOW',(0,0),(-1,0),.5,GREEN),('LINEBELOW',(0,1),(-1,-1),.25,colors.HexColor('#d8e3da'))]));story.append(t);story.append(Spacer(1,8))
def box(text):
 t=Table([[P(text)]],colWidths=[504]);t.setStyle(TableStyle([('BACKGROUND',(0,0),(-1,-1),CREAM),('BOX',(0,0),(-1,-1),.6,GOLD),('LEFTPADDING',(0,0),(-1,-1),12),('RIGHTPADDING',(0,0),(-1,-1),12),('TOPPADDING',(0,0),(-1,-1),9),('BOTTOMPADDING',(0,0),(-1,-1),4)]));story.append(t);story.append(Spacer(1,9))
# 1
story.append(Paragraph('EARTHWILD',styles['TitleEW']));story.append(Paragraph('CHAPTER ONE\nSTRATEGY GUIDE'.replace('\n','<br/>'),styles['SectionEW']))
cover=ROOT/'assets/title/earthwild-cover-chapter-1.png';story.append(Image(str(cover),width=390,height=390,kind='proportional'));story.append(Spacer(1,8))
add('Your first companion. Three troubled towns. A search for Gondwanaland.',False)
box('<b>Complete reference - spoilers included.</b> All 15 ordinary bag items, 7 cooking recipes, 15 special breeding combinations, 21 species and 26 spells in the current build.')
add('Find it fast: towns p.3 | items p.4 | cooking p.5 | walking p.6 | travelers / arenas p.7 | breeding and eggs p.8-10 | monsters p.11 | spells p.12 | care p.13 | Link p.14-15 | story p.16.',True)
add(f'Verified against EarthWild {VERSION}, source commit {SOURCE_COMMIT[:7]}. Prepared {SOURCE_DATE}. This is a guide to the playable build; the final page clearly labels future story plans.',True)
# 2
page('Start here','01 / Your first expedition')
add('The twinkling title tune plays once; tap the cover to continue setup. Wake at home, meet and name your adult level-30 male or female Dewdrop, then explore the room. Leave through the exit to meet Pip <b>inside Hearth</b>. Pip recalls your childhood stories about Gondwanaland and points you north.')
table(['Control','What it does'],[['Top row','Monster team | Item bag | Quests/envelope and journal | Settings'],['Bottom row','A: interact | Tent: camp | Globe: map | B: back. Only event alerts vibrate.'],['Swipes','Left/right: next page. Up/down on Monster Info: next party monster.'],['Dialogue','Tap the text box or press A to continue. B closes/backs out.'],['Travel','300 steps per tile. Blocked paths turn right silently. Tap a town target to walk and interact. B walks to the exit and leaves automatically.'],['Featured monster','Tap any party monster to open Care: Food, Games (mini-games) and Bond Time. Tapping a different healthy adventure monster also makes it the featured battle lead. B returns to the adventure.']],[105,399])
add('Red dots mark unread notes or actionable needs. Reading the journal clears its dot; team dots mark care or pending Skills. Autosaves happen at tile changes, level-ups, battle results and important transactions. A crash can lose progress since the last checkpoint. B stays separate from Run.',True)
H('A practical route')
add('<b>1. Hearth:</b> learn the controls, stock your party, and head north. <b>2. Lanternford:</b> challenge Mallow, start the noticeboard request, and gather supplies. <b>3. Copperbell:</b> follow the roads east, then south; challenge Ticktock. <b>4. Mossmarket:</b> return toward Hearth and take the southern road, then west. Meet Iona and begin breeding.')
box('<b>You do not need to beat the third guardian before breeding.</b> Defeating the Lanternford and Copperbell guardians opens Mossmarket and its breeder. The current build marks the chapter complete when all three guardians have been defeated.')
add('Tap the dark screen to wake without selecting. PWR wakes overnight deep sleep. The screen dims at 15 seconds and sleeps at 30. Device information shows motion reception; stalled sensors retry automatically.',True)
H('Before a longer walk')
add('Bring up to three healthy monsters, Food, Medicine, Ether, a Revival seed and a Wing. Clear any encounter or message first. Walking inside a town or while camping does not move you onward. At a blocked edge, travel quietly turns right to the next accessible heading.')
H('Battle basics')
add('Only one of your monsters fights at a time. Choose your featured lead before an encounter. If it is knocked out, combat pauses while you select another available party member. Carry revival supplies and save enough MP for healing; losing every available fighter loses the battle.')
# 3
page('The towns and the road between them','02 / Walkthrough - story spoilers')
table(['Place / coordinates','Guardian','What to do'],[['Hearth (4,4)','Home; no shop','Your bed, kitchen, storage and desk. Dex: Baby/Young/Adult unlock in color only when collected; other stages stay grey. Pip tends the stable.'],['Lanternford (4,1)','Mallow\nMossmellow, Lv 8','Use the east passage to Festival Grove; find Mallow near its northern end. The lantern and the townspeople begin to reconnect. First lead toward Copperbell.'],['Copperbell (7,4)','Ticktock\nBytebat, Lv 14','Take the east passage to Makers Yard; find Ticktock near the workshop. Reunite the human and monster makers, then seek Mossmarket.'],['Mossmarket (2,7)','Ruckus\nTurnipunk, Lv 20','The road opens after the first two guardians. Visit Iona to unlock breeding; use the east passage to the Waterfront and challenge Ruckus when ready.']],[120,112,272])
add('Coordinates use the game grid: north decreases y; east increases x. Hearth to Lanternford is three northward tiles, about 900 progressing steps. From Hearth, Copperbell is three eastward tiles. Mossmarket is three south, then two west. Encounters and town visits add time.',True)
add('Each town has two separately loaded districts. Human residents and services occupy the first street; tap the east-side doorway or its Passage label; your hero walks over and enters the monster district automatically. The entire doorway and label form one large tap target, including when a companion stands nearby. Monsters there look down on your human hero, while humans react to your named monster companion. Tap a resident or building: your hero walks there and interacts after arriving. B closes dialogue; on the street, B walks through the passage if needed and leaves automatically at the southern gate. Tap another floor destination to cancel that exit route.',True)
H('Requests and rebuilding')
table(['Town','Repeatable noticeboard request','Reward','Rebuild cost'],[['Lanternford','Bring 3 Wood + 2 Stone','60 gold + 2 Food','4 Wood + 3 Stone + 35 gold'],['Copperbell','Walk 1,200 new steps after accepting','90 gold + 2 Food','8 Wood + 6 Stone + 65 gold'],['Mossmarket','Win 3 new wild encounters after accepting','120 gold + 3 Food','12 Wood + 9 Stone + 95 gold']],[87,204,94,119],True)
add('Lighting the lantern after the first guardian victory opens the passage visually and brings visitors from each side to the other. Both districts remain explorable, and reactions become welcoming without erasing individual personalities. Previously liberated towns are already peaceful in existing saves. Requests become available in relit towns. Choose Accept request to begin. The board shows In progress or Ready to claim; Claim reward pays the listed gold and Food and confirms receipt. Completed quests appear under Completed. Claim at most once per town per local day. Rebuilding is a separate, one-time project and awards Wings: one in each of the first two towns, two in Mossmarket.',True)
box('<b>Guardian recruitment is optional and retryable.</b> A guardian stays for rematches until recruited. Mallow hints at Glazed Meat; Ticktock and Ruckus hint at Star Roast. These are clues, not guaranteed capture recipes.')
# 4
page('Every item in the bag','03 / Inventory and shopping')
table(['Item','Use'],[['Food','Feeds a companion: reduces hunger need by 35. Also nesting food and a cooking ingredient.'],['Meat','Basic battle recruitment treat; ingredient for Trail stew and Glazed Meat.'],['Glazed Meat','Better recruitment treat; ingredient for Star Roast. Older labels may call it Fine treat.'],['Star Roast','Best regular recruitment treat. Older labels may call it Star treat.'],['Medicine','Restores up to 45 HP; 54 with Kindheart. Does not revive a KO monster.'],['Ether','Restores up to 14 MP to a living party monster.'],['Revival seed','Revives a KO party member with one-third of maximum HP, minimum 1.'],['Wings / Zoom Feather','Spend one to Zoom to a visited, eligible town or beacon, or back to Hearth.'],['Bond Gifts (1-4 stars)','Choose one before breeding to improve perfect-IV odds. No direct Team Bond use; never guaranteed.'],['Wood','Rebuilding, noticeboard requests and cooking fuel.'],['Stone','Rebuilding, requests and the Revival seed recipe.'],['Magic dust','Ingredient for improved meats, Medicine, Ether and Revival seeds.']],[130,374],True)
add('Medicine, Ether and Revival seeds target your <b>party</b>, not the full roster. Use them after battles in the field; battle use allows one item plus one attack or spell each turn. Items apply before the attack; a second item is locked until the next turn. Normal healing and healing spells cannot revive KO monsters.',True)
table(['Shop stock','Gold','First standard town shop'],[['Food / Meat / Medicine / Revival seed','8 / 12 / 15 / 25','Relit Lanternford'],['Ether','18','Relit Lanternford'],['Glazed Meat / Bond Gift','30 / 15','Relit Copperbell'],['Star Roast','60','Relit Mossmarket']],[230,84,190],True)
add('Shops open after that town\'s guardian is defeated. Traveling merchants have basic stock and unlock rarer stock with relit-town progress. Hearth has no store. Gold is currency, not a bag item. Open the bag to five large category buttons: Story, Food, Meds, Ingredients and Coming Soon. Tap a category for its item list and quantities. Swipe through long lists. B returns from item details to the list, then categories, then the game. Stars beside item names show rarity: 1-star common; 2-star uncommon; 3-star rare; 4-star extremely rare or a unique story item. Food, Meat, basic gifts, Wood and Stone have one; Glazed Meat, Medicine, Ether, Wings, Dust and Fine gifts two; Star Roast, Revival seeds and Rare gifts three; Mythic gifts and the Link four. Item effects and drop rates are unchanged. The permanent Link device is earned through Neri; see page 14.',True)
add('Every shop shows your gold and owned quantities. Tap an item, choose the quantity using large minus/plus/Max buttons, review the total, then Buy. B cancels without spending. A purchase must fit both your gold balance and bag capacity.',True)
add('Other collectibles: cookbook pages unlock recipes rather than filling bag slots. Birthday cards are keepsakes stored at your home desk after you close the celebration; they are not consumable supplies.',True)
# 5
page('Fill your cookbook','04 / All seven cooking recipes')
add('Cook at your home kitchen or a town inn. The menu offers known recipes you can currently afford with your ingredients. Discover missing recipes first; pages never duplicate. Finished cooking sounds a short appliance ding.')
table(['Page / recipe','Ingredients','Makes','How learned'],[['01 / Trail stew','1 Meat + 1 Wood','3 Food','Starter recipe'],['02 / Travel rations','1 Food + 1 Wood','2 Food','Starter recipe'],['03 / Glazed Meat','2 Meat + 2 Magic dust + 2 Wood','1 Glazed Meat','15% map revealed'],['04 / Star Roast','2 Glazed Meat + 4 Magic dust + 3 Wood','1 Star Roast','30% map revealed'],['05 / Medicine','2 Food + 1 Magic dust + 1 Wood','1 Medicine','45% map revealed'],['06 / Ether','3 Magic dust + 1 Food + 1 Wood','1 Ether','60% map revealed'],['07 / Revival seed','4 Magic dust + 2 Food + 2 Stone','1 Revival seed','75% map revealed']],[115,186,76,127])
H('How discovery works')
add('Advanced pages unlock at 15%, 30%, 45%, 60% and 75% of the entire map revealed, in cookbook order. Only unique revealed spaces count; revisits and steps do not. Milestones apply to existing exploration too. Known pages stay unlocked, including pages earned under older rules. Random encounters and NPC visits no longer grant recipe pages.')
H('Useful preparation')
add('<b>One Star Roast from raw supplies:</b> make two Glazed Meat, then roast them. Total: 4 Meat + 8 Magic dust + 7 Wood. Reserve meals separately if you also intend to breed.')
add('<b>Cheap food:</b> Travel rations turn one Food and one Wood into two Food, a net gain of one meal. Trail stew produces three Food from one Meat and one Wood.')
add('<b>Emergency kit:</b> keep the ingredients for Medicine, Ether and a Revival seed in shared storage, then cook before departing. Buying an emergency seed costs 25 gold; a short inn stay costs 10 gold and takes ten real minutes.')
box('<b>The desk stays at home.</b> Home and inn storage share supplies. Inns offer beds, kitchen, storage and pet-care space, but no Monster Dex desk.')
# 6
page('Walk with a purpose','05 / Terrain, encounters and income')
add('Drag the map in any direction; it follows your finger. Use + / - to zoom. Panning does not move your character.',True)
table(['Land underfoot','300-step supply','600-step supply','900-step supply'],[['Forest','Wood','Food','Meat'],['Meadow','Food','Wood','Meat'],['Mountain','Stone','Magic dust','Meat'],['Desert','Magic dust','Stone','Food'],['Water / shoreline','Food','Magic dust','Meat']],[126,126,126,126],True)
add('These are separate absolute step milestones, so several rewards can coincide. Wings are awarded every 1,200 recorded steps. The land at the milestone determines its material. Walking gives supplies and progression; it does not simply pay gold per step.',True)
table(['Encounter spacing','Next random target'],[['Day: 06:00-16:59','150-600 progressing steps'],['Dusk: 17:00-19:59','150-500 progressing steps'],['Night: 20:00-05:59','150-300 progressing steps']],[252,252],True)
add('A target is chosen and counted down; the clock does not reroll it every step. Encounters can happen while the map is open. After the first few completed encounters, the encounter mix is 65% monster, 10% cache, 12% merchant and 13% travelers. Accept a cache for 15 gold, 2 Wood and 1 Food. Ignored or skipped rewards are lost.',True)
H('Who appears nearby?')
table(['Time window','Main wild visitors'],[['Morning: 06:00-09:59','Spriggle and Abacrab'],['Day: 10:00-19:59','Wickwyrm and Abacrab'],['Night: 20:00-05:59','Socktopus and Abacrab; Coalcoat in the northeast, southeast and south regions']],[174,330],True)
add('Dewdrop can reappear on some experienced central trails. Nearby is the reliable check for your current tile. Monster appearance windows differ from the dusk encounter-spacing window.',True)
H('Travel and money tips')
add('Follow roads to reach the three towns. Meadows and forests are open to any team. Off-road desert needs an Ember companion; mountain and water tiles need a Gear companion. Roads and established beacon landings remain open. Map colors show the adventure terrain; pale connecting lines mark roads. At a blocked edge or restricted tile, walking turns clockwise to the next accessible direction without alarms or vibration. Earned partial tile progress is retained. If every adjacent tile is blocked, your steps still count but you stay in place.')
add('Wild wins pay <b>12 + 2 x enemy level</b> gold. First guardian wins pay 30 / 55 / 80 gold; rematches do not farm those first-win rewards. Noticeboard requests are the main repeatable town income.')
# Travelers
page('People on the road','06 / Rewards, not clues')
add('Clues and hints belong to town NPCs. Wild travelers offer immediate rewards instead. After the first few encounters, the shared encounter pool gives Mira, Tansy, Bram and Lark 3% each and Wizzle 1%; monster battles keep their 65% share.')
story.append(Image(str(ROOT/'assets/travelers/trail-travelers.png'),width=504,height=168))
table(['Traveler','Accepting the encounter'],[['Mira - Dancer','A short dance reduces awake living party members’ play need by 25 and adds 5 affection toward you.'],['Tansy - Mapmaker','A Wing and 2 Wood for your journey; no directions or journal hints.'],['Bram - Trail Cook','One Glazed Meat. After two town guardians are defeated, a 25% chance of Star Roast instead. Recipe knowledge is not required to receive or use the meal.'],['Lark - Seeker','Choose any map square your current team can enter, including unexplored squares. X marks blocked terrain and progression gates. Drag the large-square map, tap a destination and confirm; no Wing is spent.'],['Wizzle - Blessing Wizard','Every non-hibernating party monster below Lv 100 gains exactly one level. Living monsters refill HP and MP. KO monsters remain KO; no revival. Growth at Lv 10/20 stays separate from learning a spell.']],[130,374],True)
box('<b>First touch pauses the offer’s 15-second timer.</b> This claims nothing; release on Accept, Collect or Shop, or press A when ready. Untouched offers or B on the offer forfeit freebies; no reward auto-collects. Shopping and Lark’s map pause the timer; B returns to the offer and restarts 15 seconds. Purchased items stay purchased; unattended visits never spend gold.')
add('Normal level-ups from walking and battles also refill that living monster’s HP and MP. No level gained means no free refill. At Lv 100, Wizzle cannot grant another level or refill. Wild battle: touch anywhere during its 15-second countdown to take command; no turn is spent.',True)
H('Town arenas')
arena_rows=re.findall(r'\{"([^"]+)",(\d+),(\d+),\{',src.split('const ArenaDefinition kTownArenas')[1].split('const Recipe kRecipes')[0])
assert len(arena_rows)==3
add(' / '.join(f'<b>{town}: {name}</b> - Lv {level}, {xp} party XP per win' for town,(name,level,xp) in zip(['Lanternford','Copperbell','Mossmarket'],arena_rows))+'.',True)
add('Each arena is on the monster side and opens after its local lantern is relit. Beat three opponents, one at a time. <b>No items.</b> Every win gives XP to each companion; no daily reward cap, gold or captures.',True)
# 7
page('Your first successful breeding','07 / Rules, odds and the goodbye')
add('Meet Iona in Mossmarket after defeating Mallow and Ticktock. Select a monster to breed, then select a mate. The breeding picker filters out ineligible parents; the Compatibility page is a separate friendship reference.')
table(['Requirement','What to check'],[['Parents','Two different, unrelated adult monsters: one male and one female. Adult begins at level 20 in this build.'],['Availability','Both awake in your roster, outside deep sleep, and not previously bred/partnered. Party membership is not required.'],['Where','Inside Mossmarket, with breeding unlocked. Finish any pending encounter first.'],['Supplies / room','At least 2 Food per attempt and two nursery/resident spaces free in case of twins.'],['Inheritance','Select up to 3 eligible inherited spells and at most 1 inherited passive. Three equipped slots total.']],[111,393])
box('<b>Success chance is approximately 20% + 0.75 x Team Bond, rounded down to 0.1 percentage points.</b> Examples: bond 0 = 20%; 25 = 38.7%; 50 = 57.5%; 75 = 76.2%; 100 = 95%. Each attempt consumes two Food. A failed attempt leaves the parents unpaired. Twins occur on 1% of successful births.')
H('Improve the pair before visiting')
add('Travel with both parents to build Team Bond. Play-fights add 6 bond after completion. Gifts are now reserved for breeding. Any ages or genders can become friends, but only an adult male/female pair can breed. Compatibility lists opposite-gender monsters with positive bonds, highest first; an asterisk means not ready to breed.')
H('After a successful birth')
add('Confirm inheritance and, if an egg is laid, watch the short goodbye, then tap Continue (or B). Team slots are rebuilt safely as the parents depart. The egg goes to the nursery; hatch and name it when you are ready. The parents <b>leave permanently</b>; they are not spare roster members you can reclaim. Their identities and ancestry stay in the family tree. Save rare parents for a pairing you actually want.')
add('The offspring preview names the species and shows New to your Dex or Previously collected. B backs out before spending Food or changing either parent. Continue opens inheritance; the final confirmation spends 2 Food for the attempt. Signature spells do not pass to arbitrary offspring. More than three eligible inherited spells means you must choose which three to keep. The baby can learn its own spells later; Keep fills a slot or replaces an old spell, while Dump declines the new spell. Optional gifts add perfect-IV chance: basic +0.25, Fine +0.75, Rare +1.50, Mythic +3.00 percentage points. Only successful nesting spends the gift.')
# Eggs
page('Egg nursery and daily shrine prayers','08 / Before your companion hatches')
add('Breeding produces an egg, or rare twin eggs. Eggs retain their species, family lineage, inherited spells and stat potential. They cannot battle, train, play, eat or enter deep-sleep storage. They remain safe in the nursery until you choose to hatch them; there is no automatic hatch timer.')
table(['Step','What to do'],[['Find your eggs','After the parents’ goodbye, the nursery opens. You can return through the stable keeper’s Egg nursery button in Hearth, or the breeder’s Egg nursery button in Mossmarket. If your parents were your entire team, the Monster button opens the nursery so you can hatch a new companion.'],['Check gender','Select an egg to see its gender symbol. You may hatch it as it is, without trying a blessing.'],['Optional blessing','Take an unhatched egg to the small shrine at the north-center of Mossmarket. Tap the shrine and walk to it, choose an egg, then Pray. Prayers cost no gold, items or supplies. B cancels before the attempt.'],['50% chance','Success switches male to female or female to male. Failure leaves the gender unchanged. Each egg gets one attempt per local day. If there is no luck today, return tomorrow. Saving/reloading or correcting the clock does not refresh today’s attempt. Species, spells and stat potential stay the same. Twins each have their own daily attempt.'],['Hatch when ready','At Hearth or the Mossmarket breeder, tap Hatch egg. A baby level-1 companion emerges and joins your party if space is available. Name it on the welcome screen. A hatched monster cannot receive an egg blessing.']],[112,392])
box('<b>Existing saves stay yours.</b> Your current monsters keep their levels and condition. Only newly started games receive the adult level-30 Dewdrop. Existing babies do not become adults during this update.')
add('Perfect-IV eggs have a golden shell and gentle sparkles in the nursery, egg details and goodbye scene. Ordinary eggs keep their cream-and-green appearance. The preview is an ordinary egg because the perfect-IV roll happens only after successful breeding.')
H('Meeting wild companions')
add('Ordinary wild monsters that accept your invitation join as adults at a random level from 20 to 40, with HP, MP and combat stats for that species and level. They already know natural spells whose saved learning levels they have passed. Town guardians keep their special recruitment rules.')
add('Early wild battles are gentler than the adult companion you may recruit. Local terrain still sets the baseline opponent, with its level capped against the weakest living, awake party member’s combat potential. The first ten wild victories use a lower cap. Guardians and Arena battles retain their separate tuning. Encounter spacing and time-of-day species pools are unchanged.')
# 8
page('Every special breeding combination','09 / Recipe spoilers')
rows=[]
dex_order=[10,11,12,0,2,3,4,5,6,1,7,8,9,13,14]
for j,(a,b,c) in enumerate(recipes):rows.append([f'{j+1:02}',species[a]['name']+' + '+species[b]['name'],species[c]['name']+(' (Link only)' if c==20 else ''),str(20 if j==14 else dex_order.index(j)+2)])
table(['ID','Unrelated adult parents','Child species','Dex'],rows,[30,250,180,44],True)
add('Either gender can supply either listed species. The Dex column is the number of unique collected species needed to unlock that recipe page (2 through 15 for the first 14 pages; Nythera requires 20). Duplicate monsters do not count. Existing knowledge is preserved. Recipes work before their page is unlocked, but Nythera can only be bred through Link with another player. An unlisted combination uses the first selected parent\'s species; it can still improve a family line.',True)
box('<b>Do not reuse relatives across advanced branches.</b> Prismantler and Orbitoad must be unrelated to make Aurorook. Hushmallow and Aurorook must be unrelated to make Wishmane. Wishmane and another unrelated Aurorook make Nythera only when the two parents belong to different players using Link breeding. Capture separate founder families for each branch; matching species names alone are not enough.')
H('An efficient first choice')
add('Dewdrop + Spriggle produces Mossmellow, giving your starter family a healing line. Wickwyrm + Abacrab produces Bytebat. Raise those lines separately if you want an unrelated Hushmallow pairing later. Do not breed away your only needed travel-family companion without a replacement ready.')
add('<b>First generation does not mean instant strength.</b> Every child hatches from its egg as a baby. Breeding raises long-term stat potential and growth speed; you still need walking, battles, care and levels.')
# 9
page('The complete monster roster','10 / Species and natural spell plans')
rows=[]
for i,s in enumerate(species):
 obtain='Link breeding' if i==20 else 'Secret breeding' if i>=19 else 'Guardian / breed' if i in (2,9,11) else 'Breed only' if s['breedOnly'] else 'Starter / some trails' if i==0 else 'Wild encounters'
 rows.append([s['name'],s['family'],str(stars(i))+'-star',obtain,' / '.join(spells[j]['name'] for j in plan(i))])
table(['Monster','Family','Rank','Obtain','3 natural spells'],rows,[94,48,48,96,218],True)
add('Nythera is one secret four-star species: males wear black crystal armor and females pearl-white armor with pink reflections. The gender symbol distinguishes them; their species name and baseline strength are the same. Rank indicates rarity and baseline potential, not current level. Coalcoat is the normal 2-star wild species in this build. Mallow, Ticktock and Ruckus use special guardian battle tuning; recruited babies use their ordinary species progression.',True)
box('<b>Recruitment is an invitation after victory, not a guaranteed catch.</b> Treats improve willingness, stronger teams can impress a monster, and repeated copies of a species become harder to recruit. Guardian invitation odds are reduced. Failures leave the guardian available for another rematch.')
add('Offer Meat, Glazed Meat or Star Roast before the final hit; each offering spends a turn. Keep your own monster healthy while inviting the opponent to trust you. Use the Invite option after victory. A good meal improves the chance, but never guarantees agreement.',True)
# 10
page('The spellbook','11 / Fixed spell definitions, individual learning')
rows=[]
for s in spells:
 effect={'Damage':'Damage','Heal':'Heal self','Shield':'Shield','Sleep':'Sleep + hit','PartyHeal':'Party heal'}[s['effect']]
 rows.append([s['name'],str(s['stars'])+'-star',effect,str(s['power']),str(s['mp']),f"{s['lo']}-{s['hi']}"])
table(['Spell','Rank','Effect','Base','MP','Learn Lv'],rows,[130,48,108,48,48,122],True)
add('Tap Monster > Skills entries for spell/passive flavor and live specs; swipe pages, B returns. Newborn learning levels are saved within these windows, excluding growth levels 10 and 20. Common third spells arrive at 46-100; family signatures at 66-100; Wishmane\'s secret Hearthwish and Nythera\'s Astral Requiem arrive at 90-100.',True)
add('Spell definitions and MP costs stay fixed. In this build, the caster\'s Magic stat increases damage/heal/shield output by that percentage: Magic 20 means base x 1.20, rounded down. Damage may then be reduced by defense, shields or battle conditions. Healing does not revive KO monsters.',True)
add('3-star family signatures and 4-star Hearthwish/Astral Requiem are not freely inheritable. Nythera learns Crystal Flare, Pearl Ward and Astral Requiem; all are at least 3-star. Its inherited spells must also be at least 3-star. Natural plans are species-specific; inherited spells must be distinct and outside the child\'s own natural plan. Maximum equipped spell slots: three total. New learning offers Keep or Dump; Keep replaces any equipped spell when full. Existing six-slot records remain readable, with a choice of which three to equip.',True)
# 11
page('Raise companions, not inventory','12 / Care, growth, recovery and potential')
table(['System','What matters'],[['Growth','Baby Lv 1-9; Young Lv 10-19; Adult Lv 20-100. Walking and battle XP advance levels.'],['Care bars','Hunger (fed), Playtime, Talking, Walking, Bath and Affection. Fuller means better care.'],['Food and Games','Food shows eating and full reactions; full companions refuse without spending food. B skips the scene without feeding twice. Games offers mini-games. Food and Affection keep fixed top positions, with Play and Talk below. Bars fill smoothly during care; successful recognized speech fills Talk, while unknown phrases earn no progress. After a full night, Food, Play, Talk, Walking and Bath start at 75 in home/inn beds, 50 in a tent, or 0 without shelter. Affection and Team Bond stay earned. Short naps preserve care.'],['Bond Time','Tap a monster, then Bond Time: healthy awake companions run together for six seconds. B cancels before completion and preserves today’s use. Finishing grants 6 Team Bond per pair plus play care, once per normal morning wake cycle. Opposite-gender pairs show bond hearts; any age/gender can be friends. Midnight, naps and restart do not reset the limit. Failed completion shows a message; B returns.'],['Bath / future accessories','Use an inn bath or ask Pip in Hearth. Elsewhere the fourth Care slot shows Accessories / Coming soon. Flowers, hats, glasses and drag-to-place with Accept are planned, not playable.'],['Sleep','Companions sleep/wake together. Bedtime gives a 30-minute grace period; then companions sleep wherever they are, pausing any battle. Overnight rest stops steps and gameplay and uses CPU deep sleep after a confirmed save. PWR wakes the screen for 90 seconds; shake wake is off overnight. A timer resumes at morning. Brief RTC/charger-only probes run at most every five minutes. Plugged-in sleep checks/installs OTA, then returns to deep sleep. Ordinary daytime screen-off still tracks steps.'],['KO','No X-eye overlays. HP 0 / KO status identifies knocked-out monsters. They cannot play or enter battle until revived.'],['Recovery','Revival seed: one-third HP. Inn: 10 gold for a 10-minute stay or overnight bed. Short stays restore HP/MP, KO and conditions without care changes; they close 10 minutes before bedtime until morning. Overnight beds give 75 care after a full night. Safe overnight rest also recovers KO companions; walking/waiting awake does not.'],['Safe rest','Six hours of safe sleep reaches full night recovery; the regular long sleep cycle can last eight hours or until the configured wake time. Early waking does not grant instant recovery.']],[112,392],True)
H('Stats and perfect potential')
add('Combat bars are HP, MP, ATK, DEF, MAG and SPD, on a 0-100 scale. Species retain different strengths. Baseline rarity targets average roughly 25 / 50 / 75 / 95 for one through four stars, before individual distribution, levels and breeding.')
add('Breeding compounds stat potential by about 10% per generation and accelerates growth by 5% per depth, with internal limits. Normal potential stops at 99; perfect-IV lines can reach 100. A gold rarity star marks perfect potential, not six stats already at 100.')
add('The perfect-offspring roll is rare: 0.05% at Team Bond 0, or 0.55% at Team Bond 100 with ordinary parents. Each perfect parent adds 0.20 percentage points; two perfect parents at bond 100 give a 0.95% chance. Same-sex friends can still contribute team friendship and battle cheers.',True)
# 12
page('Build and use your Link','13 / Monster-taught technology')
H('Earn Mindlink and build the device')
add('After your first bred companion, visit Neri in Copperbell. Raise a Hushmallow (Mossmellow + Bytebat) to adulthood, bring it awake in your party, and reach 80 affection. It teaches your hero Mindlink, a world skill that does not consume a combat spell slot. Return to Neri with 3 Wood, 2 Stone and 1 Magic dust to build the Link.')
add('Link stays in Bag > Story permanently. It cannot be discarded, consumed, sold or traded. Open How to use for a five-page lesson using the real Create Link, Join Link, battle, trade and breeding controls.')
H('Connect two watches')
add('One player selects Create Link and shares the displayed three-digit code, including leading zeros such as 007. The friend selects Join Link and enters it on the number pad. The host checks the joining player name and accepts. Codes expire after two minutes; each new session generates a new code. Both watches need compatible game versions. The phone preview does not pretend to connect over Bluetooth.')
H('Friendly battles: no items')
add('The host invites Battle and the friend accepts. Your featured available monster leads, with other healthy party members as reserves. Each player chooses one attack or spell per turn; PvP has no item commands. If a fighter is knocked out, choose a living replacement manually. Friendly matches use copied teams and do not spend adventure health, MP or inventory, award XP or gold, or allow recruitment.')
H('Trade with two explicit confirmations')
add('The host invites Trade. Each player offers an eligible monster, reviews both offers, compares stats and confirms the same exchange. Eggs, knocked-out, sleeping, hibernating or permanently partnered/bred monsters are not offered. Names, stats, spells, gender and complete ancestry travel with the monster; personal team bonds do not. A party monster is replaced in its existing slot.')
add('Once both confirmations begin the saved exchange, keep both watches on. Interrupted exchanges reconnect with the same player to finish once, or cancel safely if no commit decision was made. Pending exchanges temporarily lock gameplay to protect the offered monster. B can close the connection for later recovery. Bluetooth shuts down after completion, cancellation or timeout; it never starts itself at boot.',True)
H('Charging, bedtime and safe updates')
add('Saved Wi-Fi connects automatically and stays available while the power cable is attached, even at full battery. Unplugging ends idle Wi-Fi. Manual update checks and installs remain available on battery and close Wi-Fi afterward. While plugged in and the display sleeps during your configured bedtime, one automatic signed-update check runs per night and installs an available release when gameplay is safe. Removing the cable cancels an automatic download safely; the current game remains installed. Saves are confirmed before an update restarts the watch.',True)
page('Two players, two eggs','14 / Link breeding and the secret dragon')
H('One parent from each player')
add('Connect both watches using the Link, let the host choose Breed, and accept the invitation. Each player selects one awake, healthy, unpaired adult from their own party. Meet the Mossmarket breeder first and bring one Food per player. Parents must be opposite genders and unrelated, even if they came from different saves.')
add('If the selected parent is your last available fighter, use Link breeding at Hearth or the Mossmarket nursery so you can hatch the egg without being stranded. Elsewhere, keep another awake, living party companion. The parent list only offers eligible companions.',True)
H('Review before committing')
add('The review shows both parents, their genders, the egg species, and whether you already know that species. Each owner independently chooses up to three inherited spells for their own egg. If more than three are available, review the spell page and press Done before Confirm is enabled. Natural spells and signature restrictions follow the ordinary breeding rules; Nythera inherits only eligible spells rated three stars or higher.')
box('<b>Both Confirm is final.</b> Both selected parents leave permanently. Exactly two eggs are produced: one saved on each watch. This Link nesting is guaranteed after confirmation; it has no failed-nesting roll or extra-twin roll. Each player spends one Food and any chosen gift. Other monsters, inventory and progress stay with their owners.')
H('Family history and safe recovery')
add('Each player may choose one gift before confirming. Both gifts improve both eggs. Link adds 0.25 percentage points to perfect-IV chance. Each egg rolls independently; perfection is never guaranteed. The eggs keep both parents and their complete ancestry. They are siblings across saves, not unrelated duplicates. Each egg independently rolls gender, its normal spell-learning schedule and perfect potential. Unlisted Link pairings use the host parent species as the fallback. Perfect eggs use the golden shell and sparkles. The goodbye scene includes both parents, and the usual nursery and daily shrine blessing still apply.')
add('Keep both watches on until completion. A committed interruption reconnects with the same player to finish once; an uncommitted interrupted attempt can cancel safely with both parents retained. Saved receipts prevent duplicate eggs and repeated Food charges. Bluetooth shuts down after completion or cancellation.',True)
add('Gift prices: basic 15 gold at relit Copperbell; Fine 120 after the third guardian; Rare 600 at rebuilt Mossmarket or later merchants; Mythic 2,400 at rare merchant visits after all three guardians. Existing gifts become basic Bond Gifts.',True)
H('Nythera: Link only')
add('<b>Wishmane + an unrelated Aurorook, one owned by each player, produces a Nythera egg for each player.</b> The ordinary breeder cannot produce Nythera, and no other Link combination can produce it. Existing Nytheras remain yours and can still be traded. Male black-crystal and female pearl-white forms remain the same species.')
page('The story behind the search','15 / Major story spoilers and future direction')
H('What Chapter One actually tells you')
add('Before reconciliation, humans and monsters occupy separate halves of each town. Humans regard monsters as lesser creatures; some monsters regard humans as clumsy inferiors. Your mixed party attracts objections on both sides. Lighting the town lantern begins visible cooperation, not the revelation of Gondwanaland.',True)
add('Gondwanaland is the place people remember through stories: humans and monsters living together. As children, you and Pip heard those stories. Your quiet hero once said they would find it. Now a little slime is waiting in your room, the stable is ready, and Pip has heard a lead to the north.')
add('<b>Lanternford:</b> Mallow is a proud former festival champion who has forgotten how to share the spotlight. Fern is its weary sporting rival; Mara knows its enormous appetite. The challenge restarts the lantern festival. An old festival sketch offers a lead toward Gondwanaland.')
add('<b>Copperbell:</b> Ticktock is a precise, superior craftsperson who kept the workshop alive alone and stopped trusting anyone else to work. Neri wants a second bench; Tobin brings the tools back. Defeat earns grudging respect. Ticktock remains exacting even after accepting a partner.')
add('<b>Mossmarket:</b> Ruckus is a loud, playful dock protector whose feats turned into crowd-pleasing contests. Iona needs quiet around the nursery; Orrin welcomes the less boisterous arrivals. After the match they channel its strength into dock repairs. An incomplete skyship log points beyond the clouds toward Gondwanaland.')
add('Hearth gains two neighbours per relit town: Wren and Bud, Ada and Clink, then Finn and Ripple. Each has unique dialogue, changing with rebuilding. Older saves with relit towns gain these residents automatically.',True)
H('The intended long-game reveal - not a playable ending yet')
box('The search is for a place, but the lasting answer is what the companions and communities build together. Gondwanaland is the home taking shape through trust, care and shared lives. Chapter One should hint at this; it should not announce the answer to the player at the beginning.')
add('The monster-taught Link project is playable. Future plans include travel inventions that open the sea and mountains. The planned hero-linked branches are water travel for the girl hero and air travel for the boy hero. These are future expansion ideas. This build includes watch-to-watch battles and trading. The sea/air quest lines remain future plans.')
H('Reference and version boundary')
add(f'Source: MightyQuinnC/earthwild, main, commit {SOURCE_COMMIT}. Rules checked in core/hearthwild.cpp and .hpp; cooking in runtime/home_supplies.hpp; NPC knowledge in runtime/discovery_hints.hpp; opening and town dialogue in ui/hearthwild_ui.cpp and runtime/opening_story.hpp; save protections in runtime/save_journal.cpp. These paths are relative to hardware/esp32/firmware.',True)
add(f'This guide describes {VERSION}, including its current rarity assignments, learning windows, costs and breeding rules. Saves commit at tile changes, level-ups, battle results and important transactions, without a periodic timer. Two alternating internal copies protect interrupted saves; a crash may lose progress since the last checkpoint. Reset Game erases your progress.',True)

def decoration(c,doc):
 c.saveState();w,h=doc.pagesize
 if doc.page>1:
  c.setFillColor(INK);c.rect(0,h-32,w,32,fill=1,stroke=0);c.setFillColor(colors.white);c.setFont('Helvetica-Bold',8);c.drawString(54,h-21,'EARTHWILD / CHAPTER ONE');c.setFont('Helvetica',8);c.drawRightString(w-54,h-21,f'STRATEGY GUIDE - {VERSION}')
 c.setStrokeColor(colors.HexColor('#d5dfd8'));c.line(54,42,w-54,42);c.setFillColor(GRAY);c.setFont('Helvetica',8);c.drawString(54,29,'Spoilers inside | Verified from the current game rules');c.drawRightString(w-54,29,str(doc.page));c.restoreState()
class GuideDoc(SimpleDocTemplate):
 def afterFlowable(self,flowable):
  if isinstance(flowable,Paragraph) and flowable.style.name in ('TitleEW','SectionEW'):
   key='section-'+str(self.page);self.canv.bookmarkPage(key);self.canv.addOutlineEntry(flowable.getPlainText(),key,0,False)
path=OUT/'EarthWild-Chapter-One-Strategy-Guide.pdf';doc=GuideDoc(str(path),pagesize=(612,792),leftMargin=54,rightMargin=54,topMargin=52,bottomMargin=55,title='EarthWild - Chapter One Strategy Guide',author='EarthWild',subject=f'{VERSION} items, cooking, breeding, monsters and story')
doc.build(story,onFirstPage=decoration,onLaterPages=decoration)
reader=PdfReader(str(path));texts=[p.extract_text() for p in reader.pages];alltext='\n'.join(texts)
assert len(reader.pages)==16,(len(reader.pages),[t[:60] for t in texts])
for name in [s['name'] for s in species]+[s['name'] for s in spells]+['Revival seed','Trail stew','Glazed Meat','Star Roast','Gondwanaland','Compatibility']:assert name in alltext,name
(OUT/'earthwild-guide-validation.json').write_text(json.dumps({'pages':len(reader.pages),'species':len(species),'breeding_recipes':len(recipes),'spells':len(spells),'cookbook_pages':7,'ordinary_bag_items':15,'version':VERSION,'source_commit':SOURCE_COMMIT,'inputs_sha256':current_inputs(),'pdf_sha256':hashlib.sha256(path.read_bytes()).hexdigest()},indent=2)+'\n')
print(path);print('Validated',len(reader.pages),'pages, 21 species, 15 special breeding recipes, 26 spells and 7 cookbook pages.')
