// Nachbau eines halbmodularen analogen Percussion-Synthesizers (Vorlage: Moog DFAM), Stufe 1: Verhaltensmodell nach dem Handbuch
// (docs/dfam/SCHALTPLAN.md). Ein Schaltplan des Geräts liegt nicht vor; belegt sind Signalfluss, Regelbereiche und Buchsenpegel.
// Alles, was das Handbuch nicht nennt, steht als Schätzung in Est und wird durch Messungen ersetzt (docs/dfam/MESSPLAN.md).
//  - zwei VCOs (Dreieck/Rechteck, ±5 V, 1 V/Okt) als Phasenspeicher mit bandbegrenzter Korrektur der Sprünge (polyBLEP) und Knicke
//    (polyBLAMP); Hard Sync setzt die Phase von VCO 2 beim Durchlauf von VCO 1 mit dem Zeitpunkt innerhalb des Abtastschritts zurück;
//    „Linear FM“ von VCO 1 auf VCO 2;
//  - weißes Rauschen, Mischer mit drei Kanälen, 4-Pol-Ladder (tanh je Stufe, Trapezregel, Newton über die vier Stufen), Tiefpass am vierten
//    Abgriff, Hochpass vorläufig als Mischung der Abgriffe; VCA;
//  - drei Hüllkurven (VCO, VCF, VCA) mit 1 ms Anstieg (VCA umschaltbar 100 ms) und spannungssteuerbarem Decay, Höhe nach VELOCITY; Sequencer mit 8 Schritten, Taktgeber 0,7 … 700 Hz;
//  - Patchfeld: 15 Eingänge, 9 Ausgänge; je Eingang die feste Vorbelegung, ein Ausgang (um einen inneren Abtastwert verzögert) oder ein
//    äußerer Wert.
// Gerechnet wird mit 2- oder 4-facher Überabtastung; Spannungen in Volt.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
namespace dfam {
constexpr double PI = 3.14159265358979323846;
constexpr int LAT = 12;   // Laufzeit des Abwärtstasters in Abtastwerten der Zielrate, bei 2- und 4-fach gleich

enum In { I_TRIGGER, I_VCA_CV, I_VELOCITY, I_VCA_DECAY, I_EXT_AUDIO, I_VCF_DECAY, I_NOISE_LEVEL, I_VCO_DECAY, I_VCF_MOD, I_VCO1_CV, I_FM_AMT,
          I_VCO2_CV, I_TEMPO, I_RUN_STOP, I_ADV_CLOCK, N_IN };
enum Out { O_VCA, O_VCA_EG, O_VCF_EG, O_VCO_EG, O_VCO1, O_VCO2, O_TRIGGER, O_VELOCITY, O_PITCH, N_OUT };
constexpr int SRC_NONE = -1;      // Buchse frei: feste Vorbelegung
constexpr int SRC_EXT = N_OUT;    // äußerer Wert (Setting::ext bzw. Audioeingang bei EXT AUDIO)
enum Btn { B_RUN = 1, B_TRIGGER = 2, B_ADVANCE = 4, B_START = 8, B_STOP = 16 };   // B_RUN schaltet um; B_START/B_STOP setzen (Parameter des Plugins)

// Belegt (Handbuch): Bereiche und Pegel
struct Spec {
  double vco_oct = 10;                       // FREQUENCY: zehn Oktaven
  double vco_v = 5;                          // VCO-Ausgang ±5 V
  double cut_lo = 20, cut_hi = 20000;        // CUTOFF
  double vcf_dec_lo = 0.010, vcf_dec_hi = 10;   // VCF DECAY 10 ms … 10 s
  double att_fast = 0.001, att_slow = 0.100;    // VCA EG FAST / SLOW
  double att_eg = 0.001;                     // Anstieg der VCO- und der VCF-Hüllkurve (Handbuch S. 20)
  double tempo_lo = 0.7, tempo_hi = 700;     // TEMPO in Schritten je Sekunde
  double pitch_v = 5, vel_v = 5;             // PITCH ±5 V, VELOCITY 0 … 5 V
  double eg_v = 8;                           // EG-Ausgänge 0 … +8 V
  double trig_v = 5, trig_s = 0.001;         // TRIGGER-Ausgang 5 V, etwa 1 ms
};

// Schätzungen (nicht im Handbuch; Messplan)
struct Est {
  double vco_f0 = 130.81;                    // Frequenz in Reglermitte bei 0 V (Hz)
  double vco_fmin = 0.05;                    // untere Grenze (Hz)
  double fm_depth = 1.0;                     // FM voll: Hub = fm_depth · Trägerfrequenz bei 5 V von VCO 1
  double fm_cv_v = 8;                        // 1→2 FM AMT: 0 … +8 V entspricht dem Reglerweg
  double vco_eg_oct = 5;                     // EG AMOUNT voll bei 8 V Hüllkurve: Oktaven
  double dec_lo = 0.010, dec_hi = 10;        // VCO DECAY und VCA DECAY wie VCF DECAY angenommen
  double dec_level = 0.05;                   // „Decay-Zeit“ = Zeit bis auf diesen Bruchteil (3 Zeitkonstanten)
  double dec_cv_v = 10;                      // Decay-CV: 10 V entsprechen dem ganzen Reglerweg
  double att_over = 1.3;                     // Anstieg: Ladekurve zielt auf das 1,3-fache und endet beim Zielwert
  bool eg_max = true;                        // Trigger lädt die Hüllkurve nur nach oben (leiser Folgeschritt schneidet nicht ab)
  double noise_rms = 1.7;                    // Rauschen (V effektiv), Gauß-ähnlich
  double noise_cv_v = 8;                     // NOISE LEVEL: 0 … +8 V entspricht dem Reglerweg (wird zum Regler addiert)
  double noise_lim = 6.0;                    // Rausch-/EXT-Kanal: weiche Grenze (V); „may clip the noise VCA“
  double mix_gain = 0.5;                     // Mischer: Regler voll = Faktor
  double lad_v0 = 5.0;                       // Ladder: Spannung, auf die die tanh-Kennlinie bezogen ist
  double res_k = 5.0;                        // RESONANCE voll: Rückkopplung k (Selbstschwingen ab k = 4, etwa 3 Uhr)
  double hp_k = 0.82;                        // Hochpass: Rückkopplung gegenüber dem Tiefpass (schwingt nur bei vollem Regler)
  double vcf_eg_oct = 8;                     // VCF EG AMOUNT voll bei 8 V Hüllkurve: Oktaven
  double vcf_mod_oct = 1.0;                  // NOISE/VCF MOD voll: Oktaven je Volt
  double vca_cv_max = 1.25;                  // VCA: Steuerspannung begrenzt bei 10 V
  double vca_lim = 6.0;                      // VCA-Ausgang: weiche Grenze (V)
  double out_v = 6.0;                        // Ausgang: Volt für Vollaussteuerung 1,0 (= weiche Grenze des VCA)
  double thr_hi = 2.5, thr_lo = 1.0;         // Schaltschwellen der Gate-/Takteingänge
  double smooth_s = 0.003;                   // Glättung der Regler
};

struct Setting {   // Regler 0 … 1 wie der Potiweg; beidseitige −1 … +1
  double vco1 = 0.5, vco2 = 0.5;             // FREQUENCY
  int wave1 = 0, wave2 = 0;                  // 0 Dreieck, 1 Rechteck
  bool sync = false;                         // HARD SYNC
  double fm = 0;                             // 1→2 FM AMOUNT
  double eg1 = 0, eg2 = 0;                   // VCO 1 / VCO 2 EG AMOUNT (−1 … +1)
  double vcoDecay = 0.3;
  int seqPitch = 0;                          // SEQ PITCH MOD: 0 VCO 1&2, 1 OFF, 2 VCO 2
  double lvl1 = 0.7, lvlN = 0, lvl2 = 0;     // Mischer: VCO 1, NOISE/EXT, VCO 2
  double cutoff = 0.7, res = 0.2; bool hp = false;
  double vcfDecay = 0.3, vcfEg = 0.3;        // VCF EG AMOUNT (−1 … +1)
  double vcfMod = 0;                         // NOISE/VCF MOD
  double vcaDecay = 0.4; bool vcaFast = true;
  double volume = 0.7;
  double tempo = 0.33;
  double pitch[8] = {0, 0, 0, 0, 0, 0, 0, 0};    // −1 … +1 = ±5 V
  double vel[8] = {1, 1, 1, 1, 1, 1, 1, 1};      // 0 … 1 = 0 … 5 V
  int patch[N_IN];                           // SRC_NONE, Ausgang 0 … 8 oder SRC_EXT
  double ext[N_IN];                          // äußere Spannung je Eingang (bei SRC_EXT; EXT AUDIO: Audioeingang · ext)
  int qual = 0;                              // 0 2-fach, 1 4-fach
  bool hostClock = false;                    // Takt von außen über Core::hostStep (Zusatz des Plugins); der eigene Taktgeber ruht
  Setting() { for (int i = 0; i < N_IN; i++) { patch[i] = SRC_NONE; ext[i] = 0; } ext[I_EXT_AUDIO] = 5; }
};

inline double clamp01(double x) { return x > 0 ? (x < 1 ? x : 1) : 0; }
inline double softLim(double v, double L) { const double k = 0.8 * L, a = std::fabs(v); if (a <= k) return v; const double r = L - k;
  const double y = k + r * std::tanh((a - k) / r); return v < 0 ? -y : y; }

// Oszillator: Phase 0 … 1; Dreieck −1 bei 0, +1 bei 0,5; Rechteck +1 unter 0,5. Ausgabe um einen Abtastwert verzögert (Korrektur
// der Sprünge und Knicke trifft den Wert davor und danach).
struct Osc {
  double p = 0, last = 0, cPrev = 0, cCur = 0; int wave = 0;
  void reset(double ph) { p = ph; last = val(); cPrev = cCur = 0; }
  double val() const { return wave ? (p < 0.5 ? 1.0 : -1.0) : 1.0 - 4.0 * std::fabs(p - 0.5); }
  double slope(double inc) const { return wave ? 0.0 : (p < 0.5 ? 4.0 * inc : -4.0 * inc); }
  void blep(double a, double h) { a = clamp01(a); cPrev += h * a * a * 0.5; cCur -= h * (1 - a) * (1 - a) * 0.5; }
  void blamp(double a, double d) { a = clamp01(a); cPrev += d * a * a * a / 6.0; const double b = 1 - a; cCur += d * b * b * b / 6.0; }
  // Phase um inc·frac weiter; aEnd = Zeit vom Ende des Abschnitts bis zum Abtastzeitpunkt (in Abtastwerten). Rückgabe: Zeit seit dem
  // Durchlauf durch 1 (≥ 0) oder −1
  double adv(double inc, double frac, double aEnd) {
    double wrapA = -1; const double p0 = p; double p1 = p0 + inc * frac;
    if (p0 < 0.5 && p1 >= 0.5) { const double a = (p1 - 0.5) / inc + aEnd; if (wave) blep(a, -2.0); else blamp(a, -8.0 * inc); }
    if (p1 >= 1.0) { p1 -= 1.0; const double a = p1 / inc + aEnd; wrapA = a; if (wave) blep(a, 2.0); else blamp(a, 8.0 * inc); }
    p = p1; return wrapA; }
  // Hard Sync zum Zeitpunkt a vor dem Abtastwert: Phase auf 0
  void sync(double inc, double a) {
    const double before = val(), sb = slope(inc); p = 0; const double after = val();
    blep(a, after - before); if (!wave) blamp(a, 4.0 * inc - sb); }
  double out() { const double y = val(), o = last + cPrev; last = y + cCur; cPrev = cCur = 0; return o; }
};

// Hüllkurve: Anstieg als Ladekurve bis zum Zielwert, danach Abfall mit dem Faktor kDec je Abtastwert
struct Eg {
  double e = 0, tgt = 0; bool att = false;
  void reset() { e = tgt = 0; att = false; }
  // onlyUp: nur nach oben laden – im Anstieg zählt der Zielwert, nicht der schon erreichte Stand (ein leiserer Trigger senkt das Ziel nicht)
  void fire(double t, bool onlyUp) { if (!onlyUp || t > (att ? tgt : e)) { tgt = t; att = true; } }
  void step(double aAtt, double over, double kDec) { if (att) { e += (over * tgt - e) * aAtt; if (e >= tgt) { e = tgt; att = false; } } else e *= kDec; }
};

// 4-Pol-Ladder: dy1 = ω(tanh(u − k·y4) − tanh(y1)), dyi = ω(tanh(y(i−1)) − tanh(yi)); Trapezregel mit vorverzerrter Frequenz, Newton
struct Ladder {
  double y[4] = {}, f[4] = {}; int iters = 0;
  void reset() { for (int i = 0; i < 4; i++) y[i] = f[i] = 0; }
  // u: Eingang (bezogen auf lad_v0), g = tan(π·fc/fs), k Rückkopplung. Rückgabe über lp / hp
  void step(double u, double g, double k, double &lp, double &hp) {
    double s[4]; for (int i = 0; i < 4; i++) s[i] = y[i] + g * f[i];
    double t0 = 0, t[4];
    for (int it = 0; it < 12; it++) {
      t0 = std::tanh(u - k * y[3]); for (int i = 0; i < 4; i++) t[i] = std::tanh(y[i]);
      double r[4]; r[0] = y[0] - s[0] - g * (t0 - t[0]); for (int i = 1; i < 4; i++) r[i] = y[i] - s[i] - g * (t[i - 1] - t[i]);
      double d[4], c[3]; for (int i = 0; i < 4; i++) d[i] = 1 + g * (1 - t[i] * t[i]); for (int i = 0; i < 3; i++) c[i] = g * (1 - t[i] * t[i]);
      const double e = g * k * (1 - t0 * t0);
      // δ1 = (−r1 − e·δ4)/d1, δi = (−ri + c(i−1)·δ(i−1))/di  →  δi = a_i + b_i·δ4
      double a[3], b[3]; a[0] = -r[0] / d[0]; b[0] = -e / d[0];
      for (int i = 1; i < 3; i++) { a[i] = (-r[i] + c[i - 1] * a[i - 1]) / d[i]; b[i] = c[i - 1] * b[i - 1] / d[i]; }
      const double d4 = (-r[3] + c[2] * a[2]) / (d[3] - c[2] * b[2]); double dl[4] = {a[0] + b[0] * d4, a[1] + b[1] * d4, a[2] + b[2] * d4, d4};
      double m = 0; for (int i = 0; i < 4; i++) { dl[i] = std::max(-2.0, std::min(2.0, dl[i])); y[i] += dl[i]; m = std::max(m, std::fabs(dl[i])); }
      iters = it + 1; if (m < 1e-10) break; }
    t0 = std::tanh(u - k * y[3]); for (int i = 0; i < 4; i++) t[i] = std::tanh(y[i]);
    f[0] = t0 - t[0]; for (int i = 1; i < 4; i++) f[i] = t[i - 1] - t[i];
    lp = y[3]; hp = (u - k * y[3]) - 4 * y[0] + 6 * y[1] - 4 * y[2] + y[3]; }
};

// Abwärtstaster: gefensterter Sinc, Grenze 0,45 der Zielrate
struct Decim {
  std::vector<double> h, z; int os = 2, pos = 0, N = 0;
  void init(int os_) { os = os_; N = 24 * os + 1; h.assign(N, 0); z.assign(N, 0); pos = 0; const double fc = 0.45 / os; double sum = 0;
    for (int i = 0; i < N; i++) { const double m = i - (N - 1) / 2.0, w = 0.42 - 0.5 * std::cos(2 * PI * i / (N - 1)) + 0.08 * std::cos(4 * PI * i / (N - 1));
      h[i] = (m == 0 ? 2 * fc : std::sin(2 * PI * fc * m) / (PI * m)) * w; sum += h[i]; }
    for (auto &v : h) v /= sum; }
  void reset() { std::fill(z.begin(), z.end(), 0.0); pos = 0; }
  void push(double x) { z[pos] = x; pos = pos + 1 == N ? 0 : pos + 1; }
  double get() const { double a = 0; int j = pos; for (int i = 0; i < N; i++) { a += h[i] * z[j]; j = j + 1 == N ? 0 : j + 1; } return a; }
  int latency() const { return (N - 1) / 2 / os; }   // in Abtastwerten der Zielrate (abgerundet)
};

struct Core {
  Spec sp; Est e; Setting s; double fs = 48000, fsO = 96000, dt = 1 / 96000.0; int os = 2;
  Osc v1, v2; Ladder lad; Decim decs[2]; uint32_t rng = 0x2545F491u;   // decs: Abwärtstaster für 2- und 4-fach, beide bei init angelegt
  struct Memo { double x = -1, k = 1; }; Memo mDec[3]; double mTk = -1, mTc = 0, mTf = 0, lnDec = 0;   // Zwischenspeicher: Decay-Faktoren, Taktfrequenz
  Decim &dec() { return decs[os == 4 ? 1 : 0]; }
  Eg gVco, gVcf, gVca; double aEg = 1, aFast = 1, aSlow = 1; int hostPend = -1;
  double clk = 0; int step = 0; bool run = false; int btn = 0;
  bool gTrig = false, gRun = false, gAdv = false;   // Zustände der Schwellen an den Eingängen
  double trigLeft = 0;                              // Rest des Trigger-Pulses (s)
  double o[N_OUT] = {};                             // Ausgänge des Patchfelds (letzter innerer Abtastwert)
  double sm[9] = {}; bool smInit = false; double smK = 0;   // geglättet: f1, f2 (Oktaven), Cutoff (Oktaven), res, lvl1, lvlN, lvl2, vol, fm
  uint64_t trigCount = 0;                           // Zähler der Trigger (Prüfprogramm, Anzeige)

