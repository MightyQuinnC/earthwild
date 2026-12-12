import assert from 'node:assert/strict';
import { StepDetector, StepTracker } from '../dist/motion.mjs';

const stationary = new StepDetector();
let stationaryCount = 0;
for (let timestamp = 0; timestamp < 10000; timestamp += 16) {
  stationaryCount += stationary.push({ x: 0, y: 0, z: 9.81, timestamp });
}
assert.equal(stationaryCount, 0, 'static gravity must not generate steps');

const orientation = new StepDetector();
let orientationCount = 0;
for (let timestamp = 0; timestamp < 10000; timestamp += 16) {
  const angle = timestamp / 2000;
  orientationCount += orientation.push({ x: 9.81 * Math.sin(angle), y: 0, z: 9.81 * Math.cos(angle), timestamp });
}
assert.equal(orientationCount, 0, 'rotating constant gravity must not generate steps');

const walking = new StepDetector();
let walkingCount = 0;
for (let timestamp = 0; timestamp <= 11000; timestamp += 16) {
  const wave = timestamp < 1000 ? 0 : 2.5 * Math.sin(2 * Math.PI * (timestamp - 1000) / 550);
  walkingCount += walking.push({ x: 0.12, y: 0, z: 9.81 + wave, timestamp });
}
assert.ok(walkingCount >= 16 && walkingCount <= 20, `credible pulses should yield approximately 18 steps, got ${walkingCount}`);

const rapid = new StepDetector();
let rapidCount = 0;
for (let timestamp = 0; timestamp <= 5000; timestamp += 10) {
  const wave = timestamp < 500 ? 0 : 3 * Math.sin(2 * Math.PI * timestamp / 100);
  rapidCount += rapid.push({ x: 0, y: 0, z: 9.81 + wave, timestamp });
}
assert.ok(rapidCount <= 14, 'refractory period must prevent implausibly rapid duplicate peaks');

const invalid = new StepDetector();
for (const sample of [undefined, null, 1, '', {}, { x: null, y: 0, z: 10, timestamp: 0 }, { x: NaN, y: 0, z: 10, timestamp: 1 }, { x: 0, y: 0, z: Infinity, timestamp: 1 }, { x: 0, y: 0, z: 1000, timestamp: 3 }, { x: 0, y: 0, z: 10, timestamp: -1 }]) {
  assert.equal(invalid.push(sample), 0, 'invalid measurements must not count');
}
invalid.push({ x: 0, y: 0, z: 9.81, timestamp: 100 });
assert.equal(invalid.push({ x: 0, y: 0, z: 14, timestamp: 100 }), 0, 'duplicate timestamp must not count');
assert.equal(invalid.push({ x: 0, y: 0, z: 14, timestamp: 50 }), 0, 'out-of-order timestamp must not count');
assert.equal(invalid.push({ x: 0, y: 0, z: 14, timestamp: 10000 }), 0, 'sensor resumption starts with calibration, not a phantom step');

// Minimal browser lifecycle mocks verify permissions, race cancellation, and cleanup.
class Events {
  constructor() { this.listeners = new Map(); }
  addEventListener(type, fn) { if (!this.listeners.has(type)) this.listeners.set(type, new Set()); this.listeners.get(type).add(fn); }
  removeEventListener(type, fn) { this.listeners.get(type)?.delete(fn); }
  dispatch(type, value = {}) { for (const fn of this.listeners.get(type) || []) fn(value); }
  count(type) { return this.listeners.get(type)?.size || 0; }
}
const statuses = [];
const browser = new Events();
const page = new Events();
browser.isSecureContext = true;
page.visibilityState = 'visible';
let permissionCalls = 0;
browser.DeviceMotionEvent = { requestPermission() { permissionCalls++; return Promise.resolve('granted'); } };
globalThis.window = browser;
globalThis.document = page;
let creditedSteps = 0;
const tracker = new StepTracker({ onSteps: n => creditedSteps += n, onStatus: s => statuses.push(s) });
assert.equal(permissionCalls, 0, 'constructing the tracker must never request permission');
assert.equal(await tracker.start(), true);
assert.equal(permissionCalls, 1);
assert.equal(browser.count('devicemotion'), 1);
assert.equal(statuses.at(-1).status, 'waiting');
browser.dispatch('devicemotion', { accelerationIncludingGravity: { x: null, y: null, z: null }, timeStamp: 0 });
assert.equal(statuses.at(-1).status, 'waiting', 'null sensors are not usable data');
browser.dispatch('devicemotion', { accelerationIncludingGravity: { x: 0, y: 0, z: 9.81 }, timeStamp: 10 });
assert.equal(statuses.at(-1).status, 'tracking');
assert.equal(creditedSteps, 0);
page.visibilityState = 'hidden';
page.dispatch('visibilitychange');
assert.equal(tracker.active, false);
assert.equal(statuses.at(-1).status, 'paused');
assert.equal(browser.count('devicemotion'), 0);
page.visibilityState = 'visible';
page.dispatch('visibilitychange');
assert.equal(permissionCalls, 1, 'returning to a visible tab must not re-request permission or auto-start');
assert.equal(tracker.active, false);

browser.DeviceMotionEvent.requestPermission = () => Promise.resolve('denied');
assert.equal(await tracker.start(), false);
assert.equal(statuses.at(-1).status, 'denied');
assert.equal(browser.count('devicemotion'), 0);

let resolvePermission;
browser.DeviceMotionEvent.requestPermission = () => new Promise(resolve => { resolvePermission = resolve; });
const pendingStart = tracker.start();
tracker.stop();
resolvePermission('granted');
assert.equal(await pendingStart, false, 'a late permission result must not undo stop');
assert.equal(browser.count('devicemotion'), 0);
assert.equal(statuses.at(-1).status, 'stopped');

browser.isSecureContext = false;
assert.equal(await tracker.start(), false);
assert.equal(statuses.at(-1).status, 'unsupported');
delete globalThis.window;
delete globalThis.document;
console.log(`Motion tests passed: stationary/orientation filtering, ${walkingCount} walking steps, peak limits, invalid data, permissions, lifecycle, and cancellation.`);
