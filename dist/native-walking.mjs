// Native iPhone step history is available only inside the installed Hearthwild app.
// The callback MUST return true only after the game has durably saved its credit.
export function isNativeWalkingAvailable() {
  return typeof window !== 'undefined' &&
    window.HearthwildNative?.platform === 'ios' &&
    window.HearthwildNative?.walking === true &&
    typeof window.webkit?.messageHandlers?.hearthWalking?.postMessage === 'function';
}

export class NativeWalking {
  constructor({ onCredit = async () => false, onStatus = () => {}, timeoutMs = 35000 } = {}) {
    this.onCredit = onCredit;
    this.onStatus = onStatus;
    this.timeoutMs = timeoutMs;
    this.requests = new Map();
    this.sequence = 0;
    this.destroyed = false;
    this.queue = Promise.resolve();
    this.handled = new Set();
    this._listener = event => this._receive(event.detail);
    if (typeof window !== 'undefined') window.addEventListener('hearthwild:native-walking', this._listener);
  }

  _request(action, extra = {}) {
    if (this.destroyed) return Promise.reject(new Error('Native walking has closed.'));
    if (!isNativeWalkingAvailable()) {
      return Promise.reject(new Error('Screen-off walking needs the installed Hearthwild iPhone app. Safari can use its foreground estimate.'));
    }
    const requestId = 'hwreq-' + Date.now() + '-' + (++this.sequence);
    return new Promise((resolve, reject) => {
      const timer = setTimeout(() => {
        this.requests.delete(requestId);
        reject(new Error('The iPhone did not reply. Open Hearthwild and try syncing again.'));
      }, this.timeoutMs);
      this.requests.set(requestId, { resolve, reject, timer });
      try { window.webkit.messageHandlers.hearthWalking.postMessage({ requestId, action, ...extra }); }
      catch (error) {
        clearTimeout(timer);
        this.requests.delete(requestId);
        reject(error);
      }
    });
  }

  _receive(payload) {
    if (this.destroyed || !payload || typeof payload !== 'object') return;
    const request = payload.requestId ? this.requests.get(payload.requestId) : null;
    if (request) {
      clearTimeout(request.timer);
      this.requests.delete(payload.requestId);
      if (payload.error) request.reject(new Error(String(payload.error)));
      else request.resolve(payload);
    }
    try { this.onStatus(payload); } catch { /* Status rendering cannot consume a credit. */ }
    if (payload.credit && this._validCredit(payload.credit)) {
      const credit = { ...payload.credit };
      this.queue = this.queue.then(async () => {
        if (this.destroyed) return;
        if (!this.handled.has(credit.receiptId)) {
          let saved = false;
          try { saved = (await this.onCredit(credit)) === true; } catch { saved = false; }
          if (!saved || this.destroyed) {
            this.onStatus({ status:'unsaved', message:'Walking credit is waiting. Save your adventure, then sync again.' });
            return;
          }
          this.handled.add(credit.receiptId);
        }
        try { await this.ack(credit.receiptId); }
        catch (error) {
          this.onStatus({ status:'pending', message:'Steps are saved; the iPhone will retry their receipt on the next sync.', error:String(error.message || error) });
        }
      }).catch(error => {
        try { this.onStatus({ status:'error', error:String(error.message || error) }); } catch {}
      });
    }
  }

  _validCredit(credit) {
    return credit && typeof credit.receiptId === 'string' && /^[A-Za-z0-9:_-]{6,100}$/.test(credit.receiptId) &&
      typeof credit.installationId === 'string' && /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i.test(credit.installationId) &&
      Number.isSafeInteger(credit.steps) && credit.steps > 0 && credit.steps <= 2000000 &&
      Number.isSafeInteger(credit.totalSteps) && credit.totalSteps >= credit.steps &&
      Number.isSafeInteger(credit.start) && credit.start >= 0 &&
      Number.isSafeInteger(credit.end) && credit.end >= credit.start;
  }

  status() { return this._request('status'); }
  enable() { return this._request('enable'); }
  sync() { return this._request('sync'); }
  ack(receiptId) { return this._request('ack', { receiptId }); }

  destroy() {
    if (this.destroyed) return;
    this.destroyed = true;
    if (typeof window !== 'undefined') window.removeEventListener('hearthwild:native-walking', this._listener);
    for (const request of this.requests.values()) {
      clearTimeout(request.timer);
      request.reject(new Error('Native walking has closed.'));
    }
    this.requests.clear();
  }
}
