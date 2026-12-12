# Akai MFC42 Analog Filter Module: Schaltung, abgeschrieben aus den Werksunterlagen

Quellen (nicht im Repository, vom Nutzer bereitgestellt, beide Scans ohne Textebene):
- „MFC42 PC (#) FILTER SCHEMATIC DIAGRAM“, „PC (#) OPERATION SCHEMATIC DIAGRAM“ und „MF42 BLOCK DIAGRAM“ (3 Seiten; Seite 1 mit etwa 1084 dpi,
  Seiten 2–3 mit etwa 540 dpi). Seite 1 enthält PC FILTER BLK, PC JACK BLK, PC PHASER BLK (mit Netzteil) und PC POWER SW BLK.
- „Service Manual“ MFC42 (13 Seiten, Stand 011010): Daten, Zerlegung, Lage der Platinen, Speicherlöschen und Testmodus, Stückliste,
  IC-Anschlussbilder. Die Stückliste führt ICs, Transistoren, Dioden, Potis, Schalter und Buchsen, aber **keine Widerstände und Kondensatoren**;
  deren Werte stehen nur im Schaltplan.

Lesbarkeit: Der Plan ist unscharf gedruckt. Werte sind lesbar, wenn man die vier gleichen Filterzellen gegeneinander hält; unsichere Lesungen
sind mit „(?)“ markiert. 30K und 33K sind im Scan nicht zu unterscheiden.

Schreibweise wie im Plan: „560P“ = 560 pF, „0.01“ = µF. Alle Widerstände 1/6 W, Kondensatoren in µF, sofern nicht anders angegeben (Fußnote Seite 1).

## Stromversorgung (Seite 1, PC PHASER BLK)
- Trafo, Gleichrichter 1N4002 (D15–D22), Siebung je 1000 µ/25 V.
- IC100 NJM7805 (+5 V, Digitalteil, DAC), IC101 NJM7809 (+9 V), IC102 NJM7909 (−9 V).
- Der Analogteil (Operationsverstärker NJM4558/NJM2082, SSM2164, NJM13700) läuft an **±9 V**. Das passt zu „max. +16 dBm“ an den Ausgängen
  (6,9 V Spitze).

## Halbleiter laut Stückliste (Auszug, Funktion aus Plan und Blockschaltbild)
| Teil | Typ | Aufgabe |
|---|---|---|
| IC31, IC32, IC33 | SSM2164S (je 4 VCAs) | Filter: je Zelle 2 VCAs als Integrator-Steilheit, 1 VCA für die Resonanz |
| IC34, IC35 | SSM2164S | Pegel (LEVEL CON1–4), PAN, Distortion (IC35 mit IC19) |
| IC9, IC10, IC3, IC4 | NJM4558 | Summierer der Filterzellen |
| IC11, IC12, IC5, IC6 | NJM2082 (JFET-Eingang) | Integratoren der Filterzellen |
| IC36–IC39 | NJM13700 | Phaser (je Kanal 4 Allpass-Stufen) |
| IC40 | DAC7513 (12 Bit) | Steuerspannungen |
| IC41, IC42 | BU4051 | Verteilen der DAC-Spannung auf die Halteglieder |
| IC24–IC28 | NJM4558 | Halteglieder (0,1 µF) und DAC-Puffer |
| IC43–IC45 | BU4094 | Schieberegister für die Schalter (Filtertyp, Polzahl, Effekte an/aus) |
| IC46–IC48, IC51, IC52 | BU4053 | Umschalten Polzahl/Kanal, Effekte an/aus |
| IC49, IC50 | BU4052 | Filtertyp je Zelle (LP/HP/BP/Notch) |
| IC4 (Bedienplatine) | HD6433642 | CPU (Maskenprogramm, nicht verfügbar), liest Regler über BU4051 (IC7, IC8) und eigenen A/D-Wandler |

## Steuerspannungen (Seite 1, rechts)
- IC40 DAC7513 an +5 V; Ausgang über R257 10k / R258 10k halbiert, Puffer IC28B NJM4558: **0 … etwa 2,5 V** (bei VDD = 5 V).
- IC41/IC42 BU4051 verteilen auf Halteglieder: je 0,1 µF (C211, C212, … ) am +-Eingang eines NJM4558-Folgers.
  Ausgänge: VCF CUTOFF1–4, VCF RESO1–4, LEVEL CON1–4, LEV/DIS, PHASER LFO (Blockschaltbild Seite 3).
