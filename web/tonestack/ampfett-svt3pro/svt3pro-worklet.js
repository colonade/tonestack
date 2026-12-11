// AmpFett SVT-3PRO: Audio-Thread. Gerechnet wird im Rechen-Thread (svt3pro-render.js, WebAssembly-Kern der ganzen Schaltung);
// der Audio-Thread schickt jeden Eingangsblock dorthin und spielt das Ergebnis mit Vorlauf ab (Bypass mit Pegelangleich wie bei den anderen Seiten).
// Ohne Rechen-Thread (sehr alte Browser) rechnet der Audio-Thread selbst.
(() => {
  // WebAssembly-Kern (engine/wasm/svt3_wasm.cpp)
  class Svt3Wasm {
    constructor(instance, fs) { this.x = instance.exports; if (this.x._initialize) this.x._initialize(); this.fs = fs; this.ready = false; }
    f64(ptr, n) { return new Float64Array(this.x.memory.buffer, ptr, n); }
    // p = { s: {gain, bass, mid, treb, master, tgain} 0…1, freq 0…4 (220/450/800/1600/3000 Hz), bright, pad (−15 dB), uhi, ulo, eq (Grafik-EQ ein),
    //       geq: 9 Bänder 0…1 (0,5 = Raste), level 0…1, load (0 = 4 Ω, 1 = 8 Ω), midtp (Kennlinie MIDRANGE: 0 linear, 1 „30 %“), vin (V Spitze bei 0 dBFS), spk (8×10) }
    setTarget(p) { if (!p) return; const s = p.s || {}, t = this.f64(this.x.s3_target_buffer(), 26), num = (v, d) => Number.isFinite(+v) ? +v : d, u = (v, d) => Math.min(1, Math.max(0, num(v, d)));
      ['gain', 'bass', 'mid', 'treb', 'master', 'tgain'].forEach((k, i) => t[i] = u(s[k], k === 'tgain' ? 1 : 0.5));
      t[6] = Math.max(0, Math.min(4, Math.round(num(p.freq, 2)))); ['bright', 'pad', 'uhi', 'ulo', 'eq'].forEach((k, i) => t[7 + i] = p[k] ? 1 : 0);
      const g = Array.isArray(p.geq) ? p.geq : []; for (let i = 0; i < 9; i++) t[12 + i] = u(g[i], 0.5); t[21] = u(p.level, 0.5);
      t[22] = p.load === 1 ? 1 : 0; t[23] = p.midtp === 1 ? 1 : 0; t[24] = num(p.vin, 0.1) > 0 ? num(p.vin, 0.1) : 0.1; t[25] = p.spk ? 1 : 0;
      if (!this.ready) this.x.s3_init(this.fs);   // erster Aufruf: Aufbau mit Einschwingen der Schaltung (etwa 0,5 s Rechenzeit); Schalter wirken danach ohne Neuaufbau
      this.x.s3_set_target(); this.ready = true; }
    process(buf, n) { const b = new Float32Array(this.x.memory.buffer, this.x.s3_buffer(), n); b.set(buf.subarray(0, n)); this.x.s3_process(n); buf.set(new Float32Array(this.x.memory.buffer, this.x.s3_buffer(), n)); }
    takePeaks() { this.x.s3_take_peaks(); return Array.from(this.f64(this.x.s3_peaks_buffer(), 8)); }
  }
  const imports = { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } };
  const api = { Svt3Wasm, imports };
  if (typeof registerProcessor === 'function') {
    class Svt3Processor extends AudioWorkletProcessor {
      constructor(options) {
        super(); this.bypass = false; this.mix = 1; this.rep = 0; this.match = true; this.msDry = 0; this.msAmp = 0; this.gMatch = 1; this.avg = 1 / sampleRate; this.idle = 0;
        const init = options && options.processorOptions; this.last = init && init.params || null;
        if (init && 'bypass' in init) { this.bypass = !!init.bypass; this.mix = this.bypass ? 0 : 1; } if (init && 'match' in init) this.match = !!init.match;
        this.weng = null; this.mono = new Float32Array(128); this.dryb = new Float32Array(128);
        this.port.onmessage = e => { const m = e.data;
          if (m.link) { this.linkUp(m.link, m.prefill); return; }
          if (m.params) { this.last = m.params; this.idle = Math.round(0.5 * sampleRate); if (this.weng) this.weng.setTarget(m.params); }
          if ('bypass' in m) this.bypass = !!m.bypass; if ('match' in m) this.match = !!m.match;
          if (m.wasm) WebAssembly.instantiate(m.wasm, imports).then(r => { this.weng = new Svt3Wasm(r.instance || r, sampleRate); if (this.last) this.weng.setTarget(this.last); this.port.postMessage({ wasm: true }); })
            .catch(err => this.port.postMessage({ wasm: false, error: String(err) })); };
      }
      linkUp(port, prefill) {
        const RING = 1 << Math.max(16, Math.ceil(Math.log2(2.6 * sampleRate))); this.link = port; this.ringW = new Float32Array(RING); this.ringD = new Float32Array(RING); this.rmask = RING - 1;
        this.nS = 0; this.nR = 0; this.nP = 0; this.running = false; this.fade = 0; this.prefill = Math.max(256, Math.round(prefill || 0.06 * sampleRate)); this.pool = []; this.inc = Math.round(0.04 * sampleRate); this.xrun = false;
        port.onmessage = ev => { const b = ev.data; if (!(b instanceof Float32Array)) return; const w = this.ringW, m = this.rmask;
          for (let i = 0; i < b.length; i++) w[(this.nR + i) & m] = b[i]; this.nR += b.length; if (this.pool.length < 64) this.pool.push(b); };
      }
      processLinked(inp, out) {
        const len = out[0].length, m = this.rmask, D = this.ringD, W = this.ringW; let send = true;
        if (!inp || inp.length === 0) { if (this.idle > 0) { this.idle -= len; inp = null; } else send = false; } else this.idle = Math.round(0.5 * sampleRate);
        if (send && this.nS - this.nP + len <= m) { let b = this.pool.pop(); if (!b || b.length !== len) b = new Float32Array(len);
          for (let n = 0; n < len; n++) { let u = 0; if (inp) { for (let c = 0; c < inp.length; c++) u += inp[c][n]; u /= inp.length; } b[n] = u; D[(this.nS + n) & m] = u; }
          this.nS += len; this.link.postMessage(b, [b.buffer]); }
        const avail = this.nR - this.nP;
        if (!this.running && avail > 0 && (avail >= (this.xrun ? this.inc : this.prefill) || (!send && this.nS === this.nR))) { this.running = true; this.xrun = false; }
        if (!this.running) { for (const ch of out) ch.fill(0); return true; }
        const k = Math.min(len, avail), target = this.bypass ? 0 : 1, step = 1 / (0.02 * sampleRate), fstep = 1 / (0.005 * sampleRate);
        if (k < len && send && this.nS - this.nR > 0) { this.prefill = Math.min(Math.round(0.5 * sampleRate), this.prefill + this.inc); this.xrun = true; this.port.postMessage({ xrun: this.prefill / sampleRate }); }
        let mix = this.mix, md = this.msDry, ma = this.msAmp; const kk = this.avg, gd = this.match ? this.gMatch : 1; let f = this.fade; const fo = k < len ? Math.max(0, k - 32) : len;
        for (let n = 0; n < len; n++) { let y = 0, u = 0;
          if (n < k) { const i = (this.nP + n) & m; y = W[i]; u = D[i]; f = n >= fo ? Math.min(f, (k - n) / 32) : Math.min(1, f + fstep); } else f = 0;
          md += kk * (u * u - md); ma += kk * (y * y - ma);
          if (mix < target) mix = Math.min(target, mix + step); else if (mix > target) mix = Math.max(target, mix - step);
          const o = f * (mix * y + (1 - mix) * gd * u); for (let c = 0; c < out.length; c++) out[c][n] = o; }
        this.nP += k; this.fade = f; this.mix = mix; this.msDry = md; this.msAmp = ma; if (!this.bypass && md > 1e-8 && ma > 1e-8) this.gMatch = Math.min(100, Math.max(0.01, Math.sqrt(ma / md)));
        if (k < len) this.running = false; return true;
      }
      process(inputs, outputs) {
        if (this.link) return this.processLinked(inputs[0], outputs[0]);
        const out = outputs[0], inp = inputs[0], len = out[0].length;
        if (!this.weng || !this.weng.ready || ((!inp || !inp.length) && this.idle <= 0)) { for (const ch of out) ch.fill(0); return true; }
        if (!inp || !inp.length) this.idle -= len; else this.idle = Math.round(0.5 * sampleRate);
        if (this.mono.length < len) { this.mono = new Float32Array(len); this.dryb = new Float32Array(len); }
        const mo = this.mono, dry = this.dryb; for (let n = 0; n < len; n++) { let u = 0; if (inp && inp.length) { for (let c = 0; c < inp.length; c++) u += inp[c][n]; u /= inp.length; } mo[n] = u; dry[n] = u; }
        this.weng.process(mo, len); let mix = this.mix, md = this.msDry, ma = this.msAmp; const k = this.avg, gd = this.match ? this.gMatch : 1, target = this.bypass ? 0 : 1, step = 1 / (0.02 * sampleRate);
        for (let n = 0; n < len; n++) { md += k * (dry[n] * dry[n] - md); ma += k * (mo[n] * mo[n] - ma); if (mix < target) mix = Math.min(target, mix + step); else if (mix > target) mix = Math.max(target, mix - step);
          const o = mix * mo[n] + (1 - mix) * gd * dry[n]; for (let c = 0; c < out.length; c++) out[c][n] = o; }
        this.mix = mix; this.msDry = md; this.msAmp = ma; if (!this.bypass && md > 1e-8 && ma > 1e-8) this.gMatch = Math.min(100, Math.max(0.01, Math.sqrt(ma / md)));
        if ((this.rep += len) >= sampleRate / 10) { this.rep = 0; this.port.postMessage({ peaks: this.weng.takePeaks() }); } return true;
      }
    }
    registerProcessor('svt3pro-amp', Svt3Processor);
  } else if (typeof module !== 'undefined') module.exports = api;
  else globalThis.SVT3DSP = api;
})();
