/**
 * Foreground-only, approximate step detection for the browser prototype.
 * This does not read Apple Health, Health Connect, GPS, or background steps.
 * Motion access must be requested by calling start() directly from a user tap.
 */
export class StepDetector {
  constructor({ threshold = 1.35, resetThreshold = 0.15, minimumInterval = 330 } = {}) {
    this.threshold = threshold;
    this.resetThreshold = resetThreshold;
    this.minimumInterval = minimumInterval;
    this.reset();
  }

  reset() {
    this.baseline = null;
    this.lastTimestamp = null;
    this.startedAt = null;
    this.lastStepAt = -Infinity;
    this.armed = true;
  }

  push(sample = {}) {
    if (sample === null || typeof sample !== 'object') return 0;
    const { x, y, z, timestamp } = sample;
    if (![x, y, z, timestamp].every(Number.isFinite) || timestamp < 0) return 0;
    const magnitude = Math.hypot(x, y, z);
    // Reject absent/implausible sensor values rather than manufacture movement.
    if (magnitude < 2 || magnitude > 35) return 0;
    if (this.lastTimestamp !== null && timestamp <= this.lastTimestamp) return 0;
    if (this.lastTimestamp === null || timestamp - this.lastTimestamp > 2000) {
      this.baseline = magnitude;
      this.startedAt = timestamp;
      this.lastTimestamp = timestamp;
      this.armed = true;
      return 0;
    }

    const elapsed = timestamp - this.lastTimestamp;
    this.lastTimestamp = timestamp;
    // Magnitude removes orientation; this low-pass baseline estimates gravity.
    const alpha = 1 - Math.exp(-elapsed / 700);
    this.baseline += alpha * (magnitude - this.baseline);
    const pulse = magnitude - this.baseline;
    if (pulse <= this.resetThreshold) this.armed = true;
    if (timestamp - this.startedAt < 300) return 0;
    if (pulse >= this.threshold && this.armed) {
      this.armed = false;
      if (timestamp - this.lastStepAt >= this.minimumInterval) {
        this.lastStepAt = timestamp;
        return 1;
      }
    }
    return 0;
  }
}

export class StepTracker {
  constructor({ onSteps = () => {}, onStatus = () => {} } = {}) {
    this.onSteps = onSteps;
    this.onStatus = onStatus;
    this.detector = new StepDetector();
    this.active = false;
    this.status = 'stopped';
    this._generation = 0;
    this._sensorSeen = false;
    this._motionListener = event => this._onMotion(event);
    this._visibilityListener = () => {
      if (typeof document !== 'undefined' && document.visibilityState !== 'visible') {
        this._end('paused', 'Walking estimate paused while the screen is hidden. Tap Start walking to resume.');
      }
    };
    this._pageHideListener = () => this._end('paused', 'Walking estimate paused. Tap Start walking to resume.');
    this._watchdog = null;
    this._lastSensorAt = 0;
  }

  _report(status, message) {
    this.status = status;
    this.onStatus({ active: this.active, status, message });
  }

  _detach() {
    if (typeof window !== 'undefined') {
      window.removeEventListener('devicemotion', this._motionListener);
      window.removeEventListener('pagehide', this._pageHideListener);
    }
    if (typeof document !== 'undefined') {
      document.removeEventListener('visibilitychange', this._visibilityListener);
    }
    if (this._watchdog !== null) clearTimeout(this._watchdog);
    this._watchdog = null;
    this.active = false;
    this.detector.reset();
  }

  _end(status, message) {
    this._generation += 1;
    this._detach();
    this._report(status, message);
  }

  async start() {
    // Do not await anything before requestPermission: iOS needs the tap activation.
    const generation = ++this._generation;
    this._detach();
    this._sensorSeen = false;
    if (typeof window === 'undefined' || typeof document === 'undefined' ||
        window.isSecureContext !== true || typeof window.DeviceMotionEvent === 'undefined') {
      this._report('unsupported', 'Motion estimates are unavailable here. Use Demo walk, or open the game in a phone browser over HTTPS.');
      return false;
    }
    if (document.visibilityState !== 'visible') {
      this._report('paused', 'Keep the game visible, then tap Start walking.');
      return false;
    }

    try {
      const motionAPI = window.DeviceMotionEvent;
      if (typeof motionAPI.requestPermission === 'function') {
        const permission = await motionAPI.requestPermission();
        if (generation !== this._generation) return false;
        if (permission !== 'granted') {
          this._report('denied', 'Motion access was not granted. Demo walk remains available.');
          return false;
        }
      }
      if (generation !== this._generation) return false;
      if (document.visibilityState !== 'visible') {
        this._report('paused', 'Walking estimate paused. Return to the game and tap Start walking.');
        return false;
      }
      this.active = true;
      this._lastSensorAt = Date.now();
      window.addEventListener('devicemotion', this._motionListener, { passive: true });
      window.addEventListener('pagehide', this._pageHideListener);
      document.addEventListener('visibilitychange', this._visibilityListener);
      this._report('waiting', 'Waiting for motion data. Keep this screen open; these are approximate steps.');
      this._checkSensor(generation);
      return true;
    } catch (error) {
      if (generation !== this._generation) return false;
      this._detach();
      const denied = error?.name === 'NotAllowedError' || error?.name === 'SecurityError';
      this._report(denied ? 'denied' : 'unsupported', denied
        ? 'Motion access is blocked in this browser. Open the game directly or use Demo walk.'
        : 'This browser could not start motion estimates. Demo walk remains available.');
      return false;
    }
  }

  _checkSensor(generation) {
    this._watchdog = setTimeout(() => {
      if (!this.active || generation !== this._generation) return;
      if (Date.now() - this._lastSensorAt >= 7000) {
        this._end('unsupported', 'No usable motion data arrived. Try opening the game directly in Safari or Chrome, or use Demo walk.');
        return;
      }
      this._checkSensor(generation);
    }, 7500);
  }

  _onMotion(event) {
    if (!this.active || document.visibilityState !== 'visible') return;
    const value = event.accelerationIncludingGravity;
    if (!value || ![value.x, value.y, value.z].every(Number.isFinite)) return;
    const magnitude = Math.hypot(value.x, value.y, value.z);
    if (magnitude < 2 || magnitude > 35) return;
    this._lastSensorAt = Date.now();
    if (!this._sensorSeen) {
      this._sensorSeen = true;
      this._report('tracking', 'Estimating steps while this screen is open. Counts may differ from your phone’s Health app.');
    }
    const timestamp = Number.isFinite(event.timeStamp) ? event.timeStamp : performance.now();
    const steps = this.detector.push({ x: value.x, y: value.y, z: value.z, timestamp });
    if (steps) this.onSteps(steps);
  }

  stop() {
    this._end('stopped', 'Walking estimate stopped. Your saved steps are kept.');
  }
}
