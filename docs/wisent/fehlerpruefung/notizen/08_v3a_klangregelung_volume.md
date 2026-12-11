# Block 08: Echo-Rückgewinnung V3A, Klangregelung (BASS/TREBLE), VOLUME – bis vor den Mischpunkt/V4B

Prüfer-Notizen, Stand 2026-12-11. Repository nur gelesen (`/home/claude/colonade/tonestack`), nichts verändert. Eigene Prüfprogramme in `/home/claude/scratch/klang/` (`t1.cpp` … `t5.cpp`, `nodal.py`); sie binden `engine/src/wisent_core.hpp` per absolutem Pfad ein. Alle Messwerte unten stammen aus diesen Programmen (g++ -O2/-O3, 48 kHz, wenn nicht anders angegeben).

Einstufungen: **Fehler** / **wahrscheinlich Fehler** / **Auffälligkeit** / **in Ordnung**. „Bestätigt“ = selbst gerechnet oder gemessen; „vermutet“ = nicht nachgemessen.

Kurzübersicht der Befunde (Einzelheiten in den Abschnitten):

| Nr. | Datei:Zeile | Befund | Einstufung | Status |
|---|---|---|---|---|
| B1 | `engine/clap/wisentplugin.cpp:162`, `engine/wasm/wisent_wasm.cpp:29-30` | Gleitzeit der Regler und Zahl der Netz-Neuübersetzungen hängen von der Blockgröße des Hosts ab (Zähler beginnt in jedem Block neu) | Fehler | bestätigt |
| B2 | `engine/src/wisent_core.hpp:303-323` (318-321) | Eichung (`gOut`, `drum.kh`) hängt von der Einstellung im Augenblick von `init()` ab: gleiche Regler, anderer Pegel (Echo bis +1,4 dB, trocken bis +0,2 dB) | Fehler (Reproduzierbarkeit); Hauptanteil liegt im Nachbarblock Kopfstufe | bestätigt |
| B3 | `engine/src/wisent_core.hpp:268-270`, `engine/wasm/wisent_wasm.cpp:35-41` | Frequenzgang-Anzeige rechnet analog (ohne Verzerrung der Frequenzachse durch die Trapezregel); Ton weicht im Block bis +0,55 dB (48 kHz) bzw. +0,65 dB (44,1 kHz) bei 10–12 kHz ab, darüber mehr | Auffälligkeit | bestätigt |
| B4 | `web/tonestack/wisent-echoreck/index.html:422` | Text „V3A und V4B am Arbeitspunkt linearisiert“ ist seit 1.1 falsch (V3A ist nichtlineare Röhre) | Fehler (Dokumentation) | bestätigt |
| B5 | `web/tonestack/wisent-echoreck/index.html:430` | „Echo bei VOLUME 10 etwa (−11 dB − Spitzenpegel)“ – SCHALTPLAN.md:106 nennt seit 1.8 −15 dB; „Frequenzgang … gegen Zeitbereich auf 0,1 dB“ gilt nur bei 1 kHz | Auffälligkeit (Dokumentation) | bestätigt (Textvergleich, B3) |
| B6 | `engine/src/wisent_core.hpp:298`, `engine/clap/wisentplugin.cpp:145` | `apply()` im Audio-Thread: 418 Speicheranforderungen (243 kB) je Aufruf, beide Teilnetze werden neu gebaut, auch wenn nur BASS/TREBLE/VOLUME dreht | Auffälligkeit (Echtzeit, Aufwand) | bestätigt |
| B7 | `engine/src/wisent_core.hpp:71-76` | Stufen des Gleitens (alle 32 Abtastwerte) hörbar als Seitenbänder im Abstand 1,5 kHz, −45 … −52 dB unter dem Echo | Auffälligkeit | bestätigt |
| B8 | `engine/src/wisent_core.hpp:138` (V3A im Wiedergabenetz, einfache Rate) | V3A ohne Überabtastung: bei starker Übersteuerung (nur schwingende Schleife mit Varispeed 2×) Aliasing bis −26 dB | Auffälligkeit | bestätigt |
| B9 | `engine/src/wisent_core.hpp:136-137`, `docs/wisent/SCHALTPLAN.md:81` | Kommentar „bei gesättigtem Draht … übersteuert ihr Gitter“: bei Normaldrehzahl bleibt V3A praktisch linear, begrenzt wird nur mit Varispeed schnell | Auffälligkeit (Kommentar zu allgemein) | bestätigt |
| B10 | `engine/src/wisent_core.hpp:54` | `va3`, `ia3` werden nirgends benutzt (Rest aus 1.0) | Auffälligkeit (toter Code) | bestätigt |
| B11 | `engine/tests/wisenttest.cpp:101-105` | Prüfung `tone` prüft nur die Richtung (≥ 10 dB), keine Kurve, keine Anschläge, kein Zeitbereich | Auffälligkeit (Prüflücke) | bestätigt |
| B12 | `engine/src/wisent_core.hpp:268-269` | `Net1::response` linearisiert am augenblicklichen Zustand (`run.Jd`), nicht am Ruhepunkt | Auffälligkeit (derzeit ohne Wirkung) | bestätigt |

---

## 1. Stimmen Bauteilwerte und Verdrahtung von V3A, Klangregelung und VOLUME mit SCHALTPLAN.md überein (Werte, Knoten, Drehrichtung, Kennlinie)?

### Takeaway
Ja. Jeder Widerstand, Kondensator und jedes Poti des Blocks stimmt in Wert, Einheit, Knoten und Drehrichtung mit `docs/wisent/SCHALTPLAN.md:56-58` überein; eine unabhängig aus dem Plantext aufgestellte Knotenanalyse deckt sich mit dem Modell auf 0,001 dB. Gegen den Originalplan selbst (nicht im Repository) konnte ich nicht prüfen.

