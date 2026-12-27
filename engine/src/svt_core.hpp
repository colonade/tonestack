// Ampeg SVT-CL: Nachbau nach dem Service Manual (Vorverstärker 07S519-12, Endstufe 07S419-12, Röhrenplatine 07S419-41, Lautsprecherplatine 06A319-14).
// Ganze Schaltung im Zeitbereich: Eingänge, V1B, ULTRA LOW, GAIN, V1A mit ULTRA HIGH, passive Klangregelung (BASS, TREBLE), V2B mit MIDDLE
// (Reihenschwingkreis mit angezapfter Spule, FREQUENCY fünf Stellungen), MASTER, Kathodenfolger V2A; Endstufe: Eingangsstufe mit Diodenbegrenzung
// und Gegenkopplung vom Übertrager, Kathodyn-Phasenumkehr, zwei 12AU7-Treiber mit Kathodenfolgern an den Gittern, 2 × 3 6550 im Gegentakt,
// Ausgangsübertrager mit 2-/4-Ω-Abgriff, Netzteil (660 V, Schirmgitter/Treiber aus eigener Wicklung). Vorstufen-Anodenspannung 345 V als ideale Quelle.
// Bauteilwerte und Knoten: docs/svtcl/SCHALTPLAN.md. Geschätzt (nicht im Plan): Übertrager-Induktivitäten und -Verluste, Spule L1 (Wicklungswiderstand,
// Kopplung), Innenwiderstände des Netzteils, Gegenkopplungs-Abgriff; Röhrenmodelle: 12AX7/12AU7 wie im Laney, 6550 an Datenblattwerte angepasst (engine/tools/tube_fits.py).
#pragma once
#define DK_BIGN 1   // entrollte Löser für die große Endstufen-Gruppe (dk.hpp); muss vor dem ersten Einbinden von dk.hpp stehen
#include "dk.hpp"
#include "b15_core.hpp"
#include "spkv.hpp"
#include "spkz.hpp"
#include <atomic>
#include <cmath>
#include <map>
#include <string>
#include <vector>
namespace svt {
constexpr double PI = 3.14159265358979323846;
static const b15::TriodeD T12AX7 = {2.019059e-3, 2.02928, 100, 1.26};    // wie TUBE_MODELS[0] in core.hpp
static const b15::TriodeD T12AU7 = {9.627442e-4, 0.350357, 19.74, 1.5};  // wie TUBE_MODELS[2] in core.hpp
// 6550: Derk-Form (wie D6L6), an Datenblattwerte angepasst (Tung-Sol/GE: 250/250/−14 V 140 mA, Ig2 12 mA, 11 mA/V, 15 kΩ; 400/225/−16,5 V 85–87 mA, Ig2 4–9 mA),
// Knie-Parameter (ex, β, αs) wie 6L6GC; engine/tools/tube_fits.py
// Ab 1.10: Knie der Strahltetrode (knee 1); β, αs, kvb und der Exponent von der vermessenen 6L6GC übernommen (Annahme: für die 6550 liegt keine Messung vor),
// Pegel-Parameter neu an dieselben Datenblattwerte angepasst (rms 0,039, vorher 0,044). Ug2 345 V, Ug1 0: bei 20 V Anode 407 statt 318 mA.
// Bis 1.9: {7.584690749, 1.562959483, 671.7245705, 200, 300, 12377.82231, 0.0002564468176, 0.06717976054, 10, 0, 0, 0, 0, 1, 1, 1}
static const b15::PentodeD D6550 = {7.707309858, 1.606514837, 819.3385653, 299.9999313, 3205.1, 9484.117311, 0.0004977818974, 0.069, 8.1, 0, 0, 0, 0, 1, 1, 1, 1, 0.920};
// Ausgangsübertrager: Lp 30 H, Sättigungsfluss, Hysterese wie AmpFett (alles geschätzt). Sättigungsfluss ab 1.21 4,5 V·s (bis 1.20: 6 V·s, Sättigung erst unter 28 Hz):
// bei 300 W (745 V eff Anode–Anode) und 40 Hz schwingt der Fluss 4,2 V·s; Ampeg gleicht die Endstufe (Handbuch des 50th Anniversary SVT) bei 40 Hz und 25 V eff an 4 Ω ab (156 W, 3,0 V·s),
// dort darf der Kern also noch nicht merklich sättigen. 4,5 V·s: bei Volllast unter etwa 45 Hz zusätzlicher Magnetisierungsstrom (Kern EI-175 mit 3"-Paket, Windungszahl unbekannt)
static const b15::Sat OT_SAT = {30, 4.5, 0.15};
enum Kind { K_AX7 = 0, K_AU7 = 1, K_6550 = 2, K_SAT = 4, K_CLAMP = 5, K_RECT = 6 };
// 1N3070 (Eingangsbegrenzung der Endstufe): Shockley, Is 2 nA, n 1,9 (geschätzt aus dem Datenblatt: 0,8 V bei 100 mA)
inline void clampD(const double *v, double *i, double *J) { const double Is = 2e-9, nVt = 1.9 * 0.02585; double x = v[0] / nVt;
  if (x > 40) { double e = std::exp(40.0); i[0] = Is * (e * (1 + x - 40) - 1); J[0] = Is * e / nVt; return; }
  double e = std::exp(x); i[0] = Is * (e - 1); J[0] = Is * e / nVt; }
// Gleichrichterbrücke (je Halbwelle zwei 1N4007 in Reihe; Netzteil nach Plan): Shockley Is 7 nA, n 1,8 je Diode → n 3,6 für das Paar (geschätzt aus dem Datenblatt)
inline void rectD(const double *v, double *i, double *J) { const double Is = 7e-9, nVt = 3.6 * 0.02585; double x = v[0] / nVt;
  if (x > 40) { double e = std::exp(40.0); i[0] = Is * (e * (1 + x - 40) - 1); J[0] = Is * e / nVt; return; }
  double e = std::exp(x); i[0] = Is * (e - 1); J[0] = Is * e / nVt; }
inline void devFn(const dk::Dev &d, const double *v, double *i, double *J) {
  switch (d.kind) {
    case K_AX7: b15::triodeD(T12AX7, v, i, J); break;
    case K_AU7: b15::triodeK(b15::K12AU7, v, i, J); break;   // ab 1.10: Koren-Form mit Messparametern (vorher triodeD(T12AU7): Auslauf viel zu weich, im Mittel +55 % gegen die vermessene Röhre)
    case K_6550: b15::pentodeD(D6550, v, i, J); for (int k = 0; k < 3; k++) i[k] *= d.sc; for (int k = 0; k < 9; k++) J[k] *= d.sc; break;   // sc: drei Röhren parallel
    case K_SAT: b15::satI(d, *(const b15::Sat *)d.model, v[0], i, J); break;
    case K_RECT: rectD(v, i, J); break;
    default: clampD(v, i, J); } }

// Schätzwerte (siehe Parts); Netzteil-Scheitelwerte und BIAS-Schleifer geeicht auf 660 V, Schirmgitter 345 V, −180 V, 24 mA je 6550
#define T1_L_DEFAULT 10.0
#define HV_PK_DEFAULT 694.12
#define SC_PK_DEFAULT 358.74
#define NEG_PK_DEFAULT 192.0
#define BIAS_X_DEFAULT 0.2646   /* bis 1.9: 0.2053; mit den Röhrenmodellen ab 1.10 neu auf 24 mA geeicht */
struct Parts {   // Werte laut Plan (Ω, F); geschätzt markiert
  // Vorverstärker 07S519-12
  double r1 = 22e3, r3 = 100e3, r4 = 3.3e6, r6 = 4.7e3, c1 = 10e-6, r7 = 100e3, r8 = 1.5e3, c2 = 22e-6, c3 = 0.1e-6, c4 = 56e-12;
  double r11 = 100e3, c7 = 470e-12, r19 = 220e3, r20 = 330e3, r21 = 220e3, r22 = 3.3e6, r23 = 3.3e6, c8 = 0.0047e-6, gain = 1e6, c9 = 0.1e-6;
  double r26 = 1e6, r27 = 100e3, r28 = 1.5e3, r29 = 1.5e3, c10 = 0.033e-6, r31 = 100e3, c11 = 0.1e-6;
  double r48 = 220e3, bass = 1e6, c20 = 0.001e-6, c21 = 0.01e-6, r37 = 22e3, r30 = 100e3, c23 = 470e-12, treb = 1e6, c27 = 0.0047e-6, r32 = 100e3, c16 = 0.1e-6;
  double r40 = 470e3, r44 = 1.5e3, r45 = 2.2e3, r43 = 100e3, c5 = 0.1e-6, r12 = 100e3, r13 = 8.2e3, r36 = 470, mid = 50e3, c12 = 10e-6, master = 50e3, c6 = 0.1e-6;
  double l1a = 0.1, l1b = 0.3, l1c = 0.8, l1_r = 190, l1_k = 0.995;   // L1: 100/300/800 mH ab „CMN“ (Plan); Wicklungswiderstand (für 1 H gerechnet) und Kopplung geschätzt
  double c17 = 0.033e-6, c19 = 0.033e-6, c22 = 0.1e-6, c15 = 0.15e-6, c13 = 0.68e-6, rsw = 470e3;
  double r14 = 220e3, r15 = 4.7e3, r16 = 220e3, c26 = 0.68e-6, r33 = 1e6;
  double b_pre = 345, bqpre = 345;   // bqpre (ab 1.12): Vorstufen-Speisung beim Abgriff nach der Vorstufe (Ruhewert des ganzen Netzes, beim Aufbau gelesen)   // Vorstufen-Anodenspannung (Plan: +345 V; ideal angenommen)
  // Endstufe 07S419-12
  double r92 = 220, pr7 = 1e3, pr8 = 470e3, pr12 = 100e3, pr13 = 1e3, pr14 = 220, nfb_r = 68e3, nfb_c = 100e-12;
  double pc6 = 0.1e-6, pr16 = 1e6, pr17 = 820, pr18 = 68e3, pr15 = 68e3, pc7 = 50e-12;
  double pc8 = 0.1e-6, pr19 = 470e3, pr20 = 1.8e3, pr21 = 47e3, pc10 = 0.047e-6, pr22 = 150e3, pr23 = 150e3, pr26 = 47e3;
  double rg = 47e3, rscr = 22, rk = 10;   // Röhrenplatine je 6550: Gitter 47 k, Schirmgitter 22 Ω, Kathode 10 Ω
  double bias_rth = 54e3;   // Innenwiderstand am BIAS-Schleifer (120 k / 50 k / 68 k bei etwa −62 V)
  double v_neg = -180, v_bias = -61.6788;   /* bis 1.9: −59,384 */   // −180 V; Schleifer so, dass jede 6550 in Ruhe 24 mA zieht (0,24 V an 10 Ω, Plan) – in svttest geeicht
  // Übertrager 94-602-12: 1850 Ω Anode–Anode (aus 372 V Anodenspannung bei 300 W an 4 Ω, Plan); 2-/4-Ω-Abgriff; Rest geschätzt
  double ot_zp = 1850, ot_rp = 40, ot_rs2 = 0.03, ot_rs4 = 0.02, ot_lp = 30, ot_kps = 0.9995, ot_kpp = 0.9998, ot_cpp = 1e-9, ot_rc = 50e3;   // Streuung/Kapazität so, dass
  // der ganze Verstärker bei 15 kHz −3 dB hat wie in der Spezifikation (mit 0,9985 Kopplung: Überhöhung +5 dB bei 24 kHz)
  int nfb_tap = 4;   // Gegenkopplung von J6-1: welcher Abgriff das ist, steht nicht im Plan (4 Ω angenommen)
  // Netzteil (geschätzt): Gleichspannungen hinter Innenwiderständen (die Gleichrichterbrücken als immer leitend, ohne Brumm):
  // Hochspannung 660 V, C15/C16 100 µ in Reihe, Bleeder 300 k;
  // Schirmgitter-/Treiberwicklung (Brücke D14–D17) → C21 47 µ (+380), R59 2,2 k → C22 47 µ (+365), D26 → Schirmgitter (345 V in Ruhe laut Röhrenplatine)
  double hv_v = 663.9, hv_r = 20, c_b1 = 50e-6, r_bleed = 300e3, sc_v = 347.4, sc_r = 60, c_b2 = 47e-6, r59 = 2.2e3, c_b3 = 47e-6;
  double rsrc = 1e3;   // Innenwiderstand der Quelle (Instrument), geschätzt
  // Ausgang der Vorstufe (Abgleich 2026-11-07): FX SEND/RETURN-Knoten mit R80 1 M (Puffer PREAMP OUT) und BAL OUT: R91 220 → Primärwicklung T1 (94-025-11) gegen Masse.
  // T1 steht in keinem Plan → geschätzt als 1:1-Line-Übertrager, Sekundär offen (nichts an BAL OUT): Wicklungswiderstand, Hauptinduktivität, Eisenverluste.
  // 10 H / 50 Ω / 20 kΩ: mittlerer Line-Übertrager; damit hat der ganze Verstärker (GAIN/MASTER max., Klang Mitte) bei 40 Hz −2,8 dB wie in der Spezifikation (−3 dB),
  // ohne T1 +0,6 dB. Mit C26 .68 µ Reihenkreis: Anhebung um 60 Hz (+5,7 dB, Höhe hängt an den geschätzten Eisenverlusten), steiler Abfall darunter.
  // Abschaltbar (Setting bal), Grundstellung aus.
  double r80 = 1e6, r91 = 220, t1_rdc = 50, t1_l = T1_L_DEFAULT, t1_rc = 20e3;
  // Netzteil nach Plan (Setting psu 1 = 50 Hz, 2 = 60 Hz Netz): Gleichrichter als Diodenpaare an |Wechselspannung| hinter dem Wicklungswiderstand (geschätzt),
  // Scheitelwerte so, dass die Ruhespannungen wie im einfachen Netzteil sind (660 V, Schirmgitter 345 V, −180 V); Siebkette nach Plan:
  // +660 → R54 15 k → +470 (C17/C18 47 µ in Reihe, R56/R57 2 × 220 k) → R58 47 k → +345 (C20 100 µ: V1A/V1B der Endstufe) und R55 47 k → +343 (C19 47 µ: Vorstufe);
  // −180 V: Brücke, C23 100 µ; BIAS-Teiler R24/R33 120 k, P1/P2 50 k, R25/R32 68 k je Seite (Schleifer bias_x, geeicht auf 24 mA)
  double hv_pk = HV_PK_DEFAULT, hv_rw = 25, sc_pk = SC_PK_DEFAULT, sc_rw = 60, neg_pk = NEG_PK_DEFAULT, neg_rw = 200;
  double r54 = 15e3, c1718 = 23.5e-6, r5657 = 440e3, r58 = 47e3, c20p = 100e-6, r55 = 47e3, c19p = 47e-6, c23p = 100e-6;
  double r24 = 120e3, pbias = 50e3, r25 = 68e3, bias_x = BIAS_X_DEFAULT;
};
// Stellungen: jack 0 = 0 dB, 1 = −15 dB; freq 0 … 4 = 220 Hz … 3 kHz; tap 0 = 4 Ω (Last 4 Ω), 1 = 2 Ω (Last 2 Ω)
struct Setting { double gain = 0.5, bass = 0.5, mid = 0.5, treb = 0.5, master = 0.5; int freq = 2; bool ulo = false, uhi = false; int jack = 0, tap = 0, taper = 0, psu = 0, bal = 0; double mis = 0; bool pre = false;   // pre (ab 1.12): nur die Vorstufe bis zum Kathodenfolger V2A (Abgriff PO, Endstufen-Eingang als Last)   // mis (ab 1.5): Streuung der Endröhren, Ruhestrom-Unterschied Seite A gegen B (0,08 = 8 %)   // psu: 0 einfach, 1 nach Plan 50 Hz, 2 nach Plan 60 Hz; bal: BAL OUT (T1, geschätzt) 0 aus, 1 an
  // ab 1.21: cab Last (CAB_*), cap Ladeelko C15/C16 (CAP_F), bias BIAS-Regler (0 kalt … 0,5 Werkseinstellung 24 mA … 1 heiß)
  int cab = 0, cap = 1; double bias = 0.5; };
inline double &sfield(Setting &s, int i) { double *f[] = {&s.gain, &s.bass, &s.mid, &s.treb, &s.master}; return *f[i]; }
inline double potTaper(double x, int mode) { return b15::potTaper(x, mode); }
// O_CZ (ab 1.21): Knoten hinter Re der Box (Laststrom = (Abgriff − O_CZ) / Re), O_KA/O_KB: Kathoden der 6550 je Seite (Strom je Röhre = Spannung / rk)
enum { O_SPK = 0, O_B1 = 1, O_SCR = 2, O_PRE = 3, O_GA = 4, O_GB = 5, O_CZ = 6, O_KA = 7, O_KB = 8, O_NO = 9 };
struct Built { dk::Net net; std::vector<dk::Dev> dev; std::vector<int> grp; int mon[6] = {0, 0, 0, 0, 0, 0}; int pen[2] = {0, 0}; };   // mon: Tore g−k von V1B, V1A, V2B, V2A (Vorstufe), V1A Endstufe, V1B Endstufe
// Last am Abgriff (ab 1.21 unabhängig vom Abgriff wählbar): 0 Widerstand mit dem Wert des Abgriffs (bis 1.20 die einzige Last), 1 eine SVT-810E (4 Ω),
// 2 zwei SVT-810E parallel (2 Ω), 3 eine TL606 (1 × 15", Bassreflex, 8 Ω), 4 zwei TL606 parallel (4 Ω)
enum { CAB_R = 0, CAB_810 = 1, CAB_2X810 = 2, CAB_TL606 = 3, CAB_2XTL606 = 4, CAB_N = 5 };
// Nennimpedanz der Last
inline double loadOhm(const Setting &s) { static const double z[CAB_N] = {0, 4, 2, 8, 4}; int c = std::max(0, std::min(CAB_N - 1, s.cab)); return c == CAB_R ? (s.tap == 1 ? 2.0 : 4.0) : z[c]; }
inline bool cabVented(const Setting &s) { return s.cab == CAB_TL606 || s.cab == CAB_2XTL606; }
// Ladeelko C15/C16 (Plan: 2 × 100 µ in Reihe = 50 µ, Wert nicht bestätigt): Faktor je Stellung 0 … 3 = 25 / 50 / 100 / 200 µF
constexpr double CAP_F[4] = {0.5, 1, 2, 4};
inline double capF(const Setting &s) { return CAP_F[std::max(0, std::min(3, s.cap))]; }
// Lautsprecher (ab 1.12, geschätzt): 8 × 10" in geschlossener Box, je Lautsprecher etwa 32 l (Kammeraufteilung für das Modell ohne Belang).
// Angepasst an die Herstellerangaben der SVT-810E: −3 dB bei 58 Hz und 5 kHz, −10 dB bei 40 Hz (bezogen auf 150 Hz … 1 kHz);
// Qms und Vas angenommen, Fs, Qes und Le daraus bestimmt (Le als Anpassgröße: im Modell fehlt die Bündelung, die oben den Pegel auf der Achse hebt).
// Wirkt als Filter auf die Spannung am Abgriff (Schalldruck bei Spannungsspeisung). Ab 1.21 steckt die gewählte Box zusätzlich als Last im Netz (spkz.hpp),
// die Spannung am Abgriff enthält also die Wechselwirkung mit der Impedanz; das Filter bleibt die Umrechnung dieser Spannung in Schall.
inline spkv::Params spkParams() { spkv::Params p; p.re = 6.0; p.le = 0.1e-3; p.r2 = 20; p.fs = 49.8; p.qms = 4; p.qes = 0.896; p.vas = 40; p.vb = 32; p.fc = 7000; p.qc = 0.7; return p; }
// Boxen als Last (ab 1.21). SVT-810E: acht 32-Ω-Lautsprecher parallel (4 Ω), geschlossen. Elektrisch Re 27,5 Ω und Le 2,72 mH je Lautsprecher
// (Eminence Legend B810, als Ersatztyp gehandelt; ob er dem Originallautsprecher entspricht, ist nicht belegt), Bewegung und Box wie das Schallfilter oben
// (Fs, Qms, Qes, Vas, Vb aus der Anpassung an die Herstellerangaben). Eine gemessene Impedanzkurve der Box ist nicht veröffentlicht.
inline spkz::Box box810() { spkv::Params p = spkParams(); return {27.5 / 8, 2.72e-3 / 8, 0, p.fs, p.qms, p.qes, p.vas, p.vb, 0, 0}; }
// TL606: Electro-Voice-Bauplan, 1 × 15" EVM-15B (8 Ω) in etwa 85 l netto (3,2 ft³ innen), Bassreflex auf etwa 55 Hz (Forenangaben);
// Thiele-Small-Werte des EVM-15B (Fs 43 Hz, Re 5,2 Ω, Le 0,5 mH, Qms 13, Qes 0,31, Vas 260 l); Boxverluste QL 7 angenommen (üblicher Wert)
inline spkz::Box boxTL606() { return {5.2, 0.5e-3, 0, 43, 13, 0.31, 260, 85, 55, 7}; }
// Elemente der gewählten Box (beim Widerstand die einer SVT-810E: sie hängen dann an einem eigenen Knoten ohne Verbindung, siehe build)
inline spkz::El cabEl(const Setting &s) { switch (s.cab) { case CAB_2X810: return spkz::elements(box810(), 2); case CAB_TL606: return spkz::elements(boxTL606(), 1);
  case CAB_2XTL606: return spkz::elements(boxTL606(), 2); default: return spkz::elements(box810(), 1); } }
// BIAS-Regler (ab 1.21; im Gerät das Trimmpoti P1/P2 auf der Endstufenplatine): Stellung 0,5 = Werkseinstellung (24 mA je 6550), 1 = Schleifer am Ende zu R25
// (heißester Punkt des Potis, Leerlauf −51,6 V am Schleifer, −31,8 V Gitter–Kathode der 6550), 0 = Schleifer auf halbem Weg zu R24 (−70,6 V am Schleifer,
// −47,9 V Gitter–Kathode: Endröhren fast gesperrt). Dazwischen linear im Schleiferweg. Netzteil nach Plan: Schleiferstellung des Teilers R24 120 k / P1 50 k /
// R25 68 k an −180 V. Einfaches Netzteil: Quelle mit der Leerlaufspannung desselben Teilers, auf die geeichte Werkseinstellung (v_bias) bezogen; ihr Innenwiderstand
// bleibt bias_rth (der Teiler hätte 49 … 57 kΩ; ohne Gitterstrom ohne Wirkung, und so ändert der Regler nur einen Eingang statt Bauteilwerte des Netzes)
inline double biasX(const Parts &v, const Setting &s) { double k = std::max(0.0, std::min(1.0, s.bias)); if (k == 0.5) return v.bias_x;
  return k > 0.5 ? v.bias_x * (1 - 2 * (k - 0.5)) : v.bias_x + (0.5 - k) * 2 * (0.5 - v.bias_x); }
// Leerlaufspannung am Schleifer
inline double biasDiv(const Parts &v, double x) { return v.v_neg * (v.r25 + v.pbias * x) / (v.r24 + v.pbias + v.r25); }
inline double biasV(const Parts &v, const Setting &s) { double x = biasX(v, s); return x == v.bias_x ? v.v_bias : v.v_bias * biasDiv(v, x) / biasDiv(v, v.bias_x); }
// Ruhespannung Gitter–Kathode der 6550 (Seite A, ohne Streuung) je BIAS-Stellung 0, 0,1 … 1, einfaches Netzteil bzw. nach Plan; gerechnet nach 1,5 s bzw. 3 s
// Einschwingen. Bezug der Aussteuerungsanzeige, wenn der Arbeitspunkt, aus dem er gelesen wurde, zu einer anderen BIAS-Stellung gehört (nur Anzeige)
static const double VGK_TAB[2][11] = {{-47.88, -46.26, -44.66, -43.10, -41.56, -40.04, -38.36, -36.69, -35.04, -33.40, -31.78}, {-47.62, -46.00, -44.41, -42.88, -41.38, -39.90, -38.27, -36.65, -35.04, -33.44, -31.86}};
inline double vgkTab(int psu, double bias) { const double *t = VGK_TAB[psu > 0 ? 1 : 0]; double k = std::max(0.0, std::min(1.0, bias)) * 10; int i = std::min(9, (int)k); return t[i] + (k - i) * (t[i + 1] - t[i]); }
inline Built build(const Parts &v, const Setting &s, const std::vector<std::string> *dbg = nullptr) {   // dbg: zusätzliche Ausgänge (Knotenspannungen, Prüfprogramme)
  Built B; dk::Net &o = B.net; std::vector<dk::Dev> &dev = B.dev; int G = 0;
  auto mark = [&]() { while (B.grp.size() < dev.size()) B.grp.push_back(G); };
  auto tri = [&](int kind, const std::string &g, const std::string &p, const std::string &k) { int a = o.port(g, k); o.port(p, k); dev.push_back({kind, a, 2, nullptr});
    o.c(g, p, kind == K_AX7 ? 1.7e-12 : 2.0e-12); return a; };   // Gitter–Anode (Miller); 12AX7 1,7 pF, 12AU7 2,0 pF (wie Laney)
  auto pot = [&](const std::string &a, const std::string &w, const std::string &b, double R, double x) { o.r(a, w, std::max(R * (1 - x), 1.0)); o.r(w, b, std::max(R * x, 1.0)); };
  const double xg = potTaper(s.gain, s.taper), xb = potTaper(s.bass, s.taper), xt = potTaper(s.treb, s.taper);   // GAIN, BASS, TREBLE: 1 M „A“
  const bool full = s.psu > 0;   // Netzteil nach Plan: Vorstufe an +343 V (R55), Endstufen-Eingang an +345 V (R58); sonst beide an einer idealen Quelle
  const std::string BQ = full && !s.pre ? "B343" : "Bp", BE = full ? "B345" : "Bp";
  if (!full || s.pre) o.src("Bp", 0.1, 6);   // +345 V Vorstufen (ideal); beim Abgriff nach der Vorstufe der Ruhewert des ganzen Netzes
  // --- Eingänge ---
  o.src("in", v.rsrc, 0);
  if (s.jack == 0) { o.r("in", "G1", v.r1); o.r("in", "G1", v.r3); }   // 0 dB: R1 ∥ R3 (J2 leer verbindet R3 mit J1)
  else { o.r("in", "G1", v.r3); o.r("G1", "0", v.r1); }                // −15 dB: R3 in Reihe, R1 an die geschlossene J1-Spitze (Masse)
  o.r("G1", "0", v.r4);
  // --- V1B ---
  B.mon[0] = tri(K_AX7, "G1", "A1", "K1"); o.r("K1", "0", v.r8); o.c("K1", "0", v.c2); o.r(BQ, "Bd", v.r6); o.c("Bd", "0", v.c1); o.r("Bd", "A1", v.r7);
  o.c("A1", "X", v.c3); o.c("X", "0", v.c4);
  // --- ULTRA LOW, GAIN ---
  o.r("X", "L", v.r19); o.r("X", "Xr", v.r11); o.c("Xr", "T", v.c7); o.r("T", "0", v.r22); o.r("U", "0", v.r23); o.c("L", "U", v.c8);
  if (s.ulo) { o.r("L", "M", v.r21); o.r("M", "T", 0.1); o.r("U", "0", 0.1); o.r("L", "R20", v.r20); o.r("R20", "0", 1e9); }   // 8–9, 11–12
  else { o.r("L", "M", 0.1); o.r("L", "R20", v.r20); o.r("R20", "0", 0.1); }                                                   // 8–7, 11–10
  pot("M", "gw", "0", v.gain, xg); o.c("gw", "G2", v.c9); G = 0; mark();
  // --- V1A, ULTRA HIGH ---
  B.mon[1] = tri(K_AX7, "G2", "A2", "K2"); o.r("G2", "Kt2", v.r26); o.r("K2", "Kt2", v.r28); o.r("Kt2", "0", v.r29); o.r(BQ, "A2", v.r27);
  o.c("K2", "N", v.c10); o.r("N", "0", s.uhi ? 0.1 : v.r31); G = 1; mark();
  // --- Klangregelung ---
  o.c("A2", "P", v.c11); o.r("P", "B1n", v.r48); pot("B1n", "bw", "B2n", v.bass, xb); o.c("B1n", "bw", v.c20); o.c("bw", "B2n", v.c21); o.r("B2n", "0", v.r37); o.r("bw", "Q", v.r30);
  o.c("P", "TT", v.c23); pot("TT", "Q", "TB", v.treb, xt); o.c("TB", "0", v.c27);
  o.r("Q", "Qr", v.r32); o.c("Qr", "G3", v.c16);
  // --- V2B, MIDDLE, FREQUENCY, MASTER ---
  B.mon[2] = tri(K_AX7, "G3", "A3", "K3"); o.r("G3", "Kt3", v.r40); o.r("K3", "Kt3", v.r44); o.r("Kt3", "0", v.r45); o.r(BQ, "A3", v.r43);
  o.c("A3", "A3c", v.c5); o.r("A3c", "Kn", v.r12); o.r("Kn", "0", v.r13);
  o.c("K3", "mc", v.c12); pot("mc", "mw", "mr", v.mid, s.mid); o.r("mr", "Kn", v.r36);   // MIDDLE 50 k linear: CW-Ende an C12
  { double n3 = std::sqrt(v.l1a), n2 = std::sqrt(v.l1b), n1 = std::sqrt(v.l1c), n[3] = {n3, n2 - n3, n1 - n2}; dk::Mat L(3, 3);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) L(i, j) = (i == j ? 1 : v.l1_k) * n[i] * n[j];
    o.r("mw", "mwa", v.l1_r * n[0]); o.r("t3", "t3a", v.l1_r * n[1]); o.r("t2", "t2a", v.l1_r * n[2]);
    o.coupled({{"mwa", "t3"}, {"t3a", "t2"}, {"t2a", "t1"}}, L); }
  o.c("t3", "F5", v.c17); o.c("t2", "F4", v.c19); o.c("t2", "F3", v.c22); o.c("t1", "F2", v.c15); o.c("t1", "F1", v.c13); o.r("t1", "0", v.rsw);
  { const char *fn[5] = {"F1", "F2", "F3", "F4", "F5"}; int f = std::max(0, std::min(4, s.freq)); for (int i = 0; i < 5; i++) o.r(fn[i], "0", i == f ? 0.1 : v.rsw); }
  pot("Kn", "Mw", "0", v.master, s.master); o.c("Mw", "G4", v.c6); G = 2; mark();
  // --- V2A Kathodenfolger ---
  B.mon[3] = tri(K_AX7, "G4", BQ, "K4"); o.r("G4", "Kt4", v.r14); o.r("K4", "Kt4", v.r15); o.r("Kt4", "0", v.r16);
  o.c("K4", "PO", v.c26); o.r("PO", "0", v.r33); o.r("PO", "0", v.r80);
  if (s.bal) { dk::Mat L(1, 1); L(0, 0) = v.t1_l; o.r("PO", "balT", v.r91 + v.t1_rdc); o.coupled({{"balT", "0"}}, L); o.r("balT", "0", v.t1_rc); }
  if (s.pre) {   // Abgriff nach der Vorstufe (ab 1.12): Endstufen-Eingang R92, R7, R8 als ohmsche Last (Begrenzerdioden, Endstufe, Netzteil nicht gerechnet)
    o.r("PO", "pi", v.r92); o.r("pi", "pg", v.pr7); o.r("pg", "0", v.pr8); G = 3; mark();
    B.mon[4] = B.mon[3]; B.pen[0] = B.pen[1] = B.mon[3];
    for (int k = 0; k < O_NO; k++) o.out("PO");
    if (dbg) for (auto &n : *dbg) o.out(n);
    return B; }   // BAL OUT: R91 + T1 (geschätzt, abschaltbar)   // V2A gehört zur Gruppe der Endstufe: die Begrenzerdioden D55/D56 belasten ihn stark
  // ===== Endstufe =====
  o.r("PO", "pi", v.r92); o.r("pi", "pg", v.pr7); o.r("pg", "0", v.pr8);
  { int p = o.port("pg", "0"); dev.push_back({K_CLAMP, p, 1, nullptr}); p = o.port("0", "pg"); dev.push_back({K_CLAMP, p, 1, nullptr}); }   // D55/D56
  B.mon[4] = tri(K_AX7, "pg", "pa", "pk"); o.r("pk", "F", v.pr13); o.r("F", "0", v.pr14); o.r(BE, "pa", v.pr12);
  { std::string tp = v.nfb_tap == 2 ? "s2" : "s4"; o.r(tp, "F", v.nfb_r); o.c(tp, "F", v.nfb_c); }   // Gegenkopplung 68 k ∥ 100 pF
  o.c("pa", "gb", v.pc6); o.r("gb", "kt", v.pr16); B.mon[5] = tri(K_AX7, "gb", "pb", "kb"); o.r("kb", "kt", v.pr17); o.r("kt", "0", v.pr18); o.r(BE, "pb", v.pr15); o.c("pb", "gb", v.pc7);
  // Treiber: Seite A von der Anode (V2), Seite B von der Kathode (V3) der Phasenumkehr
  const char *sd[2] = {"A", "B"}; const char *srcn[2] = {"pb", "kb"};
  for (int k = 0; k < 2; k++) { std::string S = sd[k];
    o.c(srcn[k], "dg" + S, v.pc8); o.r("dg" + S, "0", v.pr19); tri(K_AU7, "dg" + S, "dp" + S, "dk" + S); o.r("dk" + S, "0", v.pr20); o.r("B365", "dp" + S, v.pr21);
  }
  for (int k = 0; k < 2; k++) { std::string S = sd[k];
    o.c("dp" + S, "dn" + S, v.pc10); o.r("dn" + S, "fg" + S, v.pr22); o.r("dn" + S, "bw" + S, v.pr23); if (!full) o.src("bw" + S, v.bias_rth, 4); else { o.r("NEG", "bt" + S, v.r24); pot("bt" + S, "bw" + S, "bb" + S, v.pbias, biasX(v, s)); o.r("bb" + S, "0", v.r25); }
    tri(K_AU7, "fg" + S, "B380", "fk" + S); o.r("fk" + S, "NEG", v.pr26);
    o.r("fk" + S, "g" + S, v.rg / 3); o.r("SCR", "s" + S, v.rscr / 3); o.r("k" + S, "0", v.rk / 3);
    B.pen[k] = (int)o.P.size(); int p0 = o.port("g" + S, "k" + S); o.port("s" + S, "k" + S); o.port("a" + S, "k" + S); dk::Dev d{K_6550, p0, 3, nullptr}; d.sc = 3 * (1 + (k == 0 ? 0.5 : -0.5) * s.mis); dev.push_back(d); }   // drei parallele Röhren je Seite; mis: Seite A +mis/2, Seite B −mis/2 (Streuung innerhalb einer Seite wirkt wie deren Summe)
  if (!full) o.src("NEG", 1.0, 3); else { o.src("negr", v.neg_rw, 3); o.c("NEG", "0", v.c23p); }
  { int p = o.port("aAw", "aBw"); dk::Dev d{K_SAT, p, 1, &OT_SAT}; b15::hystSetup(d, OT_SAT); dev.push_back(d); }
  if (full) for (auto pr : {std::make_pair("hvr", "B1"), std::make_pair("scrr", "B380"), std::make_pair("NEG", "negr")}) { int p = o.port(pr.first, pr.second); dev.push_back({K_RECT, p, 1, nullptr}); }
  G = 3; mark();   // Endstufe als eine Gruppe (Gegenkopplung, Gitterstrom über die Kathodenfolger; getrennt pendelte Gauß-Seidel bei Übersteuerung)
  // --- Ausgangsübertrager: zwei Primärhälften, Sekundär 0–2 Ω–4 Ω ---
  { double n2 = std::sqrt(2 / v.ot_zp), n4 = std::sqrt(4 / v.ot_zp), n[4] = {0.5, 0.5, n2, n4 - n2}; dk::Mat L(4, 4);
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) { double k = i == j ? 1 : ((i < 2 && j < 2) ? v.ot_kpp : v.ot_kps); if (i >= 2 && j >= 2 && i != j) k = 0.99999; L(i, j) = k * n[i] * n[j] * v.ot_lp; }
    o.r("aA", "aAw", v.ot_rp / 2); o.r("aB", "aBw", v.ot_rp / 2); o.r("s2w", "s2", v.ot_rs2); o.r("s4w", "s4", v.ot_rs4);
    o.coupled({{"aAw", "B1"}, {"B1", "aBw"}, {"s2w", "0"}, {"s4w", "s2"}}, L);
    o.c("aAw", "aBw", v.ot_cpp); o.r("aAw", "aBw", v.ot_rc);
    // Last am gewählten Abgriff (bis 1.20 nur ohmsch, mit dem Wert des Abgriffs); der freie 4-Ω-Abgriff mit 1 M wie bisher
    const std::string tp = s.tap == 1 ? "s2" : "s4"; if (s.tap == 1) o.r("s4", "0", 1e6);
    // Widerstand: die Box-Bauteile hängen an einem eigenen Knoten ohne Verbindung (gleiche Zustände für alle Lasten, Umschalten ohne Neuordnung)
    if (s.cab == CAB_R) { o.r(tp, "0", loadOhm(s)); o.r("czx", "0", 1.0); spkz::addNet(o, "czx", cabEl(s), "cz"); }
    else spkz::addNet(o, tp, cabEl(s), "cz"); }
  // --- Netzteil ---
  if (!full) { o.src("B1", v.hv_r, 1); o.src("B380", v.sc_r, 2); }
  else { o.src("hvr", v.hv_rw, 1); o.src("scrr", v.sc_rw, 2);
    o.r("B1", "B470", v.r54); o.c("B470", "0", v.c1718); o.r("B470", "0", v.r5657); o.r("B470", "B345", v.r58); o.c("B345", "0", v.c20p); o.r("B470", "B343", v.r55); o.c("B343", "0", v.c19p); }
  o.c("B1", "0", v.c_b1 * capF(s)); o.r("B1", "0", v.r_bleed);
  o.c("B380", "0", v.c_b2); o.r("B380", "B365", v.r59); o.c("B365", "0", v.c_b3);
  o.r("B380", "SCR", 1.0);   // D26 (immer leitend) als 1 Ω
  o.out(s.tap == 1 ? "s2" : "s4"); o.out("B1"); o.out("SCR"); o.out("PO"); o.out("gA"); o.out("gB"); o.out("cze"); o.out("kA"); o.out("kB");
  if (dbg) for (auto &n : *dbg) o.out(n);
  return B; }

