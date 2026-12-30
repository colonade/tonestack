// Prüfprogramm für dfam_core.hpp (Stufe 1, Verhaltensmodell): Bereiche aus dem Handbuch, Ablauf des Sequencers, Hüllkurven, Filter,
// Aliasing, Bitgleichheit bei verschiedener Blockgröße. Aufruf: dfamtest [alle|kurz]
#include "dfam_core.hpp"
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace dfam;
static int bad = 0;
static void chk(bool ok, const char *what, double got, double lo, double hi) {
  std::printf("%s %-58s %12.5g  [%g … %g]\n", ok ? "ok  " : "FEHL", what, got, lo, hi); if (!ok) bad++; }
static void rng(const char *what, double got, double lo, double hi) { chk(got >= lo && got <= hi, what, got, lo, hi); }
static const double FS = 48000;

struct Run { Core c; std::vector<float> y; std::vector<double> tap; int tapOut = -1;
  void init(const Setting &s) { c.init(FS, s); y.clear(); tap.clear(); }
  void go(double sec, const float *in = nullptr) { const int n = (int)std::lround(sec * FS); for (int i = 0; i < n; i++) { float o; c.process(in ? in + i : nullptr, &o, 1);
      y.push_back(o); if (tapOut >= 0) tap.push_back(c.o[tapOut]); } } };

static double freqOf(const std::vector<double> &v, size_t from) {   // steigende Nulldurchgänge mit Interpolation
  double first = -1, last = -1; int n = 0;
  for (size_t i = from + 1; i < v.size(); i++) if (v[i - 1] < 0 && v[i] >= 0) { const double t = i - 1 + (-v[i - 1]) / (v[i] - v[i - 1]); if (first < 0) first = t; else n++; last = t; }
  return n > 0 ? n * FS / (last - first) : 0; }
static double rmsOf(const std::vector<float> &v, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; i++) s += (double)v[i] * v[i]; return std::sqrt(s / (b - a)); }
static void fft(std::vector<std::complex<double>> &a) { const size_t n = a.size();
  for (size_t i = 1, j = 0; i < n; i++) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap(a[i], a[j]); }
  for (size_t len = 2; len <= n; len <<= 1) { const double ang = -2 * PI / len; const std::complex<double> wl(std::cos(ang), std::sin(ang));
    for (size_t i = 0; i < n; i += len) { std::complex<double> w(1); for (size_t j = 0; j < len / 2; j++) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; } } } }
static Setting open() { Setting s; s.patch[I_VCA_CV] = SRC_EXT; s.ext[I_VCA_CV] = 8; s.vcfEg = 0; s.cutoff = 1; s.res = 0; s.volume = 1; s.lvl1 = 0; return s; }

static void tVco() {
  Setting s = open(); s.lvl1 = 1; Run r; r.tapOut = O_VCO1; r.init(s); r.go(1.0);
  const double f = freqOf(r.tap, 2400); rng("VCO 1 Reglermitte (Hz, Schätzung f0)", f, 130.81 * 0.998, 130.81 * 1.002);
  s.vco1 = 0.6; r.init(s); r.go(1.0); rng("VCO 1 Regler +0,1 = eine Oktave (Verhältnis)", freqOf(r.tap, 2400) / f, 1.996, 2.004);
  s.vco1 = 0.5; s.patch[I_VCO1_CV] = SRC_EXT; s.ext[I_VCO1_CV] = 2; r.init(s); r.go(1.0); rng("VCO 1 CV +2 V = zwei Oktaven", freqOf(r.tap, 2400) / f, 3.99, 4.01);
  s.patch[I_VCO1_CV] = SRC_NONE; s.pitch[0] = 0.2; r.init(s); r.go(1.0); rng("PITCH Schritt 1 +1 V, SEQ PITCH MOD 1&2", freqOf(r.tap, 2400) / f, 1.996, 2.004);
  s.seqPitch = 2; r.init(s); r.go(1.0); rng("SEQ PITCH MOD VCO 2: VCO 1 unverändert", freqOf(r.tap, 2400) / f, 0.998, 1.002);
  double pk = 0; for (size_t i = 2400; i < r.tap.size(); i++) pk = std::max(pk, std::fabs(r.tap[i])); rng("VCO 1 Ausgang Spitze (V)", pk, 4.9, 5.1);
  // EG AMOUNT voll, Hüllkurve gehalten über sehr langes Decay: Tonhöhe folgt der Schätzung vco_eg_oct
  s = open(); s.lvl1 = 1; s.eg1 = 1; s.vcoDecay = 1; s.patch[I_VCO_DECAY] = SRC_EXT; s.ext[I_VCO_DECAY] = 5; r.init(s); r.c.press(B_TRIGGER); r.go(0.05);
  rng("VCO EG AMOUNT voll, 8 V: +5 Oktaven (Schätzung)", freqOf(r.tap, 96) / f, 29.5, 32.2);
}
static void tTempo() {
  Setting s; s.tempo = 0; Run r; r.init(s); r.c.press(B_RUN); r.go(5.0); rng("TEMPO links: Trigger in 5 s (Start + 3)", (double)r.c.trigCount, 4, 4);
  s.tempo = 1; r.init(s); r.c.press(B_RUN); r.go(1.0); rng("TEMPO rechts: Trigger in 1 s (Start + 700)", (double)r.c.trigCount, 700, 702);
  s.tempo = 0.5; r.init(s); r.c.press(B_RUN); r.go(2.0); const double a = (double)r.c.trigCount;
  s.patch[I_TEMPO] = SRC_EXT; s.ext[I_TEMPO] = 1; r.init(s); r.c.press(B_RUN); r.go(2.0); rng("TEMPO CV +1 V verdoppelt", ((double)r.c.trigCount - 1) / (a - 1), 1.95, 2.05);
}
static double fallTime(int out, Setting s, double sec) { Run r; r.tapOut = out; r.init(s); r.c.press(B_TRIGGER); r.go(sec);
  size_t pk = 0; for (size_t i = 1; i < r.tap.size(); i++) if (r.tap[i] > r.tap[pk]) pk = i;   // ab der Spitze (1 ms Anstieg davor)
  for (size_t i = pk + 1; i < r.tap.size(); i++) if (r.tap[i] <= 0.05 * 8.0 && r.tap[i - 1] > 0.05 * 8.0) return (i - pk) / FS;
  return -1; }