### Cited Findings
- Plan: „G → 10 nF → V3A (½ ECC83, Anode 47 k an B+2, Kathode 1,5 k ∥ 22 nF; Plan 1,4 V) → 22 nF → passive Baxandall-Klangregelung → VOLUME 0,5 M → 330 k → Mischpunkt“, „BASS: 47 k, 1 M mit 2,2 nF/22 nF, 10 k; Abgriff über 100 k“, „TREBLE: 220 pF, 1 M, 2,2 nF“ — Quelle: `/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md:56-58`
- Bauteile im Kern: `ra3 = 47e3, rk3 = 1.5e3, ck3 = 22e-9, c3o = 22e-9, rbs1 = 47e3, pbass = 1e6, cb1 = 2.2e-9, cb2 = 22e-9, rbs2 = 10e3, rbo = 100e3, ctr1 = 220e-12, ptreb = 1e6, ctr2 = 2.2e-9, pvol = 0.5e6`, `rmix = 330e3`, `rg3 = 470e3`, `c3i = 10e-9`, `b2 = 220` — Quelle: `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:49-56`. Alle Werte = Plan. **In Ordnung.**
- Netzliste — Quelle: `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:131,138-141,143`:
  - V3A: Gitter `G` (470 k an Masse, 10 nF von `Gs`), Anode `p3` über 47 k an `B2p` (220 V), Kathode `k3` mit 1,5 k ∥ 22 nF, Cgk 1,6 pF, Cga 1,7 pF; 22 nF `p3`→`t1`.
  - BASS: `t1` –47 k– `b4`; Poti 1 M `b4`–`bw`–`b5`; `b5` –10 k– Masse; 2,2 nF über `b4`–`bw` (obere Hälfte), 22 nF über `bw`–`b5` (untere Hälfte); `bw` –100 k– `vo`.
  - TREBLE: `t1` –220 pF– `tt`; Poti 1 M `tt`–`tw`–`tb`; `tb` –2,2 nF– Masse; Schleifer `tw` direkt (1 Ω) an `vo`.
  - VOLUME: Poti 0,5 M `vo`–`vw`–Masse, Schleifer `vw` –330 k– `mx`.
  - Das ist die klassische passive Baxandall-/James-Anordnung (kleiner Kondensator über der oberen, großer über der unteren Poti-Hälfte; Höhenschleifer direkt, Bassschleifer über 100 k). **In Ordnung.**
- Drehrichtung: `Helpers::pot(a, w, b, R, x)` legt `R·(1−x)` zwischen a und w und `R·x` zwischen w und b (`wisent_core.hpp:95`); x = 1 → Schleifer am „heißen“ Ende. BASS 1 → Schleifer an `b4` (mehr Tiefen), TREBLE 1 → Schleifer an `tt` (mehr Höhen), VOLUME 1 → `vw` = `vo` (voll). Gemessen (Übertragung Anode → `vo`, VOLUME 10): BASS 0/10 bei 100 Hz −35,4 / −11,0 dB; TREBLE 0/10 bei 10 kHz −34,6 / −3,3 dB; VOLUME 0 / 5 / 10 bei 1 kHz −112 / −16,35 / 0 dB. **In Ordnung** (Beschriftung = Wirkung).
- Kennlinien: BASS/TREBLE linear, VOLUME über `taperA` (15 % in der Mitte), so dokumentiert in `SCHALTPLAN.md:101-103` und `wisent_core.hpp:31-32`. `taperA(0,5) = 0,1500` nachgerechnet. Die Zuordnung „A = linear, B = logarithmisch“ ist als Annahme ausgewiesen (dokumentierte Abweichung, kein Befund). Folge der linearen 1-M-Potis, gemessen bei 10 kHz: TREBLE 0 → 2,5 → 5 → 7,5 → 10 = −34,6 / −16,4 / −14,0 / −10,9 / −3,3 dB, d. h. der Regler wirkt fast nur an den Enden (18 dB im ersten Viertel, 7,6 dB im letzten). Das ist die Physik dieser Schaltung mit linearem Poti und in `SCHALTPLAN.md:103` angedeutet („Mittelstellung ist nicht linear im Frequenzgang“).
- Unabhängige Kontrolle: eigene komplexe Knotenanalyse in Python/numpy (`/home/claude/scratch/klang/nodal.py`), nur aus dem Plantext Zeile 56-59 aufgestellt, 25 Stellungen (BASS und TREBLE je 0 / 0,25 / 0,5 / 0,75 / 1) × 10 Frequenzen 20 Hz–20 kHz, Übertragung `vo/p3`: größte Abweichung gegen `Net1::response` des Kerns 0,000 dB (auf drei Nachkommastellen identisch).

### Inferences
- Die Übereinstimmung auf 0,001 dB zeigt, dass Netzliste und Plantext dieselbe Schaltung beschreiben; sie zeigt nicht, dass der Plantext die Nachzeichnung richtig wiedergibt.
- B10: `Parts::va3 = 174.6, ia3 = 0.94e-3` (`wisent_core.hpp:54`) kommen im Kern, im Test, im Plugin und im WebAssembly-Teil sonst nirgends vor (grep). Seit V3A als Röhre gerechnet wird, sind sie tot; der Kommentar „Arbeitspunkte V3A“ führt in die Irre. Vorschlag: streichen oder als „nur zur Kontrolle“ kennzeichnen. Die Werte selbst passen zum Modell (Uak 174,65 V, Ia 0,935 mA).

### Gaps
- Die Quelle der Werte (Nachzeichnung Duchert, Werksplan) liegt nicht im Repository. Eine Websuche nach einem lesbaren Plan des PE 603 T mit den Werten der Klangregelung brachte in der verfügbaren Zeit keine verwertbare Fundstelle mit Zahlen (Treffer wie radiomuseum.org „Echorec PE603-T“ und effectrode.com „Binson Echorec“ habe ich nicht auf Bauteilwerte hin ausgewertet). Ob 2,2 nF wirklich oben und 22 nF unten liegt, ob R vor dem Basspoti 47 k (und nicht 100 k wie im Lehrbuch) ist und ob 22 nF an der Kathode von V3A stimmt (Ecke 4,8 kHz, s. Abschnitt 2), ist daher nur gegen SCHALTPLAN.md geprüft.
- Kennbuchstaben A/B der Potis (lin/log): Annahme des Projekts, von mir nicht unabhängig belegt.

---

## 2. V3A: Arbeitspunkt und Verstärkung von Hand gegen das Modell; Übersteuerung plausibel und im Löser stabil?

