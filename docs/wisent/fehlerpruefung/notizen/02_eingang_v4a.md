# Block 02: Eingangsstufe (Buchse, V4A, Trocken-Abgriff TD, 100 k ∥ 820 pF → INPUT 0,5 M)

Geprüft am 2026-12-11. Repository nur gelesen. Eigene Messprogramme: `/home/claude/scratch/eingang/e1.cpp` … `e5.cpp` (binden `engine/src/wisent_core.hpp` per absolutem Pfad ein, `g++ -O2 -std=c++17`). Pläne zum Vergleich: PDF von smemmusic.ch (4 Seiten: Nachzeichnung Duchert, Werksplan PE 603 TU vom 1-8-69, „Wiring diagram of the P.E. 603-T Echorec", „Wiring diagram of the P.E. 603 Echorec"), lokal unter `/home/claude/scratch/eingang/dl/smem.pdf`.

Kurzfassung: **Kein Fehler (falscher Wert, falscher Knoten, falsche Einheit) im Block gefunden.** Netzliste, Bauteilwerte und SCHALTPLAN.md stimmen mit der Nachzeichnung überein, das Modell rechnet, was die Handrechnung ergibt. Es bleiben sechs Auffälligkeiten (A1–A6), davon drei im Code (Eichung hängt von der Reglerstellung beim Einrichten ab; Rauschteppich aus der Newton-Toleranz; Stufen beim Drehen von INPUT), drei in der Deutung des Plans (Zuordnung der 0,04 V; Buchse 7; Arbeitspunkt 68 V statt 80 V).

Einstufungen: Fehler / wahrscheinlich Fehler / Auffälligkeit / in Ordnung. „bestätigt" = selbst gerechnet oder gemessen, „vermutet" = Deutung ohne Beleg.

Befundliste (Details in den Abschnitten):