  void init(double fs_, const Setting &s_) { fs = fs_; s = s_; decs[0].init(2); decs[1].init(4); rate(s.qual); reset(); }
  // Überabtastung wählen: nur Raten und Beiwerte, kein Speicher; Zustände (Hüllkurven, Filter, Phasen, Schritt) bleiben
  void rate(int qual) { const int was = os; Decim &old = dec(); s.qual = qual ? 1 : 0; os = s.qual ? 4 : 2; fsO = fs * os; dt = 1 / fsO; lnDec = std::log(e.dec_level);
    smK = 1 - std::exp(-dt / e.smooth_s); const double q = std::log(e.att_over / (e.att_over - 1));
    aEg = 1 - std::exp(-dt * q / sp.att_eg); aFast = 1 - std::exp(-dt * q / sp.att_fast); aSlow = 1 - std::exp(-dt * q / sp.att_slow);
    for (auto &m : mDec) m.x = -1; mTk = -1; // Wechsel im Lauf: der neue Abwärtstaster übernimmt den Inhalt des alten (2 → 4: jeden Wert doppelt, 4 → 2: jeden zweiten), der Ausgang läuft ohne Knacken weiter
    Decim &nw = dec(); if (&nw != &old && was != os && !old.z.empty() && !nw.z.empty()) { nw.pos = 0;
      for (int i = 0; i < nw.N; i++) { const int back = nw.N - 1 - i, ob = os > was ? back / 2 : back * 2;   // back: Alter in Abtastwerten des neuen Takts (0 = jüngster)
        nw.z[i] = ob < old.N ? old.z[((old.pos - 1 - ob) % old.N + old.N) % old.N] : 0.0; } } }
  void reset() { v1.wave = s.wave1; v2.wave = s.wave2; v1.reset(0); v2.reset(0.25); lad.reset(); decs[0].reset(); decs[1].reset(); rng = 0x2545F491u;
    gVco.reset(); gVcf.reset(); gVca.reset(); hostPend = -1; clk = 0; step = 0; run = false; btn = 0; gTrig = gRun = gAdv = false; trigLeft = 0;
    for (auto &v : o) v = 0; smInit = false; trigCount = 0; }
  void set(const Setting &s_) { const int q = s.qual, nq = s_.qual ? 1 : 0; s = s_; s.qual = q; if (nq != q) rate(nq); }   // QUALITY wechselt ohne Neubeginn und ohne Speicheranforderung
  void press(int b) { btn |= b; }
  void hostStep(int idx) { hostPend = idx & 7; }   // äußerer Takt: Schritt setzen und auslösen (beim nächsten Abtastwert)
  int latency() const { return LAT; }

