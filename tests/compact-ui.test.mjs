/** Compact app interaction checks. DOM/storage checks do not prove rendered layout. */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {parseGame} from '../dist/engine.mjs';
import {createMemoryGame} from '../dist/pet-games.mjs';
import {SAVE_KEY,boot,starterFixture,richFixture,adultFixture,townFixture,openCare,openMore,openOverlay,finishBattle,originalDateNow,restoreGlobals} from './ui-harness.mjs';

let checks=0;
async function check(name,fn){try{await fn();checks++;console.log('✓ '+name);}finally{Date.now=originalDateNow;}}

try{
  await check('the compact layout locks document scrolling and bounds scrolling to dialog contents',async()=>{
    const css=readFileSync(new URL('../dist/pocket.css',import.meta.url),'utf8'),html=readFileSync(new URL('../dist/index.html',import.meta.url),'utf8');
    const rule=selector=>{const escaped=selector.replace(/[.*+?^${}()|[\]\\]/g,'\\$&'),match=css.match(new RegExp(escaped+'\\s*\\{([^}]+)\\}'));assert.ok(match,'Missing compact rule: '+selector);return match[1];};
    assert.match(rule('html,body'),/overflow\s*:\s*hidden/);assert.match(rule('#app'),/height\s*:\s*100dvh/);assert.match(rule('#app'),/overflow\s*:\s*hidden/);
    const shell=rule('.app-shell.pocket-shell');assert.match(shell,/display\s*:\s*grid/);assert.match(shell,/grid-template-rows\s*:[^;]*minmax\(0,\s*1fr\)/);assert.match(shell,/overflow\s*:\s*hidden/);
    assert.match(rule('.pocket-screen'),/min-height\s*:\s*0/);assert.match(rule('.pocket-screen'),/overflow\s*:\s*hidden/);assert.match(rule('.modal-inner'),/max-height\s*:[^;]*dvh/);assert.match(rule('.modal-head'),/flex\s*:\s*0\s+0\s+auto/);assert.match(rule('.modal-body'),/overflow-y\s*:\s*auto/);assert.match(rule('.modal-body'),/min-height\s*:\s*0/);
    for(const sheet of ['styles.css','world.css','onboarding.css','story.css'])assert.ok(html.indexOf('pocket.css')>html.indexOf(sheet),'Compact overrides should load after '+sheet);
    const h=await boot();assert.match(h.app.innerHTML,/class="[^"]*pocket-shell/);assert.match(h.app.innerHTML,/class="[^"]*pocket-header/);assert.match(h.app.innerHTML,/class="[^"]*pocket-screen/);assert.match(h.app.innerHTML,/class="[^"]*pocket-nav/);assert.equal(h.find('feed-pet'),undefined);assert.equal(h.find('use-item'),undefined);await openCare(h);assert.match(h.modal.innerHTML,/class="modal-body"/);
  });
  await check('tapping the home companion is cosmetic and care requires an explicit menu choice',async()=>{
    const h=await boot(),before=h.state();
    for(let i=0;i<3;i++)await h.click('pet',{id:'m1'});
    const tapped=h.state();assert.deepEqual(tapped.monsters,before.monsters);assert.deepEqual(tapped.items,before.items);assert.equal(tapped.gold,before.gold);assert.equal(tapped.totalSteps,before.totalSteps);assert.equal(tapped.secrets.tiles['4,4'].taps,3);assert.equal(h.modal.open,false);
    await openCare(h);assert.ok(h.find('care',{id:'m1',kind:'pet'}));await h.click('care',{id:'m1',kind:'pet'});
    assert.equal(h.modal.open,false);assert.equal(h.state().monsters[0].bond,before.monsters[0].bond+1);assert.equal(h.state().monsters[0].growthXP,before.monsters[0].growthXP+3);
  });
  await check('a secret found by tapping reaches the saved inventory and cannot be farmed by more taps',async()=>{
    let h=await boot();const before=h.state();for(let i=0;i<4;i++)await h.click('pet',{id:'m1'});
    const found=h.state();assert.equal(found.items.berry,before.items.berry+1);assert.equal(found.secrets.lastFind.itemId,'berry');assert.equal(found.secrets.lastFind.tileId,'4,4');assert.deepEqual(found.monsters,before.monsters);assert.match(h.toast.textContent,/berry|found|discover/i);
    for(let i=0;i<12;i++)await h.click('pet',{id:'m1'});assert.equal(h.state().items.berry,found.items.berry);assert.deepEqual(h.state().secrets.lastFind,found.secrets.lastFind);assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
    h=await boot(h.storage.getItem(SAVE_KEY));assert.equal(h.state().items.berry,found.items.berry);await h.click('pet',{id:'m1'});assert.equal(h.state().items.berry,found.items.berry);await openCare(h,'food');assert.ok(h.find('food-choice',{food:'berry'}));
  });
  await check('food and inventory dialogs apply only the selected explicit action',async()=>{
    const s=richFixture();s.monsters[0].hunger=80;const h=await boot(s),before=h.state();
    await openCare(h,'food');assert.equal(h.find('care',{kind:'rest'}),undefined);await h.click('food-choice',{food:'berry'});assert.equal(h.modal.open,true);assert.deepEqual(h.state().monsters,before.monsters);await h.click('feed-pet',{id:'m1'});
    assert.equal(h.modal.open,false);assert.equal(h.state().items.berry,before.items.berry-1);assert.equal(h.state().items.meal,before.items.meal);assert.equal(h.state().monsters[0].hunger,62);const fed=h.state();
    await openCare(h,'items');assert.ok(h.find('use-item',{id:'m1',item:'growthTreat'}));await h.click('use-item',{id:'m1',item:'growthTreat'});assert.equal(h.modal.open,false);assert.equal(h.state().items.growthTreat,fed.items.growthTreat-1);assert.equal(h.state().monsters[0].growthXP,fed.monsters[0].growthXP+10);
  });
  await check('Memory Match plays to completion inside its dialog and saves one real reward',async()=>{
    const now=originalDateNow(),h=await boot(starterFixture(),{now});await openCare(h,'games');const before=h.state();await h.click('pet-game',{game:'memory'});assert.equal(h.modal.open,true);
    await h.clickData({pgAction:'start'});const groups=new Map();createMemoryGame(now>>>0).cards.forEach((symbol,index)=>{if(!groups.has(symbol))groups.set(symbol,[]);groups.get(symbol).push(index);});
    for(const pair of groups.values())for(const index of pair)await h.clickData({pgCard:String(index)});
    await h.runTimers(500);
    assert.equal(h.modal.open,false);assert.equal(h.state().gameReceipts.length,before.gameReceipts.length+1);assert.equal(h.state().monsters[0].petCare.games.memory,1);assert.ok(h.state().monsters[0].growthXP>before.monsters[0].growthXP);assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
  });
  await check('closing a mini-game dialog grants no reward and restores the compact home screen',async()=>{
    const h=await boot();await openCare(h,'games');const before=h.state();await h.click('pet-game',{game:'berry-catch'});assert.equal(h.modal.open,true);await h.clickData({pgAction:'start'});await h.click('close-modal');assert.equal(h.modal.open,false);assert.deepEqual(h.state().gameReceipts,before.gameReceipts);assert.deepEqual(h.state().monsters,before.monsters);assert.ok(h.find('pet',{id:'m1'}));
  });
  await check('the map shows the real three-companion team and keeps zoom controls within their bounds',async()=>{
    const h=await boot(richFixture());await h.nav('trail');const before=h.state();assert.match(h.app.innerHTML,/data-team-size="3"/);assert.match(h.app.innerHTML,/world-team-anchor/);for(const[id,speciesId]of [['m1','EM01'],['m2','EM02'],['m3','GR01']]){assert.ok(h.find('tap-map-monster',{id}));assert.ok(h.app.innerHTML.includes('data-species-id="'+speciesId+'" data-stage="1"'));}assert.match(h.app.innerHTML,/assets\/pixel\/monsters-/);
    let taps=0;while(!h.find('map-zoom-in').disabled&&taps++<30)await h.click('map-zoom-in');assert.ok(taps<30);assert.equal(h.find('map-zoom-in').disabled,true);assert.match(h.app.innerHTML,/data-zoom="3"/);
    taps=0;while(!h.find('map-zoom-out').disabled&&taps++<30)await h.click('map-zoom-out');assert.ok(taps<30);assert.equal(h.find('map-zoom-out').disabled,true);assert.match(h.app.innerHTML,/data-zoom="0\.65"/);assert.deepEqual(h.state(),before);
    await h.click('tap-map-monster',{id:'m2'});assert.deepEqual(h.state().monsters,before.monsters);assert.equal(h.state().secrets.tiles['4,4'].taps,1);assert.match(h.app.innerHTML,/world-monster is-tapped|world-monster[^" ]*[^\"]*is-tapped/);
  });
  await check('three battle commands wait for the explicit round action and the log stays in a dialog',async()=>{
    const h=await boot(richFixture());await h.nav('battle');await h.click('practice');const before=h.state().battle;assert.equal(before.allies.length,3);for(const actor of before.allies)assert.ok(h.doc.getElementById('move-'+actor.id));
    await h.change({className:'move-select',dataset:{actor:'m1'},value:'guard'});await h.change({className:'move-select',dataset:{actor:'m2'},value:'focus'});assert.deepEqual(h.state().battle,before,'Choosing commands must not advance combat');
    await h.click('battle-log');assert.equal(h.modal.open,true);assert.match(h.modal.innerHTML,/friendly practice/i);assert.deepEqual(h.state().battle,before);await h.click('close-modal');await h.click('battle-round');const after=h.state().battle;assert.ok(after.round>before.round||after.status!=='active');assert.ok(after.log.some(line=>line.includes('guards against')));assert.ok(after.log.some(line=>line.includes('focused and restored')));assert.equal(h.modal.open,false);
  });
  await check('breeding retains inheritance and hatching through the compact nursery and its dialog',async()=>{
    const h=await boot(adultFixture());await h.nav('nursery');assert.equal(h.find('breed-preview'),undefined);await openOverlay(h,'menu-breeding');
    await h.change({dataset:{inherit:'active'},value:'A02',checked:true});await h.change({dataset:{inherit:'passive'},value:'P03',checked:true});await h.click('breed-preview');assert.match(h.modal.innerHTML,/retire permanently/);await h.click('breed-confirm');assert.equal(h.modal.open,false);assert.equal(h.state().retired.length,2);assert.ok(h.state().eggs[0].actives.includes('A02'));assert.ok(h.state().eggs[0].passives.includes('P03'));
    await h.nav('battle');await h.click('practice');await finishBattle(h,15);await h.click('finish-battle',{recruit:'false'});await h.nav('nursery');const egg=h.state().eggs[0];assert.equal(egg.ready,true);await h.click('hatch',{id:egg.id});assert.equal(h.state().eggs.length,0);assert.ok(h.state().monsters.some(m=>m.speciesId==='EM03'&&m.stage===1&&m.actives.includes('A02')));
  });
  await check('town streets enforce collisions and adjacent shops without minting walking rewards',async()=>{
    const h=await boot(townFixture());await h.nav('trail');const before=h.state();await h.click('world-enter-town');assert.match(h.app.innerHTML,/town-view town-stage-dark/);assert.match(h.app.innerHTML,/column 4, row 7/);assert.ok(h.find('town-exit'));
    await h.click('town-move',{direction:'north'});await h.click('town-move',{direction:'north'});assert.match(h.app.innerHTML,/column 4, row 5/);assert.equal(h.find('town-move',{direction:'north'}).disabled,true,'The well blocks the north tile');
    await h.click('town-move',{direction:'east'});await h.click('town-move',{direction:'north'});assert.match(h.app.innerHTML,/column 5, row 4/);await h.click('town-interact');assert.equal(h.modal.open,true);assert.match(h.modal.innerHTML,/shop is closed|lantern is dark/);assert.equal(h.find('world-shop'),undefined);assert.ok(h.find('story-journal'));
    await h.click('close-modal');await h.click('town-exit');assert.match(h.app.innerHTML,/world-map-viewport/);assert.doesNotMatch(h.app.innerHTML,/class="town-view/);const after=h.state();assert.equal(after.totalSteps,before.totalSteps);assert.equal(after.tickets,before.tickets);assert.deepEqual(after.items,before.items);assert.equal(after.gold,before.gold);assert.equal(after.world.x,before.world.x);assert.equal(after.world.y,before.world.y);
  });
  await check('town dialogue follows an earned guardian victory and saved restoration',async()=>{
    let h=await boot(townFixture());await h.nav('trail');await h.click('world-enter-town');
    for(const direction of ['north','west','west'])await h.click('town-move',{direction});await h.click('town-interact');assert.match(h.modal.innerHTML,/Nell the lanternmaker/);assert.match(h.modal.innerHTML,/lights went quiet/);await h.click('close-modal');
    for(const direction of ['east','north','north','north','east'])await h.click('town-move',{direction});await h.click('town-interact');assert.match(h.modal.innerHTML,/Mallow/);assert.ok(h.find('story-boss',{town:'4,1'}));const before=h.state();await h.click('story-boss',{town:'4,1'});assert.equal(h.modal.open,false);assert.equal(h.state().battle.townBossId,'4,1');await finishBattle(h,30);assert.equal(h.state().battle.status,'won');await h.click('finish-battle',{recruit:'false'});await h.click('close-modal');assert.match(h.app.innerHTML,/town-stage-lit/);
    await openOverlay(h,'story-journal');await h.click('story-repair',{town:'4,1'});await h.click('close-modal');assert.match(h.app.innerHTML,/town-stage-restored/);for(const direction of ['west','south','south'])await h.click('town-move',{direction});await h.click('town-interact');assert.match(h.modal.innerHTML,/Nell the lanternmaker/);assert.match(h.modal.innerHTML,/Look how the lane glows/);assert.equal(h.state().totalSteps,before.totalSteps);assert.equal(h.state().tickets,before.tickets);assert.equal(h.state().story.towns['4,1'].projectComplete,true);
    h=await boot(h.storage.getItem(SAVE_KEY));await h.nav('trail');await h.click('world-enter-town');assert.match(h.app.innerHTML,/town-stage-restored/);for(const direction of ['north','west','west'])await h.click('town-move',{direction});await h.click('town-interact');assert.match(h.modal.innerHTML,/Look how the lane glows/);assert.ok(parseGame(h.storage.getItem(SAVE_KEY)));
  });
  console.log('\n'+checks+' compact application flows passed. DOM/storage checks only.');
}finally{restoreGlobals();}
