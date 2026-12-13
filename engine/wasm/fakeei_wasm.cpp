// C-Schnittstelle des FakeEi-MFC42-Kerns (mfc42_core.hpp) für WebAssembly: Stereo-Rechnung, Anzeige der Firmware, Frequenzgang wie im Plugin.
#include "fakeei_params.hpp"
using namespace fakeei;
static mfc::Unit *U = nullptr; static float bufL[8192], bufR[8192]; static bool trigOld = false; static double fsK = 48000, outG = 1, outCur = -1; static double tgtK[64], peakK[3], liveK[4], freqK[512], respK[512];
// tgtK[0 … P_COUNT−1]: Parameterwerte wie im Plugin (fakeei_params.hpp: Firmware-Regler 0 … 127, Potis 0 … 10, Wahlschalter als Nummer, LEVEL in dBu)
static mfc::Setting fromT() { return settingOf([](int i) { return tgtK[i]; }); }
// OUTPUT (dB) wie im Plugin: digitale Verstärkung nach dem Kern, 20 ms geglättet (ab 1.6; vorher wirkte P_OUT hier nicht, die Seite hat ihre eigene Lautstärke)
static double outT() { const double o = tgtK[P_OUT]; return std::pow(10.0, (std::isfinite(o) ? std::max(-24.0, std::min(24.0, o)) : 0) / 20); }
static double vinT() { double l = tgtK[P_LEVEL]; return vinOf(std::isfinite(l) ? std::max(0.0, std::min(30.0, l)) : 16); }
extern "C" {
// 1, wenn der Filterkanal ch (0 Mono, 1 Stereo) bei den Parametern in tgtK ohne Modulation von selbst schwingt
int fe_osc(int ch) { bool u = false; mfc::channelPole(mfc::Parts(), mfc::Fw(), fromT(), ch == 0 ? 0 : 1, &u); return u ? 1 : 0; }
float *fe_buffer_l() { return bufL; } float *fe_buffer_r() { return bufR; } double *fe_target_buffer() { return tgtK; } double *fe_peaks_buffer() { return peakK; }
double *fe_live_buffer() { return liveK; } double *fe_freq_buffer() { return freqK; } double *fe_resp_buffer() { return respK; }
// Grundstellung der Parameter in tgtK (die Seite überschreibt sie danach)
void fe_defaults() { for (int i = 0; i < P_COUNT; i++) tgtK[i] = PD[i].def; }
static double okFs(double fs) { return std::isfinite(fs) && fs >= 8000 && fs <= 384000 ? fs : 48000; }
void fe_init(double fs) { delete U; U = new mfc::Unit(); fsK = okFs(fs); U->snapVin(vinT()); U->init(fsK, 0, mfc::Parts(), fromT()); trigOld = tgtK[P_TRIG] >= 0.5; outG = outT(); outCur = -1; }
int fe_latency() { return mfc::Unit::LAT; }
// TRIGGER: jeder Übergang nach gedrückt startet die Hüllkurve, auch wenn das Loslassen vor dem nächsten Block kommt
// LEVEL gleitet ab 1.6 (20 ms) statt zu springen
void fe_set_target() { if (U) { U->setVin(vinT()); outG = outT(); U->setTarget(fromT()); const bool t = tgtK[P_TRIG] >= 0.5; if (t && !trigOld) U->trigger(); trigOld = t; } }
void fe_reset() { if (U) { U->snapVin(vinT()); U->reset(); U->snap(); } outCur = -1; }
// n Abtastwerte in bufL/bufR (±1 = vin) werden durch das Ergebnis ersetzt
void fe_process(int n) { if (n < 0) return; if (n > 8192) n = 8192; if (!U) { for (int i = 0; i < n; i++) bufL[i] = bufR[i] = 0; return; } U->process(bufL, bufR, n);
  double g = outCur < 0 ? outG : outCur; const double k = 1 - std::exp(-1.0 / (0.02 * fsK)); if (g == outG && g == 1) { outCur = g; return; }
  for (int i = 0; i < n; i++) { g += (outG - g) * k; bufL[i] = (float)(bufL[i] * g); bufR[i] = (float)(bufR[i] * g); } outCur = g; }
// peakK: 0 Eingang, Filterzellen und Summen, 1 Ausgang IC2 (Anteil der Grenze ±8 V, ab 1.6), 2 Phaser (ab 1.5: OTA-Strom / Iabc, X1 und Puffer / Grenze); liveK: 0 Tempo (BPM), 1 Modulation 0 … 1, 2 Phase der TAP-Leuchte 0 … 1 (Viertel bzw. LFO-Umlauf), 3 LFO-Rate (Hz)
void fe_take_peaks() { if (!U) { peakK[0] = peakK[1] = peakK[2] = 0; return; } U->takePeaks(peakK); liveK[0] = U->tempoNow; liveK[1] = U->modNow; liveK[2] = U->beatPhase(); liveK[3] = U->clockHz(); }
// n Frequenzen aus freqK → respK in dB: Filterkanal ch (0 Mono, 1 Stereo) mit Ausgangs-EQ, 0 dB = Filter aus und EQ in der Mitte bei 1 kHz; ch = 2: nur EQ
// Der Rasterpunkt, der der Polfrequenz am nächsten liegt, wird auf sie gelegt (mfc::snapPole; freqK wird dabei geändert): Resonanzspitzen und Kerben vollständig
void fe_plot(int n, int ch) { if (n < 0) return; if (n > 512) n = 512; const mfc::Setting s = fromT(); mfc::Parts v; mfc::Fw fw; const double e0 = std::abs(mfc::Eq::resp(v, 0.5, 0.5, 1000));
  if (ch == 0 || ch == 1) mfc::snapPole(freqK, n, mfc::channelPole(v, fw, s, ch));
  for (int i = 0; i < n; i++) { const double f = freqK[i]; if (!(std::isfinite(f) && f > 0)) { respK[i] = -600; continue; }
    double m = std::abs(mfc::Eq::resp(v, s.hi, s.lo, f)) / e0; if (ch == 0 || ch == 1) m *= std::abs(mfc::response(v, fw, s, ch, f)); respK[i] = 20 * std::log10(m + 1e-30); } }
}
