/**
 * Lightweight application integration checks, not a browser/rendering test.
 * Runs app.mjs with a minimal DOM/storage harness and invokes the application's
 * registered click/change listeners against controls present in its output.
 * Does not test layout, touch input, platform motion APIs, or actual downloads.
 */
import assert from 'node:assert/strict';
import {createGame,parseGame,getGrowth,reduceGame,getJourney,getWorldView} from '../dist/engine.mjs';

import {SAVE_KEY,boot,starterFixture,richFixture,adultFixture,townFixture,litTownFixture,chooseThroughUI,finishBattle,openCare,openMore,openOverlay,originalDateNow,restoreGlobals} from './ui-harness.mjs';

let checks=0;
async function check(name,fn){try{await fn();checks++;console.log('✓ '+name);}finally{Date.now=originalDateNow;}}
async function care(h,kind,id='m1'){await openCare(h);await h.click('care',{id,kind});}
async function demoWalk(h){await openMore(h,'walking');await h.click('demo-walk');if(h.modal.open)await h.click('close-modal');}
async function adventures(h){await h.nav('trail');await openOverlay(h,'menu-adventure');}
async function explore(h){await adventures(h);await h.click('explore');}
async function finishWalkingEncounter(h){if(h.state().battle){if(h.state().battle.mapEncounter?.mode==='waiting')await h.click('claim-map-battle',{battleId:h.state().battle.id});await finishBattle(h,30);await h.click('finish-battle',{recruit:'false'});}else if(h.state().event){await h.nav('trail');await openOverlay(h,'menu-adventure');await h.click(h.state().event.type==='merchant'?'leave-event':'claim-event');}await h.nav('trail');}
async function townShop(h){await h.click('world-enter-town');for(const direction of ['north','east','north','north'])await h.click('town-move',{direction});await h.click('town-interact');await h.click('world-shop');}

