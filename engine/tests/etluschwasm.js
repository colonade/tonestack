// Prüft den WebAssembly-Kern des Etlusch (build/etlusch-core.wasm) gegen den C++-Kern: gleicher Ablauf wie „etluschtest wav“ (dort beschrieben).
//   ./engine/build/etluschtest wav /tmp/et.f32 && node engine/tests/etluschwasm.js engine/build/etlusch-core.wasm /tmp/et.f32 "$(./engine/build/etluschtest plot)"
// Dazu der Frequenzgang (et_plot) in der Grundstellung mit festen Fotowiderständen bei 300 Hz und 3 kHz gegen respL (C++: etluschtest plot).
const fs = require('fs');
const [wasmPath, cppPath] = process.argv.slice(2);
const imports = { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } };
// Parameter wie wavP in etluschtest.cpp (Nummern aus etlusch_params.hpp)
const P = { AMP: 0, PER: 1, FB: 2, CX: 8, OUTS: 9, LEVEL: 10, QUAL: 12 };
(async () => {
  let bad = 0; const r = await WebAssembly.instantiate(fs.readFileSync(wasmPath), imports), x = r.instance.exports; if (x._initialize) x._initialize();
  const FS = 48000, N = 2 * FS, B = 128, tg = () => new Float64Array(x.memory.buffer, x.et_target_buffer(), 64);
  const set = ph => { x.et_defaults(); const t = tg(); t[P.AMP] = 8; t[P.PER] = ph ? 2 : 3; t[P.FB] = ph ? 9 : 4; t[P.QUAL] = ph; t[P.OUTS] = ph ? 2 : 1; t[P.CX] = ph ? 3 : 2; t[P.LEVEL] = 4; };
  set(0); let t0 = Date.now(); x.et_init(FS); const tInit = (Date.now() - t0) / 1000;
  const y = new Float32Array(2 * N); let ph = 0; t0 = Date.now();
  for (let p = 0; p < N; p += B) { if (p === FS) { set(1); x.et_set_target(); }
    const l = new Float32Array(x.memory.buffer, x.et_buffer_l(), B), rr = new Float32Array(x.memory.buffer, x.et_buffer_r(), B);
    for (let i = 0; i < B; i++) { const f = 60 * Math.pow(100, (p + i) / N); ph += 2 * Math.PI * f / FS; l[i] = Math.fround(0.4 * Math.sin(ph)); rr[i] = Math.fround(0.4 * Math.cos(ph)); }
    x.et_process(B); const l2 = new Float32Array(x.memory.buffer, x.et_buffer_l(), B), r2 = new Float32Array(x.memory.buffer, x.et_buffer_r(), B); for (let i = 0; i < B; i++) { y[2 * (p + i)] = l2[i]; y[2 * (p + i) + 1] = r2[i]; } }
  const tRun = (Date.now() - t0) / 1000;
  const cpp = new Float32Array(fs.readFileSync(cppPath).buffer.slice(0)); let e = 0, ref = 0;
  if (cpp.length !== 2 * N) { console.log(`Länge ${cpp.length} statt ${2 * N}`); bad++; }
  for (let i = 0; i < Math.min(2 * N, cpp.length); i++) { const d = y[i] - cpp[i]; e += d * d; ref += cpp[i] * cpp[i]; }
  const db = 10 * Math.log10(e / ref + 1e-300);
  console.log(`Einrichten ${tInit.toFixed(2)} s, 2 s Stereo in ${tRun.toFixed(2)} s (${(tRun / 2 * 100).toFixed(1)} % Echtzeit); WebAssembly gegen C++: ${db.toFixed(1)} dB (erwartet < −80)`);
  if (!(db < -80)) bad++;
  { x.et_defaults(); const lv = new Float64Array(x.memory.buffer, x.et_live_buffer(), 10); for (let k = 0; k < 8; k++) lv[1 + k] = 2000 + 100 * k;
    const fq = new Float64Array(x.memory.buffer, x.et_freq_buffer(), 2); fq[0] = 300; fq[1] = 3000; x.et_plot(2, 0, 0); const rs = new Float64Array(x.memory.buffer, x.et_resp_buffer(), 2);
    console.log(`Frequenzgang Grundstellung (Fotowiderstände 2 … 2,7 kΩ): 300 Hz ${rs[0].toFixed(4)} dB, 3 kHz ${rs[1].toFixed(4)} dB (C++ etluschtest plot: ${process.argv[4] || '?'})`);
    if (process.argv[4]) { const c = process.argv[4].split(',').map(Number); if (Math.abs(c[0] - rs[0]) > 1e-4 || Math.abs(c[1] - rs[1]) > 1e-4) bad++; } }
  console.log(`LFO bei OSC. PERIOD 5: ${x.et_lfo_hz(0.5).toFixed(4)} Hz`);
  console.log(bad ? 'FEHLER' : 'fertig'); process.exit(bad ? 1 : 0);
})();
