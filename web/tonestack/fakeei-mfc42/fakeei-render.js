// Rechen-Thread der FakeEi MFC42: WebAssembly-Kern außerhalb des Audio-Threads (stereo).
// Betrieb „link": der Audio-Thread schickt jeden Eingangsblock (L und R abwechselnd) über einen eigenen Kanal, der Block kommt gerechnet im selben Puffer zurück;
// etwa alle 80 ms folgen Aussteuerung und Anzeige der Firmware ({peaks}).
// Betrieb „render": eine ganze Datei durchrechnen (Download), mit Fortschrittsmeldungen; Ergebnis um die Laufzeit des Kerns verschoben.
importScripts('fakeei-worklet.js');
const { FeWasm, imports } = self.FEDSP;
let eng = null, last = null, fs = 48000, l = new Float32Array(128), r = new Float32Array(128), cnt = 0;
onmessage = async e => {
  const m = e.data;
  if (m.params) { last = m.params; if (eng) { eng.setTarget(m.params); postMessage({ ready: true, latency: eng.lat }); } }
  if (m.wasm) { fs = m.fs || fs;
    try { const rr = await WebAssembly.instantiate(m.wasm, imports); eng = new FeWasm(rr.instance || rr, fs); if (last) eng.setTarget(last); postMessage({ wasm: true, latency: eng.lat }); }
    // gescheitert: nichts weiter (ab 1.6; vorher lief eine Datei-Rechnung mit eng = null weiter und warf im Worker einen TypeError)
    catch (err) { postMessage({ wasm: false, error: String(err) }); return; }
    if (!m.render) return; }
  if (m.render) {   // ganze Datei: m.render = [L, R] (Float32Array), Ergebnis [L, R] gleich lang
    const [xl, xr] = m.render, n = xl.length, yl = new Float32Array(n), yr = new Float32Array(n), lat = eng.lat, B = 4096, tl = new Float32Array(B), tr = new Float32Array(B); let last_ = 0;
    for (let p = 0; p < n + lat; p += B) { const e2 = Math.min(n + lat, p + B), len = e2 - p; for (let i = 0; i < len; i++) { tl[i] = p + i < n ? xl[p + i] : 0; tr[i] = p + i < n ? xr[p + i] : 0; }
      eng.process(tl, tr, len); for (let i = 0; i < len; i++) { const j = p + i - lat; if (j >= 0 && j < n) { yl[j] = tl[i]; yr[j] = tr[i]; } }
      const now = Date.now(); if (now - last_ > 200) { last_ = now; postMessage({ progress: Math.min(1, e2 / n) }); } }
    postMessage({ done: [yl, yr] }, [yl.buffer, yr.buffer]); return; }
  if (m.link) {
    m.link.onmessage = ev => { const b = ev.data; if (!(b instanceof Float32Array)) return; const n = b.length >> 1;
      if (eng && eng.ready) { if (l.length < n) { l = new Float32Array(n); r = new Float32Array(n); }
        for (let i = 0; i < n; i++) { l[i] = b[2 * i]; r[i] = b[2 * i + 1]; } eng.process(l, r, n); for (let i = 0; i < n; i++) { b[2 * i] = l[i]; b[2 * i + 1] = r[i]; }
        cnt += n; if (cnt >= 0.08 * fs) { cnt = 0; m.link.postMessage({ peaks: eng.peaks() }); } }
      else b.fill(0);
      m.link.postMessage(b, [b.buffer]); };
  }
};
