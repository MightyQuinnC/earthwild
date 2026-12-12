import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {renderPetTalk} from '../dist/pet-talk-view.mjs';

let checks=0;
const monster={id:'m1',name:'Dewdrop',speciesId:'GR05',growthXP:0,stage:1};
const phrases=[{id:'walk',label:'A little walk',phrase:'Want to go for a walk?',description:'Ask about the little road.'},{id:'hungry',label:'A tiny feast',phrase:'Are you hungry?',description:'Check in about a snack.'}];
const view={known:phrases,unknownCount:4,last:null,canTalk:true};
function check(name,fn){fn();checks++;console.log('✓ '+name);}
function button(html,action){return html.match(new RegExp('<button[^>]*data-action="'+action+'"[^>]*>'))?.[0]||'';}

check('the dialog body shows the selected pixel companion and a bounded explicit text form',()=>{
  const html=renderPetTalk(view,{monster,draft:'Hello, little friend'});assert.match(html,/data-species-id="GR05" data-stage="1"/);assert.match(html,/Dewdrop/);assert.match(html,/id="pet-phrase"[^>]*maxlength="120"/);assert.match(html,/value="Hello, little friend"/);assert.match(html,/placeholder="Want to go on a WALK\?"/);assert.match(button(html,'talk-pet'),/data-id="m1"/);assert.doesNotMatch(button(html,'talk-pet'),/ disabled/);assert.match(html,/Try a phrase, or learn more from townspeople/);assert.doesNotMatch(html,/<form|<audio|<script|SpeechRecognition|getUserMedia|data-action="(?:feed-pet|care|demo-walk|native-walk)"/);
});
check('only known canonical phrases appear as quick choices while unknown phrases remain undisclosed',()=>{
  const html=renderPetTalk(view,{monster});assert.equal((html.match(/data-action="say-pet-phrase"/g)||[]).length,2);assert.match(html,/data-phrase="Want to go for a walk\?"/);assert.match(html,/data-phrase="Are you hungry\?"/);assert.match(html,/4 more phrases to discover/);assert.match(html,/Townspeople may have a little clue/);assert.doesNotMatch(html,/Want to play\?|Bath time\?|Time to rest\?|good friend/);
});
check('a pet reply and the user phrase render without taking a care or walking action',()=>{
  const html=renderPetTalk({...view,last:{monsterId:'m1',intentId:'hungry',text:'Are you hungry?',response:'A tiny snack would be lovely.',expression:'happy',at:1}},{monster});assert.match(html,/You said/);assert.match(html,/A tiny snack would be lovely/);assert.match(html,/Choose Food in Care/);assert.match(html,/data-pose="jiggle"/);assert.equal((html.match(/data-action="say-pet-phrase"/g)||[]).length,2);assert.doesNotMatch(html,/data-action="(?:feed-pet|care|use-item|world-start)"/);
});
check('all reply expressions use safe known classes and appropriate portrait poses',()=>{
  for(const expression of ['happy','excited','grumpy','sleepy','confused','loved']){const html=renderPetTalk({...view,last:{monsterId:'m1',intentId:null,text:'Hi',response:'Hello!',expression}},{monster});assert.ok(html.includes('expression-'+expression));assert.match(html,new RegExp('data-pose="'+(expression==='sleepy'?'sleepy':['grumpy','confused'].includes(expression)?'blink':'jiggle')+'"'));}
  const html=renderPetTalk({...view,last:{monsterId:'m1',response:'Safe',expression:'\" onclick="bad'}},{monster});assert.doesNotMatch(html,/onclick|expression-undefined/);
});
check('a different companion’s last record is not shown and actual growth selects the portrait stage',()=>{
  const html=renderPetTalk({...view,last:{monsterId:'other',response:'PRIVATE OTHER REPLY',text:'OTHER WORDS',expression:'grumpy'}},{monster:{...monster,speciesId:'EM01',growthXP:55,stage:2}});assert.doesNotMatch(html,/PRIVATE OTHER REPLY|OTHER WORDS/);assert.match(html,/data-species-id="EM01" data-stage="2"/);assert.match(html,/A little chat/);
});
check('busy or missing companions disable speaking and quick choices without requesting a microphone',()=>{
  const html=renderPetTalk({...view,canTalk:false},{monster});assert.match(html,/id="pet-phrase"[^>]* disabled/);assert.match(button(html,'talk-pet'),/ disabled/);assert.match(button(html,'say-pet-phrase'),/ disabled/);assert.match(html,/Finish your current encounter/);assert.equal(button(html,'listen-pet'),'');assert.match(renderPetTalk(view),/Choose a companion to talk with/);
});
check('untrusted nicknames, drafts, replies, and phrase labels stay escaped inside text and attributes',()=>{
  const unsafe='\"><img src=x onerror="bad">&',html=renderPetTalk({known:[{id:'safe',label:unsafe,phrase:unsafe,description:unsafe}],unknownCount:1,last:{monsterId:'\" onclick="bad',intentId:null,text:unsafe,response:unsafe,expression:'confused'},canTalk:true},{monster:{...monster,id:'\" onclick="bad',name:unsafe},draft:unsafe});assert.doesNotMatch(html,/<img|<script| onerror="| onclick="/);assert.match(html,/&quot;&gt;&lt;img/);assert.match(html,/data-id="&quot; onclick=&quot;bad"/);assert.match(html,/data-phrase="&quot;&gt;&lt;img/);assert.match(html,/1 more phrase to discover/);
});
check('long drafts are bounded and malformed or duplicate phrase entries do not create extra controls',()=>{
  const html=renderPetTalk({known:[null,...phrases,phrases[0],{id:'bad',phrase:'x'.repeat(121)},{id:'empty',phrase:''}],unknownCount:Infinity,canTalk:true},{monster,draft:'x'.repeat(500)});assert.match(html,new RegExp('value="'+'x'.repeat(120)+'"'));assert.equal((html.match(/data-action="say-pet-phrase"/g)||[]).length,2);assert.doesNotMatch(html,/Infinity|NaN|undefined/);assert.doesNotThrow(()=>renderPetTalk(null));
});
check('voice controls appear only when supported and disclose the browser speech service',()=>{
  const basic=renderPetTalk(view,{monster});assert.equal(button(basic,'listen-pet'),'');assert.doesNotMatch(basic,/browser may use its speech service/);const html=renderPetTalk(view,{monster,voice:{supported:true,listening:false,message:'Ready to listen.'}});assert.match(button(html,'listen-pet'),/id="pet-listen-button"/);assert.match(button(html,'listen-pet'),/data-id="m1" aria-pressed="false"/);assert.match(html,/>Listen<\/button>/);assert.match(html,/Your browser may use its speech service/);assert.match(html,/id="pet-voice-status"[^>]*role="status">Ready to listen/);assert.doesNotMatch(html,/autoplay|onload=|getUserMedia|SpeechRecognition/);assert.match(renderPetTalk(view,{monster,voice:{supported:true,message:''}}),/id="pet-voice-status"[^>]*><\/p>/);
});
check('active listening offers an explicit stop and escapes speech status text',()=>{
  const html=renderPetTalk({...view,canTalk:false},{monster,voice:{supported:true,listening:true,message:'<script>Listening</script>'}});assert.match(html,/>Stop listening<\/button>/);assert.doesNotMatch(button(html,'listen-pet'),/ disabled/);assert.match(html,/&lt;script&gt;Listening&lt;\/script&gt;/);assert.doesNotMatch(html,/<script>/);
});
check('dialog styles preserve 44px choices, readable input size, compact preview, and reduced motion',()=>{
  const css=readFileSync(new URL('../dist/pet-talk.css',import.meta.url),'utf8');assert.match(css,/\.pet-talk-input\{[^}]*font-size:16px/);assert.match(css,/\.pet-talk-phrase\.button\{[^}]*min-height:44px/);assert.match(css,/\.pet-talk-phrases\{[^}]*repeat\(2/);assert.match(css,/\.device-preview-screen \.pet-talk-portrait\{width:64px;height:64px/);assert.match(css,/@media\(prefers-reduced-motion:reduce\)/);assert.doesNotMatch(css,/(?:^|\})\s*(?:body|html|dialog)\s*\{/);
});

console.log('\n'+checks+' pet talk view checks passed. No speech recognition or hardware execution is performed by this renderer.');
