// Lautsprecherbox als elektrische Last im Netz und als Filter Klemmenspannung → Schalldruck (ab AmpFett SVT-CL 1.21).
// Ersatzschaltung nach Thiele/Small (Impedanz-Analogie über den Gyrator Bl): Re, Le (∥ R2, wenn angegeben), dann der Bewegungskreis als
// Parallelschaltung Cmes (bewegte Masse) ∥ Lces (Einspannung) ∥ Res (mechanische Verluste) ∥ Boxzweig. Boxzweig: geschlossen Lceb (Luftfeder der Box),
// Bassreflex Lceb in Reihe mit Cmep (Luftmasse im Kanal) und Rel (Boxverluste, aus QL). Werte:
//   Cmes = Qes / (2π fs Re), Lces = Re / (2π fs Qes), Res = Re · Qms / Qes, Lceb = Lces · Vb / Vas, Cmep = 1 / ((2π fb)² Lceb), Rel = 2π fb Lceb / QL.
// Alle Größen für die ganze Box (n gleiche Lautsprecher parallel: Re, Le, R2 durch n teilen; Formen und Güten bleiben).
// Schalldruck (Fernfeld, Halbraum) ∝ Volumenbeschleunigung der gesamten abstrahlenden Fläche = d/dt des Volumenstroms in die Luftfeder der Box;
// im Ersatzbild ist das s² mal Strom im Boxzweig (geschlossen wie Bassreflex). Zeitdiskret mit der Trapezregel (gleich der bilinearen Transformation).
// spkv.hpp bleibt unverändert (von mehreren Kernen benutzt).
#pragma once
#include "dk.hpp"
#include <cmath>
#include <complex>
#include <string>

