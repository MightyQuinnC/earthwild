import {pixelSpriteFromSource} from './pixel-art.mjs?v=8.2';
// Short, hands-on games. Rewards are handled by the app's rules engine.
export const PET_GAME_IDS = ['berry-catch', 'memory'];
const clamp = (value, low, high) => Math.max(low, Math.min(high, value));
const copy = value => JSON.parse(JSON.stringify(value));
let fallbackRound = 0;

function seeded(seed = 7341) {
  let value = Number(seed) >>> 0;
  return () => {
    value = (value + 0x6D2B79F5) >>> 0;
    let x = value;
    x = Math.imul(x ^ x >>> 15, x | 1);
    x ^= x + Math.imul(x ^ x >>> 7, x | 61);
    return ((x ^ x >>> 14) >>> 0) / 4294967296;
  };
}

export function createBerryGame(seed = 7341) {
  const random = seeded(seed);
  return {
    sequence: Array.from({ length: 8 }, () => Math.floor(random() * 3)),
    index: 0,
    caught: 0,
    over: false,
  };
}

export function playBerryRound(previous, lane = null) {
  const state = copy(previous);
  if (state.over) return state;
  if (lane !== null && (!Number.isInteger(lane) || lane < 0 || lane > 2)) return state;
  if (lane === state.sequence[state.index]) state.caught++;
  state.index++;
  state.over = state.index >= state.sequence.length;
  return state;
}

export function berryScore(state) {
  return clamp(Math.round(state.caught / state.sequence.length * 100), 0, 100);
}

export function createMemoryGame(seed = 7341) {
  const random = seeded(seed);
  const cards = ['berry', 'leaf', 'star', 'moon', 'berry', 'leaf', 'star', 'moon'];
  for (let i = cards.length - 1; i > 0; i--) {
    const j = Math.floor(random() * (i + 1));
    [cards[i], cards[j]] = [cards[j], cards[i]];
  }
  return { cards, revealed: [], matched: [], attempts: 0, over: false };
}

export function flipMemoryCard(previous, index) {
  const state = copy(previous);
  if (state.over || !Number.isInteger(index) || index < 0 || index >= state.cards.length ||
      state.revealed.length >= 2 || state.revealed.includes(index) || state.matched.includes(index)) return state;
  state.revealed.push(index);
  if (state.revealed.length === 2) {
    state.attempts++;
    const [first, second] = state.revealed;
    if (state.cards[first] === state.cards[second]) {
      state.matched.push(first, second);
      state.revealed = [];
      state.over = state.matched.length === state.cards.length || state.attempts >= 12;
    }
  }
  return state;
}

export function clearMemoryMismatch(previous) {
  const state = copy(previous);
  if (state.revealed.length === 2) {
    state.revealed = [];
    state.over = state.attempts >= 12;
  }
  return state;
}

export function memoryScore(state) {
  const pairs = state.matched.length / 2;
  return clamp(Math.round(pairs / 4 * 100 - Math.max(0, state.attempts - pairs) * 4), 0, 100);
}

function roundId() {
  const crypto = globalThis.crypto;
  if (typeof crypto?.randomUUID === 'function') return crypto.randomUUID();
  fallbackRound++;
  return 'pet-' + Date.now().toString(36) + '-' + fallbackRound.toString(36);
}
const escape = value => String(value ?? '').replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
const symbols = { berry: '●', leaf: '❧', star: '✦', moon: '☾' };
const symbolNames = { berry: 'Berry', leaf: 'Leaf', star: 'Star', moon: 'Moon' };

