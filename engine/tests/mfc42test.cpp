// Prüfungen des MFC42-Nachbaus (mfc42_core.hpp).   build/mfc42test [q]
//  zelle:   Zustandsmodell der Filterzelle gegen ein DK-Netz aus den Bauteilwerten des Plans (Operationsverstärker, VCAs als gesteuerte Stromquellen)
//  ideal:   gegen die Formel des idealen Zustandsvariablenfilters (f0 = g·fu, Q = R/(Rs·gq))
//  zeit:    exakte Diskretisierung: Sinus durch Cell::step gegen den Betrag aus Cell::resp
//  oszill:  Selbstoszillation bei hoher RESONANCE (nur Rauschen am Eingang)
//  route:   Belegung der Zellen je Polzahl
//  eq:      Baxandall flach, Anhebung/Absenkung in der richtigen Richtung
//  phaser:  Allpässe (Kleinsignal) und Kerbe der Mischung
//  geraet:  Durchgang, Pegel, Rechenzeit
//  wav:     build/mfc42test wav datei.f32 – fester Ablauf (Parameter wie im Plugin) als Vergleich für den WebAssembly-Kern (tests/kaskadewasm.js)
#include "kaskade_params.hpp"
#include <chrono>
#include <cstdio>
#include <cstring>
using namespace mfc;
static int fails = 0;
static void chk(bool ok, const char *what) { if (!ok) { fails++; std::printf("  ABWEICHUNG: %s\n", what); } }
static double db(double x) { return 20 * std::log10(std::max(x, 1e-30)); }

// Zelle als Netz: IC9A, IC9B (NJM4558), IC11A/B (Integratoren), VCAs als (invertierende) Stromquellen g/R
static dk::Net cellNet(const Parts &p, double g, double gq) { dk::Net o; const double A = 1e6;
  auto opamp = [&](const std::string &pl, const std::string &mi, const std::string &out) { o.r(out, "0", 1.0); o.vccs("0", out, pl, mi, A); };
  o.src("in", 1e-3, 0);
  o.r("in", "n9a", p.rs); o.r("n9a", "o9a", p.rs); opamp("0", "n9a", "o9a");                       // R246, R248
  o.r("o9a", "n9b", p.rs); o.r("lp", "n9b", p.rs); o.r("n9b", "hp", p.rs); opamp("0", "n9b", "hp");  // R249, R251, R252
  o.vccs("n11a", "0", "hp", "0", g / p.rv); o.c("n11a", "bp", p.ci); opamp("0", "n11a", "bp");       // R322 → IC31A → IC11A, C271
  o.vccs("n11b", "0", "bp", "0", g / p.rv); o.c("n11b", "lp", p.ci); opamp("0", "n11b", "lp");       // R324 → IC31B → IC11B, C272
  o.vccs("n9a", "0", "bp", "0", gq / p.rv);                                                          // R318 → IC31D → Summierpunkt IC9A
  o.out("hp"); o.out("bp"); o.out("lp"); o.out("o9a"); return o; }

static void testCell() { std::printf("[zelle] Zustandsmodell gegen DK-Netz (VCAs ohne Nacheilung)\n");
  Parts p; p.lag_bw = 1e12; double worst = 0;
  const double gs[3] = {1, 0.05, 0.002}, qs[3] = {1, 0.1, 0.003}; const char *nm[4] = {"HP", "BP", "LP", "Notch"}; const char *on[4] = {"hp", "bp", "lp", "o9a"};
  for (double g : gs) for (double gq : qs) { dk::Net n = cellNet(p, g, gq);
    for (double f = 10; f < 40000; f *= 1.37) for (int k = 0; k < 4; k++) { auto a = Cell::resp(p, g, gq, f, k), b = dk::acResponse(n, {}, {}, f, 0, n.idx.at(on[k]), 0);
      double e = std::abs(a - b) / std::max(std::abs(b), 1e-3); if (e > worst) worst = e; if (e > 1e-3) { std::printf("  g %.3g gq %.3g f %.0f %s: Modell %.4g∠%.1f Netz %.4g∠%.1f\n", g, gq, f, nm[k], std::abs(a), std::arg(a) * 57.3, std::abs(b), std::arg(b) * 57.3); } } }
  std::printf("  größte relative Abweichung %.2e\n", worst); chk(worst < 1e-3, "Zelle ≠ Netz"); }

