// Etlusch: Nachbau des Schulte Compact Phasing A nach Jürgen Haibles Schaltung „JH. Krautrock Phaser“ (docs/etlusch/SCHALTPLAN.md).
// Gerechnet wird die Schaltung Stufe für Stufe:
//  - LFO aus Schmitt-Trigger U3 und Integrator U4 mit dem Netz R8/C7/R9/R24/R25 (OSC. PERIOD), Bezug U5A;
//  - PHASING/AMPLITUDE-Netz (R26, R27, R28–R30), LOWLIM (U5B, D12), Lampentreiber Q1/D7/D13/R21/D8/Q4 mit Durchlassspannungen nach Shockley;
//  - zwei Glühlampen 7 V / 100 mA in Reihe als Wärmemodell (Widerstand des Wolframs, Strahlung, Licht), acht Fotowiderstände mit trägem Verlauf;
//  - Eingangsverstärker U6 mit der tiefpassgefilterten Rückkopplung nach der zweiten Stufe (FEEDBACK, R60), acht Allpässe mit Cx und LDR,
//    Mischung MODULATION (R65) auf U7, Ausgangsteiler 22k/2,4k.
// Geschätzt (nicht im Plan; markiert in Est): Fotowiderstände (Kennlinie, Zeiten), Lampen (Wärme, Licht), Trimmer, Sättigung der 741.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
namespace etl {
constexpr double PI = 3.14159265358979323846;

struct Parts {   // Ω, F, V (Plan)
  double vcc = 15;
  // LFO
  double r13 = 9.1e3, r12 = 10e3;                      // Bezug U5A
  double r7 = 22e3, r10 = 13e3;                        // Schmitt U3
  double r8 = 5.1e3, c7 = 220e-9, r9 = 4.7e3, r24 = 110, r25 = 50e3, c8 = 1e-6;   // Integrator U4
  double r14 = 1e3;                                    // MANUAL: U4 (−) an Masse
  // Tiefe
  double r26 = 50e3, r27 = 4.7e3, r28 = 3.6e3, r29 = 9.1e3, r30 = 10e3, r20 = 1e3, r17 = 10e3;
  double r19 = 22e3, r18 = 10e3;                       // LOWLIM
  double r21 = 1e3;                                    // Range (Trimmer, Endwert)
  // Signalweg
  double c17 = 220e-9, r49 = 4.7e3, r48 = 180e3;       // Eingang
  double r61 = 3.9e3, c19 = 2.35e-6, r60 = 470e3, r66 = 50e3;   // U6 (C19/C20 2 × 4,7 µ in Reihe), R60 Trimmer (Endwert)
  double r63 = 18e3, c21 = 680e-12, r62 = 18e3;        // Rückkopplung
  double cx = 22e-9;                                   // Allpass (bestücktes Board)
  double r65 = 50e3, r55 = 1e6;                        // MODULATION
  double rdiv_hi = 22e3, rdiv_lo = 2.4e3;              // Ausgangsteiler (R59/R58, R64/R54)
  double c22 = 23.5e-6, c25 = 5e-6, r51 = 100e3, c23 = 5e-6;   // Koppelkondensatoren (C22/C29, C25/C26, C23/C24 je 2 in Reihe), R51
};

// Schätzungen (nicht im Plan)
struct Est {
  // 741 an ±15 V bzw. 0/+15 V
  double vsat = 13.0;                 // Ausgangsgrenze ±15 V
  double u3_hi = 13.6, u3_lo = 1.6;   // Schmitt-Trigger an 0/+15 V
  double u4_hi = 13.6;                // Integrator in der Begrenzung (MANUAL)
  // Dioden 1N4148 und Basis-Emitter (Shockley)
  double d_is = 2.52e-9, d_n = 1.752, q1_is = 1e-14, q4_is = 3e-13, q4_beta = 60, q1_beta = 400, vt = 0.02585;
  // Lampe 7 V / 100 mA (Wolfram): Nennpunkt 2400 K, Widerstand ~ T^1.2, Strahlung ~ T^4 (10 % Leitung), Wärmezeitkonstante am Nennpunkt
  double l_v = 7, l_i = 0.1, l_tn = 2400, l_ta = 300, l_exp = 1.2, l_cond = 0.1, l_tau = 0.05, l_light = 8.8;
  // Fotowiderstand (CdS): R = R_ref · L^(−γ) mit L = Licht relativ zum Nennpunkt der Lampe; Grenzen; Zeitkonstanten (heller schnell, dunkler langsam)
  double ldr_ref = 1.0e3, ldr_gamma = 0.8, ldr_min = 300, ldr_max = 2e6, ldr_tau_on = 0.008, ldr_tau_off = 0.06;
  // Streuung (fest): Lampe 2 etwas träger, Fotowiderstände ±12 %
  double l2_tau = 1.06; double ldr_spread[8] = {1.00, 1.08, 0.93, 1.12, 0.95, 0.89, 1.05, 0.97};
  // Trimmer (Grundstellung): R60 reso (Schleifenverstärkung der Rückkopplung knapp unter 1 bei FEEDBACK voll), LOWLIM, Range
  double t_reso = 47e3, t_lowlim = 0.62, t_range = 470;   // R21: 470 Ω wie auf dem bestückten Board
};

inline double softLim(double v, double L) { const double k = 0.8 * L, a = std::fabs(v); if (a <= k) return v; const double r = L - k; const double y = k + r * std::tanh((a - k) / r); return v < 0 ? -y : y; }
inline double clamp01(double x) { return x > 0 ? (x < 1 ? x : 1) : 0; }
// Poti-Kennlinie: Weg x (0 … 1) → Anteil; m = Anteil in der Mitte (0,5 linear, 0,15 „log“)
inline double taper(double x, double m) { if (x <= 0) return 0; if (x >= 1) return 1; if (std::fabs(m - 0.5) < 1e-9) return x; double b = (1 - m) / m; b = b * b; return (std::pow(b, x) - 1) / (b - 1); }

// Bedienung (0 … 1 wie die Potis, Trimmer 0 … 1)
struct Setting {
  double amp = 0.6, period = 0.5, feedback = 0.3, mod = 0.5;   // PHASING/AMPLITUDE, OSC. PERIOD, FEEDBACK, MODULATION
  bool manual = false;
  double reso = -1, lowlim = -1, range = -1;                   // Trimmer R60 (Ω), LOWLIM (Weg 0 … 1), R21 (Ω); < 0 = Grundstellung (Est)
  double cx = -1;                                               // Allpass-Kondensatoren (F); < 0 = Parts::cx
  // 0 Mischung auf beiden Ausgängen (ein Eingang (L+R)/2), 1 wie das Gerät (L Mischung, R trocken), 2 echtes Stereo (ab 1.1): L und R je durch einen
  // eigenen Signalweg (U6, acht Allpässe, Ausgangsnetz), gemeinsamer LFO und dieselben Lampen und Fotowiderstände, wie zwei Geräte an einer Steuerung
  int outs = 2;
  int qual = 0;                                                 // 0 2× Überabtastung, 1 4×
};

// ---------- LFO, Tiefe, Lampentreiber, Lampen, Fotowiderstände ----------
// LFO und Tiefe je Abtastwert der Grundrate; Treiber, Lampen und Fotowiderstände in Blöcken von CT Abtastwerten (≈ 6 kHz, die Lampen sind
// mit ≥ 50 ms Wärmezeit tausendfach träger), mit dem Mittel von W über den Block; die Fotowiderstände gleiten im Block logarithmisch.
struct Ctrl {
  Parts p; Est e; double vref = 0, V = 0, u7 = 0; bool hi = true;   // Integrator V, Spannung an C7, Zustand Schmitt-Trigger
  double T[2] = {}, ldr[8] = {}, lstep[8] = {}, ldrT[8] = {}; double ilamp = 0, vlamp = 0, vb = 0, vpair = 1.0, W = 0, wsum = 0; int CT = 8, cn = 0;
  double rn = 70, cth = 0, kr = 0, kc = 0;   // Lampe: Nennwiderstand, Wärmekapazität, Strahlungs-/Leitungsbeiwert
  void init(const Parts &p_, const Est &e_, double fsB) { p = p_; e = e_; vref = p.vcc * p.r12 / (p.r12 + p.r13);
    CT = std::max(1, (int)std::ceil(fsB / 6000));
    rn = e.l_v / e.l_i; const double P = e.l_v * e.l_i, Ta = e.l_ta, Tn = e.l_tn;
    kc = e.l_cond * P / (Tn - Ta); kr = (1 - e.l_cond) * P / (std::pow(Tn, 4) - std::pow(Ta, 4));
    // Wärmezeitkonstante l_tau bei fester Spannung am Nennpunkt: Verlust- und Eingangsleistung ändern sich mit T (R ~ T^l_exp → P_in = V²/R sinkt)
    cth = e.l_tau * (4 * kr * Tn * Tn * Tn + kc + P * e.l_exp / Tn);
    reset(); }
  void reset() { V = vref; u7 = vref; hi = true; T[0] = T[1] = e.l_ta; ilamp = vlamp = 0; vpair = 1.0; wsum = 0; cn = 0;
    for (int i = 0; i < 8; i++) { ldr[i] = ldrT[i] = e.ldr_max; lstep[i] = 1; } }
  double rLamp(double Tk) const { return rn * std::pow(Tk / e.l_tn, e.l_exp); }
  double light(double Tk) const { return std::pow(Tk / e.l_tn, e.l_light); }
  double vd(double i, double is, double n) const { return n * e.vt * std::log(1 + std::max(0.0, i) / is); }
  // LFO und Netz, ein Abtastwert (dt = 1/fsB); gibt W zurück
  double lfo(double dt, const Setting &s) {
    const double us = hi ? e.u3_hi : e.u3_lo, r25 = std::max(1.0, p.r25 * taper(clamp01(s.period), 0.15)), rpar = p.r24 * r25 / (p.r24 + r25);
    const double ra = p.r9 + rpar;   // von C7 aus bis Vref
    // C7: C·du/dt = (us − u)/R8 − (u − Vref)/ra  (exakt für dt bei festem us)
    { const double g = 1 / p.r8 + 1 / ra, uinf = (us / p.r8 + vref / ra) / g, k = std::exp(-dt * g / p.c7); u7 = uinf + (u7 - uinf) * k; }
    const double iint = (u7 - vref) / ra * p.r24 / (p.r24 + r25);   // Strom in den Integratorknoten
    if (s.manual) { V += (e.u4_hi - V) * (1 - std::exp(-dt * 50)); V = std::min(V, e.u4_hi); }   // U4 läuft in die Begrenzung
    else { V -= iint * dt / p.c8; V = std::max(0.8, std::min(e.u4_hi, V)); }
    // Schmitt: (+) = (us·R10 + V·R7)/(R7 + R10) gegen Vref
    if (!s.manual) { const double vp = (us * p.r10 + V * p.r7) / (p.r7 + p.r10); if (hi && vp < vref) hi = false; else if (!hi && vp > vref) hi = true; }
    // PHASING/AMPLITUDE: Knoten W und P (R26 oben an V, unten an P; R27 W–P; P an R30/R29 und im Manuell-Betrieb R28)
    const double a = clamp01(s.amp), rt = std::max(1.0, p.r26 * (1 - a)), rb = std::max(1.0, p.r26 * a);
    const double gW_V = 1 / rt, gW_P = 1 / rb + 1 / p.r27, gP0 = 1 / p.r30 + 1 / p.r29 + (s.manual ? 1 / p.r28 : 0);
    const double A11 = gW_V + gW_P, A12 = -gW_P, A21 = -gW_P, A22 = gW_P + gP0, b1 = gW_V * V, b2 = p.vcc / p.r30;
    return (b1 * A22 - A12 * b2) / (A11 * A22 - A12 * A21); }
  // Treiber, Lampen, Fotowiderstände für einen Block der Dauer dt mit Mittelwert Wm
  void slow(double dt, double Wm, const Setting &s) {
    W = Wm;
    // LOWLIM (U5B, D12): Basis Q1 mindestens LOWLIM − Durchlassspannung; Basisstrom über R20 + R17
    const double lowlim = p.vcc * (p.r18 * (s.lowlim < 0 ? e.t_lowlim : clamp01(s.lowlim))) / (p.r19 + p.r18);
    const double ib4 = ilamp / e.q4_beta; vb = std::max(Wm - ib4 / e.q1_beta * (p.r20 + p.r17), lowlim - vd(1e-4, e.d_is, e.d_n));
    // Vlampe = Vb − Vbe1 − (D7 + D13 ∥ R21) − D8 − Vbe4 mit dem Strom des letzten Blocks (die Lampe ändert sich je Block kaum)
    const double rr = std::max(1.0, s.range < 0 ? e.t_range : std::min(p.r21, s.range)), nv = 2 * e.d_n * e.vt;
    // Paar D7+D13 ∥ R21: ib4 = Is (exp(v/(2 n Vt)) − 1) + v/R21, Newton vom letzten Wert
    for (int k = 0; k < 4; k++) { const double ex = std::exp(std::min(vpair / nv, 80.0)), fv = e.d_is * (ex - 1) + vpair / rr - ib4, dv = e.d_is * ex / nv + 1 / rr;
      vpair = std::max(0.0, vpair - fv / dv); }
    const double rl = rLamp(T[0]) + rLamp(T[1]);
    vlamp = std::max(0.0, vb - vd(ib4, e.q1_is, 1) - vpair - vd(ib4, e.d_is, e.d_n) - vd(ilamp, e.q4_is, 1)); ilamp = vlamp / rl;
    // Lampen: Cth dT/dt = I²·R(T) − kr (T⁴ − Ta⁴) − kc (T − Ta)  (Teilschritte ≤ 1 ms)
    const int ns = std::max(1, (int)std::ceil(dt / 1e-3)); const double h = dt / ns;
    for (int k = 0; k < 2; k++) { const double c = cth * (k ? e.l2_tau : 1.0), Ta = e.l_ta;
      for (int j = 0; j < ns; j++) { const double Pin = ilamp * ilamp * rLamp(T[k]), t2 = T[k] * T[k], Pl = kr * (t2 * t2 - Ta * Ta * Ta * Ta) + kc * (T[k] - Ta); T[k] = std::max(Ta, T[k] + h * (Pin - Pl) / c); } }
    // Fotowiderstände: LA2 → R67, R68, R73, R74 (Stufen 1, 2, 7, 8), LA1 → R69–R72 (Stufen 3–6); Ziel des Blocks, Gleitfaktor je Abtastwert
    const double L1 = light(T[0]), L2 = light(T[1]);
    for (int i = 0; i < 8; i++) { const double L = (i < 2 || i > 5) ? L2 : L1, rs = std::min(e.ldr_max, std::max(e.ldr_min, e.ldr_ref * e.ldr_spread[i] * std::pow(std::max(L, 1e-12), -e.ldr_gamma)));
      const double tau = rs < ldrT[i] ? e.ldr_tau_on : e.ldr_tau_off, nt = std::exp(std::log(ldrT[i]) + (std::log(rs) - std::log(ldrT[i])) * (1 - std::exp(-dt / tau)));
      lstep[i] = std::pow(nt / ldr[i], 1.0 / CT); ldrT[i] = nt; } }
  // ein Abtastwert der Grundrate
  void step(double dt, const Setting &s) { wsum += lfo(dt, s);
    for (int i = 0; i < 8; i++) ldr[i] *= lstep[i];
    if (++cn >= CT) { slow(CT * dt, wsum / CT, s); cn = 0; wsum = 0; } }
  // Endzustand ohne Gleiten (nach dem Vorheizen)
  void settle() { for (int i = 0; i < 8; i++) { ldr[i] = ldrT[i]; lstep[i] = 1; } }
};

// ---------- Allpass (trapezförmig, Widerstand zeitveränderlich) ----------
// v+ = Spannung am LDR; Kondensator Cx zwischen x und v+: i = gC (x − v+) − ieq; v+ = R·i; y = 2 v+ − x
struct AP {
  double vc = 0, ic = 0;   // Spannung an Cx (x − v+), Strom
  // affin: v+ = a·x + b für den kommenden Schritt
  void coef(double R, double gC, double &a, double &b) const { const double ieq = gC * vc + ic; a = R * gC / (1 + R * gC); b = -R * ieq / (1 + R * gC); }
  void commit(double x, double vp, double gC) { const double ieq = gC * vc + ic; const double v = x - vp; ic = gC * v - ieq; vc = v; }
};

// ---------- Signalweg (je Abtastwert der hohen Rate) ----------
struct Audio {
  Parts p; Est e; double T = 1.0 / 96000; AP ap[8]; double hpv = 0, hpi = 0, cgv = 0, cgi = 0, cjv = 0, cji = 0;
  double Tb = 1.0 / 48000, ov22 = 0, oi22 = 0, ov25 = 0, oi25 = 0, ov23 = 0, oi23 = 0;   // Ausgangsnetz (Grundrate Tb)
  void init(const Parts &p_, const Est &e_, double T_, double Tb_) { p = p_; e = e_; T = T_; Tb = Tb_; reset(); }
  void reset() { for (auto &a : ap) a = AP(); hpv = hpi = cgv = cgi = cjv = cji = 0; ov22 = oi22 = ov25 = oi25 = ov23 = oi23 = 0; }
  // x: Eingangsspannung (V); ldr[8]; s; Ausgänge: trocken D (U6), nass N (U15)
  inline void step(double x, const double *ldr, const Setting &s, double &D, double &N) {
    // Eingang: C17 in Reihe mit R49 + R48 (Trapez), Spannung an R48
    const double Rin = p.r49 + p.r48, gin = 2 * p.c17 / T, ieqin = gin * hpv + hpi;
    const double iin = (gin * x - ieqin) / (1 + gin * Rin); hpi = iin; hpv = x - iin * Rin; const double vN = iin * p.r48;
    // U6-Netz: Unbekannte M, W (Schleifer R66), J (C21). gC für C19/20 (Reihe mit R61), C21, Cx
    const double r60 = std::max(1e3, s.reso < 0 ? e.t_reso : std::min(p.r60, s.reso)), f = clamp01(s.feedback), cx = s.cx > 0 ? s.cx : p.cx;
    const double Ra = std::max(1.0, p.r66 * (1 - f)), Rb = std::max(1.0, p.r66 * f);   // FEEDBACK voll: Schleifer am (−)-Ende
    const double gG = 2 * p.c19 / T, ieqG = gG * cgv + cgi, ig = (vN - ieqG / gG) / (p.r61 + 1 / gG);   // Strom R61 + C19/20 bei vN
    const double gJ = 2 * p.c21 / T, ieqJ = gJ * cjv + cji, gX = 2 * cx / T;
    // Stufen 1, 2 affin in M: y2 = k2·M + c2
    double a1, b1, a2, b2; ap[0].coef(ldr[0], gX, a1, b1); ap[1].coef(ldr[1], gX, a2, b2);
    const double k1 = 2 * a1 - 1, c1 = 2 * b1, k2 = (2 * a2 - 1) * k1, c2 = (2 * a2 - 1) * c1 + 2 * b2;
    // Gleichungen: N: (vN − M)/R60 + (vN − W)/Ra + ig = 0
    //              W: (W − vN)/Ra + (W − M)/Rb + (W − J)/R62 = 0
    //              J: (J − y2)/R63 + gJ·J − ieqJ + (J − W)/R62 = 0,  y2 = k2·M + c2
    double A[3][4] = {{-1 / r60, -1 / Ra, 0, -(vN / r60 + vN / Ra + ig)},
                      {-1 / Rb, 1 / Ra + 1 / Rb + 1 / p.r62, -1 / p.r62, vN / Ra},
                      {-k2 / p.r63, -1 / p.r62, 1 / p.r63 + gJ + 1 / p.r62, ieqJ + c2 / p.r63}};
    for (int c = 0; c < 3; c++) { int pv = c; for (int r = c + 1; r < 3; r++) if (std::fabs(A[r][c]) > std::fabs(A[pv][c])) pv = r; if (pv != c) for (int k = 0; k < 4; k++) std::swap(A[c][k], A[pv][k]);
      for (int r = c + 1; r < 3; r++) { const double m = A[r][c] / A[c][c]; for (int k = c; k < 4; k++) A[r][k] -= m * A[c][k]; } }
    double sol[3]; for (int c = 2; c >= 0; c--) { double v = A[c][3]; for (int k = c + 1; k < 3; k++) v -= A[c][k] * sol[k]; sol[c] = v / A[c][c]; }
    double M = sol[0], W = sol[1], J = sol[2];
    // U6 in der Begrenzung: M fest, W und J neu (zwei Gleichungen)
    const double Ml = softLim(M, e.vsat);
    if (Ml != M) { M = Ml; const double y2 = k2 * M + c2; const double a11 = 1 / Ra + 1 / Rb + 1 / p.r62, a12 = -1 / p.r62, a21 = -1 / p.r62, a22 = 1 / p.r63 + gJ + 1 / p.r62;
      const double r1 = vN / Ra + M / Rb, r2 = ieqJ + y2 / p.r63, d = a11 * a22 - a12 * a21; W = (r1 * a22 - a12 * r2) / d; J = (a11 * r2 - a21 * r1) / d; }
    (void)W;
    // Zustände C19/20 und C21
    { const double vg = (ig + ieqG) / gG; cgi = ig; cgv = vg; }   // Spannung an C19/20
    { cji = gJ * J - ieqJ; cjv = J; }
    // Allpasskette mit dem tatsächlichen M
    double xk = M;
    for (int k = 0; k < 8; k++) { double a, b; if (k == 0) { a = a1; b = b1; } else if (k == 1) { a = a2; b = b2; } else ap[k].coef(ldr[k], gX, a, b);
      const double vp = a * xk + b; const double y = softLim(2 * vp - xk, e.vsat); ap[k].commit(xk, vp, gX); xk = y; }
    D = M; N = xk; }
  // Ausgänge (V an den Buchsen), Grundrate: C22 von M nach D (Last R64 + R54), C25 von U15 nach N (R51), MODULATION R65 zwischen D und N, Schleifer an U7 (R55);
  // U7 → C23 → R59/R58 → L, D → R64/R54 → R. Trapezregel, linear (3 Knoten D, N, w).
  inline void out(double M, double Y, const Setting &s, double &L, double &R) {
    const double m = clamp01(s.mod), Ra = std::max(1.0, p.r65 * m), Rb = std::max(1.0, p.r65 * (1 - m)), Rr = p.rdiv_hi + p.rdiv_lo, k = p.rdiv_lo / Rr;   // MODULATION 0 = trocken, 1 = nass
    const double g1 = 2 * p.c22 / Tb, e1 = g1 * ov22 + oi22, g2 = 2 * p.c25 / Tb, e2 = g2 * ov25 + oi25;
    // D: g1 (M − D) − e1 = D/Rr + (D − w)/Ra;  N: g2 (Y − N) − e2 = N/R51 + (N − w)/Rb;  w: (D − w)/Ra + (N − w)/Rb = w/R55
    const double a11 = g1 + 1 / Rr + 1 / Ra, a22 = g2 + 1 / p.r51 + 1 / Rb, a33 = 1 / Ra + 1 / Rb + 1 / p.r55, b1 = g1 * M - e1, b2 = g2 * Y - e2;
    // w aus den beiden anderen: D = (b1 + w/Ra)/a11, N = (b2 + w/Rb)/a22
    const double w = (b1 / (a11 * Ra) + b2 / (a22 * Rb)) / (a33 - 1 / (a11 * Ra * Ra) - 1 / (a22 * Rb * Rb)), D = (b1 + w / Ra) / a11, N = (b2 + w / Rb) / a22;
    oi22 = g1 * (M - D) - e1; ov22 = M - D; oi25 = g2 * (Y - N) - e2; ov25 = Y - N;
    const double u7 = softLim(w, e.vsat), g3 = 2 * p.c23 / Tb, e3 = g3 * ov23 + oi23, i3 = (g3 * u7 - e3) / (1 + g3 * Rr); oi23 = i3; ov23 = u7 - i3 * Rr;
    L = i3 * Rr * k; R = D * k; }
};

// ---------- Überabtastung (Kaiser-FIR, Polyphase; wie mfc::Os) ----------
struct Os {
  static constexpr int LAT = 64;
  int os = 1, N = 1, M = 1; std::vector<double> h; struct Ch { std::vector<double> xb, yb; int xi = 0, yi = 0; std::vector<double> dl; int di = 0; }; Ch ch[5];
  static double I0(double x) { double s = 1, t = 1; for (int k = 1; k < 60; k++) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; if (t < 1e-17 * s) break; } return s; }
  void init(int os_) { os = os_ == 2 || os_ == 4 ? os_ : 1;
    for (auto &c : ch) { c = Ch(); c.dl.assign(LAT, 0.0); }
    if (os == 1) { h.clear(); return; }
    N = os * LAT + 1; M = (N + os - 1) / os; h.assign(N, 0.0); const double fc = 0.48 / os, beta = 9, Mm = (N - 1) / 2.0; double sum = 0;
    for (int k = 0; k < N; k++) { double m = k - Mm, r = m / Mm, w = I0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / I0(beta); h[k] = (m == 0 ? 2 * fc : std::sin(2 * PI * fc * m) / (PI * m)) * w; sum += h[k]; }
    for (auto &x : h) x /= sum; for (auto &c : ch) { c.xb.assign(2 * M, 0.0); c.yb.assign(2 * N, 0.0); } }
  void clearCh(int k) { Ch &c = ch[k]; std::fill(c.xb.begin(), c.xb.end(), 0.0); std::fill(c.yb.begin(), c.yb.end(), 0.0); std::fill(c.dl.begin(), c.dl.end(), 0.0); c.xi = c.yi = c.di = 0; }
  void clear() { for (auto &c : ch) { std::fill(c.xb.begin(), c.xb.end(), 0.0); std::fill(c.yb.begin(), c.yb.end(), 0.0); std::fill(c.dl.begin(), c.dl.end(), 0.0); c.xi = c.yi = c.di = 0; } }
  void push(int c, double x) { Ch &C = ch[c]; C.xi = C.xi == 0 ? M - 1 : C.xi - 1; C.xb[C.xi] = C.xb[C.xi + M] = x * os; }
  double up(int c, int ph) const { const Ch &C = ch[c]; double u = 0; for (int j = 0, k = ph; k < N; j++, k += os) u += h[k] * C.xb[C.xi + j]; return u; }
  void put(int c, double y) { Ch &C = ch[c]; C.yi = C.yi == 0 ? N - 1 : C.yi - 1; C.yb[C.yi] = C.yb[C.yi + N] = y; }
  double down(int c) const { const Ch &C = ch[c]; double o = 0; for (int k = 0; k < N; k++) o += h[k] * C.yb[C.yi + k]; return o; }
  double delay(int c, double y) { Ch &C = ch[c]; double o = C.dl[C.di]; C.dl[C.di] = y; if (++C.di >= LAT) C.di = 0; return o; }
};

