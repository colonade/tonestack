// Prüfungen des MFC42-Nachbaus (mfc42_core.hpp).   build/mfc42test [q]
//  zelle:   Zustandsmodell der Filterzelle gegen ein DK-Netz aus den Bauteilwerten des Plans (Operationsverstärker, VCAs als gesteuerte Stromquellen)
//  ideal:   gegen die Formel des idealen Zustandsvariablenfilters (f0 = g·fu, Q = R/(Rs·gq))
//  zeit:    exakte Diskretisierung: Sinus durch Cell::step gegen den Betrag aus Cell::resp
//  oszill:  Selbstoszillation bei hoher RESONANCE (nur Rauschen am Eingang)
//  route:   Belegung der Zellen je Polzahl
//  eq:      Baxandall flach, Anhebung/Absenkung in der richtigen Richtung
//  phaser:  Allpässe (Kleinsignal) und Kerbe der Mischung
//  geraet:  Durchgang, Pegel, Rechenzeit
//  glatt:   Steuerspannungen ohne Stufen (ab 1.4): Treppen im Firmware-Takt gegen eine Rechnung mit Neuberechnung an jedem Abtastwert; CUTOFF
//           stufenlos (selbstschwingend langsam gedreht: keine Tonhöhensprünge)
//  anzeige: Aussteuerung (ab 1.5) mit Hochpassknoten und Phaser-OTAs; Eingangsstufen begrenzt
//  fix16:   Befunde der Baugruppenprüfung (ab 1.6): zyklische Hüllkurve mit S/R, kurzer TRIGGER, PAN linear, Rampen der Pegel, IC2 ohne Aliasing,
//           EQ und QUALITY ohne Speicheranforderung, Phaser-Steuerweg (C178, lineares Gesetz), Gleichanteil, Host-Tempo, Denormale einer Zelle
//  wav:     build/mfc42test wav datei.f32 – fester Ablauf (Parameter wie im Plugin) als Vergleich für den WebAssembly-Kern (tests/fakeeiwasm.js)
#include "fakeei_params.hpp"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <new>
using namespace mfc;
// Speicheranforderungen zählen (Prüfung „ohne Speicheranforderung im Audio-Faden“)
static long g_new = 0;
void *operator new(std::size_t n) { g_new++; if (void *p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void *p) noexcept { std::free(p); }
void operator delete(void *p, std::size_t) noexcept { std::free(p); }
static int fails = 0;
static void chk(bool ok, const char *what) { if (!ok) { fails++; std::printf("  ABWEICHUNG: %s\n", what); } }
static double db(double x) { return 20 * std::log10(std::max(x, 1e-30)); }

// Zelle als Netz: IC9A, IC9B (NJM4558), IC11A/B (Integratoren), VCAs als (invertierende) Stromquellen g/R
static dk::Net cellNet(const Parts &p, double g, double gq) { dk::Net o; const double A = 1e6;
  auto opamp = [&](const std::string &pl, const std::string &mi, const std::string &out) { o.r(out, "0", 1.0); o.vccs("0", out, pl, mi, A); };
  o.src("in", 1e-3, 0);
  o.r("in", "n9a", p.rs); o.r("n9a", "o9a", p.rs); opamp("0", "n9a", "o9a");                       // R246, R248
  o.r("o9a", "n9b", p.rs); o.r("lp", "n9b", p.rs); o.r("n9b", "hp", p.rs); opamp("0", "n9b", "hp");  // R249, R251, R252
  // SSM2164-Kanäle invertieren (Strom in den Summierpunkt = −g·u/R), die Integratoren ebenfalls: BP = −(ω/s)·HP, LP = (ω/s)²·HP (ab 1.6 auch im Modell)
  // R322 → IC31A → IC11A, C271
  o.vccs("0", "n11a", "hp", "0", g / p.rv); o.c("n11a", "bp", p.ci); opamp("0", "n11a", "bp");
  // R324 → IC31B → IC11B, C272
  o.vccs("0", "n11b", "bp", "0", g / p.rv); o.c("n11b", "lp", p.ci); opamp("0", "n11b", "lp");
  // R318 → IC31D → Summierpunkt IC9A
  o.vccs("0", "n9a", "bp", "0", gq / p.rv);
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

static void testOsc() { std::printf("[oszill] nur Rauschen am Eingang, 2 Pole LP, Mono; Spitze nach 1 s (* = Zelle instabil, Unit::osc)\n");
  for (double cut : {0.3, 0.6, 0.85}) { std::printf("  CUTOFF %.2f:", cut);
    for (double res : {0.5, 0.8, 0.9, 0.95, 1.0}) { Setting s; s.mpole = 1; s.spole = 0; s.route = 1; s.mcut = cut; s.mres = res; Unit u; u.init(48000, 2, Parts(), s);
      std::vector<float> l(48000, 0.f), r(48000, 0.f); u.process(l.data(), r.data(), 48000); double mx = 0; for (int i = 24000; i < 48000; i++) mx = std::max(mx, (double)std::fabs(l[i]));
      std::printf("  RES %.2f %6.1f dBFS%s", res, db(mx), u.osc ? "*" : ""); if (res == 1.0 && cut > 0.5) chk(u.osc, "keine Selbstoszillation bei RESONANCE 127"); if (res == 1.0 && cut > 0.8) chk(mx > 0.3, "Selbstoszillation zu leise");
      if (res == 0.5) { chk(mx < 1e-3, "Schwingen schon bei RESONANCE 64"); chk(!u.osc, "instabil schon bei RESONANCE 64"); } }
    std::printf("\n"); }
  Law law; Parts p; law.p = p; std::printf("  Einsatz (Rechnung): Güte bei RES 1,0 = %.0f, Nacheilung 2·ω0·τ bei 1 kHz = %.2e, Dämpfung 1/(2Q) = %.2e\n",
    p.rv / (p.rs * law.gain(law.cvRes(1))), 2 * 1000 / p.lag_bw, p.rs * law.gain(law.cvRes(1)) / (2 * p.rv)); }

// Resonanz (ab 1.3): Einsatz der Selbstoszillation (Cell::unstable) gegen den Spektralradius der diskreten Zelle, Kurve mit Polpunkt,
// begrenzter Hochpassknoten, nicht endlicher Eingang
static double logRho(const Cell &c) { M7 P; P.n = 5; for (int i = 0; i < 5; i++) for (int j = 0; j < 5; j++) P(i, j) = c.Phi[i * 5 + j]; double lg = 0;
  for (int k = 0; k < 40; k++) { double nr = 0; for (double v : P.a) nr = std::max(nr, std::fabs(v)); for (auto &v : P.a) v /= nr; lg = 2 * (lg + std::log(nr)); P = mul(P, P); }
  double nr = 0; for (double v : P.a) nr = std::max(nr, std::fabs(v)); return (lg / 2 + std::log(nr) / 2) / std::ldexp(1.0, 39); }
static void testRes() { std::printf("[resonanz] Einsatz der Selbstoszillation: Formel (Hurwitz) gegen Spektralradius der diskreten Zelle, 96 kHz\n");
  Parts p; Law law; law.p = p; int bad = 0, n = 0;
  for (int cut = 0; cut <= 127; cut += 9) { int onset = -1;
    for (int res = 0; res <= 127; res++) { const double g = law.gain(law.cvCut(cut / 127.0)), gq = law.gain(law.cvRes(res / 127.0)); Cell c; c.design(p, g, gq, 1 / 96000.0);
      const double lr = logRho(c); const bool u = Cell::unstable(p, g, gq); n++; if (std::fabs(lr) > 1e-12 && u != (lr > 0)) { bad++; std::printf("  CUTOFF %d RES %d: Formel %d, Spektralradius %.3e\n", cut, res, u, lr); }
      if (u && onset < 0) onset = res; }
    std::printf("  CUTOFF %3d (%5.0f Hz): schwingt ab RES %s\n", cut, Cell::poleHz(p, law.gain(law.cvCut(cut / 127.0))), onset < 0 ? "nie" : std::to_string(onset).c_str()); }
  std::printf("  %d Einstellungen, %d Widersprüche\n", n, bad); chk(bad == 0, "Einsatz der Selbstoszillation: Formel widerspricht der Zelle");
  // Kurve: Rasterpunkt auf der Polfrequenz gegen dichte Abtastung (Spitze bei RES 96 und 120, Kerbe)
  for (int ty : {2, 3}) for (double res : {96.0, 120.0}) { Setting st; st.mpole = 1; st.spole = 0; st.mtype = ty; st.mcut = 70 / 127.0; st.mres = res / 127.0; Fw fw;
    double fr[160]; for (int i = 0; i < 160; i++) fr[i] = 20 * std::pow(1000.0, i / 159.0); const int k = snapPole(fr, 160, channelPole(p, fw, st, 0));
    double grid = ty == 3 ? 1e9 : -1e9, dense = grid; for (int i = 0; i < 160; i++) { const double d = 20 * std::log10(std::abs(response(p, fw, st, 0, fr[i]))); grid = ty == 3 ? std::min(grid, d) : std::max(grid, d); }
    for (int i = 0; i < 200000; i++) { const double d = 20 * std::log10(std::abs(response(p, fw, st, 0, 20 * std::pow(1000.0, i / 199999.0)))); dense = ty == 3 ? std::min(dense, d) : std::max(dense, d); }
    std::printf("  %s RES %.0f: Raster mit Polpunkt %.1f dB, dicht %.1f dB (Index %d)\n", ty == 3 ? "Kerbe" : "Bandpass", res, grid, dense, k);
    chk(ty == 3 ? grid < std::max(dense, -60.0) + 1 : grid > dense - 0.5, "Kurve verfehlt Spitze oder Kerbe"); }
  // Hochpassknoten: 10 V Spitze bei 100 Hz in einen Hochpass mit hoher Resonanz; Spannung, die der Integrator-VCA sieht (J1·R/g)
  { const double g = law.gain(law.cvCut(0.3)), gq = law.gain(law.cvRes(0.7)); Cell c; c.design(p, g, gq, 1 / 96000.0); double o[4], mx = 0;
    for (int i = 0; i < 96000; i++) { c.step(10 * std::sin(2 * PI * 100 * i / 96000.0), o); mx = std::max(mx, std::fabs(c.s[2]) * p.rv / g); }
    std::printf("  Hochpassknoten bei 10 V Eingang: höchstens %.2f V (Grenze %.1f V)\n", mx, p.vsat); chk(mx < p.vsat * 1.02, "Hochpassknoten unbegrenzt"); }
  // nicht endlicher Eingang: danach wieder endlich
  { Setting st; st.mpole = 2; st.spole = 2; st.route = 2; st.mres = 0.9; st.sres = 0.9; st.phon = true; st.dison = true; Unit u; u.init(48000, 2, p, st);
    std::vector<float> a(4800), b(4800); for (int i = 0; i < 4800; i++) a[i] = b[i] = (float)(0.3 * std::sin(i * 0.05)); a[100] = NAN; b[200] = INFINITY; u.process(a.data(), b.data(), 4800);
    for (int i = 0; i < 4800; i++) a[i] = b[i] = (float)(0.3 * std::sin(i * 0.05)); u.process(a.data(), b.data(), 4800); int nf = 0; for (int i = 0; i < 4800; i++) nf += !std::isfinite(a[i]) || !std::isfinite(b[i]);
    std::printf("  NaN/Inf am Eingang: danach %d nicht endliche Ausgangswerte\n", nf); chk(nf == 0, "NaN/Inf bleibt in den Zuständen"); } }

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

// Phaser nach dem Scan: IC16A-Summierer mit Mitkopplung über IC16B, vier Allpässe, Mischung IC18A. Kleinsignal gegen die Formel
//   A = ((s − ωa)/(s + ωa))⁴, HP = −Rf·sC/(1 + sRC), X1 = g1·U/(1 + g2·HP·A), Ausgang = −(Rf/27K + Rf/47K·A)·X1
static void testPhaser() { std::printf("[phaser] Kleinsignal gegen die Formel (Aufbau laut Scan), Allpass-Frequenz 500 Hz, 96 kHz\n");
  Parts p; Phaser ph; const double fs = 96000, fa = 500; ph.init(p, 1 / fs); ph.iabc = fa * 2 * PI * p.ph_c * 2 * p.ph_vt / ph.ky; double worst = 0, nl = 0, nh = 0, mnl = 1e9, mnh = 1e9, band = 0;
  for (double f = 60; f < 12000; f *= 1.03) { ph.reset(); double mx = 0; const int N = (int)(fs * std::max(0.4, 30 / f)); const double amp = 0.003;
    for (int i = 0; i < N; i++) { double y = ph.step(amp * std::sin(2 * PI * f * i / fs)); if (i > N / 2) mx = std::max(mx, std::fabs(y)); }
    // je Stufe (ab 1.6 mit Basisstrom der Puffer gb = dIB/dy und der Steilheit im Ruhepunkt): Y/X = (sC − gm·kx)/(sC + gm·ky + gb); Nassweg ohne Gleichanteil (0,5 Hz)
    typedef std::complex<double> C; const C sj(0, 2 * PI * f); C A = 1; ph.reset();
    for (int st = 0; st < 4; st++) { const double th = ph.F[st] / ph.iabc, gm = ph.iabc * ph.a * (1 - th * th), gb = p.ph_ib / (p.ph_vcc - p.ph_vbias); A *= (sj * p.ph_c - gm * ph.kx) / (sj * p.ph_c + gm * ph.ky + gb); }
    const C hd = sj / (sj + 2 * PI * 0.5);
    const C HP = -p.ph_hf * sj * p.ph_hc / (1.0 + sj * p.ph_hr * p.ph_hc); const double g1 = 1 + p.ph_rf16a / p.ph_r470, g2 = p.ph_rf16a / p.ph_r470;
    const C X1 = g1 / (1.0 + g2 * HP * A), out = -(p.ph_rf / p.ph_rdry + p.ph_rf / p.ph_rwet * A * hd) * X1; const double ref = db(std::abs(out)), got = db(mx / amp);
    worst = std::max(worst, std::fabs(got - ref)); if (f < fa && got < mnl) { mnl = got; nl = f; } if (f > fa && f < 4 * fa && got < mnh) { mnh = got; nh = f; } if (f > 8000) band = std::max(band, got); }
  std::printf("  größte Abweichung von der Formel %.2f dB; Kerben %.0f Hz (%.1f dB) und %.0f Hz (%.1f dB), Erwartung %.0f / %.0f Hz; breites Band über 8 kHz %+.1f dB\n",
    worst, nl, mnl, nh, mnh, fa * 0.4142, fa * 2.4142, band);
  chk(worst < 0.2, "Phaser weicht von der Formel ab"); chk(std::fabs(nl / (fa * 0.4142) - 1) < 0.08 && std::fabs(nh / (fa * 2.4142) - 1) < 0.08, "Kerben nicht bei 0,414·f und 2,414·f");
  chk(band > 7 && band < 11, "breites Band nicht etwa +9 dB (Mitkopplung)");
  // Großsignal: Phaser::step (Schleife einmal linearisiert) gegen dieselbe Diskretisierung mit voll gelöster Schleife (Halbieren über X1, je Stufe Newton
  // bis zur Konvergenz, OTA und Begrenzer ohne Linearisierung); 1 kHz, 0,3 … 4 V, Allpässe 500 Hz, 96 kHz
  { std::printf("  Großsignal gegen die voll gelöste Schleife:");
    for (double amp : {0.3, 1.0, 2.0, 4.0}) { Phaser a; a.init(p, 1 / fs); a.iabc = ph.iabc; a.reset(); Phaser r = a; double e2 = 0, s2 = 0;
      for (int i = 0; i < (int)(0.2 * fs); i++) { const double u = amp * std::sin(2 * PI * 1000 * i / fs), ya = a.step(u);
        const double R = r.p.ph_hr, gC = 2 * r.p.ph_hc / r.T, ieq = gC * r.hpX + r.hpS, A1 = gC / (1 + R * gC), B1 = -ieq / (1 + R * gC);
        const double g1 = 1 + r.p.ph_rf16a / r.p.ph_r470, g2 = r.p.ph_rf16a / r.p.ph_r470, c = g1 * u + g2 * r.p.ph_hf * B1, K = g2 * r.p.ph_hf * A1, h = r.T / (2 * r.p.ph_c), kxy = r.kx + r.ky;
        double zs[4], Xs[4];
        auto chain = [&](double X1) { double w = X1; for (int st = 0; st < 4; st++) { const double X = w, ib = r.IB[st]; double z = r.q[st];
            for (int it = 0; it < 200; it++) { const double th = std::tanh(r.a * (kxy * X - r.ky * z)), g = z - r.q[st] - h * (r.iabc * th + ib + r.F[st] + ib), d = 1 + h * r.iabc * r.a * r.ky * (1 - th * th), dz = g / d; z -= dz; if (std::fabs(dz) < 1e-15) break; }
            zs[st] = z; Xs[st] = X; w = softLim(X - z, r.p.vsat); } return w; };
        double lo = -r.p.vsat, hi = r.p.vsat; for (int it = 0; it < 200; it++) { const double m = 0.5 * (lo + hi); if (softLim(c + K * chain(m), r.p.vsat) - m > 0) lo = m; else hi = m; }
        const double X1 = 0.5 * (lo + hi), w = chain(X1);
        for (int st = 0; st < 4; st++) { r.q[st] = zs[st]; r.F[st] = r.iabc * std::tanh(r.a * (kxy * Xs[st] - r.ky * zs[st])); r.IB[st] = r.ibOf(Xs[st] - zs[st]); }
        r.wPrev = w; r.wdc += r.kdc * (w - r.wdc); { const double vc = (w + R * ieq) / (1 + R * gC); r.hpS = gC * vc - ieq; r.hpX = vc; }
        const double yr = -(r.p.ph_rf / r.p.ph_rdry * X1 + r.p.ph_rf / r.p.ph_rwet * (w - r.wdc)); if (i > (int)(0.1 * fs)) { e2 += (ya - yr) * (ya - yr); s2 += yr * yr; } }
      const double ed = 10 * std::log10(e2 / s2 + 1e-300); std::printf(" %.1f V %.0f dB", amp, ed); chk(ed < -40, "Phaser großsignal weicht von der gelösten Schleife ab"); }
    std::printf("\n"); } }

// Prüfungen aus dem Code-Review (1.3): Distortion, Umschalten, Denormale, Firmware (DEPTH/PAN-Mitte, Hüllkurve als Tor, Zufall), Überabtastung umschalten
static void testReview() { std::printf("[review] Distortion, Umschalten, Denormale, Firmware, Quality\n"); Parts p;
  // Distortion: Kleinsignal (Verstärkung 4,7K/100K und 2,2K/22K-Teiler; Erwartung aus der Schaltung) und Newton gegen eine fein gerechnete Lösung
  { Dist d; d.init(p, 1 / 96000.0); double mx = 0; for (int i = 0; i < 96000; i++) { const double y = d.step(1e-4 * std::sin(2 * PI * 1000 * i / 96000.0)) * p.ds_rv; if (i > 48000) mx = std::max(mx, std::fabs(y)); }
    const double ref = p.ds_rf / p.ds_rin * p.ds_rv / (p.ds_rs + p.ds_rv); std::printf("  Distortion Kleinsignal %.2f dB (Schaltung %.2f dB)\n", db(mx / 1e-4), db(ref)); chk(std::fabs(db(mx / 1e-4) - db(ref)) < 0.3, "Distortion Kleinsignal");
    // Newton gegen Bisektion derselben Knotengleichung (der Rest ist in v streng fallend): gleicher Zustand, gleiche Rechnung bis auf den Löser
    Dist a; a.init(p, 1 / 96000.0); double worst = 0;
    for (int i = 0; i < 9600; i++) { const double x = 0.66 * std::sin(2 * PI * 4321 * i / 96000.0) * (1 + 3 * (i % 997 == 0)); Dist r = a; const double T = r.T;
      const double G = -p.ds_rf / p.ds_rin, al = std::tan(std::min(T / (2 * p.ds_rf * p.ds_cf), 0.49 * PI)), y = softLim((r.y19 * (1 - al) + al * G * (x + r.xin)) / (1 + al), p.vsat), hc = T / (2 * p.ds_c279);
      const double src = y - r.vc - hc * r.ic, Rs = p.ds_rs + hc, gC = p.ds_c / T, ieq = gC * r.d, nvt = p.ds_n * 0.02585;
      auto res = [&](double v) { const double e = std::exp(std::min(60.0, std::fabs(v) / nvt)); return (src - v) / Rs - v / p.ds_rv - p.ds_is * (e - 1) * (v < 0 ? -1 : 1) - (gC * v - ieq); };
      double lo = -3, hi = 3; for (int k = 0; k < 200; k++) { const double m = 0.5 * (lo + hi); if (res(m) > 0) lo = m; else hi = m; }
      a.step(x); worst = std::max(worst, std::fabs(a.d - 0.5 * (lo + hi))); }
    std::printf("  Distortion: Newton gegen Bisektion, größte Abweichung am Diodenknoten %.2e V (auch bei Sprüngen auf das Vierfache)\n", worst); chk(worst < 1e-6, "Distortion: Newton konvergiert nicht"); }
  // Umschalten PHASER/DISTORTION: größter Sprung zwischen zwei Abtastwerten gegen den Lauf
  { Setting st; st.mpole = 0; st.spole = 0; Unit u; u.init(48000, 2, p, st); std::vector<float> a(4800), b(4800); double run = 0, sw = 0;
    auto blk = [&](double &mx) { for (int i = 0; i < 4800; i++) a[i] = b[i] = (float)(0.3 * std::sin(2 * PI * 440 * i / 48000.0)); u.process(a.data(), b.data(), 4800); for (int i = 1; i < 4800; i++) mx = std::max(mx, (double)std::fabs(a[i] - a[i - 1])); };
    blk(run); st.phon = true; st.dison = true; u.setTarget(st); blk(sw); double run2 = 0; blk(run2); st.phon = false; st.dison = false; u.setTarget(st); blk(sw);
    std::printf("  Umschalten PHASER+DISTORTION: größter Sprung %.3f (im Lauf %.3f / %.3f)\n", sw, run, run2); chk(sw < 1.5 * std::max(run, run2), "Klick beim Umschalten"); }
  // Denormale: 5 s Stille mit Filtern aus, Phaser und Distortion an; kein Zustand subnormal
  { Setting st; st.mpole = 0; st.spole = 0; st.phon = true; st.dison = true; Unit u; u.init(48000, 2, p, st); std::vector<float> a(48000, 0.f), b(48000, 0.f);
    for (int k = 0; k < 5; k++) { std::fill(a.begin(), a.end(), 0.f); std::fill(b.begin(), b.end(), 0.f); u.process(a.data(), b.data(), 48000); }
    int sub = 0; auto c = [&](double v) { sub += std::fpclassify(v) == FP_SUBNORMAL; }; for (int k = 0; k < 2; k++) { c(u.ph[k].hpX); c(u.ph[k].hpS); for (int i = 0; i < 4; i++) { c(u.ph[k].q[i]); c(u.ph[k].F[i]); } c(u.ds[k].d); c(u.ds[k].vc); c(u.ds[k].ic); c(u.ds[k].y19); for (double h : u.eq[k].run.h) c(h); }
    std::printf("  nach 5 s Stille: %d subnormale Zustände\n", sub); chk(sub == 0, "Denormale in der Stille"); }
  // DEPTH 64 und PAN 64
  { Setting st; st.mode = 1; st.clk = 0; st.rate = 0.8; st.depth = 64 / 127.0; st.dest = 1; st.tcut = true; st.tres = true; Unit u; u.init(48000, 2, p, st); std::vector<float> a(480), b(480); double g0 = u.gCell[2], mxd = 0;
    for (int k = 0; k < 200; k++) { u.process(a.data(), b.data(), 480); mxd = std::max(mxd, std::fabs(u.gCell[2] / g0 - 1)); }
    std::printf("  DEPTH 64: größte Änderung der Eckfrequenz %.2e; PAN 64: L/R %.4f\n", mxd, (st.pan = 64 / 127.0, u.setTarget(st), u.firm(0), u.rPanL.v / u.rPanR.v)); chk(mxd < 1e-12, "DEPTH 64 moduliert"); chk(std::fabs(u.rPanL.v / u.rPanR.v - 1) < 1e-9, "PAN 64 nicht in der Mitte"); }
  // Hüllkurve: TRIGGER 10 ms bei Decay 127 → nach 200 ms praktisch aus (Tor); ENVELOPE zyklisch unverändert
  { Setting st; st.mode = 0; st.a = 0; st.d = 1; st.s = 0.5; st.r = 0; Unit u; u.init(48000, 1, p, st); std::vector<float> a(480), b(480); st.trig = true; u.setTarget(st); u.process(a.data(), b.data(), 480);
    st.trig = false; u.setTarget(st); for (int k = 0; k < 20; k++) u.process(a.data(), b.data(), 480); std::printf("  TRIGGER 10 ms, Decay 127: Hüllkurve nach 200 ms %.4f\n", u.env); chk(u.env < 0.01, "Hüllkurve folgt dem Loslassen nicht"); }
  // Zufall wiederholbar: zweimal gleich (init) und nach reset gleich
  { Setting st; st.mode = 1; st.wave = 3; st.clk = 0; st.rate = 0.9; st.dest = 1; Unit u1, u2; u1.init(48000, 2, p, st); u2.init(48000, 2, p, st); std::vector<float> a(4800), b(4800), c(4800), d(4800); double diff = 0;
    for (int k = 0; k < 10; k++) { for (int i = 0; i < 4800; i++) a[i] = b[i] = c[i] = d[i] = (float)(0.2 * std::sin(i * 0.03)); u1.process(a.data(), b.data(), 4800); u2.process(c.data(), d.data(), 4800); for (int i = 0; i < 4800; i++) diff = std::max(diff, (double)std::fabs(a[i] - c[i])); }
    std::printf("  Zufallswelle zweimal gerechnet: Unterschied %.2e\n", diff); chk(diff == 0, "Zufall nicht wiederholbar"); }
  // Quality: 2× → 4× → 2× ohne nicht endliche Werte, Laufzeit bleibt 64
  { Setting st; st.mpole = 2; st.mres = 0.6; Unit u; u.init(48000, 0, p, st); std::vector<float> a(4800), b(4800); int nf = 0; double mx = 0;
    for (int k = 0; k < 6; k++) { st.qual = (k / 2) % 2; u.setTarget(st); for (int i = 0; i < 4800; i++) a[i] = b[i] = (float)(0.3 * std::sin(i * 0.05)); u.process(a.data(), b.data(), 4800); for (int i = 0; i < 4800; i++) { nf += !std::isfinite(a[i]); mx = std::max(mx, (double)std::fabs(a[i])); } }
    std::printf("  Quality 2×/4× umgeschaltet: %d nicht endlich, Spitze %.3f, Überabtastung jetzt %d\n", nf, mx, u.os); chk(nf == 0 && mx < 1.2, "Quality-Umschaltung");
    Unit v; st.qual = 1; st.mpole = 0; st.spole = 0; v.init(48000, 0, p, st); std::vector<float> x(256, 0.f), y(256, 0.f); x[0] = y[0] = 0.5f; v.process(x.data(), y.data(), 256); int pk = 0; for (int i = 1; i < 256; i++) if (std::fabs(x[i]) > std::fabs(x[pk])) pk = i;
    std::printf("  Quality 4×: Laufzeit %d (Überabtastung %d)\n", pk, v.os); chk(pk == Unit::LAT && v.os == 4, "Laufzeit bei 4× nicht 64"); } }

static void testUnit(bool quick) { std::printf("[geraet] Durchgang (Filter aus), 1 kHz, −20 dBFS, MAIN 6 (Grundstellung), Rechenzeit\n");
  Setting s; s.mpole = 0; s.spole = 0; Unit u; u.init(48000, 2, Parts(), s);
  const int N = 48000; std::vector<float> l(N), r(N); for (int i = 0; i < N; i++) l[i] = r[i] = (float)(0.1 * std::sin(2 * PI * 1000 * i / 48000.0));
  u.process(l.data(), r.data(), N); double mx = 0; for (int i = N / 2; i < N; i++) mx = std::max(mx, (double)std::fabs(l[i]));
  { Parts p; const double ex = db(taperA(s.main) * (1 + p.out_rf / p.out_rg) * std::abs(Eq::resp(p, s.hi, s.lo, 1000)));
    std::printf("  Verstärkung %.2f dB (Erwartung aus EQ, MAIN %.2f und IC2: %.2f dB)\n", db(mx / 0.1), s.main, ex); chk(std::fabs(db(mx / 0.1) - ex) < 0.1, "Durchgangsverstärkung"); }
  // Laufzeit: Impuls
  { Unit v; v.init(48000, 2, Parts(), s); std::vector<float> a(512, 0.f), b(512, 0.f); a[0] = b[0] = 0.5f; v.process(a.data(), b.data(), 512); int pk = 0; for (int i = 0; i < 512; i++) if (std::fabs(a[i]) > std::fabs(a[pk])) pk = i;
    std::printf("  Laufzeit %d Abtastwerte (LAT %d)\n", pk, Unit::LAT); chk(pk == Unit::LAT, "Laufzeit"); }
  // Rechenzeit: alle vier Zellen, LFO auf die Eckfrequenz, Phaser und Distortion an
  Setting t; t.mpole = 2; t.spole = 1; t.route = 2; t.mode = 1; t.clk = 0; t.rate = 0.7; t.phon = true; t.dison = true; t.mres = 0.7; t.sres = 0.7;
  // Grenzen großzügig für langsame Rechner (hier gemessen: 13 / 27 / 53 %); sie sollen grobe Rückschritte fangen
  for (int os : {1, 2, 4}) { Unit w; w.init(48000, os, Parts(), t); const int sec = quick ? 2 : 6; std::vector<float> a(256), b(256); auto t0 = std::chrono::steady_clock::now(); long n = 0;
    for (int blk = 0; blk < sec * 48000 / 256; blk++) { for (int i = 0; i < 256; i++) { a[i] = (float)(0.3 * std::sin(2 * PI * 110 * n / 48000.0)); b[i] = a[i]; n++; } w.process(a.data(), b.data(), 256); }
    double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); std::printf("  Überabtastung %d: %.1f %% Echtzeit (ein Kern)\n", os, 100 * el / sec);
    chk(el / sec < 0.18 * os, "zu langsam"); } }

static void testLfo() { std::printf("[lfo] Tempo 120, Viertel: LFO-Periode; Host-Takt an der Songposition\n");
  Setting s; s.mode = 1; s.clk = 1; s.tempo = 120; s.beat = 3; s.wave = 2; s.depth = 1; Unit u; u.init(48000, 1, Parts(), s);
  std::vector<float> a(48), b(48); double last = 0; int wraps = 0; for (int k = 0; k < 4000; k++) { u.process(a.data(), b.data(), 48); if (u.modNow > last + 0.5) wraps++; last = u.modNow; }
  std::printf("  4 s: %d Umläufe (Erwartung 8)\n", wraps); chk(wraps == 8 || wraps == 7, "LFO-Tempo");
  s.clk = 2; u.setTarget(s); u.transport(true, 90, 2.25, true); u.process(a.data(), b.data(), 48); std::printf("  Host 2,25 Viertel, fallender Sägezahn: %.3f (Erwartung 0,75)\n", u.modNow); chk(std::fabs(u.modNow - 0.75) < 0.01, "Host-Takt"); }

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
  // hinter dem Koppelkondensator (ab 1.6, 0,16 Hz) kann ein Sprung von +Grenze auf −Grenze kurz bis zur doppelten Grenze reichen (|y − vc| ≤ 2·max|y|)
  std::printf("  nicht endlich: %d, größter Ausgang %.2f (Grenze der Operationsverstärker %.2f, hinter dem Koppelkondensator höchstens doppelt)\n", bad, mx, Parts().vsat / 6.93); chk(bad == 0, "NaN/Inf"); chk(mx <= 2 * Parts().vsat / 6.93 + 1e-6, "Ausgang über der Grenze"); }

