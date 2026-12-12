// Prüfungen des Etlusch (etlusch_core.hpp).   build/etluschtest [q]
//  netz:    Kleinsignal-Formel respL gegen ein Knotennetz aus allen Bauteilen des Signalwegs (dk.hpp; 741 als Verstärkung 1e6, mit R53, C22/C29,
//           C25/C26, R51, U7, C23/C24, die respL vernachlässigt)
//  zeit:    Sinus durch Unit::process (Manuell, Lampen eingeschwungen) gegen respL
//  steuer:  Gleichspannungen des Tiefennetzes (W, P) gegen Handrechnung, LFO-Bereich, Lampe am Nennpunkt, Fotowiderstände in Grenzen
//  reso:    Schwelle der Selbstoszillation (Schleifenverstärkung (R60 ∥ 50k)/(R62 + R63) = 1) und Begrenzung
//  geraet:  Latenz, Umschalten 2×/4× ohne Knacken, NaN, Subnormale, Rechenzeit
//  stereo:  echtes Stereo (ab 1.1): L = R am Eingang gibt dasselbe wie ein Eingang; nur L am Eingang lässt R still; Umschalten im Lauf
//  wav:     build/etluschtest wav datei.f32 – fester Ablauf als Vergleich für den WebAssembly-Kern (tests/etluschwasm.js); plot: Frequenzgang zum Vergleich
#include "etlusch_params.hpp"
#include "dk.hpp"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace etl;
static int fails = 0;
static void chk(bool ok, const char *what) { if (!ok) { fails++; std::printf("  ABWEICHUNG: %s\n", what); } }
static double db(double x) { return 20 * std::log10(std::max(x, 1e-30)); }

static dk::Net sigNet(const Parts &p, const Est &e, const Setting &s, const double *ldr) { dk::Net o; const double A = 1e6;
  auto opamp = [&](const std::string &pl, const std::string &mi, const std::string &out) { o.r(out, "0", 1.0); o.vccs("0", out, pl, mi, A); };
  const double r60 = s.reso < 0 ? e.t_reso : s.reso, f = clamp01(s.feedback), m = clamp01(s.mod), cx = s.cx > 0 ? s.cx : p.cx;
  o.src("in", 1e-3, 0);
  o.c("in", "a", p.c17); o.r("a", "np", p.r49); o.r("np", "0", p.r48);                                           // C17, R49, R48
  opamp("np", "nm", "o6"); o.r("o6", "M", 47);                                                                    // U6, R53
  o.r("nm", "M", r60); o.r("nm", "g", p.r61); o.c("g", "0", p.c19);                                               // R60, R61, C19/C20
  o.r("nm", "wp", std::max(1e-3, p.r66 * (1 - f))); o.r("wp", "M", std::max(1e-3, p.r66 * f));                    // R66 FEEDBACK
  o.r("wp", "J", p.r62); o.c("J", "0", p.c21); o.r("J", "y2", p.r63);                                             // R62, C21, R63
  std::string x = "M";
  for (int k = 0; k < 8; k++) { const std::string pp = "p" + std::to_string(k), mm = "m" + std::to_string(k), y = k == 1 ? "y2" : "a" + std::to_string(k);
    o.c(x, pp, cx); o.r(pp, "0", ldr[k]); o.r(x, mm, 15e3); o.r(mm, y, 15e3); opamp(pp, mm, y); x = y; }
  o.c("M", "D", 23.5e-6); o.r("D", "Rd", p.rdiv_hi); o.r("Rd", "0", p.rdiv_lo); o.c(x, "N", 5e-6); o.r("N", "0", 100e3);   // C22/C29, R64/R54, C25/C26, R51
  o.r("D", "w", std::max(1e-3, p.r65 * m)); o.r("w", "N", std::max(1e-3, p.r65 * (1 - m))); o.r("w", "0", p.r55); // R65, R55
  opamp("w", "o7", "o7"); o.c("o7", "q", 5e-6); o.r("q", "L", p.rdiv_hi); o.r("L", "0", p.rdiv_lo);              // U7, C23/C24, R59, R58
  o.out("L"); return o; }

