// Prüft den WebAssembly-Kern des Mothers Drummer (build/mothers-core.wasm) gegen das Plugin: gleicher Ablauf wie „motherstest PLUGIN render“
// (2 s bei 48 kHz, Blöcke von 128, Lauf ab dem ersten Abtastwert, nach 1 s QUALITY 4x), über die Klasse der Web-Seite (mothers-worklet.js).
//   ./engine/build/motherstest engine/build/Mothers_Drummer.clap render /tmp/md.f32 && node engine/tests/motherswasm.js engine/build/mothers-core.wasm /tmp/md.f32
// Verlangt wird < −80 dB (die Laufzeitbibliotheken dürfen bei Winkel- und Exponentialfunktionen verschieden runden; gemessen: gleich).
// Dazu: Bereiche aller Parameter (md_param) und die Bedeutungstexte (md_meaning) sind lesbar; TRIGGER und ADVANCE wirken.
const fs = require('fs'), path = require('path');
const { MdWasm, imports } = require(path.join(__dirname, '../../web/tonestack/mothers-drummer/mothers-worklet.js'));
const [wasmPath, cppPath] = process.argv.slice(2);
const P = { VCO2: 1, SYNC: 4, FM: 5, LVLN: 11, LVL2: 12, RES: 14, VCFEG: 17, VCFMOD: 18, TEMPO: 22, RUN: 23, PITCH1: 24, VEL1: 32, PATCH0: 40, QUAL: 57 };
(async () => {
  let bad = 0; const chk = (what, ok, got) => { console.log(`${ok ? 'ok  ' : 'FEHL'} ${what}: ${got}`); if (!ok) bad++; };
  const r = await WebAssembly.instantiate(fs.readFileSync(wasmPath), imports), w = new MdWasm(r.instance, 48000);
  chk('Zahl der Parameter', w.n === 58, w.n);
  const p = []; for (let i = 0; i < w.n; i++) p.push(w.info(i).def);
  p[P.LVL2] = 5; p[P.FM] = 3; p[P.SYNC] = 1; p[P.VCO2] = 6.3; p[P.RES] = 6; p[P.VCFEG] = 3; p[P.TEMPO] = 6; p[P.LVLN] = 2; p[P.VCFMOD] = 1;
  for (let i = 0; i < 8; i++) { p[P.PITCH1 + i] = ((i * 5) % 8 - 3.5) * 0.4; p[P.VEL1 + i] = 1 + (i * 3) % 5; } p[P.PATCH0 + 3] = 8; p[P.RUN] = 1;
  const N = 96000, B = 128, y = new Float32Array(N), b = new Float32Array(B); let t0 = Date.now(); w.setTarget(p);
  for (let o = 0; o < N; o += B) { if (o === 48000) { p[P.QUAL] = 1; w.setTarget(p); } w.process(b, B); y.set(b, o); }
  const tRun = (Date.now() - t0) / 1000, cpp = new Float32Array(fs.readFileSync(cppPath).buffer.slice(0)); let e = 0, ref = 0, pk = 0;
  chk('Länge der Vergleichsdatei', cpp.length === N, cpp.length);
  for (let i = 0; i < Math.min(N, cpp.length); i++) { const d = y[i] - cpp[i]; e += d * d; ref += cpp[i] * cpp[i]; pk = Math.max(pk, Math.abs(y[i])); }
  const db = 10 * Math.log10(e / ref + 1e-300);
  chk('WebAssembly gegen Plugin (dB, verlangt < −80)', db < -80, db.toFixed(1)); chk('Signal vorhanden (Spitze)', pk > 0.02 && pk <= 1, pk.toFixed(3));
  console.log(`2 s in ${tRun.toFixed(2)} s (${(tRun / 2 * 100).toFixed(1)} % Echtzeit)`);
  const lv = w.live(); chk('Anzeige: läuft, Schritt 0 … 7, Trigger gezählt', lv[1] === 1 && lv[0] >= 0 && lv[0] <= 7 && lv[2] > 20, lv.slice(0, 3).join(' / '));
  // Bereiche und Bedeutung
  let okInfo = true; for (let i = 0; i < w.n; i++) { const q = w.info(i); if (!(q.hi > q.lo && q.def >= q.lo && q.def <= q.hi)) okInfo = false; } chk('Bereiche aller Parameter', okInfo, okInfo);
  chk('Bedeutung CUTOFF 7', w.meaning(13, 7) === '2.52 kHz', JSON.stringify(w.meaning(13, 7))); chk('Bedeutung TEMPO 3,3', /steps\/s/.test(w.meaning(22, 3.3)), JSON.stringify(w.meaning(22, 3.3)));
  // Taster im Stand
  { const r2 = await WebAssembly.instantiate(fs.readFileSync(wasmPath), imports), v = new MdWasm(r2.instance, 48000), q = []; for (let i = 0; i < v.n; i++) q.push(v.info(i).def); v.setTarget(q); v.process(b, B);
    v.press(4); v.process(b, B); let l = v.live(); chk('ADVANCE: Schritt 2, kein Trigger', l[0] === 1 && l[2] === 0, l.slice(0, 3).join(' / '));
    v.press(2); v.process(b, B); l = v.live(); chk('TRIGGER: ein Trigger, Schritt bleibt', l[0] === 1 && l[2] === 1, l.slice(0, 3).join(' / ')); }
  console.log(bad ? 'FEHLER' : 'fertig'); process.exit(bad ? 1 : 0);
})();