// Fester Ablauf für den Vergleich mit WebAssembly: Parameter (fakeei_params.hpp) → settingOf (Überabtastung nach Quality wie Plugin und Seite, ab 1.6), 48 kHz, Blöcke zu 128, 2 s Sinus-Gleitton links, Kosinus rechts,
// nach 1 s andere Einstellung. Ausgabe: L und R abwechselnd als float32
static double wavP(int i, int phase) { double v = fakeei::PD[i].def;
  switch (i) { case fakeei::P_SPOLE: return 2; case fakeei::P_MPOLE: return 1; case fakeei::P_MTYPE: return 2; case fakeei::P_ROUTE: return 2; case fakeei::P_SCUT: return phase ? 70.4 : 85; case fakeei::P_SRES: return 60;
    case fakeei::P_MODE: return 1; case fakeei::P_CLK: return 1; case fakeei::P_LRPH: return 64; case fakeei::P_PHON: return phase; case fakeei::P_DISON: return phase; case fakeei::P_MRES: return 40; default: return v; } }
static int wavOut(const char *path) { mfc::Unit u; u.vin = fakeei::vinOf(16); u.init(48000, 0, mfc::Parts(), fakeei::settingOf([](int i) { return wavP(i, 0); }));
  const int FS = 48000, N = 2 * FS, B = 128; std::vector<float> out(2 * N); std::vector<float> l(B), r(B); double ph = 0;
  for (int p = 0; p < N; p += B) { if (p == FS) u.setTarget(fakeei::settingOf([](int i) { return wavP(i, 1); }));
    for (int i = 0; i < B; i++) { const double f = 60 * std::pow(100.0, (p + i) / (double)N); ph += 2 * PI * f / FS; l[i] = (float)(0.4 * std::sin(ph)); r[i] = (float)(0.4 * std::cos(ph)); }
    u.process(l.data(), r.data(), B); for (int i = 0; i < B; i++) { out[2 * (p + i)] = l[i]; out[2 * (p + i) + 1] = r[i]; } }
  FILE *f = std::fopen(path, "wb"); if (!f) return 2; std::fwrite(out.data(), sizeof(float), out.size(), f); std::fclose(f); std::printf("%s: %d Abtastwerte stereo\n", path, N); return 0; }

