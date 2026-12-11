# Wiedergabeverstärker V1A, V1B, V2A, V2B (Kopf als Quelle, Wiedergabe-Entzerrung, Ausgangsnetz bis vor die Schaltermatrix)

Geprüft: `engine/src/wisent_core.hpp` (Parts Z. 46–47, 55; `smallSignal` Z. 88–90; `buildPb` Z. 118–129; Abgleich Z. 318–320; `Net1::response` Z. 268), `docs/wisent/SCHALTPLAN.md` (Z. 41–45, 81, 88, 91, 95, 98), `engine/src/dk.hpp`, `engine/src/b15_core.hpp` (Dempwolf-Triode, Gitterstrom), `engine/tests/wisenttest.cpp`.
Eigene Versuche (nur gelesen, nichts im Repository verändert): `/home/claude/scratch/wiedergabe/` – `a_ss.cpp` (Kleinsignalhelfer), `b_resp.cpp` (Frequenzgang analog/Zeitbereich), `d_loop.cpp`, `d2_time.cpp` (Schleife, Zeitbereich), `e_level.cpp` (Pegel, Röhrenstufe gegen lineare Stufe), `f_L.cpp` (0,9 H), `g_kh.cpp` (Abgleich). Übersetzt mit `g++ -O2 -std=c++17`, Kern per absolutem Pfad eingebunden.

Einstufungen: **Fehler** / **wahrscheinlich Fehler** / **Auffälligkeit** / **in Ordnung**; dazu jeweils **bestätigt** (nachgerechnet oder im Versuch reproduziert) oder **vermutet**.

Kurzübersicht der Befunde (Einzelheiten in den Abschnitten):

| Nr. | Stelle | Befund | Einstufung |
|---|---|---|---|
| B1 | `wisent_core.hpp:125` (Kopf 0,1 H ∥ 220 pF, nur 650 Ω Dämpfung), `:268`, `:68–70`; `wisenttest.cpp:95–99` | Kopfresonanz (analog 33,15 kHz, +21,5 dB über 1 kHz) wandert durch die Trapezregel auf 16,4 kHz (44,1 kHz) bzw. 17,4 kHz (48 kHz): Höhenspitze im Echo, und ab Varispeed 1,7× (44,1 kHz) bzw. 2× (48 kHz) schwingt REPEAT schon bei LENGTH OF SWELL 0 mit Vollpegel; bei 96 kHz nicht | **Fehler, bestätigt** |
| B2 | `wisent_core.hpp:46` (`lh_pb = 0.1`), `SCHALTPLAN.md:95` | Kopfinduktivität 0,1 H ist vermutlich um fast eine Größenordnung zu klein (Hinweis: Effectrode 900 mH); mit 0,9 H und nur 650 Ω Reihenwiderstand wird das Modell aber instabil – es fehlt die Verlustdämpfung des Kopfs | **wahrscheinlich Fehler** (Wert vermutet, Folgen bestätigt) |
| B3 | `wisent_core.hpp:318–320` | Abgleich der Kopfempfindlichkeit `kh` hängt von den Kopftasten beim Einrichten ab (bis +1,37 dB) | **Fehler (klein), bestätigt** |
| B4 | `wisent_core.hpp:125–126`, `:88–90` | Gitteranlauf (10 M, Kathode an Masse): der Gitterleitwert fehlt in der linearen Stufe; Hochpass mit 2,2 nF läge bei rund 54 Hz statt 7 Hz | **Auffälligkeit, bestätigt (Rechnung mit dem Röhrenmodell des Repos)** |
| B5 | `wisent_core.hpp:122` (Kommentar), `SCHALTPLAN.md:81` | „Pegel im Millivoltbereich“ stimmt nach dem eigenen Abgleich nicht: 50 mV eff beim Planpegel, 150–250 mV eff (Spitzen bis 470 mV) bei gesättigtem Draht, 0,5 V eff bei schwingender Schleife | **Auffälligkeit, bestätigt** |
| B6 | `wisent_core.hpp:47` | Arbeitspunkt 120 V / 0,85 mA passt nicht zum eigenen Gitterstromgesetz (das ergäbe 102 V / 1,23 mA); Wirkung nach dem Abgleich gering | **Auffälligkeit, bestätigt** |
| B7 | `wisent_core.hpp:126` | Cgk (1,6 pF) fehlt in den vier Stufen (bei V3A, V4B vorhanden) | **Auffälligkeit, belanglos, bestätigt** |
| B8 | `wisent_core.hpp:127` (`cpbs` 330 pF Anode–Masse) | 330 pF so verschaltet praktisch wirkungslos (Pol 113 kHz, −0,13 dB bei 20 kHz); Verschaltung aus SCHALTPLAN.md nicht prüfbar | **Auffälligkeit, vermutet** |

---

## 1. Stimmen Bauteilwerte und Verdrahtung der vier Stufen mit SCHALTPLAN.md überein? Sind die Stufen wirklich gleich? Stimmt die Zuordnung der Köpfe?

### Takeaway
Werte, Einheiten und Verdrahtung der Stufe im Netz entsprechen der Beschreibung in SCHALTPLAN.md; die vier Stufen sind dort nur einmal gezeichnet, „vier gleiche Stufen“ ist also durch die Unterlage gedeckt. Die Kopfnummern laufen von der Trommel bis zur Matrix durchgängig gleich. Zwei Punkte sind nicht prüfbar bzw. auffällig: der Anschluss der 330 pF (B8) und das fehlende Cgk (B7).