  double noise() { double a = 0; for (int i = 0; i < 4; i++) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; a += rng * (1.0 / 4294967296.0) - 0.5; }
    return a * 1.7320508075688772; }   // Summe von vier gleichverteilten Werten, Effektivwert 1
  double in(int i, double normal, double audio) const { const int p = s.patch[i]; if (p == SRC_NONE) return normal;
    if (p == SRC_EXT) return i == I_EXT_AUDIO ? audio * s.ext[i] : s.ext[i]; return o[p]; }
  bool patched(int i) const { return s.patch[i] != SRC_NONE; }
  bool edge(double v, bool &g) const { if (!g && v > e.thr_hi) { g = true; return true; } if (g && v < e.thr_lo) g = false; return false; }
  double decayK(Memo &m, double knob, double cv, double lo, double hi) {   // Faktor je innerem Abtastwert; neu gerechnet nur, wenn sich die Stellung ändert
    const double x = clamp01(knob + cv / e.dec_cv_v); if (x != m.x) { m.x = x; m.k = std::exp(dt * lnDec / (lo * std::pow(hi / lo, x))); } return m.k; }

  void fire(double velV) {
    const double tgt = std::max(0.0, std::min(sp.vel_v, velV)) * sp.eg_v / sp.vel_v; trigCount++; trigLeft = sp.trig_s;
    gVco.fire(tgt, e.eg_max); gVcf.fire(tgt, e.eg_max); gVca.fire(tgt, e.eg_max); }

