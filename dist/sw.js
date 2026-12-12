const CACHE = 'hearthwild-v8-map-encounters-3';
const FILES = [
  './','./index.html','./styles.css?v=8.2','./pet-home.css?v=8.2','./app.mjs?v=8.2',
  './engine.mjs?v=8.2','./motion.mjs?v=8.2','./pet-games.mjs?v=8.2',
  './native-walking.mjs?v=8.2','./onboarding.mjs?v=8.2','./onboarding.css?v=8.2','./journey.css?v=8.2','./assets/intro-hearth.svg',
  './expedition-view.mjs?v=8.2','./expedition.css?v=8.2',
  './world.mjs?v=8.2','./world-view.mjs?v=8.2','./world.css?v=8.2',
  './story.mjs?v=8.2','./story-view.mjs?v=8.2','./story.css?v=8.2',
  './pocket-view.mjs?v=8.2','./pocket.css?v=8.2','./town-view.mjs?v=8.2','./town.css?v=8.2',
  './pixel-art.mjs?v=8.2','./pixel-art.css?v=8.2','./pixel-frames.mjs?v=8.2','./handheld.css?v=8.2',
  './pet-talk.mjs?v=8.2','./pet-talk-view.mjs?v=8.2','./pet-voice.mjs?v=8.2','./pet-talk.css?v=8.2',
  './town-trail.mjs?v=8.2','./encounter-alert.mjs?v=8.2','./encounter-alert.css?v=8.2','./encounter-game.css?v=8.2',
  './handheld.html','./device-preview.css?v=8.2','./device-preview.mjs?v=8.2','./device-controls.mjs?v=8.2','./device-screen.css?v=8.2',
  './assets/pixel/slime-atlas.png','./assets/pixel/pet-room.png',
  './assets/pixel/monsters-grove.png','./assets/pixel/monsters-ember.png','./assets/pixel/monsters-gear.png','./assets/pixel/monsters-odd.png',
  './assets/pixel/terrain-atlas.png','./assets/pixel/town-atlas.png','./assets/pixel/care-atlas.png',
  './manifest.webmanifest','./assets/icon.svg','./assets/icon-192.png','./assets/icon-512.png',
  './assets/trail-scene.svg','./assets/egg.svg','./assets/pet-room.svg',
  './assets/food-meal.svg','./assets/food-berry.svg','./assets/food-stew.svg',
  './assets/toy-ball.svg','./assets/item-growth-treat.svg','./assets/item-training-charm.svg',
  ...['GR01','GR02','GR03','GR04','GR05','EM01','EM02','EM03','OD01','OD02','OD03','GE01','GE02']
    .flatMap(id=>['','-baby','-young'].map(stage=>'./assets/'+id+stage+'.svg'))
];
self.addEventListener('install',event=>{
  event.waitUntil(caches.open(CACHE).then(cache=>cache.addAll(FILES)).then(()=>self.skipWaiting()));
});
self.addEventListener('activate',event=>{
  event.waitUntil(caches.keys().then(keys=>Promise.all(keys.filter(key=>key.startsWith('hearthwild-')&&key!==CACHE).map(key=>caches.delete(key)))).then(()=>self.clients.claim()));
});
self.addEventListener('fetch',event=>{
  const url=new URL(event.request.url);
  if(event.request.method!=='GET'||url.origin!==self.location.origin)return;
  const allowed=FILES.some(path=>new URL(path,self.registration.scope).pathname===url.pathname);
  if(!allowed)return;
  if(event.request.mode==='navigate'){
    const navigationKey=url.pathname.endsWith('/handheld.html')?'./handheld.html':'./index.html';
    event.respondWith(fetch(event.request).then(response=>{
      if(response.ok&&!response.redirected){
        const saved=response.clone();
        caches.open(CACHE).then(cache=>cache.put(navigationKey,saved)).catch(()=>{});
      }
      return response;
    }).catch(()=>caches.match(navigationKey)));
  }else{
    event.respondWith(caches.match(event.request).then(cached=>cached||fetch(event.request)));
  }
});
