(() => {
const $ = id => document.getElementById(id);
const NS = 'http://www.w3.org/2000/svg';
// ---------- Zustand ----------
const KEYS = ['gain', 'bass', 'mid', 'freq', 'treb', 'master', 'tgain'];   // Knöpfe auf der Frontplatte (freq: Stellung 0…4, sonst 0…10)
const CONT = ['gain', 'bass', 'mid', 'treb', 'master', 'tgain'];   // stufenlos, Reihenfolge wie im Rechenkern (tgt 0…5)
const FNAME = {gain:'GAIN', bass:'BASS', mid:'MIDRANGE', freq:'FREQUENCY', treb:'TREBLE', master:'MASTER', tgain:'TUBE GAIN'};
const FHZ = [220, 450, 800, 1600, 3000];   // FREQUENCY-Stellungen
const BTN = ['bright', 'pad', 'uhi', 'ulo', 'eq'];   // Tasten (gedrückt = ein), Reihenfolge wie im Rechenkern (tgt 7…11)
const BNAME = {bright:'BRIGHT', pad:'−15 dB', uhi:'ULTRA HI', ulo:'ULTRA LO', eq:'GRAPHIC EQ'};
const GQN = ['33 Hz', '80 Hz', '150 Hz', '300 Hz', '600 Hz', '900 Hz', '2 kHz', '5 kHz', '9 kHz', 'LEVEL'];   // Schieber des Grafik-EQ (0…10, 5 = Raste)
const DEF = { knobs:{gain:5, bass:5, mid:5, freq:2, treb:5, master:5, tgain:10}, sw:{bright:false, pad:false, uhi:false, ulo:false, eq:false}, geq:[5, 5, 5, 5, 5, 5, 5, 5, 5, 5], load:0, midtp:0, vin:2, mode:'rel', showRef:true, spk:0 };
let S; try { S = JSON.parse(localStorage.getItem('svt3pro-v1') || 'null'); } catch (e) { S = null; }
const isObj = x => x && typeof x === 'object' && !Array.isArray(x);
if (!isObj(S) || !isObj(S.knobs) || !isObj(S.sw) || !Array.isArray(S.geq)) S = JSON.parse(JSON.stringify(DEF));
const kmax = k => k === 'freq' ? 4 : 10, kdef = k => k === 'freq' ? 2 : k === 'tgain' ? 10 : 5;
const kclamp = (k, v) => k === 'freq' ? Math.max(0, Math.min(4, Math.round(v))) : Math.round(Math.min(10, Math.max(0, v)) * 10) / 10;
const gclamp = (v, snap) => { let q = Math.round(Math.min(10, Math.max(0, v)) * 10) / 10; if (snap && Math.abs(q - 5) < 0.25) q = 5; return q; };   // Schieber rasten beim Ziehen in der Mitte (wie im Plugin)
// gespeicherten Stand prüfen (Browserspeicher): nur bekannte Felder, endliche Zahlen in gültigen Bereichen
{ const k = {}; for (const n of KEYS) k[n] = Number.isFinite(S.knobs[n]) ? kclamp(n, S.knobs[n]) : kdef(n); S.knobs = k;
  const w = {}; for (const b of BTN) w[b] = !!S.sw[b]; S.sw = w; S.geq = Array.from({length: 10}, (_, i) => Number.isFinite(S.geq[i]) ? gclamp(S.geq[i]) : 5);
  S.load = S.load === 1 ? 1 : 0; S.midtp = S.midtp === 1 ? 1 : 0; S.vin = Number.isFinite(S.vin) ? Math.max(0, Math.min(3.7, S.vin)) : 2;
  S.mode = S.mode === 'abs' ? 'abs' : 'rel'; S.showRef = S.showRef !== false; S.spk = S.spk === 1 ? 1 : 0; }
let cmp = null;
const save = () => { try { localStorage.setItem('svt3pro-v1', JSON.stringify(S)); } catch (e) {} };
const potTaper = (x, m) => { if (x <= 0) return 0; if (x >= 1) return 1; const b = Math.pow(1 / m - 1, 2); return (Math.pow(b, x) - 1) / (b - 1); };   // wie im Rechenkern: Anteil m des Widerstands bei halbem Drehweg
const fmt = (x, d = 1) => (x >= 0 ? '+' : '−') + Math.abs(x).toFixed(d).replace('.', ',');
const fmtHz = f => f >= 1000 ? (f / 1000).toFixed(f >= 10000 ? 0 : 1).replace('.', ',').replace(',0', '') + ' kHz' : Math.round(f) + ' Hz';
// Einstellung für den Rechenkern (Regler und Schieber 0…1, Kennlinien rechnet der Kern)
const setting = (kn = S.knobs, sw = S.sw, gq = S.geq) => ({ s: Object.fromEntries(CONT.map(k => [k, kn[k] / 10])), freq: kn.freq, bright: !!sw.bright, pad: !!sw.pad, uhi: !!sw.uhi, ulo: !!sw.ulo, eq: !!sw.eq,
  geq: gq.slice(0, 9).map(v => v / 10), level: gq[9] / 10, load: S.load, midtp: S.midtp, spk: S.spk });
window.SVT = { current: () => setting(), snapshot: () => cmp ? setting(cmp.kn, cmp.sw, cmp.gq) : null, onChange: null };

// ---------- Rechenkern für das Diagramm ----------
// Eigener Faden (svt3pro-plot.js): TUBE GAIN verschiebt die Anodenspannungen der Endstufe, der Kern schwingt dann neu ein (etwa 0,3 s, auf Telefonen länger);
// im Hauptthread stünde die Seite so lange. Höchstens eine Rechnung ist unterwegs, die jeweils neueste Anfrage wartet; bis zur Antwort bleibt die alte Kurve stehen.
// Ohne Worker (z. B. manche Browser bei file://): dieselbe Rechnung im Hauptthread, Neueinschwingen dort erst 0,3 s nach der letzten TUBE-GAIN-Änderung.
const P = { w: null, wReady: false, x: null, tg: null, busy: 0, key: '', res: null, inFlight: false, next: null };
const wasmBin = () => { const b = $('wasmcore'); return Uint8Array.from(atob(b.textContent.trim()), c => c.charCodeAt(0)); };
const F0 = 20, F1 = 20000, NP = 160, FREQS = Array.from({length: NP}, (_, i) => F0 * Math.pow(F1 / F0, i / (NP - 1)));
// Zielwerte für den Kern (Belegung wie s3_target_buffer in engine/wasm/svt3_wasm.cpp)
const tOf = (kn, sw, gq) => { const t = new Array(26).fill(0); CONT.forEach((k, i) => t[i] = kn[k] / 10); t[6] = kn.freq; BTN.forEach((b, i) => t[7 + i] = sw[b] ? 1 : 0);
  for (let i = 0; i < 10; i++) t[12 + i] = gq[i] / 10; t[22] = S.load; t[23] = S.midtp; t[24] = 0.1; t[25] = S.spk; return t; };
const plotDone = (key, curves) => { if (curves) { P.key = key; P.res = curves; } requestRender(); };
function curvesLocal(sets) { const x = P.x, f64 = (p, n) => new Float64Array(x.memory.buffer, p, n);
  return sets.map(s => { f64(x.s3_target_buffer(), 26).set(s); f64(x.s3_freq_buffer(), NP).set(FREQS); x.s3_plot(NP); return Array.from(f64(x.s3_resp_buffer(), NP)); }); }
function settleLocal(t, tg) { const x = P.x; new Float64Array(x.memory.buffer, x.s3_target_buffer(), 26).set(t); x.s3_plot_init(16000); P.tg = tg; }
function plotPump() {
  if (P.inFlight || !P.next) return;
  if (P.w) { if (!P.wReady) return; const q = P.next; P.next = null; P.inFlight = true; P.w.postMessage({ type: 'curves', key: q.key, sets: q.sets, tg: q.tg, freqs: FREQS }); return; }
  if (!P.x) return; const q = P.next; P.next = null; plotDone(q.key, curvesLocal(q.sets));   // Hauptthread: sofort im bisherigen Arbeitspunkt
  if (q.tg !== P.tg) { clearTimeout(P.busy); P.busy = setTimeout(() => { if (P.tg === S.knobs.tgain) return; settleLocal(tOf(S.knobs, S.sw, S.geq), S.knobs.tgain); P.key = ''; requestRender(); }, 300); } }
const plotWant = (key, sets, tg) => { if (key === P.key && !P.next) return; P.next = { key, sets, tg }; plotPump(); };
function plotLocal() {   // Rückfall: Kern im Hauptthread
  P.w = null; setTimeout(async () => { try { const r = await WebAssembly.instantiate(wasmBin(), { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } });
    P.x = r.instance.exports; if (P.x._initialize) P.x._initialize(); settleLocal(tOf(S.knobs, S.sw, S.geq), S.knobs.tgain); $('plotstatus').textContent = ''; P.key = ''; plotPump(); requestRender(); }
    catch (e) { $('plotstatus').textContent = 'Der Rechenkern (WebAssembly) lässt sich in diesem Browser nicht laden.'; } }, 30); }
try { P.w = new Worker('svt3pro-plot.js');
  P.w.onmessage = e => { const m = e.data;
    if (m.type === 'ready') { P.wReady = true; $('plotstatus').textContent = ''; P.key = ''; plotPump(); requestRender(); }
    else if (m.type === 'curves') { P.inFlight = false; plotDone(m.key, m.curves); plotPump(); }
    else if (m.type === 'error') { P.w.terminate(); plotLocal(); } };
  P.w.onerror = e => { e.preventDefault(); if (P.w) P.w.terminate(); P.inFlight = false; plotLocal(); };
  P.w.postMessage({ type: 'init', bin: wasmBin().buffer, t: tOf(S.knobs, S.sw, S.geq), tg: S.knobs.tgain }); }
catch (e) { plotLocal(); }

// ---------- Diagramm ----------
let W = 1000, Ht = 300; const L = 58, R = 16, T = 14, B = 40;
const xOf = f => L + Math.log10(f / F0) / Math.log10(F1 / F0) * (W - L - R);
const fOf = x => F0 * Math.pow(F1 / F0, (x - L) / (W - L - R));
let yr = [-25, 15];
function fitRange(curves, minLo, minHi, span) {
  const all = curves.flat().filter(Number.isFinite); if (!all.length) return [-25, 15]; let lo = Math.min(...all), hi = Math.max(...all);
  if (minLo !== null) { lo = Math.min(lo, minLo); hi = Math.max(hi, minHi); }
  lo = Math.floor((lo - 3) / 5) * 5; hi = Math.ceil((hi + 3) / 5) * 5;
  if (hi - lo < span) { const add = span - (hi - lo); lo -= Math.floor(add / 10) * 5; hi = lo + span; }
  return [lo, hi]; }
const yOf = d => { const [a, b] = yr; return T + (b - Math.min(b, Math.max(a, d))) / (b - a) * (Ht - T - B); };
const svg = $('plot');
const el = (n, a, parent = svg) => { const e = document.createElementNS(NS, n); for (const k in a) e.setAttribute(k, a[k]); parent.appendChild(e); return e; };
const at1k = c => { let i = 0; while (i < NP - 1 && FREQS[i + 1] < 1000) i++; const t = (Math.log(1000) - Math.log(FREQS[i])) / (Math.log(FREQS[i + 1]) - Math.log(FREQS[i])); return c[i] + (c[i + 1] - c[i]) * t; };
const rel = c => { if (!c) return null; if (S.mode === 'abs') return c; const r = at1k(c); return c.map(d => d - r); };
const valAt = (c, f) => { const x = Math.log(f / F0) / Math.log(F1 / F0) * (NP - 1), i = Math.max(0, Math.min(NP - 2, Math.floor(x))), t = x - i; return c[i] + (c[i + 1] - c[i]) * t; };
const pathOf = arr => arr.map((d, i) => (i ? 'L' : 'M') + xOf(FREQS[i]).toFixed(1) + ' ' + yOf(d).toFixed(1)).join('');
function drawGrid() {
  svg.textContent = ''; const [a, b] = yr;
  el('rect', {x:L, y:T, width:W - L - R, height:Ht - T - B, fill:'var(--paper)'});
  for (let dec = 10; dec <= 10000; dec *= 10) for (let m = 1; m <= 9; m++) { const f = dec * m; if (f < F0 || f > F1) continue;
    el('line', {x1:xOf(f), x2:xOf(f), y1:T, y2:Ht - B, stroke: m === 1 ? 'var(--grid)' : 'var(--grid2)', 'stroke-width': m === 1 ? 1.2 : 1}); }
  const st = ((b - a) > 60 || window.__mobH) ? 10 : 5;
  for (let d = a; d <= b; d += st) { el('line', {x1:L, x2:W - R, y1:yOf(d), y2:yOf(d), stroke: d === 0 ? 'var(--ink2)' : 'var(--grid)', 'stroke-width': d === 0 ? 1.2 : 1});
    const t = el('text', {x:L - 8, y:yOf(d) + 4, 'text-anchor':'end'}); t.textContent = d > 0 ? '+' + d : String(d).replace('-', '−'); }
  for (const f of [20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000]) { const t = el('text', {x:xOf(f), y:Ht - B + 20, 'text-anchor':'middle'}); t.textContent = f >= 1000 ? f / 1000 + 'k' : f; }
  const yl = el('text', {x:16, y:(T + Ht - B) / 2, 'text-anchor':'middle', transform:`rotate(-90 16 ${(T + Ht - B) / 2})`});
  yl.textContent = (S.mode === 'rel' ? 'dB bezogen auf 1 kHz' : 'dB (Volt an der Last je Volt Eingang)') + (S.spk ? ', Schalldruck' : '');
  const xl = el('text', {x:(L + W - R) / 2, y:Ht - 4, 'text-anchor':'middle'}); xl.textContent = 'Frequenz (Hz)';
  for (const [f, n] of [[41.2, 'E'], [30.9, 'H']]) { el('line', {x1:xOf(f), x2:xOf(f), y1:T, y2:Ht - B, stroke:'var(--ref)', 'stroke-dasharray':'2 4'}); const t = el('text', {x:xOf(f) + 4, y:T + 14}); t.textContent = n; }
}
let hoverLine, curC = null, refC = null, cmpC = null;
const MARKS = [[41.2, '41,2 Hz (E-Saite)'], [100, '100 Hz'], [500, '500 Hz'], [4000, '4 kHz']];
let rafR = 0; const requestRender = () => { if (!rafR) rafR = requestAnimationFrame(() => { rafR = 0; render(); }); };
function render() {
  updFront();
  const cw = svg.clientWidth || 1000;
  if (window.__plotH) { W = Math.max(600, Math.round(cw)); Ht = window.__plotH; } else if (window.__mobH) { W = Math.max(280, Math.round(cw)); Ht = window.__mobH; } else if (cw < 700) { W = 640; Ht = 400; } else { W = 1000; Ht = 300; }
  svg.setAttribute('viewBox', `0 0 ${W} ${Ht}`); svg.classList.toggle('sm', W === 640 && !window.__mobH);
  // Kurven: aktuelle Stellung, Vergleich (Grundstellung mit gleichem TUBE GAIN und gleicher Last), gemerkte Stellung; gezeichnet wird das letzte Ergebnis des Kerns
  const sets = [tOf(S.knobs, S.sw, S.geq), tOf({...DEF.knobs, tgain: S.knobs.tgain}, DEF.sw, DEF.geq)]; if (cmp) sets.push(tOf(cmp.kn, cmp.sw, cmp.gq));
  plotWant(JSON.stringify(sets), sets, S.knobs.tgain);
  const res = P.res, raw = res ? res[0] : null;
  curC = rel(raw); refC = res ? rel(res[1]) : null; cmpC = cmp && res && res[2] ? rel(res[2]) : null;
  yr = S.mode === 'rel' ? fitRange([curC || [], cmpC || []], -25, 15, 40) : fitRange([curC || [], refC || [], cmpC || []], null, null, 45);
  drawGrid();
  if (curC) {
    if (S.showRef && refC) el('path', {d:pathOf(refC), fill:'none', stroke:'var(--ref)', 'stroke-width':1.6});
    if (cmpC) el('path', {d:pathOf(cmpC), fill:'none', stroke:'var(--cmp)', 'stroke-width':2.2, 'stroke-dasharray':'7 5'});
    el('path', {d:pathOf(curC), fill:'none', stroke:'var(--curve)', 'stroke-width':3, 'stroke-linejoin':'round'});
    for (const [f] of MARKS) el('circle', {cx:xOf(f), cy:yOf(valAt(curC, f)), r:4.5, fill:'var(--paper)', stroke:'var(--curve)', 'stroke-width':2});
  }
  hoverLine = el('line', {x1:0, x2:0, y1:T, y2:Ht - B, stroke:'var(--ink)', 'stroke-width':1, visibility:'hidden'});
  const ro = $('readout'); ro.textContent = '';
  if (curC) for (const [f, n] of MARKS) ro.insertAdjacentHTML('beforeend', `<div class="ro"><div class="f">${n}</div><div class="v">${fmt(valAt(curC, f))} dB</div></div>`);
  if (curC && S.mode === 'rel' && raw) ro.insertAdjacentHTML('beforeend', `<div class="ro wide"><div class="f">Verstärkung bei 1 kHz</div><div class="v">${fmt(at1k(raw))} dB</div></div>`);
  $('mRel').setAttribute('aria-pressed', S.mode === 'rel'); $('mAbs').setAttribute('aria-pressed', S.mode === 'abs');
  $('lgCmp').hidden = !cmp; $('unsnap').disabled = !cmp; $('aload').value = String(S.load); $('amidtp').value = String(S.midtp); $('aspk').value = String(S.spk);
  save();
  if (window.SVT.onChange) window.SVT.onChange();
}
const tip = $('tip');
svg.addEventListener('pointermove', e => {
  const r = svg.getBoundingClientRect(), x = (e.clientX - r.left) / r.width * W;
  if (!curC || x < L || x > W - R) { tip.style.display = 'none'; hoverLine && hoverLine.setAttribute('visibility', 'hidden'); return; }
  const f = fOf(x); let txt = `${fmtHz(f)}: ${fmt(valAt(curC, f))} dB`; if (cmpC) txt += ` · gemerkt ${fmt(valAt(cmpC, f))} dB`;
  tip.textContent = txt; tip.style.display = 'block';
  const bx = $('plotbox').getBoundingClientRect(); let left = e.clientX - bx.left + 12 + $('plotbox').scrollLeft; if (left + tip.offsetWidth > bx.width - 4 + $('plotbox').scrollLeft) left -= tip.offsetWidth + 24;
  tip.style.left = left + 'px'; tip.style.top = (e.clientY - bx.top + 12) + 'px';
  hoverLine.setAttribute('x1', x); hoverLine.setAttribute('x2', x); hoverLine.setAttribute('visibility', 'visible');
});
svg.addEventListener('pointerleave', () => { tip.style.display = 'none'; hoverLine && hoverLine.setAttribute('visibility', 'hidden'); });

// ---------- Frontplatte ----------
const GEO = @GEO@;
const FRONT = Object.fromEntries(KEYS.map(k => [k, GEO.knobs[k]]));
const ang = (k, v) => k === 'freq' ? GEO.fpos[Math.max(0, Math.min(4, Math.round(v)))] : -150 + v * 30;   // FREQUENCY rastet in fünf Stellungen
const KSET = {}; for (const k of KEYS) KSET[k] = v => { const nv = kclamp(k, v); if (nv === S.knobs[k]) return; S.knobs[k] = nv; updFront(); requestRender(); };
const GSET = (i, v, snap) => { const nv = gclamp(v, snap); if (nv === S.geq[i]) return; S.geq[i] = nv; updFront(); requestRender(); };
const slY = v => GEO.sliders.bottom - (GEO.sliders.bottom - GEO.sliders.top) * v / 10;
const el2 = (tag, cls, parent) => { const n = document.createElement(tag); if (cls) n.className = cls; parent.appendChild(n); return n; };
const fval = k => k === 'freq' ? fmtHz(FHZ[S.knobs.freq]) : S.knobs[k].toFixed(1).replace('.', ',');
const fextra = k => k === 'freq' ? `Stellung ${S.knobs.freq + 1} von 5, Mitte der MIDRANGE-Wirkung` : k === 'mid' ? `Poti ${Math.round((S.midtp ? potTaper(S.knobs.mid / 10, 0.3) : S.knobs.mid / 10) * 100)} %; links absenken, rechts anheben` :
  `Poti ${Math.round(potTaper(S.knobs[k] / 10, 0.15) * 100)} % (log 15 %)`;
const FVIEWS = [], FPTR = {}; KEYS.forEach(k => FPTR[k] = []); const FBTN = {}; BTN.forEach(b => FBTN[b] = []); const FSL = Array.from({length: 10}, () => []), FLED = [];
const IMGSRC = document.querySelector('#frontbox img').src;
function makeView(box, svgV, tipV, keys, btns, slds, jack) {
  const view = {box, svg: svgV, tip: tipV}; FVIEWS.push(view);
  if (jack) { const J = GEO.jack, jg = el('g', {'pointer-events':'none', 'aria-hidden':'true'}, svgV);   // Stecker steckt immer (eine Eingangsbuchse)
    el('circle', {cx:J.x, cy:J.y, r:J.r + 4, fill:'none', stroke:'#E0382A', 'stroke-width':3}, jg); el('circle', {cx:J.x, cy:J.y, r:J.r * 0.42, fill:'#202020', stroke:'#8a8a8a', 'stroke-width':1.5}, jg); }
  if (keys.includes('gain')) { const Lg = GEO.led, id = 'ledglow' + FVIEWS.length, lg = el('g', {'pointer-events':'none', 'aria-hidden':'true', opacity:'0', class:'fled'}, svgV);   // PEAK-LED (leuchtend; dunkel auf dem Bild)
    const gr = el('radialGradient', {id}, el('defs', {}, svgV)); el('stop', {offset:'0', 'stop-color':'#ff402e', 'stop-opacity':'0.55'}, gr); el('stop', {offset:'1', 'stop-color':'#ff1a0d', 'stop-opacity':'0'}, gr);
    el('circle', {cx:Lg.x, cy:Lg.y, r:Lg.r * 3.2, fill:`url(#${id})`}, lg); el('circle', {cx:Lg.x, cy:Lg.y, r:Lg.r, fill:'#ff3b2a'}, lg);
    el('circle', {cx:Lg.x - Lg.r * 0.3, cy:Lg.y - Lg.r * 0.3, r:Lg.r * 0.35, fill:'#ffd0c8', opacity:'0.8'}, lg); FLED.push(lg); }
  for (const k of keys) {
    const g = FRONT[k], grp = el('g', {class:'fk', 'data-k':k, tabindex:'0', role:'slider', 'aria-label':FNAME[k], 'aria-valuemin':'0', 'aria-valuemax':String(kmax(k))}, svgV);
    el('circle', {class:'fhit', cx:g.x, cy:g.y, r:g.r * 1.5, fill:'transparent'}, grp);
    el('circle', {class:'fring', cx:g.x, cy:g.y, r:g.r * 1.1}, grp);
    // Zeiger wie im Plugin: weißer Strich von der Mitte bis an den Rand; als Gruppe gedreht
    const ln = el('g', {'shape-rendering':'geometricPrecision', 'pointer-events':'none'}, grp);
    el('line', {x1:g.x, y1:g.y - g.r * 0.2, x2:g.x, y2:g.y - g.r * 0.95, stroke:'#f2f2f2', 'stroke-width':3.5, 'stroke-linecap':'round'}, ln);
    ln._g = grp; FPTR[k].push(ln);
    const step = k === 'freq' ? 1 : 0.1, big = 1, wheel = k === 'freq' ? 1 : 0.2;
    let st = null;
    grp.addEventListener('touchstart', e => e.preventDefault(), {passive:false});
    grp.addEventListener('pointerdown', e => { if (e.button > 0) return; st = {x:e.clientX, y:e.clientY, v:S.knobs[k], mode:'?'}; grp.setPointerCapture(e.pointerId); e.preventDefault(); });
    grp.addEventListener('pointermove', e => {
      if (!st) { if (e.pointerType === 'mouse') showTip(k, view); return; }
      const dx = e.clientX - st.x, dy = st.y - e.clientY;
      if (st.mode === '?') { if (Math.abs(dy) > 6 && Math.abs(dy) >= Math.abs(dx)) st.mode = 'turn'; else if (Math.abs(dx) > 10) st.mode = 'none'; }
      if (st.mode === 'turn') { KSET[k](st.v + dy * (k === 'freq' ? 0.025 : e.pointerType === 'mouse' ? 0.04 : 0.05)); showTip(k, view); grp.classList.add('aktiv'); } });
    const end = () => { if (!st) return; st = null; grp.classList.remove('aktiv'); };
    grp.addEventListener('pointerup', end); grp.addEventListener('pointercancel', () => { st = null; grp.classList.remove('aktiv'); });
    grp.addEventListener('pointerleave', e => { if (!st && e.pointerType === 'mouse' && document.activeElement !== grp) showTip(null); });
    grp.addEventListener('focus', () => showTip(k, view)); grp.addEventListener('blur', () => showTip(null));
    grp.addEventListener('wheel', e => { e.preventDefault(); KSET[k](S.knobs[k] + (e.deltaY < 0 ? wheel : -wheel)); showTip(k, view); }, {passive:false});
    grp.addEventListener('dblclick', () => { KSET[k](kdef(k)); showTip(k, view); });
    grp.addEventListener('keydown', e => {
      const sp = e.shiftKey ? 1 : step, m = {ArrowUp:sp, ArrowRight:sp, ArrowDown:-sp, ArrowLeft:-sp, PageUp:big, PageDown:-big}[e.key];
      if (m !== undefined) { KSET[k](S.knobs[k] + m); showTip(k, view); e.preventDefault(); }
      else if (e.key === 'Home') { KSET[k](0); showTip(k, view); e.preventDefault(); } else if (e.key === 'End') { KSET[k](kmax(k)); showTip(k, view); e.preventDefault(); }
      });
  }
  for (const b of btns) { const g = GEO.buttons[b], x = g.x - g.w / 2, y = g.y - g.h / 2;   // Taste antippen = drücken bzw. lösen; gedrückt heller mit Leuchtpunkt (wie im Plugin)
    const bg = el('g', {class:'fbtn', tabindex:'0', role:'switch', 'aria-label':`Taste ${BNAME[b]}`}, svgV);
    el('rect', {x:x - 12, y:y - 14, width:g.w + 24, height:g.h + 28, fill:'transparent'}, bg);
    const on = el('rect', {x:x + 2, y:y + 2, width:g.w - 4, height:g.h - 4, fill:'#c9ccd2', 'pointer-events':'none'}, bg);
    const led = el('circle', {cx:g.x, cy:g.y, r:3.2, fill:b === 'eq' ? '#3ec25a' : '#ffb02e', 'pointer-events':'none'}, bg);
    el('rect', {class:'fbring', x:x - 6, y:y - 6, width:g.w + 12, height:g.h + 12, fill:'none', 'pointer-events':'none'}, bg);
    const tog = () => { S.sw[b] = !S.sw[b]; render(); };
    bg.addEventListener('click', tog); bg.addEventListener('keydown', e => { if (e.key === 'Enter' || e.key === ' ') { tog(); e.preventDefault(); } });
    FBTN[b].push({on, led, g:bg}); }
  for (const i of slds) { const sx = GEO.sliders.x[i], T0 = GEO.sliders.top, B0 = GEO.sliders.bottom;   // Schieber: senkrecht ziehen (rastet in der Mitte), Mausrad, Pfeiltasten, Doppelklick = Raste
    const sg = el('g', {class:'fsl', tabindex:'0', role:'slider', 'aria-label':i < 9 ? `EQ ${GQN[i]}` : 'EQ LEVEL', 'aria-valuemin':'0', 'aria-valuemax':'10'}, svgV);
    el('rect', {class:'fhit', x:sx - 22, y:T0 - 16, width:44, height:B0 - T0 + 32, fill:'transparent'}, sg);
    const cap = el('g', {'pointer-events':'none'}, sg);
    el('rect', {x:sx - 12, y:-6, width:26, height:14, fill:'rgba(0,0,0,.35)'}, cap); el('rect', {x:sx - 13, y:-7, width:26, height:14, fill:'#1c1d20'}, cap);
    el('rect', {x:sx - 13, y:-1, width:26, height:2, fill:'#f2f2f2'}, cap); el('rect', {class:'fslring', x:sx - 16, y:-10, width:32, height:20, fill:'none'}, cap);
    cap._g = sg; FSL[i].push(cap);
    let st = null;
    sg.addEventListener('touchstart', e => e.preventDefault(), {passive:false});
    sg.addEventListener('pointerdown', e => { if (e.button > 0) return; const r = svgV.getBoundingClientRect(), vb = svgV.viewBox.baseVal;
      st = {x:e.clientX, y:e.clientY, v:S.geq[i], mode:'?', sc:(r.height / vb.height) || 1}; sg.setPointerCapture(e.pointerId); e.preventDefault(); });
    sg.addEventListener('pointermove', e => { if (!st) return; const dx = e.clientX - st.x, dy = st.y - e.clientY;
      if (st.mode === '?') { if (Math.abs(dy) > 4 && Math.abs(dy) >= Math.abs(dx)) st.mode = 'move'; else if (Math.abs(dx) > 10) st.mode = 'none'; }
      if (st.mode === 'move') { GSET(i, st.v + dy / st.sc / (B0 - T0) * 10 * (e.shiftKey ? 0.25 : 1), true); sg.classList.add('aktiv'); } });
    const end = () => { st = null; sg.classList.remove('aktiv'); };
    sg.addEventListener('pointerup', end); sg.addEventListener('pointercancel', end);
    sg.addEventListener('wheel', e => { e.preventDefault(); GSET(i, S.geq[i] + (e.deltaY < 0 ? 0.2 : -0.2)); }, {passive:false});
    sg.addEventListener('dblclick', () => GSET(i, 5));
    sg.addEventListener('keydown', e => { const sp = e.shiftKey ? 1 : 0.1, m = {ArrowUp:sp, ArrowRight:sp, ArrowDown:-sp, ArrowLeft:-sp, PageUp:1, PageDown:-1}[e.key];
      if (m !== undefined) GSET(i, S.geq[i] + m); else if (e.key === 'Home') GSET(i, 0); else if (e.key === 'End') GSET(i, 10); else return; e.preventDefault(); }); }
  return view;
}
let ftipK = null, ftipV = null;
function showTip(k, view) {
  for (const v of FVIEWS) if (v !== view || !k) v.tip.hidden = true;
  ftipK = k; ftipV = view; if (!k) return;
  const g = FRONT[k], vb = view.svg.viewBox.baseVal, box = view.box.getBoundingClientRect(), sc = box.width / vb.width;
  view.tip.textContent = `${FNAME[k]} ${fval(k)} (${fextra(k)})`;
  view.tip.style.left = ((g.x - vb.x) * sc) + 'px'; view.tip.style.top = Math.max(16, (g.y - vb.y - g.r * 1.45) * sc) + 'px'; view.tip.hidden = false; }
// PEAK-LED: x = mittlere Helligkeit der letzten 0,1 s aus dem Kern (0 … 1), null = aus; angezeigt mit der Wurzel, kurz nachleuchtend (wie im Plugin)
let ledV = 0;
window.SVT.led = x => { ledV = x === null || !Number.isFinite(x) ? 0 : Math.max(Math.min(1, Math.max(0, x)), ledV * 0.3); const a = Math.sqrt(ledV);
  for (const g of FLED) g.setAttribute('opacity', a > 0.02 ? a.toFixed(3) : '0'); };
const ALLSL = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9];
makeView($('frontbox'), $('frontsvg'), $('ftip'), KEYS, BTN, ALLSL, true);
// schmale Fenster: drei Ausschnitte untereinander
const ROWS = [{x0:0, w:410, keys:['gain'], btns:['bright', 'pad', 'uhi', 'ulo'], slds:[], jack:true, name:'Eingang, Tasten, GAIN'},
              {x0:410, w:680, keys:['bass', 'mid', 'freq', 'treb', 'master', 'tgain'], btns:[], slds:[], jack:false, name:'Klangregelung, MASTER, TUBE GAIN'},
              {x0:1090, w:670, keys:[], btns:['eq'], slds:ALLSL, jack:false, name:'Grafik-EQ'}];
