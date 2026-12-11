# Wisent Echoreck – Fehlerprüfung Block 04: Aufnahmeverstärker V6A (ECC82), Aufnahmekopf, Vormagnetisierung, V6B

Geprüft: `engine/src/wisent_core.hpp` (Parts, buildRec, Drum::write, Core::init/step), `engine/src/dk.hpp` (Löser), `engine/src/b15_core.hpp` (Röhrenmodell 12AU7), `docs/wisent/SCHALTPLAN.md`, `engine/tests/wisenttest.cpp`, Aufrufer `engine/clap/wisentplugin.cpp`, `engine/wasm/wisent_wasm.cpp`. Repository unverändert. Eigene Prüfprogramme: `/home/claude/scratch/aufnahme/ex1.cpp … ex4.cpp` (binden den Kern über absoluten Pfad ein).

Einstufungen: **Fehler** / **wahrscheinlich Fehler** / **Auffälligkeit** / **in Ordnung**. „bestätigt“ = selbst nachgerechnet oder gemessen; „vermutet“ = nicht belegbar.

Wichtige Einschränkung vorab: Die Plan-Vorlagen (Nachzeichnung Duchert, Werksplan) liegen nicht im Repository. Der Abgleich „Netzliste gegen Plan“ ist deshalb nur ein Abgleich gegen den Text von SCHALTPLAN.md plus Plausibilitätsrechnung, nicht gegen das Original.

## Übersicht der Befunde (Kurzliste)

| Nr. | Stelle | Befund | Einstufung | Status |
|---|---|---|---|---|
| B1 | wisent_core.hpp:333–340 (Core::step), clap/wisentplugin.cpp:156/163, wasm/wisent_wasm.cpp:31 | Ein einziger NaN-/Inf-Eingangswert macht den Kern dauerhaft unbrauchbar (Ausgang bleibt 0 bis zum Neu-Einrichten) | Fehler | bestätigt |
| B2 | dk.hpp:278, 290; wisent_core.hpp:14, 267 | Löser-Toleranz absolut 10 µV / 100 µV bei Signalen im µV–mV-Bereich: Fehlerboden etwa −90 dBFS eingangsbezogen, bei LEVEL 20 mV −70 dBFS; leise Signale werden verzerrt bzw. verschluckt | wahrscheinlich Fehler | bestätigt |
| B3 | wisent_core.hpp:44; SCHALTPLAN.md:95 | Kopfinduktivität 0,1 H angenommen; Effectrode nennt 0,9 H (T7E, Photovox-Datenblatt) bzw. 300 mH (Hinweis Koordinator). Bei 0,9–1 H fällt der Aufnahmestrom bei 10 kHz um etwa 5 dB | Auffälligkeit (Annahme fraglich) | Wirkung bestätigt, richtiger Wert vermutet |
| B4 | wisent_core.hpp:318–321 (Core::init) | Abgleich der Kopfempfindlichkeit `kh` hängt von den beim Einrichten gedrückten Kopftasten ab (bis +1,37 dB), `gOut` von VOLUME/INPUT (bis +0,22 dB) | Auffälligkeit | bestätigt |
| B5 | wisent_core.hpp:284, 322–323, 335, 338 | Magisches Auge zeigt Kopfstrom/Sättigung statt der Spannung an R1/TM wie im Plan; `meter` (RO_MTR) wird nirgends benutzt; Anstiegszeit 10 ms passt nicht zum Kommentar (470 k · 100 nF = 47 ms) | Auffälligkeit | bestätigt (Code), Wirkung gerechnet |
| B6 | SCHALTPLAN.md:39, 80–86 | V6B (Oszillator) fehlt in der Netzliste; das Weglassen steht nirgends ausdrücklich | Auffälligkeit (Dokumentation) | bestätigt |
| B7 | SCHALTPLAN.md:86 | „9,5 dB über dem Planpegel“ gilt für 1 V an der Anode; das Modell liefert beim Planeingang 1,185 V, der Abstand zur Sättigung ist dann 8,1 dB | Auffälligkeit (klein) | bestätigt |
| – | Netzliste V6A, Röhrenmodell, Einheiten/Vorzeichen, Überabtastung, Übergabe an die Trommel | siehe Abschnitte unten | in Ordnung | bestätigt |

---

## Frage 1: Stimmen Bauteilwerte und Verdrahtung von V6A und Kopfzweig mit SCHALTPLAN.md überein?

### Takeaway
Ja, die Netzliste (wisent_core.hpp:111–115) setzt den Text von SCHALTPLAN.md:36–39 Wert für Wert um, Einheiten stimmen. Ob SCHALTPLAN.md selbst den Originalplan richtig wiedergibt, lässt sich ohne die Vorlagen nicht prüfen; zwei Plausibilitätsrechnungen stützen die Lesart.

