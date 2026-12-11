// C-Schnittstelle des FakeEi-MFC42-Kerns (mfc42_core.hpp) für WebAssembly: Stereo-Rechnung, Anzeige der Firmware, Frequenzgang wie im Plugin.
#include "fakeei_params.hpp"
using namespace fakeei;
static mfc::Unit *U = nullptr; static float bufL[8192], bufR[8192]; static double tgtK[64], peakK[2], liveK[4], freqK[512], respK[512];
// tgtK[0 … P_COUNT−1]: Parameterwerte wie im Plugin (fakeei_params.hpp: Firmware-Regler 0 … 127, Potis 0 … 10, Wahlschalter als Nummer, LEVEL in dBu)
static mfc::Setting fromT() { return settingOf([](int i) { return tgtK[i]; }); }
static double vinT() { double l = tgtK[P_LEVEL]; return vinOf(std::isfinite(l) ? std::max(0.0, std::min(30.0, l)) : 16); }
extern "C" {
float *fe_buffer_l() { return bufL; } float *fe_buffer_r() { return bufR; } double *fe_target_buffer() { return tgtK; } double *fe_peaks_buffer() { return peakK; }
double *fe_live_buffer() { return liveK; } double *fe_freq_buffer() { return freqK; } double *fe_resp_buffer() { return respK; }
// Grundstellung der Parameter in tgtK (die Seite überschreibt sie danach)
void fe_defaults() { for (int i = 0; i < P_COUNT; i++) tgtK[i] = PD[i].def; }
static double okFs(double fs) { return std::isfinite(fs) && fs >= 8000 && fs <= 384000 ? fs : 48000; }
void fe_init(double fs) { delete U; U = new mfc::Unit(); U->vin = vinT(); U->init(okFs(fs), 2, mfc::Parts(), fromT()); }
int fe_latency() { return mfc::Unit::LAT; }
void fe_set_target() { if (U) { U->vin = vinT(); U->setTarget(fromT()); } }
void fe_reset() { if (U) { U->reset(); U->snap(); } }
// n Abtastwerte in bufL/bufR (±1 = vin) werden durch das Ergebnis ersetzt
void fe_process(int n) { if (n < 0) return; if (n > 8192) n = 8192; if (U) U->process(bufL, bufR, n); else for (int i = 0; i < n; i++) bufL[i] = bufR[i] = 0; }
// peakK: 0 Filterzellen, 1 Ausgang IC2 (Anteil der Grenze ±7,5 V); liveK: 0 Tempo (BPM), 1 Modulation 0 … 1, 2 Phase der TAP-Leuchte 0 … 1 (Viertel bzw. LFO-Umlauf), 3 LFO-Rate (Hz)
void fe_take_peaks() { if (!U) { peakK[0] = peakK[1] = 0; return; } U->takePeaks(peakK); liveK[0] = U->tempoNow; liveK[1] = U->modNow; liveK[2] = U->beatPhase(); liveK[3] = U->clockHz(); }
// n Frequenzen aus freqK → respK in dB: Filterkanal ch (0 Mono, 1 Stereo) mit Ausgangs-EQ, 0 dB = Filter aus und EQ in der Mitte bei 1 kHz; ch = 2: nur EQ
void fe_plot(int n, int ch) { if (n < 0) return; if (n > 512) n = 512; const mfc::Setting s = fromT(); mfc::Parts v; mfc::Fw fw; const double e0 = std::abs(mfc::Eq::resp(v, 0.5, 0.5, 1000));
  for (int i = 0; i < n; i++) { const double f = freqK[i]; if (!(std::isfinite(f) && f > 0)) { respK[i] = -600; continue; }
    double m = std::abs(mfc::Eq::resp(v, s.hi, s.lo, f)) / e0; if (ch == 0 || ch == 1) m *= std::abs(mfc::response(v, fw, s, ch, f)); respK[i] = 20 * std::log10(m + 1e-30); } }
}