const Y0 = 0, HH = GEO.h;   // volle Höhe: Schriftzüge AmpFett und SVT-3PRO stehen ganz oben
for (const r of ROWS) {
  const box = el2('div', 'fview', $('frontrows')); box.style.aspectRatio = `${r.w} / ${HH}`;
  const img = el2('img', '', box); img.src = IMGSRC; img.alt = ''; img.style.width = (GEO.w / r.w * 100) + '%'; img.style.left = (-r.x0 / r.w * 100) + '%'; img.style.top = (-Y0 / HH * 100) + '%';
  const sv = el('svg', {viewBox:`${r.x0} ${Y0} ${r.w} ${HH}`, role:'group', 'aria-label':`Frontplatte, ${r.name}`, preserveAspectRatio:'none'}, box);
  const tp = el2('div', 'ftip', box); tp.hidden = true;
  makeView(box, sv, tp, r.keys, r.btns, r.slds, r.jack);
}
function updFront() {
  for (const k of KEYS) { const g = FRONT[k], v = S.knobs[k];
    for (const ln of FPTR[k]) { ln.setAttribute('transform', `rotate(${ang(k, v)} ${g.x} ${g.y})`); ln._g.setAttribute('aria-valuenow', k === 'freq' ? String(v) : v.toFixed(1)); ln._g.setAttribute('aria-valuetext', k === 'freq' ? fval(k) : fval(k) + ' von 10'); } }
  for (const b of BTN) FBTN[b].forEach(q => { const on = !!S.sw[b]; q.on.setAttribute('visibility', on ? 'visible' : 'hidden'); q.led.setAttribute('visibility', on ? 'visible' : 'hidden');
    q.g.setAttribute('aria-checked', on); q.g.setAttribute('aria-label', `Taste ${BNAME[b]}: ${on ? 'ein' : 'aus'}`); });
  for (let i = 0; i < 10; i++) FSL[i].forEach(c => { const v = S.geq[i]; c.setAttribute('transform', `translate(0 ${slY(v).toFixed(2)})`); c._g.setAttribute('aria-valuenow', v.toFixed(1));
    c._g.setAttribute('aria-valuetext', v === 5 ? 'Mitte (Raste)' : v.toFixed(1).replace('.', ',') + ' von 10'); });
  if (ftipK && ftipV) showTip(ftipK, ftipV);
}

