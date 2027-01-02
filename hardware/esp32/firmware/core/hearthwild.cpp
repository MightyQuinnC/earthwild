#include "legacy_v5.hpp"
#include "legacy_v4.hpp"
#include "chapter_two.hpp"
#include "slime_lineage.hpp"
#include "hearthwild.hpp"
#include "combat_rules.hpp"
#include "legacy_v1.hpp"
#include "legacy_v2.hpp"
#include "legacy_v3.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <limits>
#include <new>
#include <map>
#include <set>
#include <vector>
#ifdef ESP_PLATFORM
#include "esp_attr.h"
#define HW_BOOT_SCRATCH_ATTR EXT_RAM_BSS_ATTR
#else
#define HW_BOOT_SCRATCH_ATTR
#endif

namespace hearthwild {
// Species indices are persistent save identifiers: append, never reorder.
const Species kSpecies[kSpeciesCount] = {
 {"GR05","Dewdrop","A mint jelly slime with a warm heart.",Family::Grove,Spell::Pounce,1,0,64,18,17,13,11,13,440},
 {"GR01","Spriggle","A leaf-hooded field mouse.",Family::Grove,Spell::Gust,1,0,57,24,12,12,17,17,480},
 {"GR02","Mossmellow","A moss-fleece sheep with mushroom horns.",Family::Grove,Spell::Mend,2,0,68,28,10,15,18,9,390},
 {"GR03","Bellibloom","A flower whose round belly softly chimes.",Family::Grove,Spell::Mend,3,1,72,32,12,16,21,12,300},
 {"GR04","Bramblebuck","A woodland guardian with fern antlers.",Family::Grove,Spell::Shell,4,1,88,26,18,22,16,12,230},
 {"EM01","Wickwyrm","A candle dragon with a mischievous flame.",Family::Ember,Spell::Spark,1,0,55,28,11,11,21,15,400},
 {"EM02","Coalcoat","A soot cub with warm orange freckles.",Family::Ember,Spell::Pounce,2,0,66,18,21,13,10,15,360},
 {"EM03","Kilnram","A ceramic ram with a furnace belly.",Family::Ember,Spell::Shell,3,1,84,24,17,22,13,9,270},
 {"GE01","Abacrab","A brass crab counting on abacus legs.",Family::Gear,Spell::Shell,1,0,65,22,14,19,12,10,430},
 {"GE02","Bytebat","A keycap-fanged mechanical bat.",Family::Gear,Spell::Drowse,2,0,52,26,16,11,18,22,350},
 {"OD01","Socktopus","Eight mismatched socks and a cheeky grin.",Family::Odd,Spell::Drowse,1,0,59,25,14,12,17,17,470},
 {"OD02","Turnipunk","A rebellious root with a leafy mohawk.",Family::Odd,Spell::Pounce,2,0,69,18,22,13,10,14,350},
 {"OD03","Jellyjester","A wobbling jelly in a fruit-peel hat.",Family::Odd,Spell::Gust,3,1,70,29,15,14,20,19,290},
 {"HY01","Lanternoodle","A springy jelly dragon carrying a warm lantern core.",Family::Ember,Spell::Spark,3,1,70,30,16,14,23,18,270},
 {"HY02","Cogglefin","A goofy brass fish with counting-bead fins.",Family::Gear,Spell::Shell,3,1,79,26,16,22,16,13,270},
 {"HY03","Hushmallow","A soft dusk-winged cloud sheep.",Family::Odd,Spell::Mend,3,1,74,34,12,17,23,16,260},
 {"HY04","Prismantler","A luminous stag with stained-glass jelly antlers.",Family::Grove,Spell::Gust,4,1,87,34,20,21,25,20,220},
 {"HY05","Orbitoad","A moon-round toad juggling tiny pebble moons.",Family::Odd,Spell::Drowse,4,1,90,34,20,20,25,17,220},
 {"HY06","Aurorook","An aurora-feathered guardian with a kindly glowing crown.",Family::Ember,Spell::Spark,5,1,98,38,23,23,29,22,180},
 {"HY07","Wishmane","A shy unicorn whose horn remembers a reunited world.",Family::Grove,Spell::Mend,6,1,96,40,18,22,30,24,1},
 {"HY08","Nythera","A secret crystal dragon with a midnight or pearly white sheen.",Family::Ember,Spell::CrystalFlare,6,1,100,44,28,27,32,24,1},
 {"GE03","Silverdrop","An elusive silver slime found in the northwestern toxic wastes.",Family::Gear,Spell::Shell,2,0,8,20,8,100,8,100,1},
 {"C222","Tinklet","Brass beetle with tool-shaped forelegs.",Family::Gear,static_cast<Spell>(0),1,0,81,21,30,19,11,14,300},
 {"C223","Crumbit","Segmented meteor armadillo.",Family::Grove,static_cast<Spell>(3),1,0,92,29,16,27,18,9,300},
 {"C224","Lumenmoth","Broad-winged moth with a warm lamp beneath its thorax.",Family::Ember,static_cast<Spell>(2),1,0,67,38,11,17,25,15,300},
 {"C225","Spoolip","Small weaver spider carrying a folded silk sail.",Family::Odd,static_cast<Spell>(5),1,0,70,27,19,17,18,17,300},
 {"C226","Kettlekip","Four-footed ceramic kettle creature with expressive steam vents.",Family::Ember,static_cast<Spell>(1),1,0,66,40,10,16,27,14,300},
 {"C227","Hitchkin","Flat gecko with oversized magnetic toe pads.",Family::Grove,static_cast<Spell>(0),1,0,62,29,20,14,18,27,300},
 {"C228","Bellhopper","Long-legged cricket with tuning-fork antennae.",Family::Grove,static_cast<Spell>(4),2,0,70,27,19,17,18,17,220},
 {"C229","Orbitusk","Stocky boar with hollow, whistling tusks.",Family::Grove,static_cast<Spell>(0),2,0,82,22,28,20,12,12,220},
 {"C230","Velvetray","Flat flying creature with dark solar-sail membranes.",Family::Odd,static_cast<Spell>(3),2,0,93,27,17,28,16,10,220},
 {"C231","Scopelet","Tripod creature with a long telescope-like head.",Family::Gear,static_cast<Spell>(1),2,0,58,38,15,12,30,21,220},
 {"C232","Comettern","Long-necked, folded-wing courier bird with a ribbon tail.",Family::Ember,static_cast<Spell>(4),2,0,61,31,19,13,20,26,220},
 {"C233","Murmurn","Floating stone urn with articulated hands.",Family::Odd,static_cast<Spell>(2),2,0,67,38,11,17,25,15,220},
 {"C234","Prismole","Broad-clawed crystal mole with layered digging armor.",Family::Gear,static_cast<Spell>(6),3,1,81,21,30,19,11,14,160},
 {"C235","Gravellan","Long-limbed pumice monkey with suspended stone wrist rings.",Family::Odd,static_cast<Spell>(5),3,1,61,31,19,13,20,26,160},
 {"C236","Cindervane","Sharp comet-bodied creature with a broad cooling-radiator tail.",Family::Ember,static_cast<Spell>(1),3,1,60,37,14,14,29,20,160},
 {"C237","Noctifern","Walking glass fern with dark fronds and luminous star-shaped blooms.",Family::Grove,static_cast<Spell>(2),3,1,65,39,12,15,26,16,160},
 {"C238","Nightsail","Rare, broad-bodied sky whale with constellation markings and trailing fins.",Family::Odd,static_cast<Spell>(2),4,1,66,40,10,16,27,14,80},
 {"C239","Orrastra","Ancient six-legged creature bearing a ringed observatory shell.",Family::Gear,static_cast<Spell>(3),4,0,72,26,18,19,17,16,80},
 {"C240","Bubblebun","Sea hare with buoyant bubble ears.",Family::Odd,static_cast<Spell>(2),1,0,65,39,12,15,26,16,300},
 {"C241","Skipjackle","Springy, wide-eyed mudskipper.",Family::Grove,static_cast<Spell>(0),1,0,61,31,19,13,20,26,300},
 {"C242","Moorf","Round seal with a sea-grass moustache.",Family::Grove,static_cast<Spell>(3),1,0,93,27,17,28,16,10,300},
 {"C243","Kelpoodle","Curly kelp-coated little sea creature.",Family::Grove,static_cast<Spell>(2),1,0,65,39,12,15,26,16,300},
 {"C244","Nudgenut","Walking barnacle in a rounded nut-like shell.",Family::Gear,static_cast<Spell>(3),1,0,92,29,16,27,18,9,300},
 {"C245","Siltkit","Small sand-colored seabed cat with broad digging paws.",Family::Grove,static_cast<Spell>(0),1,0,62,29,20,14,18,27,300},
 {"C246","Ribbonray","Small ray with flowing ribbon fins.",Family::Odd,static_cast<Spell>(4),2,0,60,30,21,12,19,28,220},
 {"C247","Pearlchime","Cheerful clam carrying a luminous pearl.",Family::Odd,static_cast<Spell>(2),2,0,66,40,10,16,27,14,220},
 {"C248","Inkwink","Cuttlefish with an expressive ink cloak.",Family::Odd,static_cast<Spell>(5),2,0,62,29,20,14,18,27,220},
 {"C249","Pricklebrine","Sea urchin with movable mineral spines.",Family::Gear,static_cast<Spell>(0),2,0,91,28,18,26,17,11,220},
 {"C250","Thermutt","Vent-warmed puppy with stone plates and glowing seams.",Family::Ember,static_cast<Spell>(1),2,0,82,22,28,20,12,12,220},
 {"C251","Keelback","Broad turtle carrying an anchor-shaped shell ridge.",Family::Gear,static_cast<Spell>(3),2,0,93,27,17,28,16,10,220},
 {"C252","Riftrill","Ribbon-bodied moray with bright throat markings.",Family::Odd,static_cast<Spell>(6),3,1,60,30,21,12,19,28,160},
 {"C253","Choiracle","Spiral conch whose shell opens like a small resonating organ.",Family::Odd,static_cast<Spell>(2),3,1,71,28,17,18,19,15,160},
 {"C254","Vaultusk","Heavy walrus with polished digging tusks.",Family::Grove,static_cast<Spell>(0),3,1,83,20,29,21,10,13,160},
 {"C255","Veilfin","Deep-sea fish with layered translucent fins.",Family::Odd,static_cast<Spell>(2),3,1,65,39,12,15,26,16,160},
 {"C256","Aurellume","Radiant, opalescent ray with lantern-like fin tips.",Family::Odd,static_cast<Spell>(2),4,1,92,29,16,27,18,9,80},
 {"C257","Thaloryn","Regal nautilus with a vast pearl compass shell and dignified tentacles.",Family::Odd,static_cast<Spell>(3),4,0,93,27,17,28,16,10,80},
 {"C258","Asterune","A rare companion born when distant worlds share their light.",Family::Odd,static_cast<Spell>(23),4,1,58,38,15,12,30,21,1},
 {"DE01","Sandsting","An amber-armored desert scorpion that shelters travelers beneath its sturdy pincers.",Family::Odd,Spell::Shell,2,0,62,22,26,28,12,20,410}
};
// Three sequential cups at Lanternford; indices preserve old in-flight battles.
const ArenaDefinition kTownArenas[3]={
 {"Lantern Cup",25,75,{0,1,10},25,"Glazed Meat + Battle Tonic"},
 {"Challenger Cup",40,150,{8,9,6},75,"Star Roast + Moon Ether"},
 {"Champion Cup",60,250,{13,14,16},150,"Revival seed + Miracle Dew"}
};
const Recipe kRecipes[kRecipeCount] = {
 {1,2,3,"A leaf hood and a moss-fleece friend make a gentle bell."},
 {3,6,4,"A bell flower and a coal cub kindle woodland antlers."},
 {5,6,7,"Two warm little hearts can awaken a kiln guardian."},
 {10,11,12,"Mismatched socks and a rebellious root share a joke."},
 {0,5,13,"A jelly heart and a candle flame become a living lantern."},
 {8,10,14,"Counting beads and eight socks dream of swimming."},
 {2,9,15,"Mossy fleece and keycap wings hush the evening."},
 {13,14,16,"A living lantern and a brass swimmer make a prism."},
 {15,11,17,"A dusk cloud and a root rebel juggle little moons."},
 {16,17,18,"Unrelated prisms and moons shelter an aurora."},
 {0,1,2,"A little jelly heart and a leaf-hooded friend dream of mossy fleece."},
 {5,8,9,"A candle flame and counting claws give a clever bat its wings."},
 {6,10,11,"A charcoal cub and eight mismatched socks awaken a rebellious root."},
 {15,18,19,"A hush of dusk and an unrelated aurora may remember a unicorn wish."},
 {19,18,20,"An ancient wish and an unrelated aurora, raised by different travelers, awaken crystal wings through the Link."}
};
const QuestDefinition kQuests[3] = {
 {"Light for the search", "Bring three wood and two stone for a lantern guiding seekers of Gondwanaland.", 5, 60, 2},
 {"Roads worth sharing", "Walk 1,200 new steps to scout roads for Copperbell's human and monster makers.", 1200, 90, 2},
 {"Partners for the crossing", "Win three new wild encounters. Help Ruckus prepare partners for the next expedition.", 3, 120, 3}
};
const char* const kTrailLore[kRecipeCount] = {
 "A traveler sketched Gondwanaland's lanterns. One pattern looks strangely familiar.",
 "Old maps place Gondwanaland beyond the woods. Dock charts point across the sea.",
 "Workshop notes credit a human smith and a Kilnram as equal partners.",
 "A child's tale says even the oddest little monster has a home in Gondwanaland.",
 "A faded drawing pairs a slime's glow with a dragon's flame.",
 "An inventor wrote that a clever monster could teach a human something new.",
 "A night watch once sheltered travelers and young monsters under the same roof.",
 "Different copies of the legend show the same crest on very different maps.",
 "Some seekers followed the stars. Their journals also remember their companions.",
 "One damaged log describes a cloud-ship that needed a dragon's willing help.",
 "Lanternford remembers a guide whose first companion was a little slime.",
 "Copperbell's old signal case has room for a crystal. Its tuning notes are missing.",
 "A dockside account tells of a guardian sheltering families that others turned away.",
 "A torn page shows a horn reflected in a sky no map can place.",
 "A crystal scale catches the light; the old keeper saved a place for its story."
};
namespace {
unsigned careReserve(std::uint16_t clock){return clock&0x8000?std::min(100u,unsigned(clock>>8)&127u):50u;}
void setCareReserve(std::uint16_t& clock,unsigned value){clock=(clock&255u)|0x8000u|(std::min(100u,value)<<8);}
bool tickCareClock(std::uint16_t& clock,unsigned period){
 const unsigned minute=(clock&255u)+1;const bool due=minute>=period;
 if(due)setCareReserve(clock,careReserve(clock)?careReserve(clock)-1:0);
 clock=(clock&0xff00u)|(due?0u:minute);return due;
}
bool validCareClock(std::uint16_t clock,unsigned period){return !(clock&0x8000)||((unsigned(clock>>8)&127u)<=100&&(clock&255u)<period);}
const char* const guardianReports[3]={
 "Lanternford's light returns. Mallow waits for people to keep their promise.",
 "Ticktock's challenge ended. Copperbell can listen to its forgotten makers.",
 "Ruckus lets the dock workers approach. An old voyage remains unfinished."
};
const char* const townRepairReports[3]={
 "Neighbors and monsters rebuild the lantern. Its old crest catches the light.",
 "Human and monster makers reopen the workshop. Neri studies an old signal case.",
 "The dock is repaired together. Ruckus shows the workers a cloud-ship drawing."
};
const char* const questThanks[3]={
 "The lanternmaker and Mallow thank you. Another seeker can find the road.",
 "Neri adds your account to a map. Human and monster makers compare notes.",
 "Ruckus notes your team's progress. The old captain's log still points onward."
};
const SpellDefinition spells[kSpellCount]={
 {"Pounce",SpellEffect::Damage,10,2,2,9,0,1,false},
 {"Spark",SpellEffect::Damage,16,4,2,9,0,1,false},
 {"Mend",SpellEffect::Heal,14,3,2,9,0,1,false},
 {"Shell",SpellEffect::Shield,12,2,2,9,2,1,false},
 {"Gust",SpellEffect::Damage,7,1,2,9,0,1,false},
 {"Drowse",SpellEffect::Sleep,4,3,2,9,1,1,false},
 {"Rend",SpellEffect::Damage,20,4,11,19,0,2,false},
 {"Blaze",SpellEffect::Damage,28,7,11,19,0,2,false},
 {"Heal",SpellEffect::Heal,28,6,11,19,0,2,false},
 {"Ward",SpellEffect::Shield,22,5,11,19,2,2,false},
 {"Gale",SpellEffect::Damage,14,3,11,19,0,2,false},
 {"Slumber",SpellEffect::Sleep,9,5,11,19,1,2,false},
 {"Ravage",SpellEffect::Damage,34,8,46,100,0,2,false},
 {"Inferno",SpellEffect::Damage,44,12,46,100,0,2,false},
 {"Renew",SpellEffect::Heal,48,10,46,100,0,2,false},
 {"Sanctuary",SpellEffect::Shield,36,9,46,100,2,2,false},
 {"Tempest",SpellEffect::Damage,26,6,46,100,0,2,false},
 {"Dreamfall",SpellEffect::Sleep,16,8,46,100,1,2,false},
 {"Verdant Grace",SpellEffect::Heal,60,13,66,100,0,3,true},
 {"Cinder Crown",SpellEffect::Damage,52,14,66,100,0,3,true},
 {"Clockwork Aegis",SpellEffect::Shield,48,10,66,100,2,3,true},
 {"Moonlullaby",SpellEffect::Sleep,24,10,66,100,1,3,true},
 {"Hearthwish",SpellEffect::PartyHeal,70,26,90,100,0,4,true},
 {"Crystal Flare",SpellEffect::Damage,36,13,21,39,0,3,false},
 {"Pearl Ward",SpellEffect::Shield,48,14,41,65,2,3,false},
 {"Astral Requiem",SpellEffect::Damage,50,24,90,100,0,4,true},
 {"Venom Mist",SpellEffect::Poison,8,6,11,19,3,2,false},
 {"Frostnip",SpellEffect::Chill,12,7,11,19,2,2,false},
 {"Rally",SpellEffect::Rally,25,5,11,19,2,2,false},
 {"Wardbreak",SpellEffect::Damage,14,6,11,19,0,2,false},
 {"Siphon",SpellEffect::Drain,16,9,21,39,0,3,false}
};
constexpr std::uint32_t kMagic=0x48575431u;
constexpr std::uint8_t townX[3]={4,7,2},townY[3]={1,4,7};
constexpr std::uint8_t guardians[3]={2,9,11},guardianLevels[3]={8,14,20};
template<class T> T cap(T v,T lo,T hi){return std::min(hi,std::max(lo,v));}
Result result(Error e=Error::None,const char* text="",std::uint32_t events=0){Result r{};r.error=e;r.events=events;std::snprintf(r.message,sizeof(r.message),"%s",text);return r;}
std::uint32_t random(State& s){std::uint32_t x=s.rng;x^=x<<13;x^=x>>17;x^=x<<5;s.rng=x?x:1;return s.rng;}
bool partyAwake(const State& s){for(unsigned i=0;i<s.partyCount;i++)if(!s.monsters[s.party[i]].sleeping&&!s.monsters[s.party[i]].hibernating)return true;return false;}
bool busy(const State& s){return s.battle.phase==BattlePhase::Waiting||s.battle.phase==BattlePhase::Manual;}
template<class M> bool hasPassive(const M& m,Passive p){for(unsigned i=0;i<m.passiveCount;i++)if(m.passives[i]==static_cast<unsigned>(p))return true;return false;}
bool knows(const Monster& m,unsigned spell){for(unsigned i=0;i<equippedSpellCount(m);i++)if(m.activeSpells[i]==spell)return true;return false;}
template<class S> int findMonster(const S& s,EntityId id){for(unsigned i=0;i<s.monsterCount;i++)if(s.monsters[i].id==id)return static_cast<int>(i);return -1;}
template<class S>bool inParty(const S& s,unsigned idx){for(unsigned i=0;i<s.partyCount;i++)if(s.party[i]==idx)return true;return false;}
void reveal(State& s){const int x=s.world.x,y=s.world.y;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)if((i==0||j==0)&&x+i>=0&&x+i<9&&y+j>=0&&y+j<9)s.world.revealed[(y+j)*9+x+i]=1;s.world.visited[y*9+x]=1;}
bool road(unsigned x,unsigned y){return y<8&&(x==4||y==4||(y==1&&x>=4&&x<=7)||(y==7&&x>=2&&x<=7)||(x==1&&y>=2&&y<=5));}
bool asleep(const Settings& s,std::uint64_t minute){const auto n=minute%1440;const auto bed=(s.bedMinute+30u)%1440u;return bed>s.wakeMinute?(n>=bed||n<s.wakeMinute):(n>=bed&&n<s.wakeMinute);}
bool bedtimeGrace(const Settings& s,std::uint64_t minute){return (minute%1440+1440-s.bedMinute)%1440<30;}
template<class M> Stats calculatedStats(const M& m,bool capped) {
 if(m.grade&0x80){
   const auto& p=kSpecies[m.species<kSpeciesCount?m.species:0];
   const unsigned bases[]={p.hp,p.mp,p.attack,p.defense,p.magic,p.speed},reference[]={70,28,18,17,20,17};
   unsigned weights[6],sum=0;for(unsigned i=0;i<6;++i){weights[i]=std::max(1u,bases[i]*100/reference[i]);if(i==0)weights[i]=weights[i]*5/2;sum+=weights[i];}
   const unsigned star=speciesStars(m.species),targets[]={0,25,50,75,95,100},depth=m.grade&63;
   unsigned dna=1000;for(unsigned i=0;i<depth&&dna<10000;++i)dna=std::min(10000u,(dna*110+50)/100);
   unsigned root=0,target=(std::max(1u,unsigned(m.level))-1)*10000/99;while((root+1)*(root+1)<=target)++root;
   const unsigned growth=std::min(100u,20u+(80*root/100)*std::min(250u,100+depth*5)/100);
   const bool perfect=m.grade&0x40;unsigned values[6];
   for(unsigned i=0;i<6;++i){
     const unsigned iv=perfect?110:85+static_cast<unsigned>((m.id*17+m.species*11+i*29)%15);
     const unsigned potential=std::min(perfect?100u:99u,static_cast<unsigned>(std::uint64_t(targets[std::min(5u,std::max(1u,star))])*weights[i]*6*dna*iv/sum/1000/100));
     values[i]=std::max(i==0?10u:i==1?4u:1u,potential*growth/100);
   }
   if(hasPassive(m,Passive::Stout))values[0]=values[0]*110/100;
   if(hasPassive(m,Passive::Fleet))values[5]=values[5]*110/100;
   if(hasPassive(m,Passive::Kindle))values[4]=values[4]*110/100;
   if(hasPassive(m,Passive::Ironhide))values[3]=values[3]*110/100;
   if(hasPassive(m,Passive::Fierce))values[2]=values[2]*110/100;
   if(hasPassive(m,Passive::DeepWell))values[1]=values[1]*115/100;
   if(hasPassive(m,Passive::Focus)){values[2]=values[2]*105/100;values[4]=values[4]*105/100;}
   for(auto& value:values)value=std::min(perfect?100u:99u,value);
   return {std::uint16_t(values[0]),std::uint16_t(values[1]),std::uint16_t(values[2]),std::uint16_t(values[3]),std::uint16_t(values[4]),std::uint16_t(values[5])};
 }
 const auto& p=kSpecies[m.species<kSpeciesCount?m.species:0];
 const unsigned scale=(m.stage==3?100:m.stage==2?90:75)*
   (100+8*(std::max<unsigned>(1,m.level)-1))*(100+std::min<unsigned>(10,m.grade))/10000;
 unsigned hp=p.hp*scale/100,mp=p.mp*scale/100,attack=p.attack*scale/100,
   defense=p.defense*scale/100,magic=p.magic*scale/100,speed=p.speed*scale/100;
 if(hasPassive(m,Passive::Stout))hp=hp*110/100;
 if(hasPassive(m,Passive::Fleet))speed=speed*110/100;
 if(hasPassive(m,Passive::Kindle))magic=magic*110/100;
 if(hasPassive(m,Passive::Ironhide))defense=defense*110/100;
 if(hasPassive(m,Passive::Fierce))attack=attack*110/100;
 if(hasPassive(m,Passive::DeepWell))mp=mp*115/100;
 if(hasPassive(m,Passive::Focus)){attack=attack*105/100;magic=magic*105/100;}
 const auto value=[&](unsigned v){return static_cast<std::uint16_t>(capped?std::min<unsigned>(kStatCap,v):v);};
 return {value(hp),value(mp),value(attack),value(defense),value(magic),value(speed)};
}
Stats encounterStats(unsigned species,unsigned level){Monster m{};m.species=species;m.level=std::min(100u,std::max(1u,level));m.stage=m.level>=20?3:m.level>=10?2:1;m.grade=0x80;naturalPassivePlan(species,m.passives);m.passiveCount=2;return calculatedStats(m,true);}
bool silverWild(const Battle& b){return b.enemySpecies==kSilverdrop&&!b.guardian&&!b.arena&&b.recruitEligible;}
Stats battleEnemyStats(const Battle& b){auto v=encounterStats(b.enemySpecies,b.enemyLevel);if(silverWild(b)){v.hp=3;v.mp=0;v.attack=8;v.defense=100;v.speed=100;}if(b.guardian){v.hp=std::min(500u,std::max(35u,unsigned(v.hp)*5/4));v.attack=std::min(150u,unsigned(v.attack)*60/100);v.defense=v.defense*4/5;}return v;}
unsigned encounterPower(unsigned species,unsigned level) {
 const auto st=encounterStats(species,level);
 // Match the same HP + offensive/defensive budget used for the weakest ally.
 // Counting only ATK/MAG/DEF previously let durable wild tanks overpower babies.
 return unsigned(st.hp)+st.attack+st.magic+st.defense;
}
bool clampStatCaps(State& s) {
 bool changed=false;
 const auto clamp=[&](std::uint16_t& current,unsigned maximum){if(current>maximum){current=static_cast<std::uint16_t>(maximum);changed=true;}};
 for(unsigned i=0;i<s.monsterCount;++i){auto& m=s.monsters[i];const auto st=stats(m);clamp(m.hp,st.hp);clamp(m.mp,st.mp);clamp(m.sleepStartHp,st.hp);clamp(m.sleepStartMp,st.mp);}
 clamp(s.battle.enemyMaxHp,s.battle.guardian?500:kStatCap);clamp(s.battle.enemyHp,s.battle.enemyMaxHp);clamp(s.battle.enemyMp,kStatCap);return changed;
}
unsigned bitCount(unsigned mask){unsigned n=0;while(mask){n+=mask&1u;mask>>=1;}return n;}
template<class M> SpellMask activeSpellMask(const M& m){unsigned mask=0;for(unsigned i=0;i<m.activeCount;++i)if(m.activeSpells[i]<kSpellCount)mask|=1u<<m.activeSpells[i];return static_cast<SpellMask>(mask);}
void plannedLegacyNaturalSpells(unsigned species,std::uint8_t out[kNaturalSpellLimit]) {
 for(unsigned i=0;i<kNaturalSpellLimit;++i)out[i]=kNoIndex;
 if(species>=kSpeciesCount)return;
 const auto& p=kSpecies[species];
 const auto familySpell=p.family==Family::Grove?Spell::Mend:p.family==Family::Ember?Spell::Spark:p.family==Family::Gear?Spell::Shell:Spell::Drowse;
 const Spell candidates[]={p.spell,Spell::Pounce,familySpell,Spell::Gust,Spell::Shell,Spell::Spark,Spell::Mend,Spell::Drowse};
 unsigned count=0,mask=0;
 for(const auto spell:candidates){const auto value=static_cast<unsigned>(spell);if(mask&(1u<<value))continue;out[count++]=value;mask|=1u<<value;if(count==kNaturalSpellLimit)break;}
}
void plannedNaturalSpells(unsigned species,std::uint8_t out[kNaturalSpellLimit]) {
 static constexpr std::uint8_t plans[kSpeciesCount][3]={
  {0,8,15},{4,26,16},{2,9,18},{5,8,18},{0,28,18},{1,10,13},
  {0,7,12},{3,7,19},{3,6,15},{4,29,20},{5,26,14},{0,6,21},
  {4,27,21},{1,8,19},{3,8,20},{2,27,21},{4,10,18},{5,30,21},
  {4,7,19},{2,9,22},{23,24,25},{3,29,20},{0,6,29},{3,9,12},{2,9,14},{5,26,20},{1,8,13},{0,27,16},{4,28,20},{0,6,12},{3,28,19},{1,29,13},{4,10,16},{2,10,18},{6,29,12},{5,27,21},{1,27,19},{2,26,21},{2,28,22},{3,28,20},{2,8,14},{0,4,16},{3,8,19},{2,26,18},{3,26,20},{0,27,12},{4,28,16},{2,11,14},{5,26,21},{0,26,29},{1,7,13},{3,9,19},{6,27,30},{2,11,18},{0,29,12},{2,27,14},{2,27,22},{3,28,24},{23,28,25},{3,26,12}};
 for(unsigned i=0;i<3;++i)out[i]=species<kSpeciesCount?plans[species][i]:kNoIndex;
}
std::uint32_t mixedRandom(std::uint32_t& seed){if(!seed)seed=742801;seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
void assignLearnSchedule(Monster& m,std::uint32_t seed){
 std::uint8_t plan[kNaturalSpellLimit];plannedNaturalSpells(m.species,plan);
 for(unsigned i=0;i<kNaturalSpellLimit;++i){const auto& def=spells[plan[i]];m.naturalLearnLevels[i]=def.minLearnLevel+mixedRandom(seed)%(def.maxLearnLevel-def.minLearnLevel+1);}
}
SpellMask legacyNaturalMask(unsigned species){std::uint8_t plan[kNaturalSpellLimit];plannedLegacyNaturalSpells(species,plan);SpellMask mask=0;for(const auto spell:plan)if(spell<6)mask|=1u<<spell;return mask;}
void offerSpell(Monster& m,unsigned spell,bool initial=false) {
 const SpellMask bit=1u<<spell;
 if((m.spellHistory&bit)||knows(m,spell))return;
 m.spellHistory|=bit;m.naturalHistory|=bit;
 if(initial&&m.activeCount<kEquippedSpellLimit){m.activeSpells[m.activeCount++]=spell;m.naturalSpells|=bit;}
 else m.pendingSpells|=bit;
}
void learnNaturalAtLevel(Monster& m,bool initial=false){
 // Keep already learned spells; repair only old, unlearned stage schedules.
 std::uint8_t scheduled[kNaturalSpellLimit];plannedNaturalSpells(m.species,scheduled);
 for(unsigned i=0;i<kNaturalSpellLimit;++i){const auto& def=spells[scheduled[i]];
  if(!(m.spellHistory&(1u<<scheduled[i])) &&
     (m.naturalLearnLevels[i]<def.minLearnLevel||m.naturalLearnLevels[i]>def.maxLearnLevel)){
   std::uint32_t seed=static_cast<std::uint32_t>(m.id)^static_cast<std::uint32_t>(m.id>>32)^(m.species*0x85ebca6bu)^(i*0x9e3779b9u);
   m.naturalLearnLevels[i]=def.minLearnLevel+mixedRandom(seed)%(def.maxLearnLevel-def.minLearnLevel+1);
  }
 }
 if(m.level==10||m.level==20)return;
std::uint8_t plan[kNaturalSpellLimit];plannedNaturalSpells(m.species,plan);for(unsigned i=0;i<kNaturalSpellLimit;++i)if(m.level>=m.naturalLearnLevels[i])offerSpell(m,plan[i],initial);}
void grow(Monster& m,unsigned amount,Result& r) {
 if(isEgg(m))return;
 (void)amount;
 const auto before=m.stage;
 // Preserve mature companions from older saves; new growth follows levels only.
 m.stage=std::max<unsigned>(m.stage,m.level>=20?3:m.level>=10?2:1);
 m.growth=m.stage==3?100:m.stage==2?40:0;
 if(before!=m.stage){r.events|=Grew;r.monsterId=m.id;}
}
void levelUp(Monster& m,unsigned amount,bool applyGrowth=true){if(isEgg(m))return;const auto before=m.level;const bool alive=m.hp!=0;if(applyGrowth&&(m.grade&0x80))amount=amount*std::min(250u,100u+(m.grade&63)*5u)/100;m.xp=static_cast<std::uint16_t>(std::min(60000u,m.xp+amount));while(m.level<kMaxLevel&&m.xp>=20+10*m.level){m.xp-=20+10*m.level;++m.level;if(m.level==10||m.level==20)break;}if(m.level==kMaxLevel)m.xp=0;learnNaturalAtLevel(m);if(alive&&m.level>before){const auto maximum=stats(m);m.hp=maximum.hp;m.mp=maximum.mp;}}
// One reward pool for the carried party. Consecutive battle IDs rotate any
// indivisible points without adding persistent state or favoring the lead pet.
unsigned partyExperienceShare(unsigned pool,unsigned count,unsigned slot,unsigned rotation){
 if(!count||slot>=count)return 0;
 return pool/count+((slot+count-rotation%count)%count<pool%count?1u:0u);
}
// Existing away clocks never exceed 1,000,000 (20 bits). Tagged upper
// bits persist small activity allowances without changing any save offsets.
bool activityTagged(std::uint32_t clock){return (clock&0xf0000000u)==0xa0000000u;}
unsigned awayMinutes(std::uint32_t clock){return activityTagged(clock)?clock&0xfffffu:clock;}
void setAwayMinutes(Monster& m,unsigned minutes){m.masterAwayAwakeMinutes=(activityTagged(m.masterAwayAwakeMinutes)?m.masterAwayAwakeMinutes&0xfff00000u:0)|minutes;}
void gainAffection(Monster& m,unsigned amount){
 const auto clock=m.masterAwayAwakeMinutes;
 const unsigned earned=activityTagged(clock)?(clock>>20)&15u:0;
 const unsigned gain=std::min({amount,kDailyAffectionGain-std::min(kDailyAffectionGain,earned),100u-unsigned(m.bond)});
 m.bond+=gain;
 m.masterAwayAwakeMinutes=0xa0000000u|(activityTagged(clock)?clock&0x0f000000u:0)|((earned+gain)<<20)|awayMinutes(clock);
}
void resetDailyAffection(Monster& m){if(activityTagged(m.masterAwayAwakeMinutes))m.masterAwayAwakeMinutes&=~0x00f00000u;}
void stableExperience(State& s,unsigned amount,Result& r){
 for(unsigned i=0;i<s.monsterCount;++i){auto& m=s.monsters[i];
  if(inParty(s,i)||m.sleeping||m.hibernating||isEgg(m)||!m.hp||m.level>=kMaxLevel)continue;
  const auto clock=m.masterAwayAwakeMinutes;
  const unsigned remainder=activityTagged(clock)?(clock>>24)&15u:0;
  const unsigned tenths=remainder+amount;
  m.masterAwayAwakeMinutes=0xa0000000u|(activityTagged(clock)?clock&0x00f00000u:0)|((tenths%10)<<24)|awayMinutes(clock);
  if(tenths>=10){levelUp(m,tenths/10);grow(m,0,r);}
 }
}
void addReport(State& s,const char* text,std::uint8_t outcome){for(unsigned i=4;i>0;i--)s.reports[i]=s.reports[i-1];s.reports[0]={};std::snprintf(s.reports[0].text,80,"%s",text);s.reports[0].outcome=outcome;s.reports[0].battleId=s.battle.id;s.reportCount=std::min<unsigned>(5,s.reportCount+1);}
Monster& makeMonster(State& s,unsigned sp,Sex sex,EntityId parentA=0,EntityId parentB=0){
 auto& m=s.monsters[s.monsterCount++];m={};m.id=s.nextMonsterId++;m.lineageId=m.id;
 std::uint64_t generation=1;for(unsigned i=0;i<s.lineageCount;++i)if(s.lineage[i].id==parentA||s.lineage[i].id==parentB)generation=std::max(generation,s.lineage[i].generation+1);
 s.lineage[s.lineageCount++]={m.id,parentA,parentB,generation};++s.ownedSpecies[sp];
 chapterResidentAdded(s,s.monsterCount-1);m.species=sp;m.sex=static_cast<unsigned>(sex);m.stage=1;m.growthShownStage=1;m.level=1;m.grade=0x80;m.bond=60;m.hunger=20;m.playNeed=20;m.cleanliness=80;setCareReserve(m.awakeHungerMinutes,50);setCareReserve(m.awakePlayMinutes,50);assignLearnSchedule(m,random(s));naturalPassivePlan(sp,m.passives);m.passiveCount=2;m.careDay=static_cast<std::uint32_t>(s.wallMinute/1440);std::snprintf(m.nickname,20,"%s",kSpecies[sp].name);const auto st=stats(m);m.hp=st.hp;m.mp=st.mp;s.catalog[sp]|=1;return m;
}
void setAdultLevel(Monster& m,unsigned level){
 m.stage=m.growthShownStage=3;m.growth=100;m.xp=0;
 m.level=19;learnNaturalAtLevel(m,true);m.level=level;learnNaturalAtLevel(m,true);const auto maximum=stats(m);m.hp=maximum.hp;m.mp=maximum.mp;
 m.sleepStartHp=m.hp;m.sleepStartMp=m.mp;
}
ArchiveStatus lookupBond(const State& s,EntityId a,EntityId b,const FamilyArchive* archive,CoupleRecord& out){
 if(a>b)std::swap(a,b);
 for(unsigned i=0;i<s.affectionCount;++i)if(s.affection[i].a==a&&s.affection[i].b==b){out={};out.a=a;out.b=b;out.affection=s.affection[i].value;out.separatedAwakeMinutes=s.affection[i].separatedAwakeMinutes;return ArchiveStatus::Ok;}
 if(!s.archiveHead.sequence)return ArchiveStatus::Missing;
 if(!archive)return ArchiveStatus::Unsupported;
 return archive->getBond(s.gameUuid,s.archiveHead,a,b,out);
}
Affection* pair(State& s,EntityId a,EntityId b,bool create,const FamilyArchive* archive=nullptr){
 if(a>b)std::swap(a,b);
 for(unsigned i=0;i<s.affectionCount;++i)if(s.affection[i].a==a&&s.affection[i].b==b)return &s.affection[i];
 if(!create)return nullptr;
 CoupleRecord prior{};const auto status=lookupBond(s,a,b,archive,prior);
 if(status!=ArchiveStatus::Ok&&status!=ArchiveStatus::Missing)return nullptr;
 if(s.affectionCount==kMaxAffection){if(!archive)return nullptr;for(unsigned i=1;i<s.affectionCount;++i)s.affection[i-1]=s.affection[i];--s.affectionCount;}
 auto& p=s.affection[s.affectionCount++];p={};p.a=a;p.b=b;p.value=prior.affection;p.separatedAwakeMinutes=prior.separatedAwakeMinutes;return &p;
}
// Early fight assistance and starter-species discovery only; never invitation eligibility.
bool experiencedTrail(const State& s){return s.monsterCount&&s.monsters[0].stage>=2&&s.monsters[0].bond>=65&&s.completedEncounters>=3;}
void enableCompanionRules(State& s){
 if(s.companionRulesTag==kCompanionRulesTag)return;
 s.companionRulesTag=kCompanionRulesTag;s.featuredSlot=0;s.inventory.revivals=0;
 for(unsigned i=0;i<s.monsterCount;++i){auto& m=s.monsters[i];m.persistentShield=0;m.persistentShieldTurns=0;m.conditionTag=0xa5;}
}
void adoptDuel(State& s){
 enableCompanionRules(s);auto& b=s.battle;
 if(b.reserved[1]!=0xd1&&b.reserved[1]!=0xd2){b.reserved[0]=featuredPartySlot(s);b.reserved[1]=0xd1;b.benchCount=0;b.commandMask=0;}
}
void endBattle(State& s,bool won,Result& r){
 auto& b=s.battle;const bool rematch=b.guardian&&(s.chapter.region?(s.chapter.bossDefeated&(1u<<s.chapter.region)):guardianRematch(s));b.phase=won?BattlePhase::Won:BattlePhase::Lost;b.commandMask=0;r.events|=won?Victory:Defeat;
 unsigned pickpocketGold=0;
 const unsigned xpPool=won&&!rematch?battleExperiencePool(s):0;
 if(won){r.battleXpBase=r.battleXpTotal=0;r.battleXpMultiplier=1;}
 if(!b.guardian&&!b.arena){++s.completedEncounters;if(won)++s.wildVictories;}if(won){if(!b.arena&&!rematch){
 const unsigned base=b.guardian?30+25*b.guardianIndex:12+b.enemyLevel*2;bool pickpocket=false;
 if(!b.guardian)for(unsigned i=0;i<s.partyCount;++i){const auto& pet=s.monsters[s.party[i]];pickpocket|=pet.hp&&!pet.sleeping&&!pet.hibernating&&hasPassive(pet,Passive::Pickpocket);}
 const unsigned bonus=pickpocket?base/10:0,earned=std::min<unsigned>(1000000000-s.inventory.gold,base+bonus);
 pickpocketGold=earned>base?earned-base:0;s.inventory.gold+=earned;
 }for(unsigned i=0;i<s.partyCount&&!rematch;i++){auto& m=s.monsters[s.party[i]];const auto beforeXp=m;levelUp(m,partyExperienceShare(xpPool,s.partyCount,i,b.id));r.battleXpBase+=experienceEarned(beforeXp,m);r.battleXpTotal=r.battleXpBase;grow(m,b.arena?4:8,r);gainAffection(m,1);if(b.arena)m.arenaToday=std::min<unsigned>(255,m.arenaToday+1);}if(!rematch)stableExperience(s,xpPool,r);if(b.guardian&&!rematch&&!s.chapter.region){s.world.guardianDefeated[b.guardianIndex]=1;r.events|=TownLit;if(s.world.guardianDefeated[0]&&s.world.guardianDefeated[1]&&s.world.guardianDefeated[2])r.events|=ChapterComplete;}chapterBattleWon(s,r);addReport(s,b.arena?"Your companions won an Arena match and earned XP.":b.guardian?(rematch?"The guardian enjoyed your rematch. Your invitation still awaits.":guardianReports[b.guardianIndex]):"Your companions won a walking encounter.",1);
 if(pickpocketGold)std::snprintf(s.reports[0].text,sizeof(s.reports[0].text),"Walking victory! Pickpocket: +%u gold (+10%%).",pickpocketGold);
 }else{for(unsigned i=0;i<s.partyCount;i++){auto& m=s.monsters[s.party[i]];(void)m;}s.world.x=4;s.world.y=s.chapter.region?7:4;s.world.inTown=0;s.world.camp=1;reveal(s);addReport(s,"Your companions returned home together. The search can wait while they rest.",2);}
 if(won&&b.arena){const unsigned cup=b.guardianIndex,mask=arenaClearedMask(s);const bool first=arenaCupUnlocked(s,cup)&&!(mask&(1u<<cup));b.recruitmentTried=first?1:0;if(first){s.arenaProgress=0xa1200000u|mask|(1u<<cup);auto& prize=cup==0?s.inventory.treats[1]:cup==1?s.inventory.treats[2]:s.inventory.revivals;prize=std::min<unsigned>(60000,prize+1);r.events|=Found;}std::snprintf(r.message,sizeof(r.message),"%s won! %u XP shared.%s%s",kTownArenas[cup].name,kTownArenas[cup].xp,first?" First prize: ":"",first?kTownArenas[cup].prize:"");}
 else if(pickpocketGold)std::snprintf(r.message,sizeof(r.message),"Victory! Pickpocket: +%u gold (+10%%).",pickpocketGold);
 else std::snprintf(r.message,sizeof(r.message),"%s",won?"Victory! Offer a home, or continue your journey.":"Your companions returned safely. Rest at home before the journey.");
}
bool allDown(const State& s){for(unsigned i=0;i<s.partyCount;i++)if(s.monsters[s.party[i]].hp&&!s.monsters[s.party[i]].sleeping)return false;return true;}
bool enemySkillsReady(const Battle& b){return b.enemySkillTag==0xa6&&b.enemyShield<=100&&!(b.enemySkillFlags&0xe0)&&(b.enemySkillFlags&3)<=2;}
void prepareEnemySkills(Battle& b){if(!enemySkillsReady(b)){b.enemyShield=0;b.enemySkillFlags=0;b.enemySkillTag=0xa6;}}
int enemySpellChoice(const State& s,unsigned roll){
 const auto& b=s.battle;if(!b.guardian&&!b.arena&&roll>=55)return -1;const unsigned slot=activeBattleSlot(s);if(slot>=s.partyCount)return -1;const auto& target=s.monsters[s.party[slot]];
 TacticalView view{battleEnemyStats(b),stats(target),kSpecies[target.species].family,b.enemyHp,target.hp,naturalPassiveMask(b.enemySpecies),passiveMask(target),b.enemyDrowsy,b.shieldRounds[slot],enemyShieldStrength(b),b.shields[slot],unsigned((b.enemySkillFlags>>3)&3)};
 view.own.hp=b.enemyMaxHp;
 std::uint8_t plan[3];plannedNaturalSpells(b.enemySpecies,plan);int best=tacticalScore(view,kNoIndex),choice=-1;
 for(unsigned spell:plan){if(spell>=kSpellCount)continue;const auto& def=spells[spell];if(b.enemyLevel<def.minLearnLevel||b.enemyMp<def.mpCost)continue;const int score=tacticalScore(view,spell);if(score>best||(score==best&&score>0&&((roll+spell)%3==0))){best=score;choice=spell;}}
 return choice;
}
void enemyTurn(State& s,Result& r,int planned=-2){
 auto& b=s.battle;if(!b.enemyHp)return;prepareEnemySkills(b);if(b.enemySkillFlags&3){b.enemySkillFlags=(b.enemySkillFlags&~3)|((b.enemySkillFlags&3)-1);if(!(b.enemySkillFlags&3))b.enemyShield=0;}if(b.enemyDrowsy&1){b.enemyDrowsy&=~1;return;}
 if(silverWild(b)&&random(s)%100<20){b.phase=BattlePhase::EnemyFled;b.recruitEligible=0;b.recruitmentTried=1;++s.completedEncounters;addReport(s,"Silverdrop darted away before the fight was over.",3);std::snprintf(r.message,sizeof(r.message),"Silverdrop darted away! No XP was earned.");r.events|=Changed;return;}
 const unsigned target=activeBattleSlot(s);if(target>=s.partyCount)return;
 auto& m=s.monsters[s.party[target]];if(!m.hp||m.sleeping)return;
 const auto st=stats(m);
 unsigned damage=tacticalDamage(battleEnemyStats(b),naturalPassiveMask(b.enemySpecies),b.enemyDrowsy,kSpecies[m.species].family,st,passiveMask(m),kNoIndex);
 const int chosen=planned!=-2?planned:!silverWild(b)?enemySpellChoice(s,random(s)%100):-1;
 if(chosen>=0){const auto& def=spells[chosen];b.enemyMp-=def.mpCost;r.battleFeedback|=4;r.battleSpell=chosen;const unsigned power=def.power*(100+battleEnemyStats(b).magic)/100;std::snprintf(r.message,sizeof(r.message),"%s used %s.",kSpecies[b.enemySpecies].name,def.name);
  if(def.effect==SpellEffect::Heal||def.effect==SpellEffect::PartyHeal){b.enemyHp=std::min<unsigned>(b.enemyMaxHp,b.enemyHp+tacticalHealing(def.power,battleEnemyStats(b).magic,naturalPassiveMask(b.enemySpecies),b.enemyMaxHp));b.enemyDrowsy=withCondition(b.enemyDrowsy,2,0);return;}
  if(def.effect==SpellEffect::Shield){b.enemyShield=std::min(100u,power);b.enemySkillFlags=(b.enemySkillFlags&~3)|std::min(2u,unsigned(def.duration));return;}
  if(def.effect==SpellEffect::Sleep&&!(b.enemySkillFlags&0x18))b.enemySkillFlags=(b.enemySkillFlags&3)|4|(3<<3);
  if(def.effect==SpellEffect::Poison){b.shieldRounds[target]=withCondition(b.shieldRounds[target],2,3);return;}
  if(def.effect==SpellEffect::Rally){b.enemyDrowsy=withCondition(b.enemyDrowsy,6,3);return;}
  if(def.effect==SpellEffect::Chill)b.shieldRounds[target]=withCondition(b.shieldRounds[target],4,frostDuration(passiveMask(m)));
  if(breaksShield(chosen))b.shields[target]=0;
  damage=tacticalDamage(battleEnemyStats(b),naturalPassiveMask(b.enemySpecies),b.enemyDrowsy,kSpecies[m.species].family,st,passiveMask(m),chosen);
 }
 if(!b.guardian&&!b.arena)damage=std::max(2u,damage*75/100);
 const unsigned absorbed=std::min<unsigned>(damage,b.shields[target]);b.shields[target]-=absorbed;
 const unsigned actual=damage-absorbed;if(chosen==30&&actual)b.enemyHp=std::min<unsigned>(b.enemyMaxHp,b.enemyHp+std::min<unsigned>(actual,m.hp)/2);if(chosen==12&&actual)b.enemyHp=std::max(1,int(b.enemyHp)-int(std::min<unsigned>(actual,m.hp)/4));if(actual){r.battleFeedback|=2;r.damageTaken=std::min<unsigned>(actual,m.hp);}m.hp=actual>=m.hp?0:m.hp-actual;
 m.persistentShield=m.hp?b.shields[target]:0;m.persistentShieldTurns=m.hp?b.shieldRounds[target]:0;m.conditionTag=(m.persistentShieldTurns&0xfc)?0xa7:0xa5;
 if(allDown(s))endBattle(s,false,r);
 else if(!m.hp){b.reserved[1]=0xd2;b.phase=BattlePhase::Manual;b.commandMask=0;}
}
unsigned medicineHealing(const Monster& m){return hasPassive(m,Passive::Kindheart)?54u:45u;}
bool nextBattleEnemy(Battle& b){
 if((b.reserved[1]!=0xd1&&b.reserved[1]!=0xd2)||!b.benchCount)return false;
 b.enemySpecies=b.benchSpecies[0];b.enemyLevel=b.benchLevels[0];b.benchSpecies[0]=b.benchSpecies[1];b.benchLevels[0]=b.benchLevels[1];--b.benchCount;
 const auto st=encounterStats(b.enemySpecies,b.enemyLevel);b.enemyHp=b.enemyMaxHp=st.hp;b.enemyMp=st.mp;b.enemyDrowsy=0;b.enemyControlImmune=0;b.enemyShield=0;b.enemySkillFlags&=~3;return true;
}
void playerTurn(State& s,unsigned slot,Result& r){
 auto& b=s.battle;auto& m=s.monsters[s.party[slot]];if(!m.hp||m.sleeping||!b.enemyHp)return;
 if(b.commands[slot]<=1&&enemySkillsReady(b)){const bool dozing=playerDrowsy(b);const unsigned immunity=(b.enemySkillFlags>>3)&3;b.enemySkillFlags=(b.enemySkillFlags&3)|((immunity?immunity-1:0)<<3);if(dozing){std::snprintf(r.message,sizeof(r.message),"%s dozed through this turn.",m.nickname);return;}}
 const auto st=stats(m);const unsigned command=b.commands[slot],arg=b.commandArgs[slot];
 unsigned damage=tacticalDamage(st,passiveMask(m),b.shieldRounds[slot],kSpecies[b.enemySpecies].family,battleEnemyStats(b),naturalPassiveMask(b.enemySpecies),kNoIndex);
 if(command==1&&arg<kSpellCount){
  const auto& def=spells[arg];
  if(m.mp>=def.mpCost){
   m.mp-=def.mpCost;r.battleFeedback|=4;r.battleSpell=arg;
   if(def.effect==SpellEffect::Heal){
    unsigned target=slot;
    auto& other=s.monsters[s.party[target]];other.hp=std::min<unsigned>(stats(other).hp,other.hp+tacticalHealing(def.power,st.magic,passiveMask(m),stats(other).hp));b.shieldRounds[target]=withCondition(b.shieldRounds[target],2,0);return;
   }
   if(def.effect==SpellEffect::PartyHeal){for(unsigned i=0;i<s.partyCount;++i){auto& other=s.monsters[s.party[i]];if(other.hp)other.hp=std::min<unsigned>(stats(other).hp,other.hp+tacticalHealing(def.power,st.magic,passiveMask(m),stats(other).hp));b.shieldRounds[i]=withCondition(b.shieldRounds[i],2,0);}return;}
   if(def.effect==SpellEffect::Shield){b.shields[slot]=std::min(100u,magicPower(m,def.power));b.shieldRounds[slot]=withCondition(b.shieldRounds[slot],0,def.duration);return;}
   if(def.effect==SpellEffect::Sleep&&silverWild(b)){if(random(s)%100<90){r.battleFeedback|=8;r.hitSpecies=b.enemySpecies;return;}if(!b.enemyControlImmune){b.enemyDrowsy|=1;b.enemyControlImmune=3;}return;}
   if(def.effect==SpellEffect::Sleep&&!b.enemyControlImmune){b.enemyDrowsy|=1;b.enemyControlImmune=3;}
   if(def.effect==SpellEffect::Poison){if(!silverWild(b))b.enemyDrowsy=withCondition(b.enemyDrowsy,2,3);return;}
   if(def.effect==SpellEffect::Rally){b.shieldRounds[slot]=withCondition(b.shieldRounds[slot],6,3);return;}
   if(def.effect==SpellEffect::Chill)b.enemyDrowsy=withCondition(b.enemyDrowsy,4,frostDuration(naturalPassiveMask(b.enemySpecies)));
   if(breaksShield(arg))b.enemyShield=0;
   damage=tacticalDamage(st,passiveMask(m),b.shieldRounds[slot],kSpecies[b.enemySpecies].family,battleEnemyStats(b),naturalPassiveMask(b.enemySpecies),arg);
  }
 }else if(command==2){const unsigned base=std::max(1u,90u>>std::min<unsigned>(6,b.treatsUsed));b.treatBonus=std::min<unsigned>(300,b.treatBonus+base*(100+40*arg)/100);++b.treatsUsed;++b.treatTiers[arg];return;}
 else if(command==3){auto& target=s.monsters[s.party[arg]];if(target.hp)target.hp=std::min<unsigned>(stats(target).hp,target.hp+medicineHealing(target));return;}
 else if(command==5){auto& target=s.monsters[s.party[arg]];if(!target.hp){target.hp=std::max<unsigned>(1,stats(target).hp/3);target.persistentShield=0;target.persistentShieldTurns=0;}return;}
 else if(command==4){auto& target=s.monsters[s.party[arg]];if(target.hp)target.mp=std::min<unsigned>(stats(target).mp,target.mp+14);return;}
 if(command==0){unsigned bond=0,buddy=kNoIndex;for(unsigned i=0;i<s.partyCount;++i)if(i!=slot){const auto& friendPet=s.monsters[s.party[i]];if(friendPet.hp&&!friendPet.sleeping&&!friendPet.hibernating){const unsigned strength=affection(s,m.id,friendPet.id);if(strength>bond){bond=strength;buddy=i;}}}if(bond>=40&&random(s)%100<bond/5){damage+=std::max(1u,damage/10);r.cheerSlot=buddy;}}
 if(silverWild(b)){if(random(s)%100>=(command==0?65u:50u)){r.battleFeedback|=8;r.hitSpecies=b.enemySpecies;std::snprintf(r.message,sizeof(r.message),"Silverdrop slipped past the attack!");return;}damage=damage?1:0;}
 if(enemySkillsReady(b)){const unsigned stopped=std::min<unsigned>(damage,b.enemyShield);b.enemyShield-=stopped;damage-=stopped;}
 r.battleFeedback|=1;r.damageDealt=std::min<unsigned>(damage,b.enemyHp);r.hitSpecies=b.enemySpecies;
 b.enemyHp=damage>=b.enemyHp?0:b.enemyHp-damage;
 if(command==1&&arg==30&&damage)m.hp=std::min<unsigned>(stats(m).hp,m.hp+r.damageDealt/2);
 if(command==1&&arg==12&&damage)m.hp=std::max(1,int(m.hp)-int(r.damageDealt/4));
 if(!b.enemyHp){
  if(!nextBattleEnemy(b))endBattle(s,true,r);
 }
}
unsigned autoSpell(const State& s,unsigned slot){
 const auto& m=s.monsters[s.party[slot]];const auto& b=s.battle;if(!m.activeCount||!m.hp||m.sleeping)return kNoIndex;
 TacticalView view{stats(m),battleEnemyStats(b),kSpecies[b.enemySpecies].family,m.hp,b.enemyHp,passiveMask(m),naturalPassiveMask(b.enemySpecies),b.shieldRounds[slot],b.enemyDrowsy,b.shields[slot],enemyShieldStrength(b),b.enemyControlImmune};
 view.foe.hp=b.enemyMaxHp;
 int best=tacticalScore(view,kNoIndex);unsigned choice=kNoIndex;
 for(unsigned i=0;i<equippedSpellCount(m);++i){const unsigned spell=m.activeSpells[i];if(!spellUnlocked(m,spell)||m.mp<spells[spell].mpCost)continue;const int score=tacticalScore(view,spell);if(score>best){best=score;choice=spell;}}
 return choice;
}
void resolveRound(State& s,Result& r){
 auto& b=s.battle;if(needsReplacement(s))return;adoptDuel(s);
 const unsigned slot=activeBattleSlot(s);if(slot>=s.partyCount)return;
 // Supplies are applied before retaliation, so a faster guardian cannot make
 // a correctly selected healing item unusable at low health.
 const int plannedEnemy=!silverWild(b)?enemySpellChoice(s,random(s)%100):-1;
 const bool enemyGuard=plannedEnemy>=0&&(spells[plannedEnemy].effect==SpellEffect::Shield||plannedEnemy==0);
 const bool guarding=b.commands[slot]==1&&(spells[b.commandArgs[slot]].effect==SpellEffect::Shield||b.commandArgs[slot]==0);
 const bool enemyFirst=b.commands[slot]<3&&((enemyGuard&&!guarding)||(enemyGuard==guarding&&combatSpeed(battleEnemyStats(b),b.enemyDrowsy)>combatSpeed(stats(s.monsters[s.party[slot]]),b.shieldRounds[slot])));
 if(enemyFirst)enemyTurn(s,r,plannedEnemy);
 if(!needsReplacement(s)&&(b.phase==BattlePhase::Manual||b.phase==BattlePhase::Waiting))playerTurn(s,slot,r);
 if(!enemyFirst&&!needsReplacement(s)&&(b.phase==BattlePhase::Manual||b.phase==BattlePhase::Waiting))enemyTurn(s,r,plannedEnemy);
 b.commandMask=0;
 auto& m=s.monsters[s.party[slot]];
 if(b.phase==BattlePhase::Manual||b.phase==BattlePhase::Waiting){
  ++b.round;if(b.enemyControlImmune)--b.enemyControlImmune;
  if(poisonTurns(b.enemyDrowsy)){const unsigned loss=poisonDamage(b.enemyMaxHp,naturalPassiveMask(b.enemySpecies));b.enemyHp=loss>=b.enemyHp?0:b.enemyHp-loss;}
  for(unsigned i=0;i<s.partyCount;++i){auto& pet=s.monsters[s.party[i]];if(pet.hp&&poisonTurns(b.shieldRounds[i])){const unsigned loss=poisonDamage(stats(pet).hp,passiveMask(pet));pet.hp=loss>=pet.hp?0:pet.hp-loss;}b.shieldRounds[i]=tickConditions(b.shieldRounds[i]);if(!(b.shieldRounds[i]&3))b.shields[i]=0;pet.persistentShield=b.shields[i];pet.persistentShieldTurns=b.shieldRounds[i];pet.conditionTag=(pet.persistentShieldTurns&0xfc)?0xa7:0xa5;}
  b.enemyDrowsy=(b.enemyDrowsy&1)|(tickConditions(b.enemyDrowsy&~3)&~3);
  if(!b.enemyHp&&!nextBattleEnemy(b))endBattle(s,true,r);else if(allDown(s))endBattle(s,false,r);else if(!m.hp){b.reserved[1]=0xd2;b.phase=BattlePhase::Manual;}

  if(m.hp)m.mp=std::min<unsigned>(stats(m).mp,m.mp+1);
  if(b.round>60&&(b.phase==BattlePhase::Manual||b.phase==BattlePhase::Waiting))endBattle(s,false,r);
 }
 m.persistentShield=b.shields[slot];m.persistentShieldTurns=b.shieldRounds[slot];m.conditionTag=(m.persistentShieldTurns&0xfc)?0xa7:0xa5;
}
Result startEncounter(State& s,int guardian=-1,bool arena=false,unsigned arenaTier=0){if(s.pendingRecruitId||s.battle.phase!=BattlePhase::None||s.event.type!=EncounterType::None)return result(Error::Busy,"Finish the current encounter first.");if(!s.partyCount)return result(Error::NoParty,"Choose a trail team at home.");if(!partyAwake(s))return result(Error::Sleeping,"Your companions are sleeping.");if(allDown(s))return result(Error::NoTarget,"Your team needs revival or a full rest.");if(guardian<0&&!arena&&!s.encounterTickets)return result(Error::NeedItem,"Keep exploring to meet another monster.");Result r=result(Error::None,"A wild companion appeared!",Changed|Encounter);if(!s.chapter.region&&guardian<0&&!arena&&s.completedEncounters>=3){const unsigned roll=random(s)%100;if(roll>=72){--s.encounterTickets;s.event={};s.event.id=s.nextBattleId++;const unsigned visitor=roll<82?0:random(s)%6;s.event.type=roll<82?EncounterType::Cache:visitor==5?EncounterType::Merchant:EncounterType::Clue;s.event.detail=roll>=82&&visitor<5?visitor:0;s.interactUntilSecond=s.elapsedSecond+15;std::snprintf(r.message,112,"%s",s.event.type==EncounterType::Cache?"An old road cache bears a faded lantern crest.":s.event.type==EncounterType::Merchant?"A traveling merchant stops to offer supplies.":travelerOffer(s.event.detail));return r;}}s.world.guardianState=0xa0|((s.world.guardianState&0xf0)==0xa0?(s.world.guardianState&7):0)|(guardian>=0&&s.world.guardianDefeated[guardian]?8:0);unsigned level=0;for(unsigned i=0;i<s.partyCount;i++){auto& m=s.monsters[s.party[i]];level+=m.level;m.hunger=std::min<unsigned>(100,m.hunger+4);m.playNeed=std::min<unsigned>(100,m.playNeed+2);if(m.hunger>80)m.bond=m.bond>3?m.bond-3:0;}level=std::max(1u,level/s.partyCount- (level/s.partyCount>2?2:0));enableCompanionRules(s);auto& b=s.battle;b={};b.reserved[0]=featuredPartySlot(s);b.reserved[1]=0xd1;for(unsigned i=0;i<s.partyCount;++i){const auto& m=s.monsters[s.party[i]];if((m.conditionTag==0xa5||m.conditionTag==0xa7)){b.shields[i]=m.persistentShield;b.shieldRounds[i]=m.persistentShieldTurns;}}if(!s.monsters[s.party[b.reserved[0]]].hp)b.reserved[1]=0xd2;b.id=s.nextBattleId++;b.phase=(guardian<0&&!arena)?BattlePhase::Waiting:BattlePhase::Manual;b.arena=arena;b.autoAtSecond=s.elapsedSecond+15;b.round=1;b.guardian=guardian>=0;b.guardianIndex=guardian>=0?guardian:0;
 if(guardian>=0){b.enemySpecies=guardians[guardian];b.enemyLevel=guardianLevels[guardian];b.recruitEligible=1;}else if(arena){const auto& cup=kTownArenas[arenaTier];b.guardianIndex=arenaTier;b.benchCount=2;b.enemySpecies=cup.opponents[0];b.benchSpecies[0]=cup.opponents[1];b.benchSpecies[1]=cup.opponents[2];b.enemyLevel=b.benchLevels[0]=b.benchLevels[1]=cup.level;b.recruitEligible=0;std::snprintf(r.message,sizeof(r.message),"%s: three opponents. Win for %u party XP.",cup.name,cup.xp);}else{const unsigned h=tileHabitat(s.world.x,s.world.y),floor[]={1,6,12,18};level=std::min(100u,floor[h]+(road(s.world.x,s.world.y)?0u:2u)+(s.world.x+s.world.y)%3);--s.encounterTickets;std::uint8_t pool[3];const unsigned n=nearbySpecies(s,pool);unsigned total=0;for(unsigned i=0;i<n;++i)total+=wildEncounterWeight(s,pool[i]);unsigned pick=random(s)%std::max(1u,total);b.enemySpecies=1;for(unsigned i=0;i<n;++i){const unsigned weight=wildEncounterWeight(s,pool[i]);if(pick<weight){b.enemySpecies=pool[i];break;}pick-=weight;}unsigned weakest=100000;for(unsigned slot=0;slot<s.partyCount;++slot){const auto& pet=s.monsters[s.party[slot]];if(!pet.hp||pet.sleeping||pet.hibernating)continue;const auto st=stats(pet);weakest=std::min(weakest,unsigned(st.hp)+st.attack+st.magic+st.defense);}
 // Roll a growth stage within the existing habitat/time species pool.
 // Terrain still raises the level within that stage; the party power budget
 // below protects weak teams instead of forcing every wild catch to adulthood.
 const unsigned stage=random(s)%3;
 static constexpr unsigned minimum[]={1,10,20},maximum[]={9,19,40};
 level=std::min<unsigned>(maximum[stage],std::max(minimum[stage],level)+random(s)%(maximum[stage]-minimum[stage]+1));
 const bool early=s.wildVictories<10;const unsigned budget=weakest==100000?1:weakest*(early?55u:80u)/100;
 while(level>1&&encounterPower(b.enemySpecies,level)>budget)--level;
 b.enemyLevel=s.chapter.region?chapterEncounterLevel(s,level):level;b.recruitEligible=1;}
 b.enemyMaxHp=battleEnemyStats(b).hp;if(!s.chapter.region&&!b.guardian&&!b.arena&&!silverWild(b)&&!experiencedTrail(s))b.enemyMaxHp=b.enemyMaxHp/2;b.enemyHp=b.enemyMaxHp;b.enemyMp=battleEnemyStats(b).mp;return r;
}
void awakeMinute(State& s){for(unsigned i=0;i<s.monsterCount;i++){auto& m=s.monsters[i];if(m.hibernating||m.sleeping)continue;if(inParty(s,i)) setAwayMinutes(m,0);
 else {const unsigned away=std::min(1000000u,awayMinutes(m.masterAwayAwakeMinutes)+1);setAwayMinutes(m,away);
   if(away>=4320&&(away-4320)%1440==0&&m.bond) --m.bond;}
 if(tickCareClock(m.awakeHungerMinutes,30)){m.hunger=std::min<unsigned>(100,m.hunger+1);}if(tickCareClock(m.awakePlayMinutes,45)){m.playNeed=std::min<unsigned>(100,m.playNeed+1);}}
 if((s.wallMinute+1)%30==0)for(unsigned i=0;i<s.partyCount;++i)for(unsigned j=i+1;j<s.partyCount;++j){auto& a=s.monsters[s.party[i]];auto& b=s.monsters[s.party[j]];if(!a.sleeping&&!b.sleeping&&!a.hibernating&&!b.hibernating){auto* friendship=pair(s,a.id,b.id,false);if(friendship)friendship->value=std::min(100u,unsigned(friendship->value)+1);}}
 for(unsigned i=0;i<s.affectionCount;i++){auto& p=s.affection[i];const int a=findMonster(s,p.a),b=findMonster(s,p.b);if(a<0||b<0)continue;if(s.monsters[a].hibernating||s.monsters[b].hibernating||s.monsters[a].sleeping||s.monsters[b].sleeping)continue;if(inParty(s,a)==inParty(s,b)){p.separatedAwakeMinutes=0;continue;}if(p.separatedAwakeMinutes<1000000)++p.separatedAwakeMinutes;if(p.separatedAwakeMinutes>=4320&&(p.separatedAwakeMinutes-4320)%1440==0)p.value=p.value>5?p.value-5:0;}}
Result breedingCheck(const State& s,unsigned a,unsigned b,const FamilyArchive* archive){if(a>=s.monsterCount||b>=s.monsterCount||a==b)return result(Error::Invalid,"Choose two different companions.");if(busy(s)||s.event.type!=EncounterType::None)return result(Error::Busy,"Finish your encounter first.");if(!chapterBreedingAvailable(s)&&(currentTown(s)!=2||!s.world.inTown||!s.breederUnlocked))return result(Error::Locked,"Meet the breeder in Mossmarket or your Magic Stable.");if(!chapterResidentLocal(s,a)||!chapterResidentLocal(s,b))return result(Error::Locked,"Bring both parents to this base.");if(s.monsterCount+2>kMaxMonsters||s.lineageCount+2>kMaxLineage||s.nextMonsterId>std::numeric_limits<EntityId>::max()-2)return result(Error::Capacity,"Keep two nursery spaces free, in case of twins.");const auto& x=s.monsters[a];const auto& y=s.monsters[b];if(x.sleeping||y.sleeping)return result(Error::Sleeping,"Let your companions wake before breeding.");if(x.stage!=3||y.stage!=3)return result(Error::NotAdult,"Both parents must be Adults.");if(x.hibernating||y.hibernating)return result(Error::Sleeping,"Wake both parents from deep sleep before breeding.");if(x.sex==y.sex)return result(Error::SameSex,"Breeding needs an Adult male and female.");if(x.bred||y.bred||x.partnerId||y.partnerId)return result(Error::AlreadyPaired,"Each companion has one lifetime breeding partnership.");if(s.archiveHead.sequence){bool relation=true;if(!archive||archive->related(s.gameUuid,s.archiveHead,x.id,y.id,relation)!=ArchiveStatus::Ok)return result(Error::ArchiveUnavailable,"Family records are unavailable. Nothing was spent.");if(relation)return result(Error::Related,"These companions share family. Choose unrelated parents.");}else if(related(s,x.id,y.id,archive))return result(Error::Related,"These companions share family. Choose unrelated parents.");for(unsigned i=0;i<s.lineageCount;++i)if((s.lineage[i].id==x.id||s.lineage[i].id==y.id)&&s.lineage[i].generation==std::numeric_limits<std::uint64_t>::max())return result(Error::Capacity,"Family records have reached storage capacity.");if(s.inventory.food<kNestingFoodCost)return result(Error::NeedItem,"Bring two meals for a nesting attempt.");return result();}
void finishResult(State& s,Result& r){if(r.error==Error::None){enableCompanionRules(s);clampStatCaps(s);r.events|=Changed;sealState(s);}}
} // namespace

bool isEgg(const Monster& m){return m.conditionTag==0xe6&&m.persistentShield==0xe661;}
bool eggBlessingUsed(const Monster& m){return isEgg(m)&&m.persistentShieldTurns==1;}
bool eggBlessingAvailable(const State& s,const Monster& m){return isEgg(m)&&(!eggBlessingUsed(m)||s.wallMinute/1440>m.careDay);}
bool perfectIVs(const Monster& m){return (m.grade&0xc0)==0xc0;}
unsigned breedingDepth(const Monster& m){return m.grade&0x80?m.grade&63:std::min(10u,unsigned(m.grade));}
unsigned magicPower(const Monster& m,unsigned base){return base*(100+stats(m).magic)/100;}
namespace {void upgradePet(Monster& m){ensureMonsterPassives(m);if(m.grade&0x80)return;const auto old=stats(m);m.grade=0x80|std::min(63u,unsigned(m.grade));const auto next=stats(m);const auto fraction=[](unsigned n,unsigned before,unsigned after){return std::uint16_t(n?std::max(1u,std::min(after,(n*after+before/2)/std::max(1u,before))):0);};m.hp=fraction(m.hp,old.hp,next.hp);m.mp=std::min<unsigned>(next.mp,(unsigned(m.mp)*next.mp+old.mp/2)/std::max(1u,unsigned(old.mp)));m.sleepStartHp=fraction(m.sleepStartHp,old.hp,next.hp);m.sleepStartMp=std::min<unsigned>(next.mp,(unsigned(m.sleepStartMp)*next.mp+old.mp/2)/std::max(1u,unsigned(old.mp)));}}
Result upgradeProgression(State& s){
 auto r=result();
 // Older Zoom saves can retain a campsite at a destination that forbids it.
 // Repair only that flag; never move, wake, heal or replace a companion.
 if(s.world.camp&&(s.world.inTown||currentTown(s)>=0||s.world.y*9+s.world.x==70||(s.world.x==8&&s.world.y>=4))){
  s.world.camp=0;r.events|=Changed;sealState(s);
 }
 // Existing wild battles may carry the retired early-game invitation lock.
 // Change only eligibility; preserve combat progress, HP and prior attempts.
 if((s.battle.phase==BattlePhase::Waiting||s.battle.phase==BattlePhase::Manual||s.battle.phase==BattlePhase::Won)&&!s.battle.arena&&!s.battle.recruitmentTried&&!s.battle.recruitEligible){s.battle.recruitEligible=1;r.events|=Changed;sealState(s);}
 if(s.battle.phase!=BattlePhase::None||s.pendingRecruitId)return r;
 for(unsigned i=0;i<s.monsterCount;++i)if(!(s.monsters[i].grade&0x80)||s.monsters[i].passiveCount<2){upgradePet(s.monsters[i]);r.events|=Changed;}
 if(r.events&Changed)sealState(s);
 return r;
}
unsigned enemyShieldStrength(const Battle& b){return enemySkillsReady(b)?b.enemyShield:0;}
bool playerDrowsy(const Battle& b){return enemySkillsReady(b)&&(b.enemySkillFlags&4);}
std::uint8_t battleEnemyStage(const Battle& b){return b.guardian||b.arena?3:b.enemyLevel>=20?3:b.enemyLevel>=10?2:1;}
Stats stats(const Monster& m){return calculatedStats(m,true);}
void restoreCare(Monster& m){const auto st=stats(m);m.hp=st.hp;m.mp=st.mp;m.hunger=m.playNeed=0;m.cleanliness=100;setCareReserve(m.awakeHungerMinutes,100);setCareReserve(m.awakePlayMinutes,100);m.persistentShield=0;m.persistentShieldTurns=0;m.conditionTag=0xa5;}
CareMeters careMeters(const Monster& m){return {100u-std::min(100u,unsigned(m.hunger)),100u-std::min(100u,unsigned(m.playNeed)),careReserve(m.awakeHungerMinutes),careReserve(m.awakePlayMinutes),std::min(100u,unsigned(m.cleanliness)),std::min(100u,unsigned(m.bond))};}
bool atHome(const State& s){if(s.chapter.region)return chapterAtBase(s);return s.world.x==4&&s.world.y==4;}
int currentTown(const State& s){if(s.chapter.region)return -1;for(int i=0;i<3;i++)if(s.world.x==townX[i]&&s.world.y==townY[i])return i;return -1;}
bool canPitchCamp(const State& s) {
 const unsigned cell=s.world.y*9+s.world.x;
 // A carrier becoming KO must not strand a saved team on restricted terrain.
 // Emergency rest is only on the already occupied tile, never an entry pass.
 const auto required=s.chapter.region?chapterTileSkill(s.chapter.region,s.world.x,s.world.y):tileRideSkill(s.world.x,s.world.y);
 const bool emergency=required&&rideCarrierForTile(s,s.world.x,s.world.y)==kNoIndex;
 return (s.chapter.region||(cell!=70&&!(s.world.x==8&&s.world.y>=4))||emergency)&&!s.world.inTown && currentTown(s)<0 && s.battle.phase==BattlePhase::None &&
        s.event.type==EncounterType::None && !s.pendingRecruitId &&
        (canEnterTile(s,s.world.x,s.world.y)||emergency);
}

unsigned shopItemStars(ShopItem item){static constexpr unsigned stars[]={1,1,2,3,1,2,1,3,1};const auto i=unsigned(item);return i<unsigned(ShopItem::Count)?stars[i]:0;}
ShopOffer shopOffer(const State& s,ShopItem item){
 static constexpr const char* names[]={"Food","Meat","Glazed Meat","Star Roast","Herb","Ether","Bond Gift","Revival seed","Wing"};
 static constexpr std::uint16_t prices[]={8,12,30,180,15,18,15,250,20};
 static constexpr unsigned merchantTier[]={0,0,1,3,0,1,0,1,0};
 const unsigned index=unsigned(item);if(index>=unsigned(ShopItem::Count))return {"",0,false};
 bool available=false;
 if(!busy(s)&&(s.event.type==EncounterType::None||s.event.type==EncounterType::Merchant)){
  if(s.event.type==EncounterType::Merchant){unsigned progress=0;for(unsigned t=0;t<3;++t)progress+=s.world.guardianDefeated[t]!=0;available=progress>=merchantTier[index];}
  else{const int town=currentTown(s);available=town>=0&&s.world.inTown&&s.world.guardianDefeated[town]&&shopItemStars(item)<=(town==0?1u:2u);}
 }
 return {names[index],prices[index],available};
}
unsigned shopOwned(const State& s,ShopItem item){const unsigned counts[]={s.inventory.food,s.inventory.treats[0],s.inventory.treats[1],s.inventory.treats[2],s.inventory.medicine,s.inventory.ether,s.inventory.gifts,revivalCount(s),s.inventory.feathers};const auto i=unsigned(item);return i<unsigned(ShopItem::Count)?counts[i]:0;}
unsigned shopBuyLimit(const State& s,ShopItem item){const auto offer=shopOffer(s,item);return offer.available&&offer.price?std::min(60000u-shopOwned(s,item),unsigned(s.inventory.gold)/offer.price):0;}
const char* travelerName(unsigned id){static const char* names[]={"Mira - Dancer","Tansy - Mapmaker","Bram - Trail Cook","Lark - Seeker","Wizzle - Blessing Wizard"};return names[id%5];}
const char* travelerOffer(unsigned id){static const char* words[]={"A dance to lift your companions' spirits?","Some supplies for your journey!","Try a rare meal from my cooking pot!","Pick a square. I can carry you where your team can travel.","Come closer... a small blessing for your companions."};return words[id%5];}
void naturalPassivePlan(unsigned species,std::uint8_t out[2]){
 static constexpr std::uint8_t plans[kSpeciesCount][2]={{0,3},{1,5},{3,6},{7,6},{4,5},{2,1},{5,0},{4,2},{4,6},{1,8},{6,1},{5,7},{3,7},{2,3},{4,3},{0,6},{7,4},{0,4},{2,6},{1,3},{5,2},{1,4},{1,8},{0,4},{3,6},{1,7},{2,3},{1,4},{1,6},{5,0},{4,6},{7,2},{1,2},{3,7},{5,4},{7,1},{2,5},{3,6},{6,3},{4,7},{3,6},{1,5},{0,4},{3,7},{4,7},{1,5},{1,6},{3,0},{1,7},{4,5},{2,0},{0,4},{1,8},{3,7},{5,0},{6,3},{7,6},{4,6},{7,5},{4,5}};
 out[0]=species<kSpeciesCount?plans[species][0]:0;out[1]=species<kSpeciesCount?plans[species][1]:3;
}
void ensureMonsterPassives(Monster& m){if(m.species>=kSpeciesCount||m.passiveCount>=2)return;std::uint8_t plan[2];naturalPassivePlan(m.species,plan);for(auto trait:plan){bool has=false;for(unsigned i=0;i<m.passiveCount;++i)has|=m.passives[i]==trait;if(!has&&m.passiveCount<2)m.passives[m.passiveCount++]=trait;}}
const char* speciesCombatRole(unsigned species){static const char* roles[kSpeciesCount]={"Steadfast healer","Swift skirmisher","Patient healer","Dreamweaving support","Armored bruiser","Quick fire caster","Physical brawler","Furnace defender","Bulwark","Fast disruptor","Tricky sustain","Aggressive controller","Wind trickster","Flame healer","Healing guardian","Dream healer","Wind guardian","Dream bulwark","Burst caster","Swift wish healer","Crystal artillery","Evasive survivor","Nimble toolbreaker","Meteor bulwark","Lamplight healer","Binding rigger","Steam recovery","Magnetic evader","Tempo conductor","Charging bruiser","Patient counterguard","Precision caster","Gale courier","Quiet cleanser","Armor breaker","Gravity controller","Charged artillery","Night garden healer","Starlight sustain","Observatory commander","Gentle reef healer","Leaping striker","Patient reef defender","Kelp caretaker","Stubborn guard","Sandy skirmisher","Ribbon tempo","Pearl healer","Ink controller","Spined counterguard","Vent brawler","Anchored bulwark","Rift punisher","Resonant supporter","Heavy breaker","Deep-water cleanser","Radiant protector","Pressure custodian","Crossworld tactician","Armored venom fighter"};return species<kSpeciesCount?roles[species]:"Companion";}
void grantBonusExperience(Monster& m,unsigned amount,Result& r){if(!amount||isEgg(m)||m.level>=kMaxLevel)return;levelUp(m,amount);grow(m,0,r);r.events|=Changed;}
void grantExactBonusExperience(Monster& m,unsigned amount,Result& r){if(!amount||isEgg(m)||m.level>=kMaxLevel)return;levelUp(m,amount,false);grow(m,0,r);r.events|=Changed;}
unsigned experienceEarned(const Monster& before,const Monster& after){if(after.level<before.level)return 0;unsigned total=after.xp;for(unsigned lv=before.level;lv<after.level;++lv)total+=20+10*lv;return total>before.xp?total-before.xp:0;}
unsigned arenaClearedMask(const State& s){return (s.arenaProgress&0xfffffff8u)==0xa1200000u?s.arenaProgress&7u:0;}
bool arenaCupUnlocked(const State& s,unsigned cup){return cup<3&&(arenaClearedMask(s)&((1u<<cup)-1))==((1u<<cup)-1);}
unsigned featuredPartySlot(const State& s){return s.companionRulesTag==kCompanionRulesTag&&s.featuredSlot<s.partyCount?s.featuredSlot:0;}
unsigned activeBattleSlot(const State& s){return (s.battle.reserved[1]==0xd1||s.battle.reserved[1]==0xd2)&&s.battle.reserved[0]<s.partyCount?s.battle.reserved[0]:featuredPartySlot(s);}
bool battleItemUsed(const State& s){return (s.battle.commandMask&0x80)!=0;}
bool needsReplacement(const State& s){return s.battle.reserved[1]==0xd2||((s.battle.phase==BattlePhase::Waiting||s.battle.phase==BattlePhase::Manual)&&s.partyCount&&(!s.monsters[s.party[activeBattleSlot(s)]].hp||s.monsters[s.party[activeBattleSlot(s)]].sleeping));}
namespace { constexpr std::uint64_t kInnTag=0xe700000000000000ull,kBedSleepTag=0xe800000000000000ull,kOutdoorSleepTag=0xe900000000000000ull,kInnDeadlineMask=0x00ffffffffffffffull; }
bool innResting(const Monster& m){return m.sleeping&&(m.wakeLockedUntilMinute&~kInnDeadlineMask)==kInnTag;}
bool innShortRestAvailable(const State& s){
 const unsigned sinceWake=(s.wallMinute%1440+1440-s.settings.wakeMinute)%1440;
 const unsigned awakeWindow=(s.settings.bedMinute+1440-s.settings.wakeMinute)%1440;
 return sinceWake<awakeWindow&&awakeWindow-sinceWake>10;
}
bool innOvernightResting(const State& s){
 if(!s.world.inTown||currentTown(s)<0)return false;
 for(unsigned slot=0;slot<s.partyCount;++slot){const auto& m=s.monsters[s.party[slot]];if(m.sleeping&&m.wakeLockedUntilMinute==kBedSleepTag)return true;}
 return false;
}
unsigned innSecondsRemaining(const State& s){unsigned left=0;for(unsigned i=0;i<s.partyCount;++i){const auto& m=s.monsters[s.party[i]];if(innResting(m)){const auto end=m.wakeLockedUntilMinute&kInnDeadlineMask;left=std::max(left,unsigned(std::min<std::uint64_t>(kInnRestSeconds,end>s.elapsedSecond?end-s.elapsedSecond:0)));}}return left;}
unsigned revivalCount(const State& s){return s.companionRulesTag==kCompanionRulesTag?s.inventory.revivals:0;}
std::uint8_t tileHabitat(std::uint8_t x,std::uint8_t y){return x>=6?(y<=3?1:2):y>=6?3:0;}
bool isTrailRoad(unsigned x,unsigned y){return x<9&&y<9&&road(x,y);}
TrailLand trailLand(unsigned x,unsigned y){
 if((x==4&&(y==1||y==4))||(x==7&&y==4)||(x==2&&y==7))return TrailLand::Town;
 // Open southern sea has no roads or boardwalk bypass.
 if(y==8)return TrailLand::Water;
 if((x==0&&y<=1)||(x==1&&y==0))return TrailLand::Toxic;
 if(x>=6)return TrailLand::Mountain;
 // Inland dunes leave the north road, old beacon and toxic corner intact.
 // Dune is obtainable from the warm meadow edge before entering this patch.
 if(x>=1&&x<=3&&y>=1&&y<=2)return TrailLand::Desert;
 const unsigned h=tileHabitat(x,y);
 return h==1?(x==8?TrailLand::Mountain:TrailLand::Desert):h==2?TrailLand::Mountain:h==0&&((x+y)%3)?TrailLand::Forest:TrailLand::Meadow;
}
RideSkills speciesTravelSkills(unsigned species){
 constexpr RideSkills surf=unsigned(RideSkill::Surf),climb=unsigned(RideSkill::Climb),dune=unsigned(RideSkill::Dune),mire=unsigned(RideSkill::Mire);
 // Gear's historic water/mountain/toxic access and Ember's desert access are
 // retained at every growth stage. Abacrab is a starting-area wild catch.
 static constexpr RideSkills skills[kSpeciesCount]={
  0,0,climb,mire,climb,dune,dune|climb,dune|climb,
  surf|climb|mire,surf|climb|mire,surf|mire,mire,surf,
  dune|surf,surf|climb|mire,climb,climb,surf|mire,
  dune|climb,climb,surf|climb|dune|mire,surf|climb|mire,
  0,climb,0,0,0,climb,0,climb,surf,0,0,0,0,0,0,0,0,0,
  0,0,surf,0,0,0,surf,0,0,0,climb,surf,0,0,0,0,0,0,0,
  dune
 };
 return species<kSpeciesCount?skills[species]:0;
}
unsigned rideSpeedMultiplier(const Monster& m){return m.species==6?2u:1u;}
const char* rideSkillName(RideSkill skill){
 switch(skill){case RideSkill::Surf:return "Surf";case RideSkill::Climb:return "Climb";case RideSkill::Dune:return "Dune";case RideSkill::Mire:return "Toxic Walk";}
 return "Ride";
}
const char* rideSkillDescription(RideSkill skill){
 switch(skill){
 case RideSkill::Surf:return "Carries you across open water while awake and healthy in your party.";
 case RideSkill::Climb:return "Carries you over rocky mountain paths and the Copperbell approach. Abacrab knows this from any age.";
 case RideSkill::Dune:return "Carries you safely over desert sands while awake and healthy in your party.";
 case RideSkill::Mire:return "Carries you through the toxic wastes while awake and healthy in your party.";
 }
 return "A travel ability separate from combat passives.";
}
RideSkills tileRideSkill(unsigned x,unsigned y){
 if(x>8||y>8)return 0;
 // Copperbell's rocky entrance needs Climb; other marked roads retain their
 // historical safe access. Story gates are checked separately.
 if(y==4&&(x==6||x==7))return unsigned(RideSkill::Climb);
 if(road(x,y)||(x==1&&y==2)||(x==7&&y==7))return 0;
 switch(trailLand(x,y)){
 case TrailLand::Water:return unsigned(RideSkill::Surf);
 case TrailLand::Mountain:return unsigned(RideSkill::Climb);
 case TrailLand::Desert:return unsigned(RideSkill::Dune);
 case TrailLand::Toxic:return unsigned(RideSkill::Mire);
 default:return 0;
 }
}
bool canRide(const State& s,unsigned resident){
 if(resident>=s.monsterCount||resident>=kMaxMonsters)return false;
 const auto& m=s.monsters[resident];
 if(!m.hp||m.sleeping||m.hibernating||isEgg(m)||!speciesTravelSkills(m.species))return false;
 for(unsigned slot=0;slot<std::min<unsigned>(s.partyCount,kPartySize);++slot)if(s.party[slot]==resident)return true;
 return false;
}
std::uint8_t rideCarrierForTile(const State& s,unsigned x,unsigned y,EntityId preferred){
 if(x>8||y>8)return kNoIndex;
 const auto required=s.chapter.region?chapterTileSkill(s.chapter.region,x,y):tileRideSkill(x,y);
 const auto eligible=[&](unsigned resident){return canRide(s,resident)&&(!required||(speciesTravelSkills(s.monsters[resident].species)&required));};
 if(preferred)for(unsigned slot=0;slot<std::min<unsigned>(s.partyCount,kPartySize);++slot){const unsigned resident=s.party[slot];if(resident<s.monsterCount&&s.monsters[resident].id==preferred&&eligible(resident))return resident;}
 if(!required)return kNoIndex;
 const unsigned featured=featuredPartySlot(s);
 if(featured<s.partyCount&&featured<kPartySize&&eligible(s.party[featured]))return s.party[featured];
 for(unsigned slot=0;slot<std::min<unsigned>(s.partyCount,kPartySize);++slot)if(eligible(s.party[slot]))return s.party[slot];
 return kNoIndex;
}
namespace {
void trailSupplies(State& s,std::uint64_t before,unsigned steps){
 // Absolute step milestones retain progress across tiny batches and save/reload.
 // The land walked on at each milestone chooses its supplies, without combat RNG.
 const auto land=s.chapter.region?chapterLand(s.chapter.region,s.world.x,s.world.y):trailLand(s.world.x,s.world.y);
 auto gain=[&](std::uint16_t& item,unsigned every){const auto count=(before+steps)/every-before/every;item=std::min<std::uint64_t>(60000,item+count);};
 auto& v=s.inventory;
 switch(land){
 case TrailLand::Forest:gain(v.wood,300);gain(v.food,600);gain(v.treats[0],900);break;
 case TrailLand::Meadow:gain(v.food,300);gain(v.wood,600);gain(v.treats[0],900);break;
 case TrailLand::Toxic:gain(v.dust,300);gain(v.stone,600);gain(v.treats[0],900);break;
 case TrailLand::Mountain:gain(v.stone,300);gain(v.dust,600);gain(v.treats[0],900);break;
 case TrailLand::Desert:gain(v.dust,300);gain(v.stone,600);gain(v.food,900);break;
 case TrailLand::Water:gain(v.food,300);gain(v.dust,600);gain(v.treats[0],900);break;
 default:gain(v.wood,300);gain(v.stone,600);gain(v.dust,900);break;
 }
 gain(v.feathers,1200);
}
}
const char* guardianFoodClue(unsigned town){
 static const char* clues[]={
  "Hmph! Winning does not make you the better cook. My favorite? Glazed Meat, sticky and warm. I love a good kitchen smell.",
  "A fine scrap! Still, you cannot impress my appetite with raw scraps. I love a Star Roast, smoky from a proper cooking fire.",
  "You won that round. My stomach remains undefeated! A Star Roast with a rich glaze... now that deserves my attention."};
 return town<3?clues[town]:"Something smells good along this trail.";
}
const char* guardianFoodClue(const State& s){
 if(s.chapter.region&&s.battle.guardian){
  if(s.battle.enemySpecies==39)return "A sound course deserves a Star Roast. Navigation is hungry work!";
  if(s.battle.enemySpecies==57)return "A proper crew runs on Glazed Meat. Present it smartly; I may inspect your berth.";
 }
 return guardianFoodClue(s.battle.guardianIndex);
}
bool guardianRecruited(const State& s,unsigned town){return town<3&&(s.world.guardianState&0xf0)==0xa0&&(s.world.guardianState&(1u<<town));}
bool guardianRematch(const State& s){return s.battle.guardian&&(s.world.guardianState&0xf0)==0xa0&&(s.world.guardianState&8);}
unsigned battleExperiencePool(const State& s){const auto& b=s.battle;if(guardianRematch(s))return 0;return b.arena?(b.guardianIndex<3?kTownArenas[b.guardianIndex].xp:0):b.guardian?35:silverWild(b)?2500:25;}
std::uint8_t guardianSpecies(unsigned town){return town<3?guardians[town]:kNoIndex;}
static_assert(offsetof(World,guardianState)==5&&offsetof(World,stepRemainder)==6&&sizeof(World)==342,"Guardian flags must reuse old padding");
bool canEnterTile(const State& s,std::uint8_t x,std::uint8_t y){
 if(s.chapter.region)return chapterCanEnter(s,x,y);
 if(x>8||y>8)return false;
 if(x==2&&y==7&&(!s.world.guardianDefeated[0]||!s.world.guardianDefeated[1]))return false;
 // Old saves could reach Copperbell over a road with no climber. They may
 // leave west, but cannot use that one-way recovery to enter from the west.
 if(s.world.x==7&&s.world.y==4&&x==6&&y==4)return true;
 return !tileRideSkill(x,y)||rideCarrierForTile(s,x,y)!=kNoIndex;
}
bool isTrailShore(unsigned x,unsigned y){return x<9&&y==7&&trailLand(x,y)!=TrailLand::Town;}
namespace {
struct WildPool {std::uint8_t species[3],weights[3];};
unsigned wildPeriod(const State& s){const unsigned hour=s.wallMinute%1440/60;return hour>=6&&hour<10?0:hour>=10&&hour<20?1:2;}
WildPool habitatPool(unsigned x,unsigned y,unsigned period){
 if(x>8||y>8)return {{255,255,255},{0,0,0}};
 static constexpr WildPool meadow[]={{{0,1,11},{35,55,10}},{{1,0,11},{40,40,20}},{{11,0,1},{55,35,10}}};
 static constexpr WildPool forest[]={{{1,2,11},{60,30,10}},{{2,1,11},{45,35,20}},{{11,2,1},{55,25,20}}};
 static constexpr WildPool mountain[]={{{1,6,255},{60,40,0}},{{6,1,255},{60,40,0}},{{9,6,1},{55,35,10}}};
 static constexpr WildPool desert[]={{{59,5,6},{50,35,15}},{{59,5,6},{60,25,15}},{{59,6,5},{45,40,15}}};
 static constexpr WildPool dryEdge[]={{{5,1,0},{50,35,15}},{{5,0,11},{65,20,15}},{{5,11,1},{35,50,15}}};
 static constexpr WildPool shore[]={{{10,8,0},{54,16,30}},{{10,8,11},{60,16,24}},{{10,8,9},{60,16,24}}};
 if(isTrailShore(x,y))return shore[period];
 // Warm meadow edges beside the eastern foothills host Wickwyrm before any
 // travel ability is needed; no new desert tiles or progression gate added.
 if(x==5&&trailLand(x,y)==TrailLand::Meadow)return dryEdge[period];
 switch(trailLand(x,y)){
 case TrailLand::Toxic:return {{0,kSilverdrop,255},{12,1,0}};
 case TrailLand::Water:return {{10,8,255},{84,16,0}};
 case TrailLand::Forest:return forest[period];
 case TrailLand::Mountain:return mountain[period];
 case TrailLand::Desert:return desert[period];
 default:return meadow[period];
 }
}
}
SpeciesFieldGuide speciesFieldGuide(std::uint8_t species){
 SpeciesFieldGuide info{};if(species>=kSpeciesCount)return info;
 if(species>=22&&species<59){if(chapterRareSpecies(species))return info;info.habitats=(1u<<unsigned(TrailLand::Meadow))|(1u<<unsigned(TrailLand::Forest))|(1u<<unsigned(TrailLand::Mountain));info.periods=7;return info;}
 for(unsigned y=0;y<9;++y)for(unsigned x=0;x<9;++x){
  const unsigned habitat=isTrailShore(x,y)?kShoreHabitat:1u<<unsigned(trailLand(x,y));
  for(unsigned period=0;period<3;++period){const auto pool=habitatPool(x,y,period);for(unsigned i=0;i<3;++i)if(pool.weights[i]&&pool.species[i]==species){info.habitats|=habitat;info.periods|=1u<<period;}}
 }
 return info;
}
std::uint8_t nearbySpecies(const State& s,std::uint8_t out[3]){if(s.chapter.region)return chapterNearbySpecies(s,out);
 if(!out)return 0;
 const auto pool=habitatPool(s.world.x,s.world.y,wildPeriod(s));unsigned count=0;
 for(unsigned i=0;i<3;++i)if(pool.weights[i]&&pool.species[i]<kSpeciesCount)out[count++]=pool.species[i];
 return count;
}
std::uint8_t wildEncounterWeight(const State& s,std::uint8_t species){if(s.chapter.region){std::uint8_t pool[3];chapterNearbySpecies(s,pool);for(unsigned i=0;i<3;++i)if(pool[i]==species)return 5-i;return 0;}
 const auto pool=habitatPool(s.world.x,s.world.y,wildPeriod(s));
 for(unsigned i=0;i<3;++i)if(pool.species[i]==species)return pool.weights[i];
 return 0;
}

namespace { template<class S> bool relatedImpl(const S& s,EntityId a,EntityId b){const int ai=findMonster(s,a),bi=findMonster(s,b);if(ai<0||bi<0)return true;std::uint8_t aa[sizeof(s.lineage)/sizeof(s.lineage[0])+1]={},bb[sizeof(s.lineage)/sizeof(s.lineage[0])+1]={};aa[s.monsters[ai].lineageId]=1;bb[s.monsters[bi].lineageId]=1;for(int i=s.lineageCount;i>0;i--){const auto& n=s.lineage[i-1];if(aa[n.id]){aa[n.parentA]=n.parentA?1:aa[0];aa[n.parentB]=n.parentB?1:aa[0];}if(bb[n.id]){bb[n.parentA]=n.parentA?1:bb[0];bb[n.parentB]=n.parentB?1:bb[0];}}for(unsigned i=1;i<=s.lineageCount;i++)if(aa[i]&&bb[i])return true;return false;} }
namespace {
bool residentRelated(const State& s,EntityId a,EntityId b,bool& complete){
 bool aa[kMaxLineage]{},bb[kMaxLineage]{};complete=true;
 const auto mark=[&](EntityId id,bool* bits){if(!id)return;for(unsigned i=0;i<s.lineageCount;++i)if(s.lineage[i].id==id){bits[i]=true;return;}complete=false;};
 mark(a,aa);mark(b,bb);
 for(unsigned n=s.lineageCount;n>0;--n){const auto i=n-1;const auto& p=s.lineage[i];if(aa[i]){mark(p.parentA,aa);mark(p.parentB,aa);}if(bb[i]){mark(p.parentA,bb);mark(p.parentB,bb);}}
 for(unsigned i=0;i<s.lineageCount;++i)if(aa[i]&&bb[i])return true;
 return false;
}
}
bool related(const State& s,EntityId a,EntityId b,const FamilyArchive* archive){
 if(!a||!b)return true;
 if(s.archiveHead.sequence){bool value=true;if(!archive||archive->related(s.gameUuid,s.archiveHead,a,b,value)!=ArchiveStatus::Ok)return true;return value;}
 bool complete=false;const bool value=residentRelated(s,a,b,complete);return !complete||value;
}
std::uint8_t affection(const State& s,EntityId a,EntityId b,const FamilyArchive* archive){
 CoupleRecord p{};return lookupBond(s,a,b,archive,p)==ArchiveStatus::Ok?p.affection:0;
}
bool questRepeatAvailable(const State& s,std::uint8_t town){return town<3&&(!s.quests[town].completions||s.wallMinute/1440>s.quests[town].lastClaimDay);}
std::uint16_t questProgress(const State& s,std::uint8_t town){if(town>=3||!s.quests[town].accepted)return 0;const auto& q=s.quests[town];if(town==0)return std::min<unsigned>(3,s.inventory.wood)+std::min<unsigned>(2,s.inventory.stone);if(town==1)return std::min<std::uint64_t>(1200,s.totalSteps-q.startSteps);return std::min<unsigned>(3,s.wildVictories-q.startVictories);}
const SpellDefinition& spellDefinition(std::uint8_t spell){static const SpellDefinition unknown{"Unknown",SpellEffect::Damage,0,0,0,0,0,0,false};return spell<kSpellCount?spells[spell]:unknown;}
void naturalSpellPlan(std::uint8_t species,std::uint8_t out[kNaturalSpellLimit]){plannedNaturalSpells(species,out);}
SpellMask naturalSpellMask(std::uint8_t species){std::uint8_t plan[kNaturalSpellLimit];plannedNaturalSpells(species,plan);SpellMask mask=0;for(const auto spell:plan)if(spell<kSpellCount)mask|=1u<<spell;return mask;}
unsigned spellRequiredLevel(const Monster& m,unsigned spell){
 if(spell>=kSpellCount)return 101;
 // First-tier inherited spells are available to babies; higher tiers retain
 // their minimum level, including the species' randomized natural schedule.
 unsigned level=spells[spell].minLearnLevel<10?1:spells[spell].minLearnLevel;
 if(m.naturalHistory&(1u<<spell)){std::uint8_t plan[kNaturalSpellLimit];plannedNaturalSpells(m.species,plan);for(unsigned i=0;i<kNaturalSpellLimit;++i)if(plan[i]==spell&&m.naturalLearnLevels[i])level=std::max(level,unsigned(m.naturalLearnLevels[i]));}
 return level;
}
bool spellUnlocked(const Monster& m,unsigned spell){
 if(spell>=kSpellCount||!(m.spellHistory&(1u<<spell)))return false;
 const unsigned level=spellRequiredLevel(m,spell),stage=level>=20?3:level>=10?2:1;
 return m.level>=level&&m.stage>=stage;
}
SpellMask naturalHistoryMask(const Monster& m){return m.naturalHistory;}
std::uint8_t speciesStars(std::uint8_t species){if(species>=kSpeciesCount)return 0;if(species>=22){static constexpr std::uint8_t stars[]={1,1,1,1,1,1,2,2,2,2,2,2,3,3,3,3,4,4,1,1,1,1,1,1,2,2,2,2,2,2,3,3,3,3,4,4,5,2};return stars[species-22];}if(species>=19)return 4;if(kSpecies[species].breedOnly||species==2||species==9||species==11)return 3;return kSpecies[species].tier<=1?1:2;}
std::uint8_t wildEncounterWeight(std::uint8_t species){if(species==kSilverdrop)return 1;const auto stars=speciesStars(species);return stars==1?6:stars==2?2:0;}
bool speciesVisibleInCatalog(const State& s,std::uint8_t species){if(species>=22)return species<kSpeciesCount&&s.catalog[species];if(species==kSilverdrop)return s.catalog[species]!=0;return species<kSpeciesCount&&(species<19||s.catalog[species]||(s.knownRecipeHints&(1u<<(species==19?13:14))));}
SpellPlan breedingSpellOptions(const Monster& x,const Monster& y,unsigned pureA,unsigned pureB){
 SpellPlan result{};result.childSpecies=x.species;
 const unsigned exact=chapterBreedSpecies(x.species,y.species);
 if(exact!=kNoIndex)result.childSpecies=exact;else if(chapterRareSpecies(x.species)||chapterRareSpecies(y.species)){result.childSpecies=kNoIndex;return result;}
 for(const auto& recipe:kRecipes)if((recipe.parentA==x.species&&recipe.parentB==y.species)||(recipe.parentA==y.species&&recipe.parentB==x.species))result.childSpecies=recipe.child;
 // Both complete families must have nine pure Dewdrop breeding generations.
 if(x.species==0&&y.species==0&&std::min(pureA,pureB)>=9)result.childSpecies=kSilverdrop;
 plannedNaturalSpells(result.childSpecies,result.naturalSpells);
 result.inheritedMask=(x.spellHistory|y.spellHistory);for(unsigned spell=0;spell<kSpellCount;++spell)if(spells[spell].signature||(result.childSpecies==20&&spells[spell].stars<3))result.inheritedMask&=~(1u<<spell);
 result.needsSelection=bitCount(result.inheritedMask)>kInheritedSpellLimit;return result;
}
SpellPlan breedingSpellOptions(const State& s,std::uint8_t a,std::uint8_t b,const FamilyArchive* archive){
 if(a>=s.monsterCount||b>=s.monsterCount||a==b)return {};
 unsigned pureA=0,pureB=0;
 if(s.monsters[a].species==0&&s.monsters[b].species==0&&breedingDepth(s.monsters[a])>=9&&breedingDepth(s.monsters[b])>=9){std::map<EntityId,FamilyNode> nodes;
  for(unsigned i=0;i<s.monsterCount;++i){FamilyNode n{};if(familyNode(s,s.monsters[i].id,n,nullptr)==ArchiveStatus::Ok)nodes.emplace(n.id,n);}
  std::set<EntityId> wanted;auto need=[&](EntityId root){std::vector<EntityId> todo{root};std::set<EntityId> seen;while(!todo.empty()){auto id=todo.back();todo.pop_back();if(!id||!seen.insert(id).second)continue;auto at=nodes.find(id);if(at==nodes.end()){wanted.insert(id);continue;}todo.push_back(at->second.parentA);todo.push_back(at->second.parentB);}};
  need(s.monsters[a].id);need(s.monsters[b].id);
  if(archive){auto head=s.archiveHead;ArchiveBatch batch{};while(head.sequence&&!wanted.empty()){ArchiveRef previous{};if(archive->readBatch(s.gameUuid,head,batch,previous)!=ArchiveStatus::Ok)return {};for(unsigned j=batch.count;j>0;--j){const auto& record=batch.records[j-1];if(record.kind!=ArchiveRecordKind::Birth||!wanted.erase(record.birth.id))continue;nodes.emplace(record.birth.id,record.birth);need(record.birth.id);}head=previous;}}
  auto read=[&](EntityId id,FamilyNode& out){auto at=nodes.find(id);if(at==nodes.end())return ArchiveStatus::Missing;out=at->second;return ArchiveStatus::Ok;};bool completeA=true,completeB=true;pureA=pureSlimeDepth(s.monsters[a].id,read,&completeA);pureB=pureSlimeDepth(s.monsters[b].id,read,&completeB);if(!completeA||!completeB)return {};}
 return breedingSpellOptions(s.monsters[a],s.monsters[b],pureA,pureB);
}
unsigned bondGiftBonus(unsigned tier){static constexpr unsigned bonuses[]={0,25,75,150,300};return tier<=4?bonuses[tier]:0;}
unsigned perfectBreedChance(const Monster& a,const Monster& b,unsigned teamBond,unsigned giftTier,bool link,unsigned peerGiftTier){
 const unsigned bond=link?0:std::min(100u,teamBond);
 const unsigned loveA=std::min(100u,unsigned(a.bond)),loveB=std::min(100u,unsigned(b.bond));
 return 5+bond*bond/200+loveA*loveA/100+loveB*loveB/100+(perfectIVs(a)?20:0)+(perfectIVs(b)?20:0)+(link?25:0)+bondGiftBonus(giftTier)+(link?bondGiftBonus(peerGiftTier):0);
}
bool makeLinkEgg(Monster& out,const Monster& host,const Monster& guest,SpellMask inherited,std::uint64_t seed,unsigned ordinal,std::uint64_t wallMinute,unsigned giftTier,unsigned peerGiftTier,bool enhanced,unsigned pureA,unsigned pureB,bool crossRoute){
 if(giftTier>4||peerGiftTier>4)return false;
 if(host.species>=kSpeciesCount||guest.species>=kSpeciesCount||ordinal>1)return false;
 auto plan=breedingSpellOptions(host,guest,pureA,pureB);
 if((host.species==38&&guest.species==56)||(host.species==56&&guest.species==38)){if(!crossRoute)return false;plan.childSpecies=58;plannedNaturalSpells(58,plan.naturalSpells);plan.inheritedMask=host.spellHistory|guest.spellHistory;for(unsigned i=0;i<kSpellCount;++i)if(spells[i].signature)plan.inheritedMask&=~(1u<<i);}
 if(plan.childSpecies>=kSpeciesCount)return false;
 if((inherited&~plan.inheritedMask)||bitCount(inherited)>kInheritedSpellLimit)return false;
 if(plan.childSpecies==20&&!((host.species==19&&guest.species==18)||(host.species==18&&guest.species==19)))return false;
 std::uint32_t rng=static_cast<std::uint32_t>(seed^(seed>>32)^(0x9e3779b9u*(ordinal+1)));
 Monster m{};m.id=m.lineageId=ordinal+1;m.species=plan.childSpecies;m.sex=mixedRandom(rng)%2;m.stage=m.growthShownStage=1;m.level=1;
 const unsigned depth=std::min(63u,1+std::max(breedingDepth(host),breedingDepth(guest)));
 const unsigned chance=enhanced?perfectBreedChance(host,guest,0,giftTier,true,peerGiftTier):5+(perfectIVs(host)?20:0)+(perfectIVs(guest)?20:0);
 m.grade=0x80|depth|(mixedRandom(rng)%10000<chance?0x40:0);m.bond=60;m.hunger=m.playNeed=20;m.cleanliness=80;
 setCareReserve(m.awakeHungerMinutes,50);setCareReserve(m.awakePlayMinutes,50);assignLearnSchedule(m,mixedRandom(rng));m.careDay=static_cast<std::uint32_t>(wallMinute/1440);
 naturalPassivePlan(m.species,m.passives);m.passiveCount=2;
 const auto& local=ordinal?guest:host;if(local.passiveCount&&!hasPassive(m,static_cast<Passive>(local.passives[0])))m.passives[1]=local.passives[0];
 for(unsigned spell=0;spell<kSpellCount;++spell)if(inherited&(1u<<spell)){m.activeSpells[m.activeCount++]=spell;m.spellHistory|=1u<<spell;}
 m.spellHistory|=plan.inheritedMask;
 std::snprintf(m.nickname,sizeof(m.nickname),"%s",kSpecies[m.species].name);m.hibernating=1;m.conditionTag=0xe6;m.persistentShield=0xe661;
 const auto st=stats(m);m.hp=m.sleepStartHp=st.hp;m.mp=m.sleepStartMp=st.mp;out=m;return true;
}
State createGame(std::uint32_t seed,std::uint64_t minute){State s{};s.magic=kMagic;s.version=kSaveVersion;s.bytes=sizeof(State);s.rng=seed?seed:1;s.nextBattleId=1;s.nextMonsterId=1;s.gameUuid={0x4557543300000000ull|s.rng,(minute<<16)^s.rng^0x9e3779b97f4a7c15ull};s.wallMinute=std::min<std::uint64_t>(1000000000000ull,minute);s.settings={22*60,6*60,1,1};s.world.x=4;s.world.y=4;s.world.direction=0;s.inventory.food=6;s.inventory.gifts=2;s.inventory.treats[0]=4;s.inventory.treats[1]=1;s.inventory.medicine=3;s.inventory.ether=2;s.inventory.feathers=1;s.inventory.gold=60;s.encounterTickets=1;setAdultLevel(makeMonster(s,0,static_cast<Sex>(random(s)%2)),30);s.party[0]=0;s.partyCount=1;reveal(s);for(auto& m:s.monsters)if(m.id){m.sleeping=asleep(s.settings,minute);m.sleepStartHp=m.hp;m.sleepStartMp=m.mp;}enableCompanionRules(s);sealState(s);return s;}

Result breed(State& s,std::uint8_t a,std::uint8_t b,const Inheritance& choices,const FamilyArchive* archive){
 auto r=breedingCheck(s,a,b,archive);if(!r)return r;
 if(choices.giftTier>4)return result(Error::Invalid,"Choose a valid Bond Gift rarity.");
 if(choices.giftTier==1&&!s.inventory.gifts)return result(Error::NeedItem,"Bring a Bond Gift or choose no gift.");
 const auto x=s.monsters[a],y=s.monsters[b];const auto plan=breedingSpellOptions(s,a,b,archive);
 if(plan.childSpecies>=kSpeciesCount)return result(Error::ArchiveUnavailable,"Family records are unavailable. Nothing was spent.");
 if(plan.childSpecies==20)return result(Error::Locked,"Nythera requires Wishmane + Aurorook through Link breeding with another player.");
 Inheritance selected=choices;
 if(!selected.confirmed){
  if(selected.spellCount||selected.passiveCount)return result(Error::NeedSpellChoice,"Confirm the spells and passive to inherit.");
  if(plan.needsSelection)return result(Error::NeedSpellChoice,"Choose up to three inherited spells first.");
  for(unsigned spell=0;spell<kSpellCount;++spell)if(plan.inheritedMask&(1u<<spell))selected.spells[selected.spellCount++]=spell;
  if(x.passiveCount){selected.passives[0]=x.passives[0];selected.passiveCount=1;}
 }
 if(selected.spellCount>kInheritedSpellLimit||selected.passiveCount>1)return result(Error::Invalid,"Choose at most three inherited spells and one passive.");
 unsigned chosen=0;
 for(unsigned i=0;i<selected.spellCount;++i){const unsigned spell=selected.spells[i];if(spell>=kSpellCount||!(plan.inheritedMask&(1u<<spell))||(chosen&(1u<<spell)))return result(Error::Invalid,"Choose distinct spells from parental memory.");chosen|=1u<<spell;}
 for(unsigned i=0;i<selected.passiveCount;++i)if(selected.passives[i]>=kPassiveCount||(!hasPassive(x,static_cast<Passive>(selected.passives[i]))&&!hasPassive(y,static_cast<Passive>(selected.passives[i]))))return result(Error::Invalid,"Choose a passive known by a parent.");
 CoupleRecord courtship{};const auto bondStatus=lookupBond(s,x.id,y.id,archive,courtship);if(bondStatus!=ArchiveStatus::Ok&&bondStatus!=ArchiveStatus::Missing)return result(Error::ArchiveUnavailable,"Friendship records are unavailable. Nothing was spent.");
 const unsigned child=plan.childSpecies,fertility=kFertilityBasePermille+affection(s,x.id,y.id,archive)*kFertilityAffectionPermille/100;
 s.inventory.food-=kNestingFoodCost;
 if(random(s)%1000>=fertility){r=result(Error::None,"A quiet nesting visit. No egg this time; your companions remain unpaired.",Changed);finishResult(s,r);return r;}
 s.chapter.everBred=1;const bool twins=random(s)%100==0;const unsigned count=twins?2:1;
 if(choices.giftTier==1)--s.inventory.gifts;
 for(unsigned i=0;i<count;++i){
  auto& baby=makeMonster(s,child,static_cast<Sex>(random(s)%2),x.lineageId,y.lineageId);const unsigned depth=std::min(63u,1+std::max(breedingDepth(x),breedingDepth(y)));
  const unsigned team=affection(s,x.id,y.id,archive),chance=perfectBreedChance(x,y,team,choices.giftTier);
  baby.grade=0x80|depth|(random(s)%10000<chance?0x40:0);
  for(unsigned j=0;j<selected.spellCount;++j){baby.activeSpells[baby.activeCount++]=selected.spells[j];baby.spellHistory|=1u<<selected.spells[j];}
  baby.spellHistory|=plan.inheritedMask;
  for(unsigned j=0;j<selected.passiveCount;++j)if(!hasPassive(baby,static_cast<Passive>(selected.passives[j])))baby.passives[1]=selected.passives[j];
  const auto st=stats(baby);baby.hp=st.hp;baby.mp=st.mp;baby.hibernating=1;baby.conditionTag=0xe6;baby.persistentShield=0xe661;baby.persistentShieldTurns=0;r.monsterId=baby.id;
 }
 auto& ma=s.monsters[a];auto& mb=s.monsters[b];ma.bred=mb.bred=1;ma.partnerId=mb.id;mb.partnerId=ma.id;
 if(s.archiveHead.sequence)s.pendingRecruitId=s.monsters[s.monsterCount-1].id;
 r.events=Changed|Born|(twins?static_cast<std::uint32_t>(Twins):0u);r.monsterId=s.monsters[s.monsterCount-1].id;r.quantity=count;std::snprintf(r.message,sizeof(r.message),twins?"Rare twins! Your partners left two %s eggs.":"Your partners left a %s egg.",kSpecies[child].name);finishResult(s,r);return r;
}

namespace {
unsigned nextEncounterSteps(State& s){
 const unsigned hour=s.wallMinute%1440/60;
 const unsigned maximum=hour<6||hour>=20?300:hour>=17?500:600;
 // 80% of the old interval gives 1 / 0.8 = 25% more encounters.
 return (150+random(s)%(maximum-150+1))*4/5;
}
}

Result addSteps(State& s,std::uint32_t n,const FamilyArchive* archive,bool pauseTravel,unsigned encounterPercent,unsigned travelMultiplier){if(n&&n<=2000000&&s.partyCount&&!partyAwake(s))return result(Error::None,"Your companions are sleeping. Steps and travel are paused.");if(s.archiveHead.sequence){for(unsigned i=0;i<s.partyCount;++i)for(unsigned j=i+1;j<s.partyCount;++j){CoupleRecord bond{};const auto status=lookupBond(s,s.monsters[s.party[i]].id,s.monsters[s.party[j]].id,archive,bond);if(status!=ArchiveStatus::Ok&&status!=ArchiveStatus::Missing)return result(Error::ArchiveUnavailable,"Friendship records are unavailable. Steps were not consumed.");}}if(!n||n>2000000||s.totalSteps>1000000000000ull-n)return result(Error::Invalid,"Invalid new step credit.");Result r=result(Error::None,"Your walking brought supplies.",Changed);const auto before=s.totalSteps;s.totalSteps+=n;s.encounterTickets=std::min<std::uint64_t>(60,s.encounterTickets+s.totalSteps/kEncounterSteps-before/kEncounterSteps);
 const unsigned activity=s.totalSteps/30-before/30;
 if(activity)for(unsigned slot=0;slot<s.partyCount;++slot){auto& m=s.monsters[s.party[slot]];if(!m.sleeping&&!m.hibernating&&m.hp)setCareReserve(m.awakePlayMinutes,careReserve(m.awakePlayMinutes)+activity);}
 unsigned progressed=0,encounterLeft=0;std::uint32_t travelEvents=0;
 const bool travelling=!pauseTravel&&!s.pendingRecruitId&&!s.world.inTown&&!s.world.camp&&s.battle.phase==BattlePhase::None&&s.event.type==EncounterType::None&&partyAwake(s)&&!allDown(s)&&s.elapsedSecond>=s.interactUntilSecond;
 if(travelling){
  const unsigned speed=travelMultiplier==2?2:1;
  const auto training=[&](){
   for(unsigned i=0;i<s.partyCount;++i){auto& m=s.monsters[s.party[i]];if(!m.sleeping&&!m.hibernating&&m.hp){levelUp(m,partyExperienceShare(6,s.partyCount,i,0));grow(m,0,r);gainAffection(m,1);}}
   stableExperience(s,6,r);
   for(unsigned i=0;i<s.partyCount;i++)for(unsigned j=i+1;j<s.partyCount;j++){
    const auto& a=s.monsters[s.party[i]];const auto& b=s.monsters[s.party[j]];
    if(a.hibernating||b.hibernating)continue;
    auto* p=pair(s,a.id,b.id,true,archive);if(p){p->value=std::min<unsigned>(100,p->value+5);p->separatedAwakeMinutes=0;}
   }
  };
  unsigned remaining=n,rawUntilEncounter=n;bool deadlineReady=false;const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
  while(remaining){
   if(deadlineReady&&progressed>=rawUntilEncounter)break;
   // Quiet clockwise detour. Keep earned tile progress and count each step
   // once; a fully enclosed tile must not spin or generate an alarm loop.
   unsigned turns=0;
   while(turns<4&&!canEnterTile(s,s.world.x+dx[s.world.direction],s.world.y+dy[s.world.direction])){
    s.world.direction=(s.world.direction+1)%4;++turns;
   }
   if(turns==4){trailSupplies(s,before+n-remaining,remaining);remaining=0;break;}
   if(!deadlineReady){
    encounterLeft=(s.encounterPacing&0xfc00)==0xb000?(s.encounterPacing&0x3ff):0;
    if(!encounterLeft||encounterLeft>600)encounterLeft=nextEncounterSteps(s);
    rawUntilEncounter=encounterPercent==200?(encounterLeft+1)/2:encounterPercent==50?encounterLeft*2-(before&1):encounterLeft;
    deadlineReady=true;
   }
   const int x=s.world.x+dx[s.world.direction],y=s.world.y+dy[s.world.direction];
   const unsigned distance=300-s.world.stepRemainder,needed=(distance+speed-1)/speed,budget=std::min(remaining,rawUntilEncounter-progressed);
   chapterWalked(s,std::min(budget,needed));
   trailSupplies(s,before+n-remaining,std::min(budget,needed));
   if(budget<needed){progressed+=budget;s.world.stepRemainder+=budget*speed;remaining-=budget;break;}
   progressed+=needed;remaining-=needed;s.world.stepRemainder=s.world.stepRemainder+needed*speed-300;s.world.x=x;s.world.y=y;reveal(s);
   const int town=currentTown(s);if(town>=0)s.world.townDiscovered[town]=1;
  }
  // Accepted sensor credit after the first encounter still counts once, but
  // cannot walk through that encounter into a different habitat or earn XP.
  if(remaining)trailSupplies(s,before+n-remaining,remaining);
  // One clock for all movement: mounting/dismounting cannot collect both a
  // map-tile reward and a separate step reward. Only the progressing prefix
  // pays; paused credit and steps after the first encounter never grant XP.
  for(auto count=(before+progressed)/300-before/300;count;--count)training();
 }
 if(!travelling)trailSupplies(s,before,n);
 // The exterior adventure screen at Hearth is wilderness too. Town
 // interiors and camping are already excluded by the travelling predicate.
 if(encounterPercent==200)progressed*=2;
 else if(encounterPercent==50)progressed=(before+progressed)/2-before/2;
 if(travelling&&progressed){
  if(progressed>=encounterLeft){
   // Only one new encounter per credit; no backlog encounter chain.
   s.encounterPacing=0xb000|nextEncounterSteps(s);
   if(!s.encounterTickets)++s.encounterTickets;
   r=startEncounter(s);r.events|=Changed;
  }else s.encounterPacing=0xb000|(encounterLeft-progressed);
 }
 r.events|=travelEvents;
 finishResult(s,r);return r;}

namespace {
std::uint64_t nextBedtime(const Settings& settings,std::uint64_t local,bool strictlyAfter=true){
 const auto now=local%1440;const auto bed=(settings.bedMinute+30u)%1440u;return local-now+bed+((bed<now||(strictlyAfter&&bed==now))?1440:0);
}
bool crossedLocalTime(std::uint64_t before,std::uint64_t after,unsigned minuteOfDay){
 if(after<=before)return false;
 const auto first=before-before%1440+minuteOfDay+(minuteOfDay<=before%1440?1440:0);
 return first<=after;
}
void recoverSleepMinute(Monster& m,bool safe){
 m.sleepMinutes=std::min<unsigned>(480,m.sleepMinutes+1);
 const auto st=stats(m);const unsigned progress=std::min<unsigned>(360,m.sleepMinutes);
 if(!m.sleepStartHp && (!safe||m.sleepMinutes<360))return;
 m.hp=std::max<unsigned>(m.hp,m.sleepStartHp+(st.hp-m.sleepStartHp)*progress/360);
 m.mp=std::max<unsigned>(m.mp,m.sleepStartMp+(st.mp-m.sleepStartMp)*progress/360);
 if(progress==360){m.persistentShield=0;m.persistentShieldTurns=0;m.conditionTag=0xa5;}
}
void calendarWake(State& s,Monster& m,std::uint64_t local,Result& r){
 if(m.sleeping&&m.sleepMinutes>=360){const bool bed=m.wakeLockedUntilMinute==kBedSleepTag||(m.wakeLockedUntilMinute!=kOutdoorSleepTag&&atHome(s)&&!s.world.camp);const unsigned care=bed?75:s.world.camp?50:0;m.hunger=m.playNeed=100-care;m.cleanliness=care;setCareReserve(m.awakeHungerMinutes,care);setCareReserve(m.awakePlayMinutes,care);}
 m.sleeping=0;m.earlySleep=0;m.wakeLockedUntilMinute=nextBedtime(s.settings,local);r.events|=SleepingChanged;
}
void synchronizeCompanionSleep(State& s,std::uint64_t local,Result& r){
 const Monster* leader=nullptr;
 for(unsigned slot=0;slot<s.partyCount;++slot){const auto& m=s.monsters[s.party[slot]];if(!m.hibernating){leader=&m;break;}}
 if(!leader)for(unsigned i=0;i<s.monsterCount;++i)if(!s.monsters[i].hibernating){leader=&s.monsters[i];break;}
 if(!leader)return;
 for(unsigned i=0;i<s.monsterCount;++i){auto& m=s.monsters[i];if(&m==leader||m.hibernating)continue;
  if(leader->sleeping&&!m.sleeping){m.sleeping=1;m.earlySleep=leader->earlySleep;m.sleepMinutes=0;m.sleepStartHp=m.hp;m.sleepStartMp=m.mp;m.wakeLockedUntilMinute=innResting(*leader)?0:leader->wakeLockedUntilMinute;r.events|=SleepingChanged;}
  else if(!leader->sleeping&&m.sleeping)calendarWake(s,m,local,r);
  if(leader->sleeping&&m.sleeping&&!innResting(*leader)&&!innResting(m)){m.earlySleep=leader->earlySleep;m.wakeLockedUntilMinute=leader->wakeLockedUntilMinute;}
 }
}
void finishInnRest(State& s,std::uint64_t second,std::uint64_t local,Result& r){
 for(unsigned i=0;i<s.monsterCount;++i){auto& m=s.monsters[i];if(!innResting(m)||second<(m.wakeLockedUntilMinute&kInnDeadlineMask))continue;
  const auto maximum=stats(m);m.hp=maximum.hp;m.mp=maximum.mp;m.persistentShield=0;m.persistentShieldTurns=0;m.conditionTag=0xa5;
  m.sleeping=m.earlySleep=0;m.sleepMinutes=0;m.sleepStartHp=m.hp;m.sleepStartMp=m.mp;m.wakeLockedUntilMinute=nextBedtime(s.settings,local);r.events|=SleepingChanged|Recovered;
  std::snprintf(r.message,sizeof(r.message),"Your party is fully recovered, including knocked-out companions.");
 }
}
void finishWalkingEvent(State& s,Result& r,bool accepted=true){
 const auto event=s.event;if(event.type==EncounterType::None)return;
 if(!accepted){++s.completedEncounters;s.event={};s.interactUntilSecond=0;r.events|=Changed;std::snprintf(r.message,112,"The encounter passed. Unclaimed rewards were left behind.");return;}
 r.events|=Changed|Found;
 if(event.type==EncounterType::Cache){s.inventory.gold=std::min<unsigned>(1000000000,s.inventory.gold+15);s.inventory.wood=std::min<unsigned>(60000,s.inventory.wood+2);s.inventory.food=std::min<unsigned>(60000,s.inventory.food+1);std::snprintf(r.message,112,"The cache held fifteen gold, two wood, and a meal.");}
 else if(event.type==EncounterType::Merchant)std::snprintf(r.message,112,"The traveling merchant waves goodbye. No gold was spent.");
 else switch(event.detail%5){
 case 0:for(unsigned i=0;i<s.partyCount;++i){auto& m=s.monsters[s.party[i]];if(!m.hp||m.sleeping||m.hibernating)continue;m.playNeed=m.playNeed>25?m.playNeed-25:0;gainAffection(m,5);}std::snprintf(r.message,112,"Mira's dance lifted your party's spirits and affection.");break;
 case 1:s.inventory.feathers=std::min(60000u,unsigned(s.inventory.feathers)+1);s.inventory.wood=std::min(60000u,unsigned(s.inventory.wood)+2);std::snprintf(r.message,112,"Tansy gave you a Wing and two Wood for the road.");break;
 case 2:{unsigned relit=0;for(auto v:s.world.guardianDefeated)relit+=v!=0;const unsigned tier=relit>=2&&random(s)%4==0?2:1;s.inventory.treats[tier]=std::min(60000u,unsigned(s.inventory.treats[tier])+1);std::snprintf(r.message,112,"Bram gave you one %s!",tier==2?"Star Roast":"Glazed Meat");break;}
 case 3:std::snprintf(r.message,112,"Lark waited, then continued on. No destination was chosen.");break;
 case 4:for(unsigned i=0;i<s.partyCount;++i){auto& m=s.monsters[s.party[i]];if(m.level>=kMaxLevel||m.hibernating)continue;const bool alive=m.hp!=0;++m.level;if(m.level==kMaxLevel)m.xp=0;learnNaturalAtLevel(m);grow(m,0,r);if(alive){const auto maximum=stats(m);m.hp=maximum.hp;m.mp=maximum.mp;}}std::snprintf(r.message,112,"Wizzle blessed your party: one level, with HP and MP restored. KO companions still need revival.");break;
 }
 addReport(s,r.message,5);s.reports[0].battleId=event.id;++s.completedEncounters;s.event={};s.interactUntilSecond=0;
}
void resolveTimeDeadline(State& s,Result& r){
 if(!partyAwake(s)&&s.battle.phase==BattlePhase::Waiting)s.battle.phase=BattlePhase::Manual;
 if(partyAwake(s)&&s.event.type!=EncounterType::None&&s.interactUntilSecond&&s.elapsedSecond>=s.interactUntilSecond)finishWalkingEvent(s,r,false);
 finishInnRest(s,s.elapsedSecond,s.wallMinute,r);
 synchronizeCompanionSleep(s,s.wallMinute,r);
 if(s.battle.phase==BattlePhase::Waiting&&s.elapsedSecond>=s.battle.autoAtSecond&&partyAwake(s)){
  const bool stepwise=s.battle.autoControlled!=0;
  s.battle.autoControlled=1;
  do { // Explicit Auto shows one round at a time; unattended legacy catch-up is retained.
  if(s.battle.phase==BattlePhase::Waiting&&s.battle.round<=60&&!needsReplacement(s)){
   const unsigned i=activeBattleSlot(s);const auto spell=autoSpell(s,i);s.battle.commands[i]=spell==kNoIndex?0:1;s.battle.commandArgs[i]=spell==kNoIndex?0:spell;
   resolveRound(s,r);
  }
  if(stepwise&&s.battle.phase==BattlePhase::Waiting)s.battle.autoAtSecond=s.elapsedSecond+2;
  }while(!stepwise&&s.battle.phase==BattlePhase::Waiting&&s.battle.round<=60&&!needsReplacement(s));
 }
}
}
Result advanceCalendarMinute(State& s,std::uint64_t before,std::uint64_t local,std::uint64_t second){
 if(before!=s.wallMinute||local>1000000000000ull||second<s.elapsedSecond||second>1000000000000000ull)return result(Error::Invalid,"Clock step needs explicit recovery.");
 auto r=result(Error::None,"Time synchronized.",Changed);
 // Account for the real interval that just ended, using its existing sleep
 // state. Civil labels affect transitions, never the amount of recovery/care.
 awakeMinute(s);
 const bool wakeBoundary=crossedLocalTime(before,local,s.settings.wakeMinute);
 const bool scheduledSleep=asleep(s.settings,local);
 s.sleepy=!scheduledSleep&&bedtimeGrace(s.settings,local);
 const auto day=local/1440;
 for(unsigned i=0;i<s.monsterCount;++i){auto& m=s.monsters[i];if(m.hibernating||innResting(m))continue;
  // A repeated calendar date cannot grant another set of daily bonuses.
  if(day>m.careDay){m.careDay=static_cast<std::uint32_t>(day);m.mealsToday=m.playsToday=m.treatsToday=m.arenaToday=0;resetDailyAffection(m);}
  if(m.sleeping){recoverSleepMinute(m,atHome(s)||s.world.camp||s.world.inTown);if(m.sleepMinutes>=480||wakeBoundary)calendarWake(s,m,local,r);}
  if(!m.sleeping&&scheduledSleep&&local>=m.wakeLockedUntilMinute){
   m.sleeping=1;m.earlySleep=0;m.sleepMinutes=0;m.sleepStartHp=m.hp;m.sleepStartMp=m.mp;m.wakeLockedUntilMinute=kOutdoorSleepTag;
   if(inParty(s,i)&&!atHome(s)&&!s.world.camp&&!s.world.inTown)m.bond=m.bond>3?m.bond-3:0;
   r.events|=SleepingChanged;
  }
 }
 s.wallMinute=local;s.elapsedSecond=second;resolveTimeDeadline(s,r);synchronizeCompanionSleep(s,local,r);finishResult(s,r);return r;
}
Result rebaseCalendar(State& s,std::uint64_t local,std::uint64_t second){
 if(local>1000000000000ull||second<s.elapsedSecond||second>1000000000000000ull)return result(Error::Invalid,"Clock correction needs explicit recovery.");
 const auto dayDelta=static_cast<std::int64_t>(local/1440)-static_cast<std::int64_t>(s.wallMinute/1440);
 const auto relabelDay=[&](std::uint32_t day){const auto shifted=static_cast<std::int64_t>(day)+dayDelta;return static_cast<std::uint32_t>(std::max<std::int64_t>(0,std::min<std::int64_t>(std::numeric_limits<std::uint32_t>::max(),shifted)));};
 for(unsigned i=0;i<s.monsterCount;++i){auto& m=s.monsters[i];m.careDay=relabelDay(m.careDay);if(!innResting(m)&&m.wakeLockedUntilMinute!=kBedSleepTag&&m.wakeLockedUntilMinute!=kOutdoorSleepTag)m.wakeLockedUntilMinute=m.wakeLockedUntilMinute>s.wallMinute?nextBedtime(s.settings,local,false):0;}
 for(auto& quest:s.quests)if(quest.completions)quest.lastClaimDay=relabelDay(quest.lastClaimDay);
 s.wallMinute=local;s.elapsedSecond=second;s.sleepy=!asleep(s.settings,local)&&bedtimeGrace(s.settings,local);
 auto r=result(Error::None,"Clock updated.",Changed);finishResult(s,r);return r;
}

Result advanceTime(State& s, std::uint64_t minute, std::uint64_t second) {
  if (minute < s.wallMinute || second < s.elapsedSecond ||
      minute - s.wallMinute > 10080 || second > 1000000000000000ull) {
    return result(Error::Invalid, "Clock moved backwards or needs explicit recovery.");
  }
  Result r = result(Error::None, "Time synchronized.", Changed);
  for (std::uint64_t t = s.wallMinute + 1; t <= minute; ++t) {
    const bool scheduledSleep = asleep(s.settings, t);
    s.sleepy = !scheduledSleep && bedtimeGrace(s.settings,t);
    bool anyoneAwake = false;
    for (unsigned i = 0; i < s.monsterCount; ++i) {
      auto& m = s.monsters[i];
      if (m.hibernating||innResting(m)) continue;
      if (m.careDay != t / 1440) {
        m.careDay = t / 1440;
        m.mealsToday = m.playsToday = m.treatsToday = m.arenaToday = 0;resetDailyAffection(m);
      }
      if(m.sleeping&&m.earlySleep&&t%1440==s.settings.wakeMinute){recoverSleepMinute(m,atHome(s)||s.world.camp||s.world.inTown);calendarWake(s,m,t,r);}
      const bool taggedSleep=m.sleeping&&(m.wakeLockedUntilMinute==kBedSleepTag||m.wakeLockedUntilMinute==kOutdoorSleepTag);
      const bool wantsSleep = (scheduledSleep || m.earlySleep) && (taggedSleep||t >= m.wakeLockedUntilMinute);
      if (wantsSleep) {
        if (!m.sleeping) {
          m.sleeping = 1;
          m.sleepMinutes = 0;
          m.sleepStartHp = m.hp;
          m.sleepStartMp = m.mp;
          m.wakeLockedUntilMinute=kOutdoorSleepTag;
          if (inParty(s, i) && !atHome(s) && !s.world.camp && !s.world.inTown) m.bond = m.bond > 3 ? m.bond - 3 : 0;
          r.events |= SleepingChanged;
        }
        recoverSleepMinute(m,atHome(s)||s.world.camp||s.world.inTown);
        if (m.sleepMinutes >= 480) {
          calendarWake(s,m,t,r);
        }
      } else if (m.sleeping) {
        calendarWake(s,m,t,r);
      }
      anyoneAwake = anyoneAwake || !m.sleeping;
    }
    if (anyoneAwake) awakeMinute(s);
    finishInnRest(s,std::min(second,s.elapsedSecond+(t-s.wallMinute)*60),t,r);
    synchronizeCompanionSleep(s,t,r);
  }
  s.wallMinute = minute;
  s.elapsedSecond = second;
  resolveTimeDeadline(s, r);
  finishResult(s, r);
  return r;
}

Result act(State& s,Action a,const FamilyArchive* archive){
 if(a.kind==ActionKind::ChapterTwo){
  if(static_cast<ChapterOp>(a.a)==ChapterOp::ChallengeBoss){
   if(!s.chapter.region||chapterAreaAt(s,s.world.x,s.world.y)!=4||s.chapter.storySteps[s.chapter.region-1][4]<2)return result(Error::Locked,"Complete the custodian approach first.");
   if(s.chapter.bossRecruited&(1u<<s.chapter.region))return result(Error::Locked,"The custodian has joined your family.");
   const bool rematch=(s.chapter.bossDefeated&(1u<<s.chapter.region))!=0;
   auto r=startEncounter(s,0);if(r){s.world.guardianState=(s.world.guardianState&~8u)|(rematch?8u:0u);auto& b=s.battle;b.guardianIndex=2;b.enemySpecies=s.chapter.region==1?39:57;b.enemyLevel=70;b.enemyMaxHp=b.enemyHp=std::max(120u,unsigned(encounterStats(b.enemySpecies,70).hp)*2);b.enemyMp=std::min(100u,unsigned(encounterStats(b.enemySpecies,70).mp));finishResult(s,r);}return r;
  }
  return chapterAct(s,static_cast<ChapterOp>(a.a),a.b,a.c,archive);
 }
 if(a.kind==ActionKind::AckRecruit) {
   if(!s.pendingRecruitId) return result(Error::Invalid,"No new companion is waiting.");
   const int child=findMonster(s,s.pendingRecruitId);
   if(child>=0&&s.archiveHead.sequence){const auto lineage=s.lineage[child];const int pa=findMonster(s,lineage.parentA),pb=findMonster(s,lineage.parentB);
    if(pa>=0&&pb>=0&&s.monsters[pa].bred&&s.monsters[pb].bred&&s.monsters[pa].partnerId==s.monsters[pb].id){
      const EntityId priorFeatured=s.partyCount?s.monsters[s.party[featuredPartySlot(s)]].id:0;
      const EntityId ids[]={lineage.parentA,lineage.parentB};
      for(auto id:ids){const int index=findMonster(s,id);--s.ownedSpecies[s.monsters[index].species];
       for(unsigned i=0;i<s.partyCount;){if(s.party[i]==index){for(unsigned j=i+1;j<s.partyCount;++j)s.party[j-1]=s.party[j];s.party[--s.partyCount]=0;}else{if(s.party[i]>index)--s.party[i];++i;}}
       chapterResidentRemoved(s,index);for(unsigned i=index;i+1<s.monsterCount;++i){s.monsters[i]=s.monsters[i+1];s.lineage[i]=s.lineage[i+1];}s.monsters[--s.monsterCount]={};s.lineage[--s.lineageCount]={};
       for(unsigned i=0;i<s.affectionCount;){if(s.affection[i].a==id||s.affection[i].b==id){for(unsigned j=i+1;j<s.affectionCount;++j)s.affection[j-1]=s.affection[j];s.affection[--s.affectionCount]={};}else++i;}
      }
      for(unsigned i=0;i<s.monsterCount&&s.partyCount<kPartySize;++i)if(s.lineage[i].parentA==lineage.parentA&&s.lineage[i].parentB==lineage.parentB&&!inParty(s,i)&&!isEgg(s.monsters[i]))s.party[s.partyCount++]=i;
      // A completed fight may still refer to a now-departed party slot. Keep
      // validation strict: discard inactive combat scratch at this boundary.
      if(s.battle.phase==BattlePhase::None)s.battle={};
      s.featuredSlot=0;for(unsigned slot=0;slot<s.partyCount;++slot)if(s.monsters[s.party[slot]].id==priorFeatured)s.featuredSlot=slot;
    }
   }
   s.pendingRecruitId=0;auto acknowledged=result(Error::None,"",Changed);finishResult(s,acknowledged);return acknowledged;
 }

 if(a.kind==ActionKind::AcknowledgeGrowth) {
   if(a.a>=s.monsterCount||a.b<2||a.b>s.monsters[a.a].stage||a.b!=std::max<unsigned>(1,s.monsters[a.a].growthShownStage)+1) return result(Error::Invalid,"Unknown growth celebration.");
   s.monsters[a.a].growthShownStage=a.b;
   auto acknowledged=result(Error::None,"",Changed);finishResult(s,acknowledged);return acknowledged;
 }
 if(a.kind==ActionKind::SelectFeatured){
  if(busy(s)||a.a>=s.partyCount)return result(Error::Invalid,"Choose a party companion outside battle.");
  enableCompanionRules(s);s.featuredSlot=a.a;auto selected=result(Error::None,"",Changed);finishResult(s,selected);return selected;
 }
 if(a.kind==ActionKind::SelectReplacement){
  if(!needsReplacement(s)||a.a>=s.partyCount)return result(Error::Invalid,"Choose a replacement companion.");
  const auto& m=s.monsters[s.party[a.a]];if(!m.hp||m.sleeping||m.hibernating)return result(Error::NoTarget,"This companion cannot battle.");
  enableCompanionRules(s);s.featuredSlot=a.a;s.battle.reserved[0]=a.a;s.battle.reserved[1]=0xd1;s.battle.commandMask=0;s.battle.autoControlled=0;s.battle.phase=BattlePhase::Manual;
  auto selected=result(Error::None,"Your companion steps forward.",Changed);finishResult(s,selected);return selected;
 }
 Result r=result();auto fail=[&](Error e,const char* text){return result(e,text);};const bool combatAction=a.kind==ActionKind::Attack||a.kind==ActionKind::CastSpell||a.kind==ActionKind::BattleTreat||a.kind==ActionKind::BattleMedicine||a.kind==ActionKind::BattleEther||a.kind==ActionKind::BattleRevival||a.kind==ActionKind::Run||a.kind==ActionKind::ChooseCommands;if(busy(s)&&!combatAction&&a.kind!=ActionKind::Wake&&a.kind!=ActionKind::AutoBattle)return fail(Error::Busy,"Finish your battle first.");
 if(s.event.type!=EncounterType::None&&a.kind!=ActionKind::InteractEvent&&a.kind!=ActionKind::BuyFood&&a.kind!=ActionKind::BuyTreat&&a.kind!=ActionKind::BuyMedicine&&a.kind!=ActionKind::BuyGift&&a.kind!=ActionKind::BuyEther&&a.kind!=ActionKind::BuyRevival&&a.kind!=ActionKind::BuyWing&&a.kind!=ActionKind::EngageEvent&&a.kind!=ActionKind::LarkTravel&&a.kind!=ActionKind::SkipEvent)return fail(Error::Busy,"Make a choice in your walking encounter first.");
 if(busy(s)&&s.battle.arena&&(a.kind==ActionKind::BattleTreat||a.kind==ActionKind::BattleMedicine||a.kind==ActionKind::BattleEther||a.kind==ActionKind::BattleRevival))return fail(Error::Locked,"Arena rules: no items. Use an attack or spell.");
 if(combatAction){if(needsReplacement(s))return fail(Error::NoTarget,"Choose a replacement monster first.");if(!busy(s))return fail(Error::Busy,"There is no active battle.");auto& b=s.battle;if(a.kind==ActionKind::ChooseCommands){adoptDuel(s);b.phase=BattlePhase::Manual;b.autoControlled=0;r=result(Error::None,"You are in command.");finishResult(s,r);return r;}if(a.kind==ActionKind::Run){if((b.commandMask&7)&&b.reserved[1]==0xd1)return fail(Error::Busy,"Complete this round before retreating.");adoptDuel(s);unsigned speed=stats(s.monsters[s.party[activeBattleSlot(s)]]).speed;const int enemySpeed=encounterStats(b.enemySpecies,b.enemyLevel).speed;unsigned chance=cap(550+(static_cast<int>(speed)-enemySpeed)*8,150,b.guardian?750:900);b.phase=BattlePhase::Manual;if(random(s)%1000<chance){b.phase=BattlePhase::Fled;addReport(s,"Your party retreated safely from an encounter.",3);r=result(Error::None,"Your companions slipped away safely.");}else{r=result(Error::None,"The retreat failed. The opponent takes its turn.");enemyTurn(s,r);if(b.phase==BattlePhase::Manual){b.commandMask=0;if(++b.round>60)endBattle(s,false,r);}}finishResult(s,r);return r;}unsigned slot=a.a,command=0,arg=0;if(a.kind==ActionKind::BattleTreat){slot=a.b;arg=a.a;command=2;if(arg>2)return fail(Error::Invalid,"Choose a treat tier.");if(!s.inventory.treats[arg])return fail(Error::NeedItem,"No treats of this tier remain.");}else if(a.kind==ActionKind::CastSpell){command=1;arg=a.b;}else if(a.kind==ActionKind::BattleRevival){command=5;arg=a.b;if(arg>=s.partyCount||s.monsters[s.party[arg]].hp)return fail(Error::NoTarget,"Choose a knocked-out party companion.");if(!revivalCount(s))return fail(Error::NeedItem,"No revival seeds remain.");}else if(a.kind==ActionKind::BattleMedicine||a.kind==ActionKind::BattleEther){command=a.kind==ActionKind::BattleMedicine?3:4;arg=a.b;if(arg>=s.partyCount||!s.monsters[s.party[arg]].hp)return fail(Error::NoTarget,"Choose a living companion target.");if((command==3&&!s.inventory.medicine)||(command==4&&!s.inventory.ether))return fail(Error::NeedItem,"That battle item is empty.");}if(slot!=activeBattleSlot(s))return fail(Error::NoTarget,"Only your active monster can act.");if(slot>=s.partyCount||!s.monsters[s.party[slot]].hp||s.monsters[s.party[slot]].sleeping)return fail(Error::NoTarget,"Choose a living companion.");if((b.commandMask&(1<<slot))&&b.reserved[1]==0xd1)return fail(Error::Invalid,"This companion already chose a command.");if(command==1&&(!knows(s.monsters[s.party[slot]],arg)||arg>=kSpellCount))return fail(Error::Invalid,"Choose a known spell.");if(command==1&&!spellUnlocked(s.monsters[s.party[slot]],arg))return fail(Error::Locked,"That remembered spell needs more growth first.");if(command==1&&s.monsters[s.party[slot]].mp<spells[arg].mpCost)return fail(Error::NotEnoughMP,"Not enough MP for that spell.");if(command>=2&&battleItemUsed(s))return fail(Error::Locked,"Only one item per turn. Choose an attack or spell.");adoptDuel(s);b.reserved[0]=slot;b.reserved[1]=0xd1;b.phase=BattlePhase::Manual;if(command==5)--s.inventory.revivals;if(command==2)--s.inventory.treats[arg];if(command==3)--s.inventory.medicine;if(command==4)--s.inventory.ether;b.commands[slot]=command;b.commandArgs[slot]=arg;if(command>=2){playerTurn(s,slot,r);b.commandMask|=0x80;r=result(Error::None,"Item used. Choose your attack or spell.",r.events);finishResult(s,r);return r;}b.commandMask|=1<<slot;unsigned required=1u<<slot;if((b.commandMask&required)==required)resolveRound(s,r);finishResult(s,r);return r;}
 if(innSecondsRemaining(s)&&(a.kind==ActionKind::LeaveTown||a.kind==ActionKind::Zoom||a.kind==ActionKind::SetParty||a.kind==ActionKind::SetHibernation||a.kind==ActionKind::EnterHome))return fail(Error::Busy,"Finish your inn stay or leave rest early first.");
 switch(a.kind){
 case ActionKind::InnRest:{
  if(a.a>1)return fail(Error::Invalid,"Choose a short or overnight stay.");
  if(!a.a&&!innShortRestAvailable(s))return fail(Error::Locked,"Short rests close ten minutes before bedtime. Choose overnight rest.");
  if(!s.world.inTown||currentTown(s)<0||s.world.camp)return fail(Error::NeedTown,"Visit a town inn first.");
  if(s.battle.phase!=BattlePhase::None||s.event.type!=EncounterType::None||s.pendingRecruitId)return fail(Error::Busy,"Finish the current encounter first.");
  if(!s.partyCount)return fail(Error::NoParty,"Bring your team to the inn.");
  for(unsigned i=0;i<s.partyCount;++i)if(innResting(s.monsters[s.party[i]]))return fail(Error::Busy,"Your inn stay is already underway.");
  for(unsigned i=0;i<s.partyCount;++i)if(s.monsters[s.party[i]].hibernating)return fail(Error::Sleeping,"Wake hibernating companions at the stable first.");
  if(a.a)for(unsigned i=0;i<s.partyCount;++i)if(s.monsters[s.party[i]].sleeping)return fail(Error::Sleeping,"Your team is already resting.");
  if(s.inventory.gold<kInnPrice)return fail(Error::NotEnoughGold,"An inn stay costs 10 gold.");
  s.inventory.gold-=kInnPrice;
  if(a.a){
   for(unsigned i=0;i<s.monsterCount;++i){auto& m=s.monsters[i];if(m.hibernating)continue;m.sleeping=m.earlySleep=1;m.sleepMinutes=0;m.sleepStartHp=m.hp;m.sleepStartMp=m.mp;m.wakeLockedUntilMinute=kBedSleepTag;}
   r.events|=SleepingChanged;std::snprintf(r.message,sizeof(r.message),"Settled into your inn bed. A full night restores 75%% care.");break;
  }
  for(unsigned i=0;i<s.monsterCount;++i){auto& pet=s.monsters[i];if(pet.hibernating||pet.sleeping)continue;pet.sleeping=pet.earlySleep=1;pet.sleepMinutes=0;pet.sleepStartHp=pet.hp;pet.sleepStartMp=pet.mp;pet.wakeLockedUntilMinute=0;}
  for(unsigned i=0;i<s.partyCount;++i){auto& m=s.monsters[s.party[i]];m.sleeping=1;m.earlySleep=1;m.sleepMinutes=0;m.sleepStartHp=m.hp;m.sleepStartMp=m.mp;m.wakeLockedUntilMinute=kInnTag|(s.elapsedSecond+kInnRestSeconds);}
  r.events|=SleepingChanged;std::snprintf(r.message,sizeof(r.message),"Resting for 10 minutes. Your whole party will recover, including KO companions.");break;
 }
 case ActionKind::Feed:case ActionKind::Play:case ActionKind::Wash:case ActionKind::Rest:case ActionKind::Sleep:case ActionKind::Wake:case ActionKind::Train:case ActionKind::GrowthTreat:{if(a.a>=s.monsterCount)return fail(Error::Invalid,"Choose a companion.");auto& m=s.monsters[a.a];if(a.kind==ActionKind::Wake){if(m.hibernating||!m.sleeping)return fail(Error::Sleeping,"This companion is not sleeping.");for(unsigned i=0;i<s.monsterCount;++i){auto& pet=s.monsters[i];if(!pet.hibernating&&pet.sleeping)calendarWake(s,pet,s.wallMinute,r);}break;}if(!inParty(s,a.a)&&!atHome(s))return fail(Error::NeedHome,"Visit the home stable to tend this companion.");if(m.hibernating||m.sleeping)return fail(Error::Sleeping,"This companion is resting.");if(a.kind==ActionKind::Feed){if(!s.inventory.food)return fail(Error::NeedItem,"Buy a meal at a lit town.");if(m.hunger==0)return fail(Error::Invalid,"Your companion is already full.");--s.inventory.food;m.hunger=m.hunger>35?m.hunger-35:0;if(m.mealsToday<3){grow(m,6,r);gainAffection(m,3);}m.mealsToday=std::min<unsigned>(255,m.mealsToday+1);}else if(a.kind==ActionKind::Play){if(!m.hp)return fail(Error::Invalid,"Revive this companion before playing.");m.playNeed=m.playNeed>35?m.playNeed-35:0;m.hunger=std::min<unsigned>(100,m.hunger+5);if(m.playsToday<3){grow(m,8,r);gainAffection(m,2);}m.playsToday=std::min<unsigned>(255,m.playsToday+1);}else if(a.kind==ActionKind::Wash){if(m.cleanliness>=100)return fail(Error::Invalid,"Already squeaky clean.");m.cleanliness=std::min<unsigned>(100,m.cleanliness+30);gainAffection(m,1);}else if(a.kind==ActionKind::Rest||a.kind==ActionKind::Sleep){const auto rest=[&](Monster& pet){if(pet.hibernating||pet.sleeping)return;if(!atHome(s)&&!s.world.camp&&!s.world.inTown)pet.bond=pet.bond>3?pet.bond-3:0;pet.wakeLockedUntilMinute=a.b==1&&(atHome(s)||s.world.inTown)?kBedSleepTag:kOutdoorSleepTag;pet.sleeping=1;pet.earlySleep=1;pet.sleepMinutes=0;pet.sleepStartHp=pet.hp;pet.sleepStartMp=pet.mp;};for(unsigned i=0;i<s.monsterCount;++i)rest(s.monsters[i]);r.events|=SleepingChanged;}else if(a.kind==ActionKind::GrowthTreat){if(!s.inventory.treats[0])return fail(Error::NeedItem,"No little treats remain.");if(m.treatsToday>=2)return fail(Error::Locked,"Two growth treats is enough today.");--s.inventory.treats[0];++m.treatsToday;gainAffection(m,2);grow(m,0,r);}else{if(m.playsToday>=3)return fail(Error::Locked,"Rest after today's training.");++m.playsToday;gainAffection(m,2);levelUp(m,0);grow(m,0,r);}break;}
 case ActionKind::UseRevival:{
 if(a.a>=s.monsterCount||!inParty(s,a.a))return fail(Error::NoTarget,"Choose a knocked-out party companion.");
 auto& m=s.monsters[a.a];if(m.hp||m.hibernating)return fail(Error::NoTarget,"This companion does not need revival.");
 if(!revivalCount(s))return fail(Error::NeedItem,"No revival seeds remain.");
 --s.inventory.revivals;m.hp=std::max<unsigned>(1,stats(m).hp/3);m.persistentShield=0;m.persistentShieldTurns=0;m.conditionTag=0xa5;break;
 }
 case ActionKind::UseMedicine:case ActionKind::UseEther:{if(a.a>=s.monsterCount)return fail(Error::Invalid,"Choose a companion.");if(!inParty(s,a.a))return fail(Error::NoParty,"Choose a companion in your party.");auto& m=s.monsters[a.a];if(m.hibernating)return fail(Error::Sleeping,"Wake this companion from hibernation first.");if(!m.hp)return fail(Error::NoTarget,"Use a revival seed for a knocked-out companion.");const auto st=stats(m);if(a.kind==ActionKind::UseMedicine){if(!s.inventory.medicine)return fail(Error::NeedItem,"Buy medicine at a shop.");if(!m.hp)return fail(Error::NoTarget,"Use a revival seed or a full rest for a knocked-out monster.");if(m.hp>=st.hp)return fail(Error::Invalid,"This companion is already healthy.");--s.inventory.medicine;m.hp=std::min<unsigned>(st.hp,m.hp+medicineHealing(m));}else{if(!s.inventory.ether)return fail(Error::NeedItem,"No ether remains.");if(m.mp>=st.mp)return fail(Error::Invalid,"This companion already has full magic.");--s.inventory.ether;m.mp=std::min<unsigned>(st.mp,m.mp+14);}break;}
 case ActionKind::SetDirection:if(a.a>3)return fail(Error::Invalid,"Choose a compass direction.");if(s.world.direction!=a.a)s.world.stepRemainder=0;s.world.direction=a.a;break;
 case ActionKind::DiscardItem:{
  if(a.a==7)return fail(Error::Locked,"Bond Gifts are only consumed during breeding.");
  if(s.event.type!=EncounterType::None||s.pendingRecruitId)return fail(Error::Busy,"Finish the encounter first.");
  auto& v=s.inventory;
  std::uint16_t* items[]={&v.food,&v.treats[0],&v.treats[1],&v.treats[2],&v.medicine,&v.ether,&v.feathers,&v.gifts,&v.wood,&v.stone,&v.dust,&v.revivals};
  if(a.a==11&&s.companionRulesTag!=kCompanionRulesTag)return fail(Error::Invalid,"No revival seeds in this bag.");
  if(a.a>=sizeof(items)/sizeof(items[0])||!a.b||a.b>*items[a.a])return fail(Error::Invalid,"Choose a valid quantity.");
  *items[a.a]-=a.b;break;}
 case ActionKind::SetCamp:if(a.a&&!canPitchCamp(s))return fail(Error::Locked,"Find open ground outside town and finish the current encounter before camping.");s.world.camp=a.a?1:0;break;
 case ActionKind::SetParty:if(a.b!=kNoIndex&&!chapterResidentLocal(s,a.b))return fail(Error::Locked,"That companion is at the other base.");{const auto featured=s.monsters[s.party[featuredPartySlot(s)]].id;if(!atHome(s))return fail(Error::NeedHome,"Change your trail team only at home.");if(a.a>=3||(a.b!=kNoIndex&&a.b>=s.monsterCount))return fail(Error::Invalid,"Choose a stable slot.");if(a.b==kNoIndex){if(a.a>=s.partyCount||s.partyCount==1)return fail(Error::NoParty,"Keep one trail companion.");for(unsigned i=a.a;i+1<s.partyCount;i++)s.party[i]=s.party[i+1];--s.partyCount;}else{if(s.monsters[a.b].hibernating)return fail(Error::Sleeping,"Wake this companion first.");if(inParty(s,a.b)&&s.party[a.a]!=a.b)return fail(Error::Invalid,"That companion is already in the team.");if(a.a>s.partyCount)return fail(Error::Invalid,"Fill the next empty team slot.");for(unsigned i=0;i<s.partyCount;++i)if(i!=a.a){CoupleRecord record{};const auto status=lookupBond(s,s.monsters[a.b].id,s.monsters[s.party[i]].id,archive,record);if(status!=ArchiveStatus::Ok&&status!=ArchiveStatus::Missing)return fail(Error::ArchiveUnavailable,"Team bond records are unavailable.");}
 s.party[a.a]=a.b;if(a.a==s.partyCount)++s.partyCount;}enableCompanionRules(s);s.featuredSlot=0;for(unsigned i=0;i<s.partyCount;++i)if(s.monsters[s.party[i]].id==featured)s.featuredSlot=i;if((s.battle.reserved[1]==0xd1||s.battle.reserved[1]==0xd2)&&s.battle.reserved[0]>=s.partyCount)s.battle.reserved[0]=0;for(unsigned i=0;i<s.partyCount;++i)for(unsigned j=i+1;j<s.partyCount;++j)pair(s,s.monsters[s.party[i]].id,s.monsters[s.party[j]].id,true,archive);break;}
 case ActionKind::SetHibernation:if(!chapterResidentLocal(s,a.a))return fail(Error::Locked,"That companion is at the other base.");if(a.a<s.monsterCount&&isEgg(s.monsters[a.a]))return fail(Error::Locked,"Use the egg nursery to hatch this egg.");if(!atHome(s))return fail(Error::NeedHome,"Hibernation changes happen at home.");if(a.a>=s.monsterCount)return fail(Error::Invalid,"Choose a companion.");if(a.b&&inParty(s,a.a))return fail(Error::NoParty,"Remove this companion from the trail team first.");s.monsters[a.a].hibernating=a.b?1:0;break;
 case ActionKind::EnterHome:if(!atHome(s))return fail(Error::NeedHome,"Return to Hearth first.");s.world.inTown=1;s.world.camp=0;s.world.stepRemainder=0;break;
 case ActionKind::EnterTown:if(currentTown(s)==2&&(!s.world.guardianDefeated[0]||!s.world.guardianDefeated[1]))return fail(Error::Locked,"Relight Lanternford and Copperbell first.");if(currentTown(s)<0)return fail(Error::NeedTown,"Walk to a town first.");s.world.inTown=1;s.world.camp=0;s.world.stepRemainder=0;s.world.townDiscovered[currentTown(s)]=1;break;
 case ActionKind::LeaveTown:s.world.inTown=0;s.world.camp=0;s.world.stepRemainder=0;break;
 case ActionKind::VisitBreeder:if(!s.world.guardianDefeated[0]||!s.world.guardianDefeated[1])return fail(Error::Locked,"Relight the first two towns first.");if(currentTown(s)!=2||!s.world.inTown)return fail(Error::NeedTown,"Meet the Mossmarket breeder.");s.breederUnlocked=1;break;
 case ActionKind::ChallengeGuardian:{const int t=currentTown(s);if(t<0||!s.world.inTown)return fail(Error::NeedTown,"Meet a town's guardian.");if(guardianRecruited(s,t))return fail(Error::Locked,"This guardian has already joined you.");r=startEncounter(s,t);break;}
 case ActionKind::Breed:if(a.a>=s.monsterCount||a.b>=s.monsterCount)return fail(Error::Invalid,"Choose two parents.");return breed(s,static_cast<std::uint8_t>(a.a),static_cast<std::uint8_t>(a.b),Inheritance{},archive);
 case ActionKind::StartEncounter:r=startEncounter(s);break;
 case ActionKind::Arena:{const unsigned cup=a.a;if(currentTown(s)!=0||!s.world.inTown||!s.world.guardianDefeated[0])return fail(Error::NeedTown,"Visit Lanternford's monster-side arena after relighting its lantern.");if(cup>=3)return fail(Error::Invalid,"Choose a cup.");if(!arenaCupUnlocked(s,cup))return fail(Error::Locked,"Win the previous cup first.");if(s.inventory.gold<kTownArenas[cup].entryFee)return fail(Error::NotEnoughGold,"Not enough gold for this entry fee.");r=startEncounter(s,-1,true,cup);if(r)s.inventory.gold-=kTownArenas[cup].entryFee;break;}
 case ActionKind::SkipEvent:{if(s.event.type==EncounterType::None)return fail(Error::Invalid,"No encounter is waiting.");finishWalkingEvent(s,r,false);break;}
 case ActionKind::EngageEvent:{if(s.event.type==EncounterType::None)return fail(Error::Invalid,"No traveler is waiting.");s.interactUntilSecond=a.a?s.elapsedSecond+15:0;break;}
 case ActionKind::LarkTravel:{if(s.event.type!=EncounterType::Clue||s.event.detail%5!=3)return fail(Error::Locked,"Lark is not here.");if(a.a>=81||!canEnterTile(s,a.a%9,a.a/9))return fail(Error::Locked,"Your team cannot travel on that terrain yet.");if(a.a==s.world.y*9+s.world.x)return fail(Error::Invalid,"Choose another square.");s.world.x=a.a%9;s.world.y=a.a/9;s.world.inTown=s.world.camp=0;s.world.stepRemainder=0;reveal(s);addReport(s,"Lark carried your party to a new destination.",5);s.reports[0].battleId=s.event.id;++s.completedEncounters;s.event={};s.interactUntilSecond=0;r=result(Error::None,"Lark carried your party safely. Your journey continues.",Changed|Found);break;}
 case ActionKind::InteractEvent:{if(s.event.type==EncounterType::None)return fail(Error::Invalid,"No walking encounter is waiting.");finishWalkingEvent(s,r);break;}
 case ActionKind::AcceptQuest:{if(a.a>=3||currentTown(s)!=a.a||!s.world.inTown||!s.world.guardianDefeated[a.a])return fail(Error::NeedTown,"Visit this relit town's noticeboard.");auto& q=s.quests[a.a];if(q.accepted)return fail(Error::Locked,"This request is already in your journal.");if(!questRepeatAvailable(s,static_cast<std::uint8_t>(a.a)))return fail(Error::Locked,"Return tomorrow for another request.");q.accepted=1;q.startSteps=s.totalSteps;q.startVictories=s.wildVictories;r=result(Error::None,kQuests[a.a].description);break;}
 case ActionKind::ClaimQuest:{if(a.a>=3||currentTown(s)!=a.a||!s.world.inTown||!s.world.guardianDefeated[a.a])return fail(Error::NeedTown,"Return to the town that asked for help.");auto& q=s.quests[a.a];if(!q.accepted||questProgress(s,a.a)<kQuests[a.a].target)return fail(Error::Locked,"The request still needs a little more help.");if(a.a==0){s.inventory.wood-=3;s.inventory.stone-=2;}s.inventory.gold=std::min<unsigned>(1000000000,s.inventory.gold+kQuests[a.a].goldReward);s.inventory.food=std::min<unsigned>(60000,s.inventory.food+kQuests[a.a].foodReward);q.accepted=0;q.completions=std::min<unsigned>(60000,q.completions+1);q.lastClaimDay=s.wallMinute/1440;r=result(Error::None,questThanks[a.a]);addReport(s,r.message,6);break;}
 case ActionKind::BlessEgg:case ActionKind::HatchEgg:{
  if(a.a>=s.monsterCount||!isEgg(s.monsters[a.a]))return fail(Error::Invalid,"Choose an unhatched egg.");
  if(!chapterResidentLocal(s,a.a))return fail(Error::Locked,"That egg is at the other base.");
  if(busy(s)||s.event.type!=EncounterType::None||s.pendingRecruitId)return fail(Error::Busy,"Finish the current encounter first.");
  auto& egg=s.monsters[a.a];
  if(a.kind==ActionKind::BlessEgg){
   if(!chapterBreedingAvailable(s)&&(!s.breederUnlocked||!s.world.inTown||currentTown(s)!=2))return fail(Error::NeedTown,"Bring the egg to a blessing shrine.");
   if(!eggBlessingAvailable(s,egg))return fail(Error::Locked,"Already tried today. Come back tomorrow.");
   egg.persistentShieldTurns=1;egg.careDay=static_cast<std::uint32_t>(s.wallMinute/1440);const bool changed=random(s)%2==0;if(changed)egg.sex^=1;
   r=result(Error::None,changed?"The blessing worked! The egg's gender changed. You may return tomorrow.":"No luck today. Its gender is unchanged. Come back tomorrow.");
  }else{
   if(s.chapter.region?!chapterBreedingAvailable(s):(!atHome(s)&&!(s.world.inTown&&currentTown(s)==2&&s.breederUnlocked)))return fail(Error::NeedTown,"Hatch eggs at an established stable or the Mossmarket breeder.");
   egg.conditionTag=0;egg.persistentShield=0;egg.persistentShieldTurns=0;egg.hibernating=0;egg.careDay=static_cast<std::uint32_t>(s.wallMinute/1440);
   if(s.partyCount<kPartySize)s.party[s.partyCount++]=a.a;
   s.pendingRecruitId=egg.id;r=result(Error::None,"Your egg hatched! Welcome your new companion.",Recruited);r.monsterId=egg.id;
  }
  break;
 }
 case ActionKind::Recruit:{auto& b=s.battle;if(b.phase!=BattlePhase::Won||!b.recruitEligible||b.recruitmentTried)return fail(Error::Locked,"No companion is ready for an invitation.");if(s.monsterCount>=kMaxMonsters||s.lineageCount>=kMaxLineage||s.nextMonsterId==std::numeric_limits<EntityId>::max())return fail(Error::Capacity,"Make room in the resident stable.");const auto copies=s.ownedSpecies[b.enemySpecies];unsigned power=0;for(unsigned i=0;i<s.partyCount;i++){const auto st=stats(s.monsters[s.party[i]]);power+=st.attack+st.magic+st.defense;}const auto& sp=kSpecies[b.enemySpecies];unsigned chance=sp.willingness;const unsigned enemyPower=encounterPower(b.enemySpecies,b.enemyLevel);if(power<enemyPower)chance=chance*3/4;else if(power>enemyPower*2)chance=std::min(850u,chance+120);chance+=b.treatBonus;chance=std::min(900u,chance);if(b.guardian)chance=chance*2/5;for(unsigned i=0;i<std::min<std::uint64_t>(copies,32);i++)chance=chance*65/100;if(copies>=9)chance=std::min(5u,chance);if(b.enemySpecies==kSilverdrop)chance=std::min(5u,chance);chance=std::max(1u,chance);b.recruitmentTried=1;const bool accepted=random(s)%1000<chance;if(accepted){if(b.guardian){if(s.chapter.region)s.chapter.bossRecruited|=1u<<s.chapter.region;else s.world.guardianState=0xa0|((s.world.guardianState&0xf0)==0xa0?(s.world.guardianState&15):0)|(1u<<b.guardianIndex);}auto& m=makeMonster(s,b.enemySpecies,static_cast<Sex>(random(s)%2));if(s.chapter.region&&b.guardian)setAdultLevel(m,50);if(!b.guardian){
 const unsigned level=std::max(1u,unsigned(b.enemyLevel));
 if(level>=20)setAdultLevel(m,level);
 else{m.stage=m.growthShownStage=level>=10?2:1;m.growth=m.stage==2?40:0;m.level=level==10?9:level;learnNaturalAtLevel(m,true);m.level=level;const auto maximum=stats(m);m.hp=m.sleepStartHp=maximum.hp;m.mp=m.sleepStartMp=maximum.mp;}
 }s.pendingRecruitId=m.id;r.events|=Recruited;r.monsterId=m.id;r.quantity=1;std::snprintf(r.message,112,"%s %s chose your company. A place waits in the home stable.",m.stage==1?"Baby":m.stage==2?"Young":"Adult",sp.name);addReport(s,r.message,4);}else std::snprintf(r.message,112,"%s",b.guardian?guardianFoodClue(s):"The companion chose its own trail. Your kindness still mattered.");b.phase=BattlePhase::None;break;}
 case ActionKind::DeclineRecruit:if(busy(s))return fail(Error::Busy,"Finish the fight first.");s.battle={};break;
 case ActionKind::BuyRevival:{const auto offer=shopOffer(s,ShopItem::Revival);if(!offer.available)return fail(shopOffer(s,ShopItem::Food).available?Error::Locked:Error::NeedTown,"Visit a wandering merchant for revival seeds.");const unsigned quantity=a.b?a.b:1;if(quantity>60000-revivalCount(s))return fail(Error::Capacity,"Your bag is full.");if(s.inventory.gold<unsigned(offer.price)*quantity)return fail(Error::NotEnoughGold,"Not enough gold.");enableCompanionRules(s);s.inventory.gold-=offer.price*quantity;s.inventory.revivals+=quantity;break;}
 case ActionKind::BuyFood:case ActionKind::BuyTreat:case ActionKind::BuyMedicine:case ActionKind::BuyGift:case ActionKind::BuyEther:case ActionKind::BuyWing:{
  if(a.kind==ActionKind::BuyTreat&&a.a>2)return fail(Error::Invalid,"Choose a treat tier.");
  const ShopItem item=a.kind==ActionKind::BuyFood?ShopItem::Food:
    a.kind==ActionKind::BuyWing?ShopItem::Wing:a.kind==ActionKind::BuyMedicine?ShopItem::Medicine:a.kind==ActionKind::BuyGift?ShopItem::Gift:
    a.kind==ActionKind::BuyEther?ShopItem::Ether:a.a==0?ShopItem::Meat:a.a==1?ShopItem::FineTreat:ShopItem::StarTreat;
  const auto offer=shopOffer(s,item);
  if(!offer.available){
   if(!shopOffer(s,ShopItem::Food).available)return fail(Error::NeedTown,"Visit a town shop or wandering merchant.");
   return fail(Error::Locked,"This shop does not stock that item.");
  }
  auto* stock=a.kind==ActionKind::BuyFood?&s.inventory.food:
    a.kind==ActionKind::BuyMedicine?&s.inventory.medicine:a.kind==ActionKind::BuyGift?&s.inventory.gifts:
    a.kind==ActionKind::BuyEther?&s.inventory.ether:a.kind==ActionKind::BuyWing?&s.inventory.feathers:&s.inventory.treats[a.a];
  const unsigned quantity=a.b?a.b:1;
  if(quantity>60000u-*stock)return fail(Error::Capacity,"This item stack is full.");
  if(s.inventory.gold<unsigned(offer.price)*quantity)return fail(Error::NotEnoughGold,"Not enough gold.");
  s.inventory.gold-=offer.price*quantity;*stock+=quantity;break;
 }
 case ActionKind::RestoreTown:{const int t=currentTown(s);if(t<0||!s.world.inTown||!s.world.guardianDefeated[t])return fail(Error::NeedTown,"Relight this town before rebuilding.");if(s.world.townRestored[t])return fail(Error::Locked,"This project is already restored.");const unsigned wood=4+4*t,stone=3+3*t,gold=35+30*t;if(s.inventory.wood<wood||s.inventory.stone<stone||s.inventory.gold<gold)return fail(Error::NeedItem,"Bring wood, stone, and gold for this project.");s.inventory.wood-=wood;s.inventory.stone-=stone;s.inventory.gold-=gold;s.world.townRestored[t]=1;s.inventory.feathers=std::min<unsigned>(60000,s.inventory.feathers+(t==2?2:1));r=result(Error::None,townRepairReports[t]);addReport(s,r.message,6);break;}
 case ActionKind::SetSleepSchedule:{if(a.a>=1440||a.b>=1440)return fail(Error::Invalid,"Use minutes after midnight.");const unsigned duration=(a.b+1440-a.a)%1440;if(duration==0)return fail(Error::Invalid,"Choose different bedtime and wake times.");s.settings.bedMinute=a.a;s.settings.wakeMinute=a.b;s.settings.setupComplete=1;break;}
 case ActionKind::TalkCare:{if(a.a>=s.monsterCount||!inParty(s,a.a))return fail(Error::NoParty,"Talk to a travelling companion.");auto& m=s.monsters[a.a];if(m.sleeping||m.hibernating)return fail(Error::Sleeping,"Your companion is resting.");setCareReserve(m.awakeHungerMinutes,careReserve(m.awakeHungerMinutes)+20);gainAffection(m,1);break;}
 case ActionKind::BondTime:{
  if(busy(s)||s.event.type!=EncounterType::None||s.pendingRecruitId)return fail(Error::Busy,"Finish your encounter first.");
  const unsigned participants[]={a.a,a.b,a.c};unsigned count=0,missing=0;
  for(unsigned i=0;i<3;++i){const unsigned index=participants[i];if(index==kNoIndex)continue;if(index>=s.monsterCount||!inParty(s,index))return fail(Error::NoParty,"Choose companions from your party.");const auto& m=s.monsters[index];if(!m.hp||m.sleeping||m.hibernating)return fail(Error::Sleeping,"Choose awake, healthy companions.");for(unsigned j=0;j<i;++j)if(participants[j]==index)return fail(Error::Invalid,"Choose each companion only once.");++count;}
  if(!count)return fail(Error::NoParty,"Bring an awake companion.");
  for(unsigned i=0;i<3;++i)if(participants[i]!=kNoIndex)for(unsigned j=i+1;j<3;++j)if(participants[j]!=kNoIndex){CoupleRecord record{};const auto status=lookupBond(s,s.monsters[participants[i]].id,s.monsters[participants[j]].id,archive,record);if(status!=ArchiveStatus::Ok&&status!=ArchiveStatus::Missing)return fail(Error::ArchiveUnavailable,"Friendship records are unavailable.");if(!pair(s,s.monsters[participants[i]].id,s.monsters[participants[j]].id,false))++missing;}
  if(!archive&&s.affectionCount+missing>kMaxAffection)return fail(Error::Capacity,"Friendship records need more room.");
  for(unsigned i=0;i<3;++i)if(participants[i]!=kNoIndex)for(unsigned j=i+1;j<3;++j)if(participants[j]!=kNoIndex){auto* bond=pair(s,s.monsters[participants[i]].id,s.monsters[participants[j]].id,true,archive);if(!bond)return fail(Error::ArchiveUnavailable,"Friendship records are unavailable.");bond->value=std::min(100u,unsigned(bond->value)+6);bond->separatedAwakeMinutes=0;}
  for(unsigned i=0;i<3;++i)if(participants[i]!=kNoIndex){auto& m=s.monsters[participants[i]];m.playNeed=m.playNeed>35?m.playNeed-35:0;m.hunger=std::min(100u,unsigned(m.hunger)+5);if(m.playsToday<3)gainAffection(m,2);m.playsToday=std::min(255u,unsigned(m.playsToday)+1);}
  r=result(Error::None,"Your companions feel closer.",Changed);break;
 }
 case ActionKind::PlayFight:{if(a.a>=s.monsterCount||a.b>=s.monsterCount||a.a==a.b||!inParty(s,a.a)||!inParty(s,a.b))return fail(Error::NoParty,"Choose two team companions.");if(busy(s)||s.event.type!=EncounterType::None)return fail(Error::Busy,"Finish the encounter first.");auto& x=s.monsters[a.a];auto& y=s.monsters[a.b];if(!x.hp||!y.hp||x.sleeping||y.sleeping||x.hibernating||y.hibernating)return fail(Error::Sleeping,"Choose two awake companions.");if(a.c==2){s.interactUntilSecond=0;break;}if(x.playsToday>=3||y.playsToday>=3)return fail(Error::Locked,"Three play sessions are enough for today.");
 if(a.c==1){s.interactUntilSecond=s.elapsedSecond+9;break;}
 if(!s.interactUntilSecond||s.elapsedSecond+1<s.interactUntilSecond)return fail(Error::Busy,"Let the play fight finish first.");
 auto* friendship=pair(s,x.id,y.id,true,archive);if(!friendship)return fail(Error::ArchiveUnavailable,"Friendship record unavailable.");friendship->value=std::min(100u,unsigned(friendship->value)+6);friendship->separatedAwakeMinutes=0;s.interactUntilSecond=0;++x.playsToday;++y.playsToday;gainAffection(x,1);gainAffection(y,1);x.playNeed=x.playNeed>10?x.playNeed-10:0;y.playNeed=y.playNeed>10?y.playNeed-10:0;break;}
 case ActionKind::CourtshipGift:return fail(Error::Locked,"Bond Gifts are used only just before breeding; they do not increase Team Bond.");
 case ActionKind::AutoBattle:{
  if(!busy(s)||needsReplacement(s))return fail(Error::Busy,"Choose an available fighter first.");
  s.battle.phase=BattlePhase::Waiting;s.battle.autoControlled=1;s.battle.autoAtSecond=s.elapsedSecond+1;s.battle.commandMask&=0x80;r=result(Error::None,"Auto battle. Tap Commands to take control.");break;
 }
 case ActionKind::LearnSpell: {
  if(a.a>=s.monsterCount||a.b>=kSpellCount)return fail(Error::Invalid,"Choose a learned spell.");
  auto& m=s.monsters[a.a];const SpellMask bit=1u<<a.b;
  if(m.sleeping||m.hibernating)return fail(Error::Sleeping,"Let your companion wake first.");
  if(m.activeCount>kEquippedSpellLimit)return fail(Error::NeedSpellChoice,"Choose your three spells first.");
  if(!(m.spellHistory&bit)||knows(m,a.b))return fail(Error::Invalid,"Choose a remembered spell not already equipped.");
  if(busy(s)||s.event.type!=EncounterType::None)return fail(Error::Busy,"Change equipped spells outside encounters.");
  if(!spellUnlocked(m,a.b))return fail(Error::Locked,"This remembered spell needs more growth first.");
  const bool natural=(m.naturalHistory&bit)!=0;
  if(a.c==kNoIndex){
   if(m.activeCount>=kEquippedSpellLimit)return fail(Error::NeedSpellChoice,"Choose an old spell to replace.");
   m.activeSpells[m.activeCount++]=a.b;
  }else{
   if(m.activeCount>kEquippedSpellLimit)return fail(Error::NeedSpellChoice,"Choose your three equipped spells first.");
   if(a.c>=m.activeCount)return fail(Error::Invalid,"Choose an old spell to replace.");
   m.naturalSpells&=~(1u<<m.activeSpells[a.c]);m.activeSpells[a.c]=a.b;
  }
  if(natural)m.naturalSpells|=bit;
  m.pendingSpells&=~bit;r=result(Error::None,"Your companion chose a new spell.");break;
 }
 case ActionKind::DeclineSpell:{
  if(a.a>=s.monsterCount||a.b>=kSpellCount)return fail(Error::Invalid,"Choose a new spell.");
  auto& m=s.monsters[a.a];const SpellMask bit=1u<<a.b;if(!(m.pendingSpells&bit))return fail(Error::Invalid,"That spell choice is already resolved.");
  m.pendingSpells&=~bit;r=result(Error::None,"Spell kept in memory. Equipped spells unchanged.");break;
 }
 case ActionKind::SelectSpellLoadout:{
  if(a.a>=s.monsterCount)return fail(Error::Invalid,"Choose a companion.");
  auto& m=s.monsters[a.a];const SpellMask mask=SpellMask(a.b)|(SpellMask(a.c)<<16);if(bitCount(mask)>kEquippedSpellLimit||(mask&~m.spellHistory))return fail(Error::Invalid,"Choose up to three remembered spells.");
  if(busy(s)||s.event.type!=EncounterType::None)return fail(Error::Busy,"Change equipped spells outside encounters.");
  for(unsigned spell=0;spell<kSpellCount;++spell)if((mask&(1u<<spell))&&!spellUnlocked(m,spell))return fail(Error::Locked,"A selected spell needs more growth first.");
  unsigned count=0;SpellMask remaining=mask;for(unsigned i=0;i<m.activeCount;++i)if(remaining&(1u<<m.activeSpells[i])){remaining&=~(1u<<m.activeSpells[i]);m.activeSpells[count++]=m.activeSpells[i];}for(unsigned spell=0;spell<kSpellCount;++spell)if(remaining&(1u<<spell))m.activeSpells[count++]=spell;
  for(unsigned i=count;i<kMaxActiveSpells;++i){m.activeSpells[i]=0;}
  m.activeCount=count;m.naturalSpells=mask&m.naturalHistory;m.pendingSpells&=~mask;r=result(Error::None,"Three-slot spell selection saved.");break;
 }
 case ActionKind::SetSound:s.settings.soundEnabled=a.a?1:0;break;
 case ActionKind::PetTap:{const unsigned tile=s.world.y*9+s.world.x;if(a.a>=s.monsterCount||!inParty(s,a.a))return fail(Error::Invalid,"Tap a trail companion.");s.interactUntilSecond=s.elapsedSecond+2;if(s.world.tileTaps[tile]<8)++s.world.tileTaps[tile];const unsigned threshold=2+(tile*17+s.rng%7)%5;if(!s.world.tileFinds[tile]&&s.world.tileTaps[tile]>=threshold){s.world.tileFinds[tile]=1;s.inventory.food=std::min<unsigned>(60000,s.inventory.food+1);r.events|=Found;std::snprintf(r.message,112,"Your companion found a tucked-away meal!");}break;}
 case ActionKind::Zoom:{if(a.a>=81||!s.world.visited[a.a])return fail(Error::Locked,"Visit a place before using Zoom.");const unsigned x=a.a%9,y=a.a/9;
  if(s.chapter.region){const auto area=chapterAreaAt(s,x,y);const bool cleared=area<5&&(s.chapter.areaCleared[s.chapter.region-1]&(1u<<area));if(!(x==4&&y==7)&&!cleared)return fail(Error::Locked,"Zoom needs your landing camp or a cleared settlement.");if(!canEnterTile(s,x,y))return fail(Error::Locked,"Your team cannot reach that terrain yet.");}
  else{int town=-1;for(unsigned i=0;i<3;i++)if(x==townX[i]&&y==townY[i])town=i;const bool beacon=(x==1&&y==2)||(x==7&&y==1)||(x==4&&y==7)||(x==7&&y==7)||(x==1&&y==5);if(!(x==4&&y==4)&&!(town>=0&&s.world.guardianDefeated[town])&&!beacon)return fail(Error::Locked,"Zoom needs a relit town or visited beacon.");}
  if(!s.inventory.feathers){return fail(Error::NeedItem,"You need a Zoom Feather.");}
  if(x==s.world.x&&y==s.world.y){return fail(Error::Invalid,"Already here.");}
  --s.inventory.feathers;s.world.x=x;s.world.y=y;s.world.inTown=0;s.world.camp=0;s.world.stepRemainder=0;reveal(s);break;}
 default:return fail(Error::Invalid,"Unknown action.");
 }
 finishResult(s,r);return r;
}

namespace {
FamilyNode residentFamily(const State& s,unsigned i){
 FamilyNode node{};const auto& m=s.monsters[i];const auto& n=s.lineage[i];node.id=m.id;node.parentA=n.parentA;node.parentB=n.parentB;node.partnerId=m.partnerId;node.generation=n.generation;node.species=m.species;node.sex=m.sex;node.stage=m.stage;node.flags=(m.hibernating?FamilyHibernating:0)|(m.bred?FamilyBred:0)|(s.chapter.residentWorld[i]<<4);std::memcpy(node.nickname,m.nickname,sizeof(node.nickname));return node;
}
CoupleRecord residentCouple(const State& s,unsigned i){
 CoupleRecord p{};const auto& m=s.monsters[i];p.a=std::min(m.id,m.partnerId);p.b=std::max(m.id,m.partnerId);
 for(unsigned j=0;j<s.lineageCount;++j){const auto& n=s.lineage[j];if(((n.parentA==p.a&&n.parentB==p.b)||(n.parentA==p.b&&n.parentB==p.a))&&p.childCount<2)p.children[p.childCount++]=n.id;}
 for(unsigned j=0;j<s.affectionCount;++j)if(s.affection[j].a==p.a&&s.affection[j].b==p.b){p.affection=s.affection[j].value;p.separatedAwakeMinutes=s.affection[j].separatedAwakeMinutes;}
 return p;
}
CoupleRecord bondRecord(const Affection& a){CoupleRecord p{};p.a=a.a;p.b=a.b;p.affection=a.value;p.separatedAwakeMinutes=a.separatedAwakeMinutes;return p;}
const Affection* cachedBond(const State& s,EntityId a,EntityId b){for(unsigned i=0;i<s.affectionCount;++i)if(s.affection[i].a==a&&s.affection[i].b==b)return &s.affection[i];return nullptr;}
}
ArchiveStatus familyNode(const State& s,EntityId id,FamilyNode& out,const FamilyArchive* archive){
 const int i=findMonster(s,id);if(i>=0){out=residentFamily(s,static_cast<unsigned>(i));return ArchiveStatus::Ok;}
 if(!s.archiveHead.sequence)return ArchiveStatus::Missing;
 return archive?archive->parents(s.gameUuid,s.archiveHead,id,out):ArchiveStatus::Unsupported;
}
ArchiveStatus initialArchiveBatch(const State& s,std::uint32_t& cursor,ArchiveBatch& batch,bool& done){
 batch.count=0;const unsigned limit=2*s.monsterCount+s.affectionCount;
 if(cursor>limit)return ArchiveStatus::Corrupt;
 while(cursor<limit&&batch.count<kArchiveBatchRecords){const auto index=cursor++;ArchiveRecord r{};bool emit=false;
  if(index<s.monsterCount){r.kind=ArchiveRecordKind::Birth;r.birth=residentFamily(s,index);emit=true;}
  else if(index<2*s.monsterCount){const auto i=index-s.monsterCount;const auto& m=s.monsters[i];if(m.partnerId&&m.id<m.partnerId){r.kind=ArchiveRecordKind::Couple;r.couple=residentCouple(s,i);if(!r.couple.childCount)return ArchiveStatus::Corrupt;emit=true;}}
  else {r.kind=ArchiveRecordKind::Couple;r.couple=bondRecord(s.affection[index-2*s.monsterCount]);emit=true;}
  if(emit)batch.records[batch.count++]=r;
 }
 done=cursor==limit;return ArchiveStatus::Ok;
}
ArchiveStatus archiveDeltaBatch(const State& before,const State& after,std::uint32_t& cursor,ArchiveBatch& batch,bool& done){
 batch.count=0;const unsigned birthEnd=after.monsterCount,coupleEnd=birthEnd+after.monsterCount,coldEnd=coupleEnd+before.monsterCount,bondEnd=coldEnd+after.affectionCount,limit=bondEnd+before.affectionCount;
 if(cursor>limit)return ArchiveStatus::Corrupt;
 while(cursor<limit&&batch.count<kArchiveBatchRecords){const auto index=cursor++;ArchiveRecord r{};bool emit=false;
  if(index<birthEnd){const auto& m=after.monsters[index];if(findMonster(before,m.id)<0&&m.id>=before.nextMonsterId){r.kind=ArchiveRecordKind::Birth;r.birth=residentFamily(after,index);emit=true;}}
  else if(index<coupleEnd){const auto i=index-birthEnd;const auto& m=after.monsters[i];const int old=findMonster(before,m.id);if(m.partnerId&&m.id<m.partnerId&&old>=0&&!before.monsters[old].partnerId){r.kind=ArchiveRecordKind::Couple;r.couple=residentCouple(after,i);if(!r.couple.childCount)return ArchiveStatus::Corrupt;emit=true;}}
  else if(index<coldEnd){const auto i=index-coupleEnd;const auto& m=before.monsters[i];if(findMonster(after,m.id)<0){r.kind=ArchiveRecordKind::ColdPet;r.pet.family=residentFamily(before,i);r.pet.family.flags|=FamilyCold|FamilyHibernating;const int newborn=findMonster(before,before.pendingRecruitId);if(newborn>=0&&!after.pendingRecruitId&&(before.lineage[newborn].parentA==m.id||before.lineage[newborn].parentB==m.id))r.pet.family.flags|=FamilyDeparted;r.pet.monsterBytes=sizeof(Monster);auto cold=m;cold.hibernating=1;std::memcpy(r.pet.monster,&cold,sizeof(cold));emit=true;}}
  else if(index<bondEnd){/* Warm bond values are journaled in State, not the permanent log. */}
  else {const auto& p=before.affection[index-bondEnd];if(!cachedBond(after,p.a,p.b)){r.kind=ArchiveRecordKind::Couple;r.couple=bondRecord(p);emit=true;}}
  if(emit)batch.records[batch.count++]=r;
 }
 done=cursor==limit;return ArchiveStatus::Ok;
}
Result coldArchive(State& s,std::uint8_t index){
 if(!atHome(s))return result(Error::NeedHome,"Visit the home stable first.");
 if(busy(s)||s.event.type!=EncounterType::None)return result(Error::Busy,"Finish the encounter first.");
 if(index>=s.monsterCount)return result(Error::Invalid,"Choose a resident companion.");
 if(!chapterResidentLocal(s,index))return result(Error::Locked,"That companion rests at the other base.");
 const auto id=s.monsters[index].id;
 if(isEgg(s.monsters[index]))return result(Error::Locked,"Eggs stay in the nursery until hatched.");
 if(inParty(s,index)||!s.monsters[index].hibernating||id==s.pendingRecruitId)return result(Error::Sleeping,"Hibernate a companion outside your trail team first.");
 chapterResidentRemoved(s,index);for(unsigned i=index;i+1<s.monsterCount;++i){s.monsters[i]=s.monsters[i+1];s.lineage[i]=s.lineage[i+1];}
 --s.monsterCount;--s.lineageCount;s.monsters[s.monsterCount]={};s.lineage[s.lineageCount]={};
 for(unsigned i=0;i<s.partyCount;++i)if(s.party[i]>index)--s.party[i];
 for(unsigned i=0;i<s.affectionCount;){if(s.affection[i].a==id||s.affection[i].b==id){for(unsigned j=i;j+1<s.affectionCount;++j)s.affection[j]=s.affection[j+1];s.affection[--s.affectionCount]={};}else ++i;}
 sealState(s);auto r=result(Error::None,"Your companion rests safely in the cold stable.",Changed);r.monsterId=id;return r;
}
Result restoreCold(State& s,const PetRecord& pet){
 if(!atHome(s))return result(Error::NeedHome,"Visit the home stable first.");
 if(busy(s)||s.event.type!=EncounterType::None)return result(Error::Busy,"Finish the encounter first.");
 if(s.monsterCount>=kMaxMonsters)return result(Error::Capacity,"Hibernate another resident to make room.");
 if(pet.family.flags&FamilyDeparted)return result(Error::Locked,"This parent has said goodbye permanently.");
 const unsigned base=(pet.family.flags>>4)&3;if(base>2||(base!=s.chapter.region&&!(s.chapter.magicStable&(1u<<s.chapter.branch))))return result(Error::Locked,"Visit that companion's base or use the Magic Stable.");
 if(pet.format!=kArchivePetFormat||pet.monsterBytes!=sizeof(Monster))return result(Error::Invalid,"Cold stable record needs recovery.");
 Monster m{};std::memcpy(&m,pet.monster,sizeof(m));upgradePet(m);const auto& n=pet.family;
 if(!m.id||m.id>=s.nextMonsterId||m.lineageId!=m.id||m.id!=n.id||m.species!=n.species||m.sex!=n.sex||m.stage!=n.stage||m.partnerId!=n.partnerId||!m.hibernating||!(n.flags&FamilyCold)||findMonster(s,m.id)>=0||!n.generation||n.parentA>=n.id||n.parentB>=n.id||((n.parentA==0)!=(n.parentB==0))||m.species>=kSpeciesCount||!s.ownedSpecies[m.species])return result(Error::Invalid,"Cold stable record needs recovery.");
 unsigned index=0;while(index<s.monsterCount&&s.monsters[index].id<m.id)++index;
 const auto oldCrc=s.crc;const auto oldUnusedWorld=s.chapter.residentWorld[s.monsterCount];chapterResidentInserted(s,index);const auto oldUnused=s.monsters[s.monsterCount];const auto oldUnusedLineage=s.lineage[s.lineageCount];for(unsigned i=s.monsterCount;i>index;--i){s.monsters[i]=s.monsters[i-1];s.lineage[i]=s.lineage[i-1];}
 s.monsters[index]=m;s.lineage[index]={n.id,n.parentA,n.parentB,n.generation};++s.monsterCount;++s.lineageCount;for(unsigned i=0;i<s.partyCount;++i)if(s.party[i]>=index)++s.party[i];sealState(s);
 if(!validateState(s)){chapterResidentRemoved(s,index);for(unsigned i=index;i+1<s.monsterCount;++i){s.monsters[i]=s.monsters[i+1];s.lineage[i]=s.lineage[i+1];}--s.monsterCount;--s.lineageCount;s.monsters[s.monsterCount]=oldUnused;s.lineage[s.lineageCount]=oldUnusedLineage;for(unsigned i=0;i<s.partyCount;++i)if(s.party[i]>index)--s.party[i];s.chapter.residentWorld[s.monsterCount]=oldUnusedWorld;s.crc=oldCrc;return result(Error::Invalid,"Cold stable record needs recovery.");}
 auto r=result(Error::None,"Your companion is back in the home stable.",Changed);r.monsterId=m.id;return r;
}

namespace { template<class S> std::uint32_t checksum(const S& s){std::uint32_t crc=0xffffffffu;const auto* bytes=reinterpret_cast<const std::uint8_t*>(&s);for(std::size_t i=0;i<offsetof(S,crc);i++){crc^=bytes[i];for(unsigned b=0;b<8;b++)crc=(crc>>1)^(0xedb88320u&(~(crc&1u)+1u));}return ~crc;} }
Result renameMonster(State& s,EntityId id,const char* name){
  if(!name||s.battle.phase==BattlePhase::Waiting||s.battle.phase==BattlePhase::Manual)return result(Error::Busy,"Cannot rename during battle.");
  unsigned index=0;for(;index<s.monsterCount&&s.monsters[index].id!=id;++index){}
  if(index==s.monsterCount)return result(Error::Invalid,"That companion is unavailable.");
  while(*name==' ')++name;
  std::size_t length=std::strlen(name);while(length&&name[length-1]==' ')--length;
  if(!length||length>=sizeof(s.monsters[index].nickname))return result(Error::Invalid,"Use 1 to 19 letters or symbols.");
  for(std::size_t i=0;i<length;++i)if(static_cast<unsigned char>(name[i])<32||static_cast<unsigned char>(name[i])>126)return result(Error::Invalid,"Use the letters and symbols on the keyboard.");
  char clean[20]{};std::memcpy(clean,name,length);
  if(!std::strcmp(clean,s.monsters[index].nickname))return result();
  std::memcpy(s.monsters[index].nickname,clean,sizeof(clean));sealState(s);
  return result(Error::None,"Companion renamed.",Changed);
}
bool dexStageCollected(const State& s,std::uint8_t species,std::uint8_t stage){
 if(species>=kSpeciesCount||stage<1||stage>3||!s.catalog[species])return false;
 if(s.catalog[species]&(1u<<stage))return true;
 for(unsigned i=0;i<s.monsterCount&&i<kMaxMonsters;++i){const auto& m=s.monsters[i];if(m.species==species&&m.stage==stage&&!isEgg(m))return true;}
 return false;
}
void sealState(State& s){
 // Record only real owned forms, after recruitment has set its final stage.
 // Eggs reveal no growth artwork; old Boolean catalog entries remain valid.
 for(unsigned i=0;i<s.monsterCount&&i<kMaxMonsters;++i){const auto& m=s.monsters[i];if(m.species<kSpeciesCount&&m.stage>=1&&m.stage<=3&&(s.catalog[m.species]&1)&&!isEgg(m))s.catalog[m.species]|=1u<<m.stage;}
 s.magic=kMagic;s.version=kSaveVersion;s.bytes=sizeof(State);s.crc=checksum(s);}
namespace {
template<class S> bool validateStateImpl(const S& s,bool legacyCaps){
 constexpr bool legacySpells=std::is_same<S,legacy_v1::State>::value;
 constexpr bool old3=std::is_same<S,legacy_v3::State>::value;
 constexpr bool old4=std::is_same<S,legacy_v4::State>::value;
 constexpr bool old5=std::is_same<S,legacy_v5::State>::value;
 constexpr unsigned speciesLimit=legacySpells?19:old3?20:old4?21:old5?22:kSpeciesCount;
 constexpr bool legacyLayout=!std::is_same<S,State>::value&&!old3&&!old4&&!old5;
 constexpr unsigned spellCount=legacySpells?6:old3?23:kSpellCount,spellLimit=legacySpells?4:kMaxActiveSpells;
 constexpr unsigned levelLimit=legacySpells?30:kMaxLevel,recipeCount=legacySpells?13:old3?14:kRecipeCount;
 constexpr unsigned spellMask=(1u<<spellCount)-1;
 const auto* historicalWorld=&s.world;if constexpr(std::is_same<S,State>::value)if(s.chapter.region)historicalWorld=&s.chapter.worlds[0];
 bool nurseryOnly=false;if constexpr(!legacyLayout)for(unsigned i=0;i<std::min<unsigned>(s.monsterCount,kMaxMonsters);++i)nurseryOnly|=isEgg(s.monsters[i]);
 if(s.magic!=kMagic||s.version!=(legacySpells?1:legacyLayout?2:old3?3:old4?4:old5?5:kSaveVersion)||s.bytes!=sizeof(S)||
    !s.rng||!s.monsterCount||s.monsterCount>sizeof(s.monsters)/sizeof(s.monsters[0])||
    s.lineageCount<s.monsterCount||s.lineageCount>sizeof(s.lineage)/sizeof(s.lineage[0])||
    s.affectionCount>sizeof(s.affection)/sizeof(s.affection[0])||(!s.partyCount&&!nurseryOnly)||s.partyCount>3||
    s.encounterTickets>60||s.world.x>8||s.world.y>8||s.world.direction>3||
    s.world.stepRemainder>=300||s.settings.bedMinute>=1440||s.settings.wakeMinute>=1440||
    s.reportCount>5||s.wallMinute>1000000000000ull||s.elapsedSecond>1000000000000000ull||
    s.totalSteps>1000000000000ull){return false;}
 if(checksum(s)!=s.crc){return false;}
 if constexpr(!legacyLayout){if(s.companionRulesTag==kCompanionRulesTag){if(s.inventory.revivals>60000||s.featuredSlot>=kPartySize)return false;for(unsigned i=0;i<s.monsterCount;++i){const auto& m=s.monsters[i];if((m.conditionTag==0xa5&&(m.persistentShield>100||m.persistentShieldTurns>2))||(m.conditionTag==0xa7&&(m.persistentShield>100||(m.persistentShieldTurns&3)>2)))return false;}}
 if(s.battle.reserved[1]==0xd1||s.battle.reserved[1]==0xd2){if(s.battle.reserved[0]>=s.partyCount||s.battle.benchCount>2)return false;for(unsigned i=0;i<s.battle.benchCount;++i)if(s.battle.benchSpecies[i]>=kSpeciesCount||s.battle.benchLevels[i]<1||s.battle.benchLevels[i]>100)return false;}}
 if(s.pendingRecruitId&&findMonster(s,s.pendingRecruitId)<0){return false;}
 for(unsigned i=0;i<s.lineageCount;i++){const auto& n=s.lineage[i];if(!n.id||(legacyLayout&&n.id!=i+1)||n.parentA>=n.id||n.parentB>=n.id||((n.parentA==0)!=(n.parentB==0))||(n.parentA&&n.parentA==n.parentB))return false;if constexpr(!legacyLayout){if(!n.generation||n.id>=s.nextMonsterId)return false;for(unsigned j=0;j<i;++j)if(s.lineage[j].id>=n.id)return false;}}
 for(unsigned i=0;i<s.monsterCount;i++){const auto& m=s.monsters[i];if constexpr(!legacyLayout){if(innResting(m)&&(!s.world.inTown||!inParty(s,i)||m.hibernating||!m.earlySleep||m.sleepMinutes||(m.wakeLockedUntilMinute&kInnDeadlineMask)>1000000000000600ull))return false;if(isEgg(m)&&(!m.hibernating||m.level!=1||m.stage!=1||m.sleeping||m.bred||m.persistentShieldTurns>1||inParty(s,i)))return false;if(!validCareClock(m.awakeHungerMinutes,30)||!validCareClock(m.awakePlayMinutes,45))return false;}if(!m.id||m.id>=s.nextMonsterId||!m.lineageId||(legacyLayout&&m.lineageId>s.lineageCount)||m.species>=(legacyLayout?(legacySpells?19:20):speciesLimit)||m.sex>1||m.stage!=(m.growth>=100?3:m.growth>=40?2:1)||m.growth>100||m.bond>100||m.hunger>100||m.playNeed>100||m.cleanliness>100||m.level<1||m.level>levelLimit||(m.grade>10&&!(m.grade&0x80))||(legacySpells&&m.activeCount<1)||m.activeCount>spellLimit||m.passiveCount>2||m.spellHistory>spellMask||m.pendingSpells>spellMask||(m.pendingSpells&~m.spellHistory)||m.sleepMinutes>480||m.hibernating>1||m.bred>1||m.sleeping>1||m.earlySleep>1||m.growthShownStage>m.stage||awayMinutes(m.masterAwayAwakeMinutes)>1000000||(activityTagged(m.masterAwayAwakeMinutes)&&(((m.masterAwayAwakeMinutes>>24)&15)>9||((m.masterAwayAwakeMinutes>>20)&15)>kDailyAffectionGain))||!std::memchr(m.nickname,0,sizeof(m.nickname))||!s.catalog[m.species])return false;const auto st=calculatedStats(m,!legacyCaps);if(m.hp>st.hp||m.mp>st.mp||m.sleepStartHp>st.hp||m.sleepStartMp>st.mp)return false;for(unsigned j=0;j<i;j++)if(s.monsters[j].id==m.id||s.monsters[j].lineageId==m.lineageId)return false;for(unsigned j=0;j<m.activeCount;j++){if(m.activeSpells[j]>=spellCount)return false;for(unsigned k=0;k<j;k++)if(m.activeSpells[k]==m.activeSpells[j])return false;}for(unsigned j=0;j<m.passiveCount;j++){if(m.passives[j]>=kPassiveCount)return false;for(unsigned k=0;k<j;k++)if(m.passives[k]==m.passives[j])return false;}if(m.bred!=(m.partnerId!=0))return false;
 if constexpr(!legacySpells){
  const auto active=activeSpellMask(m);if(m.naturalHistory>spellMask||(m.naturalHistory&~m.spellHistory)||m.naturalSpells!=(active&m.naturalHistory)||bitCount(m.naturalSpells)>kNaturalSpellLimit||bitCount(active&~m.naturalSpells)>kInheritedSpellLimit||(active&~m.spellHistory)||(active&m.pendingSpells))return false;
  std::uint8_t plan[kNaturalSpellLimit];plannedNaturalSpells(m.species,plan);
  for(unsigned n=0;n<kNaturalSpellLimit;++n){const auto& def=spells[plan[n]];const auto learn=m.naturalLearnLevels[n];
  const bool oldBand=plan[n]<6?(learn>=3&&learn<=15):plan[n]<12?(learn>=16&&learn<=45):false;
  if((learn<def.minLearnLevel||learn>def.maxLearnLevel)&&!oldBand)return false;
  if(plan[n]>=6&&(m.naturalHistory&(1u<<plan[n]))&&m.level<m.naturalLearnLevels[n])return false;}
  if(m.species==20)for(unsigned spell=0;spell<kSpellCount;++spell)if((m.spellHistory&(1u<<spell))&&spells[spell].stars<3)return false;
  unsigned signatures=0;for(unsigned spell=0;spell<kSpellCount;++spell)if(spells[spell].signature){const SpellMask bit=1u<<spell;if((m.spellHistory&bit)&&(!(m.naturalHistory&bit)||!(naturalSpellMask(m.species)&bit)))return false;if(active&bit)++signatures;}if(signatures>1)return false;
 }
 }
 for(unsigned i=0;i<s.monsterCount;i++){const auto& m=s.monsters[i];if constexpr(!legacyLayout){if(m.id!=m.lineageId||s.lineage[i].id!=m.id)return false;}if(m.partnerId){const int p=findMonster(s,m.partnerId);if constexpr(legacyLayout){if(p<0||relatedImpl(s,m.id,m.partnerId))return false;}if(p>=0&&(p==static_cast<int>(i)||s.monsters[p].partnerId!=m.id||!s.monsters[p].bred||m.sex==s.monsters[p].sex))return false;}}
 for(unsigned species=0;species<sizeof(s.catalog);species++){if constexpr(std::is_same<S,State>::value||old5){if(species>=speciesLimit&&(s.catalog[species]||s.ownedSpecies[species]))return false;}unsigned warm=0;for(unsigned i=0;i<s.monsterCount;i++)warm+=s.monsters[i].species==species;if constexpr(legacyLayout){if(s.catalog[species]!=(warm?1:0))return false;}else{if(s.ownedSpecies[species]<warm||(s.catalog[species]&&(!(s.catalog[species]&1)||(s.catalog[species]&~15u)))||(s.ownedSpecies[species]&&!s.catalog[species]))return false;}}
 if constexpr(!legacyLayout){if(s.lineageCount!=s.monsterCount||(!s.gameUuid.low&&!s.gameUuid.high)||(!s.archiveHead.sequence&&(s.archiveHead.checksum||s.archiveHead.reserved))||s.archiveHead.reserved)return false;}
 for(unsigned i=0;i<s.lineageCount;i++){const auto& n=s.lineage[i];if(!n.parentA)continue;int a=-1,b=-1;for(unsigned j=0;j<s.monsterCount;j++){if(s.monsters[j].lineageId==n.parentA)a=j;if(s.monsters[j].lineageId==n.parentB)b=j;}if constexpr(legacyLayout){if(a<0||b<0)return false;}if(a>=0&&b>=0&&(s.monsters[a].sex==s.monsters[b].sex||s.monsters[a].partnerId!=s.monsters[b].id||s.monsters[b].partnerId!=s.monsters[a].id))return false;if constexpr(!legacyLayout){if(a>=0&&b>=0&&n.generation!=1+std::max(s.lineage[a].generation,s.lineage[b].generation))return false;}}
 if constexpr(!legacyLayout){for(unsigned i=0;i<s.lineageCount;++i)if(!s.lineage[i].parentA&&s.lineage[i].generation!=1)return false;}
 for(unsigned i=0;i<s.partyCount;i++){if(s.party[i]>=s.monsterCount||s.monsters[s.party[i]].hibernating)return false;for(unsigned j=0;j<i;j++)if(s.party[j]==s.party[i])return false;}
 for(unsigned i=0;i<s.affectionCount;i++){const auto& p=s.affection[i];if(!p.a||p.a>=p.b||p.b>=s.nextMonsterId||(legacyLayout&&(findMonster(s,p.a)<0||findMonster(s,p.b)<0))||p.value>100||p.separatedAwakeMinutes>1000000)return false;for(unsigned j=0;j<i;j++)if(s.affection[j].a==p.a&&s.affection[j].b==p.b)return false;}
 for (unsigned i = 0; i < 81; ++i) {
   if (s.world.revealed[i] > 1 || s.world.visited[i] > 1 ||
       s.world.tileTaps[i] > 8 || s.world.tileFinds[i] > 1 ||
       (s.world.visited[i] && !s.world.revealed[i])) return false;
 }
 if (!s.world.visited[s.world.y * 9 + s.world.x]) return false;
 if constexpr(std::is_same<S,State>::value){if(!chapterValid(s)||(!s.chapter.region&&!s.world.visited[40]))return false;}else if(!s.world.visited[40])return false;
 for (unsigned i = 0; i < 3; ++i) {
   if (s.world.guardianDefeated[i] > 1 ||
       s.world.townRestored[i] > s.world.guardianDefeated[i] ||
       s.world.townDiscovered[i] > 1 ||
       (s.world.guardianDefeated[i] && !s.world.townDiscovered[i])) return false;
 }
 if (s.breederUnlocked && (!historicalWorld->guardianDefeated[0] || !historicalWorld->guardianDefeated[1])) return false;
 const auto& b=s.battle;if(!legacyCaps&&(b.enemyMaxHp>(b.guardian?500:kStatCap)||b.enemyHp>(b.guardian?500:kStatCap)||b.enemyMp>kStatCap))return false;if(static_cast<unsigned>(b.phase)>static_cast<unsigned>(legacyLayout||old3||old4?BattlePhase::Fled:BattlePhase::EnemyFled))return false;if(static_cast<unsigned>(b.phase)!=0){if(static_cast<unsigned>(s.event.type)!=0)return false;if(!b.id||b.enemySpecies>=(legacyLayout?(legacySpells?19:20):speciesLimit)||b.enemyLevel<1||b.enemyLevel>levelLimit||!b.enemyMaxHp||b.enemyHp>b.enemyMaxHp||b.round<1||b.round>(legacyLayout?31:61)||b.guardian>1||b.arena>1||(b.arena&&(b.guardian||b.recruitEligible))||b.guardianIndex>2||b.treatBonus>300||(legacyLayout||old3?b.commandMask>7:(b.commandMask&0x78)!=0)||b.recruitEligible>1||b.recruitmentTried>1||b.autoControlled>1||b.treatTiers[0]+b.treatTiers[1]+b.treatTiers[2]!=b.treatsUsed)return false;for(unsigned i=0;i<3;i++)if((b.commandMask&(1<<i))&&(i>=s.partyCount||b.commands[i]>(legacyLayout?4:5)||(b.commands[i]==1&&b.commandArgs[i]>=spellCount)||(b.commands[i]==2&&b.commandArgs[i]>2)||((b.commands[i]==3||b.commands[i]==4||b.commands[i]==5)&&b.commandArgs[i]>=s.partyCount)))return false;}
 for(unsigned i=0;i<s.reportCount;i++){if(!std::memchr(s.reports[i].text,0,sizeof(s.reports[i].text)))return false;}
 if (static_cast<unsigned>(s.event.type)>3 || (static_cast<unsigned>(s.event.type)!=0 && (!s.event.id || s.event.detail>=recipeCount))) return false;
 if (s.knownRecipeHints >= (1u << recipeCount)) return false;
 for (unsigned i=0;i<3;++i) {
   const auto& q=s.quests[i];
   if(q.accepted>1 || q.startSteps>s.totalSteps || q.startVictories>s.wildVictories ||
      ((q.accepted||q.completions)&&!historicalWorld->guardianDefeated[i]) ||
      (q.completions&&q.lastClaimDay>s.wallMinute/1440+(legacyLayout?0:1))) return false;
 }
 return true;
}
} // namespace
bool validateState(const State& s){return validateStateImpl(s,false);}
namespace {
// Raw zero storage keeps this 3 KiB working record out of ESP task stacks and
// flash-backed initializers. Runtime invokes validation under its game lock.
struct alignas(ArchiveBatch) FamilyValidationStorage { std::uint8_t bytes[sizeof(ArchiveBatch)]; };
HW_BOOT_SCRATCH_ATTR FamilyValidationStorage familyValidationStorage{};
}
ArchiveStatus validateFamilyState(const State& s,const FamilyArchive& archive){
 if(!validateState(s))return ArchiveStatus::Corrupt;
 if(!s.archiveHead.sequence)return ArchiveStatus::Missing;
 auto& batch=*::new(static_cast<void*>(&familyValidationStorage)) ArchiveBatch;
 bool found[kMaxMonsters]{};EntityId partners[kMaxMonsters]{};
 std::uint64_t owned[kSpeciesCount]{},departed[kSpeciesCount]{};EntityId lastBirth=0;bool haveBirth=false;
 auto head=s.archiveHead;
 while(head.sequence){ArchiveRef previous{};const auto status=archive.readBatch(s.gameUuid,head,batch,previous);if(status!=ArchiveStatus::Ok)return status;
  for(unsigned n=batch.count;n>0;--n){const auto& record=batch.records[n-1];
   if(record.kind==ArchiveRecordKind::ColdPet&&(record.pet.family.flags&FamilyDeparted))++departed[record.pet.family.species];
   if(record.kind==ArchiveRecordKind::Birth){const auto& birth=record.birth;
    if((haveBirth&&birth.id>=lastBirth)||birth.id>=s.nextMonsterId||owned[birth.species]==std::numeric_limits<std::uint64_t>::max())return ArchiveStatus::Corrupt;
    haveBirth=true;lastBirth=birth.id;++owned[birth.species];const int i=findMonster(s,birth.id);
    if(i>=0){const auto& m=s.monsters[i];const auto& node=s.lineage[i];if(found[i]||birth.parentA!=node.parentA||birth.parentB!=node.parentB||birth.generation!=node.generation||birth.species!=m.species)return ArchiveStatus::Corrupt;found[i]=true;if(birth.partnerId){if(partners[i]&&partners[i]!=birth.partnerId)return ArchiveStatus::Corrupt;partners[i]=birth.partnerId;}}
   }else if(record.kind==ArchiveRecordKind::Couple&&record.couple.childCount){const auto& couple=record.couple;
    const int a=findMonster(s,couple.a),b=findMonster(s,couple.b);
    if(a>=0){if(partners[a]&&partners[a]!=couple.b)return ArchiveStatus::Corrupt;partners[a]=couple.b;}
    if(b>=0){if(partners[b]&&partners[b]!=couple.a)return ArchiveStatus::Corrupt;partners[b]=couple.a;}
   }
  }
  head=previous;
 }
 for(unsigned i=0;i<s.monsterCount;++i)if(!found[i]||partners[i]!=s.monsters[i].partnerId)return ArchiveStatus::Corrupt;
 for(unsigned species=0;species<kSpeciesCount;++species)if(departed[species]>owned[species]||owned[species]-departed[species]!=s.ownedSpecies[species])return ArchiveStatus::Corrupt;
 return ArchiveStatus::Ok;
}

bool validateStateForLoad(const State& s){return validateStateImpl(s,true);}
Result normalizeStatCaps(State& s) {
 if(!validateStateForLoad(s))return result(Error::Invalid,"Saved game needs recovery.");
 const bool changed=clampStatCaps(s);
 if(changed)sealState(s);
 return result(Error::None,"",changed?static_cast<std::uint32_t>(Changed):0u);
}
namespace {
// Two bounded BSS buffers are intentionally boot-only/non-reentrant: ESP32 main
// task stacks must not hold a ~10 KiB state plus another legacy state.
union LegacyDecodeScratch { legacy_v1::State v1; legacy_v2::State v2; legacy_v3::State v3; legacy_v4::State v4; legacy_v5::State v5; };
struct BootDecodeScratch { LegacyDecodeScratch old; State current; };
HW_BOOT_SCRATCH_ATTR BootDecodeScratch bootDecode{};
static_assert(sizeof(legacy_v1::State)==9536&&sizeof(legacy_v1::Monster)==96,"Original version1 layout stays frozen");
static_assert(sizeof(legacy_v2::State)==10568&&sizeof(legacy_v2::Monster)==112,"Released version2 layout stays frozen");
static_assert(sizeof(Monster)<=kArchivePetBytes,"Cold payload must fit the bounded archive record");
bool authenticatePayload(const void* payload,std::size_t size,std::uint16_t& version){
 if(!payload||size<8)return false;
 std::memcpy(&version,static_cast<const std::uint8_t*>(payload)+offsetof(State,version),sizeof(version));
 if(version==1&&size==sizeof(legacy_v1::State)){std::memcpy(&bootDecode.old.v1,payload,size);return validateStateImpl(bootDecode.old.v1,true);}
 if(version==2&&size==sizeof(legacy_v2::State)){std::memcpy(&bootDecode.old.v2,payload,size);return validateStateImpl(bootDecode.old.v2,false);}
 if(version==3&&size==sizeof(legacy_v3::State)){std::memcpy(&bootDecode.old.v3,payload,size);return validateStateImpl(bootDecode.old.v3,false);}
 if(version==4&&size==sizeof(legacy_v4::State)){std::memcpy(&bootDecode.old.v4,payload,size);return validateStateImpl(bootDecode.old.v4,false);}
 if(version==5&&size==sizeof(legacy_v5::State)){std::memcpy(&bootDecode.old.v5,payload,size);return validateStateImpl(bootDecode.old.v5,false);}
 if(version==kSaveVersion&&size==sizeof(State)){std::memcpy(&bootDecode.current,payload,size);return validateState(bootDecode.current);}
 return false;
}
template<class T,class U>void copySavedField(T& to,const U& from){static_assert(sizeof(T)==sizeof(U),"Explicit migration needed for changed saved fields");std::memcpy(&to,&from,sizeof(to));}
template<class Old>bool migrateCatalogState(const Old& old,State& current){
 std::memset(&current,0,sizeof(current));
#define COPY3(field) copySavedField(current.field,old.field)
 COPY3(rng);COPY3(nextBattleId);COPY3(wallMinute);COPY3(elapsedSecond);COPY3(totalSteps);COPY3(interactUntilSecond);COPY3(completedEncounters);COPY3(wildVictories);COPY3(encounterTickets);COPY3(settings);COPY3(world);COPY3(inventory);COPY3(monsters);COPY3(lineage);COPY3(affection);COPY3(lineageCount);COPY3(affectionCount);COPY3(nextMonsterId);COPY3(monsterCount);COPY3(party);COPY3(partyCount);COPY3(breederUnlocked);COPY3(sleepy);COPY3(featuredSlot);COPY3(companionRulesTag);COPY3(battle);COPY3(event);COPY3(quests);COPY3(knownRecipeHints);COPY3(encounterPacing);COPY3(reports);COPY3(reportCount);COPY3(pendingRecruitId);COPY3(savedWallSecond);COPY3(gameUuid);COPY3(archiveHead);
#undef COPY3
 if constexpr(std::is_same<Old,legacy_v5::State>::value)current.arenaProgress=old.arenaProgress;
 std::memcpy(current.catalog,old.catalog,sizeof(old.catalog));std::memcpy(current.ownedSpecies,old.ownedSpecies,sizeof(old.ownedSpecies));sealState(current);return validateState(current);
}
template<class Old>bool migrateLegacy(const Old& old,State& current){
 constexpr bool v1=std::is_same<Old,legacy_v1::State>::value;
 std::memset(&current,0,sizeof(current));
#define HW_COPY(field) copySavedField(current.field,old.field)
 HW_COPY(rng);HW_COPY(nextBattleId);HW_COPY(wallMinute);HW_COPY(elapsedSecond);HW_COPY(totalSteps);HW_COPY(interactUntilSecond);
 HW_COPY(completedEncounters);HW_COPY(wildVictories);HW_COPY(encounterTickets);HW_COPY(settings);HW_COPY(world);HW_COPY(inventory);
 HW_COPY(monsterCount);HW_COPY(partyCount);HW_COPY(breederUnlocked);HW_COPY(sleepy);HW_COPY(battle);HW_COPY(event);HW_COPY(quests);HW_COPY(knownRecipeHints);HW_COPY(reports);HW_COPY(reportCount);HW_COPY(savedWallSecond);
#undef HW_COPY
 current.nextMonsterId=old.nextMonsterId;current.pendingRecruitId=old.pendingRecruitId;
 current.gameUuid={0x4557543300000000ull|old.rng,(old.wallMinute<<16)^old.rng^0x9e3779b97f4a7c15ull};
 std::memcpy(current.catalog,old.catalog,sizeof(old.catalog));
 for(unsigned i=0;i<old.monsterCount;++i){const auto& prior=old.monsters[i];auto& m=current.monsters[i];m.id=prior.id;m.lineageId=m.id;m.partnerId=prior.partnerId;
#define HW_MONSTER(field) copySavedField(m.field,prior.field)
  HW_MONSTER(nickname);HW_MONSTER(species);HW_MONSTER(sex);HW_MONSTER(stage);HW_MONSTER(level);HW_MONSTER(growth);HW_MONSTER(bond);HW_MONSTER(hunger);HW_MONSTER(playNeed);HW_MONSTER(cleanliness);HW_MONSTER(hibernating);HW_MONSTER(bred);HW_MONSTER(grade);
  HW_MONSTER(hp);HW_MONSTER(mp);HW_MONSTER(xp);HW_MONSTER(sleepStartHp);HW_MONSTER(sleepStartMp);HW_MONSTER(sleepMinutes);HW_MONSTER(awakeHungerMinutes);HW_MONSTER(awakePlayMinutes);HW_MONSTER(wakeLockedUntilMinute);HW_MONSTER(careDay);HW_MONSTER(mealsToday);HW_MONSTER(playsToday);HW_MONSTER(treatsToday);HW_MONSTER(sleeping);HW_MONSTER(earlySleep);HW_MONSTER(arenaToday);HW_MONSTER(passives);HW_MONSTER(passiveCount);HW_MONSTER(growthShownStage);HW_MONSTER(masterAwayAwakeMinutes);
#undef HW_MONSTER
  std::memcpy(m.activeSpells,prior.activeSpells,sizeof(prior.activeSpells));m.activeCount=prior.activeCount;
  if constexpr(v1){const auto active=activeSpellMask(m);m.spellHistory=prior.spellHistory|active;m.pendingSpells=prior.pendingSpells&~active;m.naturalHistory=m.spellHistory&legacyNaturalMask(m.species);m.naturalSpells=active&m.naturalHistory;assignLearnSchedule(m,old.rng^(0x9e3779b9u*prior.id)^(0x85ebca6bu*prior.lineageId)^(0xc2b2ae35u*m.species));std::uint8_t plan[kNaturalSpellLimit];plannedNaturalSpells(m.species,plan);for(unsigned n=0;n<kNaturalSpellLimit;++n){const SpellMask bit=1u<<plan[n];if(m.level>=m.naturalLearnLevels[n]&&!(m.spellHistory&bit)){m.spellHistory|=bit;m.naturalHistory|=bit;m.pendingSpells|=bit;}}}
  else {m.spellHistory=prior.spellHistory;m.pendingSpells=prior.pendingSpells;m.naturalSpells=prior.naturalSpells;m.naturalHistory=prior.naturalHistory;std::memcpy(m.naturalLearnLevels,prior.naturalLearnLevels,sizeof(m.naturalLearnLevels));}
  ++current.ownedSpecies[m.species];
 }
 std::sort(current.monsters,current.monsters+current.monsterCount,[](const Monster& a,const Monster& b){return a.id<b.id;});
 std::uint64_t generations[sizeof(old.lineage)/sizeof(old.lineage[0])+1]{};
 for(unsigned i=0;i<old.lineageCount;++i){const auto& n=old.lineage[i];generations[n.id]=1+std::max(generations[n.parentA],generations[n.parentB]);}
 const auto oldId=[&](unsigned lineage)->EntityId{if(!lineage)return 0;for(unsigned j=0;j<old.monsterCount;++j)if(old.monsters[j].lineageId==lineage)return old.monsters[j].id;return 0;};
 for(unsigned i=0;i<current.monsterCount;++i){const auto& m=current.monsters[i];const int priorIndex=findMonster(old,m.id);const auto& prior=old.monsters[priorIndex];const auto& node=old.lineage[prior.lineageId-1];current.lineage[i]={m.id,oldId(node.parentA),oldId(node.parentB),generations[node.id]};}
 current.lineageCount=current.monsterCount;
 for(unsigned i=0;i<old.partyCount;++i)current.party[i]=static_cast<std::uint8_t>(findMonster(current,old.monsters[old.party[i]].id));
 current.affectionCount=old.affectionCount;for(unsigned i=0;i<old.affectionCount;++i){const auto& p=old.affection[i];current.affection[i]={p.a,p.b,p.value,0,p.separatedAwakeMinutes};}
 clampStatCaps(current);sealState(current);return validateState(current);
}
}
bool checkpointPayloadMatches(const void* payload,std::size_t size,const State& state){
 std::uint16_t version=0;if(!authenticatePayload(payload,size,version))return false;
 const auto matches=[&](const auto& saved){return saved.gameUuid.low==state.gameUuid.low&&saved.gameUuid.high==state.gameUuid.high&&saved.wallMinute==state.wallMinute&&saved.elapsedSecond==state.elapsedSecond;};
 return version==3?matches(bootDecode.old.v3):version==4?matches(bootDecode.old.v4):version==5?matches(bootDecode.old.v5):version==kSaveVersion?matches(bootDecode.current):false;
}
bool validateStatePayload(const void* payload,std::size_t size){std::uint16_t version=0;return authenticatePayload(payload,size,version);}
Result importStatePayload(const void* payload,std::size_t size,State& destination){
 std::uint16_t version=0;if(!authenticatePayload(payload,size,version))return result(Error::Invalid,"Saved game needs recovery.");
 if(version==kSaveVersion){destination=bootDecode.current;return result();}
 const bool valid=version==5?migrateCatalogState(bootDecode.old.v5,bootDecode.current):version==3?migrateCatalogState(bootDecode.old.v3,bootDecode.current):version==4?migrateCatalogState(bootDecode.old.v4,bootDecode.current):version==1?migrateLegacy(bootDecode.old.v1,bootDecode.current):migrateLegacy(bootDecode.old.v2,bootDecode.current);
 if(!valid)return result(Error::Invalid,"Saved game needs recovery.");
 destination=bootDecode.current;return result(Error::None,"",Changed);
}
} // namespace hearthwild