### Takeaway
Arbeitspunkt und Verstärkung stimmen mit der Handrechnung überein (Kathode 1,403 V gegen Plan 1,4 V; Verstärkung 13,9 bei 1 kHz, von Hand 13,92). Die Übersteuerung verhält sich plausibel und der Löser bleibt weit über jeden realistischen Pegel hinaus stabil; allerdings wird V3A im Modell nur bei schwingender Schleife mit schnellem Varispeed wirklich übersteuert, und dann entsteht Aliasing, weil die Stufe mit einfacher Rate rechnet.

### Cited Findings
- Ruhepunkt (eigener Lauf `t1 dc`, Wiedergabenetz 3 s eingeschwungen): Anode 176,05 V, Kathode 1,4027 V, Ugk −1,4027 V, Uak 174,65 V, Ia 0,9351 mA, Gitterstrom 3,6·10⁻¹³ A. Von Hand: 1,4027 V / 1,5 k = 0,935 mA; 220 V − 47 k · 0,935 mA = 176,05 V. Plan: 1,4 V an der Kathode (`SCHALTPLAN.md:56,81`). **In Ordnung.** — Quelle Modell: `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:28,138`
- Kleinsignalwerte am Ruhepunkt aus dem Röhrenmodell: S = 1,449 mA/V, Ri = 69,0 kΩ, µ = 100. Größenordnung passt zu einer 12AX7 bei rund 175 V / 0,94 mA (Datenblattpunkte 250 V/1,2 mA: 1,6 mA/V, 62,5 kΩ; 100 V/0,5 mA: 1,25 mA/V, 80 kΩ – aus dem Gedächtnis, nicht neu nachgeschlagen).
- Verstärkung Gitter → Anode, Modell (`Net1::response`) gegen Handformel V = µ·R_L / (R_L + Ri + (µ+1)·Z_k) mit R_L = 47 k ∥ Z_Last (Z_Last = Eingangsimpedanz von 22 nF + Klangregelung + VOLUME + 330 k, eigene Rechnung) und Z_k = 1,5 k ∥ 22 nF, Regler in Mitte, VOLUME 10:

  | f | Z_Last | Modell | von Hand |
  |---|---|---|---|
  | 50 Hz | 681 k | 16,788 (24,50 dB) | 16,788 |
  | 300 Hz | 265 k | 16,260 | 16,260 |
  | 1 kHz | 99 k | 13,918 (22,87 dB) | 13,919 |
  | 3 kHz | 59,5 k | 12,400 | 12,402 |
  | 5 kHz | 55 k | 13,835 | 13,839 |
  | 10 kHz | 53 k | 18,249 (25,2 dB) | 18,257 |
  | 20 kHz | 52,5 k | 22,948 (27,2 dB) | 22,963 |

  Grenzwerte ohne Last: 17,6 (Kathode unüberbrückt) und 40,5 (voll überbrückt). Der 22-nF-Kathodenkondensator hebt also die Höhen an (Ecken 4,8 kHz und rund 11 kHz); die Last durch die Klangregelung drückt die Verstärkung zwischen 1 und 3 kHz. **In Ordnung** (Modell = Handrechnung; Restunterschied < 0,1 % durch Röhrenkapazitäten).
- Übersteuerung, Sinus am Gitter (eigener Lauf `t3`, 48 kHz, 1 kHz):

  | Gitter (Spitze) | Anode | k2 | k3 | Newton max | fails |
  |---|---|---|---|---|---|
  | 0,2 V | 173,2…178,8 V | −49,5 dB | −83 dB | 2 | 0 |
  | 0,73 V | 165,7…185,9 V | −38,1 dB | −60,5 dB | 2 | 0 |
  | 2 V | 146,7…200,5 V | −27,8 dB | −41,2 dB | 3 | 0 |
  | 5 V | 121…213 V, Gitter-Gleichanteil −0,64 V | −16,1 dB | −19,9 dB | 4 | 0 |
  | 30 V | 104…216 V, Gitter-Gleichanteil −13,8 V | −9,6 dB | −21 dB | 9 | 0 |

  Unsymmetrische Begrenzung (Sperren Richtung 220 V, Gitterstrom auf der anderen Seite), Verschiebung des Gittergleichwerts durch Gitterstrom über die 10 nF (Sperrschwingen-Effekt), Kathode steigt mit: physikalisch plausibel. **In Ordnung.**
- Härtetest (Rauschen und Rechtecksprünge auf alle vier Kopfeingänge): ±1 V und ±10 V EMK: 0 Fehlschläge, höchstens 20 Newton-Schritte; ±100 V: 2 Fehlschläge; ±1000 V: 13 117 Fehlschläge, Ausgang bleibt endlich. Realistische EMK liegt bei einigen 10 mV. **In Ordnung** (Löser stabil mit mindestens Faktor 100 Reserve).
- Aussteuerung im ganzen Gerät (eigener Lauf `t5`, 12 s, Ton 440 Hz 2 s, dann Ausklang; Ugk um den Ruhepunkt −1,40 V):
  - REPEAT Kopf 2, LENGTH OF SWELL 5, −20 dBFS: ±0,10 V.
  - REPEAT Kopf 2, LENGTH OF SWELL 5, 0 dBFS, INPUT 10 (Draht gesättigt): −0,77 … +0,63 V, Gitterstrom höchstens 1,3 nA, Anode 152…195 V.
  - REPEAT Kopf 2, LENGTH OF SWELL 10 (schwingt), 50 Hz, Varispeed 1×: ±0,20 V, Ausgang −23,7 dBFS.
  - REPEAT Kopf 1, LENGTH OF SWELL 10, Varispeed 2×: −9,9 … +1,49 V, Gitterstrom bis 40 µA, Anode 122…199 V, Ausgang +1,4 dBFS; alle Köpfe: −12,1 … +1,54 V, +1,6 dBFS. Newton höchstens 11 Schritte, 0 Fehlschläge in beiden Netzen.
- Aliasing der Stufe (einfache Rate, `t5`): Sinus 2,9 kHz, Gitter 2 / 3 / 5 V Spitze: nicht harmonische Anteile am Ausgang −114 / −72 / −46 dB gegen den Grundton; Sinus 5,3 kHz, Gitter 1 / 2 / 3 / 5 V: −98 / −58 / −35 / −26 dB. Bis 1 V Spitze unter −97 dB.

