// Akai MFC42 Analog Filter Module: Nachbau nach dem Werksschaltplan (PC FILTER/JACK/PHASER BLK, PC OPERATION BLK, Blockschaltbild; docs/mfc42/SCHALTPLAN.md).
// Analogteil (Bauteilwerte aus dem Plan):
//  - vier gleiche Zustandsvariablen-Zellen (Summierer NJM4558 47K, SSM2164 mit 30K und Integratoren NJM2082 180 pF, Resonanz-VCA in der Bandpass-Rückführung).
//    Die Steuerspannungen kommen vom 12-Bit-DAC über Halteglieder und ändern sich nur im Takt der Firmware; dazwischen ist jede Zelle linear und zeitinvariant.
//    Deshalb wird sie je Takt exakt diskretisiert (Matrixexponential, Eingang linear zwischen den Abtastwerten) und je Abtastwert nur noch multipliziert.
//    Nicht ideal: Nacheilung je SSM2164 (Datenblatt 500 kHz) – sie macht die Selbstoszillation möglich –, Ausgangsgrenze der Operationsverstärker (±9 V Speisung).
//  - Pegel/PAN (SSM2164 mit 30K/30K), Summen IC14A/B.
//  - Phaser je Kanal: Hochpass IC16B, vier Allpässe mit NJM13700 (27K/1K/27K, 3300 pF, tanh-Kennlinie des OTA), Mischung IC18A (trocken 27K, Phaser 47K, 18K).
//  - Distortion je Kanal: IC19 (4,7K/100K ∥ 47P), 10 µ, 2,2K, Dioden 1SS133 gegen Masse ∥ 0,015 µ, 22K in den VCA (DISTORTION OUTPUT), IC20 22K.
//  - Ausgang: Baxandall IC1 (Bedienplatine: 3,3K/0,1 µ/10K B, 1,8K, 10K B, 8,2 nF), MAIN VOLUME 20K A, IC2 1 + 47K/8,2K.
// Firmware (nicht im Plan, CPU HD6433642 mit Maskenprogramm): Kennlinien Regler → Steuerspannung, LFO, Hüllkurve, Takt und Phaser-LFO sind Schätzungen
// (Struktur aus der Bedienungsanleitung, Zahlen in Fw markiert); sie werden durch Messungen am Original ersetzt (docs/mfc42/MESSPLAN.md).
#pragma once
#include "dk.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
namespace mfc {
constexpr double PI = 3.14159265358979323846;

struct Parts {   // Ω, F, V
  // Filterzelle (Plan)
  double rs = 47e3, rv = 30e3, ci = 180e-12;   // Summierer R246/R248/R249/R251/R252, VCA-Eingang R322/R324/R318 (30K, im Scan von 33K nicht zu unterscheiden), C271/C272
  double vca_k = 0.033;                        // SSM2164: −33 mV/dB (Datenblatt)
  double lag_bw = 1e6;                         // Nacheilung je Integratorzweig als Tiefpass 1. Ordnung (geschätzt: Verstärkungs-Bandbreite-Produkt NJM2082/NJM4558 je etwa 3 MHz,
                                               // Integrator und anteilig die Summierer IC9A/B zusammen ≈ 1 MHz; die 500 kHz im SSM2164-Datenblatt gelten für 30k ∥ 10 pF im Strom-Spannungs-Wandler).
                                               // Sie bestimmt, ab welcher RESONANCE die Zelle von selbst schwingt (Messplan: Oszillationsschwelle).
  double vsat = 7.5;                           // Ausgangsgrenze NJM4558/NJM2082 an ±9 V (geschätzt)
  double noise = 15.5e-6;                      // Rauschen je Zelle, V eff in 20 kHz (SSM2164-Datenblatt: −94 dBu bei 0 dB, 30k/30k), am Eingang der Zelle eingespeist
  // Steuerspannungen (Plan): DAC7513 an 5 V, R257/R258 10k/10k → 0 … 2,5 V, 12 Bit
  double cv_max = 2.5; int dac_bits = 12;
  // Pegel/PAN/Summen: 30K/30K (Plan) → Verstärkung 1 bei 0 V
  // Phaser (Plan): Hochpass C297 0,033 µ / R389 22K, Rückkopplung 22K; Allpass R412 27K, R343 1K, R414 27K, C299 3300P; Mischung R420 27K, R392 47K, R395 18K
  double ph_hc = 0.033e-6, ph_hr = 22e3, ph_ra = 27e3, ph_rg = 1e3, ph_c = 3300e-12, ph_rdry = 27e3, ph_rwet = 47e3, ph_rf = 18e3, ph_vt = 0.02585;
  // Distortion (Plan): R351 4,7K, R342 100K (?), C297 47P, C279 10 µ, R432 2,2K, D11/D13 1SS133, C307 0,015 µ, R438 22K, R399 22K
  double ds_rin = 4.7e3, ds_rf = 100e3, ds_cf = 47e-12, ds_rs = 2.2e3, ds_c = 0.015e-6, ds_rv = 22e3, ds_rout = 22e3;
  double ds_is = 2.52e-9, ds_n = 1.752;        // 1SS133 wie 1N4148 (geschätzt)
  // Ausgang (Plan, Bedienplatine): R314 1K, C7 10 µ, R1/R3 3,3k, C1/C3 0,1 µ, VR3 10k B, R4 1,8k, VR4 10k B, C21 0,0082 µ; VR5 20k A; R18 47K, R17 8,2K
  double eq_rs = 1e3, eq_c7 = 10e-6, eq_r1 = 3.3e3, eq_r3 = 3.3e3, eq_c1 = 0.1e-6, eq_c3 = 0.1e-6, eq_pb = 10e3, eq_r4 = 1.8e3, eq_pt = 10e3, eq_c21 = 8.2e-9;
  double out_rf = 47e3, out_rg = 8.2e3, logm = 0.15;   // MAIN VOLUME: Kennlinie „A“ (15 % in der Mitte, geschätzt wie übliche Alps-Potis)
};

// Firmware-Kennlinien (alle geschätzt; Messplan Nr. 1–9)
struct Fw {
  double tick = 1e-3;                          // Takt, in dem die CPU die Steuerspannungen neu setzt
  double f_lo = 20, f_hi = 20000;              // CUTOFF 0 … 127
  double q_db = 76;                            // RESONANCE: VCA-Abschwächung bei Vollausschlag (dB), quadratisch über dem Weg
  double rate_lo = 0.05, rate_hi = 20;         // RATE (Hz)
  double t_lo = 0.002, t_hi = 5;               // A/D/R (s)
  double ph_lo = 0.05, ph_hi = 10;             // PHASER SPEED (Hz)
  double ph_f0 = 180, ph_oct = 5;              // Phaser: tiefste Allpass-Frequenz, Hub bei DEPTH voll (Oktaven)
};

inline double clamp01(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
inline double taper(double x, double m) { if (x <= 0) return 0; if (x >= 1) return 1; if (std::fabs(m - 0.5) < 1e-9) return x; double b = (1 - m) / m; b = b * b; return (std::pow(b, x) - 1) / (b - 1); }
// weiche Begrenzung: linear bis 80 % der Grenze, darüber glatt zur Grenze
inline double softLim(double v, double L) { const double k = 0.8 * L, a = std::fabs(v); if (a <= k) return v; const double r = L - k; double y = k + r * std::tanh((a - k) / r); return v < 0 ? -y : y; }

// ---------- kleine dichte Matrizen ----------
struct M7 { int n = 0; double a[49] = {}; double &operator()(int i, int j) { return a[i * 7 + j]; } double operator()(int i, int j) const { return a[i * 7 + j]; } };
inline M7 mul(const M7 &x, const M7 &y) { M7 r; r.n = x.n; for (int i = 0; i < x.n; i++) for (int k = 0; k < x.n; k++) { double v = x(i, k); if (v == 0) continue; for (int j = 0; j < x.n; j++) r(i, j) += v * y(k, j); } return r; }
// Lösung A·X = B (B überschrieben), Teilpivot
inline void solve(M7 A, M7 &B) { const int n = A.n;
  for (int k = 0; k < n; k++) { int p = k; for (int i = k + 1; i < n; i++) if (std::fabs(A(i, k)) > std::fabs(A(p, k))) p = i;
    if (p != k) for (int j = 0; j < n; j++) { std::swap(A(k, j), A(p, j)); std::swap(B(k, j), B(p, j)); }
    double d = A(k, k); for (int i = k + 1; i < n; i++) { double f = A(i, k) / d; if (f == 0) continue; for (int j = k; j < n; j++) A(i, j) -= f * A(k, j); for (int j = 0; j < n; j++) B(i, j) -= f * B(k, j); } }
  for (int k = n - 1; k >= 0; k--) for (int j = 0; j < n; j++) { double s = B(k, j); for (int i = k + 1; i < n; i++) s -= A(k, i) * B(i, j); B(k, j) = s / A(k, k); } }
// Matrixexponential: Padé (6,6) mit Skalieren und Quadrieren
inline M7 expm(const M7 &A) { const int n = A.n; double nrm = 0; for (int i = 0; i < n; i++) { double s = 0; for (int j = 0; j < n; j++) s += std::fabs(A(i, j)); nrm = std::max(nrm, s); }
  int sq = 0; if (nrm > 0.5) sq = std::max(0, (int)std::ceil(std::log2(nrm / 0.5))); double sc = std::ldexp(1.0, -sq);
  M7 X = A; for (auto &v : X.a) v *= sc;
  static const double c[7] = {1, 0.5, 5.0 / 44, 1.0 / 66, 1.0 / 792, 1.0 / 15840, 1.0 / 665280};
  M7 N, D, P; N.n = D.n = P.n = n; for (int i = 0; i < n; i++) { N(i, i) = 1; D(i, i) = 1; P(i, i) = 1; }
  for (int k = 1; k <= 6; k++) { P = mul(P, X); for (int i = 0; i < n * 7; i++) { N.a[i] += c[k] * P.a[i]; D.a[i] += (k % 2 ? -c[k] : c[k]) * P.a[i]; } }
  solve(D, N); for (int k = 0; k < sq; k++) N = mul(N, N); return N; }

// ---------- Filterzelle ----------
// Zustände: BP (Ausgang IC11A), LP (IC11B), J1/J2 (Ströme der Integrator-VCAs, nacheilend), Jq (Resonanz-VCA).
// HP = u − Rs·Jq − LP (IC9B), Notch = HP + LP (IC9A, Vorzeichen umgekehrt), Integratoren dBP/dt = J1/C, dLP/dt = J2/C.
// Ziel der Ströme: J1 → g·HP/R, J2 → g·BP/R, Jq → gq·BP/R, je mit Zeitkonstante τ = 1/(2π·Bandbreite).
struct Cell {
  double s[5] = {}, Phi[25] = {}, Ga[5] = {}, Gb[5] = {}; double up = 0, g = -1, gq = -1, T = 0; double rs = 47e3; double L = 7.5;
  static void model(const Parts &p, double g, double gq, double M[25], double b[5]) { const double R = p.rv, C = p.ci, tau = 1 / (2 * PI * p.lag_bw);
    for (int i = 0; i < 25; i++) M[i] = 0; for (int i = 0; i < 5; i++) b[i] = 0;
    M[0 * 5 + 2] = 1 / C; M[1 * 5 + 3] = 1 / C;
    M[2 * 5 + 1] = -g / R / tau; M[2 * 5 + 4] = -g / R * p.rs / tau; M[2 * 5 + 2] = -1 / tau; b[2] = g / R / tau;
    M[3 * 5 + 0] = g / R / tau; M[3 * 5 + 3] = -1 / tau;
    M[4 * 5 + 0] = gq / R / tau; M[4 * 5 + 4] = -1 / tau; }
  void design(const Parts &p, double g_, double gq_, double T_) {
    if (g_ == g && gq_ == gq && T_ == T) return; g = g_; gq = gq_; T = T_; rs = p.rs; L = p.vsat;
    double M[25], b[5]; model(p, g, gq, M, b);
    M7 A; A.n = 7; for (int i = 0; i < 5; i++) { for (int j = 0; j < 5; j++) A(i, j) = M[i * 5 + j] * T; A(i, 5) = b[i] * T; } A(5, 6) = 1;   // Eingang linear: du/dt = w (w·T = u1 − u0)
    M7 E = expm(A); for (int i = 0; i < 5; i++) { for (int j = 0; j < 5; j++) Phi[i * 5 + j] = E(i, j); Gb[i] = E(i, 6); Ga[i] = E(i, 5) - E(i, 6); } }
  void reset() { for (auto &x : s) x = 0; up = 0; }
  // ein Abtastwert: Eingang u (V); Ausgänge HP, BP, LP, Notch (V)
  inline void step(double u, double *o) { double n[5];
    for (int i = 0; i < 5; i++) { const double *r = Phi + i * 5; n[i] = r[0] * s[0] + r[1] * s[1] + r[2] * s[2] + r[3] * s[3] + r[4] * s[4] + Ga[i] * up + Gb[i] * u; }
    up = u; n[0] = softLim(n[0], L); n[1] = softLim(n[1], L); for (int i = 0; i < 5; i++) s[i] = n[i];
    const double hp = u - rs * s[4] - s[1]; o[0] = softLim(hp, L); o[1] = s[0]; o[2] = s[1]; o[3] = -softLim(hp + s[1], L); }   // Notch am Ausgang IC9A (invertiert)
  // Kleinsignal-Übertragung zu Ausgang k (0 HP, 1 BP, 2 LP, 3 Notch) bei f
  static std::complex<double> resp(const Parts &p, double g, double gq, double f, int k) { double M[25], b[5]; model(p, g, gq, M, b);
    typedef std::complex<double> C; C A[25], x[5]; const C jw(0, 2 * PI * f);
    for (int i = 0; i < 5; i++) { for (int j = 0; j < 5; j++) A[i * 5 + j] = (i == j ? jw : C(0)) - M[i * 5 + j]; x[i] = b[i]; }
    for (int c = 0; c < 5; c++) { int pv = c; for (int i = c + 1; i < 5; i++) if (std::abs(A[i * 5 + c]) > std::abs(A[pv * 5 + c])) pv = i;
      if (pv != c) { for (int j = 0; j < 5; j++) std::swap(A[c * 5 + j], A[pv * 5 + j]); std::swap(x[c], x[pv]); }
      for (int i = c + 1; i < 5; i++) { C fct = A[i * 5 + c] / A[c * 5 + c]; for (int j = c; j < 5; j++) A[i * 5 + j] -= fct * A[c * 5 + j]; x[i] -= fct * x[c]; } }
    for (int c = 4; c >= 0; c--) { C s_ = x[c]; for (int j = c + 1; j < 5; j++) s_ -= A[c * 5 + j] * x[j]; x[c] = s_ / A[c * 5 + c]; }
    const C hp = C(1) - p.rs * x[4] - x[1]; switch (k) { case 0: return hp; case 1: return x[0]; case 2: return x[1]; default: return -(hp + x[1]); } }
};

// ---------- Phaser (ein Kanal) ----------
struct Phaser {
  double T = 0; Parts p; double hpS = 0, hpX = 0, q[4] = {}, F[4] = {}; double iabc = 1e-5, k = 1.0 / 29, a = 0;
  void init(const Parts &p_, double T_) { p = p_; T = T_; k = 1 / (1 + p.ph_ra / p.ph_rg + p.ph_ra / p.ph_ra); a = k / (2 * p.ph_vt); reset(); }   // V− = (X + Y)/29
  void reset() { hpS = hpX = 0; for (int i = 0; i < 4; i++) q[i] = F[i] = 0; }
  // Allpass-Frequenz → Steuerstrom (Kleinsignal: f = gm·k / (2π C), gm = Iabc / (2 VT))
  void setFreq(double f) { iabc = f * 2 * PI * p.ph_c / a; }
  inline double step(double x) {
    // IC16B: Eingang über C297 und R389 in Reihe auf die virtuelle Masse, Rückkopplung 22K (47P vernachlässigt): Ausgang −i·Rf.
    // Kondensator trapezförmig: i = gC·vc − ieq, ieq = gC·vc_alt + i_alt; vc = x − i·R
    const double R = p.ph_hr, gC = 2 * p.ph_hc / T, ieq = gC * hpX + hpS;
    const double vc = (x + R * ieq) / (1 + R * gC), i = gC * vc - ieq; hpX = vc; hpS = i; double w = -i * p.ph_hr;
    // vier Allpässe: q = Spannung an C299 (X − Y), C·dq/dt = Iabc·tanh(k(X + Y)/(2VT)), Y = X − q; Trapez, Newton auf q
    for (int st = 0; st < 4; st++) { const double X = w, h = T / (2 * p.ph_c); double qq = q[st];
      for (int it = 0; it < 6; it++) { const double th = std::tanh(a * (2 * X - qq)); const double r = qq - q[st] - h * (iabc * th + F[st]); const double d = 1 + h * iabc * a * (1 - th * th); const double dq = r / d; qq -= dq; if (std::fabs(dq) < 1e-10) break; }
      F[st] = iabc * std::tanh(a * (2 * X - qq)); q[st] = qq; w = X - qq; }
    // IC18A: −(Rf/R420·trocken + Rf/R392·Phaser)
    return -(p.ph_rf / p.ph_rdry * x + p.ph_rf / p.ph_rwet * w); }
};

// ---------- Distortion (ein Kanal), ohne VCA ----------
// IC19: −Rf/Rin mit Rf ∥ Cf (Pol 34 kHz), Ausgang begrenzt; C279 10 µ (Hochpass 7 Hz mit R432, vernachlässigt);
// Knoten d: (v19 − d)/Rs = Idiode(d) + C307·dd/dt + d/R438 (R438 endet an der virtuellen Masse des VCA). Ergebnis: Strom in den VCA, d/R438.
struct Dist {
  double T = 0; Parts p; double y19 = 0, xin = 0, d = 0, dI = 0;
  void init(const Parts &p_, double T_) { p = p_; T = T_; reset(); }
  void reset() { y19 = xin = d = dI = 0; }
  inline double step(double x) {
    const double G = -p.ds_rf / p.ds_rin, al = T / (2 * p.ds_rf * p.ds_cf);
    const double y = (y19 * (1 - al) + al * G * (x + xin)) / (1 + al); xin = x; y19 = y; const double src = softLim(y, p.vsat);
    const double gC = 2 * p.ds_c / T, ieq = gC * d + dI, nvt = p.ds_n * 0.02585; double v = d;
    for (int it = 0; it < 12; it++) { const double e = std::exp(std::min(60.0, std::fabs(v) / nvt)); const double Id = p.ds_is * (e - 1) * (v < 0 ? -1 : 1), dId = p.ds_is * e / nvt;
      const double r = (src - v) / p.ds_rs - v / p.ds_rv - Id - (gC * v - ieq), dr = -1 / p.ds_rs - 1 / p.ds_rv - dId - gC;
      double dv = r / dr; dv = std::max(-0.1, std::min(0.1, dv)); v -= dv; if (std::fabs(dv) < 1e-10) break; }
    dI = gC * v - ieq; d = v; return v / p.ds_rv; }
};

// ---------- Ausgang: Baxandall IC1 (linear, DK-Netz) ----------
inline dk::Net eqNet(const Parts &p, double hi, double lo) { dk::Net o;
  auto pot = [&](const std::string &a, const std::string &w, const std::string &b, double R, double x) { o.r(a, w, std::max(R * (1 - x), 1.0)); o.r(w, b, std::max(R * x, 1.0)); };
  o.src("in", p.eq_rs, 0); o.c("in", "T", p.eq_c7); o.r("T", "U", p.eq_r1); pot("U", "W", "B", p.eq_pb, lo); o.c("U", "W", p.eq_c1); o.c("B", "W", p.eq_c3); o.r("B", "out", p.eq_r3);
  o.r("W", "N", p.eq_r4); pot("T", "tw", "out", p.eq_pt, hi); o.c("tw", "N", p.eq_c21);
  o.r("out", "0", 1.0); o.vccs("0", "out", "0", "N", 1e5); o.out("out"); return o; }
struct Eq {
  dk::Runner run; dk::Compiler comp; double fs = 48000, hi = -1, lo = -1; Parts p;
  void init(const Parts &p_, double fs_) { p = p_; fs = fs_; run = dk::Runner(); hi = lo = -1; }
  void set(double h, double l) { if (h == hi && l == lo) return; hi = h; lo = l; dk::Net n = eqNet(p, h, l); run.dev.clear(); run.fn = nullptr; run.set(comp.compile(n, fs)); }
  inline double step(double x) { double u[1] = {x}, y[1]; run.step(u, y); return y[0]; }
  void reset() { std::fill(run.h.begin(), run.h.end(), 0.0); }
  static std::complex<double> resp(const Parts &p, double h, double l, double f) { dk::Net n = eqNet(p, h, l); return dk::acResponse(n, {}, {}, f, 0, n.idx.at("out"), 0); }
};

// ---------- Überabtastung (Kaiser-FIR, Polyphase; wie cultec::Os, für mehrere Kanäle) ----------
struct Os {
  static constexpr int LAT = 64;
  int os = 1, N = 1, M = 1; std::vector<double> h; struct Ch { std::vector<double> xb, yb; int xi = 0, yi = 0; std::vector<double> dl; int di = 0; }; Ch ch[3];
  static double I0(double x) { double s = 1, t = 1; for (int k = 1; k < 60; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; if (t < 1e-17 * s) break; } return s; }
  void init(int os_) { os = os_ == 2 || os_ == 4 ? os_ : 1;
    for (auto &c : ch) { c = Ch(); c.dl.assign(LAT, 0.0); }
    if (os == 1) { h.clear(); return; }
    N = os * LAT + 1; M = (N + os - 1) / os; h.assign(N, 0.0); const double fc = 0.48 / os, beta = 9, Mm = (N - 1) / 2.0; double sum = 0;
    for (int k = 0; k < N; k++) { double m = k - Mm, r = m / Mm, w = I0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / I0(beta); h[k] = (m == 0 ? 2 * fc : std::sin(2 * PI * fc * m) / (PI * m)) * w; sum += h[k]; }
    for (auto &x : h) x /= sum; for (auto &c : ch) { c.xb.assign(2 * M, 0.0); c.yb.assign(2 * N, 0.0); } }
  // Zustand leeren ohne neuen Speicher (Audio-Thread)
  void clear() { for (auto &c : ch) { std::fill(c.xb.begin(), c.xb.end(), 0.0); std::fill(c.yb.begin(), c.yb.end(), 0.0); std::fill(c.dl.begin(), c.dl.end(), 0.0); c.xi = c.yi = c.di = 0; } }
  // Eingang einschieben (Kanal c), Phase ph abholen
  void push(int c, double x) { Ch &C = ch[c]; C.xi = C.xi == 0 ? M - 1 : C.xi - 1; C.xb[C.xi] = C.xb[C.xi + M] = x * os; }
  double up(int c, int ph) const { const Ch &C = ch[c]; double u = 0; for (int j = 0, k = ph; k < N; j++, k += os) u += h[k] * C.xb[C.xi + j]; return u; }
  void put(int c, double y) { Ch &C = ch[c]; C.yi = C.yi == 0 ? N - 1 : C.yi - 1; C.yb[C.yi] = C.yb[C.yi + N] = y; }
  double down(int c) const { const Ch &C = ch[c]; double o = 0; for (int k = 0; k < N; k++) o += h[k] * C.yb[C.yi + k]; return o; }
  double delay(int c, double y) { Ch &C = ch[c]; double o = C.dl[C.di]; C.dl[C.di] = y; if (++C.di >= LAT) C.di = 0; return o; }
};

// ---------- Bedienung ----------
// Regler 0 … 1 (wie 0 … 127 am Gerät). Pole: Mono 0 aus, 1 = 2, 2 = 4, 3 = 8; Stereo 0 aus, 1 = 2, 2 = 4.
// Filtertyp: 0 LP, 1 HP, 2 BP, 3 Notch (Reihenfolge der MIDI-Werte von CC78 laut Anleitung: LP = 0, Notch = 1, HP = 2, BP = 3 – Umsetzung im Plugin).
// mode: 0 aus, 1 LFO, 2 ENVELOPE (zyklisch). WAVE: 0 Dreieck, 1 Rechteck, 2 Sägezahn, 3 Zufall. dest: 0 Mono-, 1 Stereo-Kanal.
// clk: 0 RATE (frei), 1 Tempo (TAP/BEAT), 2 Host. BEAT: 0 Brevis, 1 Ganze, 2 Halbe, 3 Viertel, 4 Achtel, 5 Sechzehntel; trip: Triole.
// route: 0 Stereo-Kanal, 1 Mono-Kanal (L+R)/2, 2 beide.
struct Setting {
  double minp = 1, mcut = 0.6, mres = 0.2, mlev = 1, pan = 0.5, sinp = 1, scut = 0.6, sres = 0.2, slev = 1;
  int mpole = 1, spole = 1, mtype = 0, stype = 0; bool link = false, inv = false;
  int mode = 0, wave = 0, dest = 1; bool tcut = true, tres = false; double depth = 0.75, rate = 0.5, lrph = 0, a = 0.2, d = 0.4, s = 0.5, r = 0.4;
  int clk = 1; double tempo = 120; int beat = 3; bool trip = false, trig = false;
  bool phon = false, dison = false; double phspd = 0.4, phdep = 0.6, disout = 0.6, hi = 0.5, lo = 0.5, main = 0.6;
  int route = 0;
};
inline double beatLen(int b, bool trip) { static const double L[6] = {8, 4, 2, 1, 0.5, 0.25}; return L[std::max(0, std::min(5, b))] * (trip ? 2.0 / 3 : 1.0); }   // in Viertelnoten
// Zellen je Kanal (Index 0 … 3 = VCF1 … VCF4): Mono 2 Pole VCF1, 4 Pole VCF1–2, 8 Pole VCF1–4 (Stereo dann aus); Stereo 2 Pole L VCF3, R VCF4,
// 4 Pole L VCF3–1, R VCF4–2 (Mono dann aus). Laut Anleitung schließen sich Mono 8 Pole und Stereo 4 Pole aus; die zuletzt gewählte Taste gilt (Plugin).
struct Route { int m[4] = {}, nm = 0, l[2] = {}, nl = 0, rr[2] = {}, nr = 0; };
inline Route routeOf(int mpole, int spole) { Route R; int mp = std::max(0, std::min(3, mpole)), sp = std::max(0, std::min(2, spole));
  if (mp == 3) sp = 0; else if (sp == 2) mp = 0;
  const int mc[3] = {1, 2, 4}; if (mp) for (int i = 0; i < mc[mp - 1]; i++) R.m[R.nm++] = i;
  if (sp >= 1) { R.l[R.nl++] = 2; R.rr[R.nr++] = 3; } if (sp == 2) { R.l[R.nl++] = 0; R.rr[R.nr++] = 1; }
  return R; }
inline int outOf(int type) { static const int k[4] = {2, 0, 1, 3}; return k[std::max(0, std::min(3, type))]; }   // Filtertyp → Zellenausgang (LP, HP, BP, Notch)

// Firmware-Kennlinien: Regler → Steuerspannung (12 Bit, 0 … 2,5 V) → Verstärkung des SSM2164
struct Law {
  Parts p; Fw fw;
  double fu() const { return 1 / (2 * PI * p.rv * p.ci); }   // Eckfrequenz bei Verstärkung 1 (29,5 kHz)
  double quant(double v) const { const double st = p.cv_max / (1 << p.dac_bits); return std::max(0.0, std::min(p.cv_max, std::round(v / st) * st)); }
  double gain(double cv) const { return std::pow(10.0, -cv / (20 * p.vca_k)); }
  double fOf(double x) const { return fw.f_lo * std::pow(fw.f_hi / fw.f_lo, clamp01(x)); }
  double cvCut(double x) const { return quant(20 * p.vca_k * std::log10(fu() / fOf(x))); }
  double cvRes(double x) const { x = clamp01(x); return quant(fw.q_db * x * x * p.vca_k); }
  double cvLev(double g) const { g = clamp01(g); if (g <= 0) return p.cv_max; return quant(-20 * p.vca_k * std::log10(g)); }   // Verstärkung g (0 … 1)
  double tOf(double x) const { return fw.t_lo * std::pow(fw.t_hi / fw.t_lo, clamp01(x)); }
};

// ---------- Gerät ----------
struct Unit {
  Parts p; Fw fw; Law law; double fsB = 48000, fs = 96000; int os = 2; Setting tgt; Os ov; Cell cell[4]; Phaser ph[2]; Dist ds[2]; Eq eq[2];
  double vin = 6.93;                           // 0 dBFS = vin Volt Spitze an den Buchsen (+16 dBu, geschätzt)
  static constexpr int LAT = Os::LAT;
  // Firmware-Zustand
  long tickN = 1, tickCnt = 0; double lfoPh = 0, phPh = 0, rnd = 0.5, rndR = 0.5, env = 0; int envSt = 0; bool trigOld = false; int notes = 0;
  uint32_t seed = 0x1234567u; double hostTempo = 0, hostBeat = 0, hostT = 0; bool hostPlay = false, hostOK = false; double tempoNow = 120, modNow = 0;
  double gCell[4] = {1, 1, 1, 1}, qCell[4] = {1, 1, 1, 1}, gMono = 1, gPanL = 0.7071, gPanR = 0.7071, gSt = 1, gDis = 1;
  double aMin = 1, aSin = 1, aMain = 0.5, eqHi = 0.5, eqLo = 0.5; int eqCnt = 0;
  double pk[2] = {};                           // Spitzen: Filterzellen (Anteil der Grenze), Ausgang (Anteil der Grenze)
  bool ready = false;
  uint32_t rnd32() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
  double urand() { return (rnd32() >> 8) * (1.0 / 16777216.0); }
  double gauss() { return (urand() + urand() + urand() + urand() - 2) * 1.7320508; }
  void init(double fs_, int os_, const Parts &pv, const Setting &s) { fsB = fs_; os = os_ == 2 || os_ == 4 ? os_ : 1; while (os > 1 && fsB * os > 200000) os /= 2; fs = fsB * os; p = pv; law.p = p; law.fw = fw; tgt = s;
    ov.init(os); for (auto &c : cell) { c.g = -1; c.reset(); } for (int k = 0; k < 2; k++) { ph[k].init(p, 1 / fs); ds[k].init(p, 1 / fs); eq[k].init(p, fsB); }
    tickN = std::max(1L, (long)std::lround(fw.tick * fsB)); tickCnt = 0; envSt = 0; env = 0; lfoPh = phPh = 0; notes = 0; trigOld = s.trig; snap(); ready = true; }
  void setTarget(const Setting &s) { tgt = s; }
  void snap() { aMin = tgt.minp; aSin = tgt.sinp; aMain = tgt.main; eqHi = tgt.hi; eqLo = tgt.lo; for (auto &e : eq) e.set(eqHi, eqLo); firm(0); }
  void reset() { for (auto &c : cell) c.reset(); for (int k = 0; k < 2; k++) { ph[k].reset(); ds[k].reset(); eq[k].reset(); } ov.clear(); }   // ohne neuen Speicher (Audio-Thread)
  // Takt des Hosts am Blockanfang (Tempo, Songposition in Viertelnoten, läuft); process() setzt hostT auf die Zeit des Abtastwerts seit dem Blockanfang
  void transport(bool ok, double tempo, double beat, bool play) { hostOK = ok; hostTempo = tempo; hostBeat = beat; hostPlay = play; hostT = 0; }
  void noteOn() { notes++; envSt = 1; }
  // TRIGGER kurz gedrückt (auch kürzer als ein Block oder ein Takt der Firmware): Hüllkurve neu starten
  void trigger() { envSt = 1; }
  void noteOff() { if (notes > 0) notes--; }
  // Phase für die TAP-Leuchte: Viertelnoten bei Takt nach Tempo oder Host, sonst der LFO-Umlauf (0 … 1)
  double beatPhase() const { const double x = tgt.clk == 0 ? lfoPh : lfoPh * beatLen(tgt.beat, tgt.trip); return x - std::floor(x); }
  double clockHz() const { const Setting &s = tgt; if (s.clk == 0) return fw.rate_lo * std::pow(fw.rate_hi / fw.rate_lo, clamp01(s.rate)); return tempoNow / 60 / beatLen(s.beat, s.trip); }
  static double wave(double ph, int w, double r) { ph -= std::floor(ph); switch (w) { case 0: return ph < 0.5 ? 2 * ph : 2 - 2 * ph; case 1: return ph < 0.5 ? 1 : 0; case 2: return ph; default: return r; } }
  // Firmware-Takt (dt Sekunden seit dem letzten): LFO/Hüllkurve weiterrechnen, Steuerspannungen setzen
  void firm(double dt) { const Setting &s = tgt;
    tempoNow = (s.clk == 2 && hostOK && hostTempo > 0) ? hostTempo : s.tempo;
    // LFO-Phase: frei, nach Tempo, oder bei laufendem Host an der Songposition ausgerichtet (Viertel)
    const double old = lfoPh;
    if (s.clk == 2 && hostOK && hostPlay && hostTempo > 0) { lfoPh = (hostBeat + hostT * hostTempo / 60) / beatLen(s.beat, s.trip); } else lfoPh += clockHz() * dt;
    if (lfoPh > 1e6) lfoPh -= std::floor(lfoPh);
    const bool wrap = dt > 0 && std::floor(lfoPh) != std::floor(old);
    if (wrap) { rnd = urand(); rndR = urand(); }
    // Hüllkurve: Auslösen durch TRIGGER, Note-On oder (ENVELOPE) jeden Takt; gehalten, solange TRIGGER oder eine Note gedrückt ist
    if (s.trig && !trigOld) envSt = 1; trigOld = s.trig;
    if (s.mode == 2 && wrap) envSt = 1;
    const bool hold = s.trig || notes > 0;
    if (dt > 0) { const double ta = law.tOf(s.a), td = law.tOf(s.d), tr = law.tOf(s.r), sl = clamp01(s.s);
      switch (envSt) {
        case 1: env += dt / ta; if (env >= 1) { env = 1; envSt = 2; } break;
        case 2: env = sl + (env - sl) * std::exp(-dt * 3 / td); if (std::fabs(env - sl) < 1e-3) { env = sl; envSt = hold ? 3 : 4; } break;
        case 3: if (!hold) envSt = 4; break;
        case 4: env *= std::exp(-dt * 5 / tr); if (env < 1e-4) { env = 0; envSt = 0; } break;
        default: break; } }
    // Modulation 0 … 1; L-R PHASE versetzt den LFO des rechten Stereo-Zweigs um bis zu 180°
    double modL = 0, modR = 0;
    if (s.mode == 1) { modL = wave(lfoPh, s.wave, rnd); modR = wave(lfoPh + 0.5 * clamp01(s.lrph), s.wave, s.lrph > 0.004 ? rndR : rnd); }
    else { modL = modR = env; }
    modNow = modL;
    const double depth = (clamp01(s.depth) - 0.5) * 2;   // DEPTH: Mitte = keine Modulation
    double mc = s.mcut, mr = s.mres, scl = s.link ? (s.inv ? 1 - s.mcut : s.mcut) : s.scut, scr = scl, srl = s.sres, srr = s.sres;
    if (s.dest == 0) { if (s.tcut) mc += depth * modL; if (s.tres) mr += depth * modL; }
    else { if (s.tcut) { scl += depth * modL; scr += depth * modR; } if (s.tres) { srl += depth * modL; srr += depth * modR; } }
    if (s.dest == 0 && s.link && s.tcut) { scl = scr = s.inv ? 1 - clamp01(mc) : clamp01(mc); }   // LINK folgt der modulierten Mono-Eckfrequenz
    const Route R = routeOf(s.mpole, s.spole);
    for (int i = 0; i < 4; i++) { gCell[i] = 1; qCell[i] = 1; }
    for (int i = 0; i < R.nm; i++) { gCell[R.m[i]] = law.gain(law.cvCut(mc)); qCell[R.m[i]] = law.gain(law.cvRes(mr)); }
    for (int i = 0; i < R.nl; i++) { gCell[R.l[i]] = law.gain(law.cvCut(scl)); qCell[R.l[i]] = law.gain(law.cvRes(srl)); }
    for (int i = 0; i < R.nr; i++) { gCell[R.rr[i]] = law.gain(law.cvCut(scr)); qCell[R.rr[i]] = law.gain(law.cvRes(srr)); }
    for (int i = 0; i < 4; i++) cell[i].design(p, gCell[i], qCell[i], 1 / fs);
    // Pegel (Verstärkung = Weg², geschätzt), PAN gleiche Leistung
    gMono = law.gain(law.cvLev(s.mlev * s.mlev)); const double pp = clamp01(s.pan);
    gPanL = law.gain(law.cvLev(std::cos(pp * PI / 2))); gPanR = law.gain(law.cvLev(std::sin(pp * PI / 2)));
    gSt = law.gain(law.cvLev(s.slev * s.slev)); gDis = law.gain(law.cvLev(s.disout * s.disout));
    // Phaser-LFO (Dreieck, geschätzt)
    phPh += dt * fw.ph_lo * std::pow(fw.ph_hi / fw.ph_lo, clamp01(s.phspd)); phPh -= std::floor(phPh);
    { const double tri = phPh < 0.5 ? 2 * phPh : 2 - 2 * phPh, f = fw.ph_f0 * std::pow(2.0, fw.ph_oct * clamp01(s.phdep) * tri); for (auto &q : ph) q.setFreq(f); } }
  // ein Abtastwert der hohen Rate: Eingänge (V) Stereo L, R (nach IC2, invertiert) und Mono; Ausgänge vor dem EQ (V)
  inline void runHi(double xl, double xr, double xm, double &yl, double &yr) { const Setting &s = tgt; const Route R = routeOf(s.mpole, s.spole); double o[4];
    const double nz = p.noise * std::sqrt(fs / 2 / 20000); const int km = outOf(s.mtype), ks = outOf(s.stype);
    double m = xm; for (int i = 0; i < R.nm; i++) { cell[R.m[i]].step(m + nz * gauss(), o); m = o[km]; }
    double l = xl, r = xr; for (int i = 0; i < R.nl; i++) { cell[R.l[i]].step(l + nz * gauss(), o); l = o[ks]; }
    for (int i = 0; i < R.nr; i++) { cell[R.rr[i]].step(r + nz * gauss(), o); r = o[ks]; }
    // Aussteuerung nur der benutzten Zellen (eine abgeschaltete behält ihren letzten Zustand)
    auto pkc = [&](int i) { pk[0] = std::max(pk[0], std::max(std::fabs(cell[i].s[0]), std::fabs(cell[i].s[1])) / p.vsat); };
    for (int i = 0; i < R.nm; i++) pkc(R.m[i]); for (int i = 0; i < R.nl; i++) pkc(R.l[i]); for (int i = 0; i < R.nr; i++) pkc(R.rr[i]);
    // Mono: IC34A → IC13B (invertierend), IC34B/C → IC14A/B (invertierend); Stereo: IC35A/B → IC14A/B (invertierend)
    const double mm = -softLim(m * gMono, p.vsat);
    double sl = -softLim(mm * gPanL + l * gSt, p.vsat), sr = -softLim(mm * gPanR + r * gSt, p.vsat);
    if (s.phon) { sl = softLim(ph[0].step(sl), p.vsat); sr = softLim(ph[1].step(sr), p.vsat); }
    // DISTORTION: Stufe, VCA (OUTPUT), IC20 (22K, invertierend); aus: Durchgang über IC20 (Verstärkung −1)
    if (s.dison) { sl = -softLim(ds[0].step(sl) * gDis * p.ds_rout, p.vsat); sr = -softLim(ds[1].step(sr) * gDis * p.ds_rout, p.vsat); } else { sl = -sl; sr = -sr; }
    yl = sl; yr = sr; }
  // Block: l, r (±1 = vin Volt Spitze) werden überschrieben
  void process(float *l, float *r, int n) { if (!ready) { for (int i = 0; i < n; i++) l[i] = r[i] = 0; return; } const Setting &s = tgt;
    const double ka = 1 - std::exp(-1.0 / (0.015 * fsB)), dt = (double)tickN / fsB;
    for (int i = 0; i < n; i++) {
      // Firmware-Takt; hostT: Songposition genau an diesem Abtastwert (sonst bis zu einem Takt Versatz je Block)
      if (++tickCnt >= tickN) { tickCnt = 0; hostT = i / fsB; firm(dt); }
      aMin += (s.minp - aMin) * ka; aSin += (s.sinp - aSin) * ka; aMain += (s.main - aMain) * ka; eqHi += (s.hi - eqHi) * ka; eqLo += (s.lo - eqLo) * ka;
      if (++eqCnt >= 64) { eqCnt = 0; const double qh = std::round(eqHi * 1000) / 1000, ql = std::round(eqLo * 1000) / 1000; for (auto &e : eq) e.set(qh, ql); }
      const double L = l[i] * vin, Rr = r[i] * vin;
      // Eingänge: Stereo IC2A/B invertierend (47K/47K), Mono IC3A Folger; INPUT-Potis 20K A mit Folgern IC10/IC11
      const double gi = taper(aSin, p.logm), gm = taper(aMin, p.logm);
      double xl = 0, xr = 0, xm = 0; if (s.route != 1) { xl = -L * gi; xr = -Rr * gi; } if (s.route != 0) xm = 0.5 * (L + Rr) * gm;
      double yl = 0, yr = 0;
      if (os == 1) { runHi(xl, xr, xm, yl, yr); yl = ov.delay(0, yl); yr = ov.delay(1, yr); }
      else { ov.push(0, xl); ov.push(1, xr); ov.push(2, xm);
        for (int q = 0; q < os; q++) { double a, b; runHi(ov.up(0, q), ov.up(1, q), ov.up(2, q), a, b); ov.put(0, a); ov.put(1, b); if (q == 0) { yl = ov.down(0); yr = ov.down(1); } } }
      // EQ (IC1, invertierend), MAIN VOLUME, IC2 (nicht invertierend)
      const double go = taper(aMain, p.logm) * (1 + p.out_rf / p.out_rg);
      const double ol = softLim(eq[0].step(yl) * go, p.vsat), orr = softLim(eq[1].step(yr) * go, p.vsat);
      pk[1] = std::max(pk[1], std::max(std::fabs(ol), std::fabs(orr)) / p.vsat);
      l[i] = (float)(ol / vin); r[i] = (float)(orr / vin); } }
  void takePeaks(double *o) { o[0] = pk[0]; o[1] = pk[1]; pk[0] = pk[1] = 0; }
};
// Kleinsignal-Frequenzgang eines Filterkanals (0 Mono, 1 Stereo L) ohne Modulation: Produkt der Zellen, Bezug Eingang der ersten Zelle
inline std::complex<double> response(const Parts &p, const Fw &fw, const Setting &s, int ch, double f) { Law law; law.p = p; law.fw = fw; const Route R = routeOf(s.mpole, s.spole);
  const int n = ch == 0 ? R.nm : R.nl; const double x = ch == 0 ? s.mcut : (s.link ? (s.inv ? 1 - s.mcut : s.mcut) : s.scut), q = ch == 0 ? s.mres : s.sres;
  std::complex<double> h = 1; for (int i = 0; i < n; i++) h *= Cell::resp(p, law.gain(law.cvCut(x)), law.gain(law.cvRes(q)), f, outOf(ch == 0 ? s.mtype : s.stype)); return h; }
} // namespace mfc