try{
  await check('application opens a Baby pet room and renders all four destinations',async()=>{
    const h=await boot();
    assert.match(h.app.innerHTML,/At home with Dewdrop/);
    assert.match(h.app.innerHTML,/data-species-id="GR05" data-stage="1"/);
    assert.match(h.app.innerHTML,/Baby/);
    assert.match(h.app.innerHTML,/1 of 3/);
    assert.ok(h.find('pet',{id:'m1'}));
    for(const [tab,heading]of [['nursery','The little nursery'],['battle','The little Arena'],['trail','Your own little world'],['companions','At home with']]){await h.nav(tab);assert.ok(h.app.innerHTML.includes(heading),'Missing '+tab+' content');}
    assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
  });
  await check('an explicit belly scratch changes bond and growth and renders a visible personal reaction',async()=>{
    const h=await boot(richFixture()),before=h.state().monsters[0];
    await care(h,'pet',before.id);
    const after=h.state().monsters[0];
    assert.equal(after.bond,before.bond+1);
    assert.equal(after.growthXP,before.growthXP+3);
    assert.match(h.app.innerHTML,/react-pet/);
    assert.match(h.app.innerHTML,/pocket-thought/);
    assert.match(h.app.innerHTML,/Again! Again!/);
    await h.click('choose-pet',{id:'m2'});
    assert.match(h.app.innerHTML,/At home with Coalcoat/);
    assert.match(h.app.innerHTML,/data-species-id="EM02" data-stage="1"/);
  });
  await check('food tray selection feeds the selected companion and consumes the correct food',async()=>{
    const s=starterFixture();s.monsters[0].hunger=80;s.monsters[0].energy=30;
    const h=await boot(s),before=h.state();
    await openCare(h,'food');
    await h.click('food-choice',{food:'berry'});
    await h.click('feed-pet',{id:'m1'});
    assert.equal(h.state().items.berry,before.items.berry-1);
    assert.equal(h.state().items.meal,before.items.meal);
    assert.equal(h.state().monsters[0].hunger,62);
    assert.equal(h.state().monsters[0].energy,35);
    assert.equal(h.state().monsters[0].growthXP,8);
    assert.match(h.app.innerHTML,/react-feed/);
    await care(h,'wash');
    assert.equal(h.state().monsters[0].cleanliness,100);
    await care(h,'rest');
    assert.equal(h.state().monsters[0].energy,77);
  });
  await check('growth visibly advances Baby to Young and only Adults unlock the nursery',async()=>{
    const s=richFixture();s.monsters[0].growthXP=38;
    let h=await boot(s);
    await care(h,'pet');
    assert.equal(h.state().monsters[0].stage,2);
    assert.match(h.app.innerHTML,/data-species-id="EM01" data-stage="2"/);
    assert.match(h.app.innerHTML,/react-grow/);
    assert.match(h.app.innerHTML,/2 of 3/);
    await h.nav('nursery');
    await openOverlay(h,'menu-breeding');
    assert.equal(h.find('breed-preview').disabled,true);
    assert.match(h.modal.innerHTML,/Both parents must reach Adult/);
    const adult=adultFixture();adult.monsters[0].level=1;adult.monsters[1].level=1;adult.monsters[0].bond=0;adult.monsters[1].bond=0;
    h=await boot(adult);await h.nav('nursery');await openOverlay(h,'menu-breeding');
    assert.equal(h.find('breed-preview').disabled,false);
    assert.match(h.modal.innerHTML,/Adult/);
  });
  await check('two Adults can inherit, breed, hatch a Baby, and retain the child after reload',async()=>{
    let h=await boot(adultFixture());await h.nav('nursery');await openOverlay(h,'menu-breeding');
    await h.change({dataset:{inherit:'active'},value:'A02',checked:true});
    await h.change({dataset:{inherit:'active'},value:'A06',checked:true});
    await h.change({dataset:{inherit:'passive'},value:'P03',checked:true});
    await h.click('breed-preview');assert.equal(h.modal.open,true);
    assert.match(h.modal.innerHTML,/retire permanently/);assert.match(h.modal.innerHTML,/Baby at level 1/);
    await h.click('close-modal');assert.equal(h.state().monsters.length,3);
    await openOverlay(h,'menu-breeding');await h.click('breed-preview');await h.click('breed-confirm');
    assert.equal(h.state().retired.length,2);assert.equal(h.state().monsters.length,1);
    assert.deepEqual(h.state().eggs[0].actives,['A16','A02','A06']);
    await h.nav('battle');await h.click('practice');await finishBattle(h,10);
    assert.equal(h.state().battle.status,'won');await h.click('finish-battle',{recruit:'false'});
    assert.equal(h.state().completed,0);assert.equal(h.state().gold,180);
    const egg=h.state().eggs[0];assert.equal(egg.ready,true);await h.click('hatch',{id:egg.id});
    const child=h.state().monsters.find(m=>m.speciesId==='EM03');assert.ok(child);
    assert.equal(child.level,1);assert.equal(child.stage,1);assert.equal(child.growthXP,0);
    assert.ok(child.actives.includes('A02'));assert.ok(child.passives.includes('P03'));
    h=await boot(h.storage.getItem(SAVE_KEY));assert.equal(h.state().monsters.length,2);
    await h.click('choose-pet',{id:child.id});assert.match(h.app.innerHTML,/data-species-id="EM03" data-stage="1"/);
    await h.click('details',{id:child.id});assert.match(h.modal.innerHTML,/Emberburp/);assert.match(h.modal.innerHTML,/Bright Mind/);
  });
  await check('Arena battles award growth without minting tickets, encounters, or gold',async()=>{
    const h=await boot(richFixture()),before=h.state();await h.nav('battle');await openOverlay(h,'menu-games');
    assert.ok(h.find('pet-game',{game:'berry-catch'}));assert.ok(h.find('pet-game',{game:'memory'}));
    assert.equal(h.find('pet-game',{game:'berry-catch'}).disabled,false);
    await h.click('close-modal');await h.click('arena-battle');assert.equal(h.state().battle.arena,true);
    assert.match(h.app.innerHTML,/Battle Arena/i);await finishBattle(h);
    assert.equal(h.state().battle.status,'won');await h.click('finish-battle',{recruit:'false'});
    assert.equal(h.state().gold,before.gold);assert.equal(h.state().tickets,before.tickets);assert.equal(h.state().completed,0);
    assert.equal(h.state().monsters[0].growthXP,8);assert.equal(h.state().monsters[0].petCare.arena,1);
  });
  await check('care items consume inventory and improve growth or battle training',async()=>{
    const h=await boot(richFixture()),before=h.state();await openCare(h,'items');await h.click('use-item',{id:'m1',item:'growthTreat'});
    assert.equal(h.state().items.growthTreat,before.items.growthTreat-1);
    assert.equal(h.state().monsters[0].growthXP,10);assert.match(h.app.innerHTML,/react-item/);
    await openCare(h,'items');await h.click('use-item',{id:'m1',item:'trainingCharm'});
    assert.equal(h.state().monsters[0].xp,20);assert.equal(h.state().monsters[0].growthXP,14);
  });
  await check('pending natural abilities require an explicit full-slot replacement',async()=>{
    const s=richFixture(),m=s.monsters[0];m.level=20;m.actives=['A08','A02','A04','A13'];m.history=[...m.actives,...m.passives];m.pendingSkills=['A10'];
    const h=await boot(s);await h.click('details',{id:m.id});assert.match(h.modal.innerHTML,/Comet Confetti/);
    await h.click('learn-preview',{id:m.id,skill:'A10'});assert.match(h.modal.innerHTML,/forget first/);
    const select=h.doc.getElementById('forget-skill');assert.ok(select);select.value='A13';
    await h.click('learn-confirm',{id:m.id,skill:'A10'});assert.equal(h.state().gold,s.gold-50);
    assert.equal(h.state().monsters[0].actives.length,4);assert.ok(h.state().monsters[0].actives.includes('A10'));assert.ok(!h.state().monsters[0].actives.includes('A13'));
  });
  await check('the pet shop prices food and growth supplies using their real inventory costs',async()=>{
    const h=await boot(richFixture()),start=h.state();await openCare(h,'food');await h.click('menu-shop');const meals=h.find('buy',{item:'meal'});assert.ok(meals);assert.match(meals.textContent,/2 for 10 gold/);
    await h.click('buy',{item:'meal'});assert.equal(h.state().gold,start.gold-10);assert.equal(h.state().items.meal,start.items.meal+2);
    const current=h.state();await h.click('buy',{item:'growthTreat'});assert.equal(h.state().gold,current.gold-25);assert.equal(h.state().items.growthTreat,current.items.growthTreat+1);
    await h.click('buy',{item:'stew'});assert.equal(h.state().items.stew,start.items.stew+1);
  });
  await check('v1 local saves automatically migrate without losing owned companions or abilities',async()=>{
    const legacy=adultFixture(),levels=legacy.monsters.map(m=>m.level),skills=legacy.monsters.map(m=>m.actives);
    legacy.version=1;delete legacy.gameReceipts;for(const key of ['berry','stew','growthTreat','trainingCharm','soap'])delete legacy.items[key];
    for(const m of legacy.monsters){delete m.growthXP;delete m.stage;delete m.cleanliness;delete m.petCare;}
    const h=await boot(JSON.stringify(legacy));assert.equal(h.state().version,3);assert.deepEqual(h.state().monsters.map(m=>m.level),levels);assert.deepEqual(h.state().monsters.map(m=>m.actives),skills);
    assert.ok(h.state().monsters.every(m=>getGrowth(m).stage===1));assert.match(h.app.innerHTML,/data-species-id="EM01" data-stage="1"/);assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
  });
  await check('a grumpy companion renders its attitude and still responds to a friendly pet',async()=>{
    const s=starterFixture();s.monsters[0].hunger=90;
    const h=await boot(s);assert.match(h.app.innerHTML,/mood-grumpy/);assert.match(h.app.innerHTML,/I have opinions/);
    await care(h,'pet');assert.match(h.app.innerHTML,/mood-grumpy/);assert.match(h.app.innerHTML,/NOT pouting/);assert.equal(h.state().monsters[0].bond,61);
  });
  await check('walking remains on Trail and unavailable motion never fabricates a credit',async()=>{
    const h=await boot();await h.nav('trail');const before=h.state();await demoWalk(h);
    assert.equal(h.state().totalSteps,before.totalSteps+300);assert.equal(h.state().stepSources.demo,300);assert.equal(h.state().stepSources.motion,0);
    await h.click('motion');assert.match(h.toast.textContent,/unavailable|Demo walk/);assert.equal(h.state().stepSources.motion,0);
  });
  await check('invalid existing saves remain preserved even while trying a new pet action',async()=>{
    const invalid='{"version":1,"broken":true}',h=await boot(invalid);assert.match(h.app.innerHTML,/previous data has not been overwritten/);assert.equal(h.storage.getItem(SAVE_KEY),invalid);
    await chooseThroughUI(h);await h.click('pet',{id:'m1'});assert.equal(h.storage.getItem(SAVE_KEY),invalid);
  });

  await check('the story saves between chapters and choosing a named starter grants exactly one Baby',async()=>{
    let h=await boot(createGame(12345,Date.now()));
    assert.match(h.app.innerHTML,/A little light/);assert.equal(h.state().monsters.length,0);assert.equal(h.state().gold,0);assert.equal(h.find('pet'),undefined);
    await h.click('story-next');assert.equal(h.state().onboarding.step,1);assert.match(h.app.innerHTML,/Start with/);
    h=await boot(h.storage.getItem(SAVE_KEY));assert.equal(h.state().onboarding.step,1);assert.match(h.app.innerHTML,/Start with/);
    await h.click('story-next');assert.equal(h.state().onboarding.step,2);assert.equal(h.find('begin-journey').disabled,false);
    await h.click('starter-choice',{species:'GR05'});assert.equal(h.state().monsters.length,0);assert.equal(h.find('begin-journey').disabled,false);
    await h.input('starter-name','Buttons');await h.click('begin-journey');
    assert.equal(h.state().monsters.length,1);assert.equal(h.state().party.length,1);assert.equal(h.state().monsters[0].name,'Buttons');assert.equal(h.state().monsters[0].speciesId,'GR05');assert.equal(h.state().monsters[0].stage,1);assert.equal(h.state().monsters[0].level,1);
    assert.equal(h.state().gold,60);assert.equal(h.state().tickets,1);assert.equal(h.state().items.meal,4);assert.equal(h.state().items.growthTreat,0);assert.equal(h.state().items.Emberseed,0);
    assert.equal(h.find('begin-journey'),undefined);assert.match(h.app.innerHTML,/At home with Buttons/);
    h=await boot(h.storage.getItem(SAVE_KEY));assert.equal(h.state().monsters.length,1);assert.match(h.app.innerHTML,/At home with Buttons/);
  });
  await check('the one-companion quest displays every earned recruiting requirement and locks the first invitation',async()=>{
    const h=await boot();assert.equal(h.state().monsters.length,1);await adventures(h);assert.match(h.modal.innerHTML,/MIRA’S FIRST LESSON/);assert.match(h.modal.innerHTML,/Raise your starter to Young/);assert.match(h.modal.innerHTML,/Build 65 Bond/);assert.match(h.modal.innerHTML,/Complete three Trail/);
    await h.click('explore');assert.equal(h.state().battle.gentle,true);assert.equal(h.state().battle.canRecruit,false);await finishBattle(h);
    assert.equal(h.state().battle.status,'won');assert.equal(h.find('finish-battle',{recruit:'true'}),undefined);
    await h.click('finish-battle',{recruit:'false'});assert.equal(h.state().monsters.length,1);assert.equal(h.state().firstRecruitClaimed,false);assert.equal(h.state().completed,1);
  });
  await check('the third completed encounter unlocks recruiting, and the following eligible wild win earns one new Baby',async()=>{
    let s=starterFixture();s.completed=2;s.rng=0;s.monsters[0].growthXP=40;s.monsters[0].stage=2;s.monsters[0].bond=65;s.monsters[0].level=5;
    const h=await boot(s);assert.equal(getJourney(h.state()).canRecruit,false);await explore(h);assert.equal(h.state().battle.canRecruit,false);await finishBattle(h);
    assert.equal(h.find('finish-battle',{recruit:'true'}),undefined);await h.click('finish-battle',{recruit:'false'});
    assert.equal(h.state().completed,3);assert.equal(h.state().journey.unlocked,true);await adventures(h);assert.match(h.modal.innerHTML,/Ready for another little heart/);assert.equal(h.state().monsters.length,1);await h.click('close-modal');
    let tries=0;
    while(!h.state().battle&&tries++<20){
      if(!h.state().tickets)await demoWalk(h);await explore(h);
      if(h.state().event)await h.click(h.state().event.type==='merchant'?'leave-event':'claim-event');
    }
    assert.ok(h.state().battle);assert.equal(h.state().battle.canRecruit,true);await finishBattle(h);assert.equal(h.state().battle.status,'won');assert.ok(h.find('finish-battle',{recruit:'true'}));
    await h.click('finish-battle',{recruit:'true'});assert.equal(h.state().monsters.length,2);assert.equal(h.state().monsters[1].stage,1);assert.equal(h.state().monsters[1].level,1);assert.equal(h.state().journey.secondCaught,true);
  });
  await check('a pre-unlock battle snapshot never exposes an invitation merely because journey counters later qualify',async()=>{
    let s=starterFixture();s=reduceGame(s,{type:'EXPLORE'});assert.equal(s.battle.canRecruit,false);
    s.completed=3;s.monsters[0].growthXP=40;s.monsters[0].stage=2;s.monsters[0].bond=65;s.journey.unlocked=true;
    const h=await boot(s);await h.nav('battle');await finishBattle(h);assert.equal(h.state().battle.status,'won');assert.equal(getJourney(h.state()).canRecruit,true);assert.equal(h.find('finish-battle',{recruit:'true'}),undefined);
  });
  await check('v2 collections remain intact with an explicit new-opening choice and export-before-reset confirmation',async()=>{
    const legacy=richFixture(),roster=JSON.stringify(legacy.monsters),items=JSON.stringify(legacy.items);legacy.version=2;delete legacy.onboarding;delete legacy.journey;delete legacy.nativeTotals;delete legacy.nativeReceipts;delete legacy.stepSources.native;
    const h=await boot(legacy);assert.equal(h.state().onboarding.legacy,true);assert.equal(JSON.stringify(h.state().monsters),roster);assert.equal(JSON.stringify(h.state().items),items);assert.equal(h.state().monsters.length,3);await adventures(h);assert.match(h.modal.innerHTML,/Your current collection is safe/);
    await h.click('reset-confirm');assert.match(h.modal.innerHTML,/replaces this browser/);assert.ok(h.find('export'));assert.equal(h.state().monsters.length,3);await h.click('close-modal');assert.equal(h.state().monsters.length,3);
  });
  await check('Safari explains locked-screen walking honestly and does not pretend a native bridge exists',async()=>{
    const h=await boot();await h.nav('trail');assert.equal(h.find('native-walk'),undefined);assert.ok(h.find('motion'));await openMore(h,'walking');assert.match(h.modal.innerHTML,/Safari estimates steps only while this screen is open/);
    await h.click('screen-off-info');assert.match(h.modal.innerHTML,/installed Hearthwild iPhone app/);assert.match(h.modal.innerHTML,/Adding the website to your Home Screen does not connect native step history/);assert.match(h.modal.innerHTML,/fully powered-off phone cannot record/);
    assert.equal(h.state().stepSources.native,0);
  });
  await check('a demo away trip earns its own encounters and opens a saved return journal',async()=>{
    const h=await boot(adultFixture());await h.nav('trail');await h.click('world-start');await adventures(h);const before=h.state();
    await h.click('demo-expedition');const after=h.state(),report=after.expedition.reports[0];
    assert.equal(after.totalSteps,before.totalSteps+900);assert.equal(after.stepSources.demo,900);assert.equal(after.stepSources.native,0);
    assert.equal(report.source,'demo');assert.equal(report.steps,900);assert.equal(report.encounters,3);assert.equal(report.entries.length,3);
    assert.equal(after.tickets,before.tickets+3-report.encounters);assert.equal(after.battle,null);assert.equal(after.event,null);
    assert.equal(h.modal.open,true);assert.match(h.modal.innerHTML,/While you were away/);assert.match(h.modal.innerHTML,/DEMO TRIP · SIMULATED WALKING/);assert.match(h.modal.innerHTML,/900 steps/);
    assert.equal(after.expedition.lastReadId,report.id);assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
    const reopened=await boot(h.storage.getItem(SAVE_KEY));await adventures(reopened);assert.ok(reopened.find('expedition-journal'));await reopened.click('expedition-journal');assert.match(reopened.modal.innerHTML,/900 steps/);assert.equal(reopened.state().expedition.reports.length,1);
  });
  await check('Auto trail is an explicit toggle and ordinary demo walking banks encounters',async()=>{
    const h=await boot();await adventures(h);assert.equal(h.state().expedition.enabled,true);
    await h.click('toggle-expedition');assert.equal(h.state().expedition.enabled,false);assert.equal(h.find('demo-expedition').disabled,true);assert.equal(h.find('resolve-expedition'),undefined);
    const before=h.state();await demoWalk(h);await adventures(h);assert.equal(h.state().tickets,before.tickets+1);assert.equal(h.state().expedition.reports.length,0);
    await h.click('toggle-expedition');assert.equal(h.state().expedition.enabled,true);assert.equal(h.state().tickets,before.tickets+1);assert.equal(h.state().expedition.reports.length,0);assert.ok(h.find('resolve-expedition'));
    await h.click('resolve-expedition');const report=h.state().expedition.reports[0];assert.ok(report);assert.equal(report.steps,0);assert.match(h.modal.innerHTML,/BANKED TRAIL ADVENTURES/);
  });
  await check('a native return preserves an open manual encounter and leaves earned tickets waiting',async()=>{
    const h=await boot(starterFixture(),{native:true});await h.drain();await explore(h);
    const battle=JSON.stringify(h.state().battle);assert.equal(h.state().tickets,0);
    const now=Date.now(),credit={receiptId:'native-manual-open-0001',installationId:'AAAAAAAA-1234-1234-1234-123456789ABC',steps:600,totalSteps:600,start:now-60000,end:now};
    await h.native({status:'ready',enabled:true,credit});assert.equal(JSON.stringify(h.state().battle),battle);assert.equal(h.state().tickets,2);assert.equal(h.state().expedition.reports.length,0);assert.equal(h.modal.open,false);
    assert.equal(h.nativeMessages.filter(m=>m.action==='ack').length,1);await finishBattle(h);await h.click('finish-battle',{recruit:'false'});assert.equal(h.state().tickets,2);assert.equal(h.state().expedition.reports.length,0);
  });
  await check('native foreground receipts bank steps without turning live play into away trips',async()=>{
    const now=originalDateNow(),h=await boot(starterFixture(),{native:true,nativeEnabled:true,now});await h.drain();
    h.advance(20000);const first={receiptId:'native-live-credit-0001',installationId:'BBBBBBBB-1234-1234-1234-123456789ABC',steps:300,totalSteps:300,start:now,end:now+20000};
    await h.native({status:'ready',enabled:true,credit:first});h.advance(20000);
    await h.native({status:'ready',enabled:true,credit:{...first,receiptId:'native-live-credit-0002',totalSteps:600,start:now+20000,end:now+40000}});
    assert.equal(h.state().stepSources.native,600);assert.equal(h.state().tickets,3);assert.equal(h.state().expedition.reports.length,0);assert.equal(h.modal.open,false);assert.equal(h.nativeMessages.filter(m=>m.action==='ack').length,2);
  });
  await check('turning Auto trail back on preserves banked steps until a new earned trip or explicit action',async()=>{
    const h=await boot(starterFixture(),{native:true});await h.drain();await adventures(h);await h.click('toggle-expedition');await h.click('close-modal');await h.click('world-start');
    const now=Date.now(),first={receiptId:'native-disabled-credit-0001',installationId:'EEEEEEEE-1234-1234-1234-123456789ABC',steps:600,totalSteps:600,start:now-60000,end:now};
    await h.native({status:'ready',enabled:true,credit:first});assert.equal(h.state().stepSources.native,600);assert.equal(h.state().tickets,3);assert.equal(h.state().expedition.reports.length,0);
    await adventures(h);await h.click('toggle-expedition');assert.equal(h.state().tickets,3);assert.equal(h.state().expedition.reports.length,0);
    await h.native({status:'ready',enabled:true,credit:{...first,receiptId:'native-enabled-credit-0002',steps:300,totalSteps:900}});
    assert.equal(h.state().expedition.reports.length,1);assert.equal(h.state().expedition.reports[0].encounters,1);assert.equal(h.state().expedition.reports[0].steps,300);assert.equal(h.state().tickets,3);
  });
  await check('a receipt delivered while hidden waits for visible recovery before journal persistence and ACK',async()=>{
    const now=originalDateNow(),h=await boot(starterFixture(),{native:true,nativeEnabled:true,now});await h.drain();await h.nav('trail');await h.click('world-start');await h.visibility('hidden');h.advance(60000);
    const credit={receiptId:'native-hidden-credit-0001',installationId:'CCCCCCCC-1234-1234-1234-123456789ABC',steps:600,totalSteps:600,start:now,end:now+60000};
    await h.native({status:'ready',enabled:true,credit});assert.equal(h.state().stepSources.native,0);assert.equal(h.state().expedition.reports.length,0);assert.equal(h.nativeMessages.filter(m=>m.action==='ack').length,0);assert.equal(h.modal.open,false);
    await h.visibility('visible');const after=h.state();assert.equal(after.stepSources.native,600);assert.equal(after.expedition.reports.length,1);assert.equal(after.expedition.reports[0].encounters,2);assert.equal(after.tickets,1);assert.equal(h.modal.open,true);
    const ack=h.nativeMessages.find(m=>m.action==='ack');assert.ok(ack);assert.equal(JSON.parse(ack.savedAtPost).expedition.reports[0].id,after.expedition.reports[0].id);assert.equal(JSON.parse(ack.savedAtPost).nativeTotals[credit.installationId],600);
    h.advance(20000);await h.native({status:'ready',enabled:true,credit:{...credit,receiptId:'native-after-return-0002',steps:300,totalSteps:900,start:now+60000,end:now+80000}});assert.equal(h.state().tickets,1);assert.equal(h.state().expedition.reports.length,1);assert.equal(h.state().battle.mapEncounter.mode,'waiting');
  });
  await check('native walking is acknowledged only after durable game credit, and replay cannot mint rewards',async()=>{
    const h=await boot(starterFixture(),{native:true});await h.drain();await h.nav('trail');assert.ok(h.find('native-walk'));assert.equal(h.find('motion'),undefined);await h.click('world-start');
    const installationId='12345678-1234-1234-1234-123456789ABC',now=Date.now(),credit={receiptId:'native-ui-credit-0001',steps:600,totalSteps:600,installationId,start:now-60000,end:now};
    await h.native({status:'ready',enabled:true,available:true,credit});
    assert.equal(h.state().stepSources.native,600);assert.equal(h.state().nativeTotals[installationId],600);assert.equal(h.state().tickets,1);assert.equal(h.state().expedition.reports[0].encounters,2);assert.match(h.modal.innerHTML,/While you were away/);
    const acknowledgements=h.nativeMessages.filter(m=>m.action==='ack');assert.equal(acknowledgements.length,1);const savedBeforeACK=JSON.parse(acknowledgements[0].savedAtPost);assert.equal(savedBeforeACK.nativeTotals[installationId],600);assert.equal(savedBeforeACK.stepSources.native,600);assert.equal(savedBeforeACK.expedition.reports.length,1);
    const before=JSON.stringify({items:h.state().items,tickets:h.state().tickets,totalSteps:h.state().totalSteps,reports:h.state().expedition.reports});await h.native({status:'ready',enabled:true,credit});assert.equal(h.nativeMessages.filter(m=>m.action==='ack').length,2);assert.equal(JSON.stringify({items:h.state().items,tickets:h.state().tickets,totalSteps:h.state().totalSteps,reports:h.state().expedition.reports}),before);
  });
  await check('a saved journal survives lost native ACK and receipt replay after a page reload',async()=>{
    let h=await boot(starterFixture(),{native:true,nativeAckError:true});await h.drain();await h.nav('trail');await h.click('world-start');const now=Date.now(),credit={receiptId:'native-lost-ack-0001',installationId:'DDDDDDDD-1234-1234-1234-123456789ABC',steps:600,totalSteps:600,start:now-60000,end:now};
    await h.native({status:'ready',enabled:true,credit});const saved=h.storage.getItem(SAVE_KEY),before=h.state();assert.equal(before.expedition.reports.length,1);assert.equal(before.nativeTotals[credit.installationId],600);assert.equal(h.nativeMessages.filter(m=>m.action==='ack').length,1);
    h=await boot(saved,{native:true,nativeEnabled:true,pendingCredit:credit});await h.drain();const after=h.state();
    assert.equal(after.stepSources.native,before.stepSources.native);assert.equal(after.totalSteps,before.totalSteps);assert.equal(after.tickets,before.tickets);assert.deepEqual(after.items,before.items);assert.deepEqual(after.expedition.reports,before.expedition.reports);assert.equal(h.modal.open,false);
    const ack=h.nativeMessages.find(m=>m.action==='ack');assert.ok(ack);assert.equal(JSON.parse(ack.savedAtPost).expedition.reports.length,1);
  });
  await check('a failed browser save leaves the native receipt unacknowledged for retry',async()=>{
    const h=await boot(starterFixture(),{native:true});await h.drain();await h.nav('trail');await h.click('world-start');const save=h.storage.setItem.bind(h.storage);h.storage.setItem=()=>{throw new Error('storage full');};
    const now=Date.now(),credit={receiptId:'native-ui-unsaved-0001',steps:300,totalSteps:300,installationId:'87654321-4321-4321-4321-CBA987654321',start:now-60000,end:now};
    await h.native({status:'ready',enabled:true,credit});assert.equal(h.nativeMessages.filter(m=>m.action==='ack').length,0);assert.equal(h.state().stepSources.native,0);h.storage.setItem=save;await h.native({status:'ready',enabled:true,credit});assert.equal(h.nativeMessages.filter(m=>m.action==='ack').length,1);assert.equal(h.state().stepSources.native,300);assert.equal(h.state().tickets,1);assert.equal(h.state().expedition.reports.length,1);
  });

  await check('player screens offer real walking and a world without developer walk controls',async()=>{
    const h=await boot(starterFixture(),{developer:false});await h.nav('trail');assert.ok(h.find('motion'));assert.ok(h.find('world-start'));assert.equal(h.find('demo-walk'),undefined);assert.equal(h.find('demo-expedition'),undefined);assert.match(h.app.innerHTML,/world-fog/);assert.equal(getWorldView(h.state()).tiles.filter(t=>t.revealed).length,5);
  });
  await check('world direction, set-off, walking, and camp save actual discoveries',async()=>{
    const h=await boot();await h.nav('trail');await h.click('world-direction',{direction:'north'});await demoWalk(h);assert.equal(h.state().world.y,4,'Walking at camp does not move the world');await h.click('world-start');await demoWalk(h);assert.equal(h.state().world.y,3);assert.equal(h.state().world.traveling,true);assert.ok(h.state().world.revealed.length>5);assert.ok(h.state().battle||h.state().event);await finishWalkingEncounter(h);await h.click('world-stop');await demoWalk(h);assert.equal(h.state().world.y,3);assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
  });
  await check('a discovered town needs a real guardian victory before its shop and Zoom reopen',async()=>{
    let h=await boot(townFixture());await h.nav('trail');
    assert.ok(h.state().world.towns.includes('4,1'));assert.ok(!h.state().world.checkpoints.includes('4,1'));assert.equal(h.state().story.towns['4,1'].light,false);assert.match(h.app.innerHTML,/Lanternford/);assert.match(h.app.innerHTML,/Lantern unlit/i);assert.equal(h.find('world-shop'),undefined);
    await h.nav('companions');await openCare(h,'food');await h.click('menu-shop');assert.equal(h.find('buy',{item:'meal'}),undefined);assert.match(h.modal.innerHTML,/waiting for its light/);await h.nav('trail');
    const before=h.state();await openOverlay(h,'story-journal');await h.click('story-boss',{town:'4,1'});assert.match(h.app.innerHTML,/Town guardian/i);assert.ok(h.find('battle-round'));assert.equal(h.state().battle.townBossId,'4,1');assert.equal(h.state().battle.ticketBacked,false);assert.equal(h.state().tickets,before.tickets);
    await h.click('battle-round');const snapshot=h.state().battle;assert.ok(snapshot.round>1);h=await boot(h.storage.getItem(SAVE_KEY));assert.deepEqual(h.state().battle,snapshot);await h.nav('battle');await finishBattle(h,30);assert.equal(h.state().battle.status,'won');assert.equal(h.find('finish-battle',{recruit:'true'}),undefined);assert.match(h.find('finish-battle',{recruit:'false'}).textContent,/Relight Lanternford/);
    await h.click('finish-battle',{recruit:'false'});const after=h.state();assert.equal(after.battle,null);assert.equal(after.gold,before.gold+25);assert.equal(after.completed,before.completed);assert.equal(after.tickets,before.tickets);assert.equal(after.wildCount,before.wildCount);assert.equal(after.monsters.length,before.monsters.length);assert.deepEqual(after.story.towns['4,1'],{bossDefeated:true,light:true,projectComplete:false,level:2});assert.ok(after.world.checkpoints.includes('4,1'));assert.match(h.modal.innerHTML,/Light returns to Lanternford/);
    await h.click('close-modal');assert.equal(h.find('story-boss',{town:'4,1'}),undefined);assert.equal(getWorldView(h.state()).current.shopOpen,true);await townShop(h);const gold=h.state().gold,feathers=h.state().items.ZoomFeather;await h.click('buy',{item:'ZoomFeather'});assert.equal(h.state().gold,gold-35);assert.equal(h.state().items.ZoomFeather,feathers+1);
    await h.click('close-modal');await h.click('town-exit');const steps=h.state().totalSteps,tickets=h.state().tickets,stock=h.state().items.ZoomFeather;await openOverlay(h,'world-places');await h.click('world-zoom',{tile:'4,4'});assert.equal(h.state().items.ZoomFeather,stock-1);assert.equal(h.state().totalSteps,steps);assert.equal(h.state().tickets,tickets);assert.equal(h.state().world.y,4);await openOverlay(h,'world-places');assert.ok(h.find('world-zoom',{tile:'4,1'}));assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
  });
  await check('the active slime team sees why Ember terrain is blocked',async()=>{
    const h=await boot();await h.nav('trail');await h.click('world-direction',{direction:'east'});await h.click('world-start');await demoWalk(h);await finishWalkingEncounter(h);await demoWalk(h);await finishWalkingEncounter(h);await h.click('world-stop');await h.click('world-direction',{direction:'north'});assert.equal(getWorldView(h.state()).nextRoute.requiredFamily,'Ember');assert.equal(h.find('world-start').disabled,true);assert.match(h.app.innerHTML,/Bring a Ember companion|Ember companion/);assert.equal(h.state().world.y,4);
  });
  await check('world controls preserve a manual battle until it is finished',async()=>{
    const s=reduceGame(starterFixture(),{type:'EXPLORE'}),h=await boot(s);await h.nav('trail');assert.equal(h.find('world-start').disabled,true);assert.equal(h.find('world-direction',{direction:'east'}).disabled,true);assert.equal(h.find('world-shop').disabled,true);assert.equal(h.state().battle.id,s.battle.id);
  });
  await check('losing a guardian battle gives no loot or story progress and permits a free saved retry',async()=>{
    let h=await boot(townFixture('north',starterFixture()));await h.nav('trail');const before=h.state();await openOverlay(h,'story-journal');await h.click('story-boss',{town:'4,1'});let rounds=0;
    while(h.state().battle.status==='active'&&rounds++<30){await h.change({className:'move-select',dataset:{actor:'m1'},value:'focus'});await h.click('battle-round');}
    assert.equal(h.state().battle.status,'lost');assert.equal(h.find('finish-battle',{recruit:'true'}),undefined);await h.click('finish-battle',{recruit:'false'});const lost=h.state();
    assert.equal(lost.gold,before.gold);assert.deepEqual(lost.items,before.items);assert.equal(lost.tickets,before.tickets);assert.equal(lost.completed,before.completed);assert.deepEqual(lost.story,before.story);assert.equal(lost.monsters[0].xp,before.monsters[0].xp);assert.equal(lost.monsters[0].growthXP,before.monsters[0].growthXP);assert.equal(h.modal.open,false);await openOverlay(h,'story-journal');assert.ok(h.find('story-boss',{town:'4,1'}));
    await h.click('story-boss',{town:'4,1'});assert.equal(h.state().battle.status,'active');assert.equal(h.state().gold,before.gold);assert.equal(h.state().tickets,before.tickets);const retry=h.state().battle;
    h=await boot(h.storage.getItem(SAVE_KEY));assert.deepEqual(h.state().battle,retry);assert.equal(h.state().story.towns['4,1'].light,false);await h.nav('battle');assert.ok(h.find('battle-round'));assert.match(h.app.innerHTML,/Town guardian/i);
  });
  await check('restoring a lit town charges its exact materials once and visibly unlocks its technology',async()=>{
    let h=await boot(litTownFixture());await h.nav('trail');await openOverlay(h,'story-journal');const before=h.state();assert.ok(h.find('story-repair',{town:'4,1'}));
    await h.click('story-repair',{town:'4,1'});const after=h.state();assert.equal(after.gold,before.gold-35);assert.equal(after.items.wood,before.items.wood-4);assert.equal(after.items.stone,before.items.stone-3);assert.equal(after.items.dust,before.items.dust);assert.deepEqual(after.story.towns['4,1'],{bossDefeated:true,light:true,projectComplete:true,level:3});assert.match(h.modal.innerHTML,/Thriving together/i);assert.equal(h.find('story-repair',{town:'4,1'}),undefined);
    assert.match(h.modal.innerHTML,/Wayfarer Light/);assert.match(h.modal.innerHTML,/restore 50 energy|rest restores 50 energy/);assert.match(h.modal.innerHTML,/People brought craft/);assert.match(h.modal.innerHTML,/One day, the sky/);assert.equal(h.find('story-repair',{town:'4,1'}),undefined);
    h=await boot(h.storage.getItem(SAVE_KEY));assert.equal(h.state().gold,after.gold);assert.deepEqual(h.state().items,after.items);await h.nav('trail');await openOverlay(h,'story-journal');assert.match(h.modal.innerHTML,/Thriving together/i);assert.equal(h.find('story-repair',{town:'4,1'}),undefined);assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
  });
  await check('the restored workbench crafts a feather for its displayed cost and disables exhausted crafting',async()=>{
    const s=litTownFixture('7,4');s.items.wood=10;s.items.stone=8;s.items.dust=3;s.gold=70;
    const h=await boot(s);await h.nav('trail');await h.click('story-journal');assert.equal(h.find('story-craft'),undefined);assert.ok(h.find('story-repair',{town:'7,4'}));
    await h.click('story-repair',{town:'7,4'});const restored=h.state();assert.equal(restored.items.wood,2);assert.equal(restored.items.stone,2);assert.equal(restored.items.dust,1);assert.equal(restored.gold,5);assert.equal(restored.story.towns['7,4'].projectComplete,true);assert.match(h.modal.innerHTML,/Companion Craft/);assert.match(h.modal.innerHTML,/Craft a Zoom Feather/);assert.equal(h.find('story-craft',{recipe:'zoom-feather'}).disabled,false);
    await h.click('story-craft',{recipe:'zoom-feather'});assert.equal(h.state().items.ZoomFeather,restored.items.ZoomFeather+1);assert.equal(h.state().items.wood,0);assert.equal(h.state().items.stone,0);assert.equal(h.state().items.dust,0);assert.equal(h.state().gold,0);assert.equal(h.find('story-craft',{recipe:'zoom-feather'}).disabled,true);assert.equal(h.find('story-repair',{town:'7,4'}),undefined);assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
  });
  await check('an older discovered town keeps its light, shop, and checkpoint without receiving boss rewards again',async()=>{
    const legacy=townFixture();delete legacy.story;legacy.world.checkpoints.push('4,1');legacy.items.ZoomFeather=2;const before={gold:legacy.gold,items:structuredClone(legacy.items),monsters:structuredClone(legacy.monsters),completed:legacy.completed};
    const h=await boot(legacy);assert.deepEqual(h.state().story.towns['4,1'],{bossDefeated:true,light:true,projectComplete:false,level:2});assert.equal(h.state().gold,before.gold);assert.deepEqual(h.state().items,before.items);assert.deepEqual(h.state().monsters,before.monsters);assert.equal(h.state().completed,before.completed);
    await h.nav('trail');assert.equal(h.find('story-boss',{town:'4,1'}),undefined);assert.equal(getWorldView(h.state()).current.shopOpen,true);await townShop(h);assert.ok(h.find('buy',{item:'ZoomFeather'}));await h.click('close-modal');await h.click('town-exit');await openOverlay(h,'world-places');await h.click('world-zoom',{tile:'4,4'});await openOverlay(h,'world-places');assert.equal(h.find('world-zoom',{tile:'4,1'}).disabled,false);await h.click('world-zoom',{tile:'4,1'});assert.equal(h.state().world.y,1);assert.equal(h.state().items.ZoomFeather,0);assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
  });
  await check('native away walking never challenges a town guardian or overwrites an explicit guardian battle',async()=>{
    const h=await boot(townFixture(),{native:true});await h.drain();await h.nav('trail');const now=Date.now(),credit={receiptId:'native-town-arrival-0001',installationId:'FFFFFFFF-1234-1234-1234-123456789ABC',steps:300,totalSteps:300,start:now-60000,end:now};
    await h.native({status:'ready',enabled:true,credit});assert.equal(h.state().story.towns['4,1'].light,false);assert.equal(h.state().battle,null);assert.ok(!h.state().world.checkpoints.includes('4,1'));if(h.modal.open)await h.click('close-modal');await openOverlay(h,'story-journal');await h.click('story-boss',{town:'4,1'});const snapshot=h.state().battle,reports=h.state().expedition.reports.length;
    await h.native({status:'ready',enabled:true,credit:{...credit,receiptId:'native-town-battle-0002',totalSteps:600}});assert.deepEqual(h.state().battle,snapshot);assert.equal(h.state().story.towns['4,1'].light,false);assert.equal(h.state().expedition.reports.length,reports);assert.ok(h.find('battle-round'));assert.equal(h.nativeMessages.filter(m=>m.action==='ack').length,2);
  });
  console.log('\n'+checks+' application integration flows passed. DOM/data checks only; visual rendering and device motion were not tested.');
}finally{
  restoreGlobals();
}
