// Übersetzen an Ort und Stelle für dk.hpp (ab Wisent 1.10). Eigene Datei: jede Änderung an dk.hpp, auch unbenutzter Code, verschiebt bei g++ die
// Übersetzung der anderen Plugins (andere Bytes trotz gleicher Rechnung); so bleiben sie bitgleich. Nur wisent_core.hpp bindet sie ein.
#pragma once
#include "dk.hpp"
namespace dk {
// Übersetzen ohne Speicheranforderung (ab 2026-12-11, Wisent 1.10): gleicher Aufbau wie beim ersten Übersetzen, nur Widerstandswerte geändert (Potis, Tasten
// als ron/roff). Erst einmal init(net, fs, s) (fordert Speicher an, nicht im Audio-Faden), danach update(net, s) im Audio-Faden: M = G⁻¹ per Rang-1-Korrektur
// je geändertem Widerstand (wie Compiler), sonst volle Inversion in vorbereitete Felder; die Matrizen von s werden an Ort und Stelle neu gefüllt.
// Ergebnis gleich wie compile (bis auf Rundung der Rang-1-Korrekturen); die anderen Plugins binden diese Datei nicht ein.
struct InPlace {
  Net pn; Mat M, Gs, Bs; double fs = 0; int nUpd = 0, maxUpd = 16, maxRank = 12; Vec mu, um; std::vector<std::pair<int,int>> br; long nFull = 0, nFast = 0; bool ok = false;
  // vollständige Rechnung, legt alle Felder an (auch die Reserve der dünnen Zeilen, damit update nie nachfordert)
  bool init(const Net &net, double fs_, Sys &s) { fs = fs_; s = Sys(); Mat G; compileHead(net, fs, s, br, G); Gs = G; M = G; Bs = Mat(M.r, M.c); mu.assign(M.r, 0.0); um.assign(M.r, 0.0);
    if (!invertInto(M, Bs)) { ok = false; return false; } compileTail(net, s, br, M); pn = net; nUpd = 0; nFull++; ok = true; return true; }
  // Platz der dünnen und dichten Zeilen für den vollen Fall vorhalten; aufrufen, nachdem der Runner s übernommen hat (Runner::set kopiert, die Kopie hat keine Reserve)
  static void reserve(Sys &s) { for (Sys::Csr *c : {&s.cP, &s.cK, &s.cB, &s.cO}) { const size_t nr = c->st.empty() ? 0 : c->st.size() - 1, full = std::max<size_t>(1, nr * (size_t)std::max(1, c->nc)); c->col.reserve(full); c->val.reserve(full); c->D.reserve(full); } }
  // Inverse ohne Speicheranforderung: b ist ein vorbereitetes Feld gleicher Größe; Ergebnis in a (Daten getauscht)
  static bool invertInto(Mat &a, Mat &b) { int n = a.r; std::fill(b.d.begin(), b.d.end(), 0.0); for (int i = 0; i < n; i++) b(i, i) = 1;
    for (int k = 0; k < n; k++) { int p = k; double m = std::fabs(a(k, k)); for (int i = k + 1; i < n; i++) if (std::fabs(a(i, k)) > m) { m = std::fabs(a(i, k)); p = i; }
      if (m < 1e-300) return false;
      if (p != k) for (int j = 0; j < n; j++) { std::swap(a(k, j), a(p, j)); std::swap(b(k, j), b(p, j)); }
      double iv = 1 / a(k, k); for (int j = 0; j < n; j++) { a(k, j) *= iv; b(k, j) *= iv; }
      for (int i = 0; i < n; i++) if (i != k) { double f = a(i, k); if (f == 0) continue; for (int j = 0; j < n; j++) { a(i, j) -= f * a(k, j); b(i, j) -= f * b(k, j); } } }
    std::swap(a.d, b.d); return true; }
  // G neu einprägen (gleiche Reihenfolge wie compileHead) in das vorbereitete Feld
  void stampG(const Net &net, const Sys &s) { Mat &G = Gs; std::fill(G.d.begin(), G.d.end(), 0.0);
    auto stamp = [&](int a, int b, double g) { if (a) G(a-1, a-1) += g; if (b) G(b-1, b-1) += g; if (a && b) { G(a-1, b-1) -= g; G(b-1, a-1) -= g; } };
    for (auto &x : net.R) stamp(x.a, x.b, 1 / x.v);
    for (auto &x : net.S) stamp(x.a, 0, 1 / x.r);
    for (auto &x : net.G) { auto add = [&](int r_, int c_, double v) { if (r_ && c_) G(r_-1, c_-1) += v; }; add(x.a, x.c, x.g); add(x.a, x.d, -x.g); add(x.b, x.c, -x.g); add(x.b, x.d, x.g); }
    for (int k = 0; k < s.ncap; k++) stamp(net.C[k].a, net.C[k].b, s.gc[k]);
    for (size_t g = 0; g < net.L.size(); g++) { const Mat &Li = s.gl[g]; int k = Li.r; for (int i = 0; i < k; i++) for (int j = 0; j < k; j++) { double v = Li(i, j);
        int ai = net.L[g].w[i].first, bi = net.L[g].w[i].second, aj = net.L[g].w[j].first, bj = net.L[g].w[j].second;
        auto add = [&](int r_, int c_, double x) { if (r_ && c_) G(r_-1, c_-1) += x; }; add(ai, aj, v); add(ai, bj, -v); add(bi, aj, -v); add(bi, bj, v); } }
    for (int i = 0; i < G.r; i++) if (G(i, i) == 0) G(i, i) = 1e-12; }
  // Matrizen von s aus M an Ort und Stelle (wie compileTail und Sys::finish)
  void tailInto(const Net &net, Sys &s) {
    auto colH = [&](int k, int row) { int a = br[k].first, b = br[k].second; double v = 0; if (a) v -= M(row, a-1); if (b) v += M(row, b-1); return v; };
    auto colU = [&](int u, int row) { double v = 0; for (auto &x : net.S) if (x.in == u && x.a) v += M(row, x.a-1) / x.r;
      for (auto &x : net.I) if (x.in == u) { if (x.a) v -= x.k * M(row, x.a-1); if (x.b) v += x.k * M(row, x.b-1); } return v; };
    auto colI = [&](int p, int row) { int a = net.P[p].a, b = net.P[p].b; double v = 0; if (a) v -= M(row, a-1); if (b) v += M(row, b-1); return v; };
    auto rowD = [&](int a, int b, auto col, int j) { double v = 0; if (a) v += col(j, a-1); if (b) v -= col(j, b-1); return v; };
    for (int k = 0; k < s.nh; k++) { int a = br[k].first, b = br[k].second;
      for (int j = 0; j < s.nh; j++) s.Pbh(k, j) = rowD(a, b, colH, j); for (int j = 0; j < s.nu; j++) s.Pbu(k, j) = rowD(a, b, colU, j); for (int j = 0; j < s.m; j++) s.Pbi(k, j) = rowD(a, b, colI, j); }
    for (int k = 0; k < s.m; k++) { int a = net.P[k].a, b = net.P[k].b;
      for (int j = 0; j < s.nh; j++) s.Pph(k, j) = rowD(a, b, colH, j); for (int j = 0; j < s.nu; j++) s.Ppu(k, j) = rowD(a, b, colU, j); for (int j = 0; j < s.m; j++) s.K(k, j) = rowD(a, b, colI, j); }
    for (int k = 0; k < s.no; k++) { int a = net.O[k].a, b = net.O[k].b;
      for (int j = 0; j < s.nh; j++) s.Ooh(k, j) = rowD(a, b, colH, j); for (int j = 0; j < s.nu; j++) s.Oou(k, j) = rowD(a, b, colU, j); for (int j = 0; j < s.m; j++) s.Ooi(k, j) = rowD(a, b, colI, j); }
    auto trInto = [](const Mat &a, Mat &t) { for (int i = 0; i < a.r; i++) for (int j = 0; j < a.c; j++) t(j, i) = a(i, j); };
    trInto(s.Pbh, s.tPbh); trInto(s.Pbu, s.tPbu); trInto(s.Pbi, s.tPbi); trInto(s.Pph, s.tPph); trInto(s.Ppu, s.tPpu); trInto(s.K, s.tK);
    for (Sys::Csr *c : {&s.cP, &s.cK, &s.cB, &s.cO}) { c->st.clear(); c->col.clear(); c->val.clear(); }
    for (int r = 0; r < s.m; r++) { s.cP.st.push_back((int)s.cP.col.size()); s.cP.add(s.Pph, 0, r); s.cP.add(s.Ppu, s.nh, r); } s.cP.st.push_back((int)s.cP.col.size());
    for (int r = 0; r < s.m; r++) { s.cK.st.push_back((int)s.cK.col.size()); s.cK.add(s.K, 0, r); } s.cK.st.push_back((int)s.cK.col.size());
    for (int r = 0; r < s.nh; r++) { s.cB.st.push_back((int)s.cB.col.size()); s.cB.add(s.Pbh, 0, r); s.cB.add(s.Pbu, s.nh, r); s.cB.add(s.Pbi, s.nh + s.nu, r); } s.cB.st.push_back((int)s.cB.col.size());
    for (int r = 0; r < s.no; r++) { s.cO.st.push_back((int)s.cO.col.size()); s.cO.add(s.Ooh, 0, r); s.cO.add(s.Oou, s.nh, r); s.cO.add(s.Ooi, s.nh + s.nu, r); } s.cO.st.push_back((int)s.cO.col.size()); }
  // nur Widerstandswerte geändert (gleicher Aufbau wie bei init); dense wie im Runner (Sys::setDense)
  bool update(const Net &net, Sys &s, bool dense) {
    if (!ok) return false; const int N = M.r; int nch = 0; bool fast = nUpd < maxUpd;
    for (size_t k = 0; k < net.R.size(); k++) if (net.R[k].v != pn.R[k].v) { nch++; if (std::min(net.R[k].v, pn.R[k].v) < 10) fast = false; }
    if (nch == 0) return true; if (nch > maxRank) fast = false;
    if (fast) for (size_t k = 0; k < net.R.size() && fast; k++) { if (net.R[k].v == pn.R[k].v) continue; int a = net.R[k].a, b = net.R[k].b; const double dg = 1 / net.R[k].v - 1 / pn.R[k].v;
        for (int i = 0; i < N; i++) { double v = 0; if (a) v += M(i, a - 1); if (b) v -= M(i, b - 1); mu[i] = v; }
        for (int j = 0; j < N; j++) { double v = 0; if (a) v += M(a - 1, j); if (b) v -= M(b - 1, j); um[j] = v; }
        double den = 1 + dg * ((a ? mu[a - 1] : 0) - (b ? mu[b - 1] : 0)); if (!(std::fabs(den) > 1e-9)) { fast = false; break; }
        double f = dg / den; for (int i = 0; i < N; i++) { double fi = f * mu[i]; if (fi == 0) continue; double *row = &M(i, 0); for (int j = 0; j < N; j++) row[j] -= fi * um[j]; }
        pn.R[k].v = net.R[k].v; }
    if (fast) { nUpd++; nFast++; }
    else { for (size_t k = 0; k < net.R.size(); k++) pn.R[k].v = net.R[k].v; stampG(pn, s); std::copy(Gs.d.begin(), Gs.d.end(), M.d.begin()); if (!invertInto(M, Bs)) { ok = false; return false; } nUpd = 0; nFull++; }
    tailInto(pn, s); s.setDense(dense); return true; }
};
// nach InPlace::update (Matrizen an Ort und Stelle neu gefüllt, gleicher Aufbau): gespeicherte Zerlegungen des Runners verwerfen (K hat sich geändert);
// Zustände und Vorhersage bleiben (ohne Speicheranforderung)
inline void refresh(Runner &r) { std::fill(r.luOK.begin(), r.luOK.end(), (char)0); }
}  // namespace dk
