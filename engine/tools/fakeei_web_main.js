(() => {
const $ = id => document.getElementById(id);
const NS = 'http://www.w3.org/2000/svg';
// ---------- Parameter wie im Plugin (engine/src/fakeei_params.hpp; fakeei_web.py prüft die Übereinstimmung) ----------
// k: 0 Zahl/Wahl, 1 Firmware-Regler 0 … 127, 2 Poti 0 … 10
const PD = __PD__;
const P = {}; ['MCUT','MRES','MLEV','PAN','MPOLE','MTYPE','SCUT','SRES','SLEV','SPOLE','STYPE','LINK','INV','MODE','WAVE','DEST','TCUT','TRES','DEPTH','RATE','LRPH','ATT','DEC','SUS','REL','TRIG',
  'CLK','TEMPO','BEAT','TRIP','PHON','PHSPD','PHDEP','DISON','DISOUT','MINP','SINP','HIGH','LOW','MAIN','ROUTE','LEVEL','OUT','QUAL','BYPASS'].forEach((k, i) => P[k] = i);
const NPAR = PD.length;
const DEF = PD.map(p => p.d); DEF[P.CLK] = 1;   // ohne Host: Takt aus TEMPO (BPM), Grundstellung 120
// QUALITÄT auf der Seite in der Grundstellung 2× (im Plugin ab 1.6 4×): 4× braucht im Browser etwa 40 % eines Kerns, auf schwachen Geräten zu viel
DEF[P.QUAL] = 0;
const isObj = x => x && typeof x === 'object' && !Array.isArray(x);
function vclean(a) { a = Array.isArray(a) ? a : []; return PD.map((p, i) => { let v = typeof a[i] === 'number' ? a[i] : typeof a[i] === 'string' && a[i].trim() !== '' ? +a[i] : NaN; if (!Number.isFinite(v)) v = DEF[i]; v = Math.max(p.lo, Math.min(p.hi, v));
  if (p.names) v = Math.round(v); else if (p.k === 1) v = Math.round(v * 100) / 100; else if (p.k === 2) v = Math.round(v * 20) / 20; else v = Math.round(v);
  if (i === P.CLK && v === 2) v = 1; if (i === P.TRIG) v = 0; return v; }); }
// bis 1.0 hieß die Seite „Kaskade 42“: deren Einstellung und Voreinstellungen übernehmen, solange unter dem neuen Namen noch nichts gespeichert ist
let S; try { S = JSON.parse(localStorage.getItem('fakeei-mfc42-v1') || localStorage.getItem('kaskade-42-v1') || 'null'); } catch (e) { S = null; }
S = { v: vclean(isObj(S) ? S.v : null), showRef: !(isObj(S) && S.showRef === false) };
let cmp = null;
const save = () => { try { localStorage.setItem('fakeei-mfc42-v1', JSON.stringify({ v: S.v, showRef: S.showRef })); } catch (e) {} };
const dec = (x, d) => x.toFixed(d).replace('.', ',');
const fmt = (x, d = 1) => (x >= 0 ? '+' : '−') + dec(Math.abs(x), d);
// Firmware-Regler stufenlos (ab 1.4): ganze Werte ohne, sonst mit einer Nachkommastelle
const kn = v => Number.isInteger(v) ? String(v) : dec(v, 1);
const fmtHz = f => f >= 1000 ? dec(f / 1000, f >= 10000 ? 1 : 2).replace(/,?0+$/, '') + ' kHz' : Math.round(f) + ' Hz';
const fOf = v => 20 * Math.pow(1000, v / 127);   // geschätzte Kennlinie CUTOFF (mfc::Fw)
const tOf = v => 0.002 * Math.pow(2500, v / 127);   // A/D/R (geschätzt)
// Pegel-VCA (SSM2164, −33 mV/dB, 12-Bit-DAC bis 2,5 V) bei Reglerweg v/127, Verstärkung = Weg² (wie mfc::Law::cvLev); null = praktisch aus
const levDb = v => { const g = (v / 127) * (v / 127); if (g <= 0) return null; const st = 2.5 / 4096, cv = Math.min(2.5, Math.round(-20 * 0.033 * Math.log10(g) / st) * st), db = -cv / 0.033; return db < -60 ? null : db; };
const live = { tempo: 120, mod: 0, phase: 0, rate: 1, pk: [0, 0, 0] };
window.FEQ = { current: () => S.v.slice(), snapshot: () => cmp ? cmp.slice() : null, onChange: null, peaks: null };

// ---------- Rechenkern für das Diagramm (eigene WebAssembly-Instanz im Hauptthread) ----------
const PX = { x: null };
const wasmBin = () => { const b = $('wasmcore'); return Uint8Array.from(atob(b.textContent.trim()), c => c.charCodeAt(0)); };
const F0 = 20, F1 = 20000, NP = 160, FREQS = Array.from({length: NP}, (_, i) => F0 * Math.pow(F1 / F0, i / (NP - 1)));
function plotCurve(v, ch) {   // dB je Frequenz: Kanal 0 Mono, 1 Stereo (mit EQ), 2 nur EQ; null solange der Kern lädt
  const x = PX.x; if (!x) return null; x.fe_defaults(); new Float64Array(x.memory.buffer, x.fe_target_buffer(), 64).set(v);
  new Float64Array(x.memory.buffer, x.fe_freq_buffer(), NP).set(FREQS); x.fe_plot(NP, ch);
  return Array.from(new Float64Array(x.memory.buffer, x.fe_resp_buffer(), NP)); }
// schwingen die Kanäle ohne Modulation von selbst? [Mono, Stereo]; null solange der Kern lädt
function oscOf(v) { const x = PX.x; if (!x) return null; x.fe_defaults(); new Float64Array(x.memory.buffer, x.fe_target_buffer(), 64).set(v); return [x.fe_osc(0) === 1, x.fe_osc(1) === 1]; }
setTimeout(async () => { try { const r = await WebAssembly.instantiate(wasmBin(), { wasi_snapshot_preview1: { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0, proc_exit: () => {} } });
  const x = r.instance.exports; if (x._initialize) x._initialize(); PX.x = x; $('plotstatus').textContent = ''; render(); }
  catch (e) { $('plotstatus').textContent = 'Der Rechenkern (WebAssembly) lässt sich in diesem Browser nicht laden.'; } }, 30);

// ---------- Diagramm ----------
let W = 1000, Ht = 300; const L = 58, R = 16, T = 14, B = 40;
const xOf = f => L + Math.log10(f / F0) / Math.log10(F1 / F0) * (W - L - R);
const fAt = x => F0 * Math.pow(F1 / F0, (x - L) / (W - L - R));
let yr = [-30, 10];
function fitRange(curves) { const all = curves.flat().filter(Number.isFinite); let hi = 10, lo = -30; for (const d of all) { hi = Math.max(hi, d + 3); lo = Math.min(lo, d - 3); }
  hi = Math.ceil(hi / 10) * 10; lo = Math.max(-80, Math.floor(lo / 10) * 10); return [lo, hi]; }
const yOf = d => { const [a, b] = yr; return T + (b - Math.min(b, Math.max(a, d))) / (b - a) * (Ht - T - B); };
const svg = $('plot');
const el = (n, a, parent = svg) => { const e = document.createElementNS(NS, n); for (const k in a) e.setAttribute(k, a[k]); parent.appendChild(e); return e; };
const zeiger = (par, a) => { const w = +a['stroke-width'] || 3, o = a['stroke-opacity'] === undefined ? 1 : +a['stroke-opacity'];
  el('line', {...a, 'stroke-width':w * 1.5, 'stroke-opacity':0.28 * o, 'stroke-linecap':'round'}, par); return el('line', {...a, 'stroke-linecap':'round'}, par); };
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
// wirksame Polzahl (wie mfc::routeOf): Mono 8 Pole sperrt den Stereokanal, Stereo 4 Pole den Monokanal
const effM = v => v[P.MPOLE] === 3 ? 3 : v[P.SPOLE] === 2 ? 0 : v[P.MPOLE];
const effS = v => v[P.MPOLE] === 3 ? 0 : v[P.SPOLE];
const stCut = v => v[P.LINK] ? (v[P.INV] ? 127 - v[P.MCUT] : v[P.MCUT]) : v[P.SCUT];
let hoverLine, curC = null, cmpC = null, refC = null;
let rafR = 0; const requestRender = () => { if (!rafR) rafR = requestAnimationFrame(() => { rafR = 0; render(); }); };
const PN = ['aus', '2 Pole', '4 Pole', '8 Pole'], TN = ['Tiefpass', 'Hochpass', 'Bandpass', 'Kerbfilter'];
function render() {
  updFront();
  const cw = svg.clientWidth || 1000;
  if (window.__plotH) { W = Math.max(600, Math.round(cw)); Ht = window.__plotH; } else if (window.__mobH) { W = Math.max(280, Math.round(cw)); Ht = window.__mobH; } else if (cw < 700) { W = 640; Ht = 400; } else { W = 1000; Ht = 300; }
  svg.setAttribute('viewBox', `0 0 ${W} ${Ht}`); svg.classList.toggle('sm', W === 640 && !window.__mobH);
  const v = S.v, ch = v[P.ROUTE] === 1 ? 0 : 1; curC = plotCurve(v, ch); cmpC = cmp ? plotCurve(cmp, cmp[P.ROUTE] === 1 ? 0 : 1) : null; refC = S.showRef ? plotCurve(v, v[P.ROUTE] === 2 ? 0 : 2) : null;
  yr = fitRange([curC || [], cmpC || [], refC || []]);
  drawGrid();
  if (curC) {
    if (refC) el('path', {d:pathOf(refC), fill:'none', stroke:'var(--ref)', 'stroke-width':1.8, 'stroke-dasharray':'4 4'});
    if (cmpC) el('path', {d:pathOf(cmpC), fill:'none', stroke:'var(--cmp)', 'stroke-width':2.2, 'stroke-dasharray':'7 5'});
    el('path', {d:pathOf(curC), fill:'none', stroke:'var(--curve)', 'stroke-width':3, 'stroke-linejoin':'round'});
    const cut = ch === 0 ? v[P.MCUT] : stCut(v), on = ch === 0 ? effM(v) : effS(v);
    if (on) { const x = xOf(fOf(cut)); el('line', {x1:x, x2:x, y1:T, y2:Ht - B, stroke:'#a87c28', 'stroke-width':1.4, 'stroke-dasharray':'2 4'}); const t = el('text', {x:x + 5, y:T + 14}); t.textContent = 'CUTOFF ' + fmtHz(fOf(cut)) + ' (geschätzt)'; }
  }
  hoverLine = el('line', {x1:0, x2:0, y1:T, y2:Ht - B, stroke:'var(--ink)', 'stroke-width':1, visibility:'hidden'});
  const ro = $('readout'); ro.textContent = '';
  if (curC) { const m = effM(v), s = effS(v), osc = oscOf(v) || [false, false], so = ' – <b>schwingt von selbst</b> (die Kurve zeigt nur eine endliche Spitze)';
    ro.insertAdjacentHTML('beforeend', `<div class="ro wide"><div class="f">Monokanal</div><div class="v">${m ? PN[m] + ' ' + TN[v[P.MTYPE]] + ', ' + fmtHz(fOf(v[P.MCUT])) + (osc[0] ? so : '') : (v[P.MPOLE] ? 'gesperrt (Stereo 4 Pole)' : 'Filter aus')}</div></div>`);
    ro.insertAdjacentHTML('beforeend', `<div class="ro wide"><div class="f">Stereokanal</div><div class="v">${s ? PN[s] + ' ' + TN[v[P.STYPE]] + ', ' + fmtHz(fOf(stCut(v))) + (osc[1] ? so : '') : (v[P.SPOLE] ? 'gesperrt (Mono 8 Pole)' : 'Filter aus')}</div></div>`);
    let mx = -999; for (const d of curC) mx = Math.max(mx, d); ro.insertAdjacentHTML('beforeend', `<div class="ro"><div class="f">Größte Anhebung</div><div class="v">${fmt(mx)} dB</div></div>`); }
  $('lgCmp').hidden = !cmp; $('unsnap').disabled = !cmp; $('alevel').value = String(v[P.LEVEL]); $('aqual').value = String(v[P.QUAL]);
  $('lgRef').textContent = v[P.ROUTE] === 2 ? 'Monokanal (bei „beide Kanäle“)' : 'Filter aus (nur EQ)';
  save();
  if (window.FEQ.onChange) window.FEQ.onChange();
}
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
const GEO = __GEO__;
const KP = {mcut:P.MCUT, mres:P.MRES, mlev:P.MLEV, pan:P.PAN, minp:P.MINP, scut:P.SCUT, sres:P.SRES, slev:P.SLEV, sinp:P.SINP, depth:P.DEPTH, rate:P.RATE, lrph:P.LRPH,
  att:P.ATT, dec:P.DEC, sus:P.SUS, rel:P.REL, phspd:P.PHSPD, phdep:P.PHDEP, disout:P.DISOUT, high:P.HIGH, low:P.LOW, main:P.MAIN};
const KNAME = {mcut:'Mono CUTOFF', mres:'Mono RESONANCE', mlev:'Mono LEVEL', pan:'Mono PAN', minp:'Mono INPUT', scut:'Stereo CUTOFF', sres:'Stereo RESONANCE', slev:'Stereo LEVEL', sinp:'Stereo INPUT',
  depth:'DEPTH', rate:'RATE', lrph:'L-R PHASE', att:'ATTACK', dec:'DECAY', sus:'SUSTAIN', rel:'RELEASE', phspd:'PHASER SPEED', phdep:'PHASER DEPTH', disout:'DISTORTION OUTPUT', high:'EQ HIGH', low:'EQ LOW', main:'MAIN VOLUME'};
const BNAME = {mp2:'Mono 2 Pole', mp4:'Mono 4 Pole', mp8:'Mono 8 Pole', mlp:'Mono Tiefpass', mhp:'Mono Hochpass', mbp:'Mono Bandpass', mnt:'Mono Kerbfilter', sp2:'Stereo 2 Pole', sp4:'Stereo 4 Pole',
  slp:'Stereo Tiefpass', shp:'Stereo Hochpass', sbp:'Stereo Bandpass', snt:'Stereo Kerbfilter', link:'LINK', inv:'INVERT', lfo:'LFO', env:'ENVELOPE', wave:'WAVE (Wellenform weiterschalten)',
  dest:'DESTINATION (Mono/Stereo)', tcut:'Modulation auf CUTOFF', tres:'Modulation auf RESONANCE', trig:'TRIGGER (gedrückt halten)', tap:'TAP (Tempo antippen)', clk:'CLOCK (RATE oder BPM)',
  b0:'BEAT 2/1', b1:'BEAT 1/1', b2:'BEAT 1/2', b3:'BEAT 1/4', b4:'BEAT 1/8', b5:'BEAT 1/16', trip:'Triole', phon:'PHASER', dison:'DISTORTION', route:'INPUT ROUTING'};
const KNOB = Object.fromEntries(GEO.knobs.map(g => [g.k, g])), BTN = Object.fromEntries(GEO.buttons.map(g => [g.k, g])), LED = Object.fromEntries(GEO.leds.map(g => [g.k, g]));
const u01 = k => { const p = PD[KP[k]]; return (S.v[KP[k]] - p.lo) / (p.hi - p.lo); };
const ang = k => -150 + 300 * u01(k);
const setV = (i, x) => { const p = PD[i]; let n = Math.max(p.lo, Math.min(p.hi, x)); n = p.names ? Math.round(n) : p.k === 1 ? Math.round(n * 100) / 100 : p.k === 2 ? Math.round(n * 20) / 20 : Math.round(n);
  if (n !== S.v[i]) { S.v[i] = n; requestRender(); } };
const kval = k => S.v[KP[k]];
const kdrag = (k, v0, dy, touch) => { const p = PD[KP[k]], f = touch ? 1.25 : 1; return v0 + dy * (p.hi - p.lo) / 220 * f; };
// Drehen an RATE schaltet auf freien Takt (Anleitung S. 15; ab 1.6 wie im Plugin)
const setK = (k, x) => { if (KP[k] === P.RATE && S.v[P.CLK] !== 0) setV(P.CLK, 0); setV(KP[k], x); };
const kstep = (k, dir, big) => { const p = PD[KP[k]]; return kval(k) + dir * (p.k === 1 ? (big ? 8 : 1) : (big ? 1 : 0.1)); };
function fval(k) { const i = KP[k], v = S.v[i];
  switch (k) { case 'mcut': case 'scut': return `${kn(v)} (etwa ${fmtHz(fOf(v))}, geschätzt)`; case 'pan': return v === 64 ? '64 (Mitte)' : `${kn(v)} (${v < 64 ? 'links' : 'rechts'})`;
    case 'depth': return `${kn(v)} (${v === 64 ? 'keine Modulation' : fmt(v - 64, Number.isInteger(v) ? 0 : 1)})`; case 'lrph': return `${kn(v)} (${Math.round(v * 180 / 127)}°)`;
    case 'rate': return `${kn(v)} (${dec(0.05 * Math.pow(400, v / 127), 2)} Hz bei freiem Takt, geschätzt)`; case 'att': case 'dec': case 'rel': { const t = tOf(v); return `${kn(v)} (${t < 1 ? Math.round(t * 1000) + ' ms' : dec(t, 2) + ' s'})`; }
    case 'phspd': return `${kn(v)} (${dec(0.05 * Math.pow(200, v / 127), 2)} Hz, geschätzt)`;
    case 'disout': case 'mlev': case 'slev': { const g = levDb(v); return g === null ? `${kn(v)} (aus)` : `${kn(v)} (${fmt(g)} dB)`; }
    default: return PD[i].k === 2 ? dec(v, 2) : PD[i].k === 1 ? kn(v) : String(v); } }
const KDEF = k => DEF[KP[k]];
// Tasten wie im Plugin (fakeeigui.hpp): Polzahl nochmals drücken schaltet den Kanal ab; Mono 8 und Stereo 4 belegen dieselben Zellen – die zuletzt gewählte gilt
let taps = [], trigHeld = false;
function press(b) { const v = S.v, flip = i => setV(i, v[i] ? 0 : 1);
  const mp = {mp2:1, mp4:2, mp8:3}[b], sp = {sp2:1, sp4:2}[b], mt = ['mlp', 'mhp', 'mbp', 'mnt'].indexOf(b), st = ['slp', 'shp', 'sbp', 'snt'].indexOf(b), bt = ['b0', 'b1', 'b2', 'b3', 'b4', 'b5'].indexOf(b);
  if (mp) { if (v[P.MPOLE] === mp && effM(v) === mp) setV(P.MPOLE, 0); else { setV(P.MPOLE, mp); if (mp < 3 && v[P.SPOLE] === 2) setV(P.SPOLE, 1); } }
  else if (sp) { if (v[P.SPOLE] === sp && effS(v) === sp) setV(P.SPOLE, 0); else { setV(P.SPOLE, sp); if (v[P.MPOLE] === 3) setV(P.MPOLE, 2); } }
  else if (mt >= 0) setV(P.MTYPE, mt); else if (st >= 0) setV(P.STYPE, st); else if (bt >= 0) setV(P.BEAT, bt);
  else switch (b) {
    case 'link': flip(P.LINK); break; case 'inv': flip(P.INV); break;
    case 'lfo': setV(P.MODE, v[P.MODE] === 1 ? 0 : 1); break; case 'env': setV(P.MODE, v[P.MODE] === 2 ? 0 : 2); break;
    case 'wave': setV(P.WAVE, (v[P.WAVE] + 1) % 4); break; case 'dest': flip(P.DEST); break; case 'tcut': flip(P.TCUT); break; case 'tres': flip(P.TRES); break;
    // TAP: Tempo aus dem Abstand der letzten zwei Anschläge, ganze BPM (Anleitung S. 15; ab 1.6 wie im Plugin)
    case 'tap': { const now = performance.now() / 1000; if (taps.length && now - taps[taps.length - 1] > 2) taps = []; taps.push(now); if (taps.length > 2) taps.shift();
      if (taps.length === 2) { const bpm = 60 / (taps[1] - taps[0]); if (bpm >= 30 && bpm <= 300) { setV(P.TEMPO, Math.round(bpm)); setV(P.CLK, 1); } } break; }
    case 'clk': setV(P.CLK, v[P.CLK] === 0 ? 1 : 0); break;
    case 'trip': flip(P.TRIP); break; case 'phon': flip(P.PHON); break; case 'dison': flip(P.DISON); break;
    case 'route': setV(P.ROUTE, (v[P.ROUTE] + 1) % 3); break; } }
// Leuchte: 0 aus, sonst Helligkeit; negativ = gewählt, aber gesperrt
function led(k) { const v = S.v, b = x => x ? 1 : 0;
  const mp = {mp2:1, mp4:2, mp8:3}[k], sp = {sp2:1, sp4:2}[k]; if (mp) return v[P.MPOLE] === mp ? (effM(v) === mp ? 1 : -1) : 0; if (sp) return v[P.SPOLE] === sp ? (effS(v) === sp ? 1 : -1) : 0;
  const mt = ['mlp', 'mhp', 'mbp', 'mnt'].indexOf(k), st = ['slp', 'shp', 'sbp', 'snt'].indexOf(k), bt = ['b0', 'b1', 'b2', 'b3', 'b4', 'b5'].indexOf(k), wv = ['wtri', 'wsqr', 'wsaw', 'wrnd'].indexOf(k), rt = ['rst', 'rmono', 'rboth'].indexOf(k), ck = ['crate', 'cbpm', 'chost'].indexOf(k);
  if (mt >= 0) return b(v[P.MTYPE] === mt); if (st >= 0) return b(v[P.STYPE] === st); if (bt >= 0) return b(v[P.BEAT] === bt); if (wv >= 0) return b(v[P.WAVE] === wv); if (rt >= 0) return b(v[P.ROUTE] === rt); if (ck >= 0) return b(v[P.CLK] === ck);
  switch (k) { case 'link': return b(v[P.LINK]); case 'inv': return v[P.INV] ? (v[P.LINK] ? 1 : -1) : 0; case 'lfo': return b(v[P.MODE] === 1); case 'env': return b(v[P.MODE] === 2);
    case 'tcut': return b(v[P.TCUT]); case 'tres': return b(v[P.TRES]); case 'trig': return b(trigHeld); case 'tap': return live.playing && tapPhase() < Math.max(0.15, 0.07 * (S.v[P.CLK] === 0 ? live.rate : live.tempo / 60)) ? 1 : 0;
    case 'trip': return b(v[P.TRIP]); case 'phon': return b(v[P.PHON]); case 'dison': return b(v[P.DISON]); case 'dmono': return b(v[P.DEST] === 0); case 'dster': return b(v[P.DEST] === 1);
    case 'mod': return live.playing && (v[P.MODE] || live.mod > 0.001) ? Math.max(0.1, live.mod) : 0; case 'pk': return live.pk[1] >= 0.99 ? 1 : 0; default: return 0; } }
const btnOn = k => { const l = led(k); return l > 0; };
const el2 = (tag, cls, parent) => { const n = document.createElement(tag); if (cls) n.className = cls; parent.appendChild(n); return n; };
const FVIEWS = [], FPTR = {}, FBTN = {}, FLED = {}, FDISP = [];
Object.keys(KP).forEach(k => FPTR[k] = []); Object.keys(BTN).forEach(b => FBTN[b] = []); Object.keys(LED).forEach(l => FLED[l] = []);
const IMGSRC = document.querySelector('#frontbox img').src;
const inX = (x, r) => !r || (x >= r[0] && x <= r[1]);
function makeView(box, svgV, xr) {
  const view = {box, svg: svgV}; FVIEWS.push(view);
  for (const k of Object.keys(KP)) { const g = KNOB[k]; if (!inX(g.x, xr)) continue;
    const grp = el('g', {class:'fk', 'data-k':k, tabindex:'0', role:'slider', 'aria-label':KNAME[k]}, svgV);
    el('circle', {class:'fhit', cx:g.x, cy:g.y, r:g.r * 1.35, fill:'transparent'}, grp);
    el('circle', {class:'fring', cx:g.x, cy:g.y, r:g.r + 5}, grp);
    const ln = el('g', {'shape-rendering':'geometricPrecision', 'pointer-events':'none'}, grp); zeiger(ln, {x1:g.x, y1:g.y - g.r * 0.25, x2:g.x, y2:g.y - g.r * 0.86, stroke:'#f4f1e8', 'stroke-width':g.r > 20 ? 3.5 : 3, 'stroke-linecap':'round'});
    ln._g = grp; FPTR[k].push(ln);
    let st = null;
    grp.addEventListener('touchstart', e => e.preventDefault(), {passive:false});
    grp.addEventListener('pointerdown', e => { if (e.button > 0) return; st = {x:e.clientX, y:e.clientY, v:kval(k), mode:'?'}; grp.setPointerCapture(e.pointerId); e.preventDefault(); });
    grp.addEventListener('pointermove', e => { if (!st) return; const dx = e.clientX - st.x, dy = st.y - e.clientY;
      if (st.mode === '?') { if (Math.abs(dy) > 6 && Math.abs(dy) >= Math.abs(dx)) st.mode = 'turn'; else if (Math.abs(dx) > 10) st.mode = 'none'; }
      if (st.mode === 'turn') { setK(k, kdrag(k, st.v, dy, e.pointerType !== 'mouse')); grp.classList.add('aktiv'); } });
    const end = () => { if (!st) return; st = null; grp.classList.remove('aktiv'); };
    grp.addEventListener('pointerup', end); grp.addEventListener('pointercancel', () => { st = null; grp.classList.remove('aktiv'); });
    // Mausrad wie im Plugin (ab 1.6): Firmware-Regler zwei Schritte, Potis 0,2
    grp.addEventListener('wheel', e => { e.preventDefault(); setK(k, kval(k) + (e.deltaY < 0 ? 1 : -1) * (PD[KP[k]].k === 1 ? 2 : 0.2)); }, {passive:false});
    grp.addEventListener('dblclick', () => setK(k, KDEF(k)));
    grp.addEventListener('keydown', e => { const m = {ArrowUp:1, ArrowRight:1, ArrowDown:-1, ArrowLeft:-1, PageUp:2, PageDown:-2}[e.key];
      if (m !== undefined) { setK(k, kstep(k, Math.sign(m), e.shiftKey || Math.abs(m) > 1)); e.preventDefault(); } else if (e.key === 'Home') { setK(k, KDEF(k)); e.preventDefault(); } });
  }
  for (const b of Object.keys(BTN)) { const g = BTN[b]; if (!inX(g.x, xr)) continue; const x0 = g.x - g.w / 2, y0 = g.y - g.h / 2;
    const sg = el('g', {class:'fbtn', tabindex:'0', role: b === 'trig' || b === 'tap' ? 'button' : 'switch', 'aria-label':BNAME[b]}, svgV);
    el('rect', {x:x0 - 4, y:y0 - 22, width:g.w + 8, height:g.h + 26, fill:'transparent'}, sg);
    const dn = el('rect', {class:'fbdown', x:x0, y:y0, width:g.w, height:g.h, rx:3, fill:'#000', 'fill-opacity':'0.35'}, sg);
    el('rect', {class:'fbring', x:x0 - 3, y:y0 - 3, width:g.w + 6, height:g.h + 6, rx:5}, sg); FBTN[b].push({sg, dn});
    if (b === 'trig') { const up = () => { if (!trigHeld) return; trigHeld = false; setV(P.TRIG, 0); sg.classList.remove('an'); requestRender(); };
      sg.addEventListener('pointerdown', e => { if (e.button > 0) return; trigHeld = true; sg.setPointerCapture(e.pointerId); setV(P.MODE, 0); setV(P.TRIG, 1); sg.classList.add('an'); render(); e.preventDefault(); });
      sg.addEventListener('pointerup', up); sg.addEventListener('pointercancel', up);
      sg.addEventListener('keydown', e => { if ((e.key === 'Enter' || e.key === ' ') && !trigHeld) { trigHeld = true; setV(P.MODE, 0); setV(P.TRIG, 1); render(); e.preventDefault(); } }); sg.addEventListener('keyup', e => { if (e.key === 'Enter' || e.key === ' ') up(); });
      continue; }
    sg.addEventListener('click', () => { press(b); requestRender(); }); sg.addEventListener('keydown', e => { if (e.key === 'Enter' || e.key === ' ') { press(b); requestRender(); e.preventDefault(); } }); }
  for (const l of Object.keys(LED)) { const g = LED[l]; if (!inX(g.x, xr)) continue;
    const glow = el('circle', {cx:g.x, cy:g.y, r:11, fill:'#ff4a2e', opacity:'0', 'pointer-events':'none'}, svgV);
    const lamp = el('circle', {cx:g.x, cy:g.y, r:3.8, fill:'#46201a', 'pointer-events':'none'}, svgV); FLED[l].push({lamp, glow}); }
  { const [dx, dy, dw, dh] = GEO.disp; if (inX(dx, xr)) { const u = el('text', {x:dx + 5, y:dy + 11, fill:'#c0553a', 'font-size':8, 'font-family':'var(--f)', 'pointer-events':'none'}, svgV);
      const t = el('text', {x:dx + dw - 8, y:dy + dh - 9, fill:'#ff4a26', 'font-size':26, 'font-weight':700, 'text-anchor':'end', 'font-family':'var(--f)', 'pointer-events':'none'}, svgV); FDISP.push({u, t}); } }
  return view;
}
makeView($('frontbox'), $('frontsvg'), null);
// schmale Fenster: vier Ausschnitte untereinander
const ROWS = [{x0:20, w:600, name:'Eingang und Monokanal'}, {x0:620, w:380, name:'Stereokanal'}, {x0:995, w:515, name:'Groove-Modulator'}, {x0:1512, w:325, name:'Effekte und Ausgang'}];
const Y0 = 14, HH = GEO.H - 20;
for (const r of ROWS) {
  const box = el2('div', 'fview', $('frontrows')); box.style.aspectRatio = `${r.w} / ${HH}`;
  const img = el2('img', '', box); img.src = IMGSRC; img.alt = ''; img.style.width = (GEO.W / r.w * 100) + '%'; img.style.left = (-r.x0 / r.w * 100) + '%'; img.style.top = (-Y0 / HH * 100) + '%';
  const sv = el('svg', {viewBox:`${r.x0} ${Y0} ${r.w} ${HH}`, role:'group', 'aria-label':`Frontplatte, ${r.name}`, preserveAspectRatio:'none'}, box);
  makeView(box, sv, [r.x0, r.x0 + r.w]);
}
function setLed(l, a) { const k = a < 0 ? 0.3 : a; for (const o of FLED[l]) { o.lamp.setAttribute('fill', a === 0 ? '#46201a' : `rgba(255,${Math.round(64 + 51 * k)},30,${(0.35 + 0.65 * k).toFixed(2)})`); o.glow.setAttribute('opacity', a > 0 ? (0.3 * k).toFixed(2) : '0'); } }
// ohne Meldung seit 0,5 s gilt die Wiedergabe als beendet (auch wenn nach dem Stopp noch eine Meldung nachkam): dann alle Leuchten neu, Takt anhalten
let tapLast = -1; function updTap() { if (live.playing && performance.now() - live.t > 500) { live.playing = false; live.mod = 0; clearInterval(tapTimer); tapTimer = 0; updLive(); return; } const a = led('tap'); if (a !== tapLast) { tapLast = a; setLed('tap', a); } }
function updLive() {
  for (const l in FLED) setLed(l, led(l)); tapLast = led('tap');
  const v = S.v, txt = v[P.CLK] === 0 ? (live.rateF < 10 ? dec(live.rateF, 2) : dec(live.rateF, 1)) : String(Math.round(v[P.TEMPO])), unit = v[P.CLK] === 0 ? 'Hz' : 'BPM';
  for (const d of FDISP) { d.t.textContent = txt; d.u.textContent = unit; }
  if (window.FEQ.meters) window.FEQ.meters(live.pk);
}
function updFront() {
  for (const k in FPTR) { const g = KNOB[k]; for (const ln of FPTR[k]) { ln.setAttribute('transform', `rotate(${ang(k)} ${g.x} ${g.y})`); ln._g.setAttribute('aria-valuetext', fval(k)); } }
  for (const b in FBTN) { const on = btnOn(b); for (const o of FBTN[b]) { o.sg.setAttribute('aria-checked', on); } }
  live.rateF = S.v[P.CLK] === 0 ? 0.05 * Math.pow(400, S.v[P.RATE] / 127) : S.v[P.TEMPO] / 60;
  updLive();
}
// Die Meldungen kommen nur etwa alle 80 ms: die Phase der TAP-Leuchte bis zur nächsten Meldung mit dem Tempo fortschreiben (Viertel bzw. LFO-Rate)
function tapPhase() { const dt = (performance.now() - (live.t || 0)) / 1000, hz = S.v[P.CLK] === 0 ? live.rate : live.tempo / 60, x = live.phase + Math.min(0.5, dt) * hz; return x - Math.floor(x); }
let tapTimer = 0;
// Spitzenhaltung wie im Plugin (ab 1.6): fällt je 33 ms auf das 0,85-Fache
let pkT = 0;
window.FEQ.peaks = p => { if (!p) { live.playing = false; live.pk = [0, 0, 0]; live.mod = 0; clearInterval(tapTimer); tapTimer = 0; updLive(); return; }
  const now = performance.now(), dk = Math.pow(0.85, Math.min(100, (now - (pkT || now)) / 33)); pkT = now;
  live.playing = true; live.pk = [Math.max(p[0], live.pk[0] * dk), Math.max(p[1], live.pk[1] * dk), Math.max(p[6] || 0, live.pk[2] * dk)]; live.tempo = p[2]; live.mod = p[3]; live.phase = p[4]; live.rate = p[5]; live.t = performance.now();
  if (!tapTimer) tapTimer = setInterval(updTap, 30);
  updLive(); };

// ---------- Leiste, Einstellungen ----------
// LEVEL in ganzen dBu (ab 1.6 auch ungerade: eine importierte Voreinstellung mit 15 dBu ließ die Auswahl vorher leer)
{ const sel = $('alevel'); for (let d = 30; d >= 0; d--) { const o = document.createElement('option'); o.value = String(d); o.textContent = '+' + d + ' dBu' + (d === 16 ? ' (Grundstellung)' : ''); sel.appendChild(o); }
  sel.value = String(S.v[P.LEVEL]); sel.onchange = e => { setV(P.LEVEL, +e.target.value); render(); }; }
$('aqual').value = String(S.v[P.QUAL]); $('aqual').onchange = e => { setV(P.QUAL, +e.target.value); render(); };
$('showRef').checked = S.showRef; $('showRef').onchange = e => { S.showRef = e.target.checked; render(); };
$('pMid').onclick = () => { const lv = S.v[P.LEVEL]; S.v = vclean(DEF); S.v[P.LEVEL] = lv; render(); };
$('pFlat').onclick = () => { S.v[P.MPOLE] = 0; S.v[P.SPOLE] = 0; S.v[P.MODE] = 0; S.v[P.PHON] = 0; S.v[P.DISON] = 0; S.v[P.HIGH] = 5; S.v[P.LOW] = 5; render(); };
$('snap').onclick = () => { cmp = S.v.slice(); render(); };
$('unsnap').onclick = () => { cmp = null; render(); };
// Voreinstellungen mit Namen (im Browser)
const PKEY = 'fakeei-mfc42-presets';
const pok = q => q && typeof q === 'object' && typeof q.name === 'string' && q.name.trim() && Array.isArray(q.v);
let PRESETS; try { PRESETS = JSON.parse(localStorage.getItem(PKEY) || '[]'); if (!Array.isArray(PRESETS)) PRESETS = []; PRESETS = PRESETS.filter(pok); } catch (e) { PRESETS = []; }
// Voreinstellungen aus der Zeit als „Kaskade 42“ einmal dazunehmen (auch wenn unter dem neuen Namen schon welche gespeichert sind); Namen, die es schon gibt, bleiben
try { if (!localStorage.getItem('fakeei-mfc42-merged')) { const old = JSON.parse(localStorage.getItem('kaskade-42-presets') || '[]'); if (Array.isArray(old)) { const have = new Set(PRESETS.map(q => q.name));
      for (const q of old.filter(pok)) if (!have.has(q.name)) { PRESETS.push({ name: q.name.trim().slice(0, 60), v: vclean(q.v) }); have.add(q.name); } PRESETS.sort((a, b) => a.name.localeCompare(b.name, 'de')); }
    localStorage.setItem(PKEY, JSON.stringify(PRESETS)); localStorage.setItem('fakeei-mfc42-merged', '1'); } } catch (e) {}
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
$('pexp').onclick = () => { const blob = new Blob([JSON.stringify({ format: 'fakeei-mfc42-presets', version: 1, presets: PRESETS }, null, 1)], { type: 'application/json' }), url = URL.createObjectURL(blob), a = document.createElement('a');
  a.href = url; a.download = 'fakeei-mfc42-voreinstellungen.json'; document.body.appendChild(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(url), 60000); };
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
// Zeilen in Signalrichtung: Eingang, Filter und Summen (pk 0), Phaser-OTAs (pk 2, ab 1.5), Ausgang (pk 1)
window.FEQ.meters = pk => { const rows = document.querySelectorAll('#drive .stg'), ix = [0, 2, 1];
// Balken bis 120 %, Strich bei 100 % (Grenze); ab 1.6 im Plugin ebenso
  rows.forEach((r, k) => { const a = Math.min(1.2, pk[ix[k]] || 0), i = r.querySelector('i'), sv = r.querySelector('.sv'); const w = (Math.min(1, a / 1.2) * 100).toFixed(1) + '%'; if (i.style.width !== w) i.style.width = w;
    const over = a >= 0.99; i.classList.toggle('over', over); sv.classList.toggle('over', over); const t = a < 0.001 ? '–' : Math.round(a * 100) + ' %'; if (sv.textContent !== t) sv.textContent = t; }); };
render();
let rz; window.addEventListener('resize', () => { clearTimeout(rz); rz = setTimeout(render, 120); });
})();
