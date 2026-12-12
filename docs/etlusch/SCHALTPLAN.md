# Etlusch: Schaltung (Vorlage: Jürgen Haible, „JH. Krautrock Phaser“, Nachbau des Schulte Compact Phasing A)

Das Original (Gert Schulte Audio Elektronik, Berlin, frühe 1970er, „Compact Phasing A“) liegt nicht als lesbarer Plan vor; der einst verlinkte Scan
(tasteundtechnik.de) ist nicht mehr erreichbar. Vorlage ist deshalb Haibles Schaltplan (jh_krautrock_phaser_sch.pdf, 2008) mit Bestückungsplan.
Haible übernimmt laut eigener Seite vom Original: Lampen-/LDR-Ansteuerung, große Glühlampe als Anzeige, Topologie „8 Stages of Phasing, 2 Stages of
Feedback. Negative, lowpass-filtered feedback“, 741er, den OSC.-PERIOD-Regler mit der schnellsten Rate am Linksanschlag, Lampen 7 V / 100 mA.
Geändert bzw. ergänzt hat er: Koppelkondensatoren, Hard-Bypass mit Relais, Potis 50k lin/log, Schalter LFO/Manuell, TRS-Buchsen für Rate und Tiefe,
±15 V statt ±16 V, stärkere Lampentreiber. Diese Abschrift beschreibt Haibles Schaltung; Teile, die nur bei ihm vorkommen, sind markiert.

Platzhalter im Plan: Cx (Allpass-Kondensatoren; auf einem bestückten Board 22n), {r_ldr} (Fotowiderstände, Typ nicht angegeben),
{reso} R60 470k Trimmer, {LOWLIM} R18 10k Trimmer, {Range} R21 1k Trimmer (auf dem bestückten Board 470).

## LFO (U5A, U3, U4; Versorgung 0 … +15 V, Mitte über U5A)
- U5A (MC1458) Folger an R13 9,1k / R12 10k von +15 V: Bezugsspannung Vref = 7,85 V.
- U3 (741, V− an 0 V) Schmitt-Trigger: (−) an Vref; (+) über R7 22k vom eigenen Ausgang und über R10 13k vom Integratorausgang V.
  Umschalten bei V − Vref = −(13/22)·(U3 − Vref): Dreieck etwa ±3,5 V um Vref (unsymmetrisch nach dem Ausgangshub des 741 an 0/+15 V).
- U3 → R8 5,1k → C7 220n nach Masse → R9 4,7k → Knoten A, R24 110 Ω nach Vref → R25 OSC. PERIOD (50k log, als veränderlicher Widerstand) →
  Integrator U4 (−). Mit R25 = 0 fließt fast der ganze Strom aus R8/R9 in den Integrator (schnellste Rate), mit R25 = 50k nur der durch R24
  geteilte Anteil (etwa 1/90): gerechnet 39 Hz am Linksanschlag, 0,62 Hz in der Mitte, 0,094 Hz rechts (Plan: „max LFO rate on ccw end“).
  Formel (etlusch::lfoHz, gegen den Kern bis 0,04 %): Periode = C8·ΔV·(1/I_hoch + 1/I_tief) + τ7·(U3 hoch − U3 tief)·(1/(U3 hoch − Vref) + 1/(Vref − U3 tief)),
  ΔV = (13/22)·(U3 hoch − U3 tief), I = (U3 − Vref)/(R8 + R9 + R24∥R25) · R24/(R24 + R25), τ7 = C7·(R8 ∥ (R9 + R24∥R25)).
- U4 (741): (+) an Vref, (−) mit R11 10k an Vref, C8 1 µ Rückkopplung. Ausgang V = Dreieck.
- RATE (Haible): TRS-Buchse, Ring R15 10k vom U3-Ausgang, Spitze R16 10k an U4 (−), Hülse Vref; ohne Stecker offen (nicht nachgebildet).
- MANUAL (Haible): Schalter legt R14 1k (an U4 −) und R28 3,6k (am Teiler P) an Masse: U4 läuft in die Begrenzung (V ≈ +13,5 V),
  PHASING/AMPLITUDE stellt die Lampe dann von Hand ein.

