// C-Schnittstelle des SVT-3PRO-Kerns für WebAssembly: Verstärker (Wiedergabe) und eine zweite Instanz nur für den Frequenzgang
#include "svt3_core.hpp"
using namespace svt3;
static Amp *A = nullptr; static Core *P = nullptr; static float bufS[8192]; static double tgtS[26], peakS[8], freqS[512], respS[512];
// tgtS = 0 gain, 1 bass, 2 mid, 3 treble, 4 master, 5 tube gain (0…1), 6 frequency (0…4 = 220 Hz … 3 kHz), 7 bright, 8 −15 dB, 9 ultra hi, 10 ultra lo, 11 Grafik-EQ ein,
// 12…20 Bänder 33 Hz … 9 kHz (0…1, 0,5 = Raste), 21 LEVEL (0…1), 22 Last (0 = 4 Ω, 1 = 8 Ω), 23 Kennlinie MIDRANGE (0 linear, 1 „30 %“ in der Mitte),
// 24 vin (V Spitze bei 0 dBFS), 25 Lautsprecher (8 × 10" geschlossen, geschätzt; 0 aus, 1 an)
static double unit(double x, double d) { return std::isfinite(x) ? std::min(1.0, std::max(0.0, x)) : d; }
static Setting fromT() { Setting s; s.gain = unit(tgtS[0], 0.5); s.bass = unit(tgtS[1], 0.5); s.mid = unit(tgtS[2], 0.5); s.treb = unit(tgtS[3], 0.5); s.master = unit(tgtS[4], 0.5); s.tgain = unit(tgtS[5], 1.0);
  s.freq = std::isfinite(tgtS[6]) ? std::max(0, std::min(4, (int)std::lround(tgtS[6]))) : 2; s.bright = tgtS[7] > 0.5; s.pad = tgtS[8] > 0.5; s.uhi = tgtS[9] > 0.5; s.ulo = tgtS[10] > 0.5; s.eq = tgtS[11] > 0.5;
  for (int i = 0; i < 9; i++) s.geq[i] = unit(tgtS[12 + i], 0.5); s.level = unit(tgtS[21], 0.5); s.load = tgtS[22] > 0.5 ? 1 : 0; s.midtp = tgtS[23] > 0.5 ? 1 : 0; return s; }
extern "C" {
float *s3_buffer() { return bufS; } double *s3_target_buffer() { return tgtS; } double *s3_peaks_buffer() { return peakS; } double *s3_freq_buffer() { return freqS; } double *s3_resp_buffer() { return respS; }
void s3_init(double fs) { delete A; A = new Amp(); A->vin = 0.1; A->power = true; A->spk = tgtS[25] > 0.5; A->init(fs, 1, Parts(), fromT()); }
int s3_latency() { return A ? A->latency() : 0; }
void s3_set_target() { if (!A) return; A->setTarget(fromT()); double vin = tgtS[24]; A->vin = std::isfinite(vin) && vin > 0 ? vin : 0.1; A->spk = tgtS[25] > 0.5; }
void s3_process(int n) { if (n < 0) return; if (n > 8192) n = 8192; if (A) A->process(bufS, n); else for (int i = 0; i < n; i++) bufS[i] = 0; }
// peakS: 0 V1A, 1 V1B, 2 V2B (Gitterhub, 1 = Gitter erreicht 0 V), 3 FX SEND (1 = ±14 V), 4 Endstufe V1A, 5 PEAK-LED (mittlere Helligkeit 0 … 1), 6 Spitzenspannung an der Last (V), 7 Volt bei 0 dBFS
void s3_take_peaks() { if (!A) return; A->takePeaks(peakS); peakS[6] = A->takeOut(); peakS[7] = A->vfs(); }
// Frequenzgang (Kleinsignal im Arbeitspunkt der Einstellung beim Aufruf): eigene Instanz, einmal eingeschwungen
void s3_plot_init(double fs) { delete P; P = nullptr; Amp *a = new Amp(); a->init(fs, 1, Parts(), fromT()); P = new Core(a->c); delete a; }
// n Frequenzen aus freqS → respS in dB (Spannung an der Last je Volt Eingang; mit Lautsprecher: Schalldruck, bei 1 kHz gleich)
void s3_plot(int n) { if (!P || n < 0) return; if (n > 512) n = 512; P->apply(fromT()); P->spkAc = tgtS[25] > 0.5;
  for (int i = 0; i < n; i++) respS[i] = std::isfinite(freqS[i]) && freqS[i] > 0 ? 20 * std::log10(std::abs(P->response(freqS[i])) + 1e-30) : -600; }
}