- Die Halteglied-Ausgänge gehen ohne Widerstand auf die Steuereingänge der SSM2164 (gesehen für VCF CUTOFF1 und RESO1).
- SSM2164: −33 mV/dB, Steigung temperaturabhängig −3300 ppm/°C (Datenblatt). 0 … 2,5 V entspricht 0 … −76 dB.
  Deshalb das Auto-Tuning der Firmware: Ein Komparator (IC13A, „CAL“) meldet der CPU die Frequenz der schwingenden Filter.

## Filterzelle (VCF1, Seite 1 oben; VCF2–VCF4 gleich)
Zustandsvariablen-Filter mit zwei Summierern. Verbindungen in VCF1 einzeln verfolgt:

| Bauteil | Wert | Verbindung |
|---|---|---|
| R246 | 47K | Zelleneingang → IC9A (−) |
| IC9A | NJM4558 (1/2) | (+) an Masse; Rückkopplung R248 47K; an (−) außerdem der Ausgangsstrom des Resonanz-VCA IC31D (Pin 13) |
| R249 | 47K | IC9A-Ausgang → IC9B (−) |
| R251 | 47K | Tiefpass (IC11B-Ausgang) → IC9B (−) |
| IC9B | NJM4558 (2/2) | (+) an Masse; Rückkopplung R252 47K; Ausgang = Hochpass |
| R322 | 30K (?) | Hochpass → IC31A Pin 2 (Eingang VCA1) |
| R298 + C244 | 470 + 560P in Reihe | IC31A Pin 2 → Masse (Stabilisierung, Datenblatt: 500 Ω + 560 pF) |
| IC31A | SSM2164 (1/4) | Steuereingang Pin 3 = VCF CUTOFF1, dort C205 0.01 gegen Masse; Ausgang Pin 4 → IC11A (−) |
| IC11A | NJM2082 (1/2) | Integrator, C271 180p (−) → Ausgang; (+) an Masse; Ausgang = Bandpass |
| R324 | 30K (?) | Bandpass → IC31B Pin 7 |
| R301 + C246 | 470 + 560P | IC31B Pin 7 → Masse |
| IC31B | SSM2164 (2/4) | Steuereingang Pin 6 = VCF CUTOFF1; Ausgang Pin 5 → IC11B (−) |
| IC11B | NJM2082 (2/2) | Integrator, C272 180p; Ausgang = Tiefpass (→ R251 und IC49) |
| R318 | 30K (?) | Bandpass → IC31D Pin 15 |
| R297 + C242 | 470 + 560P | IC31D Pin 15 → Masse |
| IC31D | SSM2164 (4/4) | Steuereingang Pin 14 = VCF RESO1; Ausgang Pin 13 → IC9A (−) |
| C303 | 0.01 (?) | vermutlich Abblockkondensator an IC31 (Lage wie C206 in VCF2) |

Gegenprüfung VCF2–VCF4 (Werte gleich, Bezeichner wie gelesen):
- VCF2: IC10A/B, R247, R266 (?), R250, R275, R270 je 47K; IC32A mit R323 30K (?), R299 470, C248 560P, C204 0.01; IC12A C273 180p; IC32B mit R325 30K (?),
  R302 470, C247 560P; IC12B C277 180p; Resonanz IC31C mit R319 30K (?), R300 470, C245 560P; C260/C261 33 µ/50 V Abblockung.
- VCF3: IC3A/B, R269, R267, R268, R273, R274 je 47K; IC32C mit R334 30K (?), R307 470, C252 560P; IC5A C274 180p; IC32D mit R333 30K (?), R310 470, C255 560P;
  IC5B C278 180p; Resonanz IC33B mit R320 30K (?), C251 560P.
- VCF4: IC4A/B, R264, R265, R269 (?), R272, R271 je 47K; IC33A mit R332 30K (?), R308 (?) 470, C25? 560P; IC6A C275 180p; zweiter VCA (IC33D) mit R3?4 30K (?),
  R311 470, C256 560P; IC6B C279 180p; Resonanz IC33C mit R321 30K, R309 470, C254 560P.
- Das Blockschaltbild nennt VCF1 = IC9, IC31, IC11; VCF2 = IC10, IC32, IC12; VCF3 = IC3, IC32, IC5; VCF4 = IC4, IC33, IC6.