struct Core {
  double fs = 48000; Parts v; Setting cur; dk::Net net; dk::Runner run; Built bl; const std::vector<std::string> *dbg = nullptr; double ph = 0;   // ph: Netzphase (Netzteil nach Plan)
  dk::Compiler comp;   // ab 2026-11-08: Reglerbewegung nur als Korrektur der Inversen (dk.hpp)
  void apply(const Setting &s) { cur = s; bl = build(v, s, dbg); net = std::move(bl.net); { std::vector<dk::Dev> old = std::move(run.dev); run.dev = bl.dev; dk::Runner::keepMem(run.dev, old); } run.devGrp = bl.grp; run.fn = devFn;
    const dk::Vec gc0 = run.s.gc, vb0 = run.vb; const std::vector<dk::Mat> gl0 = run.s.gl; run.set(comp.compile(net, fs)); keepStates(gc0, gl0, vb0); }
  // ab 1.21: ändert ein Umbau Kondensator- oder Wicklungswerte (Wechsel der Box), bliebe der Verlaufsstrom h stehen und die gespeicherte Spannung bzw. der Strom
  // würde im Verhältnis alt/neu umskaliert (Knall, bei Cmep 1 F → 412 µF Faktor 2427). Korrektur h += (g_alt − g_neu) · vb_alt hält Strom und Spannung des
  // letzten Schritts. Ohne geänderte Werte ändert sich nichts (andere Umbauten bitgleich wie bisher).
  void keepStates(const dk::Vec &gc0, const std::vector<dk::Mat> &gl0, const dk::Vec &vb0) {
    if (gc0.size() != run.s.gc.size() || gl0.size() != run.s.gl.size() || (int)vb0.size() != run.s.nh || (int)run.h.size() != run.s.nh) return;
    for (int k = 0; k < run.s.ncap; k++) if (gc0[k] != run.s.gc[k]) run.h[k] += (gc0[k] - run.s.gc[k]) * vb0[k];
    for (size_t gi = 0; gi < run.s.gl.size(); gi++) { const dk::Mat &G = run.s.gl[gi], &G0 = gl0[gi]; if (G.r != G0.r || G.c != G0.c || G.d == G0.d) continue; const int o = run.s.glOff[gi];
      for (int i = 0; i < G.r; i++) { double a = 0; for (int j = 0; j < G.c; j++) a += (G0(i, j) - G(i, j)) * vb0[o + j]; run.h[o + i] += a; } } }
  void init(double fs_, const Parts &pv, const Setting &s) { fs = fs_; v = pv; run = dk::Runner(); run.dampFull = true; run.reuseStep = true; run.reuseRho = 0.1; run.stepLim = 100; env = 0; envK = std::exp(-1 / (0.05 * fs)); apply(s);   // ab 1.2: gemeinsamer Solve gleich gedämpft (harter Anschlag: kaum noch Notfälle, kürzere Spitzen je Block); ab 1.4: Zerlegung der großen Gruppe innerhalb eines Abtastwerts weiterverwenden;
    // ab 1.21: Schrittgrenze 100 V statt 30 V; Abbruchgrenze nach Pegel (siehe step)
    // Startwerte aus den Spannungen des Plans, damit das Netzteil nicht lange einschwingen muss
    std::map<std::string, double> g = {{"B1", 660}, {"hv", 661}, {"B380", 346}, {"B365", 330}, {"SCR", 345}, {"Bd", 340}, {"A1", 235}, {"K1", 1.5}, {"A2", 240}, {"K2", 1.6}, {"Kt2", 0.8},
      {"A3", 240}, {"K3", 2.3}, {"Kt3", 1.4}, {"mc", 2.3}, {"K4", 100}, {"Kt4", 98}, {"G4", 98}, {"pa", 200}, {"pk", 1.7}, {"F", 0.3}, {"pb", 250}, {"kb", 95}, {"kt", 94}, {"gb", 94},
      {"dpA", 180}, {"dpB", 180}, {"dkA", 7}, {"dkB", 7}, {"dnA", -61}, {"dnB", -61}, {"fgA", -61}, {"fgB", -61}, {"fkA", -40}, {"fkB", -40}, {"gA", -40}, {"gB", -40}, {"bwA", -61}, {"bwB", -61},
      {"aA", 659}, {"aB", 659}, {"aAw", 659}, {"aBw", 659}, {"sA", 345}, {"sB", 345}, {"kA", 0.8}, {"kB", 0.8}, {"NEG", -180}, {"Bp", 345}};
    // Netzteil nach Plan: eingeschwungene Ruhewerte (Siebkette R58·C20 hat 4,7 s Zeitkonstante); erzeugt mit dem Prüfprogramm nach 60 s
    if (s.psu > 0) g = {{"A1", 226.00}, {"A2", 230.29}, {"A3", 230.56}, {"B1", 660.76}, {"B343", 348.15}, {"B345", 397.09}, {"B365", 328.93}, {"B380", 345.18}, {"B470", 537.32}, {"Bd", 342.66}, {"G2", 1.77}, {"G3", 2.59}, {"G4", 110.84}, {"K1", 1.75}, {"K2", 3.54}, {"K3", 4.35}, {"K4", 113.21}, {"Kt2", 1.77}, {"Kt3", 2.59}, {"Kt4", 110.84}, {"NEG", -180.00}, {"SCR", 345.18}, {"aA", 659.40}, {"aAw", 660.76}, {"aB", 659.40}, {"aBw", 660.76}, {"bbA", -51.43}, {"bbB", -51.43}, {"btA", -89.25}, {"btB", -89.25}, {"bwA", -59.19}, {"bwB", -59.19}, {"dkA", 6.65}, {"dkB", 6.65}, {"dnA", -59.19}, {"dnB", -59.19}, {"dpA", 155.27}, {"dpB", 155.27}, {"fgA", -59.19}, {"fgB", -59.19}, {"fkA", -39.97}, {"fkB", -39.97}, {"gA", -39.97}, {"gB", -39.97}, {"gb", 102.24}, {"kb", 103.47}, {"kt", 102.24}, {"pa", 249.10}, {"pb", 294.85}, {"pk", 1.80}, {"sA", 345.14}, {"sB", 345.14}};
    std::vector<double> V(net.nn + 1, 0.0); for (auto &kv : net.idx) { auto it = g.find(kv.first); if (it != g.end()) V[kv.second] = it->second; }
    for (size_t k = 0; k < net.C.size(); k++) run.h[k] = -run.s.gc[k] * (V[net.C[k].a] - V[net.C[k].b]);
    for (size_t k = 0; k < net.P.size(); k++) run.vp[k] = V[net.P[k].a] - V[net.P[k].b];
    run.vp1 = run.vp; }
  // Startwerte aus Knotenspannungen eines anderen Netzes (gleiche Knotennamen), z. B. Vorstufe aus dem eingeschwungenen ganzen Verstärker
  void seed(const dk::Net &from, const dk::Vec &Vf) { std::vector<double> V(net.nn + 1, 0.0);
    for (auto &kv : net.idx) { auto it = from.idx.find(kv.first); if (it != from.idx.end() && it->second < (int)Vf.size()) V[kv.second] = Vf[it->second]; }
    for (size_t k = 0; k < net.C.size(); k++) run.h[k] = -run.s.gc[k] * (V[net.C[k].a] - V[net.C[k].b]);
    for (size_t k = 0; k < net.P.size(); k++) run.vp[k] = V[net.P[k].a] - V[net.P[k].b];
    run.vp1 = run.vp; }
  void step(double x, double *y) { if (cur.pre) { double u[7] = {x, 0, 0, 0, 0, 0, v.bqpre}; run.step(u, y); return; }
    const double vb = biasV(v, cur); double u[7] = {x, v.hv_v, v.sc_v, v.v_neg, vb, vb, v.b_pre};
    if (cur.psu > 0) { ph += (cur.psu == 2 ? 60.0 : 50.0) / fs; if (ph >= 1) ph -= 1; double a = std::fabs(std::sin(2 * PI * ph)); u[1] = v.hv_pk * a; u[2] = v.sc_pk * a; u[3] = -v.neg_pk * a; }
    run.tol = env > ENV_LOUD ? 1e-4 : 1e-5; run.step(u, y); env = std::max(std::fabs(y[O_SPK]), env * envK); }
  // Abbruchgrenze nach Pegel (ab 1.21): bis 1.20 immer 1e-5 V. Liegen am Abgriff in den letzten 50 ms über ENV_LOUD Volt Spitze (Endstufe in der Sättigung;
  // 300 W an 4 Ω sind 49 V Spitze), gilt 1e-4 V. Die Grenze gilt für alle Tore, auch die der Vorstufe, deren Restfehler bis zum Abgriff um über 70 dB verstärkt wird:
  // bei 5 V Schwelle lag das Rechenrauschen bei GAIN/MASTER 10 nur 37 dB unter dem Grundton (unabhängige Prüfung), ab 40 V etwa 66 dB darunter.
  // Leise und in Ruhe bleibt 1e-5 V (mit 1e-4 V stünde dort ein Rechenrauschen von etwa 15 mV Spitze-Spitze am Abgriff).
  static constexpr double ENV_LOUD = 40.0; double env = 0, envK = 0.9995;
  void settle(double seconds, const std::atomic<bool> *cancel = nullptr) { std::vector<double> yv(net.O.size() + 1); double *y = yv.data(); long n = (long)(seconds * fs); for (long i = 0; i < n; i++) { if (cancel && (i & 2047) == 0 && cancel->load()) return; step(0, y); } }
  std::complex<double> response(double f) { std::vector<std::vector<double>> J; std::vector<std::pair<int,int>> dp;
    for (auto &d : run.dev) { std::vector<double> b((size_t)d.np * d.np); for (int a = 0; a < d.np; a++) for (int c = 0; c < d.np; c++) b[a * d.np + c] = run.Jd[(size_t)(d.p0 + a) * 16 + c]; J.push_back(b); dp.push_back({d.p0, d.np}); }
    std::complex<double> h = dk::acResponse(net, J, dp, f, 0, net.idx.at(cur.pre ? "PO" : cur.tap == 1 ? "s2" : "s4"), 0);
    if (cur.pre) h *= preGain * std::sqrt(loadOhm(cur) / 4);   // Abgriff nach der Vorstufe: auf die Klemme des gewählten Abgriffs bezogen (gleiche Leistung)
    if (spkAc) h *= cabVented(cur) ? spkZ.response(f) : spkF.response(f); return h; }
  // Schallfilter: SVT-810E und Widerstand spkF, TL606 spkZ (ab 1.21)
  double preGain = 1; bool spkAc = false; spkv::Filter spkF; spkz::Spl spkZ;   // Anzeige: Verstärkung des Abgriffs nach der Vorstufe, Lautsprecher als Filter
};
// Abgriff nach der Vorstufe (ab 1.12): Spannung am Kathodenfolger V2A (PO) mal PRE_GAIN, so dass sie in Grundstellung bei 1 kHz im Kleinsignal so laut ist
// wie die 4-Ω-Klemme (einfaches Netzteil). Gemessen mit svtpre.
constexpr double PRE_GAIN = 164.66;   // 321,24 V/V an 4 Ω gegen 1,9509 V/V am Kathodenfolger (Grundstellung, Eingang 0 dB, einfaches Netzteil)
// Verstärker mit Überabtastung, Reglerglättung, Schaltern und Anzeigen. Ausgabe: Spannung am gewählten Abgriff, 1,0 = vfs() Volt
// (4 Ω: 60 V Spitze = 0 dBFS, 300 W an 4 Ω sind 49 V Spitze; 2 Ω: 42,4 V, gleiche Leistung)
struct Amp {
  /* cfg: Kennung des Aufbaus (Plugin) */ double fsB = 48000; int os = 1, cfg = 1; Core c; Parts v; Setting tgt; bool ready = false; int cnt = 0; double vin = 0.1; bool power = true; double pwr = 1;
  double vgkF[6] = {-1, -1, -1, -1, -1, -1}, vgkP[6] = {-1, -1, -1, -1, -1, -1}, peak[6] = {0, 0, 0, 0, 0, 0}, outPk = 0;   // Gitterhub je Stufe (V1B, V1A, V2B, Endstufe V1A, 6550 A/B)
  int L = 0; std::vector<double> h, hp, xb, yb; int xi = 0, yi = 0;
  Core c0; int bad = 0;   // c0: eingeschwungener Zustand nach init (Rückfall bei entgleister Rechnung)
  // Abgriff nach der Vorstufe (ab 1.12): cp rechnet nur die Vorstufe (Endstufen-Eingang als Last); umgeschaltet wird in 20 ms überblendet, dabei laufen
  // beide, danach nur noch eines. Das jeweils andere startet beim Zurückschalten aus seinem Ruhezustand (c0, cp0). Lautsprecher (ab 1.12): Filter am Ausgang.
  bool pre = false, spk = false; double preMix = 0, spkMix = 0; Core cp, cp0; spkv::Filter spkF;
  // ab 1.21: Schallfilter der TL606 (Bassreflex); spkF für die SVT-810E und den Widerstand
  spkz::Spl spkZ;
  // ab 1.21: mittlere Leistung an der Last (Summe Spannung × Strom je Abtastwert), mittlere Kathodenspannung und Anodenverlustleistung der 6550 je Seite seit der letzten Abfrage
  double powS = 0, kaS = 0, kbS = 0, paS = 0, pbS = 0; long powN = 0, kN = 0;
  // ab 1.21: Wechsel der Last (cabPh 0 ruhig, 1 ausblenden, 2 stumm, 3 einblenden), Re der gewählten Box (zwischengespeichert)
  int cabPh = 0; long cabHold = 0; double cabG = 1; int reCab = -1; double reVal = 1;
  bool fullOn() const { return preMix < 1; } bool preOn() const { return preMix > 0; }
  Core &act() { return preMix >= 1 ? cp : c; } const Core &act() const { return preMix >= 1 ? cp : c; }
  static Setting withPre(Setting s, bool p) { s.pre = p; return s; }
  void applyAct(const Setting &n) { if (fullOn()) c.apply(withPre(n, false)); if (preOn()) cp.apply(withPre(n, true)); }
  double vfs() const { return 60 * std::sqrt(loadOhm(act().cur) / 4); }
  static int monPort(const Core &a, int i) { return i < 4 ? a.bl.mon[i == 3 ? 4 : i] : a.bl.pen[i - 4]; }
  // Gittervorspannungen im Ruhezustand je Netz (ganzer Verstärker F, Vorstufe P: andere Tore), Bezug der Aussteuerungsanzeige
  // ab 1.21: fB = BIAS-Stellung, zu der der Arbeitspunkt gehört, aus dem vgkF gelesen wurde; der Bezug der 6550 wird um die Ruhespannung (VGK_TAB) auf die
  // aktuelle Stellung verschoben (nach Neubeginn aus einem Ruhezustand mit anderem BIAS, nach dem Rückfall, beim Drehen)
  double fB = 0.5;
  double vgkRef(int i) const { const double *g = vgk0(); return g[i] + (i >= 4 && preMix < 1 ? vgkTab(c.cur.psu, c.cur.bias) - vgkTab(c.cur.psu, fB) : 0); }
  void readF() { readF(c.cur.bias); }
  void readF(double stateBias) { for (int i = 0; i < 6; i++) vgkF[i] = c.run.vp[monPort(c, i)]; fB = stateBias; } void readP() { for (int i = 0; i < 6; i++) vgkP[i] = cp.run.vp[monPort(cp, i)]; }
  void readBias() { if (fullOn()) readF(); if (preOn()) readP(); } const double *vgk0() const { return preMix >= 1 ? vgkP : vgkF; }
  void init(double fs, int os_, const Parts &pv, const Setting &s, const std::atomic<bool> *cancel = nullptr) { fsB = fs; os = std::max(1, os_); v = pv; tgt = s;
    c.init(fsB * os, v, withPre(s, false)); c.settle(1.5, cancel); c0 = c;
    // Speisung der Vorstufe für den Abgriff: Ruhewert des ganzen Netzes (einfach: 345 V ideal; nach Plan: B343 eingeschwungen)
    // und Startwerte aller Kondensatoren der Vorstufe aus dem eingeschwungenen ganzen Netz (Koppelkondensatoren mit bis zu 0,7 s Zeitkonstante: sonst Gleichspannung am Abgriff)
    { const double vb = biasV(v, s); std::vector<double> u = {0, v.hv_v, v.sc_v, v.v_neg, vb, vb, v.b_pre};
      if (s.psu > 0) { double a = std::fabs(std::sin(2 * PI * c.ph)); u[1] = v.hv_pk * a; u[2] = v.sc_pk * a; u[3] = -v.neg_pk * a; }
      dk::Vec V = dk::nodeVoltages(c.net, c.fs, c.run.h, u, c.run.ip); v.bqpre = s.psu > 0 ? V[c.net.idx.at("B343")] : v.b_pre;
      // Zeitkonstanten bis 0,7 s (C12 mit MIDDLE, C26): erst bei 4 kHz 6 s einschwingen (billig), dann mit diesen Werten bei voller Rate weiter
      Core t; t.init(4000, v, withPre(s, true)); t.seed(c.net, V); t.settle(6, cancel);
      std::vector<double> ut = {0, 0, 0, 0, 0, 0, v.bqpre}; dk::Vec Vt = dk::nodeVoltages(t.net, t.fs, t.run.h, ut, t.run.ip);
      cp.init(fsB * os, v, withPre(s, true)); cp.seed(t.net, Vt); }
    cp.settle(0.3, cancel); cp0 = cp;
    spkF.design(spkParams(), fsB * os); spkZ.design(spkz::elements(boxTL606(), 1), fsB * os); c.preGain = cp.preGain = PRE_GAIN; c.spkF = cp.spkF = spkF; c.spkZ = cp.spkZ = spkZ;
    preMix = pre ? 1 : 0; spkMix = spk ? 1 : 0; readF(); readP(); pwr = power ? 1 : 0;
    L = 0; if (os > 1) { L = 32 * os - 1; h.assign(L, 0); double fc = 0.229 * 2 / os, sum = 0;
      for (int k = 0; k < L; k++) { double m = k - (L - 1) / 2.0, wd = 0.42 - 0.5 * std::cos(2 * PI * k / (L - 1)) + 0.08 * std::cos(4 * PI * k / (L - 1));
        h[k] = (m == 0 ? 2 * fc : std::sin(2 * PI * fc * m) / (PI * m)) * wd; sum += h[k]; }
      for (int k = 0; k < L; k++) h[k] /= sum;
      hp.assign(os * 32, 0); for (int ph = 0; ph < os; ph++) for (int k = 0; k < 32; k++) hp[ph * 32 + k] = (k * os + ph < L) ? h[k * os + ph] : 0;
      xb.assign(64, 0); yb.assign(2 * L, 0); xi = yi = 0; }
    ready = true; }
  int latency() const { return os > 1 ? 31 : 0; }
  static bool sameAll(const Setting &a, const Setting &b) { return sameSw(a, b) && a.gain == b.gain && a.bass == b.bass && a.mid == b.mid && a.treb == b.treb && a.master == b.master && a.mis == b.mis && a.bias == b.bias; }   // ohne psu/bal/cap/pre (Aufbau, cfg; Abgriff über Amp::pre)
  static bool sameSw(const Setting &a, const Setting &b) { return a.freq == b.freq && a.ulo == b.ulo && a.uhi == b.uhi && a.jack == b.jack && a.tap == b.tap && a.taper == b.taper && a.cab == b.cab; }
  // Schalter sofort (Netz neu, Zustände bleiben), Regler gleiten (15 ms)
  // Netzteil, BAL OUT und Ladeelko ändern den Aufbau samt Arbeitspunkt: nur über init (neu eingeschwungen), hier bleiben sie wie im Kern
  // ab 1.21 ohne neues Lesen der Gittervorspannungen: Schalter ändern den Ruhearbeitspunkt nicht, und unter Signal las es Momentanwerte (Anzeige bis über 20000 %).
  // Die Last (cab) wechselt nicht hier, sondern ausgeblendet in run1 (siehe cabPh).
  void setTarget(const Setting &s0) { Setting s = s0; const Setting &cc = act().cur; s.psu = cc.psu; s.bal = cc.bal; s.cap = cc.cap; tgt = s; Setting n = cc; n.freq = s.freq; n.ulo = s.ulo; n.uhi = s.uhi; n.jack = s.jack; n.tap = s.tap; n.taper = s.taper;
    if (!sameSw(n, cc)) applyAct(n); }
  void snap() { preMix = pre ? 1 : 0; spkMix = spk ? 1 : 0; const double b0 = act().cur.bias; applyAct(tgt); if (fullOn()) readF(b0); if (preOn()) readP(); pwr = power ? 1 : 0; cnt = 0; cabPh = 0; cabG = 1; }
  void resettle(double secs, const std::atomic<bool> *cancel = nullptr) { snap(); if (fullOn()) { c.settle(secs, cancel); c0 = c; } if (preOn()) { cp.settle(secs, cancel); cp0 = cp; } readBias(); }   // Hintergrund (Plugin): auf den aktuellen Stellungen einschwingen (Neubeginn ohne Einschwing-Knacks)
  void tick() { if (++cnt < 64) return; cnt = 0; double a = 1 - std::exp(-64 / (0.015 * fsB)); Setting n = act().cur; bool moved = false;
    for (int i = 0; i < 5; i++) { double &x = sfield(n, i), d = sfield(tgt, i) - x; if (d == 0) continue; moved = true; if (std::fabs(d) > 1e-4) x += d * a; else x = sfield(tgt, i); }
    { double d = tgt.mis - n.mis; if (d != 0) { moved = true; if (std::fabs(d) > 1e-5) n.mis += d * (1 - std::exp(-64 / (0.3 * fsB))); else n.mis = tgt.mis; } }   // Streuung gleitet 0,3 s (Gleichstrom im Übertrager ändert sich langsam, kein Plopp)
    // BIAS gleitet 0,1 s (Bezug der Aussteuerungsanzeige: vgkRef)
    { double d = tgt.bias - n.bias; if (d != 0) { moved = true; if (std::fabs(d) > 1e-5) n.bias += d * (1 - std::exp(-64 / (0.1 * fsB))); else n.bias = tgt.bias; } }
    if (moved) applyAct(n); }
  double run1(double x) { double y[O_NO]; const double st = 1.0 / (0.02 * c.fs);
    // Abgriff umschalten: das hinzukommende Netz aus seinem Ruhezustand mit den aktuellen Stellungen
    if (pre && preMix == 0) { cp = cp0; cp.apply(withPre(c.cur, true)); readP(); } else if (!pre && preMix == 1) { c = c0; c.apply(withPre(cp.cur, false)); readF(c0.cur.bias); }
    // Wechsel der Last (ab 1.21): 5 ms ausblenden, umschalten, 60 ms stumm weiterrechnen (der Laststrom springt beim Wechsel Widerstand ↔ Box wie beim Einstecken
    // unter Last; bis zu 6-fache Vollaussteuerung für etwa 50 ms), 10 ms einblenden
    if (cabPh == 0 && tgt.cab != act().cur.cab) cabPh = 1;
    if (cabPh == 1) { cabG -= 1 / (0.005 * c.fs); if (cabG <= 0) { cabG = 0; Setting n = act().cur; n.cab = tgt.cab; applyAct(n); cabPh = 2; cabHold = (long)(0.06 * c.fs); } }
    else if (cabPh == 2) { if (--cabHold <= 0) cabPh = 3; }
    else if (cabPh == 3) { cabG += 1 / (0.01 * c.fs); if (cabG >= 1) { cabG = 1; cabPh = 0; } }
    double tR = pre ? 1 : 0; if (preMix < tR) preMix = std::min(tR, preMix + st); else if (preMix > tR) preMix = std::max(tR, preMix - st);
    double tS = spk ? 1 : 0; if (spkMix < tS) spkMix = std::min(tS, spkMix + st); else if (spkMix > tS) spkMix = std::max(tS, spkMix - st);
    double tP = power ? 1 : 0; if (pwr < tP) pwr = std::min(tP, pwr + st); else if (pwr > tP) pwr = std::max(tP, pwr - st);
    const double sc = std::sqrt(loadOhm(act().cur) / 4); double ef = 0, ep = 0;
    double pw = 0, ka = 0, kb = 0;
    // Leistung an der Last: Spannung × Strom (Widerstand: v / R; Box: Strom durch Re); beim Abgriff nach der Vorstufe die angeglichene Spannung an der Nennimpedanz
    if (fullOn()) { c.step(x, y); ef = y[O_SPK];
      if (c.cur.cab != reCab) { reCab = c.cur.cab; reVal = cabEl(c.cur).re; }
      pw = ef * (c.cur.cab == CAB_R ? ef / loadOhm(c.cur) : (ef - y[O_CZ]) / reVal); ka = y[O_KA]; kb = y[O_KB]; }
    if (preOn()) { cp.step(x, y); ep = y[O_SPK] * PRE_GAIN * sc; }   // auf die Klemme des gewählten Abgriffs bezogen
    if (preMix >= 1) pw = ep * ep / loadOhm(cp.cur);
    powS += pw; powN++;
    // Anodenverlust je Seite: Tor Anode–Kathode (drittes Tor der 6550) Spannung × Strom, für drei Röhren
    if (preMix < 1) { const int a0 = c.bl.pen[0] + 2, b0 = c.bl.pen[1] + 2; kaS += ka; kbS += kb; paS += c.run.vp[a0] * c.run.ip[a0]; pbS += c.run.vp[b0] * c.run.ip[b0]; kN++; }
    const Core &a = act(); for (int i = 0; i < 6; i++) { if (preMix >= 1 && i >= 3) continue; double d = std::fabs(a.run.vp[monPort(a, i)] - vgkRef(i)); if (d > peak[i]) peak[i] = d; }
    double el = ef + preMix * (ep - ef); if (std::fabs(preMix >= 1 ? ep : ef) > outPk) outPk = std::fabs(preMix >= 1 ? ep : ef);
    // ab 1.21 auch das Filter der TL606 (Boxwechsel ohne Einschwingen)
    double ac = spkF.step(el), az = spkZ.step(el);   // läuft immer mit: Zuschalten ohne Einschwingen
    if (cabVented(act().cur)) ac = az;
    return (el + spkMix * (ac - el)) * pwr * cabG / vfs(); }
  void process(float *buf, int n) { if (!ready) { for (int i = 0; i < n; i++) buf[i] = 0; return; }
    for (int i = 0; i < n; i++) { double x = std::isfinite(buf[i]) ? std::max(-20.0, std::min(20.0, buf[i] * vin)) : 0, y; tick();   // Eingang auf ±20 V begrenzt
      if (os == 1) y = run1(x);
      else { xi = xi == 0 ? 31 : xi - 1; xb[xi] = xb[xi + 32] = x; y = 0;
        for (int ph = 0; ph < os; ph++) { double u = 0; const double *hh = &hp[ph * 32]; for (int k = 0; k < 32; k++) u += hh[k] * xb[xi + k];
          double z = run1(os * u); yi = yi == 0 ? L - 1 : yi - 1; yb[yi] = yb[yi + L] = z;
          if (ph == os - 2) for (int k = 0; k < L; k++) y += h[k] * yb[yi + k]; } }
      if (!(std::fabs(y) < 10)) { y = 0;   // entgleist (NaN oder über 10-fache Vollaussteuerung, physikalisch unmöglich): eingeschwungenen Zustand zurückholen, höchstens einmal je 0,1 s
        if (bad <= 0) { Setting s = act().cur; if (fullOn()) { c = c0; c.apply(withPre(s, false)); readF(c0.cur.bias); } if (preOn()) { cp = cp0; cp.apply(withPre(s, true)); readP(); }
          std::fill(xb.begin(), xb.end(), 0.0); std::fill(yb.begin(), yb.end(), 0.0); spkF.reset(); spkZ.reset(); bad = (int)(0.1 * fsB); } }
      if (bad > 0) bad--;
      buf[i] = (float)y; } }
  // Aussteuerung je Stufe seit der letzten Abfrage: Gitterhub bezogen auf die Gittervorspannung (1 = Gitter erreicht 0 V); beim Abgriff nach der Vorstufe ab 3 nicht gerechnet (0)
  void takePeaks(double *out) { for (int i = 0; i < 6; i++) { out[i] = peak[i] / std::max(0.1, std::fabs(vgkRef(i))); peak[i] = 0; } }
  double takeOut() { double p = outPk; outPk = 0; return p; }   // Spitzenspannung am Abgriff (V); beim Abgriff nach der Vorstufe die angeglichene Spannung (PO mal PRE_GAIN)
  // ab 1.21: mittlere Leistung an der Last seit der letzten Abfrage (W); beim Abgriff nach der Vorstufe die angeglichene Spannung an der Nennimpedanz
  double takePow() { double p = powN > 0 ? powS / powN : 0; powS = 0; powN = 0; return p; }
  // ab 1.21: je 6550 seit der letzten Abfrage out[0], out[1] mittlerer Kathodenstrom (mA, Seite A/B; in Ruhe der Ruhestrom), out[2], out[3] mittlere Anodenverlustleistung (W);
  // alles 0, solange nur die Vorstufe gerechnet wird
  void takeBias(double *out) { double n = kN > 0 ? (double)kN : 1; out[0] = kaS / n / v.rk * 1000; out[1] = kbS / n / v.rk * 1000; out[2] = paS / n / 3; out[3] = pbS / n / 3; kaS = kbS = paS = pbS = 0; kN = 0; }
};
} // namespace svt
