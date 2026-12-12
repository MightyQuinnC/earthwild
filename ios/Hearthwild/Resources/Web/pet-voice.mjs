// Optional browser speech input. ESP32 offline recognition uses separate firmware.
export function createPetVoice({window:win=globalThis.window,onTranscript=()=>{},onStatus=()=>{},setTimeout:later=globalThis.setTimeout,clearTimeout:cancel=globalThis.clearTimeout}={}){
  const Constructor=win?.SpeechRecognition||win?.webkitSpeechRecognition;
  const supported=typeof Constructor==='function'&&win?.isSecureContext!==false;
  let recognition=null,timer=null,generation=0;
  let status={supported,listening:false,message:supported?'Tap Listen, then say one short phrase.':'Type or choose a phrase to talk.'};
  const emit=(listening,message)=>{status={supported,listening,message};onStatus({...status});};
  const clearTimer=()=>{if(timer!==null)cancel(timer);timer=null;};
  function release(){
    const previous=recognition;recognition=null;generation++;clearTimer();
    if(previous){previous.onstart=previous.onresult=previous.onerror=previous.onend=null;try{previous.abort();}catch{}}
  }
  return {
    get supported(){return supported;},
    get status(){return {...status};},
    start(){
      if(!supported){emit(false,'Voice input is unavailable here. Type or choose a phrase.');return false;}
      release();
      try{
        recognition=new Constructor();const current=recognition,token=generation;
        current.lang='en-US';current.continuous=false;current.interimResults=false;current.maxAlternatives=1;
        const live=()=>token===generation&&recognition===current;
        current.onstart=()=>{if(live())emit(true,'Listening… say one short phrase.');};
        current.onresult=event=>{
          if(!live())return;
          const results=event.results||[];let phrase='';
          for(let i=Number.isInteger(event.resultIndex)?event.resultIndex:0;i<results.length;i++){
            const result=results[i];if(result?.isFinal===false)continue;
            if(typeof result?.[0]?.transcript==='string'){phrase=result[0].transcript.trim();break;}
          }
          if(!phrase)return;
          if(phrase.length>120){release();emit(false,'Try one short phrase, up to 120 characters.');return;}
          release();emit(false,'Heard: '+phrase);onTranscript(phrase);
        };
        current.onerror=event=>{
          if(!live())return;const error=event.error;release();
          emit(false,error==='not-allowed'||error==='service-not-allowed'?'Microphone or speech access was not granted. You can still type or tap phrases.':error==='audio-capture'?'A microphone is unavailable. You can still type or tap phrases.':error==='network'?'The browser speech service could not connect. You can still type or tap phrases.':'No clear phrase was heard. Try again, or type it.');
        };
        current.onend=()=>{if(live()){release();emit(false,'Listening finished. Try again, or type a phrase.');}};
        emit(true,'Starting the microphone…');
        timer=later(()=>{if(live()){release();emit(false,'Listening stopped. Try again when you are ready.');}},12000);
        current.start();return true;
      }catch{release();emit(false,'Voice input could not start. You can still type or tap phrases.');return false;}
    },
    stop(){const active=!!recognition||status.listening;release();if(active)emit(false,'Microphone stopped. Type or choose a phrase.');},
    destroy(){release();status={...status,listening:false};}
  };
}