### Übertragungsfunktion (aus den Werten oben)
VCA-Verstärkung g (linear, 1 bei 0 V Steuerspannung), Integrator ω = g / (R·C) mit R = 30 kΩ, C = 180 pF:
- f0 = g · 29,5 kHz (g = 1); bei 2,5 V Steuerspannung (−76 dB) 4,8 Hz. Die Firmware nutzt einen Teil davon (zu messen).
- Hochpass H = s² / (s² + (47/30)·gQ·ω·s + ω²) · Eingang, Bandpass = Hochpass · ω/s (Vorzeichen offen), Tiefpass = Hochpass · ω²/s².
- Güte Q = 1 / ((47/30)·gQ): gQ = 1 (0 V an RESO) ergibt Q = 0,64; RESO-Spannung höher → gQ kleiner → Q größer, bis zur Selbstoszillation.
  Die Amplitude der Schwingung begrenzen dann die Operationsverstärker (±9 V) bzw. der Eingangsstrom der SSM2164.
- Notch = Hochpass + Tiefpass. Das ist genau der Ausgang von IC9A (mit umgekehrtem Vorzeichen): IC9B bildet Hochpass = −(IC9A + Tiefpass).
- Das Vorzeichen der SSM2164 (Strom hinein/heraus) ändert an Stabilität und Beträgen nichts.

Nicht verfolgt (für das Modell nicht nötig): welcher Eingang von IC49/IC50 (BU4052) welchen der vier Ausgänge bekommt; die Firmware wählt per
Schieberegister. Die MIDI-Werte von CC 78/79 (LP = 0, Notch = 1, HP = 2, BP = 3) passen zu einer direkten Adresse, belegt ist das nicht.

## Signalweg (Blockschaltbild Seite 3)
- MONO IN → IC3A → VR2 INPUT → IC11A → über IC51 an VCF1; für 4 Pole weiter an VCF2, für 8 Pole durch alle vier Zellen (IC47, IC51, IC52).
  (IC-Nummern im Eingangsteil sind die der Bedienplatine.)
- STEREO L/R (Klinke oder Cinch, LINE/PHONO mit IC1A/IC1B) → IC2A/B → VR1 INPUT → IC10A/B → über IC51/IC52 an VCF3 (L) und VCF4 (R).
  Wie 4 Pole stereo und 8 Pole mono die Zellen umschalten (IC47, IC48, IC51, IC52), ist noch nicht verfolgt; laut Handbuch sperren sich die Kanäle dabei gegenseitig.
- Je Zelle Filtertyp über IC49/IC50 (BU4052), danach Pegel-VCAs (IC34A, IC35A, IC35B; LEVEL CON1–4), PAN (IC34B/C, nur Mono), Summen IC14A/B.
- Phaser je Kanal (IC16, IC36/IC38, IC18 bzw. IC17, IC37/IC39), an/aus über IC48/IC46; LFO als Steuerspannung „PHASER LFO“ von der CPU.
- Distortion je Kanal mit SSM2164 (IC19, IC35, Steuerspannung LEV/DIS), an/aus über IC46.
- Ausgang IC20A/B → EQ (Bedienplatine IC1A/B, VR3/VR4 HIGH/LOW, Doppelpotis 10 kΩ linear) → VR5 MAIN VOLUME → IC2A/B → OUTPUT;
  Kopfhörer VR6 → IC5A/B (NJM4556). MUTE-Relais vor dem EQ.

## Rein analoge Regler (Service Manual, Testmodus 2-2)
INPUT VOL, MAIN VOL, EQ LOW/HIGH und PHONES LEVEL wirken direkt im Signalweg und werden von der CPU nicht gelesen. Alle anderen Regler liest
die CPU (Anzeige 000–127 im Testmodus) und setzt sie über DAC und Schalter um.
Die Anzeige 000–127 sagt nichts über die innere Auflösung: Laut einem Besitzer des Originals läuft CUTOFF beim Drehen glatt durch (auch selbstschwingend),
ohne Tonhöhensprünge. Bis 1.3 rundete der Nachbau alle Firmware-Regler auf ganze Werte 0 … 127; bei CUTOFF (20 Hz … 20 kHz über 127 Schritte) waren das
Sprünge von 94 Cent, in einer Aufnahme des Besitzers als Treppe gemessen (2058 → 1951 → 1846 … Hz, Verhältnis 1,0559 je Stufe). Ab 1.4 sind die Regler stufenlos;
gestuft ist nur noch der 12-Bit-DAC: 2,5 V / 4096 = 0,61 mV = 0,0185 dB am SSM2164, bei CUTOFF 3,7 Cent je Stufe, etwa 3200 Stufen über den Bereich.

