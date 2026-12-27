// C-Schnittstelle des SVT-CL-Kerns für WebAssembly: Verstärker (Wiedergabe) und eine zweite Instanz nur für den Frequenzgang
#include "svt_core.hpp"
using namespace svt;
static Amp *A = nullptr; static Core *P = nullptr, *PP = nullptr; static float bufS[8192]; static double tgtS[24], peakS[14], freqS[512], respS[512];
// tgtS = 0 gain, 1 bass, 2 mid, 3 treble, 4 master (0…1), 5 frequency (0…4 = 220 Hz … 3 kHz), 6 ultra lo, 7 ultra hi, 8 Buchse (0 = 0 dB, 1 = −15 dB),
// 9 Abgriff (0 = 4 Ω, 1 = 2 Ω), 10 Kennlinie der A-Potis (0 log 15 %, 1 log 10 %, 2 linear), 11 vin (V Spitze bei 0 dBFS), 12 power (0 = stumm),
// 13 Netzteil (0 einfach, 1 nach Plan 50 Hz, 2 nach Plan 60 Hz), 14 BAL OUT (0 aus, 1 T1 geschätzt) – 13/14 wirken nur über sv_init;
// 15 Streuung der Endröhren (0 … 0,1); ab 1.12: 16 Lautsprecher (8 × 10" geschlossen, geschätzt; 0 aus, 1 an), 17 Abgriff nach der Vorstufe (1 = Endstufe nicht gerechnet);
// ab 1.21: 18 Last (0 Widerstand = Abgriff, 1 SVT-810E, 2 zwei SVT-810E, 3 TL606, 4 zwei TL606; der Lautsprecher-Schalter 16 klingt dann wie diese Box),
// 19 BIAS (0 … 1, 0,5 Werkseinstellung), 20 Ladeelko C15/C16 (0 … 3 = 25/50/100/200 µF; wirkt nur über sv_init)
static int clampI(double x, int lo, int hi, int d) { return std::isfinite(x) ? std::max(lo, std::min(hi, (int)std::lround(x))) : d; }
static Setting fromT() { Setting s; for (int i = 0; i < 5; i++) { double x = tgtS[i]; sfield(s, i) = std::isfinite(x) ? std::min(1.0, std::max(0.0, x)) : 0.5; }
  s.freq = clampI(tgtS[5], 0, 4, 2); s.ulo = tgtS[6] > 0.5; s.uhi = tgtS[7] > 0.5; s.jack = clampI(tgtS[8], 0, 1, 0); s.tap = clampI(tgtS[9], 0, 1, 0); s.taper = clampI(tgtS[10], 0, 2, 0); s.psu = clampI(tgtS[13], 0, 2, 0); s.bal = clampI(tgtS[14], 0, 1, 0);
  s.mis = std::isfinite(tgtS[15]) ? std::min(0.1, std::max(0.0, tgtS[15])) : 0;   // 15: Streuung der Endröhren (0 … 0,1)
  s.cab = clampI(tgtS[18], 0, CAB_N - 1, 0); s.bias = std::isfinite(tgtS[19]) ? std::min(1.0, std::max(0.0, tgtS[19])) : 0.5; s.cap = clampI(tgtS[20], 0, 3, 1); return s; }
extern "C" {
float *sv_buffer() { return bufS; } double *sv_target_buffer() { return tgtS; } double *sv_peaks_buffer() { return peakS; } double *sv_freq_buffer() { return freqS; } double *sv_resp_buffer() { return respS; }
void sv_init(double fs, int os) { delete A; A = new Amp(); int o = (os == 1 || os == 2 || os == 4) ? os : 1; A->vin = 0.1; A->power = !(tgtS[12] < 0.5); A->spk = tgtS[16] > 0.5; A->pre = tgtS[17] > 0.5; A->init(fs, o, Parts(), fromT()); }
int sv_latency() { return A ? A->latency() : 0; }
void sv_set_target() { if (!A) return; A->setTarget(fromT()); double vin = tgtS[11]; A->vin = std::isfinite(vin) && vin > 0 ? vin : 0.1; A->power = !(tgtS[12] < 0.5); A->spk = tgtS[16] > 0.5; A->pre = tgtS[17] > 0.5; }
void sv_process(int n) { if (n < 0) return; if (n > 8192) n = 8192; if (A) A->process(bufS, n); else for (int i = 0; i < n; i++) bufS[i] = 0; }
// peakS: 0 V1B, 1 V1A, 2 V2B, 3 Endstufe V1A, 4/5 6550 Seite A/B (Gitterhub, 1 = Gitter erreicht 0 V), 6 Spitzenspannung am Abgriff (V), 7 Volt bei 0 dBFS;
// ab 1.21: 8 mittlere Leistung an der Last (W, Spannung × Strom), 9/10 mittlerer Kathodenstrom je 6550 Seite A/B (mA), 11/12 mittlerer Anodenverlust je 6550 (W),
// 13 Nennimpedanz der Last (Ω); alles seit der letzten Abfrage
void sv_take_peaks() { if (!A) return; A->takePeaks(peakS); peakS[6] = A->takeOut(); peakS[7] = A->vfs(); peakS[8] = A->takePow(); double b[4]; A->takeBias(b);
  for (int i = 0; i < 4; i++) peakS[9 + i] = b[i]; peakS[13] = loadOhm(A->act().cur); }
// Frequenzgang (Kleinsignal im Arbeitspunkt): eigene Instanzen (ganzer Verstärker und, ab 1.12, Vorstufe allein), einmal eingeschwungen
void sv_plot_init(double fs) { delete P; delete PP; Setting s = fromT(); s.psu = 0; Amp *a = new Amp(); a->init(fs, 1, Parts(), s); P = new Core(a->c); PP = new Core(a->cp); delete a; }
// n Frequenzen aus freqS → respS in dB (Spannung am Abgriff je Volt Eingang; Abgriff nach der Vorstufe angeglichen; mit Lautsprecher: Schalldruck, bei 1 kHz gleich)
void sv_plot(int n) { if (!P || !PP || n < 0) return; if (n > 512) n = 512; Setting s = fromT(); s.psu = 0; s.pre = tgtS[17] > 0.5; Core &C = s.pre ? *PP : *P; C.apply(s); C.spkAc = tgtS[16] > 0.5;   // Diagramm mit einfachem Netzteil (Kleinsignal), T1 wie gewählt
  for (int i = 0; i < n; i++) respS[i] = std::isfinite(freqS[i]) && freqS[i] > 0 ? 20 * std::log10(std::abs(C.response(freqS[i])) + 1e-30) : -600; }
}