static void testNet() { std::printf("[netz] respL gegen das Knotennetz aller Bauteile\n");
  Parts p; Est e; double worst = 0; const double ldrs[3][8] = {{2e3, 2.2e3, 1.9e3, 2.3e3, 1.95e3, 1.8e3, 2.1e3, 2e3}, {20e3, 21e3, 19e3, 22e3, 18e3, 20e3, 23e3, 19e3}, {500, 520, 480, 540, 460, 500, 530, 490}};
  for (auto &l : ldrs) for (double fb : {0.0, 0.4, 1.0}) for (double m : {0.0, 0.5, 1.0}) for (double cx : {-1.0, 47e-9}) { Setting s; s.feedback = fb; s.mod = m; s.cx = cx; dk::Net n = sigNet(p, e, s, l);
    for (double f = 30; f < 16000; f *= 1.21) { const double a = respL(p, e, s, l, f), b = std::abs(dk::acResponse(n, {}, {}, f, 0, n.idx.at("L"), 0));
      const double d = std::fabs(db(a) - db(b)); if (b > 1e-3 && d > worst) worst = d; if (b > 1e-3 && d > 0.1) std::printf("  ldr %.0f fb %.1f m %.1f cx %g f %.0f: respL %.2f Netz %.2f dB\n", l[0], fb, m, cx, f, db(a), db(b)); } }
  std::printf("  größte Abweichung %.3f dB (über 30 Hz … 16 kHz, Pegel > −60 dB)\n", worst); chk(worst < 0.1, "respL ≠ Netz"); }

static void testTime() { std::printf("[zeit] Sinus durch das Gerät (Manuell, eingeschwungen) gegen respL\n");
  Parts p; Est e; const double fs = 48000; double worst = 0;
  for (double amp : {0.5, 0.75}) for (double fb : {0.0, 1.0}) for (int q : {0, 1}) { Setting s; s.manual = true; s.amp = amp; s.feedback = fb; s.mod = 0.5; s.qual = q;
    for (double f : {60., 150., 300., 600., 1200., 3000., 8000.}) { Unit u; u.init(fs, 0, p, e, s); const int n = (int)(fs * 2.4); std::vector<float> l(n), r(n); const double A = 0.02;
      for (int i = 0; i < n; i++) l[i] = r[i] = (float)(A * std::sin(2 * PI * f * i / fs));
      u.process(l.data(), r.data(), n); double c = 0, sn = 0; const int i0 = n - (int)fs; for (int i = i0; i < n; i++) { c += l[i] * std::cos(2 * PI * f * i / fs); sn += l[i] * std::sin(2 * PI * f * i / fs); }
      const double got = 2 * std::hypot(c, sn) / (n - i0) / A, want = respL(p, e, s, u.ctl.ldr, f), d = std::fabs(db(got) - db(want));
      if (want > 0.01 && d > worst) worst = d; if (want > 0.01 && d > 0.15) std::printf("  amp %.2f fb %.0f q %d f %.0f: Zeit %.2f dB Formel %.2f dB\n", amp, fb, q, f, db(got), db(want)); } }
  std::printf("  größte Abweichung %.3f dB\n", worst); chk(worst < 0.15, "Zeitbereich ≠ respL"); }