static void testIdeal() { std::printf("[ideal] Eckfrequenz und Güte gegen die Formel (ohne Nacheilung)\n");
  Parts p; p.lag_bw = 1e12; const double fu = 1 / (2 * PI * p.rv * p.ci); std::printf("  fu = %.1f Hz (Verstärkung 1), Q(gq = 1) = %.3f\n", fu, p.rv / p.rs);
  double worst = 0;
  for (double g : {0.7, 0.1, 0.01, 0.001}) for (double gq : {1.0, 0.3, 0.05}) { const double f0 = g * fu, Q = p.rv / (p.rs * gq);
    for (double r : {0.25, 0.5, 1.0, 2.0, 4.0}) { const double f = f0 * r; std::complex<double> s(0, f / f0), den = 1.0 + s / Q + s * s; auto lp = 1.0 / den, bp = s / den;
      auto a = Cell::resp(p, g, gq, f, 2), b = Cell::resp(p, g, gq, f, 1); double e1 = std::fabs(db(std::abs(a)) - db(std::abs(lp))), e2 = std::fabs(db(std::abs(b)) - db(std::abs(bp)));
      worst = std::max(worst, std::max(e1, e2)); } }
  std::printf("  größte Abweichung LP/BP %.4f dB\n", worst); chk(worst < 0.01, "Zelle weicht von der Formel ab");
  Parts q; std::printf("  mit Nacheilung (%.0f kHz): Spitze BP bei gq = 0,1 (Q = %.1f): g = 0,01 %.2f dB, g = 0,1 %.2f dB, g = 0,7 %.2f dB (ohne: %.2f dB)\n", q.lag_bw / 1e3, p.rv / (p.rs * 0.1),
    db(std::abs(Cell::resp(q, 0.01, 0.1, 0.01 * fu, 1))), db(std::abs(Cell::resp(q, 0.1, 0.1, 0.1 * fu, 1))), db(std::abs(Cell::resp(q, 0.7, 0.1, 0.7 * fu, 1))), db(std::abs(Cell::resp(p, 0.1, 0.1, 0.1 * fu, 1)))); }

// Fehler der Diskretisierung (Eingang linear zwischen den Abtastwerten) muss mit T² fallen: bei doppelter Rate auf ein Viertel
static double timeWorst(double fs, bool show) { Parts p; p.noise = 0; double worst = 0;
  for (double g : {0.3, 0.03, 0.003}) for (double gq : {1.0, 0.1}) for (double f : {50.0, 300.0, 1000.0, 5000.0}) { Cell c; c.design(p, g, gq, 1 / fs); c.reset();
      // Betrag per Korrelation über ganze Perioden nach dem Einschwingen; bewertet nur Ausgänge über −20 dB
      const double amp = 0.01; std::complex<double> acc[4]; const int N0 = (int)(fs * 0.4), N1 = N0 + (int)(fs * 0.2); double o[4];
      for (int i = 0; i < N1; i++) { const double ph = 2 * PI * f * i / fs; c.step(amp * std::sin(ph), o); if (i >= N0) for (int k = 0; k < 4; k++) acc[k] += o[k] * std::complex<double>(std::sin(ph), std::cos(ph)); }
      for (int k = 0; k < 4; k++) { const double got = std::abs(acc[k]) * 2 / (N1 - N0), ref = std::abs(Cell::resp(p, g, gq, f, k)) * amp; if (ref < amp * 0.1) continue; const double e = std::fabs(db(got) - db(ref)); worst = std::max(worst, e);
        if (show && e > 0.1) std::printf("  g %.3g gq %.3g f %.0f Ausgang %d: %.3f dB statt %.3f dB\n", g, gq, f, k, db(got / amp), db(ref / amp)); } }
  return worst; }
