// Mothers Drummer: Audio-Thread. Der Kern (WebAssembly, engine/wasm/mothers_wasm.cpp) erzeugt den Klang selbst; gerechnet wird hier im Audio-Thread
// (etwa 4 % eines Kerns nativ). Nachrichten von der Seite: { wasm: ArrayBuffer }, { params: [...] } (Werte wie im Plugin, engine/src/mothers_params.hpp),
// { press: 2 | 4 } (TRIGGER, ADVANCE). An die Seite: { wasm: true|false }, { live: [Schritt, Lauf, Trigger, VCO EG, VCF EG, VCA EG] } etwa 25-mal je Sekunde.
(() => {
  class MdWasm {
    constructor(instance, fs) { this.x = instance.exports; if (this.x._initialize) this.x._initialize(); this.fs = fs; this.ready = false; this.n = this.x.md_count(); }
    setTarget(p) { if (!p || !p.length) return; this.x.md_defaults(); const t = new Float64Array(this.x.memory.buffer, this.x.md_target_buffer(), 64);
      for (let i = 0; i < Math.min(p.length, this.n); i++) if (Number.isFinite(+p[i])) t[i] = +p[i];
      if (!this.ready) { this.x.md_init(this.fs); this.ready = true; } else this.x.md_set_target(); }
    press(b) { if (this.ready) this.x.md_press(b | 0); }
    // out: Float32Array, n Abtastwerte
    process(out, n) { for (let o = 0; o < n; o += 8192) { const k = Math.min(8192, n - o); this.x.md_process(k); out.set(new Float32Array(this.x.memory.buffer, this.x.md_buffer(), k), o); } }
    live() { this.x.md_take_live(); return Array.from(new Float64Array(this.x.memory.buffer, this.x.md_live_buffer(), 6)); }
    info(i) { this.x.md_param(i); const a = new Float64Array(this.x.memory.buffer, this.x.md_info_buffer(), 4); return { lo: a[0], hi: a[1], def: a[2], kind: a[3] }; }
    meaning(i, v) { this.x.md_meaning(i, v); const b = new Uint8Array(this.x.memory.buffer, this.x.md_text_buffer(), 96); let e = 0; while (e < 96 && b[e]) e++; let s = ''; for (let k = 0; k < e; k++) s += String.fromCharCode(b[k]); return s; }
  }
  const imports = { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } };
  const api = { MdWasm, imports };
  if (typeof registerProcessor === 'function') {
    class MdProcessor extends AudioWorkletProcessor {
      constructor(options) {
        super(); const init = options && options.processorOptions; this.last = init && init.params || null; this.weng = null; this.buf = new Float32Array(128); this.t = 0;
        this.port.onmessage = e => { const m = e.data;
          if (m.params) { this.last = m.params; if (this.weng) this.weng.setTarget(m.params); }
          if (m.press && this.weng) this.weng.press(m.press);
          if (m.wasm) WebAssembly.instantiate(m.wasm, imports).then(r => { this.weng = new MdWasm(r.instance || r, sampleRate); if (this.last) this.weng.setTarget(this.last); this.port.postMessage({ wasm: true }); })
            .catch(err => this.port.postMessage({ wasm: false, error: String(err) })); };
      }
      process(inputs, outputs) {
        const out = outputs[0], len = out[0].length; if (!this.weng || !this.weng.ready) { for (const ch of out) ch.fill(0); return true; }
        if (this.buf.length < len) this.buf = new Float32Array(len); const b = this.buf.subarray(0, len); this.weng.process(b, len); for (const ch of out) ch.set(b);
        this.t += len; if (this.t >= 0.04 * sampleRate) { this.t = 0; this.port.postMessage({ live: this.weng.live() }); }
        return true;
      }
    }
    registerProcessor('mothers', MdProcessor);
  } else if (typeof module !== 'undefined') module.exports = api;
  else globalThis.MDDSP = api;
})();
