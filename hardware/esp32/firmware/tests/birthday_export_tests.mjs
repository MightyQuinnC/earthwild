import assert from 'node:assert/strict';
import fs from 'node:fs';
import vm from 'node:vm';
const source = fs.readFileSync(new URL('../web/birthday-export.js', import.meta.url), 'utf8');
let checks = 0;
function test(value, message) { ++checks; assert.ok(value, message); }
function fixture(options = {}) {
  const log = { begin: 0, end: 0, tiles: [], draws: [], blobs: [], urls: [], revoked: [], classes: [], frames: 0, capture: [] };
  const sourceCanvas = { width: 368, height: 448 };
  const note = { textContent: '', classList: { toggle(...args) { log.classes.push(args); } } };
  const elements = [];
  class Element {
    constructor(tag) { this.tag = tag; this.style = {}; this.children = []; this.handlers = {}; this.open = false; }
    setAttribute(name, value) { this[name] = value; }
    append(...nodes) { this.children.push(...nodes); }
    appendChild(node) { this.children.push(node); }
    addEventListener(name, fn) { this.handlers[name] = fn; }
    showModal() { if (options.modalError) throw new Error('no dialog'); this.open = true; }
    close() { this.open = false; this.handlers.close?.(); }
    remove() { this.removed = true; }
  }
  const document = {
    getElementById(id) { return id === 'notice' ? note : id === 'game' ? sourceCanvas : undefined; },
    body: new Element('body'),
    createElement(tag) {
      const element = new Element(tag); elements.push(element);
      if (tag === 'canvas') {
        element.getContext = () => options.noContext ? null : {
          imageSmoothingEnabled: true,
          drawImage(...args) { if (options.drawError) throw new Error('allocation failed'); log.draws.push(args.slice(1)); },
        };
        element.toBlob = (callback, type) => {
          if (options.encodeThrow) throw new Error('encoder unavailable');
          const blob = { size: options.emptyBlob ? 0 : 123, type, width: element.width, height: element.height };
          log.blobs.push(blob); callback(options.noBlob ? null : blob);
        };
      }
      return element;
    },
  };
  const Module = {
    _earthwild_birthday_export_begin() { ++log.begin; if (options.beginThrow) throw new Error('busy'); return options.height ?? 1001; },
    _earthwild_birthday_export_tile(offset) { log.tiles.push(offset); if (offset === options.tileThrow) throw new Error('unreadable roster'); return offset !== options.tileFailure; },
    _earthwild_birthday_export_end() { ++log.end; },
  };
  if (options.missingModule) delete Module._earthwild_birthday_export_begin;
  const handlers = {};
  const window = { Module, earthwildBirthdayCapture(active) { log.capture.push(active); }, addEventListener(name, fn) { handlers[name] = fn; } };
  const sandbox = { window, document, URL: { createObjectURL(blob) { log.urls.push(blob); return 'blob:local-card-' + log.urls.length; }, revokeObjectURL(url) { log.revoked.push(url); } }, requestAnimationFrame(callback) { ++log.frames; queueMicrotask(callback); }, Promise, Error, Number, Math };
  vm.runInNewContext(source, sandbox, { filename: 'birthday-export.js' });
  return { window, document, elements, handlers, log, note, sourceCanvas };
}
{
  const f = fixture();
  test(await f.window.earthwildExportBirthday(), 'complete panorama succeeds');
  assert.deepEqual(f.log.tiles, [0, 400, 800]); ++checks;
  assert.deepEqual(f.log.draws, [[0,0,368,400,0,0,736,800], [0,0,368,400,0,800,736,800], [0,0,368,201,0,1600,736,402]]); ++checks;
  test(f.log.blobs[0].width === 736 && f.log.blobs[0].height === 2002 && f.log.blobs[0].type === 'image/png', 'every row included at exact integer2x');
  test(f.log.begin === 1 && f.log.end === 1, 'one locked export restores native UI once');
  assert.deepEqual(f.log.capture,[true,false]);++checks;
  const sheet = f.elements.find(e => e.tag === 'dialog');
  test(sheet?.open, 'PNG preview visible');
  test(f.elements.some(e => e.tag === 'a' && e.download === 'Earthwild-Birthday.png' && e.href.startsWith('blob:')), 'explicit local download anchor');
  test(!f.elements.some(e => e.src?.startsWith('http')), 'card is never uploaded');
  const surface = f.elements.find(e => e.tag === 'canvas');
  test(surface.width === 0 && surface.height === 0, 'large temporary canvas released');
  sheet.close();
  test(sheet.removed && f.log.revoked.length === 1, 'closing preview removes DOM and revokes local image');
}
{
  const f = fixture({ height: 400 }); const first = f.window.earthwildExportBirthday();
  test(await f.window.earthwildExportBirthday() === false, 'parallel export rejected');
  test(await first && f.log.begin === 1, 'first export remains intact');
  f.handlers.pagehide();
  test(f.log.revoked.length === 1, 'leaving page revokes preview image');
}
{
  const f = fixture({ height: 12000 });
  test(await f.window.earthwildExportBirthday(), 'large complete panorama uses lower resolution');
  test(f.log.blobs[0].width === 368 && f.log.blobs[0].height === 12000, 'pixel budget changes scale, never cuts monster rows');
  test(f.log.tiles.length === 30 && f.log.tiles.at(-1) === 11600, 'all large panorama tiles rendered');
}
for (const [options, expectedBegin, expectedEnd] of [
  [{height: 0},1,0], [{height: -1},1,0], [{height: 50000},1,1],
  [{height: 5.5},1,0], [{missingModule:true},0,0], [{beginThrow:true},1,0],
  [{tileFailure:400},1,1], [{tileThrow:400},1,1], [{drawError:true},1,1],
  [{noContext:true},1,1], [{noBlob:true},1,1], [{emptyBlob:true},1,1],
  [{encodeThrow:true},1,1], [{modalError:true},1,1],
]) {
  const f = fixture(options);
  test(await f.window.earthwildExportBirthday() === false, 'failure returns no partial card: ' + JSON.stringify(options));
  test(f.log.begin === expectedBegin && f.log.end === expectedEnd, 'failure restores any acquired UI lock: ' + JSON.stringify(options));
  test(f.log.urls.length === 0 || (options.modalError && f.log.revoked.length === 1), 'failure never offers an incomplete PNG or leaks a failed preview');
  test(f.note.textContent.length > 0 && f.log.classes.some(v => v[0] === 'error' && v[1]), 'failure has a visible reason');
  test(f.log.capture.at(-1) === false, 'failure restores shell controls');
}
{
  const f = fixture({height:400}); f.sourceCanvas.width = 10;
  test(await f.window.earthwildExportBirthday() === false && f.log.end === 1, 'mismatched native source does not produce a fake card');
}
console.log(`birthday PNG export: ${checks} checks passed`);