### Cited Findings
- **In Ordnung (bestätigt):** `Parts` Z. 46: `rh_pb = 650`, `lh_pb = 0.1`, `ch_pb = 220e-12`, `cpb = 2.2e-9`, `rgpb = 10e6`, `rapb = 47e3`, `ctsc = 20e-9`, `ptsc = 10e3`, `cpbs = 330e-12`, `cpbo = 10e-9`, `ptsw = 0.5e6`, `rsw = 330e3` – deckungsgleich mit „Kopf ∥ 220 pF → 2,2 nF → Gitter (10 M), Kathode an Masse. Anode 47 k an B+3 … 20 nF + TSC (10 k), 330 pF, 10 nF → H … TSW 0,5 M, Abgriff → 330 k → W“. Einheiten (F, Ω, H) richtig. — [wisent_core.hpp:46](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); [SCHALTPLAN.md:43–45](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- **In Ordnung (bestätigt):** Netz je Stufe (Z. 125–129): EMK-Quelle hinter 650 Ω → Spule 0,1 H → Knoten `hb` (220 pF gegen Masse) → 2,2 nF → Gitter (10 M gegen Masse); gesteuerte Stromquelle gm von Anode nach Masse, rp und 47 k (für Wechselstrom an Masse) parallel; 20 nF in Reihe mit TSC·0,5 = 5 k gegen Masse; 330 pF gegen Masse; 10 nF nach H; TSW als Poti von H nach Masse, Schleifer über 330 k an W; je 100 k (oder 1e11 Ω) nach T und B. Kein Kathodenwiderstand, also auch kein Kathodenkondensator – passt zu „Kathode an Masse“. — [wisent_core.hpp:124–129](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- **In Ordnung (bestätigt):** Vier gleiche Stufen: SCHALTPLAN.md nennt keine Werte je Kopf; „Der Plan zeichnet die Stufe einmal („1-2 AB“)“. Unterschiede zwischen den Köpfen entstehen im Modell nur durch die Last der Matrix: H/EMK bei 1 kHz +20,12 dB (Kopf 1, Tasten aus) gegen +19,83 dB (Kopf 2, beide Tasten ein); bei 100 Hz +28,42 gegen +25,37 dB (10 nF auf rund 110 k Last). — [SCHALTPLAN.md:42](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md); Versuch [b_resp.cpp](/home/claude/scratch/wiedergabe/b_resp.cpp)
- **In Ordnung (bestätigt):** Kopfzuordnung: `Drum::read` liefert `emf[k]` mit Verzögerung `hm[k]·tau1`, `hm = {1,2,3,4}` (Z. 182, 256) → `stepPb` legt `emf[0..3]` auf `PU_H0 + k` (Z. 300) → Stufe k → `s.out[k]`, `s.fb[k]` (Z. 129); im Plugin `P_OUT1 + k`, `P_FB1 + k` (`clap/wisentplugin.cpp:60`). Kopf 1 = kürzeste Verzögerung überall. Die Röhrenzuordnung der „Echorec Bible“ (Köpfe 1/2 an Röhre 2) spielt im Modell keine Rolle, weil alle Stufen gleich sind. — [wisent_core.hpp:182, 256, 300, 129](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); [wisentplugin.cpp:60](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp)
- **B7 – Auffälligkeit, belanglos (bestätigt):** Z. 126 setzt nur `o.c(g, p, v.cga)`; `Helpers::tri` (Z. 94) und V4B (Z. 144) setzen zusätzlich Cgk = 1,6 pF. An `hb` wirken 220 pF + Miller (1,7 pF · (1 + |v|), bei 33 kHz rund 12 pF); 1,6 pF mehr verschieben die Resonanz um etwa 0,35 %. Vorschlag: `o.c(g, "0", v.cgk)` ergänzen (Einheitlichkeit). — [wisent_core.hpp:126, 94, 144](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- **B8 – Auffälligkeit (vermutet):** 330 pF liegen im Netz von der Anode nach Masse (Z. 127). Quellwiderstand dort 28,66 k ∥ 5 k = 4,26 k → Pol bei 113 kHz, Dämpfung bei 20 kHz 0,13 dB. Ein Bauteil ohne hörbare Wirkung ist ungewöhnlich; SCHALTPLAN.md Z. 44 nennt die 330 pF nur in einer Aufzählung ohne Anschlusspunkte. Vorschlag: Anschluss im Plan (Nachzeichnung/Werksplan, nicht im Repository) nachsehen und in SCHALTPLAN.md ausdrücklich festhalten. — [wisent_core.hpp:127](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Rechnung in [a_ss.cpp](/home/claude/scratch/wiedergabe/a_ss.cpp)
- **B3 – Fehler, klein (bestätigt):** Der Abgleich `drum.kh = 0.5 / (|hh| · …)` nimmt `hh = pb.response(…, PU_H0, "h0")` aus dem Netz mit den Tasten, die beim Einrichten gerade gelten (Z. 318–320; `init` setzt nur `s.dry` auf den Planwert). Gemessen: `kh` = 0,21724 (alle Tasten aus), 0,22477 (Kopf 1 in beiden Reihen, +0,30 dB), 0,25439 (alle Köpfe in beiden Reihen, +1,37 dB). Derselbe Klang kommt also je nach Tastenstellung beim Aktivieren des Plugins bis 1,4 dB lauter aus der Trommel (Echopegel und Schleifenverstärkung). Vorschlag: für den Abgleich ein Netz mit festen Tasten bauen (z. B. alle aus, oder die Planmessbedingung) – wie es für `s.dry` schon geschieht. — [wisent_core.hpp:303–323](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuch [g_kh.cpp](/home/claude/scratch/wiedergabe/g_kh.cpp)

### Inferences
- Die Angabe „0,5 V an H“ des Plans gilt vermutlich für eine bestimmte Tastenstellung; welche, steht nicht in SCHALTPLAN.md. Für B3 genügt, dass der Abgleich fest sein muss.
- Ob `gOut` (Z. 321, `PU_DRY → out`) ebenso von den Reglern beim Einrichten abhängt, habe ich nicht geprüft (anderer Block); der Aufbau der Zeile legt es nahe.

### Gaps
- Die Schaltpläne selbst (Nachzeichnung Duchert, Werksplan) liegen nicht im Repository; im Netz habe ich keine lesbare Fassung des PE 603 T gefunden. Geprüft ist daher nur Code gegen SCHALTPLAN.md, nicht SCHALTPLAN.md gegen den Plan. Offen bleiben insbesondere: Anschluss der 330 pF, Lage von TSC, ob wirklich alle vier Stufen gleiche Werte haben.

---

## 2. Röhrentyp und Kleinsignalhelfer (gm, ra bei Ua, Ia), Stufenverstärkung von Hand gegen Modell

### Takeaway
Die Stufen sind laut SCHALTPLAN.md je ½ ECC83; `smallSignal` rechnet richtig (Formel, Einheiten, Ableitungen) und die Stufenverstärkung des Netzes stimmt mit der Handrechnung überein. Auffällig ist nur, dass der vorgegebene Arbeitspunkt (120 V, 0,85 mA) mit dem Gitterstromgesetz desselben Röhrenmodells nicht zusammenpasst (B6) und dass der Gitterleitwert beim Gitteranlauf fehlt (B4).

### Cited Findings
- **In Ordnung (bestätigt):** Röhre: „je Kopf ½ ECC83 (V1A, V1B, V2A, V2B)“; der Helfer nutzt `T12AX7` (Dempwolf, dieselben Parameter wie Laney/Loldano). — [SCHALTPLAN.md:41](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md); [wisent_core.hpp:28, 88–90](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- **In Ordnung (bestätigt):** `smallSignal(120 V, 0,85 mA)`: Bisektion über Ug (−5 … +1 V) → Ug = −0,9168 V, gm = 1,3617 mA/V, rp = 73,44 kΩ, gm·rp = 100,00 (= µ des Modells). Numerische Ableitungen des Modells: gm = 1,3617 mA/V, rp = 73,44 kΩ – gleich. `dempwolf` liefert `out[1]` in A/V und `out[2]` in A/V (= S); `rp = 1/out[2]` in Ω; im Netz `o.vccs(…, gm)` in S und `o.r(p, "0", rp)` in Ω – Einheiten stimmig. Iapb = (160 − 120)/47 k = 0,851 mA passt zu Z. 47. — Versuch [a_ss.cpp](/home/claude/scratch/wiedergabe/a_ss.cpp); [b15_core.hpp:75–91](/home/claude/colonade/tonestack/engine/src/b15_core.hpp)
- **In Ordnung (bestätigt):** Vorzeichen der Stromquelle: `o.vccs(p, "0", g, "0", gm)` = Strom gm·u_g von der Anode nach Masse (dk.hpp Z. 97: „g·(v_c − v_d) fließt von a nach b“) → invertierende Stufe. Phase Kopf → Anode im Modell +155° … +167° zwischen 3 und 10 kHz, +136,6° bei 1 kHz (180° minus Nacheilen der Entzerrung). — [dk.hpp:97](/home/claude/colonade/tonestack/engine/src/dk.hpp); Versuch [b_resp.cpp](/home/claude/scratch/wiedergabe/b_resp.cpp)
- **In Ordnung (bestätigt):** Stufenverstärkung von Hand: unbelastet, tiefe Frequenzen µ·Ra/(Ra + rp) = gm·(Ra ∥ rp) = 39,0 (+31,8 dB); Modell Kopf → Anode bei 20–50 Hz +30,9 dB (Last H zieht knapp 1 dB ab). Bei 1 kHz von Hand (Ra ∥ rp ∥ (5 k + 20 nF) ∥ 330 pF, ohne Last H) gm·|Z| = 10,49 (+20,41 dB, Phase 134,8°); Modell +20,15 dB / 136,6° an der Anode, +20,12 dB an H. Kein Kathodenwiderstand → keine Gegenkopplung, kein „mit/ohne Kathodenkondensator“. — Versuche [a_ss.cpp](/home/claude/scratch/wiedergabe/a_ss.cpp), [b_resp.cpp](/home/claude/scratch/wiedergabe/b_resp.cpp)
- **B6 – Auffälligkeit (bestätigt):** Der Plan-Arbeitspunkt verlangt Ug = −0,917 V; an 10 M müssten dafür 92 nA Gitterstrom fließen, das Gitterstromgesetz des Repos (`gridI`) liefert dort 0,2 nA. Mit demselben Röhrenmodell als ganze Stufe gerechnet (Gitteranlauf 10 M, 47 k an 160 V) stellt sich Ug = −0,493 V, Ua = 102,3 V, Ia = 1,228 mA ein, dort gm = 1,711 mA/V, rp = 58,4 kΩ. Die Stufe verstärkt dann bei 1 kHz +1,8 dB mehr als die lineare des Codes; das hebt der Abgleich auf 0,5 V an H (Z. 320) wieder auf. Es bleibt eine Verschiebung des Entzerrer-Pols von 236 Hz auf etwa 256 Hz. Der Code-Kommentar benennt die Wahl („Plan: 120 V an 47 k aus 160 V“), daher kein Fehler. — [wisent_core.hpp:47](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuche [a_ss.cpp](/home/claude/scratch/wiedergabe/a_ss.cpp), [e_level.cpp](/home/claude/scratch/wiedergabe/e_level.cpp)
- Modell gegen Datenblattpunkte (Modellwerte gerechnet): 250 V / −2 V → 1,179 mA, 1,671 mA/V, 59,8 kΩ; 100 V / −1 V → 0,522 mA, 0,962 mA/V, 103,9 kΩ. — Versuch [a_ss.cpp](/home/claude/scratch/wiedergabe/a_ss.cpp)

### Inferences
- Übliche Datenblattangaben der 12AX7 (250 V / −2 V: 1,2 mA, 1,6 mA/V, 62,5 kΩ; 100 V / −1 V: 0,5 mA, 1,25 mA/V, 80 kΩ) habe ich in dieser Sitzung nicht aus einem Datenblatt abgerufen, sondern aus dem Gedächtnis angesetzt. Danach trifft das Modell den 250-V-Punkt auf wenige Prozent, am 100-V-Punkt ist die Steilheit rund 23 % zu klein. Der Arbeitspunkt der Stufe liegt dazwischen; für die Stufe folgt daraus höchstens etwa 1 dB Unsicherheit, die der Abgleich bei 1 kHz ohnehin aufhebt.
- Ein realer Gitteranlauf mit 10 M liegt erfahrungsgemäß näher bei −1 V als bei −0,5 V; das Gitterstromgesetz des Repos ist für kleine Ströme (unter 0,1 µA) offenbar nicht angepasst. Der Plan-Arbeitspunkt (−0,92 V) ist deshalb die plausiblere Wahl; nicht belegt.

### Gaps
- Kein Datenblatt abgerufen (siehe oben); Vergleichswerte ungeprüft.
- Die Planspannung 120 V an der Anode ist nur über SCHALTPLAN.md belegt.

---

## 3. Ist die Linearisierung gerechtfertigt? Pegel am Gitter bei gesättigter Spur und bei schwingender Schleife

### Takeaway
Die Begründung im Code („Pegel im Millivoltbereich“, Z. 122) trifft nach dem eigenen Abgleich nicht zu: am Gitter liegen 50 mV eff beim Planpegel und mehrere hundert Millivolt bei Sättigung und Selbstschwingen. Eine Röhrenstufe (Röhrenmodell des Repos) klirrt bei diesen Pegeln merklich (k2 3–12 % bei 1 kHz), die Verstärkung weicht aber nur um ±2 dB ab – die Linearisierung ist als Vereinfachung vertretbar, ihre Begründung jedoch falsch.

### Cited Findings
- **B5 – Auffälligkeit (bestätigt), Pegel:** |H/EMK| bei 1 kHz = 9,98 → Kopf-EMK beim Planpegel (0,5 V an H, 1 V an der Anode V6A) = 50,1 mV eff. Im ganzen Gerät gemessen (48 kHz, ECHO, Kopf 1, LEVEL 200 mV): 1 kHz, INPUT 0,25, 0 dBFS: 185,5 mV eff, Spitze 341 mV; INPUT 1,0: 207,7 mV eff, Spitze 467 mV; 2,35 kHz: bis 253,5 mV eff; 200 Hz, INPUT 1,0, 0 dBFS: 97,8 mV eff, Spitze 460 mV (steile Flanken der gesättigten Spur nach der Ableitung). Schwingende Schleife (REPEAT, alle Köpfe, LENGTH OF SWELL 1,0, Varispeed 2): 494–525 mV eff, Spitzen 857–890 mV. Unter 1 kHz ist die Gitterspannung praktisch gleich der EMK (Kopf → Gitter −0,05 dB bei 1 kHz). — Versuch [e_level.cpp](/home/claude/scratch/wiedergabe/e_level.cpp); Kommentar [wisent_core.hpp:122](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- **B5, Wirkung (bestätigt mit dem Röhrenmodell des Repos):** Einzelstufe als Röhre (Dempwolf-12AX7 mit Gitterstrom, 10 M, 47 k an 160 V, Last 150 k an H) gegen die lineare Stufe des Codes, 96 kHz:
  - 1 kHz: EMK 50 mV eff → k2 0,93 %, Pegel +1,74 dB; 150 mV → k2 2,77 %, +1,42 dB; 300 mV → k2 6,06 %, +0,66 dB; 500 mV → k2 11,67 %, −0,73 dB; mittlere Gitterspannung wandert von −0,493 auf −0,985 V (Gittergleichrichtung).
  - 100 Hz: 50 mV → k2 4,35 %; 150 mV → 8,52 %; 300 mV → 9,53 %.
  - 50 Hz: 50 mV → k2 8,32 %; 150 mV → 17,9 %; dazu −1,9 dB gegenüber linear schon bei 1 mV (Gitterleitwert, siehe B4).
  — Versuch [e_level.cpp](/home/claude/scratch/wiedergabe/e_level.cpp)
- Dokumentiert ist die Linearität der Kopfstufen in SCHALTPLAN.md Z. 81 („Wiedergabe (Kopfstufen, Matrix, Klangregelung und V4B linear; V3A als Röhre …)“) – als Vereinfachung benannt, ohne Pegelangabe. — [SCHALTPLAN.md:81](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)

### Inferences
- Die Klirrwerte der Röhrenstufe sind eher eine obere Grenze: mein Vergleich arbeitet am Arbeitspunkt des Modells (Gitter bei −0,49 V, Gitterstrom setzt früh ein). Am Plan-Arbeitspunkt (−0,92 V) wäre der Klirr bei 150 mV kleiner. Der hohe Klirr bei 50–100 Hz stammt aus dem Gitterstrom an der hochohmigen Quelle (2,2 nF), nicht aus der Kennlinie der Anode.
- Bei gesättigtem Draht verzerrt das tanh der Trommel ohnehin stärker als die Stufe; hörbar fehlt durch die Linearisierung am ehesten etwas k2 bei lauten Echos und die Pegelbegrenzung der Kopfstufen beim Selbstschwingen (im Modell begrenzt nur Draht und V3A).
- Vorschlag: Kommentar Z. 122 und SCHALTPLAN.md berichtigen (Pegel 50 mV eff beim Planpegel, bis etwa 0,25 V eff bei Sättigung; Linearisierung als bewusste Vereinfachung mit k2 von einigen Prozent). Wer es genauer will, rechnet die vier Stufen als Röhren (8 Tore mehr im Wiedergabenetz) – dann sind B4 und B6 mit erledigt.

### Gaps
- Ob ein echter Wiedergabekopf 50 mV bei 1 kHz liefert, ist offen; die Zahl folgt allein aus der Planangabe „0,5 V an H“ und der Stufenverstärkung 10.
- Nebenbeobachtung außerhalb meines Blocks, nicht untersucht: REPEAT, alle vier Köpfe in beiden Reihen, LENGTH OF SWELL 1,0, Varispeed 1, kurzer 800-Hz-Ton: nach 6–8 s nur noch 0,1 mV eff (48 kHz) bzw. 0,7 mV eff (96 kHz) Kopf-EMK, also kein Dauerschwingen in diesem Lauf.

---

## 4. Frequenzgang einer Stufe (Koppelkondensatoren, Miller, Kopfinduktivität), Wiedergabe-Entzerrung und ihre Zeitkonstanten

### Takeaway
Die Entzerrung (20 nF + TSC an der Anode) sitzt dort, wo SCHALTPLAN.md sie nennt, und ihre Eckfrequenzen stimmen mit der Handrechnung überein. Zwei Dinge stimmen am Eingang der Stufe nicht: die Kopfresonanz ist mit 0,1 H und nur 650 Ω Reihenwiderstand kaum gedämpft und liegt bei 33 kHz (B1/B2), und der Gitterleitwert des Gitteranlaufs fehlt, wodurch der Hochpass 2,2 nF um den Faktor 7 zu tief liegt (B4).

### Cited Findings
- **In Ordnung (bestätigt), Entzerrung:** Quellwiderstand an der Anode Ra ∥ rp = 28,66 k; mit TSC = 5 k: Pol 236,4 Hz (= 1/(2π·20 nF·(28,66 k + 5 k))), Nullstelle 1591,5 Hz (= 1/(2π·20 nF·5 k)), Stufenhöhe 16,56 dB. Modell Kopf → Anode: +30,9 dB (50 Hz), +28,06 dB (236 Hz, also −2,8 dB), +20,15 dB (1 kHz), +17,87 dB (1592 Hz), +15,56 dB (5 kHz): Stufe 15,3 dB, der Rest ist Last durch H. Das ist eine Integration zwischen 236 Hz und 1,6 kHz; darüber steigt die Kopfspannung ungebremst bis zum Abstandsverlust. Die Stellung TSC = Mitte ist in SCHALTPLAN.md Z. 98 als Annahme benannt. — Versuche [a_ss.cpp](/home/claude/scratch/wiedergabe/a_ss.cpp), [b_resp.cpp](/home/claude/scratch/wiedergabe/b_resp.cpp); [SCHALTPLAN.md:44, 98](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- **In Ordnung (bestätigt), Ausgangskopplung:** 10 nF auf die Last an H (TSW 0,5 M ganz offen ∥ 330 k zur Schiene W ∥ je 100 k + 220 k + … der gedrückten Tasten): H/EMK bei 100 Hz +28,42 dB (Kopf ohne Tasten) und +25,37 dB (beide Tasten), bei 50 Hz +26,45 / +21,84 dB. Der Tiefenabfall des Echos unter etwa 150 Hz kommt also aus den Planwerten, nicht aus einem Rechenfehler. — Versuch [b_resp.cpp](/home/claude/scratch/wiedergabe/b_resp.cpp)
- **B4 – Auffälligkeit (bestätigt durch Rechnung mit dem Röhrenmodell des Repos):** Die lineare Stufe hat am Gitter nur 10 M (Z. 125); `smallSignal` liefert gm und rp, aber keinen Gitterleitwert. Bei Gitteranlauf arbeitet das Gitter im Anlaufstrom: mit `gridI` und 10 M ergibt sich Ug = −0,493 V, Ig = 49 nA, dynamischer Gitterwiderstand 1,56 MΩ, Eingangswiderstand 1,35 MΩ → Hochpass mit 2,2 nF bei 53,5 Hz statt 7,2 Hz: −3,3 dB bei 50 Hz, −1,1 dB bei 100 Hz, −0,3 dB bei 200 Hz. Gegenprobe mit der Röhrenstufe im Zeitbereich: bei 50 Hz / 1 mV liegt sie −1,92 dB unter der linearen Stufe, obwohl sie bei 1 kHz +1,79 dB darüber liegt (Differenz 3,7 dB). Vorschlag: `smallSignal` um den Gitterleitwert am Arbeitspunkt erweitern und als Widerstand Gitter–Masse einsetzen, oder die Vereinfachung in SCHALTPLAN.md nennen. — [wisent_core.hpp:88–90, 125](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuche [a_ss.cpp](/home/claude/scratch/wiedergabe/a_ss.cpp), [e_level.cpp](/home/claude/scratch/wiedergabe/e_level.cpp), [f_L.cpp](/home/claude/scratch/wiedergabe/f_L.cpp)
- **B1, analoger Teil (bestätigt):** Kopf 0,1 H mit 220 pF + Miller-Kapazität schwingt bei 33,15 kHz; gedämpft wird nur durch 650 Ω in Reihe (und 10 M parallel): Überhöhung am Gitter +26,8 dB, an H +41,4 dB = 21,5 dB über dem 1-kHz-Wert. Im Hörbereich hebt das die Höhen analog nur mäßig: Kopf → Gitter +0,79 dB bei 10 kHz, +1,95 dB bei 15 kHz, +3,89 dB bei 20 kHz. — Versuch [b_resp.cpp](/home/claude/scratch/wiedergabe/b_resp.cpp); [wisent_core.hpp:46, 125](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- **B2 – wahrscheinlich Fehler in der Annahme (Wert vermutet, Folgen bestätigt):** SCHALTPLAN.md Z. 95 nennt 0,1 H ausdrücklich als Annahme. Hinweis des Koordinators aus der Quellenrecherche: Effectrode nenne für Photovox-Wiedergabeköpfe (B2/Export) 900 mH. Setzt man im unveränderten Netz 0,9 H ein, liegt die Resonanz bei 11,04 kHz, 27 dB über dem 1-kHz-Wert (+9,8 dB bei 10 kHz), und die Schleife (REPEAT, ein Kopf) überschreitet 0 dB schon bei LENGTH OF SWELL 0 – bei jeder Geschwindigkeit, auch in der analogen Rechnung. Der Induktivitätswert lässt sich also nicht einfach austauschen: dem Kopfmodell fehlt die Verlustdämpfung (Kern-/Wirbelstromverluste), ohne die jede realistische Induktivität eine viel zu scharfe Resonanz ergibt. — [SCHALTPLAN.md:95](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md); Versuch [f_L.cpp](/home/claude/scratch/wiedergabe/f_L.cpp)
- Effectrode, „Binson Echorec memory system“ (abgerufen, Auswertung durch das Abrufwerkzeug): die Seite nennt für den Wiedergabekopf eine „Impedanz“ im Bereich 600–700 Ω, für den Aufnahmekopf 400–500 Ω, Spalte 10 µm / 5 µm, Photovox als Hersteller des B2-Kopfs; Induktivitätswerte stehen auf dieser Seite nicht. — [Effectrode: Binson Echorec memory system](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system)
- Die Effectrode-Seite „Binson Echorec Head Adjustment“ verweist auf eine eigene Seite „Binson Echorec B2 and Export Head Specifications“; diese konnte ich nicht abrufen. — [Effectrode: Binson Echorec Head Adjustment](https://effectrode.com/?p=14833)

### Inferences
- Die 220 pF parallel zum Kopf sind sehr wahrscheinlich ein Resonanzkondensator zur Höhenanhebung (übliche Technik bei Wiedergabeköpfen). Mit 0,1 H läge die Resonanz bei 33 kHz und der Kondensator hätte im Hörbereich keinen Zweck; mit etwa 0,9 H liegt sie bei 11 kHz. Das stützt den höheren Induktivitätswert unabhängig von der Quelle.
- Wenn Effectrode die 600–700 Ω als Impedanz (bei einer Messfrequenz) und nicht als Gleichstromwiderstand meint, ist auch der Reihenwiderstand 650 Ω des Modells nicht gesichert.
- Vorschlag zu B2 (zusammen mit B1): Kopf als L (Quelle prüfen, etwa 0,9 H) mit Reihenwiderstand und parallelem Verlustwiderstand modellieren, so dass die Resonanzüberhöhung wenige dB beträgt; danach d (31 µm), TF und die Tabelle `loopThreshold` neu abgleichen, weil sich die Schleifenverstärkung in den Höhen ändert.

### Gaps
- Die 900 mH habe ich nicht selbst bestätigen können (drei Effectrode-Seiten abgerufen, keine enthielt Induktivitätswerte; die Spezifikationsseite war nicht erreichbar). Der Wert steht hier nur als Hinweis des Koordinators.
- Güte bzw. Verluste des echten Kopfs: keine Quelle gefunden.
- Ob der Anschluss von 20 nF + TSC (Anode gegen Masse) dem Plan entspricht, ist nur über SCHALTPLAN.md belegt.

---

## 5. Vorzeichen/Phase jeder Stufe und der Kopfspannung

### Takeaway
Alle vier Stufen invertieren gleich, die vier Kopfspannungen haben dasselbe Vorzeichen (positive Ableitung, in SCHALTPLAN.md als Annahme benannt). Innerhalb des Blocks gibt es keinen Vorzeichenfehler.

### Cited Findings
- **In Ordnung (bestätigt):** Stufe invertiert (siehe Abschnitt 2); alle vier Stufen entstehen in derselben Schleife mit denselben Elementen (Z. 124–129), also gleiche Polarität und – bis auf die Matrixlast – gleiche Phase. Phase Kopf → H: +140,5° (Kopf 1) / +145,3° (Kopf 2) bei 1 kHz, +163° … +167° bei 5–10 kHz. — Versuch [b_resp.cpp](/home/claude/scratch/wiedergabe/b_resp.cpp); [wisent_core.hpp:124–129](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- **In Ordnung (dokumentierte Annahme):** „Vorzeichen: positive Ableitung (Polarität der Köpfe im Gerät unbekannt, angenommen)“; die vier Köpfe lesen dieselbe gefilterte Spur `fbuf`, nur verzögert – gleiche Polarität für alle. `wisenttest pattern` prüft das Vorzeichen mit einer Rampe. — [SCHALTPLAN.md:88](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md); [wisent_core.hpp:252–261](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); [wisenttest.cpp:86–88](/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp)
- **In Ordnung (bestätigt):** Die EMK-Quelle liegt hinter dem Wicklungswiderstand in Reihe mit der Induktivität, das andere Kopfende an Masse (`o.src(ha, 650, …)`, Spule `ha → hb`); `dk::Net::src` = „Spannung hinter r gegen Masse“. Richtige Ersatzschaltung eines Kopfs. — [wisent_core.hpp:125](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); [dk.hpp:94, 102](/home/claude/colonade/tonestack/engine/src/dk.hpp)

### Inferences
- Die Kopfresonanz (B1) dreht die Phase oberhalb der Resonanz um 180° (Modell: +150,7° bei 30 kHz, +4,6° bei 35 kHz). Weil die Trapezregel die Resonanz bei 44,1/48 kHz in den Hörbereich holt, ändert sich dort auch die Phase der Schleife – ein Teil des Fehlers B1.

### Gaps
- Die wahre Polarität der Köpfe und damit das Vorzeichen der Rückkopplung im Gerät ist unbekannt (in SCHALTPLAN.md so vermerkt); nicht prüfbar.

---

## 6. Rauschen/Brummen, Randfälle (Denormale, Zustände), Abhängigkeit von der Abtastrate (44,1 gegen 96 kHz)

### Takeaway
Hier liegt der schwerste Befund des Blocks (B1): Die kaum gedämpfte Kopfresonanz liegt analog bei 33 kHz, die Trapezregel bildet sie bei 44,1 kHz auf 16,4 kHz und bei 48 kHz auf 17,4 kHz ab. Dadurch klingt das Echo je nach Abtastrate verschieden, und mit schneller Trommel schwingt die Schleife bei 44,1/48 kHz von selbst mit Vollpegel, bei 96 kHz nicht. Brummen und Röhrenrauschen sind nicht modellt (nur Drahtrauschen der Trommel); Denormale und Zustände sind unauffällig.

### Cited Findings
- **B1 – Fehler (bestätigt), Frequenzgang der Stufe im Zeitbereich:** Impulsantwort Kopf 1 → H, Spitze der Resonanz: 16 420 Hz bei 44,1 kHz, 17 400 Hz bei 48 kHz, 25 240 Hz bei 96 kHz, 30 360 Hz bei 192 kHz Netzrate; jeweils +41,4 dB (analog 33 140 Hz). |H/EMK| gegen die analoge Rechnung: bei 15 kHz +22,59 dB (44,1 kHz) / +20,42 dB (48 kHz) / +17,33 dB (96 kHz) statt +16,93 dB; bei 10 kHz +0,37 / +0,29 / +0,05 dB; bis 5 kHz gleich auf 0,01 dB. Die Abweichung entspricht genau der Frequenzverzerrung der Trapezregel (analoge Antwort bei fs/π·tan(πf/fs) trifft den Zeitbereich auf 0,01 dB). — Versuch [b_resp.cpp](/home/claude/scratch/wiedergabe/b_resp.cpp); Trapezregel in [dk.hpp:3, 161–162](/home/claude/colonade/tonestack/engine/src/dk.hpp)
- **B1, Echo bei Netzdrehzahl (bestätigt, Zeitbereich, ECHO Kopf 1, Sinus −46 dBFS):** Echo je Eingang bei 1 kHz −5,8 dB bei allen Raten; bei 16 420 Hz −2,3 dB (44,1 kHz) gegen −16,7 dB (48 kHz) gegen −22,9 dB (96 kHz); bei 17 400 Hz −28,9 / −5,7 / −25,8 dB. Das Echo hat also bei 44,1 kHz eine Spitze bei 16,4 kHz, die 3,5 dB über dem 1-kHz-Echo liegt und 20 dB über dem Wert bei 96 kHz; bei 48 kHz liegt sie bei 17,4 kHz. — Versuch [d2_time.cpp](/home/claude/scratch/wiedergabe/d2_time.cpp)
- **B1, Schleife mit Varispeed (bestätigt, Vorhersage und Zeitbereich):** Schwelle LENGTH OF SWELL (REPEAT, ein Kopf), analoge Rechnung wie `wisenttest thr` (bis 15 kHz) gegen zeitdiskrete Rechnung (bis 0,49·fs): 44,1 kHz: 1,0× 0,89/0,89; 1,2× 0,75/0,75; 1,4× 0,62/0,63; 1,7× 0,46/**0,25** (16,5 kHz); 2,0× 0,31/**0,00**. 48 kHz: 1,7× 0,46/0,46; 2,0× 0,31/**0,00** (17,3 kHz). 96 kHz: 2,0× 0,31/0,31. Im Zeitbereich (kurzer leiser 1-kHz-Ton, dann Stille, Varispeed 2): bei 44,1 kHz steht nach 1 s ein Dauerton von 16 427 Hz mit −3,2 dBFS eff (Spitze 1,19 FS), bei LENGTH OF SWELL 0,00 wie bei 0,15; bei 48 kHz 17 398 Hz mit −3,0 dBFS (Spitze 1,15 FS), ebenfalls schon bei 0,00; bei 96 kHz klingt alles auf −96 dBFS (LENGTH OF SWELL 0,00) bzw. −93 dBFS (0,15) ab. — Versuche [d_loop.cpp](/home/claude/scratch/wiedergabe/d_loop.cpp), [d2_time.cpp](/home/claude/scratch/wiedergabe/d2_time.cpp)
- **B1, warum die Prüfung es nicht sieht (bestätigt):** `Net1::response` ignoriert die Abtastrate (`(void)fs`, Z. 268) und rechnet die analoge Schaltung; `Core::gains`, die Tabelle `loopThreshold` (Z. 68–70) und `wisenttest thr` (Suche nur bis 15 kHz, Z. 98) beruhen darauf. Die Anzeigen der Seite (Frequenzgang, Echomuster) zeigen deshalb bei 44,1/48 kHz nicht, was der Zeitbereich tut. — [wisent_core.hpp:268, 68–70, 346–347](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); [wisenttest.cpp:95–99](/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp)
- SCHALTPLAN.md beschreibt das Verhalten als gewollt: „Sie [V3A] begrenzt den Echopegel, wenn die Schleife schwingt (mit Varispeed schnell und hell: Spitzen bis etwa +8 dBFS statt unbegrenzt)“ und nennt als Schwelle bei 2,0× den Wert 0,31. — [SCHALTPLAN.md:81, 91](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- **In Ordnung (bestätigt): kein Brummen, kein Röhrenrauschen.** Die vier Stufen sind lineare Elemente ohne Rauschquelle; Anodenspannungen ideal. Einziges Rauschen: `drum.hiss = 4e-5 · isat` (weißes Drahtrauschen vor der Ableitung, Z. 239, 320), dokumentiert in SCHALTPLAN.md Z. 87. — [wisent_core.hpp:239, 320](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); [SCHALTPLAN.md:84, 87](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- **In Ordnung (bestätigt): Denormale.** Die Plugins setzen FTZ/DAZ bzw. FPCR-FZ (`DenormGuard`); außerdem hält das Drahtrauschen die Kopfspannungen dauernd über null, solange die Trommel läuft. — [platform.hpp:1–10](/home/claude/colonade/tonestack/engine/clap/platform.hpp)
- **In Ordnung (bestätigt): Zustände.** `Core::init` baut das Wiedergabenetz neu (`pb.fresh()`), schwingt bei 8 kHz ein und überträgt die Kondensatorspannungen (`carry`, Spulenströme 0 – die Kopfspulen führen keinen Gleichstrom, richtig). `drum.clear()` löscht nur die Spur, nicht die Kondensatoren der Stufen; bei Zeitkonstanten von höchstens 22 ms (10 M · 2,2 nF) ohne Belang. — [wisent_core.hpp:271–274, 303–316, 234](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)

### Inferences
- B1 ist ein Fehler des Modells und kein Verhalten des Geräts: dieselbe Schaltung liefert je nach Abtastrate einen anderen Klang und eine andere Stabilitätsgrenze; die Tabelle `loopThreshold` und die Angabe 0,31 in SCHALTPLAN.md gelten nur ab 88,2 kHz. Betroffen sind 44,1 und 48 kHz (und 176,4/192 kHz nicht, weil dort intern mit 88,2/96 kHz gerechnet wird). Erreichbar ist der Bereich im Betrieb: Varispeed geht bis 2×, mit 60 Hz Netz genügt schon Varispeed 1,42 für 1,7×.
- Die in SCHALTPLAN.md Z. 81 beschriebenen „Spitzen bis etwa +8 dBFS“ bei schneller, heller Schleife könnten ganz oder teilweise dieses Artefakt sein (vermutet; bei welcher Abtastrate und Frequenz der Wert gemessen wurde, steht nicht da).
- Auch bei Netzdrehzahl ist B1 hörbar bzw. messbar: das Drahtrauschen und Zischlaute bekommen bei 44,1 kHz eine schmale Spitze bei 16,4 kHz (Echo dort lauter als bei 1 kHz).
- Vorschläge zu B1, in dieser Reihenfolge:
  1. Kopf realistisch dämpfen (Verlustwiderstand parallel zur Spule bzw. zum Kopf; zusammen mit B2 die Induktivität klären). Ist die Überhöhung nur noch wenige dB, wird die Verschiebung der Resonanz unkritisch.
  2. Solange die Resonanz über etwa 0,4·fs liegt: das Wiedergabenetz mit der doppelten Rate rechnen (die Trommel liefert die Kopfspannungen bei fs < 88 kHz ohnehin mit 2·fs; die Halbbänder `dnE` kämen dann hinter die Stufen) oder L und 220 pF bei diesen Raten aus dem Netz nehmen und den flachen Höhenanstieg (unter +2 dB bis 15 kHz) hinnehmen.
  3. Prüfung ergänzen: `wisenttest thr` bis 0,49·fs und mit der zeitdiskreten Antwort (analoge Antwort bei fs/π·tan(πf/fs) für beide Teilnetze) rechnen; dazu ein Zeitbereichstest „Varispeed 2, LENGTH OF SWELL 0, bleibt still“ bei 44,1, 48 und 96 kHz und ein Vergleich des Echo-Frequenzgangs 44,1 gegen 96 kHz bis 18 kHz.
  4. `Net1::response` die Abtastrate tatsächlich verwenden lassen (Frequenz vorverzerren), damit Anzeigen und Tabellen dem Zeitbereich entsprechen.

### Gaps
- Ich habe nicht geprüft, ob sich B1 auch im WebAssembly-Kern und in der Seite gleich äußert (gleicher Quelltext, daher zu erwarten).
- Wie stark der echte Kopf bei seiner Resonanz überhöht, ist unbekannt (siehe Abschnitt 4); davon hängt ab, wie die Höhen des Echos im Original wirklich aussehen.
