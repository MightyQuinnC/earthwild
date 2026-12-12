// A small local phrasebook. Replies are cosmetic and never execute care or travel.
export const PET_PHRASES=[
  {id:'walk',label:'A little walk',keyword:'walk',example:'Want to go for a walk?',phrase:'Want to go for a walk?',examples:['walk','Let’s go for a walk.'],description:'Ask how your companion feels about the little road.',aliases:['walk','walking','stroll','explore','adventure']},
  {id:'hungry',label:'A hungry tummy',keyword:'hungry',example:'Are you hungry?',phrase:'Are you hungry?',examples:['hungry','Would you like a snack?'],description:'Listen to what that little tummy has to say.',aliases:['hungry','hunger','food','snack','eat']},
  {id:'play',label:'Playtime',keyword:'play',example:'Want to play?',phrase:'Want to play?',examples:['play','Let’s play a game.'],description:'Invite a little mischief without starting a game.',aliases:['play','playing','game','games']},
  {id:'wash',label:'Bubbles',keyword:'wash',example:'Bath time?',phrase:'Bath time?',examples:['wash','Bath time?'],description:'Find out how your companion feels about bubbles.',aliases:['wash','washing','bath','bathe','bubbles']},
  {id:'rest',label:'A quiet moment',keyword:'rest',example:'Time to rest?',phrase:'Time to rest?',examples:['rest','Would you like a nap?'],description:'Ask whether those wiggles need a rest.',aliases:['rest','resting','sleep','sleepy','nap','naptime']},
  {id:'praise',label:'A kind word',keyword:'praise',example:'You’re a good friend!',phrase:'You’re a good friend!',examples:['praise','You’re a good friend!'],description:'Tell your little companion what they mean to you.',aliases:['praise','good friend','good pet','good job','good monster','good slime','good boy','good girl','well done','love you']}
];
export const PET_LESSONS={
  '4,1':{'resident-0':'wash','resident-1':'walk'},
  '7,4':{'resident-0':'play','resident-1':'rest'},
  '2,7':{'resident-0':'hungry','resident-1':'praise'}
};
export const PET_EXPRESSIONS=['happy','excited','grumpy','sleepy','confused','loved'];
const normalize=text=>String(text).normalize('NFKC').toLowerCase().replace(/[^a-z0-9]+/g,' ').trim().replace(/\s+/g,' ');
export function createPetTalk(){return {version:1,known:['walk','hungry'],last:null};}
export function interpretPetText(text){
  const words=' '+normalize(text)+' ',matches=PET_PHRASES.filter(phrase=>phrase.aliases.some(alias=>words.includes(' '+normalize(alias)+' ')));
  return {intentId:matches.length===1?matches[0].id:null,ambiguous:matches.length>1};
}
export function petTalkReply(monster,intentId,family,mood,ambiguous=false){
  const reply=(response,expression)=>({response,expression});
  if(intentId===null)return reply(ambiguous?'One little thought at a time? Try asking me about a walk, or whether I’m hungry.':'I tilt my head and listen. Try a little word like “walk” or “hungry”.','confused');
  if(intentId==='walk'){
    if(monster.energy<25)return reply('A walk sounds lovely… after a little rest. My wiggles need a recharge.','sleepy');
    if(monster.hunger>=70)return reply('My tummy is louder than my footsteps. A snack first?','grumpy');
    return reply({Grove:'Outside? I’m ready to bounce through the leaves!',Ember:'My little spark is ready for the road!',Gear:'Route imagined. Adventure enthusiasm fully charged!',Odd:'Adventure? Excellent. I packed my invisible hat.'}[family]||'Outside? I’m ready for a little adventure!','excited');
  }
  if(intentId==='hungry')return monster.hunger>=70?reply('Yes! My tummy has been practicing its loudest growl.','grumpy'):monster.hunger>=35?reply('I could nibble something. A little snack sounds nice.','happy'):reply('Not right now. My tummy is pleasantly full.','happy');
  if(intentId==='play'){
    if(monster.energy<20)return reply('I want to play, but my wiggles need a recharge first.','sleepy');
    if(monster.hunger>=80)return reply('My tummy keeps interrupting. A little food would help.','grumpy');
    if(monster.bond>=80)return reply('With you? Always! You make even the silliest game feel special.','loved');
    return reply({Grove:'I found a leaf that is definitely a tiny hat. Let’s play!',Ember:'I have enough bounce for a whole heap of mischief!',Gear:'New game idea: count the bounces. I volunteer to bounce!',Odd:'I challenge you to a very serious contest of looking ridiculous.'}[family]||'I have a very silly game in mind!','excited');
  }
  if(intentId==='wash'){
    if(monster.cleanliness<35)return reply('I may have brought half the trail home with me. Perhaps a few bubbles?','grumpy');
    return reply({Grove:'Only if I can splash a little!',Ember:'Warm bubbles, please. Mind the little spark!',Gear:'A gentle wipe, please. No puddles in my gears!',Odd:'Bubbles make an excellent disguise. Nobody suspects the bubbles.'}[family]||'A few gentle bubbles sound nice.','happy');
  }
  if(intentId==='rest')return monster.energy<35?reply('Yes, please. I can almost hear my nap calling.','sleepy'):reply('A quiet moment by the Hearth sounds cozy.','happy');
  if(monster.bond>=80)return reply('You’re my favorite part of this whole adventure.','loved');
  if(mood==='grumpy')return reply('I’m still a little grumbly… but I heard that. Thank you.','grumpy');
  if(mood==='sleepy')return reply('Mmm. I heard you, even through my sleepy wiggles.','sleepy');
  return reply('That made my whole little day!','happy');
}
export function petTalkView(state,monsterId){
  const monster=state.monsters.find(m=>m.id===monsterId),talk=state.talk||createPetTalk();
  const known=PET_PHRASES.filter(phrase=>talk.known.includes(phrase.id)).map(({aliases,...phrase})=>({...phrase,examples:[...phrase.examples]}));
  return {known,unknownCount:PET_PHRASES.length-known.length,last:talk.last?.monsterId===monsterId?JSON.parse(JSON.stringify(talk.last)):null,canTalk:!!monster&&!!state.onboarding.complete&&!state.battle&&!state.event};
}
export function validPetTalk(state){
  const talk=state.talk,ids=PET_PHRASES.map(phrase=>phrase.id);
  if(!talk||typeof talk!=='object'||Array.isArray(talk)||Object.keys(talk).length!==3||talk.version!==1||!Array.isArray(talk.known)||talk.known.length>ids.length||new Set(talk.known).size!==talk.known.length||talk.known.some(id=>!ids.includes(id))||!['walk','hungry'].every(id=>talk.known.includes(id)))return false;
  if(talk.last===null)return true;
  const last=talk.last;
  return !!last&&typeof last==='object'&&!Array.isArray(last)&&Object.keys(last).length===6&&typeof last.monsterId==='string'&&[...state.monsters,...state.retired].some(m=>m.id===last.monsterId)&&(last.intentId===null||ids.includes(last.intentId)&&talk.known.includes(last.intentId))&&typeof last.text==='string'&&last.text.length<=120&&last.text===last.text.trim().replace(/\s+/g,' ')&&!/[\u0000-\u0008\u000b\u000c\u000e-\u001f\u007f]/.test(last.text)&&interpretPetText(last.text).intentId===last.intentId&&typeof last.response==='string'&&last.response.length>0&&last.response.length<=400&&!/[\u0000-\u001f\u007f]/.test(last.response)&&PET_EXPRESSIONS.includes(last.expression)&&(last.intentId!==null||last.expression==='confused')&&Number.isSafeInteger(last.at)&&last.at>=0&&last.at<=state.now;
}
