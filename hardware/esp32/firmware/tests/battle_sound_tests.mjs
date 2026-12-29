import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import vm from 'node:vm';
for(const name of ['phone','index']){
 const html=readFileSync(new URL('../web/'+name+'.html',import.meta.url),'utf8');
 const fn=html.match(/window\.earthwildSound=function\(cue,species\)\{([\s\S]*?)\n\};/)[1];
 let stopped=0;const made=[];const scope={window:{},document:{hidden:false},voices:[],stopAudio(){++stopped;},audio:{state:'running',currentTime:0,destination:{},createOscillator(){const o={frequency:{},connect(){},disconnect(){},start(t){this.startAt=t;},stop(t){this.stopAt=t;}};made.push(o);return o;},createGain(){return {gain:{setValueAtTime(){},linearRampToValueAtTime(v){assert(v<=.06);}},connect(){},disconnect(){}};}}};
 vm.runInNewContext('window.earthwildSound=function(cue,species){'+fn+'}',scope);
 for(const [cue,count] of [[7,2],[8,5],[9,4],[10,3],[11,3],[12,2]]){made.length=0;scope.window.earthwildSound(cue,0);assert.equal(made.length,count);assert(made.every(o=>o.frequency.value>0&&o.stopAt>o.startAt));for(const o of made)o.onended();assert.equal(scope.voices.length,0);}
 made.length=0;scope.window.earthwildSound(4,0);assert.equal(made.length,2);assert(made.every(o=>o.frequency.value===880));assert(Math.abs(made[1].startAt-made[0].startAt-.16)<1e-6);assert(Math.abs(made[1].stopAt-.01-made[0].startAt-.25)<1e-6);for(const o of made)o.onended();assert.equal(scope.voices.length,0);
 for(let cue=13;cue<=17;++cue){made.length=0;scope.window.earthwildSound(cue,5);assert(made.length>=2&&made.length<=5);assert(made.every(o=>o.frequency.value>0&&o.stopAt>o.startAt));for(const o of made)o.onended();}
 made.length=0;scope.window.earthwildSound(6,0);assert.equal(stopped,1);assert.equal(made.length,0);
 scope.audio.state='suspended';scope.window.earthwildSound(8,0);assert.equal(made.length,0);
 if(name==='phone'){scope.audio.state='running';scope.document.hidden=true;scope.window.earthwildSound(7,0);assert.equal(made.length,0);}
}
console.log('PASS double level-up beep (250ms) and battle audio: distinct hit/fire/magic/ice/heal/hurt patterns, bounded gain, voice cleanup, suspended audio and preserved Stop cue 6 in phone and handheld shells');