| Nr. | Stelle | Befund | Einstufung |
|---|---|---|---|
| A1 | `engine/src/wisent_core.hpp:303-304, 321` | Eichung `gOut` („trocken = Eingang") wird mit den Reglerstellungen beim Einrichten gerechnet; gleiche Stellungen ergeben je nach Vorgeschichte bis 0,21 dB anderen Pegel | Auffälligkeit, bestätigt |
| A2 | `engine/src/dk.hpp:278, 342, 364, 389`; `wisent_core.hpp:267` | Newton-Toleranz 1e-5 V am Gitter-Tor, dahinter Verstärkung 50: Störteppich am Abgriff TD etwa 30–40 µV eff. (−57 dB unter einem Signal mit Planpegel, −102 dBFS bei LEVEL 200 mV, −82 dBFS bei LEVEL 20 mV) | Auffälligkeit, bestätigt |
| A3 | `wisent_core.hpp:72-74, 31, 106` | INPUT gleitet in Schritten von 0,01 je 32 Abtastwerte; mit der logarithmischen Kennlinie sind das oben bis 3,6 % Pegelsprung je Schritt (gemessen: Sprung 0,2 V bei 4,5 V Spitze am Mischer) | Auffälligkeit, bestätigt |
| A4 | `docs/wisent/SCHALTPLAN.md:29-32, 99`; `wisent_core.hpp:37-38, 62` | „0,04 V" steht in beiden Werksplänen neben der Buchse unter den 4,7 k, nicht am Schleifer von TD; die Stellung 0,87 ist damit eine Annahme (im Dokument als unsicher vermerkt) | Auffälligkeit, Lesart vermutet |
| A5 | `SCHALTPLAN.md:28`; `wisent_core.hpp:39, 105` | Buchse 7 (4,7 k von Knoten 6): gleiches Zeichen wie die Buchse „Echo off"; Zweck unbekannt, im Modell offen (pegelmäßig schlüssig). `Parts::rsh` wird nirgends benutzt | Auffälligkeit, vermutet / toter Parameter bestätigt |
| A6 | `wisent_core.hpp:28, 102`; `SCHALTPLAN.md:25` | Anode V4A 67,8 V statt 80 V (Plan); Ursache ist die Anlaufvorspannung −0,343 V des Gitterstrom-Gesetzes, der Planwert entspräche etwa −0,5 V | Auffälligkeit, bestätigt (innerhalb Röhrenstreuung und der Prüftoleranz ±15 V) |
| – | `wisent_core.hpp:35-39, 95, 102-106` | Werte, Einheiten, Knoten, Poti-Richtung, Anschläge, Großsignal, Gleichspannung, Rang-1-Nachführung | in Ordnung, bestätigt |

## Stimmen Bauteilwerte und Verbindungen der Netzliste mit SCHALTPLAN.md (und der Nachzeichnung) überein?

### Takeaway
Ja. Alle zwölf Bauteile des Blocks stehen mit richtigem Wert, richtiger Einheit und am richtigen Knoten in der Netzliste; SCHALTPLAN.md gibt die Nachzeichnung richtig wieder. Einzige Unsauberkeit: `Parts::rsh` (4,7 k) ist deklariert, aber unbenutzt (bewusst offen).

### Cited Findings
- Nachzeichnung (Seite 1 des PDF, Ausschnitt oben links): Buchse „Input" → 47 K gegen Masse → 47 nF → Gitter (Stift 2) mit 1 M gegen Masse; Kathode (Stift 3) direkt an Masse; Anode (Stift 1) über 100 K an Schiene 3, „80 V"; Anode → 47 nF → Knoten „0,06 V 1 kHz"; dort 1 M (Trimmer, Fuß an Masse, Schleifer → „0,04 V" → 330 K), 820 pF ∥ 100 K nach Knoten 6; Knoten 6 → 4,7 K → Buchse 7 und → 0,5 M „Input" (Fuß an Masse), Schleifer → 10 nF → Gitter V5A (Stift 2, 1 M gegen Masse), Kathode 560 Ω, Anode gemeinsam mit V5B an 47 K nach Schiene 2. — [smemmusic.ch, binson_pe603t_echorec.pdf](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Dieselbe Schaltung im Werksplan „Wiring diagram of the P.E. 603-T Echorec" (Seite 3; Kondensatoren dort als „47 K" = 47 000 pF, Poti „0,5 B"). — [smemmusic.ch, binson_pe603t_echorec.pdf](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- SCHALTPLAN.md nennt dieselben Werte: „Buchse mit 47 k gegen Masse, 47 nF, 1 M → V4A", „Anode 100 k an B+3 (160 V), Kathode an Masse", „TD 1 M → 330 k → Mischpunkt (47 k gegen Masse)", „100 k ∥ 820 pF → Knoten 6 → INPUT 0,5 M → 10 nF → V5A". — `/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md:24-28`
- Werte im Code: `rin = 47e3, cin = 47e-9, rg4 = 1e6, ra4 = 100e3, c41 = 47e-9, ptd = 1e6, td = 0.87` und `rpre = 100e3, cpre = 820e-12, rsh = 4.7e3, pin = 0.5e6, c5a = 10e-9, rg5a = 1e6`; `b3 = 160`; `rdry = 330e3, rmx = 47e3`. Alle Einheiten stimmen (kΩ/MΩ, nF/pF). — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:37, 39, 53, 56`
- Netzliste: `o.src("in", 1.0, RU_IN); o.r("in","0",rin); o.c("in","g4",cin); o.r("g4","0",rg4); h.tri(K_AX7,"g4","p4","0"); o.r("B3","p4",ra4)`; `o.c("p4","p1",c41); h.pot("p1","dry","0",ptd,clamp01(s.dry)); o.r("dry","0",rdry+rmx)`; `o.r("p1","n6",rpre); o.c("p1","n6",cpre)`; `h.pot("n6","iw","0",pin,taperA(clamp01(s.input))); o.c("iw","g5a",c5a); o.r("g5a","0",rg5a)`. Topologie wie in der Nachzeichnung. — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:102-106`
- Poti-Richtung: `pot(a,w,b,R,x)` legt `R·(1−x)` zwischen oberes Ende und Schleifer und `R·x` zwischen Schleifer und Fuß, jeweils mindestens 1 Ω; x = 1 ist also „ganz auf" (Schleifer am oberen Ende). — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:95`
- Röhre: Tore (Gitter–Kathode, Anode–Kathode), dazu `cgk = 1.6e-12`, `cga = 1.7e-12`; Gitterstrom ist Teil des Röhrenmodells (`triodeD` ruft `gridI`). — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:94, 55`; `/home/claude/colonade/tonestack/engine/src/b15_core.hpp:47-58, 93-94`
- `rsh` kommt außer in der Deklaration nirgends vor (Kommentar in Zeile 105: „4,7 k von n6 führt zur Buchse 7 (offen)"). — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:39, 105`
- Kennlinie INPUT: `taperA(x) = (b^x − 1)/(b − 1)` mit b = (1/0,15 − 1)²; nachgerechnet taperA(0) = 0, taperA(0,25) = 0,0444 (−27,1 dB), taperA(0,5) = 0,15, taperA(1) = 1; Messung e1 druckt dieselben Werte. — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:31`; `/home/claude/scratch/eingang/e1.cpp`

### Inferences
- Kein Wert vertippt, kein Element fehlt, keines hängt am falschen Knoten (bestätigt durch Vergleich Zeile für Zeile).
- Die Quelle ist im Modell ideal (1 Ω hinter der Spannung): die 47 k an der Buchse wirken dadurch nicht (Teiler 47 k/(47 k + 1 Ω)). Die Belastung eines Tonabnehmers durch 47 k, den Gitterstrom und die Miller-Kapazität (1,6 pF + 1,7 pF · 51 ≈ 88 pF, Handrechnung) ist damit nicht abgebildet. Das liegt in der Natur eines Plugins mit Spannungseingang und ist kein Fehler.
- Die Buchse „Premixer" (Stereoklinke: ein Kontakt parallel zum Eingang, der andere am Schleifer von VOLUME, laut Nachzeichnung) fehlt im Modell; ohne Stecker ohne Wirkung.

### Gaps
- Die Kennbuchstaben „A" = linear, „B" = logarithmisch (ältere europäische Kennzeichnung, so in SCHALTPLAN.md:101-102 angenommen) habe ich nicht an einer unabhängigen Quelle geprüft. Im Werksplan lese ich für INPUT „0,5 B"; das passt zur Annahme (Pegelsteller logarithmisch), ist aber kein Beweis.
- Die Werkspläne sind nur als grobe Scans verfügbar; einzelne Ziffern (z. B. „820 pF") sind dort nur mit Kenntnis der Nachzeichnung lesbar.

## Sind die Werte in SCHALTPLAN.md für eine ECC83-Eingangsstufe dieses Geräts plausibel (Vergleich mit dem Netz)?

### Takeaway
Ja, die Werte sind schlüssig und decken sich mit drei unabhängigen Zeichnungen. Zwei Stellen der Deutung sind unsicher: die Zuordnung der „0,04 V" (A4) und der Zweck der Buchse 7 (A5).

### Cited Findings
- Der Werksplan des PE 603 TU (1-8-69, Seite 2 des PDF) zeigt für V4A dieselbe Beschaltung (47 KΩ, 47 KpF, 1 MΩ, Kathode an Masse, 100 KΩ), dort mit Schiene 3 = 170 V, etwa 83 V an der Anode und den Pegelangaben 10 bzw. 15 mV an den Eingängen und 600 mV an der Anode (soweit im Scan lesbar). Das entspricht einer Verstärkung von 40 bis 60. — [smemmusic.ch, binson_pe603t_echorec.pdf](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- A4: In der Nachzeichnung steht „0,04 V" an der Leitung vom Schleifer des 1-M-Trimmers. In beiden Werksplänen (Seite 3: PE 603-T, Seite 4: PE 603) steht „0,04 v" dagegen unmittelbar neben dem Buchsensymbol am Fuß der 4,7 k, rechts vom Trimmer; die Schleiferleitung verläuft links vom Trimmer. — [smemmusic.ch, binson_pe603t_echorec.pdf](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- SCHALTPLAN.md vermerkt die Unsicherheit selbst: „Die 0,04 V sind nur in der Nachzeichnung dem Abgriff TD zugeordnet; im Werksplan ist die Stelle nicht eindeutig." — `/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md:31-32`
- Gegenprobe für die andere Lesart (0,04 V = Leerlaufspannung an Buchse 7 = Knoten 6): Das Modell ergibt bei 1 kHz n6/p1 = 0,861 (INPUT 0,25) bis 0,796 (INPUT 1), also 0,052 bis 0,048 V bei 0,06 V hinter V4A; das trifft 0,04 V auch nicht. — `/home/claude/scratch/eingang/e1.cpp` (Ausgabe „n6/p1")
- A5: Das Zeichen am Fuß der 4,7 k (Punkt mit Bogen, Bogen an der Masseschiene) ist dasselbe wie bei der Buchse „Echo off" unter VOLUME; in der Nachzeichnung trägt es die unterstrichene Nummer 7. — [smemmusic.ch, binson_pe603t_echorec.pdf](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- SCHALTPLAN.md: „Die 4,7 k an Knoten 6 führen zur Buchse 7 und sind im Modell offen." — `/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md:28`
- Planpegel: 0,06 V hinter V4A, 0,8 V am Mischer, 0,2 V am Gitter V6A, 1 V an der Anode V6A (alle 1 kHz). — [smemmusic.ch, binson_pe603t_echorec.pdf](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)

### Inferences
- Zu A4 (vermutet): Nach der Lage in den Werksplänen gehört „0,04 v" eher zur Buchse als zum Schleifer. Dann gäbe es für TD gar keinen Planwert, und 0,87 wäre eine freie Grundstellung. Folge im Modell: nur die Grundstellung des Reglers DRY und der Bezug der Eichung; DRY ganz auf wäre +3,16 dB (gemessen, e3). Kein Codefehler; Vorschlag: in SCHALTPLAN.md:29-32 ergänzen, dass die Angabe in beiden Werksplänen an der Buchse unter den 4,7 k steht.
- Zu A5 (vermutet): Buchse 7 ist eine Buchse zwischen 4,7 k und Masse, vermutlich ein Hilfsein- oder -ausgang auf Knoten 6. Mit offenem Kontakt ist das Modell richtig. Die Pegel stützen „offen": Wären die 4,7 k an Masse, läge Knoten 6 bei tiefen Frequenzen 27 dB tiefer (4,7/104,7, Handrechnung), und 0,8 V am Mischer wären mit einer Mischerstufe nicht erreichbar; offen ergeben 0,06 V · 0,80 · etwa 20 (Mischer, Handschätzung) rund 1 V gegen 0,8 V im Plan.
- Die Verstärkung 50 des Modells liegt in der Spanne 40–60 des TU-Plans; aus 0,06 V folgen 1,2 mV am Eingang (SCHALTPLAN.md:106 sagt „etwa 1 mV", passt).

### Gaps
- Zweck der Buchse 7 nicht geklärt (keine Beschreibung gefunden; radiomuseum.org und smemmusic.ch nennen keine Buchsenbelegung).
- 12AX7-Datenblattwerte (µ = 100; 100 V/−1 V/0,5 mA; 250 V/−2 V/1,2 mA; Cga 1,7 pF, Cgk 1,6 pF) habe ich aus dem Gedächtnis verwendet und nicht online nachgeschlagen.

## Arbeitspunkt, Verstärkung und Eckfrequenzen: Handrechnung gegen Modell

### Takeaway
Modell und Handrechnung stimmen überall auf wenige Zehntel Prozent überein. Der Arbeitspunkt liegt mit 67,8 V an der Anode 12 V unter dem Planwert (A6), die „Höhenanhebung" 100 k ∥ 820 pF ist eine Kuhschwanz-Anhebung von nur 1,6 dB.

### Cited Findings
- Arbeitspunkt im Modell (Aufnahme-Teilnetz, 96 kHz, 4 s eingeschwungen): Ug = −0,3430 V, Ua = 67,78 V, Ia = 0,922 mA, Gitterstrom 0,343 µA; Steilheit 1,436 mA/V, Innenwiderstand 69,6 kΩ, µ = 100; Gitterleitwert 4,39 µS (228 kΩ). — `/home/claude/scratch/eingang/e1.cpp`
- Handrechnung Anlaufvorspannung mit dem Gitterstrom-Gesetz I = 6,177e-4 · (ln(1 + e^(9,901·U))/9,901)^1,314 und 1 MΩ: Gleichgewicht bei U ≈ −0,343 V. Anodenstrom nach Dempwolf (G = 2,019e-3, C = 2,029, µ = 100, γ = 1,26) bei Ua = 68 V, Ug = −0,34 V: 0,93 mA = (160 − 68)/100 k. Stimmt mit der Messung. — `/home/claude/colonade/tonestack/engine/src/b15_core.hpp:48, 75-91`; `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:28`
- SCHALTPLAN.md: „Plan: Anode 80 V; Modell 68 V." Die Prüfung lässt ±15 V zu. — `/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md:25`; `/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp:28`
- Verstärkung bei 1 kHz (INPUT 0,25, DRY 0,87): Modell 50,07 (33,99 dB), Phase −179,3°. Handrechnung: Last = TD (130 k + 870 k ∥ 377 k = 393 k) ∥ (100 k + 500 k) = 237,5 k; mit 100 k Anodenwiderstand 70,4 k; µ · 70,4/(70,4 + 69,6) = 50,3. — `/home/claude/scratch/eingang/e1.cpp`
- Eingangshochpass: Modell −3 dB bei etwa 18 Hz (g4: −2,64 dB bei 20 Hz, −5,21 dB bei 12 Hz). Handrechnung: 47 nF mit 1 M ∥ 228 k = 186 k → 18,2 Hz. Ohne Gitterleitwert wären es 3,4 Hz. — `/home/claude/scratch/eingang/e1.cpp`
- Koppelkondensator hinter der Anode: p1/p4 bei 12 Hz −3,82 dB; Handrechnung 1/(2π · 47 nF · 237,5 k) = 14,3 Hz → −3,83 dB bei 12 Hz. — `/home/claude/scratch/eingang/e1.cpp`
- 100 k ∥ 820 pF in 0,5 M: Modell n6/p1 = −1,58 dB bei tiefen Frequenzen, −0,86 dB bei 1941 Hz, −0,02 dB bei 20 kHz (INPUT klein). Handrechnung: 500/600 = −1,58 dB; Nullstelle 1/(2π · 100 k · 820 pF) = 1941 Hz, Pol 1/(2π · 83,3 k · 820 pF) = 2329 Hz. — `/home/claude/scratch/eingang/e1.cpp`
- INPUT ganz auf: n6/p1 = −2,28 dB bei 300 Hz (500 k ∥ 1 M = 333 k; 333/433 = −2,28 dB), bei 20 kHz −0,38 dB (kapazitiver Teiler 820 pF gegen etwa 37 pF Eingangskapazität von V5A). Hochpass 10 nF/1 M am Gitter V5A: g5a/iw −0,15 dB bei 100 Hz. — `/home/claude/scratch/eingang/e1.cpp`
- Trockener Weg des ganzen Geräts (Kleinsignal, DRY 0,87): 20 Hz −5,25 dB, 41 Hz −1,41 dB, 82 Hz −0,33 dB, 5 kHz −0,13 dB, 16 kHz −0,66 dB (enthält die Ausgangsstufe, die nicht zu diesem Block gehört). — `/home/claude/scratch/eingang/e3.cpp`

### Inferences
- Zu A6 (bestätigt, Handrechnung): Mit demselben Triodenmodell entspricht der Planwert 80 V bei 160 V einer Gittervorspannung von etwa −0,5 V; der TU-Plan (83 V bei 170 V) führt auf denselben Wert. Das Gitterstrom-Gesetz des Modells (an einer einzelnen 12AX7 gemessen, Kommentar b15_core.hpp:25-27) liefert mit 1 MΩ nur −0,34 V. Folge: 0,12 mA mehr Ruhestrom, Gitterstrom setzt etwa 0,15 V früher ein. Auf Verstärkung und Frequenzgang wirkt das kaum. Vorschlag: so lassen oder den Maßstab `gs` des Gitterstroms für V4A so wählen, dass die Anode auf etwa 78–80 V kommt; in SCHALTPLAN.md die Ursache der Abweichung nennen.
- Der Hochpass bei 18 Hz am Eingang entsteht aus dem Gitterleitwert einer Stufe mit Anlaufvorspannung und ist physikalisch plausibel (Steigung des Gitterstroms 13/V · 0,343 µA). Er gilt für die ideale Quelle des Modells.
- Die Bezeichnung „Höhenanhebung" für 100 k ∥ 820 pF ist richtig, der Hub beträgt aber nur 1,6 dB (2,3 dB bei INPUT ganz auf).

### Gaps
- Kein Messwert eines echten Geräts für die Gittervorspannung von V4A; der Wert −0,5 V folgt nur aus den Planspannungen und dem Triodenmodell.

## TD-Stellung 0,87 (0,869) unter Last 330 k + 47 k: Nachrechnung und Verwendung

### Takeaway
Die Rechnung stimmt: 2/3 unter 377 k Last ergibt sich bei 0,8686; 0,87 liefert 0,6692. Der Wert ist in Kern, Plugin, WebAssembly und Prüfung einheitlich. Die Eichung selbst hat aber eine Schwäche (A1).

### Cited Findings
- Handrechnung: Schleiferverhältnis = L/(1 − x + L) mit L = x · 0,377/(x + 0,377) (in MΩ) = 2/3 führt auf 2x² − 0,869x − 0,754 = 0, x = 0,8686. Bei x = 0,67: 0,4223; 20·log(0,4223/0,6692) = −4,0 dB. — eigene Rechnung zu `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:37-38`
- Messung im Modell (1 kHz, dry/p1): 0,869 → 0,6675; 0,87 → 0,6692; 0,67 → 0,4223; 0,5 → 0,3006; 1,0 → 1,0000; 0 → 0. — `/home/claude/scratch/eingang/e1.cpp`
- Einheitliche Verwendung: `Parts::td = 0.87`, `Setting::dry = 0.87`, Plugin-Parameter „Dry (trimmer TD)" Grundwert 8,7, WebAssembly `s.dry = k(tgtW[17], 0.87)`; die Prüfung verlangt |Verhältnis − 2/3| < 0,02. — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:37, 62`; `/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp:41`; `/home/claude/colonade/tonestack/engine/wasm/wisent_wasm.cpp:11`; `/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp:30-32`
- Eichung: `init` setzt `s.dry = v.td`, rechnet `gOut = 1/|H(in→dry) · H(dry→out)|` bei 1 kHz und wendet danach `s0` an, falls DRY anders steht. Gemessen: trocken bei DRY 0,87 genau 1,0000 für INPUT 0 / 0,25 / 1; DRY 0,67 → −3,75 dB; DRY 0,5 → −6,60 dB; DRY 1 → +3,16 dB; DRY 0 → −116 dB. — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:303-304, 321, 323`; `/home/claude/scratch/eingang/e3.cpp`
- A1: `gOut` wird mit den übrigen Reglerstellungen von `s0` gerechnet. Gemessen (trocken bei 1 kHz, danach Grundstellung INPUT 0,25 / VOLUME 1 angewendet): eingerichtet in Grundstellung 1,0000; eingerichtet mit INPUT 1: 1,0247 (+0,21 dB); mit VOLUME 0: 1,0202 (+0,17 dB); mit BASS/TREBLE 0: 1,0086 (+0,07 dB). `gOut` selbst: 0,27936 (INPUT 0,25) gegen 0,28624 (INPUT 1). — `/home/claude/scratch/eingang/e4.cpp` Teil (c); `/home/claude/scratch/eingang/e3.cpp` Teil (b)
- Das Plugin richtet beim Aktivieren mit den aktuellen Reglerwerten ein (`core->init(sr, pl->cur, …)`). — `/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp:135`
- Last am Schleifer: Modell 330 k + 47 k = 377 k fest; im Gerät 330 k + 47 k ∥ (330 k + Quelle am VOLUME-Schleifer) = 371 bis 375 k. Verhältnis dann 0,6668 bis 0,6682 statt 0,6692 (höchstens 0,03 dB). — eigene Rechnung zu `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:104, 143`
- Dokumentierte Auftrennung: „Übergabe: Abgriff TD (trocken; in der Aufnahme mit 330 k + 47 k belastet, wie am Mischpunkt fast an Masse)". — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:78-80`

### Inferences
- Zu A1 (bestätigt): Dieselben Reglerstellungen klingen je nach Stellung beim Aktivieren bis 0,21 dB verschieden laut (trocken und Echo gemeinsam, weil `gOut` alles skaliert). „Trocken = Eingang" gilt nur für die Stellung beim Einrichten. Vorschlag: `gOut` in `init` mit einer festen Bezugsstellung rechnen (Grundwerte von `Setting`, `dry = v.td`), unabhängig von `s0`.
- Hinweis über den Block hinaus (bestätigt gemessen, gehört zur Wiedergabe): Die Kopfempfindlichkeit `drum.kh` wird ebenfalls im Zustand beim Einrichten gerechnet (`pb.response(…, "h0")`, Zeile 318-320); mit allen acht Kopftasten gedrückt ist sie 1,37 dB größer als in Grundstellung (0,2544 gegen 0,2172). Der Echopegel hängt also von den Tasten beim Aktivieren ab. Bitte im Block Wiedergabe/Trommel bewerten.
- Die Angabe „4 dB" in SCHALTPLAN.md:30-31 und 99-100 ist gerundet richtig: Verhältnis trocken/Echo −4,0 dB; der trockene Pegel alter Projekte mit DRY 6,7 liegt 3,75 dB tiefer.
- Folgen der Auftrennung in zwei Teilnetze (Schätzung von Hand, nicht im Modell gemessen): Im Wiedergabenetz fehlt der Quellwiderstand des Schleifers (etwa 141 k) hinter den 330 k; das Echo am Mischpunkt ist dadurch 0,29 dB zu leise. Die Rückwirkung vom Mischpunkt auf p1 (etwa −23 dB, von dort über INPUT wieder in die Aufnahme) entfällt. Beides ist klein und als Näherung vermerkt; die Begründung trägt.

### Gaps
- Ob die Planangabe 0,04 V überhaupt zum Schleifer gehört, bleibt offen (siehe A4).

## INPUT-Poti: Bereich, Kennlinie, Anschläge, Glätten

### Takeaway
Anschläge und ungültige Werte sind sauber abgefangen (kein Teilen durch null, keine singuläre Matrix, keine Newton-Fehlschläge). Das Gleiten arbeitet mit festen Schritten von 0,01 der Reglerstellung; wegen der logarithmischen Kennlinie sind die Pegelstufen im oberen Bereich bis 3,6 % groß (A3).

### Cited Findings
- Anschläge: `pot` begrenzt beide Teilwiderstände auf mindestens 1 Ω, `Net::r` zusätzlich auf 1 mΩ; `clamp01` begrenzt auf 0 … 1 und setzt nicht endliche Werte auf 0,5. — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:33, 95`; `/home/claude/colonade/tonestack/engine/src/dk.hpp:100`
- Messung am ganzen Kern (48 kHz, 1 kHz mit 20 mV Spitze, 1 s): INPUT 0, 1, NaN, −3, 7, 1e-9, 1 − 1e-12: beide Netze übersetzt, Ausgang endlich, 0 Newton-Fehlschläge. Mischer (r1) bei INPUT 0: 0,4 µV Spitze (Rest −114 dB über 1 Ω/500 k), bei INPUT 1: 15,4 V, bei NaN wie 0,5 (2,86 V). — `/home/claude/scratch/eingang/e3.cpp` Teil (a)
- Rang-1-Nachführung des Übersetzers (Sherman-Morrison) über INPUT 0 … 1 und DRY 0 … 1 in 0,01-Schritten: größte relative Abweichung der Systemmatrizen gegen volle Inversion 1e-13; an den Anschlägen (Widerstand unter 10 Ω) rechnet er voll. — `/home/claude/scratch/eingang/e4.cpp` Teil (b); `/home/claude/colonade/tonestack/engine/src/dk.hpp:216`
- Gleiten: `glideTo` ändert jede Stellung um höchstens 0,01 je Aufruf; das Plugin ruft alle 32 Abtastwerte (bei 48 kHz, sonst gleiche Zeit) auf, also etwa 67 ms für den ganzen Weg. — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:71-76`; `/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp:143-146, 162`
- A3, Rechnung: Steigung der Kennlinie bei x = 1 ist ln(b) · b/(b − 1) = 3,58 je Einheit, also 3,6 % Teilerverhältnis (0,3 dB) je Schritt; der erste Schritt 0 → 0,01 springt von −114 dB auf −59 dB (0,00113). — eigene Rechnung zu `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:31`
- A3, Messung: INPUT 0 → 1 → 0 mit Sinus −30 dBFS; größte zweite Differenz am Mischer 0,21 V bei 100 Hz (Sinus allein: 0,0008 V; Spitze 4,5 V) und 0,29 V bei 1 kHz (Sinus allein 0,084 V; Spitze 4,9 V), jeweils kurz vor dem oberen Anschlag (t = 0,065 s). Endlich, 0 Fehlschläge, 14 volle und 186 schnelle Übersetzungen. — `/home/claude/scratch/eingang/e3.cpp` Teil (d)

### Inferences
- Zu A3 (bestätigt): Beim schnellen Drehen oder Automatisieren von INPUT entstehen Stufen bis etwa 4 % der Signalamplitude im Abstand von 32 Abtastwerten (Raster 1,5 kHz), hörbar allenfalls als leises Reglergeräusch während der Bewegung. Vorschlag: für INPUT (und VOLUME, gleiche Kennlinie) kleinere Schritte (z. B. 0,0025) oder die Schrittweite auf das Teilerverhältnis statt auf die Reglerstellung beziehen. Kosten: mehr Übersetzungen während der Bewegung.
- LEVEL (`core->vin`) wird ohne Gleiten gesetzt (wisentplugin.cpp:146); ein Sprung von LEVEL ändert Eingangsskalierung und Ausgangsteilung im selben Abtastwert. Nicht gemessen, daher nur Hinweis.

### Gaps
- Hörbarkeit der Stufen nicht beurteilt (nur Sprunghöhe gemessen).
- Verhalten bei Automation mit Blockgrößen unter 32 Abtastwerten nicht geprüft.

## Randfälle: sehr großer Eingang, Stille/Denormale, Gleichspannung am Eingang

### Takeaway
Gitterstrom ist modelliert, die Übersteuerung verläuft plausibel (weiches, unsymmetrisches Begrenzen mit Verschiebung der Vorspannung), Gleichspannung wird gesperrt, Denormale treten nicht auf. Auffällig ist ein Störteppich aus der Newton-Toleranz, der bei kleinen Signalen weit über der echten Verzerrung liegt (A2).

### Cited Findings
- Großsignal (1 kHz, ideale Quelle, Aufnahme-Teilnetz 96 kHz; Eingangsspitze → mittlere Gitterspannung / Verstärkung des Grundtons / Klirr an der Anode): 1,2 mV → −0,343 V / 50,09 / 0,05 %; 20 mV → −0,344 V / 50,06 / 0,13 %; 63 mV → −0,353 V / 49,97 / 0,42 %; 200 mV → −0,422 V / 49,18 / 1,36 % (k2 −37 dB); 0,5 V → −0,646 V / 46,2 / 4,2 %; 1 V → −1,07 V / 38,5 / 12,9 %; 2 V → −1,98 V / 22,2 / 39,7 %; 20 V → −19,3 V / 1,42; 100 V → −97,2 V / 0,24. Anode zwischen 0,4 V und 155 V, 0 Newton-Fehlschläge, alles endlich. — `/home/claude/scratch/eingang/e2.cpp`
- Nach 0,2 s mit 2 V Spitze kehrt die Gittervorspannung in etwa 100 ms auf −0,343 V zurück (Entladung 47 nF über 1 M und Gitterstrecke). — `/home/claude/scratch/eingang/e2.cpp`
- Ganzer Kern, trocken bei LEVEL 200 mV: Grundton −60 dBFS +0,008 dB, −20 dBFS −0,002 dB, −6 dBFS −0,045 dB, 0 dBFS −0,156 dB, +6 dBFS −0,49 dB. — `/home/claude/scratch/eingang/e3.cpp` Teil (c)
- LEVEL reicht von 20 bis 2000 mV je 0 dBFS (Grundwert 200). — `/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp:40`
- Gleichspannung 0,1 V am Eingang (Sprung): größter Ausschlag am Abgriff TD 3,39 V, nach 2 s Rest 1,4e-8 V; Gitter −0,3430 V, Anode 67,780 V wie in Ruhe. — `/home/claude/scratch/eingang/e2.cpp`
- Stille: nach 12 s (mit Drahtrauschen) und 40 s (ohne Rauschen, Trommel geleert) keine denormalen Zustände in beiden Netzen; Ausgang ohne Rauschen konstant etwa 7e-7 (−123 dBFS). Das Plugin setzt zusätzlich `DenormGuard` und schläft bei Stille. — `/home/claude/scratch/eingang/e3.cpp` Teile (f), (g); `/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp:168-169, 173`
- A2, Messung (Abgriff TD, Rest neben Gleichanteil und Grundton, Effektivwert; Standard-Toleranz gegen `tol = tolX = 1e-10`): 0,2 mV/1 kHz: 2,4e-5 V (−45,7 dB unter dem Grundton) gegen 6,3e-8 V (−97,6 dB); 1,2 mV/1 kHz: 4,0e-5 V (−57,1 dB) gegen 2,3e-6 V (−82,0 dB); 1,2 mV/100 Hz: 3,7e-5 V (−57,4 dB) gegen 7,9e-6 V (−71,0 dB); bei 20 mV sind beide gleich (echte Verzerrung, −57,5 dB). In Stille pendelt der Abgriff mit Standard-Toleranz um ±4,6 µV, mit enger Toleranz steht er (6e-9 V). Mit `tolX = tol = 1e-5` dasselbe Bild wie Standard. Newton-Schritte je Abtastwert in Stille: 1,15 (Standard) gegen 2,5 (eng). — `/home/claude/scratch/eingang/e5.cpp`
- A2, Ursache im Code: Der Löser startet mit linearer Vorhersage der Torspannungen und nimmt eine Gruppe ohne Newton-Schritt an, wenn der Rest unter `tol = 1e-5` V liegt; das Wisent setzt `tol` nicht um. — `/home/claude/colonade/tonestack/engine/src/dk.hpp:278, 342, 364, 389`; `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:267`
- A2, Spitzen: größte Abweichung Standard gegen eng am Abgriff TD etwa 3,3e-4 V, fast unabhängig vom Pegel (50 Hz bis 1 kHz, 0,2 bis 200 mV). — `/home/claude/scratch/eingang/e4.cpp` Teil (a)

### Inferences
- Zu A2 (bestätigt gemessen, Ursache schlüssig): 1e-5 V Restfehler am Gitter-Tor von V4A werden mit der Stufenverstärkung 50 zu etwa 0,5 mV an der Anode. Am Abgriff TD bleibt ein signalabhängiger Störteppich von 30–40 µV eff. Bezogen auf Vollaussteuerung ist das bei LEVEL 200 mV −102 dBFS (Abgriff 6,6 V Spitze bei 0 dBFS), bei LEVEL 20 mV −82 dBFS (eigene Umrechnung). Bezogen auf ein leises Signal ist der Abstand klein: −57 dB bei −44 dBFS, −46 dB bei −60 dBFS. Bei Grundeinstellung praktisch unhörbar, bei kleinem LEVEL und leisem Material grenzwertig. Vorschlag: für das Aufnahme-Teilnetz `rec.run.tol` (und `tolX`) auf etwa 1e-7 setzen und Rechenzeit sowie Bitgleichheit der Prüfungen neu bewerten; gemessen kostet das in Ruhe etwa einen Newton-Schritt je Abtastwert zusätzlich.
- Die Übersteuerung ist für eine Stufe mit Anlaufvorspannung plausibel: positive Spitzen laden den 47-nF-Kondensator über die Gitterstrecke, die Vorspannung wandert ins Negative, die Stufe begrenzt weich und erholt sich in etwa 0,1 s. Mit idealer Quelle ist das etwas härter als mit einem hochohmigen Instrument.
- Bei 0 dBFS und LEVEL 200 mV hat schon das trockene Signal 1,4 % Klirr (k2); das ist Eigenschaft der Schaltung, die für Millivolt-Pegel ausgelegt ist, kein Modellfehler.

### Gaps
- Die Messungen zu A2 stammen aus dem Aufnahme-Teilnetz bei 96 kHz (wie im Kern bei 48 kHz mit doppelter Rate); wie viel davon nach dem Halbband und im Echo-Weg am Plugin-Ausgang bleibt, habe ich nicht getrennt gemessen.
- Rechenzeiten ließen sich auf dem Prüfrechner nicht verlässlich messen (stark schwankende Auslastung); eine Verlangsamung durch Denormale habe ich deshalb nur über die Zustände ausgeschlossen, nicht über die Zeit.
- Aliasing von V4A bei starker Übersteuerung nicht gesondert gemessen (SCHALTPLAN.md:135 nennt Werte für das ganze Gerät).
