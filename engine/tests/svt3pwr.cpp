// SVT-3PRO Endstufe: Ausgangsspannung und Klirrfaktor über dem Eingangspegel (1 kHz), 4 und 8 Ω, TUBE GAIN; Soll (07-426-01): 4 Ω 41 V bei 5 %, 43 V bei 8 %; 8 Ω 43 V / 47 V
#include "svt3_core.hpp"
#include <cstdio>
#include <cstdlib>
using namespace svt3;
static void thd(Core &c, double amp, double f, double &vrms, double &k) {
  const double fs = c.fs; int per = (int)std::lround(fs / f); int n0 = per * 200, n = per * 50; double y2[16];
  std::vector<double> y(n);
  for (int i = 0; i < n0 + n; i++) { double x = amp * std::sin(2 * PI * f * i / fs); double u2[5] = {x, c.v.v_a, c.v.v_rail, -c.v.v_rail, 1.0}; c.pa.run.step(u2, y2); if (i >= n0) y[i - n0] = y2[0]; }
  double a1 = 0, b1 = 0, tot = 0, mean = 0; for (double v : y) mean += v / n; for (int i = 0; i < n; i++) { double v = y[i] - mean; tot += v * v; a1 += v * std::cos(2 * PI * f * (i + n0) / fs); b1 += v * std::sin(2 * PI * f * (i + n0) / fs); }
  tot /= n; double h1 = 2 * (a1 * a1 + b1 * b1) / ((double)n * n); vrms = std::sqrt(tot); k = std::sqrt(std::max(0.0, tot - h1) / h1); }
int main(int argc, char **argv) {
  double tg = argc > 1 ? atof(argv[1]) : 1.0;
  for (int load : {0, 1}) { Setting s; s.load = load; s.tgain = tg; s.master = 1; Parts p; Core c; c.init(96000, p, s); c.settle(10);
    { dk::Vec V = dk::nodeVoltages(c.pa.net, c.pa.fs, c.pa.run.h, {0, c.v.v_a, c.v.v_rail, -c.v.v_rail, 1}, c.pa.run.ip);
      printf("%d Ohm, TUBE GAIN %.2f: B+ %.1f V, Ruhestrom %.1f mA je IRFP240\n", load ? 8 : 4, tg, V[c.pa.net.idx.at("BP")], (V[c.pa.net.idx.at("sn")] - V[c.pa.net.idx.at("out")]) / c.v.rsrcm / 4 * 1e3); }
    for (double a = 0.6; a <= 2.21; a += 0.1) { Core d = c; double vr, k; thd(d, a, 1000, vr, k); printf("  Eingang %.1f V Spitze: %.1f V eff, %.0f W, Klirr %.2f %%\n", a, vr, vr * vr / (load ? 8 : 4), k * 100); } }
  return 0; }