static void testTime() { std::printf("[zeit] Sinus durch die diskretisierte Zelle gegen den Kleinsignal-Betrag (50 Hz … 5 kHz)\n");
  const double w1 = timeWorst(96000, true), w2 = timeWorst(192000, false);
  std::printf("  größte Abweichung 96 kHz %.4f dB, 192 kHz %.4f dB (Verhältnis %.2f, erwartet etwa 4)\n", w1, w2, w1 / w2);
  chk(w1 < 0.3, "Diskretisierung ungenau"); chk(w1 / w2 > 3.5 && w1 / w2 < 4.5, "Fehler fällt nicht mit T²"); }

static void testOsc() { std::printf("[oszill] nur Rauschen am Eingang, 2 Pole LP, Mono; Spitze nach 1 s\n");
  for (double cut : {0.3, 0.6, 0.85}) { std::printf("  CUTOFF %.2f:", cut);
    for (double res : {0.5, 0.8, 0.9, 0.95, 1.0}) { Setting s; s.mpole = 1; s.spole = 0; s.route = 1; s.mcut = cut; s.mres = res; Unit u; u.init(48000, 2, Parts(), s);
      std::vector<float> l(48000, 0.f), r(48000, 0.f); u.process(l.data(), r.data(), 48000); double mx = 0; for (int i = 24000; i < 48000; i++) mx = std::max(mx, (double)std::fabs(l[i]));
      std::printf("  RES %.2f %6.1f dBFS", res, db(mx)); if (res == 1.0 && cut > 0.5) chk(mx > 0.05, "keine Selbstoszillation bei RESONANCE 127"); if (res == 0.5) chk(mx < 1e-3, "Schwingen schon bei RESONANCE 64"); }
    std::printf("\n"); }
  Law law; Parts p; law.p = p; std::printf("  Einsatz (Rechnung): Güte bei RES 1,0 = %.0f, Nacheilung 2·ω0·τ bei 1 kHz = %.2e, Dämpfung 1/(2Q) = %.2e\n",
    p.rv / (p.rs * law.gain(law.cvRes(1))), 2 * 1000 / p.lag_bw, p.rs * law.gain(law.cvRes(1)) / (2 * p.rv)); }

static void testRoute() { std::printf("[route] Zellen je Polzahl (VCF1 … VCF4 = 1 … 4)\n");
  const char *mp[4] = {"aus", "2", "4", "8"}, *sp[3] = {"aus", "2", "4"};
  for (int m = 0; m < 4; m++) for (int st = 0; st < 3; st++) { Route R = routeOf(m, st); std::printf("  Mono %-3s Stereo %-3s → Mono [", mp[m], sp[st]); for (int i = 0; i < R.nm; i++) std::printf("%d", R.m[i] + 1);
    std::printf("] L ["); for (int i = 0; i < R.nl; i++) std::printf("%d", R.l[i] + 1); std::printf("] R ["); for (int i = 0; i < R.nr; i++) std::printf("%d", R.rr[i] + 1); std::printf("]\n");
    bool used[4] = {}; bool dup = false; for (int i = 0; i < R.nm; i++) { dup |= used[R.m[i]]; used[R.m[i]] = true; } for (int i = 0; i < R.nl; i++) { dup |= used[R.l[i]]; used[R.l[i]] = true; } for (int i = 0; i < R.nr; i++) { dup |= used[R.rr[i]]; used[R.rr[i]] = true; }
    chk(!dup, "Zelle doppelt belegt"); chk(R.nl == R.nr, "L und R ungleich"); } }

