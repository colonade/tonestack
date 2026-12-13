// Parameter der FakeEi MFC42 (gemeinsam für Plugin, Oberfläche und WebAssembly-Kern). Firmware-Regler wie am Gerät 0 … 127, analoge Potis 0 … 10.
// Reihenfolge = Parameterkennung (Zustand „Nummer=Wert“): nur hinten anfügen.
#pragma once
#include "mfc42_core.hpp"
namespace fakeei {
enum { P_MCUT, P_MRES, P_MLEV, P_PAN, P_MPOLE, P_MTYPE, P_SCUT, P_SRES, P_SLEV, P_SPOLE, P_STYPE, P_LINK, P_INV,
       P_MODE, P_WAVE, P_DEST, P_TCUT, P_TRES, P_DEPTH, P_RATE, P_LRPH, P_ATT, P_DEC, P_SUS, P_REL, P_TRIG,
       P_CLK, P_TEMPO, P_BEAT, P_TRIP, P_PHON, P_PHSPD, P_PHDEP, P_DISON, P_DISOUT, P_MINP, P_SINP, P_HIGH, P_LOW, P_MAIN, P_ROUTE, P_LEVEL, P_OUT, P_QUAL, P_BYPASS, P_COUNT };
struct PDef { const char *name; double lo, hi, def; const char *const *names; int nn; int kind; };   // kind: 0 Zahl, 1 Firmware 0 … 127, 2 Poti 0 … 10
static const char *N_ONOFF[] = {"Off", "On"};
static const char *N_MPOLE[] = {"Off", "2-pole", "4-pole", "8-pole"};
static const char *N_SPOLE[] = {"Off", "2-pole", "4-pole"};
static const char *N_TYPE[] = {"Low pass", "High pass", "Band pass", "Notch"};
static const char *N_MODE[] = {"Off", "LFO", "Envelope"};
static const char *N_WAVE[] = {"Triangle", "Square", "Sawtooth", "Random"};
static const char *N_DEST[] = {"Mono channel", "Stereo channel"};
static const char *N_CLK[] = {"Rate (free)", "Tempo (BPM, tap)", "Host tempo"};
static const char *N_BEAT[] = {"2/1 (breve)", "1/1", "1/2", "1/4", "1/8", "1/16"};
static const char *N_ROUTE[] = {"Stereo channel", "Mono channel (L+R)/2", "Both channels"};
static const char *N_QUAL[] = {"2x oversampling", "4x oversampling"};
static const PDef PD[P_COUNT] = {
  {"Mono cutoff", 0, 127, 96, 0, 0, 1}, {"Mono resonance", 0, 127, 24, 0, 0, 1}, {"Mono level", 0, 127, 127, 0, 0, 1}, {"Mono pan", 0, 127, 64, 0, 0, 1},
  {"Mono poles", 0, 3, 1, N_MPOLE, 4, 0}, {"Mono filter type", 0, 3, 0, N_TYPE, 4, 0},
  {"Stereo cutoff", 0, 127, 96, 0, 0, 1}, {"Stereo resonance", 0, 127, 24, 0, 0, 1}, {"Stereo level", 0, 127, 127, 0, 0, 1},
  {"Stereo poles", 0, 2, 1, N_SPOLE, 3, 0}, {"Stereo filter type", 0, 3, 0, N_TYPE, 4, 0}, {"Link (stereo cutoff follows mono)", 0, 1, 0, N_ONOFF, 2, 0}, {"Invert cutoff (with link)", 0, 1, 0, N_ONOFF, 2, 0},
  {"Modulation", 0, 2, 0, N_MODE, 3, 0}, {"LFO wave", 0, 3, 0, N_WAVE, 4, 0}, {"Destination", 0, 1, 1, N_DEST, 2, 0}, {"Modulate cutoff", 0, 1, 1, N_ONOFF, 2, 0}, {"Modulate resonance", 0, 1, 0, N_ONOFF, 2, 0},
  {"Depth (64 = none)", 0, 127, 96, 0, 0, 1}, {"Rate (free clock)", 0, 127, 64, 0, 0, 1}, {"L-R phase", 0, 127, 0, 0, 0, 1},
  {"Attack", 0, 127, 20, 0, 0, 1}, {"Decay", 0, 127, 50, 0, 0, 1}, {"Sustain", 0, 127, 64, 0, 0, 1}, {"Release", 0, 127, 50, 0, 0, 1}, {"Trigger", 0, 1, 0, N_ONOFF, 2, 0},
  {"Clock", 0, 2, 2, N_CLK, 3, 0}, {"Tempo (BPM)", 30, 300, 120, 0, 0, 0}, {"Beat", 0, 5, 3, N_BEAT, 6, 0}, {"Triplet", 0, 1, 0, N_ONOFF, 2, 0},
  {"Phaser", 0, 1, 0, N_ONOFF, 2, 0}, {"Phaser speed", 0, 127, 50, 0, 0, 1}, {"Phaser depth", 0, 127, 80, 0, 0, 1},
  {"Distortion", 0, 1, 0, N_ONOFF, 2, 0}, {"Distortion output", 0, 127, 80, 0, 0, 1},
  {"Mono input", 0, 10, 10, 0, 0, 2}, {"Stereo input", 0, 10, 10, 0, 0, 2}, {"EQ high", 0, 10, 5, 0, 0, 2}, {"EQ low", 0, 10, 5, 0, 0, 2}, {"Main volume", 0, 10, 6, 0, 0, 2},
  {"Input routing", 0, 2, 0, N_ROUTE, 3, 0}, {"Level: 0 dBFS = dBu at the inputs", 0, 30, 16, 0, 0, 0}, {"Output level (dB)", -24, 24, 0, 0, 0, 0},
  {"Quality", 0, 1, 1, N_QUAL, 2, 0}, {"Bypass", 0, 1, 0, N_ONOFF, 2, 0} };
// Quality: Grundwert ab 1.6 4× (Distortion und Filter bei hohen Eckfrequenzen sauberer); ein Zustand ohne diesen Eintrag (vor Quality gespeichert) lädt 2×.
// Bypass (ab 1.6): Plugin-Hülle (Eingang um die Laufzeit verzögert, 5 ms umgeblendet), nicht Teil der Einstellung des Rechenkerns
// Parameterwerte (v(i) = Wert des Parameters i in seinen Einheiten) → Einstellung des Rechenkerns
// TEMPO in ganzen BPM wie die Anzeige des Geräts (ab 1.6; vorher stufenlos).
// Firmware-Regler 0 … 127 stufenlos (ab 1.4; vorher auf ganze Werte gerundet wie die Anzeige im Testmodus): am Gerät laufen CUTOFF und die anderen
// Regler glatt durch, gestuft ist nur der 12-Bit-DAC (Rückmeldung eines Besitzers des Originals)
template <class F> inline mfc::Setting settingOf(F v) { mfc::Setting s; auto g = [&](int i, double k) { double x = v(i); if (!std::isfinite(x)) x = PD[i].def; return std::max(0.0, std::min(1.0, x / k)); }; auto f = [&](int i) { return g(i, 127); }; auto a = [&](int i) { return g(i, 10); };
  auto e = [&](int i) { double x = v(i); if (!std::isfinite(x)) x = PD[i].def; return std::max((int)PD[i].lo, std::min((int)PD[i].hi, (int)std::lround(x))); };
  s.mcut = f(P_MCUT); s.mres = f(P_MRES); s.mlev = f(P_MLEV); s.pan = f(P_PAN); s.mpole = e(P_MPOLE); s.mtype = e(P_MTYPE);
  s.scut = f(P_SCUT); s.sres = f(P_SRES); s.slev = f(P_SLEV); s.spole = e(P_SPOLE); s.stype = e(P_STYPE); s.link = e(P_LINK); s.inv = e(P_INV);
  s.mode = e(P_MODE); s.wave = e(P_WAVE); s.dest = e(P_DEST); s.tcut = e(P_TCUT); s.tres = e(P_TRES); s.depth = f(P_DEPTH); s.rate = f(P_RATE); s.lrph = f(P_LRPH);
  s.a = f(P_ATT); s.d = f(P_DEC); s.s = f(P_SUS); s.r = f(P_REL); s.trig = e(P_TRIG); s.clk = e(P_CLK); { double t = v(P_TEMPO); s.tempo = std::isfinite(t) ? std::max(30.0, std::min(300.0, std::round(t))) : 120; } s.beat = e(P_BEAT); s.trip = e(P_TRIP);
  s.phon = e(P_PHON); s.phspd = f(P_PHSPD); s.phdep = f(P_PHDEP); s.dison = e(P_DISON); s.disout = f(P_DISOUT);
  s.minp = a(P_MINP); s.sinp = a(P_SINP); s.hi = a(P_HIGH); s.lo = a(P_LOW); s.main = a(P_MAIN); s.route = e(P_ROUTE); s.qual = e(P_QUAL); return s; }
inline double vinOf(double dbu) { return 0.7746 * std::pow(10.0, dbu / 20) * std::sqrt(2.0); }   // 0 dBFS in Volt Spitze an den Eingangsbuchsen
}
