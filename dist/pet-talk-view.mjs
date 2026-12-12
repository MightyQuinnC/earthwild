import {getGrowth} from './engine.mjs?v=8.2';
import {pixelSpriteMarkup} from './pixel-art.mjs?v=8.2';

const escape=value=>String(value??'').replace(/[&<>"']/g,character=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[character]));
const EXPRESSIONS=new Set(['happy','excited','grumpy','sleepy','confused','loved']);
const SUGGESTIONS={
  walk:'Choose a direction on Map, then Set off when you’re ready.',
  hungry:'Choose Food in Care to offer a little meal.',
  play:'Choose Play or Games in Care for a little fun together.',
  wash:'Choose Wash in Care for a little splash.',
  rest:'Choose Rest in Care to tuck your companion in.',
  praise:'A kind word makes a lovely little moment.'
};

/** Dialog body only. The app owns input events, speech permission, and actions. */
export function renderPetTalk(view,{monster=null,draft='',voice={supported:false,listening:false,message:''}}={}){
  const data=view&&typeof view==='object'?view:{},m=monster&&typeof monster==='object'?monster:null;
  const id=typeof m?.id==='string'?m.id:'',name=String(m?.name||'Your companion'),canTalk=data.canTalk===true&&!!id;
  const last=data.last&&data.last.monsterId===id?data.last:null;
  const expression=EXPRESSIONS.has(last?.expression)?last.expression:'happy';
  const pose=!last?'idle':expression==='sleepy'?'sleepy':['happy','excited','loved'].includes(expression)?'jiggle':'blink';
  const known=[],seen=new Set();
  for(const entry of Array.isArray(data.known)?data.known:[]){
    const phrase=typeof entry?.phrase==='string'?entry.phrase:entry?.example;
    if(!entry||typeof entry.id!=='string'||seen.has(entry.id)||typeof phrase!=='string'||!phrase.trim()||phrase.length>120)continue;
    seen.add(entry.id);known.push({...entry,phrase});if(known.length===6)break;
  }
  const unknownCount=Number.isFinite(data.unknownCount)?Math.max(0,Math.min(999,Math.floor(data.unknownCount))):0;
  const reply=typeof last?.response==='string'?last.response:'A little chat? I’m listening.';
  const suggestion=last&&Object.hasOwn(SUGGESTIONS,last.intentId)?SUGGESTIONS[last.intentId]:'';
  const disabled=canTalk?'':' disabled',input=String(draft??'').slice(0,120),voiceSupported=voice?.supported===true,listening=voice?.listening===true;
  const portrait=pixelSpriteMarkup({speciesId:m?.speciesId||'GR05',stage:m?getGrowth(m).stage:1,name,className:'pet-talk-sprite',pose});
  return '<section class="pet-talk-view" aria-label="Talk with '+escape(name)+'"><div class="pet-talk-companion"><div class="pet-talk-portrait expression-'+expression+'">'+portrait+'</div><div><p class="pet-talk-kicker">A LITTLE MOMENT TOGETHER</p><h3>'+escape(name)+'</h3><p class="pet-talk-intro">Try a phrase, or learn more from townspeople.</p></div></div>'+
    (last?.text?'<p class="pet-talk-you"><span>You said</span> “'+escape(last.text)+'”</p>':'')+
    '<div class="pet-talk-reply expression-'+expression+'" role="status" aria-live="polite"><p>'+escape(reply)+'</p></div>'+
    (suggestion?'<p class="pet-talk-suggestion">'+escape(suggestion)+'</p>':'')+
    (!canTalk?'<p class="pet-talk-unavailable">'+(id?'Finish your current encounter before a little chat.':'Choose a companion to talk with.')+'</p>':'')+
    '<div class="pet-talk-compose"><label for="pet-phrase">Say something to '+escape(name)+'</label><input id="pet-phrase" class="pet-talk-input" type="text" maxlength="120" autocomplete="off" enterkeyhint="send" placeholder="Want to go on a WALK?" aria-describedby="pet-talk-input-hint" value="'+escape(input)+'"'+disabled+'><div class="pet-talk-send-row"><button type="button" class="button primary" data-action="talk-pet" data-id="'+escape(id)+'"'+disabled+'>Send</button>'+
    (voiceSupported?'<button id="pet-listen-button" type="button" class="button secondary" data-action="listen-pet" data-id="'+escape(id)+'" aria-pressed="'+listening+'"'+(!canTalk&&!listening?' disabled':'')+'>'+(listening?'Stop listening':'Listen')+'</button>':'')+'</div><p id="pet-talk-input-hint" class="pet-talk-input-hint">'+(voiceSupported?'Your browser may use its speech service. Type or tap a phrase any time.':'Type a phrase or tap one your companion knows.')+'</p>'+
    (voiceSupported?'<p id="pet-voice-status" class="pet-talk-voice-status" role="status">'+escape(voice.message)+'</p>':'')+'</div>'+
    '<section class="pet-talk-phrasebook" aria-label="Known phrases"><div class="pet-talk-book-heading"><h3>Your little phrasebook</h3><span>'+known.length+' known</span></div>'+
    (known.length?'<div class="pet-talk-phrases">'+known.map(entry=>'<button type="button" class="button secondary pet-talk-phrase" data-action="say-pet-phrase" data-id="'+escape(id)+'" data-phrase="'+escape(entry.phrase)+'"'+disabled+'><strong>'+escape(entry.label||entry.phrase)+'</strong><span>'+escape(entry.phrase)+'</span>'+(entry.description?'<small>'+escape(entry.description)+'</small>':'')+'</button>').join('')+'</div>':'<p class="pet-talk-empty">A new friendship has plenty of words to discover.</p>')+
    (unknownCount?'<p class="pet-talk-discover">'+unknownCount+' more phrase'+(unknownCount===1?'':'s')+' to discover. Townspeople may have a little clue.</p>':'<p class="pet-talk-discover">'+(known.length?'You’ve discovered every phrase in this little phrasebook.':'Learn phrases by talking and meeting townspeople.')+'</p>')+'</section></section>';
}