static void tEnv() {
  Setting s; s.vcfDecay = 0; rng("VCF DECAY links: Zeit bis 5 % (s)", fallTime(O_VCF_EG, s, 0.1), 0.0098, 0.0102);
  s.vcfDecay = 1; rng("VCF DECAY rechts: Zeit bis 5 % (s)", fallTime(O_VCF_EG, s, 11), 9.9, 10.1);
  s.vcfDecay = 0.5; s.patch[I_VCF_DECAY] = SRC_EXT; s.ext[I_VCF_DECAY] = 5; rng("VCF DECAY Mitte + 5 V CV = rechts (Schätzung)", fallTime(O_VCF_EG, s, 11), 9.9, 10.1);
  for (int fast = 1; fast >= 0; fast--) { Setting a; a.vcaFast = fast; a.vcaDecay = 1; Run r; r.tapOut = O_VCA_EG; r.init(a); r.c.press(B_TRIGGER); r.go(0.3);
    double t = -1, pk = 0; for (size_t i = 0; i < r.tap.size(); i++) { pk = std::max(pk, r.tap[i]); if (t < 0 && r.tap[i] >= 7.999) t = (i + 1) / FS; }
    if (fast) rng("VCA EG FAST: Anstieg bis 8 V (s)", t, 0.0009, 0.0011); else rng("VCA EG SLOW: Anstieg bis 8 V (s)", t, 0.099, 0.101);
    rng(fast ? "VCA EG FAST: Spitze (V)" : "VCA EG SLOW: Spitze (V)", pk, 7.99, 8.001); }
  { Setting a; a.vcfDecay = 1; a.vcoDecay = 1; Run r; r.tapOut = O_VCF_EG; r.init(a); r.c.press(B_TRIGGER); r.go(0.01); double t = -1; for (size_t i = 0; i < r.tap.size(); i++) if (t < 0 && r.tap[i] >= 7.999) t = (i + 1) / FS;
    rng("VCF EG: Anstieg bis 8 V (s), Handbuch 1 ms", t, 0.0009, 0.0011); }
  // VELOCITY: Höhe aller drei Hüllkurven; 0 = stumm
  { Setting a; a.vel[0] = 0.5; a.vcoDecay = a.vcfDecay = a.vcaDecay = 1; Run r; r.init(a); r.c.press(B_TRIGGER); r.go(0.01);
    rng("VELOCITY 2,5 V: VCO EG (V)", r.c.o[O_VCO_EG], 3.9, 4.0); rng("VELOCITY 2,5 V: VCF EG (V)", r.c.o[O_VCF_EG], 3.9, 4.0); rng("VELOCITY 2,5 V: VCA EG (V)", r.c.o[O_VCA_EG], 3.9, 4.0); }
  { Setting a; a.lvl1 = 1; for (auto &v : a.vel) v = 0; a.tempo = 0.6; Run r; r.init(a); r.c.press(B_RUN); r.go(1.0); double pk = 0; for (float v : r.y) pk = std::max(pk, (double)std::fabs(v));
    rng("VELOCITY 0: Ausgang stumm (Spitze)", pk, 0, 1e-9); }
  // leiser Folgeschritt schneidet die laute Fahne nicht ab (Schätzung eg_max)
  { Setting a; a.vel[0] = 1; a.vel[1] = 0.2; a.vcfDecay = 1; a.tempo = 0.4; Run r; r.init(a); r.c.press(B_RUN); r.go(0.05); const double before = r.c.o[O_VCF_EG]; rng("  (noch auf Schritt 1, Hüllkurve steht)", r.c.step == 0 && before > 7.5, 1, 1);
    const uint64_t t0 = r.c.trigCount; while (r.c.step == 0) r.go(0.001); r.go(0.003); rng("  (Schritt 2 hat ausgelöst)", (double)(r.c.trigCount - t0), 1, 1);
    rng("Schritt 2 leiser: VCF EG fällt nicht (Verhältnis)", r.c.o[O_VCF_EG] / before, 0.9, 1.0);
    // im Anstieg (VCA EG SLOW): ein leiserer Trigger nach 50 ms senkt das Ziel nicht
    Setting b; b.vcaFast = false; b.vcaDecay = 1; b.vel[0] = 1; b.vel[1] = 0.8; b.tempo = std::log(20 / 0.7) / std::log(1000.0); Run q; q.tapOut = O_VCA_EG; q.init(b); q.c.press(B_RUN); q.go(0.12);
    double pk = 0; for (size_t i = 0; i < q.tap.size() && i < 5300; i++) pk = std::max(pk, q.tap[i]); rng("VCA EG SLOW, zweiter Trigger leiser nach 50 ms: Spitze vor dem dritten (V)", pk, 7.9, 8.001); }
}
static void tSeq() {
  Setting s; s.tempo = 0.6; for (int i = 0; i < 8; i++) s.pitch[i] = (i - 3.5) / 4.0;
  Run r; r.init(s); rng("Ruhe: Schritt 1", r.c.step, 0, 0);
  r.c.press(B_ADVANCE); r.go(0.001); rng("ADVANCE: Schritt 2", r.c.step, 1, 1); rng("ADVANCE löst nicht aus (Trigger)", (double)r.c.trigCount, 0, 0);
  r.c.press(B_TRIGGER); r.go(0.001); rng("TRIGGER: bleibt auf Schritt 2", r.c.step, 1, 1); rng("TRIGGER löst aus", (double)r.c.trigCount, 1, 1);
  rng("TRIGGER-Ausgang während des Pulses (V)", r.c.o[O_TRIGGER], 0, 0);   // 1 ms ist vorbei
  r.c.press(B_TRIGGER); r.go(0.0005); rng("TRIGGER-Ausgang 0,5 ms nach dem Auslösen (V)", r.c.o[O_TRIGGER], 5, 5);
  rng("PITCH-Ausgang Schritt 2 (V)", r.c.o[O_PITCH], -3.126, -3.124);
  r.c.press(B_RUN); r.go(0.0001); const uint64_t t0 = r.c.trigCount; int order = 1, prev = r.c.step, seen = 0;
  for (int i = 0; i < 20000 && seen < 16; i++) { r.go(0.0005); if (r.c.step != prev) { if (r.c.step != ((prev + 1) & 7)) order = 0; prev = r.c.step; seen++; } }
  rng("Lauf: 16 Schritte in Reihenfolge 1 … 8", order && seen == 16, 1, 1); rng("Lauf: ein Trigger je Schritt", (double)(r.c.trigCount - t0), 16, 16);
  const int at = r.c.step; r.c.press(B_RUN); r.go(0.5); rng("Stopp: Schritt bleibt stehen", r.c.step, at, at);
  const uint64_t t1 = r.c.trigCount; r.c.press(B_RUN); r.go(0.0002); rng("Start per Taster: läuft an der Stoppstelle weiter", r.c.step, at, at);
  rng("Start per Taster löst aus", (double)(r.c.trigCount - t1), 1, 1);
  // RUN/STOP als Gate: läuft, aber ohne Trigger beim Start
  { Setting g = s; g.patch[I_RUN_STOP] = SRC_EXT; g.ext[I_RUN_STOP] = 5; g.tempo = 0; Run q; q.init(g); q.go(0.1); rng("RUN/STOP-Gate: kein Trigger beim Start", (double)q.c.trigCount, 0, 0);
    rng("RUN/STOP-Gate: läuft", q.c.run, 1, 1); }
  // ADV/CLOCK aus dem eigenen Trigger-Ausgang eines VCO: VCO 1 (Rechteck) taktet den Sequencer
  { Setting g = s; g.seqPitch = 1; g.patch[I_ADV_CLOCK] = O_VCO1; g.wave1 = 1; g.patch[I_VCO1_CV] = SRC_EXT; g.ext[I_VCO1_CV] = std::log2(10 / 130.81); Run q; q.init(g); q.c.press(B_RUN); q.go(1.0);
    rng("ADV/CLOCK von VCO 1 (10 Hz): Trigger in 1 s", (double)q.c.trigCount, 10, 12); }
  // TRIGGER-Eingang belegt: der Takt schaltet weiter, löst aber nicht aus
  { Setting g = s; g.patch[I_TRIGGER] = SRC_EXT; g.ext[I_TRIGGER] = 0; Run q; q.init(g); q.c.press(B_RUN); q.go(0.5);
    rng("TRIGGER belegt (0 V): nur der Start-Trigger", (double)q.c.trigCount, 1, 1); rng("TRIGGER belegt: Schritte laufen weiter (Schritt nach 0,5 s)", q.c.step, 1, 7); }
}
static void tHost() {
  Setting s; s.hostClock = true; Run r; r.init(s); r.c.press(B_START); r.go(0.5); rng("Takt von außen: eigener Taktgeber ruht (nur Start-Trigger)", (double)r.c.trigCount, 1, 1);
  r.c.hostStep(5); r.go(0.001); rng("hostStep(5): Schritt 6", r.c.step, 5, 5); rng("hostStep löst aus", (double)r.c.trigCount, 2, 2);
  r.c.press(B_STOP); r.go(0.001); rng("B_STOP: steht", r.c.run, 0, 0); r.c.press(B_START); r.go(0.001); rng("B_START: läuft", r.c.run, 1, 1); rng("B_START löst aus", (double)r.c.trigCount, 3, 3);
  { Setting v = open(); v.lvl1 = 1; v.volume = 0.5; Run q; q.tapOut = O_VCA; q.init(v); q.go(0.2); double pk = 0; for (size_t i = 4800; i < q.tap.size(); i++) pk = std::max(pk, std::fabs(q.tap[i]));
    rng("VCA-Ausgang hinter VOLUME (0,5 → ein Viertel von 2,5 V)", pk, 0.60, 0.65); }
}
static double gainAt(Setting s, double f) { const int n = (int)FS; std::vector<float> in(n); for (int i = 0; i < n; i++) in[i] = (float)(0.2 * std::sin(2 * PI * f * i / FS));
  s.patch[I_EXT_AUDIO] = SRC_EXT; s.lvlN = 1; Run r; r.init(s); r.go(1.0, in.data());
  // Eingang 0,2 · 5 V · Mischer 0,5 = 0,5 V Spitze; Ausgang /6 V · VOLUME² (1)
  return 20 * std::log10(rmsOf(r.y, n / 2, n) / (0.5 / 6 / std::sqrt(2.0))); }
