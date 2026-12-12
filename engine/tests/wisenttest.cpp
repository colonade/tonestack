// Prüfungen des Wisent-Echoreck-Kerns (wisent_core.hpp). Alle Längen in Sekunden, alle Raten aus dem Kern (ab 1.10 ratenfest: FS=22050 … 384000).
//   dc       Ruhespannungen gegen den Plan, Abgleichwerte; Abgleich unabhängig von der Einstellung beim Einrichten (F3)
//   time     Echozeiten der vier Köpfe (50 und 60 Hz) gegen die Kopflagen
//   heads    Kopfstellungen: verschobene Köpfe, Gleiten im Lauf
//   wobpitch Leiern: Tonhöhe des Echos
//   loop     Rückkopplung im Zeitbereich: Verhältnis aufeinanderfolgender Wiederholungen gegen das Kleinsignal-Muster
//   pattern  Kleinsignal-Echomuster gegen den Zeitbereich, Vorzeichen der Wiedergabe (Rampe), Wiedergabe-FIR bei allen Geschwindigkeiten
//   thr      Schwellentabellen loopThreshold gegen Core::loopMax, und Schwelle im Zeitbereich (knapp darunter klingt ab, knapp darüber wächst; ein und mehrere Köpfe)
//   table    Schwellentabellen neu messen (Ausgabe für wisent_core.hpp)
//   tone     Klangregelung (Echo, Wiedergabeseite): Richtung und Hub
//   wob      Taumeln: Kern gegen e^(−2π·τ·f), Normierung, Hüllkurve des Echos
//   lat      Latenz über die Schaltung hinaus je Abtastrate gegen die gemeldete
//   level    Pegel trocken / Echo bei 1 kHz über dem Eingangspegel
//   rate     Abtastraten: trockener Weg und Echo im Zeitbereich bei 44,1 / 48 / 96 kHz gleich (F10), Varispeed 2 mit LENGTH OF SWELL 0 bleibt still (F1)
//   nan      nicht endliche und riesige Eingänge (F2), Neubeginn mit Core::rest (F9)
//   speed    Drehzahlwechsel: Leserate je Kopf bleibt physikalisch (höchstens v(jetzt)/v(Aufnahme)), kein Rückwärtslauf (F8)
//   glide    WOBBLE und LEVEL springen nicht (F12), Kopfstellung gleitet
//   inplace  Regler/Tasten an Ort und Stelle (dk::InPlace) gegen neu übersetztes Netz; keine Speicheranforderung in apply
//   tol      Abbruchgrenze des Löschers: Rest bei kleinen Pegeln (F11)
//   cpu      Rechenzeit je Abtastwert (Grenze: unter Echtzeit)
//   ci       Auswahl für scripts/linux-tests.sh
//   (Umgebung FS=Abtastrate, Standard 48000)
//   wav <datei.f32> <aus.f32> [mode input swell volume heads(out) heads(fb) wobble]   mono float32 roh durch das Gerät
#include "wisent_core.hpp"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <string>
using namespace wisent;
// Speicheranforderungen zählen (Prüfung inplace)
static std::atomic<long> g_alloc{0}; static bool g_count = false;
void *operator new(size_t n) { if (g_count) g_alloc++; void *p = std::malloc(n ? n : 1); if (!p) throw std::bad_alloc(); return p; }
void operator delete(void *p) noexcept { std::free(p); }
void operator delete(void *p, size_t) noexcept { std::free(p); }
static double rmsOf(const std::vector<double> &y, size_t a, size_t b) { double e = 0; for (size_t i = a; i < b && i < y.size(); i++) e += y[i] * y[i]; return std::sqrt(e / std::max<size_t>(1, b - a)); }
static Setting echoOnly(int k) { Setting s; s.mode = M_ECHO; for (int j = 0; j < 4; j++) { s.out[j] = j == k; s.fb[j] = false; } return s; }
static double db(double x) { return 20 * std::log10(std::max(x, 1e-30)); }
// Schwelle aus loopMax: kleinstes LENGTH OF SWELL mit Schleife ≥ 1 (2 = schwingt nicht)
static double thrOf(Core &c, Setting s, int mask, bool mag) { double lo = 0, hi = 1; s.swell = 1; c.apply(s); if (c.loopMax(mask, mag) < 1) return 2;
  for (int it = 0; it < 12; it++) { const double m = 0.5 * (lo + hi); s.swell = m; c.apply(s); if (c.loopMax(mask, mag) >= 1) hi = m; else lo = m; } return hi; }
// Zeitbereich: Rauschstoß 50 ms, dann Stille; Effektivwert von meter (Spannung an R1/TM, also der Aufnahmeweg) in [t0, t0+1 s) und [t1, t1+1 s); Rückgabe Wachstum in dB/s
static double growth(double fs, int mask, double sw, double r, double t0 = 2, double t1 = 6) { Core c; Setting s; s.mode = M_REPEAT; s.swell = sw; for (int k = 0; k < 4; k++) { s.out[k] = false; s.fb[k] = mask >> k & 1; }
  const double hz = r > 2 ? 60 : 50; c.init(fs, s, hz, 0.2, r / (hz / 50)); uint32_t q = 7; double a0 = 0, a1 = 0; long n0 = 0, n1 = 0;
  for (long i = 0; i < (long)((t1 + 1) * fs); i++) { double x = 0; if (i < 0.05 * fs) { q = q * 1664525u + 1013904223u; x = ((q >> 8) / 16777216.0 - 0.5) * 0.5; } c.tick(x); const double t = i / fs;
    if (t >= t0 && t < t0 + 1) { a0 += c.meter * c.meter; n0++; } if (t >= t1) { a1 += c.meter * c.meter; n1++; } }
  return (10 * std::log10(a1 / n1 + 1e-300) - 10 * std::log10(a0 / n0 + 1e-300)) / (t1 - t0); }