// Frequenzgang der Grundstellung wie fe_plot (Stereo, mit EQ) bei 1 kHz und 20 kHz, als Vergleich für tests/fakeeiwasm.js
static int plotOut() { mfc::Setting s = fakeei::settingOf([](int i) { return fakeei::PD[i].def; }); mfc::Parts v; mfc::Fw fw; const double e0 = std::abs(mfc::Eq::resp(v, 0.5, 0.5, 1000));
  double r[2]; const double fq[2] = {1000, 20000}; for (int k = 0; k < 2; k++) r[k] = 20 * std::log10(std::abs(mfc::Eq::resp(v, s.hi, s.lo, fq[k])) / e0 * std::abs(mfc::response(v, fw, s, 1, fq[k])) + 1e-30);
  std::printf("%.4f,%.4f\n", r[0], r[1]); return 0; }
// Glätte der Steuerspannungen (ab 1.4): LFO auf CUTOFF, Störbänder bei k · 1 kHz ± 137 Hz (Firmware-Takt um den Sinus) gegen eine Rechnung mit
// Neuberechnung an jedem Abtastwert; CUTOFF selbstschwingend langsam gedreht wie per Automation: Tonhöhe ohne Sprünge
static double bandPow(const std::vector<float> &x, int i0, double fs, double f) { double re = 0, im = 0; const int n = (int)x.size() - i0; for (int i = 0; i < n; i++) { const double w = 0.5 - 0.5 * std::cos(2 * PI * i / n), ph = 2 * PI * f * i / fs; re += w * x[i0 + i] * std::cos(ph); im += w * x[i0 + i] * std::sin(ph); } return re * re + im * im; }
static void testSmooth() { std::printf("[glatt] Steuerspannungen ohne Treppen im Firmware-Takt, CUTOFF stufenlos\n"); const double fs = 48000; const int n = (int)fs * 3;
  Setting s; s.mode = 1; s.wave = 0; s.clk = 0; s.rate = 0.55; s.depth = 1; s.dest = 1; s.tcut = true; s.spole = 1; s.stype = 0; s.sres = 0.6; s.scut = 0.35;
  for (int ph : {0, 1}) { s.phon = ph; std::vector<float> out[2];
    for (int k = 0; k < 2; k++) { Parts p; Unit u; if (k) u.fw.tick = 1 / fs; u.init(fs, 0, p, s); std::vector<float> l(n), r(n); for (int i = 0; i < n; i++) l[i] = r[i] = (float)(0.2 * std::sin(2 * PI * 137 * i / fs));
      for (int b = 0; b < n; b += 128) u.process(l.data() + b, r.data() + b, std::min(128, n - b)); out[k] = l; }
    double z[2] = {}, tot = 0; for (int i = 0; i < n / 2; i++) tot += out[1][n / 2 + i] * out[1][n / 2 + i];
    for (int k = 0; k < 2; k++) for (int m = 1; m <= 6; m++) for (int sg : {-1, 1}) for (double d = -20; d <= 20; d += 2) z[k] += bandPow(out[k], n / 2, fs, m * 1000 + sg * 137 + d);
    const double zm = db(std::sqrt(z[0] / tot / (n / 2.0))), zr = db(std::sqrt(z[1] / tot / (n / 2.0)));
    std::printf("  LFO auf CUTOFF, LP 2 Pole, RES 76%s: Störbänder um k · 1 kHz %.1f dB, Bezug (jeder Abtastwert) %.1f dB\n", ph ? ", PHASER an" : "", zm, zr); chk(zm < zr + 3, "Treppen der Steuerspannung hörbar"); }
  // CUTOFF selbstschwingend (Mono 2 Pole BP, RES 127; 2 s Anschwingen) per Automation alle 64 Werte von 60 auf 66 gedreht: Frequenz je 8 Perioden; größter Sprung gegen den mittleren Schritt
  { Parts p; auto par = [](double cut) { return fakeei::settingOf([cut](int i) { switch (i) { case fakeei::P_MCUT: return cut; case fakeei::P_MRES: return 127.0; case fakeei::P_MPOLE: return 1.0;
      case fakeei::P_MTYPE: return 2.0; case fakeei::P_SPOLE: return 0.0; case fakeei::P_ROUTE: return 1.0; case fakeei::P_MODE: return 0.0; default: return fakeei::PD[i].def; } }); };
    Unit u; u.init(fs, 0, p, par(60)); const int m = (int)fs * 7; std::vector<float> l(m, 0.f), r(m, 0.f);
    for (int b = 0; b < m; b += 64) { const double c = b < 2 * fs ? 60 : std::min(66.0, 60 + 6 * (b - 2 * fs) / (4 * fs)); u.setTarget(par(c)); u.process(l.data() + b, r.data() + b, 64); }
    std::vector<double> zc; for (int i = (int)(1.5 * fs); i < m; i++) if (l[i - 1] < 0 && l[i] >= 0) zc.push_back(i - 1 + l[i - 1] / (l[i - 1] - l[i]));
    std::vector<double> f8; for (size_t k = 8; k < zc.size(); k += 8) f8.push_back(8 * fs / (zc[k] - zc[k - 8]));
    double mx = 0, sum = 0; int cnt = 0; for (size_t k = 1; k < f8.size(); k++) { const double d = std::fabs(std::log2(f8[k] / f8[k - 1])) * 1200; mx = std::max(mx, d); sum += d; cnt++; }
    std::printf("  CUTOFF 60 → 66 in 4 s, selbstschwingend %.0f … %.0f Hz: größter Schritt je 8 Perioden %.2f Cent, im Mittel %.2f Cent (vorher Stufen von 94 Cent)\n", f8.front(), f8.back(), mx, sum / std::max(1, cnt));
    chk(f8.size() > 100 && mx < 10, "Tonhöhe springt beim Drehen"); } }

