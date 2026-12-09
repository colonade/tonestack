// Ampeg SVT-3PRO: Nachbau nach den Werksunterlagen (Vorstufe 07S534-XX Rev. B, Endstufe 07S426-01 Rev. 15, Stückliste SVT3PROc).
// Zwei Netze im Zeitbereich:
//  - Vorstufe: Eingang, V1A/V1B (GAIN, BRIGHT, −15 dB), ULTRA LOW, V2A (ULTRA HI), passive BASS/TREBLE, V2B–V3A–V3B mit Gegenkopplung R46 und
//    MIDRANGE (angezapfte Spule L1, FREQUENCY fünf Stellungen), Grafik-EQ (neun Gyratoren, LEVEL), Umschaltung EQ ein/aus, Summierverstärker IC2B bis FX SEND.
//  - Endstufe: FX RETURN, Puffer IC2D, MASTER, Puffer IC2C, R107, V1A/V1B (12AX7), V2 (12AU7, beide Hälften), Röhren-Anodenspannung über Q1 TIP-50 mit
//    PLATE VOLTAGE (TUBE GAIN), Kopplung C6/C7 auf die Gates, Stromquellen Q3/Q4, Vorspannung Q2, R16/R17, je vier IRFP240/IRFP9240 als Sourcefolger,
//    Schienen ±70 V (Ruhe) hinter Innenwiderstand mit 2 × 5600 µF, R15, Last 4 oder 8 Ω.
// Operationsverstärker: ideal (spannungsgesteuerte Quelle mit hoher Verstärkung im Netz); FX SEND begrenzt auf ±14 V (Speisung ±16 V).
// Bauteilwerte und Knoten: docs/svt3pro/SCHALTPLAN.md. Geschätzt (nicht in den Unterlagen) sind in Parts markiert.
#pragma once
#define DK_BIGN 1
#include "dk.hpp"
#include "b15_core.hpp"
#include <atomic>
#include <cmath>
#include <complex>
#include <map>
#include <string>
#include <vector>
namespace svt3 {
constexpr double PI = 3.14159265358979323846;
static const b15::TriodeD T12AX7 = {2.019059e-3, 2.02928, 100, 1.26};   // wie TUBE_MODELS[0] in core.hpp
// MOSFET, quadratisches Modell mit weichem Übergang Sperren/Leiten und Triodenbereich (Parameter: Schwelle, Steilheitsfaktor K je Gruppe, Kanallängen-Modulation)
struct Mos { double vt, k, lam, w, w2; };
// IRFP240/IRFP9240 (Datenblatt Vishay): Schwelle 2…4 V (Mitte 3 V); Steilheit 6,7 S bei 12 A bzw. 4,1 S bei 7,2 A → K = gfs²/(4·Id) = 0,935 bzw. 0,584 A/V² je Bauteil;
// vier parallel. Übergangsbreiten w, w2 und λ geschätzt.
static const Mos MN = {3.0, 4 * 0.935, 0.002, 0.08, 0.3};
static const Mos MP = {3.0, 4 * 0.584, 0.002, 0.08, 0.3};
inline double softplus(double x) { return x > 30 ? x : x < -30 ? std::exp(x) : std::log1p(std::exp(x)); }
inline double sigm(double x) { return x > 30 ? 1 : x < -30 ? std::exp(x) : 1 / (1 + std::exp(-x)); }
// Tore: v[0] = Steuerspannung (Gate–Source, beim P-Kanal Source–Gate), v[1] = Drain–Source (P: Source–Drain); i[1] Drainstrom in Torrichtung
inline void mosfet(const Mos &m, const double *v, double *i, double *J) {
  const double b = m.w * softplus((v[0] - m.vt) / m.w), db = sigm((v[0] - m.vt) / m.w);
  const double a = v[1], s = sigm((a - b) / m.w2), de = a - m.w2 * softplus((a - b) / m.w2);
  const double i0 = m.k * (2 * b * de - de * de), mm = 1 + m.lam * std::fabs(a);
  const double dIda = m.k * (2 * b - 2 * de) * (1 - s), dIdb = m.k * (2 * de + 2 * (b - de) * s);
  i[0] = 1e-12 * v[0]; i[1] = i0 * mm;
  J[0] = 1e-12; J[1] = 0; J[2] = dIdb * db * mm; J[3] = dIda * mm + i0 * m.lam * (a >= 0 ? 1 : -1); }
enum Kind { K_AX7 = 0, K_AU7 = 1, K_MN = 2, K_MP = 3 };
inline void devFn(const dk::Dev &d, const double *v, double *i, double *J) {
  switch (d.kind) {
    case K_AX7: b15::triodeD(T12AX7, v, i, J); break;
    case K_AU7: b15::triodeK(b15::K12AU7, v, i, J); break;
    case K_MN: mosfet(MN, v, i, J); break;
    default: mosfet(MP, v, i, J); } }
// Potikennlinie: Anteil des Widerstands ab dem CCW-Ende bei Drehung x (0…1); m = Anteil in Mittelstellung (0,5 = linear)
inline double taper(double x, double m) { if (x <= 0) return 0; if (x >= 1) return 1; if (std::fabs(m - 0.5) < 1e-9) return x; double b = (1 - m) / m; b = b * b; return (std::pow(b, x) - 1) / (b - 1); }

struct Parts {   // Ω, F, V; Plan, wenn nicht anders vermerkt
  double rsrc = 1e3;                                   // Innenwiderstand des Instruments (geschätzt)
  double b_pre = 300;                                  // Vorstufen-Anodenspannung TP15 (Testpunkt-Tabelle), ideal
  double log15 = 0.15, mid50 = 0.5;                    // Kennlinien: 1 M/50 k log „15 %“ (Stückliste); Mitte 50 k „30 % linear“ (Bedeutung unklar, gerechnet linear)
  // Vorstufe Blatt 1
  double r3 = 68e3, r6 = 3.3e6, r7 = 15e3, r9 = 100e3, r11 = 1.5e3, c2 = 0.1e-6, r10 = 1e6, r8 = 68e3, r75 = 220e3, gain = 50e3, r12 = 22e3;
  double r14 = 4.7e3, c4 = 0.1e-6, r15 = 100e3, r13 = 475e3, c3 = 0.1e-6, r17 = 1e6, r16 = 68e3, c5 = 220e-12, r18 = 47e3, r19 = 3.3e6;
  double r21 = 220e3, c6 = 470e-12, r20 = 3.3e6, r23 = 220e3, r24 = 220e3, c8 = 4.7e-9, r26 = 3.3e6, r25 = 220e3, c79 = 100e-12, r27 = 220e3, c9 = 0.1e-6;
  double r28 = 220e3, r29 = 1.5e3, r30 = 4.7e3, c12 = 0.015e-6, r32 = 1.5e3, r33 = 100e3, r31 = 100e3, c10 = 0.1e-6, r35 = 1e6, r34 = 68e3;
  double r36 = 220e3, bass = 1e6, c13 = 1e-9, c14 = 10e-9, r37 = 22e3, r38 = 120e3, c11 = 470e-12, treb = 1e6, c15 = 15e-12, c16 = 100e-12, c17 = 4.7e-9, c18 = 0.1e-6;
  double r39 = 220e3, r41 = 330, r42 = 10e3, r40 = 221e3, c19 = 0.022e-6, r43 = 1e6, r45 = 3.3e3, r44 = 475e3;
  double r46 = 100e3, r50 = 100e3, r51 = 22e3, c22 = 0.022e-6, r54 = 470e3, r55 = 68e3, c21 = 1e-9;
  double c20 = 0.68e-6, r47 = 2.7e3, mid = 50e3, r48 = 220e3, r49 = 1e3, c23 = 0.68e-6, c24 = 0.22e-6, r52 = 1e6;
  // L1: 100/300/800 mH ab Anschluss 4 (Plan); 1,7 Ω gesamt, anteilig nach Windungen (Messung an einer Original-Spule, Nachbauer-Bericht); Kopplung geschätzt
  double l1a = 0.1, l1b = 0.3, l1c = 0.8, l1_rdc = 1.7, l1_k = 0.999;
  double c31 = 0.033e-6, c32 = 0.033e-6, c33 = 0.15e-6, c34 = 0.22e-6, rsw = 470e3;
  // Blatt 2/3: EQ-Umschaltung, Grafik-EQ, IC2B
  double r53 = 68e3, r63 = 120e3, c47 = 100e-12, r104 = 10e3, r105 = 68e3;
  double r64 = 22e3, c26 = 0.1e-6, c27 = 0.1e-6, r66 = 150e3, r65 = 33e3, r67 = 15e3, c28 = 470e-12, r97 = 15e3, c65 = 100e-12, slider = 100e3;
  double r98 = 3.3e3, r99 = 10e3, r101 = 10e3, c67 = 330e-12, r100 = 3.3e3, c66 = 10e-6, level = 100e3, r102 = 2.2e3, c68 = 10e-6, r103 = 1e3, c69 = 10e-6;
  double gcs[9] = {1e-6, 0.22e-6, 0.1e-6, 47e-9, 47e-9, 33e-9, 6.8e-9, 2.2e-9, 1.5e-9};          // C35, C38, C39, C42, C43, C46, C48, C50, C51
  double gcg[9] = {47e-9, 22e-9, 15e-9, 6.8e-9, 2.2e-9, 1e-9, 470e-12, 330e-12, 330e-12};       // C36, C37, C40, C41, C44, C45, C49, C64, C52
  double grg[9] = {220e3, 180e3, 180e3, 180e3, 180e3, 220e3, 330e3, 270e3, 220e3};              // R79, R81, R83, R85, R87, R89, R91, R93, R95
  double grs[9] = {2.2e3, 4.7e3, 4.7e3, 4.7e3, 4.7e3, 4.7e3, 4.7e3, 4.7e3, 3.3e3};              // R80, R82, R84, R86, R88, R90, R92, R94, R96
  double oa_a = 1e5, fx_clip = 14;                     // Operationsverstärker: Leerlaufverstärkung (ideal genug), Ausgangsgrenze FX SEND
  // Endstufe
  double r61 = 4.7e3, c75 = 0.22e-6, master = 50e3, c74 = 0.1e-6, r71 = 470e3, r107 = 2.2e3;
  double r1 = 10e3, r2 = 1e6, r3p = 820, c3p = 22e-6, r4 = 100e3, r5 = 150e3, r8p = 2.21e3, c4p = 0.1e-6, r6p = 1e6, r7p = 1.5e3;
  double v_a = 310, r_a = 100, c14p = 47e-6;           // A (TP6) 310 V; Innenwiderstand geschätzt
  double r9p = 56e3, c5p = 47e-6, r81p = 27e3, plate = 1e6, c28p = 0.1e-6;
  double q1_vbe = 0.65, q1_re = 4, q1_beta = 30;      // Q1 TIP-50: Vbe, Emitterwiderstand, Stromverstärkung (geschätzt, β an TP7 = 280 V geeicht)
  double c6p = 0.68e-6, c7p = 0.68e-6, i_q3 = 1.2e-3; // Stromquellen Q3/Q4: (3,3 V − 0,65 V) / 2,2 kΩ
  double r16p = 15e3, r17p = 15e3, rgate = 47.0 / 4, rsrcm = 0.47 / 4;
  double v_bias = 6.31, r_bias = 20;                    // Q2 (Vbe-Vervielfacher): Spannung so, dass je MOSFET 25 mA Ruhestrom fließen (geeicht); Innenwiderstand geschätzt
  double v_rail = 70, r_rail = 1.2, c_rail = 11.2e-3; // ±70 V Ruhe (TP9/TP10); Innenwiderstand geschätzt, aus der Leistung bei 4 Ω zu eichen
  double r15p = 4.7e3;
};
// Stellungen: freq 0…4 = 220/450/800/1600/3000 Hz; load 0 = 4 Ω, 1 = 8 Ω; geq[i] 0…1 (0,5 = Raste), level 0…1
struct Setting { double gain = 0.5, bass = 0.5, mid = 0.5, treb = 0.5, master = 0.5, tgain = 1.0; int freq = 2; bool bright = false, ulo = false, uhi = false, pad = false, eq = false;
  double geq[9] = {0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5, 0.5}, level = 0.5; int load = 0; };
inline double loadOhm(const Setting &s) { return s.load == 1 ? 8.0 : 4.0; }
struct Built { dk::Net net; std::vector<dk::Dev> dev; std::vector<int> grp; };
inline void opamp(dk::Net &o, double A, const std::string &p, const std::string &m, const std::string &out) { o.r(out, "0", 1.0); o.vccs("0", out, p, m, A); }
inline void pot(dk::Net &o, const std::string &a, const std::string &w, const std::string &b, double R, double x) { o.r(a, w, std::max(R * (1 - x), 1.0)); o.r(w, b, std::max(R * x, 1.0)); }   // x: Anteil zwischen b und Schleifer
// ---------- Vorstufe bis FX SEND ----------
// Eingänge: u[0] Instrument (V), u[1] Anodenspannung. Ausgänge: 0 FX SEND, 1 TP9, dann Gitter–Kathode V1A, V1B, V2A, V2B, V3A, V3B (für die Anzeige)
inline Built buildPre(const Parts &v, const Setting &s, const std::vector<std::string> *dbg = nullptr) {
  Built B; dk::Net &o = B.net; int G = 0; auto mark = [&]() { while (B.grp.size() < B.dev.size()) B.grp.push_back(G); };
  std::vector<int> mon;
  auto tri = [&](const std::string &g, const std::string &p, const std::string &k) { int a = o.port(g, k); o.port(p, k); B.dev.push_back({K_AX7, a, 2, nullptr}); o.c(g, p, 1.7e-12); mon.push_back(a); return a; };
  o.src("in", v.rsrc, 0); o.src("C", 0.1, 1);
  o.r("in", "g1", v.r3); o.r("g1", "0", v.r6); if (s.pad) o.r("g1", "0", v.r7);
  tri("g1", "p1a", "k1a"); o.r("k1a", "0", v.r11); o.r("C", "p1a", v.r9); o.c("p1a", "tp4", v.c2); o.r("tp4", "pk1", v.r10); o.r("pk1", "0", v.r8); o.r("tp4", "gt", v.r75);
  pot(o, "gt", "gw", "0", v.gain, taper(s.gain, v.log15)); o.r("gw", "g1b", v.r12);
  tri("g1b", "p1b", "k1b"); o.r("k1b", "0", v.r14); o.c("k1b", "kb", v.c4); o.r("kb", "0", s.bright ? 0.1 : v.r15); o.r("C", "p1b", v.r13);
  o.c("p1b", "n1", v.c3); o.r("n1", "pk2", v.r17); o.r("pk2", "0", v.r16); o.c("n1", "b5", v.c5); o.r("b5", "b6", v.r18); o.r("b6", "0", s.bright ? 0.1 : v.r19);
  G = 0; mark();
  // ULTRA LOW
  o.r("n1", "u1", v.r21); o.c("n1", "u2", v.c6); o.r("u2", "0", v.r20); o.c("u1", "c8b", v.c8); o.r("c8b", "0", v.r26);
  if (s.ulo) { o.r("u1", "u3", v.r24); o.r("u3", "u2", 0.1); o.r("c8b", "0", 0.1); }
  else { o.r("u1", "u3", 0.1); o.r("u1", "0", v.r23); o.r("u1", "u3x", v.r24); o.r("u3x", "u3", 0.1); }
  o.r("u3", "u4", v.r25); o.c("u4", "0", v.c79); o.r("u4", "0", v.r27); o.c("u4", "g2a", v.c9); o.r("g2a", "k2t", v.r28);
  tri("g2a", "p2a", "k2a"); o.r("k2a", "k2t", v.r29); o.r("k2t", "0", v.r30); o.c("k2a", "h1", v.c12); o.r("h1", "h", v.r32); o.r("h", "0", s.uhi ? 0.1 : v.r33);
  o.r("C", "p2a", v.r31); o.c("p2a", "t", v.c10); o.r("t", "pk3", v.r35); o.r("pk3", "0", v.r34);
  G = 1; mark();
  // BASS / TREBLE
  o.r("t", "b1", v.r36); pot(o, "b1", "bw", "b2", v.bass, taper(s.bass, v.log15)); o.c("b1", "bw", v.c13); o.c("b2", "bw", v.c14); o.r("b2", "0", v.r37); o.r("bw", "w", v.r38);
  o.c("t", "tr", v.c11); pot(o, "tr", "w", "tl", v.treb, taper(s.treb, v.log15)); o.c("tr", "w", v.c15); o.c("w", "tl", v.c16); o.c("tl", "0", v.c17); o.c("w", "g2b", v.c18);
  // V2B, V3A, V3B, MIDRANGE
  tri("g2b", "p2b", "k2"); o.r("g2b", "k2b", v.r39); o.r("k2", "k2b", v.r41); o.r("k2b", "0", v.r42); o.r("C", "p2b", v.r40); o.c("p2b", "g3a", v.c19); o.r("g3a", "0", v.r43);
  tri("g3a", "p3a", "k3a"); o.r("k3a", "0", v.r45); o.r("C", "p3a", v.r44); tri("p3a", "C", "tp8");
  o.r("tp8", "k2", v.r46); o.r("tp8", "o", v.r50); o.r("o", "0", v.r51); o.c("tp8", "c22", v.c22); o.r("c22", "pk4", v.r54); o.r("pk4", "0", v.r55); o.c("k2", "o", v.c21);
  o.c("k2", "m20", v.c20); o.r("m20", "mcw", v.r47); pot(o, "mcw", "mw", "m", v.mid, taper(s.mid, v.mid50)); o.r("m", "0", v.r48); o.r("m", "m49", v.r49); o.c("m49", "o", v.c23);
  { double n3 = std::sqrt(v.l1a), n2 = std::sqrt(v.l1b), n1 = std::sqrt(v.l1c), n[3] = {n3, n2 - n3, n1 - n2}; dk::Mat L(3, 3);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) L(i, j) = (i == j ? 1 : v.l1_k) * n[i] * n[j];
    const double rpn = v.l1_rdc / n1;   // Ohm je Windungsanteil
    o.r("mw", "L4w", rpn * n[0]); o.r("L3", "L3w", rpn * n[1]); o.r("L2", "L2w", rpn * n[2]);
    o.coupled({{"L4w", "L3"}, {"L3w", "L2"}, {"L2w", "L1"}}, L); }
  // FREQUENCY S3: Kontakt 2 C31→L3, 3 C32→L2, 4 C33→L2, 5 C34→L1, 6 L1 direkt; Stellung 0…4 = 220 Hz (Kontakt 6) … 3 kHz (Kontakt 2); Rückleiter je 470 k
  o.c("L3", "f2", v.c31); o.c("L2", "f3", v.c32); o.c("L2", "f4", v.c33); o.c("L1", "f5", v.c34);
  { const char *fn[4] = {"f5", "f4", "f3", "f2"}; int f = std::max(0, std::min(4, s.freq));   // f 1…4 → Kontakt 5…2
    for (int i = 0; i < 4; i++) o.r(fn[i], "0", (f == i + 1) ? 0.1 : v.rsw);
    o.r("L1", "0", f == 0 ? 0.1 : v.rsw); }
  o.c("o", "tp9", v.c24); o.r("tp9", "0", v.r52);
  G = 2; mark();
  // EQ aus: TP9 → R53 → Summierpunkt IC2B; EQ ein: Grafik-EQ → R105 → Summierpunkt. Der abgeschaltete Zweig hängt offen bzw. über R104 an Masse.
  o.c("tp9", "n0", 1e-15); o.r("tp9", "e0", v.r64); o.c("e0", "e1", v.c26); o.c("e1", "e2", v.c27); o.r("e2", "0", v.r66); o.r("e1", "a2o", v.r65); opamp(o, v.oa_a, "e2", "a2o", "a2o");
  o.r("a2o", "tp10", v.r67); o.c("tp10", "0", v.c28); o.r("o3c", "m3c", v.r97); o.c("o3c", "m3c", v.c65); opamp(o, v.oa_a, "tp10", "m3c", "o3c");
  for (int i = 0; i < 9; i++) { std::string I = std::to_string(i); double x = std::max(1e-4, std::min(1 - 1e-4, s.geq[i]));   // 1 = ganz oben (Ende „UP“ am Minus-Eingang)
    o.r("tp10", "gw" + I, v.slider * x); o.r("gw" + I, "m3c", v.slider * (1 - x));
    o.c("gw" + I, "ga" + I, v.gcs[i]); o.c("ga" + I, "gp" + I, v.gcg[i]); o.r("gp" + I, "0", v.grg[i]); o.r("ga" + I, "go" + I, v.grs[i]); opamp(o, v.oa_a, "gp" + I, "go" + I, "go" + I); }
  o.r("o3c", "p3b", v.r98); o.r("p3b", "0", v.r99); o.r("o3b", "m3b", v.r101); o.c("o3b", "m3b", v.c67); o.r("m3b", "m100", v.r100); o.c("m100", "j13", v.c66); opamp(o, v.oa_a, "p3b", "m3b", "o3b");
  { double x = std::max(1e-4, std::min(1 - 1e-4, s.level)); o.r("j13", "0", v.level * (1 - x)); o.r("j14", "0", v.level * x); }   // LEVEL: Schleifer an Masse; oben = kleiner Widerstand im Gegenkopplungszweig
  o.r("o3b", "c68", v.r102); o.c("c68", "n2", v.c68); o.r("n2", "j14", v.r103); o.c("n2", "tp11", v.c69); o.r("tp11", "e", v.r105);
  if (s.eq) { o.r("e", "sum", 1.0); o.r("tp9", "d53", v.r53); o.r("d53", "0", 1e9); }
  else { o.r("tp9", "d53", v.r53); o.r("d53", "sum", 1.0); o.r("e", "0", v.r104); }
  o.r("fx", "sum", v.r63); o.c("fx", "sum", v.c47); opamp(o, v.oa_a, "0", "sum", "fx");
  o.out("fx"); o.out("tp9");
  if (dbg) for (auto &n : *dbg) o.out(n);
  (void)mon; return B; }