static void testEq() { std::printf("[eq] Baxandall (IC1) Betrag in dB bei 30 Hz / 100 Hz / 1 kHz / 10 kHz\n"); Parts p;
  struct C_ { double h, l; } cs[5] = {{0.5, 0.5}, {0.5, 1}, {0.5, 0}, {1, 0.5}, {0, 0.5}};
  double v[5][4]; const double fq[4] = {30, 100, 1000, 10000};
  for (int i = 0; i < 5; i++) { std::printf("  HIGH %.1f LOW %.1f:", cs[i].h, cs[i].l); for (int k = 0; k < 4; k++) { auto r = Eq::resp(p, cs[i].h, cs[i].l, fq[k]); v[i][k] = db(std::abs(r)); std::printf(" %6.2f", v[i][k]); }
    std::printf("   (Phase 1 kHz %.0f°)\n", std::arg(Eq::resp(p, cs[i].h, cs[i].l, 1000)) * 57.3); }
  std::printf("  Grundverstärkung −R3/(R1 + R314) = %.2f dB (R314 1K vor C7 auf der Hauptplatine)\n", db(p.eq_r3 / (p.eq_r1 + p.eq_rs)));
  chk(std::fabs(v[0][1] - db(p.eq_r3 / (p.eq_r1 + p.eq_rs))) < 0.3 && std::fabs(v[0][3] - v[0][1]) < 1.5, "EQ in Mittelstellung");
  chk(v[1][0] - v[0][0] > 6 && v[2][0] - v[0][0] < -6, "LOW wirkt falsch herum oder zu schwach"); chk(v[3][3] - v[0][3] > 6 && v[4][3] - v[0][3] < -6, "HIGH wirkt falsch herum oder zu schwach");
  // Zeitbereich gegen Kleinsignal
  Eq e; e.init(p, 48000); e.set(0.8, 0.3); double mx = 0; for (int i = 0; i < 48000; i++) { double y = e.step(0.1 * std::sin(2 * PI * 100 * i / 48000.0)); if (i > 24000) mx = std::max(mx, std::fabs(y)); }
  double ref = std::abs(Eq::resp(p, 0.8, 0.3, 100)) * 0.1; std::printf("  Zeitbereich 100 Hz: %.3f dB, Kleinsignal %.3f dB\n", db(mx / 0.1), db(ref / 0.1)); chk(std::fabs(db(mx) - db(ref)) < 0.05, "EQ Zeitbereich ≠ Kleinsignal"); }

static void testPhaser() { std::printf("[phaser] Kleinsignal: Hochpass, Allpässe, Mischung (Betrag in dB) bei fester Allpass-Frequenz 500 Hz\n");
  Parts p; Phaser ph; const double fs = 96000; ph.init(p, 1 / fs); ph.setFreq(500);
  double mn = 1e9, fmn = 0;
  for (double f = 40; f < 12000; f *= 1.06) { ph.reset(); double mx = 0; const int N = (int)(fs * std::max(0.3, 20 / f)); const double amp = 0.003;
    for (int i = 0; i < N; i++) { double y = ph.step(amp * std::sin(2 * PI * f * i / fs)); if (i > N / 2) mx = std::max(mx, std::fabs(y)); }
    if (db(mx / amp) < mn) { mn = db(mx / amp); fmn = f; } }
  // Kerben eines Phasers mit vier Allpässen gleicher Frequenz f_p: Phase 180° bei f = f_p (zwei Stufen je 90° … ) → erste Kerbe bei f_p·tan(45°) = f_p
  const double dry = p.ph_rf / p.ph_rdry, wet = p.ph_rf / p.ph_rwet; std::printf("  Mischung trocken %.3f, Phaser %.3f → Kerbentiefe theoretisch %.1f dB; gemessen tiefste Stelle %.1f dB bei %.0f Hz\n", dry, wet, db(dry - wet), mn, fmn);
  chk(std::fabs(fmn - 500) < 80, "Kerbe nicht bei der Allpass-Frequenz"); chk(std::fabs(mn - db(dry - wet)) < 2.5, "Kerbentiefe falsch"); }