static void testCtrl() { std::printf("[steuer] Tiefennetz, LFO, Lampen, Fotowiderstände\n");
  Parts p; Est e; Ctrl c; c.init(p, e, 48000); Setting s;
  // Handrechnung: V = Vref, AMPLITUDE beliebig → W = P = (15/R30)/(1/R30 + 1/R29) im LFO-Betrieb (V = P, kein Strom durch R26/R27), Manuell mit R28 und V = 13,6 V
  { s.manual = false; c.V = c.vref * 0 + (15 / p.r30) / (1 / p.r30 + 1 / p.r29); double W = c.lfo(0, s); const double want = (15 / p.r30) / (1 / p.r30 + 1 / p.r29);
    std::printf("  LFO: V = P = %.3f V → W %.3f V\n", want, W); chk(std::fabs(W - want) < 1e-3, "W bei V = P"); }
  // Manuell, AMPLITUDE 0: Schleifer unten (W = P), R26 ganz von V = 13,6 V nach P
  { s.manual = true; s.amp = 0; c.V = e.u4_hi; double W = c.lfo(1e-9, s); const double want = (15 / p.r30 + e.u4_hi / p.r26) / (1 / p.r30 + 1 / p.r29 + 1 / p.r28 + 1 / p.r26);
    std::printf("  Manuell, AMPLITUDE 0: W %.3f V (Hand %.3f V)\n", W, want); chk(std::fabs(W - want) < 0.02, "W Manuell 0"); }
  { s.manual = true; s.amp = 1; c.V = e.u4_hi; double W = c.lfo(1e-9, s); std::printf("  Manuell, AMPLITUDE 10: W %.3f V (= V %.2f V)\n", W, e.u4_hi); chk(std::fabs(W - e.u4_hi) < 0.01, "W Manuell 10"); }
  // LFO: Bereich, Richtung (schnellste Rate am Linksanschlag), Formel lfoHz gegen den Kern (Zeit zwischen Umschaltpunkten)
  double hz[3]; int k = 0;
  for (double per : {0.0, 0.5, 1.0}) { Ctrl q; q.init(p, e, 48000); Setting t; t.period = per; bool h = q.hi; int cr = 0; double t0 = 0, t1 = 0; const double dt = 1 / 48000.0;
    for (int i = 0; i < 48000 * 120 && cr < 9; i++) { q.lfo(dt, t); if (q.hi != h) { h = q.hi; cr++; if (cr == 3) t0 = i * dt; t1 = i * dt; } }
    hz[k] = 3.0 / (t1 - t0); const double f = etlusch::lfoHz(per); std::printf("  OSC. PERIOD %4.1f: Kern %.4f Hz, Formel %.4f Hz\n", per * 10, hz[k], f); chk(std::fabs(f / hz[k] - 1) < 0.01, "lfoHz ≠ Kern"); k++; }
  chk(hz[0] > 30 && hz[0] < 60, "LFO schnell"); chk(hz[2] > 0.05 && hz[2] < 0.15, "LFO langsam"); chk(hz[0] > hz[1] && hz[1] > hz[2], "LFO-Richtung");
  // Lampe: bei 7 V Nennspannung je Lampe (Strom aus dem Wärmegleichgewicht) 100 mA und 2400 K
  { Ctrl q; q.init(p, e, 48000); double T = e.l_ta; for (int i = 0; i < 200000; i++) { const double R = q.rLamp(T), I = 7 / R, t2 = T * T; T += 1e-5 * (I * I * R - q.kr * (t2 * t2 - std::pow(e.l_ta, 4)) - q.kc * (T - e.l_ta)) / q.cth; }
    std::printf("  Lampe an 7 V: %.0f K, %.1f mA\n", T, 7 / q.rLamp(T) * 1e3); chk(std::fabs(T - e.l_tn) < 5 && std::fabs(7 / q.rLamp(T) - 0.1) < 1e-3, "Nennpunkt Lampe"); }
  // Zeitkonstante der Lampe: Sprung 6,5 → 7 V, 63 % nach etwa l_tau
  { Ctrl q; q.init(p, e, 48000); auto settle = [&](double V, double &T, double dur) { for (int i = 0; i < (int)(dur * 1e5); i++) { const double R = q.rLamp(T), I = V / R, t2 = T * T; T += 1e-5 * (I * I * R - q.kr * (t2 * t2 - std::pow(e.l_ta, 4)) - q.kc * (T - e.l_ta)) / q.cth; } };
    double T = e.l_ta; settle(6.9, T, 3); const double T0 = T; double T1 = T; settle(7.0, T1, 3); double Tt = T0; int i = 0; while (Tt < T0 + 0.632 * (T1 - T0) && i < 1000000) { settle(7.0, Tt, 1e-5); i++; }
    std::printf("  Wärmezeitkonstante bei 7 V: %.1f ms (Schätzung %.0f ms)\n", i * 1e-2, e.l_tau * 1e3); chk(std::fabs(i * 1e-5 - e.l_tau) < 0.2 * e.l_tau, "Zeitkonstante Lampe"); }
  // Fotowiderstände in Grenzen, endlich
  { Ctrl q; q.init(p, e, 48000); Setting t; t.amp = 1; t.period = 0.3; bool ok = true; for (int i = 0; i < 48000 * 5; i++) { q.step(1 / 48000.0, t); for (double r : q.ldr) if (!(r >= e.ldr_min * 0.999 && r <= e.ldr_max * 1.001)) ok = false; } chk(ok, "Fotowiderstand außerhalb der Grenzen"); } }

