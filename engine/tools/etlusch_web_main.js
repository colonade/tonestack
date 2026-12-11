(() => {
const $ = id => document.getElementById(id);
const NS = 'http://www.w3.org/2000/svg';
// ---------- Parameter wie im Plugin (engine/src/etlusch_params.hpp; etlusch_web.py prüft die Übereinstimmung) ----------
// k: 0 Zahl/Wahl, 2 Poti 0 … 10
const PD = __PD__;
const P = {}; ['AMP','PER','FB','MOD','MAN','RESO','LOWLIM','RANGE','CX','OUTS','LEVEL','OUT','QUAL'].forEach((k, i) => P[k] = i);
const DEF = PD.map(p => p.d);
const isObj = x => x && typeof x === 'object' && !Array.isArray(x);
// Rundung wie die Oberfläche des Plugins: Potis 0,05, RESO ganze kΩ, RANGE 5 Ω, OUTPUT 0,5 dB, sonst ganze Zahlen
const rnd = (i, v) => { const p = PD[i]; v = Math.max(p.lo, Math.min(p.hi, v)); return p.names ? Math.round(v) : p.k === 2 ? Math.round(v * 20) / 20 : i === P.RANGE ? Math.round(v / 5) * 5 : i === P.OUT ? Math.round(v * 2) / 2 : Math.round(v); };
function vclean(a) { a = Array.isArray(a) ? a : []; return PD.map((p, i) => { let v = typeof a[i] === 'number' ? a[i] : typeof a[i] === 'string' && a[i].trim() !== '' ? +a[i] : NaN; if (!Number.isFinite(v)) v = DEF[i]; return rnd(i, v); }); }
let S; try { S = JSON.parse(localStorage.getItem('etlusch-v1') || 'null'); } catch (e) { S = null; }
S = { v: vclean(isObj(S) ? S.v : null), showRef: !(isObj(S) && S.showRef === false) };
let cmp = null;
const save = () => { try { localStorage.setItem('etlusch-v1', JSON.stringify({ v: S.v, showRef: S.showRef })); } catch (e) {} };
const dec = (x, d) => x.toFixed(d).replace('.', ',');
const fmt = (x, d = 1) => (x >= 0 ? '+' : '−') + dec(Math.abs(x), d);
const fmtHz = f => !Number.isFinite(f) ? '…' : f >= 1000 ? dec(f / 1000, f >= 10000 ? 1 : 2).replace(/,?0+$/, '') + ' kHz' : f >= 10 ? Math.round(f) + ' Hz' : dec(f, f >= 1 ? 2 : 3) + ' Hz';
const GEO = __GEO__;
const CXV = [10e-9, 15e-9, 22e-9, 33e-9, 47e-9];
// Helligkeit im Lampenfenster aus dem Licht (wie etgui::glowOf)
const glowOf = l => l <= 1e-5 ? 0 : Math.max(0, Math.min(1, 1 + Math.log10(l / 0.3) / 3));
// live: Zustand aus der Wiedergabe (Audio-Kern) oder, ohne Wiedergabe, aus der eigenen Rechnung des Steuerteils (Lampe und LFO laufen auch ohne Ton)
const live = { playing: false, t: 0, pk: [0, 0], light: 0, ldr: [0, 0, 0, 0, 0, 0, 0, 0], hz: 0 };
window.ETQ = { current: () => S.v.slice(), snapshot: () => cmp ? cmp.slice() : null, onChange: null, peaks: null };

// ---------- Rechenkern im Hauptthread: Frequenzgang und Steuerteil ohne Wiedergabe ----------
const PX = { x: null, fs: 48000, last: 0 };
const wasmBin = () => { const b = $('wasmcore'); return Uint8Array.from(atob(b.textContent.trim()), c => c.charCodeAt(0)); };
const F0 = 20, F1 = 20000, NP = 160, FREQS = Array.from({length: NP}, (_, i) => F0 * Math.pow(F1 / F0, i / (NP - 1)));
const setT = (x, v) => { x.et_defaults(); new Float64Array(x.memory.buffer, x.et_target_buffer(), 64).set(v); };
// dB je Frequenz (Eingangs- zur Ausgangsbuchse L) beim Zustand der Fotowiderstände ldr; mod0: MODULATION 0
function plotCurve(v, ldr, mod0) { const x = PX.x; if (!x) return null; setT(x, v); new Float64Array(x.memory.buffer, x.et_live_buffer(), 10).set(ldr, 1);
  new Float64Array(x.memory.buffer, x.et_freq_buffer(), NP).set(FREQS); x.et_plot(NP, 0, mod0 ? 1 : 0); return Array.from(new Float64Array(x.memory.buffer, x.et_resp_buffer(), NP)); }
// Steuerteil im Hauptthread weiterrechnen (ohne Wiedergabe): Lampe und Fotowiderstände für Anzeige und Kurve
function simStep() { const x = PX.x; if (!x) return; const now = performance.now(); let n = Math.round(Math.min(0.25, Math.max(0, (now - PX.last) / 1000)) * PX.fs); PX.last = now;
  setT(x, S.v); x.et_set_target(); while (n > 0) { const k = Math.min(n, 8192); x.et_idle(k); n -= k; } x.et_take_peaks();
  const b = new Float64Array(x.memory.buffer, x.et_live_buffer(), 10); live.light = b[0]; live.ldr = Array.from(b.subarray(1, 9)); live.hz = b[9]; }
setTimeout(async () => { try { const r = await WebAssembly.instantiate(wasmBin(), { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } });
  const x = r.instance.exports; if (x._initialize) x._initialize(); setT(x, S.v); x.et_init(PX.fs); PX.x = x; PX.last = performance.now(); $('plotstatus').textContent = ''; simStep(); render(); loop(); }
  catch (e) { $('plotstatus').textContent = 'Der Rechenkern (WebAssembly) lässt sich in diesem Browser nicht laden.'; } }, 30);

// ---------- Diagramm ----------
let W = 1000, Ht = 300; const L = 58, R = 16, T = 14, B = 40;
const xOf = f => L + Math.log10(f / F0) / Math.log10(F1 / F0) * (W - L - R);
const fAt = x => F0 * Math.pow(F1 / F0, (x - L) / (W - L - R));
let yr = [-40, 10], yrKey = '';
const yOf = d => { const [a, b] = yr; return T + (b - Math.min(b, Math.max(a, d))) / (b - a) * (Ht - T - B); };
const svg = $('plot');
const el = (n, a, parent = svg) => { const e = document.createElementNS(NS, n); for (const k in a) e.setAttribute(k, a[k]); parent.appendChild(e); return e; };
const valAt = (c, f) => { const x = Math.log(f / F0) / Math.log(F1 / F0) * (NP - 1), i = Math.max(0, Math.min(NP - 2, Math.floor(x))), t = x - i; return c[i] + (c[i + 1] - c[i]) * t; };
const pathOf = arr => arr.map((d, i) => (i ? 'L' : 'M') + xOf(FREQS[i]).toFixed(1) + ' ' + yOf(d).toFixed(1)).join('');
function drawGrid() {
  svg.textContent = ''; const [a, b] = yr;
  el('rect', {x:L, y:T, width:W - L - R, height:Ht - T - B, fill:'var(--paper)'});
  for (let dd = 10; dd <= 10000; dd *= 10) for (let m = 1; m <= 9; m++) { const f = dd * m; if (f < F0 || f > F1) continue;
    el('line', {x1:xOf(f), x2:xOf(f), y1:T, y2:Ht - B, stroke: m === 1 ? 'var(--grid)' : 'var(--grid2)', 'stroke-width': m === 1 ? 1.2 : 1}); }
  const st = (b - a) > 60 ? 20 : 10;
  for (let d = a; d <= b; d += st) { el('line', {x1:L, x2:W - R, y1:yOf(d), y2:yOf(d), stroke: d === 0 ? 'var(--ink2)' : 'var(--grid)', 'stroke-width': d === 0 ? 1.2 : 1});
    const t = el('text', {x:L - 8, y:yOf(d) + 4, 'text-anchor':'end'}); t.textContent = d > 0 ? '+' + d : String(d).replace('-', '−'); }
  for (const f of [20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000]) { const t = el('text', {x:xOf(f), y:Ht - B + 20, 'text-anchor':'middle'}); t.textContent = f >= 1000 ? f / 1000 + 'k' : f; }
  const yl = el('text', {x:16, y:(T + Ht - B) / 2, 'text-anchor':'middle', transform:`rotate(-90 16 ${(T + Ht - B) / 2})`}); yl.textContent = 'dB';
  const xl = el('text', {x:(L + W - R) / 2, y:Ht - 4, 'text-anchor':'middle'}); xl.textContent = 'Frequenz (Hz)';
}
let hoverLine, curC = null, cmpC = null, refC = null, curP = null, refP = null, cmpP = null;
let rafR = 0; const requestRender = () => { if (!rafR) rafR = requestAnimationFrame(() => { rafR = 0; render(); }); };
// Bereich der dB-Achse: wächst während der Bewegung der Lampe nur, neu bei geänderten Reglern (die Achse springt nicht bei jedem Bild)
function fitRange(curves, key) { const all = curves.flat().filter(Number.isFinite); let hi = 10, lo = -40; for (const d of all) { hi = Math.max(hi, d + 3); lo = Math.min(lo, d - 3); }
  hi = Math.ceil(hi / 10) * 10; lo = Math.max(-80, Math.floor(lo / 10) * 10); if (key === yrKey) { lo = Math.min(lo, yr[0]); hi = Math.max(hi, yr[1]); } yrKey = key; return [lo, hi]; }
function layout() { const cw = svg.clientWidth || 1000;
  if (window.__plotH) { W = Math.max(600, Math.round(cw)); Ht = window.__plotH; } else if (window.__mobH) { W = Math.max(280, Math.round(cw)); Ht = window.__mobH; } else if (cw < 700) { W = 640; Ht = 400; } else { W = 1000; Ht = 300; }
  svg.setAttribute('viewBox', `0 0 ${W} ${Ht}`); svg.classList.toggle('sm', W === 640 && !window.__mobH); }
// Kurven neu rechnen und zeichnen (bei jeder Bewegung der Lampe)
function drawPlot() {
  const v = S.v, ldr = live.ldr; if (!PX.x) return; curC = plotCurve(v, ldr, false); cmpC = cmp ? plotCurve(cmp, ldr, false) : null; refC = S.showRef ? plotCurve(v, ldr, true) : null;
  const key = JSON.stringify(v) + '|' + JSON.stringify(cmp) + S.showRef + W + 'x' + Ht, y0 = yr.join(); yr = fitRange([curC || [], cmpC || [], refC || []], key); if (yr.join() !== y0) curP = null;
  if (!curP) { drawGrid(); refP = el('path', {fill:'none', stroke:'var(--ref)', 'stroke-width':1.8, 'stroke-dasharray':'4 4'}); cmpP = el('path', {fill:'none', stroke:'var(--cmp)', 'stroke-width':2.2, 'stroke-dasharray':'7 5'});
    curP = el('path', {fill:'none', stroke:'var(--curve)', 'stroke-width':3, 'stroke-linejoin':'round'}); hoverLine = el('line', {x1:0, x2:0, y1:T, y2:Ht - B, stroke:'var(--ink)', 'stroke-width':1, visibility:'hidden'}); }
  refP.setAttribute('d', refC ? pathOf(refC) : ''); cmpP.setAttribute('d', cmpC ? pathOf(cmpC) : ''); curP.setAttribute('d', pathOf(curC));
  updReadout(); }
let gridKey = '';
function updReadout() { const ro = $('readout'), v = S.v; let lo = 1e9, hi = 0; for (const r of live.ldr) if (r > 0) { const f = 1 / (2 * Math.PI * r * CXV[v[P.CX]]); lo = Math.min(lo, f); hi = Math.max(hi, f); }
  let mx = -999; if (curC) for (const d of curC) mx = Math.max(mx, d);
  const items = [['Betrieb', v[P.MAN] ? 'MANUAL' : 'LFO ' + fmtHz(lfoHz(v[P.PER] / 10))], ['Allpässe jetzt', hi > 0 ? fmtHz(lo) + ' … ' + fmtHz(hi) : '–'], ['Licht der Lampen', Math.round(live.light * 100) + ' %'], ['Größte Anhebung', curC ? fmt(mx) + ' dB' : '–']];
  if (ro.children.length !== items.length) { ro.textContent = ''; for (const [f] of items) ro.insertAdjacentHTML('beforeend', `<div class="ro"><div class="f">${f}</div><div class="v"></div></div>`); }
  items.forEach(([, t], i) => { const e = ro.children[i].querySelector('.v'); if (e.textContent !== t) e.textContent = t; }); }
function render() {
  updFront(); layout();
  const gk = W + 'x' + Ht + '|' + JSON.stringify(S.v) + '|' + JSON.stringify(cmp) + S.showRef; if (gk !== gridKey) { gridKey = gk; curP = null; }
  drawPlot();
  $('lgCmp').hidden = !cmp; $('unsnap').disabled = !cmp; $('alevel').value = String(S.v[P.LEVEL]); $('aqual').value = String(S.v[P.QUAL]); $('acx').value = String(S.v[P.CX]); $('aouts').value = String(S.v[P.OUTS]);
  save();
  if (window.ETQ.onChange) window.ETQ.onChange();
}
// LFO-Frequenz aus dem Kern (etlusch::lfoHz); NaN, solange er lädt
const lfoHz = x => PX.x ? PX.x.et_lfo_hz(x) : NaN;
const tip = $('tip');
svg.addEventListener('pointermove', e => {
  const r = svg.getBoundingClientRect(), x = (e.clientX - r.left) / r.width * W;
  if (!curC || x < L || x > W - R) { tip.style.display = 'none'; hoverLine && hoverLine.setAttribute('visibility', 'hidden'); return; }
  const f = fAt(x); let txt = `${fmtHz(f)}: ${fmt(valAt(curC, f))} dB`; if (cmpC) txt += ` · gemerkt ${fmt(valAt(cmpC, f))} dB`;
  tip.textContent = txt; tip.style.display = 'block';
  const bx = $('plotbox').getBoundingClientRect(); let left = e.clientX - bx.left + 12 + $('plotbox').scrollLeft; if (left + tip.offsetWidth > bx.width - 4 + $('plotbox').scrollLeft) left -= tip.offsetWidth + 24;
  tip.style.left = left + 'px'; tip.style.top = (e.clientY - bx.top + 12) + 'px';
  hoverLine.setAttribute('x1', x); hoverLine.setAttribute('x2', x); hoverLine.setAttribute('visibility', 'visible');
});
svg.addEventListener('pointerleave', () => { tip.style.display = 'none'; hoverLine && hoverLine.setAttribute('visibility', 'hidden'); });

// ---------- Frontplatte ----------
const KP = {amp:P.AMP, per:P.PER, fb:P.FB, mod:P.MOD, reso:P.RESO, low:P.LOWLIM, rng:P.RANGE};
const KNAME = {amp:'PHASING / AMPLITUDE', per:'OSC. PERIOD', fb:'FEEDBACK', mod:'MODULATION', reso:'Trimmer RESO (R60)', low:'Trimmer LOWLIM', rng:'Trimmer RANGE (R21)'};
const KNOB = Object.fromEntries(GEO.knobs.map(g => [g.k, g]));
// Knopfweg 0 … 1: RESO logarithmisch (10 … 470 kΩ), sonst linear
const u01 = k => { const i = KP[k], p = PD[i], v = S.v[i]; return i === P.RESO ? Math.log(v / GEO.reso.lo) / Math.log(GEO.reso.hi / GEO.reso.lo) : (v - p.lo) / (p.hi - p.lo); };
const fromU = (k, u) => { const i = KP[k], p = PD[i]; u = Math.max(0, Math.min(1, u)); return i === P.RESO ? GEO.reso.lo * Math.pow(GEO.reso.hi / GEO.reso.lo, u) : p.lo + (p.hi - p.lo) * u; };
const ang = k => -150 + 300 * u01(k);
const setV = (i, x) => { const n = rnd(i, x); if (n !== S.v[i]) { S.v[i] = n; requestRender(); } };
const kdrag = (k, u0, dy, touch) => fromU(k, u0 + dy / 220 * (touch ? 1.25 : 1));
const kstep = (k, dir, big) => fromU(k, u01(k) + dir * (big ? 0.1 : 0.02));
function fval(k) { const i = KP[k], v = S.v[i];
  switch (k) { case 'per': return `${dec(v, 2)} (LFO ${fmtHz(lfoHz(v / 10))})`; case 'mod': return `${dec(v, 2)} (${v <= 0 ? 'trocken' : v >= 10 ? 'nass, Vibrato' : 'Phasing'})`;
    case 'reso': return `${v} kΩ${v >= GEO.reso.osc ? ' (schwingt bei FEEDBACK 10 von selbst)' : ''}`; case 'rng': return `${v} Ω`; default: return dec(v, 2); } }
const KDEF = k => DEF[KP[k]];
const el2 = (tag, cls, parent) => { const n = document.createElement(tag); if (cls) n.className = cls; parent.appendChild(n); return n; };
const FPTR = {}, FGLOW = [], FSW = [];
Object.keys(KP).forEach(k => FPTR[k] = []);
const IMGSRC = document.querySelector('#frontbox img').src;
const inX = (x, r) => !r || (x >= r[0] && x <= r[1]);
let gid = 0;
function makeView(svgV, xr) {
  // Lampenfenster: Glühen (Verlauf rot → gelblich weiß) und Glühfaden
  if (inX(GEO.lamp.x, xr)) { const { x, y, r } = GEO.lamp, id = 'lg' + (gid++), defs = el('defs', {}, svgV), g = el('radialGradient', {id, cx:x, cy:y + 4, r, gradientUnits:'userSpaceOnUse'}, defs);
    const s0 = el('stop', {offset:'0'}, g), s1 = el('stop', {offset:'0.35'}, g), s2 = el('stop', {offset:'1', 'stop-opacity':'0'}, g);
    const c = el('circle', {cx:x, cy:y + 4, r:r - 1, fill:`url(#${id})`, opacity:'0', 'pointer-events':'none'}, svgV);
    const pts = Array.from({length: 11}, (_, k) => `${x - 6 + 1.2 * k},${y + 4 + (k % 2 ? 3 : -3)}`).join(' ');
    const fil = el('polyline', {points:pts, fill:'none', stroke:'#fff2c0', 'stroke-width':1.6, opacity:'0', 'pointer-events':'none'}, svgV); FGLOW.push({c, s0, s1, s2, fil}); }
  // Kippschalter LFO/MANUAL
  if (inX(GEO.sw.x, xr)) { const { x, y } = GEO.sw, sg = el('g', {class:'fsw', tabindex:'0', role:'switch', 'aria-label':'MODE: LFO oder MANUAL'}, svgV);
    el('rect', {x:x - 40, y:y - 56, width:80, height:112, fill:'transparent'}, sg); el('circle', {cx:x, cy:y, r:11, fill:'#2c2e2a'}, sg);
    const lev = el('line', {x1:x, y1:y, x2:x, y2:y - 34, stroke:'#d8d6cf', 'stroke-width':8, 'stroke-linecap':'round'}, sg), ball = el('circle', {cx:x, cy:y - 34, r:7, fill:'#f4f3ef'}, sg);
    const ring = el('circle', {class:'fswring', cx:x, cy:y, r:44, fill:'none', stroke:'transparent', 'stroke-width':2.5}, sg); FSW.push({sg, lev, ball, ring});
    const flip = () => setV(P.MAN, S.v[P.MAN] ? 0 : 1); sg.addEventListener('click', flip); sg.addEventListener('keydown', e => { if (e.key === 'Enter' || e.key === ' ') { flip(); e.preventDefault(); } }); }
  for (const k of Object.keys(KP)) { const g = KNOB[k]; if (!inX(g.x, xr)) continue; const big = g.r > 24;
    const grp = el('g', {class:'fk', 'data-k':k, tabindex:'0', role:'slider', 'aria-label':KNAME[k]}, svgV);
    el('circle', {class:'fhit', cx:g.x, cy:g.y, r:g.r * 1.35, fill:'transparent'}, grp);
    el('circle', {class:'fring', cx:g.x, cy:g.y, r:g.r + 6}, grp);
    const ln = el('g', {'shape-rendering':'geometricPrecision', 'pointer-events':'none'}, grp);
    if (big) { el('line', {x1:g.x, y1:g.y - g.r * 0.12, x2:g.x, y2:g.y - g.r * 0.58, stroke:'#1a1a1a', 'stroke-width':3.5, 'stroke-linecap':'round'}, ln); el('line', {x1:g.x, y1:g.y - g.r * 0.7, x2:g.x, y2:g.y - g.r * 0.95, stroke:'#f2eee0', 'stroke-width':3, 'stroke-linecap':'round'}, ln); }
    else { el('line', {x1:g.x, y1:g.y - g.r * 0.72, x2:g.x, y2:g.y + g.r * 0.72, stroke:'#3a3a36', 'stroke-width':4, 'stroke-linecap':'round'}, ln); el('line', {x1:g.x, y1:g.y - g.r * 0.72, x2:g.x, y2:g.y - g.r * 0.4, stroke:'#8a1c10', 'stroke-width':3, 'stroke-linecap':'round'}, ln); }
    ln._g = grp; FPTR[k].push(ln);
    let st = null;
    grp.addEventListener('touchstart', e => e.preventDefault(), {passive:false});
    grp.addEventListener('pointerdown', e => { if (e.button > 0) return; st = {x:e.clientX, y:e.clientY, u:u01(k), mode:'?'}; grp.setPointerCapture(e.pointerId); e.preventDefault(); });
    grp.addEventListener('pointermove', e => { if (!st) return; const dx = e.clientX - st.x, dy = st.y - e.clientY;
      if (st.mode === '?') { if (Math.abs(dy) > 6 && Math.abs(dy) >= Math.abs(dx)) st.mode = 'turn'; else if (Math.abs(dx) > 10) st.mode = 'none'; }
      if (st.mode === 'turn') { setV(KP[k], kdrag(k, st.u, dy, e.pointerType !== 'mouse')); grp.classList.add('aktiv'); } });
    const end = () => { if (!st) return; st = null; grp.classList.remove('aktiv'); };
    grp.addEventListener('pointerup', end); grp.addEventListener('pointercancel', () => { st = null; grp.classList.remove('aktiv'); });
    grp.addEventListener('wheel', e => { e.preventDefault(); setV(KP[k], kstep(k, e.deltaY < 0 ? 1 : -1, false)); }, {passive:false});
    grp.addEventListener('dblclick', () => setV(KP[k], KDEF(k)));
    grp.addEventListener('keydown', e => { const m = {ArrowUp:1, ArrowRight:1, ArrowDown:-1, ArrowLeft:-1, PageUp:2, PageDown:-2}[e.key];
      if (m !== undefined) { setV(KP[k], kstep(k, Math.sign(m), e.shiftKey || Math.abs(m) > 1)); e.preventDefault(); } else if (e.key === 'Home') { setV(KP[k], KDEF(k)); e.preventDefault(); } });
  }
}
makeView($('frontsvg'), null);
// schmale Fenster: drei Ausschnitte untereinander
const ROWS = [{x0:262, w:500, name:'Lampe, PHASING, OSC. PERIOD'}, {x0:760, w:430, name:'FEEDBACK, MODULATION, MODE'}, {x0:1190, w:400, name:'Trimmer'}];
const Y0 = 14, HH = GEO.H - 20;
for (const r of ROWS) {
  const box = el2('div', 'fview', $('frontrows')); box.style.aspectRatio = `${r.w} / ${HH}`;
  const img = el2('img', '', box); img.src = IMGSRC; img.alt = ''; img.style.width = (GEO.W / r.w * 100) + '%'; img.style.left = (-r.x0 / r.w * 100) + '%'; img.style.top = (-Y0 / HH * 100) + '%';
  const sv = el('svg', {viewBox:`${r.x0} ${Y0} ${r.w} ${HH}`, role:'group', 'aria-label':`Frontplatte, ${r.name}`, preserveAspectRatio:'none'}, box);
  makeView(sv, [r.x0, r.x0 + r.w]);
}
function updLamp() { const g = glowOf(live.light), gg = 0.25 + 0.6 * g, bb = 0.05 + 0.45 * g * g, col = (a, b, c) => `rgb(${Math.round(255 * a)},${Math.round(255 * b)},${Math.round(255 * c)})`;
  for (const o of FGLOW) { o.c.setAttribute('opacity', g.toFixed(3)); o.s0.setAttribute('stop-color', col(1, gg, bb)); o.s0.setAttribute('stop-opacity', (0.95).toFixed(2));
    o.s1.setAttribute('stop-color', col(1, gg * 0.8, bb * 0.6)); o.s1.setAttribute('stop-opacity', '0.58'); o.s2.setAttribute('stop-color', col(1, gg * 0.5, 0)); o.fil.setAttribute('opacity', Math.min(1, 1.4 * g).toFixed(3)); } }
function updFront() {
  for (const k in FPTR) { const g = KNOB[k]; for (const ln of FPTR[k]) { ln.setAttribute('transform', `rotate(${ang(k)} ${g.x} ${g.y})`); ln._g.setAttribute('aria-valuetext', fval(k)); } }
  const man = S.v[P.MAN] === 1; for (const o of FSW) { const y = GEO.sw.y + (man ? 34 : -34); o.lev.setAttribute('y2', y); o.ball.setAttribute('cy', y); o.sg.setAttribute('aria-checked', man); o.sg.setAttribute('aria-valuetext', man ? 'MANUAL' : 'LFO'); }
  updLamp(); if (window.ETQ.meters) window.ETQ.meters(live.pk);
}
// Bewegung: etwa 25 Bilder je Sekunde Lampe und Kurve; ohne Wiedergabe rechnet der Steuerteil hier, mit Wiedergabe kommen Lampe und Fotowiderstände vom Audio-Kern
let lastF = 0;
function loop(t) { requestAnimationFrame(loop); if (document.hidden || !PX.x || (t || 0) - lastF < 38) return; lastF = t || 0;
  if (live.playing && performance.now() - live.t > 500) { live.playing = false; live.pk = [0, 0]; PX.last = performance.now(); }
  if (!live.playing) simStep(); updLamp(); drawPlot(); if (window.ETQ.meters) window.ETQ.meters(live.pk); }
window.ETQ.peaks = p => { if (!p) { live.playing = false; live.pk = [0, 0]; PX.last = performance.now(); return; }
  live.playing = true; live.t = performance.now(); live.pk = [p[0], p[1]]; live.light = p[2]; live.ldr = p.slice(3, 11); live.hz = p[11]; };

// ---------- Leiste, Einstellungen ----------
{ const sel = $('alevel'); for (let d = 20; d >= -20; d -= 2) { const o = document.createElement('option'); o.value = String(d); o.textContent = (d > 0 ? '+' : d < 0 ? '−' : '') + Math.abs(d) + ' dBu' + (d === 0 ? ' (Grundstellung)' : ''); sel.appendChild(o); }
  if (S.v[P.LEVEL] % 2) S.v[P.LEVEL] = 0; sel.value = String(S.v[P.LEVEL]); sel.onchange = e => { setV(P.LEVEL, +e.target.value); render(); }; }
{ const sel = $('acx'); PD[P.CX].names.forEach((n, i) => { const o = document.createElement('option'); o.value = String(i); o.textContent = n.replace('nF', 'nF') + (i === DEF[P.CX] ? ' (bestücktes Board)' : ''); sel.appendChild(o); }); sel.onchange = e => { setV(P.CX, +e.target.value); render(); }; }
$('aqual').value = String(S.v[P.QUAL]); $('aqual').onchange = e => { setV(P.QUAL, +e.target.value); render(); };
$('aouts').value = String(S.v[P.OUTS]); $('aouts').onchange = e => { setV(P.OUTS, +e.target.value); render(); };
$('showRef').checked = S.showRef; $('showRef').onchange = e => { S.showRef = e.target.checked; render(); };
$('pMid').onclick = () => { const lv = S.v[P.LEVEL]; S.v = vclean(DEF); S.v[P.LEVEL] = lv; render(); };
$('pFlat').onclick = () => { S.v[P.MOD] = 0; render(); };
$('snap').onclick = () => { cmp = S.v.slice(); render(); };
$('unsnap').onclick = () => { cmp = null; render(); };
// Voreinstellungen mit Namen (im Browser)
const PKEY = 'etlusch-presets';
const pok = q => q && typeof q === 'object' && typeof q.name === 'string' && q.name.trim() && Array.isArray(q.v);
let PRESETS; try { PRESETS = JSON.parse(localStorage.getItem(PKEY) || '[]'); if (!Array.isArray(PRESETS)) PRESETS = []; PRESETS = PRESETS.filter(pok); } catch (e) { PRESETS = []; }
const psave = () => { try { localStorage.setItem(PKEY, JSON.stringify(PRESETS)); } catch (e) { $('pstatus').textContent = 'Speichern im Browser nicht möglich (Speicher voll oder gesperrt).'; } };
const pstate = () => ({ v: S.v.slice() });
function papply(q) { S.v = vclean(q.v); render(); }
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
$('pexp').onclick = () => { const blob = new Blob([JSON.stringify({ format: 'etlusch-presets', version: 1, presets: PRESETS }, null, 1)], { type: 'application/json' }), url = URL.createObjectURL(blob), a = document.createElement('a');
  a.href = url; a.download = 'etlusch-voreinstellungen.json'; document.body.appendChild(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(url), 60000); };
$('pimp').onclick = () => $('pfile').click();
$('pfile').onchange = async e => { const f = e.target.files[0]; e.target.value = ''; if (!f) return;
  if (f.size > 5e6) { $('pstatus').textContent = 'Datei zu groß für Voreinstellungen (über 5 MB).'; return; }
  try { const j = JSON.parse(await f.text()); const list = Array.isArray(j) ? j : j && Array.isArray(j.presets) ? j.presets : null; if (!list) throw new Error('kein Voreinstellungs-Format');
    let n = 0, cut = Math.max(0, list.length - 500); const names = new Set(PRESETS.map(x => x.name)); for (const q of list.slice(0, 500)) { if (PRESETS.length >= 1000) { cut++; continue; } if (!q || typeof q.name !== 'string' || !Array.isArray(q.v)) continue; let name = q.name.trim().slice(0, 60) || 'Import'; let k = 2; const base = name.slice(0, 54); while (names.has(name)) name = `${base} (${k++})`; names.add(name);
      PRESETS.push({ name, v: vclean(q.v) }); n++; }
    PRESETS.sort((a, b) => a.name.localeCompare(b.name, 'de')); psave(); plist(''); $('pstatus').textContent = (n ? `${n} Voreinstellung${n === 1 ? '' : 'en'} importiert.` : 'Keine gültigen Voreinstellungen in der Datei.') + (cut ? ` ${cut} nicht übernommen (höchstens 500 je Datei und 1000 insgesamt).` : '');
  } catch (err) { $('pstatus').textContent = 'Import nicht möglich: ' + (err && err.message ? err.message : 'Datei nicht lesbar.'); } };
plist('');
// Aussteuerung in der Leiste
window.ETQ.meters = pk => { const rows = document.querySelectorAll('#drive .stg');
  rows.forEach((r, k) => { const a = Math.min(1.2, pk[k] || 0), i = r.querySelector('i'), sv = r.querySelector('.sv'); const w = (Math.min(1, a / 1.2) * 100).toFixed(1) + '%'; if (i.style.width !== w) i.style.width = w;
    const over = a >= 0.99; i.classList.toggle('over', over); sv.classList.toggle('over', over); const t = a < 0.001 ? '–' : Math.round(a * 100) + ' %'; if (sv.textContent !== t) sv.textContent = t; }); };
render();
let rz; window.addEventListener('resize', () => { clearTimeout(rz); rz = setTimeout(() => { gridKey = ''; render(); }, 120); });
})();
