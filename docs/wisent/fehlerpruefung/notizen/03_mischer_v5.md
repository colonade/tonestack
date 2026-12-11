# Wisent Echoreck – Fehlerprüfung Block 03: Mischer V5A + V5B (ECC83, gemeinsame Anode)

Geprüft: `engine/src/wisent_core.hpp` (Stand Commit 333bf00), `engine/src/dk.hpp`, `engine/src/b15_core.hpp` (Röhrenmodell), `docs/wisent/SCHALTPLAN.md`, `engine/tests/wisenttest.cpp`, `engine/clap/wisentplugin.cpp` (nur Aufruf des Kerns).
Eigene Prüfprogramme (nur im Arbeitsverzeichnis, Repository unverändert): `/home/claude/scratch/mischer/t1_dc_ac.cpp`, `t2_large.cpp`, `t3_iface.cpp` (g++ -O2 -std=c++17, Kern per absolutem Pfad eingebunden).
Einstufung je Befund: Fehler / wahrscheinlich Fehler / Auffälligkeit / in Ordnung; dazu „bestätigt“ (gerechnet oder gemessen) oder „vermutet“.

**Kurzfassung:** Im Block wurde kein Fehler der Stufe „Fehler“ oder „wahrscheinlich Fehler“ gefunden. Netzliste, Ruhepunkt, Verstärkung, Vorzeichen und Gitternetz stimmen mit SCHALTPLAN.md und der Handrechnung überein. Fünf Auffälligkeiten (alle klein): (1) Eingangskapazität des Gitters V5B (Miller, 36 pF) fehlt im Wiedergabenetz, Schleife in den Höhen 0,1–0,5 dB zu laut; (2) Gitterstrom V5B ohne Rückwirkung ist nur bis etwa 0,5 V am Gitter harmlos; (3) NaN wird vom Löser nicht erkannt und bleibt dauerhaft hängen, der Eingang wird nicht geprüft; (4) der Gitterableitwiderstand von V5A (1 M im Code) fehlt in SCHALTPLAN.md, Planspannungen des Mischers sind untereinander nicht stimmig; (5) subnormale Zustände in den Halbbändern bei digitaler Stille.

## 1. Stimmen Bauteilwerte und Verdrahtung von V5A/V5B mit SCHALTPLAN.md überein?

### Takeaway
Ja. Die Netzliste entspricht SCHALTPLAN.md Zeile 33–35 vollständig: gemeinsame Anode `pm` mit einem 47-k-Widerstand an B+2, zwei getrennte Kathoden mit je 560 Ω ohne Überbrückung, Gitternetz V5B 10 nF / 470 pF / 1 M. Gegen den Originalplan selbst konnte nicht geprüft werden (liegt nicht im Repository, im Netz nicht lesbar gefunden).

### Cited Findings
- **In Ordnung (bestätigt).** Aus der übersetzten Netzliste ausgelesen (Programm t1, Ausgabe „Netzliste Aufnahme“): `R B2-pm 47000`, `R k5a-0 560`, `R k5b-0 560`, Tore `g5a-k5a`, `pm-k5a`, `g5b-k5b`, `pm-k5b`, `C iw-g5a 1e-08`, `R g5a-0 1e+06`, `C pm-r1 4.7e-08`, Röhrenkapazitäten je Triode 1,6 pF (g–k) und 1,7 pF (g–a). Die Anode ist also wirklich gemeinsam, die Kathoden sind getrennt. — Quelle: `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:108` (Netzliste), `:41` (Werte `rk5 = 560, ra5 = 47e3, c5b = 10e-9, cg5b = 470e-12, rg5b = 1e6`), `:55` (Kapazitäten); `/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md:33`
- **In Ordnung (bestätigt).** Gitternetz V5B im Wiedergabenetz (t1, „Netzliste Wiedergabe“, SWELL 0,5): `R F-lt 162500`, `R lt-0 87500` (TF 0,25 M bei 0,35), `R lt-lw 125000`, `R lw-lb 125000` (LENGTH OF SWELL 0,25 M), `R lb-0 47000`, `C lw-g5b 1e-08`, `C g5b-0 4.7e-10`, `R g5b-0 1e+06`. Einheiten richtig (nF, pF, MΩ). — Quelle: `wisent_core.hpp:134–135`; `SCHALTPLAN.md:34–35`
- **In Ordnung (bestätigt).** Richtung der Potis: `pot(a, w, b, R, x)` legt `R·(1−x)` zwischen a und w, `R·x` zwischen w und b; INPUT 1 = Schleifer am oberen Ende (n6), SWELL 1 = Schleifer am oberen Ende (lt). INPUT läuft über `taperA` (logarithmisch, „0,5 B“), SWELL linear („0,25 A“), wie in SCHALTPLAN.md Zeile 101–102 beschrieben. — Quelle: `wisent_core.hpp:95`, `:106`, `:134`
- **Auffälligkeit (bestätigt, nur Dokumentation).** Der Code rechnet am Gitter V5A einen Ableitwiderstand 1 M (`rg5a = 1e6`). SCHALTPLAN.md nennt für V5A nur „INPUT 0,5 M → 10 nF → V5A“, ohne Ableitwiderstand. Ein Ableitwiderstand muss vorhanden sein; ob der Plan 1 M zeigt, lässt sich aus dem Repository nicht belegen. Vorschlag: Wert und Quelle in SCHALTPLAN.md Zeile 28 nachtragen. — Quelle: `wisent_core.hpp:39`, `:106`; `SCHALTPLAN.md:28`

