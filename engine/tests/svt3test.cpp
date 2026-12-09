// SVT-3PRO (svt3_core.hpp): Arbeitspunkte gegen die Testpunkt-Tabellen, Klangregler gegen 07-534-03, Verstärkung, Endstufe (Leistung, Tube Gain).
#include "svt3_core.hpp"
#include <cstdio>
using namespace svt3;
static double db(std::complex<double> h) { return 20 * std::log10(std::abs(h)); }
static void volts(Net1 &n, const std::vector<double> &u, const char *const *names, int cnt) { dk::Vec V = dk::nodeVoltages(n.net, n.fs, n.run.h, u, n.run.ip);
  for (int i = 0; i < cnt; i++) { auto it = n.net.idx.find(names[i]); printf("  %s %.1f", names[i], it == n.net.idx.end() ? NAN : V[it->second]); } printf("\n"); }
static Core make(const Setting &s, double fs = 48000, double secs = 8) { Parts p; Core c; c.init(fs, p, s); c.settle(secs); return c; }
int main(int argc, char **argv) {
  bool quick = argc > 1; Setting s; s.gain = 1; s.master = 1; s.bass = s.treb = 0.5; s.mid = 0.5;
  Core c = make(s, 16000, quick ? 4 : 12);
  printf("Arbeitspunkte Vorstufe (Soll TP5 140, TP6 200, TP7 120, TP8 120 V):\n");
  { const char *n[] = {"p1a", "p1b", "p2a", "p2b", "p3a", "tp8", "k2", "o"}; volts(c.pre, {0, c.v.b_pre}, n, 8); }
  printf("Arbeitspunkte Endstufe (Soll TP2 160, TP3 160, TP4 165, TP7 280 V):\n");
  { const char *n[] = {"a1", "k1b", "tp4", "BP", "qb", "gp", "gn", "out", "Vp", "Vn", "k2l", "a2u"}; volts(c.pa, {0, c.v.v_a, c.v.v_rail, -c.v.v_rail, 1}, n, 12); }
  { double idn = 0; dk::Vec V = dk::nodeVoltages(c.pa.net, c.pa.fs, c.pa.run.h, {0, c.v.v_a, c.v.v_rail, -c.v.v_rail, 1}, c.pa.run.ip); idn = (V[c.pa.net.idx.at("sn")] - V[c.pa.net.idx.at("out")]) / c.v.rsrcm / 4;
    printf("Ruhestrom je IRFP240: %.1f mA (Forum nach Abgleich: 21–32 mA)\n", idn * 1e3); }
  // Verstärkung
  double gPre = db(c.respPre(1000)), gMid = db(c.respPa(1000, "pout")), gPa = db(c.respPa(1000)) - gMid;
  printf("Verstärkung 1 kHz: J1 → FX SEND %.1f dB, FX RETURN → PREAMP OUT %.1f dB: J1 → PREAMP OUT %.1f dB (Soll 26 ± 2); Endstufe %.1f dB (Soll 33 ± 2)\n", gPre, gMid, gPre + gMid, gPa);
  // Klangregler (nur Vorstufe; Kleinsignal)
  auto rel = [&](Setting a, Setting b, double f) { Core x = make(a, 16000, quick ? 2 : 4), y = make(b, 16000, quick ? 2 : 4); return db(x.respPre(f)) - db(y.respPre(f)); };
  Setting r = s; { Setting a = r; a.bass = 1; Setting b = r; b.bass = 0; printf("BASS 50 Hz: %+.1f / %+.1f dB (Soll ±12)\n", rel(a, r, 50), rel(b, r, 50)); }
  { Setting a = r; a.treb = 1; Setting b = r; b.treb = 0; printf("TREBLE 5 kHz: %+.1f / %+.1f dB (Soll +14/−19)\n", rel(a, r, 5000), rel(b, r, 5000)); }
  { const double f[5] = {220, 450, 800, 1600, 3000}; for (int i = 0; i < 5; i++) { Setting q = r; q.freq = i; Setting a = q; a.mid = 1; Setting b = q; b.mid = 0;
      printf("MID %4.0f Hz: %+.1f / %+.1f dB (Soll ±15)\n", f[i], rel(a, q, f[i]), rel(b, q, f[i])); } }
  { Setting a = r; a.bright = true; printf("BRIGHT 2 kHz %+.1f dB (Soll +6)\n", rel(a, r, 2000)); a = r; a.uhi = true; printf("ULTRA HI 5 kHz %+.1f dB (Soll +6)\n", rel(a, r, 5000));
    a = r; a.ulo = true; printf("ULTRA LOW 50/560/5000 Hz %+.1f / %+.1f / %+.1f dB (Soll +2,5/−12/+1,5)\n", rel(a, r, 50), rel(a, r, 560), rel(a, r, 5000)); }
  { Setting a = r; a.eq = true; printf("EQ ein (Raste) gegen aus, 1 kHz: %+.1f dB (Soll 0 ± 2)\n", rel(a, r, 1000));
    const double f[9] = {33, 80, 150, 300, 600, 900, 2000, 5000, 9000}; printf("EQ-Bänder auf/ab:"); for (int i = 0; i < 9; i++) { Setting u = a; u.geq[i] = 1; Setting d = a; d.geq[i] = 0; printf(" %.0f:%+.1f/%+.1f", f[i], rel(u, a, f[i]), rel(d, a, f[i])); } printf("\n");
    Setting u = a; u.level = 1; Setting d = a; d.level = 0; printf("LEVEL 1 kHz %+.1f / %+.1f dB (Soll ±10)\n", rel(u, a, 1000), rel(d, a, 1000)); }
  return 0; }
