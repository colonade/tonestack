// C-Schnittstelle des Wisent-Echoreck-Kerns für WebAssembly (wisent_core.hpp): Eingang mono, Ausgang mono.
// Zwei Instanzen: A rechnet das Signal, P (48 kHz, nie mit Signal) liefert die Anzeigen (Frequenzgang, Echomuster; Kleinsignal im Arbeitspunkt).
#include "wisent_core.hpp"
using namespace wisent;
static Core *A = nullptr, *P = nullptr; static Setting curA; static float bufW[8192]; static double tgtW[28], freqW[512], respW[3 * 512], patW[32768];
static double fsA = 48000, outG = 1, outGT = 1, aOut = 0; static long glideCnt = 0;
// tgtW: 0 INPUT, 1 LENGTH OF SWELL, 2 VOLUME, 3 BASS, 4 TREBLE (0 … 1), 5 Betriebsart (0 ECHO, 1 REPEAT, 2 SWELL), 6–9 Wiedergabeköpfe 1–4, 10–13 Rückkopplungsköpfe 1–4 (0/1),
// 14 Volt Spitze bei 0 dBFS, 15 OUTPUT (dB), 16 Netzfrequenz (0 = 50 Hz, 1 = 60 Hz), 17 DRY (Trimmer TD, 0 … 1), 18 Varispeed (0,25 … 2), 19 WOBBLE (Taumeln, 0 … 1; ab 1.2),
// 20–23 Lage der Köpfe 1–4 in ms bei 50 Hz ohne Varispeed (ab 1.4; 0 oder NaN: Original)
static Setting fromT() { Setting s; auto k = [](double x, double d) { return std::isfinite(x) ? std::min(1.0, std::max(0.0, x)) : d; };
  s.input = k(tgtW[0], 0.25); s.swell = k(tgtW[1], 0.5); s.volume = k(tgtW[2], 1.0); s.dry = k(tgtW[17], 0.87); s.bass = k(tgtW[3], 0.5); s.treble = k(tgtW[4], 0.5);
  s.mode = std::isfinite(tgtW[5]) ? std::max(0, std::min(2, (int)std::lround(tgtW[5]))) : M_REPEAT;
  for (int i = 0; i < 4; i++) { s.out[i] = tgtW[6 + i] > 0.5; s.fb[i] = tgtW[10 + i] > 0.5; } return s; }
