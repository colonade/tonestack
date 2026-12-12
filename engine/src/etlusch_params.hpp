// Parameter des Etlusch (gemeinsam für Plugin, Oberfläche und WebAssembly-Kern). Potis 0 … 10 wie am Gerät, Trimmer in ihren Einheiten.
// Reihenfolge = Parameterkennung (Zustand „Nummer=Wert“): nur hinten anfügen.
#pragma once
#include "etlusch_core.hpp"
namespace etlusch {
enum { P_AMP, P_PER, P_FB, P_MOD, P_MAN, P_RESO, P_LOWLIM, P_RANGE, P_CX, P_OUTS, P_LEVEL, P_OUT, P_QUAL, P_COUNT };
struct PDef { const char *name; double lo, hi, def; const char *const *names; int nn; int kind; };   // kind: 0 Zahl, 2 Poti 0 … 10
static const char *N_MAN[] = {"LFO", "Manual"};
static const char *N_CX[] = {"10 nF", "15 nF", "22 nF", "33 nF", "47 nF"};
static const double CXV[] = {10e-9, 15e-9, 22e-9, 33e-9, 47e-9};
// Ausgänge: 2 ab 1.1 (Grundwert) echtes Stereo, L und R je ein Signalweg
static const char *N_OUTS[] = {"Mix on both outputs", "As the unit: L mix, R dry", "True stereo"};
static const char *N_QUAL[] = {"2x oversampling", "4x oversampling"};
static const PDef PD[P_COUNT] = {
  {"Phasing amplitude", 0, 10, 6, 0, 0, 2}, {"Osc. period", 0, 10, 5, 0, 0, 2}, {"Feedback", 0, 10, 3, 0, 0, 2}, {"Modulation", 0, 10, 5, 0, 0, 2},
  {"Mode", 0, 1, 0, N_MAN, 2, 0},
  {"Reso trim R60 (kOhm)", 10, 470, 47, 0, 0, 0}, {"Lowlim trim", 0, 10, 6.2, 0, 0, 2}, {"Range trim R21 (Ohm)", 0, 1000, 470, 0, 0, 0},
  {"Allpass capacitors", 0, 4, 2, N_CX, 5, 0}, {"Outputs", 0, 2, 2, N_OUTS, 3, 0},
  {"Level: 0 dBFS = dBu at the input", -20, 20, 0, 0, 0, 0}, {"Output level (dB)", -24, 24, 0, 0, 0, 0},
  {"Quality", 0, 1, 0, N_QUAL, 2, 0} };
// Parameterwerte (v(i) = Wert des Parameters i in seinen Einheiten) → Einstellung des Rechenkerns
template <class F> inline etl::Setting settingOf(F v) { etl::Setting s; auto x = [&](int i) { double y = v(i); if (!std::isfinite(y)) y = PD[i].def; return std::max(PD[i].lo, std::min(PD[i].hi, y)); };
  auto e = [&](int i) { return (int)std::lround(x(i)); };
  s.amp = x(P_AMP) / 10; s.period = x(P_PER) / 10; s.feedback = x(P_FB) / 10; s.mod = x(P_MOD) / 10; s.manual = e(P_MAN) == 1;
  s.reso = x(P_RESO) * 1e3; s.lowlim = x(P_LOWLIM) / 10; s.range = x(P_RANGE); s.cx = CXV[e(P_CX)]; s.outs = e(P_OUTS); s.qual = e(P_QUAL); return s; }
inline double vinOf(double dbu) { return 0.7746 * std::pow(10.0, dbu / 20) * std::sqrt(2.0); }   // 0 dBFS in Volt Spitze an der Eingangsbuchse
// Frequenz des LFO (Hz) bei OSC. PERIOD x (0 … 1), gerechnet: Hub des Dreiecks (13/22)·(U3 hoch − U3 tief), Ladestrom je Halbperiode
// (U3 − Vref)/(R8 + R9 + R24∥R25) · R24/(R24 + R25) in C8; dazu das Glied R8/C7 (τ): nach jedem Umschalten fehlt die Ladung, die einem Strom über
// (U3 hoch − U3 tief)/(U3 − Vref)·τ entspricht (etluschtest vergleicht mit dem Kern)
inline double lfoHz(double x) { const etl::Parts p; const etl::Est e; const double vref = p.vcc * p.r12 / (p.r12 + p.r13), r25 = std::max(1.0, p.r25 * etl::taper(etl::clamp01(x), 0.15));
  const double rp = p.r24 * r25 / (p.r24 + r25), ra = p.r9 + rp, dV = p.r10 / p.r7 * (e.u3_hi - e.u3_lo), k = p.r24 / (p.r24 + r25) / (p.r8 + ra);
  const double T = p.c8 * dV * (1 / ((e.u3_hi - vref) * k) + 1 / ((vref - e.u3_lo) * k)) + p.c7 * p.r8 * ra / (p.r8 + ra) * (e.u3_hi - e.u3_lo) * (1 / (e.u3_hi - vref) + 1 / (vref - e.u3_lo)); return 1 / T; }
}