static void testReso() { std::printf("[reso] Schwelle der Selbstoszillation\n");
  Parts p; Est e; const double fs = 48000;
  // (R60 ∥ 50k) = R62 + R63 → R60 = 50k·36k/(50k − 36k)
  const double r60c = p.r66 * (p.r62 + p.r63) / (p.r66 - (p.r62 + p.r63));
  std::printf("  Rechnung: Schwelle bei R60 = %.1f kΩ (FEEDBACK 10)\n", r60c / 1e3);
  for (double k : {0.85, 1.25}) { Setting s; s.manual = true; s.amp = 0.6; s.feedback = 1; s.reso = r60c * k; s.mod = 1; Unit u; u.init(fs, 0, p, e, s); const int n = (int)fs * 3; std::vector<float> l(n, 0.f), r(n, 0.f); l[10] = r[10] = 0.5f;
    u.process(l.data(), r.data(), n); double pk = 0; for (int i = n - 4800; i < n; i++) pk = std::max(pk, (double)std::fabs(l[i])); bool fin = true; for (float v : l) if (!std::isfinite(v)) fin = false;
    std::printf("  R60 = %.0f kΩ: Pegel nach 3 s %.1f dBFS\n", s.reso / 1e3, db(pk)); chk(fin, "nicht endlich"); if (k < 1) chk(pk < 1e-4, "schwingt unterhalb der Schwelle"); else chk(pk > 0.05 && pk < 20, "schwingt nicht (oder unbegrenzt) oberhalb der Schwelle"); } }

