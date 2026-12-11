// AmpFett 76: Audio-Thread. Gerechnet wird im Rechen-Thread (u76-render.js, WebAssembly-Kern der ganzen Schaltung);
// der Audio-Thread schickt jeden Eingangsblock dorthin und spielt das Ergebnis mit Vorlauf ab (Bypass mit Pegelangleich wie bei den anderen Seiten).
// Ohne Rechen-Thread (sehr alte Browser) rechnet der Audio-Thread selbst.
(() => {
  // WebAssembly-Kern (engine/wasm/u76_wasm.cpp)
  class U76Wasm {
    constructor(instance, fs) { this.x = instance.exports; if (this.x._initialize) this.x._initialize(); this.fs = fs; this.ready = false; this.plotKey = null; }
    f64(ptr, n) { return new Float64Array(this.x.memory.buffer, ptr, n); }
    // p wie die Plugin-Parameter: input, output (0…10), attack (0 = OFF, 1 … 7), release (1 … 7), ratio (0 = 4:1, 1 = 8:1, 2 = 12:1, 3 = 20:1, 4 = alle Tasten,
    //   5 = stufenlos), rvar (4 … 20), dry (0…10), hpf (bool), hpfF (20 … 600 Hz), stack (bool), thru, att2, rel2, out2, taper (0 log 15 %, 1 log 10 %, 2 linear), vin (V Spitze bei 0 dBFS)
    write(p) { const t = this.f64(this.x.u7_target_buffer(), 16), num = (v, lo, hi, d) => Number.isFinite(+v) ? Math.min(hi, Math.max(lo, +v)) : d;
      t[0] = num(p.input, 0, 10, 5); t[1] = num(p.output, 0, 10, 5); t[2] = num(p.attack, 0, 7, 4); t[3] = num(p.release, 1, 7, 4); t[4] = Math.round(num(p.ratio, 0, 5, 0)); t[5] = num(p.rvar, 4, 20, 8);
      t[6] = num(p.dry, 0, 10, 0); t[7] = p.hpf ? 1 : 0; t[8] = num(p.hpfF, 20, 600, 100); t[9] = p.stack ? 1 : 0; t[10] = num(p.thru, 0, 10, 5); t[11] = num(p.att2, 0, 7, 4); t[12] = num(p.rel2, 1, 7, 4); t[13] = num(p.out2, 0, 10, 5);
      t[14] = [1, 2].includes(p.taper) ? p.taper : 0; t[15] = num(p.vin, 1e-3, 30, 0.3); return t; }
    setTarget(p) { if (!p) return; this.write(p);
      if (!this.ready) { this.x.u7_init(this.fs); this.ready = true; }   // einmal: die Schaltung schwingt ein (ein bis drei Sekunden Rechenzeit)
      this.x.u7_set_target(); }
    process(buf, n) { const b = new Float32Array(this.x.memory.buffer, this.x.u7_buffer(), n); b.set(buf.subarray(0, n)); this.x.u7_process(n); buf.set(new Float32Array(this.x.memory.buffer, this.x.u7_buffer(), n)); }
    // 0/1 Gain Reduction Stufe 1/2 (dB), 2 Ausgang Spitze (V), 3 Ausgang effektiv (V), 4 Volt bei 0 dBFS, 5 zweite Stufe aktiv
    takePeaks() { this.x.u7_take_peaks(); return Array.from(this.f64(this.x.u7_peaks_buffer(), 6)); }
    // Kennlinie (eigene Instanz im Kern): levels in dBFS aufsteigend → { out: dBFS je Pegel, gr: [Stufe 1, Stufe 2] beim letzten Pegel }.
    // Schwingt neu ein, wenn sich eine Schalterstellung geändert hat (gut eine Sekunde Rechenzeit).
    plot(p, levels) { const t = this.write(p), n = Math.min(62, levels.length);
      const key = [t[4], t[4] === 5 ? t[5] : 0, t[7], t[2] < 0.5 ? 1 : 0, t[11] < 0.5 ? 1 : 0, t[14]].join('|');
      if (key !== this.plotKey) { this.x.u7_plot_init(16000); this.plotKey = key; }
      this.f64(this.x.u7_level_buffer(), n).set(levels.slice(0, n)); this.x.u7_plot(n); const r = Array.from(this.f64(this.x.u7_resp_buffer(), n + 2));
      return { out: r.slice(0, n), gr: r.slice(n, n + 2) }; }
  }
  const imports = { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } };
  const api = { U76Wasm, imports };
  if (typeof registerProcessor === 'function') {
    class U76Processor extends AudioWorkletProcessor {
      constructor(options) {
        super(); this.bypass = false; this.mix = 1; this.rep = 0; this.match = true; this.msDry = 0; this.msAmp = 0; this.gMatch = 1; this.avg = 1 / sampleRate; this.idle = 0;
        const init = options && options.processorOptions; this.last = init && init.params || null;
        if (init && 'bypass' in init) { this.bypass = !!init.bypass; this.mix = this.bypass ? 0 : 1; } if (init && 'match' in init) this.match = !!init.match;
        this.weng = null; this.mono = new Float32Array(128); this.dryb = new Float32Array(128);
        this.port.onmessage = e => { const m = e.data;
          if (m.link) { this.linkUp(m.link, m.prefill); return; }
          if (m.params) { this.last = m.params; this.idle = Math.round(0.5 * sampleRate); if (this.weng) this.weng.setTarget(m.params); }
          if ('bypass' in m) this.bypass = !!m.bypass; if ('match' in m) this.match = !!m.match;
          if (m.wasm) WebAssembly.instantiate(m.wasm, imports).then(r => { this.weng = new U76Wasm(r.instance || r, sampleRate); if (this.last) this.weng.setTarget(this.last); this.port.postMessage({ wasm: true }); })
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
    registerProcessor('ampfett76', U76Processor);
  } else if (typeof module !== 'undefined') module.exports = api;
  else globalThis.U76DSP = api;
})();