### Inferences
- B9 (Auffälligkeit): Der Kommentar `wisent_core.hpp:136-137` („bei gesättigtem Draht und vor allem bei schwingender Schleife … übersteuert ihr Gitter; sie begrenzt dann den Echopegel wie im Gerät“) ist für die Normaldrehzahl zu allgemein: Bei gesättigtem Draht bleibt Ugk innerhalb −0,77 … +0,63 V um −1,40 V (kein Gitterstrom, k2 etwa −38 dB), und die mit 1× schwingende Schleife steuert V3A nur mit ±0,2 V aus. Wirklich begrenzt wird nur mit Varispeed schnell – so steht es auch in `SCHALTPLAN.md:81` („mit Varispeed schnell und hell“). Vorschlag: Kommentar darauf einschränken. „Wie im Gerät“ ist nicht belegbar (Varispeed gibt es am Original nicht).
- B8 (Auffälligkeit): In genau dem Fall, in dem V3A begrenzt (Varispeed 2×, Schleife schwingt, Ugk bis −12 V), liegt das Aliasing der Stufe nach den Sinusmessungen im Bereich −26 … −46 dB. `SCHALTPLAN.md:135` nennt Aliasing nur für die Aufnahmeseite. Vorschlag: entweder dokumentieren oder V3A samt Klangregelung mit doppelter Rate rechnen (die Halbbänder sind vorhanden); eine billige Zwischenlösung wäre ein Hinweis in der Doku, dass die Begrenzung bei Varispeed > 1,4× nicht aliasfrei ist.
- Abbruchgrenze des Newton-Verfahrens (`dk.hpp:278`, `tol = 1e-5` V absolut): Bei Gitterpegeln im µV-Bereich (3,5 µV) maß ich im Zeitbereich +0,4 … +0,9 dB Abweichung bei 2–5 kHz; ab 0,2 mV Gitterpegel ist nichts mehr messbar (< 0,01 dB bis 2 kHz). Nennpegel am Gitter rund 0,17 V. Praktisch ohne Bedeutung, **in Ordnung**; ich nenne es nur, weil es Messungen mit sehr kleinen Pegeln verfälscht.

### Gaps
- Ob das Original bei schwingender Schleife in V3A begrenzt (und nicht vorher in Mischer/Aufnahmestufe/Draht), ist ohne Messung am Gerät nicht zu entscheiden.
- Datenblattwerte der 12AX7 habe ich nicht neu nachgeschlagen; der Vergleich oben stützt sich auf die bekannten Kennwerte und auf den Planwert 1,4 V.

---

## 3. Klangregelung: Übertragungsfunktion von Hand/unabhängig gegen das Modell, 20 Hz–20 kHz, auch an den Anschlägen; Behandlung der Endstellungen; Plugin und Web gleich?

### Takeaway
Die Klangregelung ist richtig gerechnet: unabhängige Knotenanalyse und Kern stimmen in allen 25 geprüften Stellungen auf 0,001 dB überein, und der Zeitbereich folgt der Analogrechnung bis 15 kHz auf 0,03 dB. Die Anschläge sind sauber (Mindestwiderstand 1 Ω, kein singuläres System, Einfluss < 0,001 dB) und in Plugin und Web identisch, weil beide dieselbe Funktion `buildPb` benutzen.

### Cited Findings
- Analog (Anode `p3` → `vo`, VOLUME 10), Kern = Python auf 0,001 dB. Auszug (dB bei 20 / 100 / 1 k / 10 k / 20 k Hz):

  | BASS | TREBLE | 20 Hz | 100 Hz | 1 kHz | 10 kHz | 20 kHz |
  |---|---|---|---|---|---|---|
  | 0 | 0 | −43,98 | −35,00 | −21,82 | −34,58 | −40,50 |
  | 0 | 1 | −44,07 | −35,50 | −17,18 | −3,26 | −1,13 |
  | 0,5 | 0,5 | −17,53 | −22,43 | −18,36 | −13,99 | −13,95 |
  | 1 | 0 | −11,77 | −10,72 | −18,71 | −34,52 | −40,49 |
  | 1 | 1 | −11,82 | −10,98 | −18,42 | −3,44 | −1,17 |

  Vollständige Tabellen: `/home/claude/scratch/klang/tone_ac.txt` (Kern) und `tone_py.txt` (Python). Keine Abweichung > 0,5 dB, also nichts zu erklären.
- Plausibilität von Hand an einem Anschlag: BASS 0, tiefe Frequenzen: Teiler 10 k / (47 k + 1 M + 10 k) = −40,5 dB, mal Koppelkondensator 22 nF (−0,5 dB bei 20 Hz), mal Teiler 100 k gegen 500 k ∥ 371 k = 213 k (−3,3 dB) = −44,3 dB; Modell −43,98 dB. **In Ordnung.**
- Zeitbereich gegen Analogrechnung (`t1 td`, Gitterpegel 2–80 mV, BASS/TREBLE Mitte), `vo/p3`: 20 Hz–2 kHz ≤ 0,016 dB; 5–12 kHz +0,02 dB; 15 kHz +0,004 dB; 18 kHz −0,02 dB; 20 kHz −0,05 dB (48 kHz) bzw. −0,04 / −0,08 dB (44,1 kHz). Rechnet man die Analogformel bei der verzerrten Frequenz fs/π·tan(π·f/fs), stimmt sie exakt mit dem Zeitbereich überein – die Restabweichung ist also allein die Trapezregel. **In Ordnung.**
- Anschläge: `Helpers::pot` begrenzt jede Poti-Hälfte auf mindestens 1 Ω (`wisent_core.hpp:95`), `Net::r` zusätzlich auf 1 mΩ (`dk.hpp:100`); 0 Ω kommt nicht vor, die Leitwertmatrix bleibt regulär. Einfluss der 1 Ω statt 0 Ω an allen acht Eck-Stellungen: höchstens 0,001 dB (Python, 1 Ω gegen 1 µΩ). VOLUME 0: Schleifer liegt über 1 Ω an Masse, Echo −112 dB (nicht exakt stumm, aber unhörbar). Der Übersetzer rechnet an den Anschlägen (R < 10 Ω) bewusst voll neu statt mit Rang-1-Korrektur (`dk.hpp:216`). **In Ordnung.**
- Rang-1-Nachführung beim Drehen (`dk::Compiler`, `dk.hpp:198-226`): nach 20 000 zufälligen Schritten von BASS/TREBLE/VOLUME (je ±0,01, mit Anschlägen) größte relative Abweichung der Systemmatrizen gegen eine volle Übersetzung 3,6·10⁻⁸ (2370 volle, 17 631 schnelle Übersetzungen). **In Ordnung.**
- Plugin und Web: beide rufen `wisent::glideTo` und `Core::apply` → `buildPb` auf (`engine/clap/wisentplugin.cpp:145`, `engine/wasm/wisent_wasm.cpp:30`); Regler in beiden 0…10 → 0…1 (`wisentplugin.cpp:59`, `index.html:475`), Begrenzung über `clamp01` (`wisent_core.hpp:33,139-141`; NaN → 0,5). Anschläge also identisch. **In Ordnung.**

