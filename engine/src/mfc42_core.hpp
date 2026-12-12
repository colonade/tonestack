// Akai MFC42 Analog Filter Module: Nachbau nach dem Werksschaltplan (PC FILTER/JACK/PHASER BLK, PC OPERATION BLK, Blockschaltbild; docs/mfc42/SCHALTPLAN.md).
// Analogteil (Bauteilwerte aus dem Plan):
//  - vier gleiche Zustandsvariablen-Zellen (Summierer NJM4558 47K, SSM2164 mit 30K und Integratoren NJM2082 180 pF, Resonanz-VCA in der Bandpass-Rückführung).
//    Die Steuerspannungen kommen vom 12-Bit-DAC über Halteglieder und ändern sich nur im Takt der Firmware; dazwischen ist jede Zelle linear und zeitinvariant.
//    Deshalb wird sie je Takt exakt diskretisiert (Matrixexponential, Eingang linear zwischen den Abtastwerten) und je Abtastwert nur noch multipliziert.
//    Nicht ideal: Nacheilung der Integratorzweige (geschätzt 1 MHz, siehe Parts::lag_bw) – sie allein macht die Selbstoszillation möglich, ihr Einsatz hängt
//    deshalb von CUTOFF ab (Messplan Nr. 1) –, Ausgangsgrenze der Operationsverstärker (±9 V Speisung), auch am Hochpassknoten IC9B.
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
  double lag_bw = 1e6;                         // Nacheilung je Integratorzweig als Tiefpass 1. Ordnung (geschätzt: Verstärkungs-Bandbreite-Produkt der Operationsverstärker,
                                               // laut Datenblatt NJM4558 3 MHz, NJM2082 5 MHz; Integrator und anteilig die Summierer IC9A/B zusammen ≈ 1 MHz; die 500 kHz im SSM2164-Datenblatt gelten für 30k ∥ 10 pF im Strom-Spannungs-Wandler).
                                               // Sie bestimmt, ab welcher RESONANCE die Zelle von selbst schwingt (Messplan: Oszillationsschwelle).
  double vsat = 7.5;                           // Ausgangsgrenze NJM4558/NJM2082 an ±9 V (geschätzt)
  double noise = 15.5e-6;                      // Rauschen je Zelle, V eff in 20 kHz (SSM2164-Datenblatt: −94 dBu bei 0 dB, 30k/30k), am Eingang der Zelle eingespeist
  // Steuerspannungen (Plan): DAC7513 an 5 V, R257/R258 10k/10k → 0 … 2,5 V, 12 Bit
  double cv_max = 2.5; int dac_bits = 12;
  // Pegel/PAN/Summen: 30K/30K (Plan) → Verstärkung 1 bei 0 V
  // Phaser (Scan): IC16A Summierer R470 47K (ph_r470), Rückkopplung 22K (ph_rf16a); Hochpass IC16B C297 0,033 µ / R389 22K (ph_hr), Rückkopplung 22K (ph_hf);
  // Allpass R412 27K (ph_ra), R414 27K (ph_rb), R343 1K (ph_rg), C299 3300P; Mischung IC18A trocken 27K, nass 47K, Rückkopplung 18K
  double ph_r470 = 47e3, ph_rf16a = 22e3, ph_hc = 0.033e-6, ph_hr = 22e3, ph_hf = 22e3, ph_ra = 27e3, ph_rb = 27e3, ph_rg = 1e3, ph_c = 3300e-12, ph_rdry = 27e3, ph_rwet = 47e3, ph_rf = 18e3, ph_vt = 0.02585;
  // Distortion (Plan): R351 4,7K, R342 „10?K“ (100K am wahrscheinlichsten), C29? 47P (Wert sicher, Nummer unlesbar), C279 10 µ, R432 2,2K, D11/D13 1SS133,
  // C307 0,015 µ, R438 22K, R399 22K
  double ds_rin = 4.7e3, ds_rf = 100e3, ds_cf = 47e-12, ds_c279 = 10e-6, ds_rs = 2.2e3, ds_c = 0.015e-6, ds_rv = 22e3, ds_rout = 22e3;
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
  // Phaser: tiefste Allpass-Frequenz, Hub bei DEPTH voll (Oktaven). Geschätzt aus dem Scan (IC21A/B, R336 als 12K gelesen, DAC 0 … 2,5 V): etwa 340 Hz … 2 kHz
  double ph_f0 = 340, ph_oct = 2.6;
};