const styles = '<style>' +
  '.hw-pet-game{color:#f3f0dc;font:inherit;--game-gold:#f7c778;--game-line:#31554a;--game-surface:#173a36}' +
  '.hw-pet-game *{box-sizing:border-box}.hw-pet-game h3,.hw-pet-game p{margin:0}.hw-pet-game h3{font-size:1.35rem;line-height:1.2}' +
  '.hw-pet-game .pg-header{display:flex;align-items:center;gap:15px;margin-bottom:18px}.hw-pet-game .pg-pet{width:92px;height:92px;object-fit:contain;flex-shrink:0}' +
  '.hw-pet-game .pg-subtitle{color:#acc0aa;font-size:.875rem;margin-top:7px;line-height:1.5}' +
  '.hw-pet-game .pg-info{display:flex;justify-content:space-between;gap:12px;flex-wrap:wrap;color:#acc0aa;font-size:.875rem;margin:0 0 13px;font-variant-numeric:tabular-nums}' +
  '.hw-pet-game .pg-status{min-height:27px;color:#f7c778;font-size:.9rem;margin:14px 0 12px;text-align:center}' +
  '.hw-pet-game .pg-button{font:inherit;color:#f3f0dc;background:#20473f;border:1px solid #31554a;border-radius:11px;min-height:48px;padding:11px 15px;cursor:pointer;touch-action:manipulation}' +
  '.hw-pet-game .pg-button:focus-visible{outline:3px solid #f7c778;outline-offset:3px}.hw-pet-game .pg-button:disabled{cursor:default;opacity:.55}' +
  '.hw-pet-game .pg-primary{background:#f7c778;color:#3c301b;border-color:#f7c778;font-weight:600}.hw-pet-game .pg-wide{width:100%}' +
  '.hw-pet-game .pg-secondary{background:transparent}.hw-pet-game .pg-controls{display:flex;gap:9px;flex-wrap:wrap;margin-top:16px}.hw-pet-game .pg-controls>*{flex:1}' +
  '.hw-pet-game .pg-lanes{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px}' +
  '.hw-pet-game .pg-lane{position:relative;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:10px;min-height:145px;overflow:hidden;background:linear-gradient(#0c2525,#214d3d);border-color:#466d4f}' +
  '.hw-pet-game .pg-lane .pg-berry{width:48px;height:48px;border-radius:50% 50% 45% 45%;border:3px solid #592b3b;background:#d9778e;box-shadow:inset -7px -5px 0 #a8496544;display:grid;place-items:center;color:#365d3c}' +
  '.hw-pet-game .pg-lane .pg-berry::before{content:"✦";font-size:2rem;position:absolute;margin-top:-38px;color:#a7dca6}' +
  '.hw-pet-game .pg-lane .pg-empty{width:48px;height:48px;border:2px dashed #547360;border-radius:50%;opacity:.4}' +
  '.hw-pet-game .pg-lane-label{font-size:.875rem;color:#acc0aa}.hw-pet-game .pg-lane.pg-active{border-color:#f7c778;background:linear-gradient(#244c3e,#46683b)}' +
  '.hw-pet-game .pg-lane.pg-caught{border-color:#a7dca6}.hw-pet-game .pg-lane.pg-missed{border-color:#d99b8f}' +
  '.hw-pet-game .pg-timer{height:5px;background:#31554a;border-radius:6px;overflow:hidden;margin:13px 0 0}.hw-pet-game .pg-timer>span{height:100%;display:block;background:#f7c778;transform-origin:left}' +
  '.hw-pet-game .pg-memory-grid{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:9px}.hw-pet-game .pg-card{min-height:78px;font-size:1.8rem;padding:8px}' +
  '.hw-pet-game .pg-card.pg-face{background:#f0edda;color:#17392e;border-color:#d4d6b6}.hw-pet-game .pg-card.pg-matched{background:#315a42;color:#b7e7a3;border-color:#63925f;opacity:1}' +
  '.hw-pet-game .pg-score{font-size:2.5rem;color:#f7c778;text-align:center;margin:17px 0 7px;font-variant-numeric:tabular-nums}.hw-pet-game .pg-center{text-align:center}' +
  '.hw-pet-game .pg-happy{animation:pg-happy .4s ease}.hw-pet-game .pg-grumpy{animation:pg-grumpy .4s ease}' +
  '@keyframes pg-happy{0%,100%{transform:translateY(0)rotate(0)}40%{transform:translateY(-12px)rotate(-7deg)}70%{transform:translateY(-4px)rotate(6deg)}}' +
  '@keyframes pg-grumpy{0%,100%{transform:translateX(0)}25%{transform:translateX(-6px)rotate(-4deg)}75%{transform:translateX(6px)rotate(4deg)}}' +
  '@media(max-width:370px){.hw-pet-game .pg-lane{min-height:125px;padding:8px 4px}.hw-pet-game .pg-lane .pg-berry,.hw-pet-game .pg-lane .pg-empty{width:40px;height:40px}.hw-pet-game .pg-memory-grid{gap:6px}.hw-pet-game .pg-card{min-height:66px}.hw-pet-game .pg-header{gap:10px}.hw-pet-game .pg-pet{width:74px;height:74px}}' +
  '@media(prefers-reduced-motion:reduce){.hw-pet-game *{animation:none!important;transition:none!important}}' +
  '</style>';

/**
 * Mount a game inside an app-owned dialog or section.
 * monsterArt is a URL. onComplete receives one { gameId, score, roundId }.
 * cleanup() is idempotent, cancels pending work, and grants no result.
 */