## Tiefe und Lampentreiber
- PHASING / AMPLITUDE R26 50k lin zwischen V (oben) und Knoten P (unten); Schleifer W mit R27 4,7k an P.
  P: R30 10k von +15 V, R29 9,1k nach Masse (LFO-Betrieb: P = 7,15 V); im Manuell-Betrieb zusätzlich R28 3,6k nach Masse (P = 3,08 V).
- AMOUNT (Haible): TRS-Buchse mit Schaltkontakt; ohne Stecker W → R20 1k → R17 10k → Basis Q1. Hülse an U5B.
- U5B (MC1458) Folger an LOWLIM R19 22k / R18 10k-Trimmer von +15 V (0 … 4,7 V); D12 1N4148 von U5B zur Basis Q1: Mindestspannung
  (Vorheizen der Lampen).
- Q1 BC550C Emitterfolger (Kollektor R22 220 an +15 V) → D7, D13 (1N4148, überbrückt von R21 {Range} 1k) → D8 → Basis Q4 BD239C
  (Kollektor +15 V), Emitter → LA1 und LA2 (je 7 V / 100 mA) in Reihe nach Masse. Lampenspannung ≈ W − 5 Durchlassspannungen (R21 verkleinert das).
- Q2 BC560C / Q3 BD239C mit D9–D11, R31 120/4 W, R23 2,4k, R32 1,8k: Treiber der großen Anzeigelampe (LAMP an −15 V); für den Klang ohne Bedeutung.

## Signalweg (je Stufe LM741 an ±15 V)
- Eingang: R50 1M nach Masse, C17 220n, R49 4,7k, R48 180k ∥ C16 33p nach Masse an U6 (+) (Hochpass 3,9 Hz).
- U6 Eingangsverstärker: (−) über R61 3,9k + C19/C20 (2 × 4,7 µ in Reihe) nach Masse, über R60 {reso} 470k-Trimmer und über das
  FEEDBACK-Poti R66 50k (Enden) zum Ausgang M (hinter R53 47 Ω). Verstärkung 1 + (R60 ∥ 50k)/3,9k.
- Rückkopplung: Ausgang der zweiten Allpass-Stufe (U9) → R63 18k → Knoten J (C21 680p nach Masse) → R62 18k → Schleifer von R66.
  Schleifer am (−)-Ende: Rückführung (R60 ∥ 50k)/18k (gegenphasig, tiefpassgefiltert); bei der Allpass-Frequenz drehen zwei Stufen um 180°,
  dort wird daraus eine Resonanz. R60 begrenzt die Schleifenverstärkung (Selbstschwingung ab 1). Random-Source-Fassung: Abgriff wählbar nach 2, 4, 6 Stufen.
- Acht Allpässe U8–U15: Eingang x → Cx → (+), {r_ldr} von (+) nach Masse; (−) über 15k von x und 15k vom Ausgang.
  y/x = (s·R·C − 1)/(s·R·C + 1), Allpass-Frequenz 1/(2π·R_LDR·Cx). LDRs R67–R74 der Reihe nach in U8–U15.
  Lampe LA2 beleuchtet R67, R68, R73, R74, LA1 R69–R72 (Lage im Bestückungsplan).
- Trocken: M → C22/C29 (2 × 47 µ in Reihe) → Knoten D.
- Nass: U15 → C25/C26 (2 × 10 µ) → Knoten N, R51 100k nach Masse.
- MODULATION R65 50k lin zwischen D und N, Schleifer → U7 (+) (R55 1M nach Masse), U7 741-Folger (R57 10k, R56 47 Ω) → C23/C24 → R59 22k / R58 2,4k
  → Ausgang L. Ausgang R: D → R64 22k / R54 2,4k. Beide Teiler −20,2 dB. Mit MODULATION in der Mitte entsteht Phasing (L), am Anschlag nass
  Vibrato; R führt das trockene Signal (laut Beschreibungen des Originals: „ein Kanal Vibrato, der andere trocken“).
