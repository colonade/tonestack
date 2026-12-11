# 09 – Ausgangsstufe V4B, Übergabe des trockenen Wegs, Abgleich des Ausgangs, Pegelverhältnis trocken/Echo, Netzteil-Annahmen

Geprüft am 2026-12-11 gegen den Stand im Arbeitsverzeichnis `/home/claude/colonade/tonestack` (nur gelesen, nichts verändert).
Eigene Prüfprogramme: `/home/claude/scratch/ausgang/t1.cpp … t5.cpp` (binden `engine/src/wisent_core.hpp` über den absoluten Pfad ein, `g++ -O3 -std=c++17`).
Aufrufe: `t1 op|pol|gout|fr`, `t2 imp|start|nan|det|hand|clip|hb|echo|den`, `t3`, `t4`, `t5`.

Einstufungen: **Fehler** / **wahrscheinlich Fehler** / **Auffälligkeit** / **in Ordnung**. „Bestätigt“ = selbst nachgerechnet oder mit übersetztem Versuch nachgestellt; „vermutet“ = aus dem Quelltext gefolgert, nicht nachgestellt.

Kurzliste der Befunde (Einzelheiten in den Abschnitten):

| Nr. | Stelle | Befund | Einstufung |
|---|---|---|---|
| B1 | `engine/src/wisent_core.hpp:304, 318–321` | Abgleich (gOut, kh) hängt von Regler- und Tastenstellung beim Einrichten ab: trocken bis +0,23 dB, Echo bis +1,38 dB bei gleicher Endstellung | Fehler, bestätigt |
| B2 | `engine/clap/wisentplugin.cpp:156, 163, 141/155`; `engine/wasm/wisent_wasm.cpp:31` | Ein NaN/Inf am Eingang macht den Kern dauerhaft unbrauchbar; Plugin bleibt bis zur Neuaktivierung stumm | Fehler (Robustheit), im Kern bestätigt |
| B3 | `engine/src/wisent_core.hpp:143, 298` | Höhen des trockenen Wegs hängen von der Abtastrate ab (15 kHz: −1,43 dB bei 44,1 kHz gegen −0,69 dB bei 96 kHz); Echo gegenläufig (+0,9 dB bei 10 kHz) | wahrscheinlich Fehler, bestätigt |
| B4 | `engine/src/wisent_core.hpp:321`; `web/tonestack/wisent-echoreck/wisent-worklet.js:60, 75` | Trockenes Signal ist gegen den Eingang invertiert (planrichtig); Folge: Auslöschung bei Parallelbetrieb und in der Bypass-Überblendung der Seite (−15,8 dB in der Mitte) | Auffälligkeit, bestätigt |
| B5 | `engine/src/wisent_core.hpp:79, 104, 121` | Übergabe trocken: Last richtig genähert (Fehler ≤ 0,11 dB), aber Echo 0,3–0,45 dB zu leise und Rückweg Echo → TD → INPUT → Aufnahme fehlt (bis −17 dB Schleife bei INPUT 10) | Auffälligkeit, bestätigt (Rechnung am zusammengesetzten Netz) |
| B6 | `engine/clap/wisentplugin.cpp:3, 240` | Kommentar zur Latenz veraltet; vor dem Aktivieren wird immer 3 gemeldet | Auffälligkeit (Kommentar bestätigt, Host-Folge vermutet) |
| B7 | `engine/src/wisent_core.hpp:151`; `engine/tests/wisenttest.cpp` | Verwiesene Prüfung „wisenttest os“ gibt es nicht; kein Test deckt B1 und B3 auf | Auffälligkeit, bestätigt |
| B8 | `engine/clap/wisentplugin.cpp:168` | Schlafschwelle 3·10⁻⁴ liegt bei LEVEL unter etwa 25–30 mV oder OUTPUT über etwa +16 dB unter dem Drahtrauschen: Plugin schläft nie | Auffälligkeit, gerechnet (im Plugin nicht nachgestellt) |
| B9 | `engine/clap/wisentplugin.cpp:146, 163`; `engine/wasm/wisent_wasm.cpp:28` | OUTPUT wirkt sprunghaft (keine Glättung) | Auffälligkeit, vermutet (nur gelesen) |
| B10 | `engine/src/wisent_core.hpp:176, 303` | Zweites `init` desselben `Core` setzt den Rauschgenerator nicht zurück (nicht bitgleich); im Plugin ohne Wirkung | Auffälligkeit, bestätigt |
| B11 | `engine/src/wisent_core.hpp:346` (Schnittstelle, anderer Block) | `gains().echo` weicht im Zeitbereich bei 200 Hz um +1,2 dB ab (alle Raten); vermutlich Übersprechen der abgeschalteten Köpfe | Auffälligkeit, Messung bestätigt, Ursache vermutet |

---

## Frage 1: Stimmen Bauteilwerte und Verdrahtung von V4B und Mischwiderständen mit docs/wisent/SCHALTPLAN.md überein?

### Takeaway
Ja. Alle Werte und Einheiten im Netz (`wisent_core.hpp:53, 143–145`) entsprechen SCHALTPLAN.md Zeile 27, 56 und 59; die Richtung der gesteuerten Quelle ist richtig. Offen bleibt nur die Lage der 100 pF, die SCHALTPLAN.md nicht festlegt.