static void testUnit(bool quick) { std::printf("[geraet] Latenz, Umschalten, Robustheit, Rechenzeit\n");
  Parts p; Est e; const double fs = 48000;
  // Latenz: Impuls im Bypass-artigen Fall (MODULATION 0 = trocken) – Spitze nach LAT Abtastwerten
  for (int q : {0, 1}) { Setting s; s.mod = 0; s.qual = q; Unit u; u.init(fs, 0, p, e, s); const int n = 400; std::vector<float> l(n, 0.f), r(n, 0.f); l[100] = r[100] = 0.1f; u.process(l.data(), r.data(), n);
    int im = 0; for (int i = 0; i < n; i++) if (std::fabs(l[i]) > std::fabs(l[im])) im = i; std::printf("  %d×: Spitze bei %d (Eingang 100, Latenz %d)\n", q ? 4 : 2, im, Unit::LAT); chk(std::abs(im - 100 - Unit::LAT) <= 1, "Latenz"); }
  // Umschalten 2× → 4× während eines Sinus: kein Sprung größer als der Sinus selbst
  { Setting s; s.amp = 0.6; Unit u; u.init(fs, 0, p, e, s); const int n = 9600; std::vector<float> l(n), r(n); for (int i = 0; i < n; i++) l[i] = r[i] = (float)(0.3 * std::sin(2 * PI * 200 * i / fs));
    u.process(l.data(), r.data(), n / 2); s.qual = 1; u.setTarget(s); u.process(l.data() + n / 2, r.data() + n / 2, n / 2); double mx = 0, st = 0; for (int i = 1; i < n; i++) { const double d = std::fabs(l[i] - l[i - 1]); if (i > n / 2 - 10 && i < n / 2 + 400) mx = std::max(mx, d); else if (i > 2000) st = std::max(st, d); }
    std::printf("  Umschalten 2×→4×: größter Schritt %.4f (sonst %.4f), danach %d×\n", mx, st, u.os); chk(mx <= st * 1.2 && u.os == 4, "Umschalten"); }
  // NaN am Eingang, Übersteuerung
  { Setting s; s.feedback = 1; s.reso = 470e3; Unit u; u.init(fs, 0, p, e, s); const int n = 4800; std::vector<float> l(n), r(n); for (int i = 0; i < n; i++) l[i] = r[i] = (float)(20 * std::sin(2 * PI * 100 * i / fs)); l[200] = NAN; r[300] = INFINITY;
    u.process(l.data(), r.data(), n); bool fin = true; double mx = 0; for (int i = 0; i < n; i++) { if (!std::isfinite(l[i]) || !std::isfinite(r[i])) fin = false; mx = std::max(mx, (double)std::fabs(l[i])); }
    std::printf("  +26 dBFS, NaN, Inf am Eingang, R60 470k: endlich %s, Spitze %.2f\n", fin ? "ja" : "nein", mx); chk(fin && mx < 20, "Übersteuerung/NaN"); }
  // Subnormale: Stille nach Signal
  { Setting s; Unit u; u.init(fs, 0, p, e, s); const int n = (int)fs * 4; std::vector<float> l(n, 0.f), r(n, 0.f); for (int i = 0; i < 4800; i++) l[i] = r[i] = (float)(0.5 * std::sin(i * 0.05));
    u.process(l.data(), r.data(), n); bool sub = false; for (auto &a : u.au.ap) if ((a.vc != 0 && std::fabs(a.vc) < 1e-300) || (a.ic != 0 && std::fabs(a.ic) < 1e-300)) sub = true; chk(!sub, "Subnormale im Zustand"); }
  // Rechenzeit (alle Regler bewegt)
  for (int q : {0, 1}) { Setting s; s.amp = 0.8; s.feedback = 0.8; s.qual = q; Unit u; u.init(fs, 0, p, e, s); const int sec = quick ? 3 : 10, n = (int)fs * sec; std::vector<float> l(n), r(n); for (int i = 0; i < n; i++) l[i] = r[i] = (float)(0.3 * std::sin(2 * PI * 220 * i / fs));
    auto t0 = std::chrono::steady_clock::now(); for (int b = 0; b < n; b += 256) { s.period = 0.5 + 0.5 * std::sin(b * 1e-4); u.setTarget(s); u.process(l.data() + b, r.data() + b, std::min(256, n - b)); }
    const double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); std::printf("  %d×: %.1f %% Echtzeit (eine Instanz, 48 kHz)\n", q ? 4 : 2, dt / sec * 100); chk(dt / sec < 0.5, "zu langsam"); } }