## Ein-/Ausgangspegel laut Testmodus 2-3 (Filter überbrückt, INPUT und MAIN VOL voll, EQ Mitte)
| Eingang | Eingangspegel | Ausgang |
|---|---|---|
| L/MONO-Klinke (Stereo) | 1 kHz −16 dBs | −3,0 dBs ± 2 |
| MONO-Klinke | 1 kHz −16 dBs | −10,0 dBs ± 2 |
| Cinch LINE | 1 kHz −16 dBs | −3,0 dBs ± 2 |
| Cinch PHONO | 1 kHz −50 dBs | −3,0 dBs ± 2 |
(0 dBs = 0,775 V)

## Pegel, PAN und Summen (Seite 1)
- Mono: R326 30K (?) → IC34A (Steuerung LEVCON1) → IC13B als Strom-Spannungs-Wandler (R327 30K ∥ C282 47P).
- Danach R328 30K → IC34B (LEVCON2) → IC14A, Summierer links (R330 30K ∥ C283 47P); R329 30K → IC34C (LEVCON3) → IC14B, Summierer rechts.
  LEVCON2/3 sind die beiden Seiten von PAN; LEVCON1 ist LEVEL.
- Stereo: IC35A/B (beide LEVCON4) → IC14A/B.
- Vorzeichen: Mono zweimal invertiert (IC13B, IC14), Stereo einmal (IC14). Jede Stufe aus SSM2164 und Strom-Spannungs-Wandler invertiert (SSI2164-Datenblatt).
- Modell: LEVEL Verstärkung = Weg² (geschätzt); PAN gleiche Leistung (cos/sin), 64 = Mitte; über den 12-Bit-DAC und −33 mV/dB.

## Phaser (Seite 1 oben, je Kanal; ab 2026-12-11 am Scan nachgezogen, vorher falsch abgeschrieben)
Ecken von Leitungen sind im Scan eindeutig; Kreuzungen sind nicht von Verbindungspunkten zu unterscheiden und wurden elektrisch entschieden
(eine Verbindung würde Eingang und Ausgang einer Stufe kurzschließen). Bauteilnummern mit „?“ sind verwaschen.
- Eingang: Ausgang IC14A → über W11 an C170 und IC16A (+); derselbe Knoten an IC48 (BU4053) Pin 5 „0Z“.
- IC16A Summierer: (+) über C170 10 µ vom Blockeingang, R362 100K nach Masse; (−) über R470 47K vom Ausgang IC16B; Rückkopplung „R395“(?) 22K ∥ C193 47P.
  X1 = (1 + 22/47)·Eingang − (22/47)·U16B = 1,468·Eingang − 0,468·U16B.
- IC16B invertierender Hochpass: C297 0,033 µF und R389 22K in Reihe, Rückkopplung 22K ∥ C191 47P, 219 Hz. Sein Eingang kommt vom Emitter von TR7,
  also vom Phaser-Ausgang: eine feste Mitkopplung über die Allpasskette, Schleifenverstärkung höchstens 0,468.
- IC16A → C172 10 µ → Knoten N1 (R398 100K nach Masse): Eingang der Allpasskette und Abgriff des Trockenwegs.
- Vier Allpässe mit LM13700 (IC36–IC39): Eingang X → R412 27K → (−)-Eingang des OTA; R343 1K vom (−)- zum (+)-Eingang, (+) an Masse; R414 27K vom Ausgang Y
  (Darlington-Puffer) zurück, also V− = (X + Y)/29. C299 3300 pF zwischen X und dem OTA-Ausgang; Puffer mit 10K Last.
  Kleinsignal: Y/X = (sC − gm·k)/(sC + gm·k) mit k = 1/29; Allpass-Frequenz f = gm·k/(2πC), gm = Iabc/(2 VT).
