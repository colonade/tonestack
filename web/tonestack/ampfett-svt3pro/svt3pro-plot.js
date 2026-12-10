// AmpFett SVT-3PRO: Frequenzgang in einem eigenen Faden (Kleinsignal im Arbeitspunkt; engine/wasm/svt3_wasm.cpp, s3_plot_init und s3_plot).
// Das Einschwingen nach einer Änderung von TUBE GAIN dauert etwa 0,3 s (auf Telefonen länger); hier hält es die Seite nicht an.
// Nachrichten: {type:'init', bin, t, tg} → {type:'ready'} oder {type:'error', msg}
//              {type:'curves', key, sets, tg, freqs} → {type:'curves', key, curves} (curves: je Eintrag von sets die dB-Werte zu freqs)
'use strict';
let x = null, tg = null;
const imports = { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } };
const f64 = (p, n) => new Float64Array(x.memory.buffer, p, n);   // nach jedem Aufruf neu anlegen: der Speicher kann wachsen
function settle(t, g) { f64(x.s3_target_buffer(), 26).set(t); x.s3_plot_init(16000); tg = g; }
self.onmessage = async e => {
  const m = e.data;
  if (m.type === 'init') {
    try { const r = await WebAssembly.instantiate(m.bin, imports); x = r.instance.exports; if (x._initialize) x._initialize(); settle(m.t, m.tg); self.postMessage({ type: 'ready' }); }
    catch (err) { self.postMessage({ type: 'error', msg: String((err && err.message) || err) }); }
    return; }
  if (m.type === 'curves') {
    if (!x) { self.postMessage({ type: 'curves', key: m.key, curves: null }); return; }
    if (m.tg !== tg) settle(m.sets[0], m.tg);   // TUBE GAIN geändert: im neuen Arbeitspunkt einschwingen
    const n = Math.min(512, m.freqs.length);
    const curves = m.sets.map(s => { f64(x.s3_target_buffer(), 26).set(s); f64(x.s3_freq_buffer(), n).set(m.freqs.slice(0, n)); x.s3_plot(n); return Array.from(f64(x.s3_resp_buffer(), n)); });
    self.postMessage({ type: 'curves', key: m.key, curves }); }
};