static void tFilter() {
  Setting s = open(); s.cutoff = std::log(1000.0 / 20) / std::log(1000.0);   // 1 kHz
  // kleiner Pegel, damit die Ladder linear arbeitet
  Setting lin = s; lin.ext[I_EXT_AUDIO] = 0.5;
  const double g100 = gainAt(lin, 100) + 20, g1k = gainAt(lin, 1000) + 20, g4k = gainAt(lin, 4000) + 20;
  rng("LP 1 kHz, RES 0: 100 Hz (dB)", g100, -0.2, 0.2); rng("LP: 1 kHz, vier Pole (dB)", g1k, -12.5, -11.6); rng("LP: 4 kHz (dB)", g4k, -50.5, -48.0);
  lin.hp = true; const double h100 = gainAt(lin, 100) + 20, h10k = gainAt(lin, 10000) + 20;
  rng("HP 1 kHz, RES 0: 10 kHz (dB)", h10k, -1.5, 0.5); rng("HP: 100 Hz (dB)", h100, -90, -70);
  { Setting big = s; big.ext[I_EXT_AUDIO] = 25;   // 0,2 · 25 V = 5 V Spitze, Regler voll
    // bei tiefen Frequenzen hebt sich die Kennlinie der Stufen auf (tanh am Ein- und Ausgang jeder Stufe); die Sättigung zeigt sich an der Grenzfrequenz
    rng("Sättigung: 5 V an einem Kanal voll, 100 Hz (dB gegen klein)", gainAt(big, 100) - 20 * std::log10(5.0) - g100, -0.2, 0.05);
    rng("Sättigung: dasselbe bei 1 kHz (dB gegen klein)", gainAt(big, 1000) - 20 * std::log10(5.0) - g1k, -3.0, -0.1); }
  // Selbstschwingen: kurzer Rauschstoß, danach Stille am Eingang
  for (int pass = 0; pass < 2; pass++) { Setting a = s; a.res = pass ? 0.7 : 1.0; a.lvlN = 0.05; Run r; r.tapOut = O_VCA; r.init(a); r.go(0.1); a.lvlN = 0; r.c.set(a); r.go(1.5);
    const size_t n = r.y.size(); const double rms = rmsOf(r.y, n - 12000, n);
    if (!pass) { rng("LP RES voll: schwingt (Effektivwert)", rms, 0.02, 1.0); const double f = freqOf(r.tap, n - 24000);
      rng("LP Selbstschwingen: Verstimmung gegen 1 kHz (Cent)", 1200 * std::log2(f / 1000), -250, 20); }
    else rng("LP RES 0,7: klingt ab (Effektivwert)", rms, 0, 1e-4); }
  { Setting a = s; a.hp = true; a.res = 1.0; a.lvlN = 0.05; Run r; r.init(a); r.go(0.1); a.lvlN = 0; r.c.set(a); r.go(1.5); const size_t n = r.y.size();
    rng("HP RES voll, 1 kHz: schwingt (Schätzung hp_k)", rmsOf(r.y, n - 12000, n), 0.005, 1.0);
    a.res = 0.9; a.lvlN = 0.05; r.init(a); r.go(0.1); a.lvlN = 0; r.c.set(a); r.go(1.5); rng("HP RES 0,9: klingt ab", rmsOf(r.y, r.y.size() - 12000, r.y.size()), 0, 1e-4); }
  { Setting a = s; a.res = 1; a.lvl1 = 1; a.lvl2 = 1; a.lvlN = 1; a.wave1 = a.wave2 = 1; a.vco2 = 0.83; Core c; c.init(FS, a); int mx = 0; double sum = 0; const int n = 96000; for (int i = 0; i < n; i++) { c.tick(0); mx = std::max(mx, c.lad.iters); sum += c.lad.iters; }
    rng("Newton bei voller Aussteuerung und Resonanz: höchstens Schritte", mx, 2, 9); rng("Newton: Schritte im Mittel", sum / n, 2, 5); }
}
// Fremdanteile (nicht auf Vielfachen von f) gegen die stärkste Teilschwingung, bis 20 kHz
static double aliasDb(const Setting &s, double f) { Run r; r.init(s); r.go(0.2); r.y.clear(); r.go(65536 / FS + 0.001); const size_t N = 65536; std::vector<std::complex<double>> a(N);
  for (size_t i = 0; i < N; i++) { const double w = 2 * PI * i / N; a[i] = r.y[i] * (0.35875 - 0.48829 * std::cos(w) + 0.14128 * std::cos(2 * w) - 0.01168 * std::cos(3 * w)); } fft(a);
  const double kf = f / FS * N; double worst = 0, top = 0; for (size_t k = 30; k < (size_t)(20000.0 / FS * N); k++) { const double h = k / kf, d = std::fabs(h - std::round(h)) * kf, m = std::abs(a[k]); if (d < 12) top = std::max(top, m); else worst = std::max(worst, m); }
  return 20 * std::log10(worst / top + 1e-30); }
