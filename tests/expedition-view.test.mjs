import assert from 'node:assert/strict';
import {renderExpeditionPanel,renderExpeditionReport} from '../dist/expedition-view.mjs';
const report={id:'expedition1',source:'demo',steps:900,encounters:3,totals:{wins:1,recruits:1,gold:31,items:{meal:2,wood:1}},entries:[{type:'battle',text:'Dewdrop won in 4 rounds.',recruit:{name:'<Baby>',speciesId:'GR02'}},{type:'merchant',text:'Mira said, “Warm food helps.”'},{type:'clue',text:'Emberseed + two parents.'}],pauseReason:null};
const html=renderExpeditionReport(report);
assert.match(html,/SIMULATED WALKING/);assert.match(html,/900 steps/);assert.match(html,/31 gold/);assert.match(html,/2 trail meals/);assert.match(html,/Mira said/);assert.match(html,/Emberseed/);assert.match(html,/&lt;Baby&gt;/);assert.doesNotMatch(html,/<Baby>/);
const panel=renderExpeditionPanel({enabled:true,paused:null,reports:[report],lastReadId:null},{tickets:3,developer:true});assert.match(panel,/role="switch" aria-checked="true"/);assert.match(panel,/NEW STORY/);assert.match(panel,/Preview an away trip/);assert.match(panel,/Auto-play 3/);
const native=renderExpeditionPanel({enabled:false,reports:[]},{native:true});assert.doesNotMatch(native,/Preview an away trip/);assert.match(native,/When you return/);assert.match(native,/aria-checked="false"/);
assert.match(renderExpeditionPanel({enabled:true,paused:'defeat',reports:[]}),/data-action="resume-expedition"/);assert.match(renderExpeditionReport(null),/road is quiet/);
console.log('✓ return journal renders actual finds, NPC dialogue, safe names, native/demo labels, and auto controls');