// ---------- Gerät ----------
struct Unit {
  // au2: rechter Signalweg bei echtem Stereo (ab 1.1)
  Parts p; Est e; Ctrl ctl; Audio au, au2; Os ov[2]; int cur = 0; double fsB = 48000; int os = 2; Setting tgt; bool ready = false;
  double vin = 1.095;                    // 0 dBFS = vin Volt Spitze am Eingang
  double sm[4] = {};                     // geglättete Potis (amp, feedback, mod, period)
  double pk[2] = {};                     // Spitzen: U6-Ausgang, Ausgang L (Anteil der Grenze)
  double adn = 1e-15;
  int fixedOs = 0;                       // > 0: Überabtastung fest (Prüfungen), sonst nach Setting::qual
  // rechter Signalweg läuft (echtes Stereo); beim Einschalten startet er aus der Ruhe
  bool stereo = false;
  // Wechsel der Ausgangsart: aktuelle Art, Wartezeit des frisch gestarteten rechten Signalwegs, Länge der Überblendung (Werte), fertig überblendet, Anteile links und rechts
  int outsCur = 2, wait = 0, XF = 480; bool settled = true; double gL = 1, wR[3] = {0, 0, 1};
  int fade = 0, fadeN = 96, pendOs = 0, mute = 0;   // Umschalten der Überabtastung: ausblenden, umschalten, stumm bis die Filter gefüllt sind, einblenden
  static constexpr int LAT = Os::LAT;
  int osFor(int q) const { int o = fixedOs > 0 ? fixedOs : (q ? 4 : 2); while (o > 1 && fsB * o > 200000) o /= 2; return o; }
  // os_ = 0: nach Setting::qual
  void init(double fs_, int os_, const Parts &pv, const Est &ev, const Setting &s) { fsB = fs_; fixedOs = os_; p = pv; e = ev; tgt = s; os = osFor(s.qual);
    ov[0].init(os); cur = 0; ctl.init(p, e, fsB); au.init(p, e, 1 / (fsB * os), 1 / fsB); au2.init(p, e, 1 / (fsB * os), 1 / fsB); fadeN = std::max(1, (int)(0.002 * fsB)); fade = 0; pendOs = 0; mute = 0; outsCur = s.outs; wait = 0; settled = true; gL = s.outs == 2; for (int m = 0; m < 3; m++) wR[m] = m == s.outs; stereo = s.outs == 2; XF = std::max(1, (int)(0.01 * fsB)); snap(); warm(); ready = true; }
  void setTarget(const Setting &s) { tgt = s; const int o = osFor(s.qual); if (o != os && !pendOs) { pendOs = o; fade = fadeN; } }
  void snap() { sm[0] = tgt.amp; sm[1] = tgt.feedback; sm[2] = tgt.mod; sm[3] = tgt.period; }
  // Lampen vorgeheizt wie nach dem Einschalten (2 s rechnen, ohne Audio)
  void warm() { Setting s = cur_(); const double dt = 1 / fsB; for (int i = 0; i < (int)(2 * fsB); i++) ctl.step(dt, s); ctl.settle(); }
  Setting cur_() const { Setting s = tgt; s.amp = sm[0]; s.feedback = sm[1]; s.mod = sm[2]; s.period = sm[3]; return s; }
  void reset() { au.reset(); au2.reset(); ov[cur].clear(); }
  // Steuerteil ohne Audio weiterrechnen (Schlafen): LFO und Lampen laufen weiter
  void idle(int n) { if (!ready) return; const double dt = 1 / fsB; const Setting s = cur_(); for (int i = 0; i < n; i++) ctl.step(dt, s); }
  void process(float *l, float *r, int n) { if (!ready) { for (int i = 0; i < n; i++) l[i] = r[i] = 0; return; }
    const double ka = 1 - std::exp(-1.0 / (0.015 * fsB)), dt = 1 / fsB;
    for (int i = 0; i < n; i++) {
      sm[0] += (tgt.amp - sm[0]) * ka; sm[1] += (tgt.feedback - sm[1]) * ka; sm[2] += (tgt.mod - sm[2]) * ka; sm[3] += (tgt.period - sm[3]) * ka;
      const Setting s = cur_(); ctl.step(dt, s);
      // Umschalten der Überabtastung in der Stille zwischen Aus- und Einblenden
      if (pendOs && fade == 0) { os = pendOs; pendOs = 0; ov[0].init(os); au.T = au2.T = 1 / (fsB * os); mute = LAT + 1; }
      const double xl = std::isfinite(l[i]) ? l[i] : 0, xr = std::isfinite(r[i]) ? r[i] : 0; adn = -adn;
      // Wechsel der Ausgangsart (ab 1.1) im Lauf ohne Knacken: der Eingang des linken Signalwegs geht in XF Werten zwischen (L+R)/2 und L allein über (gL),
      // der rechte Ausgang zwischen den Arten (Gewichte wR, Summe 1); ein frisch gestarteter rechter Signalweg liefert erst nach der Laufzeit (LAT) etwas, so lange bleibt der alte
      if (s.outs != outsCur) { outsCur = s.outs; settled = false; if (outsCur == 2 && !stereo) { stereo = true; au2.reset(); for (int c = 2; c < 5; c++) ov[0].clearCh(c); wait = LAT + 1; } }
      const bool st = stereo;
      const double mix = 0.5 * (xl + xr);
      double xin = outsCur == 2 ? xl : mix;
      if (!settled) { const double tg = outsCur == 2 ? 1 : 0; gL = gL < tg ? std::min(tg, gL + 1.0 / XF) : std::max(tg, gL - 1.0 / XF); if (gL != tg) xin = mix + gL * (xl - mix); }
      // echtes Stereo: jeder Kanal sein eigener Eingang; sonst ein Eingang (L+R)/2 wie am Gerät
      const double x = xin * vin + adn, x2 = xr * vin + adn;
      double D = 0, N = 0, D2 = 0, N2 = 0; Os &o = ov[0];
      if (os == 1) { au.step(x, ctl.ldr, s, D, N); pk[0] = std::max(pk[0], std::fabs(D) / e.vsat); D = o.delay(0, D); N = o.delay(1, N);
        if (st) { au2.step(x2, ctl.ldr, s, D2, N2); pk[0] = std::max(pk[0], std::fabs(D2) / e.vsat); D2 = o.delay(3, D2); N2 = o.delay(4, N2); } }
      else { o.push(0, x); for (int q = 0; q < os; q++) { double d, w; au.step(o.up(0, q), ctl.ldr, s, d, w); o.put(0, d); o.put(1, w); pk[0] = std::max(pk[0], std::fabs(d) / e.vsat); if (q == 0) { D = o.down(0); N = o.down(1); } }
        if (st) { o.push(2, x2); for (int q = 0; q < os; q++) { double d, w; au2.step(o.up(2, q), ctl.ldr, s, d, w); o.put(3, d); o.put(4, w); pk[0] = std::max(pk[0], std::fabs(d) / e.vsat); if (q == 0) { D2 = o.down(3); N2 = o.down(4); } } } }
      if (!std::isfinite(D) || !std::isfinite(N) || !std::isfinite(D2) || !std::isfinite(N2)) { reset(); D = N = D2 = N2 = 0; }
      double L, Rd, L2 = 0, R2; au.out(D, N, s, L, Rd); if (st) au2.out(D2, N2, s, L2, R2);
      const double ro[3] = {L, Rd, L2};
      double R = ro[outsCur];
      if (!settled) { const int t = outsCur;
        if (t == 2 && wait > 0) wait--; else { const double rest = 1 - wR[t]; wR[t] = std::min(1.0, wR[t] + 1.0 / XF); for (int m = 0; m < 3; m++) if (m != t) wR[m] = rest > 0 ? wR[m] * (1 - wR[t]) / rest : 0; }
        if (wR[t] >= 1 && gL == (t == 2 ? 1 : 0)) { settled = true; for (int m = 0; m < 3; m++) wR[m] = m == t; if (t != 2 && stereo) { stereo = false; au2.reset(); } }
        else R = wR[0] * ro[0] + wR[1] * ro[1] + wR[2] * ro[2]; }
      pk[1] = std::max(pk[1], std::max(std::fabs(L), outsCur == 2 ? std::fabs(R) : 0.0) / (e.vsat * p.rdiv_lo / (p.rdiv_hi + p.rdiv_lo)));
      double g = 1; if (pendOs && fade > 0) g = (double)(--fade) / fadeN; else if (mute > 0) { g = 0; if (--mute == 0) fade = -fadeN; } else if (fade < 0) g = 1 - (double)(-(++fade)) / fadeN;
      l[i] = (float)(g * L / vin); r[i] = (float)(g * R / vin); } }
  void takePeaks(double *o) { o[0] = pk[0]; o[1] = pk[1]; pk[0] = pk[1] = 0; }
  // Anzeige: Licht der Lampen (Mittel, 0 … 1 bezogen auf Nennhelligkeit), Allpass-Frequenz einer Stufe (Hz)
  double lampLight() const { return 0.5 * (ctl.light(ctl.T[0]) + ctl.light(ctl.T[1])); }
  double apHz(int k) const { return 1 / (2 * PI * ctl.ldr[k] * (tgt.cx > 0 ? tgt.cx : p.cx)); }
};
// Kleinsignal-Übertragung (Ausgang L / Eingang, Volt je Volt) bei festen Fotowiderständen ldr[8], Frequenz f: Kette wie Audio::step, s-Bereich
inline double respL(const Parts &p, const Est &e, const Setting &s, const double *ldr, double f) {
  typedef double D; const D w = 2 * PI * f; const D cx = s.cx > 0 ? s.cx : p.cx;
  struct C { D re, im; C(D a = 0, D b = 0) : re(a), im(b) {} C operator+(C o) const { return {re + o.re, im + o.im}; } C operator-(C o) const { return {re - o.re, im - o.im}; }
    C operator*(C o) const { return {re * o.re - im * o.im, re * o.im + im * o.re}; } C operator/(C o) const { D d = o.re * o.re + o.im * o.im; return {(re * o.re + im * o.im) / d, (im * o.re - re * o.im) / d}; } };
  const C j(0, w), one(1, 0);
  auto ap = [&](D R) { const C x = j * C(R * cx, 0); return (x - one) / (x + one); };
  // Eingang: vN/x = R48 / (R49 + R48 + 1/(sC17))
  const C hin = C(p.r48, 0) / (C(p.r49 + p.r48, 0) + one / (j * C(p.c17, 0)));
  const D r60 = std::max(1e3, s.reso < 0 ? e.t_reso : std::min(p.r60, s.reso)), fb = clamp01(s.feedback), Ra = std::max(1.0, p.r66 * (1 - fb)), Rb = std::max(1.0, p.r66 * fb);
  const C zg = C(p.r61, 0) + one / (j * C(p.c19, 0)), gj = j * C(p.c21, 0), k2 = ap(ldr[0]) * ap(ldr[1]);
  // Unbekannte M, W, J je Volt vN (Gleichungen wie Audio::step)
  C A[3][4] = {{C(-1 / r60), C(-1 / Ra), C(0), C(-(1 / r60 + 1 / Ra)) - one / zg},
               {C(-1 / Rb), C(1 / Ra + 1 / Rb + 1 / p.r62), C(-1 / p.r62), C(1 / Ra)},
               {C(0) - k2 / C(p.r63), C(-1 / p.r62), C(1 / p.r63 + 1 / p.r62) + gj, C(0)}};
  for (int c = 0; c < 3; c++) { int pv = c; for (int r = c + 1; r < 3; r++) if (std::hypot(A[r][c].re, A[r][c].im) > std::hypot(A[pv][c].re, A[pv][c].im)) pv = r; if (pv != c) for (int k = 0; k < 4; k++) std::swap(A[c][k], A[pv][k]);
    for (int r = c + 1; r < 3; r++) { const C m = A[r][c] / A[c][c]; for (int k = c; k < 4; k++) A[r][k] = A[r][k] - m * A[c][k]; } }
  C sol[3]; for (int c = 2; c >= 0; c--) { C v = A[c][3]; for (int k = c + 1; k < 3; k++) v = v - A[c][k] * sol[k]; sol[c] = v / A[c][c]; }
  const C M = sol[0] * hin; C N = M; for (int k = 0; k < 8; k++) N = N * ap(ldr[k]);
  const D m = clamp01(s.mod), Ra2 = std::max(1.0, p.r65 * m), Rb2 = std::max(1.0, p.r65 * (1 - m)), Rr = p.rdiv_hi + p.rdiv_lo, kd = p.rdiv_lo / Rr;
  const C y1 = j * C(p.c22, 0), y2 = j * C(p.c25, 0), a11 = y1 + C(1 / Rr + 1 / Ra2), a22 = y2 + C(1 / p.r51 + 1 / Rb2), b1 = y1 * M, b2 = y2 * N;
  const C wv = (b1 / (a11 * C(Ra2)) + b2 / (a22 * C(Rb2))) / (C(1 / Ra2 + 1 / Rb2 + 1 / p.r55) - one / (a11 * C(Ra2 * Ra2)) - one / (a22 * C(Rb2 * Rb2)));
  const C L = wv * C(Rr) / (C(Rr) + one / (j * C(p.c23, 0))) * C(kd);
  return std::hypot(L.re, L.im); }
} // namespace etl
