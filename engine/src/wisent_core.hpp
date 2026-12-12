// Wisent Echoreck = Nachbau des Binson Echorec PE 603 T (Röhren-Echogerät mit Magnettrommel, ein Aufnahme- und vier Wiedergabeköpfe).
// Quelle Schaltung: Nachzeichnung „Echorec PE603T“ (H.-J. Duchert, Stand 12.10.97, „Alle Angaben ohne Gewähr“) und der Werksplan „Wiring diagram of the
// P.E. 603-T Echorec“ (beide nicht im Repository, docs/wisent/SCHALTPLAN.md). Trommel: Messwerte von Effectrode an einem T7E (nicht am PE 603 T; „Binson
// Echorec memory system“: Trommel 4,7″, Kopfabstand 1,3″ = 33,0 mm, 71 U/min, Stahldraht 0,1 mm, Spalt Aufnahme 10 µm, Wiedergabe 5 µm, Löschen mit
// Dauermagneten); ab 1.10 Bahngeschwindigkeit 443,8 mm/s (0,845 s je Umdrehung) und Kopfabstand 33,02 mm → 74,4/148,8/223,2/297,6 ms bei 50 Hz.
// Elektronik als zwei Netze im Zeitbereich (dk.hpp); die Trommel liegt zwischen Aufnahmekopf-Strom (Ausgang des Aufnahmenetzes) und den vier
// Kopfspannungen (Eingänge des Wiedergabenetzes); die kleinste Lesetiefe (HEAD 20 ms bei Varispeed 2 und 60 Hz) ist 8,3 ms, also ohne Rückwirkung im selben Abtastwert.
// Signalweg: Eingang → V4A (ECC83) → [TD 1 M: trocken → 330 k → V4B] / [100 k ∥ 820 pF → INPUT 0,5 M → V5A]; V5A + V5B (gemeinsame Anode, 47 k):
//   Mischer aus Eingang und Rückkopplung (V5B ← LENGTH OF SWELL ← TF ← F) → 330 k ∥ 150 pF / 120 k / 560 k ∥ 10 nF → V6A (ECC82) → 27 k → Aufnahmekopf.
//   Wiedergabe je Kopf: Kopf ∥ 220 pF → 2,2 nF → ½ ECC83 (V1A/B, V2A/B, 10 M, Kathode an Masse) → 47 k; Anode → 20 nF + TSC 10 k, 330 pF, 10 nF → H_k;
//   H_k → TSW 0,5 M (Abgriff → 330 k → Swell-Schiene W); H_k → obere Taste → 100 k → T → 220 k → N (270 k) bzw. untere Taste → 100 k → B → 220 k → X (270 k).
//   Betriebsart: ECHO G–X; REPEAT G–X und F–N; SWELL G–W und F–N (Deutung der Schaltermatrix, SCHALTPLAN.md). G (470 k) → V3A → 22 nF → BASS/TREBLE
//   (passiv, Baxandall) → VOLUME 0,5 M → 330 k → Mischpunkt (47 k) ← 330 k ← trocken; 10 nF → V4B (Kathodenfolger, Gitterableitung gebootstrappt); Ausgang 270 nF / 47 k.
//   Nicht gerechnet: V6B (zweite Hälfte der ECC82, im Plan ohne Aufgabe im Signalweg), das magische Auge EM84 nur als Anzeige.
#pragma once
#define DK_FAST    // Abkürzungen im Löser und in den Kennlinien wie beim Loldano (dk.hpp, b15_core.hpp)
#define B15_FAST
#define DK_KEEPLU
#define B15_TAB
// ab 1.10: NaN im Löser als Fehlschlag erkennen (dk.hpp; andere Plugins unverändert)
#define DK_NANSAFE
#include "b15_core.hpp"
#include "dk.hpp"
#include "dk_inplace.hpp"
#include <atomic>
#include <cstdint>
#include <complex>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
namespace wisent {
using b15::PI;
static const b15::TriodeD T12AX7 = {2.019059e-3, 2.02928, 100, 1.26};   // wie Laney/Loldano
enum Kind { K_AX7 = 0, K_AU7 = 1 };
inline void devFn(const dk::Dev &d, const double *v, double *i, double *J) { if (d.kind == K_AU7) b15::triodeK(b15::K12AU7, v, i, J); else b15::triodeD(T12AX7, v, i, J); }
inline double taperA(double x) { const double s = 1 / 0.15 - 1, b = s * s; return (std::pow(b, x) - 1) / (b - 1); }   // logarithmisch (15 % in der Mitte, Annahme wie beim Loldano):
// im Werksplan „B“ (INPUT, VOLUME „0,5 B“); „A“ (LENGTH OF SWELL „0,25 A“, BASS/TREBLE „1 MA“) rechnet das Modell linear. Der Name taperA ist historisch.
inline double clamp01(double x) { return std::isfinite(x) ? std::min(1.0, std::max(0.0, x)) : 0.5; }

struct Parts {
  // Eingang, V4A (Plan)
  // TD (Trocken-Trimmer): Grundstellung 0,87 (die Stellung kommt aus Setting::dry).
  double rin = 47e3, cin = 47e-9, rg4 = 1e6, ra4 = 100e3, c41 = 47e-9, ptd = 1e6, td = 0.87;
  // 0,87 = Verhältnis 2/3 unter Last (am Schleifer hängen 330 k + 47 k); bis 1.7 0,67 = Verhältnis ohne Last. Die Planangabe „0,06 V → 0,04 V“ steht in beiden
  // Werksplänen an der Buchse unter den 4,7 k, nicht am Schleifer von TD; 0,87 ist also eine freie Grundstellung (der Ausgang ist auf trocken = Eingang geeicht)
  // 4,7 k von n6 führt zur Buchse 7 (offen, nicht im Netz)
  double rpre = 100e3, cpre = 820e-12, pin = 0.5e6, c5a = 10e-9, rg5a = 1e6;
  // Mischer V5A/V5B
  // TF: Rückkopplungs-Trimmer (abgeglichen, wisenttest thr)
  double rk5 = 560, ra5 = 47e3, c5b = 10e-9, cg5b = 470e-12, rg5b = 1e6, ptf = 0.25e6, tf = 0.40, plos = 0.25e6, rlos = 47e3;
  // ab 1.10: Eingangskapazität von V5B (Cgk + Miller über Cga bei Verstärkung −20) am Gitter, im Wiedergabenetz (V5B selbst rechnet das Aufnahmenetz)
  double cm5b = 36.4e-12;
  // Aufnahmeverstärker V6A, Aufnahmekopf
  double c5o = 47e-9, ptm = 0.5e6 /* TM, im Werksplan und in der Nachzeichnung „0,5 K“ (Schreibfehler; 0,5 MΩ steht im Plan PE 603 TU) */, rx1 = 330e3, cx1 = 150e-12, rx2 = 120e3, rx3 = 560e3, cx3 = 10e-9, ra6 = 47e3, rk6 = 1.5e3, ck6 = 22e-9, c6o = 47e-9, rrec = 27e3;
  // Köpfe (ab 1.10): Photovox-Datenblatt für B2/Export (Effectrode, Head Specifications): Wiedergabekopf 900 mH ±25 %, 600 Ω; Aufnahmekopf 300 mH ±25 %, 400 Ω.
  // Ob der PE 603 T dieselben Köpfe hat, ist nicht belegt. Bis 1.9 0,1 H (angenommen). Wiedergabekopf mit Verlustwiderstand parallel zur Induktivität
  // (Wirbelströme, Annahme): die Resonanz mit 220 pF liegt dann bei etwa 11 kHz (Effectrode: „bis etwa 10–12 kHz“) und überhöht nur wenige dB.
  // Aufnahmekopf: 400–500 Ω (Effectrode)
  double rh_rec = 450, lh_rec = 0.3;
  double rh_pb = 650, lh_pb = 0.9, rlp_pb = 68e3, ch_pb = 220e-12, cpb = 2.2e-9, rgpb = 10e6, rapb = 47e3, ctsc = 20e-9, ptsc = 10e3, tsc = 0.5, cpbs = 330e-12, cpbo = 10e-9, ptsw = 0.5e6, tsw = 1.0, rsw = 330e3;
  double vapb = 120, iapb = 0.85e-3;   // Arbeitspunkt (Plan: 120 V an 47 k aus 160 V)
  // Schaltermatrix
  double rhead = 100e3, rtn = 220e3, rn = 270e3, rbx = 220e3, rx = 270e3, rg3 = 470e3;
  double c3i = 10e-9;   // Koppelkondensator vor dem Gitter V3A (ab 1.8): im Wiring diagram des PE 603 T gezeichnet, Wert dort nicht angegeben; 10 nF aus dem Werksplan PE 603 TU („10 KpF“)
  // V3A, Klangregelung, VOLUME, V4B
  double ra3 = 47e3, rk3 = 1.5e3, ck3 = 22e-9, c3o = 22e-9, rbs1 = 47e3, pbass = 1e6, cb1 = 2.2e-9, cb2 = 22e-9, rbs2 = 10e3, rbo = 100e3, ctr1 = 220e-12, ptreb = 1e6, ctr2 = 2.2e-9, pvol = 0.5e6;
  double rmix = 330e3, rdry = 330e3, rmx = 47e3, cmx = 10e-9, rk4b = 1.5e3, rb4b = 47e3, rgl4b = 1e6, cg4b = 100e-12, cout = 270e-9, rout = 47e3;
  // Arbeitspunkt V4B (Rechnung mit Röhrenmodell; V4B linear)
  double va4b = 125, ia4b = 0.72e-3;
  double cgk = 1.6e-12, cga = 1.7e-12;   // Röhrenkapazitäten 12AX7 (Datenblatt)
  double b1 = 280, b2 = 220, b3 = 160;   // Anodenspannungen laut Plan (Netzteil ideal, Annahme)
  double ron = 1.0, roff = 1e11;         // Schalter
};
enum Mode { M_ECHO = 0, M_REPEAT = 1, M_SWELL = 2 };
struct Setting {
  double input = 0.25, swell = 0.5, volume = 1.0, bass = 0.5, treble = 0.5;   // Regler 0 … 1
  // Trimmer TD (Trocken-Anteil, im Gerät innen; 0,87 = Grundstellung), als Modell-Regler DRY
  double dry = 0.87;
  int mode = M_REPEAT; bool out[4] = {false, true, false, false}, fb[4] = {false, true, false, false};   // untere Reihe: Köpfe zum Ausgang, obere: Köpfe in die Rückkopplung
};
// Schwelle der Schleife (REPEAT oder SWELL): LENGTH OF SWELL (0 … 1), ab der die Schleifenverstärkung bei irgendeiner Frequenz 0 dB erreicht, über der
// Bandgeschwindigkeit r = v/v(50 Hz); > 1 = schwingt nicht. Gemessen mit Core::loopMax (wisenttest table erzeugt die Tabellen, wisenttest thr prüft sie
// und vergleicht die Schwelle mit dem Zeitbereich). Gültig für WOBBLE 0 (Taumeln dämpft zusätzlich) und alle Kopftasten der unteren Reihe aus (gedrückte
// untere Tasten belasten H und senken die Schleife etwas, die Tabelle liegt also auf der sicheren Seite).
// n = Zahl der gedrückten Rückkopplungsköpfe. orig = Köpfe in Originalstellung (dann die genaue Schwelle, schlechteste Kombination aus n Köpfen);
// sonst eine Schranke für beliebige Stellungen (alle n Schleifen gleichphasig: n·|Schleife eines Kopfs| ≥ 1).
inline double loopThreshold(double r, int n = 1, bool orig = true) {
  static const double R[] = {0.25, 0.4, 0.55, 0.7, 0.8, 0.9, 1.0, 1.1, 1.2, 1.4, 1.7, 2.0, 2.2, 2.4};
  // [orig][n − 1][r]
  static const double T[2][4][14] = {
    {{2, 2, 0.994, 0.907, 0.864, 0.827, 0.795, 0.766, 0.706, 0.569, 0.366, 0.185, 0.095, 0.031}, {2, 0.958, 0.841, 0.768, 0.731, 0.7, 0.674, 0.65, 0.608, 0.474, 0.272, 0.109, 0.036, 0}, {2, 0.885, 0.779, 0.712, 0.679, 0.652, 0.627, 0.606, 0.571, 0.438, 0.239, 0.084, 0.018, 0}, {2, 0.838, 0.74, 0.678, 0.648, 0.622, 0.6, 0.581, 0.551, 0.419, 0.221, 0.072, 0.009, 0}},
    {{2, 2, 0.994, 0.907, 0.864, 0.827, 0.795, 0.766, 0.706, 0.569, 0.366, 0.185, 0.095, 0.031}, {2, 0.965, 0.842, 0.771, 0.732, 0.704, 0.677, 0.651, 0.611, 0.477, 0.276, 0.114, 0.038, 0}, {2, 0.969, 0.874, 0.806, 0.767, 0.723, 0.678, 0.633, 0.577, 0.462, 0.291, 0.144, 0.069, 0.013}, {2, 2, 0.926, 0.846, 0.794, 0.739, 0.684, 0.628, 0.573, 0.467, 0.319, 0.187, 0.115, 0.054}} };
  if (n < 1) return 2; if (n > 4) n = 4; const double *t = T[orig ? 1 : 0][n - 1];
  if (!(r > R[0])) return t[0]; if (r >= R[13]) return t[13]; int i = 0; while (r > R[i + 1]) i++; const double a = (r - R[i]) / (R[i + 1] - R[i]); return t[i] + a * (t[i + 1] - t[i]); }
// Reglerstellungen gleiten (höchstens st je Aufruf; Plugin und Seite: alle 32 Abtastwerte bei 48 kHz, gleiche Zeit bei jeder Rate und Blockgröße), Tasten wirken sofort;
// true = Einstellung geändert
inline bool glideTo(Setting &c, const Setting &t, double st = 0.01) { bool ch = false;
  auto g = [&](double &x, double y) { if (x != y) { x = std::fabs(y - x) <= st ? y : x + (y > x ? st : -st); ch = true; } };
  g(c.input, t.input); g(c.swell, t.swell); g(c.volume, t.volume); g(c.bass, t.bass); g(c.treble, t.treble); g(c.dry, t.dry);
  if (c.mode != t.mode) { c.mode = t.mode; ch = true; } for (int k = 0; k < 4; k++) { if (c.out[k] != t.out[k]) { c.out[k] = t.out[k]; ch = true; } if (c.fb[k] != t.fb[k]) { c.fb[k] = t.fb[k]; ch = true; } }
  return ch; }
// nur Tasten übernehmen (Plugin: Tasten wirken sofort, Regler gleiten im festen Zeitraster); true = geändert
inline bool buttonsTo(Setting &c, const Setting &t) { bool ch = false; if (c.mode != t.mode) { c.mode = t.mode; ch = true; }
  for (int k = 0; k < 4; k++) { if (c.out[k] != t.out[k]) { c.out[k] = t.out[k]; ch = true; } if (c.fb[k] != t.fb[k]) { c.fb[k] = t.fb[k]; ch = true; } } return ch; }
inline bool sameKnobs(const Setting &a, const Setting &b) { return a.input == b.input && a.swell == b.swell && a.volume == b.volume && a.bass == b.bass && a.treble == b.treble && a.dry == b.dry; }
inline bool sameSetting(const Setting &a, const Setting &b) { if (!sameKnobs(a, b) || a.mode != b.mode) return false; for (int k = 0; k < 4; k++) if (a.out[k] != b.out[k] || a.fb[k] != b.fb[k]) return false; return true; }
// Zwei Teilnetze (gleiche Rechnung, weniger Aufwand als ein gemeinsames): Aufnahme (V4A, V5A/V5B, V6A; nichtlinear) und Wiedergabe (vier Kopfstufen linear,
// Schaltermatrix, V3A als Röhre, Klangregelung, V4B linear). Übergabe: Abgriff TD (trocken; in der Aufnahme mit 330 k + 47 k belastet, wie am Mischpunkt fast
// an Masse; in der Wiedergabe ab 1.10 als Ersatzquelle mit dem Innenwiderstand des Abgriffs, Core::rth) und Gitter V5B (in der Wiedergabe mit 10 nF, 470 pF,
// 36 pF, 1 M gerechnet, in der Aufnahme als Quelle; Gitterstrom von V5B dabei ohne Rückwirkung). Nicht gerechnet: der Rückweg Echo → Mischpunkt → TD → INPUT.
enum { RO_REC = 0, RO_MTR, RO_DRY, RO_NO };
enum { RU_IN = 0, RU_B1, RU_B2, RU_B3, RU_G5B, RU_NO };
enum { PO_OUT = 0, PO_G5B, PO_NO };
enum { PU_DRY = 0, PU_H0, PU_B2 = PU_H0 + 4, PU_NO };
// Veränderliche Widerstände (ab 1.10): Regler und Tasten ändern nur diese Werte im bestehenden Netz (dk::InPlace, ohne Speicheranforderung)
// Aufnahme: TD (2), INPUT (2), Ersatzlast am Abgriff (fest; für den Innenwiderstand beim Einrichten)
enum { VR_TD = 0, VR_IN = 2, VR_LOAD = 4, VR_NO };
enum { VP_FB = 0, VP_OUT = 4, VP_GSX = 8, VP_GSW, VP_FN, VP_LOS, VP_BASS = VP_LOS + 2, VP_TREB = VP_BASS + 2, VP_VOL = VP_TREB + 2, VP_DRYR = VP_VOL + 2, VP_NO };
struct Built { dk::Net net; std::vector<dk::Dev> dev; std::vector<int> grp; std::vector<int> var; };
// Werte der veränderlichen Widerstände (gleiche Formeln beim Aufbau und beim Verstellen)
inline void potV(double R, double x, double *r) { r[0] = std::max(R * (1 - x), 1.0); r[1] = std::max(R * x, 1.0); }
inline void recVals(const Parts &v, const Setting &s, double *r) { potV(v.ptd, clamp01(s.dry), r + VR_TD); potV(v.pin, taperA(clamp01(s.input)), r + VR_IN); r[VR_LOAD] = v.rdry + v.rmx; }
inline void pbVals(const Parts &v, const Setting &s, double rth, double *r) {
  for (int k = 0; k < 4; k++) { r[VP_FB + k] = s.fb[k] ? v.rhead : v.roff; r[VP_OUT + k] = s.out[k] ? v.rhead : v.roff; }
  r[VP_GSX] = s.mode != M_SWELL ? v.ron : v.roff; r[VP_GSW] = s.mode == M_SWELL ? v.ron : v.roff; r[VP_FN] = s.mode != M_ECHO ? v.ron : v.roff;
  potV(v.plos, clamp01(s.swell), r + VP_LOS); potV(v.pbass, clamp01(s.bass), r + VP_BASS); potV(v.ptreb, clamp01(s.treble), r + VP_TREB); potV(v.pvol, taperA(clamp01(s.volume)), r + VP_VOL);
  r[VP_DRYR] = std::max(rth, 1.0); }
// Innenwiderstand am Abgriff von TD (Stellung x): oberer Teil plus Quelle an p1 (zp, ohne TD; beim Einrichten gemessen) parallel zum unteren Teil
inline double tdRth(const Parts &v, double x, double zp) { x = clamp01(x); const double up = std::max(v.ptd * (1 - x), 1.0) + zp, lo = std::max(v.ptd * x, 1.0); return up * lo / (up + lo); }

// Kleinsignalwerte einer 12AX7 am Arbeitspunkt (Ua, Ia): Steilheit, Innenwiderstand
inline void smallSignal(double va, double ia, double &gm, double &rp) {
  double lo = -5, hi = 1; for (int it = 0; it < 80; it++) { double m = 0.5 * (lo + hi), o[3]; b15::dempwolf(T12AX7, m, va, o); if (o[0] > ia) hi = m; else lo = m; }
  double o[3]; b15::dempwolf(T12AX7, 0.5 * (lo + hi), va, o); gm = o[1]; rp = 1 / o[2]; }

struct Helpers { dk::Net &o; std::vector<dk::Dev> &dev; Built &B; const Parts &v; int G = 0;
  void mark() { while (B.grp.size() < dev.size()) B.grp.push_back(G); G++; }
  int tri(int kind, const std::string &g, const std::string &p, const std::string &k) { int a = o.port(g, k); o.port(p, k); dev.push_back({kind, a, 2, nullptr}); o.c(g, k, v.cgk); o.c(g, p, v.cga); return a; }
  // veränderlicher Widerstand: Index in net.R unter dem Platz slot merken
  void var(int slot, const std::string &a, const std::string &b, double r) { if ((int)B.var.size() <= slot) B.var.resize(slot + 1, -1); B.var[slot] = (int)o.R.size(); o.r(a, b, r); }
  void pot(int slot, const std::string &a, const std::string &w, const std::string &b, const double *r) { var(slot, a, w, r[0]); var(slot + 1, w, b, r[1]); }
  void coil(const std::string &a, const std::string &b, double L) { dk::Mat m(1, 1); m(0, 0) = L; o.coupled({{a, b}}, m); } };

inline Built buildRec(const Parts &v, const Setting &s) {
  Built B; dk::Net &o = B.net; Helpers h{o, B.dev, B, v}; double r[VR_NO]; recVals(v, s, r);
  o.src("B1", 1.0, RU_B1); o.src("B2", 1.0, RU_B2); o.src("B3", 1.0, RU_B3);
  // Eingang, V4A
  o.src("in", 1.0, RU_IN); o.r("in", "0", v.rin); o.c("in", "g4", v.cin); o.r("g4", "0", v.rg4); h.tri(K_AX7, "g4", "p4", "0"); o.r("B3", "p4", v.ra4);
  h.mark();
  o.c("p4", "p1", v.c41); h.pot(VR_TD, "p1", "dry", "0", r); h.var(VR_LOAD, "dry", "0", r[VR_LOAD]);
  o.r("p1", "n6", v.rpre); o.c("p1", "n6", v.cpre);
  h.pot(VR_IN, "n6", "iw", "0", r + VR_IN); o.c("iw", "g5a", v.c5a); o.r("g5a", "0", v.rg5a);
  // Mischer V5A + V5B (Gitter V5B aus der Wiedergabe)
  h.tri(K_AX7, "g5a", "pm", "k5a"); o.r("k5a", "0", v.rk5); o.src("g5b", 1.0, RU_G5B); h.tri(K_AX7, "g5b", "pm", "k5b"); o.r("k5b", "0", v.rk5); o.r("B2", "pm", v.ra5);
  h.mark();
  // Aufnahmeverstärker V6A (ECC82), Aufnahmekopf mit 1-Ω-Messwiderstand
  o.c("pm", "r1", v.c5o); o.r("r1", "0", v.ptm); o.r("r1", "x6", v.rx1); o.c("r1", "x6", v.cx1); o.r("x6", "y6", v.rx2); o.r("y6", "0", v.rx3); o.c("y6", "0", v.cx3);
  h.tri(K_AU7, "x6", "p6", "k6"); o.r("B1", "p6", v.ra6); o.r("k6", "0", v.rk6); o.c("k6", "0", v.ck6);
  o.c("p6", "q6", v.c6o); o.r("q6", "tr", v.rrec); o.r("tr", "trl", v.rh_rec); h.coil("trl", "trs", v.lh_rec); o.r("trs", "0", 1.0);
  h.mark();
  o.out("trs"); o.out("r1"); o.out("dry");
  return B; }

inline Built buildPb(const Parts &v, const Setting &s, double rth) {
  Built B; dk::Net &o = B.net; Helpers h{o, B.dev, B, v}; double r[VP_NO]; pbVals(v, s, rth, r);
  // trockenes Signal: Leerlaufspannung am Abgriff von TD hinter dessen Innenwiderstand (ab 1.10; bis 1.9 ideale Quelle, Echo dadurch 0,3 dB zu leise)
  o.src("dryv", 1.0, PU_DRY); h.var(VP_DRYR, "dryv", "dry", r[VP_DRYR]);
  // Wiedergabe: vier gleiche Stufen, linear (50 mV effektiv beim Planpegel, bis 0,5 V bei schwingender Schleife): Steilheit und Innenwiderstand am Arbeitspunkt
  double gm, rp; smallSignal(v.vapb, v.iapb, gm, rp);
  for (int k = 0; k < 4; k++) { std::string K = std::to_string(k), ha = "ha" + K, hb = "hb" + K, g = "pg" + K, p = "pp" + K, hh = "h" + K;
    o.src(ha, v.rh_pb, PU_H0 + k); h.coil(ha, hb, v.lh_pb); o.r(ha, hb, v.rlp_pb); o.c(hb, "0", v.ch_pb); o.c(hb, g, v.cpb); o.r(g, "0", v.rgpb);
    // Anodenwiderstand nach B3 = für Wechselstrom an Masse; Kathode an Masse
    o.vccs(p, "0", g, "0", gm); o.r(p, "0", rp); o.c(g, p, v.cga); o.c(g, "0", v.cgk); o.r(p, "0", v.rapb);
    o.c(p, "ts" + K, v.ctsc); o.r("ts" + K, "0", std::max(v.ptsc * v.tsc, 1.0)); o.c(p, "0", v.cpbs); o.c(p, hh, v.cpbo);
    const double tw[2] = {std::max(v.ptsw * (1 - v.tsw), 1.0), std::max(v.ptsw * v.tsw, 1.0)}; o.r(hh, "sw" + K, tw[0]); o.r("sw" + K, "0", tw[1]); o.r("sw" + K, "W", v.rsw);
    h.var(VP_FB + k, hh, "T", r[VP_FB + k]); h.var(VP_OUT + k, hh, "B", r[VP_OUT + k]); }
  // Schaltermatrix, Betriebsart
  o.r("T", "N", v.rtn); o.r("N", "0", v.rn); o.r("B", "X", v.rbx); o.r("X", "0", v.rx); o.r("G", "0", v.rg3); o.c("Gs", "G", v.c3i); o.r("Gs", "0", v.roff);
  h.var(VP_GSX, "Gs", "X", r[VP_GSX]); h.var(VP_GSW, "Gs", "W", r[VP_GSW]); h.var(VP_FN, "F", "N", r[VP_FN]); o.r("W", "0", v.roff); o.r("F", "0", v.roff);
  // Rückkopplung: F → TF (Trimmer) → LENGTH OF SWELL → 10 nF → Gitter V5B (470 pF, Eingangskapazität der Röhre, 1 M)
  { double t[2]; potV(v.ptf, v.tf, t); o.r("F", "lt", t[0]); o.r("lt", "0", t[1]); } h.pot(VP_LOS, "lt", "lw", "lb", r + VP_LOS); o.r("lb", "0", v.rlos);
  o.c("lw", "g5b", v.c5b); o.c("g5b", "0", v.cg5b); o.c("g5b", "0", v.cm5b); o.r("g5b", "0", v.rg5b);
  // V3A als Röhre (nichtlinear): bei Normaldrehzahl praktisch linear; sie begrenzt erst bei schwingender Schleife mit schneller Trommel (hohe Frequenzen,
  // Ableitung) den Echopegel wie im Gerät. Danach Klangregelung, VOLUME. V4B linear (Kathodenfolger, Kleinsignal am Arbeitspunkt).
  o.src("B2p", 1.0, PU_B2); h.tri(K_AX7, "G", "p3", "k3"); o.r("B2p", "p3", v.ra3); o.r("k3", "0", v.rk3); o.c("k3", "0", v.ck3); o.c("p3", "t1", v.c3o); h.mark();
  // Rechtsanschlag (1) = mehr Tiefen (geprüft: wisenttest tone)
  o.r("t1", "b4", v.rbs1); h.pot(VP_BASS, "b4", "bw", "b5", r + VP_BASS); o.r("b5", "0", v.rbs2); o.c("b4", "bw", v.cb1); o.c("bw", "b5", v.cb2); o.r("bw", "vo", v.rbo);
  o.c("t1", "tt", v.ctr1); h.pot(VP_TREB, "tt", "tw", "tb", r + VP_TREB); o.c("tb", "0", v.ctr2); o.r("tw", "vo", 1.0);
  h.pot(VP_VOL, "vo", "vw", "0", r + VP_VOL);
  // V4B: Mischung trocken + Echo, Kathodenfolger
  o.r("vw", "mx", v.rmix); o.r("dry", "mx", v.rdry); o.r("mx", "0", v.rmx); o.c("mx", "g4b", v.cmx); o.c("g4b", "0", v.cg4b); o.r("g4b", "bs", v.rgl4b);
  { double g4, r4; smallSignal(v.va4b, v.ia4b, g4, r4); o.vccs("0", "k4b", "g4b", "k4b", g4); o.r("0", "k4b", r4); o.c("g4b", "k4b", v.cgk); o.c("g4b", "0", v.cga); }
  o.r("k4b", "bs", v.rk4b); o.r("bs", "0", v.rb4b); o.c("k4b", "out", v.cout); o.r("out", "0", v.rout);
  o.out("out"); o.out("g5b");
  return B; }


// ---- 2-fach-Überabtastung mit IIR-Halbbändern (zwei Allpassketten, Polyphasen; Entwurf nach dem elliptischen Verfahren von L. de Soras, „hiir“) ----
// Keine Vorschwinger, kleine Gruppenlaufzeit; Sperrdämpfung 99 dB, Welligkeit unter 1e-9 dB (Fehlerprüfung 1.9); Laufzeit prüft wisenttest lat.
struct HBCoef { std::vector<double> c;
  explicit HBCoef(int n = 8, double tbw = 0.04) {
    double k = std::tan((1 - 2 * tbw) * PI / 4); k *= k; const double ks = std::pow(1 - k * k, 0.25), e = 0.5 * (1 - ks) / (1 + ks), e4 = e * e * e * e;
    const double q = e * (1 + e4 * (2 + e4 * (15 + 150 * e4))); const int order = 2 * n + 1; c.resize(n);
    for (int idx = 0; idx < n; idx++) { const int cc = idx + 1; double num = 0, den = 0;
      { int i = 0, j = 1; double t; do { t = std::pow(q, i * (i + 1)) * std::sin((2 * i + 1) * cc * PI / order) * j; num += t; j = -j; i++; } while (std::fabs(t) > 1e-100); num *= std::pow(q, 0.25); }
      { int i = 1, j = -1; double t; do { t = std::pow(q, i * i) * std::cos(2 * i * cc * PI / order) * j; den += t; j = -j; i++; } while (std::fabs(t) > 1e-100); den += 0.5; }
      double ww = num / den; ww *= ww; const double x = std::sqrt((1 - ww * k) * (1 - ww / k)) / (1 + ww); c[idx] = (1 - x) / (1 + x); } } };
inline const HBCoef &hbCoef() { static const HBCoef h; return h; }
struct Up2 { double x[8] = {}, y[8] = {};   // ein Eingangswert → zwei Werte der doppelten Rate
  void reset() { for (int i = 0; i < 8; i++) x[i] = y[i] = 0; }
  void run(double in, double &o0, double &o1) { const std::vector<double> &c = hbCoef().c; double ev = in, od = in;
    for (int i = 0; i < 8; i += 2) { double t0 = (ev - y[i]) * c[i] + x[i], t1 = (od - y[i + 1]) * c[i + 1] + x[i + 1]; x[i] = ev; x[i + 1] = od; y[i] = t0; y[i + 1] = t1; ev = t0; od = t1; }
    o0 = ev; o1 = od; } };
struct Down2 { double x[8] = {}, y[8] = {};   // zwei Werte der doppelten Rate → ein Ausgangswert
  void reset() { for (int i = 0; i < 8; i++) x[i] = y[i] = 0; }
  double run(double i0, double i1) { const std::vector<double> &c = hbCoef().c; double s0 = i1, s1 = i0;
    for (int i = 0; i < 8; i += 2) { double t0 = (s0 - y[i]) * c[i] + x[i], t1 = (s1 - y[i + 1]) * c[i + 1] + x[i + 1]; x[i] = s0; x[i + 1] = s1; y[i] = t0; y[i + 1] = t1; s0 = t0; s1 = t1; }
    return 0.5 * (s0 + s1); } };
// ---- Trommel: Stahldraht, Aufnahme mit Vormagnetisierung (Sättigung), vier Wiedergabeköpfe, Löschmagnet ----
// Ab 1.10 führt die Trommel den Ort der Spur mit: je geschriebenem Abtastwert der aufsummierte Weg X (m). Ein Kopf im Abstand L hinter dem Aufnahmekopf
// liest die Stelle mit X(jetzt) − X(Stelle) = L (bis 1.9: Verzögerung L/v mit der augenblicklichen Geschwindigkeit; beim Drehzahlwechsel las das bis
// 55-fach schnell und beim Abbremsen rückwärts). So hört man wie am Gerät v(jetzt)/v(Aufnahme); Gleichlauf, Leiern, Löschrest und Kopfstellung folgen daraus.
struct Drum {
  // Bahngeschwindigkeit bei 50 Hz (m/s), Umfang (m), Kopfabstand (m)
  double fs = 48000, v50 = 0.4438, circ = 0.375, gap = 0.4438 * 1e-3 * (1000 * 34e-3 / 0.457);
  // gap = 33,018 mm: so bleibt die Echozeit genau HEAD_MS0 = 74,398 ms (die Einheit des Parameters HEAD seit 1.4); Effectrode: 1,3″ = 33,0 mm, 71 U/min
  double v = 0.4438, vT = 0.4438, aV = 0;
  // Abstand Kopf–Draht, Spalt, Aufnahme-Tiefpass, Sättigung, Löschrest −50 dB, Rauschen, Gleichlauf, Kopfempfindlichkeit
  double dsp = 33e-6, gpb = 5e-6, fRec = 12000, isat = 1, eraseRes = 0.0032, hiss = 0, wowA = 0.0005, kh = 1;
  // dsp: bis 1.9 31 µm bei 457 mm/s (wie 30,1 µm bei 443,8 mm/s, der Abstandsverlust hängt an d/v); ab 1.10 mit den neuen Köpfen auf 33 µm abgeglichen, so dass
  // das Echo bis 8 kHz wie 1.9 klingt (auf 0,3 dB); kein Messwert.
  // wowA: Gleichlauf ±0,05 % (Wert des Plattenspielers Garrard 401 bei Effectrode, kein Echorec-Messwert), ab 1.10 als Schwankung der Bahngeschwindigkeit
  // einmal je Umdrehung, wie das Leiern wobS (bis 1.9 als Schwankung der Verzögerung, bei langen Köpfen 15-fach zu groß).
  // Spur: buf = Magnetisierung (für den Löschrest), fbuf = daraus die Kopfspannung (FIR beim Schreiben; die vier Köpfe lesen dieselbe Spur an ihrer Stelle),
  // xs = Ort (aufsummierter Weg) jedes geschriebenen Werts. Alle drei nach der Stelle auf der Spur geordnet (Index = Stelle; ab 1.10 auch fbuf: das FIR
  // rechnet die Stelle s, sobald die Magnetisierung bis s + ma geschrieben ist). wa: Zahl der geschriebenen Werte, sp: nächste noch nicht gerechnete Stelle
  std::vector<float> buf, fbuf; std::vector<double> xs; int N = 0, w = 0; long wa = 0, sp = 0; double X = 0, ph = 0, lp = 0, aLp = 0; uint32_t rng = 22222;
  // Ort und Phase des laufenden Abtastwerts (read rechnet sie, write legt sie ab)
  double Xc = 0, phc = 0; bool adv = false;
  // Wiedergabe-FIR: d/dt × Abstandsverlust × Spaltverlust, linearphasig, Tukey-Fenster. Ab 1.10 wächst das Fenster mit v50/v (±1,2 ms bei 50 Hz, bis ±4,8 ms
  // bei Varispeed 0,25; vorher immer ±1,2 ms, bei langsamer Trommel fehlten 3,2 dB bei 50 Hz); gemeinsame Mitte M, gerechnet wird nur der belegte Teil ±ma.
  static constexpr double TW = 1.2e-3, TWMAX = 4.8e-3; int nf = 0, M = 0, ma = 0; std::vector<double> fir; std::vector<std::vector<double>> firT; std::vector<int> mT;
  // Zeit zwischen zwei Köpfen, Umdrehung (bei der augenblicklichen Geschwindigkeit; Anzeige)
  double tau1 = 0.0744, trev = 0.845;
  // Kopfpositionen (ab 1.4, Modell): Lage der vier Wiedergabeköpfe in Vielfachen des Kopfabstands gap (Original 1, 2, 3, 4). hm gleitet zu hmT
  // (Zeitkonstante 0,15 s bei 50 Hz, ab 1.10 langsamer bei langsamer Trommel: gleiche Leserate bei jeder Geschwindigkeit).
  double hm[4] = {1, 2, 3, 4}, hmT[4] = {1, 2, 3, 4}, aH = 0;
  // Feste Abweichung der Kopflagen (ab 1.10, Annahme): am Gerät sind die Abstände nicht auf Hundertstelmillimeter gleich. Mit genau gleichen Abständen
  // schwangen mehrere Rückkopplungsköpfe bei 50 Hz fast nie (Fehlerprüfung F16: die Summe der Schleifen erreicht dann nicht Phase 0 bei voller Größe);
  // das Handbuch nennt Selbstschwingen ab LENGTH OF SWELL 8 oder 9. Gewählt: Köpfe 2, 3, 4 um +0,10 / −0,05 / +0,07 mm versetzt (0,23 / −0,11 / 0,16 ms):
  // jede Kombination mehrerer Köpfe schwingt dann etwas früher als ein Kopf allein (wisenttest thr), wie am Gerät zu erwarten.
  double off[4] = {0, 0.10e-3, -0.05e-3, 0.07e-3};
  // Suchstand je Kopf und für den Löschmagneten (Index in xs)
  int jh[4] = {0, 0, 0, 0}, je = 0;
  // Taumeln mit Leiern (ab 1.4): ausgeschlagene Lagerung, die Bahngeschwindigkeit schwankt einmal je Umdrehung um ±wobS (relativ); ab 1.10 gleiten
  // wob und wobS in etwa 0,1 s zum Ziel (vorher Sprung, Knackser).
  double wobS = 0, wobST = 0, aW = 0;
  // Taumeln (ab 1.2, Verschleiß; nicht am Gerät): die Scheibe läuft nicht plan, der Abstand Kopf–Draht wächst einmal je Umdrehung um bis zu wob (m) über dsp,
  // sinusförmig zwischen 0 und wob. Starre Scheibe auf fester Achse: jede Stelle des Drahts behält ihren Abstand, beim Aufnehmen wie beim Abspielen;
  // der Zusatzverlust hängt also an der Stelle der Spur (gleich für alle Köpfe, jeder Kopf liest die Stelle zu seiner Zeit). Abstandsverlust nach Wallace
  // e^(−2π·d·f/v), beim Aufnehmen wie beim Abspielen angenommen, zusammen die doppelte Strecke: längs der Spur ein Poisson-Kern der Breite 2·Δd/v
  // (Fourier-Paar von e^(−2π·τ·|f|)), je Abtastwert über das Intervall integriert (arctan; auch schmaler als ein Abtastwert richtig), bei ±20 Breiten
  // abgeschnitten, aus einer Tabelle (Breiten log-gestuft, linear gemischt).
  // Ab 1.10 ohne Normierung, aber bis 200 Breiten lang (höchstens KW): der fehlende Rand fehlt nur unter etwa 1/(2·KW) = 125 Hz (bei schmalen Kernen
  // unter 0,03 dB, bei den breitesten etwa 0,2 dB); auf Summe 1 normiert stiege dagegen alles darüber um den fehlenden Rand (bis 20 Breiten: +0,28 dB).
  // Gerechnet auf die Kopfspannung (fbuf), KW Stellen hinter der zuletzt gerechneten – die Köpfe lesen weiter dahinter.
  double wob = 0, wobT = 0; int KW = 0, wobLeft = 0; std::vector<float> rbuf, dbuf;
  static constexpr int NWT = 160; static constexpr double WT0 = 0.02, WT1 = 60;   // Breiten in Abtastwerten der Trommelrate
  std::vector<std::vector<float>> wtab;
  void wobSetup() { KW = (int)std::ceil(4e-3 * fs); rbuf.assign(N, 0.f); dbuf.assign(N, 0.f); wobLeft = 0; wtab.assign(NWT, {});
    for (int i = 0; i < NWT; i++) { const double t = WT0 * std::pow(WT1 / WT0, (double)i / (NWT - 1)); const int L = std::min(KW, (int)std::ceil(200 * t)); std::vector<float> &k = wtab[i];
      k.resize(L + 1); for (int j = 0; j <= L; j++) k[j] = (float)((std::atan((j + 0.5) / t) - std::atan((j - 0.5) / t)) / PI); } }
  double wobKernel(int q, int i) const { const std::vector<float> &k = wtab[i]; const int L = (int)k.size() - 1; double y = k[0] * rbuf[q];
    for (int j = 1; j <= L; j++) { int a = q - j, b = q + j; if (a < 0) a += N; if (b >= N) b -= N; y += k[j] * ((double)rbuf[a] + rbuf[b]); } return y; }
  // Frequenzgang des Zusatzverlusts bei Breite ts (Abtastwerte) wie gerechnet (Prüfung)
  double wobGain(double ts, double f) const { if (ts < WT0) return 1; const double x = std::log(std::min(ts, WT1) / WT0) / std::log(WT1 / WT0) * (NWT - 1); const int i = std::min(NWT - 2, (int)x); const double a = x - i;
    auto g = [&](int n) { const std::vector<float> &k = wtab[n]; double h = k[0]; for (size_t j = 1; j < k.size(); j++) h += 2 * k[j] * std::cos(2 * PI * f * j / fs); return h; }; return (1 - a) * g(i) + a * g(i + 1); }
  // Geschwindigkeiten: Netz 50/60 Hz mal Varispeed 0,25 … 2 (Umbau, nicht am PE 603 T). Wiedergabe-FIRs auf einem Raster v50 · √1,2^i, i = −16 … +10
  // (0,23 … 2,49 · v50; 50 und 60 Hz liegen genau auf dem Raster), dazwischen linear gemischt.
  static constexpr int NT = 27, I0 = 16; static constexpr double RS = 1.0954451150103321;
  static double vMin(double v50) { return v50 * std::pow(RS, -I0); } static double vMax(double v50) { return v50 * std::pow(RS, NT - 1 - I0); }
  // Abstand des Kopfs k hinter dem Aufnahmekopf (m) bei der Zielstellung bzw. jetzt
  double headL(int k) const { return hmT[k] * gap + off[k]; }
  // Verzögerung (s) bei der Zieldrehzahl
  double headT(int k) const { return headL(k) / vT; }
  // Trommel einrichten (Puffer für die langsamste Geschwindigkeit), Startdrehzahl nach hz und vs
  void setup(double fs_, double hz, double vs = 1) {
    fs = fs_; aV = 1 - std::exp(-1 / (0.4 * fs)); aW = 1 - std::exp(-1 / (0.1 * fs)); N = (int)std::ceil((circ / vMin(v50) + 0.05) * fs) + 8;
    buf.assign(N, 0.f); fbuf.assign(N, 0.f); xs.assign(N, 0.0); w = 0; wa = 0; sp = 0; lp = 0; ph = 0; X = 0; adv = false;
    M = (int)std::ceil(TWMAX * fs); nf = 2 * M + 1; fir.assign(nf, 0.0); firT.assign(NT, {}); mT.assign(NT, 0);
    const double g50 = design(v50, firT[I0], 0, mT[I0]); for (int i = 0; i < NT; i++) if (i != I0) design(v50 * std::pow(RS, i - I0), firT[i], g50, mT[i]);
    wobSetup(); speed(hz, vs, true);
    // Vorgeschichte des Orts: gleichmäßig mit der Startgeschwindigkeit (die Spur ist leer); dann je Kopf die Lesestelle suchen
    for (int a = 1; a <= N; a++) { int q = w - a; while (q < 0) q += N; xs[q] = X - (a - 1) * v / fs; }
    for (int k = 0; k < 4; k++) jh[k] = w - 1; je = w - 1; }
  // Drehzahl: Spaltpolmotor (Asynchronmotor mit Schlupf) folgt der Netzfrequenz, Varispeed vs (Umbau); ohne „now“ gleitet sie in etwa 0,4 s (Schwungmasse)
  void speed(double hz, double vs = 1, bool now = false) { vT = std::min(vMax(v50), std::max(vMin(v50), v50 * hz / 50 * vs)); if (now) { v = vT; mixFir(); } }
  // FIR, Aufnahme-Tiefpass (Selbstlöschung durch die Vormagnetisierung: hängt an der Wellenlänge, also proportional zur Geschwindigkeit), Zeiten und Gleitzeit der Köpfe zur Geschwindigkeit v
  void mixFir() { double x = std::log(v / v50) / std::log(RS) + I0; x = std::min((double)NT - 1, std::max(0.0, x)); int i = std::min(NT - 2, (int)x); double a = x - i;
    const int mn = std::max(mT[i], mT[i + 1]); const double *f0 = firT[i].data(), *f1 = firT[i + 1].data();
    for (int n = M - std::max(mn, ma); n <= M + std::max(mn, ma); n++) fir[n] = (1 - a) * f0[n] + a * f1[n];
    ma = mn; aLp = 1 - std::exp(-2 * PI * fRec * (v / v50) / fs); tau1 = gap / v; trev = circ / v; aH = 1 - std::exp(-v / (v50 * 0.15 * fs)); }
  // Entwurf für Bandgeschwindigkeit vv: H(f) = j·2πf · e^{−2π·d·f/v} · sinc(g·f/v) (Frequenzabtastung bis fs/2 im Abstand ≤ 25 Hz, Tukey-Fenster 50 % über ±m).
  // Abweichung vom Ziel (Prüfung wisenttest pattern): 50 Hz etwa −0,7 dB, ab 300 Hz unter 0,15 dB, bei jeder Geschwindigkeit gleich (Fenster wächst mit v50/v).
  // Rückgabe: Normierungsfaktor; g > 0 übernimmt ihn (60 Hz mit dem von 50 Hz: bei höherer Geschwindigkeit weniger Abstandsverlust, +0,6 dB bei 1 kHz)
  double design(double vv, std::vector<double> &out, double g, int &m) {
    m = std::min(M, (int)std::ceil(TW * std::max(1.0, v50 / vv) * fs)); out.assign(nf, 0.0); const int K = std::max(512, (int)std::ceil(0.5 * fs / 25)); const double df = 0.5 * fs / K;
    for (int k = 1; k < K; k++) { const double f = df * k, u = PI * gpb * f / vv; double a = 2 * PI * f * std::exp(-2 * PI * dsp * f / vv) * (u > 1e-9 ? std::sin(u) / u : 1);
      // sin(j·θ) für j = 0, 1, 2, … (Rekursion)
      const double th = 2 * PI * f / fs, c2 = 2 * std::cos(th); double s0 = 0, s1 = std::sin(th);
      // −sin: +j (Ableitung, positiv)
      for (int j = 1; j <= m; j++) { out[M + j] -= a * s1; out[M - j] += a * s1; const double s2 = c2 * s1 - s0; s0 = s1; s1 = s2; } }
    for (int n = 0; n < nf; n++) { const double x = std::fabs((double)(n - M)) / (m + 1); out[n] *= x >= 1 ? 0.0 : x < 0.5 ? 1.0 : 0.5 + 0.5 * std::cos(PI * (x - 0.5) / 0.5); }
    // auf die Ableitung bei 1 kHz normieren (Kopfempfindlichkeit kh gilt bei 1 kHz, bei 50 Hz Netzfrequenz)
    if (g <= 0) { std::complex<double> H = 0; for (int n = 0; n < nf; n++) H += out[n] * std::polar(1.0, -2 * PI * 1000.0 * (n - M) / fs); g = std::abs(H) / (2 * PI * 1000); }
    if (g > 0) for (double &x : out) x /= g; return g; }
  std::complex<double> firH(double f) const { std::complex<double> H = 0; for (int n = M - ma; n <= M + ma; n++) H += fir[n] * std::polar(1.0, -2 * PI * f * (n - M) / fs); return H; }
  // Spur leeren (Neubeginn); Ort, Drehzahl und Kopfstellungen bleiben
  void clear() { std::fill(buf.begin(), buf.end(), 0.f); std::fill(fbuf.begin(), fbuf.end(), 0.f); std::fill(rbuf.begin(), rbuf.end(), 0.f); std::fill(dbuf.begin(), dbuf.end(), 0.f); wobLeft = 0; lp = 0; }
  // Index j in xs mit xs[j] ≤ t < xs[j + 1] suchen, ausgehend von j (Stellen wandern je Abtastwert meist um einen Platz); höchstens N Schritte
  int find(int j, double t) const { const int last = w - 1 < 0 ? N - 1 : w - 1, first = w; if (j < 0 || j >= N) j = last;
    for (int n = 0; n < N; n++) { const int jn = j + 1 == N ? 0 : j + 1; if (j == last || !(xs[jn] <= t)) break; j = jn; }
    for (int n = 0; n < N; n++) { if (j == first || xs[j] <= t) break; j = j == 0 ? N - 1 : j - 1; }
    return j; }
  // Strom im Aufnahmekopf (A) einschreiben
  void write(double i) {
    if (!adv) advance(); adv = false;
    lp += aLp * (i - lp); double m = isat * std::tanh(lp / isat);
    // Dauermagnet löscht nicht vollständig: Rest der vorigen Umdrehung, also der Stelle eine Umdrehung (circ) zurück
    { je = find(je, Xc - circ); const int jn = je + 1 == N ? 0 : je + 1; const double d = xs[jn] - xs[je], a = d > 0 ? std::min(1.0, std::max(0.0, (Xc - circ - xs[je]) / d)) : 0;
      m += eraseRes * ((1 - a) * buf[je] + a * buf[jn]); }
    if (hiss > 0) { rng = rng * 1664525u + 1013904223u; m += hiss * ((rng >> 8) / 16777216.0 - 0.5); }
    buf[w] = (float)m; xs[w] = Xc; X = Xc; ph = phc; dbuf[w] = wob > 0 ? (float)(wob * 0.5 * (1 - std::cos(2 * PI * ph))) : 0.f;
    if (wob > 0) wobLeft = KW + 1 + 2 * M;
    // Kopfspannung der Stellen bis wa − ma (je Sekunde; FIR bei 1 kHz auf 2π·1000 normiert; nur der belegte Teil ±ma). Wächst ma, wartet die Rechnung;
    // schrumpft es, kommen mehrere Stellen auf einmal: jede Stelle genau einmal
    const float *b = buf.data(); const double *h = fir.data() + M;
    for (; sp <= wa - ma; sp++) { const int s0 = (int)(sp % N); double y = 0;
      for (int k = -ma; k <= ma; k++) { int q = s0 - k; if (q < 0) q += N; else if (q >= N) q -= N; y += h[k] * b[q]; }
      const float hv = (float)(kh * y); fbuf[s0] = hv; rbuf[s0] = hv;
      // Taumeln: Stelle q ist jetzt nach beiden Seiten gerechnet
      if (wobLeft > 0) { wobLeft--; int q = s0 - KW; if (q < 0) q += N; const double ts = 2.0 * dbuf[q] * fs / v;
        if (ts >= WT0) { const double x = std::log(std::min(ts, WT1) / WT0) / std::log(WT1 / WT0) * (NWT - 1); const int ii = std::min(NWT - 2, (int)x); const double a = x - ii;
          fbuf[q] = (float)((1 - a) * wobKernel(q, ii) + a * wobKernel(q, ii + 1)); } } }
    wa++; if (++w == N) w = 0; }
  // Geschwindigkeit, Kopfstellungen und Taumeln gleiten lassen; Ort und Phase des laufenden Abtastwerts
  void advance() {
    if (v != vT) { v += aV * (vT - v); if (std::fabs(v - vT) < 1e-7) v = vT; mixFir(); }
    for (int k = 0; k < 4; k++) if (hm[k] != hmT[k]) { hm[k] += aH * (hmT[k] - hm[k]); if (std::fabs(hm[k] - hmT[k]) < 1e-9) hm[k] = hmT[k]; }
    if (wob != wobT) { wob += aW * (wobT - wob); if (std::fabs(wob - wobT) < 1e-12) wob = wobT; }
    if (wobS != wobST) { wobS += aW * (wobST - wobS); if (std::fabs(wobS - wobST) < 1e-12) wobS = wobST; }
    // Bahngeschwindigkeit: Gleichlauf und Leiern einmal je Umdrehung
    const double vi = v * (1 + (wowA + wobS) * std::sin(2 * PI * ph));
    Xc = X + vi / fs; phc = ph + vi / (fs * circ); if (phc >= 1) phc -= std::floor(phc); adv = true; }
  // Kopfspannungen für den laufenden Abtastwert: je Kopf die Stelle X(jetzt) − L, kubisch (Hermite) zwischen den Abtastwerten
  void read(double *emf) {
    advance();
    for (int k = 0; k < 4; k++) { double L = hm[k] * gap + off[k]; if (!(L > 0)) L = gap;
      const double t = Xc - L; int j = jh[k] = find(jh[k], t); const int jn = j + 1 == N ? 0 : j + 1; const double d = xs[jn] - xs[j];
      double fr = d > 0 ? (t - xs[j]) / d : 0; if (!(fr >= 0)) fr = 0; if (fr > 1) fr = 1;
      // fertig gerechnet (FIR und Taumeln) sind die Stellen bis sp − 1 − KW; mindestens drei Stellen Abstand für die Interpolation
      long ja = wa - 1 - ((w - 1 - j + 2 * N) % N); const long last = sp - 1 - KW - 2; if (ja > last) { ja = last; fr = 0; j = (int)(((ja % N) + N) % N); }
      auto at = [&](int o) { int q = j + o; while (q >= N) q -= N; while (q < 0) q += N; return (double)fbuf[q]; };
      double ym1 = at(-1), y0 = at(0), y1 = at(1), y2 = at(2);
      double c1 = 0.5 * (y1 - ym1), c2 = ym1 - 2.5 * y0 + 2 * y1 - 0.5 * y2, c3 = 0.5 * (y2 - ym1) + 1.5 * (y0 - y1); const double e = ((c3 * fr + c2) * fr + c1) * fr + y0;
      emf[k] = std::isfinite(e) ? e : 0; } }
};

// ---- ganzes Gerät ----
// Teilnetz: einmal aufgebaut und übersetzt (Speicher wird dabei angefordert), danach ändern Regler und Tasten nur Widerstandswerte an Ort und Stelle
// (dk::InPlace, Rang-1-Korrekturen; ohne Speicheranforderung, im Audio-Faden erlaubt). response: Kleinsignal im Arbeitspunkt bei der Frequenz, die die
// Trapezregel bei der Rate des Netzes auf f abbildet (fs/π·tan(π·f/fs)), also wie im Zeitbereich gerechnet.
// tolX gibt es nur, wenn dk.hpp mit DK_FAST eingebunden wurde (ein Programm, das dk.hpp vorher ohne DK_FAST einbindet, z. B. ecc83ds, hat es nicht)
template <class R> auto setTolX(R &r, double t, int) -> decltype(r.tolX = t, void()) { r.tolX = t; }
template <class R> void setTolX(R &, double, long) {}
struct Net1 { dk::Net net; dk::Runner run; dk::InPlace ip; Built bl; double rate = 0;
  void build(const Built &b, double fs, double tol) { bl = b; net = bl.net; run = dk::Runner(); run.dampFull = true; run.reuseStep = true; run.reuseRho = 0.1;
    if (tol > 0) { run.tol = tol; setTolX(run, tol, 0); }
    run.dev = bl.dev; run.devGrp = bl.grp; run.fn = devFn;
    dk::Sys s; if (!ip.init(net, fs, s)) fail(); run.set(s); dk::InPlace::reserve(run.s); rate = fs; }
  // Netz nicht lösbar (darf mit den Planwerten nicht vorkommen): im Plugin eine Ausnahme (activate meldet Fehler), im WebAssembly-Kern ohne Ausnahmen Abbruch
  static void fail() {
#if defined(__cpp_exceptions) || defined(__EXCEPTIONS)
    throw std::runtime_error("wisent: Netz nicht lösbar");
#else
    __builtin_trap();
#endif
  }
  // Widerstand am Platz slot setzen (wie dk::Net::r: mindestens 1 mΩ)
  void setVar(int slot, double r) { net.R[bl.var[slot]].v = std::max(r, 1e-3); }
  void update() { if (ip.update(net, run.s, run.dense)) dk::refresh(run); }
  std::complex<double> response(double f, int in, const std::string &a) { std::vector<std::vector<double>> J; std::vector<std::pair<int,int>> dp;
    for (auto &d : run.dev) { std::vector<double> b((size_t)d.np * d.np); for (int x = 0; x < d.np; x++) for (int c = 0; c < d.np; c++) b[x * d.np + c] = run.Jd[(size_t)(d.p0 + x) * 16 + c]; J.push_back(b); dp.push_back({d.p0, d.np}); }
    const double u = PI * f / rate, fw = u < 0.4999 * PI ? rate / PI * std::tan(u) : 1e9; return dk::acResponse(net, J, dp, fw, in, net.idx.at(a), 0); }
  // Kondensatorspannungen auf eine andere Abtastrate übertragen (Spulen ohne Gleichstrom)
  void carry(const Net1 &src, const std::vector<double> &u) { dk::Vec V = dk::nodeVoltages(src.net, src.rate, src.run.h, u, src.run.ip);
    for (size_t k = 0; k < net.C.size(); k++) run.h[k] = -run.s.gc[k] * (V[net.C[k].a] - V[net.C[k].b]); for (size_t k = net.C.size(); k < run.h.size(); k++) run.h[k] = 0;
    run.vp = src.run.vp; run.vp1 = src.run.vp; }
  // Ruhezustand sichern und ohne Speicheranforderung zurückholen (Core::rest)
  struct Snap { dk::Vec h, vp, vp1, ip, Jd; };
  void save(Snap &s) const { s.h = run.h; s.vp = run.vp; s.vp1 = run.vp1; s.ip = run.ip; s.Jd = run.Jd; }
  void load(const Snap &s) { auto cp = [](const dk::Vec &a, dk::Vec &b) { if (a.size() == b.size()) std::copy(a.begin(), a.end(), b.begin()); };
    cp(s.h, run.h); cp(s.vp, run.vp); cp(s.vp1, run.vp1); cp(s.ip, run.ip); cp(s.Jd, run.Jd); std::fill(run.luOK.begin(), run.luOK.end(), (char)0); }
};
struct Core {
  // Ab 1.10 rechnen bei 44,1/48 kHz beide Netze und die Trommel mit doppelter Rate (os = 2); Halbbänder nur am Ein- und Ausgang (vorher lagen sie in der
  // Rückkopplung, die Wiedergabe rechnete mit einfacher Rate: Kopfresonanz und Höhen hingen an der Abtastrate, F1/F10 der Fehlerprüfung).
  // Ab 88,2 kHz einfache Rate (os = 1, keine Halbbänder). Ab 176,4 kHz rechnet das ganze Gerät mit der halben, ab 352,8 kHz mit einem Viertel der Rate
  // (dec; Halbbänder hinunter und hinauf, tick statt step). lat: Latenz in Abtastwerten der Plugin-Rate (wisenttest lat misst sie).
  static constexpr int LAT = 3; int os = 2, lat = LAT, dec = 1;
  Down2 dIn[2]; Up2 uOut[2]; int dph = 0; double dx[4] = {}, dq[4] = {};
  double fs = 48000, fs2 = 96000, vin = 0.2, vinT = 0.2, aVin = 0, gOut = 1, kRec = 1, hz = 50, vs = 1; Parts v; Setting cur; Net1 rec, pb; Drum drum; double meter = 0, emf[4] = {}, g5b = 0, dry = 0;
  // Quelle an p1 ohne TD (Ω, beim Einrichten gemessen), Innenwiderstand am Abgriff, Leerlauf/belastet am Abgriff
  double zp = 0, rth = 0, kDry = 1;
  // Anzeige (EM84): Spannung an R1/TM je Sättigung des Drahts
  Up2 upX; Down2 dnOut; bool drumOn = true; double eye = 0, aEyeA = 0, aEyeR = 0, r1Sat = 1;
  // Ruhezustand (Core::rest)
  Net1::Snap snR, snP; double snG5b = 0, snDry = 0;
  void setHz(double h) { setSpeed(h, vs); }
  // Spannung bei 0 dBFS (Regler LEVEL): gleitet ab 1.10 in etwa 20 ms (vorher Sprung); now: sofort
  void setVin(double x, bool now = false) { if (!(std::isfinite(x) && x > 0)) return; vinT = std::min(100.0, std::max(1e-3, x)); if (now) vin = vinT; }
  // Netzfrequenz (50/60 Hz) und Varispeed (0,25 … 2, Umbau); die Trommel gleitet in etwa 0,4 s zur neuen Drehzahl
  void setSpeed(double h, double x) { x = std::isfinite(x) ? std::min(2.0, std::max(0.25, x)) : 1.0; h = h > 55 ? 60 : 50; if (h != hz || x != vs) { hz = h; vs = x; drum.speed(hz, vs); } }
  // Taumeln (ab 1.2): x = 0 … 1 (Regler WOBBLE), größter zusätzlicher Abstand Kopf–Draht WOBMAX
  // Ab 1.4 leiert die Trommel dabei auch (WOBSPD: ±1 % Bahngeschwindigkeit bei WOBBLE 10); ab 1.10 gleiten beide (now: sofort)
  static constexpr double WOBMAX = 30e-6, WOBSPD = 0.01;
  void setWobble(double x, bool now = false) { const double w = std::isfinite(x) ? std::min(1.0, std::max(0.0, x)) : 0; drum.wobT = w * WOBMAX; drum.wobST = w * WOBSPD; if (now) { drum.wob = drum.wobT; drum.wobS = drum.wobST; } }
  // Kopfpositionen (ab 1.4, Modell): ms je Kopf bei 50 Hz ohne Varispeed (Original HEAD_MS0 · 1, 2, 3, 4), HEAD_MIN … HEAD_MAX (die Köpfe müssen zwischen
  // Aufnahmekopf und Löschmagnet auf den Umfang passen: 375 mm, Umdrehung 0,845 s); now: ohne Gleiten
  static constexpr double HEAD_MS0 = 1000 * 34e-3 / 0.457, HEAD_MIN = 20, HEAD_MAX = 770;
  static double headMult(double ms) { const double m = (std::isfinite(ms) ? std::min(HEAD_MAX, std::max(HEAD_MIN, ms)) : HEAD_MS0) / HEAD_MS0, r = std::round(m);
    // Originalstellung genau 1, 2, 3, 4
    return std::fabs(m - r) < 1e-9 ? r : m; }
  void setHeads(const double *ms, bool now = false) { for (int k = 0; k < 4; k++) { drum.hmT[k] = headMult(ms[k]); if (now) drum.hm[k] = drum.hmT[k]; } }
  bool headsOrig() const { for (int k = 0; k < 4; k++) if (drum.hmT[k] != k + 1) return false; return true; }
  // Einstellung übernehmen: nur Widerstandswerte der betroffenen Teilnetze (INPUT, DRY → Aufnahme; alles andere und DRY → Wiedergabe), ohne Speicheranforderung
  void apply(const Setting &s) { const Setting o = cur; cur = s; double r[VP_NO];
    if (s.dry != o.dry || s.input != o.input) { recVals(v, s, r); for (int i = VR_TD; i < VR_LOAD; i++) rec.setVar(i, r[i]); rec.update(); }
    rth = tdRth(v, s.dry, zp); kDry = (v.rdry + v.rmx + rth) / (v.rdry + v.rmx);
    pbVals(v, s, rth, r); bool ch = false; for (int i = 0; i < VP_NO; i++) if (pb.net.R[pb.bl.var[i]].v != std::max(r[i], 1e-3)) { pb.setVar(i, r[i]); ch = true; } if (ch) pb.update(); }
  void stepRec(double x, double g, double ramp, double *yr) { double ur[RU_NO] = {x, v.b1 * ramp, v.b2 * ramp, v.b3 * ramp, g}; rec.run.step(ur, yr); }
  void stepPb(double *yp, double ramp = 1.0) { double up[PU_NO] = {dry * kDry, emf[0], emf[1], emf[2], emf[3], v.b2 * ramp}; pb.run.step(up, yp); g5b = yp[PO_G5B]; }
  // Bezugseinstellung für den Abgleich (ab 1.10 fest, vorher die Einstellung beim Einrichten: bis 1,4 dB Unterschied, F3 der Fehlerprüfung):
  // Regler in Grundstellung, TD auf dem Planwert, alle Kopftasten aus (Planangabe „1 V an der Anode V6A → 0,5 V an H“ ohne Last an H)
  Setting refSetting() const { Setting s; s.dry = v.td; s.mode = M_REPEAT; for (int k = 0; k < 4; k++) s.out[k] = s.fb[k] = false; return s; }
  // fs: Abtastrate, hz: Netzfrequenz (Trommeldrehzahl), vin: Spannung bei 0 dBFS, vs: Varispeed. Abgleich mit refSetting, danach gilt s0.
  void init(double fsOuter, const Setting &s0, double hz_ = 50, double vin_ = 0.2, double vs_ = 1) {
    if (!(std::isfinite(fsOuter) && fsOuter >= 8000 && fsOuter <= 800000)) fsOuter = 48000;
    const Setting s = refSetting(); drum.rng = 22222;
    dec = fsOuter >= 352800 ? 4 : fsOuter >= 176400 ? 2 : 1; const double fs_ = fsOuter / dec; dph = 0; for (int i = 0; i < 4; i++) dx[i] = dq[i] = 0; for (auto &d : dIn) d.reset(); for (auto &u : uOut) u.reset();
    hz = hz_ > 55 ? 60 : 50; vin = vinT = std::isfinite(vin_) && vin_ > 0 ? std::min(100.0, std::max(1e-3, vin_)) : 0.2; aVin = 1 - std::exp(-1 / (0.02 * fs_)); os = fs_ < 88000 ? 2 : 1; lat = os == 2 ? LAT : dec == 1 ? 0 : dec == 2 ? DLAT2 : DLAT4;
    vs = std::isfinite(vs_) ? std::min(2.0, std::max(0.25, vs_)) : 1.0; drum.setup(os * fs_, hz, vs); for (double &e : emf) e = 0; g5b = dry = 0;
    // Einschwingen mit 8 kHz (beide Teilnetze; langsame Glieder: gebootstrappte Gitterableitung V4B, Koppelkondensatoren), Anodenspannungen in 0,2 s
    // hochfahren, dann die Kondensatorspannungen auf die eigentlichen Abtastraten übertragen
    cur = s; zp = 0; rth = tdRth(v, s.dry, zp); kDry = (v.rdry + v.rmx + rth) / (v.rdry + v.rmx);
    rec.build(buildRec(v, s), 8000, TOLREC); pb.build(buildPb(v, s, rth), 8000, 0);
    double yr[RO_NO], yp[PO_NO]; const long nr = 1600, nt = 32000;
    for (long i = 0; i < nt; i++) { const double rp = i < nr ? (double)i / nr : 1.0; stepRec(0, g5b, rp, yr); dry = yr[RO_DRY]; stepPb(yp, rp); }
    { const Net1 r0 = rec, p0 = pb; fs = fs_; fs2 = os * fs_; rec.build(buildRec(v, s), fs2, TOLREC); pb.build(buildPb(v, s, rth), fs2, 0);
      rec.carry(r0, {0, v.b1, v.b2, v.b3, g5b}); pb.carry(p0, {dry * kDry, 0, 0, 0, 0, v.b2}); }
    upX.reset(); dnOut.reset();
    drumOn = false; for (long i = 0; i < (long)(0.05 * fs); i++) step(0); drumOn = true;
    // Innenwiderstand am Abgriff von TD: belastete gegen unbelastete Spannung bei 1 kHz (Ersatzlast kurz abgetrennt), daraus die Quelle an p1 (ohne TD)
    { const double rl = v.rdry + v.rmx; const std::complex<double> vl = rec.response(1000, RU_IN, "dry"); rec.net.R[rec.bl.var[VR_LOAD]].v = v.roff;
      const std::complex<double> vo = rec.response(1000, RU_IN, "dry"); rec.net.R[rec.bl.var[VR_LOAD]].v = rl;
      const double rt = rl * (std::abs(vo / vl) - 1), x = clamp01(s.dry), A = std::max(v.ptd * (1 - x), 1.0), B = std::max(v.ptd * x, 1.0);
      zp = rt < B ? std::max(0.0, (rt * (A + B) - A * B) / (B - rt)) : 0; rth = tdRth(v, s.dry, zp); kDry = (rl + rth) / rl; pb.setVar(VP_DRYR, rth); pb.update(); }
    // Abgleich (Planangaben): 1 V an der Anode V6A bei 1 kHz ergibt 0,5 V am Wiedergabeausgang H; Ausgang so, dass trocken = Eingang (1 kHz)
    std::complex<double> ir = rec.response(1000, RU_IN, "trs"), vp = rec.response(1000, RU_IN, "p6"), hh = pb.response(1000, PU_H0, "h0"), vr1 = rec.response(1000, RU_IN, "r1");
    double ipv = std::abs(ir / vp), lp = 1 / std::sqrt(1 + (1000 / drum.fRec) * (1000 / drum.fRec));
    drum.kh = 0.5 / (std::abs(hh) * 2 * PI * 1000 * ipv * lp); drum.isat = 3 * std::sqrt(2.0) * ipv; drum.hiss = 4e-5 * drum.isat; r1Sat = drum.isat * std::abs(vr1 / ir);
    kRec = ipv; gOut = 1 / std::abs(rec.response(1000, RU_IN, "dry") * kDry * pb.response(1000, PU_DRY, "out")); drum.clear();
    // magisches Auge: OA81 lädt 100 nF über 470 k (47 ms), 1 M entlädt (0,1 s); je Abtastwert der Aufnahmeseite
    aEyeA = 1 - std::exp(-1 / (0.047 * fs2)); aEyeR = 1 - std::exp(-1 / (0.1 * fs2)); eye = 0;
    rec.save(snR); pb.save(snP); snG5b = g5b; snDry = dry;
    apply(s0); }
  // Ruhezustand wie nach init (Netze, Übergaben, Halbbänder, Trommel leer, Auge), ohne Speicheranforderung: für reset/start im Plugin, Neubeginn der Seite
  // und nach einem nicht endlichen Wert (ab 1.10; vorher leerte ein Neubeginn nur die Trommel, ein NaN legte den Kern bis zum neuen Einrichten still)
  void rest() { rec.load(snR); pb.load(snP); g5b = snG5b; dry = snDry; for (double &e : emf) e = 0; upX.reset(); dnOut.reset(); for (auto &d : dIn) d.reset(); for (auto &u : uOut) u.reset();
    dph = 0; for (int i = 0; i < 4; i++) dx[i] = dq[i] = 0; drum.clear(); eye = 0; meter = 0; }
  // ein Abtastwert der Plugin-Rate (bei dec > 1 gesammelt, dec Werte später gerechnet)
  static constexpr int DLAT2 = 8, DLAT4 = 22;   // gemessen (wisenttest lat): Sammeln + Halbbänder
  // ab 1.10: Abbruchgrenze im Aufnahmenetz (Volt; vorher 1e-5 / 1e-4 V, bei Millivolt-Signalen zu grob, F11)
  static constexpr double TOLREC = 1e-7;
  double tick(double x) {
    if (dec == 1) return step(x);
    dx[dph] = x; const double y = dq[dph]; if (++dph < dec) return y; dph = 0;
    if (dec == 2) { const double yi = step(dIn[0].run(dx[0], dx[1])); uOut[0].run(yi, dq[0], dq[1]); return y; }
    const double a = dIn[0].run(dx[0], dx[1]), b = dIn[0].run(dx[2], dx[3]), yi = step(dIn[1].run(a, b)); double u0, u1; uOut[1].run(yi, u0, u1);
    uOut[0].run(u0, dq[0], dq[1]); uOut[0].run(u1, dq[2], dq[3]); return y; }
  // ein Abtastwert der Trommelrate (Aufnahme, Trommel, Wiedergabe); Eingang in Volt, Rückgabe Ausgang in Volt
  double sub(double xv) { double yr[RO_NO], yp[PO_NO]; if (drumOn) drum.read(emf); else for (double &e : emf) e = 0; stepRec(xv, g5b, 1.0, yr); if (drumOn) drum.write(yr[RO_REC]);
    dry = yr[RO_DRY]; meter = yr[RO_MTR]; const double t = std::fabs(meter) / r1Sat; eye += (t > eye ? aEyeA : aEyeR) * (t - eye); stepPb(yp); return yp[PO_OUT]; }
  // ein Abtastwert der inneren Rate fs (x in Einheiten von vin), Rückgabe Ausgang (dieselben Einheiten). Eingang ab 1.10 geprüft: nicht endlich → 0,
  // Betrag höchstens 100 (+40 dBFS); ein nicht endlicher Ausgang setzt den Kern in den Ruhezustand (rest) und gibt 0
  double step(double x) {
    if (!std::isfinite(x)) x = 0; x = std::min(100.0, std::max(-100.0, x));
    if (vin != vinT) { vin += aVin * (vinT - vin); if (std::fabs(vin - vinT) <= 1e-9 * vinT) vin = vinT; }
    double y; if (os == 1) y = sub(x * vin); else { double xs[2]; upX.run(x * vin, xs[0], xs[1]); const double y0 = sub(xs[0]), y1 = sub(xs[1]); y = dnOut.run(y0, y1); }
    y *= gOut / vin; if (!std::isfinite(y)) { rest(); return 0; } return y; }
  // ---- Kleinsignal im Arbeitspunkt (Anzeigen der Seite, Prüfung) ----
  // Trommel: Strom im Aufnahmekopf (A) → Spannung am Wiedergabekopf (V) bei f, ohne Sättigung und Verzögerung (Aufnahme-Tiefpass, Wiedergabe-FIR, Kopfempfindlichkeit)
  std::complex<double> drumH(double f) const { const double w = 2 * PI * f / drum.fs, a = drum.aLp; return drum.kh * drum.firH(f) * a / (1.0 - (1 - a) * std::polar(1.0, -w)); }
  // Übertragung je Volt am Eingang (Ausgang in denselben Einheiten wie step): trocken; Aufnahmestrom; über Kopf k zum Ausgang (Echo); über Kopf k zurück in den Aufnahmestrom (Schleife)
  struct Gains { std::complex<double> dry, rec, echo, loop; };
  Gains gains(double f, int k) { Gains g; std::complex<double> d = drumH(f); g.rec = rec.response(f, RU_IN, "trs"); g.dry = rec.response(f, RU_IN, "dry") * kDry * pb.response(f, PU_DRY, "out") * gOut;
    g.echo = g.rec * d * pb.response(f, PU_H0 + k, "out") * gOut; g.loop = d * pb.response(f, PU_H0 + k, "g5b") * rec.response(f, RU_G5B, "trs"); return g; }
  // Schleife über alle gedrückten Rückkopplungsköpfe (ab 1.10): Verstärkung, bei der die Schleife zu schwingen beginnt (≥ 1: schwingt).
  // Ein Kopf: größter Betrag |L(f)| (die Laufzeit dreht die Phase in jedem kleinen Frequenzband einmal ganz herum). Mehrere Köpfe: die Summe
  // S(f) = Σ_k L_k(f)·e^(−j2πf·τ_k) (Laufzeiten der Köpfe mit der Übergabe von einem Abtastwert) muss die reelle Achse rechts von 1 schneiden (Betrag allein
  // genügt nicht: bei genau gleichen Kopfabständen kommt die Summe mit voller Größe nicht immer mit Phase 0 zustande); Rückgabe: größter Realteil von S an den
  // Nulldurchgängen des Imaginärteils. mag = true: Σ_k |L_k(f)| (Schranke für beliebige Kopfstellungen). L_k auf einem groben Raster gerechnet (glatt),
  // S auf einem feinen Raster (Abstand 1/(24·τmax)). fb: Maske der Köpfe (Bit k); Rückgabe 0 ohne Kopf oder in ECHO.
  // Optional: n Werte von Σ|L_k| (dB) für die Frequenzen fq in curve (Anzeige der Seite).
  double loopMax(int fb, bool mag = false, int n = 0, double *fq = nullptr, double *curve = nullptr) {
    if (cur.mode == M_ECHO) fb = 0; int ks[4], nk = 0; for (int k = 0; k < 4; k++) if (fb >> k & 1) ks[nk++] = k;
    const double f0 = 20, f1 = std::min(20000.0, 0.45 * std::min(fs2, 2 * fs)); const int NG = 240;
    std::vector<double> fg(NG); std::vector<std::complex<double>> L((size_t)NG * 4);
    for (int i = 0; i < NG; i++) { fg[i] = f0 * std::pow(f1 / f0, (double)i / (NG - 1)); if (!nk) continue; const std::complex<double> d = drumH(fg[i]) * rec.response(fg[i], RU_G5B, "trs");
      for (int j = 0; j < nk; j++) L[(size_t)i * 4 + j] = d * pb.response(fg[i], PU_H0 + ks[j], "g5b"); }
    if (curve) for (int i = 0; i < n; i++) { const double f = fq[i]; if (!(f > 0) || !nk) { curve[i] = -600; continue; }
      const double x = std::log(std::min(f1, std::max(f0, f)) / f0) / std::log(f1 / f0) * (NG - 1); const int a = std::min(NG - 2, (int)x); const double t = x - a; double s = 0;
      for (int j = 0; j < nk; j++) s += (1 - t) * std::abs(L[(size_t)a * 4 + j]) + t * std::abs(L[(size_t)(a + 1) * 4 + j]); curve[i] = 20 * std::log10(s + 1e-30); }
    if (!nk) return 0;
    double mx = 0; for (int i = 0; i < NG; i++) { double s = 0; for (int j = 0; j < nk; j++) s += std::abs(L[(size_t)i * 4 + j]); mx = std::max(mx, s); }
    if (mag || nk == 1) return mx;
    double tk[4], tmax = 0; for (int j = 0; j < nk; j++) { tk[j] = drum.headT(ks[j]) + 1 / fs2; tmax = std::max(tmax, tk[j]); }
    const double df = 1 / (24 * tmax); const long nf = std::min(4000000L, (long)((f1 - f0) / df)); double best = 0; int a = 0; std::complex<double> sp = 0;
    for (long q = 0; q <= nf; q++) { const double f = f0 + (f1 - f0) * q / std::max(1L, nf); while (a < NG - 2 && fg[a + 1] < f) a++;
      const double t = std::log(f / fg[a]) / std::log(fg[a + 1] / fg[a]); std::complex<double> s = 0;
      for (int j = 0; j < nk; j++) s += ((1 - t) * L[(size_t)a * 4 + j] + t * L[(size_t)(a + 1) * 4 + j]) * std::polar(1.0, -2 * PI * f * tk[j]);
      if (q > 0 && (sp.imag() <= 0) != (s.imag() <= 0)) { const double di = s.imag() - sp.imag(), u = di != 0 ? -sp.imag() / di : 0; best = std::max(best, sp.real() + u * (s.real() - sp.real())); }
      sp = s; }
    return best; }
  // Echomuster für einen kurzen Ton der Frequenz f (Kleinsignal): Pegel (Betrag je Eingang) zur Zeit n·τ1 für n = 0 … N−1 (n = 0: trocken)
  // Ab 1.4 (beliebige Kopfstellungen): Echomuster auf einem Zeitraster dt (s), out[n] = Betrag zur Zeit n·dt (n = 0: trocken). Gerechnet als Folge von
  // Ereignissen mit genauen Laufzeiten (Summen der Kopfzeiten, gleiche Summen zusammengefasst, Phase bei f), erst die Ausgabe kommt auf das Raster
  // (Echos im selben Rasterfeld addieren sich mit ihrer Phase). Ereignisse unter 1e-6 des Aufnahmestroms (−120 dB) fallen weg; höchstens maxEv (Standard 300 000).
  // Rückgabe: Zahl der gerechneten Ereignisse (maxEv erreicht: Muster unvollständig)
  long patternT(double f, double dt, int N, double *out, long maxEv = 300000) { std::complex<double> E[4], Lp[4], ph[4]; double tk[4]; Gains g0 = gains(f, 0);
    for (int k = 0; k < 4; k++) { Gains g = k ? gains(f, k) : g0; E[k] = g.echo / g.rec; Lp[k] = g.loop; tk[k] = drum.headT(k); ph[k] = std::polar(1.0, -2 * PI * f * tk[k]); }
    std::vector<std::complex<double>> o(N, 0.0); o[0] = g0.dry; const double tmax = N * dt, thr = 1e-6 * std::abs(g0.rec);
    struct Ev { double t; std::complex<double> r; }; std::map<long long, Ev> q; q[0] = {0.0, g0.rec}; long cnt = 0;
    while (!q.empty() && cnt < maxEv) { const Ev e = q.begin()->second; q.erase(q.begin()); cnt++; if (std::abs(e.r) < thr) continue;
      for (int k = 0; k < 4; k++) { const double t = e.t + tk[k]; const long n = std::lround(t / dt); if (n >= N || t >= tmax) continue; const std::complex<double> a = ph[k] * e.r;
        o[n] += E[k] * a; const std::complex<double> b = Lp[k] * a; if (std::abs(b) < thr) continue; Ev &d = q[std::llround(t * 1e7)]; d.t = t; d.r += b; } }
    for (int n = 0; n < N; n++) out[n] = std::abs(o[n]); return cnt; }
  void pattern(double f, int N, double *out) { std::complex<double> E[4], Lp[4]; Gains g0 = gains(f, 0); for (int k = 0; k < 4; k++) { Gains g = k ? gains(f, k) : g0; E[k] = g.echo / g.rec; Lp[k] = g.loop; }
    std::vector<std::complex<double>> r(N, 0.0); r[0] = g0.rec;
    for (int n = 0; n < N; n++) { if (n) for (int k = 0; k < 4 && k < n; k++) r[n] += Lp[k] * r[n - k - 1];
      std::complex<double> o = n ? 0.0 : g0.dry; for (int k = 0; k < 4 && k < n; k++) o += E[k] * r[n - k - 1]; out[n] = std::abs(o); } }
};
}  // namespace wisent
