import assert from 'node:assert/strict';
import {
  createBerryGame, playBerryRound, berryScore,
  createMemoryGame, flipMemoryCard, clearMemoryMismatch, memoryScore,
  mountPetGame,
} from '../dist/pet-games.mjs';

let checks = 0;
function check(name, fn) {
  fn();
  checks++;
  console.log('✓ ' + name);
}

check('seeded berry rounds are reproducible, bounded, and do not mutate prior state', () => {
  const first = createBerryGame(321), second = createBerryGame(321);
  assert.deepEqual(first, second);
  assert.equal(first.sequence.length, 8);
  assert.ok(first.sequence.every(lane => Number.isInteger(lane) && lane >= 0 && lane <= 2));
  const next = playBerryRound(first, first.sequence[0]);
  assert.equal(next.caught, 1);
  assert.equal(first.caught, 0);
  assert.equal(first.index, 0);
});

check('eight correct catches reach 100 and finished rounds cannot award more', () => {
  let game = createBerryGame(123);
  for (let i = 0; i < 8; i++) game = playBerryRound(game, game.sequence[game.index]);
  assert.equal(game.over, true);
  assert.equal(berryScore(game), 100);
  assert.deepEqual(playBerryRound(game, 0), game);
});

check('misses and invalid lane data cannot fabricate successful catches', () => {
  let game = createBerryGame(1);
  assert.deepEqual(playBerryRound(game, 8), game);
  assert.deepEqual(playBerryRound(game, '0'), game);
  for (let i = 0; i < 8; i++) game = playBerryRound(game, null);
  assert.equal(berryScore(game), 0);
  assert.equal(game.over, true);
});

check('memory always contains four exact pairs and shuffles deterministically', () => {
  const a = createMemoryGame(44), b = createMemoryGame(44);
  assert.deepEqual(a, b);
  const counts = {};
  for (const symbol of a.cards) counts[symbol] = (counts[symbol] || 0) + 1;
  assert.deepEqual(Object.values(counts), [2, 2, 2, 2]);
});

check('memory matched cards cannot be replayed and perfect recall earns 100', () => {
  let game = createMemoryGame(44);
  const groups = new Map();
  game.cards.forEach((symbol, index) => {
    if (!groups.has(symbol)) groups.set(symbol, []);
    groups.get(symbol).push(index);
  });
  for (const [a, b] of groups.values()) {
    const first = flipMemoryCard(game, a);
    assert.equal(first.attempts, game.attempts);
    game = flipMemoryCard(first, b);
    assert.deepEqual(flipMemoryCard(game, a), game);
  }
  assert.equal(game.attempts, 4);
  assert.equal(game.matched.length, 8);
  assert.equal(game.over, true);
  assert.equal(memoryScore(game), 100);
});

check('a mismatch blocks a third flip and twelve attempts end an unfinished game', () => {
  let game = createMemoryGame(8);
  const a = 0, b = game.cards.findIndex(value => value !== game.cards[a]);
  for (let attempt = 0; attempt < 12; attempt++) {
    game = flipMemoryCard(game, a);
    game = flipMemoryCard(game, b);
    const blocked = flipMemoryCard(game, (b + 1) % 8);
    assert.deepEqual(blocked, game);
    game = clearMemoryMismatch(game);
  }
  assert.equal(game.over, true);
  assert.equal(game.attempts, 12);
  assert.equal(memoryScore(game), 0);
});

check('memory score stays in 0–100 across partial results and extra attempts', () => {
  for (let pairs = 0; pairs <= 4; pairs++) {
    for (let attempts = pairs; attempts <= 12; attempts++) {
      const score = memoryScore({ matched: Array(pairs * 2).fill(0), attempts });
      assert.ok(Number.isInteger(score) && score >= 0 && score <= 100);
    }
  }
});

class Clock {
  constructor() { this.now = 0; this.seq = 0; this.pending = new Map(); }
  set(fn, delay) { const id = ++this.seq; this.pending.set(id, { at: this.now + delay, fn }); return id; }
  clear(id) { this.pending.delete(id); }
  tick(ms) {
    const end = this.now + ms;
    for (;;) {
      const next = [...this.pending].sort((a, b) => a[1].at - b[1].at)[0];
      if (!next || next[1].at > end) break;
      this.now = next[1].at;
      this.pending.delete(next[0]);
      next[1].fn();
    }
    this.now = end;
  }
}
class FakeDocument {
  constructor() { this.visibilityState = 'visible'; this.listeners = new Map(); }
  addEventListener(name, fn) { this.listeners.set(name, fn); }
  removeEventListener(name, fn) { if (this.listeners.get(name) === fn) this.listeners.delete(name); }
  hide() { this.visibilityState = 'hidden'; this.listeners.get('visibilitychange')?.(); }
}
class FakeContainer {
  constructor(doc) { this.ownerDocument = doc; this.innerHTML = ''; this.listeners = new Map(); }
  addEventListener(name, fn) { this.listeners.set(name, fn); }
  removeEventListener(name, fn) { if (this.listeners.get(name) === fn) this.listeners.delete(name); }
  contains(button) { return button.owner === this; }
  querySelector() { return { focus() {} }; }
  click(dataset) {
    const button = { owner: this, dataset, disabled: false };
    button.closest = () => button;
    this.listeners.get('click')?.({ target: button });
  }
}
const originalTimeout = globalThis.setTimeout, originalClear = globalThis.clearTimeout;
const clock = new Clock();
globalThis.setTimeout = (fn, delay) => clock.set(fn, delay);
globalThis.clearTimeout = id => clock.clear(id);