- Nassweg: Puffer der vierten Stufe → C174 10 µ → TR7 2SC3330 Emitterfolger (Basisteiler 100K/100K, Emitter R410 4,7K) → C176 10 µ → 47K (gelesen „R430“?).
- Mischung IC18A: trocken (N1) über 27K (gelesen „R429“?), nass über 47K, Rückkopplung 18K ∥ C195 47P → Ausgang −(0,667 · X1 + 0,383 · nass).
  Mit der Mitkopplung: Kerben bei 0,414 und 2,414 × Allpass-Frequenz (etwa −9,5 und −10,9 dB), breites Band etwa +9 dB über dem Eingang.
- PHASER an/aus: IC48 BU4053 Teil Z wählt zwischen Blockeingang (0Z, aus) und IC18A-Ausgang (1Z, an, über W11); Z-COM → R351 → Distortion.
  Der Phaser läuft immer mit; beim Einschalten springt der Pegel im breiten Band um etwa +9 dB, die Polarität kehrt sich um. Steuerung von der CPU („IC48 C“).
- Steuerstrom: nicht über W11, sondern auf der Phaser-Platine: IC42 BU4051 (X6) → Halteglied 0,1 µ → IC21B (R293 10K ∥ 0,01 µ, R401 4,7K; etwa ×3,13, Tiefpass 1,6 kHz)
  → IC21A (R292 10K, Rückkopplung R336 „1,2K oder 12K“, (+) an Teiler R256 47K / 10K) → R391 22K → gemeinsame Leitung mit C178 10 µ und C301 0,1 µ
  → Iabc-Eingänge aller acht OTAs ohne eigene Vorwiderstände. Mit R336 = 12K grob 340 Hz … 2 kHz Allpass-Frequenz (geschätzt, im Modell übernommen).
- Rechter Kanal (untere Zeile, IC17, IC37, IC39, IC18B) gleich aufgebaut: R439 27K, R431 47K, R396 18K, C196 47p.
- Nachgeprüft in Originalauflösung (Seite 1, 1084 ppi; 2026-12-12, Anlass: Verzerrung mit Phaser): R412/R414 27K, R343 1K, C299 3300P; Pin 2 bzw. 15
  (Vorstrom der Linearisierungsdioden) ist nur ein offener Stummel, die Dioden sind also nicht in Betrieb; der (+)-Eingang geht über die untere Leitung an Masse
  (die Leitung von X zu C299 kreuzt ohne Punkt). R470 geht an (−) von IC16A und kreuzt die Leitung C170/R362 ohne Punkt. R336 bleibt unklar („1.2K“ oder „12K“).
- Folge: Oberhalb der Allpass-Frequenz sieht ein OTA etwa X/14,5. tanh wird ab etwa 0,3 V an X merklich nichtlinear (1 kHz, Allpass 340 Hz: 1 V → 3 %,
  2 V → 7 %, 4 V → bis 21 % Klirr). Am ganzen Gerät (LEVEL +16 dBu, Filter aus, Sinus) 1 % Klirr je nach Frequenz ab etwa −26 bis −20 dBFS. Die Rechnung
  stimmt mit einer bis zur Konvergenz iterierten Schleife auf −52 … −93 dB überein (kein Rechenfehler). Laut einem Besitzer verzerrt das Original nur
  manchmal im unteren Mittenbereich um 200 Hz; ob der Pegel an X im Gerät niedriger ist oder R336 die Allpass-Frequenzen höher legt, klärt erst eine
  Messung (MESSPLAN.md, Punkt 12).
- Anzeige (ab 1.5): eigene Zeile für die Phaser-OTAs, 100 % = Ausgangsstrom gleich dem Steuerstrom (ganz übersteuert); etwa 60 % entsprechen rund 1 % Klirr.

## Distortion (Seite 1 oben rechts, je Kanal)
- IC19A NJM4558: R351 4,7K Eingang (vom Phaser-Umschalter IC48 Z-COM), Rückkopplung „R342“ ∥ 47P: der Widerstand liest sich in beiden Kanälen „10?K“ (100K am
  wahrscheinlichsten, 150K oder 180K nicht auszuschließen), der Kondensator ist sicher 47P, seine Nummer „C29?“ unlesbar (nicht C297) → Verstärkung etwa −21,3.
  Bezeichner doppelt im Plan gelesen: R342 auch an TR4, C279 auch als 180p in VCF4 – Lesefehler in einer der Stellen.