  // ein innerer Abtastwert; x = Audioeingang (−1 … 1). Rückgabe: Ausgang (Vollaussteuerung 1,0)
  double tick(double x) {
    // --- Transport ---
    const double vRun = in(I_RUN_STOP, 0, 0), vAdv = in(I_ADV_CLOCK, 0, 0), vTrg = in(I_TRIGGER, 0, 0);
    const double velV = in(I_VELOCITY, clamp01(s.vel[step]) * sp.vel_v, 0);
    bool trig = false, advance = false;
    // Gate an RUN/STOP: belegt bestimmt es den Lauf (hoch läuft, tief steht), ohne Trigger. Die Schwellenzustände freier Buchsen fallen zurück, damit
    // ein neu gestecktes Kabel mit anliegender Spannung als steigende Flanke zählt
    if (patched(I_RUN_STOP)) { edge(vRun, gRun); if (run != gRun) { run = gRun; clk = 0; } }
    else { gRun = false; if (btn & B_RUN) btn |= run ? B_STOP : B_START;
      if ((btn & B_START) && !run) { run = true; clk = 0; trig = true; }                                           // Taster: Start löst aus
      if (btn & B_STOP) run = false; }
    if (btn & B_ADVANCE) advance = true;            // weiter ohne Trigger
    if (btn & B_TRIGGER) trig = true;               // aktueller Schritt, ohne weiterzuschalten
    btn = 0;
    bool tick8 = false;
    if (patched(I_ADV_CLOCK)) { if (edge(vAdv, gAdv) && run) tick8 = true; } else gAdv = false;
    if (!patched(I_ADV_CLOCK) && run && !s.hostClock) { const double tk = clamp01(s.tempo), tc = in(I_TEMPO, 0, 0);
      if (tk != mTk || tc != mTc) { mTk = tk; mTc = tc; mTf = sp.tempo_lo * std::pow(sp.tempo_hi / sp.tempo_lo, tk) * std::pow(2.0, tc); }
      clk += std::min(0.5, mTf * dt); if (clk >= 1) { clk -= 1; tick8 = true; } }
    if (tick8) { advance = true; if (!patched(I_TRIGGER)) trig = true; }
    if (advance) step = (step + 1) & 7;
    if (hostPend >= 0) { step = hostPend; hostPend = -1; advance = true; if (!patched(I_TRIGGER)) trig = true; }
    if (patched(I_TRIGGER)) { if (edge(vTrg, gTrig)) trig = true; } else gTrig = false;
    if (trig) fire(advance ? in(I_VELOCITY, clamp01(s.vel[step]) * sp.vel_v, 0) : velV);
    const double pitchV = std::max(-1.0, std::min(1.0, s.pitch[step])) * sp.pitch_v;

    // --- Hüllkurven ---
    gVco.step(aEg, e.att_over, decayK(mDec[0], s.vcoDecay, in(I_VCO_DECAY, 0, 0), e.dec_lo, e.dec_hi));
    gVcf.step(aEg, e.att_over, decayK(mDec[1], s.vcfDecay, in(I_VCF_DECAY, 0, 0), sp.vcf_dec_lo, sp.vcf_dec_hi));
    gVca.step(s.vcaFast ? aFast : aSlow, e.att_over, decayK(mDec[2], s.vcaDecay, in(I_VCA_DECAY, 0, 0), e.dec_lo, e.dec_hi));
    const double eVco = gVco.e, eVcf = gVcf.e, eVca = gVca.e;

    // --- Regler glätten ---
    const double seq1 = s.seqPitch == 0 ? pitchV : 0, seq2 = s.seqPitch != 1 ? pitchV : 0;
    const double tg[9] = {(clamp01(s.vco1) - 0.5) * sp.vco_oct, (clamp01(s.vco2) - 0.5) * sp.vco_oct,
                          clamp01(s.cutoff) * std::log2(sp.cut_hi / sp.cut_lo), clamp01(s.res), clamp01(s.lvl1), clamp01(s.lvlN), clamp01(s.lvl2),
                          clamp01(s.volume), clamp01(s.fm)};
    if (!smInit) { for (int i = 0; i < 9; i++) sm[i] = tg[i]; smInit = true; } else for (int i = 0; i < 9; i++) sm[i] += (tg[i] - sm[i]) * smK;

    // --- VCOs ---
    const double fmax = 0.45 * fsO;
    const double oct1 = sm[0] + in(I_VCO1_CV, 0, 0) + seq1 + std::max(-1.0, std::min(1.0, s.eg1)) * eVco * e.vco_eg_oct / sp.eg_v;
    const double oct2 = sm[1] + in(I_VCO2_CV, 0, 0) + seq2 + std::max(-1.0, std::min(1.0, s.eg2)) * eVco * e.vco_eg_oct / sp.eg_v;
    const double f1 = std::max(e.vco_fmin, std::min(fmax, e.vco_f0 * std::pow(2.0, oct1)));
    const double fmA = clamp01(sm[8] + in(I_FM_AMT, 0, 0) / e.fm_cv_v);
    double f2 = e.vco_f0 * std::pow(2.0, oct2); f2 *= 1 + fmA * e.fm_depth * o[O_VCO1] / sp.vco_v;   // „Linear FM“: Hub im Verhältnis zum Träger
    f2 = std::max(e.vco_fmin, std::min(fmax, f2));
    const double i1 = f1 * dt, i2 = f2 * dt;
    v1.wave = s.wave1; v2.wave = s.wave2;
    const double w = v1.adv(i1, 1, 0);
    if (s.sync && w >= 0) { const double a = std::min(1.0, w); v2.adv(i2, 1 - a, a); v2.sync(i2, a); v2.adv(i2, a, 0); } else v2.adv(i2, 1, 0);
    const double a1 = v1.out() * sp.vco_v, a2 = v2.out() * sp.vco_v;

    // --- Rauschen, Mischer, Filter ---
    const double nz = noise() * e.noise_rms;
    const double src = in(I_EXT_AUDIO, nz, x);
    const double lN = std::max(0.0, std::min(2.0, sm[5] + in(I_NOISE_LEVEL, 0, 0) / e.noise_cv_v));
    const double mix = e.mix_gain * (sm[4] * a1 + softLim(lN * src, e.noise_lim) + sm[6] * a2);
    const double modSrc = in(I_VCF_MOD, nz, 0);
    const double octC = sm[2] + std::max(-1.0, std::min(1.0, s.vcfEg)) * eVcf * e.vcf_eg_oct / sp.eg_v + clamp01(s.vcfMod) * e.vcf_mod_oct * modSrc;
    const double fc = std::max(5.0, std::min(0.45 * fs, sp.cut_lo * std::pow(2.0, octC)));
    double lp, hp; lad.step(mix / e.lad_v0, std::tan(PI * fc / fsO), sm[3] * e.res_k * (s.hp ? e.hp_k : 1.0), lp, hp);
    const double filt = (s.hp ? hp : lp) * e.lad_v0;

    // --- VCA, Ausgänge ---
    const double g = std::max(0.0, std::min(e.vca_cv_max, (eVca + in(I_VCA_CV, 0, 0)) / sp.eg_v));
    const double vca = softLim(g * filt, e.vca_lim) * sm[7] * sm[7];   // VCA-Ausgang hinter VOLUME (Handbuch S. 25)
    if (trigLeft > 0) trigLeft -= dt;
    o[O_VCA] = vca; o[O_VCA_EG] = eVca; o[O_VCF_EG] = eVcf; o[O_VCO_EG] = eVco; o[O_VCO1] = a1; o[O_VCO2] = a2;
    o[O_TRIGGER] = trigLeft > 0 ? sp.trig_v : 0; o[O_VELOCITY] = clamp01(s.vel[step]) * sp.vel_v; o[O_PITCH] = pitchV;
    return vca / e.out_v; }

  // in darf nullptr sein
  void process(const float *in_, float *out, int n) {
    for (int i = 0; i < n; i++) { const double x = in_ ? in_[i] : 0; Decim &d = dec(); for (int k = 0; k < os; k++) d.push(tick(x)); out[i] = (float)d.get(); } }
};
}   // namespace dfam