static void testUnit(bool quick) { std::printf("[geraet] Durchgang (Filter aus), 1 kHz, −20 dBFS, MAIN 6 (Grundstellung), Rechenzeit\n");
  Setting s; s.mpole = 0; s.spole = 0; Unit u; u.init(48000, 2, Parts(), s);
  const int N = 48000; std::vector<float> l(N), r(N); for (int i = 0; i < N; i++) l[i] = r[i] = (float)(0.1 * std::sin(2 * PI * 1000 * i / 48000.0));
  u.process(l.data(), r.data(), N); double mx = 0; for (int i = N / 2; i < N; i++) mx = std::max(mx, (double)std::fabs(l[i]));
  { Parts p; const double ex = db(taper(s.main, p.logm) * (1 + p.out_rf / p.out_rg) * std::abs(Eq::resp(p, s.hi, s.lo, 1000)));
    std::printf("  Verstärkung %.2f dB (Erwartung aus EQ, MAIN %.2f und IC2: %.2f dB)\n", db(mx / 0.1), s.main, ex); chk(std::fabs(db(mx / 0.1) - ex) < 0.1, "Durchgangsverstärkung"); }
  // Laufzeit: Impuls
  { Unit v; v.init(48000, 2, Parts(), s); std::vector<float> a(512, 0.f), b(512, 0.f); a[0] = b[0] = 0.5f; v.process(a.data(), b.data(), 512); int pk = 0; for (int i = 0; i < 512; i++) if (std::fabs(a[i]) > std::fabs(a[pk])) pk = i;
    std::printf("  Laufzeit %d Abtastwerte (Überabtastung %d)\n", pk, Unit::LAT); chk(pk == Unit::LAT, "Laufzeit"); }
  // Rechenzeit: alle vier Zellen, LFO auf die Eckfrequenz, Phaser und Distortion an
  Setting t; t.mpole = 2; t.spole = 1; t.route = 2; t.mode = 1; t.clk = 0; t.rate = 0.7; t.phon = true; t.dison = true; t.mres = 0.7; t.sres = 0.7;
  for (int os : {1, 2}) { Unit w; w.init(48000, os, Parts(), t); const int sec = quick ? 2 : 6; std::vector<float> a(256), b(256); auto t0 = std::chrono::steady_clock::now(); long n = 0;
    for (int blk = 0; blk < sec * 48000 / 256; blk++) { for (int i = 0; i < 256; i++) { a[i] = (float)(0.3 * std::sin(2 * PI * 110 * n / 48000.0)); b[i] = a[i]; n++; } w.process(a.data(), b.data(), 256); }
    double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); std::printf("  Überabtastung %d: %.1f %% Echtzeit (ein Kern)\n", os, 100 * el / sec);
    chk(el / sec < 0.25, "zu langsam"); } }

static void testLfo() { std::printf("[lfo] Tempo 120, Viertel: LFO-Periode; Host-Takt an der Songposition\n");
  Setting s; s.mode = 1; s.clk = 1; s.tempo = 120; s.beat = 3; s.wave = 2; Unit u; u.init(48000, 1, Parts(), s);
  std::vector<float> a(48), b(48); double last = 0; int wraps = 0; for (int k = 0; k < 4000; k++) { u.process(a.data(), b.data(), 48); if (u.modNow < last - 0.5) wraps++; last = u.modNow; }
  std::printf("  4 s: %d Umläufe (Erwartung 8)\n", wraps); chk(wraps == 8 || wraps == 7, "LFO-Tempo");
  s.clk = 2; u.setTarget(s); u.transport(true, 90, 2.25, true); u.process(a.data(), b.data(), 48); std::printf("  Host 2,25 Viertel, Sägezahn: %.3f (Erwartung 0,25)\n", u.modNow); chk(std::fabs(u.modNow - 0.25) < 0.01, "Host-Takt"); }