- C279 10 µF (gepolt) → R432 2,2K → Knoten mit D11/D13 1SS133 gegensinnig nach Masse und C307 0,015 µF. Der Kondensator bildet mit 2,2K + 22K einen Hochpass
  bei 0,66 Hz, bei leitenden Dioden bei 7,2 Hz; ein Gleichanteil verschiebt die Dioden (im Modell nachgebildet).
- Am VCA-Eingang R316/R317 470 + 560P (?) (nicht nachgebildet). Der VCA-Ausgang geht über den Umschalter IC46 BU4053 (mit R397/R398 22K): Weg „aus“ mit −1.
- R438 22K → IC35D (VCA, Steuerung LEV/DIS = DISTORTION OUTPUT) → IC20A Strom-Spannungs-Wandler (R399 22K ∥ C199 47P).
- IC20A → R314 1K → Stummschalt-Transistoren TR3/TR4 (2SC3330, R341/R342 470) gegen Masse → zur Bedienplatine (EQ).

## Eingänge (Seite 1 links)
- Höchster Eingangspegel laut Service Manual: Klinke +16 dBm (47 kΩ). Im Modell ab 1.5 die Ausgänge von IC2A/B und IC3A wie die Operationsverstärker
  begrenzt (±7,5 V, weich ab 6 V); bis 1.4 kamen höhere Pegel unbegrenzt bis zur ersten Filterzelle.
- MONO IN (J11): C171 10 µF → IC3A als Folger, R319 47K und C301 47P nach Masse.
- STEREO L/R (J12/J13) und Cinch summiert: IC2A/B invertierend, R227/R229 47K, Rückkopplung R230 47K ∥ C189 47P. Phono-Vorstufe IC1A NJM2082 (nicht nachgebildet).
- INPUT-Potis VR1A/B (Doppelpoti 20K log, Stereo) und VR2 (20K log, Mono), Kopplung C33/C34/C35 22 µF → Folger IC10/IC11 (R51–R53 10K) → C30/C40/C41 22 µF, R48–R50 100K.

## Ausgang (Bedienplatine, PC OPERATION BLK)
- Invertierender Baxandall IC1B (links) / IC1A (rechts), NJM4558M: C7 10 µF Eingang; R1 3,3k zum oberen Ende des BASS-Potis VR3 (10K B),
  C1 0,1 µF oberes Ende ↔ Schleifer, C3 0,1 µF unteres Ende ↔ Schleifer, R3 3,3k vom unteren Ende zum Ausgang; Schleifer → R4 1,8k → (−).
  TREBLE VR4 (10K B) mit den Enden an Eingang (hinter C7) und Ausgang, Schleifer → C21 8,2 nF → (−); (+) an AGND (mit den Gehäuseanschlüssen 7/8 der Potis).
  Davor R314 1K (Hauptplatine): in Mittelstellung −2,5 / −3,1 / −3,5 dB bei 50 Hz / 1 kHz / 10 kHz (leichte Neigung durch R314).
  Bereiche: LOW +9,1 / −10,9 dB bei 50 Hz, HIGH +9,4 / −10,4 dB bei 10 kHz (Netzanalyse, geprüft gegen eine unabhängige Knotenanalyse).
  Ausgangsbuchse über R378 1K mit 470P (1 kΩ Ausgangsimpedanz; nicht nachgebildet, an 10 kΩ Last −0,8 dB). Der Kopfhörerverstärker hängt an IC1, nicht an IC2.
- C9 22 µF → MAIN VOLUME VR5 (20K A) → IC2B nicht invertierend, 1 + R18 47K / R17 8,2K = 6,73 (+16,6 dB).
- PHONES: VR6 → IC5 NJM4556, 1 + 56K/8,2K, R45 82 Ω (nicht nachgebildet).

## Polzahl (Firmware, aus Anleitung und Zellenbelegung; Umschalter IC49/IC50 BU4052 nicht nachgezogen)
- Mono 2 Pole = VCF1, 4 Pole = VCF1–VCF2, 8 Pole = VCF1–VCF4 (Stereokanal dann ohne Filter).
- Stereo 2 Pole: links VCF3, rechts VCF4; 4 Pole: links VCF3–VCF1, rechts VCF4–VCF2 (Monokanal dann ohne Filter).
- Filtertyp: Abgriff LP (IC11B), HP (IC9B), BP (IC11A) oder Kerbe (IC9A, invertiert); MIDI CC78/79: LP = 0, Notch = 1, HP = 2, BP = 3.
- Mono 8 Pole und Stereo 4 Pole schließen sich aus (Vintage Synth Explorer; die Anleitung sagt dazu nichts).