int main(int argc, char **argv) {
  std::string w = argc > 1 ? argv[1] : "all"; bool all = w == "all", ci = w == "ci"; const double fs = std::getenv("FS") ? std::atof(std::getenv("FS")) : 48000; int bad = 0;
  auto want = [&](const char *t) { return all || w == t || (ci && std::string(t) != "table" && std::string(t) != "cpu" && std::string(t) != "tol"); };
  if (want("dc")) { Core c; Setting s; auto t0 = std::chrono::steady_clock::now(); c.init(fs, s); double ti = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::vector<double> u = {0, c.v.b1, c.v.b2, c.v.b3, c.g5b}, u2 = {c.dry * c.kDry, 0, 0, 0, 0, c.v.b2};
    dk::Vec V = dk::nodeVoltages(c.rec.net, c.rec.rate, c.rec.run.h, u, c.rec.run.ip), V2 = dk::nodeVoltages(c.pb.net, c.pb.rate, c.pb.run.h, u2, c.pb.run.ip);
    auto at = [&](const char *n) { auto it = c.rec.net.idx.find(n); if (it != c.rec.net.idx.end()) return V[it->second]; return V2[c.pb.net.idx.at(n)]; };
    std::printf("Einrichten %.2f s. Ruhespannungen (Plan): V4A Anode %.1f (80), Mischer Anode %.1f (130), V5B Kathode %.2f (0,7), V6A Anode %.1f (130), V6A Kathode %.2f (≈4,8),\n"
      "  V3A Anode %.1f, Kathode %.2f (1,4) (V4B linear)\n", ti, at("p4"), at("pm"), at("k5b"), at("p6"), at("k6"), at("p3"), at("k3"));
    std::printf("Abgleich: Aufnahmestrom %.1f µA je V an der Anode V6A, Sättigung %.1f µA, Kopfempfindlichkeit %.4g, Ausgang ×%.5f; TD: Quelle an p1 %.1f kΩ, Innenwiderstand am Abgriff %.1f kΩ\n",
      c.kRec * 1e6, c.drum.isat * 1e6, c.drum.kh, c.gOut, c.zp / 1e3, c.rth / 1e3);
    if (std::fabs(at("p4") - 80) > 15 || std::fabs(at("pm") - 130) > 20 || std::fabs(at("p6") - 130) > 25) bad++;
    const double td = std::abs(c.rec.response(1000, RU_IN, "dry") / c.rec.response(1000, RU_IN, "p1"));
    std::printf("Trimmer TD in Grundstellung %.2f: Schleifer/oberes Ende bei 1 kHz %.3f (Verhältnis 0,04 V / 0,06 V = 0,667)\n", s.dry, td);
    if (std::fabs(at("k5b") - 0.7) > 0.2 || std::fabs(at("k6") - 4.8) > 0.8 || std::fabs(at("k3") - 1.4) > 0.2 || std::fabs(td - 2.0 / 3) > 0.02) { bad++; std::printf("  ABWEICHUNG gegen den Plan\n"); }
    // F3: Abgleich unabhängig von Reglern und Tasten beim Einrichten (alle Tasten, INPUT 10, VOLUME 0, SWELL-Betrieb)
    { Setting o; o.input = 1; o.volume = 0; o.mode = M_SWELL; o.swell = 1; o.bass = 0; o.treble = 1; o.dry = 0.3; for (int k = 0; k < 4; k++) o.out[k] = o.fb[k] = true; Core d; d.init(fs, o);
      const bool same = d.gOut == c.gOut && d.drum.kh == c.drum.kh && d.drum.isat == c.drum.isat && d.zp == c.zp; if (!same) bad++;
      std::printf("Abgleich mit anderer Einstellung beim Einrichten: Ausgang ×%.5f, Kopfempfindlichkeit %.4g (%s)\n", d.gOut, d.drum.kh, same ? "gleich" : "ABWEICHUNG");
      d.apply(s); auto g0 = c.gains(1000, 1), g1 = d.gains(1000, 1); const double e = std::fabs(db(std::abs(g0.echo) / std::abs(g1.echo)));
      std::printf("  danach dieselbe Stellung: Echo über Kopf 2 bei 1 kHz %.4f dB Unterschied\n", e); if (e > 0.01) bad++; } }
  if (want("time")) for (double hz : {50.0, 60.0}) { Core c; Setting s = echoOnly(0); s.out[0] = false; c.init(fs, s, hz);
    std::printf("%.0f Hz: Echozeiten (Spitze der Hüllkurve eines Stoßes von 1 ms, Soll = Kopflage/v + 0,5 ms + Latenz)", hz);
    for (int k = 0; k < 4; k++) { Setting t = s; t.out[k] = true; c.apply(t); c.rest(); std::vector<double> y((size_t)(0.5 * fs)); const int nb = (int)std::lround(0.001 * fs);
      for (size_t i = 0; i < y.size(); i++) { double x = (int)i < nb ? 0.3 * std::sin(2 * PI * 1000 * i / fs) : 0; y[i] = c.tick(x); }
      size_t pk = 0; double m = 0; for (size_t i = (size_t)(0.03 * fs); i < y.size(); i++) if (std::fabs(y[i]) > m) { m = std::fabs(y[i]); pk = i; }
      const double soll = c.drum.headT(k) + 0.0005 + c.lat / fs; std::printf("  Kopf %d: %.2f ms (%.2f)", k + 1, 1000.0 * pk / fs, 1000 * soll); if (std::fabs(pk / fs - soll) > 0.0008) bad++; }
    std::printf("\n"); }
  // Kopfstellungen (ab 1.4): verschobene Köpfe: Echozeit = Stellung (50 Hz), mit Varispeed 0,75 bis über 1 s; Verschieben im Lauf gleitet
  if (want("heads")) { const double pos[4] = {50, 400, 600, 770};
    for (double vs : {1.0, 0.75}) { Core c; Setting s = echoOnly(0); s.out[0] = false; c.init(fs, s, 50, 0.2, vs); c.setHeads(pos, true);
      std::printf("Köpfe 50/400/600/770 ms, Varispeed %.2f:", vs);
      for (int k = 0; k < 4; k++) { Setting t = s; t.out[k] = true; c.apply(t); c.rest(); std::vector<double> y((size_t)(1.2 * fs)); const int nb = (int)std::lround(0.001 * fs);
        for (size_t i = 0; i < y.size(); i++) { double x = (int)i < nb ? 0.3 * std::sin(2 * PI * 1000 * i / fs) : 0; y[i] = c.tick(x); }
        size_t pk = 0; double m = 0; for (size_t i = (size_t)(0.03 * fs); i < y.size(); i++) if (std::fabs(y[i]) > m) { m = std::fabs(y[i]); pk = i; }
        const double soll = c.drum.headT(k) + 0.0005 + c.lat / fs; std::printf("  Kopf %d: %.1f ms (Soll %.1f)", k + 1, 1000.0 * pk / fs, 1000 * soll); if (std::fabs(pk / fs - soll) > 0.001) bad++; }
      std::printf("\n"); }
    { Core c; Setting s = echoOnly(1); c.init(fs, s); const int n = (int)(2 * fs); std::vector<double> y(n);
      double ms[4] = {Core::HEAD_MS0, Core::HEAD_MS0 * 2, Core::HEAD_MS0 * 3, Core::HEAD_MS0 * 4};
      for (int i = 0; i < n; i++) { if (i == n / 2) { ms[1] = 500; c.setHeads(ms); } y[i] = c.tick(0.2 * std::sin(2 * PI * 220 * i / fs)); }
      double d0 = 0, d1 = 0; for (int i = 1; i < n / 2; i++) d0 = std::max(d0, std::fabs(y[i] - y[i - 1])); for (int i = n / 2; i < n; i++) d1 = std::max(d1, std::fabs(y[i] - y[i - 1]));
      const bool ok = d1 < 1.5 * d0; if (!ok) bad++; std::printf("Kopf 2 im Lauf 149 → 500 ms: größter Schritt %.4f (vorher %.4f)%s\n", d1, d0, ok ? "" : "   ABWEICHUNG"); } }
  // Leiern (ab 1.4, ab 1.10 als Bahngeschwindigkeit mit dem Gleichlauf): Tonhöhe des Echos über Kopf 2 schwankt um ±(wowA + wobS)·2·sin(π·L/circ)
  if (want("wobpitch")) for (double wv : {0.0, 1.0}) { Core c; Setting s = echoOnly(1); s.dry = 0; c.init(fs, s); c.setWobble(wv, true);
    const int n = (int)(4 * fs); std::vector<double> y(n); for (int i = 0; i < n; i++) y[i] = c.tick(0.05 * std::sin(2 * PI * 1000 * i / fs));
    std::vector<double> zc; for (int i = (int)fs; i < n; i++) if (y[i - 1] < 0 && y[i] >= 0) zc.push_back(i - 1 + y[i - 1] / (y[i - 1] - y[i]));
    double fmin = 1e9, fmax = 0; for (size_t j = 20; j < zc.size(); j += 10) { const double f = 20 * fs / (zc[j] - zc[j - 20]); fmin = std::min(fmin, f); fmax = std::max(fmax, f); }
    const double dev = (fmax - fmin) / 2 / 1000 * 100, soll = (wv * Core::WOBSPD + c.drum.wowA) * 2 * std::sin(PI * c.drum.headL(1) / c.drum.circ) * 100;
    const bool ok = std::fabs(dev - soll) < 0.15 * soll + 0.03; if (!ok) bad++;
    std::printf("WOBBLE %.0f: Tonhöhe des Echos (Kopf 2) ±%.3f %% (erwartet ±%.3f %%)%s\n", wv * 10, dev, soll, ok ? "" : "   ABWEICHUNG"); }
  // Rückkopplung: Verhältnis 2./1. Wiederholung im Zeitbereich gegen das Kleinsignal-Muster (REPEAT, Kopf 1)
  if (want("loop") || want("pattern")) { std::printf("REPEAT, Kopf 1: Verhältnis 2./1. Wiederholung (dB), Muster (1 kHz) / Zeitbereich\n ");
    for (double sw : {0.0, 0.5, 0.75}) { Core c; Setting s; s.mode = M_REPEAT; for (int k = 0; k < 4; k++) s.out[k] = s.fb[k] = k == 0; s.swell = sw; s.input = 0.5; c.init(fs, s);
      double o[4]; c.pattern(1000, 4, o); const double pr = db(o[2] / o[1]); const int nb = (int)std::lround(0.01 * fs);
      std::vector<double> y((size_t)(0.4 * fs)); for (size_t i = 0; i < y.size(); i++) { double x = (int)i < nb ? 0.02 * std::sin(2 * PI * 1000 * i / fs) * std::sin(PI * i / nb) : 0; y[i] = c.tick(x); }
      const double t1 = c.drum.headT(0) * fs; const double r1 = rmsOf(y, (size_t)(t1 - 0.004 * fs), (size_t)(t1 + 0.014 * fs)), r2 = rmsOf(y, (size_t)(2 * t1 - 0.004 * fs), (size_t)(2 * t1 + 0.014 * fs)), me = db(r2 / r1);
      std::printf("  %.2f: %+.2f / %+.2f", sw, pr, me); if (std::fabs(pr - me) > 0.5) bad++; }
    std::printf("\n"); }
  if (want("pattern")) {
    // erstes Echo: Pegel aus dem Muster gegen die Messung (1 kHz, −40 dBFS)
    { Core c; Setting s = echoOnly(0); c.init(fs, s);
      double o[2]; c.pattern(1000, 2, o); double a = 0.01 * std::sqrt(2.0); std::vector<double> y((size_t)(0.25 * fs));
      for (size_t i = 0; i < y.size(); i++) y[i] = c.tick(i < (size_t)(0.06 * fs) ? a * std::sin(2 * PI * 1000 * i / fs) : 0);
      const double t1 = c.drum.headT(0) * fs, eo = rmsOf(y, (size_t)(t1 + 0.02 * fs), (size_t)(t1 + 0.05 * fs)) / (a / std::sqrt(2.0)), d = rmsOf(y, (size_t)(0.02 * fs), (size_t)(0.055 * fs)) / (a / std::sqrt(2.0));
      std::printf("ECHO Kopf 1, −40 dBFS: trocken Muster %+.2f / gemessen %+.2f dB, Echo Muster %+.2f / gemessen %+.2f dB\n", db(o[0]), db(d), db(o[1]), db(eo));
      if (std::fabs(db(o[1] / eo)) > 0.3 || std::fabs(db(o[0] / d)) > 0.1) bad++; }
    { Drum d; d.setup(2 * fs, 50); d.kh = 1; d.isat = 1e9; d.eraseRes = 0; d.wowA = 0; double e[4] = {}, last = 0; const long n = (long)(0.2 * 2 * fs);   // Rampe: 1 A/s steigend
      for (long i = 0; i < n; i++) { d.read(e); d.write((double)i / (2 * fs)); last = e[0]; }
      std::printf("Trommel: Rampe 1 A/s (nach dem Aufnahme-Tiefpass) → Kopf 1 %+.4f V (Soll ≈ +1,2 … +1,5: positive Ableitung, Tiefen über 1 kHz angehoben)\n", last); if (last < 1 || last > 1.6) bad++; }
    // Wiedergabe-FIR gegen das Ziel bei Varispeed 0,25 … 2 (ab 1.10 wächst das Fenster mit v50/v: auch langsam richtig)
    { Drum d; d.setup(fs < 88000 ? 2 * fs : fs, 50); std::printf("Wiedergabe-FIR bei %.0f Hz, Abweichung vom Ziel (dB, Bezug 1 kHz bei 50 Hz), je Geschwindigkeit:\n", d.fs); double wmax = 0;
      auto ideal = [&](double f, double v) { double u = PI * d.gpb * f / v; return 2 * PI * f * std::exp(-2 * PI * d.dsp * f / v) * (u > 1e-9 ? std::sin(u) / u : 1); }; const double ref = ideal(1000, d.v50) / (2 * PI * 1000);
      for (double r : {0.25, 0.5, 1.0, 1.2, 2.0}) { d.speed(50 * r, 1, true); std::printf("  %.2f×:", r);
        for (double f : {50.0, 100.0, 300.0, 1000.0, 3000.0, 8000.0}) { const double e = db(std::abs(d.firH(f)) / ideal(f, d.v) * ref); std::printf(" %.0f:%+.2f", f, e);
          if (db(ideal(f, d.v) / ideal(1000, d.v)) < -30) continue; if (f >= 300 * std::max(1.0, r)) wmax = std::max(wmax, std::fabs(e)); else wmax = std::max(wmax, std::fabs(e) - 0.8); }
        std::printf("\n"); }
      std::printf("  größte Abweichung (ab 300 Hz, schneller ab 300 Hz · Geschwindigkeit; darunter über 0,8 dB; ohne Stellen 30 dB unter 1 kHz) %.2f dB\n", wmax); if (wmax > 0.2) bad++; } }
  // Schwellentabellen: REPEAT, untere Tasten aus, WOBBLE 0; orig: schlechteste Kombination aus n Köpfen; Schranke: n gleichphasige Schleifen
  if (w == "table") {
    const double R[] = {0.25, 0.4, 0.55, 0.7, 0.8, 0.9, 1.0, 1.1, 1.2, 1.4, 1.7, 2.0, 2.2, 2.4};
    for (double r : R) { Core c; Setting s; s.mode = M_REPEAT; for (int k = 0; k < 4; k++) s.out[k] = s.fb[k] = false; const double hz = r > 2 ? 60 : 50; c.init(fs, s, hz, 0.2, r / (hz / 50));
      double t[4] = {2, 2, 2, 2}, b[4]; for (int mask = 1; mask < 16; mask++) { const int n = __builtin_popcount(mask); Setting u = s; for (int k = 0; k < 4; k++) u.fb[k] = mask >> k & 1; t[n - 1] = std::min(t[n - 1], thrOf(c, u, mask, false)); }
      for (int n = 1; n <= 4; n++) { const int mask = (1 << n) - 1; Setting u = s; for (int k = 0; k < 4; k++) u.fb[k] = mask >> k & 1; b[n - 1] = thrOf(c, u, mask, true); }
      std::printf("%.2f %.3f %.3f %.3f %.3f | %.3f %.3f %.3f %.3f\n", r, t[0], t[1], t[2], t[3], b[0], b[1], b[2], b[3]); std::fflush(stdout); } return 0; }
  // Tabelle gegen loopMax (unabhängig neu gerechnet) an Stützstellen, dann der Zeitbereich
  if (want("thr")) {
    std::printf("Schwelle der Schleife (REPEAT), LENGTH OF SWELL: loopMax / Tabelle\n");
    for (double r : {0.7, 1.0, 1.2, 2.0}) { Core c; Setting s; s.mode = M_REPEAT; for (int k = 0; k < 4; k++) s.out[k] = s.fb[k] = false; const double hz = r > 1.15 && r < 1.25 ? 60 : 50; c.init(fs, s, hz, 0.2, r / (hz / 50));
      std::printf("  %.1f×:", r); for (int mask : {2, 3, 10, 7, 15}) { const int n = __builtin_popcount(mask); Setting u = s; for (int k = 0; k < 4; k++) u.fb[k] = mask >> k & 1;
        const double t = thrOf(c, u, mask, false), tb = thrOf(c, u, mask, true); const double T = loopThreshold(r, n, true), Tb = loopThreshold(r, n, false);
        std::printf(" Köpfe %d%d%d%d %.3f/%.3f (Schranke %.3f/%.3f)", mask & 1, mask >> 1 & 1, mask >> 2 & 1, mask >> 3 & 1, t, T, tb, Tb);
        // Tabellen gemessen bei 48 kHz (innen 96 kHz); unter 44,1 kHz liegt die Kopfresonanz nah an der halben inneren Rate: Schwelle bei schneller Trommel bis 0,035 tiefer
        const double tol = fs < 44000 ? 0.035 : 0.005; if (t < T - tol || std::fabs(tb - Tb) > tol || (n == 1 && std::fabs(t - T) > tol)) bad++; }
      std::printf("\n"); }
    std::printf("Zeitbereich (Wachstum des Aufnahmewegs in dB/s; 0,03 unter / über der Schwelle aus loopMax):\n");
    struct Case { int mask; double r; }; for (Case k : {Case{2, 1.0}, Case{3, 1.0}, Case{15, 1.0}, Case{2, 2.0}, Case{10, 1.2}}) { Core c; Setting s; s.mode = M_REPEAT; for (int j = 0; j < 4; j++) { s.out[j] = false; s.fb[j] = k.mask >> j & 1; }
      const double hz = k.r > 1.15 && k.r < 1.25 ? 60 : 50; c.init(fs, s, hz, 0.2, k.r / (hz / 50)); const double t = thrOf(c, s, k.mask, false);
      const double gl = growth(fs, k.mask, t - 0.03, k.r), gh = growth(fs, k.mask, t + 0.03, k.r); const bool ok = gl < -0.2 && gh > 0.2; if (!ok) bad++;
      std::printf("  Köpfe %d%d%d%d, %.1f×: Schwelle %.3f, darunter %+.2f dB/s, darüber %+.2f dB/s%s\n", k.mask & 1, k.mask >> 1 & 1, k.mask >> 2 & 1, k.mask >> 3 & 1, k.r, t, gl, gh, ok ? "" : "   ABWEICHUNG"); } }
  // Klangregelung: Rechtsanschlag = mehr Tiefen bzw. Höhen (Echo je Aufnahmestrom und Trommel, also nur Wiedergabeseite)
  if (want("tone")) {
    auto e = [&](double ba, double tr, double f) { Core c; Setting s = echoOnly(0); s.bass = ba; s.treble = tr; c.init(fs, s); auto g = c.gains(f, 0); return db(std::abs(g.echo / g.rec / c.drumH(f))); };
    const double b0 = e(0, 0.5, 100), b1 = e(1, 0.5, 100), t0 = e(0.5, 0, 7000), t1 = e(0.5, 1, 7000);
    std::printf("Klangregelung (Echo, Wiedergabeseite): BASS 0/1 bei 100 Hz %+.1f / %+.1f dB, TREBLE 0/1 bei 7 kHz %+.1f / %+.1f dB\n", b0, b1, t0, t1); if (b1 - b0 < 10 || t1 - t0 < 10) bad++; }
  // Taumeln (ab 1.2): Poisson-Kern gegen e^(−2π·τ·f), Summe 1; Hüllkurve des Echos über eine Umdrehung gegen den größten Zusatzverlust
  if (want("wob")) {
    Core c; Setting s0; c.init(fs, s0); double mx = 0; std::printf("Taumeln, Kern gegen e^(-2pi tau f) (dB, Breite in Abtastwerten der Trommelrate):\n ");
    for (double ts : {0.5, 3.0, 12.0, 40.0}) for (double f : {500.0, 2000.0, 5000.0}) { const double soll = -2 * PI * ts / c.drum.fs * f * 20 / std::log(10.0); if (soll < -30) continue;
      const double got = db(std::fabs(c.drum.wobGain(ts, f))); mx = std::max(mx, std::fabs(got - soll)); std::printf(" %.1f/%.0f Hz: %+.2f (%+.2f)", ts, f, got, soll); }
    double g0 = 0; for (double ts : {0.5, 3.0, 12.0}) g0 = std::max(g0, std::fabs(db(c.drum.wobGain(ts, 20)) + 2 * PI * ts / c.drum.fs * 20 * 20 / std::log(10.0)));
    std::printf("\n  größte Abweichung %.2f dB (erwartet < 0,3), bei 20 Hz höchstens %.3f dB (Kern bis 200 Breiten lang)\n", mx, g0); if (mx > 0.3 || g0 > 0.25) bad++;
    for (int k = 0; k < 2; k++) { const double wb = k ? 1.0 : 0.0, f = 1000; Core e; Setting s = echoOnly(0); s.dry = 0; e.init(fs, s); e.setWobble(wb, true);
      const long n0 = (long)(1.0 * fs), nr = (long)(e.drum.trev * fs), win = (long)(0.02 * fs); double lo = 1e9, hi = 0, acc = 0; long cnt = 0;
      for (long i = 0; i < n0 + nr; i++) { const double y = e.tick(0.002 * std::sin(2 * PI * f * i / fs)); if (i < n0) continue; acc += y * y; if (++cnt == win) { const double r = std::sqrt(acc / win); lo = std::min(lo, r); hi = std::max(hi, r); acc = 0; cnt = 0; } }
      const double soll = k ? 2 * PI * 2 * Core::WOBMAX * f / e.drum.v * 20 / std::log(10.0) : 0, got = db(hi / lo);
      std::printf("Echo über eine Umdrehung (1 kHz, Kopf 1), WOBBLE %.0f: Schwankung %.2f dB (erwartet etwa %.2f)\n", wb * 10, got, soll); if (std::fabs(got - soll) > (k ? 1.0 : 0.3)) bad++; } }
  // Laufzeit über die Schaltung hinaus (Halbbänder, Sammeln bei dec > 1) aus der Phase des trockenen Wegs bei 1 kHz, gegen die gemeldete Latenz
  if (want("lat")) {
    std::printf("Latenz (Abtastwerte der Plugin-Rate): gemessen / gemeldet\n ");
    for (double f2 : {44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0, 352800.0, 384000.0}) { Core c; Setting s = echoOnly(0); s.out[0] = false; c.init(f2, s);
      const double f = 1000; const long n = (long)(0.3 * f2), n0 = (long)(0.2 * f2); std::complex<double> acc = 0;
      for (long i = 0; i < n; i++) { double y = c.tick(0.01 * std::sin(2 * PI * f * i / f2)); if (i >= n0) acc += y * std::polar(1.0, -2 * PI * f * i / f2); }
      double dphi = std::arg(acc / std::complex<double>(0, -1)) - std::arg(c.gains(f, 0).dry); while (dphi > PI) dphi -= 2 * PI; while (dphi < -PI) dphi += 2 * PI;
      double d = -dphi / (2 * PI * f) * f2; std::printf("  %.1f kHz: %.2f / %d", f2 / 1000, d, c.lat); if (std::fabs(d - c.lat) > 0.6) bad++; }
    std::printf("\n"); }
  if (want("level")) { Core c; Setting s = echoOnly(0); c.init(fs, s);
    std::printf("ECHO, Kopf 1, INPUT %.2f, VOLUME %.2f: Eingang 1 kHz → trocken (vor dem Echo) / Echo (dB re Eingang)\n", s.input, s.volume); double d40 = 0, e40 = 0;
    for (double dbin : {-40.0, -30.0, -20.0, -10.0, 0.0}) { double a = std::pow(10, dbin / 20) * std::sqrt(2.0); c.rest(); std::vector<double> y((size_t)(0.25 * fs));
      for (size_t i = 0; i < y.size(); i++) y[i] = c.tick(i < (size_t)(0.06 * fs) ? a * std::sin(2 * PI * 1000 * i / fs) : 0);
      const double d = rmsOf(y, (size_t)(0.02 * fs), (size_t)(0.055 * fs)), t1 = c.drum.headT(0) * fs, eo = rmsOf(y, (size_t)(t1 + 0.02 * fs), (size_t)(t1 + 0.05 * fs));
      if (dbin == -40) { d40 = db(d / (a / std::sqrt(2.0))); e40 = db(eo / (a / std::sqrt(2.0))); }
      std::printf("  %+5.0f dBFS: trocken %+.2f dB, Echo %+.2f dB\n", dbin, db(d / (a / std::sqrt(2.0))), db(eo / (a / std::sqrt(2.0)))); }
    if (std::fabs(d40) > 0.1 || e40 < -10 || e40 > 0) bad++; }
  // F1/F10: gleiche Ergebnisse bei 44,1 / 48 / 96 kHz im Zeitbereich (Pegel bei 1, 10, 15 kHz trocken und im Echo über Kopf 1)
  if (want("rate")) {
    auto lev = [&](double f2, double f, bool echo) { Core c; Setting s = echoOnly(0); if (!echo) s.out[0] = false; c.init(f2, s); const double a = 0.01;
      std::vector<double> y((size_t)(0.25 * f2)); for (size_t i = 0; i < y.size(); i++) y[i] = c.tick(i < (size_t)(0.06 * f2) ? a * std::sin(2 * PI * f * i / f2) : 0);
      const double t1 = c.drum.headT(0) * f2; return echo ? db(rmsOf(y, (size_t)(t1 + 0.02 * f2), (size_t)(t1 + 0.05 * f2)) / (a / std::sqrt(2.0))) : db(rmsOf(y, (size_t)(0.02 * f2), (size_t)(0.055 * f2)) / (a / std::sqrt(2.0))); };
    for (int e = 0; e < 2; e++) { std::printf("%s (dB) bei 44,1 / 48 / 96 kHz:", e ? "Echo Kopf 1" : "trocken"); double mx = 0;
      for (double f : {1000.0, 10000.0, 15000.0}) { const double a = lev(44100, f, e), b = lev(48000, f, e), c = lev(96000, f, e); mx = std::max(mx, std::max(std::fabs(a - c), std::fabs(b - c)));
        std::printf("  %.0f Hz: %+.2f / %+.2f / %+.2f", f, a, b, c); }
      std::printf("  (größter Unterschied %.2f dB)\n", mx); if (mx > 0.2) bad++; }
    for (double f2 : {44100.0, 48000.0, 96000.0}) { const double g = growth(f2, 2, 0.0, 2.0, 1, 3); std::printf("Varispeed 2, Kopf 2, LENGTH OF SWELL 0 bei %.1f kHz: %+.1f dB/s%s\n", f2 / 1000, g, g < -5 ? "" : "   ABWEICHUNG"); if (!(g < -5)) bad++; } }
  // F2: NaN/Inf/1e30 am Eingang; F9: Neubeginn mit rest
  if (want("nan")) {
    Core c; Setting s; c.init(fs, s); const double inf = 1.0 / 0.0; bool fin = true; double mx = 0;
    for (long i = 0; i < (long)(0.5 * fs); i++) { const double x = i == 100 ? std::nan("") : i == 200 ? inf : i == 300 ? 1e30 : i == 400 ? -inf : 0.1 * std::sin(2 * PI * 440 * i / fs); const double y = c.tick(x); if (!std::isfinite(y)) fin = false; mx = std::max(mx, std::fabs(y)); }
    double after = 0; for (long i = 0; i < (long)(0.2 * fs); i++) after = std::max(after, std::fabs(c.tick(0.1 * std::sin(2 * PI * 440 * i / fs))));
    std::printf("Eingang NaN, ±Inf, 1e30: Ausgang endlich %s, höchstens %.1f dBFS; danach 440 Hz −20 dBFS: Spitze %.1f dBFS, Fehlschläge %d\n", fin ? "ja" : "NEIN", db(mx), db(after), c.rec.run.fails + c.pb.run.fails);
    if (!fin || db(mx) > 60 || !(after > 0.01 && after < 10)) bad++;
    // Neubeginn: nach lautem Signal mit Rückkopplung rest(), dann Stille: Ausgang unter −100 dBFS (Drahtrauschen etwa −110)
    { Core d; Setting t; t.swell = 0.7; d.init(fs, t); for (long i = 0; i < (long)(1.0 * fs); i++) d.tick(0.5 * std::sin(2 * PI * 300 * i / fs)); d.rest(); double m = 0, m2 = 0;
      for (long i = 0; i < (long)(1.0 * fs); i++) { const double y = std::fabs(d.tick(0)); if (i < (long)(0.01 * fs)) m = std::max(m, y); else m2 = std::max(m2, y); }
      std::printf("Neubeginn (rest) nach Ton mit Rückkopplung: erste 10 ms %.1f dBFS, danach bis 1 s %.1f dBFS%s\n", db(m), db(m2), m < 1e-4 && m2 < 1e-4 ? "" : "   ABWEICHUNG"); if (!(m < 1e-4 && m2 < 1e-4)) bad++; } }
  // F8: Varispeed 0,25 → 2 und zurück, HEAD 770 ms: Leserate je Kopf aus der Lesestelle; höchstens v(jetzt)/v(Aufnahme), nie rückwärts
  if (want("speed")) {
    for (int dir = 0; dir < 2; dir++) { const double v0 = dir ? 2.0 : 0.25, v1 = dir ? 0.25 : 2.0, fd = fs < 88000 ? 2 * fs : fs; const double ms[4] = {74.4, 300, 500, 770};
      Drum e; e.setup(fd, 50, v0); for (int k = 0; k < 4; k++) e.hm[k] = e.hmT[k] = Core::headMult(ms[k]); const long n = (long)(8 * fd); std::vector<double> X(n), V(n); double emf[4];
      for (long i = 0; i < n; i++) { if (i == (long)(0.5 * fd)) e.speed(50, v1); e.read(emf); e.write(0); X[i] = e.X; V[i] = e.v; }
      // Spurstelle mit Ort x wurde geschrieben, als die Trommel bei x stand (Index in X); Leserate = Zuwachs dieses Index je Abtastwert; Soll v(jetzt)/v(Aufnahme)
      double rmin = 1e9, rmax = 0, dev = 0;
      for (int k = 0; k < 4; k++) { long j = 0; double lastIdx = -1; for (long i = 1; i < n; i++) { const double t = X[i] - e.headL(k); if (t < X[0]) continue; while (j + 1 < n && X[j + 1] <= t) j++; if (j + 1 >= n) break;
          const double idx = j + (t - X[j]) / (X[j + 1] - X[j]); if (lastIdx >= 0) { const double r = idx - lastIdx, soll = V[i] / V[j]; rmin = std::min(rmin, r); rmax = std::max(rmax, r); dev = std::max(dev, std::fabs(r / soll - 1)); } lastIdx = idx; } }
      const bool ok = rmin > 0 && dev < 0.002; if (!ok) bad++;
      std::printf("Varispeed %.2f → %.2f, Köpfe bis 770 ms: Leserate %.3f … %.3f, größte Abweichung von v(jetzt)/v(Aufnahme) %.2g%s\n", v0, v1, rmin, rmax, dev, ok ? "" : "   ABWEICHUNG"); } }
  // F12: WOBBLE 0 → 10 im Lauf, LEVEL 200 → 2000 mV: größter Schritt zwischen zwei Abtastwerten gegen vorher
  if (want("glide")) {
    for (int k = 0; k < 2; k++) { Core c; Setting s = echoOnly(3); c.init(fs, s); const int n = (int)(1.5 * fs); double d0 = 0, d1 = 0, yp = 0;
      for (int i = 0; i < n; i++) { if (i == n / 2) { if (k) c.setVin(2.0); else c.setWobble(1.0); } const double y = c.tick(0.2 * std::sin(2 * PI * 220 * i / fs)); if (i > (int)(0.5 * fs)) (i < n / 2 ? d0 : d1) = std::max(i < n / 2 ? d0 : d1, std::fabs(y - yp)); yp = y; }
      const bool ok = d1 < 1.6 * d0; if (!ok) bad++; std::printf("%s: größter Schritt %.4f (vorher %.4f)%s\n", k ? "LEVEL 200 → 2000 mV im Lauf" : "WOBBLE 0 → 10 im Lauf", d1, d0, ok ? "" : "   ABWEICHUNG"); } }
  // Regler und Tasten an Ort und Stelle gegen frisch übersetztes Netz; Speicheranforderungen in apply
  if (want("inplace")) {
    Core c; Setting s; c.init(fs, s); uint32_t q = 3; double mx = 0; long allocs = 0;
    for (int it = 0; it < 60; it++) { Setting t = c.cur; auto rnd = [&]() { q = q * 1664525u + 1013904223u; return (q >> 8) / 16777216.0; };
      if (it % 3 == 0) { t.mode = (int)(rnd() * 3); for (int k = 0; k < 4; k++) { t.out[k] = rnd() > 0.5; t.fb[k] = rnd() > 0.5; } }
      t.input = rnd(); t.swell = rnd(); t.volume = rnd(); t.bass = rnd(); t.treble = rnd(); t.dry = rnd();
      g_alloc = 0; g_count = true; c.apply(t); g_count = false; allocs += g_alloc;
      for (Net1 *n : {&c.rec, &c.pb}) { dk::Sys f = dk::compile(n->net, n->rate); const dk::Sys &a = n->run.s;
        auto cmp = [&](const dk::Mat &x, const dk::Mat &y) { double sc = 1e-300; for (double v : y.d) sc = std::max(sc, std::fabs(v)); for (size_t i = 0; i < x.d.size(); i++) mx = std::max(mx, std::fabs(x.d[i] - y.d[i]) / sc); };
        cmp(a.Pbh, f.Pbh); cmp(a.Pbu, f.Pbu); cmp(a.Pbi, f.Pbi); cmp(a.Pph, f.Pph); cmp(a.Ppu, f.Ppu); cmp(a.K, f.K); cmp(a.Ooh, f.Ooh); cmp(a.Oou, f.Oou); cmp(a.Ooi, f.Ooi); }
      for (int i = 0; i < 200; i++) c.tick(0.1 * std::sin(2 * PI * 440 * i / fs)); }
    std::printf("Regler/Tasten an Ort und Stelle: größte Abweichung der Matrizen gegen neu übersetzt %.2g (relativ zum größten Eintrag), Speicheranforderungen in apply: %ld\n", mx, allocs);
    if (mx > 1e-9 || allocs) bad++;
    { Core d; d.init(fs, s); g_alloc = 0; g_count = true; for (int i = 0; i < (int)(0.2 * fs); i++) d.tick(0.1 * std::sin(2 * PI * 440 * i / fs)); d.rest(); g_count = false;
      std::printf("Speicheranforderungen in tick und rest: %ld\n", (long)g_alloc); if (g_alloc) bad++; } }
  // F11: Rest neben dem Grundton am trockenen Ausgang bei LEVEL 20 mV
  if (w == "tol" || all) {
    for (double dbin : {-80.0, -60.0}) { Core c; Setting s = echoOnly(0); s.out[0] = false; c.init(fs, s, 50, 0.02); const double A = std::pow(10, dbin / 20); std::vector<double> y((size_t)fs);
      for (size_t i = 0; i < y.size(); i++) y[i] = c.tick(A * std::sin(2 * PI * 1000 * i / fs)); double ss = 0, sc = 0, n = 0;
      for (size_t i = y.size() / 2; i < y.size(); i++) { ss += y[i] * std::sin(2 * PI * 1000 * i / fs); sc += y[i] * std::cos(2 * PI * 1000 * i / fs); n++; }
      const double a = 2 * ss / n, b = 2 * sc / n; double e = 0, p = 0; for (size_t i = y.size() / 2; i < y.size(); i++) { const double f = a * std::sin(2 * PI * 1000 * i / fs) + b * std::cos(2 * PI * 1000 * i / fs); e += (y[i] - f) * (y[i] - f); p += f * f; }
      const double rest = 100 * std::sqrt(e / p); std::printf("LEVEL 20 mV, %.0f dBFS: Rest neben dem Grundton %.3f %%\n", dbin, rest); if (rest > (dbin < -70 ? 1.0 : 0.2)) bad++; } }
  if (w == "cpu" || all) { Core c; Setting s; c.init(fs, s); std::vector<double> x((size_t)(5 * fs)); uint32_t q = 1; for (auto &v : x) { q = q * 1664525u + 1013904223u; v = ((q >> 8) / 16777216.0 - 0.5) * 0.3; }
    auto t0 = std::chrono::steady_clock::now(); double acc = 0; for (double v : x) acc += c.tick(v); double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("Rechenzeit: %.0f ns je Abtastwert (%.1f %% eines Kerns bei %.1f kHz), Newton-Fehlschläge %d %s\n", dt / x.size() * 1e9, dt / 5 * 100, fs / 1000, c.rec.run.fails + c.pb.run.fails, std::isfinite(acc) ? "" : "NICHT ENDLICH");
    if (!std::isfinite(acc) || dt / 5 > 1) bad++; }
  if (w == "wav") { FILE *f = std::fopen(argv[2], "rb"); if (!f) return 2; std::vector<float> x; float b; while (std::fread(&b, 4, 1, f) == 1) x.push_back(b); std::fclose(f);
    Core c; Setting s; if (argc > 4) s.mode = std::atoi(argv[4]); if (argc > 5) s.input = std::atof(argv[5]); if (argc > 6) s.swell = std::atof(argv[6]); if (argc > 7) s.volume = std::atof(argv[7]);
    if (argc > 8) for (int k = 0; k < 4 && argv[8][k]; k++) s.out[k] = argv[8][k] == '1'; if (argc > 9) for (int k = 0; k < 4 && argv[9][k]; k++) s.fb[k] = argv[9][k] == '1'; c.init(fs, s); if (argc > 10) c.setWobble(std::atof(argv[10]), true);
    FILE *o = std::fopen(argv[3], "wb"); if (!o) return 2; for (size_t i = 0; i < x.size() + (size_t)(3 * fs); i++) { float y = (float)c.tick(i < x.size() ? x[i] : 0); std::fwrite(&y, 4, 1, o); } std::fclose(o); return 0; }
  std::printf("%s\n", bad ? "FEHLER" : "fertig"); return bad ? 1 : 0; }