namespace spkz {
constexpr double PI_ = 3.14159265358979323846;
// r2 ≤ 0: keine Wirbelstromverluste; fb ≤ 0: geschlossen
struct Box { double re, le, r2, fs, qms, qes, vas, vb, fb, ql; };
struct El { double re, le, r2, cmes, lces, res, lceb, rel, cmep; bool vented; };
// Elemente für n gleiche Boxen parallel
inline El elements(const Box &b, double n) { El e; const double w = 2 * PI_ * b.fs;
  e.re = b.re / n; e.le = b.le / n; e.r2 = b.r2 > 0 ? b.r2 / n : 0;
  const double cmes = b.qes / (w * b.re), lces = b.re / (w * b.qes), res = b.re * b.qms / b.qes, lceb = lces * b.vb / b.vas;
  e.cmes = cmes * n; e.lces = lces / n; e.res = res / n; e.lceb = lceb / n; e.vented = b.fb > 0;
  if (e.vented) { const double wb = 2 * PI_ * b.fb; e.cmep = 1 / (wb * wb * e.lceb); e.rel = wb * e.lceb / b.ql; } else { e.cmep = 0; e.rel = 0; }
  return e; }
// Elektrische Impedanz (Betrachtung, Prüfprogramm)
inline std::complex<double> impedance(const El &e, double f) { const std::complex<double> s(0, 2 * PI_ * f);
  std::complex<double> zl = s * e.le; if (e.r2 > 0) zl = zl * e.r2 / (zl + e.r2);
  std::complex<double> y = s * e.cmes + 1.0 / (s * e.lces) + 1.0 / e.res; std::complex<double> zb = s * e.lceb; if (e.vented) zb += 1.0 / (s * e.cmep) + e.rel; y += 1.0 / zb;
  return e.re + zl + 1.0 / y; }
// Elemente ins Netz: Klemme a gegen Masse; Knoten p+"e" (hinter Re, für den Laststrom), p+"m" (Bewegungskreis), p+"b", p+"p" (Boxzweig).
// Immer dieselben Bauteile (auch geschlossen: Cmep als 1 F, Rel als 1 mΩ), damit ein Wechsel der Box die Zustände des Netzes nicht umordnet.
inline void addNet(dk::Net &o, const std::string &a, const El &e, const std::string &p) {
  const std::string E = p + "e", M = p + "m", B = p + "b", P = p + "p";
  o.r(a, E, e.re);
  { dk::Mat L(1, 1); L(0, 0) = e.le; o.coupled({{E, M}}, L); } if (e.r2 > 0) o.r(E, M, e.r2);
  o.c(M, "0", e.cmes); { dk::Mat L(1, 1); L(0, 0) = e.lces; o.coupled({{M, "0"}}, L); } o.r(M, "0", e.res);
  { dk::Mat L(1, 1); L(0, 0) = e.lceb; o.coupled({{M, B}}, L); } o.r(B, P, e.vented ? e.rel : 1e-3); o.c(P, "0", e.vented ? e.cmep : 1.0); }
// Klemmenspannung → Schalldruck, auf 1 kHz normiert (wie spkv::Filter). Zustände: Strom in Le, Spannung am Bewegungskreis, Ströme in Lces und Lceb, Spannung an Cmep
struct Spl {
  static constexpr int N = 5; double A[N][N] = {}, Bv[N] = {}, M1[N][N] = {}, M2[N] = {}, Cs[N] = {}, Ds = 0, x[N] = {}, u1 = 0, g = 1, fsR = 48000; El e{};
  void design(const El &e_, double fs) { e = e_; fsR = fs; for (auto &r : A) for (double &q : r) q = 0; for (double &q : Bv) q = 0;
    // vE = (V − Re·iLe − vM) / (1 + Re/R2), i = iLe + vE/R2 (ohne R2: vE = V − Re·iLe − vM, i = iLe)
    const double k = e.r2 > 0 ? 1 / (1 + e.re / e.r2) : 1, g2 = e.r2 > 0 ? 1 / e.r2 : 0;
    // d iLe/dt = vE / Le
    A[0][0] = -e.re * k / e.le; A[0][1] = -k / e.le; Bv[0] = k / e.le;
    // d vM/dt = (i − iLces − vM/Res − ib) / Cmes
    A[1][0] = (1 - g2 * e.re * k) / e.cmes; A[1][1] = (-g2 * k - 1 / e.res) / e.cmes; A[1][2] = -1 / e.cmes; A[1][3] = -1 / e.cmes; Bv[1] = g2 * k / e.cmes;
    A[2][1] = 1 / e.lces;
    A[3][1] = 1 / e.lceb; A[3][3] = -(e.vented ? e.rel : 0) / e.lceb; A[3][4] = e.vented ? -1 / e.lceb : 0;
    A[4][3] = e.vented ? 1 / e.cmep : 0;
    // Ausgang d²ib/dt² = (A²)[3]·x + (A·B)[3]·V (B[3] = 0)
    for (int j = 0; j < N; j++) { double s = 0; for (int q = 0; q < N; q++) s += A[3][q] * A[q][j]; Cs[j] = s; }
    { double s = 0; for (int q = 0; q < N; q++) s += A[3][q] * Bv[q]; Ds = s; }
    // Trapezregel: x[n+1] = (I − hA/2)⁻¹ ((I + hA/2) x[n] + h/2 B (u[n] + u[n+1]))
    const double h = 1 / fs; double L[N][N], R[N][N + 1];
    for (int i = 0; i < N; i++) { for (int j = 0; j < N; j++) { L[i][j] = (i == j ? 1 : 0) - h / 2 * A[i][j]; R[i][j] = (i == j ? 1 : 0) + h / 2 * A[i][j]; } R[i][N] = h / 2 * Bv[i]; }
    for (int c = 0; c < N; c++) { int p = c; for (int i = c + 1; i < N; i++) if (std::fabs(L[i][c]) > std::fabs(L[p][c])) p = i;
      for (int j = 0; j < N; j++) std::swap(L[c][j], L[p][j]); for (int j = 0; j <= N; j++) std::swap(R[c][j], R[p][j]);
      for (int i = 0; i < N; i++) if (i != c) { double f = L[i][c] / L[c][c]; for (int j = 0; j < N; j++) L[i][j] -= f * L[c][j]; for (int j = 0; j <= N; j++) R[i][j] -= f * R[c][j]; } }
    for (int i = 0; i < N; i++) { for (int j = 0; j < N; j++) M1[i][j] = R[i][j] / L[i][i]; M2[i] = R[i][N] / L[i][i]; }
    g = 1; g = 1 / std::abs(response(1000)); reset(); }
  // analoger Frequenzgang bei s (ohne Normierung g)
  std::complex<double> analog(std::complex<double> s) const {
    std::complex<double> zl = s * e.le; if (e.r2 > 0) zl = zl * e.r2 / (zl + e.r2);
    std::complex<double> zb = s * e.lceb; if (e.vented) zb += 1.0 / (s * e.cmep) + e.rel;
    std::complex<double> y = s * e.cmes + 1.0 / (s * e.lces) + 1.0 / e.res + 1.0 / zb, zm = 1.0 / y;
    return s * s * (zm / (e.re + zl + zm)) / zb; }
  // Frequenzgang des zeitdiskreten Filters (Trapezregel = bilinear, ohne Vorverzerrung) mit Normierung
  std::complex<double> response(double f) const { return g * analog(std::complex<double>(0, 2 * fsR * std::tan(PI_ * std::min(f, 0.499 * fsR) / fsR))); }
  void reset() { for (double &q : x) q = 0; u1 = 0; }
  double step(double u) { double xn[N]; for (int i = 0; i < N; i++) { double s = M2[i] * (u1 + u); for (int j = 0; j < N; j++) s += M1[i][j] * x[j]; xn[i] = s; }
    for (int i = 0; i < N; i++) x[i] = xn[i]; u1 = u; double y = Ds * u; for (int j = 0; j < N; j++) y += Cs[j] * x[j]; return g * y; } };
}  // namespace spkz