try {
  check('berry UI waits for start and delivers only one real eight-round result', () => {
    const doc = new FakeDocument(), container = new FakeContainer(doc), results = [];
    const cleanup = mountPetGame(container, { gameId: 'berry-catch', monsterName: 'Wickwyrm', monsterArt: './assets/EM01-baby.svg', onComplete: value => results.push(value) });
    assert.match(container.innerHTML, /Let’s play/);
    assert.equal(clock.pending.size, 0);
    container.click({ pgAction: 'start' });
    for (let i = 0; i < 8; i++) {
      const lane = container.innerHTML.match(/class="[^"]*pg-active[^"]*" data-pg-lane="(\d)"/)?.[1];
      assert.notEqual(lane, undefined);
      container.click({ pgLane: lane });
      container.click({ pgLane: lane }); // Repeated taps during feedback cannot count twice.
      clock.tick(430);
    }
    assert.equal(results.length, 1);
    assert.equal(results[0].gameId, 'berry-catch');
    assert.equal(results[0].score, 100);
    assert.ok(typeof results[0].roundId === 'string' && results[0].roundId.length >= 8);
    clock.tick(60000);
    container.click({ pgAction: 'start' });
    assert.equal(results.length, 1);
    assert.equal(clock.pending.size, 0);
    cleanup();
  });

  check('hidden screens abort games, clean timers, and never award a result', () => {
    const doc = new FakeDocument(), container = new FakeContainer(doc), results = [], cancels = [];
    mountPetGame(container, { gameId: 'berry-catch', onComplete: value => results.push(value), onCancel: value => cancels.push(value) });
    container.click({ pgAction: 'start' });
    assert.equal(clock.pending.size, 1);
    doc.hide();
    clock.tick(60000);
    assert.deepEqual(results, []);
    assert.equal(cancels.length, 1);
    assert.equal(cancels[0].reason, 'hidden');
    assert.equal(clock.pending.size, 0);
    assert.equal(container.listeners.size, 0);
    assert.equal(doc.listeners.size, 0);
  });

  check('manual cleanup is idempotent and does not invoke cancellation or results', () => {
    const doc = new FakeDocument(), container = new FakeContainer(doc);
    let complete = 0, cancelled = 0;
    const cleanup = mountPetGame(container, { gameId: 'berry-catch', onComplete: () => complete++, onCancel: () => cancelled++ });
    container.click({ pgAction: 'start' });
    cleanup();
    cleanup();
    clock.tick(60000);
    assert.equal(complete, 0);
    assert.equal(cancelled, 0);
    assert.equal(clock.pending.size, 0);
  });

  check('memory UI cancellation cannot manufacture rewards and escapes companion content', () => {
    const doc = new FakeDocument(), container = new FakeContainer(doc);
    let complete = 0, cancelled = 0;
    mountPetGame(container, { gameId: 'memory', monsterName: '<img onerror=bad>', monsterArt: 'x" onerror="bad', onComplete: () => complete++, onCancel: () => cancelled++ });
    assert.match(container.innerHTML, /&lt;img onerror=bad&gt;/);
    assert.match(container.innerHTML, /data-species-id="GR05" data-stage="1"/);
    assert.match(container.innerHTML, /href="\.\/assets\/pixel\/slime-atlas\.png"/);
    assert.doesNotMatch(container.innerHTML, /<img|src="x| onerror="bad"/);
    container.click({ pgAction: 'start' });
    assert.match(container.innerHTML, /pg-memory-grid/);
    container.click({ pgCard: '0' });
    container.click({ pgAction: 'cancel' });
    clock.tick(60000);
    assert.equal(complete, 0);
    assert.equal(cancelled, 1);
  });

  check('invalid games reject clearly without attaching orphan listeners', () => {
    const doc = new FakeDocument(), container = new FakeContainer(doc);
    assert.throws(() => mountPetGame(container, { gameId: 'bad' }), /Choose Berry Catch or Memory Match/);
    assert.equal(container.listeners.size, 0);
  });
} finally {
  globalThis.setTimeout = originalTimeout;
  globalThis.clearTimeout = originalClear;
}

console.log('\n' + checks + ' pet-game checks passed. DOM/data checks only; no physical touch or rendering claim.');
