// FakeEi MFC42: Audio-Thread (stereo). Gerechnet wird im Rechen-Thread (fakeei-render.js, WebAssembly-Kern engine/wasm/fakeei_wasm.cpp);
// der Audio-Thread schickt jeden Eingangsblock (L und R abwechselnd) dorthin und spielt das Ergebnis mit Vorlauf ab (Bypass mit Pegelangleich wie bei den anderen Seiten).
// Ohne Rechen-Thread (sehr alte Browser) rechnet der Audio-Thread selbst. Der Kern hat 64 Abtastwerte Laufzeit (Überabtastfilter): das trockene Signal wird für den
// Bypass um dieselbe Zeit verzögert.
(() => {
  class FeWasm {
    constructor(instance, fs) { this.x = instance.exports; if (this.x._initialize) this.x._initialize(); this.fs = fs; this.ready = false; this.lat = this.x.fe_latency(); }
    // p: Parameterwerte wie im Plugin (Feld, Nummern aus engine/src/fakeei_params.hpp)
    setTarget(p) { if (!p || !p.length) return; this.x.fe_defaults(); const t = new Float64Array(this.x.memory.buffer, this.x.fe_target_buffer(), 64);
      for (let i = 0; i < Math.min(p.length, 64); i++) if (Number.isFinite(+p[i])) t[i] = +p[i];
      if (!this.ready) { this.x.fe_init(this.fs); this.ready = true; } else this.x.fe_set_target(); }
    // l, r: Float32Array, n Abtastwerte, werden ersetzt
    process(l, r, n) { for (let o = 0; o < n; o += 8192) { const k = Math.min(8192, n - o), bl = new Float32Array(this.x.memory.buffer, this.x.fe_buffer_l(), k), br = new Float32Array(this.x.memory.buffer, this.x.fe_buffer_r(), k);
        bl.set(l.subarray(o, o + k)); br.set(r.subarray(o, o + k)); this.x.fe_process(k);
        l.set(new Float32Array(this.x.memory.buffer, this.x.fe_buffer_l(), k), o); r.set(new Float32Array(this.x.memory.buffer, this.x.fe_buffer_r(), k), o); } }
    // [Filterzellen, Ausgang, Tempo, Modulation, Taktphase, Rate]
    peaks() { this.x.fe_take_peaks(); const a = new Float64Array(this.x.memory.buffer, this.x.fe_peaks_buffer(), 3), b = new Float64Array(this.x.memory.buffer, this.x.fe_live_buffer(), 4); return [a[0], a[1], b[0], b[1], b[2], b[3], a[2]]; }
  }
  const imports = { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } };
  const api = { FeWasm, imports };
  if (typeof registerProcessor === 'function') {
    class FeProcessor extends AudioWorkletProcessor {
      constructor(options) {
        super(); this.bypass = false; this.mix = 1; this.match = true; this.msDry = 0; this.msAmp = 0; this.gMatch = 1; this.avg = 1 / sampleRate; this.idle = 0; this.pkT = 0;
        const init = options && options.processorOptions; this.last = init && init.params || null;
        if (init && 'bypass' in init) { this.bypass = !!init.bypass; this.mix = this.bypass ? 0 : 1; } if (init && 'match' in init) this.match = !!init.match;
        this.weng = null; this.bl = new Float32Array(128); this.br = new Float32Array(128); this.dl = new Float32Array(128 + 64); this.dr = new Float32Array(128 + 64); this.dw = 0;
        this.port.onmessage = e => { const m = e.data;
          if (m.link) { this.linkUp(m.link, m.prefill, m.lat || 0); return; }
          if (m.params) { this.last = m.params; this.idle = Math.round(1.0 * sampleRate); if (this.weng) this.weng.setTarget(m.params); }
          if ('bypass' in m) this.bypass = !!m.bypass; if ('match' in m) this.match = !!m.match;
          if (m.wasm) WebAssembly.instantiate(m.wasm, imports).then(r => { this.weng = new FeWasm(r.instance || r, sampleRate); if (this.last) this.weng.setTarget(this.last); this.port.postMessage({ wasm: true }); })
            .catch(err => this.port.postMessage({ wasm: false, error: String(err) })); };
      }
      linkUp(port, prefill, lat) {
        const RING = 1 << Math.max(17, Math.ceil(Math.log2(2.6 * sampleRate))); this.link = port; this.ringW = new Float32Array(RING); this.ringD = new Float32Array(RING); this.rmask = RING - 1; this.lat2 = 2 * lat;
        this.nS = 0; this.nR = 0; this.nP = 0; this.running = false; this.fade = 0; this.prefill = Math.max(256, Math.round(prefill || 0.06 * sampleRate)); this.pool = []; this.inc = Math.round(0.04 * sampleRate); this.xrun = false;
        port.onmessage = ev => { const b = ev.data; if (b && b.peaks) { this.port.postMessage({ peaks: b.peaks }); return; } if (!(b instanceof Float32Array)) return; const w = this.ringW, m = this.rmask;
          for (let i = 0; i < b.length; i++) w[(this.nR + i) & m] = b[i]; this.nR += b.length; if (this.pool.length < 64) this.pool.push(b); };
      }
      // Zähler in Werten (2 je Abtastwert, L und R abwechselnd)
      processLinked(inp, out) {
        const len = out[0].length, n2 = 2 * len, m = this.rmask, D = this.ringD, W = this.ringW; let send = true;
        if (!inp || inp.length === 0) { if (this.idle > 0) { this.idle -= len; inp = null; } else send = false; } else this.idle = Math.round(1.0 * sampleRate);
        if (send && this.nS - this.nP + n2 + this.lat2 <= m) { let b = this.pool.pop(); if (!b || b.length !== n2) b = new Float32Array(n2);
          const a0 = inp && inp[0], a1 = inp && (inp[1] || inp[0]);
          for (let n = 0; n < len; n++) { const l = a0 ? a0[n] : 0, r = a1 ? a1[n] : 0; b[2 * n] = l; b[2 * n + 1] = r; D[(this.nS + 2 * n + this.lat2) & m] = l; D[(this.nS + 2 * n + 1 + this.lat2) & m] = r; }
          this.nS += n2; this.link.postMessage(b, [b.buffer]); }
        const avail = this.nR - this.nP;
        if (!this.running && avail > 0 && (avail >= 2 * (this.xrun ? this.inc : this.prefill) || (!send && this.nS === this.nR))) { this.running = true; this.xrun = false; }
        if (!this.running) { for (const ch of out) ch.fill(0); return true; }
        const k = Math.min(len, avail >> 1), target = this.bypass ? 0 : 1, step = 1 / (0.02 * sampleRate), fstep = 1 / (0.005 * sampleRate);
        if (k < len && send && this.nS - this.nR > 0) { this.prefill = Math.min(Math.round(0.5 * sampleRate), this.prefill + this.inc); this.xrun = true; this.port.postMessage({ xrun: this.prefill / sampleRate }); }
        let mix = this.mix, md = this.msDry, ma = this.msAmp; const kk = this.avg, gd = this.match ? this.gMatch : 1; let f = this.fade; const fo = k < len ? Math.max(0, k - 32) : len;
        const oL = out[0], oR = out[1] || null;
        for (let n = 0; n < len; n++) { let yl = 0, yr = 0, ul = 0, ur = 0;
          if (n < k) { const i = (this.nP + 2 * n) & m; yl = W[i]; yr = W[(i + 1) & m]; ul = D[i]; ur = D[(i + 1) & m]; f = n >= fo ? Math.min(f, (k - n) / 32) : Math.min(1, f + fstep); } else f = 0;
          md += kk * (0.5 * (ul * ul + ur * ur) - md); ma += kk * (0.5 * (yl * yl + yr * yr) - ma);
          if (mix < target) mix = Math.min(target, mix + step); else if (mix > target) mix = Math.max(target, mix - step);
          const l = f * (mix * yl + (1 - mix) * gd * ul), r = f * (mix * yr + (1 - mix) * gd * ur);
          if (oR) { oL[n] = l; oR[n] = r; } else oL[n] = 0.5 * (l + r); }
        for (let c = 2; c < out.length; c++) out[c].fill(0);
        this.nP += 2 * k; this.fade = f; this.mix = mix; this.msDry = md; this.msAmp = ma; if (!this.bypass && md > 1e-8 && ma > 1e-8) this.gMatch = Math.min(100, Math.max(0.01, Math.sqrt(ma / md)));
        if (k < len) this.running = false; return true;
      }
      process(inputs, outputs) {
        if (this.link) return this.processLinked(inputs[0], outputs[0]);
        const out = outputs[0], inp = inputs[0], len = out[0].length;
        if (!this.weng || !this.weng.ready || ((!inp || !inp.length) && this.idle <= 0)) { for (const ch of out) ch.fill(0); return true; }
        if (!inp || !inp.length) this.idle -= len; else this.idle = Math.round(1.0 * sampleRate);
        if (this.bl.length < len) { this.bl = new Float32Array(len); this.br = new Float32Array(len); }
        const L = this.weng.lat; if (this.dl.length !== len + L) { this.dl = new Float32Array(len + L); this.dr = new Float32Array(len + L); }
        const bl = this.bl, br = this.br, a0 = inp && inp[0], a1 = inp && (inp[1] || inp[0]);
        // trockenes Signal um die Laufzeit des Kerns verzögert (für den Bypass)
        this.dl.copyWithin(0, len); this.dr.copyWithin(0, len);
        for (let n = 0; n < len; n++) { const l = a0 ? a0[n] : 0, r = a1 ? a1[n] : 0; bl[n] = l; br[n] = r; this.dl[L + n] = l; this.dr[L + n] = r; }
        this.weng.process(bl, br, len); let mix = this.mix, md = this.msDry, ma = this.msAmp; const k = this.avg, gd = this.match ? this.gMatch : 1, target = this.bypass ? 0 : 1, step = 1 / (0.02 * sampleRate);
        const oL = out[0], oR = out[1] || null;
        for (let n = 0; n < len; n++) { const ul = this.dl[n], ur = this.dr[n]; md += k * (0.5 * (ul * ul + ur * ur) - md); ma += k * (0.5 * (bl[n] * bl[n] + br[n] * br[n]) - ma);
          if (mix < target) mix = Math.min(target, mix + step); else if (mix > target) mix = Math.max(target, mix - step);
          const l = mix * bl[n] + (1 - mix) * gd * ul, r = mix * br[n] + (1 - mix) * gd * ur; if (oR) { oL[n] = l; oR[n] = r; } else oL[n] = 0.5 * (l + r); }
        for (let c = 2; c < out.length; c++) out[c].fill(0);
        this.mix = mix; this.msDry = md; this.msAmp = ma; if (!this.bypass && md > 1e-8 && ma > 1e-8) this.gMatch = Math.min(100, Math.max(0.01, Math.sqrt(ma / md)));
        this.pkT += len; if (this.pkT >= 0.08 * sampleRate) { this.pkT = 0; this.port.postMessage({ peaks: this.weng.peaks() }); }
        return true;
      }
    }
    registerProcessor('fakeei-mfc42', FeProcessor);
  } else if (typeof module !== 'undefined') module.exports = api;
  else globalThis.FEDSP = api;
})();
