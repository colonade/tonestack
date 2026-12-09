// SVT-3PRO Verstärker-Hülle (svt3_core.hpp, Amp): Einschwingzeit, Ruhe nach dem Start, Zeitbereich gegen Kleinsignal, Schalter/Regler ohne Entgleisen, Rechenzeit
#include "svt3_core.hpp"
#include <chrono>
#include <cstdio>
using namespace svt3;
static double sineGain(Amp &a, double f, double amp) { int fs = (int)a.fsB, n0 = fs, n = (fs / 5) / (int)(fs / f) * (int)(fs / f); std::vector<float> b(n0 + n);
  for (int i = 0; i < n0 + n; i++) b[i] = (float)(amp * std::sin(2 * PI * f * i / fs)); a.process(b.data(), n0 + n);
  double re = 0, im = 0; for (int i = n0; i < n0 + n; i++) { re += b[i] * std::cos(2 * PI * f * i / fs); im += b[i] * std::sin(2 * PI * f * i / fs); }
  return 2 * std::hypot(re, im) / n / amp * a.vfs() / a.vin; }
int main() { Parts p; Setting s; int bad = 0;
  auto t0 = std::chrono::steady_clock::now(); Amp a; a.vin = 0.01; a.init(48000, 1, p, s); double ti = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  printf("Einschwingen (init): %.2f s Rechenzeit\n", ti);
  { Amp b = a; std::vector<float> z(48000); b.process(z.data(), (int)z.size()); double mx = 0; for (float y : z) mx = std::max(mx, (double)std::fabs(y)); printf("Ruhe nach dem Start: größter Ausgang %.2g (erwartet < 1e-3)\n", mx); if (!(mx < 1e-3)) bad++; }
  printf("Zeitbereich gegen Kleinsignal (dB):");
  for (double f : {50.0, 200.0, 1000.0, 5000.0}) { Amp b = a; double g = sineGain(b, f, 0.5), ac = std::abs(b.c.response(f)); printf("  %.0f Hz %+.2f/%+.2f", f, 20 * std::log10(g), 20 * std::log10(ac)); if (std::fabs(20 * std::log10(g / ac)) > 0.3) bad++; }
  printf("\n");
  { Amp b = a; b.vin = 0.3; std::vector<float> buf(2400); double t = 0, mx = 0, jump = 0, last = 0; bool fin = true;
    for (int k = 0; k < 60; k++) { Setting q = s; q.freq = k % 5; q.bright = k % 2; q.ulo = (k / 2) % 2; q.uhi = (k / 3) % 2; q.pad = (k / 7) % 2; q.eq = (k / 4) % 2; q.load = (k / 11) % 2; q.gain = (k % 10) / 9.0; q.tgain = ((k * 7) % 10) / 9.0;
      q.mid = (k % 3) / 2.0; q.geq[k % 9] = (k % 4) / 3.0; q.level = (k % 5) / 4.0; b.spk = (k / 6) % 2; b.setTarget(q);
      for (auto &x : buf) { x = (float)(0.5 * std::sin(t)); t += 2 * PI * 110 / 48000; } b.process(buf.data(), (int)buf.size());
      for (float y : buf) { fin = fin && std::isfinite(y); mx = std::max(mx, (double)std::fabs(y)); jump = std::max(jump, std::fabs(y - last)); last = y; } }
    double q[6]; b.takePeaks(q); printf("Schalter/Regler 60-mal in 3 s: endlich %s, Spitze %.3f, größter Sprung %.4f; Anzeige %.2f %.2f %.2f %.2f %.2f\n", fin ? "ja" : "NEIN", mx, jump, q[0], q[1], q[2], q[3], q[4]); if (!fin || mx > 1.2) bad++; }
  { Amp b = a; b.vin = 0.3; std::vector<float> buf(96000); for (size_t i = 0; i < buf.size(); i++) buf[i] = (float)(0.5 * std::sin(2 * PI * 110 * i / 48000.0));
    auto t1 = std::chrono::steady_clock::now(); b.process(buf.data(), (int)buf.size()); double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count(); printf("Rechenzeit: %.1f %% eines Kerns (48 kHz)\n", dt / 2 * 100); }
  printf("%s\n", bad ? "FEHLER" : "fertig"); return bad ? 1 : 0; }