// Tonhöhe der Selbstoszillation gegen die Kennlinie der Eckfrequenz (Nulldurchgänge)
static void testPitch() { std::printf("[tonhoehe] Selbstoszillation (RES 127, 2 Pole BP, Mono) gegen die geschätzte Kennlinie CUTOFF → Hz\n"); Law law; law.p = Parts();
  for (double cut : {0.7, 0.8, 0.9, 1.0}) { Setting s; s.mpole = 1; s.spole = 0; s.route = 1; s.mtype = 2; s.mcut = cut; s.mres = 1; Unit u; u.init(48000, 2, Parts(), s);
    const int N = 96000; std::vector<float> l(N, 0.f), r(N, 0.f); u.process(l.data(), r.data(), N); int zc = 0; double t0 = -1, t1 = 0;
    for (int i = N / 2 + 1; i < N; i++) if (l[i - 1] < 0 && l[i] >= 0) { double t = i - 1 + l[i - 1] / (l[i - 1] - l[i]); if (t0 < 0) t0 = t; t1 = t; zc++; }
    const double f = zc > 1 ? (zc - 1) * 48000.0 / (t1 - t0) : 0, fk = law.fOf(cut), fq = law.gain(law.cvCut(cut)) * law.fu();
    std::printf("  CUTOFF %.2f: %.1f Hz, Kennlinie %.1f Hz, nach 12-Bit-DAC %.1f Hz (%.2f %%)\n", cut, f, fk, fq, 100 * (f / fq - 1)); chk(std::fabs(f / fq - 1) < 0.03, "Tonhöhe der Selbstoszillation"); } }
// kräftiger Eingang, alle Betriebsarten durcheinander: endlich und begrenzt
static void testRobust() { std::printf("[robust] 300 Zufallseinstellungen, Eingang 0 dBFS Rauschen/Sägezahn\n"); uint32_t z = 99; auto rr = [&]() { z = z * 1664525u + 1013904223u; return (z >> 8) / 16777216.0; };
  double mx = 0; int bad = 0;
  for (int k = 0; k < 300; k++) { Setting s; s.mpole = (int)(rr() * 4); s.spole = (int)(rr() * 3); s.mtype = (int)(rr() * 4); s.stype = (int)(rr() * 4); s.mcut = rr(); s.scut = rr(); s.mres = rr(); s.sres = rr();
    s.mode = (int)(rr() * 3); s.wave = (int)(rr() * 4); s.dest = (int)(rr() * 2); s.tcut = rr() < 0.7; s.tres = rr() < 0.4; s.depth = rr(); s.rate = rr(); s.lrph = rr(); s.clk = (int)(rr() * 2);
    s.phon = rr() < 0.5; s.dison = rr() < 0.5; s.disout = rr(); s.hi = rr(); s.lo = rr(); s.main = rr(); s.route = (int)(rr() * 3); s.link = rr() < 0.3; s.inv = rr() < 0.5; s.trig = rr() < 0.3; s.mlev = rr(); s.slev = rr(); s.pan = rr();
    Unit u; u.init(rr() < 0.5 ? 44100 : 96000, rr() < 0.5 ? 1 : 2, Parts(), s); std::vector<float> l(4096), r(4096);
    for (int b = 0; b < 6; b++) { for (int i = 0; i < 4096; i++) { l[i] = (float)(2 * rr() - 1); r[i] = (float)(((i * 7) % 400) / 200.0 - 1); } u.process(l.data(), r.data(), 4096);
      for (int i = 0; i < 4096; i++) { if (!std::isfinite(l[i]) || !std::isfinite(r[i])) bad++; mx = std::max(mx, (double)std::max(std::fabs(l[i]), std::fabs(r[i]))); } } }
  std::printf("  nicht endlich: %d, größter Ausgang %.2f (Grenze der Operationsverstärker %.2f)\n", bad, mx, Parts().vsat / 6.93); chk(bad == 0, "NaN/Inf"); chk(mx <= Parts().vsat / 6.93 + 1e-6, "Ausgang über der Grenze"); }