### Inferences
- B11 (Prüflücke): `wisenttest tone` (`engine/tests/wisenttest.cpp:101-105`) verlangt nur „BASS 1 mindestens 10 dB mehr als BASS 0 bei 100 Hz“ und dasselbe für TREBLE bei 7 kHz. Vertauschte Kondensatoren (2,2 nF/22 nF) oder ein falscher Wert würden diese Prüfung meist bestehen. Vorschlag: einige Stützwerte aus der Tabelle oben (z. B. Mitte: 20 Hz −17,5 / 200 Hz −24,4 / 1 kHz −18,4 / 10 kHz −14,0 dB für `vo/p3`) mit ±0,2 dB festschreiben und einmal im Zeitbereich nachmessen.

### Gaps
- Keine Messkurve eines echten PE 603 T zum Vergleich gefunden; die Prüfung ist eine Prüfung „Modell gegen Plan“, nicht „Modell gegen Gerät“.

---

## 4. Klangregelung nur im Echo-Weg? Wirkt VOLUME nur auf das Echo? Stimmt das mit Oberfläche/Beschreibung überein?

### Takeaway
Ja: BASS/TREBLE und VOLUME liegen nur im Echo-Weg; der trockene Weg und die Rückkopplung gehen daran vorbei. Der trockene Pegel ändert sich über die Last am Mischpunkt um höchstens 0,3 dB – das ist Schaltungsverhalten, kein Fehler. Oberfläche und Seite beschriften VOLUME richtig als Echopegel; zwei Textstellen der Webseite sind aber veraltet.

### Cited Findings
- Verdrahtung: trocken `dry` –330 k– `mx`; Echo `vw` –330 k– `mx`; `mx` –47 k– Masse (`wisent_core.hpp:143`). Die Rückkopplung zweigt an `F`–`N` in der Schaltermatrix ab, also vor V3A (`wisent_core.hpp:132-135`). Die Klangregelung liegt zwischen `t1` und `vo`, nur im Echo-Zweig (`:139-141`).
- Gemessen (`t2`, `Core::gains`, ein Kern, Werkseinstellung sonst):
  - Trocken bei 100 Hz / 1 kHz / 10 kHz über alle 27 Kombinationen VOLUME {0; 0,5; 1} × BASS {0; 0,5; 1} × TREBLE {0; 0,5; 1}: zwischen −0,47 und +0,02 dB. BASS/TREBLE ändern den trockenen Weg bei VOLUME ≤ 5 um 0,000–0,003 dB, bei VOLUME 10 um höchstens 0,09 dB (1 kHz) bzw. 0,16 dB (10 kHz).
  - VOLUME 0 → 10, trocken bei 1 kHz: −0,174 / −0,013 (bei 5) / +0,120 (bei 8) / 0,000 dB.
  - Echo (Kopf 2, 1 kHz) über VOLUME: 0 → −112 dB; 0,05 → −42,8; 0,1 → −36,1; 0,3 → −23,7; 0,5 → −16,35; 0,7 → −10,4; 0,9 → −4,4; 1 → 0 dB.
- Beschriftung: Plugin-Tooltip „VOLUME %.1f (echo level, log)“ (`engine/clap/wisentgui.hpp:98`), Seite „(Echopegel, logarithmisch …)“ (`web/tonestack/wisent-echoreck/index.html:519`), BASS/TREBLE „(5 = Mitte)“ (`index.html:520`, `wisentgui.hpp:98`). **In Ordnung.**
- B4 (Fehler, Dokumentation): Tabelle „Schaltung und Prüfung“ der Seite, Zeile Ausgang: „V3A und V4B am Arbeitspunkt linearisiert“ (`web/tonestack/wisent-echoreck/index.html:422`). Seit 1.1 ist V3A eine nichtlineare Röhre (`SCHALTPLAN.md:81`, `wisent_core.hpp:136-138`). Vorschlag: „V3A als Röhre (nichtlinear), V4B am Arbeitspunkt linearisiert“.
- B5 (Auffälligkeit, Dokumentation): `index.html:430` nennt „Echo bei VOLUME 10 etwa (−11 dB − Spitzenpegel des Eingangs in dBFS) gegen trocken“; `SCHALTPLAN.md:106` nennt für den Stand ab 1.8 −15 dB und −11 dB ausdrücklich „bis 1.7“. Vorschlag: Seite auf −15 dB nachziehen.

### Inferences
- „(5 = Mitte)“ ist mechanisch richtig, aber die Mitte ist klanglich nicht neutral (Mitte: 200 Hz liegt 6 dB unter 1 kHz und 10 dB unter 10 kHz, s. Tabelle Abschnitt 3). Das ist dokumentiert (`SCHALTPLAN.md:103`); ein Hinweis im Tooltip wäre freundlich, ist aber kein Fehler.
- VOLUME 0 lässt das trockene Signal durch (−0,17 dB). Das entspricht „volume of echo“.

### Gaps
- Eine README-Beschreibung des Wisent Echoreck mit Aussagen zu VOLUME gibt es im Repository nicht (`README.md` erwähnt das Gerät nicht; grep ohne Treffer). Geprüft habe ich deshalb Plugin-Tooltip, Webseite und SCHALTPLAN.md.
- Dass die Klangregelung des Originals nur auf das Echo wirkt, habe ich nur aus dem Plantext abgeleitet, nicht an einer unabhängigen Quelle belegt.

---

## 5. Frequenzgang-Anzeige in Plugin/Web: gleiches Modell, gleicher Signalweg, Abtastrate (Verzerrung nahe Nyquist bei 44,1 kHz)?