static void testStereo() { std::printf("[stereo] echtes Stereo (zwei Signalwege, gemeinsame Steuerung)\n");
  Parts p; Est e; const double fs = 48000; const int n = (int)fs * 2;
  for (int q : {0, 1}) { Setting s; s.amp = 0.8; s.feedback = 0.6; s.qual = q;
    // gleicher Eingang links und rechts: echtes Stereo gibt links und rechts dasselbe wie die Mischung aus einem Eingang (bitgleich)
    std::vector<float> l(n), r(n); for (int i = 0; i < n; i++) l[i] = r[i] = (float)(0.3 * std::sin(2 * PI * 330 * i / fs) + 0.1 * std::sin(2 * PI * 2700 * i / fs));
    std::vector<float> l2 = l, r2 = r; Setting m = s; m.outs = 0; s.outs = 2; Unit a, b; a.init(fs, 0, p, e, m); b.init(fs, 0, p, e, s); a.process(l.data(), r.data(), n); b.process(l2.data(), r2.data(), n);
    bool same = true; for (int i = 0; i < n; i++) if (l[i] != l2[i] || r[i] != r2[i] || l2[i] != r2[i]) same = false;
    std::printf("  %d×: L = R am Eingang, echtes Stereo gegen Mischung: %s\n", q ? 4 : 2, same ? "bitgleich" : "ABWEICHEND"); chk(same, "Stereo bei gleichem Eingang");
    // nur links: rechts still (ein Signalweg je Kanal); links wie ein Gerät mit diesem Eingang allein
    std::vector<float> l3(n), r3(n, 0.f); for (int i = 0; i < n; i++) l3[i] = (float)(0.3 * std::sin(2 * PI * 330 * i / fs)); std::vector<float> l4 = l3, r4 = l3;
    Unit c, d; c.init(fs, 0, p, e, s); d.init(fs, 0, p, e, m); c.process(l3.data(), r3.data(), n); d.process(l4.data(), r4.data(), n);
    double rmax = 0, lmax = 0, dmax = 0; for (int i = 0; i < n; i++) { rmax = std::max(rmax, (double)std::fabs(r3[i])); lmax = std::max(lmax, (double)std::fabs(l3[i])); dmax = std::max(dmax, (double)std::fabs(l3[i] - l4[i])); }
    std::printf("  %d×: nur links am Eingang: rechts %.1f dBFS, links %.1f dBFS, links gegen ein Gerät mit diesem Eingang %.1f dB\n", q ? 4 : 2, db(rmax), db(lmax), db(dmax / lmax)); chk(rmax < 1e-6 && dmax < 1e-6 * lmax, "Kanäle getrennt"); }
  // Umschalten der Ausgangsart im Lauf (0 → 2 → 1 → 2 → 0, dazu 2 → 0 → 2 schnell hintereinander): kein Sprung über den größten Schritt des Signals hinaus, endlich
  for (int q : {0, 1}) { Setting s; s.amp = 0.6; s.qual = q; s.outs = 0; Unit u; u.init(fs, 0, p, e, s); const int m = 3 * n; std::vector<float> l(m), r(m);
    for (int i = 0; i < m; i++) { l[i] = (float)(0.3 * std::sin(2 * PI * 200 * i / fs)); r[i] = (float)(0.3 * std::sin(2 * PI * 300 * i / fs)); }
    const int sw[][2] = {{n / 2, 2}, {n, 1}, {3 * n / 2, 2}, {2 * n, 0}, {5 * n / 2, 2}, {5 * n / 2 + 100, 0}, {5 * n / 2 + 300, 2}};
    for (int b = 0, k = 0; b < m; b += 50) { while (k < 7 && sw[k][0] <= b) { s.outs = sw[k][1]; u.setTarget(s); k++; } u.process(l.data() + b, r.data() + b, std::min(50, m - b)); }
    bool fin = true; double mx = 0, st = 0; for (int i = 1; i < m; i++) { if (!std::isfinite(l[i]) || !std::isfinite(r[i])) fin = false; const double dd = std::max(std::fabs(l[i] - l[i - 1]), std::fabs(r[i] - r[i - 1]));
      bool near = false; for (auto &w : sw) if (i > w[0] - 100 && i < w[0] + 2000) near = true; if (near) mx = std::max(mx, dd); else if (i > 4800) st = std::max(st, dd); }
    std::printf("  %d×: Ausgangsart im Lauf umschalten (7 Wechsel): größter Schritt %.4f (sonst %.4f), danach %s\n", q ? 4 : 2, mx, st, u.stereo ? "rechter Signalweg läuft" : "AUS");
    chk(fin && mx < 1.2 * st && u.stereo && u.settled, "Umschalten der Ausgangsart"); }
  // nach dem Wechsel weg von echtem Stereo ruht der rechte Signalweg (keine Rechenzeit), die Anteile sind wieder genau 0 und 1
  { Setting s; Unit u; u.init(fs, 0, p, e, s); std::vector<float> l(9600, 0.1f), r(9600, 0.1f); u.process(l.data(), r.data(), 4800); s.outs = 1; u.setTarget(s); u.process(l.data() + 4800, r.data() + 4800, 4800);
    std::printf("  echtes Stereo → wie das Gerät: rechter Signalweg %s, fertig %s\n", u.stereo ? "LÄUFT NOCH" : "ruht", u.settled ? "ja" : "NEIN"); chk(!u.stereo && u.settled && u.wR[1] == 1 && u.gL == 0, "Stereo aus"); }
  // Rechenzeit: echtes Stereo gegen einen Eingang
  for (int o : {0, 2}) { Setting s; s.amp = 0.8; s.outs = o; Unit u; u.init(fs, 0, p, e, s); std::vector<float> l(n), r(n); for (int i = 0; i < n; i++) { l[i] = (float)(0.3 * std::sin(2 * PI * 220 * i / fs)); r[i] = (float)(0.3 * std::sin(2 * PI * 330 * i / fs)); }
    auto t0 = std::chrono::steady_clock::now(); for (int b = 0; b < n; b += 256) u.process(l.data() + b, r.data() + b, std::min(256, n - b)); const double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("  %s: %.1f %% Echtzeit (2×, 48 kHz)\n", o ? "echtes Stereo" : "ein Eingang", dt / 2 * 100); chk(dt / 2 < 0.5, "zu langsam"); } }