### Inferences
- Die 470 pF sind im Modell als Kondensator vom Gitter gegen Masse gerechnet (Tiefpass mit dem Quellwiderstand des Potis). SCHALTPLAN.md sagt nur „10 nF …, 470 pF, 1 M“, ohne die Lage der 470 pF zu nennen. Gegen Masse ist die naheliegende Lesart; als Reihenglied ergäbe der Wert keinen Sinn (Hochpass bei 340 Hz an 1 M).
- Kathoden „je 560 Ω“ passt besser zu den Planspannungen als eine gemeinsame Kathode: für 130 V an der Anode fließen (220 − 130)/47 k = 1,915 mA; getrennt ergäbe das 0,54 V je Kathode, gemeinsam 1,07 V (Plan 0,7 V).

### Gaps
- Der Originalplan (Nachzeichnung Duchert, Werksplan) liegt nicht im Repository. Eine Websuche lieferte nur Verweise ohne lesbaren Planinhalt (z. B. [elektrotanya: binson_pe603t_echorec_sch.pdf](https://elektrotanya.com/binson_pe603t_echorec_sch.pdf/download.html), [radiomuseum: Echorec PE603-T](https://radiomuseum.org/r/binson_echorec_pe603_t_tube.html)); nicht geöffnet bzw. nicht ausgewertet. Die Werte 47 k / 560 Ω / 10 nF / 470 pF / 1 M, die Lage der 470 pF, fehlende Kathodenkondensatoren und der Ableitwiderstand von V5A sind daher nur gegen SCHALTPLAN.md geprüft, nicht gegen das Original.

## 2. Ruhepunkt der beiden Trioden an einem Anodenwiderstand; Verstärkung und Vorzeichen je Gitter

### Takeaway
Ruhepunkt und Verstärkung des Modells stimmen mit der Handrechnung auf unter 1 % überein: Anode 112,7 V, Kathoden 0,64 V, je Triode 1,14 mA, Verstärkung von jedem Gitter zur gemeinsamen Anode etwa −20 (26 dB, invertierend). Beide Gitter wirken mit demselben Vorzeichen; ein Vorzeichenfehler im Rückkopplungsweg über V5B liegt nicht vor.

### Cited Findings
- **In Ordnung (bestätigt).** Modell (t1): `pm 112,676 V`, `k5a 0,6377 V`, `k5b 0,6410 V`; V5A Ia 1,1388 mA, V5B Ia 1,1447 mA, Summe 2,2834 mA → 220 − 47 k · 2,2834 mA = 112,68 V. SCHALTPLAN.md nennt „Modell 113 V und 0,64 V“: stimmt. — Quelle: `/home/claude/scratch/mischer/t1_dc_ac.cpp`; `SCHALTPLAN.md:33`
- **In Ordnung (bestätigt), Handrechnung** mit der Dempwolf-Formel des Kerns, I = G·(ln(1 + e^(C·(Ua/µ + Ug)))/C)^γ, G = 2,019e-3, C = 2,029, µ = 100, γ = 1,26: Ansatz I = 1,143 mA je Triode → Ua = 220 − 47 k · 2,286 mA = 112,6 V, Uk = 0,640 V, Uak = 111,9 V, x = 2,029 · (1,119 − 0,640) = 0,972, ln(1 + e^x)/C = 0,637, hoch 1,26 = 0,567, I = 1,144 mA (selbstkonsistent). Kleinsignal: gm = G·γ·0,637^0,26·σ(x) = 1,64 mA/V, ri = µ/gm = 60,9 k (Modell: 1,642 mA/V, 60,9 k). — Quelle: `/home/claude/colonade/tonestack/engine/src/b15_core.hpp:75–91`; `wisent_core.hpp:28`
- **In Ordnung (bestätigt), Verstärkung von Hand:** Kathode nicht überbrückt → ri' = ri + (µ + 1)·Rk = 60,9 k + 56,6 k = 117,5 k. Last einer Triode = 47 k ∥ 117,5 k (Anode der anderen Triode) ∥ etwa 235 k (47 nF → TM 0,5 M ∥ [330 k ∥ 150 pF + 120 k + 560 k ∥ 10 nF] bei 1 kHz) = 29,4 k. A = −µ·RL/(RL + ri') = −100 · 29,4/146,9 = −20,0. Modell bei 1 kHz: V5B ×19,85 bei 178,1°, V5A ×20,00 bei 179,1°. Kathodenmitlauf von Hand µ·Rk/(ri + RL + (µ + 1)Rk) = 0,38; Modell 0,382. — Quelle: `t1_dc_ac.cpp`
- **In Ordnung (bestätigt), Vorzeichen:** Beide Gitter → Anode invertierend (Phase 174–179° über 20 Hz–5 kHz). Der Weg Gitter V5B → Anode V6A hat bei 1 kHz ×30,3 bei +8,8° (zwei Umkehrungen). Die Schleife enthält damit V5B (−), V6A (−), Wiedergabetriode (−) und die Kopfpolarität, die SCHALTPLAN.md Zeile 88 ausdrücklich als angenommen kennzeichnet. — Quelle: `t1_dc_ac.cpp`; `SCHALTPLAN.md:88`
- **In Ordnung (bestätigt), Abgleich gegen Planpegel:** Mit INPUT ganz auf ergibt 0,06 V hinter V4A im Modell 0,95 V am Mischer (Plan 0,8 V) und 1,46 V an der Anode V6A (Plan 1 V). Mischer allein +1,5 dB über dem Plan; die INPUT-Stellung der Planmessung ist unbekannt, daher kein Widerspruch. Die Aussage „1 mV am Eingang ergibt 1,2 V an der Anode“ stimmt (48,84 · 24,26 mV = 1,185 V). — Quelle: `t1_dc_ac.cpp`; `SCHALTPLAN.md:40`
- **Auffälligkeit (bestätigt, betrifft den Plan, nicht den Code).** Die Planwerte sind untereinander nicht stimmig: 130 V an der Anode heißt 1,915 mA durch 47 k, also 0,96 mA je Triode und 0,54 V an 560 Ω; 0,7 V an der Kathode heißt 1,25 mA je Triode und 102,5 V an der Anode. Das Modell (112,7 V / 0,64 V) liegt dazwischen. Die Prüfschranken in `wisenttest dc` (Anode ±20 V, Kathode ±0,2 V) sind entsprechend weit. — Quelle: `/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp:28–32`; `SCHALTPLAN.md:33`

### Inferences
- Das Vorzeichen der Schleife entscheidet bei einem einzelnen Rückkopplungskopf nur über die Lage der Kammzähne (Abstand 13,4 Hz bei 74,4 ms), nicht über die Schwelle: bei so langer Laufzeit findet sich in jedem Zahnabstand eine Frequenz mit passender Phase. Bei mehreren Rückkopplungsköpfen zugleich ist das Vorzeichen nicht mehr gleichgültig (Summe a₁z + a₂z² lässt sich nicht für alle Köpfe durch eine Frequenzverschiebung umkehren); das hängt aber an der angenommenen Kopfpolarität, nicht am Mischer.
- V5A und V5B sind im Modell nicht ganz gleich: Bei INPUT 1 fällt die Verstärkung über V5B zu den Höhen stärker (5 kHz: ×19,00 gegen ×19,62; 20 kHz: ×17,63 gegen ×18,62). Ursache ist die Miller-Gegenkopplung über Cga von V5A, dessen Gitter dann hochohmig (etwa 75 k) abgeschlossen ist. Das ist Schaltungsverhalten, kein Rechenfehler.

### Gaps
- Datenblattwerte der ECC83 (üblich genannt: 250 V/−2 V: 1,2 mA, 1,6 mA/V, 62,5 k; 100 V/−1 V: 0,5 mA, 1,25 mA/V, 80 k) habe ich aus dem Gedächtnis angesetzt und nicht aus einem geöffneten Datenblatt belegt (Fundstelle, nicht geöffnet: [GE 12AX7 data sheet](https://w140.com/tekwiki/images/5/5e/GE_12AX7_data_sheet.pdf)). Gegen diese Werte gibt das Modell 1,18 mA / 1,67 mA/V / 59,8 k bzw. 0,52 mA / 0,96 mA/V / 104 k; der Arbeitspunkt des Mischers (x ≈ 0,97) liegt nahe am gut getroffenen 250-V-Punkt.

## 3. Übergabe des Gittersignals V5B zwischen Wiedergabe- und Aufnahmenetz: Verzug und Lastfehler

### Takeaway
Die Übergabe hat einen Verzug von genau 1 Abtastwert der inneren Rate (ab 88,2 kHz) bzw. 2,8 Abtastwerten (44,1/48 kHz, mit Halbband); das ist gegen 62–298 ms Trommellaufzeit harmlos und verändert die Schleifenverstärkung nicht. Ein kleiner Lastfehler ist bestätigt: Die Eingangskapazität des Gitters (36 pF, vor allem Miller) fehlt im Wiedergabenetz, die Schleife ist dadurch in den Höhen 0,1–0,5 dB zu laut.

### Cited Findings
- **So ist die Übergabe gebaut (bestätigt):** Das Wiedergabenetz rechnet `g5b` am Knoten mit 10 nF, 470 pF, 1 M ohne Röhre und gibt die Spannung aus (`o.out("g5b")`, `stepPb` setzt `g5b = yp[PO_G5B]`). Das Aufnahmenetz prägt sie über eine Quelle mit 1 Ω auf das Gitter (`o.src("g5b", 1.0, RU_G5B)`). In `step` läuft erst die Aufnahme mit dem `g5b` des vorigen Abtastwerts, dann die Wiedergabe; bei doppelter Rate zusätzlich über das Halbband `upG`. — Quelle: `wisent_core.hpp:108`, `:135`, `:146`, `:300`, `:334–340`
- **In Ordnung (bestätigt), Verzug gemessen** (t3 delay; Sinus in Kopfspannung 0, Phase des Aufnahmestroms gegen die Kleinsignalrechnung ohne Verzug): 96 kHz 1,000 Abtastwerte (10,4 µs); 48 kHz 2,79 Abtastwerte (58 µs); 44,1 kHz 2,79 Abtastwerte (63 µs). Betrag gegen Kleinsignal ±0,05 dB (bei 30 mV-Pegel am Gitter). Gegen 74,4 ms sind 58 µs 0,08 %. Dazu kommt das Halbband der Kopfspannungen (`dnE`), das nicht zu diesem Block gehört. — Quelle: `/home/claude/scratch/mischer/t3_iface.cpp`
- **In Ordnung (bestätigt), keine schnelle Nebenschleife:** Der Weg g5b → (Aufnahme, über Cga von V5A zurück nach p1) → dry → (Wiedergabe, über Cga von V3A rückwärts) → g5b hat höchstens −190,7 dB Schleifenverstärkung; der eine Abtastwert Verzug kann dort nichts anfachen. — Quelle: `t1_dc_ac.cpp`
- **Auffälligkeit (bestätigt): Eingangskapazität von V5B fehlt im Wiedergabenetz.** `wisent_core.hpp:135` belastet den Knoten g5b nur mit 470 pF und 1 M. Die Röhre hängt im anderen Netz an einer 1-Ω-Quelle. Ihre Eingangsadmittanz, im Aufnahmenetz gemessen: 36,4 pF (1 kHz) und 15 MΩ; von Hand Cgk·(1 − 0,38) + Cga·(1 + 19,85) = 1,0 + 35,4 = 36,4 pF. Fehler der Spannung an g5b (belastet/unbelastet, aus Thevenin-Impedanz des Knotens mal Admittanz): SWELL 0,5: 781 Hz −0,09 dB, 2 kHz −0,19 dB, 2,9 kHz −0,27 dB, 5 kHz −0,42 dB, 8 kHz −0,52 dB; SWELL 1: 2,9 kHz −0,16 dB, 5 kHz −0,29 dB; SWELL 0,25: 5 kHz −0,38 dB. Gegenprobe im Zeitbereich mit Röhre und RC-Netz in einem Netz (t3 load, kleiner Pegel): Grundton Modell/Bezug +0,08 dB (1 kHz), +0,17 dB (3 kHz), +0,35 dB (6 kHz) bei 55,5 k Quellwiderstand; +0,11 / +0,29 / +0,48 dB bei 91 k. Folge: Die Schleife ist in den Höhen um diesen Betrag zu laut, die Schwellen in `loopThreshold` liegen bei schneller Trommel um etwa 0,02–0,03 Reglereinheiten zu tief (0,2 dB bei 2,9 kHz bzw. 0,4 dB bei 5 kHz, Steigung etwa 0,1–0,15 dB je 0,01 SWELL). Vorschlag: in `buildPb` einen festen Kondensator von g5b gegen Masse ergänzen, `o.c("g5b", "0", v.cgk * 0.62 + v.cga * 20.9)` ≈ 36 pF (oder aus `smallSignal` am Ruhepunkt des Mischers gerechnet), danach `loopThreshold` und die Tabellenwerte in SCHALTPLAN.md neu messen. — Quelle: `wisent_core.hpp:135`, `:80`; `t1_dc_ac.cpp`, `t3_iface.cpp`
- **Auffälligkeit (bestätigt), dokumentierte Vereinfachung mit begrenztem Geltungsbereich:** Der Kommentar `wisent_core.hpp:80` sagt „Gitterstrom von V5B dabei ohne Rückwirkung“. Gemessen gegen den Bezug mit Rückwirkung (t3 load, 1 kHz, 55,5 k): bei 0,18 V Spitze am Gitter +0,09 dB (praktisch nur die Kapazität), bei 0,45 V +0,16 dB, bei 0,72 V +0,34 dB, bei 1,35 V +1,1 dB, bei 2,7 V +3,9 dB (der Bezug klemmt das Gitter bei etwa +1 V und verschiebt den Mittelwert auf −1,4 V; das Modell nicht). Pegel, die im Modell tatsächlich auftreten (t2): Schwingen in REPEAT, ein Kopf, SWELL 1, 50 Hz: ±0,18 V, Gitterstrom höchstens 29 nA; 60 Hz mit Varispeed 2, alle Köpfe, SWELL 1: ±0,77 V, Gitterstrom bis 2 µA in 0,7 % der Zeit. Die Begründung trägt also im Normalbetrieb; nur bei schneller, schwingender Trommel fehlen einige Zehntel dB Begrenzung. Kein Handlungsbedarf, solange V5B nicht stärker ausgesteuert wird; ein Hinweis auf die Grenze (etwa 0,5 V) im Kommentar wäre richtig. — Quelle: `wisent_core.hpp:80`; `t2_large.cpp`, `t3_iface.cpp`
- **In Ordnung (bestätigt):** Der Gleichanteil stimmt. Im Bezug sitzt das Gitter V5B durch den Gitterstrom (7 nA an 1 M) bei −7 mV, im Modell bei 0 V; die Anode ändert sich dadurch um 0,16 V (112,83 gegen 112,67 V). V5A hat seinen Ableitwiderstand im selben Netz und zeigt die −6,9 mV. — Quelle: `t1_dc_ac.cpp`, `t3_iface.cpp`
- **In Ordnung (bestätigt):** Die 1-Ω-Quelle am Gitter ersetzt die 470 pF für die Rückwirkung Anode → Gitter ausreichend: 1,7 pF gegen 470 pF teilt auf 0,36 %, mal Verstärkung 20 also 7 % von dem, was ein offenes Gitter hätte; Fehler unter 0,1 dB. — Quelle: Rechnung aus `wisent_core.hpp:41`, `:55`

### Inferences
- Der Verzug hängt von der Abtastrate ab (58 µs bei 48 kHz, 10 µs bei 96 kHz). Der Abstand der Wiederholungen in REPEAT ändert sich dadurch um höchstens 0,07 % zwischen den Raten; hörbar ist das nicht, bitgleiche Ergebnisse zwischen Raten sind ohnehin nicht zugesagt.
- `Core::gains().loop` (Schwelle, Echomuster) rechnet die Schnittstelle ohne Verzug. Das ist richtig, weil nur der Betrag zählt; die fehlende Eingangskapazität fehlt dort allerdings genauso wie im Zeitbereich, die Prüfung `wisenttest pattern` kann den Lastfehler daher nicht bemerken.

### Gaps
- Der Lastfehler ist gegen ein eigenes Bezugsnetz mit festem Quellwiderstand (55,5 k und 91 k, Thevenin des Poti-Netzes) gemessen, nicht gegen ein vollständig zusammengelegtes Gerät aus beiden Teilnetzen.

## 4. Gitternetz von V5B (10 nF, 470 pF, 1 M): Eckfrequenzen von Hand gegen das Modell

### Takeaway
Die Eckfrequenzen und Pegel des Modells stimmen mit der Handrechnung auf unter 1 % überein: Hochpass bei 14,0–14,6 Hz, Tiefpass je nach LENGTH OF SWELL zwischen 4,35 kHz (Mitte) und 9,0 kHz (Linksanschlag).

### Cited Findings
- **In Ordnung (bestätigt).** Handrechnung für N → g5b: Quellwiderstand R am Schleifer (N fest), dann H(s) = s·C1·Rg / (1 + s·(R·C1 + Rg·C1 + Rg·C2) + s²·R·C1·Rg·C2) mit C1 = 10 nF, C2 = 470 pF, Rg = 1 M. Untere Ecke ≈ 1/(2π·a₁), obere ≈ a₁/(2π·a₂). — Quelle: Rechnung aus `wisent_core.hpp:134–135`; Modellwerte aus `/home/claude/scratch/mischer/t1_dc_ac.cpp`

| SWELL | R am Schleifer (Hand) | untere Ecke Hand / Modell | obere Ecke Hand / Modell | Pegel N → g5b Hand / Modell |
|---|---|---|---|---|
| 0 | 40,8 k | 14,63 / 14,6 Hz | 9037 / 9056 Hz | −27,39 / −27,38 dB |
| 0,5 | 88,4 k | 14,02 / 14,0 Hz | 4349 / 4367 Hz | −16,49 / −16,49 dB |
| 1 | 47,7 k | 14,54 / 14,5 Hz | 7764 / 7796 Hz | −11,43 / −11,43 dB |

- **In Ordnung (bestätigt).** Weitere Modellwerte: SWELL 0,25: 14,1 Hz / 5043 Hz / −20,31 dB; 0,75: 14,1 Hz / 4836 Hz / −13,73 dB; 0,9: 14,3 Hz / 5988 Hz / −12,31 dB. Der Regelbereich von LENGTH OF SWELL beträgt 16,0 dB; die Aussage „bleibt immer eine zweite Wiederholung bei etwa −15 dB“ passt dazu (Schleife bei SWELL 0 höchstens −14,4 dB, t3 edge). — Quelle: `t1_dc_ac.cpp`, `t3_iface.cpp`; `SCHALTPLAN.md:77`

### Inferences
- Der Tiefpass des Gitternetzes liegt mitten im Bereich, in dem die Schleife bei schneller Trommel ihre Schwelle erreicht (2,9 kHz bei 60 Hz laut SCHALTPLAN.md Zeile 129). Darum wirkt sich die fehlende Eingangskapazität aus Abschnitt 3 (obere Ecke mit 36 pF mehr etwa 7 % tiefer) gerade dort aus.

### Gaps
- Keine.

## 5. Nichtlineares Verhalten: Übersteuerung, Gitterstrom, Stabilität des Lösers

### Takeaway
Im ganzen erreichbaren Bereich (LEVEL bis 2000 mV, INPUT 1, schwingende Schleife, Varispeed) rechnet der Löser ohne Fehlschlag und ohne nicht endliche Werte; V5B bleibt dabei fast linear, übersteuert wird V5A. Eine Schwäche des Lösers ist bestätigt: NaN wird nicht erkannt und bleibt dauerhaft im Zustand.

### Cited Findings
- **In Ordnung (bestätigt), ganzes Gerät bei 48 kHz** (t2; Spalten: Gitter V5B, Anode Mischer, größte Zahl Newton-Schritte je Abtastwert, Fehlschläge): Grundstellung −20 dBFS: ±0,027 V, 111,8–113,6 V, 6, 0. INPUT 1, 0 dBFS bei 200 mV: V5A bis Ugk +0,16 V und 64 µA Gitterstrom, Anode 83–152 V, 37 Schritte, 0. INPUT 1, 0 dBFS bei 2000 mV: V5A bis +0,71 V / 0,39 mA, Anode 60–153 V, 52 Schritte, 0. Rauschen 0 dBFS bei 2000 mV: V5A bis +1,0 V / 0,62 mA, Anode 50–158 V, 133 Schritte, 0. REPEAT, alle Köpfe, SWELL 1, 60 Hz, Varispeed 2: Gitter V5B ±0,77 V, Anode 98–126 V, 47 Schritte, 0. Kein Lauf lieferte nicht endliche Werte. — Quelle: `/home/claude/scratch/mischer/t2_large.cpp`
- **In Ordnung (bestätigt), Aufnahmenetz direkt mit Sinus am Gitter V5B:** ±5 V: Anode 11,7–146 V, 29 Schritte (1 kHz) bzw. 69 (15 kHz), 0 Fehlschläge; ±20 V: Anode 4,9–146 V, 105/165 Schritte, 0; ±100 V: 135/299 Schritte, 0 Fehlschläge. Fehlschläge erst bei ±1000 V und 15 kHz (3) und bei zufälligen Sprüngen ab ±100 V (152 von 40 000 Abtastwerten). Solche Spannungen kann das Wiedergabenetz nicht liefern. — Quelle: `t2_large.cpp`
- **Auffälligkeit (bestätigt): NaN wird nicht erkannt und bleibt hängen.** In `solveGroup` und `solveGroupR` wird der Fehler mit `err = std::max(err, std::fabs(g[i]))` gebildet. `std::max(a, NaN)` gibt `a` zurück, `err` bleibt also 0, die Abfrage `if (!(err < 1e30))` greift nie, die Gruppe gilt als gelöst und `fails` bleibt 0. Versuch: ein einziger NaN-Wert am Gitter V5B (`stepRec`) oder am Eingang (`tick`) → Ausgang auch nach 1 s Ruhe nicht endlich, `fails` 0. Das Plugin ersetzt nur den Ausgang durch 0 (`if (!std::isfinite(y)) y = 0`), prüft den Eingang aber nicht; nach einem NaN vom Host bleibt das Gerät bis zum Neustart stumm. Ein Wert 1e300 am Eingang hinterlässt nach 1 s noch −1,6e283 am Ausgang (Fehlschläge werden hier gezählt). Vorschlag: Eingang in `Core::tick` bzw. im Plugin auf endlich prüfen und begrenzen; im Löser `if (!(std::fabs(g[i]) <= err)) err = std::fabs(g[i]);` (dann wird NaN übernommen und die vorhandene Abfrage wirkt); bei nicht endlichem Zustand das Netz neu einrichten. Die Stelle liegt im gemeinsamen Löser und betrifft alle Geräte, die ihn nutzen. — Quelle: `/home/claude/colonade/tonestack/engine/src/dk.hpp:339`, `:361`, `:341`, `:363`; `/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp:163`; `t2_large.cpp`, `t3_iface.cpp`
- **Auffälligkeit (bestätigt, Ursache vermutet): Abbruchgrenze bei sehr kleinen Pegeln.** Mit 0,1 mV Kopfspannung (etwa 0,3 mV am Gitter V5B) weicht der Zeitbereich vom Kleinsignal ab: +0,05 dB (500 Hz), +0,16 dB (1 kHz), +0,45 dB (3 kHz), bei 44,1, 48 und 96 kHz gleich. Mit 3 mV Kopfspannung verschwindet die Abweichung (unter 0,05 dB). Vermutete Ursache: Newton nimmt die lineare Vorhersage ohne Korrektur an, solange der Fehler unter `tol` = 1e-5 V (bzw. `tolX` = 1e-4 V ab dem zweiten Durchgang) liegt. Der Fehler ist absolut auf diese Größe begrenzt und liegt in der Höhe des Drahtrauschens am Gitter (1,2e-5 V in REPEAT bei Stille gemessen); die Toleranz ist in dk.hpp dokumentiert. Kein Handlungsbedarf, nur zur Einordnung der Messungen. — Quelle: `dk.hpp:278`, `:288–290`, `:389`; `t3_iface.cpp`

### Inferences
- In der Schleife begrenzt der Draht (tanh), nicht der Mischer: bei schwingender Schleife bleibt V5B bei ±0,18 V am Gitter und ±4 V an der Anode. Die Nichtlinearität des Mischers ist praktisch nur für V5A (lauter Eingang, INPUT weit auf) von Belang, und V5A ist mit Koppelkondensator, Ableitwiderstand und Gitterstrom vollständig im nichtlinearen Netz.
- Bis 133 Newton-Schritte in einem Abtastwert (Rauschen bei 2000 mV, INPUT 1) sind ein Rechenzeit-Spitzenwert, kein Genauigkeitsproblem; die Echtzeitreserve gehört nicht zu diesem Block.

### Gaps
- Nach zufälligen Sprüngen von ±1e6 V stand die Mischeranode nach 4,2 s Ruhe noch bei 44,6 V statt 112,7 V (nach ±1e4 V bei 112,06 V). Ob das Netz danach vollständig zurückkehrt, habe ich nicht weiter verfolgt; solche Werte sind nur über einen ungeprüften Eingang erreichbar (siehe NaN-Befund).

## 6. Randfälle: INPUT 0, SWELL 0 und 1, Reglerfahrten, Denormale

### Takeaway
Die Randstellungen verhalten sich richtig: INPUT 0 sperrt den Weg zur Trommel mit −113 dB, SWELL 0 lässt wie dokumentiert einen Rest von −14 dB, ECHO trennt die Rückkopplung mit unter −107 dB. Bei digitaler Stille bleiben Halbband-Zustände dauerhaft subnormal; im Plugin fängt das der Denormal-Schutz ab.

### Cited Findings
- **In Ordnung (bestätigt), INPUT:** pm/p1 bei 1 kHz: INPUT 0 −89,3 dB, 0,001 −54,3 dB, 0,01 −34,2 dB, 0,25 −2,6 dB, 0,5 +7,6 dB, 1 +24,0 dB. INPUT 0 liegt 113 dB unter Vollanschlag (Schleifer über 1 Ω an Masse, `std::max(R·x, 1.0)`). Der trockene Weg bleibt unberührt (dry/in 33,50 → 32,69 von INPUT 0 bis 1, durch die Last des Potis). Großsignal bei INPUT 0 und 0 dBFS: Anode Mischer unverändert 112,7 V. — Quelle: `wisent_core.hpp:95`, `:106`; `/home/claude/scratch/mischer/t3_iface.cpp`, `t2_large.cpp`
- **In Ordnung (bestätigt), SWELL und Betriebsart** (Kopf 1, 48 kHz, höchste Schleifenverstärkung über der Frequenz): SWELL 0: ECHO −122,9 dB, REPEAT −14,4 dB, SWELL-Betrieb −14,4 dB; SWELL 1: ECHO −107,5 dB, REPEAT +1,3 dB (2,4 kHz), SWELL-Betrieb +1,3 dB. Der Rest bei SWELL 0 entspricht den dokumentierten 47 k unter dem Poti. — Quelle: `t3_iface.cpp`; `SCHALTPLAN.md:77`
- **In Ordnung (bestätigt), Regler im Lauf:** INPUT und SWELL sechs Sekunden lang über den ganzen Weg (0 … 1 … 0, Schritt 0,05 je 32 Abtastwerte) in REPEAT mit 440 Hz: keine Fehlschläge, keine nicht endlichen Werte, höchstens 11 Newton-Schritte; Übersetzungen Aufnahme 601 voll / 8399 schnell, Wiedergabe 591 / 8409 (Sherman-Morrison mit voller Rechnung am Anschlag, wie in dk.hpp vorgesehen). — Quelle: `t3_iface.cpp`; `dk.hpp:211–225`
- **Auffälligkeit (bestätigt, Zuordnung vermutet): subnormale Zustände bei Stille.** Bei Eingang genau 0 liegen ab der ersten Sekunde dauerhaft 6 Zustandswerte je Abtastwert der Halbbänder `upX`/`upG` im subnormalen Bereich (288 000 Zählungen je Sekunde bei 48 kHz, auch nach 11 s unverändert; sie laufen nicht auf 0 aus). Das Gittersignal selbst wird nie subnormal (|g5b| mindestens 2,6e-11 V in ECHO, 1,2e-5 V in REPEAT, durch das Drahtrauschen), die Netzzustände auch nicht (0 Zählungen). Vermutlich ist es also `upX` (Eingang), nicht `upG`. Rechenzeit in meinem Lauf ohne Schutz etwa 10–15 % höher als mit Signal (grobe Messung, Rechner unruhig). Das Plugin setzt FTZ/DAZ (`DenormGuard`), der WebAssembly-Kern hat keinen solchen Schutz. Vorschlag: winzigen Gleichanteil (z. B. 1e-20) auf den Eingang von `upX` geben oder die Halbband-Zustände unter 1e-30 auf 0 setzen. Liegt außerhalb des Mischers, hier nur wegen der Frage nach Denormalen. — Quelle: `wisent_core.hpp:161–165`, `:336`; `wisentplugin.cpp:173`; `t3_iface.cpp`

### Inferences
- Der Gleichanteil der Halbbänder für `g5b` wird in `init` richtig vorbelegt (`upG.x`/`upG.y` = g5b; für einen Allpass y = (in − y)·c + x ist y = in der stationäre Wert), es gibt daher keinen Einschaltstoß am Gitter V5B.

### Gaps
- Die Rechenzeit unter Denormalen im WebAssembly-Kern habe ich nicht gemessen.
- Knackgeräusche bei schnellen Reglerfahrten habe ich nicht bewertet (größter Schritt im Ausgang 0,039 gegen 0,0058 des Sinus allein bei fünffacher Gleitgeschwindigkeit); das gehört zur Bedienung, nicht zum Mischer.