- Bypass (Haible): Relais legt beide Ausgänge an den Eingang.

## Was im Plan nicht steht (Schätzungen im Modell)
- Fotowiderstände: Typ, Hell-/Dunkelwiderstand, Kennlinie, Zeitverhalten.
- Lampen: Wärmezeitkonstante, Kalt-/Warmwiderstand, Lichtausbeute über der Spannung.
- Trimmerstellungen R60 (reso), R18 (LOWLIM), R21 (Range).
- Streuung der LDRs und der beiden Lampen.

## Modell (engine/src/etlusch_core.hpp) und Prüfung (engine/tests/etluschtest.cpp)
- Steuerteil: LFO je Abtastwert der Grundrate (C7 exakt, Integrator, Schmitt-Trigger), Tiefennetz als Knotengleichungen; Treiber, Lampen und
  Fotowiderstände in Blöcken von etwa 6 kHz (Lampen ≥ 50 ms träge), Fotowiderstände gleiten im Block logarithmisch.
- Treiber: Durchlassspannungen nach Shockley (Q1, D7 + D13 ∥ RANGE mit Newton, D8, Q4), Lampenstrom aus den Wolframwiderständen.
- Lampen: Wärmekapazität so, dass die Zeitkonstante bei fester Spannung am Nennpunkt der Schätzung entspricht (geprüft 50,1 ms);
  Strahlung ∝ T⁴ (90 %) und Leitung (10 %), Widerstand ∝ T^1,2, Licht ∝ T^8,8.
- Signalweg mit 2× oder 4× Überabtastung (Kaiser-FIR, 64 Abtastwerte Laufzeit wie FakeEi): Eingangshochpass, U6-Netz (M, Schleifer, J) als lineares
  3×3-System je Abtastwert mit den Stufen 1 und 2 als affiner Funktion von M (Schleife ohne Verzögerung exakt), Allpässe trapezförmig mit zeitveränderlichem
  Fotowiderstand, 741 weich begrenzt (±13 V); Ausgangsnetz (C22/C29, C25/C26, R51, R65, R55, U7, C23/C24, Teiler) mit der Grundrate.
- Ausgänge (ab 1.1, Rückmeldung eines Nutzers: das Ausgangssignal war mono): echtes Stereo (Grundstellung) mit zwei Signalwegen (U6 bis U7 und Teiler je
  Kanal), gesteuert von demselben LFO, denselben Lampen und Fotowiderständen – wie zwei Geräte an einem Steuerteil; bei gleichem Eingang links und rechts
  bitgleich zu einem Eingang, nur links am Eingang lässt rechts still (unter −300 dBFS). Dazu wie in 1.0 ein Eingang (L+R)/2 mit der Mischung an beiden
  Ausgängen oder wie am Gerät (L Mischung, R trocken), unverändert bitgleich. Umschalten im Lauf blendet über 10 ms (der rechte Signalweg startet aus der Ruhe
  und wird erst nach der Laufzeit eingeblendet); ohne echtes Stereo ruht er. Rechenzeit etwa das 1,7-Fache.
- Prüfung: Kleinsignalformel gegen ein Knotennetz aller Bauteile des Signalwegs 0,001 dB; Zeitbereich gegen die Formel 0,08 dB; LFO gegen die Formel 0,04 %;
  Tiefennetz exakt; Lampe 100,0 mA bei 7 V; Selbstoszillation bei R60 > 128,6 kΩ (FEEDBACK 10), begrenzt; Latenz 64; Umschalten 2×/4× ohne Sprung;
  NaN/Inf, +26 dBFS; echtes Stereo (gleicher Eingang bitgleich, Kanäle getrennt, Umschalten ohne Sprung); WebAssembly bitgleich zu C++ (tests/etluschwasm.js).
