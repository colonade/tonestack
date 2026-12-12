// C-Schnittstelle des Etlusch-Kerns (etlusch_core.hpp) für WebAssembly: Stereo-Rechnung (echtes Stereo: L und R je ein Signalweg; oder ein Eingang (L+R)/2 wie am Gerät), Anzeige der Lampen,
// Frequenzgang wie im Plugin (beim augenblicklichen Zustand der Fotowiderstände).
#include "etlusch_params.hpp"
using namespace etlusch;
static etl::Unit *U = nullptr; static float bufL[8192], bufR[8192]; static double tgtK[64], peakK[2], liveK[10], freqK[512], respK[512];
// tgtK[0 … P_COUNT−1]: Parameterwerte wie im Plugin (etlusch_params.hpp: Potis 0 … 10, Trimmer in kΩ/Ω, Wahlschalter als Nummer, LEVEL in dBu)
static etl::Setting fromT() { return settingOf([](int i) { return tgtK[i]; }); }
static double vinT() { double l = tgtK[P_LEVEL]; return vinOf(std::isfinite(l) ? std::max(-20.0, std::min(20.0, l)) : 0); }
extern "C" {
float *et_buffer_l() { return bufL; } float *et_buffer_r() { return bufR; } double *et_target_buffer() { return tgtK; } double *et_peaks_buffer() { return peakK; }
double *et_live_buffer() { return liveK; } double *et_freq_buffer() { return freqK; } double *et_resp_buffer() { return respK; }
// Grundstellung der Parameter in tgtK (die Seite überschreibt sie danach)
void et_defaults() { for (int i = 0; i < P_COUNT; i++) tgtK[i] = PD[i].def; }
static double okFs(double fs) { return std::isfinite(fs) && fs >= 8000 && fs <= 384000 ? fs : 48000; }
void et_init(double fs) { delete U; U = new etl::Unit(); U->vin = vinT(); U->init(okFs(fs), 0, etl::Parts(), etl::Est(), fromT()); }
int et_latency() { return etl::Unit::LAT; }
void et_set_target() { if (U) { U->vin = vinT(); U->setTarget(fromT()); } }
void et_reset() { if (U) { U->reset(); U->snap(); } }
// n Abtastwerte in bufL/bufR (±1 = vin) werden durch das Ergebnis ersetzt
void et_process(int n) { if (n < 0) return; if (n > 8192) n = 8192; if (U) U->process(bufL, bufR, n); else for (int i = 0; i < n; i++) bufL[i] = bufR[i] = 0; }
// Steuerteil n Abtastwerte ohne Audio weiterrechnen (Lampe und LFO laufen, z. B. für die Anzeige ohne Wiedergabe)
// Frequenz des LFO (Hz) bei OSC. PERIOD x (0 … 1)
double et_lfo_hz(double x) { return lfoHz(etl::clamp01(x)); }
void et_idle(int n) { if (U && n > 0) U->idle(n); }
// peakK: 0 Eingangsstufe U6, 1 Ausgang L (Anteil der Grenze ±13 V); liveK: 0 Licht der Lampen (bezogen auf Nennhelligkeit), 1 … 8 Fotowiderstände (Ω), 9 LFO-Frequenz (Hz)
void et_take_peaks() { if (!U) { peakK[0] = peakK[1] = 0; for (double &x : liveK) x = 0; return; } U->takePeaks(peakK); liveK[0] = U->lampLight(); for (int k = 0; k < 8; k++) liveK[1 + k] = U->ctl.ldr[k];
  liveK[9] = lfoHz(etl::clamp01(tgtK[P_PER] / 10)); }
// Frequenzgang von der Eingangs- zur Ausgangsbuchse L in dB (0 dB = gleiche Spannung) bei den Parametern in tgtK für n Frequenzen aus freqK → respK;
// Fotowiderstände: liveK[1 … 8] (aus et_take_peaks) oder, wenn ldrFrom = 1, die des Kerns (et_init nötig); mod0 = 1: MODULATION 0 (trocken)
void et_plot(int n, int ldrFrom, int mod0) { if (n < 0) return; if (n > 512) n = 512; etl::Setting s = fromT(); if (mod0) s.mod = 0; const etl::Parts p; const etl::Est e; double l[8];
  for (int k = 0; k < 8; k++) { const double r = ldrFrom == 1 && U ? U->ctl.ldr[k] : liveK[1 + k]; l[k] = std::isfinite(r) && r > 0 ? r : e.ldr_max; }
  for (int i = 0; i < n; i++) { const double f = freqK[i]; if (!(std::isfinite(f) && f > 0)) { respK[i] = -600; continue; } respK[i] = 20 * std::log10(etl::respL(p, e, s, l, f) + 1e-30); } }
}
