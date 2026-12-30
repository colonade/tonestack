// Parameter des Mothers Drummer (gemeinsam für Plugin und Oberfläche; Rechenkern dfam_core.hpp). Potis 0 … 10 wie der Reglerweg,
// beidseitige −5 … +5, PITCH in Volt (±5), VELOCITY in Volt (0 … 5). Reihenfolge = Parameterkennung (Zustand „Nummer=Wert“): nur hinten anfügen.
#pragma once
#include "dfam_core.hpp"
#include <cstdio>
namespace mothers {
enum { P_VCO1, P_VCO2, P_WAVE1, P_WAVE2, P_SYNC, P_FM, P_EG1, P_EG2, P_VCODEC, P_SEQPITCH,
       P_LVL1, P_LVLN, P_LVL2,
       P_CUT, P_RES, P_HP, P_VCFDEC, P_VCFEG, P_VCFMOD,
       P_VCADEC, P_VCAEG, P_VOL,
       P_TEMPO, P_RUN,
       P_PITCH1, P_VEL1 = P_PITCH1 + 8,
       P_PATCH0 = P_VEL1 + 8,                        // 15 Eingänge des Patchfelds in der Reihenfolge dfam::In
       P_CLOCK = P_PATCH0 + dfam::N_IN, P_OUT, P_QUAL, P_COUNT };
struct PDef { const char *name; double lo, hi, def; const char *const *names; int nn; int kind; };   // kind: 0 Zahl, 2 Poti 0 … 10, 3 beidseitig −5 … +5
static const char *N_WAVE[] = {"Triangle", "Square"};
static const char *N_ONOFF[] = {"Off", "On"};
static const char *N_SEQP[] = {"VCO 1&2", "Off", "VCO 2"};
static const char *N_MODE[] = {"LP", "HP"};
static const char *N_VCAEG[] = {"Slow", "Fast"};
static const char *N_RUN[] = {"Stop", "Run"};
static const char *N_SRC[] = {"-", "VCA", "VCA EG", "VCF EG", "VCO EG", "VCO 1", "VCO 2", "Trigger", "Velocity", "Pitch", "Audio input"};
static const char *N_CLOCK[] = {"Internal (TEMPO)", "Host tempo, 1/16 notes"};
static const char *N_QUAL[] = {"2x oversampling", "4x oversampling"};
#define MD_SRC(n) {n, 0, 9, 0, N_SRC, 10, 0}
static const PDef PD[P_COUNT] = {
  {"VCO 1 frequency", 0, 10, 5, 0, 0, 2}, {"VCO 2 frequency", 0, 10, 5, 0, 0, 2}, {"VCO 1 wave", 0, 1, 0, N_WAVE, 2, 0}, {"VCO 2 wave", 0, 1, 0, N_WAVE, 2, 0},
  {"Hard sync", 0, 1, 0, N_ONOFF, 2, 0}, {"1-2 FM amount", 0, 10, 0, 0, 0, 2}, {"VCO 1 EG amount", -5, 5, 0, 0, 0, 3}, {"VCO 2 EG amount", -5, 5, 0, 0, 0, 3},
  {"VCO decay", 0, 10, 3, 0, 0, 2}, {"Seq pitch mod", 0, 2, 0, N_SEQP, 3, 0},
  {"VCO 1 level", 0, 10, 7, 0, 0, 2}, {"Noise / ext level", 0, 10, 0, 0, 0, 2}, {"VCO 2 level", 0, 10, 0, 0, 0, 2},
  {"Cutoff", 0, 10, 7, 0, 0, 2}, {"Resonance", 0, 10, 2, 0, 0, 2}, {"Filter mode", 0, 1, 0, N_MODE, 2, 0}, {"VCF decay", 0, 10, 3, 0, 0, 2},
  {"VCF EG amount", -5, 5, 1.5, 0, 0, 3}, {"Noise / VCF mod", 0, 10, 0, 0, 0, 2},
  {"VCA decay", 0, 10, 4, 0, 0, 2}, {"VCA EG", 0, 1, 1, N_VCAEG, 2, 0}, {"Volume", 0, 10, 7, 0, 0, 2},
  {"Tempo", 0, 10, 3.3, 0, 0, 2}, {"Run / stop", 0, 1, 0, N_RUN, 2, 0},
  {"Pitch 1 (V)", -5, 5, 0, 0, 0, 0}, {"Pitch 2 (V)", -5, 5, 0, 0, 0, 0}, {"Pitch 3 (V)", -5, 5, 0, 0, 0, 0}, {"Pitch 4 (V)", -5, 5, 0, 0, 0, 0},
  {"Pitch 5 (V)", -5, 5, 0, 0, 0, 0}, {"Pitch 6 (V)", -5, 5, 0, 0, 0, 0}, {"Pitch 7 (V)", -5, 5, 0, 0, 0, 0}, {"Pitch 8 (V)", -5, 5, 0, 0, 0, 0},
  {"Velocity 1 (V)", 0, 5, 5, 0, 0, 0}, {"Velocity 2 (V)", 0, 5, 5, 0, 0, 0}, {"Velocity 3 (V)", 0, 5, 5, 0, 0, 0}, {"Velocity 4 (V)", 0, 5, 5, 0, 0, 0},
  {"Velocity 5 (V)", 0, 5, 5, 0, 0, 0}, {"Velocity 6 (V)", 0, 5, 5, 0, 0, 0}, {"Velocity 7 (V)", 0, 5, 5, 0, 0, 0}, {"Velocity 8 (V)", 0, 5, 5, 0, 0, 0},
  MD_SRC("Patch: Trigger in"), MD_SRC("Patch: VCA CV in"), MD_SRC("Patch: Velocity in"), MD_SRC("Patch: VCA decay in"),
  {"Patch: Ext audio in", 0, 10, 0, N_SRC, 11, 0},
  MD_SRC("Patch: VCF decay in"), MD_SRC("Patch: Noise level in"), MD_SRC("Patch: VCO decay in"), MD_SRC("Patch: VCF mod in"), MD_SRC("Patch: VCO 1 CV in"),
  MD_SRC("Patch: 1-2 FM amount in"), MD_SRC("Patch: VCO 2 CV in"), MD_SRC("Patch: Tempo in"), MD_SRC("Patch: Run/stop in"), MD_SRC("Patch: Adv/clock in"),
  {"Clock", 0, 1, 0, N_CLOCK, 2, 0}, {"Output level (dB)", -24, 24, 0, 0, 0, 0}, {"Quality", 0, 1, 0, N_QUAL, 2, 0} };
#undef MD_SRC
// Parameterwerte (v(i) in den Einheiten des Parameters) → Einstellung des Rechenkerns. Der Lauf (P_RUN) ist ein Ereignis, kein Teil der Einstellung.
template <class F> inline dfam::Setting settingOf(F v) { dfam::Setting s; auto x = [&](int i) { double y = v(i); if (!std::isfinite(y)) y = PD[i].def; return std::max(PD[i].lo, std::min(PD[i].hi, y)); };
  auto e = [&](int i) { return (int)std::lround(x(i)); };
  s.vco1 = x(P_VCO1) / 10; s.vco2 = x(P_VCO2) / 10; s.wave1 = e(P_WAVE1); s.wave2 = e(P_WAVE2); s.sync = e(P_SYNC) == 1; s.fm = x(P_FM) / 10; s.eg1 = x(P_EG1) / 5; s.eg2 = x(P_EG2) / 5;
  s.vcoDecay = x(P_VCODEC) / 10; s.seqPitch = e(P_SEQPITCH); s.lvl1 = x(P_LVL1) / 10; s.lvlN = x(P_LVLN) / 10; s.lvl2 = x(P_LVL2) / 10;
  s.cutoff = x(P_CUT) / 10; s.res = x(P_RES) / 10; s.hp = e(P_HP) == 1; s.vcfDecay = x(P_VCFDEC) / 10; s.vcfEg = x(P_VCFEG) / 5; s.vcfMod = x(P_VCFMOD) / 10;
  s.vcaDecay = x(P_VCADEC) / 10; s.vcaFast = e(P_VCAEG) == 1; s.volume = x(P_VOL) / 10; s.tempo = x(P_TEMPO) / 10;
  for (int i = 0; i < 8; i++) { s.pitch[i] = x(P_PITCH1 + i) / 5; s.vel[i] = x(P_VEL1 + i) / 5; }
  for (int i = 0; i < dfam::N_IN; i++) { const int k = e(P_PATCH0 + i); s.patch[i] = k == 0 ? dfam::SRC_NONE : k == 10 ? dfam::SRC_EXT : k - 1; }
  s.hostClock = e(P_CLOCK) == 1; s.qual = e(P_QUAL); return s; }
// Bedeutung der Reglerstellung (für Parametertext und Statuszeile); Schätzungen des Kerns sind mit „est.“ gekennzeichnet
inline double tempoHz(double v) { const dfam::Spec sp; return sp.tempo_lo * std::pow(sp.tempo_hi / sp.tempo_lo, dfam::clamp01(v / 10)); }
inline double cutoffHz(double v) { const dfam::Spec sp; return sp.cut_lo * std::pow(sp.cut_hi / sp.cut_lo, dfam::clamp01(v / 10)); }
inline double vcoHz(double v) { const dfam::Spec sp; const dfam::Est e; return e.vco_f0 * std::pow(2.0, (dfam::clamp01(v / 10) - 0.5) * sp.vco_oct); }
inline double decayS(int id, double v) { const dfam::Spec sp; const dfam::Est e; const double lo = id == P_VCFDEC ? sp.vcf_dec_lo : e.dec_lo, hi = id == P_VCFDEC ? sp.vcf_dec_hi : e.dec_hi;
  return lo * std::pow(hi / lo, dfam::clamp01(v / 10)); }
inline void meaning(int id, double v, char *b, size_t n) {
  auto hz = [&](double f, const char *suf) { if (f >= 1000) std::snprintf(b, n, "%.2f kHz%s", f / 1000, suf); else if (f >= 10) std::snprintf(b, n, "%.1f Hz%s", f, suf); else std::snprintf(b, n, "%.2f Hz%s", f, suf); };
  auto sec = [&](double t, const char *suf) { if (t < 1) std::snprintf(b, n, "%.0f ms%s", t * 1000, suf); else std::snprintf(b, n, "%.2f s%s", t, suf); };
  b[0] = 0;
  switch (id) {
    case P_VCO1: case P_VCO2: hz(vcoHz(v), ", est."); break;
    case P_CUT: hz(cutoffHz(v), ""); break;
    case P_VCFDEC: sec(decayS(id, v), ""); break;
    case P_VCODEC: case P_VCADEC: sec(decayS(id, v), ", est."); break;
    case P_TEMPO: { const double f = tempoHz(v); std::snprintf(b, n, f >= 10 ? "%.1f steps/s, %.0f BPM" : "%.2f steps/s, %.1f BPM", f, f * 15); break; }
    default: break; } }
}
