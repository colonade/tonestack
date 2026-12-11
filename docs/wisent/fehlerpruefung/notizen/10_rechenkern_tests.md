# Wisent Echoreck – Rechenkern (Überabtastung, Raten, Net1, Gleiten, Start, Neubeginn, Latenz, Löser) und Prüfprogramme

Stand: 2026-12-11. Geprüft wurde der Arbeitsstand in `/home/claude/colonade/tonestack` (nur gelesen, nichts verändert). Alle eigenen Programme, Übersetzungen und Protokolle liegen in `/home/claude/scratch/kern/`. Rechner: 2 Kerne, gleichzeitig von anderen Prüfern benutzt – Zeitmessungen sind deshalb Richtwerte (gemessen als Thread-CPU-Zeit).

Schreibweise der Quellen: `Datei:Zeile` bezieht sich auf das Repository (`engine/…`); „Beleg" nennt das eigene Programm und Protokoll in `/home/claude/scratch/kern/`. **Bestätigt** = selbst nachgestellt und gemessen; **vermutet** = nur aus dem Quelltext gelesen.

Einstufungen: **Fehler** / **wahrscheinlich Fehler** / **Auffälligkeit** / **in Ordnung**.

## Übersicht der Befunde (nach Gewicht)

| Nr. | Einstufung | Kurz | Stelle | Status |
|---|---|---|---|---|
| B1 | Fehler | Ein einziger NaN- oder Inf-Abtastwert am Eingang macht das Gerät dauerhaft stumm (bis deactivate/activate); reset hilft nicht | `src/wisent_core.hpp:326–340`, `src/dk.hpp:378–415`, `clap/wisentplugin.cpp:155,163` | bestätigt |
| B2 | Fehler | Gleiten der Regler hängt von der Blockgröße des Hosts ab (1,65 ms statt 52,7 ms bei Block 1; halbe Zeit bei Block 33 oder bei 96 kHz/Block 32); bei sehr kleinen Blöcken Netz-Neuübersetzung in jedem Block → Überlast | `clap/wisentplugin.cpp:162`, `wasm/wisent_wasm.cpp:30` | bestätigt (Schleife nachgebildet + rtcheck am echten Plugin) |
| B3 | wahrscheinlich Fehler | Abtastraten-Abhängigkeit des Klangs bei mehreren Köpfen: Die Halbbänder liegen in der Rückkopplungsschleife (≈ 4 Abtastwerte = 85 µs je Umlauf bei 48 kHz, ≈ 10 µs bei 96 kHz). Zeitgleich eintreffende Echos (Kopf 2 direkt und Kopf 1 über die Rückkopplung) überlagern sich je nach Rate anders: bis 28 dB Unterschied bei 2 kHz zwischen 48 und 96 kHz | `src/wisent_core.hpp:336–340` (upG, dnE), `:300` (g5b vom vorigen Abtastwert) | bestätigt |
| B4 | wahrscheinlich Fehler | Neubeginn (reset/start) leert nur die Trommel; Schaltungszustände, Halbbänder, Sammelpuffer bleiben. Nach reset kommen bei stillem Eingang Reste des alten Signals mit −5 … −25 dB über mehr als 1 s | `clap/wisentplugin.cpp:141,155`, `wasm/wisent_wasm.cpp:25`, `src/wisent_core.hpp:234` | bestätigt |
| B5 | Fehler (Echtzeit) | `Core::apply` (bei jedem Gleitschritt und jeder Taste, im Audio-Thread) fordert etwa 420-mal Speicher an (274 kB), 80–260 µs je Aufruf; baut immer beide Teilnetze samt Namens-Maps neu | `src/wisent_core.hpp:298,266,98–147`, `clap/wisentplugin.cpp:145` | bestätigt |
| B6 | Fehler (Prüfprogramm) | `wisenttest` ist mit `FS=…` nicht ratenfest: `dc` schlägt ab 176,4 kHz fehl (falsche Rate an `nodeVoltages`), `pattern` schlägt bei 22,05 und 32 kHz fehl, `time` bei 8 kHz; Reizlängen sind in Abtastwerten statt Sekunden | `tests/wisenttest.cpp:23,36,68,76` | bestätigt |
| B7 | Fehler (Prüfprogramm) | `tests/wisentwasm.js` ist veraltet: setzt DRY = 0,67, der Vergleichslauf `wisenttest wav` rechnet mit 0,87 → Vergleich −9 dB statt < −80 dB, trocken −3,75 dB statt 0. Läuft in keinem CI-Schritt | `tests/wisentwasm.js:11`, `scripts/linux-tests.sh` | bestätigt (nativ nachgebildet, WebAssembly selbst nicht gebaut) |
| B8 | Auffälligkeit | Höhen hängen von der Rate ab (Trapezregel, Wiedergabenetz mit einfacher Rate): trocken bei 19 kHz −5,2 dB (44,1 kHz), −3,4 dB (48 kHz), −1,1 dB (96 kHz) gegen −0,9 dB analog; Echo bei 10 kHz +1,2/+1,0/+0,4 dB. Die Anzeigen (`gains`) zeigen das analoge Netz, nicht das gerechnete | `src/wisent_core.hpp:298,346`, `src/dk.hpp:238` | bestätigt |
| B9 | Auffälligkeit | Ruhegeräusch kommt vom Newton-Abbruch (tol 1e-5 V, tolX 1e-4 V), nicht vom modellierten Drahtrauschen: −111 dBFS effektiv, Spitzen −90 dBFS, auch mit `hiss = 0`; mit tol 1e-9: −188 dBFS | `src/dk.hpp:278,290`, `src/wisent_core.hpp:14` | bestätigt |
| B10 | Auffälligkeit | Schlimmster Fall der Rechenzeit 2,2–2,5-mal Grundstellung: 51–55 % eines Kerns bei 48 kHz, 70–73 % bei 96 kHz (Schleife schwingt, INPUT 10); Block-Gauß-Seidel braucht dort meist ≥ 21 Newton-Schritte und regelmäßig den gemeinsamen Rückfall (7 Durchgänge), aber kein Fehlschlag | `src/dk.hpp:392–404` | bestätigt |
| B11 | Auffälligkeit | Einstellungen `reuseStep`, `reuseRho`, `DK_KEEPLU` sind für dieses Gerät wirkungslos (kein Gerät ≥ 8 Tore je Gruppe; `luFact/luReuse` bleiben 0) | `src/wisent_core.hpp:16,267`, `src/dk.hpp:283,358,383` | bestätigt |
| B12 | Auffälligkeit | Sehr große endliche Eingänge (≥ 10⁶ FS) treiben Newton in den Rückfall: 211–911 µs je Abtastwert (10–44-fache Echtzeit bei 48 kHz), Ausgang bis 10⁸ FS; kein Begrenzer am Eingang | `src/wisent_core.hpp:333`, `src/dk.hpp:400–403` | bestätigt |
| B13 | Auffälligkeit | Kommentar verweist auf eine Prüfung, die es nicht gibt („Sperrdämpfung und Laufzeit prüft wisenttest os") | `src/wisent_core.hpp:151` | bestätigt |
| B14 | Auffälligkeit | `init()` ein zweites Mal auf demselben `Core` ergibt nicht dieselbe Ausgabe wie ein frischer `Core` (Abweichung 4e-5; `drum.rng`, `hm/hmT` werden nicht zurückgesetzt). Plugin und Seite legen immer einen neuen `Core` an | `src/wisent_core.hpp:176,182,210–214` | bestätigt (ohne Folgen im Plugin) |
| B15 | Auffälligkeit | Echozeit um einen Abtastwert der Trommelrate zu lang (10–14 µs ab 44,1 kHz) | `src/wisent_core.hpp:259` (`w − 1 − j`) | bestätigt, belanglos |
| B16 | Auffälligkeit | `init(fs)` prüft die Rate nicht (0, negativ, NaN); das Plugin reicht `sr` ungeprüft durch, nur die Seite begrenzt auf 8 … 384 kHz | `src/wisent_core.hpp:303–306`, `clap/wisentplugin.cpp:134–135`, `wasm/wisent_wasm.cpp:20` | vermutet (nicht ausgeführt; 1 kHz und 4 kHz laufen) |

---

## 1. Prüfprogramm wisenttest: Bau, Lauf, Aussagekraft

### Takeaway
Bei 48 kHz (und 44,1/88,2/96 kHz) bestehen alle zwölf Teilprüfungen, auch unter ASan/UBSan ohne Meldung. Mit `FS=` auf andere Raten schlägt das Programm aus eigenen Gründen fehl (B6); vier Teilprüfungen prüfen nichts ab, und für Halbbänder, Blockgrößen, Gleiten, Neubeginn, NaN und Echtzeit gibt es keine Prüfung im Kern.

### Cited Findings
- Bau wie `engine/build.sh:158` (`g++ -O3 -std=c++17 -Isrc tests/wisenttest.cpp`), zusätzlich `-O2` und `-O1 -g -fsanitize=address,undefined`; alle drei übersetzen ohne Fehler. — Quelle: `engine/build.sh:158`; Beleg: Befehle unten.
- Einzelläufe `-O3`, 48 kHz, alle Rückgabe 0 („fertig"): — Beleg: `run_O3_single.log`
  - `dc`: Einrichten 0,08 s; V4A Anode 67,8 V (Plan 80), Mischer 112,7 (130), V5B Kathode 0,64 (0,7), V6A Anode 130,5 (130), Kathode 4,77, V3A Kathode 1,40; TD 0,669.
  - `time`: 50 Hz 75,0/149,3/223,7/298,3 ms; 60 Hz 62,5/124,5/186,4/248,5 ms.
  - `heads`: Original bitgleich; 50,5/400,5/600,3/770,9 ms; mit 0,75×: 67,2/533,8/800,4/1027,7 ms; Verschieben ohne Sprung.
  - `wobpitch`: ±0,06 % / ±1,03 % (erwartet ±1,08 %).
  - `loop`: −14,6 / −6,9 / −4,1 / −1,9 / −0,9 / +0,1 / +1,0 dB.
  - `pattern`: Muster/Zeitbereich −14,28/−14,61; −3,98/−4,11; +0,21/+0,09 dB; Echo −6,25/−6,25 dB; Rampe +1,3852 V; FIR-Abweichungen ≤ 0,71 dB (50 Hz), ab 1 kHz 0,00.
  - `thr` (20 s): 0,97/0,89/0,62/0,31/0,16 = Tabelle.
  - `tone`: BASS −24,1/−0,6 dB, TREBLE −31,7/−6,0 dB.
  - `wob`: größte Abweichung 0,12 dB; Schwankung 0,07 dB / 7,43 dB (erwartet 7,17).
  - `lat`: 3,07/3; 3,07/3; 0,00/0; 0,00/0; 8,13/8; 8,13/8; 22,40/22; 22,40/22.
  - `level`: trocken 0,0 … −0,3 dB; Echo −6,3 … −15,2 dB.
  - `cpu`: 5370 ns je Abtastwert (25,8 % bei 48 kHz), Newton-Fehlschläge 0.
- `all` mit `-O2`: 44,1 / 48 / 88,2 / 96 kHz → „fertig", Rückgabe 0. — Beleg: `run_O2_all_44100.log`, `…48000.log`, `…88200.log`, `…96000.log`
- **B6 (bestätigt)** `FS=192000` und `FS=384000` → „FEHLER", Rückgabe 1: `dc` meldet „V3A Anode 134,2, Kathode 0,75 (1,4) – ABWEICHUNG gegen den Plan". Ursache im Prüfprogramm: `dk::nodeVoltages(c.pb.net, fs, …)` bekommt die äußere Rate statt `c.fs` (innere Rate bei `dec` > 1). Der Kern rechnet richtig (alle anderen Teilprüfungen dort bestehen). — Quelle: `engine/tests/wisenttest.cpp:23`; Beleg: `run_O2_all_192000.log`, `run_O2_all_384000.log`
- **B6 (bestätigt)** `FS=22050` und `FS=32000` → „FEHLER": `pattern` −15,25 bzw. −14,84 dB gegen Muster −14,27/−14,28 (Grenze 0,5 dB). Der Reiz ist in Abtastwerten festgelegt (`i < 480`, `i < 48`), also bei 22,05 kHz 21,8 ms lang und länger als das Messfenster (−4 … +14 ms); dazu kommt die echte Ratenabhängigkeit aus B3. `FS=8000`: `time` schlägt fehl (79,9 ms statt 74,4 ± 3). — Quelle: `engine/tests/wisenttest.cpp:36,68,76`; Beleg: `run_O2_all_22050.log`, `run_O2_all_32000.log`, `asan.log`
- ASan/UBSan (`-O1 -g -fsanitize=address,undefined`): alle Teilprüfungen außer `thr` (zu lang) bei 48 kHz, `time` bei 8/192/384 kHz, dazu die eigenen Läufe `alloc`, `extreme`, `reset`: keine einzige Meldung („runtime error" 0-mal, kein ASan-Bericht, kein Leck). — Beleg: `asan.log`
- valgrind memcheck (`--track-origins=yes`) über einen gemischten Lauf (48/96/192/384 kHz, SWELL, 60 Hz, Varispeed, WOBBLE, verschobene Köpfe, `apply`, `gains`, `pattern`, `patternT`): keine Meldung, Rückgabe 0 → keine Lesezugriffe auf nicht gesetzte Werte gefunden. `-fsanitize=memory` nicht versucht (libstdc++ ist nicht instrumentiert, das gäbe Fehlalarme). — Beleg: `mini.cpp`, `valgrind.log`
- CI (`scripts/linux-tests.sh:20–27`, `set -euo pipefail`) lässt laufen: `dc`, `time`, `pattern`, `tone`, `lat`, `wob`, `heads`, `wobpitch`. Nicht im CI: `loop`, `thr`, `level`, `cpu`, `wav`. — Quelle: `scripts/linux-tests.sh:20–27`
- Teilprüfungen ohne Bewertung (nur Ausgabe, `bad` wird nie erhöht): `loop` (`tests/wisenttest.cpp:66–71`), `level` (`:124–132`), `cpu` (`:133–135`, druckt Newton-Fehlschläge und „NICHT ENDLICH", wertet sie aber nicht). — Quelle: `engine/tests/wisenttest.cpp:66–71,124–135`
- `thr` vergleicht `Core::gains` mit der Tabelle `loopThreshold`, die laut Kommentar selbst „mit Core::gains gemessen" wurde: Rückfallprüfung der Tabelle gegen ihre eigene Quelle, kein unabhängiger Beleg aus dem Zeitbereich. — Quelle: `engine/src/wisent_core.hpp:65–70`, `engine/tests/wisenttest.cpp:95–100`
- `pattern` vergleicht die Kleinsignalrechnung mit dem Zeitbereich – das ist eine echte Prüfung, aber die Grenze 0,5 dB verdeckt eine feste Abweichung von 0,33 dB bei 44,1/48 kHz (bei ≥ 88,2 kHz 0,03 dB), siehe B3. — Beleg: `loop.log`, `burst.cpp`
- `lat` misst nur bei 1 kHz und lässt 0,6 Abtastwerte zu; `dc` hat weite Grenzen (±15/±20/±25 V) und nimmt die bekannten Abweichungen V4A 67,8 statt 80 V und Mischer 112,7 statt 130 V hin; `tone` prüft nur die Richtung (> 10 dB). — Quelle: `engine/tests/wisenttest.cpp:28,105,122`
- **B7 (bestätigt, nativ nachgebildet)** `tests/wisentwasm.js:11` setzt `t[17] = 0.67` (DRY), der Vergleichslauf `wisenttest wav` nimmt `Setting`-Grundwert 0,87 (seit 1.8). Mit nativ übersetztem `wasm/wisent_wasm.cpp` und derselben Abfolge wie im Skript: Vergleich −9,1 dB (Grenze < −80), trocken bei 1 kHz aus `ws_plot` −3,75 dB (verlangt |…| ≤ 0,05). Mit 0,87 stimmt `ws_process` mit dem Kern auf das Bit überein. Das Skript wird in `.github/workflows` und `scripts/` nirgends aufgerufen (nur in `docs/PROJEKTSTAND.md` erwähnt). — Quelle: `engine/tests/wisentwasm.js:11`; Beleg: `wasmemu.cpp`, `wasmemu.log`
- `rtcheck` (vorhandenes Werkzeug, `tests/rtcheck.cpp`) gegen ein ohne Oberfläche gebautes Plugin (`-DTS_NO_GUI`), 2 s je Phase, Block 256 wie im CI: alle Phasen ohne Überschreitung, `nan=0`, schlimmste Phase 45,5 % (192 kHz), activate 54–58 ms, Denormal-Verhältnis 0,93/0,92. — Beleg: `rtcheck.log`

### Inferences
- Was nicht geprüft wird (im Kern): Halbbänder (Dämpfung, Welligkeit, Laufzeit über der Frequenz), Gleichheit bei verschiedenen Blockgrößen, Gleiten der Regler, Neubeginn, NaN/Inf/Extremwerte, Übereinstimmung der Frequenzgänge zwischen den Raten, Echos bei mehreren Köpfen im Zeitbereich, Kosten und Speicheranforderungen von `apply`, Genauigkeit der Rang-1-Nachführung für dieses Gerät, `carry` bei anderen als der einen Rate aus `FS`, WebAssembly gegen C++ (B7).
- Vorschlag B6: in `dc` `c.fs` statt `fs` für das Wiedergabenetz; alle Reizlängen in Sekunden (`0.010 * fs` statt 480, `0.001 * fs` statt 48); `loop`, `level`, `cpu` mit Grenzen versehen (z. B. `fails == 0`, endlich, `loop` gegen `pattern`); CI-Lauf zusätzlich mit `FS=44100`, `96000`, `192000`.
- Vorschlag B7: `t[17] = 0.87` und das Skript in `scripts/linux-tests.sh` bzw. den WebAssembly-Bau aufnehmen.

### Gaps
- WebAssembly wurde nicht gebaut (kein wasi-sdk unter `/opt/wasi-sdk`); `verify.sh` (Byte-Vergleich mit den ausgelieferten Seiten und Paketen) deshalb nicht ausgeführt. B7 beruht auf nativ übersetztem `wisent_wasm.cpp`.
- `clapstress`, `plugtest`, `wisentguitest` nicht gebaut/gelaufen (Oberfläche und Plugin-Hülle gehören nicht zu diesem Auftrag).

---

## 2. Halbband-IIR (HBCoef, Up2, Down2)

### Takeaway
Entwurf und Aufbau sind richtig: 8 Koeffizienten, Sperrdämpfung 99,3 dB ab 0,27·fs₂, Durchlass bis 0,23·fs₂ auf 5·10⁻¹⁰ dB eben, Verstärkung 1, kein Überlauf der Zustandsfelder, Zweige richtig zugeordnet, gemeldete Latenz stimmt bei tiefen Frequenzen (3,07 → 3; 8,13 → 8; 22,40 → 22).

### Cited Findings
- Koeffizienten: 0,040633460924193; 0,150505129022675; 0,300757055991874; 0,460774504961451; 0,609524314896188; 0,738503841118857; 0,849223810392066; 0,949742783705000 – alle in (0, 1), also stabil; größter Polradius bei fs₂ 0,9745. — Quelle: `engine/src/wisent_core.hpp:152–160`; Beleg: `hb.cpp`
- Zustandsfelder `x[8]`, `y[8]`, Schleife `for (i = 0; i < 8; i += 2)` mit `c[i]`, `c[i+1]`: genau 8 Koeffizienten, kein Zugriff außerhalb. `HBCoef` wird nur mit dem Standard `n = 8` angelegt (`hbCoef()`); ein anderes `n` würde die festen Felder nicht mitziehen (kein Fehler, solange niemand `n` ändert). — Quelle: `engine/src/wisent_core.hpp:160–170`
- Aufbau gegen die geschlossene Form: `Down2` = 0,5·(A_gerade(z²) + z⁻¹·A_ungerade(z²)), wobei der spätere Wert `i1` durch die geraden und der frühere `i0` durch die ungeraden Koeffizienten läuft; `Up2` = A_gerade(z²) + z⁻¹·A_ungerade(z²), `o0` zuerst. Größte Abweichung der aus den Strukturen gemessenen Impulsantwort von dieser Form: 8·10⁻¹⁵ bzw. 1,6·10⁻¹⁴. — Beleg: `hb.cpp`
- Verstärkung: Summe der Impulsantwort `Down2` = 1,000000000000, `Up2` = 2,000000000000 (also 1 je Ausgangsphase; es wird nicht mit Nullen aufgefüllt, daher kein Faktor 2 nötig). — Beleg: `hb.cpp`
- Betrag `Down2`: Durchlass 0 … 0,23·fs₂ zwischen −5,1·10⁻¹⁰ und +1,4·10⁻¹⁴ dB; Sperrbereich ab 0,27·fs₂ höchstens −99,31 dB; −3,01 dB genau bei fs₂/4. Bei fs = 48 kHz: 22,05 kHz 0,00 dB, 24 kHz −3,01 dB, 26 kHz −103,6 dB; bei 44,1 kHz: 21 kHz 0,00 dB, 22,05 kHz −3,01 dB, 24 kHz −99,9 dB. Passt zur Angabe „etwa 100 dB" in `docs/wisent/SCHALTPLAN.md`. — Beleg: `hb.cpp`
- Kaskade `Up2` → `Down2` bei der Grundrate, Gruppenlaufzeit in Abtastwerten: 20 Hz 3,067; 1 kHz 3,074; 5 kHz 3,25; 10 kHz 3,92; 15 kHz 5,58; 18 kHz 7,89; 20 kHz 11,05 (fs = 48 kHz); bei 44,1 kHz: 10 kHz 4,11; 15 kHz 6,39; 20 kHz 17,2. Betrag überall 0,0000 dB. — Beleg: `hb.cpp`
- Laufzeit je Stufe bei 1 kHz (fs₂ = 96 kHz): `Up2` 3,574 und `Down2` 3,574 Abtastwerte der doppelten Rate, zusammen 7,15 der doppelten = 3,574 der Grundrate; weil `Down2` seinen Wert zum Zeitpunkt des späteren Eingangswerts `i1` abgibt (einen Abtastwert der doppelten Rate nach `o0`), bleibt für die Kaskade 3,574 − 0,5 = 3,07 – wie gemessen. Rechnung für `dec` (Abtastwerte der äußeren Rate): 3,57 + 3,57 + 1 (Sammeln: der Ausgang kommt erst beim nächsten Aufruf) = 8,15 → gemessen 8,13; 3,57 + 7,15 + 7,15 + 3,57 + 1 = 22,4 → gemessen 22,40. — Beleg: `hb.cpp`, `rates.log`
- Gemessene gegen gemeldete Latenz (Phase des trockenen Wegs bei 1 kHz gegen `gains().dry`): 8 kHz 3,158/3; 22,05 kHz 3,079/3; 44,1 kHz 3,069/3; 48 kHz 3,069/3; 50 kHz 3,069/3; 64 kHz 3,067/3; 87 999 Hz 3,067/3; 88,2/96/100 kHz −0,001/0; 176 399 Hz −0,002/0; 176,4 kHz 8,133/8; 192 kHz 8,134/8; 352 799 Hz 8,131/8; 352,8 kHz 22,398/22; 384 kHz 22,402/22; 705,6 kHz 22,395/22; 768 kHz 22,390/22. — Beleg: `rates.cpp`, `rates.log`
- Impulsantwort der Kaskade unter −120 dB nach 264 Abtastwerten. — Beleg: `hb.cpp`

### Inferences
- **In Ordnung:** Koeffizienten, Zweigzuordnung, Verstärkung, Feldgrößen, gemeldete Latenz. Die Latenz ist die Laufzeit bei tiefen Frequenzen; bei 20 kHz läuft das Signal 8 (48 kHz) bis 14 (44,1 kHz) Abtastwerte länger. Das ist die bekannte Eigenschaft dieser Filter und im Quelltext („kleine Gruppenlaufzeit") nicht falsch beschrieben, aber nicht prüfend belegt (B13).
- Bei 44,1 kHz liegt 20,3 … 23,8 kHz im Übergangsband: Verzerrungsprodukte der Aufnahmeseite zwischen 22,05 und 23,8 kHz falten mit nur 3 … 99 dB Dämpfung zurück. Üblich für Halbbänder; keine Einstufung als Fehler.
- Die Halbbänder in der Rückkopplungsschleife (`upG`, `dnE`) sind die Ursache von B3 (siehe Abschnitt 3).

### Gaps
- Die Entwurfsformeln wurden nicht gegen den Originalquelltext von „hiir" (L. de Soras) verglichen: zwei Websuchen fanden die Datei `PolyphaseIir2Designer` nicht. Der Aufbau der Formeln in `HBCoef` entspricht meiner Erinnerung an hiir; maßgeblich ist hier die Messung an der Struktur selbst. Die aus der Erinnerung nachgerechnete hiir-Dämpfungsformel (−10·log₁₀(4·q¹⁷) = 204,6 dB) ist etwa das Doppelte des gemessenen Werts – ob hiir sie so (als Leistungsmaß) angibt, ist ungeprüft.

---

## 3. Ratenwechsel, Blockgrößen, Gleiten

### Takeaway
Alle geprüften Raten von 8 kHz bis 768 kHz laufen ohne Absturz, NaN, Newton-Fehlschlag oder Sanitizer-Meldung; `tick` ist unabhängig von der Blockteilung bitgleich, auch in den Betriebsarten mit halber und Viertel-Rate. Drei Dinge hängen aber von Rate oder Blockgröße ab: das Gleiten der Regler (B2), die Überlagerung zeitgleicher Echos (B3) und die Höhen (B8).

### Cited Findings
- Einrichten je Rate (os, dec, lat, innere Rate, Trommelrate, Pufferlänge N, FIR-Halblänge M): 8 kHz 2/1/3, Trommel 16 kHz, N 57 261; 44,1 kHz 2/1/3, 88,2 kHz, N 315 614, M 106; 48 kHz 2/1/3, 96 kHz, N 343 525, M 116; 87 999 Hz 2/1/3, 175 998 Hz, N 629 781; 88,2 kHz 1/1/0; 96 kHz 1/1/0; 176 399 Hz 1/1/0 (Trommel 176 399 Hz, N 631 216); 176,4 kHz 1/2/8 (innen 88,2 kHz); 192 kHz 1/2/8; 352 799 Hz 1/2/8 (innen 176,4 kHz); 352,8 kHz 1/4/22; 384 kHz 1/4/22; 768 kHz 1/4/22 (innen 192 kHz, N 687 041). Einrichten 0,09–0,20 s; Newton-Fehlschläge 0/0 überall; Ausgang bei Eingang 0 nach dem Einrichten höchstens 3,5·10⁻⁵ (= Ruhegeräusch B9, kein Einschaltstoß). — Quelle: `engine/src/wisent_core.hpp:303–323`; Beleg: `rates.cpp`, `rates.log`
- Sprünge der Rechenlast an den Grenzen: 87 999 Hz rechnet die Aufnahmeseite mit 176 kHz, 88 200 Hz mit 88,2 kHz; 176 399 Hz rechnet alles mit 176 kHz, 176 400 Hz mit 88,2 kHz. Folgt aus den Schwellen `fs_ < 88000` und `>= 176400` und ist so gewollt. — Quelle: `engine/src/wisent_core.hpp:305–306`
- `tick` ohne Reglerbewegung, Blockgrößen 1, 7, 32, 33, 64, 128 gegen 4096 bei 48, 96, 192 (dec 2) und 384 kHz (dec 4): größte Abweichung 0,0 (bitgleich). Reste zwischen Aufrufen (`dph`, `dx`, `dq`) liegen im `Core` und werden richtig weitergeführt. — Quelle: `engine/src/wisent_core.hpp:326–331`; Beleg: `rt.cpp blocks`, `rt2.log`
- **B2 (bestätigt)** Dauer des Gleitens VOLUME 1 → 0,2 (80 Schritte) in der Schleife aus `pl_process_impl`/`ws_process`: — Quelle: `engine/clap/wisentplugin.cpp:162`, `engine/wasm/wisent_wasm.cpp:30`; Beleg: `glide.cpp`, `glide.log`
  - 48 kHz (ck = 32): Block 1: 1,65 ms; 7: 11,5 ms; 16: 26,3 ms; 32: 52,7 ms; **33: 27,5 ms**; 64 … 4096: 52,7 ms.
  - 96 kHz (ck = 64): Block 1: 0,82 ms; 32: 26,3 ms; 33: 27,2 ms; ab 64: 52,7 ms.
  - 192 kHz (ck = 128): Block 32: 13,2 ms; 64: 26,3 ms; ab 128: 52,7 ms.
  - 384 kHz (ck = 256): Block 64: 13,2 ms; 128: 26,3 ms (das ist die Blockgröße eines AudioWorklet); ab 256: 52,7 ms.
  - Ursache: die Schleife `for (i0 = 0; i0 < n; i0 += ck)` beginnt in jedem Aufruf bei 0; der Zähler lebt nicht über Aufrufe hinweg. Jeder Block, der kürzer als `ck` ist oder kein Vielfaches davon, löst einen zusätzlichen Gleitschritt aus.
- **B2 (bestätigt am echten Plugin)** `rtcheck` mit Block 1: Phase „Zufalls-Automation" 565 von 288 000 Blöcken über 100 % Echtzeit (Thread-CPU: 562), größter 993 %; die Liste der vorausgehenden Parameter nennt Volume, Input, Köpfe usw. Mit Block 256 keine Überschreitung, mit Block 16 keine in dieser Phase. Bei Block 1 kostet jeder Gleitschritt ein `apply` (80–260 µs) gegen 20,8 µs Blockdauer. — Beleg: `rtcheck.log`
- Mit Reglersprung unterscheiden sich die Ausgänge je Blockgröße um bis zu −12 dB bezogen auf die Spitze (enthält auch, dass Parameter nur am Blockanfang übernommen werden). — Beleg: `rt.cpp blocks`, `rt2.log`
- **B3 (bestätigt)** REPEAT, Wiedergabe Kopf 1 + 2, Rückkopplung Kopf 1, LENGTH OF SWELL 0,9, Burst 30 ms, ohne Übersprechen/Rauschen/Gleichlauf: Pegel des Echos bei 2·τ gegen das bei τ: — Quelle: `engine/src/wisent_core.hpp:336–340,300`; Beleg: `multi.cpp`, `multi.log`

  | Rate | 500 Hz | 1 kHz | 2 kHz | 3 kHz | 4 kHz | 5 kHz | 6 kHz | 8 kHz |
  |---|---|---|---|---|---|---|---|---|
  | 44,1 kHz | −1,55 | −7,48 | −17,29 | −2,61 | +2,19 | +4,12 | +4,21 | +0,34 |
  | 48 kHz | −1,31 | −6,50 | −28,74 | −4,54 | +1,06 | +3,47 | +4,05 | +1,47 |
  | 88,2 kHz | +0,50 | −0,81 | −1,13 | −2,27 | −4,81 | −8,14 | −8,29 | −3,03 |
  | 96 kHz | +0,53 | −0,73 | −0,96 | −1,97 | −4,30 | −7,38 | −7,99 | −3,25 |
  | 192 kHz | +0,53 | −0,73 | −0,96 | −1,97 | −4,30 | −7,38 | −7,99 | −3,25 |

  Ursache: Weg der Rückkopplung `g5b` (vom vorigen Abtastwert) → `upG` → Aufnahme → Trommel → `dnE` → Wiedergabe; je Umlauf kommen bei os = 2 die Laufzeit der Halbbänder (3,07 Abtastwerte) und 1 Abtastwert hinzu = 85 µs bei 48 kHz, 92 µs bei 44,1 kHz; bei os = 1 nur 1 Abtastwert ≈ 10–11 µs. 85 µs sind bei 2 kHz 61° Phase, bei 5,9 kHz 180°. Das Echo über Kopf 2 direkt und das über Kopf 1 → Rückkopplung → Kopf 1 treffen im Gerät gleichzeitig ein und überlagern sich phasenrichtig; im Modell hängt die Überlagerung von der Abtastrate ab.
- B3, zweiter Beleg: REPEAT mit nur Kopf 1, LENGTH OF SWELL 0, Verhältnis 2./1. Wiederholung: 22,05 kHz −15,16; 44,1 kHz −14,65; 48 kHz −14,61; 88,2/96/192/384 kHz −14,31 dB (Muster −14,28). Mit `tsw = 0` (kein Übersprechen der abgeschalteten Köpfe über die Swell-Schiene) verschwindet der Unterschied: −14,86/−14,84/−14,83/−14,83 dB. Der Unterschied kommt also aus der Überlagerung des Rückkopplungs-Echos mit dem Übersprechen von Kopf 2 (−36 dB), nicht aus der Schleifenverstärkung. — Beleg: `loop.cpp`, `loop.log`, `burst.cpp` (`TSW0=1 ./burst`)
- Die eingeschwungene Schleifenverstärkung selbst ist ratenfest: offene Schleife (am Gitter V5B aufgetrennt) bei 1 kHz +0,117 (44,1), +0,118 (48), +0,125 (88,2/96) dB gegen `gains().loop` +0,118; bei 5 kHz −2,44/−2,43/−2,30/−2,31 (analog −2,35); bei 8 kHz −9,50/−9,45/−9,02/−9,05 (−9,13); bei 12 kHz −22,4/−22,4/−21,6/−21,6 (−21,5). — Beleg: `loop.cpp`, `loop.log`
- **B8 (bestätigt)** Trockener Weg im Zeitbereich (−40 dBFS) gegen `gains().dry` (analog, in Klammern): 15 kHz: 44,1 kHz −1,43 (−0,60); 48 kHz −1,19; 96 kHz −0,69; 768 kHz −0,62. 19 kHz: 44,1 kHz −5,20 (−0,89); 48 kHz −3,36; 64 kHz −1,60; 96 kHz −1,11; 176,4 kHz −1,17; 768 kHz −0,93. 10 kHz: 44,1 kHz −0,42; 48 kHz −0,40; 96 kHz −0,34 (−0,32). 50 Hz bis 5 kHz bei allen Raten ab 32 kHz innerhalb 0,01 dB. — Beleg: `rates.cpp`, `rates.log`
- B8, Echo ohne Übersprechen (`tsw = 0`): 100 Hz bis 1 kHz bei allen Raten innerhalb 0,012 dB der Rechnung; 6 kHz: 44,1 kHz −0,49; 48 kHz −0,56; 96 kHz −0,73 (analog −0,86 … −0,89); 10 kHz: 44,1 kHz −5,30; 48 kHz −5,55; 88,2 kHz −6,06; 96 kHz −6,17 (analog −6,51 … −6,54). Ursache: Trapezregel verschiebt Resonanzen des Wiedergabenetzes (Kopf 0,1 H mit 220 pF + 2,2 nF liegt analog bei etwa 10,3 kHz, bei 48 kHz gerechnet bei etwa 9,1 kHz); `acResponse` rechnet das analoge Netz, nicht das diskrete. — Quelle: `engine/src/dk.hpp:238–263`, `engine/src/wisent_core.hpp:346`; Beleg: `loop.log`
- B15: Echozeit ohne Übersprechen, Gruppenlaufzeit um 1 kHz abzüglich gemeldeter Latenz und Schaltung: 44,1 kHz 74,4114; 48 kHz 74,4101; 88,2 kHz 74,4126; 96 kHz 74,4083; 192 kHz 74,4089; 384 kHz 74,4095 ms gegen Soll 74,3982 ms → +10 … +14 µs = 0,96 … 1,27 Abtastwerte der Trommelrate. `read()` liest `fbuf[w − 1 − j]`, das zuletzt Geschriebene ist also schon einen Schritt alt. — Quelle: `engine/src/wisent_core.hpp:256–259`; Beleg: `loop.log`
- Puffergrenzen der Trommel (gelesen, nicht gemessen): längste Verzögerung `hm·tau1` = 10,35 × 0,32 s = 3,31 s (+ 11 ms Leiern) gegen Pufferlänge 3,53 s + 0,05 s; kürzeste (20 ms-Kopf bei 2,4-facher Geschwindigkeit) 8,0 ms − 1,2 ms FIR − 1 ms Leiern ≥ 5,8 ms, also hinter den 4 ms des Taumel-Kerns (`KW`). ASan fand in den Läufen mit Varispeed 0,25/1,5, WOBBLE und Köpfen 30/200/400/770 ms nichts. — Quelle: `engine/src/wisent_core.hpp:197,211,256–259,294`; Beleg: `mini.cpp`, `asan.log`, `valgrind.log`
- Niedrige Raten: 8 … 22 kHz laufen stabil, weichen aber stark ab (Echo bei 3 kHz und 8 kHz Rate +0,83 statt −1,42 dB; 16 kHz Rate bei 6 kHz +3,8 statt −0,5 dB). `init(1000)` und `init(4000)` liefern endliche Werte. — Beleg: `rates.log`, `rt1.log`

### Inferences
- **B2, Vorschlag:** Zähler „Abtastwerte seit dem letzten Gleitschritt" im `Plugin` bzw. als statische Größe in `wisent_wasm.cpp` über die Aufrufe hinweg führen und nur bei Erreichen von `ck` gleiten (Tasten weiterhin sofort). Damit wird die Gleitzeit unabhängig von der Blockgröße, und `apply` läuft höchstens alle `ck` Abtastwerte.
- **B3, Vorschlag:** Die Halbbänder aus der Schleife nehmen, d. h. bei os = 2 auch das Wiedergabenetz mit der doppelten Rate rechnen (Überabtastung nur am Ein- und Ausgang des ganzen Geräts, wie es `dec` > 1 schon tut); dann bleibt je Umlauf ein Abtastwert der doppelten Rate, den `read()` durch `− 1` ausgleichen kann (zugleich B15). Ein Ausgleich nur über die Kopfverzögerung geht nicht: derselbe Lesewert speist Ausgang und Rückkopplung, Echoabstand zum trockenen Signal und Umlaufzeit lassen sich nicht beide treffen. Mindestens: in `SCHALTPLAN.md` vermerken und die Anzeige `patternT` (rechnet mit genau gleichen Laufzeiten) nicht als Abbild des Klangs bei 44,1/48 kHz ausgeben. Einordnung: Am echten Gerät streuen die Kopfabstände ebenfalls (0,1 mm entsprechen 0,2 ms); der Mangel ist die Abhängigkeit von der Abtastrate, nicht die Abweichung von einem Ideal.
- **B8, Vorschlag:** Folgt aus derselben Maßnahme (Wiedergabenetz mit doppelter Rate) weitgehend; sonst dokumentieren. Für die Anzeigen könnte `acResponse` mit der verzerrten Frequenz (2·fs·tan(π·f/fs)) rechnen, damit Bild und Klang übereinstimmen.
- Die Stufen an 88,0 und 176,4 kHz sind gewollt; ungewöhnliche Raten knapp darunter (z. B. 176 399 Hz) kosten die doppelte Rechenzeit, sind aber richtig.

### Gaps
- Speicher der Seite: 16 MB Anfangsspeicher (`build.sh:112`) bei zwei `Core` (Signal und Anzeige). Bei ungewöhnlichen Raten knapp unter 176,4 kHz braucht die Trommel allein etwa 10 MB; ob der Speicher dann wächst oder `new` scheitert, wurde nicht geprüft (kein WebAssembly-Bau).
- Kein Lauf in einem echten Host; die Blockgrößen-Abhängigkeit ist an der nachgebildeten Schleife und mit `rtcheck` am Plugin ohne Oberfläche belegt.

---

## 4. Löser (dk.hpp), Extremwerte, Echtzeit

### Takeaway
Im Abtastwert-Pfad (`tick`/`step`) gibt es keine Speicheranforderung, kein Schloss, keine Ein-/Ausgabe, und Newton schlug in keinem normalen Lauf fehl. Nicht echtzeitfest ist `apply` (B5); nicht robust ist der Kern gegen NaN/Inf (B1) und gegen absurd große Eingänge (B12).

### Cited Findings
- Speicheranforderungen (eigener `operator new` mit Zähler): 1 s `tick` bei 48/96/192 kHz mit lautem Rauschen, REPEAT alle Köpfe, WOBBLE 10: 0; 1 s mit Drehzahlwechsel (60 Hz, Varispeed 2, `mixFir` je Abtastwert): 0. `Runner::step` ruft `capI.resize(capOut.size())` auf, beide Felder sind hier leer. — Quelle: `engine/src/dk.hpp:378–415`; Beleg: `rt.cpp alloc`, `rt1.log`
- **B5 (bestätigt)** `Core::apply` nach kleiner Reglerbewegung: 420 Anforderungen, 273 716 Bytes, 263 µs; beim Gleiten aller sechs Regler (99 Schritte) im Mittel 82 µs, höchstens 202 µs, bis 424 Anforderungen je Aufruf; Tasten (Betriebsart, Köpfe) höchstens 187 µs; bei 96 kHz höchstens 220 µs, bei 192 kHz 328 µs. Der Rang-1-Weg greift meist (rec 6 volle / 94 schnelle, pb 7/93 Übersetzungen), spart aber nur die Inversion: `buildRec` und `buildPb` legen jedes Mal `std::map<std::string,int>`, Zeichenketten, Vektoren und die Matrizen neu an; `buildPb` rechnet zweimal `smallSignal` (je 80 Halbierungsschritte); `Net1::apply` kopiert `Built` und `Net`. Aufgerufen aus dem Audio-Thread über `follow()`. — Quelle: `engine/src/wisent_core.hpp:98–147,266,298`, `engine/clap/wisentplugin.cpp:145`, `engine/wasm/wisent_wasm.cpp:30`; Beleg: `rt.cpp alloc`, `rt1.log`
- Genauigkeit der Rang-1-Nachführung nach 99 Gleitschritten gegen volle Übersetzung: größte Abweichung relativ zum größten Eintrag K 7·10⁻¹⁴ (rec), 6·10⁻¹⁵ (pb); übrige Matrizen ≤ 7·10⁻¹⁴. — Quelle: `engine/src/dk.hpp:198–226`; Beleg: `wasmemu.cpp`, `wasmemu.log`
- **B1 (bestätigt)** Ein NaN-Abtastwert: danach 1 s Sinus → Ausgang nicht endlich, bleibt so; `drum.clear()` (das ist alles, was reset tut) ändert nichts. Ein Inf-Abtastwert: dasselbe (27 gezählte Fehlschläge). Bei NaN zählt `fails` nichts hoch (0/0), obwohl die Rechnung verdorben ist. Mechanismus: NaN gelangt über `u` in `p`, `vb` und damit in die Verlaufsströme `h` (`dk.hpp:409–411`) und in den Trommelpuffer; nichts setzt `h` zurück. Das Plugin ersetzt nicht endliche Ausgaben durch 0 (`wisentplugin.cpp:163`), bleibt also stumm bis deactivate/activate; die Seite ebenso (`wisent_wasm.cpp:31`). — Quelle: `engine/src/wisent_core.hpp:333–340`, `engine/src/dk.hpp:341,363,404,409–411`; Beleg: `rt.cpp extreme`, `rt1.log`
- **B12 (bestätigt)** Rauschen mit ±1 FS, ±10 FS, ±500 FS (= ±100 V): endlich, 6,3 / 7,8 / 8,7 µs je Abtastwert, keine Fehlschläge, danach normales Verhalten. ±10⁴ FS: 40 Fehlschläge, 17,7 µs. ±10⁶ FS: 9386 Fehlschläge, 211 µs je Abtastwert (Echtzeit bei 48 kHz: 20,8 µs), Ausgang bis 295 FS. ±10¹² FS: 312 µs, Ausgang bis 3·10⁸ FS, Echo danach 10⁶ FS. ±10³⁰ FS: 911 µs. ±3·10³⁸ FS: endlich, Ausgang 10³⁵. — Beleg: `rt.cpp extreme`, `rt1.log`
- Gleichspannung +1 FS über 2 s: Ausgang am Ende 9·10⁻⁷, danach normal. `Setting` mit NaN/Inf/`mode = 7`: läuft normal (`clamp01` fängt nicht endliche Regler ab; ein unbekannter `mode` wirkt wie REPEAT). — Quelle: `engine/src/wisent_core.hpp:33,132`; Beleg: `rt1.log`
- Newton-Grenzen wie hier verwendet: `maxIt = 12`, `gsPass = 6` Durchgänge über die Gruppen (V4A / V5A+V5B / V6A; Wiedergabe: V3A), dann `maxPass = 4` gemeinsame Lösungen mit Schrittweitensteuerung (`dampFull = true`), dann Rückfall vom letzten Abtastwert aus mit `maxIt = 60`, `stepLim = 10`, bis zu 4 Versuche; danach `fails++` und Weiterrechnen mit dem nicht gelösten Wert. `tol = 1e-5 V`, mit `DK_FAST` ab dem zweiten Durchgang `tolX = 1e-4 V`. — Quelle: `engine/src/dk.hpp:278,290,392–404`, `engine/src/wisent_core.hpp:14–17,267`
- **B11 (bestätigt)** `reuseStep = true`, `reuseRho = 0.1`, `DK_KEEPLU`: `solveGroupR` wird nur für Gruppen ab 8 Toren benutzt (`reuseMinN = 8`) und nicht bei `damp`; die Gruppen haben 2, 4, 2 Tore, die Sammelgruppe (8) läuft wegen `dampFull` gedämpft. Zähler `luFact`/`luReuse` nach 5 s in allen Fällen 0/0. — Quelle: `engine/src/dk.hpp:283,358,383,399`; Beleg: `rt.cpp cpu`, `rt3.log`
- **B9 (bestätigt)** Ruhe bei Eingang 0 (48 kHz): wie ausgeliefert RMS 2,86·10⁻⁶ (−110,9 dBFS), Spitze 3,1·10⁻⁵; mit `hiss = 0` RMS −112,0 dBFS, Spitze 3,2·10⁻⁵; mit `tol = tolX = 1e-9` RMS −188 dBFS, Spitze 1,5·10⁻⁸. Das modellierte Drahtrauschen (−99 dB zur Sättigung) trägt also nur etwa 1 dB bei; der Rest ist Abbruchfehler des Lösers mit Spitzen 21 dB über dem Effektivwert. — Beleg: `glide.cpp`, `glide.log`
- Denormale: FTZ/DAZ setzt das Plugin in `pl_process` über `DenormGuard` (x86: MXCSR 0x8040, ARM64: FPCR-Bit 24) und stellt den alten Wert wieder her; im Kern selbst wird nichts gesetzt, WebAssembly kennt das nicht. Ohne FTZ/DAZ gemessen: nach Signalende 6 s lang 4050–4340 ns je Abtastwert, keine Verlangsamung (die Netze liegen auf Gleichspannung, das Ruhegeräusch B9 hält die Wege weit über dem Denormalbereich). `rtcheck`: Verhältnis Nullen/Ton 0,93, winzige Werte 0,92. — Quelle: `engine/clap/platform.hpp:6–12`, `engine/clap/wisentplugin.cpp:173`; Beleg: `rt.cpp denorm`, `rt2.log`, `rtcheck.log`
- Ausnahmen: `pl_process` fängt alles ab und gibt Stille aus (`wisentplugin.cpp:174`); im Abtastwert-Pfad wirft nichts (keine Anforderungen). `apply` kann `std::bad_alloc` werfen; das Netz bliebe dann halb umgebaut (`cur` ist schon gesetzt, `rec` evtl. neu, `pb` alt). — Quelle: `engine/src/wisent_core.hpp:298`, `engine/clap/wisentplugin.cpp:171–175` (vermutet, nicht ausgelöst)
- Statische Tabellen (`hbCoef()`, `tabPhi126()`, `tabGrid()`): Erstaufruf legt Vektoren an, geschieht aber in `init` (Haupt-Thread), nicht im Audio-Thread; danach nur noch die Prüfung des Wächters. — Quelle: `engine/src/wisent_core.hpp:160`, `engine/src/b15_core.hpp:44–45`

### Inferences
- **B1, Vorschlag:** In `Core::tick` nicht endliche Eingänge durch 0 ersetzen (`if (!std::isfinite(x)) x = 0;`) und zusätzlich auf einen technischen Höchstwert begrenzen (z. B. ±100 FS; erledigt B12). Als zweite Sicherung: wird der Ausgang nicht endlich, Ruhezustand wiederherstellen (siehe B4) statt nur 0 auszugeben.
- **B5, Vorschlag:** Netze nicht neu bauen, sondern die geänderten Widerstände an festen Plätzen in `net.R` überschreiben (die Plätze der sechs Potis und der Schalter beim ersten Bau merken) und `compileTail` in vorhandene Matrizen schreiben lassen; nur das Teilnetz anfassen, dessen Regler sich bewegt (INPUT/DRY → Aufnahme, die übrigen → Wiedergabe); `smallSignal`-Werte einmal in `init` rechnen. Alternativ das Übersetzen in einen Nebenfaden legen und das fertige Netz am Blockanfang tauschen.
- **B9, Vorschlag:** `tol` und `tolX` enger (1e-7 V kostete in anderen Geräten wenige Prozent) oder bewusst belassen und in der Dokumentation das Ruhegeräusch nennen; der Satz „Rauschen des Drahts −99 dB" beschreibt nicht, was am Ausgang liegt.
- **B11:** Die drei Schalter können für den Wisent entfallen oder im Kommentar als wirkungslos vermerkt werden; sie täuschen eine Abstimmung vor.

### Gaps
- Kein Lauf mit erzwungenem Speichermangel (`bad_alloc` in `apply`).
- ARM64 und WebAssembly nicht gebaut; die Aussage zu FTZ auf ARM64 ist gelesen, nicht gemessen.

---

## 5. Übertragung der Kondensatorspannungen, Start, Neubeginn

### Takeaway
Start und Übertragung auf die Zielrate arbeiten richtig: kein Einschaltstoß über dem Ruhegeräusch, Ruhespannungen bei allen Raten gleich, keine nicht gesetzten Werte. Der Neubeginn dagegen ist unvollständig (B4).

### Cited Findings
- Ablauf `init`: beide Netze bei 8 kHz 4 s lang einschwingen (Anodenspannungen in 0,2 s hochgefahren), dann `carry`: Knotenspannungen aus dem 8-kHz-Zustand, `h[k] = −gc[k]·(V_a − V_b)` für alle Kondensatoren bei der neuen Rate, Spulenzweige 0, `vp`/`vp1` übernommen; Halbbänder `upG` und `dnDry` auf den Ruhewert gesetzt; 50 ms mit stehender Trommel nachlaufen; Abgleich; Trommel leeren. — Quelle: `engine/src/wisent_core.hpp:303–323,272–274`, `engine/src/dk.hpp:228–234`
- Nachgerechnet: Im Gleichgewicht ist der Kondensatorstrom `gc·vb + h = 0`, also `h = −gc·vb`, und die Fortschreibung `h ← −(2·gc·vb + h)` hält diesen Wert – `carry` setzt genau den Ruhezustand der neuen Rate. Die Spulen (Aufnahmekopf hinter 47 nF, Wiedergabeköpfe vor 2,2 nF) führen keinen Gleichstrom, `h = 0` ist richtig. `ip` und `Jd` werden in `step` vor Gebrauch neu ausgewertet. — Quelle: `engine/src/dk.hpp:390,410–414`
- Gemessen: nach `init` bei Eingang 0 und `hiss = 0` erster Ausgangswert 10⁻⁸ … 10⁻⁶, größter Wert in 0,5 s 2,0–3,5·10⁻⁵ bei allen 21 Raten (= Ruhegeräusch B9); Ruhespannungen bei 22,05/44,1/48/88,2/96 kHz gleich (V4A 67,8 V, Mischer 112,7 V, V6A 130,5 V, V3A-Kathode 1,40 V); Newton-Fehlschläge während `init` 0. — Beleg: `rates.log`, `run_O2_all_*.log`
- `Runner::set` behält bei `apply` die Zustände `h`, `vp`, `ip`, solange die Zahl der Zweige gleich bleibt, und verwirft die LU-Merker; die Verlaufsströme hängen nur von `gc = 2C/T` ab, nicht von den Widerständen – Poti- und Schalteränderungen brauchen keine Umrechnung. — Quelle: `engine/src/dk.hpp:296–308`
- valgrind: keine Verwendung nicht gesetzter Werte (siehe Abschnitt 1). Alle Mitglieder von `Core`, `Drum`, `Up2`, `Down2` haben Anfangswerte im Quelltext. — Quelle: `engine/src/wisent_core.hpp:161,166,173–196,281–284`; Beleg: `valgrind.log`
- **B4 (bestätigt)** reset/start/activate setzen nur `fresh`, im nächsten Block folgt `c.drum.clear()`; die Seite ruft in `ws_reset` dasselbe. `Drum::clear` leert `buf`, `fbuf`, `rbuf`, `dbuf`, `wobLeft`, `lp`. Nicht zurückgesetzt: Verlaufsströme und Torspannungen beider Netze, `g5b`, `dry`, `emf`, die Halbbänder `upX`, `upG`, `dnDry`, `dnE[4]`, `dIn`, `uOut`, die Sammelpuffer `dx`, `dq`, `dph`, die Anzeige `eye`, der Gleitstand `cur`. (Dass Drehphase `ph`, Drehzahl und Kopfstellungen bleiben, ist sinnvoll.) — Quelle: `engine/clap/wisentplugin.cpp:141,155`, `engine/wasm/wisent_wasm.cpp:25`, `engine/src/wisent_core.hpp:234`
- B4, Messung: REPEAT, Köpfe 1 + 2, LENGTH OF SWELL 0,8, 1 s Sinus 110 Hz mit −6 dBFS (Ausgangspegel 0,366 effektiv), dann `drum.clear()` und Eingang 0. Spitze des Ausgangs bezogen auf den Pegel vorher: bis 1 ms −5,3 dB; bis 10 ms −6,3 dB; 10–50 ms −18,3 dB; 50–100 ms −14,6 dB; 100–300 ms −17,2 dB; 300–1000 ms −25,1 dB (48 kHz; 192 kHz gleich bis auf 0,6 dB). Der Rest der Schaltung (Koppelkondensatoren, Halbbänder) wird nach dem Leeren wieder auf die Trommel geschrieben und kommt als Echo zurück. — Beleg: `rt.cpp reset`, `rt1.log`
- **B14 (bestätigt)** `init` zweimal auf demselben `Core` gegen frischen `Core`: größte Abweichung 3,97·10⁻⁵. `Drum::setup` setzt `rng` nicht zurück; `hm`/`hmT` bleiben ebenfalls stehen. — Quelle: `engine/src/wisent_core.hpp:176,182,210–214`; Beleg: `wasmemu.cpp`, `wasmemu.log`

### Inferences
- **B4, Vorschlag:** Am Ende von `init` den Ruhezustand sichern (`rec.run.h/vp/vp1/ip`, `pb.run.…`, `g5b`, `dry`) und eine Funktion `Core::rest()` anbieten, die ihn ohne Speicheranforderung zurückkopiert, die Halbbänder zurücksetzt (`upG`, `dnDry` auf die Ruhewerte wie in `init`, die übrigen auf 0), `dx`, `dq`, `dph`, `emf`, `eye` löscht und die Trommel leert. Die Ruhespannungen hängen nicht an den Reglern (alle Potis liegen hinter Koppelkondensatoren), der gesicherte Zustand bleibt also nach `apply` gültig – das sollte bei der Umsetzung mit einer Prüfung belegt werden (vermutet, nicht gemessen). `pl_process_impl` und `ws_reset` rufen dann `rest()` statt `drum.clear()`. Dieselbe Funktion heilt B1.
- Die Angabe im Plugin-Kommentar „Ruhezustand einschwingen (etwa 0,1 s)" stimmt mit der Messung (activate 54–58 ms im Plugin-Bau, 0,08–0,2 s im Prüfprogramm).

### Gaps
- Ob die Ruhespannungen wirklich bei jeder Reglerstellung gleich sind (Voraussetzung für den Vorschlag), wurde nicht gemessen.

---

## 6. Rechenzeit

### Takeaway
Grundstellung 21–28 % eines Kerns bei 44,1–192 kHz (passt zu den 22 % der Dokumentation); schlimmster Fall mit schwingender Schleife 46–55 % bei 44,1/48 kHz und 70–73 % bei 96/192 kHz. Keine Fehlschläge, keine Verlangsamung durch Denormale; auffällig ist nur der hohe Newton-Aufwand bei Übersteuerung (B10).

### Cited Findings
- Thread-CPU-Zeit über 5 s (nach 1 s Vorlauf), `-O2`: — Beleg: `rt.cpp cpu`, `rt3.log`

  | Rate | Grundstellung, Rauschen −16 dBFS | REPEAT alle Köpfe, SWELL 10, INPUT 10, Rauschen 0 dBFS | dazu 60 Hz, Varispeed 2, WOBBLE 10 |
  |---|---|---|---|
  | 44,1 kHz | 4664 ns = 20,6 % | 10 511 ns = 46,4 % | 11 084 ns = 48,9 % |
  | 48 kHz | 4757 ns = 22,8 % | 10 648 ns = 51,1 % | 11 350 ns = 54,5 % |
  | 96 kHz | 2900 ns = 27,8 % | 7254 ns = 69,6 % | 7643 ns = 73,4 % |
  | 192 kHz | 1358 ns = 26,1 % | 3663 ns = 70,3 % | 3775 ns = 72,5 % |

- Newton im schlimmsten Fall bei 48 kHz: 170 177 von 240 000 Abtastwerten brauchen im zweiten Aufnahmeschritt ≥ 21 Iterationen (Grundstellung: Schwerpunkt 9–14); größte Zahl der Durchgänge 7 (6 Gauß-Seidel-Durchgänge ohne Einigung, dann gemeinsame Lösung); Fehlschläge 0/0. — Beleg: `rt3.log`
- `wisenttest cpu` (5 s Rauschen, Grundstellung): 5370 ns (`-O3`, ruhiger Rechner), 7054 ns (`-O2`, Rechner belastet); `SCHALTPLAN.md` nennt 4,5 µs/22 %. — Beleg: `run_O3_single.log`, `run_O2_all_48000.log`; Quelle: `docs/wisent/SCHALTPLAN.md` (Abschnitt Prüfung)
- Längster 64er-Block (Thread-CPU): Grundstellung 28–81 % Echtzeit, schlimmster Fall 72–241 %. Diese Höchstwerte sind auf dem gemeinsam benutzten Rechner nicht belastbar (Fenster 0,3–1,5 ms); `rtcheck` mit Block 256 zeigt in der Grundstellung höchstens 20–45 %. — Beleg: `rt3.log`, `rtcheck.log`
- Zusatzlast beim Gleiten: 82 µs je `apply` alle 667 µs (48 kHz) = etwa 12 % eines Kerns zusätzlich während 53 ms; bei kleinen Blöcken mehr (B2). — Beleg: `rt1.log`

### Inferences
- **B10:** Bei Übersteuerung einigen sich die Gruppen Mischer (V5A/V5B) und Aufnahmeröhre (V6A) langsam; sechs Durchgänge laufen leer, bevor die gemeinsame Lösung greift. Möglicher Gewinn: bei diesem Netz nur eine Gruppe (8 Tore, eine 8×8-Zerlegung je Schritt) oder nach zwei Durchgängen ohne Fortschritt sofort gemeinsam lösen. Nicht gemessen, nur aus den Zählern geschlossen.
- Reserve: Bei 96 kHz und schwingender Schleife liegt das Mittel bei 70 % eines Kerns auf diesem Rechner; mit dem Aufschlag durch `apply` und einem langsameren Rechner sind Aussetzer möglich. Die Dokumentation nennt nur die Grundstellung.

### Gaps
- Rechnertyp unbekannt, Zeiten unter Fremdlast; absolute Werte nur als Größenordnung.

---

## 7. Warnungen des Übersetzers

### Takeaway
Mit `-Wall -Wextra -Wconversion -Wshadow` zeigt keine Warnung in `wisent_core.hpp` oder im hier benutzten Teil von `dk.hpp` auf einen echten Fehler.

### Cited Findings
- g++ 13.3: 16 Warnungen insgesamt (10 × `-Wmisleading-indentation`, 4 × `-Wshadow`, 2 × `-Wconversion`). In `wisent_core.hpp`: Zeilen 70, 232, 273, 315 (mehrere Anweisungen auf einer Zeile hinter `if`/`for`; die Logik ist jeweils richtig gelesen: z. B. Zeile 273 zwei getrennte Schleifen, Zeile 232 `return g` außerhalb des `if`); Zeile 248 (`const int i` verdeckt den Parameter `i` von `Drum::write`, der an dieser Stelle nicht mehr gebraucht wird); Zeilen 204 und 311 (`size_t`/`long` → `double`, Werte klein). — Beleg: `warn_gcc.log`
- clang 18: 338 Warnungen, davon 332 × `-Wsign-conversion` (`int` als Index in `std::vector`), 4 × `-Wshadow`, 2 × Ganzzahl → Gleitkomma. Die Indizes sind an allen Stellen nicht negativ: Ringpuffer-Zugriffe werden vorher mit `while (q < 0) q += N` bzw. `if (a < 0) a += N` gefaltet (Zeilen 201, 238, 247, 259); Zeile 358 (`long n` aus `lround(t/dt)`) wird vor dem Zugriff mit `n >= N || t >= tmax` geprüft, `t` ist nie negativ. — Beleg: `warn_clang.log`
- `dk.hpp`: `q` (Zeilen 300, 333) und `v0` (Zeile 389) verdecken Mitglieder von `Runner` als Schleifen- bzw. Hilfsgröße; ohne Wirkung. — Beleg: `warn_gcc.log`
- Keine Warnung zu unbenutzten Ergebnissen, nicht gesetzten Größen oder Vergleichen mit Vorzeichenwechsel.

### Inferences
- **In Ordnung.** Empfehlung nur zur Lesbarkeit: die verdeckenden Namen (`i` in Zeile 248, `q`, `v0`) umbenennen, damit `-Wshadow` künftig echte Fälle zeigt.

### Gaps
- Keine statische Analyse über die Warnungen hinaus (kein clang-tidy, kein `-fanalyzer`).

---

## Geprüft und in Ordnung gefunden (Zusammenstellung)

- Halbbänder: Koeffizienten, Sperrdämpfung 99,3 dB, Welligkeit, Verstärkung, Zweigzuordnung, Feldgrößen (Abschnitt 2).
- Gemeldete Latenz 3 / 0 / 8 / 22 bei allen Raten einschließlich der Grenzfälle 87 999, 176 399, 352 799 Hz und bis 768 kHz (Abschnitt 2).
- Ratenwahl `os`/`dec`: keine unzulässige Kombination möglich (`dec` > 1 nur ab 176,4 kHz, dann ist `os` immer 1); `tick` mit `dec` = 2 und 4 führt Reste richtig über Aufrufgrenzen; bitgleich bei jeder Blockteilung (Abschnitt 3).
- Trockener Weg und Echo 50 Hz … 5 kHz bei allen Raten ab 32 kHz innerhalb 0,01–0,1 dB der Kleinsignalrechnung; eingeschwungene Schleifenverstärkung bis 5 kHz ratenfest auf 0,15 dB (Abschnitt 3).
- Echozeit: 74,398 ms + 10–14 µs bei allen Raten ab 44,1 kHz (Abschnitt 3).
- `carry` und Start: kein Einschaltstoß, gleiche Ruhespannungen bei allen Raten, 0 Newton-Fehlschläge (Abschnitt 5).
- Rang-1-Nachführung des Übersetzers: auf 10⁻¹³ gleich der vollen Übersetzung (Abschnitt 4).
- Abtastwert-Pfad ohne Speicheranforderung, Schloss, Ein-/Ausgabe; FTZ/DAZ im Plugin gesetzt; keine Verlangsamung beim Abklingen (Abschnitt 4).
- Speichersicherheit: ASan/UBSan und valgrind ohne Meldung, auch mit Varispeed-Grenzen, WOBBLE, verschobenen Köpfen, allen Raten (Abschnitt 1).
- Eingänge bis ±500 FS (±100 V), Gleichspannung, nicht endliche Reglerwerte: stabil (Abschnitt 4).
- `ws_process` (Seite) rechnet bei festen Reglern bitgleich zum Kern (Abschnitt 1).

## Ausgeführte Befehle

Alle in `/home/claude/scratch/kern/`, mit `S=/home/claude/colonade/tonestack/engine`:

```
g++ -O3 -std=c++17 -I$S/src $S/tests/wisenttest.cpp -o wisenttest_O3          # wie build.sh:158
g++ -O2 -std=c++17 -I$S/src $S/tests/wisenttest.cpp -o wisenttest_O2
g++ -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -std=c++17 -I$S/src $S/tests/wisenttest.cpp -o wisenttest_asan
for t in dc time heads wobpitch loop pattern thr tone wob lat level cpu; do ./wisenttest_O3 $t; done     # run_O3_single.log
./wisenttest_O2 all; for f in 44100 96000 22050 192000 384000 32000 88200; do FS=$f ./wisenttest_O2 all; done   # run_O2_all_*.log
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=0 ./wisenttest_asan <dc|time|heads|wobpitch|loop|pattern|tone|wob|lat|level|cpu>
FS=8000 ./wisenttest_asan time; FS=192000 ./wisenttest_asan time; FS=384000 ./wisenttest_asan time             # asan.log

g++ -O2 -std=c++17 -I$S/src hb.cpp -o hb && ./hb                       # Halbbänder
g++ -O2 -std=c++17 -I$S/src rates.cpp -o rates && ./rates              # 21 Raten: Einrichten, Latenz, trocken, Echo, Schleife → rates.log
g++ -O2 -std=c++17 -I$S/src loop.cpp -o loop && ./loop                 # offene Schleife, Echo ohne Übersprechen, Echozeit → loop.log
g++ -O2 -std=c++17 -I$S/src burst.cpp -o burst && ./burst; TSW0=1 ./burst
g++ -O2 -std=c++17 -I$S/src multi.cpp -o multi && ./multi              # B3 → multi.log
g++ -O2 -std=c++17 -I$S/src rt.cpp -o rt
./rt alloc; ./rt extreme; ./rt reset                                   # rt1.log
./rt blocks; ./rt denorm                                               # rt2.log
./rt cpu                                                               # rt3.log
g++ -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -std=c++17 -I$S/src rt.cpp -o rt_asan
./rt_asan alloc; ./rt_asan extreme; ./rt_asan reset                    # asan.log
g++ -O2 -std=c++17 -I$S/src glide.cpp -o glide && ./glide              # B2, B9 → glide.log
g++ -O1 -g -std=c++17 -I$S/src mini.cpp -o mini_g
valgrind -q --error-exitcode=9 --track-origins=yes ./mini_g            # valgrind.log
g++ -O2 -std=c++17 -I$S/src wasmemu.cpp -o wasmemu && ./wasmemu        # B7, Übersetzer, B14 → wasmemu.log
g++ -O2 -std=c++17 -Wall -Wextra -Wconversion -Wshadow -I$S/src -fsyntax-only -x c++ -   (Kern einbinden, init + tick)   # warn_gcc.log
clang++ -O2 -std=c++17 -Wall -Wextra -Wconversion -Wshadow -I$S/src -fsyntax-only mini.cpp                                # warn_clang.log
g++ -O2 -std=c++17 -fPIC -shared -fvisibility=hidden -DTS_NO_GUI -I$S/src -I$S/gen -I$S/third_party $S/clap/wisentplugin.cpp -o Wisent_nogui.clap -lpthread
g++ -O2 -std=c++17 -I$S/third_party $S/tests/rtcheck.cpp -ldl -lpthread -o rtcheck
./rtcheck ./Wisent_nogui.clap 2 256; ./rtcheck ./Wisent_nogui.clap 2 16; ./rtcheck ./Wisent_nogui.clap 2 1   # rtcheck.log
```

Hinweis zur Nachstellung: Das Plugin für `rtcheck` wurde ohne Oberfläche und ohne die Härtungsschalter aus `build.sh` gebaut (`-O2` statt `-O3`); für Zeiten gilt deshalb dieselbe Vorsicht wie oben.