// Fester Ablauf für den Vergleich mit WebAssembly (tests/etluschwasm.js): Parameter (etlusch_params.hpp) → settingOf, 48 kHz, Blöcke zu 128, 2 s Gleitton
// links, Kosinus rechts, nach 1 s andere Einstellung (MANUAL aus, FEEDBACK hoch, 4×, Ausgänge erst wie das Gerät, dann echtes Stereo). Ausgabe: L und R abwechselnd als float32
static double wavP(int i, int phase) { using namespace etlusch; double v = PD[i].def;
  switch (i) { case P_AMP: return 8; case P_PER: return phase ? 2 : 3; case P_FB: return phase ? 9 : 4; case P_QUAL: return phase; case P_OUTS: return phase ? 2 : 1; case P_CX: return phase ? 3 : 2; case P_LEVEL: return 4; default: return v; } }
static int wavOut(const char *path) { etl::Unit u; u.vin = etlusch::vinOf(4); u.init(48000, 0, etl::Parts(), etl::Est(), etlusch::settingOf([](int i) { return wavP(i, 0); }));
  const int FS = 48000, N = 2 * FS, B = 128; std::vector<float> out(2 * N), l(B), r(B); double ph = 0;
  for (int p = 0; p < N; p += B) { if (p == FS) u.setTarget(etlusch::settingOf([](int i) { return wavP(i, 1); }));
    for (int i = 0; i < B; i++) { const double f = 60 * std::pow(100.0, (p + i) / (double)N); ph += 2 * PI * f / FS; l[i] = (float)(0.4 * std::sin(ph)); r[i] = (float)(0.4 * std::cos(ph)); }
    u.process(l.data(), r.data(), B); for (int i = 0; i < B; i++) { out[2 * (p + i)] = l[i]; out[2 * (p + i) + 1] = r[i]; } }
  FILE *f = std::fopen(path, "wb"); if (!f) return 2; std::fwrite(out.data(), sizeof(float), out.size(), f); std::fclose(f); std::printf("%s: %d Abtastwerte stereo\n", path, N); return 0; }
// Frequenzgang wie et_plot (Grundstellung, Fotowiderstände 2 kΩ … 2,7 kΩ) bei 300 Hz und 3 kHz, als Vergleich für tests/etluschwasm.js
static int plotOut() { const etl::Setting s = etlusch::settingOf([](int i) { return etlusch::PD[i].def; }); double l[8]; for (int k = 0; k < 8; k++) l[k] = 2000 + 100 * k;
  std::printf("%.6f,%.6f\n", 20 * std::log10(etl::respL(etl::Parts(), etl::Est(), s, l, 300) + 1e-30), 20 * std::log10(etl::respL(etl::Parts(), etl::Est(), s, l, 3000) + 1e-30)); return 0; }
int main(int argc, char **argv) { if (argc > 2 && !std::strcmp(argv[1], "wav")) return wavOut(argv[2]); if (argc > 1 && !std::strcmp(argv[1], "plot")) return plotOut();
  const bool quick = argc > 1 && !std::strcmp(argv[1], "q");
  testNet(); testTime(); testCtrl(); testReso(); testUnit(quick); testStereo();
  std::printf(fails ? "%d Abweichung(en)\n" : "alle Prüfungen bestanden\n", fails); return fails ? 1 : 0; }