// ---------- Leiste, Einstellungen ----------
$('mRel').onclick = () => { S.mode = 'rel'; render(); };
$('mAbs').onclick = () => { S.mode = 'abs'; render(); };
$('showRef').checked = S.showRef; $('showRef').onchange = e => { S.showRef = e.target.checked; render(); };
$('avin').value = S.vin; $('avin').addEventListener('input', () => { S.vin = +$('avin').value; save(); });
$('aload').value = String(S.load); $('aload').onchange = e => { S.load = +e.target.value === 1 ? 1 : 0; render(); };
$('amidtp').value = String(S.midtp); $('amidtp').onchange = e => { S.midtp = +e.target.value === 1 ? 1 : 0; render(); };
$('aspk').value = String(S.spk); $('aspk').onchange = e => { S.spk = +e.target.value === 1 ? 1 : 0; render(); };
$('pMid').onclick = () => { for (const k of KEYS) S.knobs[k] = kdef(k); S.geq = S.geq.map(() => 5); render(); };
$('pFlat').onclick = () => { for (const k of ['bass', 'mid', 'treb']) S.knobs[k] = 5; S.sw.bright = false; S.sw.uhi = false; S.sw.ulo = false; S.geq = S.geq.map(() => 5); render(); };
$('snap').onclick = () => { cmp = { kn: {...S.knobs}, sw: {...S.sw}, gq: S.geq.slice() }; render(); };
$('unsnap').onclick = () => { cmp = null; render(); };
// Voreinstellungen mit Namen (im Browser)
const PKEY = 'svt3pro-presets';
let PRESETS; try { PRESETS = JSON.parse(localStorage.getItem(PKEY) || '[]'); if (!Array.isArray(PRESETS)) PRESETS = []; PRESETS = PRESETS.filter(q => q && typeof q === 'object' && typeof q.name === 'string' && q.name.trim()); } catch (e) { PRESETS = []; }
const psave = () => { try { localStorage.setItem(PKEY, JSON.stringify(PRESETS)); } catch (e) { $('pstatus').textContent = 'Speichern im Browser nicht möglich (Speicher voll oder gesperrt).'; } };
const pstate = () => ({ knobs: {...S.knobs}, sw: {...S.sw}, geq: S.geq.slice(), load: S.load, vin: S.vin });
function pclean(q) { const knobs = {}; for (const k of KEYS) knobs[k] = q && q.knobs && Number.isFinite(q.knobs[k]) ? kclamp(k, q.knobs[k]) : kdef(k);
  const sw = {}; for (const b of BTN) sw[b] = !!(q && isObj(q.sw) && q.sw[b]);
  const geq = Array.from({length: 10}, (_, i) => q && Array.isArray(q.geq) && Number.isFinite(q.geq[i]) ? gclamp(q.geq[i]) : 5);
  const r = { knobs, sw, geq, load: q && q.load === 1 ? 1 : 0 }; if (q && Number.isFinite(q.vin)) r.vin = Math.max(0, Math.min(3.7, q.vin)); return r; }