// ---------- Endstufe ab FX RETURN ----------
// Eingänge: u[0] FX RETURN (V), u[1] A (310 V), u[2] +Schiene, u[3] −Schiene, u[4] 1 (Festwerte). Ausgänge: 0 Lautsprecher, 1 Röhren-B+ (TP7), 2 TP4, 3 Gate+, 4 Gate−, 5 PREAMP OUT
inline Built buildPa(const Parts &v, const Setting &s, const std::vector<std::string> *dbg = nullptr) {
  Built B; dk::Net &o = B.net;
  auto tri = [&](int kind, const std::string &g, const std::string &p, const std::string &k) { int a = o.port(g, k); o.port(p, k); B.dev.push_back({kind, a, 2, nullptr}); o.c(g, p, kind == K_AX7 ? 1.7e-12 : 2.0e-12); return a; };
  o.src("ret", 0.1, 0); o.r("ret", "r61", v.r61); opamp(o, v.oa_a, "r61", "c2d", "c2d");   // R61 → IC2D (Puffer; Eingang hochohmig)
  o.c("c2d", "mt", v.c75); pot(o, "mt", "mw", "0", v.master, taper(s.master, v.log15)); o.c("mw", "c2p", v.c74); o.r("c2p", "0", v.r71); opamp(o, v.oa_a, "c2p", "pout", "pout");
  o.r("pout", "g1", v.r107 + v.r1); o.r("g1", "0", v.r2);
  tri(K_AX7, "g1", "a1", "k1"); o.r("k1", "0", v.r3p); o.c("k1", "0", v.c3p); o.r("BP", "a1", v.r4);
  tri(K_AX7, "a1", "BP", "k1b"); o.r("k1b", "0", v.r5);
  tri(K_AU7, "k1b", "a2u", "tp4"); o.r("BP", "a2u", v.r8p);
  tri(K_AU7, "g2l", "tp4", "k2l"); o.c("a2u", "g2l", v.c4p); o.r("g2l", "0", v.r6p); o.r("k2l", "0", v.r7p);
  // A und Q1 (TIP-50 als Emitterfolger: Ie = (Vb − Ve − Vbe)/re, Ib = Ie/β)
  o.src("A", v.r_a, 1); o.c("A", "0", v.c14p);
  o.r("A", "qb", v.r9p); o.c("qb", "0", v.c5p); o.r("qb", "j11", v.r81p); o.r("j11", "0", std::max(v.plate * taper(s.tgain, v.log15), 10.0)); o.c("j11", "0", v.c28p);
  { double g = 1 / v.q1_re; o.vccs("0", "BP", "qb", "BP", g); o.isrc("BP", "0", 4, g * v.q1_vbe); o.vccs("qb", "0", "qb", "BP", g / v.q1_beta); o.isrc("0", "qb", 4, g * v.q1_vbe / v.q1_beta); }
  o.r("BP", "0", 10e6);
  // Treiber und MOSFETs
  o.c("tp4", "gp", v.c6p); o.c("tp4", "gn", v.c7p); o.isrc("0", "gp", 4, v.i_q3); o.isrc("gn", "0", 4, v.i_q3);
  o.vccs("gp", "gn", "gp", "gn", 1 / v.r_bias); o.isrc("gn", "gp", 4, v.v_bias / v.r_bias);
  o.r("gp", "out", v.r16p); o.r("gn", "out", v.r17p);
  o.r("gp", "gpi", v.rgate); o.r("gn", "gni", v.rgate);
  { int p = o.port("gpi", "sn"); o.port("Vp", "sn"); B.dev.push_back({K_MN, p, 2, nullptr}); o.r("sn", "out", v.rsrcm); }
  { int p = o.port("sp", "gni"); o.port("sp", "Vn"); B.dev.push_back({K_MP, p, 2, nullptr}); o.r("sp", "out", v.rsrcm); }
  o.src("Vp", v.r_rail, 2); o.c("Vp", "0", v.c_rail); o.src("Vn", v.r_rail, 3); o.c("Vn", "0", v.c_rail);
  o.r("out", "0", v.r15p); o.r("out", "0", loadOhm(s));
  while (B.grp.size() < B.dev.size()) B.grp.push_back(0);
  o.out("out"); o.out("BP"); o.out("tp4"); o.out("gp"); o.out("gn"); o.out("pout");
  if (dbg) for (auto &n : *dbg) o.out(n);
  return B; }