### Cited Findings
- **In Ordnung (bestätigt):** Bauteile in `Parts` (wisent_core.hpp:43–44) gegen SCHALTPLAN.md:36–39: Koppel-C 47 nF (`c5o`), TM 0,5 M (`ptm`), 330 k ∥ 150 pF (`rx1`, `cx1`), 120 k nach Y (`rx2`), Y: 560 k ∥ 10 nF (`rx3`, `cx3`), Anode 47 k an B+1 = 280 V (`ra6`, `b1` Zeile 56), Kathode 1,5 k ∥ 22 nF (`rk6`, `ck6`), Ausgang 47 nF + 27 k (`c6o`, `rrec`), Kopf 450 Ω + 0,1 H (`rh_rec`, `lh_rec`), 1 Ω Messwiderstand. Alle Exponenten (e3/e-9/e-12) richtig. — Quelle: `engine/src/wisent_core.hpp:43–44, 56`; `docs/wisent/SCHALTPLAN.md:36–39`
- **In Ordnung (bestätigt):** Verdrahtung wisent_core.hpp:111–113: pm –47 nF– r1; r1 –0,5 M– Masse; r1 –(330 k ∥ 150 pF)– x6 (Gitter); x6 –120 k– y6; y6 –(560 k ∥ 10 nF)– Masse; Triode K_AU7 (x6, p6, k6); B1 –47 k– p6; k6 –(1,5 k ∥ 22 nF)– Masse; p6 –47 nF– q6 –27 k– tr –450 Ω– trl –0,1 H– trs –1 Ω– Masse. Entspricht dem Plantext. Mischer und V6A liegen im selben Netz, die Belastung des Mischers durch das Gitternetzwerk wird also mitgerechnet. — Quelle: `engine/src/wisent_core.hpp:111–113`
- **In Ordnung (bestätigt, existierender Test):** `wisenttest dc` endet mit „fertig“: V6A Anode 130,5 V (Plan 130), Kathode 4,77 V (Plan ≈ 5). — Quelle: `engine/tests/wisenttest.cpp:22–32`, eigener Lauf
- **In Ordnung (bestätigt, Handrechnung gegen Modell, ex1):** Planpegel 1 kHz (SCHALTPLAN.md:40): Mischer 0,8 V → Gitter 0,2 V → Anode 1 V. Modell: x6/pm = 0,278 (Plan 0,25), p6/x6 = 5,49 (Plan 5), zusammen 1,53 statt 1,25 (+1,8 dB). Handrechnung: Teiler |Z2/(Z1+Z2)| mit Z1 = 330 k ∥ 150 pF, Z2 = 120 k + (560 k ∥ 10 nF) = 0,279; Stufe µ·RL/(RL + rp + (µ+1)·Zk) mit µ = 17,46, rp = 11,0 k, RL = 47 k ∥ 27,45 k ≈ 17,4 k, Zk ≈ 1,44 k → 5,5. Beides deckt sich mit dem Modell. Mit 1 mV am Eingang und INPUT ganz auf: Anode 1,185 V (SCHALTPLAN nennt 1,2 V – stimmt). — Quelle: `docs/wisent/SCHALTPLAN.md:40`; eigene Rechnung/ex1

### Inferences
- Der Kathodenkondensator 22 nF (statt eines üblichen Elkos) ist plausibel: Bei 1 kHz ist die Kathode damit praktisch nicht überbrückt, die Stufe verstärkt 5,5-fach wie im Plan (5). Voll überbrückt wären es etwa 10,7 – das widerspräche der Planangabe 0,2 V → 1 V. Die 22 nF wirken als Höhenanhebung (Eckfrequenz um 5–7 kHz).
- Die Lesart „120 k nach Y, Y = 560 k ∥ 10 nF gegen Masse“ ist plausibel: Sie gibt eine Bassanhebung mit Eckfrequenz 1/(2π·120 k·10 nF) = 133 Hz, die fast genau den Hochpass des Ausgangs (47 nF gegen 27,45 k: 123 Hz bezogen auf die Anodenspannung) ausgleicht. Ergebnis im Modell (Kopfstrom je Volt an R1, bezogen auf 1 kHz): 20 Hz −4,0 dB, 50 Hz +1,2 dB, 100 Hz +1,8 dB, 500 Hz −0,2 dB.
- Abweichung +1,8 dB (Mischer → Anode) gegen die Planspannungen liegt innerhalb dessen, was gerundete Planwerte („0,2 V“, „1 V“, „ohne Gewähr“) hergeben; kein Fehler.

### Gaps
- Die Vorlagen (Nachzeichnung, Werksplan) sind nicht im Repository; ob Y wirklich nur an 560 k ∥ 10 nF liegt (und nicht noch an einem anderen Schaltungsteil), ob der Kathodenkondensator 22 nF (nicht 22 µF) ist und wie die Vormagnetisierung eingekoppelt wird (Kondensator, Sperrkreis), konnte nicht am Original geprüft werden. Eine Web-Suche lieferte keinen lesbaren Text zum PE-603-T-Plan.
- Röhrenkapazitäten: `h.tri` (wisent_core.hpp:94) setzt für V6A die 12AX7-Werte `cgk` 1,6 pF, `cga` 1,7 pF (Zeile 55). Für die ECC82 habe ich aus dem Gedächtnis Cag ≈ 1,5 pF, Cgk ≈ 1,6 pF (nicht mit Quelle belegt). Wirkung vernachlässigbar (Miller-Kapazität ≈ 11 pF gegen 150 pF im Gitternetzwerk).

---

## Frage 2: Arbeitspunkt ECC82 von Hand gegen Modell; Kopfstrom je Volt und Frequenzgang (Konstantstrom?)