function papply(q) { const c = pclean(q); S.knobs = c.knobs; S.sw = c.sw; S.geq = c.geq; S.load = c.load; if (c.vin !== undefined) { S.vin = c.vin; $('avin').value = S.vin; $('avin').dispatchEvent(new Event('input')); } render(); }
function plist(selectName) { const sel = $('preset'); sel.innerHTML = '<option value="">– keine –</option>';
  PRESETS.forEach((q, i) => { const o = document.createElement('option'); o.value = String(i); o.textContent = q.name; sel.appendChild(o); });
  const i = PRESETS.findIndex(q => q.name === selectName); sel.value = i >= 0 ? String(i) : ''; $('pupd').disabled = $('pdel').disabled = sel.value === ''; $('pexp').disabled = PRESETS.length === 0; }
$('preset').onchange = e => { const v = e.target.value, q = v === '' ? null : PRESETS[+v]; $('pupd').disabled = $('pdel').disabled = !q; if (q) { papply(q); $('pstatus').textContent = `„${q.name}“ geladen.`; } };
$('psave').onclick = () => { const cur = $('preset').value === '' ? null : PRESETS[+$('preset').value]; let name = prompt('Name der Voreinstellung:', cur ? cur.name : ''); if (name === null) return; name = name.trim().slice(0, 60); if (!name) return;
  const i = PRESETS.findIndex(q => q.name === name);
  if (i >= 0) { if (!confirm(`„${name}“ gibt es schon. Überschreiben?`)) return; PRESETS[i] = { name, ...pstate() }; } else PRESETS.push({ name, ...pstate() });
  PRESETS.sort((a, b) => a.name.localeCompare(b.name, 'de')); psave(); plist(name); $('pstatus').textContent = `„${name}“ gespeichert.`; };
$('pupd').onclick = () => { const q = PRESETS[+$('preset').value]; if (!q) return; Object.assign(q, pstate()); psave(); $('pstatus').textContent = `„${q.name}“ überschrieben.`; };
$('pdel').onclick = () => { const i = +$('preset').value, q = PRESETS[i]; if (!q || !confirm(`„${q.name}“ löschen?`)) return; PRESETS.splice(i, 1); psave(); plist(''); $('pstatus').textContent = `„${q.name}“ gelöscht.`; };
$('pexp').onclick = () => { const blob = new Blob([JSON.stringify({ format: 'svt3pro-presets', version: 1, presets: PRESETS }, null, 1)], { type: 'application/json' }), url = URL.createObjectURL(blob), a = document.createElement('a');
  a.href = url; a.download = 'svt3pro-voreinstellungen.json'; document.body.appendChild(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(url), 60000); };
$('pimp').onclick = () => $('pfile').click();
@IMPORT@
plist('');
render();
let rz; window.addEventListener('resize', () => { clearTimeout(rz); rz = setTimeout(render, 120); });
})();
