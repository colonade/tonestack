# Ampeg SVT-3PRO: Schaltung, abgeschrieben aus den Werksunterlagen

Quellen (nicht im Repository, vom Nutzer bereitgestellt, alle als Vektor-PDF bzw. Scan):
- Vorverstärker „Preamp PCB Schematics“ 07S534-XX Rev. B (8/10/99, „SVT3PROa“, gezeichnet 3/10/99), 3 Blätter (©2007 LOUD; dieselben Blätter im Owner's Guide 07/99, Seiten 9–11).
- Bestückungsplan 07-534-02 („PWA Preamp Assembly“): C76, D7, D23, D24 gezeichnet, aber nicht bestückt.
- Endstufe „PWR. AMP SCHEMATIC“ 07S426-01 Rev. 15 (6/25/98), 3 Blätter (Endstufe, Schutz/Lüfter, Netzteil); zwei Dateien, beide Rev. 15.
- Stückliste „SVT3PROc Indented Parts List“ (7 Seiten, Druck 7/19/2006; Baugruppen 07-426-01 und 07-534-03; ohne Bauteilnummern, nur Teil, Beschreibung, Menge).
- Prüfvorgaben 07-534-03 (Vorstufe, 2006/2007), 07-426-01 (Endstufe, 29.3.1993), Prüfanleitung des Werks (.doc), Owner's Guide 07/99 (47-614-13) und 2001.

Schreibweise: „.1“ = µF, „470 pF“, „50KA“ = 50 kΩ logarithmisch („audio“), „100KL“ = linear. Gleichspannungen aus den Testpunkt-Tabellen.
Stromversorgung der Operationsverstärker (TL072/TL074): ±16 V.

## Kennlinien der Potis (Stückliste, über die Stückzahl zugeordnet)
| Teil | Stückliste | Menge | Im Plan |
|---|---|---|---|
| 70-105-22 | 1 M 15 % LOG | 3 | P2 BASS, P4 TREBLE, P6 PLATE VOLTAGE (je „1M“) |
| 70-503-22 | 50K 15 % @ 50 % AUDIO | 2 | P1 GAIN, P5 MASTER (je „50KA“) |
| 70-133-01 | 50K-30 % LINEAR | 1 | P3 MID („50KL“) |
| 70-104-21 | 100KL 20 mm Schieber mit Rastung | 10 | P7–P15 Bänder, P16 LEVEL |
| 70-103-28 | 10KA mit Zug-Schalter, 15 % @ 50 % | 1 | P17 LINE OUT LEVEL (Zug = Erde trennen) |
| 94-602-32 | PC MT TAPPED INDUCTOR | 1 | L1 800 mH (keine Werte) |

„15 % @ 50 %“ = 15 % des Widerstands bei halbem Drehweg. Die Stückzahlen der Kondensatoren im Signalweg stimmen mit Rev. B überein
(z. B. .68/250 V ×2 = C20, C23; .22 ×4 = C24, C34, C38, C75; .033 ×3 = C31, C32, C46; 470 pF ×4 = C6, C11, C28, C49).

## Vorverstärker, Blatt 1 (Röhren, Klangregelung)
Anodenspannung aller Vorstufenröhren: Knoten „C“ = TP15, 300 V (Blatt 2: J6-1 „300V“ → R22 2K 2W → C, C7 47 µ/450 V gegen Masse).
Heizung V1–V3 in Reihe an −65 V über R59 220 Ω 10 W (C25 330 µ), TP16 −30 V.

### Eingang
- J1 (Klinke) Spitze = TP1 → R3 68K → Gitterknoten g1 (V1 Pin 2). g1: R6 3.3M gegen Masse; R7 15K → −15dB-Taste S1 (Kontakte 10/11/12: IN legt R7 an Masse → 15/83 = −14,9 dB).
- Q6 J176 (Drain an g1) schaltet bei MUTE g1 an Masse; im Modell weggelassen.
- Nur für Tuner/Line Out, nicht im Signalweg: TP1 → R2 47K → IC1B (Puffer, Klemmdioden D1/D2) → R1 4.7K → „A“ (TUNER OUT);
  g1 → R4 47K → IC1A (Puffer, D3/D4) → R5 2.2K → „B“ (LINE OUT PRE).

### V1A (12AX7, Pin 1/2/3)
- Kathode R11 1.5K gegen Masse (nicht überbrückt). Anode R9 100K 1/2 W 1 % von C; 
- Anode → C2 .1/400 V → TP4. TP4: R10 1M → R8 68K gegen Masse (Abgriff zur PEAK-LED über D5), R75 220K → oberes Ende (CW) GAIN P1 50KA, unteres Ende Masse.
- Schleifer P1 → R12 22K → Gitter V1B (Pin 7).

### V1B (12AX7, Pin 6/7/8), BRIGHT
- Kathode R14 4.7K gegen Masse; Kathode → C4 .1 → Knoten kb (R15 100K gegen Masse) → BRIGHT S1 Kontakt 6.
- Anode R13 475K 1/2 W 1 % von C; TP5 140 V. Anode → C3 .1/400 V → Knoten N1.
- N1: R17 1M → R16 68K gegen Masse (PEAK über D25); C5 220 pF → R18 47K → R19 3.3M gegen Masse; Knoten R18/R19 → BRIGHT Kontakt 3.
- BRIGHT (S1, zwei Ebenen; Kontakte 4, 5, 1, 2 an Masse): aus = 4–5 und 1–2 (wirkungslos); ein = 5–6 (kb an Masse: Kathode mit .1 überbrückt)
  und 2–3 (R18/R19 an Masse: 220 pF + 47K von N1 gegen Masse).

### ULTRA LOW (S2, Kontakte 7–12)
- N1 → R21 220K → U1. N1 → C6 470 pF → U2 (R20 3.3M gegen Masse, Kontakt 9).
- U1 = Kontakt 7; U1 → R23 220K → Kontakt 10; U1 → R24 220K → U3; U1 → C8 .0047 → Kontakt 12 (R26 3.3M gegen Masse). U3 = Kontakt 8. Kontakt 11 Masse.
- Aus (7–8, 10–11): R24 überbrückt, R23 gegen Masse → Teiler 220K/220K; C6 und C8 hängen offen.
- Ein (8–9, 11–12): C6 von N1 auf U3, C8 von U1 gegen Masse, R23 offen → überbrücktes T (Bass und Höhen stehen, Mitten sinken).
- U3 → R25 220K → U4. U4: C79 100 pF gegen Masse, R27 220K gegen Masse, C9 .1 → Gitter V2A (Pin 7).

### V2A (12AX7, Pin 6/7/8), ULTRA HI
- Gitter R28 220K zum Knoten zwischen R29 1.5K und R30 4.7K (Kathode → R29 → R30 → Masse).
- Kathode → C12 .015 → R32 1.5K → Knoten H (R33 100K gegen Masse). ULTRA HI (S2 zweite Taste, Kontakte 1–6, 4/5 und 1/2 an Masse): ein legt H an Masse (beide Ebenen parallel).
- Anode R31 100K 1/2 W 1 % von C; TP6 200 V. Anode → C10 .1/400 V → Knoten T (R35 1M → R34 68K gegen Masse, PEAK über D6).

### Klangregelung (passiv)
- T → R36 220K → B1 (BASS P2 1 M log, CW-Ende). Schleifer P2 = BW. C13 .001 von B1 nach BW. Unteres Ende P2 = B2; C14 .01 von B2 nach BW; B2 → R37 22K gegen Masse.
- BW → R38 120K → W.
- T → C11 470 pF → TR (TREBLE P4 1 M log, CW-Ende). Schleifer P4 = W. C15 15 pF von TR nach W. Unteres Ende P4 = TL; C16 100 pF von W nach TL; C17 .0047 von TL gegen Masse.
- W → C18 .1 → Gitter V2B (Pin 2).

### V2B (12AX7, Pin 1/2/3), MIDRANGE, V3A/V3B
- Gitter R39 220K → K2b. Kathode = K2 → R41 330 → K2b → R42 10K → Masse. Anode R40 221K 1/2 W 1 % von C; TP7 120 V.
- Anode → C19 .022/400 V → Gitter V3A (Pin 7), R43 1M gegen Masse. V3A Kathode R45 3.3K gegen Masse; Anode R44 475K 1/2 W 1 % von C.
- V3A-Anode direkt am Gitter V3B (Pin 2, Kathodenfolger); V3B-Anode (Pin 1) an C. V3B-Kathode = TP8 (120 V).
- TP8 → R46 100K 1/2 W → K2 (Gegenkopplung über drei Stufen). TP8 → R50 100K 1/2 W → O; O → R51 22K → Masse.
- TP8 → C22 .022 → R54 470K → R55 68K gegen Masse (PEAK über D18).
- C21 .001 von K2 nach O.
- MIDRANGE: K2 → C20 .68/250 V → R47 2.7K → CW-Ende P3 50 k linear. Unteres Ende P3 = M; M → R48 220K → Masse; M → R49 1K → C23 .68/250 V → O.
  Schleifer P3 → L1 Anschluss 4. L1 (800 mH, Anzapfungen 3, 2, 1; Punkt an 1).
- FREQUENCY S3 (gemeinsamer Kontakt 1 an Masse; jeder Rückleiter über 470K gegen Masse: R76, R77, R119, R62, R78):
  Kontakt 2: C31 .033 → L1-3. Kontakt 3: C32 .033 → L1-2. Kontakt 4: C33 .15 → L1-2. Kontakt 5: C34 .22 → L1-1. Kontakt 6 (CW): L1-1 direkt.
- O → C24 .22 → TP9 (R52 1M gegen Masse) → „D“ (Blatt 2 und 3).
- PEAK-LED: die vier Abgriffe (TP4-Teiler, N1-Teiler, T-Teiler, TP8-Teiler) je über eine 1N914 auf Knoten P; P: R56 1M gegen Masse, Basis der Darlington Q5 MPSA13,
  C70 .001 zwischen Kollektor und Basis; LED D21 (rot) über R57 1.5K von +16 V an den Kollektor. Q7/Q8 (von Knoten Y auf Blatt 2, MUTE) schalten die LED über D26 ebenfalls ein.

### Prüfung der Spule (Rechnung, keine Annahme über den Plan hinaus)
Mit den Anzapfungen 100 / 300 / 800 mH ab Anschluss 4 (wie die Spule im SVT-CL) und C20 bzw. C23 (.68) in Reihe zum Schalterkondensator:
| Kontakt | Kondensator | Anzapfung | Resonanz | Herstellerangabe |
|---|---|---|---|---|
| 2 | C31 .033 | 100 mH | 2837 Hz | 3 kHz |
| 3 | C32 .033 | 300 mH | 1638 Hz | 1,6 kHz |
| 4 | C33 .15 | 300 mH | 829 Hz | 800 Hz |
| 5 | C34 .22 | 800 mH | 436 Hz | 450 Hz |
| 6 | keiner (nur .68) | 800 mH | 216 Hz | 220 Hz |
Messung an einer originalen Ampeg-Ersatzspule (Teil 320821-1 / SLM 902-62-32, Leiterplattenausführung wie 94-602-32; Bericht eines Nachbauers
„Bass guitar preamplifier in the Ampeg SVT tradition“, vom Nutzer bereitgestellt): 102 / 290 / 760 mH an den Anzapfungen, Gleichstromwiderstand 1,7 Ω gesamt,
Draht #26, Ferritringkern etwa FT-87A Material J (aus den Maßen erschlossen), Windungen 129 / 223 / 364. Kernverluste nicht gemessen.

## Vorverstärker, Blatt 2 (EQ-Umschaltung, Effektweg, MASTER, Ausgänge)
- D (TP9) → R53 68K → Q3 J112 → Summierpunkt IC2B (−, Pin 6). E (Ausgang Grafik-EQ, TP11) → Q4 J176 → derselbe Punkt; R104 10K von E gegen Masse.
  Q3 (N-Kanal) und Q4 (P-Kanal) hängen an derselben Steuerleitung (EQ-Taste/Fußschalter über IC3A); je nach Stellung leitet einer der beiden Wege.
- IC2B (+ an Masse): Rückkopplung R63 120K ∥ C47 100 pF. Ausgang → R114 2.2K → J6-9 „EFFECTS SEND“ (Endstufenplatine, FX-SEND-Buchse).
- J6-10 „EFFECTS RTN“ → R61 4.7K → IC2D (Puffer, Klemmdioden D19/D20 an ±16 V) → TP12 / C75 .22 → CW-Ende MASTER P5 50 k log (anderes Ende Masse).
- Schleifer P5 → C74 .1 → IC2C (Puffer, R71 470K gegen Masse) → TP14 → R107 2.2K → J6-7 „PREAMP OUT“ → Endstufe.
- LINE OUT (eigene Platine über J5/J8, PRE/POST-Taste S5, LEVEL P17, Übertrager 94-025-31 1:1): TP12 (vor MASTER) → R106 4.7K → J5-6; B → J5-3. Nicht gerechnet.
- PLATE VOLTAGE P6 1 M log als veränderlicher Widerstand (Schleifer am CW-Ende) von J6-11 gegen Masse → Endstufe J9-11.
- Testpunkte (Eingang 0,2 Vss Sinus, Ausgang sauber, LINE OUT auf 10, PRE/POST „out“):
  TP1–3 0,2 Vss; TP4 4,5 Vss; TP5 150 Vss / 140 V; TP6 22 Vss / 200 V; TP7 0,7 Vss / 120 V; TP8 30 Vss / 120 V; TP9 2,5 Vss; TP10 2,5 Vss;
  TP11 0,25 Vss; TP12 4,5 Vss; TP13 40 mVss; TP14 0,7 Vss; TP15 100 mVss / 300 V; TP16 100 mVss / −30 V.

## Vorverstärker, Blatt 3 (Grafik-EQ)
- D → R64 22K → C26 .1 → n1 → C27 .1 → IC2A (+, R66 150K gegen Masse; Folger); R65 33K von n1 zum Ausgang IC2A (Hochpass 2. Ordnung).
- IC2A → R67 15K → TP10 (C28 470 pF gegen Masse) → IC3C + (Pin 10). IC3C: Rückkopplung R97 15K ∥ C65 100 pF vom Ausgang an − (Pin 9).
- Schieber P7–P15 (100KL): oberes Ende = Schiene an J7-2 = IC3C + (TP10), Ende „UP“ = Schiene an J7-1 = IC3C −. Schleifer → Zweig gegen Masse:
  Schleifer → Cs → Knoten a; a → Cg → + eines TL074-Folgers (Rg gegen Masse); a → Rs zum Folgerausgang (Gyrator: L = Rg·Rs·Cg in Reihe mit Rs).

| Band | Schieber | Cs | Cg | Rg | Rs | L | Resonanz |
|---|---|---|---|---|---|---|---|
| 33 Hz | P7 | C35 1 µ NP | C36 .047 | R79 220K | R80 2.2K | 22,7 H | 33 Hz |
| 80 Hz | P8 | C38 .22 | C37 .022 | R81 180K | R82 4.7K | 18,6 H | 79 Hz |
| 150 Hz | P9 | C39 .1 | C40 .015 | R83 180K | R84 4.7K | 12,7 H | 141 Hz |
| 300 Hz | P10 | C42 .047 | C41 .0068 | R85 180K | R86 4.7K | 5,75 H | 307 Hz |
| 600 Hz | P11 | C43 .047 | C44 .0022 | R87 180K | R88 4.7K | 1,86 H | 537 Hz |
| 900 Hz | P12 | C46 .033 | C45 .001 | R89 220K | R90 4.7K | 1,03 H | 860 Hz |
| 2 kHz | P13 | C48 .0068 | C49 470 pF | R91 330K | R92 4.7K | 0,73 H | 2259 Hz |
| 5 kHz | P14 | C50 .0022 | C64 330 pF | R93 270K | R94 4.7K | 0,42 H | 5186 Hz |
| 9 kHz | P15 | C51 .0015 | C52 330 pF | R95 220K | R96 3.3K | 0,24 H | 8386 Hz |

- IC3C-Ausgang → R98 3.3K → IC3B + (R99 10K gegen Masse). IC3B: Rückkopplung R101 10K ∥ C67 330 pF; − → R100 3.3K → C66 10 µ → J7-13.
- LEVEL P16 (100KL): Schleifer an Masse (J7-12); Ende „UP“ an J7-13 (Gegenkopplungszweig IC3B), anderes Ende an J7-14.
- IC3B-Ausgang → R102 2.2K → C68 10 µ NP → n2 (R103 1K → J7-14) → C69 10 µ NP → TP11 → R105 68K → E.

## Endstufe 07S426-01 Rev. 15, Blatt 1
Keine Gegenkopplung über die Endstufe: die Röhren liefern die ganze Spannungsverstärkung, die MOSFETs arbeiten als Sourcefolger.
IC1 (TL074, C27 .047, R13 2.2M vom Ausgang) regelt nur den Gleichspannungsversatz über R12/R18 220K an den Stromquellen.

### Röhren
- J5 POWER AMP IN (Schaltkontakt: ohne Stecker PREAMP OUT) → R1 10K → Gitter V1A (12AX7 Pin 2), R2 1M gegen Masse; TP1.
- V1A: Kathode R3 820 ∥ C3 22 µ; Anode R4 100K 1/2 W 1 % von TP7 (Röhren-B+). Anode = TP2 (160 V) direkt am Gitter V1B (Pin 7).
- V1B (Kathodenfolger): Anode (Pin 6) an TP7; Kathode (Pin 8) = TP3 (160 V) → R5 150K 1/2 W 1 % gegen Masse; TP3 → Gitter V2 oben (12AU7 Pin 7).
- V2 oben: Anode (Pin 6) → R8 2.21K 1/2 W 1 % → TP7; Kathode (Pin 8) = Ausgang TP4 (165 V) = Anode V2 unten (Pin 1).
- V2 unten: Gitter (Pin 2) ← C4 .1/400 V ← Anode V2 oben; R6 1M gegen Masse. Kathode (Pin 3) → R7 1.5K → Masse.
- Röhren-B+ (TUBE GAIN): Q1 TIP-50, Kollektor an A (TP6, 310 V), Emitter = TP7 (280 V bei PLATE VOLTAGE auf 10). Basis: R9 56K 2 W von A,
  C5 47 µ/450 V gegen Masse, R81 27K 1 W → J9-11 (P6 1 M log gegen Masse auf der Vorstufe), C28 .1/400 V an J9-11 gegen Masse.

### Treiber und MOSFETs
- TP4 → C6 .68/400 V → G+ ; TP4 → C7 .68/400 V → G−.
- G+: Kollektor Q3 2N5415 (Emitter R14 2.2K an +100 V, Basis über D2 1N746 3,3 V an +100 V und R22 4.7K 2 W an +65 V) → Stromquelle etwa 1,2 mA.
- G−: Kollektor Q4 2N3440 (Emitter R19 2.2K an −100 V, Basis D3 1N746 an −100 V, R20 4.7K 2 W an −65 V).
- Vorspannung G+ ↔ G−: Q2 MPSA06 als Vbe-Vervielfacher (R10 3.3K, R11 22K, AP1 10K Trimmer). Abgleich: Übernahmeverzerrung gerade weg (10 mV Eingang, 4 Ω).
- R16 15K von G+, R17 15K von G− zum Ausgang; D4/D5 und D6/D7 (je 2× 1N4743 13 V) begrenzen Gate–Ausgang.
- Oben Q7–Q10 IRFP240 (Drain +65 V), Gate je R28–R31 47 Ω, Source je R32/R34/R36/R38 .47 Ω 5 W → Ausgang.
  Unten Q11–Q14 IRFP9240 (Drain −65 V), Gate je R40–R43 47 Ω, Source je R33/R35/R37/R39 .47 Ω 5 W → Ausgang.
- Strombegrenzung Q5 MPSA06 / Q6 MPSA56 (D28/D29, D8/D9 1N3070, C9/C10 .022, R25/R27 330, R24/R26 2.7K gegen Masse), Kurzschlussstrom ≤ 8 A.
- Ausgang → R15 4.7K 2 W gegen Masse; Relais K1 (Einschaltverzögerung, Unterspannung, Übertemperatur) → Buchsen J6/J7 und Speakon.
- Effektweg/PREAMP OUT/POWER AMP IN über J2/J3/J4/J5 auf dieser Platine; J9 14-polig zur Vorstufe.

### Testpunkte Blatt 1/2 (PLATE VOLTAGE auf 10 = J9-11 offen)
TP1 360 mV eff; TP2 23 V eff / 160 V; TP3 23 V eff / 160 V; TP4 21 V eff / 165 V; TP5 (Ausgang) 20 V eff / 0 V; TP6 310 V; TP7 280 V; TP8 300 V;
TP9 +70 V; TP10 −70 V; TP11 +16 V; TP12 −16 V; TP13 +97 V; TP14 −97 V.

## Endstufe, Blatt 3 (Netzteil)
- ±65 V (Ruhe ±70 V): Wicklung ROT–ROT mit Mittelanzapfung GRÜN an Masse, Brückengleichrichter, je Schiene C18/C19 bzw. C21/C22 5600 µ/80 V ∥ .1.
- +100 V / −100 V: Ladungspumpen an den roten Wicklungen (C16/C31 4,7 µ, D18/D19, D31/D32 1N4007, C17/C32 4,7 µ/200 V).
- ±16 V: aus ±65 V über je zwei 220 Ω 10 W in Reihe und eine Z-Diode 16 V (−16 V: R63, R21, D20 1N5353, C24 47 µ; Stückliste: 4× 220 Ω 10 W, 2× 1N5353B).
- A (TP6, 310 V): Wicklung ORANGE–ORANGE, Brücke D14–D17 1N4007, C14 47 µ/450 V; R50 2K 2 W → B+ (TP8, 300 V), C15 47 µ/450 V, R79 1M; B+ → J9-1 → Vorstufe.
- Netztrafo 94-619-40 (Export): keine Spannungen, kein Innenwiderstand angegeben.

## Herstellerwerte zum Prüfen des Modells
Vorstufe (07-534-03; GAIN und MASTER 10, Klang 5, Tasten aus, EQ aus, 20 mV 1 kHz): Verstärkung 26 ± 2 dB von J1 bis J6-7.
BASS ±12 dB bei 50 Hz; MID ±15 dB bei der gewählten Frequenz; TREBLE +14/−19 dB bei 5 kHz; BRIGHT +6 dB bei 2 kHz; ULTRA HIGH +6 dB bei 5 kHz;
ULTRA LOW +2,5 dB bei 50 Hz, −12 dB bei 560 Hz, +1,5 dB bei 5 kHz; Grafik-EQ 0 dB in Mittelstellung, LEVEL ±10 dB, Bänder ±15/±8/…/±9/±10 dB.
Eingang max. > 900 mV eff (> 5 V mit −15 dB); Ausgang > 4 V eff.
Prüfanleitung (Werk): „Gain pot (60dB @ 1 kHz)“ ohne Bezugspunkt, MIDRANGE 30 dB je Stellung, TREBLE 35 dB bei 5 kHz, BASS 12 dB bei 50 Hz, ULTRA LOW 2,5 dB bei 50 Hz.
Endstufe (07-426-01): Verstärkung 33 ± 2 dB; 8 Ω: 230 W bei 5 % (43 V) und 275 W bei 8 % (47 V); 4 Ω: 420 W bei 5 % (41 V) und 460 W bei 8 % (43 V);
−1 dB bei 15 Hz/30 kHz, −3 dB bei 5 Hz/50 kHz; Prüfanleitung: 41 V eff an 4 Ω, 43 V an 8 Ω.

## Gegenrechnung der Abschrift (ngspice, 2026-12-09)
Skripte `docs/svt3pro/spice/svt3pro_pre.py`, `svt3pro_chk.py`, `svt3pro_geq.py` (außerhalb von engine/, damit kein Plugin-Bau ausgelöst wird). Röhren als 12AX7 nach Koren (nicht das Modell des Kerns),
Operationsverstärker ideal, Potis „5“ = 15 % (log) bzw. 50 % (linear), L1 100/300/800 mH mit 1,7 Ω gesamt (gemessen, anteilig nach Windungen), Kopplung 0,999.
| Größe | gerechnet | Sollwert |
|---|---|---|
| Anoden V1B / V2A / V2B, Kathode V3B | 157 / 204 / 133 / 137 V | 140 / 200 / 120 / 120 V (TP5–TP8) |
| BASS 10 / 0 bei 50 Hz | +12,5 / −11,6 dB | ±12 dB |
| TREBLE 10 / 0 bei 5 kHz | +14,4 / −20,5 dB | +14 / −19 dB |
| BRIGHT bei 2 kHz | +7,0 dB | +6 dB |
| ULTRA HI bei 5 kHz | +6,7 dB | +6 dB |
| ULTRA LOW bei 50 / 560 / 5000 Hz | +2,5 / −11,4 / +1,7 dB | +2,5 / −12 / +1,5 dB |
| MIDRANGE 10 / 0 (alle fünf Frequenzen) | +11,1…+12,0 / −19,4…−21,3 dB | ±15 dB (Prüfanleitung: 30 dB Hub) |
| Grafik-EQ, Hub je Band | ±15,1 / ±8,5 / ±7,6 / ±7,9 / ±8,5 / ±8,9 / ±7,8 / ±8,0 / ±10,0 dB | ±15 / ±8 ×6 / ±9 / ±10 dB |
| LEVEL | +10,8 / −10,2 dB | ±10 dB |
| Grafik-EQ in Mittelstellung gegen EQ aus | −2,8 dB | 0 ± 2 dB |
| Verstärkung J1 → PREAMP OUT, 1 kHz | 31,8 dB (J1 → TP9 26,9 dB, IC2B +4,9 dB) | 26 ± 2 dB |
Befund: Bass, Treble, Bright, Ultra Hi/Lo und alle EQ-Bänder stimmen. MIDRANGE: Gesamthub 31…33 dB (Prüfanleitung 30 dB), liegt aber unsymmetrisch um die Mitte;
der Spulenwiderstand ändert daran wenig (mit geschätzten 170 Ω: +11,6 / −19,9 dB bei 220 Hz). Mit 30 % statt 50 % Widerstand in Stellung 5 wären es bei 220 Hz +14,5 / −18,7 dB; die Stückliste nennt das Poti „50K-30% LINEAR“, Bedeutung unklar.
Gesamtverstärkung 5,8 dB über dem Sollwert und EQ-Mittelstellung 0,8 dB außerhalb: mit dem Röhrenmodell des Kerns erneut prüfen.

## Rechenkern (engine/src/svt3_core.hpp; Plugin AmpFett_SVT3PRO 1.0 und Seite ampfett-svt3pro/, Stand 2026-12-09)
Vier Netze (Vorstufe bis TP9 mit dem Eingangsfilter IC2A; Grafik-EQ; Summierverstärker IC2B bis FX SEND; Endstufe ab FX RETURN), Operationsverstärker als Netzelemente (Verstärkung 10⁵), FX SEND weich begrenzt auf ±14 V (Annahme).
Röhren wie im SVT-CL (12AX7 Dempwolf-Form, 12AU7 Koren mit Messparametern). Q1 TIP-50 als Emitterfolger (Vbe 0,65 V, β 30 so, dass TP7 280 V; geschätzt).
MOSFETs quadratisch mit Triodenbereich; IRFP240/IRFP9240: Schwelle 3 V (Mitte des Datenblattbereichs 2…4 V), K aus der Datenblatt-Steilheit; Q2 als Spannungsquelle,
eingestellt auf etwa 22 mA Ruhestrom je MOSFET (Forum: 10–15 mV an 0,47 Ω nach Abgleich ≈ 21–32 mA). Schienen ±70 V hinter 1,2 Ω (geschätzt, Recherche 0,7–1,5 Ω), 11,2 mF.
Prüfprogramme `engine/tests/svt3test.cpp` (Arbeitspunkte, Klangregler, Verstärkung) und `svt3pwr.cpp` (Leistung, Klirr, TUBE GAIN).
| Größe | Kern | Soll |
|---|---|---|
| TP5 / TP6 / TP7 / TP8 Vorstufe | 139 / 198 / 109 / 116 V | 140 / 200 / 120 / 120 V |
| TP2 / TP3 / TP4 / TP7 Endstufe | 157 / 158 / 162 / 282 V | 160 / 160 / 165 / 280 V |
| J1 → PREAMP OUT, 1 kHz (GAIN, MASTER 10, Klang 5) | 29,8 dB | 26 ± 2 dB |
| Endstufe, 1 kHz | 34,0 dB | 33 ± 2 dB |
| BASS / TREBLE / BRIGHT / ULTRA HI / ULTRA LOW | +12,5/−11,6; +14,4/−20,5; +6,7; +6,6; +2,6/−11,5/+1,5 dB | ±12; +14/−19; +6; +6; +2,5/−12/+1,5 dB |
| MIDRANGE (fünf Frequenzen) | +10,9…+11,7 / −18,2…−19,8 dB | ±15 dB |
| EQ ein (Raste) gegen aus / Bänder / LEVEL | −1,7 dB / wie ngspice / +10,8/−10,2 dB | 0 ± 2 / Tabelle / ±10 dB |
| 4 Ω: Ausgang bei 5 % / 8 % Klirr | etwa 44 / 47 V eff | ≥ 41 / ≥ 43 V eff („MINIMUM“) |
| 8 Ω: Ausgang bei 5 % / 8 % Klirr | etwa 45 / 50 V eff | ≥ 43 / ≥ 47 V eff („MINIMUM“) |
| Röhren-B+ bei TUBE GAIN 0 / 5 / 10 | 99 / 228 / 282 V | Forum (defektes Gerät): 100–250 V |
### Testpunkt-Wechselspannungen und Röhrenmodell (2026-12-10, Anlass: „Vorstufe zu sauber?“)
Eingang 0,2 Vss 1 kHz, GAIN 10, Klang 5, Tasten aus, EQ aus (Bedingungen der Tabelle auf Blatt 2: „Ausgang sauberer Sinus“; Reglerstellungen dort nicht genannt, GAIN 10 passt zu TP6).
| TP | Knoten | Tabelle | Modell (Klirr) |
|---|---|---|---|
| TP4 | V1A hinter C2 | 4,5 Vss | 4,70 Vss (0,12 %) |
| TP5 | Anode V1B | 150 Vss | 17,8 Vss (0,56 %) |
| TP6 | Anode V2A | 22 Vss | 26,5 Vss (0,20 %) |
| TP7 | Anode V2B | 0,7 Vss | 0,85 Vss |
| TP8 | Kathode V3B | 30 Vss | 41,7 Vss (0,20 %) |
| TP9 | hinter C24 | 2,5 Vss („2,.5V“) | 3,49 Vss |
| TP12 | vor MASTER | 4,5 Vss | 6,2 Vss (TP9 × R63/R53) |
Verhältnisse: TP4/Eingang +0,4 dB, TP6/TP4 +1,2 dB, TP7/TP6 +0,1 dB, TP8/TP7 +1,1 dB, TP9/TP8 0,0 dB, TP12/TP9 = Tabelle. Die Röhrenstufen liegen je etwa 1 dB über der Tabelle,
die Abschnitte ohne Röhre (Klangregler, Teiler, IC2B) stimmen; zusammen bis TP9 +2,9 dB, passend zu 29,8 statt 26 ± 2 dB (07-534-03). TP5 = 150 Vss widerspricht TP6
(zwischen N1 und V2A liegt das ULTRA-LOW-Netz mit −16 dB) und dem sauberen Sinus (V1B begrenzt im Modell ab etwa 140 Vss, bei 150 Vss 22 % Klirr); gemeint sind wohl 15 Vss
(Modell 17,8, also +1,5 dB wie die übrigen Röhrenstufen). Mit MID POT „30 %“ sinkt TP9 auf 2,73 Vss, TP8/TP9 wird dann aber 14,3 statt 12 (Tabelle) – die Tabelle spricht für linear.
12AX7 (Dempwolf, alle Kerne gleich) gegen das Amperex-Datenblatt (engine/tests/ecc83ds.cpp, 15 Arbeitspunkte): Strom +0…+8 %, Verstärkung −10…+4 %, Klirr bei Eo im Mittel +17 %.
Das Modell ist also weder zu verstärkungsstark noch zu sauber; die Werksröhren waren etwa 1 dB je Stufe schwächer (Streuung, Herstellerwahl). Nicht geändert.
Klirr je Stufe über dem Eingangspegel (GAIN 10, Klang 5, 1 kHz, Spitze): 0,1 V: TP9 0,2 %; 0,2 V: V1B 1,2 %, TP9 0,45 %; 0,4 V: V1B 2,7 %, TP9 1,4 %; 0,7 V: V1B 7,5 %, TP9 18 %;
1 V: V1B 15 %, TP9 26 %. Die PEAK-LED (Schwelle geschätzt 1,45 V am Abgriff) leuchtet ab etwa 57 mV, also deutlich bevor die Vorstufe verzerrt (wie in der Bedienungsanleitung beschrieben).

Offen: MIDRANGE unsymmetrisch (wie in ngspice; Poti „30 % linear“ ungeklärt), Gesamtverstärkung 1,8 dB über der Toleranz, Kernverluste L1 (Recherche: Güte etwa 110–220,
vernachlässigbar gegen die Widerstände im Mittenkreis). Der Grafik-EQ wird nur bei gedrückter Taste gerechnet (eigenes Netz).
Recherche zu den fehlenden Angaben: `docs/svt3pro/RECHERCHE_Bauteildaten.md`.

## Abweichungen und Offenes
- Stückliste 2006 (07-426-01) enthält Teile, die im Plan Rev. 15 der Endstufe nicht vorkommen oder anders heißen (TIP-31C/TIP-32C, LM35DZ, 1N4754 39 V,
  1N5819, 47,5 Ω 1 % ×2, Lüfter 24 V Gleichstrom). Betrifft Lüfter und Schutzschaltung (Blatt 2), nicht den Signalweg; nicht weiter geprüft.
- Spule L1: Kernverluste (Güte) unbekannt. Netztrafo: Innenwiderstand (aus den Leistungsangaben eichen). Mitten-Poti 70-133-01: Kennlinie unbekannt.
- Die Frequenzgang-Kurven („SEE SWEEP“) der Prüfvorgaben fehlen.
