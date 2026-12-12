// Output-only Web Audio. Call unlock() from an explicit user interaction.
// https://www.w3.org/TR/webaudio-1.1/
// https://developer.chrome.com/blog/autoplay/#web-audio
const MAX_RECEIPTS=128;
const NOTES=[523.25,659.25,783.99];
const esc=value=>String(value??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const seconds=value=>Number.isFinite(Number(value))?Math.min(86400,Math.max(0,Math.ceil(Number(value)))):0;
const receiptId=value=>typeof value==='string'&&value.trim()&&value.length<=160?value.trim():typeof value==='number'&&Number.isFinite(value)?String(value):null;

export function createEncounterSound({window:win=globalThis.window,enabled=true,onStatus=()=>{}}={}){
  const Constructor=win?.AudioContext||win?.webkitAudioContext;
  const supported=typeof Constructor==='function',seen=new Set(),voices=new Set();
  const later=typeof win?.setTimeout==='function'?win.setTimeout.bind(win):globalThis.setTimeout;
  const cancel=typeof win?.clearTimeout==='function'?win.clearTimeout.bind(win):globalThis.clearTimeout;
  let allowed=!!enabled,context=null,disposed=false,pendingUnlock=null;
  let state=!supported?'unsupported':allowed?'locked':'muted';
  let message=!supported?'Encounter sound is unavailable here.':allowed?'Tap a game control to enable encounter sounds.':'Encounter sounds are off.';
  const snapshot=()=>({supported,enabled:allowed,unlocked:!disposed&&context?.state==='running',state,message});
  function report(next,text){
    const changed=state!==next||message!==text;state=next;message=text;
    if(changed)try{onStatus(snapshot());}catch{}
  }
  function readyStatus(){
    if(disposed)report('destroyed','Encounter sound has stopped.');
    else if(!supported)report('unsupported','Encounter sound is unavailable here.');
    else if(!allowed)report('muted','Encounter sounds are off.');
    else if(context?.state==='running')report('ready','Encounter sounds are ready.');
    else report('locked','Tap a game control to enable encounter sounds.');
  }
  function disconnect(voice){
    if(voice.cleaned)return;
    voice.cleaned=true;voice.oscillator.onended=null;
    try{voice.oscillator.disconnect();}catch{}
    try{voice.gain.disconnect();}catch{}
    voices.delete(voice);
  }
  function stopVoices(){
    for(const voice of [...voices]){
      try{voice.oscillator.stop();}catch{}
      disconnect(voice);
    }
  }
  function finishUnlock(task,success){
    if(task.finished)return;
    task.finished=true;if(task.timer!==null)cancel(task.timer);
    if(pendingUnlock===task)pendingUnlock=null;
    if(!disposed){
      if(success||!allowed)readyStatus();
      else report('blocked','Sound could not start. Tap a game control to try again.');
    }
    task.resolve(!!success&&!disposed&&allowed);
  }
  return {
    get enabled(){return allowed;},
    get status(){return snapshot();},
    unlock(){
      if(disposed||!allowed||!supported){readyStatus();return Promise.resolve(false);}
      if(pendingUnlock)return pendingUnlock.promise;
      try{
        if(!context||context.state==='closed'){
          // No constructor, resume, media request, or permission query exists in play().
          context=new Constructor();
          const current=context;
          current.onstatechange=()=>{if(!disposed&&context===current&&!pendingUnlock)readyStatus();};
        }
        if(context.state==='running'){readyStatus();return Promise.resolve(true);}
        if(typeof context.resume!=='function'){report('blocked','Sound could not start. Tap a game control to try again.');return Promise.resolve(false);}
        let resolve;
        const task={finished:false,timer:null,promise:new Promise(done=>{resolve=done;}),resolve:null};
        task.resolve=resolve;pendingUnlock=task;
        report('unlocking','Enabling encounter sounds…');
        task.timer=later(()=>finishUnlock(task,false),800);
        try{Promise.resolve(context.resume()).then(()=>finishUnlock(task,context?.state==='running'),()=>finishUnlock(task,false));}
        catch{finishUnlock(task,false);}
        return task.promise;
      }catch{report('blocked','Sound could not start. Tap a game control to try again.');return Promise.resolve(false);}
    },
    play(id){
      const key=receiptId(id);
      if(disposed||key===null||seen.has(key))return false;
      seen.add(key);if(seen.size>MAX_RECEIPTS)seen.delete(seen.values().next().value);
      // A muted/blocked old encounter is consumed, never queued for a later surprise.
      if(!allowed||!supported||context?.state!=='running'){readyStatus();return false;}
      stopVoices();
      try{
        const origin=context.currentTime+.01;
        for(let index=0;index<NOTES.length;index++){
          const oscillator=context.createOscillator();let gain;
          try{gain=context.createGain();}catch(error){try{oscillator.disconnect();}catch{}throw error;}
          const voice={oscillator,gain,cleaned:false};voices.add(voice);
          const start=origin+index*.075,end=start+.07;
          oscillator.type='square';oscillator.frequency.setValueAtTime(NOTES[index],start);
          gain.gain.setValueAtTime(0,start);
          gain.gain.linearRampToValueAtTime(.025,start+.005);
          gain.gain.exponentialRampToValueAtTime(.0001,end-.005);
          gain.gain.setValueAtTime(0,end);
          oscillator.connect(gain);gain.connect(context.destination);
          oscillator.onended=()=>disconnect(voice);
          oscillator.start(start);oscillator.stop(end);
        }
        readyStatus();return true;
      }catch{
        stopVoices();report('blocked','Encounter sound is unavailable right now.');return false;
      }
    },
    setEnabled(value){
      if(disposed)return snapshot();
      allowed=!!value;
      if(!allowed){stopVoices();if(pendingUnlock)finishUnlock(pendingUnlock,false);}
      readyStatus();return snapshot();
    },
    destroy(){
      if(disposed)return;
      disposed=true;if(pendingUnlock)finishUnlock(pendingUnlock,false);
      stopVoices();seen.clear();
      if(context){context.onstatechange=null;try{Promise.resolve(context.close?.()).catch(()=>{});}catch{}}
      context=null;report('destroyed','Encounter sound has stopped.');
    }
  };
}

export function renderMapEncounterPrompt(view){
  if(!view||!['waiting','manual','auto','resolved'].includes(view.mode))return '';
  const id=receiptId(view.battleId);if(id===null)return '';
  const waiting=view.mode==='waiting';
  const title=waiting?'A wild encounter!':view.mode==='manual'?'You are in command':view.mode==='auto'?'Auto battle underway':'Encounter complete';
  const description=view.mode==='manual'?'Choose your team’s next move.':view.mode==='auto'?'Your companions are taking their turns.':'Your adventure can continue.';
  return '<section class="map-encounter-prompt map-encounter-'+view.mode+'" role="status" aria-live="polite" aria-atomic="false" data-battle-id="'+esc(id)+'"'+(waiting?' data-wait-seconds="'+seconds(view.waitSeconds)+'"':'')+'><div class="map-encounter-copy"><strong class="map-encounter-title">'+title+'</strong>'+
    (waiting?'<p class="map-encounter-countdown" id="map-encounter-countdown">Auto battle in '+seconds(view.remainingSeconds)+' s</p>':'<p class="map-encounter-message">'+description+'</p>')+'</div>'+
    (waiting?'<div class="map-encounter-actions" id="map-encounter-actions"><button type="button" class="map-encounter-button map-encounter-claim" data-action="claim-map-battle" data-battle-id="'+esc(id)+'">Choose commands</button><button type="button" class="map-encounter-button map-encounter-auto-button" data-action="auto-map-battle" data-battle-id="'+esc(id)+'">Auto battle now</button></div>':'')+'</section>';
}