static double vinT() { double v = tgtW[14]; return std::isfinite(v) && v >= 0.001 && v <= 100 ? v : 0.2; }
static double hzT() { return tgtW[16] > 0.5 ? 60 : 50; }
static double vsT() { double v = tgtW[18]; return std::isfinite(v) ? std::min(2.0, std::max(0.25, v)) : 1.0; }
static double wobT() { double w = tgtW[19]; return std::isfinite(w) ? std::min(1.0, std::max(0.0, w)) : 0.0; }
static void headsT(double *ms) { for (int i = 0; i < 4; i++) { const double x = tgtW[20 + i]; ms[i] = std::isfinite(x) && x > 0 ? x : Core::HEAD_MS0 * (i + 1); } }   // 0 (nicht gesetzt) oder NaN: Original
static double gainT() { double d = tgtW[15]; return std::pow(10.0, (std::isfinite(d) ? std::min(24.0, std::max(-24.0, d)) : 0) / 20); }
static double okFs(double fs) { return std::isfinite(fs) && fs >= 8000 && fs <= 384000 ? fs : 48000; }
extern "C" {
float *ws_buffer() { return bufW; } double *ws_target_buffer() { return tgtW; } double *ws_freq_buffer() { return freqW; } double *ws_resp_buffer() { return respW; } double *ws_pattern_buffer() { return patW; }
// Gerät einrichten (Ruhezustand einschwingen, etwa 0,1 s): Abtastrate, Einstellung aus tgtW
void ws_init(double fs) { delete A; A = new Core(); fsA = okFs(fs); curA = fromT(); A->init(fsA, curA, hzT(), vinT(), vsT()); A->setWobble(wobT(), true); { double ms[4]; headsT(ms); A->setHeads(ms, true); }
  outG = outGT = gainT(); aOut = 1 - std::exp(-1 / (0.02 * fsA)); glideCnt = 0; }
// Neubeginn der Wiedergabe: Ruhezustand wie nach ws_init (ab 1.10; vorher nur die Trommel geleert, und die Seite rief es nie auf)
void ws_reset() { if (A) A->rest(); }
int ws_latency() { return A ? A->lat : 0; }
// n Abtastwerte in bufW durchrechnen (an Ort und Stelle); wie im Plugin: Tasten sofort, Regler gleiten (0,01 je 32 Abtastwerte bei 48 kHz, Zähler über die
// Aufrufe hinweg, ab 1.10), Drehzahl, WOBBLE, Köpfe, LEVEL und OUTPUT gleiten
void ws_process(int n) { if (n < 0) return; if (n > 8192) n = 8192; if (!A) { for (int i = 0; i < n; i++) bufW[i] = 0; return; }
  const Setting t = fromT(); if (buttonsTo(curA, t)) A->apply(curA); A->setSpeed(hzT(), vsT()); A->setWobble(wobT()); { double ms[4]; headsT(ms); A->setHeads(ms); } A->setVin(vinT()); outGT = gainT();
  const long ck = std::max(32L, std::lround(32 * fsA / 48000));
  for (int i = 0; i < n; i++) { if (++glideCnt >= ck) { glideCnt = 0; if (glideTo(curA, t)) A->apply(curA); }
    if (outG != outGT) { outG += aOut * (outGT - outG); if (std::fabs(outG - outGT) <= 1e-9 * outGT) outG = outGT; }
    double y = A->tick(bufW[i]) * outG; bufW[i] = std::isfinite(y) ? (float)y : 0.f; } }
double ws_eye() { return A ? A->eye : 0; }   // Aufnahmepegel je Sättigung des Drahts (magisches Auge, geglättet)
double ws_tau1() { return A ? A->drum.tau1 : 0.0744; }   // Zeit zwischen zwei Köpfen (s, gleitet beim Umschalten 50/60 Hz und mit Varispeed)
// ---- Anzeigen ----
static void plotSet() { if (!P) { P = new Core(); P->init(48000, fromT(), hzT()); } P->apply(fromT()); P->setSpeed(hzT(), vsT()); P->drum.speed(P->hz, P->vs, true); double ms[4]; headsT(ms); P->setHeads(ms, true); }
// Frequenzgang für n Frequenzen aus freqW → respW (dB): [0, n) trocken, [n, 2n) erstes Echo über Kopf k, [2n, 3n) Schleife je Umlauf über alle gedrückten
// Rückkopplungsköpfe (ab 1.10 Summe der Beträge Σ|L_k|, vorher nur der erste Kopf); k = Wiedergabekopf (SWELL: Kopf 1), mask = Rückkopplungsköpfe (Bit k; 0 = keiner/ECHO)
void ws_plot(int n, int k, int mask) { if (n < 0) return; if (n > 512) n = 512; plotSet(); k = std::max(0, std::min(3, k)); mask &= 15;
  for (int i = 0; i < n; i++) { const double f = freqW[i]; if (!(std::isfinite(f) && f > 0)) { respW[i] = respW[n + i] = -600; continue; }
    Core::Gains g = P->gains(f, k); auto db = [](std::complex<double> z) { return 20 * std::log10(std::abs(z) + 1e-30); }; respW[i] = db(g.dry); respW[n + i] = db(g.echo); }
  if (mask) P->loopMax(mask, false, n, freqW, respW + 2 * n); else for (int i = 0; i < n; i++) respW[2 * n + i] = -600; }
// Schleife über die gedrückten Rückkopplungsköpfe (ab 1.10, Core::loopMax): ≥ 1 schwingt. Originalstellung: genaue Rechnung mit den Laufzeiten; verschobene
// Köpfe: Schranke Σ|L_k| (sichere Seite). 0 in ECHO oder ohne Kopf
double ws_loop(int mask) { plotSet(); return P->loopMax(mask & 15, !P->headsOrig()); }
// Echomuster für einen kurzen Ton der Frequenz f: Betrag des Ausgangs je Eingang zur Zeit m·τ1, m = 0 … N−1 → patW
void ws_pattern(double f, int N) { if (N < 1) return; if (N > 256) N = 256; plotSet(); P->pattern(std::isfinite(f) && f > 0 ? f : 1000, N, patW); }
// Ab 1.4 (Kopfstellungen): Echomuster auf dem Zeitraster dt (s), N Werte (höchstens 32768) → patW; n = 0 trocken
// maxEv: höchstens so viele Ereignisse (ab 1.10 von der Seite begrenzt, damit die Rechnung den Hauptthread nicht blockiert); Rückgabe 1 = vollständig, 0 = gekürzt
int ws_pattern_t(double f, double dt, int N, int maxEv) { if (N < 1) return 0; if (N > 32768) N = 32768; if (!(std::isfinite(dt) && dt > 0)) dt = 0.001; plotSet(); const long me = maxEv > 0 ? maxEv : 300000;
  return P->patternT(std::isfinite(f) && f > 0 ? f : 1000, dt, N, patW, me) < me ? 1 : 0; }
// Verzögerung je Kopf (s) bei der Zieldrehzahl
// mit der festen Abweichung der Kopflage (ab 1.10)
double ws_head_s(int k) { const Core *c = P ? P : A; if (!c || k < 0 || k > 3) return Core::HEAD_MS0 / 1000 * (k + 1); return c->drum.headT(k); }
}