### Takeaway
Es wird das richtige Röhrenmodell (12AU7, Koren-Form mit Messwerten) mit vernünftigen Parametern benutzt; Arbeitspunkt und Kleinsignalwerte stimmen mit Handrechnung und Datenblattpunkten. Mit den angenommenen 0,1 H ist die Ansteuerung praktisch Konstantstrom (36,2 µA je Volt an der Anode, bis 20 kHz −0,8 dB). Die Annahme 0,1 H ist aber vermutlich zu klein (B3).

### Cited Findings
- **In Ordnung (bestätigt):** V6A benutzt `K_AU7` (wisent_core.hpp:112), `devFn` (Zeile 30) ruft dafür `b15::triodeK(b15::K12AU7, …)` – nicht das 12AX7-Modell. — Quelle: `engine/src/wisent_core.hpp:30, 112`; `engine/src/b15_core.hpp:98–108`
- **In Ordnung (bestätigt, ex1):** `K12AU7 = {20.73, 1.350, 751.3, 85.3, 992, 0.53}` liefert 250 V/−8,5 V: 9,76 mA (Datenblattangabe im Kommentar 10,5), gm 2,32 mA/V, rp 7,7 k, µ 17,8; 100 V/0 V: 11,2 mA (11,8), gm 2,93 mA/V, rp 6,6 k, µ 19,4. Der Kommentar b15_core.hpp:108 („9,8“ / „11,2“) stimmt. Analytische Jacobi-Matrix gegen Differenzenquotienten an 12 Punkten: keine Abweichung (rel. < 1e-6). — Quelle: `engine/src/b15_core.hpp:99–108`; ex1
- **In Ordnung (bestätigt):** Arbeitspunkt Modell: Anode 130,47 V, Kathode 4,772 V, Gitter 0 V, Ia = 3,181 mA; Handrechnung mit der Kennlinienformel bei Ugk −4,8 V/Uak 125,7 V: 3,14 mA → 4,7 V / 132 V, nach Iteration identisch. Plan: (280 − 130)/47 k = 3,19 mA, 3,19 mA · 1,5 k = 4,8 V – Plan in sich und mit dem Modell schlüssig. Kleinsignal am Arbeitspunkt: gm 1,59 mA/V, rp 11,0 k, µ 17,5. — Quelle: ex1; `docs/wisent/SCHALTPLAN.md:38`
- **In Ordnung (bestätigt):** Kopfstrom je Volt an der Anode bei 1 kHz: 1/|27 k + 450 + 1 + j(628 − 3386) Ω| = 36,25 µA/V; Modell `kRec` = 36,246 µA/V; Zeitbereich (Sinus, ex2) 36,246 µA/V bei 44,1/48/88,2/96 kHz. Kopfstrom je Volt am Mischer (1 kHz): 55,5 µA/V. — Quelle: ex1, ex2; `engine/src/wisent_core.hpp:318–321`
- **In Ordnung (bestätigt):** Frequenzgang Kopfstrom je Volt an R1 (L = 0,1 H), dB bezogen auf 1 kHz: 20 Hz −4,0; 50 Hz +1,2; 100 Hz +1,8; 1 kHz 0; 3 kHz +2,9; 5 kHz +6,2; 10 kHz +11,3; 15 kHz +13,4; 20 kHz +14,1. Die Höhenanhebung kommt aus 330 k ∥ 150 pF (ab 3,2 kHz) und dem Kathoden-C; der Kopfzweig selbst ist flach (|I/Up6|: 36,2 µA/V bei 1 kHz, 35,6 bei 10 kHz, 33,2 bei 20 kHz). — Quelle: ex1
- **B3 – Auffälligkeit (Wirkung bestätigt, richtiger Wert vermutet):** `lh_rec = 0.1` H (wisent_core.hpp:44, „Induktivität angenommen“; SCHALTPLAN.md:95). Effectrode rechnet für den Aufnahmekopf eines T7E mit 0,9 H aus dem Photovox-Datenblatt (nicht selbst gemessen) und 600 Ω; der dort gemessene Vormagnetisierungspegel von 300 V Spitze-Spitze bei 58 kHz ergibt damit 0,64 mA. — [Effectrode, „The bias oscillator inductor“](https://www.effectrode.com/knowledge-base/the-bias-oscillator-inductor). Der Koordinator nennt aus seiner Quellenrecherche 300 mH (Effectrode, Photovox-Köpfe B2/Export) – beide Zahlen liegen über 0,1 H und widersprechen einander (anderes Gerät/andere Kopfserie; von mir nicht aufgelöst).
  - Eigene Empfindlichkeitsrechnung (ex1, Kopfstrom je Volt an R1, dB bezogen auf 1 kHz, sonst unverändertes Modell):

    | L | 5 kHz | 8 kHz | 10 kHz | 12 kHz | 15 kHz |
    |---|---|---|---|---|---|
    | 0,1 H (Modell) | +6,23 | +9,81 | +11,33 | +12,38 | +13,35 |
    | 0,3 H | +6,23 | +9,65 | +10,93 | +11,63 | +12,00 |
    | 0,5 H | +6,07 | +9,03 | +9,87 | +10,11 | +9,85 |
    | 1,0 H | +5,08 | +6,55 | +6,49 | +6,06 | +5,13 |
    | 2,0 H | +2,18 | +1,95 | +1,34 | +0,62 | −0,52 |

  - Mit 0,3 H ändert sich wenig (10 kHz −0,4 dB, 15 kHz −1,35 dB). Mit 0,9–1 H ist die Ansteuerung kein Konstantstrom mehr (Eckfrequenz ≈ (27,45 k + Ausgangswiderstand V6A)/(2π·L) ≈ 5–7 kHz): 10 kHz etwa −5 dB, 15 kHz etwa −8 dB gegenüber dem Modell. Das träfe Schleifenverstärkung, Klang der Wiederholungen und die abgeglichenen Größen (TF, `loopThreshold`, d = 31 µm).
  - Vorschlag: `lh_rec` auf einen belegten Wert setzen (0,3 H, falls die 300-mH-Angabe für den PE 603 T gilt; sonst als Unsicherheit 0,3–0,9 H dokumentieren) und danach TF/`loopThreshold`/Prüfwerte neu abgleichen. Mindestens in SCHALTPLAN.md die Quelle und die Wirkung vermerken.

### Inferences
- Unabhängiges Indiz gegen 0,1 H: 0,6 mA bei 50 kHz durch 0,1 H bräuchten nur etwa 19 V (ωL = 31 kΩ); Effectrode misst am T7E rund 105 V effektiv (300 V Spitze-Spitze). Das passt zu einigen hundert mH bis 0,9 H, nicht zu 0,1 H. Gilt streng nur für den T7E.
- Der 1-Ω-Messwiderstand verfälscht nichts (1 Ω gegen 27,45 kΩ).

### Gaps
- Kein Messwert für die Induktivität des Aufnahmekopfs im PE 603 T selbst gefunden. Die 300-mH-Angabe habe ich nicht selbst an der Quelle nachgelesen (Hinweis des Koordinators).
- Typisches Verhältnis Vormagnetisierungsstrom zu Signalstrom (Faustregel etwa 5–10 : 1) habe ich nicht mit Quelle belegt; siehe Frage 3.

---

## Frage 3: Skalierung Kopfstrom (A) ↔ Magnetisierung/Sättigung; setzt die Sättigung bei plausiblem Pegel ein?

### Takeaway
Einheiten, 1-Ω-Messwiderstand, Vorzeichen und Skalierung sind in sich stimmig (durchgehend Ampere, kein mA/A-Fehler, kein Faktor 2). Die Sättigung (isat = 153,8 µA Spitze = 3 V eff. an der Anode) ist eine dokumentierte Annahme und liegt in plausibler Größe; der Draht sättigt lange vor V6A.

### Cited Findings
- **In Ordnung (bestätigt):** Ausgang `trs` (wisent_core.hpp:115) = Spannung über 1 Ω = Strom in A durch den Kopf, positiv von der Anodenseite zur Masse. `drum.write(yr[RO_REC])` (Zeilen 334, 337) bekommt A; `isat = 3·√2·ipv` (Zeile 320) mit `ipv = |I_trs/U_p6|` in A/V → A (Spitze). 3 V eff. · √2 · 36,246 µA/V = 153,78 µA ✓ (wisenttest dc: „Sättigung 153,8 µA“). — Quelle: `engine/src/wisent_core.hpp:115, 236–237, 318–321, 334, 337`
- **In Ordnung (bestätigt, ex3):** `isat` und `kRec` sind unabhängig von der Einstellung beim Einrichten (15 Einstellungen: immer 153,7791 µA / 36,2461 µA/V).
- **In Ordnung (bestätigt):** `kh = 0,5/(|hh|·2π·1000·ipv·lp)` (Zeile 320) ist dimensionsrichtig: 1 V an der Anode → ipv·lp nach dem Tiefpass → FIR auf 2π·1000 bei 1 kHz normiert → kh → |hh| → 0,5 V an H. Der analoge Ausdruck `lp = 1/√(1+(1000/12000)²)` weicht vom tatsächlichen digitalen Einpol (`aLp`, Zeile 220) bei 1 kHz um 0,002 dB ab. Gemessen (ex3): Magnetisierung im Puffer / (Strom · Tiefpass) = 1,0000 bei 44,1 … 384 kHz; Echo am Ausgang gemessen/gerechnet +0,01 dB.
- **Sättigungspegel (bestätigt, ex2, 1 kHz, LEVEL 200 mV):** Spitzenstrom/isat: INPUT 0,25 (Grundstellung): −10 dBFS 0,85, 0 dBFS 2,65 → Sättigung ab etwa −9 dBFS. INPUT 0,5: −20 dBFS 0,87. INPUT 1,0: −40 dBFS 0,56, −30 dBFS 1,76 → Sättigung ab etwa −35 dBFS. Echo-Kompression laut `wisenttest level` (INPUT 0,25): −40 dBFS −6,3 dB, −10 dBFS −8,7 dB, 0 dBFS −15,2 dB.
- **Reihenfolge der Begrenzung (bestätigt, ex2):** V6A allein (ideale Quelle an R1): bei 3 V eff. an der Anode (= isat) Klirr 0,47 % (fast nur k2), bei 2,6·isat 1,2 %, Gitterstrom erst ab etwa 40 V eff. an R1 (≈ 14·isat). Im ganzen Gerät begrenzen vorher Draht (tanh) und Mischer/V4A; V6A-Gitter erreicht −0,2 V erst bei INPUT 1,0 und 0 dBFS. Das Verhalten „Echo verzerrt bei aufgedrehtem INPUT durch den Draht, nicht durch V6A“ ist damit im Modell angelegt.
- **B7 – Auffälligkeit (bestätigt):** SCHALTPLAN.md:86 sagt „9,5 dB über dem Planpegel“ (3 V gegen 1 V). Beim Planeingang (1 mV, INPUT ganz auf) liefert das Modell 1,185 V an der Anode; gemessen −8,1 dB bezogen auf isat. Abstand also 8,1 dB, nicht 9,5 dB. Vorschlag: im Text „bezogen auf 1 V an der Anode“ ergänzen.
- **B4 – Auffälligkeit (bestätigt, ex3):** `hh = pb.response(fs, 1000, PU_H0, "h0")` (wisent_core.hpp:318) wird mit der Einstellung des Nutzers gerechnet (nur `dry` wird auf den Planwert gesetzt, Zeile 304). Die Kopftasten belasten H (100 k nach T/B, Zeile 129). Folge: `kh` hängt vom Tastenzustand beim Einrichten ab: alle Tasten aus 0,21724; Kopf 1 Ausgang +0,14 dB; Kopf 1 Ausgang + Rückkopplung +0,30 dB; alle acht Tasten +1,37 dB. `gOut` (Zeile 321): VOLUME 0 beim Einrichten +0,18 dB, INPUT 1 +0,22 dB. Das Plugin richtet mit der aktuellen Einstellung ein (clap/wisentplugin.cpp:135, wasm/wisent_wasm.cpp:24). Dasselbe Projekt klingt also je nach Tastenstand beim Aktivieren bis 1,4 dB lauter im Echo (und die Schleife schwingt entsprechend früher). Vorschlag: Abgleich immer mit einer festen Bezugseinstellung rechnen (z. B. `Setting ref; ref.dry = v.td;` für kh und gOut), danach `apply(s0)`. Liegt an der Schnittstelle zu Trommel/Wiedergabe – zur Abstimmung mit den Prüfern dieser Blöcke.

### Inferences
- Plausibilität der Sättigung: Nennpegel 36 µA eff., Sättigung 109 µA eff. bei 0,6 mA Vormagnetisierung, Verhältnis etwa 5,5 : 1 – die Größenordnung wirkt für Aufnahme mit HF-Vormagnetisierung vernünftig (Faustregel aus dem Gedächtnis, nicht belegt).
- tanh mit Argument 1 bei „3 V“: dort ist der Draht schon deutlich gekrümmt (tanh(1) = 0,76); bei Nennpegel (Argument ≈ 0,33) ergibt die Reihenentwicklung etwa 0,9 % k3. Das passt zur Formulierung „setzt ein“.
- Hohe Frequenzen sättigen früher: Aufnahme-Anhebung +11,3 dB bei 10 kHz minus Tiefpass −2,1 dB ergibt rund 9 dB weniger Aussteuerbarkeit bei 10 kHz als bei 1 kHz – qualitativ wie bei echter Magnetaufzeichnung.

### Gaps
- Kein Messwert des Originals, bei welchem Aufnahmestrom der Draht sättigt oder bei welchem Pegel das magische Auge schließt; „3 V“ bleibt Annahme (in SCHALTPLAN.md als solche gekennzeichnet).

---

## Frage 4: Vormagnetisierung – was sagt der Plan, wie rechnet das Modell, ist das in sich stimmig? V6B modelliert?

### Takeaway
V6B (Oszillator, 50 kHz, 0,6 mA laut Plan) ist nicht in der Netzliste; die Vormagnetisierung steckt nur implizit im Trommelmodell (lineare Kennlinie ohne Hysterese bis zur tanh-Sättigung, Einpol-Tiefpass 12 kHz als „Selbstlöschung“). Das ist als Vereinfachung in sich stimmig, aber das Weglassen von V6B ist nirgends ausdrücklich dokumentiert.

### Cited Findings
- SCHALTPLAN.md:39: „Vormagnetisierung 0,6 mA bei 50 kHz aus V6B (Oszillator)“; Modellteil Zeile 86: „Tiefpass 12 kHz (Selbstlöschung durch die Vormagnetisierung, angenommen), dann tanh-Sättigung“. — Quelle: `docs/wisent/SCHALTPLAN.md:39, 86`
- Effectrode bestätigt die Planangaben in der Größenordnung: laut Schaltplänen 50 kHz und 0,6 mA durch den Aufnahmekopf; an einem T7E gemessen 58 kHz, errechnet 0,64 mA. — [Effectrode, „The bias oscillator inductor“](https://www.effectrode.com/knowledge-base/the-bias-oscillator-inductor)
- **B6 – Auffälligkeit, Dokumentation (bestätigt):** `buildRec` (wisent_core.hpp:98–116) enthält nur vier Trioden (V4A, V5A, V5B, V6A); V6B kommt im Code nicht vor. Die Kopfzeile (Zeile 8) und SCHALTPLAN.md:81 zählen die gerechneten Röhren auf, sagen aber nicht „V6B nicht gerechnet“. Vorschlag: einen Satz ergänzen („Oszillator V6B nicht gerechnet; seine Wirkung = lineare Kennlinie + Tiefpass; keine Rückwirkung auf V6A, kein Vormagnetisierungsrauschen“).
- **In Ordnung (bestätigt, Codelesen):** `Drum::write` (Zeilen 236–237): `lp += aLp·(i − lp)`, dann `m = isat·tanh(lp/isat)`. `aLp = 1 − exp(−2π·fRec·(v/v50)/fs)` (Zeile 220) skaliert mit der Bahngeschwindigkeit – passend zur Begründung „hängt an der Wellenlänge“. `Core::drumH` (Zeile 343) benutzt dieselbe Übertragungsfunktion a/(1 − (1−a)·z⁻¹). Normierung von `kh` gilt bei 50 Hz/1 kHz, unabhängig von der Startdrehzahl.

### Inferences
- Stimmig: Ohne Vormagnetisierung hätte Stahldraht eine Totzone/Hysterese; die hysteresefreie Kennlinie mit weicher Sättigung ist das übliche Ersatzbild für Aufnahme mit HF-Vormagnetisierung. Der Tiefpass vor der Sättigung ist eine vertretbare Reihenfolge (Annahme, dokumentiert).
- Nicht erfasst (alles Vereinfachung, kein Fehler): Rauschen/Modulationsrauschen durch die Vormagnetisierung, Einfluss des Vormagnetisierungspegels auf Empfindlichkeit und Höhen, HF-Spannung am Kopf, die über 27 k auf die Anode V6A zurückwirkt. Ob das Original einen Sperrkreis hat, ist unbekannt.
- Randbemerkung: Wellenlänge der Vormagnetisierung auf dem Draht 457 mm/s / 50 kHz = 9,1 µm, etwa gleich dem Aufnahmespalt (10 µm). Für das Modell ohne Belang, erklärt aber, warum das Original bei den Höhen begrenzt ist; die 12 kHz bleiben eine Annahme.
- Der Löschrest (−50 dB der vorigen Umdrehung, Zeile 238) wird nach der tanh addiert; Gesamtmagnetisierung kann isat um 0,3 % überschreiten – belanglos; gehört zum Block Trommel.

### Gaps
- Wie die Vormagnetisierung im PE 603 T eingekoppelt wird (Bauteile zwischen V6B und Kopf, Sperrkreis vor V6A), ist aus SCHALTPLAN.md nicht ersichtlich und im Web nicht als Text zu finden; eine mögliche Belastung des Kopfzweigs für Tonfrequenzen durch diese Bauteile konnte ich daher nicht beurteilen.

---

## Frage 5: Überabtastung – Bandbegrenzung, Übergabe an die Trommel, Faktor 2, Versatz

### Takeaway
Fehlerfrei: Halbbänder haben Verstärkung 1, die Trommel läuft mit der Rate des Aufnahme-Netzes, kein Faktor 2 und kein Ratenfehler; der einzige Versatz ist ein Teilabtastwert (Lesen vor Schreiben), der prinzipbedingt ist.

### Cited Findings
- **In Ordnung (bestätigt, ex3):** Up2 → Down2 (wisent_core.hpp:161–170): Verstärkung 1,00000 von 100 Hz bis 22 kHz, Laufzeit 3,07 Abtastwerte (wie dokumentiert), Spiegelfrequenzen nach Up2 ≤ −102 dB, Down2 unterdrückt Töne ab 26 kHz mit ≥ 100 dB (25 kHz, Übergangsband: −37 dB, fällt auf 23 kHz). Koeffizientenentwurf (Zeilen 152–159) und Polyphasen-Reihenfolge entsprechen dem hiir-Verfahren (aus dem Gedächtnis verglichen).
- **In Ordnung (bestätigt, ex2/ex3):** Kopfstrom im Zeitbereich gegen Kleinsignalrechnung: Verhältnis 1,0003–1,0005 bei 44,1/48 kHz (os = 2) und 88,2/96 kHz (os = 1). Magnetisierung im Trommelpuffer gegen Strom · Tiefpass: 1,0000 bei 44,1/48/88,2/96/192/384 kHz; Trommelrate = Netzrate (`drum.setup(os * fs_, …)`, Zeile 306). Echo am Ausgang gemessen gegen `gains()`: +0,008 … +0,010 dB bei allen sechs Raten.
- **In Ordnung (bestätigt, Codelesen):** In `step` (Zeilen 334–340) wird je Teilschritt erst `drum.read`, dann `stepRec`, dann `drum.write` aufgerufen, in beiden Zweigen (os 1 und 2) gleich. Das Echo liest damit einen Teilabtastwert (1/fs2 ≈ 10 µs) später als die Nennverzögerung – unvermeidlich ohne Rückwirkung im selben Abtastwert, unhörbar. `eye` wird einmal je äußerem Abtastwert mit dem größeren der beiden Teilwerte und den auf `fs` bezogenen Zeitkonstanten fortgeschrieben – stimmig.

### Inferences
- Die tanh-Sättigung läuft bei 88,2/96 kHz; Oberwellen zwischen 24 und 26 kHz falten im Übergangsband auf 22–24 kHz – üblich und unkritisch (SCHALTPLAN.md:135 nennt die Aliasing-Messwerte).

### Gaps
- Keine.

---

## Frage 6: Randfälle – Übersteuerung V6A, Konvergenz des Lösers, NaN/Inf

### Takeaway
Zwei echte Schwächen: (B1) NaN/Inf am Eingang vergiftet den Kern dauerhaft; (B2) die absolute Newton-Toleranz ist für die kleinen Signalspannungen dieses Geräts zu grob. Große Aussteuerung ist dagegen unkritisch (keine nicht endlichen Werte, Newton-Fehlschläge erst bei +40 dBFS).

### Cited Findings
- **B1 – Fehler (bestätigt, ex2 „nan“):** `Core::step`/`tick` (wisent_core.hpp:326–340) prüfen den Eingang nicht. Das Plugin reicht den Eingang ungeprüft durch (clap/wisentplugin.cpp:156 → 163) und setzt nur den *Ausgang* bei nicht endlichen Werten auf 0 (ebenso wasm/wisent_wasm.cpp:31). Versuch: 1000 normale Abtastwerte, ein NaN (bzw. Inf), danach 2 s normaler Sinus → alle 96 000 (bzw. 192 000) Ausgangswerte nicht endlich; Zustände des Aufnahme-Netzes (`rec.run.h`), Trommelpuffer, `drum.lp` und (bei os = 2) die Halbbänder sind NaN. `drum.clear()` beim Neubeginn (Plugin-Zeile 155, `ws_reset`) heilt das nicht, weil die Netz-Zustände NaN bleiben: das Plugin bleibt stumm bis zum Deaktivieren/Aktivieren. Der Löser zählt NaN nicht einmal als Fehlschlag (bei NaN: `fails` rec 0, pb 0).
  - Vorschlag: in `Core::tick` (oder im Plugin vor Zeile 163) `if (!std::isfinite(x)) x = 0;` und den Eingang begrenzen (z. B. ±100 Vollaussteuerungen); zusätzlich bei nicht endlichem Ausgang den Kern neu einrichten statt nur 0 auszugeben.
  - Nebenbefund: Eingang 1e6 (einmalig) übersteht der Kern (103 Newton-Fehlschläge, danach normal); 1e300 bleibt 2 s lang „endlich, aber unsinnig“ (Ausgang um 1e280) – durch die Begrenzung mit erledigt.
- **B2 – wahrscheinlich Fehler (bestätigt, ex3 „tol“, ex4):** Der Wisent schaltet `DK_FAST` ein (wisent_core.hpp:14); damit gilt ab dem zweiten Gauß-Seidel-Durchgang `tolX = 1e-4` V (dk.hpp:290, 395), sonst `tol = 1e-5` V (dk.hpp:278). Liegt der Fehler der vorhergesagten Torspannung (lineare Vorhersage, dk.hpp:389) unter der Toleranz, rechnet Newton gar nicht (dk.hpp:342/364) – die Röhre „sieht“ Signaländerungen unter 10 µV nicht. Das Gerät arbeitet aber laut Plan mit 1 mV am Eingang (Gitter V4A).
  - Messung Kopfstrom (1 kHz, LEVEL 200 mV, Rest nach Abzug des Grundtons): INPUT 0,25: −80 dBFS 27,6 %, −70 dBFS 10,2 %, −60 dBFS 3,3 %, −50 dBFS 1,1 %; bei −90 dBFS kommt praktisch kein Signal mehr an (4,9e-5 µA Spitze statt etwa 0,013 µA). Der Fehlerboden liegt bei etwa −80 dB bezogen auf isat (INPUT 0,25) bzw. −55 dB bezogen auf isat (INPUT 1,0) – also 18 bis 43 dB *über* dem modellierten Drahtrauschen (−99 dB, SCHALTPLAN.md:87). Mit `tol = tolX = 1e-10`: Rest ≤ 0,01 %.
  - Messung am Plugin-Ausgang (trockener Weg, ex4): LEVEL 200 mV: −80 dBFS 6,6 %, −60 dBFS 0,43 %. LEVEL 20 mV (kleinster einstellbarer Wert, clap/wisentplugin.cpp: `{"Level (mV at 0 dBFS)", 20, 2000, 200}`): −80 dBFS 320 % (Signal geht verloren), −60 dBFS 6,5 %, −40 dBFS 0,42 %. Mit `tol = tolX = 1e-7`: 0,05 % / 0,001 % (200 mV) und 0,18 % / 0,05 % / 0,001 % (20 mV); mit 1e-8 noch eine Größenordnung besser. Nur `tolX = tol = 1e-5` hilft kaum; `reuseStep` aus ändert nichts – maßgeblich ist `tol` selbst.
  - Rechenzeit in diesem Versuch (grob, schwankend): Standard 4,9–5,9 µs je Abtastwert, mit 1e-7 4,6–7,7 µs, mit 1e-8 5,2–9,9 µs.
  - Bedeutung: Der Fehler ist signalabhängig (Verzerrung, kein Rauschen) und trifft ausklingende Töne und leise Echos; eingangsbezogen etwa −90 dBFS bei LEVEL 200 mV, −70 dBFS bei LEVEL 20 mV. Die Ursache sitzt vor allem am Gitter V4A/V5 (kleinste Signale; Block Eingang/Mischer), sie zeigt sich aber im Kopfstrom und im trockenen Signal.
  - Vorschlag: in `Net1::fresh` (wisent_core.hpp:267) für das Aufnahme-Netz `run.tol = run.tolX = 1e-7` (oder 1e-8) setzen bzw. die Toleranz an `vin` koppeln; danach die Rechenzeit- und Bitgleichheits-Angaben in SCHALTPLAN.md neu messen.
- **In Ordnung (bestätigt, ex2 „stress“):** Rauschen und Rechteck mit ×1, ×10, ×100 Vollaussteuerung, INPUT 1, LENGTH OF SWELL 1, alle Köpfe in der Rückkopplung, 44,1/48/96 kHz: keine nicht endlichen Ausgangswerte; Newton-Fehlschläge 0 bei ×1 und ×10; bei ×100 (+40 dBFS) 1–2 (44,1/48 kHz) bzw. 313 (96 kHz, Rauschen). Unter starker Übersteuerung steigen die Newton-Schritte je Teilschritt auf 25–57 (Rechenzeitspitzen). `wisenttest cpu`: 0 Fehlschläge.
- **In Ordnung (bestätigt, ex2 „drive“):** V6A bei großer Aussteuerung: Anode schwingt bei INPUT 1/+12 dBFS zwischen 65 und 185 V, Gitter bis +0,5 V (Gitterstrom über 330 k ∥ 150 pF), Löser konvergiert (höchstens 7 Durchgänge, 0 Fehlschläge). Ergebnisse bei 48 kHz (os 2) und 96 kHz (os 1) stimmen bis auf die letzte Stelle überein.
- **B5 – Auffälligkeit (bestätigt im Code):** Das magische Auge (`eye`, wisent_core.hpp:284, 335, 338) ist der Spitzenwert Kopfstrom/isat. Im Plan hängt die Anzeige an R1/TM (SCHALTPLAN.md:37, 61), also *vor* der Aufnahme-Entzerrung. Der dafür vorgesehene Ausgang `r1` (`RO_MTR`, `meter`) wird berechnet, aber in keinem Aufrufer benutzt (grep über clap/, wasm/, tests/). Unterschied der beiden Größen über der Frequenz: +1,8 dB bei 100 Hz, +6,2 dB bei 5 kHz, +11,3 dB bei 10 kHz (Tabelle Frage 2) – das Modell-Auge reagiert auf Höhen deutlich stärker als das Original. Außerdem: Kommentar Zeile 323 „OA81 lädt 100 nF über 470 k (schnell)“, gerechnet wird mit 10 ms (Zeile 322); 470 k · 100 nF sind 47 ms (mit 1 M parallel 32 ms). Die Abweichung ist im Modellteil von SCHALTPLAN.md nicht erwähnt. Vorschlag: entweder dokumentieren („Auge zeigt Aussteuerung des Drahts“) oder `meter` mit der Gleichrichter-Zeitkonstante verwenden und so eichen, dass es bei isat (1 kHz) schließt. Gehört eher zum Block Anzeige.

### Inferences
- Dass V6A praktisch nie vor dem Draht begrenzt, folgt aus Ugk = −4,8 V und Verstärkung 5,5: Gitteraussteuerung bis etwa 4,8 V Spitze entspräche 26 V Spitze an der Anode, isat liegt bei 4,24 V Spitze – rund 16 dB Reserve.

### Gaps
- Die Hörbarkeit von B2 habe ich nicht beurteilt (nur Messwerte). Die Rechenzeit-Mehrkosten sind auf dem Prüfrechner stark schwankend gemessen und nur als Größenordnung brauchbar.
- Ob Hosts in der Praxis NaN liefern, ist nicht geprüft; der Schutz kostet aber nichts.

---

## Geprüft und für richtig befunden (Zusammenfassung)
- Bauteilwerte und Verdrahtung V6A/Kopfzweig gegen SCHALTPLAN.md (wisent_core.hpp:43–44, 111–115).
- Röhrenmodell: 12AU7 (nicht 12AX7), Parameter gegen zwei Datenblattpunkte, Jacobi-Matrix, Gitterstrom-Maßstab (b15_core.hpp:98–108).
- Arbeitspunkt 130,5 V / 4,77 V / 3,18 mA von Hand nachvollzogen; `wisenttest dc` „fertig“.
- Kleinsignal: Teiler 0,279, Stufenverstärkung 5,5, 36,25 µA/V von Hand = Modell.
- Trapezregel für Spule und Kondensator im Löser (dk.hpp:161–166, 411–414) nachgerechnet; Kopfspule als 1×1-`coupled` korrekt.
- Einheiten/Vorzeichen Kopfstrom → `Drum::write`; `isat`, `kRec` unabhängig von der Einstellung; `kh`-Formel dimensionsrichtig.
- Halbbänder (Verstärkung 1, Laufzeit 3,07, Sperrdämpfung ≥ 100 dB), Trommelrate = Netzrate, kein Faktor 2, Echo gemessen = gerechnet bei sechs Abtastraten.
- Große Aussteuerung: keine NaN, Löser konvergiert bis +20 dBFS ohne Fehlschlag.

## Nicht prüfbar
- Übereinstimmung von SCHALTPLAN.md mit den Originalplänen (Vorlagen fehlen im Repository).
- Tatsächliche Induktivität des Aufnahmekopfs im PE 603 T, Einkopplung der Vormagnetisierung, tatsächlicher Sättigungsstrom des Drahts.