// auf 0 … 1 begrenzen (NaN → 0)
inline double clamp01(double x) { return x > 0 ? (x < 1 ? x : 1) : 0; }
inline double taper(double x, double m) { if (x <= 0) return 0; if (x >= 1) return 1; if (std::fabs(m - 0.5) < 1e-9) return x; double b = (1 - m) / m; b = b * b; return (std::pow(b, x) - 1) / (b - 1); }
// weiche Begrenzung: linear bis 80 % der Grenze, darüber glatt zur Grenze (Knie geschätzt; bestimmt die Amplitude der Selbstoszillation)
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
  // Übergang (ab 1.4): neue Koeffizienten werden über rn Abtastwerte linear angefahren (Steuerspannung glatt statt in Stufen im Takt der Firmware)
  double tPhi[25] = {}, tGa[5] = {}, tGb[5] = {}, dPhi[25] = {}, dGa[5] = {}, dGb[5] = {}; int rn = 0;
  // Anzeige (ab 1.5): größter Betrag an den begrenzten Knoten im letzten Schritt, vor der Begrenzung (Hochpassknoten IC9B, Notch-Ausgang IC9A)
  double drv = 0;
  // n ≤ 1: sofort; sonst über n Abtastwerte vom augenblicklichen Stand zum neuen
  void design(const Parts &p, double g_, double gq_, double T_, int n = 0) {
    if (g_ == g && gq_ == gq && T_ == T) return; g = g_; gq = gq_; T = T_; rs = p.rs; L = p.vsat; coef(p, tPhi, tGa, tGb);
    if (n <= 1) { rn = 0; std::copy(tPhi, tPhi + 25, Phi); std::copy(tGa, tGa + 5, Ga); std::copy(tGb, tGb + 5, Gb); return; }
    rn = n; for (int i = 0; i < 25; i++) dPhi[i] = (tPhi[i] - Phi[i]) / n; for (int i = 0; i < 5; i++) { dGa[i] = (tGa[i] - Ga[i]) / n; dGb[i] = (tGb[i] - Gb[i]) / n; } }
  // exakte Diskretisierung bei g, gq, T
  void coef(const Parts &p, double *Phi, double *Ga, double *Gb) const {
    double M[25], b[5]; model(p, g, gq, M, b);
    M7 A; A.n = 7; for (int i = 0; i < 5; i++) { for (int j = 0; j < 5; j++) A(i, j) = M[i * 5 + j] * T; A(i, 5) = b[i] * T; } A(5, 6) = 1;   // Eingang linear: du/dt = w (w·T = u1 − u0)
    // Ähnlichkeitsskalierung D = diag(1, 1, R, R, R, 1, 1) (Ströme als J·R): kleinere Norm, weniger Quadrierungen; zurück mit E = D⁻¹·expm(D·A·D⁻¹)·D
    double D[7] = {1, 1, p.rv, p.rv, p.rv, 1, 1}; for (int i = 0; i < 7; i++) for (int j = 0; j < 7; j++) A(i, j) *= D[i] / D[j];
    M7 E = expm(A); for (int i = 0; i < 7; i++) for (int j = 0; j < 7; j++) E(i, j) *= D[j] / D[i];
    for (int i = 0; i < 5; i++) { for (int j = 0; j < 5; j++) Phi[i * 5 + j] = E(i, j); Gb[i] = E(i, 6); Ga[i] = E(i, 5) - E(i, 6); } }
  void reset() { for (auto &x : s) x = 0; up = 0; }
  // ein Abtastwert: Eingang u (V); Ausgänge HP, BP, LP, Notch (V)
  inline void step(double u, double *o) { double n[5];
    if (rn > 0) { if (--rn == 0) { std::copy(tPhi, tPhi + 25, Phi); std::copy(tGa, tGa + 5, Ga); std::copy(tGb, tGb + 5, Gb); }
      else { for (int i = 0; i < 25; i++) Phi[i] += dPhi[i]; for (int i = 0; i < 5; i++) { Ga[i] += dGa[i]; Gb[i] += dGb[i]; } } }
    // Hochpassknoten IC9B begrenzt (wie sein Ausgang): was über die Grenze ginge, wird am Eingang abgezogen – nur der Integrator J1 sieht u
    { const double hp = u - rs * s[4] - s[1]; drv = std::fabs(hp); u += softLim(hp, L) - hp; }
    for (int i = 0; i < 5; i++) { const double *r = Phi + i * 5; n[i] = r[0] * s[0] + r[1] * s[1] + r[2] * s[2] + r[3] * s[3] + r[4] * s[4] + Ga[i] * up + Gb[i] * u; }
    up = u; n[0] = softLim(n[0], L); n[1] = softLim(n[1], L); for (int i = 0; i < 5; i++) s[i] = n[i];
    // Notch am Ausgang IC9A (invertiert)
    const double hp = u - rs * s[4] - s[1]; o[0] = softLim(hp, L); o[1] = s[0]; o[2] = s[1]; o[3] = -softLim(hp + s[1], L);
    drv = std::max(drv, std::max(std::fabs(s[0]), std::max(std::fabs(s[1]), std::fabs(hp + s[1])))); }
  // schwingt die Zelle von selbst? Charakteristische Gleichung s²(1+sτ)² + k·ω·s + ω² = 0 mit ω = g/(R·C), k = Rs·gq/R; Hurwitz: instabil, wenn
  // k·ω·τ ≥ 2 oder 2k ≤ τ·ω·(k² + 4)
  static bool unstable(const Parts &p, double g, double gq) { const double w = g / (p.rv * p.ci), tau = 1 / (2 * PI * p.lag_bw), k = p.rs * gq / p.rv;
    return k * w * tau >= 2 || 2 * k <= tau * w * (k * k + 4); }
  // Polfrequenz (Hz) der Zelle ohne Nacheilung: dort liegt die Resonanzspitze bzw. die Kerbe
  static double poleHz(const Parts &p, double g) { return g / (2 * PI * p.rv * p.ci); }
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
// Aufbau laut Scan (Seite 1 oben, ab 1.3; vorher falsch abgeschrieben):
//  - IC16A Summierer: (+) über C170 vom Blockeingang u (Ausgang IC14), (−) über R470 47K vom Ausgang IC16B, Rückkopplung 22K ∥ 47P:
//    X1 = (1 + 22/47)·u − (22/47)·U16B.
//  - IC16B invertierender Hochpass (C297 0,033 µ + R389 22K, Rückkopplung 22K ∥ 47P, 219 Hz) vom Emitter TR7, also vom Phaser-Ausgang:
//    eine feste Mitkopplung über die Allpasskette (Schleifenverstärkung höchstens 22/47).
//  - vier OTA-Allpässe (LM13700, 27K/1K/27K, 3300 pF, tanh), Darlington-Puffer, TR7 Emitterfolger (Nassweg, nicht invertierend).
//  - IC18A: −(18K/27K · X1 + 18K/47K · nass); trocken ab X1 (hinter C172), nicht vom Blockeingang.
// Die Schleife hat keine Verzögerung: je Abtastwert die Kette einmal mit einem Schätzwert für X1 rechnen, ihre Ableitung dW/dX1 mitführen,
// X1 aus der linearisierten Schleifengleichung bestimmen und die Zustände der Allpässe linear nachführen (Fehler zweiter Ordnung).
// Koppelkondensatoren (10 µF) vernachlässigt. PHASER aus: Analogschalter IC48 (BU4053) gibt den Blockeingang weiter (siehe Unit::runHi).
struct Phaser {
  // drv (ab 1.5, Anzeige): im letzten Schritt größter Ausgangsstrom eines OTA als Anteil von Iabc (1 = ganz übersteuert) bzw. Spannung an X1 und den
  // Puffern vor der Begrenzung als Anteil der Grenze
  double drv = 0;
  double T = 0; Parts p; double hpS = 0, hpX = 0, q[4] = {}, F[4] = {}, wPrev = 0; double iabc = 1e-5, iabcR = 1, kx = 1.0 / 29, ky = 1.0 / 29, a = 0; int iabcN = 0;
  // V− = kx·X + ky·Y (Teiler R412 von X, R414 von Y, R343 nach Masse; bei R412 = R414 = 27K: (X + Y)/29)
  void init(const Parts &p_, double T_) { p = p_; T = T_; const double den = 1 / p.ph_ra + 1 / p.ph_rb + 1 / p.ph_rg; kx = 1 / p.ph_ra / den; ky = 1 / p.ph_rb / den;
    a = 1 / (2 * p.ph_vt); iabcN = 0; reset(); }
  void reset() { hpS = hpX = wPrev = 0; for (int i = 0; i < 4; i++) q[i] = F[i] = 0; }
  // Allpass-Frequenz → Steuerstrom (Kleinsignal: f = gm·ky / (2π C), gm = Iabc / (2 VT)); vorverzerrt, damit die Trapezregel die Frequenz trifft.
  // Über n Abtastwerte geometrisch zum neuen Wert gleiten (die Steuerspannung kommt über ein RC-Glied, nicht als Treppe).
  void setFreq(double f, int n = 0) { const double fa = std::tan(PI * std::min(f * T, 0.45)) / (PI * T), t = fa * 2 * PI * p.ph_c / (a * ky);
    if (n <= 1 || !(iabc > 0)) { iabc = t; iabcN = 0; } else { iabcR = std::pow(t / iabc, 1.0 / n); iabcN = n; } }
  static double dLim(double v, double L) { const double k = 0.8 * L, x = std::fabs(v); if (x <= k) return 1; const double r = L - k, c = 1 / std::cosh((x - k) / r); return c * c; }
  inline double step(double u) {
    if (iabcN > 0) { iabc *= iabcR; iabcN--; }
    // IC16B (Eingang = Phaser-Ausgang w): affin in w, i = A1·w + B1; U16B = −Rf·i
    const double R = p.ph_hr, gC = 2 * p.ph_hc / T, ieq = gC * hpX + hpS, A1 = gC / (1 + R * gC), B1 = -ieq / (1 + R * gC);
    const double g1 = 1 + p.ph_rf16a / p.ph_r470, g2 = p.ph_rf16a / p.ph_r470, c = g1 * u + g2 * p.ph_hf * B1, K = g2 * p.ph_hf * A1;
    // Schätzwert mit dem letzten Ausgang, Kette rechnen (Newton je Stufe) und Ableitungen merken
    const double Xg = softLim(c + K * wPrev, p.vsat), h = T / (2 * p.ph_c), kxy = kx + ky;
    double X[4], qq[4], Y[4], dq[4], w = Xg, G = 1;
    // Startwert je Stufe explizit vorhergesagt (q + 2h·F), dann Newton
    double TH[4];
    for (int st = 0; st < 4; st++) { X[st] = w; double z = q[st] + 2 * h * F[st], th = 0;
      for (int it = 0; it < 8; it++) { th = std::tanh(a * (kxy * X[st] - ky * z)); const double r = z - q[st] - h * (iabc * th + F[st]), d = 1 + h * iabc * a * ky * (1 - th * th), dz = r / d; z -= dz;
        if (std::fabs(dz) < 1e-10) break; }
      TH[st] = th; const double sc = 1 - th * th; dq[st] = h * iabc * a * kxy * sc / (1 + h * iabc * a * ky * sc); qq[st] = z; const double yr = X[st] - z; Y[st] = softLim(yr, p.vsat);
      G *= (1 - dq[st]) * dLim(yr, p.vsat); w = Y[st]; }
    // Schleife: X1 = c + K·(w(Xg) + G·(X1 − Xg))
    const double X1r = (c + K * (w - G * Xg)) / (1 - K * G), X1 = softLim(X1r, p.vsat); double dX = X1 - Xg; double dv = std::fabs(X1r) / p.vsat;
    for (int st = 0; st < 4; st++) { const double xn = X[st] + dX, zn = qq[st] + dq[st] * dX, yn = softLim(xn - zn, p.vsat); dX = yn - Y[st]; dv = std::max(dv, std::fabs(xn - zn) / p.vsat);
      // tanh linear nachgeführt (Fehler zweiter Ordnung, spart vier tanh je Abtastwert)
      q[st] = zn; F[st] = iabc * (TH[st] + (1 - TH[st] * TH[st]) * a * (kxy * (xn - X[st]) - ky * (zn - qq[st]))); Y[st] = yn; dv = std::max(dv, std::fabs(F[st]) / iabc); }
    drv = dv; w = Y[3]; wPrev = w;
    // IC16B-Zustand mit dem endgültigen Ausgang
    { const double vc = (w + R * ieq) / (1 + R * gC); hpS = gC * vc - ieq; hpX = vc; }
    // gegen Denormale (WebAssembly rechnet sie langsam): winzige Zustände auf 0
    auto fl = [](double &v) { if (std::fabs(v) < 1e-25) v = 0; }; fl(hpX); fl(hpS); fl(wPrev); for (int st = 0; st < 4; st++) { fl(q[st]); fl(F[st]); }
    // IC18A: −(Rf/R420·X1 + Rf/R392·nass)
    return -(p.ph_rf / p.ph_rdry * X1 + p.ph_rf / p.ph_rwet * w); }
};