### Takeaway
Die Anzeige (nur Web; das Plugin hat keine) kommt aus demselben Netz und demselben Signalweg wie der Ton, rechnet die Elektronik aber als Analogschaltung – ohne die Frequenzverzerrung der Trapezregel und immer mit einer 48-kHz-Instanz. Im geprüften Block weicht der Ton dadurch bis 12 kHz um höchstens +0,55 dB (48 kHz) bzw. +0,65 dB (44,1 kHz) von der Anzeige ab; die Aussage der Seite „gegen die Rechnung im Zeitbereich auf 0,1 dB“ gilt nur bei 1 kHz. Dazu kommt, dass die Eichung von der Einstellung beim Einrichten abhängt (B2), wodurch Anzeige- und Ton-Instanz verschieden geeicht sein können.

### Cited Findings
- `Net1::response` verwirft die Abtastrate („`(void)fs`“) und ruft `dk::acResponse` auf, eine komplexe Knotenanalyse mit ω = 2πf (`wisent_core.hpp:268-270`, `dk.hpp:238-263`). `Core::gains` setzt daraus trocken/Echo/Schleife zusammen, über dieselben Netze `rec`/`pb` und denselben Ausgang `out` (`wisent_core.hpp:346-347`); die Trommel geht digital exakt ein (`drumH`, `:343`). Gleiches Modell, gleicher Weg. **In Ordnung** bis auf die Frequenzachse.
- Web: Anzeige-Instanz `P` wird fest mit 48 000 Hz eingerichtet (`engine/wasm/wisent_wasm.cpp:35`), der Ton läuft mit der Rate des AudioContext. Für die Elektronik ist das wegen der Analogrechnung gleichgültig; die Frequenzen 20 Hz–20 kHz in 120 Schritten setzt `index.html:486`.
- Plugin: keine Frequenzgang-Anzeige (`engine/clap/wisentgui.hpp`, kein Aufruf von `gains`/`response`).
- B3, gemessen (`t1 td`, Gitterpegel 2–80 mV, Regler Mitte, VOLUME 10), Zeitbereich minus Analogrechnung:

  | f | Gitter → `out` (Block), 48 kHz | 44,1 kHz | davon V3A (`p3/G`), 48 kHz | Klangregelung (`vo/p3`), 48 kHz |
  |---|---|---|---|---|
  | 1 kHz | −0,01 dB | — | −0,02 | +0,007 |
  | 5 kHz | +0,11 | — | +0,09 | +0,02 |
  | 8 kHz | +0,32 | +0,42 | +0,33 | +0,02 |
  | 10 kHz | +0,44 | +0,59 | +0,50 | +0,02 |
  | 12 kHz | +0,50 | +0,65 | +0,67 | +0,02 |
  | 15 kHz | +0,30 | +0,29 | +0,88 | +0,004 |
  | 18 kHz | −0,69 | −1,58 | +1,01 | −0,02 |
  | 20 kHz | −2,56 | −11,2 | +1,02 | −0,05 |

  (44,1-kHz-Spalte aus dem ersten Lauf mit sehr kleinem Pegel; dort sind nur die Zeilen ab 8 kHz verlässlich, weil sie exakt mit der Analogrechnung bei verzerrter Frequenz übereinstimmen.) Ursache im Block: die Höhenanhebung durch den Kathodenkondensator von V3A rutscht auf der verzerrten Achse nach unten; oberhalb 15 kHz kommt der Tiefpass 100 pF am Gitter V4B dazu.
- Nachbarblock, nur zur Einordnung: Kopfstufe (`G/h0`) Zeitbereich minus Analog bei 48 kHz: 12 kHz −0,14 dB, 15 kHz −0,98 dB, 18 kHz −3,2 dB, 20 kHz −6,1 dB.
- B2, gemessen (`t2`): `Core::init` eicht `drum.kh` aus `pb.response(…, PU_H0, "h0")` und `gOut` aus dem trockenen Weg mit der beim Aufruf übergebenen Einstellung (`wisent_core.hpp:304,318-321`; nur `s.dry` wird auf den Planwert gesetzt). Nach `init(X)` und anschließendem `apply(Werkseinstellung)`:

  | Einstellung X bei `init` | `gOut` | `kh` | trocken 1 kHz | Echo 1 kHz |
  |---|---|---|---|---|
  | Werkseinstellung | 0,27936 | 0,21723 | 0,000 dB | −6,543 dB |
  | VOLUME 0 | +0,174 dB | ±0 | +0,174 | −6,370 |
  | BASS 0, TREBLE 0 | +0,074 dB | ±0 | +0,074 | −6,469 |
  | INPUT 10 | +0,212 dB | ±0 | +0,212 | −6,332 |
  | Kopf 1 und 2 gedrückt (beide Reihen) | ±0 | +0,994 dB | 0,000 | −5,550 |
  | alle Kopftasten | ±0 | +1,372 dB | 0,000 | −5,172 |

  Derselbe Reglerstand klingt also je nach Zustand bei `activate` (Plugin, `wisentplugin.cpp:135`) bzw. beim ersten `ws_init`/`plotSet` (Web, `wisent_wasm.cpp:24,35`) verschieden laut: Echo bis +1,4 dB, trocken bis +0,2 dB. Anteil meines Blocks (VOLUME/BASS/TREBLE über die Last am Mischpunkt): höchstens 0,17 dB; der große Anteil (Kopftasten → `kh`) gehört zur Kopfstufe/Matrix.