struct Net1 {   // ein Netz mit Löser
  double fs = 48000; dk::Net net; dk::Runner run; dk::Compiler comp; Built bl;
  void apply(Built &&b) { bl = std::move(b); net = std::move(bl.net); { std::vector<dk::Dev> old = std::move(run.dev); run.dev = bl.dev; dk::Runner::keepMem(run.dev, old); } run.devGrp = bl.grp; run.fn = devFn; run.set(comp.compile(net, fs)); }
  void start(double fs_) { fs = fs_; run = dk::Runner(); run.dampFull = true; run.reuseStep = true; run.reuseRho = 0.1; }
  void seedV(const std::map<std::string, double> &g) { std::vector<double> V(net.nn + 1, 0.0); for (auto &kv : net.idx) { auto it = g.find(kv.first); if (it != g.end()) V[kv.second] = it->second; } seedVec(V); }
  void seedVec(const std::vector<double> &V) { for (size_t k = 0; k < net.C.size(); k++) run.h[k] = -run.s.gc[k] * (V[net.C[k].a] - V[net.C[k].b]);
    for (size_t k = 0; k < net.P.size(); k++) run.vp[k] = V[net.P[k].a] - V[net.P[k].b]; run.vp1 = run.vp; }
  void seedFrom(const Net1 &f, const dk::Vec &Vf) { std::vector<double> V(net.nn + 1, 0.0); for (auto &kv : net.idx) { auto it = f.net.idx.find(kv.first); if (it != f.net.idx.end() && it->second < (int)Vf.size()) V[kv.second] = Vf[it->second]; } seedVec(V); }
  std::complex<double> response(double f, const std::string &out) { std::vector<std::vector<double>> J; std::vector<std::pair<int,int>> dp;
    for (auto &d : run.dev) { std::vector<double> b((size_t)d.np * d.np); for (int a = 0; a < d.np; a++) for (int c = 0; c < d.np; c++) b[a * d.np + c] = run.Jd[(size_t)(d.p0 + a) * 16 + c]; J.push_back(b); dp.push_back({d.p0, d.np}); }
    return dk::acResponse(net, J, dp, f, 0, net.idx.at(out), 0); }
};
// Startwerte (Ruhespannungen etwa wie Testpunkt-Tabellen und ngspice-Gegenrechnung)
inline std::map<std::string, double> preGuess() { return {{"C", 300}, {"p1a", 203}, {"k1a", 0.65}, {"p1b", 157}, {"k1b", 1.4}, {"p2a", 204}, {"k2a", 5.9}, {"k2t", 4.6}, {"g2a", 4.6},
  {"p2b", 133}, {"k2", 19.9}, {"k2b", 19.3}, {"g2b", 19.3}, {"p3a", 136}, {"k3a", 1.0}, {"tp8", 137}, {"o", 24.7}, {"m20", 0}, {"mcw", 0}, {"mw", 0}, {"m", 0}}; }