// Fester Ablauf für den Vergleich mit WebAssembly: Parameter (kaskade_params.hpp) → settingOf, 48 kHz, Blöcke zu 128, 2 s Sinus-Gleitton links, Kosinus rechts,
// nach 1 s andere Einstellung. Ausgabe: L und R abwechselnd als float32
static double wavP(int i, int phase) { double v = kaskade::PD[i].def;
  switch (i) { case kaskade::P_SPOLE: return 2; case kaskade::P_MPOLE: return 1; case kaskade::P_MTYPE: return 2; case kaskade::P_ROUTE: return 2; case kaskade::P_SCUT: return phase ? 70 : 85; case kaskade::P_SRES: return 60;
    case kaskade::P_MODE: return 1; case kaskade::P_CLK: return 1; case kaskade::P_LRPH: return 64; case kaskade::P_PHON: return phase; case kaskade::P_DISON: return phase; case kaskade::P_MRES: return 40; default: return v; } }
static int wavOut(const char *path) { mfc::Unit u; u.vin = kaskade::vinOf(16); u.init(48000, 2, mfc::Parts(), kaskade::settingOf([](int i) { return wavP(i, 0); }));
  const int FS = 48000, N = 2 * FS, B = 128; std::vector<float> out(2 * N); std::vector<float> l(B), r(B); double ph = 0;
  for (int p = 0; p < N; p += B) { if (p == FS) u.setTarget(kaskade::settingOf([](int i) { return wavP(i, 1); }));
    for (int i = 0; i < B; i++) { const double f = 60 * std::pow(100.0, (p + i) / (double)N); ph += 2 * PI * f / FS; l[i] = (float)(0.4 * std::sin(ph)); r[i] = (float)(0.4 * std::cos(ph)); }
    u.process(l.data(), r.data(), B); for (int i = 0; i < B; i++) { out[2 * (p + i)] = l[i]; out[2 * (p + i) + 1] = r[i]; } }
  FILE *f = std::fopen(path, "wb"); if (!f) return 2; std::fwrite(out.data(), sizeof(float), out.size(), f); std::fclose(f); std::printf("%s: %d Abtastwerte stereo\n", path, N); return 0; }

// Frequenzgang der Grundstellung wie ks_plot (Stereo, mit EQ) bei 1 kHz und 20 kHz, als Vergleich für tests/kaskadewasm.js
static int plotOut() { mfc::Setting s = kaskade::settingOf([](int i) { return kaskade::PD[i].def; }); mfc::Parts v; mfc::Fw fw; const double e0 = std::abs(mfc::Eq::resp(v, 0.5, 0.5, 1000));
  double r[2]; const double fq[2] = {1000, 20000}; for (int k = 0; k < 2; k++) r[k] = 20 * std::log10(std::abs(mfc::Eq::resp(v, s.hi, s.lo, fq[k])) / e0 * std::abs(mfc::response(v, fw, s, 1, fq[k])) + 1e-30);
  std::printf("%.4f,%.4f\n", r[0], r[1]); return 0; }
int main(int argc, char **argv) { if (argc > 2 && std::strcmp(argv[1], "wav") == 0) return wavOut(argv[2]); if (argc > 1 && std::strcmp(argv[1], "plot") == 0) return plotOut(); const bool q = argc > 1 && std::strcmp(argv[1], "q") == 0;
  testCell(); testIdeal(); testTime(); testRoute(); testEq(); testPhaser(); testLfo(); testOsc(); testPitch(); testRobust(); testUnit(q);
  std::printf(fails ? "mfc42test: %d ABWEICHUNG(EN)\n" : "mfc42test: bestanden\n", fails); return fails ? 1 : 0; }
