// SVT-3PRO Verstärker-Hülle (svt3_core.hpp, Amp): Einschwingzeit, Ruhe nach dem Start, Zeitbereich gegen Kleinsignal, −15 dB, Schalter/Regler ohne Entgleisen,
// Stille beim Zuschalten des Grafik-EQ, Neuaufbau nur der betroffenen Netze, PEAK-LED (Schwelle), Anzeige Endstufen-V1A nach TUBE-GAIN-Änderung,
// Rechenzeit (ruhend und mit gleitenden Reglern)
#include "svt3_core.hpp"
#include <chrono>
#include <cstdio>
#include <string>
using namespace svt3;
static double sineGain(Amp &a, double f, double amp) { int fs = (int)a.fsB, n0 = fs, n = (fs / 5) / (int)(fs / f) * (int)(fs / f); std::vector<float> b(n0 + n);
  for (int i = 0; i < n0 + n; i++) b[i] = (float)(amp * std::sin(2 * PI * f * i / fs)); a.process(b.data(), n0 + n);
  double re = 0, im = 0; for (int i = n0; i < n0 + n; i++) { re += b[i] * std::cos(2 * PI * f * i / fs); im += b[i] * std::sin(2 * PI * f * i / fs); }
  return 2 * std::hypot(re, im) / n / amp * a.vfs() / a.vin; }
// Vergleich mit dem WebAssembly-Kern (engine/tests/svt3wasm.js): gleicher Ablauf wie dort, Ausgang als float32 in eine Datei
//   svt3amp wav cpp.f32 && node engine/tests/svt3wasm.js engine/build/svt3pro-core.wasm cpp.f32
// Ablauf: BRIGHT und Grafik-EQ ein (33 Hz +, 2 kHz −), TUBE GAIN 6, 0,3 V; 3 s Gleitsinus 40 Hz … 4 kHz (Hälfte der Vollaussteuerung), nach 1 s FREQUENCY 5 und
// EQ aus, nach 2 s GAIN 9 und 8 Ω; Blöcke zu 128 Proben
static int wavMode(const char *path) { Setting s; s.bright = true; s.eq = true; s.geq[0] = 0.8; s.geq[6] = 0.2; s.tgain = 0.6; const int FS = 48000, N = 3 * FS, B = 128;
  Amp a; a.vin = 0.1; a.power = true; a.spk = false; a.init(FS, 1, Parts(), s); a.setTarget(s); a.vin = 0.3; std::vector<float> y(N); double ph = 0;
  for (int p = 0; p < N; p += B) { if (p == FS) { s.freq = 4; s.eq = false; a.setTarget(s); } if (p == 2 * FS) { s.gain = 0.9; s.load = 1; a.setTarget(s); }
    for (int i = 0; i < B; i++) { double f = 40 * std::pow(100.0, (double)(p + i) / N); ph += 2 * PI * f / FS; y[p + i] = (float)(0.5 * std::sin(ph)); } a.process(y.data() + p, B); }
  FILE *f = std::fopen(path, "wb"); if (!f) return 1; std::fwrite(y.data(), sizeof(float), y.size(), f); std::fclose(f); printf("%d Proben nach %s\n", N, path); return 0; }