### Cited Findings
- **In Ordnung (bestätigt, Abgleich Zeile für Zeile):** `rmix = 330e3` (VOLUME → Mischpunkt), `rdry = 330e3` (TD → Mischpunkt), `rmx = 47e3` (Mischpunkt gegen Masse), `cmx = 10e-9` (zum Gitter), `rk4b = 1.5e3`, `rb4b = 47e3`, `rgl4b = 1e6` (Gitter → Abgriff „bs“ zwischen 1,5 k und 47 k = gebootstrappt), `cg4b = 100e-12`, `cout = 270e-9`, `rout = 47e3`, `pvol = 0.5e6`, `ptd = 1e6` — [wisent_core.hpp:37, 52–53, 143–145](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp) gegen [SCHALTPLAN.md:27, 56, 59](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- **In Ordnung (bestätigt):** `o.vccs("0","k4b","g4b","k4b",g4)` speist gm·(Ug − Uk) in den Kathodenknoten ein (Vereinbarung in `dk.hpp:97`: Strom fließt von a nach b durch das Element; Stempel in `dk.hpp:160`), dazu `r("0","k4b",rp)`: Anode liegt für Wechselstrom an Masse, wie beim Kathodenfolger richtig. Röhrenkapazitäten: Cgk zwischen Gitter und Kathode (gebootstrappt), Cga gegen Masse — [wisent_core.hpp:144](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [dk.hpp:97, 160](/home/claude/colonade/tonestack/engine/src/dk.hpp)
- **In Ordnung (bestätigt):** Poti-Richtung TD: `h.pot("p1","dry","0",ptd,x)` → x = 1 ist das obere Ende; DRY 0 ergibt −116 dB, DRY 10 +3,16 dB, DRY 6,7 −3,75 dB gegen DRY 8,7 (deckt sich mit „4 dB leiser“ in SCHALTPLAN.md:100). Teilung unter Last bei 0,87: 263 k / (130 k + 263 k) = 0,669 (Plan 0,667) — [wisent_core.hpp:95, 104](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuch `t1 gout`
- Für den T7E (nicht den PE 603 T) nennt Effectrode ebenfalls einen Kathodenfolger als Ausgangsmischer mit 47 k Ausgangswiderstand und 270 nF Koppelkondensator sowie eine invertierende Eingangsstufe auf Hälfte 4A ohne Kathodenwiderstand — das passt zu Netz und Plan — [Effectrode, Binson Echorec Schematic](https://www.effectrode.com/knowledge-base/binson-echorec-schematic/)

### Inferences
- **Auffälligkeit (nicht prüfbar):** SCHALTPLAN.md:59 sagt nur „… (gebootstrappt), 100 pF“. Das Netz legt die 100 pF vom Gitter nach Masse (`wisent_core.hpp:143`). Dort bilden sie mit den etwa 41 k des Mischpunkts einen Tiefpass bei 38 kHz (analog −0,6 dB bei 15 kHz) und sind die Ursache von B3. Lägen sie im Gerät parallel zur Gitterableitung oder zwischen Gitter und Kathode, wären sie gebootstrappt und fast wirkungslos. Ohne die Nachzeichnung (nicht im Repository) nicht zu entscheiden.

### Gaps
- Die Nachzeichnung und der Werksplan liegen nicht im Repository; verglichen wurde nur Netz gegen SCHALTPLAN.md.
- Eine Museumsseite nennt für den P.E. 603-T die Bestückung 7 × ECC83, 2 × ECC82 und EM84; das Modell rechnet 5 × ECC83 (V1–V5) und 1 × ECC82 (V6). Ob die Seite eine andere Ausführung meint oder die Nachzeichnung Stufen weglässt, ist offen; die Quelle ist keine technische Unterlage — [smemmusic.ch, Binson P.E. 603-T](https://www.smemmusic.ch/index.php/de/node/4698)

---

## Frage 2: Kathodenfolger – Arbeitspunkt, Verstärkung, Ausgangswiderstand, untere Grenzfrequenz, Einschwingen (kein Knacken, keine Gleichspannungsdrift)?

### Takeaway
Der Kathodenfolger ist richtig gerechnet (A = 0,9575, Zout ≈ 800 Ω, Eckfrequenzen 1,1 Hz und 12,5 Hz), und das Einrichten hinterlässt bei allen Raten und beiden Netzfrequenzen einen ruhigen Ausgang (höchstens −106 dBFS, kein Gleichanteil). Kein Fehler in diesem Teil.

### Cited Findings
- **In Ordnung (bestätigt):** Gleichstrom von Hand mit dem Röhrenmodell des Kerns (Dempwolf, Bisektion über Ia; Uk = Ia·48,5 k, Ugk = −Ia·1,5 k, Gitterstrom 2,6·10⁻¹¹ A): Ia = 0,716 mA, Uk = 34,7 V, Ugk = −1,07 V, Uak = 125,3 V → gm = 1,211 mA/V, rp = 82,5 k. Das Modell setzt `va4b = 125`, `ia4b = 0.72e-3` → gm = 1,216 mA/V, rp = 82,2 k (Abweichung 0,4 %). SCHALTPLAN.md:60 („etwa 35 V“) stimmt — [wisent_core.hpp:54, 144](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuch `t1 op`
- **In Ordnung (bestätigt):** Verstärkung Gitter → Kathode: Handrechnung gm·RL/(1 + gm·RL) mit RL = 48,5 k ∥ 82,2 k ∥ 47 k = 0,9574; Netz (AC-Rechnung) 0,9575. Ohne Last 0,9738. Ausgangswiderstand ≈ 1/(gm + 1/rp + 1/48,5 k) ≈ 800 Ω — Versuch `t1 op`
- **In Ordnung (bestätigt):** Gebootstrappte Gitterableitung: bs/Gitter = 0,928 → Eingangswiderstand 1 M/(1 − 0,928) = 13,9 MΩ; mit 10 nF Eckfrequenz 1,14 Hz, Zeitkonstante 0,14 s (Netz: |g4b/mx| = 0,732 bei 1 Hz). Keine Überhöhung im Bass. Ausgang 270 nF an 47 k: Eckfrequenz 12,5 Hz (|out/k4b| = 0,623 bei 10 Hz) — Versuch `t1 op`
- **In Ordnung (bestätigt):** Einschwingen 4 s bei 8 kHz = etwa 28 Zeitkonstanten des langsamsten Glieds; danach Übertragen der Kondensatorspannungen (`carry`, Annahme Kondensatorstrom null, Spulen stromlos – beide Bedingungen sind erfüllt, weil alle Spulen hinter Kondensatoren liegen) — [wisent_core.hpp:271–274, 307–316](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- **In Ordnung (bestätigt):** Ausgang nach `init` ohne Eingang, Köpfe aus, 2 s: Spitze −106 dBFS bei 44,1/48 kHz, −153 dBFS bei 88,2 … 352,8 kHz; Mittelwert unter 10⁻⁹; 50 und 60 Hz gleich; Newton-Fehlschläge 0. Knotenspannungen gleich nach `init` und nach weiteren 5 s gleich (p4 67,780 V, pm 112,676 V, p6 130,471 V; Wiedergabeseite um 10⁻⁷ V). In Grundeinstellung liegt nur das Drahtrauschen an (Spitze −86 … −89 dBFS) — Versuch `t2 start`
- **In Ordnung (bestätigt):** Alle Regler ohne Signal von 0 auf 10 gleitend: Spitze −152 dBFS; Tasten und Betriebsart schalten ohne Signal: −97 dBFS. V4B hat im Modell keinen Gleichanteil (lineares Kleinsignalnetz), die Potis liegen hinter Koppelkondensatoren — Versuch `t2 start`
- **In Ordnung (bestätigt):** `pl_reset`/`pl_start` leeren nur die Trommel (`wisentplugin.cpp:139–141, 155`), die Schaltung bleibt eingeschwungen; ein Wechsel der Abtastrate führt über `pl_activate` zu einem neuen `Core` mit `init` (`wisentplugin.cpp:134–135`) — [wisentplugin.cpp](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp)

### Inferences
- Der trockene Weg fällt im Bass insgesamt ab: −0,95 dB bei 50 Hz, −2,6 dB bei 30 Hz, −5,25 dB bei 20 Hz (alle Raten gleich). Davon stammen bei 20 Hz 1,3 dB aus der Wiedergabeseite (270 nF/47 k), der Rest aus Eingang und V4A (Block 02). Eine äußere Last parallel zu den 47 k ist nicht gerechnet; das ist als Modellgrenze vertretbar.
- Die Begründung in SCHALTPLAN.md:60 (150 V an der Kathode unmöglich) ist richtig: 150 V an 48,5 k wären 3,1 mA bei 10 V Anodenspannung. Mit 150 V an der Anode statt 160 V ändert sich gm um −3,5 % und die Verstärkung um −0,012 dB; ohne Belang, weil gOut ohnehin abgleicht.

### Gaps
- Ob die 150 V im Plan die Anodenspannung hinter einem Siebglied meinen, lässt sich ohne Plan nicht sagen.

---

## Frage 3: Übergabe des trockenen Wegs zwischen den Teilnetzen; Latenz trocken/Echo; gemeldete Latenz

### Takeaway
Die Ersatzlast 330 k + 47 k ist für den trockenen Weg sehr gut (Fehler höchstens 0,11 dB, 0,9° bei 15 kHz), aber die ideale Quelle im Wiedergabenetz macht das Echo um 0,3–0,45 dB zu leise und schneidet den Rückweg Echo → Trimmer → INPUT → Aufnahme ab, der bei INPUT 10 bis −17 dB Schleifenverstärkung hätte (B5). Die gemeldete Latenz stimmt bei 1 kHz bei allen Raten; die Halbbänder sind aber nicht linearphasig.

### Cited Findings
- **In Ordnung (bestätigt):** Wirkliche Last am Abgriff TD aus dem Wiedergabenetz gerechnet: 371,0–372,5 k bei 50 Hz/1 kHz, 366 k bei 15 kHz (Modell 377 k). Vergleich Eingang → Ausgang an einem eigens zusammengesetzten Netz (Knoten „dry“ und „g5b“ gemeinsam, Ersatzlast und ideale Quelle entfernt, Röhren linearisiert) gegen das Produkt der Teilnetze: Teilnetze +0,011 … +0,057 dB bei 1 kHz, höchstens +0,106 dB und +0,93° bei 15 kHz (DRY 0,5; VOLUME, BASS, TREBLE, INPUT an den Anschlägen durchgespielt) — [wisent_core.hpp:79, 104](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuch `t2 hand`
- **B5a, Auffälligkeit (bestätigt, Rechnung):** Im Wiedergabenetz ist „dry“ eine Quelle mit 1 Ω (`wisent_core.hpp:121`), der 330-k-Zweig liegt für das Echo also an Masse. Im Gerät hängt er am Schleifer von TD (Innenwiderstand rund 110–250 k). Das Echo ist im Modell dadurch zu leise: −0,30 dB bei DRY 8,7, −0,44 dB bei DRY 5, −0,10 dB bei DRY 10, 0 dB bei DRY 0 (100 Hz … 5 kHz gleich) — Versuch `t2 hand`
- **B5b, Auffälligkeit (bestätigt, Rechnung):** Rückweg, den die Teilnetze nicht haben: Echo → 330 k → Mischpunkt → 330 k → TD → p1 → 100 k ∥ 820 pF → INPUT → V5A → Aufnahme. Schleifenverstärkung (mit Trommel, ECHO, Kopf 1, VOLUME 10), Höchstwert bei 4,9 kHz: −46,9 dB (DRY 8,7, INPUT 2,5); −20,3 dB (DRY 8,7, INPUT 10); −17,1 dB (DRY 10, INPUT 10); −38,2 dB (DRY 1, INPUT 10). Modell in ECHO: −217 dB. Zum Vergleich die gewollte Schleife in REPEAT bei LENGTH OF SWELL 0: −14,4 dB — Versuch `t2 hand`
- **In Ordnung (bestätigt):** Trockener Weg und Echo laufen bei Überabtastung durch dieselben Halbbänder (`upX` → Aufnahme → `dnDry` bzw. `dnE`), `dry` wird im selben Abtastwert an `stepPb` gegeben; kein Versatz um ein Halbband zwischen beiden. Die Trommel liest vor dem Schreiben (`wisent_core.hpp:334, 337`): das Echo kommt einen Abtastwert der Trommelrate (≈ 10 µs) später als die Kopfzeit; ohne Belang — [wisent_core.hpp:333–340](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- **In Ordnung (bestätigt):** Laufzeit des trockenen Wegs über die analoge Phase hinaus bei 1 kHz: 3,07 (44,1/48 kHz), 0,00 (88,2/96), 8,14 (176,4/192), 22,41 (352,8) Abtastwerte; gemeldet 3 / 0 / 8 / 22. Deckt sich mit `wisenttest lat` und SCHALTPLAN.md:132 — Versuch `t1 fr`; [wisenttest.cpp:116–123](/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp)
- **Auffälligkeit (bestätigt, klein):** Die Halbbänder sind IIR und streuen: Laufzeit bei 44,1 kHz 3,07 (1 kHz) → 3,42 (10 kHz) → 4,03 (15 kHz); bei 176,4 kHz 8,14 → 8,88 (20 kHz); bei 352,8 kHz 22,41 → 24,05 (20 kHz). Impuls (ein Abtastwert): Spitze bei +4 / +4 / 0 / 0 / +10 / +10 / +26 / +26 Abtastwerten (44,1 … 384 kHz), Energieschwerpunkt 5,2 / 5,2 / 0,6 / 0,6 / 11,5 / 11,4 / 29,5 / 29,3. Die Spitze liegt also 1 / 2 / 4 Abtastwerte (23 / 11 / 11 µs) hinter der gemeldeten Latenz; Ursache sind die Streuung der Halbbänder und der 38-kHz-Tiefpass der Schaltung selbst. Kein Fehler der Meldung (sie gilt für tiefe und mittlere Frequenzen) — Versuch `t2 imp`, `t1 fr`
- **In Ordnung (bestätigt):** Halbbänder allein: Durchlass bis 21 kHz bei 44,1 kHz auf 0,000 dB, Sperrdämpfung −100 … −113 dB (24–40 kHz an 88,2 kHz) — Versuch `t2 hb`
- **B6, Auffälligkeit:** Der Kopfkommentar des Plugins sagt „Latenz: 3 Abtastwerte bis 48 kHz …, ab 88,2 kHz 0“; ab 176,4 kHz sind es 8, ab 352,8 kHz 22 (bestätigt). `g_latency` gibt vor dem Aktivieren immer `LAT = 3` zurück und das Plugin meldet dem Host keine Änderung; ein Host, der die Latenz nur vor dem Aktivieren abfragt, bekäme bei 96 kHz 3 statt 0 und bei 192 kHz 3 statt 8 (vermutet, mit keinem Host nachgestellt) — [wisentplugin.cpp:3, 240](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp)

### Inferences
- Zu B5: Die Begründung im Kommentar („wie am Mischpunkt fast an Masse“) trägt für die Last, nicht für den Rückweg. Bei Grundeinstellung (−47 dB) ist er bedeutungslos. Bei INPUT nahe 10 (im Gerät üblich: der Plan rechnet mit etwa 1 mV am Eingang) hätte das Gerät auch in ECHO eine schwache zweite Wiederholung um −20 dB und in REPEAT eine um etwa ±1 dB verschobene Schleifenverstärkung. Das ist eine Modellgrenze, kein Rechenfehler; die Zahlen gelten für das Modell des Plans, nicht für ein gemessenes Gerät.
- Vorschlag zu B5a (billig): Quelle „dry“ im Wiedergabenetz mit dem Innenwiderstand des Schleifers rechnen (ptd·x·(1−x) plus Anteil von p1) und in `buildRec` die Last entsprechend lassen; oder den Faktor in gOut-unabhängiger Form dokumentieren. Vorschlag zu B5b: entweder dokumentieren (SCHALTPLAN.md, Abschnitt Modell) oder die Spannung am Mischpunkt als weiteren Übergabewert (ein Abtastwert verzögert, wie g5b) über 330 k in den Knoten „dry“ des Aufnahmenetzes einspeisen.
- Vorschlag zu B6: Kommentar berichtigen; in `g_latency` ohne Kern die Latenz aus `pl->fs` rechnen oder nach `pl_activate` `clap_host_latency.changed` aufrufen.

### Gaps
- Der Rückweg wurde nur im Kleinsignal gerechnet; bei gesättigtem Draht ist er kleiner.
- Kein Host-Versuch zur Latenzabfrage.

---

## Frage 4: Abgleich mit TD – Zielwert, Frequenz, Konvergenz bei allen Raten und Netzfrequenzen, Bestimmtheit; trockener Frequenzgang je Abtastrate

### Takeaway
Der Abgleich selbst ist richtig und bei allen Raten gleich (gOut = 0,27936, trocken bei 1 kHz +0,001 dB), aber er wird mit den Regler- und Tastenstellungen des Aufrufs gerechnet und hängt deshalb von der Stellung beim Aktivieren ab (B1: trocken bis +0,23 dB, Echo bis +1,38 dB). Die Höhen des trockenen Wegs hängen von der Abtastrate ab (B3: 0,74 dB Unterschied bei 15 kHz, 2,6 dB bei 18 kHz).

### Cited Findings
- **In Ordnung (bestätigt):** Ziel: trocken = Eingang bei 1 kHz, mit TD auf dem Planwert 0,87 (`s.dry = v.td`), aus der Kleinsignalrechnung `gOut = 1/|H(in→dry)·H(dry→out)|`; |in→dry| = 33,49 (V4A mal Teilung), |dry→out| = 0,10688, gOut = 0,27936. Die Stellung aus `s0.dry` gilt danach (`wisent_core.hpp:323`) — [wisent_core.hpp:302–304, 318–323](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuch `t1 op`
- **In Ordnung (bestätigt):** gOut, kh und isat sind bei 44,1 / 48 / 88,2 / 96 / 176,4 / 192 / 352,8 / 384 kHz und bei 50 und 60 Hz auf alle gezeigten Stellen gleich (0,27936; 0,21723; 153,78 µA); Newton-Fehlschläge 0. Trockener Pegel bei 1 kHz im Zeitbereich +0,001 … +0,002 dB bei allen Raten — Versuch `t1 gout`, `t1 fr`
- **In Ordnung (bestätigt):** Zwei Geräte mit gleicher Einstellung und gleichem Signal (Rauschen, 2 s) sind bitgleich, auch wenn dazwischen ein drittes Gerät mit anderer Rate eingerichtet wird — Versuch `t2 det`
- **B1, Fehler (bestätigt):** `init` rechnet den Abgleich mit `Setting s = s0` (nur `dry` wird auf den Planwert gesetzt). gOut hängt damit an VOLUME, TREBLE und INPUT beim Einrichten, die Kopfempfindlichkeit kh (Zeile 320, über `pb.response(…, PU_H0, "h0")`) an den Kopftasten. Gemessen gegen die Grundeinstellung: gOut +0,19 dB (VOLUME 0), −0,10 dB (VOLUME 8), +0,10 dB (TREBLE 0), +0,23 dB (INPUT 10); kh +0,45 dB (Kopf 1 Ausgang ein), +1,00 dB (Kopf 1 Ausgang und Rückkopplung ein), +1,38 dB (alle Tasten ein). Gleiche Endstellung, verschiedene Stellung beim Einrichten (danach `apply` auf die Grundeinstellung): trocken +0,17 dB (eingerichtet mit VOLUME 0); Echo/trocken −5,17 dB statt −6,54 dB (eingerichtet mit allen Tasten, SWELL, VOLUME 5) — [wisent_core.hpp:304, 318–321](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuch `t1 gout`
- **B1, Folgen (aus dem Quelltext):** Das Plugin ruft `init` mit `pl->target()` (`wisentplugin.cpp:135`), die Seite mit `fromT()` (`wisent_wasm.cpp:24`). Ein Projekt klingt nach dem Laden oder nach einem Wechsel der Abtastrate also bis 1,4 dB anders im Echo als dieselbe Stellung, die nach dem Aktivieren von Hand erreicht wurde. Auf der Seite wird das Anzeige-Gerät P einmal mit der dann gültigen Stellung eingerichtet (`wisent_wasm.cpp:35`) und kann vom Signal-Gerät A um dieselben Beträge abweichen — [wisentplugin.cpp:135](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp), [wisent_wasm.cpp:24, 35](/home/claude/colonade/tonestack/engine/wasm/wisent_wasm.cpp)
- **In Ordnung (bestätigt, erklärt B1 physikalisch):** Nach dem Einrichten in Grundstellung ändert VOLUME den trockenen Pegel um −0,17 … +0,12 dB, TREBLE um −0,08 dB (bei 10 kHz −0,16 dB): der Mischpunkt sieht über 330 k den Schleifer von VOLUME. Das ist Schaltungsverhalten und richtig; falsch ist nur, dass der Abgleich es mitnimmt — Versuch `t1 gout`
- **B3, wahrscheinlich Fehler (bestätigt):** Trocken im Zeitbereich (Sinus −40 dBFS), dB re 1 kHz: 10 kHz −0,42 / −0,40 / −0,34 / −0,34 (44,1 / 48 / 88,2 / 96 kHz; analog −0,32); 12 kHz −0,67 / −0,61 / −0,46 / −0,45 (analog −0,42); 15 kHz −1,43 / −1,19 / −0,71 / −0,69 (analog −0,60); 18 kHz −3,59 / −2,53 / −1,03 / −0,99 (analog −0,80); 20 kHz – / −4,56 / −1,31 / −1,24 (analog −0,96). 176,4 und 352,8 kHz wie 88,2 kHz, 192 kHz wie 96 kHz. Bis 10 kHz stimmen die Raten auf 0,09 dB überein, bei 15 kHz liegen 44,1 und 96 kHz 0,74 dB auseinander — Versuch `t1 fr`
- **B3, Ursache (gerechnet):** Das Wiedergabenetz läuft immer mit der einfachen Rate (`pb.apply(buildPb(v, s), fs)`, `wisent_core.hpp:298`), Trapezregel ohne Vorverzerrung. Der Tiefpass aus 100 pF (+ Cga) an etwa 41 k (38 kHz) wird bei 44,1 kHz auf rund 17 kHz gestaucht: fa = fs/π·tan(π·15k/44,1k) = 25,5 kHz → −1,6 dB statt −0,6 dB, passt zur Messung. Die Halbbänder sind bis 20 kHz flach (siehe Frage 3) und scheiden als Ursache aus — [wisent_core.hpp:143, 298](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- **B3, Echo gegenläufig (bestätigt):** Echo allein (DRY 0, Kopf 1, ohne Gleichlaufschwankung), Pegel bei 44,1 / 48 / 88,2 / 96 kHz: 6 kHz −0,39 / −0,46 / −0,59 / −0,64 dB; 10 kHz −5,12 / −5,37 / −5,88 / −5,99 dB; 12 kHz −9,30 / −9,70 / −10,48 / −10,66 dB; 1 kHz und 200 Hz bei allen Raten gleich. Das Echo ist bei 44,1 kHz also bei 10 kHz 0,87 dB und bei 12 kHz 1,36 dB heller als bei 96 kHz, der trockene Weg dagegen dumpfer — Versuch `t4`
- **B7, Auffälligkeit (bestätigt):** `wisent_core.hpp:151` verweist auf „wisenttest os“; diese Prüfung gibt es in `wisenttest.cpp` nicht. Kein Test prüft den Abgleich gegen die Stellung beim Einrichten oder den Frequenzgang im Zeitbereich je Rate; `gains()` ist eine analoge Rechnung und sieht weder Trapezregel noch Halbbänder — [wisent_core.hpp:151](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [wisenttest.cpp:1–12](/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp)
- **B10, Auffälligkeit (bestätigt, ohne Wirkung im Plugin):** Ein zweites `init` auf demselben `Core` ist nicht bitgleich zum ersten (größter Unterschied 4,8·10⁻⁶); mit zurückgesetztem `drum.rng` ist es bitgleich. `Drum::setup` setzt den Rauschgenerator nicht zurück. Plugin und Seite legen bei jedem Einrichten einen neuen `Core` an — [wisent_core.hpp:176, 210–214](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuch `t3`

### Inferences
- Vorschlag zu B1: in `init` den Abgleich mit einer festen Bezugseinstellung rechnen (`Setting ref; ref.dry = v.td;` mit festgelegten Tasten, zum Beispiel der Grundeinstellung oder „alle Köpfe aus“ für kh), danach `apply(s0)`. Die Ruhepunkte hängen nicht an den Reglern (alle hinter Kondensatoren), das Einschwingen bleibt gültig. Dazu eine Prüfung in `wisenttest dc`: gOut und kh für zwei verschiedene Anfangsstellungen gleich.
- Zu B1 ist zu entscheiden, welche Tastenstellung der Planwert „0,5 V an H“ meint; mit der Grundeinstellung (Kopf 1 aus) bleibt das Verhalten für neue Instanzen wie bisher.
- Vorschlag zu B3: entweder das Wiedergabenetz bei 44,1/48 kHz ebenfalls mit doppelter Rate rechnen (Kosten: lineares Netz mit einer Röhre, zweimal je Abtastwert) oder die hochliegenden Zeitkonstanten vorverzerren (für die 100 pF: C′ = C·(π·f0/fs)/tan(π·f0/fs) mit f0 ≈ 12–15 kHz; bei 44,1 kHz etwa 59 pF). Dazu eine Prüfung „trocken und Echo im Zeitbereich bei 10/15 kHz, 44,1 gegen 96 kHz“ mit Toleranz.
- Ob B3 „Fehler“ ist, hängt an der Toleranz: bis 10 kHz 0,09 dB, bei 15 kHz 0,74 dB, darüber Dezibel. Hörbar am ehesten im direkten Vergleich zweier Raten.

### Gaps
- Die 100 pF als Ursache sind gerechnet, nicht durch einen Gegenversuch (Netz ohne die 100 pF) belegt; die Größenordnung der Rechnung trifft die Messung (−1,6 dB gegen −1,43 dB bei 15 kHz).
- Die Ursache der helleren Echos bei 44,1 kHz wurde nicht zerlegt (vermutlich gestauchte Resonanz Kopfinduktivität/220 pF im Wiedergabenetz; Block Wiedergabe).

---

## Frage 5: Polarität des trockenen Signals gegen den Eingang und des Echos gegen das trockene Signal

### Takeaway
Das trockene Signal kommt invertiert aus dem Gerät (eine invertierende Stufe V4A, dann Kathodenfolger) – planrichtig, aber mit Folgen für Parallelbetrieb und Bypass-Überblendung (B4). Das Echo hat dieselbe Polarität wie das trockene Signal, dazu rund 90° aus der Ableitung der Wiedergabe; das passt zur Zahl der Stufen.

### Cited Findings
- **B4, Auffälligkeit (bestätigt):** `gains(1 kHz).dry` = 1,0000 bei −179,2°; Hann-Puls +0,01 (1 ms) ergibt am Ausgang eine Spitze von −0,0094, Korrelation Ausgang/Eingang −0,92 (48 und 96 kHz). `gOut` ist ein Betrag (`1/std::abs(…)`), das Vorzeichen der Schaltung bleibt erhalten — [wisent_core.hpp:321](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuch `t1 pol`
- **In Ordnung (bestätigt):** Stufenzahl laut Plan: trocken V4A (invertiert) → V4B (nicht invertiert) = 1 Umkehr. Echo: V4A, V5A, V6A, Kopfstufe, V3A = 5 Umkehrungen, also 4 mehr als trocken → gleiche Polarität; dazu d/dt der Wiedergabe. Modell: Echo/trocken ohne Trommellaufzeit +100° (200 Hz), +92° (500 Hz), +97° (1 kHz), +113° (2 kHz), +130° (4 kHz); Trommel allein +87° bei 1 kHz. Das Vorzeichen der Köpfe ist in SCHALTPLAN.md:88 als Annahme ausgewiesen — [SCHALTPLAN.md:88](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md); Versuch `t1 pol`
- Für den T7E beschreibt Effectrode die Eingangsstufe auf Hälfte 4A als invertierend und den Ausgangsmischer als Kathodenfolger; eine Umkehr im trockenen Weg ist damit auch von dieser Seite gedeckt (anderes Modell als der PE 603 T) — [Effectrode, Binson Echorec Schematic](https://www.effectrode.com/knowledge-base/binson-echorec-schematic/)
- **B4, Folge auf der Seite (bestätigt durch Rechnung mit der Formel des Worklets):** Der Bypass blendet in 20 ms linear zwischen Eingang und Ausgang (`mix·y + (1 − mix)·gd·u`). Weil y im trockenen Anteil ≈ −u ist, fällt der Pegel in der Mitte der Überblendung auf −15,8 dB (Zweiklang 220 Hz + 1,5 kHz, nur trocken) statt bei etwa 0 dB zu bleiben: kurzer Einbruch bei jedem Umschalten — [wisent-worklet.js:60, 75](/home/claude/colonade/tonestack/web/tonestack/wisent-echoreck/wisent-worklet.js); Versuch `t3`

### Inferences
- Im Plugin führt die Umkehr zu Auslöschung, wenn das Plugin parallel zum unbearbeiteten Signal läuft (Send/Return, Dry/Wet-Regler des Hosts): bei DRY 8,7 ist der trockene Anteil bei 1 kHz genau −1. Das ist getreu zum Gerät; ob das Plugin die Polarität am Ausgang drehen soll, ist eine Entscheidung des Entwurfs. Vorschlag: entweder `gOut` mit Vorzeichen (trocken gleichphasig, Echo dreht mit, das Verhältnis bleibt) und in SCHALTPLAN.md vermerken, oder mindestens die Überblendung der Seite mit −u rechnen bzw. gleichleistungsförmig überblenden.

### Gaps
- Die Polarität der Wiedergabeköpfe im Gerät ist unbekannt (im Repository als Annahme geführt); damit ist auch der Kammfilter-Charakter trocken + Echo nicht gegen ein Gerät belegbar.

---

## Frage 6: DRY- und Pegelbehandlung im Plugin und auf der Seite

### Takeaway
Keine doppelte Verstärkung und keine falsche dB-Umrechnung; Plugin und WebAssembly-Schnittstelle rechnen gleich. Auffällig sind nur die ungeglättete OUTPUT-Verstärkung und die feste Schlafschwelle.

### Cited Findings
- **In Ordnung (bestätigt durch Lesen):** Plugin: `s.dry = val[P_DRY]/10`, Grundwert 8,7 ↔ Kern `Setting::dry = 0.87` ↔ `Parts::td = 0.87`; `outG = 10^(dB/20)` einmal je Abtastwert auf `tick()`; `vin = LEVEL/1000`. Der Kern rechnet `x·vin` am Eingang und `·gOut/vin` am Ausgang, LEVEL ändert also nur die Aussteuerung der Röhren, nicht den Kleinsignalpegel — [wisentplugin.cpp:41, 59, 146, 163](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp), [wisent_core.hpp:334–340](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- **In Ordnung (bestätigt durch Lesen):** WebAssembly: DRY aus `tgtW[17]` (0 … 1, Ersatzwert 0,87), OUTPUT aus `tgtW[15]` in dB, auf ±24 dB begrenzt, `10^(dB/20)`; Volt bei 0 dBFS aus `tgtW[14]` (Ersatzwert 0,2). Gleiche Gleitregel wie im Plugin (`glideTo` alle 32 Abtastwerte bei 48 kHz). Die Seite nennt DRY 8,7 als Grundstellung — [wisent_wasm.cpp:10–20, 28–31](/home/claude/colonade/tonestack/engine/wasm/wisent_wasm.cpp)
- **B9, Auffälligkeit (vermutet, nur gelesen):** `outG` und `vin` werden in `follow()` bzw. `ws_process` ohne Glättung gesetzt; automatisiertes OUTPUT springt in Stufen je Block von 32 Abtastwerten (Reißverschlussgeräusch möglich). DRY, VOLUME usw. gleiten dagegen — [wisentplugin.cpp:145–146](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp), [wisent_wasm.cpp:28](/home/claude/colonade/tonestack/engine/wasm/wisent_wasm.cpp)
- **B8, Auffälligkeit (gerechnet aus Messung im Kern):** Das Plugin schläft, wenn der Ausgang eine Trommelumdrehung + 2 s unter 3·10⁻⁴ bleibt. Das Drahtrauschen hat in Grundeinstellung eine Spitze von 3,4·10⁻⁵ (50 Hz) bis 4,8·10⁻⁵ (60 Hz) bei LEVEL 200 mV und OUTPUT 0 dB und wächst mit 1/LEVEL und mit OUTPUT. Unter LEVEL ≈ 23–32 mV (Bereich des Reglers: ab 20 mV) oder über OUTPUT ≈ +16 … +19 dB liegt es über der Schwelle: das Plugin schläft dann nie (nur Rechenzeit, kein Klangfehler) — [wisentplugin.cpp:167–169](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp); Versuch `t2 start`

### Inferences
- Vorschlag zu B8: Schwelle auf den Pegel vor `outG` und relativ zu `vin` beziehen (oder das Rauschen für die Schlafentscheidung ausnehmen).
- Vorschlag zu B9: `outG` über den Block linear nachführen.

### Gaps
- Die Zuordnung der Bedienelemente der Seite zu `tgtW[14…17]` in `index.html` wurde nicht geprüft (Block Web).
- B8 und B9 wurden nicht im gebauten Plugin nachgestellt.

---

## Frage 7: Randfälle – Übersteuerung von V4B, NaN/Inf, Denormale, Gleichanteil

### Takeaway
V4B linear zu rechnen ist gerechtfertigt: selbst in den härtesten Einstellungen bleiben am Ausgang höchstens −9,8 V, die Röhre würde erst bei etwa −17 V sperren. Ein einziger NaN- oder Inf-Wert am Eingang legt den Kern aber dauerhaft lahm (B2). Denormale und Gleichanteil sind unauffällig.

### Cited Findings
- **In Ordnung (bestätigt):** Größte Spannung am Ausgang (nach 270 nF), 4 s je Fall: Grundeinstellung 0 dBFS +0,81/−0,75 V; LEVEL 2 V, 0 dBFS, DRY 10: +6,40/−6,88 V; alles auf, REPEAT schwingt, alle Köpfe: +4,83/−6,60 V; SWELL schwingt, Varispeed 2: +4,83/−7,60 V; +12 dBFS, alles auf: +4,95/−9,78 V. Grenze des wirklichen Kathodenfolgers: Sperren bei Ia·(48,5 k ∥ 47 k) = 0,716 mA · 23,9 k ≈ 17 V, Gitterstrom erst jenseits +20 V. Die Begrenzung geschieht vorher in V4A und V3A, wie im Kommentar `wisent_core.hpp:136–137` begründet. Newton-Fehlschläge 0, alle Werte endlich, Mittelwert 0 — Versuch `t2 clip`
- **In Ordnung (bestätigt):** Pegel am Ausgang in denselben Fällen höchstens +6,2 dBFS (LEVEL 0,2 V, Schleife schwingt, Varispeed 2); deckt sich mit „Spitzen bis etwa +8 dBFS“ in SCHALTPLAN.md:81. Trocken bei 0 dBFS: −0,3 dB (V4A staucht), `wisenttest level` — Versuch `t2 clip`
- **B2, Fehler (im Kern bestätigt; Folge im Plugin aus dem Quelltext):** Ein Abtastwert NaN oder Inf an `Core::tick`: danach sind 96 000 von 96 000 Ausgangswerten nicht endlich (2 s Sinus), der Zustand erholt sich nicht. Das Plugin summiert den Eingang ungeprüft (`wisentplugin.cpp:156`) und ersetzt nur am Ausgang nicht endliche Werte durch 0 (Zeile 163): es bleibt stumm, bis der Host neu aktiviert. `pl_reset`/`pl_start` leeren nur die Trommel (Zeile 141, 155), der Zustand der Netze bleibt NaN. Die Seite verhält sich gleich (`wisent_wasm.cpp:31`). Ein Wert 1e30 hinterlässt nach 2 s noch Ausgangswerte um 10¹³ und 288 003 Newton-Fehlschläge; 1e4 wird verkraftet — [wisentplugin.cpp:141, 155, 156, 163](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp), [wisent_wasm.cpp:31](/home/claude/colonade/tonestack/engine/wasm/wisent_wasm.cpp); Versuch `t2 nan`
- **In Ordnung (bestätigt):** Rechenzeit bei 40 s Stille ohne FTZ/DAZ bleibt gleich (6–9 µs je Abtastwert auf dem Prüfrechner, kein Anstieg), mit und ohne Drahtrauschen; die Zustände liegen wegen der Gleichspannungen und des Rauschens nicht im Denormalbereich. Das Plugin setzt zusätzlich `DenormGuard` — Versuch `t2 den`; [wisentplugin.cpp:173](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp)
- **In Ordnung (bestätigt):** Gleichanteil am Ausgang: Mittel über 2 s unter 10⁻⁹ der Vollaussteuerung (siehe Frage 2) — Versuch `t2 start`

### Inferences
- Vorschlag zu B2: am Eingang nicht endliche Werte durch 0 ersetzen und den Betrag begrenzen (zum Beispiel ±8); zusätzlich bei nicht endlichem Ausgang oder `fails`-Anstieg den Kern neu einrichten (im Audiofaden nur vormerken, Zustand aus einer beim Aktivieren gesicherten Ruhekopie zurückkopieren). Dasselbe in `ws_process`.

### Gaps
- Das NaN-Verhalten wurde am Kern gemessen, nicht am gebauten Plugin in einem Host.

---

## Frage 8: Netzteil-Annahmen (Spannungen je Stufe, Siebung)

### Takeaway
Die Anodenspannungen sind ideale Quellen mit 1 Ω (280 / 220 / 160 V), wie in SCHALTPLAN.md:84 als Annahme ausgewiesen; die Zuordnung der Stufen stimmt mit dem Plan überein. Für V4B ist die Annahme unkritisch.

### Cited Findings
- **In Ordnung (bestätigt durch Lesen):** `b1 = 280` (V6A), `b2 = 220` (Mischer V5, V3A), `b3 = 160` (V4A; für die linear gerechneten Kopfstufen und V4B nur im Arbeitspunkt: 120 V an 47 k aus 160 V, V4B 160 − 35 = 125 V). Quellen mit 1 Ω (`o.src("B1", 1.0, …)`), beim Einrichten in 0,2 s hochgefahren, im Betrieb fest — [wisent_core.hpp:47, 54, 56, 100, 102, 108, 112, 138, 299–300, 311](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp) gegen [SCHALTPLAN.md:25, 33, 38, 43, 56, 84](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- Für den T7E beschreibt Effectrode das Netzteil mit Selen-Brückengleichrichter, π-Siebung mit Drossel und zwei hintereinanderliegenden RC-Gliedern; Gleichspannungswerte nennt die Seite nicht — [Effectrode, Binson Echorec Schematic](https://www.effectrode.com/knowledge-base/binson-echorec-schematic/)

### Inferences
- Mit idealen Quellen fehlen Kopplung der Stufen über die Versorgung, Einbruch bei Aussteuerung und Brumm. Für V4B (0,7 mA, Kathodenfolger, Anode an der Versorgung) wirkt eine Schwankung der Anodenspannung nur mit etwa 1/µ auf den Ausgang; die Annahme ist hier harmlos. Für V4A (Anode 100 k an derselben Schiene wie die Kopfstufen) wäre eine Kopplung über B+3 denkbar, das gehört zu den Blöcken 02 und Wiedergabe.
- Der Planwert „150 V“ bei V4B könnte die Spannung hinter einem Siebwiderstand sein; im Modell ohne Folgen (siehe Frage 2).

### Gaps
- Siebwiderstände und Elkos des PE 603 T stehen nicht in SCHALTPLAN.md; die Größe einer Kopplung über die Versorgung lässt sich daher nicht beziffern.

---

## Frage 9: Pegelverhältnis trocken/Echo insgesamt

### Takeaway
Bei Grundeinstellung liegt das erste Echo im Kleinsignal 6,3 dB (Kopf 1) bzw. 6,5 dB (Kopf 2) unter dem trockenen Signal und fällt mit der Sättigung des Drahts auf −15 dB bei 0 dBFS; das stimmt mit den Angaben in SCHALTPLAN.md überein. Unsicher wird das Verhältnis durch B1 (bis 1,4 dB je nach Stellung beim Einrichten), B5a (0,3–0,45 dB) und B3 (Höhen je Abtastrate).

### Cited Findings
- **In Ordnung (bestätigt, vorhandene Prüfung):** `wisenttest level` (48 kHz, ECHO, Kopf 1, INPUT 2,5, VOLUME 10): trocken +0,0 dB, Echo −6,3 dB bei −40 dBFS; −6,6 dB bei −20 dBFS; −8,7 dB bei −10 dBFS; −15,2 dB bei 0 dBFS (trocken −0,3 dB). `wisenttest pattern`: Muster gegen Zeitbereich bei 1 kHz auf 0,00 dB (trocken) und 0,00 dB (Echo) — [wisenttest.cpp:80–85, 124–132](/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp)
- **In Ordnung (bestätigt):** Echo bei 1 kHz im Zeitbereich bei 44,1 / 48 / 88,2 / 96 / 176,4 / 192 kHz gleich (−5,82 dB mit DRY 0, Kopf 1; Unterschied unter 0,01 dB) — Versuch `t2 echo`, `t4`
- **B11, Auffälligkeit an der Schnittstelle (Messung bestätigt, Ursache vermutet):** Das Echo im Zeitbereich liegt bei 200 Hz bei allen Raten 1,23 dB über `gains().echo` (bei 1 kHz −0,08 dB). Die drei Teilstrecken einzeln (Aufnahme, Trommel, Wiedergabe von Kopf 1) stimmen bei 200 Hz auf 0,01 dB mit ihrer Kleinsignalrechnung überein; die Abweichung entsteht also erst im Zusammenspiel. Vermutung: `gains(f, k)` rechnet nur Kopf k, im Zeitbereich kommen die drei abgeschalteten Köpfe über die Swell-Schiene W dazu (bei 200 Hz ist der Knoten H über 10 nF hochohmig, das Übersprechen also stärker als die in SCHALTPLAN.md:104 genannten −36 dB). Betrifft die Anzeigen der Seite (Frequenzgang, Echomuster) — [wisent_core.hpp:346](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp); Versuch `t4`, `t5`

### Inferences
- Nach Behebung von B1 ist das Verhältnis Echo/trocken wieder allein eine Funktion der Stellung. B5a verschiebt es um höchstens 0,45 dB und hängt an DRY; ein fester Zuschlag wäre falsch, richtig wäre der Innenwiderstand der Quelle (siehe Frage 3).

### Gaps
- B11 wurde nicht bis zur Ursache verfolgt (anderer Block); die Vermutung „Übersprechen“ ist nicht durch einen Gegenversuch (TSW zu, Schiene W offen) belegt.
- Ein Vergleich mit Messwerten eines wirklichen PE 603 T (Pegel trocken/Echo) war nicht möglich; im Netz fanden sich dazu keine Zahlen.