static void tMore() {
  // Hard Sync mit krummem Verhältnis: die Korrektur am Rücksprung hält die Fremdanteile klein (ohne sie etwa −31 … −51 dB)
  for (int wave = 0; wave < 2; wave++) for (int q = 0; q < 2; q++) { Setting s = open(); s.qual = q; s.sync = true; s.lvl2 = 0.2; s.wave2 = wave; s.vco2 = 0.5 + std::log2(2.7 * 517.3 / 130.81) / 10; s.patch[I_VCO1_CV] = SRC_EXT; s.ext[I_VCO1_CV] = std::log2(517.3 / 130.81);
    char t[96]; std::snprintf(t, sizeof t, "Sync 517,3 Hz, VCO 2 ×2,7, %s, %d-fach: Fremdanteile (dB)", wave ? "Rechteck" : "Dreieck", q ? 4 : 2); rng(t, aliasDb(s, 517.3), -200, -58); }
  // FM linear: VCO 1 = 10 Hz Dreieck, VCO 2 = 1 kHz, Regler halb → 500 … 1500 Hz, Mittel bleibt 1 kHz (exponentiell läge es höher)
  { Setting s = open(); s.fm = 0.5; s.vco2 = 0.5 + std::log2(1000 / 130.81) / 10; s.patch[I_VCO1_CV] = SRC_EXT; s.ext[I_VCO1_CV] = std::log2(10 / 130.81); Run r; r.tapOut = O_VCO2; r.init(s); r.go(2.0);
    double last = -1, fmax = 0, fmin = 1e9; int n = 0; for (size_t i = 4801; i < r.tap.size(); i++) if (r.tap[i - 1] < 0 && r.tap[i] >= 0) { const double tt = i - 1 + (-r.tap[i - 1]) / (r.tap[i] - r.tap[i - 1]); if (last >= 0) { const double f = FS / (tt - last); fmax = std::max(fmax, f); fmin = std::min(fmin, f); n++; } last = tt; }
    rng("FM halb: höchste Frequenz von VCO 2 (Hz)", fmax, 1440, 1510); rng("FM halb: tiefste Frequenz (Hz)", fmin, 495, 560); rng("FM linear: mittlere Frequenz (Hz)", n / 1.9, 990, 1010); }
  // VCO 2: SEQ PITCH MOD, EG AMOUNT, Mischer
  { Setting s = open(); s.pitch[0] = 0.2; Run r; r.tapOut = O_VCO2; const double f0 = 130.81;
    s.seqPitch = 2; r.init(s); r.go(0.5); rng("SEQ PITCH MOD VCO 2: VCO 2 folgt PITCH (Verhältnis)", freqOf(r.tap, 2400) / f0, 1.996, 2.004);
    s.seqPitch = 1; r.init(s); r.go(0.5); rng("SEQ PITCH MOD OFF: VCO 2 unverändert", freqOf(r.tap, 2400) / f0, 0.998, 1.002);
    s.eg2 = 1; s.vcoDecay = 1; s.patch[I_VCO_DECAY] = SRC_EXT; s.ext[I_VCO_DECAY] = 5; r.init(s); r.c.press(B_TRIGGER); r.go(0.05); rng("VCO 2 EG AMOUNT voll: +5 Oktaven (Schätzung)", freqOf(r.tap, 96) / f0, 29.5, 32.2);
    Setting m = open(); m.lvl2 = 1; Run q; q.init(m); q.go(0.5); rng("Mischer VCO 2 LEVEL voll: Ausgang (Effektivwert)", rmsOf(q.y, 12000, 24000), 0.15, 0.35);
    m.lvl2 = 0; q.init(m); q.go(0.5); rng("Mischer alle Regler zu: still", rmsOf(q.y, 12000, 24000), 0, 1e-9); }
  // VCF EG AMOUNT: selbstschwingendes Filter bei 100 Hz, Hüllkurve 8 V, Regler +0,25 → +2 Oktaven (Schätzung vcf_eg_oct)
  { Setting s = open(); s.cutoff = std::log(100.0 / 20) / std::log(1000.0); s.res = 1; s.lvlN = 0.05; s.vcfDecay = 1; s.patch[I_VCF_DECAY] = SRC_EXT; s.ext[I_VCF_DECAY] = 5; double f[2];
    for (int k = 0; k < 2; k++) { s.vcfEg = k ? 0.25 : 0; Run r; r.tapOut = O_VCA; r.init(s); r.c.press(B_TRIGGER); r.go(0.5); f[k] = freqOf(r.tap, 12000); }
    rng("VCF EG AMOUNT +0,25 bei 8 V: Selbstschwingen höher um (Verhältnis)", f[1] / f[0], 3.4, 4.1); }
  // Eingänge VELOCITY, TRIGGER, NOISE LEVEL; ADV/CLOCK im Stand
  { Setting s; s.vcfDecay = 1; s.patch[I_VELOCITY] = SRC_EXT; s.ext[I_VELOCITY] = 2.5; Run r; r.init(s); r.c.press(B_TRIGGER); r.go(0.01); rng("VELOCITY-Eingang 2,5 V ersetzt den Regler (voll): VCF EG (V)", r.c.o[O_VCF_EG], 3.9, 4.0); }
  { Setting s; s.patch[I_TRIGGER] = SRC_EXT; s.ext[I_TRIGGER] = 0; Run r; r.init(s); r.go(0.01); s.ext[I_TRIGGER] = 5; r.c.set(s); r.go(0.01); rng("TRIGGER-Eingang: steigende Flanke löst einmal aus", (double)r.c.trigCount, 1, 1); rng("  ohne weiterzuschalten", r.c.step, 0, 0);
    s.ext[I_TRIGGER] = 0; r.c.set(s); r.go(0.01); s.ext[I_TRIGGER] = 5; r.c.set(s); r.go(0.01); rng("  zweite Flanke", (double)r.c.trigCount, 2, 2); }
  { Setting s = open(); s.patch[I_NOISE_LEVEL] = SRC_EXT; s.ext[I_NOISE_LEVEL] = 8; Run r; r.init(s); r.go(0.5); const double on = rmsOf(r.y, 12000, 24000); s.ext[I_NOISE_LEVEL] = 0; r.init(s); r.go(0.5);
    rng("NOISE LEVEL-Eingang 8 V bei Regler 0: Rauschen (Effektivwert)", on, 0.05, 0.3); rng("NOISE LEVEL 0 V: still", rmsOf(r.y, 12000, 24000), 0, 1e-9); }
  { Setting s; s.seqPitch = 1; s.wave1 = 1; s.patch[I_ADV_CLOCK] = O_VCO1; s.patch[I_VCO1_CV] = SRC_EXT; s.ext[I_VCO1_CV] = std::log2(10 / 130.81); Run r; r.init(s); r.go(1.0);
    rng("ADV/CLOCK im Stand: schaltet nicht weiter (Schätzung)", r.c.step, 0, 0); rng("  und löst nicht aus", (double)r.c.trigCount, 0, 0); }
  // Kabel bei anliegender Spannung neu stecken zählt als Flanke; RUN/STOP belegt: das Gate bestimmt den Lauf
  { Setting s; s.tempo = 0.5; Run r; r.init(s); s.patch[I_RUN_STOP] = SRC_EXT; s.ext[I_RUN_STOP] = 5; r.c.set(s); r.go(0.01); rng("RUN/STOP-Gate hoch: läuft", r.c.run, 1, 1);
    s.patch[I_RUN_STOP] = SRC_NONE; r.c.set(s); r.c.press(B_STOP); r.go(0.01); rng("Kabel gezogen, gestoppt: steht", r.c.run, 0, 0);
    s.patch[I_RUN_STOP] = SRC_EXT; r.c.set(s); r.go(0.01); rng("Kabel wieder gesteckt, Gate hoch: läuft", r.c.run, 1, 1);
    s.ext[I_RUN_STOP] = 0; r.c.set(s); r.go(0.01); rng("Gate tief: steht", r.c.run, 0, 0);
    Setting t; Run q; q.init(t); q.c.press(B_START); q.go(0.01); t.patch[I_RUN_STOP] = SRC_EXT; t.ext[I_RUN_STOP] = 0; q.c.set(t); q.go(0.01); rng("läuft per Taster, dann Kabel mit 0 V gesteckt: steht", q.c.run, 0, 0); }
  { Setting t; Run q; q.init(t); t.patch[I_TRIGGER] = SRC_EXT; t.ext[I_TRIGGER] = 5; q.c.set(t); q.go(0.01); t.patch[I_TRIGGER] = SRC_NONE; q.c.set(t); q.go(0.01); t.patch[I_TRIGGER] = SRC_EXT; q.c.set(t); q.go(0.01);
    rng("TRIGGER zweimal bei 5 V gesteckt: zwei Trigger", (double)q.c.trigCount, 2, 2); }
  // QUALITY im Lauf: kein Knacken am Ausgang (größter Schritt zwischen Abtastwerten wie im Dauerton)
  { Setting s = open(); s.lvl1 = 1; Core k; k.init(FS, s); std::vector<float> y(4800); k.process(nullptr, y.data(), 2400); s.qual = 1; k.set(s); k.process(nullptr, y.data() + 2400, 2400);
    double jump = 0, norm = 0; for (int i = 2395; i < 2440; i++) jump = std::max(jump, (double)std::fabs(y[i] - y[i - 1])); for (int i = 1000; i < 2000; i++) norm = std::max(norm, (double)std::fabs(y[i] - y[i - 1]));
    rng("QUALITY-Wechsel im Ton: größter Sprung gegen den üblichen (Verhältnis)", jump / norm, 0, 3); }
  // QUALITY im Lauf: kein Neubeginn (Schritt und Hüllkurve bleiben)
  { Setting s; s.vcfDecay = 1; s.tempo = 0.3; Run r; r.init(s); r.c.press(B_RUN); r.go(0.5); const int st = r.c.step; const double eg = r.c.o[O_VCF_EG]; const uint64_t tc = r.c.trigCount; s.qual = 1; r.c.set(s); r.go(0.001);
    rng("QUALITY 2x → 4x im Lauf: Überabtastung", r.c.os, 4, 4); rng("  Schritt bleibt", r.c.step, st, st); rng("  Hüllkurve bleibt (Verhältnis)", r.c.o[O_VCF_EG] / eg, 0.99, 1.0); rng("  kein Trigger", (double)(r.c.trigCount - tc), 0, 0); }
}
static void tAlias(int qual) {
  // Rechteck und Dreieck 2093 Hz über VCO-Ausgang (innerer Takt, auf 48 kHz gebracht über den Hauptweg mit offenem Filter)
  for (int wave = 1; wave >= 0; wave--) { Setting s = open(); s.qual = qual; s.lvl1 = 0.2; s.wave1 = wave; s.patch[I_VCO1_CV] = SRC_EXT; s.ext[I_VCO1_CV] = std::log2(2093.0 / 130.81);
    Run r; r.init(s); r.go(0.2); r.y.clear(); r.go(65536 / FS + 0.001); const size_t N = 65536; std::vector<std::complex<double>> a(N);
    for (size_t i = 0; i < N; i++) { const double w = 2 * PI * i / N; a[i] = r.y[i] * (0.35875 - 0.48829 * std::cos(w) + 0.14128 * std::cos(2 * w) - 0.01168 * std::cos(3 * w)); } fft(a);
    size_t k0 = 1; for (size_t k = 1; k < N / 2; k++) if (std::abs(a[k]) > std::abs(a[k0])) k0 = k;
    // genaue Grundfrequenz aus dem Schwerpunkt der Spitze
    double num = 0, den = 0; for (size_t k = k0 - 2; k <= k0 + 2; k++) { num += k * std::norm(a[k]); den += std::norm(a[k]); } const double kf = num / den;
    double worst = 0; for (size_t k = 30; k < (size_t)(20000.0 / FS * N); k++) { const double h = k / kf, d = std::fabs(h - std::round(h)) * kf; if (d < 12) continue; worst = std::max(worst, std::abs(a[k])); }
    const double db = 20 * std::log10(worst / std::abs(a[k0]) + 1e-30); char t[96]; std::snprintf(t, sizeof t, "%s 2093 Hz, %d-fach: größter Fremdanteil bis 20 kHz (dB)", wave ? "Rechteck" : "Dreieck", qual ? 4 : 2);
    rng(t, db, -200, wave ? (qual ? -60 : -45) : -80); }
}
static void tSync() {
  for (int on = 1; on >= 0; on--) { Setting s = open(); s.sync = on; s.vco2 = 0.63; s.patch[I_VCO1_CV] = SRC_EXT; s.ext[I_VCO1_CV] = std::log2(100 / 130.81);
    Run r; r.tapOut = O_VCO2; r.init(s); r.go(0.5); double d = 0; for (size_t i = 4800; i + 480 < r.tap.size(); i++) d = std::max(d, std::fabs(r.tap[i] - r.tap[i + 480]));
    if (on) rng("HARD SYNC: VCO 2 wiederholt sich mit VCO 1 (V Abweichung)", d, 0, 0.02); else rng("ohne Sync: nicht periodisch mit VCO 1 (V Abweichung)", d, 1, 20); }
  { Setting s = open(); s.lvl2 = 1; s.fm = 1; s.vco2 = 0.6; Run r; r.tapOut = O_VCO2; r.init(s); r.go(0.5); double pk = 0; for (double v : r.tap) pk = std::max(pk, std::fabs(v));
    rng("FM voll: VCO 2 bleibt in ±5 V (Spitze, V)", pk, 4.5, 5.6); }
}
static void tBits() {
  Setting s; s.lvl1 = 0.8; s.lvl2 = 0.5; s.lvlN = 0.3; s.fm = 0.4; s.sync = true; s.vcfMod = 0.2; s.res = 0.8; s.eg1 = 0.6; s.tempo = 0.7; s.patch[I_VCF_MOD] = O_VCO2; s.patch[I_VCA_DECAY] = O_VELOCITY;
  for (int i = 0; i < 8; i++) { s.pitch[i] = std::sin(i * 1.3) * 0.4; s.vel[i] = 0.3 + 0.1 * i; }
  const int n = 24000; std::vector<float> a(n), b(n), c(n);
  { Core k; k.init(FS, s); k.press(B_RUN); k.process(nullptr, a.data(), n); }
  { Core k; k.init(FS, s); k.press(B_RUN); for (int i = 0; i < n; i++) k.process(nullptr, &b[i], 1); }
  { Core k; k.init(FS, s); k.press(B_RUN); int i = 0, bs = 1; while (i < n) { const int m = std::min(bs, n - i); k.process(nullptr, &c[i], m); i += m; bs = bs * 3 % 257 + 1; } }
  rng("Blockgröße n gegen 1: bitgleich", std::memcmp(a.data(), b.data(), n * sizeof(float)) == 0, 1, 1);
  rng("wechselnde Blockgrößen: bitgleich", std::memcmp(a.data(), c.data(), n * sizeof(float)) == 0, 1, 1);
  rng("Signal vorhanden (Effektivwert)", rmsOf(a, 0, n), 0.005, 1);
  { Core k; k.init(FS, s); rng("Laufzeit des Abwärtstasters (Abtastwerte)", k.latency(), 12, 12);
    Core q; Setting s4 = s; s4.qual = 1; q.init(FS, s4); rng("Laufzeit 4-fach", q.latency(), 12, 12); }
}
static void tFuzz(int runs) {
  uint32_t x = 12345; auto u = [&]() { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x * (1.0 / 4294967296.0); }; double pk = 0; int nan = 0, maxIt = 0;
  for (int k = 0; k < runs; k++) { Setting s; s.vco1 = u(); s.vco2 = u(); s.wave1 = u() < 0.5; s.wave2 = u() < 0.5; s.sync = u() < 0.5; s.fm = u(); s.eg1 = 2 * u() - 1; s.eg2 = 2 * u() - 1;
    s.vcoDecay = u(); s.seqPitch = (int)(u() * 3); s.lvl1 = u(); s.lvlN = u(); s.lvl2 = u(); s.cutoff = u(); s.res = u(); s.hp = u() < 0.5; s.vcfDecay = u(); s.vcfEg = 2 * u() - 1; s.vcfMod = u();
    s.vcaDecay = u(); s.vcaFast = u() < 0.5; s.volume = 1; s.tempo = u(); s.qual = u() < 0.3;
    for (int i = 0; i < 8; i++) { s.pitch[i] = 2 * u() - 1; s.vel[i] = u(); }
    for (int i = 0; i < N_IN; i++) { const double p = u(); s.patch[i] = p < 0.5 ? SRC_NONE : p < 0.9 ? (int)(u() * N_OUT) : SRC_EXT; s.ext[i] = 20 * u() - 10; }
    Core c; c.init(FS, s); c.press(B_RUN); std::vector<float> in(4800), y(4800); for (auto &v : in) v = (float)(2 * u() - 1); c.process(in.data(), y.data(), 4800);
    if (u() < 0.5) c.press((int)(u() * 8)); c.process(in.data(), y.data(), 4800);
    for (float v : y) { if (!std::isfinite(v)) nan++; pk = std::max(pk, (double)std::fabs(v)); } maxIt = std::max(maxIt, c.lad.iters); }
  rng("Zufallseinstellungen: nicht endliche Werte", nan, 0, 0); rng("Zufallseinstellungen: Spitze (Vollaussteuerung 1)", pk, 0, 1.0);
  rng("Zufallseinstellungen: Newton-Schritte am Ende (höchstens)", maxIt, 1, 11);
}
int main(int argc, char **argv) {
  const std::string m = argc > 1 ? argv[1] : "alle";
  tVco(); tTempo(); tEnv(); tSeq(); tHost(); tFilter(); tAlias(0); tAlias(1); tSync(); tMore(); tBits(); tFuzz(m == "kurz" ? 20 : 300);
  std::printf("%d Abweichungen\n", bad); return bad ? 1 : 0;
}