// Anzeige und Eingangsstufen (ab 1.5): Rückmeldung mit LEVEL +24 dBu, Stereo 2 Pole BP 240 Hz, Phaser an – die Anzeige stand bei 51 %, während der
// Hochpassknoten bei 246 % der Grenze lag und die Phaser-OTAs ganz übersteuert waren
static void testMeter() { std::printf("[anzeige] Aussteuerung mit Hochpassknoten und Phaser, Eingangsstufen begrenzt\n"); const double fs = 48000; const int n = (int)fs / 2;
  auto run = [&](Setting s, double amp, double f, double *pk) { Parts p; p.noise = 0; Unit u; u.vin = 1; u.init(fs, 0, p, s); std::vector<float> l(n), r(n);
    for (int i = 0; i < n; i++) l[i] = r[i] = (float)(amp * std::sin(2 * PI * f * i / fs)); u.process(l.data(), r.data(), n / 2); double q[3]; u.takePeaks(q); u.process(l.data() + n / 2, r.data() + n / 2, n / 2); u.takePeaks(pk);
    double e = 0; for (int i = n / 2; i < n; i++) e += l[i] * l[i]; return std::sqrt(e / (n / 2)); };
  Setting s; s.mode = 0; s.route = 0; s.mpole = 0; s.spole = 1; s.stype = 2; s.scut = 42 / 127.0; s.sres = 59 / 127.0; s.phon = false; double pk[3];
  // Hochpassknoten: 2 kHz weit über der Eckfrequenz 240 Hz; BP und LP der Zelle bleiben klein, der Hochpassknoten trägt fast den ganzen Eingang
  { Parts p; p.noise = 0; Law law; law.p = p; law.fw = Fw(); Cell c; c.design(p, law.gain(law.cvCut(42 / 127.0)), law.gain(law.cvRes(59 / 127.0)), 1 / 96000.0); double mi = 0, md = 0, o[4];
    for (int i = 0; i < 96000; i++) { c.step(6.5 * std::sin(2 * PI * 2000 * i / 96000.0), o); if (i > 48000) { mi = std::max(mi, std::max(std::fabs(c.s[0]), std::fabs(c.s[1]))); md = std::max(md, c.drv); } }
    std::printf("  Zelle BP 240 Hz, 2 kHz mit 6,5 V: Integratoren %.0f %%, mit Hochpassknoten %.0f %% der Grenze\n", mi / p.vsat * 100, md / p.vsat * 100); chk(mi / p.vsat < 0.2 && md / p.vsat > 0.8, "Hochpassknoten fehlt in der Anzeige"); }
  // Eingangsstufen: 15 V (LEVEL +24 dBu, −1 dBFS) und 30 V ergeben fast denselben Ausgang, die Anzeige steht über 100 %
  const double a15 = run(s, 15, 1000, pk), p15 = pk[0], a30 = run(s, 30, 1000, pk);
  std::printf("  Eingang 15 V / 30 V Spitze: Ausgang %.3f / %.3f V eff, Anzeige %.0f %% / %.0f %%\n", a15, a30, p15 * 100, pk[0] * 100); const double vs = Parts().vsat; chk(a30 / a15 < 1.1 && p15 > 0.95 * 15 / vs && pk[0] > 0.95 * 30 / vs, "Eingangsstufe nicht begrenzt");
  // Phaser: klein linear, groß übersteuert; aus = 0
  Setting t = s; t.spole = 0; t.phon = true; t.phdep = 0; run(t, 0.05, 1000, pk); const double p0 = pk[2]; run(t, 2, 1000, pk); const double p2 = pk[2]; t.phon = false; run(t, 2, 1000, pk);
  // klein: Signalanteil (bis 1.5 allein 6 %) plus der Ruhestrom, mit dem jeder OTA den Basisstrom des Puffers deckt (ab 1.6, 0,5 µA / 10,8 µA = 5 %)
  std::printf("  Phaser (Filter aus, Allpässe 346 Hz), 1 kHz: 0,05 V → %.0f %%, 2 V → %.0f %%, Phaser aus → %.0f %%\n", p0 * 100, p2 * 100, pk[2] * 100); chk(p0 < 0.15 && p2 > 0.95 && pk[2] == 0, "Phaser-Anzeige");
  // unter der Grenze der Eingangsstufen ändert die Begrenzung nichts (bitgleich mit einer Rechnung ohne sie ist hier nicht möglich; 5 V gegen 0,05 V hochgerechnet: linear)
  { Setting w = s; w.sres = 0; const double b5 = run(w, 5, 1000, pk), b005 = run(w, 0.05, 1000, pk) * 100; std::printf("  5 V gegen 0,05 V × 100: %.6f / %.6f V eff\n", b5, b005); chk(std::fabs(b5 / b005 - 1) < 1e-4, "Eingangsstufe begrenzt schon unter der Grenze"); } }