### Inferences
- B3 Einstufung Auffälligkeit: bis 12 kHz ≤ 0,65 dB, darüber liefert die Trommel ohnehin kaum Pegel. Falsch ist aber die Aussage `index.html:430` „Echomuster und Frequenzgang dieser Seite gegen die Rechnung im Zeitbereich auf 0,1 dB“ in dieser Allgemeinheit; belegt ist sie nur bei 1 kHz (`wisenttest pattern`, `wisenttest.cpp:72-85`). Vorschlag: in `acResponse` (oder in `Net1::response`) für Netze, die im Ton mit der Rate fs laufen, bei der Frequenz fs/π·tan(π·f/fs) auswerten – `fs` wird schon übergeben und bisher verworfen; dann muss die Anzeige-Instanz die Rate des Tons kennen (`plotSet` mit `fsA` statt 48 000). Mindestens den Satz auf „bei 1 kHz“ einschränken.
- B2 Einstufung Fehler (Reproduzierbarkeit): Ein Projekt, das mit gedrücktem Kopf 1 gespeichert wurde, lädt 1,0 dB lauteres Echo als dieselbe Einstellung, die man von der Grundstellung aus eingestellt hat; Anzeige- und Ton-Instanz der Seite können auseinanderliegen. Vorschlag: in `Core::init` für das Einschwingen und die Eichung eine feste Bezugseinstellung nehmen (`Setting s; s.dry = v.td;` statt `Setting s = s0; s.dry = v.td;`) und danach `apply(s0)`. Der Rumpf dafür existiert schon in Zeile 323 (`if (s0.dry != s.dry) apply(s0);` → Bedingung auf „irgendein Unterschied“ erweitern).
- B12: `Net1::response` nimmt die Ableitungen der Röhren aus `run.Jd`, also vom letzten gerechneten Abtastwert (`wisent_core.hpp:269`). Mit laufendem Signal ändern sich die Ergebnisse (bei 16 mV am Gitter 0,03 dB, bei Übersteuerung beliebig). Zurzeit wird `response` nur in `init` nach 50 ms Stille und in der signalfreien Anzeige-Instanz benutzt – ohne Wirkung, aber eine Falle, falls das Plugin einmal eine Anzeige aus dem Ton-Kern bekommt.

### Gaps
- Den vollständigen Echo-Frequenzgang (Eingang → Trommel → Ausgang) habe ich nicht im Zeitbereich gegen `gains().echo` vermessen; die Zahlen oben betreffen den Weg Gitter V3A → Ausgang und, zur Einordnung, die Kopfstufe.
- Die 44,1-kHz-Werte unter 8 kHz habe ich nicht mit ausreichendem Pegel nachgemessen (bei 48 kHz: 5 kHz +0,11 dB).

---

## 6. Glätten von BASS/TREBLE/VOLUME („alle 32 Abtastwerte“): Zipper, Kosten der Neuübersetzung, Echtzeit, Blockgrößen ≠ Vielfache von 32

### Takeaway
Das Gleiten rechnet richtig (Zustände bleiben erhalten, Rang-1-Nachführung genau), hat aber einen echten Fehler: Der 32er-Zähler beginnt in jedem Host-Block neu, so dass Gleitzeit und Rechenlast von der Blockgröße abhängen (Block 1: 2 ms statt 67 ms und etwa 12-fache Last). Daneben stehen drei Auffälligkeiten: rund 420 Speicheranforderungen je Neuübersetzung im Audio-Thread, unnötiger Neuaufbau des Aufnahmenetzes, und Zipper-Seitenbänder bei −45 … −52 dB.

### Cited Findings
- Mechanik: `glideTo` bewegt jeden Regler je Aufruf um höchstens 0,01 (`wisent_core.hpp:71-76`); Plugin und WebAssembly rufen es am Anfang jedes Teilstücks von `ck = max(32, round(32·fs/48000))` Abtastwerten auf und übersetzen bei Änderung beide Netze neu (`engine/clap/wisentplugin.cpp:143-146,162-163`; `engine/wasm/wisent_wasm.cpp:29-31`). Voller Weg 0 → 10: 100 Schritte = 3200 Abtastwerte = 66,7 ms bei 48 kHz (Kommentar „etwa 70 ms“ stimmt für Blöcke, die Vielfache von 32 sind).
- B1 (Fehler, bestätigt): Die Schleife `for (i0 = 0; i0 < n; i0 += ck)` zählt je `process`-Aufruf neu. Nachgebaut (`t4`, BASS 0 → 10, 48 kHz):

  | Blockgröße | Zeit bis zum Ziel | apply() | Rechenzeit während des Gleitens (hier, langsamer Rechner) |
  |---|---|---|---|
  | 1 | 2,1 ms | 100 | 873 % Echtzeit |
  | 8 | 16,7 ms | 100 | 187 % |
  | 16 | 33,3 ms | 100 | 100 % |
  | 32 | 66,7 ms | 100 | 72 % |
  | 33 | 34,4 ms | 100 | 71 % |
  | 48 | 50,0 ms | 100 | 87 % |
  | 64 / 128 | 66,7 ms | 100 | 53 / 50 % |

  (Der Prüfrechner ist langsam: `tick()` 17 µs je Abtastwert statt der dokumentierten 4,5 µs; die Verhältnisse zählen.) Bei kleinen oder krummen Blöcken (Hosts mit variablen Blocklängen, Puffer 16/24) gleitet der Regler bis 32-mal schneller, und je Abtastwert kommt im Grenzfall eine ganze Neuübersetzung dazu (199 µs gegen 17 µs je Abtastwert, also rund 12-fache Last). Vorschlag: Zähler der seit dem letzten `follow()` gerechneten Abtastwerte im `Plugin` bzw. als statische Größe im WebAssembly-Teil führen und über Blockgrenzen weiterzählen.
- B6, Kosten (`t4`): `Core::apply` bei BASS-Bewegung 199 µs je Aufruf, davon Wiedergabenetz 133 µs und Aufnahmenetz 47,5 µs; das Aufnahmenetz hängt von BASS/TREBLE/VOLUME gar nicht ab (`buildRec`, `wisent_core.hpp:98-116`, benutzt nur `s.dry` und `s.input`), wird aber immer mitgebaut (`wisent_core.hpp:298`). Am Anschlag (VOLUME 0,99 ↔ 1,0, volle Inversion) 358 µs. Im Verhältnis: 32 Abtastwerte kosten 549 µs, `apply` also +36 % Last während des Gleitens bei Block ≥ 32.
- B6, Echtzeit: je `apply()` 418 Aufrufe von `operator new` mit zusammen 243 kB (gezählt mit überladenem `operator new`), dazu `std::map<std::string,int>` und Zeichenketten in `buildPb`/`buildRec` – im Audio-Thread, alle 32 Abtastwerte, solange ein Regler gleitet. Das ist die im ganzen Projekt übliche Bauweise (`dk.hpp:5`: „Das lineare Netz wird bei Änderungen (Potis) neu übersetzt“) und wird dort mit `rtcheck` überwacht; streng echtzeitsicher ist es nicht. Vorschlag für diesen Block: nur das betroffene Teilnetz neu übersetzen (BASS/TREBLE/VOLUME/SWELL/Tasten → `pb`; INPUT/DRY → `rec`); das spart ein Viertel der Zeit und die Hälfte der Speicheranforderungen.
- B7, Zipper (`t4`, Dauerton, nur Echo, Vergleich mit Gleiten je Abtastwert in 1/32-Schritten), Seitenbänder im Abstand fs/32 = 1500 Hz gegen den Grundton:
  - VOLUME 10 → 5, 1 kHz: 500 Hz −51,8 dB, 2500 Hz −52,0 dB (fein: −79,8 / −88,6 dB).
  - TREBLE 5 → 0, 3 kHz: 1500 Hz −45,4 dB, 4500 Hz −47,0 dB (fein: −79 / −77 dB).
  - BASS 5 → 10, 100 Hz: 1400 Hz −72,7 dB, 1600 Hz −73,2 dB (fein: −102 / −96 dB).
  - Differenz grob − fein über das Gleiten: −32,6 / −35,1 / −42,2 dB gegen das Signal. Kein Sprung über die normale Flankensteilheit des Signals hinaus (größter Schritt 0,0032 gegen 0,0033 vorher bei VOLUME).
