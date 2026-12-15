// Immutable archive batches. The C++ game journal, not this store's sequence
// allocator, determines which batches belong to the accepted saved game.
(function (scope) {
  'use strict';
  const status = { ok: 0, missing: 1, full: 2, corrupt: 3, io: 4, unsupported: 5, exists: 6, invalid: 7 };
  const prefix = 'earthwild-current-archive-v3-';
  const hintKey = prefix + 'seq-hi';
  const canonical = key => typeof key === 'string' && /^b[1-9a-z][0-9a-z]{0,12}$/.test(key)
    && (key.length < 14 || key <= 'b3w5e11264sgsf'); // UINT64_MAX in base 36.
  const greater = (a, b) => a.length > b.length || (a.length === b.length && a > b);
  const failure = error => ({ status: error && error.name === 'QuotaExceededError' ? status.full : status.io });

  function createEarthwildArchiveStorage(storage, canWrite = () => true) {
    const source = () => storage || scope.localStorage;
    function highWater() {
      try {
        const store = source();
        let latest = store.getItem(hintKey) || '';
        if (store.getItem(hintKey) !== null && !canonical(latest)) return { status: status.corrupt };
        for (let i = 0; i < store.length; ++i) {
          const full = store.key(i);
          if (typeof full !== 'string' || !full.startsWith(prefix) || full === hintKey) continue;
          const key = full.slice(prefix.length);
          if (!canonical(key)) return { status: status.corrupt };
          if (greater(key, latest)) latest = key;
        }
        return { status: status.ok, key: latest };
      } catch (error) { return failure(error); }
    }
    function read(key) {
      if (!canonical(key)) return { status: status.invalid };
      try {
        const value = source().getItem(prefix + key);
        if (value === null) return { status: status.missing };
        if (typeof value !== 'string' || !value.length || value.length > 5464 || !/^(?:[A-Za-z0-9+/]{4})*(?:[A-Za-z0-9+/]{2}==|[A-Za-z0-9+/]{3}=)?$/.test(value)) return { status: status.corrupt };
        let raw;
        try { raw = scope.atob(value); } catch (_) { return { status: status.corrupt }; }
        if (!raw.length || raw.length > 4096 || scope.btoa(raw) !== value) return { status: status.corrupt };
        return { status: status.ok, bytes: Uint8Array.from(raw, c => c.charCodeAt(0)) };
      } catch (error) { return failure(error); }
    }
    function reserve(key) {
      if (!canonical(key)) return { status: status.invalid };
      if (!canWrite()) return { status: status.unsupported };
      const prior = highWater();
      if (prior.status !== status.ok) return prior;
      if (!greater(key, prior.key)) return { status: status.exists };
      try {
        const store = source();
        store.setItem(hintKey, key);
        return { status: store.getItem(hintKey) === key ? status.ok : status.corrupt };
      } catch (error) { return failure(error); }
    }
    function writeNew(key, bytes) {
      if (!canonical(key) || !(bytes instanceof Uint8Array) || !bytes.length || bytes.length > 4096) return { status: status.invalid };
      if (!canWrite()) return { status: status.unsupported };
      try {
        const store = source();
        if (store.getItem(prefix + key) !== null) return { status: status.exists };
        const reserved = store.getItem(hintKey);
        if (!canonical(reserved) || greater(key, reserved)) return { status: status.invalid };
        let raw = '';
        for (let i = 0; i < bytes.length; ++i) raw += String.fromCharCode(bytes[i]);
        const encoded = scope.btoa(raw);
        store.setItem(prefix + key, encoded);
        return { status: store.getItem(prefix + key) === encoded ? status.ok : status.corrupt };
      } catch (error) { return failure(error); }
    }
    return { highWater, read, reserve, writeNew };
  }
  scope.createEarthwildArchiveStorage = createEarthwildArchiveStorage;
  // This runs only after explicit confirmation, or to finish an interrupted reset.
  const resetMarker='earthwild-reset-pending';
  scope.resetEarthwildStorage = function(storage) {
    try {
      const store=storage||scope.localStorage;
      store.setItem(resetMarker,'1');
      if(store.getItem(resetMarker)!=='1')return false;
      const keys=[];
      for(let i=0;i<store.length;++i){const key=store.key(i);if(key&&key.startsWith('earthwild-')&&key!==resetMarker)keys.push(key);}
      for(const key of keys)store.removeItem(key);
      store.removeItem(resetMarker);return true;
    } catch (_) { return false; }
  };
  const writer = scope.EarthwildArchiveWriter = {
    allowed: false,
    reason: 'This page is read-only until safe saving is available.'
  };
  scope.EarthwildArchiveBlobs = createEarthwildArchiveStorage(undefined, () => writer.allowed);
  // preRun holds main() until the exclusive lock decision is known. A missing
  // API, denied lock or failure preserves the saved banks in a read-only view.
  if (typeof Module !== 'undefined') {
    Module['preRun'] = Module['preRun'] || [];
    Module['preRun'].push(function () {
      const dependency = 'earthwild-v3-exclusive-writer';
      addRunDependency(dependency);
      let settled = false;
      const finish = (allowed, reason) => {
        if (settled) return false;
        if(allowed){
          try{if(scope.localStorage.getItem(resetMarker)==='1'&&!scope.resetEarthwildStorage()){allowed=false;reason='Reset interrupted. Reload to finish resetting.';}}
          catch(_){allowed=false;reason='Saved data is unavailable.';}
        }
        settled = true;writer.allowed = allowed;writer.reason = reason;
        removeRunDependency(dependency);return true;
      };
      if (!scope.navigator || !scope.navigator.locks || typeof scope.navigator.locks.request !== 'function') {
        finish(false, 'This browser cannot lock the save safely. Your game is preserved read-only. Use a browser with Web Locks.');
        return;
      }
      const timeout = scope.setTimeout(() => finish(false, 'Safe saving could not start. Your game is preserved; reload to try again.'), 5000);
      try {
        Promise.resolve(scope.navigator.locks.request('earthwild-current-game-v3-writer', {mode:'exclusive',ifAvailable:true}, lock => {
          scope.clearTimeout(timeout);
          if (!lock) {finish(false, 'Earthwild is already open in another tab. Close that tab, then reload here to play.');return;}
          if (settled) return;
          return new Promise(resolve => {
            scope.addEventListener('pagehide', () => {
              writer.allowed=false;writer.reason='Reload this page to resume safe saving.';resolve();
            }, {once:true});
            finish(true, '');
          });
        })).catch(() => {
          scope.clearTimeout(timeout);
          writer.allowed=false;
          finish(false, 'Safe saving is unavailable. Your previous game is preserved read-only.');
        });
      } catch (_) {
        scope.clearTimeout(timeout);
        finish(false, 'Safe saving is unavailable. Your previous game is preserved read-only.');
      }
    });
  }
})(globalThis);