// Befunde der Baugruppenprüfung (ab 1.6)
static void testFix16() { std::printf("[fix16] Befunde der Baugruppenprüfung\n"); Parts p; const double fs = 48000;
  // Hüllkurve über die Zeit (je Firmware-Takt ein Wert)
  auto envRun = [&](Setting s, double sec, bool trig, std::vector<double> &e) { Unit u; u.init(fs, 1, p, s); if (trig) u.trigger(); std::vector<float> a(48, 0.f), b(48, 0.f);
    for (int k = 0; k < (int)(sec * 1000); k++) { u.process(a.data(), b.data(), 48); e.push_back(u.env); } };
  auto afterPeak = [](const std::vector<double> &e, double sl, double &mx) { size_t ip = 0; for (size_t i = 0; i < e.size(); i++) if (e[i] > e[ip]) ip = i; mx = e[ip];
    double md = 1; for (size_t i = ip; i < e.size(); i++) md = std::min(md, std::fabs(e[i] - sl)); return md; };
  // K1: ENVELOPE (zyklisch) läuft A → D auf S → R; S und R wirken
  { Setting s; s.mode = 2; s.clk = 0; s.rate = 0.5; s.a = 0; s.d = 0.3; s.r = 0.3; double m[2], md[2], pk[2]; const double sv[2] = {0.3, 0.8};
    for (int k = 0; k < 2; k++) { s.s = sv[k]; std::vector<double> e; envRun(s, 2.5, false, e); md[k] = afterPeak(e, sv[k], pk[k]); double a = 0; for (double v : e) a += v; m[k] = a / e.size(); }
    Setting t = s; t.s = 0.3; t.r = 0.6; std::vector<double> e; envRun(t, 2.5, false, e); double mr = 0; for (double v : e) mr += v; mr /= e.size();
    std::printf("  ENVELOPE S 0,3 / 0,8: Spitze %.3f / %.3f, nächster Abstand zu S %.4f / %.4f, Mittel %.3f / %.3f; R 0,6 statt 0,3: Mittel %.3f\n", pk[0], pk[1], md[0], md[1], m[0], m[1], mr);
    chk(pk[0] > 0.999 && pk[1] > 0.999 && md[0] < 0.01 && md[1] < 0.01 && m[1] > 1.3 * m[0] && mr > 1.3 * m[0], "ENVELOPE: S/R wirken nicht"); }
  // K7: TRIGGER kürzer als ein Takt: ganzer Durchgang
  { Setting s; s.mode = 0; s.a = 0.2; s.d = 0.4; s.s = 0.5; s.r = 0.4; std::vector<double> e; envRun(s, 3.0, true, e); double pk; const double md = afterPeak(e, 0.5, pk);
    std::printf("  TRIGGER kurz: Spitze %.3f, nächster Abstand zu S %.4f, nach 3 s %.4f\n", pk, md, e.back()); chk(pk > 0.999 && md < 0.01 && e.back() == 0, "kurzer TRIGGER läuft nicht durch"); }
  // W13: ENVELOPE → aus leert die Hüllkurve
  { Setting s; s.mode = 2; s.clk = 0; s.rate = 0.5; s.a = 0.3; s.d = 0.5; s.s = 0.6; s.r = 0.5; Unit u; u.init(fs, 1, p, s); std::vector<float> a(48, 0.f), b(48, 0.f);
    int k = 0; while (u.env < 0.5 && k++ < 2000) u.process(a.data(), b.data(), 48); const double e0 = u.env; s.mode = 0; u.setTarget(s); u.process(a.data(), b.data(), 48);
    std::printf("  ENVELOPE → aus bei %.3f: danach %.4f\n", e0, u.env); chk(e0 >= 0.5 && u.env == 0, "ENVELOPE → aus klingt nach"); }
  // K2: PAN linear (Mitte −6 dB); Grenze des DAC höchstens Code 4095 (W7)
  { Setting s; s.pan = 64 / 127.0; Unit a; a.init(fs, 1, p, s); s.pan = 0; Unit b; b.init(fs, 1, p, s); const double d = db(a.rPanL.v / b.rPanL.v);
    Law law; law.p = p; const double qm = law.quant(10 * p.cv_max) / p.cv_max * 4096;
    std::printf("  PAN 64 gegen 0, links: %.2f dB (linear −6,02 dB); DAC-Höchstwert Code %.0f\n", d, qm); chk(std::fabs(d + 6.02) < 0.05, "PAN nicht linear"); chk(std::fabs(qm - 4095) < 1e-9, "DAC über Code 4095"); }
  // K6: Sprung von MONO LEVEL und LEVEL (vin) ohne Klick: größter Schritt zwischen zwei Abtastwerten gegen den Lauf
  { Setting s; s.route = 1; s.mpole = 0; s.spole = 0; s.mlev = 1; Unit u; u.vin = 2; u.init(fs, 2, p, s); const int n = 4800; std::vector<float> a(n), b(n); long t = 0;
    auto blk = [&]() { for (int i = 0; i < n; i++, t++) a[i] = b[i] = (float)(0.3 * std::sin(2 * PI * 100 * t / fs)); u.process(a.data(), b.data(), n); double mx = 0; for (int i = 1; i < n; i++) mx = std::max(mx, (double)std::fabs(a[i] - a[i - 1])); return mx; };
    blk(); const double run = blk(); s.mlev = 0.5; u.setTarget(s); const double j1 = blk(); u.setVin(0.5); const double j2 = blk() * 4;
    std::printf("  Sprung MONO LEVEL 127 → 64: größter Schritt %.4f, LEVEL ×1/4: %.4f (auf den alten Pegel bezogen), im Lauf %.4f\n", j1, j2, run); chk(j1 < 1.5 * run && j2 < 1.5 * run, "Pegelsprung klickt"); }
  // K4: IC2 mit der hohen Rate: MAIN voll, 5 kHz mit 3 V Spitze (IC2 übersteuert); Faltungsprodukte bei 23 kHz (5. Harmonische) und 13 kHz (7.) gegen die Grundwelle
  { Setting s; s.mpole = 0; s.spole = 0; s.main = 1; s.qual = 1; Unit u; u.vin = 5; u.init(fs, 0, p, s); const int n = 48000; std::vector<float> a(n), b(n);
    for (int i = 0; i < n; i++) a[i] = b[i] = (float)(0.6 * std::sin(2 * PI * 5000 * i / fs)); u.process(a.data(), b.data(), n);
    const double f0 = bandPow(a, n / 2, fs, 5000), f23 = bandPow(a, n / 2, fs, 23000), f13 = bandPow(a, n / 2, fs, 13000), h3 = bandPow(a, n / 2, fs, 15000);
    std::printf("  IC2 übersteuert (Überabtastung %d): 3. Harmonische %.1f dB, Faltung 23 kHz %.1f dB, 13 kHz %.1f dB\n", u.os, 10 * std::log10(h3 / f0), 10 * std::log10(f23 / f0 + 1e-30), 10 * std::log10(f13 / f0 + 1e-30));
    // bis 1.5 nach dem Heruntertasten begrenzt: −32,5 dB (Baugruppenprüfung); mit 4× bleibt nur die Faltung sehr hoher Harmonischer (37. und höher)
    chk(h3 / f0 > 1e-3 && f23 / f0 < 1e-6 && f13 / f0 < 1e-6, "IC2 faltet zurück"); }
  // W30/W31: EQ an Ort und Stelle: ohne Speicheranforderung, Zeitbereich gegen Kleinsignal bei 1 kHz und 10 kHz
  { Eq e; e.init(p, 96000); const long n0 = g_new; e.set(0.8, 0.3); e.set(0.2, 0.9); e.set(0.8, 0.3); const long na = g_new - n0; double worst = 0;
    for (double f : {1000.0, 10000.0}) { e.reset(); double mx = 0; const int N = 96000; for (int i = 0; i < N; i++) { const double y = e.step(std::sin(2 * PI * f * i / 96000.0)); if (i > N / 2) mx = std::max(mx, std::fabs(y)); }
      worst = std::max(worst, std::fabs(db(mx) - db(std::abs(Eq::resp(p, 0.8, 0.3, f))))); }
    std::printf("  EQ umgestellt: %ld Speicheranforderungen; Zeitbereich gegen Kleinsignal bei 1 / 10 kHz: höchstens %.3f dB\n", na, worst); chk(na == 0, "EQ fordert Speicher an"); chk(worst < 0.05, "EQ Zeitbereich"); }
  // W37: QUALITY umschalten ohne Speicheranforderung
  { Setting s; s.qual = 0; Unit u; u.init(fs, 0, p, s); std::vector<float> a(4800, 0.1f), b(4800, 0.1f); u.process(a.data(), b.data(), 4800); s.qual = 1; u.setTarget(s); const long n0 = g_new;
    u.process(a.data(), b.data(), 4800); s.qual = 0; u.setTarget(s); u.process(a.data(), b.data(), 4800); std::printf("  QUALITY 2× → 4× → 2×: %ld Speicheranforderungen\n", g_new - n0); chk(g_new == n0, "QUALITY fordert Speicher an"); }
  // K10: Phaser-Steuerweg: Strom linear in der DAC-Spannung, Allpass 2,5 V / 0 V, C178 hält den Strom träge
  { Setting s; s.phon = true; s.phdep = 0; Unit u; u.init(fs, 2, p, s); const double f25 = u.ph[0].freqOf(u.phIin(2.5) / p.ph_nota), f0 = u.ph[0].freqOf(u.phIin(0) / p.ph_nota);
    const double lin = u.phIin(1.25) / (0.5 * (u.phIin(0) + u.phIin(2.5))) - 1; const double i0 = u.phI; u.phV = 0; const double it = u.phIin(0); int k = 0; double t63 = -1;
    for (k = 0; k < (int)(0.05 * u.fs); k++) { u.phCtl(); if (t63 < 0 && u.phI - i0 >= 0.632 * (it - i0)) t63 = k / u.fs; }
    std::printf("  Allpass bei 2,5 V %.0f Hz, bei 0 V %.0f Hz; Gesetz linear (Mitte %.1e); Sprung 2,5 → 0 V: 63 %% nach %.2f ms, nach 50 ms %.4f des Ziels\n", f25, f0, lin, t63 * 1000, u.phI / it);
    chk(std::fabs(f25 - 346) < 2 && std::fabs(f0 - 2060) < 15 && std::fabs(lin) < 1e-12 && t63 > 0.5e-3 && t63 < 10e-3 && std::fabs(u.phI / it - 1) < 1e-3, "Phaser-Steuerweg"); }
  // W23: OTA-Strom höchstens Iabc, auch bei 88,2 kHz und 2 V / 5 kHz
  { Phaser ph; ph.init(p, 1 / 88200.0); ph.iabc = 1.1e-5; ph.reset(); double mx = 0; for (int i = 0; i < 88200; i++) { ph.step(2 * std::sin(2 * PI * 5000 * i / 88200.0)); for (double f : ph.F) mx = std::max(mx, std::fabs(f) / ph.iabc); }
    std::printf("  Phaser 2 V / 5 kHz bei 88,2 kHz: größter OTA-Strom %.6f · Iabc\n", mx); chk(mx <= 1, "OTA-Strom über Iabc"); }
  // W20: Gleichanteil am Eingang verschwindet (Koppelkondensatoren am Ein- und Ausgang)
  { Setting s; s.mpole = 0; s.spole = 0; Unit u; u.vin = 1; u.init(fs, 1, p, s); const int n = 48000; std::vector<float> a(n), b(n); double m = 0;
    for (int k = 0; k < 10; k++) { for (int i = 0; i < n; i++) a[i] = b[i] = (float)(0.5 + 0.1 * std::sin(2 * PI * 1000 * i / fs)); u.process(a.data(), b.data(), n); }
    for (int i = 0; i < n; i++) m += a[i]; m /= n; std::printf("  Eingang 0,5 V Gleichanteil: Ausgang nach 10 s im Mittel %.2e\n", m); chk(std::fabs(m) < 1e-4, "Gleichanteil kommt durch"); }
  // W15: Host-Tempo unter 30 BPM wird übernommen
  { Setting s; s.clk = 2; Unit u; u.init(fs, 1, p, s); u.transport(true, 20, 0, true); std::vector<float> a(480, 0.f), b(480, 0.f); u.process(a.data(), b.data(), 480);
    std::printf("  Host 20 BPM: Tempo %.1f\n", u.tempoNow); chk(u.tempoNow == 20, "Host-Tempo begrenzt"); }
  // W8: einzelne Zelle ohne Rauschen nach einem Impuls: keine Denormale
  { Law law; law.p = p; Cell c; c.design(p, law.gain(law.cvCut(0.5)), law.gain(law.cvRes(0.3)), 1 / 96000.0); double o[4]; c.step(1, o); for (int i = 0; i < 96000 * 20; i++) c.step(0, o); int sub = 0;
    for (double v : c.s) sub += std::fpclassify(v) == FP_SUBNORMAL; std::printf("  Zelle 20 s nach einem Impuls: %d subnormale Zustände\n", sub); chk(sub == 0, "Denormale in der Zelle"); }
  // W19: Polarität Mono gegen Stereo in BOTH (gleichphasig), Enden von PAN, LINK/INVERT
  { auto run = [&](double ml, double sl) { Setting s; s.route = 2; s.mpole = 0; s.spole = 0; s.mlev = ml; s.slev = sl; Unit u; u.vin = 1; u.init(fs, 1, p, s); const int n = 9600; std::vector<float> a(n), b(n);
      for (int i = 0; i < n; i++) a[i] = b[i] = (float)(0.1 * std::sin(2 * PI * 1000 * i / fs)); u.process(a.data(), b.data(), n); return a; };
    const std::vector<float> ys = run(0, 1), ym = run(1, 0); double c = 0, es = 0, em = 0; for (size_t i = 4800; i < ys.size(); i++) { c += ys[i] * ym[i]; es += ys[i] * ys[i]; em += ym[i] * ym[i]; }
    const double r = c / std::sqrt(es * em); std::printf("  BOTH: Stereo- gegen Monoweg Korrelation %+.4f (gleichphasig +1)\n", r); chk(r > 0.999, "Mono und Stereo gegenphasig"); }
  { Setting s; s.pan = 0; Unit a; a.init(fs, 1, p, s); s.pan = 1; Unit b; b.init(fs, 1, p, s); const double l0 = db(a.rPanL.v), r0 = db(a.rPanR.v), l1 = db(b.rPanL.v), r1 = db(b.rPanR.v);
    std::printf("  PAN 0: L %.1f dB, R %.1f dB; PAN 127: L %.1f dB, R %.1f dB\n", l0, r0, l1, r1); chk(std::fabs(l0) < 0.05 && r0 < -75 && l1 < -75 && std::fabs(r1) < 0.05, "Enden von PAN"); }
  { Law law; law.p = p; law.fw = Fw(); Setting s; s.mpole = 1; s.spole = 1; s.mcut = 0.7; s.scut = 0.2; s.link = true; s.inv = false; s.mode = 0; Unit a; a.init(fs, 1, p, s); s.inv = true; Unit b; b.init(fs, 1, p, s);
    const double gm = law.gain(law.cvCut(0.7)), gi = law.gain(law.cvCut(0.3)); const Route R = routeOf(1, 1);
    std::printf("  LINK: Stereo %.6f = Mono %.6f; mit INVERT %.6f = CUTOFF 1 − 0,7: %.6f\n", a.gCell[R.l[0]], gm, b.gCell[R.l[0]], gi);
    chk(a.gCell[R.l[0]] == gm && a.gCell[R.rr[0]] == gm && b.gCell[R.l[0]] == gi && b.gCell[R.rr[0]] == gi && a.gCell[R.m[0]] == gm, "LINK/INVERT"); }
  // W21: Grundwert von vin = fakeei::vinOf(16)
  { Unit u; std::printf("  vin %.6f, vinOf(16) %.6f\n", u.vin, fakeei::vinOf(16)); chk(std::fabs(u.vin / fakeei::vinOf(16) - 1) < 1e-12, "vin ≠ vinOf(16)"); } }

int main(int argc, char **argv) { if (argc > 2 && std::strcmp(argv[1], "wav") == 0) return wavOut(argv[2]); if (argc > 1 && std::strcmp(argv[1], "plot") == 0) return plotOut(); const bool q = argc > 1 && std::strcmp(argv[1], "q") == 0;
  testCell(); testIdeal(); testTime(); testRoute(); testEq(); testPhaser(); testLfo(); testOsc(); testRes(); testPitch(); testSmooth(); testMeter(); testRobust(); testReview(); testFix16(); testUnit(q);
  std::printf(fails ? "mfc42test: %d ABWEICHUNG(EN)\n" : "mfc42test: bestanden\n", fails); return fails ? 1 : 0; }
