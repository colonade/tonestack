// Prüft den WebAssembly-Kern der FakeEi MFC42 (build/fakeei-core.wasm) gegen den C++-Kern: gleicher Ablauf wie „mfc42test wav“ (dort beschrieben).
//   ./engine/build/mfc42test wav /tmp/ks.f32 && node engine/tests/fakeeiwasm.js engine/build/fakeei-core.wasm /tmp/ks.f32
// Dazu der Frequenzgang (fe_plot): Stereo 2 Pole Tiefpass, CUTOFF 96 bei 1 kHz und 20 kHz gegen Cell::resp (C++: mfc42test).
const fs = require('fs');
const [wasmPath, cppPath] = process.argv.slice(2);
const imports = { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } };
// Parameter wie wavP in mfc42test.cpp (Nummern aus fakeei_params.hpp); CUTOFF 70,4 prüft die stufenlosen Firmware-Regler (ab 1.4)
const P = { MPOLE: 4, MTYPE: 5, SCUT: 6, SRES: 7, SPOLE: 9, MRES: 1, MODE: 13, LRPH: 20, CLK: 26, PHON: 30, DISON: 33, ROUTE: 40, LEVEL: 41 };
(async () => {
  let bad = 0; const r = await WebAssembly.instantiate(fs.readFileSync(wasmPath), imports), x = r.instance.exports; if (x._initialize) x._initialize();
  const FS = 48000, N = 2 * FS, B = 128, tg = () => new Float64Array(x.memory.buffer, x.fe_target_buffer(), 64);
  const set = ph => { x.fe_defaults(); const t = tg(); t[P.SPOLE] = 2; t[P.MPOLE] = 1; t[P.MTYPE] = 2; t[P.ROUTE] = 2; t[P.SCUT] = ph ? 70.4 : 85; t[P.SRES] = 60; t[P.MODE] = 1; t[P.CLK] = 1; t[P.LRPH] = 64; t[P.PHON] = ph; t[P.DISON] = ph; t[P.MRES] = 40; t[P.LEVEL] = 16; };
  set(0); let t0 = Date.now(); x.fe_init(FS); const tInit = (Date.now() - t0) / 1000;
  const y = new Float32Array(2 * N); let ph = 0; t0 = Date.now();
  for (let p = 0; p < N; p += B) { if (p === FS) { set(1); x.fe_set_target(); }
    const l = new Float32Array(x.memory.buffer, x.fe_buffer_l(), B), rr = new Float32Array(x.memory.buffer, x.fe_buffer_r(), B);
    for (let i = 0; i < B; i++) { const f = 60 * Math.pow(100, (p + i) / N); ph += 2 * Math.PI * f / FS; l[i] = Math.fround(0.4 * Math.sin(ph)); rr[i] = Math.fround(0.4 * Math.cos(ph)); }
    x.fe_process(B); const l2 = new Float32Array(x.memory.buffer, x.fe_buffer_l(), B), r2 = new Float32Array(x.memory.buffer, x.fe_buffer_r(), B); for (let i = 0; i < B; i++) { y[2 * (p + i)] = l2[i]; y[2 * (p + i) + 1] = r2[i]; } }
  const tRun = (Date.now() - t0) / 1000;
  const cpp = new Float32Array(fs.readFileSync(cppPath).buffer.slice(0)); let e = 0, ref = 0;
  if (cpp.length !== 2 * N) { console.log(`Länge ${cpp.length} statt ${2 * N}`); bad++; }
  for (let i = 0; i < Math.min(2 * N, cpp.length); i++) { const d = y[i] - cpp[i]; e += d * d; ref += cpp[i] * cpp[i]; }
  const db = 10 * Math.log10(e / ref + 1e-300);
  console.log(`Einrichten ${tInit.toFixed(2)} s, 2 s Stereo in ${tRun.toFixed(2)} s (${(tRun / 2 * 100).toFixed(1)} % Echtzeit); WebAssembly gegen C++: ${db.toFixed(1)} dB (erwartet < −80)`);
  if (!(db < -80)) bad++;
  { x.fe_defaults(); const fq = new Float64Array(x.memory.buffer, x.fe_freq_buffer(), 2); fq[0] = 1000; fq[1] = 20000; x.fe_plot(2, 1); const rs = new Float64Array(x.memory.buffer, x.fe_resp_buffer(), 2);
    console.log(`Frequenzgang Grundstellung (Stereo 2 Pole LP, CUTOFF 96): 1 kHz ${rs[0].toFixed(2)} dB, 20 kHz ${rs[1].toFixed(2)} dB (C++ mfc42test plot: ${process.argv[4] || '?'})`);
    if (process.argv[4]) { const c = process.argv[4].split(',').map(Number); if (Math.abs(c[0] - rs[0]) > 0.01 || Math.abs(c[1] - rs[1]) > 0.01) bad++; } }
  console.log(bad ? 'FEHLER' : 'fertig'); process.exit(bad ? 1 : 0);
})();