// ---------- Distortion (ein Kanal), ohne VCA ----------
// IC19: −Rf/Rin mit Rf ∥ Cf (Pol 34 kHz), Ausgang begrenzt; C279 10 µ in Reihe mit R432 2,2K (Trapez: Begleitquelle, verschiebt bei Gleichanteil die Dioden);
// Knoten d: (v19 − vC279 − d)/Rs = Idiode(d) + C307·dd/dt + d/R438 (R438 endet an der virtuellen Masse des VCA). Ergebnis: Strom in den VCA, d/R438.
// C307 nach Rückwärts-Euler (die Trapezregel ließe den Knoten nach Flanken zwischen zwei Werten springen).
struct Dist {
  double T = 0; Parts p; double y19 = 0, xin = 0, d = 0, vc = 0, ic = 0;
  void init(const Parts &p_, double T_) { p = p_; T = T_; reset(); }
  void reset() { y19 = xin = d = vc = ic = 0; }
  inline double step(double x) {
    const double G = -p.ds_rf / p.ds_rin, al = T / (2 * p.ds_rf * p.ds_cf);
    const double y = softLim((y19 * (1 - al) + al * G * (x + xin)) / (1 + al), p.vsat); xin = x; y19 = y;
    // C279 in Reihe: i = (y − vc − h·ic − d)/(Rs + h), h = T/(2C)
    const double hc = T / (2 * p.ds_c279), src = y - vc - hc * ic, Rs = p.ds_rs + hc;
    const double gC = p.ds_c / T, ieq = gC * d, nvt = p.ds_n * 0.02585;
    // Startwert: linearer Knoten (Dioden gesperrt), auf den Bereich begrenzt, in dem sie leiten; dann Newton (konvergiert so in wenigen Schritten)
    double v = (src / Rs + ieq) / (1 / Rs + 1 / p.ds_rv + gC); v = std::max(-0.75, std::min(0.75, v));
    for (int it = 0; it < 30; it++) { const double e = std::exp(std::min(60.0, std::fabs(v) / nvt)); const double Id = p.ds_is * (e - 1) * (v < 0 ? -1 : 1), dId = p.ds_is * e / nvt;
      const double r = (src - v) / Rs - v / p.ds_rv - Id - (gC * v - ieq), dr = -1 / Rs - 1 / p.ds_rv - dId - gC;
      double dv = r / dr; dv = std::max(-0.1, std::min(0.1, dv)); v -= dv; if (std::fabs(dv) < 1e-10) break; }
    if (!std::isfinite(v)) { reset(); return 0; }
    const double i = (src - v) / Rs; vc += hc * (i + ic); ic = i; d = v;
    // gegen Denormale (WebAssembly)
    if (std::fabs(d) < 1e-25) d = 0; if (std::fabs(ic) < 1e-30) ic = 0; if (std::fabs(vc) < 1e-25) vc = 0; if (std::fabs(y19) < 1e-25) y19 = 0;
    return v / p.ds_rv; }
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
// Filtertyp: 0 LP, 1 HP, 2 BP, 3 Notch (am Gerät CC78/79: LP = 0, Notch = 1, HP = 2, BP = 3; das Plugin hat keine MIDI-Zuordnung).
// mode: 0 aus, 1 LFO, 2 ENVELOPE (zyklisch). WAVE: 0 Dreieck, 1 Rechteck, 2 Sägezahn, 3 Zufall (am Gerät CC83: Dreieck 0, Säge 1, Rechteck 2, Zufall 3). dest: 0 Mono-, 1 Stereo-Kanal.
// clk: 0 RATE (frei), 1 Tempo (TAP/BEAT), 2 Host. BEAT: 0 Brevis, 1 Ganze, 2 Halbe, 3 Viertel, 4 Achtel, 5 Sechzehntel; trip: Triole.
// route: 0 Stereo-Kanal, 1 Mono-Kanal (L+R)/2, 2 beide.
struct Setting {
  double minp = 1, mcut = 0.6, mres = 0.2, mlev = 1, pan = 0.5, sinp = 1, scut = 0.6, sres = 0.2, slev = 1;
  int mpole = 1, spole = 1, mtype = 0, stype = 0; bool link = false, inv = false;
  int mode = 0, wave = 0, dest = 1; bool tcut = true, tres = false; double depth = 0.75, rate = 0.5, lrph = 0, a = 0.2, d = 0.4, s = 0.5, r = 0.4;
  int clk = 1; double tempo = 120; int beat = 3; bool trip = false, trig = false;
  bool phon = false, dison = false; double phspd = 0.4, phdep = 0.6, disout = 0.6, hi = 0.5, lo = 0.5, main = 0.6;
  int route = 0;
  // Überabtastung: 0 zweifach, 1 vierfach (Plugin-Regler „Quality“)
  int qual = 0;
};
inline double beatLen(int b, bool trip) { static const double L[6] = {8, 4, 2, 1, 0.5, 0.25}; return L[std::max(0, std::min(5, b))] * (trip ? 2.0 / 3 : 1.0); }   // in Viertelnoten
// Zellen je Kanal (Index 0 … 3 = VCF1 … VCF4): Mono 2 Pole VCF1, 4 Pole VCF1–2, 8 Pole VCF1–4 (Stereo dann aus); Stereo 2 Pole L VCF3, R VCF4,
// 4 Pole L VCF3–1, R VCF4–2 (Mono dann aus). Mono 8 Pole und Stereo 4 Pole schließen sich aus (Vintage Synth Explorer; die Anleitung sagt dazu nichts);
// die zuletzt gewählte Taste gilt (Plugin).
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
  // Überabtastung umschaltbar (Quality): je Faktor ein eigenes Os, beim Start angelegt; Umschalten mit kurzem Aus- und Einblenden (je 2 ms)
  Parts p; Fw fw; Law law; double fsB = 48000, fs = 96000; int os = 2, osMax = 4; Setting tgt; Os ovs[3]; Os *ovp = &ovs[1]; Cell cell[4]; Phaser ph[2]; Dist ds[2]; Eq eq[2];
  double fadeG = 1, adn = 1e-15; int osWant = 2;
  int osFor(int qual) const { int o = qual ? 4 : 2; while (o > 1 && fsB * o > 200000) o /= 2; return o; }
  static int osIdx(int o) { return o == 4 ? 2 : o == 2 ? 1 : 0; }
  double vin = 6.93;                           // 0 dBFS = vin Volt Spitze an den Buchsen (+16 dBu, geschätzt)
  static constexpr int LAT = Os::LAT;
  // Firmware-Zustand
  long tickN = 1, tickCnt = 0; double lfoPh = 0, phPh = 0, env = 0; int envSt = 0, modeOld = 0; bool trigOld = false;
  uint32_t seed = 0x1234567u; double hostTempo = 0, hostBeat = 0, hostT = 0, hostLast = 0; bool hostPlay = false, hostOK = false; double tempoNow = 120, modNow = 0;
  double gCell[4] = {1, 1, 1, 1}, qCell[4] = {1, 1, 1, 1}, gMono = 1, gPanL = 0.7071, gPanR = 0.7071, gSt = 1, gDis = 1;
  double aMin = 1, aSin = 1, aMain = 0.5, eqHi = 0.5, eqLo = 0.5; int eqCnt = 0;
  // Spitzen: 0 Eingangsstufen, Filterzellen und Summen (Anteil der Grenze), 1 Ausgang (Anteil der Grenze), 2 Phaser (ab 1.5: OTA-Strom als Anteil von Iabc,
  // X1 und Puffer als Anteil der Grenze; 1 = übersteuert)
  double pk[3] = {};
  // eine benutzte Zelle schwingt von selbst (Cell::unstable); das Plugin schläft dann nicht ein, auch wenn das Anschwingen sehr langsam ist
  bool osc = false;
  // Zellen, die im letzten Takt benutzt waren
  bool usePrev[4] = {};
  // Überblendung PHASER, DISTORTION (0 aus … 1 an)
  double phMix = 0, dsMix = 0;
  bool ready = false, fixedOs = false;
  uint32_t rnd32() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
  double urand() { return (rnd32() >> 8) * (1.0 / 16777216.0); }
  double gauss() { return (urand() + urand() + urand() + urand() - 2) * 1.7320508; }
  // os_ > 0: feste Überabtastung (Prüfprogramme); os_ = 0: nach s.qual
  void init(double fs_, int os_, const Parts &pv, const Setting &s) { fsB = fs_; tgt = s; os = os_ == 0 ? osFor(s.qual) : (os_ == 2 || os_ == 4 ? os_ : 1); while (os > 1 && fsB * os > 200000) os /= 2;
    fixedOs = os_ != 0; osWant = os; fadeG = 1; fs = fsB * os; p = pv; law.p = p; law.fw = fw;
    for (int o : {1, 2, 4}) if (o == 1 || fsB * o <= 200000) ovs[osIdx(o)].init(o); ovp = &ovs[osIdx(os)];
    for (auto &c : cell) { c.g = -1; c.reset(); } for (int k = 0; k < 2; k++) { ph[k].init(p, 1 / fs); ds[k].init(p, 1 / fs); eq[k].init(p, fs); }
    tickN = std::max(1L, (long)std::lround(fw.tick * fsB)); tickCnt = 0; envSt = 0; env = 0; lfoPh = phPh = 0; seed = 0x1234567u; hostLast = 0; modeOld = s.mode; trigOld = s.trig; snap(); ready = true; }
  void setTarget(const Setting &s) { tgt = s; }
  // Regler sofort am Ziel; EQ auf dem Raster von process() (sonst baute process() den EQ gleich noch einmal auf)
  void snap() { phMix = tgt.phon; dsMix = tgt.dison; aMin = tgt.minp; aSin = tgt.sinp; aMain = tgt.main; eqHi = tgt.hi; eqLo = tgt.lo; for (auto &e : eq) e.set(eqRound(eqHi), eqRound(eqLo)); firm(0); }
  static double eqRound(double x) { return std::round(x * 1000) / 1000; }
  // Zustände leeren ohne neuen Speicher (Audio-Thread); Rauschgenerator auf den Anfang (wiederholbar)
  void reset() { for (auto &c : cell) c.reset(); for (int k = 0; k < 2; k++) { ph[k].reset(); ds[k].reset(); eq[k].reset(); } for (auto &o : ovs) o.clear(); seed = 0x1234567u; lfoPh = phPh = 0; env = 0; envSt = 0; phMix = tgt.phon; dsMix = tgt.dison; }
  // Takt des Hosts am Blockanfang (Tempo, Songposition in Viertelnoten, läuft); process() setzt hostT auf die Zeit des Abtastwerts seit dem Blockanfang
  void transport(bool ok, double tempo, double beat, bool play) { hostOK = ok; hostTempo = tempo; hostBeat = beat; hostPlay = play; hostT = 0; }
  // Songposition um n Abtastwerte weiterschieben (Plugin: der Block wird an Parameterereignissen geteilt)
  void hostAdvance(int n) { if (hostOK && hostPlay && hostTempo > 0) hostBeat += n / fsB * hostTempo / 60; }
  // ohne Audio n Abtastwerte Zeit vergehen lassen (Plugin schläft): LFO, Hüllkurve und Phaser-LFO laufen weiter
  void idle(int n) { for (int i = 0; i < n; i++) if (++tickCnt >= tickN) { tickCnt = 0; hostT = i / fsB; firm((double)tickN / fsB); } hostAdvance(n); }
  // TRIGGER kurz gedrückt (auch kürzer als ein Block oder ein Takt der Firmware): Hüllkurve neu starten
  void trigger() { envSt = 1; env = 0; }
  // Phase für die TAP-Leuchte: Viertelnoten bei Takt nach Tempo oder Host, sonst der LFO-Umlauf (0 … 1)
  double beatPhase() const { const double x = tgt.clk == 0 ? lfoPh : lfoPh * beatLen(tgt.beat, tgt.trip); return x - std::floor(x); }
  double clockHz() const { const Setting &s = tgt; if (s.clk == 0) return fw.rate_lo * std::pow(fw.rate_hi / fw.rate_lo, clamp01(s.rate)); return tempoNow / 60 / beatLen(s.beat, s.trip); }
  // Zufall je LFO-Umlauf: aus der Nummer des Umlaufs (wiederholbar, bei Host-Takt an die Songposition gebunden; L-R PHASE verschiebt ihn wie die anderen Wellen)
  static double hashU(double k) { uint64_t z = (uint64_t)(int64_t)k * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull; z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; z ^= z >> 31;
    return (z >> 11) * (1.0 / 9007199254740992.0); }
  static double wave(double ph, int w) { const double k = std::floor(ph); ph -= k; switch (w) { case 0: return ph < 0.5 ? 2 * ph : 2 - 2 * ph; case 1: return ph < 0.5 ? 1 : 0; case 2: return ph; default: return hashU(k); } }
  // Firmware-Takt (dt Sekunden seit dem letzten): LFO/Hüllkurve weiterrechnen, Steuerspannungen setzen
  void firm(double dt) { const Setting &s = tgt;
    // Tempo: Host (auf 30 … 300 BPM begrenzt wie am Gerät; fällt der Takt weg, gilt das zuletzt empfangene Tempo), sonst TEMPO
    if (hostOK && hostTempo > 0) hostLast = std::max(30.0, std::min(300.0, hostTempo));
    tempoNow = s.clk == 2 && hostLast > 0 ? hostLast : s.tempo;
    // LFO-Phase: frei, nach Tempo, oder bei laufendem Host an der Songposition ausgerichtet (Viertel)
    const double old = lfoPh;
    if (s.clk == 2 && hostOK && hostPlay && hostTempo > 0) { lfoPh = (hostBeat + hostT * hostTempo / 60) / beatLen(s.beat, s.trip); } else lfoPh += clockHz() * dt;
    if (lfoPh > 1e6) lfoPh -= std::floor(lfoPh);
    const bool wrap = dt > 0 && std::floor(lfoPh) != std::floor(old);
    // Hüllkurve (ADSR): Auslösen durch TRIGGER oder (ENVELOPE) jeden Takt. TRIGGER ist ein Tor: gehalten → Sustain, losgelassen → Release, auch mitten
    // im Attack oder Decay (Anleitung). ENVELOPE (zyklisch) läuft Attack und Decay ganz durch, Sustain 0.
    // Beim Umschalten auf LFO wird die Hüllkurve geleert (sonst spränge die Modulation beim Zurückschalten auf einen alten Stand).
    if (s.mode != modeOld) { if (s.mode == 1) { env = 0; envSt = 0; } modeOld = s.mode; }
    // Neustart bei null („resets the previous one“, Anleitung)
    if (s.trig && !trigOld) { envSt = 1; env = 0; } trigOld = s.trig;
    if (s.mode == 2 && wrap) { envSt = 1; env = 0; }
    const bool hold = s.trig, cyc = s.mode == 2;
    if (dt > 0) { const double ta = law.tOf(s.a), td = law.tOf(s.d), tr = law.tOf(s.r), sl = cyc ? 0.0 : clamp01(s.s);
      // Zeiten: Attack linear in ta; Decay und Release erreichen ihr Ziel bis auf 0,1 % bzw. 0,01 % in td bzw. tr (die angezeigten Zeiten sind Dauern)
      if (!cyc && !hold && (envSt == 1 || envSt == 2)) envSt = 4;
      switch (envSt) {
        case 1: env += dt / ta; if (env >= 1) { env = 1; envSt = 2; } break;
        case 2: env = sl + (env - sl) * std::exp(-dt * 6.9078 / td); if (std::fabs(env - sl) < 1e-3) { env = sl; envSt = hold ? 3 : 4; } break;
        case 3: if (!hold) envSt = 4; else env += (sl - env) * (1 - std::exp(-dt / 0.01)); break;
        case 4: env *= std::exp(-dt * 9.2103 / tr); if (env < 1e-4) { env = 0; envSt = 0; } break;
        default: break; } }
    // Modulation 0 … 1; L-R PHASE versetzt den LFO des rechten Stereo-Zweigs um bis zu 180°
    double modL = 0, modR = 0;
    if (s.mode == 1) { modL = wave(lfoPh, s.wave); modR = wave(lfoPh + 0.5 * clamp01(s.lrph), s.wave); }
    else { modL = modR = env; }
    modNow = modL;
    // DEPTH 0 … 127 mit 64 = keine Modulation (−64 … +63 auf −1 … +1)
    const double dd = clamp01(s.depth) * 127, depth = dd >= 64 ? (dd - 64) / 63 : (dd - 64) / 64;
    double mc = s.mcut, mr = s.mres, scl = s.link ? (s.inv ? 1 - s.mcut : s.mcut) : s.scut, scr = scl, srl = s.sres, srr = s.sres;
    if (s.dest == 0) { if (s.tcut) mc += depth * modL; if (s.tres) mr += depth * modL; }
    else { if (s.tcut) { scl += depth * modL; scr += depth * modR; } if (s.tres) { srl += depth * modL; srr += depth * modR; } }
    // LINK folgt der modulierten Mono-Eckfrequenz
    if (s.dest == 0 && s.link && s.tcut) { scl = scr = s.inv ? 1 - clamp01(mc) : clamp01(mc); }
    const Route R = routeOf(s.mpole, s.spole);
    for (int i = 0; i < 4; i++) { gCell[i] = 1; qCell[i] = 1; }
    for (int i = 0; i < R.nm; i++) { gCell[R.m[i]] = law.gain(law.cvCut(mc)); qCell[R.m[i]] = law.gain(law.cvRes(mr)); }
    for (int i = 0; i < R.nl; i++) { gCell[R.l[i]] = law.gain(law.cvCut(scl)); qCell[R.l[i]] = law.gain(law.cvRes(srl)); }
    for (int i = 0; i < R.nr; i++) { gCell[R.rr[i]] = law.gain(law.cvCut(scr)); qCell[R.rr[i]] = law.gain(law.cvRes(srr)); }
    // benutzte Zellen gleiten über einen Takt zu den neuen Koeffizienten (ab 1.4); eben eingeschaltete und alle beim Start oder Umschalten sofort
    bool use[4] = {}; for (int i = 0; i < R.nm; i++) use[R.m[i]] = true; for (int i = 0; i < R.nl; i++) use[R.l[i]] = true; for (int i = 0; i < R.nr; i++) use[R.rr[i]] = true;
    for (int i = 0; i < 4; i++) { cell[i].design(p, gCell[i], qCell[i], 1 / fs, dt > 0 && use[i] && usePrev[i] ? (int)(tickN * os) : 0); usePrev[i] = use[i]; }
    { bool o = false; for (int i = 0; i < R.nm; i++) o |= Cell::unstable(p, gCell[R.m[i]], qCell[R.m[i]]); for (int i = 0; i < R.nl; i++) o |= Cell::unstable(p, gCell[R.l[i]], qCell[R.l[i]]);
      for (int i = 0; i < R.nr; i++) o |= Cell::unstable(p, gCell[R.rr[i]], qCell[R.rr[i]]); osc = o; }
    // Pegel (Verstärkung = Weg², geschätzt), PAN gleiche Leistung
    // PAN 0 … 127 mit 64 = Mitte
    const double pv = clamp01(s.pan) * 127, pp = pv >= 64 ? 0.5 + 0.5 * (pv - 64) / 63 : 0.5 * pv / 64;
    gMono = law.gain(law.cvLev(s.mlev * s.mlev));
    gPanL = law.gain(law.cvLev(std::cos(pp * PI / 2))); gPanR = law.gain(law.cvLev(std::sin(pp * PI / 2)));
    gSt = law.gain(law.cvLev(s.slev * s.slev)); gDis = law.gain(law.cvLev(s.disout * s.disout));
    // Phaser-LFO (Dreieck, geschätzt)
    phPh += dt * fw.ph_lo * std::pow(fw.ph_hi / fw.ph_lo, clamp01(s.phspd)); phPh -= std::floor(phPh);
    { const double tri = phPh < 0.5 ? 2 * phPh : 2 - 2 * phPh, f = fw.ph_f0 * std::pow(2.0, fw.ph_oct * clamp01(s.phdep) * tri); for (auto &q : ph) q.setFreq(f, dt > 0 ? (int)(tickN * os) : 0); } }
  // ein Abtastwert der hohen Rate: Eingänge (V) Stereo L, R (nach IC2, invertiert) und Mono; Ausgänge vor dem EQ (V)
  inline void runHi(double xl, double xr, double xm, double &yl, double &yr) { const Setting &s = tgt; const Route R = routeOf(s.mpole, s.spole); double o[4];
    const double nz = p.noise * std::sqrt(fs / 2 / 20000); const int km = outOf(s.mtype), ks = outOf(s.stype);
    double m = xm; for (int i = 0; i < R.nm; i++) { cell[R.m[i]].step(m + nz * gauss(), o); m = o[km]; }
    double l = xl, r = xr; for (int i = 0; i < R.nl; i++) { cell[R.l[i]].step(l + nz * gauss(), o); l = o[ks]; }
    for (int i = 0; i < R.nr; i++) { cell[R.rr[i]].step(r + nz * gauss(), o); r = o[ks]; }
    // Aussteuerung nur der benutzten Zellen (eine abgeschaltete behält ihren letzten Zustand)
    // ab 1.5 mit Hochpassknoten und Notch-Ausgang vor der Begrenzung (vorher nur die Integratoren: eine Übersteuerung am Hochpassknoten blieb unsichtbar)
    auto pkc = [&](int i) { pk[0] = std::max(pk[0], cell[i].drv / p.vsat); };
    for (int i = 0; i < R.nm; i++) pkc(R.m[i]); for (int i = 0; i < R.nl; i++) pkc(R.l[i]); for (int i = 0; i < R.nr; i++) pkc(R.rr[i]);
    // Mono: IC34A → IC13B (invertierend), IC34B/C → IC14A/B (invertierend); Stereo: IC35A/B → IC14A/B (invertierend)
    const double mm0 = m * gMono, mm = -softLim(mm0, p.vsat), sl0 = mm * gPanL + l * gSt, sr0 = mm * gPanR + r * gSt;
    // Aussteuerung auch der Summen IC13B/IC14 (gehören zur Anzeige „filter cells + mix“)
    pk[0] = std::max(pk[0], std::max(std::fabs(mm0), std::max(std::fabs(sl0), std::fabs(sr0))) / p.vsat);
    double sl = -softLim(sl0, p.vsat), sr = -softLim(sr0, p.vsat);
    // PHASER: Analogschalter IC48 (BU4053, Teil Z) zwischen Blockeingang (aus) und IC18A (an, invertiert, im breiten Band etwa +9 dB lauter);
    // DISTORTION ebenso über IC46. Am Gerät schalten beide hart und der Phaser läuft immer mit. Hier wird über 5 ms übergeblendet und der Phaser
    // nur gerechnet, solange er an ist (spart Rechenzeit); ganz aus: Zustände geleert, damit beim Wiedereinschalten nichts Altes nachklingt.
    const double xst = 1 / (0.005 * fs);
    if (s.phon || phMix > 0) { phMix = s.phon ? std::min(1.0, phMix + xst) : std::max(0.0, phMix - xst);
      const double a = softLim(ph[0].step(sl), p.vsat), b = softLim(ph[1].step(sr), p.vsat); sl += (a - sl) * phMix; sr += (b - sr) * phMix;
      pk[2] = std::max(pk[2], std::max(ph[0].drv, ph[1].drv));
      if (phMix == 0) { ph[0].reset(); ph[1].reset(); } }
    // DISTORTION: Stufe, VCA (OUTPUT), IC20 (22K, invertierend); aus: Durchgang über IC20 (Verstärkung −1; Umschalter IC46 BU4053, Weg aus dem Scan, Lesung unsicher)
    double dl = -sl, dr = -sr;
    if (s.dison || dsMix > 0) { dsMix = s.dison ? std::min(1.0, dsMix + xst) : std::max(0.0, dsMix - xst);
      const double a = -softLim(ds[0].step(sl) * gDis * p.ds_rout, p.vsat), b = -softLim(ds[1].step(sr) * gDis * p.ds_rout, p.vsat); dl += (a - dl) * dsMix; dr += (b - dr) * dsMix;
      if (dsMix == 0) { ds[0].reset(); ds[1].reset(); } }
    // EQ IC1 (invertierend, Baxandall) mit der hohen Rate (weniger Frequenzverzerrung als mit der Grundrate), Ausgang begrenzt
    const double el = eq[0].step(dl), er = eq[1].step(dr);
    pk[1] = std::max(pk[1], std::max(std::fabs(el), std::fabs(er)) / p.vsat);
    yl = softLim(el, p.vsat); yr = softLim(er, p.vsat); }
  // Block: l, r (±1 = vin Volt Spitze) werden überschrieben
  // Überabtastung wechseln (im Audio-Thread; das neue Os ist schon angelegt, nur der EQ wird für die neue Rate neu aufgebaut)
  void switchOs(int o) { os = o; fs = fsB * os; ovp = &ovs[osIdx(os)]; ovp->clear(); for (int k = 0; k < 2; k++) { ph[k].T = 1 / fs; ds[k].T = 1 / fs; eq[k].fs = fs; eq[k].hi = -1; eq[k].set(eqRound(eqHi), eqRound(eqLo)); }
    for (int i = 0; i < 4; i++) cell[i].design(p, gCell[i], qCell[i], 1 / fs); firm(0); }
  // Block: l, r (±1 = vin Volt Spitze) werden überschrieben
  void process(float *l, float *r, int n) { if (!ready) { for (int i = 0; i < n; i++) l[i] = r[i] = 0; return; } const Setting &s = tgt;
    const double ka = 1 - std::exp(-1.0 / (0.015 * fsB)), dt = (double)tickN / fsB, fst = 1 / (0.002 * fsB);
    if (!fixedOs) osWant = osFor(s.qual);
    for (int i = 0; i < n; i++) {
      // Firmware-Takt; hostT: Songposition genau an diesem Abtastwert (sonst bis zu einem Takt Versatz je Block)
      if (++tickCnt >= tickN) { tickCnt = 0; hostT = i / fsB; firm(dt); }
      // Wechsel der Überabtastung: ausblenden, umschalten, einblenden
      if (osWant != os) { fadeG -= fst; if (fadeG <= 0) { fadeG = 0; switchOs(osWant); } } else if (fadeG < 1) fadeG = std::min(1.0, fadeG + fst);
      aMin += (s.minp - aMin) * ka; aSin += (s.sinp - aSin) * ka; aMain += (s.main - aMain) * ka; eqHi += (s.hi - eqHi) * ka; eqLo += (s.lo - eqLo) * ka;
      if (++eqCnt >= 64) { eqCnt = 0; const double qh = eqRound(eqHi), ql = eqRound(eqLo); for (auto &e : eq) e.set(qh, ql); }
      // nicht endliche Eingangswerte (Fehler im Host) als Stille, sonst blieben sie für immer in den Zuständen
      const double L = std::isfinite(l[i]) ? l[i] * vin : 0, Rr = std::isfinite(r[i]) ? r[i] * vin : 0;
      // Eingänge: Stereo IC2A/B invertierend (47K/47K), Mono IC3A Folger; INPUT-Potis 20K A mit Folgern IC10/IC11 (Kennlinie geschätzt)
      const double gi = taper(aSin, p.logm), gm = taper(aMin, p.logm);
      // ±1e−15 V im Wechsel (−300 dB): hält alle Zustände aus dem Bereich der Denormale (WebAssembly rechnet sie sehr langsam)
      adn = -adn;
      // Ausgänge der Eingangsstufen vor der Begrenzung: IC2A/B invertierend, IC3A (Mono, hier aus (L+R)/2) Folger
      const double ul = s.route != 1 ? -L : 0, ur = s.route != 1 ? -Rr : 0, um = s.route != 0 ? 0.5 * (L + Rr) : 0;
      // ab 1.5 mit der hohen Rate begrenzt wie die Operationsverstärker (vorher unbegrenzt: über +16 dBu bekam die Zelle mehr als die Grenze), dann INPUT-Poti
      auto inHi = [&](double a, double b, double m, double &xl, double &xr, double &xm) {
        pk[0] = std::max(pk[0], std::max(std::fabs(a), std::max(std::fabs(b), std::fabs(m))) / p.vsat);
        xl = adn + softLim(a, p.vsat) * gi; xr = adn + softLim(b, p.vsat) * gi; xm = adn + softLim(m, p.vsat) * gm; };
      double yl = 0, yr = 0; Os &ov = *ovp;
      if (os == 1) { double xl, xr, xm; inHi(ul, ur, um, xl, xr, xm); runHi(xl, xr, xm, yl, yr); yl = ov.delay(0, yl); yr = ov.delay(1, yr); }
      else { ov.push(0, ul); ov.push(1, ur); ov.push(2, um);
        for (int q = 0; q < os; q++) { double a, b, xl, xr, xm; inHi(ov.up(0, q), ov.up(1, q), ov.up(2, q), xl, xr, xm); runHi(xl, xr, xm, a, b); ov.put(0, a); ov.put(1, b); if (q == 0) { yl = ov.down(0); yr = ov.down(1); } } }
      // Notbremse: sollte trotzdem etwas nicht Endliches entstehen, alle Zustände leeren
      if (!std::isfinite(yl) || !std::isfinite(yr)) { reset(); yl = yr = 0; }
      // MAIN VOLUME, IC2 (nicht invertierend)
      const double go = taper(aMain, p.logm) * (1 + p.out_rf / p.out_rg) * fadeG;
      const double ol = softLim(yl * go, p.vsat), orr = softLim(yr * go, p.vsat);
      pk[1] = std::max(pk[1], std::max(std::fabs(yl * go), std::fabs(yr * go)) / p.vsat);
      l[i] = (float)(ol / vin); r[i] = (float)(orr / vin); } }
  void takePeaks(double *o) { o[0] = pk[0]; o[1] = pk[1]; o[2] = pk[2]; pk[0] = pk[1] = pk[2] = 0; }
};
// Kanal (0 Mono, 1 Stereo L) ohne Modulation: Polfrequenz in Hz (0 = Kanal aus) und ob er von selbst schwingt
inline double channelPole(const Parts &p, const Fw &fw, const Setting &s, int ch, bool *unst = nullptr) { Law law; law.p = p; law.fw = fw; const Route R = routeOf(s.mpole, s.spole);
  const int n = ch == 0 ? R.nm : R.nl; const double x = ch == 0 ? s.mcut : (s.link ? (s.inv ? 1 - s.mcut : s.mcut) : s.scut), q = ch == 0 ? s.mres : s.sres;
  const double g = law.gain(law.cvCut(x)), gq = law.gain(law.cvRes(q)); if (unst) *unst = n > 0 && Cell::unstable(p, g, gq); return n > 0 ? Cell::poleHz(p, g) : 0; }