- Richtigkeit: Die Kondensatorzustände bleiben beim Neuübersetzen erhalten (`Runner::set`, `dk.hpp:296`), die Rang-1-Nachführung weicht nach 20 000 Schritten um 3,6·10⁻⁸ ab (s. Abschnitt 3). Bei anderen Raten bleibt die Zeit gleich (`ck` skaliert, `wisentplugin.cpp:162`); bei 44,1 kHz ist `ck` = 32 statt 29,4, also 72,6 ms statt 66,7 ms – belanglos. **In Ordnung.**
- Web: der Rechen-Thread reicht Blöcke von 128 bzw. 4096 Abtastwerten durch (`web/tonestack/wisent-echoreck/wisent-render.js:16-23`, Worklet 128) – Vielfache von 32, B1 wirkt dort bei 48 kHz nicht; bei 96 kHz (`ck` = 64) ebenfalls nicht, bei 44,1 kHz auch nicht (`ck` = 32).

### Inferences
- B1 ist im Plugin hörbar und messbar, sobald der Host kleine oder wechselnde Blöcke liefert: schnelleres Gleiten (bei Block 1 praktisch ein Sprung in 2 ms → Knackgefahr) und Lastspitzen, die bei kleinen Puffern gerade dort auftreten, wo ohnehin wenig Reserve ist.
- B7 liegt an der Grenze der Hörbarkeit (−45 dB während höchstens 67 ms, verdeckt vom Nutzsignal); Einstufung Auffälligkeit. Ein Glätten je Abtastwert wäre mit der jetzigen Bauweise zu teuer; billiger wäre, die Schrittweite zu halbieren und nur `pb` neu zu übersetzen.
- Der VOLUME-Schritt ist wegen der logarithmischen Kennlinie oben am größten: 0,01 Reglerweg bei VOLUME 10 entspricht 3,6 % des Widerstands, also rund 0,3 dB je Schritt (aus `taperA`, Steigung 3,58 bei x = 1).

### Gaps
- Ob ein bestimmter Host (z. B. über clap-wrapper als VST3/AU) tatsächlich Blöcke < 32 oder krumme Längen liefert, habe ich nicht mit dem gebauten Plugin geprüft, sondern die Schleife aus `wisentplugin.cpp:162` nachgebaut.
- Hörtest zum Zipper nicht gemacht (nur Spektrum).
- Lastmessungen stammen von einem langsamen Prüfrechner; absolute Prozentwerte sind nicht übertragbar.

---

## Geprüft und in Ordnung (Zusammenfassung)

### Takeaway
Die Schaltung des Blocks ist richtig abgebildet; die Befunde betreffen Eichung, Blockgrößen, Anzeige und Texte, nicht die Netzliste.

### Cited Findings
- Bauteilwerte, Knoten, Drehrichtung, Kennlinien = `SCHALTPLAN.md` (Abschnitt 1) — `/home/claude/colonade/tonestack/engine/src/wisent_core.hpp:49-56,131,138-143`
- Ruhepunkt V3A 1,403 V / 176,05 V / 0,935 mA; Verstärkung = Handrechnung auf < 0,1 % (Abschnitt 2).
- Übersteuerung plausibel, Löser ohne Fehlschlag bis zum 100-Fachen realistischer Pegel (Abschnitt 2).
- Klangregelung: Kern = unabhängige Knotenanalyse auf 0,001 dB in 25 Stellungen; Zeitbereich = Analog bis 15 kHz auf 0,03 dB (Abschnitt 3).
- Anschläge: 1 Ω Mindestwiderstand, kein singuläres System, < 0,001 dB Einfluss; Plugin = Web (Abschnitt 3).
- Klangregelung und VOLUME nur im Echo-Weg; trocken ändert sich um höchstens 0,3 dB durch die Last; Rückkopplung unberührt (Abschnitt 4).
- Schnittstellen: Eingang `Gs`/`G` (10 nF, 470 k: Hochpass 1/(2π·616 k·10 nF) ≈ 26 Hz, Plan „um 25 Hz“); Ausgang `vw` → 330 k → `mx` mit 47 k und 330 k vom trockenen Weg (`mx/vw` = −19,13 dB bei 1 kHz, eigene Rechnung).
- Rang-1-Nachführung genau (3,6·10⁻⁸), Zustände bleiben beim Drehen erhalten (Abschnitt 6).

### Inferences
- Rangfolge für die Behebung: B1 (Blockgröße) und B2 (Eichung beim Einrichten) zuerst; B4/B5 sind reine Textkorrekturen; B3, B6–B8 sind Verbesserungen.

### Gaps
- Kein Abgleich mit dem Originalplan oder einem Gerät möglich (Quellen nicht im Repository, keine Messwerte im Netz gefunden).
- Das fertige Plugin (`build/Wisent_Echoreck.clap`) und die Webseite habe ich nicht gebaut bzw. im Browser laufen lassen; geprüft wurde der Kern mit eigenen Programmen und der Quelltext von Plugin, WebAssembly-Schnittstelle und Seite.
