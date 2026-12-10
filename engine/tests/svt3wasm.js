// Prüft den WebAssembly-Kern des AmpFett SVT-3PRO (build/svt3pro-core.wasm) gegen den C++-Kern: gleicher Ablauf wie „svt3amp wav“ (dort beschrieben).
//   ./engine/build/svt3amp wav /tmp/cpp.f32 && node engine/tests/svt3wasm.js engine/build/svt3pro-core.wasm /tmp/cpp.f32
// Dazu die PEAK-LED (s3_take_peaks, Wert 5): GAIN 10, 70 mV Spitze bei 1 kHz (C++ svt3amp: 0,163), und der Frequenzgang (s3_plot_init, s3_plot):
// BASS 10 gegen 5 bei 50 Hz (C++: +12,5 dB, svt3test).
const fs = require('fs');
const [wasmPath, cppPath] = process.argv.slice(2);
const imports = { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } };
(async () => {
  let bad = 0; const r = await WebAssembly.instantiate(fs.readFileSync(wasmPath), imports), x = r.instance.exports; if (x._initialize) x._initialize();
  const FS = 48000, N = 3 * FS, B = 128, tg = () => new Float64Array(x.memory.buffer, x.s3_target_buffer(), 26);
  const set = o => { const t = tg(); t.fill(0); for (let i = 0; i < 6; i++) t[i] = 0.5; for (let i = 12; i < 22; i++) t[i] = 0.5; t[6] = 2; Object.entries(o).forEach(([k, v]) => t[+k] = v); };
  const base = { 5: 0.6, 7: 1, 11: 1, 12: 0.8, 18: 0.2, 24: 0.1 };
  set(base); let t0 = Date.now(); x.s3_init(FS); const tInit = (Date.now() - t0) / 1000; set({ ...base, 24: 0.3 }); x.s3_set_target();
  const y = new Float32Array(N); let ph = 0; t0 = Date.now();
  for (let p = 0; p < N; p += B) {
    if (p === FS) { set({ ...base, 24: 0.3, 6: 4, 11: 0 }); x.s3_set_target(); }
    if (p === 2 * FS) { set({ ...base, 24: 0.3, 6: 4, 11: 0, 0: 0.9, 22: 1 }); x.s3_set_target(); }
    const b = new Float32Array(x.memory.buffer, x.s3_buffer(), B);
    for (let i = 0; i < B; i++) { const f = 40 * Math.pow(100, (p + i) / N); ph += 2 * Math.PI * f / FS; b[i] = Math.fround(0.5 * Math.sin(ph)); }
    x.s3_process(B); y.set(new Float32Array(x.memory.buffer, x.s3_buffer(), B), p); }
  const tRun = (Date.now() - t0) / 1000;
  const cpp = new Float32Array(fs.readFileSync(cppPath).buffer.slice(0)); let e = 0, ref = 0;
  if (cpp.length !== N) { console.log(`Länge ${cpp.length} statt ${N}`); bad++; }
  for (let i = 0; i < Math.min(N, cpp.length); i++) { const d = y[i] - cpp[i]; e += d * d; ref += cpp[i] * cpp[i]; }
  const db = 10 * Math.log10(e / ref + 1e-300);
  console.log(`Einrichten ${tInit.toFixed(2)} s, 3 s Signal in ${tRun.toFixed(2)} s (${(tRun / 3 * 100).toFixed(1)} % Echtzeit); WebAssembly gegen C++: ${db.toFixed(1)} dB (erwartet < −80)`);
  if (!(db < -80)) bad++;   // Unterschiede der Mathematik-Bibliotheken (exp, log1p, pow) laufen durch Newton und die Röhren
  { set({ 0: 1, 5: 1, 24: 1 }); x.s3_set_target(); const pk = () => { x.s3_take_peaks(); return new Float64Array(x.memory.buffer, x.s3_peaks_buffer(), 8)[5]; };
    const run = (v, n) => { for (let p = 0; p < n; p += B) { const b = new Float32Array(x.memory.buffer, x.s3_buffer(), B); for (let i = 0; i < B; i++) b[i] = Math.fround(v * Math.sin(2 * Math.PI * 1000 * (p + i) / FS)); x.s3_process(B); } };
    run(0, FS); pk(); run(0.07, FS / 2); pk(); run(0.07, FS / 2); const led = pk(); run(0, FS / 2); pk(); run(0.04, FS / 2); pk(); run(0.04, FS / 2); const off = pk();
    console.log(`PEAK-LED GAIN 10, 1 kHz: 70 mV ${led.toFixed(3)} (C++ 0,163), 40 mV ${off.toFixed(3)} (aus)`); if (!(Math.abs(led - 0.163) < 0.01 && off === 0)) bad++; }
  set({}); x.s3_plot_init(16000); const fq = new Float64Array(x.memory.buffer, x.s3_freq_buffer(), 1); fq[0] = 50;
  x.s3_plot(1); const r5 = new Float64Array(x.memory.buffer, x.s3_resp_buffer(), 1)[0]; set({ 1: 1 }); x.s3_plot(1); const r10 = new Float64Array(x.memory.buffer, x.s3_resp_buffer(), 1)[0];
  console.log(`Frequenzgang: BASS 10 gegen 5 bei 50 Hz ${(r10 - r5 >= 0 ? '+' : '')}${(r10 - r5).toFixed(2)} dB (C++ +12,5 dB)`); if (Math.abs(r10 - r5 - 12.5) > 0.2) bad++;
  console.log(bad ? 'FEHLER' : 'fertig'); process.exit(bad ? 1 : 0);
})();