// Frequenzraster für die Kurve: der Punkt, der der Polfrequenz f0 am nächsten liegt, wird genau auf f0 gelegt – sonst fiele eine schmale Resonanzspitze
// oder Kerbe zwischen die Rasterpunkte (bei hoher RESONANCE bis über 40 dB zu niedrig). Gibt den Index zurück (−1: keiner).
inline int snapPole(double *f, int n, double f0) { if (!(f0 > 0) || n < 2) return -1; int best = -1; double bd = 1e9;
  for (int i = 0; i < n; i++) { if (!(f[i] > 0)) continue; const double d = std::fabs(std::log(f[i] / f0)); if (d < bd) { bd = d; best = i; } }
  if (best < 0) return -1; const int a = std::max(0, best - 1), b = std::min(n - 1, best + 1); if (f0 < f[a] || f0 > f[b]) return -1;
  // nur in einem dichten Raster: f0 höchstens einen halben Rasterschritt vom Punkt entfernt (sonst bliebe ein einzelner Messpunkt nicht, was er ist)
  double sp = 0; if (best > 0 && f[best - 1] > 0) sp = std::max(sp, std::fabs(std::log(f[best] / f[best - 1]))); if (best < n - 1 && f[best + 1] > 0) sp = std::max(sp, std::fabs(std::log(f[best + 1] / f[best])));
  if (!(bd <= 0.5 * sp + 1e-12) || sp > 0.1) return -1; f[best] = f0; return best; }
// Kleinsignal-Frequenzgang eines Filterkanals (0 Mono, 1 Stereo L) ohne Modulation: Produkt der Zellen, Bezug Eingang der ersten Zelle
inline std::complex<double> response(const Parts &p, const Fw &fw, const Setting &s, int ch, double f) { Law law; law.p = p; law.fw = fw; const Route R = routeOf(s.mpole, s.spole);
  const int n = ch == 0 ? R.nm : R.nl; const double x = ch == 0 ? s.mcut : (s.link ? (s.inv ? 1 - s.mcut : s.mcut) : s.scut), q = ch == 0 ? s.mres : s.sres;
  std::complex<double> h = 1; for (int i = 0; i < n; i++) h *= Cell::resp(p, law.gain(law.cvCut(x)), law.gain(law.cvRes(q)), f, outOf(ch == 0 ? s.mtype : s.stype)); return h; }
} // namespace mfc