export function mountPetGame(container, options = {}) {
  const { gameId, monsterName = 'Your companion', monsterArt = '', onComplete, onCancel } = options;
  if (!container || typeof container.addEventListener !== 'function') throw new TypeError('A game container is required.');
  if (!PET_GAME_IDS.includes(gameId)) throw new TypeError('Choose Berry Catch or Memory Match.');
  const doc = container.ownerDocument || globalThis.document;
  const id = roundId();
  const seed = Date.now() >>> 0;
  let berry = createBerryGame(seed), memory = createMemoryGame(seed);
  let phase = 'intro', message = '', reaction = '', lastTarget = null, lastCaught = false;
  let closed = false, delivered = false, generation = 0;
  const timers = new Set();
  const delay = (fn, milliseconds) => {
    const token = setTimeout(() => { timers.delete(token); if (!closed) fn(); }, milliseconds);
    timers.add(token);
    return token;
  };
  const clearTimers = () => { for (const timer of timers) clearTimeout(timer); timers.clear(); generation++; };
  const focus = selector => { try { container.querySelector(selector)?.focus({ preventScroll: true }); } catch {} };
  const header = () => '<div class="pg-header">' + (monsterArt ? pixelSpriteFromSource(monsterArt,{name:monsterName,className:'pg-pet '+reaction}) : '') +
    '<div><h3>' + (gameId === 'berry-catch' ? 'Berry Catch' : 'Memory Match') + '</h3><p class="pg-subtitle">' + escape(monsterName) + (reaction === 'pg-grumpy' ? ' gives a tiny grumpy wiggle.' : reaction === 'pg-happy' ? ' is having a wonderful time.' : ' is ready to play with you.') + '</p></div></div>';

  function render(focusSelector) {
    let content = '';
    if (phase === 'intro') {
      content = '<p class="pg-subtitle">' + (gameId === 'berry-catch'
        ? 'Tap the lane with the berry before it slips away. Catch eight little surprises together. You can also use the 1, 2, and 3 keys.'
        : 'Turn over two cards to find a pair. Match all four pairs in twelve tries. Take your time and help your companion remember.') +
        '</p><div class="pg-controls"><button type="button" class="pg-button pg-primary" data-pg-action="start">Let’s play</button><button type="button" class="pg-button pg-secondary" data-pg-action="cancel">Maybe later</button></div>';
    } else if (gameId === 'berry-catch') {
      const target = phase === 'feedback' ? lastTarget : berry.sequence[berry.index];
      content = '<div class="pg-info"><span>Berry ' + Math.min(8, berry.index + (phase === 'feedback' ? 0 : 1)) + ' / 8</span><span>' + berry.caught + ' caught</span></div><div class="pg-lanes">' +
        [0, 1, 2].map(lane => '<button type="button" class="pg-button pg-lane ' + (lane === target ? 'pg-active ' : '') + (phase === 'feedback' && lane === lastTarget ? (lastCaught ? 'pg-caught' : 'pg-missed') : '') +
          '" data-pg-lane="' + lane + '" aria-label="' + ['Left', 'Middle', 'Right'][lane] + ' lane' + (lane === target ? ', a berry is here' : ', empty') + '" ' + (phase !== 'playing' ? 'disabled' : '') + '>' +
          (lane === target ? '<span class="pg-berry" aria-hidden="true"></span>' : '<span class="pg-empty" aria-hidden="true"></span>') + '<span class="pg-lane-label">' + ['Left', 'Middle', 'Right'][lane] + '</span></button>').join('') +
        '</div><div class="pg-timer" aria-hidden="true"><span style="' + (phase === 'playing' ? 'animation:pg-drain 1700ms linear forwards' : 'transform:scaleX(0)') + '"></span></div>' +
        '<style>@keyframes pg-drain{from{transform:scaleX(1)}to{transform:scaleX(0)}}</style><p class="pg-status" role="status" aria-live="polite">' + escape(message || 'Which lane has the berry?') + '</p>' +
        '<button type="button" class="pg-button pg-secondary pg-wide" data-pg-action="cancel">End play without rewards</button>';
    } else {
      content = '<div class="pg-info"><span>' + memory.matched.length / 2 + ' / 4 pairs</span><span>' + memory.attempts + ' / 12 tries</span></div><div class="pg-memory-grid">' +
        memory.cards.map((symbol, index) => {
          const matched = memory.matched.includes(index), face = matched || memory.revealed.includes(index);
          return '<button type="button" class="pg-button pg-card ' + (matched ? 'pg-matched' : face ? 'pg-face' : '') + '" data-pg-card="' + index + '" aria-label="Card ' + (index + 1) + ', ' +
            (matched ? 'matched ' + symbolNames[symbol] : face ? symbolNames[symbol] : 'face down') + '" ' + (matched || face || memory.revealed.length === 2 || phase !== 'playing' ? 'disabled' : '') + '>' +
            '<span aria-hidden="true">' + (face ? symbols[symbol] : '✧') + '</span></button>';
        }).join('') + '</div><p class="pg-status" role="status" aria-live="polite">' + escape(message || 'Choose two cards.') + '</p><button type="button" class="pg-button pg-secondary pg-wide" data-pg-action="cancel">End play without rewards</button>';
    }
    container.innerHTML = styles + '<section class="hw-pet-game" aria-label="' + (gameId === 'berry-catch' ? 'Berry Catch' : 'Memory Match') + '">' + header() + content + '</section>';
    if (focusSelector) focus(focusSelector);
  }

  function removeListeners() {
    container.removeEventListener('click', click);
    container.removeEventListener('keydown', keydown);
    doc?.removeEventListener('visibilitychange', visibility);
  }
  function cleanup() {
    if (closed) return;
    closed = true;
    clearTimers();
    removeListeners();
  }
  function cancel(reason = 'cancelled') {
    if (closed || delivered) return;
    cleanup();
    if (typeof onCancel === 'function') onCancel({ gameId, reason });
  }
  function finish() {
    if (closed || delivered) return;
    delivered = true;
    phase = 'complete';
    const score = gameId === 'berry-catch' ? berryScore(berry) : memoryScore(memory);
    clearTimers();
    removeListeners();
    closed = true;
    const summary = gameId === 'berry-catch' ? berry.caught + ' of eight berries caught together.' : memory.matched.length / 2 + ' of four pairs matched in ' + memory.attempts + ' tries.';
    container.innerHTML = styles + '<section class="hw-pet-game">' + header() + '<h3 class="pg-center">A lovely little game.</h3><div class="pg-score">' + score + '<span style="font-size:1rem"> / 100</span></div><p class="pg-subtitle pg-center">' + summary + '</p></section>';
    if (typeof onComplete === 'function') onComplete({ gameId, score, roundId: id });
  }
  function startBerry() {
    phase = 'playing';
    message = '';
    reaction = '';
    render('[data-pg-lane="0"]');
    const current = generation;
    delay(() => { if (phase === 'playing' && current === generation) chooseLane(null); }, 1700);
  }
  function chooseLane(lane) {
    if (closed || phase !== 'playing') return;
    clearTimers();
    lastTarget = berry.sequence[berry.index];
    lastCaught = lane === lastTarget;
    berry = playBerryRound(berry, lane);
    phase = 'feedback';
    reaction = lastCaught ? 'pg-happy' : 'pg-grumpy';
    message = lastCaught ? 'Caught it! ' + monsterName + ' bounces with delight.' : 'Oops! ' + monsterName + ' gives a little grumble. Try the next one.';
    render();
    delay(() => berry.over ? finish() : startBerry(), 430);
  }
  function chooseCard(index) {
    if (closed || phase !== 'playing') return;
    const before = memory.matched.length;
    const next = flipMemoryCard(memory, index);
    if (JSON.stringify(next) === JSON.stringify(memory)) return;
    memory = next;
    if (memory.matched.length > before) {
      reaction = 'pg-happy';
      message = 'A pair! ' + monsterName + ' is very pleased.';
      render('[data-pg-card="' + memory.cards.findIndex((_, i) => !memory.matched.includes(i)) + '"]');
      if (memory.over) { phase = 'feedback'; delay(finish, 500); }
    } else if (memory.revealed.length === 2) {
      reaction = 'pg-grumpy';
      message = 'Not quite. Remember where they were!';
      phase = 'feedback';
      render();
      delay(() => {
        memory = clearMemoryMismatch(memory);
        if (memory.over) { finish(); return; }
        phase = 'playing';
        reaction = '';
        render('[data-pg-card="' + index + '"]');
      }, 850);
    } else {
      reaction = '';
      message = 'Now find its partner.';
      render('[data-pg-card="' + index + '"]');
    }
  }
  function click(event) {
    const button = event.target?.closest?.('button');
    if (!button || !container.contains(button) || button.disabled) return;
    if (button.dataset.pgAction === 'cancel') { cancel(); return; }
    if (button.dataset.pgAction === 'start' && phase === 'intro') {
      if (doc?.visibilityState === 'hidden') { cancel('hidden'); return; }
      if (gameId === 'berry-catch') startBerry();
      else { phase = 'playing'; render('[data-pg-card="0"]'); }
      return;
    }
    if (button.dataset.pgLane !== undefined) chooseLane(Number(button.dataset.pgLane));
    if (button.dataset.pgCard !== undefined) chooseCard(Number(button.dataset.pgCard));
  }
  function keydown(event) {
    if (gameId === 'berry-catch' && phase === 'playing' && ['1', '2', '3'].includes(event.key)) {
      event.preventDefault();
      chooseLane(Number(event.key) - 1);
    }
  }
  function visibility() { if (doc?.visibilityState === 'hidden') cancel('hidden'); }
  container.addEventListener('click', click);
  container.addEventListener('keydown', keydown);
  doc?.addEventListener('visibilitychange', visibility);
  render();
  if (doc?.visibilityState === 'hidden') cancel('hidden');
  return cleanup;
}