inline std::map<std::string, double> paGuess() { return {{"A", 310}, {"qb", 294}, {"j11", 275}, {"BP", 280}, {"a1", 160}, {"k1", 1.2}, {"k1b", 160}, {"a2u", 270}, {"tp4", 165}, {"k2l", 8},
  {"Vp", 70}, {"Vn", -70}, {"gp", 3.5}, {"gpi", 3.5}, {"gn", -3.1}, {"gni", -3.1}, {"out", 0}, {"sn", 0}, {"sp", 0}}; }

struct Core {
  double fs = 48000; Parts v; Setting cur; Net1 pre, pa;
  double clipFx(double x) const { const double L = v.fx_clip; return L * std::tanh(x / L); }   // Ausgang IC2B: weiche Grenze bei ±14 V (Annahme)
  void apply(const Setting &s) { cur = s; pre.apply(buildPre(v, s)); pa.apply(buildPa(v, s)); }
  void init(double fs_, const Parts &pv, const Setting &s) { fs = fs_; v = pv; pre.start(fs); pa.start(fs); apply(s); pre.seedV(preGuess()); pa.seedV(paGuess()); }
  double y1[16], y2[16];
  double step(double x) { double u1[2] = {x, v.b_pre}; pre.run.step(u1, y1); double u2[5] = {clipFx(y1[0]), v.v_a, v.v_rail, -v.v_rail, 1.0}; pa.run.step(u2, y2); return y2[0]; }
  void settle(double seconds, const std::atomic<bool> *cancel = nullptr) { long n = (long)(seconds * fs); for (long i = 0; i < n; i++) { if (cancel && (i & 2047) == 0 && cancel->load()) return; step(0); } }
  // Kleinsignal: Instrument → FX SEND, FX RETURN → Lautsprecher (Röhren/MOSFETs im Arbeitspunkt)
  std::complex<double> respPre(double f) { return pre.response(f, "fx"); }
  std::complex<double> respPa(double f, const std::string &out = "out") { return pa.response(f, out); }
};
} // namespace svt3