## Nachbildung (engine/src/mfc42_core.hpp) und Schätzungen
- Filterzelle als Zustandsmodell (BP, LP und die Ströme der drei VCAs), je Steuertakt exakt diskretisiert (Matrixexponential, Eingang linear zwischen den Abtastwerten);
  geprüft gegen ein Netz aus den obigen Werten (engine/tests/mfc42test.cpp).
- Geschätzt: Kennlinien der Firmware (CUTOFF 20 Hz … 20 kHz logarithmisch; RESONANCE bis −76 dB am Resonanz-VCA, quadratisch; LEVEL/PAN/DISTORTION OUTPUT
  Verstärkung = Weg²; LFO 0,05 … 20 Hz; Hüllkurve 2 ms … 5 s (angezeigt als Dauer: Decay bis 0,1 %, Release bis 0,01 %); Phaser 0,05 … 10 Hz,
  340 Hz mit bis zu 2,6 Oktaven Hub (aus dem Steuerweg im Scan grob abgeschätzt); Steuertakt 1 kHz),
  Übergang der Steuerspannung (ab 1.4): die Koeffizienten der Filterzellen gleiten über einen Steuertakt linear zum neuen Wert (der Phaser schon seit 1.3).
  Am Gerät liegen die Halteglieder ohne Widerstand an den SSM2164; wie oft die CPU sie auffrischt, ist nicht bekannt. Mit harten Sprüngen im 1-kHz-Takt
  entstanden bei LFO auf CUTOFF Störbänder bei k · 1 kHz um das Signal (−75 dB); gleitend liegen sie so tief wie bei einer Neuberechnung an jedem
  Abtastwert (etwa −110 dB, engine/tests/mfc42test.cpp, [glatt]). Messung nach MESSPLAN.md Punkt 9 ersetzt diese Annahme.
  Laufzeit der Operationsverstärker (Tiefpass 1 MHz je Integratorzweig; bestimmt die Schwelle der Selbstoszillation), Ausgangsgrenze ±7,5 V,
  Dioden wie 1N4148 (Is 2,52 nA, n 1,752), MAIN-Kennlinie „A“ mit 15 % in der Mitte, 0 dBFS = +16 dBu an den Buchsen.
- Aus dem Datenblatt: SSM2164 −33 mV/dB, Rauschen −94 dBu (20 kHz, 0 dB).
- Firmware-Verhalten im Modell (aus der Bedienungsanleitung, soweit dort beschrieben):
  - Hüllkurve ADSR. TRIGGER ist ein Tor: gedrückt → Attack, Decay, Sustain; losgelassen → Release, auch mitten im Attack oder Decay. TRIGGER schaltet LFO/ENVELOPE ab
    („the control is cancelled“); die Hüllkurve wirkt dann über DEPTH auf CUTOFF/RES. Neuer Auslöser startet bei null („resets the previous one“).
  - ENVELOPE (zyklisch): je BEAT-Takt ein Auslöser, Sustain 0, Attack und Decay laufen ganz durch.
  - LFO unipolar 0 … 1, DEPTH 0 … 127 mit 64 = keine Modulation; L-R PHASE versetzt den rechten Stereozweig um bis zu 180° (auch die Zufallswelle).
  - Zufallswelle: ein Wert je Umlauf, aus der Nummer des Umlaufs (wiederholbar; bei Host-Takt an die Songposition gebunden).
  - WAVE-Reihenfolge im Plugin Dreieck, Rechteck, Säge, Zufall; am Gerät CC83: Dreieck 0, Säge 1, Rechteck 2, Zufall 3.
  - Host-Takt: Tempo auf 30 … 300 BPM begrenzt; ohne Tempo vom Host gilt das zuletzt empfangene. Die LFO-Phase folgt der Songposition (Abweichung: am Gerät
    synchronisiert MIDI-Clock laut einem Nutzerbericht nur die Rate).
- Bewusste Abweichungen: PHASER und DISTORTION blenden über 5 ms um (am Gerät harte Analogschalter mit Knacken); der Phaser wird nur gerechnet, solange er an ist.
- Messungen nach MESSPLAN.md ersetzen die Schätzungen.