int main(int argc, char **argv) { if (argc > 2 && std::string(argv[1]) == "wav") return wavMode(argv[2]);
  Parts p; Setting s; int bad = 0;
  auto t0 = std::chrono::steady_clock::now(); Amp a; a.vin = 0.01; a.init(48000, 1, p, s); double ti = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  printf("Einschwingen (init): %.2f s Rechenzeit\n", ti);
  { Amp b = a; std::vector<float> z(48000); b.process(z.data(), (int)z.size()); double mx = 0; for (float y : z) mx = std::max(mx, (double)std::fabs(y)); printf("Ruhe nach dem Start: größter Ausgang %.2g (erwartet < 1e-3)\n", mx); if (!(mx < 1e-3)) bad++; }
  printf("Zeitbereich gegen Kleinsignal (dB):");
  for (double f : {50.0, 200.0, 1000.0, 5000.0}) { Amp b = a; double g = sineGain(b, f, 0.5), ac = std::abs(b.c.response(f)); printf("  %.0f Hz %+.2f/%+.2f", f, 20 * std::log10(g), 20 * std::log10(ac)); if (std::fabs(20 * std::log10(g / ac)) > 0.3) bad++; }
  printf("\n");
  { Amp b = a; double g0 = sineGain(b, 1000, 0.5); Amp c = a; Setting q = s; q.pad = true; c.setTarget(q); double g1 = sineGain(c, 1000, 0.5);   // −15 dB: 15 kΩ ∥ 3,3 MΩ gegen 68 kΩ
    double d = 20 * std::log10(g1 / g0), want = 20 * std::log10((15e3 * 3.3e6 / (15e3 + 3.3e6)) / (68e3 + 15e3 * 3.3e6 / (15e3 + 3.3e6))); printf("−15 dB bei 1 kHz: %+.2f dB (Teiler %+.2f dB)\n", d, want); if (std::fabs(d - want) > 0.3) bad++; }
  { Amp b = a; b.vin = 1; Setting q = s; q.eq = true; b.setTarget(q); std::vector<float> buf(48000);   // Grafik-EQ mit Signal, aus, Stille, wieder ein: kein Knacks
    for (size_t i = 0; i < buf.size(); i++) buf[i] = (float)(0.3 * std::sin(2 * PI * 60 * i / 48000.0)); b.process(buf.data(), (int)buf.size());
    q.eq = false; b.setTarget(q); std::fill(buf.begin(), buf.end(), 0.f); b.process(buf.data(), (int)buf.size()); double pre = 0; for (size_t i = 24000; i < buf.size(); i++) pre = std::max(pre, (double)std::fabs(buf[i]));
    q.eq = true; b.setTarget(q); std::fill(buf.begin(), buf.end(), 0.f); b.process(buf.data(), 12000); double pk = 0; for (int i = 0; i < 12000; i++) pk = std::max(pk, (double)std::fabs(buf[i]));
    printf("Grafik-EQ zuschalten nach Stille: Spitze %.1f dBFS (davor %.1f dBFS, erwartet < −60)\n", 20 * std::log10(pk + 1e-12), 20 * std::log10(pre + 1e-12)); if (!(pk < 1e-3)) bad++; }
  { Amp b = a; Setting q = s; long n0[4]; for (int i = 0; i < 4; i++) n0[i] = b.c.builds[i]; std::vector<float> z(4800);   // welche Netze ein Regler neu aufbaut
    auto run = [&](const char *name, auto f, const int *want) { for (int i = 0; i < 4; i++) n0[i] = b.c.builds[i]; f(); b.setTarget(q); for (int k = 0; k < 4; k++) b.process(z.data(), (int)z.size());   // 0,4 s: Gleiten (15 ms, bis 1e-4 genau) ist sicher vorbei
      long d[4]; bool ok = true; for (int i = 0; i < 4; i++) { d[i] = b.c.builds[i] - n0[i]; if ((d[i] > 0) != (want[i] > 0)) ok = false; }
      printf("  %-14s Neuaufbauten Vorstufe/EQ/Summierer/Endstufe %ld/%ld/%ld/%ld %s\n", name, d[0], d[1], d[2], d[3], ok ? "" : "FALSCH"); if (!ok) bad++; };
    printf("Neuaufbau je Regler (0,4 s nach der Änderung):\n");
    const int wPre[4] = {1, 0, 0, 0}, wNone[4] = {0, 0, 0, 0}, wGeq[4] = {0, 1, 0, 0}, wPa[4] = {0, 0, 0, 1}, wEq[4] = {1, 1, 1, 0};
    run("BASS", [&] { q.bass = 0.8; }, wPre); run("EQ-Schieber aus", [&] { q.geq[3] = 0.9; }, wNone); run("MASTER", [&] { q.master = 0.7; }, wPa);
    run("TUBE GAIN", [&] { q.tgain = 0.4; }, wPa); run("EQ ein", [&] { q.eq = true; }, wEq); run("EQ-Schieber ein", [&] { q.geq[5] = 0.2; }, wGeq); run("LEVEL", [&] { q.level = 0.7; }, wGeq); }
  // Ton (V Spitze) über zwei Abfragen zu je 0,5 s; Anzeige der zweiten
  auto tone = [](Amp &b, double v, double f, double *q) { b.vin = 1; std::vector<float> x(48000); for (int i = 0; i < 48000; i++) x[i] = (float)(v * std::sin(2 * PI * f * i / 48000.0));
    b.process(x.data(), 24000); b.takePeaks(q); b.process(x.data() + 24000, 24000); b.takePeaks(q); };
  { Setting q = s; q.gain = 1; Amp b = a; b.setTarget(q); std::vector<float> z(24000); b.process(z.data(), 24000); b.takePeaks(std::vector<double>(6).data());   // PEAK-LED, GAIN 10, 1 kHz
    double r[4][6]; const double mv[4] = {0.04, 0.05, 0.07, 0.2}; for (int i = 0; i < 4; i++) { Amp c = b; tone(c, mv[i], 1000, r[i]); }
    const bool ok = r[0][5] == 0 && r[1][5] == 0 && r[2][5] > 0.05 && r[3][5] > r[2][5];
    printf("PEAK-LED GAIN 10, 1 kHz, 40/50/70/200 mV Spitze: %.3f / %.3f / %.3f / %.3f (erwartet aus, aus, an, heller; Schwelle etwa 57 mV) %s\n", r[0][5], r[1][5], r[2][5], r[3][5], ok ? "" : "FALSCH"); if (!ok) bad++; }
  { double e = 0; for (double tg : {0.0, 0.5, 1.0}) { Setting q = s; q.tgain = tg; Amp b; b.vin = 0.01; b.init(48000, 1, p, q); double net = b.c.pa.run.vp[b.c.pa.bl.mon[0]]; e = std::max(e, std::fabs(b.vgk0[6] / net - 1)); }
    Setting q = s; q.tgain = 0; Amp b = a; b.setTarget(q); std::vector<float> z(48000); for (int k = 0; k < 15; k++) b.process(z.data(), 48000);   // TUBE GAIN 10 → 0, 15 s Ruhe
    Amp c; c.vin = 0.01; c.init(48000, 1, p, q); double qb[6], qc[6]; tone(b, 0.05, 200, qb); tone(c, 0.05, 200, qc); const double d = std::fabs(qb[4] / qc[4] - 1);
    const bool ok = e < 0.005 && d < 0.02;
    printf("Endstufen-V1A: Ruhevorspannung gerechnet gegen Netz höchstens %.2f %% ab; nach TUBE GAIN 10 → 0 Anzeige %.0f %% gegen frisch eingeschwungen %.0f %% %s\n", e * 100, qb[4] * 100, qc[4] * 100, ok ? "" : "FALSCH"); if (!ok) bad++; }
  { Amp b = a; b.vin = 0.3; std::vector<float> buf(2400); double t = 0, mx = 0, jump = 0, last = 0; bool fin = true;
    for (int k = 0; k < 60; k++) { Setting q = s; q.freq = k % 5; q.bright = k % 2; q.ulo = (k / 2) % 2; q.uhi = (k / 3) % 2; q.pad = (k / 7) % 2; q.eq = (k / 4) % 2; q.load = (k / 11) % 2; q.gain = (k % 10) / 9.0; q.tgain = ((k * 7) % 10) / 9.0;
      q.mid = (k % 3) / 2.0; q.geq[k % 9] = (k % 4) / 3.0; q.level = (k % 5) / 4.0; b.spk = (k / 6) % 2; b.setTarget(q);
      for (auto &x : buf) { x = (float)(0.5 * std::sin(t)); t += 2 * PI * 110 / 48000; } b.process(buf.data(), (int)buf.size());
      for (float y : buf) { fin = fin && std::isfinite(y); mx = std::max(mx, (double)std::fabs(y)); jump = std::max(jump, std::fabs(y - last)); last = y; } }
    double q[6]; b.takePeaks(q); printf("Schalter/Regler 60-mal in 3 s: endlich %s, Spitze %.3f, größter Sprung %.4f; Anzeige %.2f %.2f %.2f %.2f %.2f\n", fin ? "ja" : "NEIN", mx, jump, q[0], q[1], q[2], q[3], q[4]); if (!fin || mx > 1.2) bad++; }
  { Amp b = a; b.vin = 0.3; std::vector<float> buf(96000); for (size_t i = 0; i < buf.size(); i++) buf[i] = (float)(0.5 * std::sin(2 * PI * 110 * i / 48000.0));
    auto t1 = std::chrono::steady_clock::now(); b.process(buf.data(), (int)buf.size()); double dt = std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count(); printf("Rechenzeit: %.1f %% eines Kerns (48 kHz)\n", dt / 2 * 100);
    // Regler in Bewegung: alle 0,1 s ein neues Ziel (gleitet ständig); je Reglergruppe
    auto glide = [&](const char *name, auto f) { Amp c = a; c.vin = 0.3; Setting q = s; std::vector<float> x(buf); auto t2 = std::chrono::steady_clock::now();
      for (int k = 0; k < 20; k++) { f(q, k); c.setTarget(q); c.process(x.data() + k * 4800, 4800); } double d2 = std::chrono::duration<double>(std::chrono::steady_clock::now() - t2).count(); printf("  %-22s %.1f %%\n", name, d2 / 2 * 100); };
    printf("Rechenzeit mit gleitenden Reglern (48 kHz):\n");
    glide("GAIN (Vorstufe)", [](Setting &q, int k) { q.gain = 0.3 + 0.02 * (k % 7); });
    glide("MASTER (Endstufe)", [](Setting &q, int k) { q.master = 0.3 + 0.02 * (k % 7); });
    glide("EQ-Schieber, EQ aus", [](Setting &q, int k) { q.geq[2] = 0.3 + 0.02 * (k % 7); });
    glide("EQ-Schieber, EQ ein", [](Setting &q, int k) { q.eq = true; q.geq[2] = 0.3 + 0.02 * (k % 7); }); }
  printf("%s\n", bad ? "FEHLER" : "fertig"); return bad ? 1 : 0; }
