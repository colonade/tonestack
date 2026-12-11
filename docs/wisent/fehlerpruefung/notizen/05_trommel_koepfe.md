# Wisent Echoreck – Fehlerprüfung Block 05: Magnettrommel und Köpfe (struct Drum)

Geprüft: `engine/src/wisent_core.hpp` (struct Drum Z. 171–262, Verwendung in Core Z. 276–340), `docs/wisent/SCHALTPLAN.md`, `engine/tests/wisenttest.cpp`, Aufrufer `engine/clap/wisentplugin.cpp` Z. 135–169 und `engine/wasm/wisent_wasm.cpp`. Repository nicht verändert.

Eigene Versuche (alle binden `wisent_core.hpp` per absolutem Pfad ein):
- `/home/claude/scratch/trommel/t_drum.cpp` (const, delay, fir, rates, erase, sat, denorm)
- `/home/claude/scratch/trommel/t_dyn.cpp` (glide, headglide, bit, wobkern, wobdepth, wowhead, wobstep, fircont, phase, stress)
- `/home/claude/scratch/trommel/t_core.cpp` (delay, loop, stress)
- Übersetzt mit `g++ -O2 -std=c++17` und für die Stress-/Grenzfälle mit `g++ -O1 -g -std=c++17 -fsanitize=address,undefined`.

Kurzformen der Quellen in den Listen: **[Kern]** = /home/claude/colonade/tonestack/engine/src/wisent_core.hpp, **[Plan]** = /home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md, **[Plugin]** = /home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp, **[Test]** = /home/claude/colonade/tonestack/engine/tests/wisenttest.cpp, **[V-drum]/[V-dyn]/[V-core]** = die drei Versuchsdateien oben, **[Effectrode]** = https://www.effectrode.com/binson-echorec/binson-echorec-memory-system/

Einstufungen: Fehler / wahrscheinlich Fehler / Auffälligkeit / in Ordnung. „bestätigt“ = selbst nachgerechnet oder im Versuch reproduziert; „vermutet“ = nur aus dem Code gefolgert.

## Übersicht der Befunde (nach Gewicht)

| Nr. | Stelle | Kurz | Einstufung |
|---|---|---|---|
| T1 | [Kern] Z. 220, 253, 256 | Drehzahl gleitet: Kopfverzögerung als L/v(t) statt aus der Bewegung der Spur → Leserate bis 21,8× / 54,9× (Trommel höchstens 5,1× / 6,7×), beim Abbremsen Rückwärtslauf | **Fehler** (bestätigt), nur während Varispeed-/Netzwechsel |
| T2 | [Kern] Z. 291, 257; [Plugin] Z. 146 | WOBBLE wirkt ohne Gleiten: Sprung der Verzögerung bis 2,4 ms → Knackser | **Fehler, klein** (bestätigt) |
| T3 | [Kern] Z. 178, 224–232; [Plan] Z. 88 | Wiedergabe-FIR ±1,2 ms zu kurz für langsame Trommel: bei Varispeed 0,25 fehlen 3,2 dB bei 50 Hz, 2,6 dB bei 100 Hz | **Auffälligkeit** (bestätigt) |
| T4 | [Kern] Z. 255–257 | Gleichlauf (wowA) hat anderes Vorzeichen und andere Form als das Leiern (wobS): WOBBLE 0,5 macht weniger Tonhöhenschwankung als WOBBLE 0; bei HEAD 770 ms 15-fach zu viel | **Auffälligkeit** (bestätigt) |
| T5 | [Kern] Z. 173, 179; [Plan] Z. 11–16, 122 | Umdrehung 0,82 s statt gemessen 0,845 s (71 U/min); es gibt einen widerspruchsfreien Satz (33,0 mm, 444 mm/s) mit denselben 74,4 ms | **Auffälligkeit** (bestätigt, Rechnung + Quelle) |
| T6 | [Kern] Z. 197–199; [Plan] Z. 115 | Taumel-Kern nicht auf Summe 1 normiert: −0,28 dB breitbandig, bei Varispeed 0,25 −0,75 dB; Angabe „höchstens 0,12 dB“ gilt nicht für tiefe Frequenzen | **Auffälligkeit** (bestätigt) |
| T7 | [Kern] Z. 256, 259, 334–337 | Ein Abtastwert der Trommelrate zu viel (10,4 / 11,3 µs); Umlauf der Rückkopplung τ + 108 µs (48 kHz) gegen τ + 33 µs (96 kHz) | **Auffälligkeit** (bestätigt), unhörbar |
| T8 | [Kern] Z. 254, 258–261 | Kopf gleitet in 0,15 s: Leserate −19 … +21 (Varispeed 0,25), Hermite ohne Bandbegrenzung → Aliasing | **Auffälligkeit** (Rate bestätigt, Aliasing gefolgert) |
| T9 | [Kern] Z. 6, 193; [Plan] Z. 21, 115 | Veraltete/uneinheitliche Angaben (62 ms Mindestabstand, 60-Hz-Zeiten, 0,12 gegen 0,3 dB) | **Auffälligkeit** (Doku) |
| T10 | [Kern] Z. 258–259 | `(int)d` und `at()` nur durch die Grenzen in Core geschützt (kein Schutz in Drum selbst) | **Auffälligkeit** (vermutet, kein Fehlerfall über Core erreichbar) |

Alles andere (Geometrie-Arithmetik, Echozeiten bei allen Raten, Ringpuffer, FIR bei 50/60 Hz, Verlustformeln, Löschrest, Sättigung, WOBBLE 0 bitgleich, Zahlenhygiene) ist **in Ordnung**, Einzelheiten unten.

## Frage 1: Geometrie und Zeitrechnung (Konstanten, Einheiten, gemessene Laufzeiten aller vier Köpfe)

### Takeaway
Die Konstanten im Code stimmen untereinander und mit den Kommentaren (keine Einheitenfehler); die vier Köpfe liegen bei allen Raten, 50/60 Hz und Varispeed 0,25 … 2 genau auf dem Sollwert plus einem Abtastwert der Trommelrate (10,4 / 11,3 µs). Auffällig ist nur die Umdrehungszeit: 0,82 s im Modell gegen 0,845 s aus der Effectrode-Messung, obwohl ein widerspruchsfreier Parametersatz mit denselben Echozeiten existiert (T5).

### Cited Findings
- In Ordnung (bestätigt): v = 0,457 m/s, Umfang 0,375 m, Kopfabstand 34e-3 m, tau1 = 0,074398 s, trev = 0,820569 s; 18 ips = 457,2 mm/s; 4,7″·π = 375,04 mm; `HEAD_MS0` = 74,3982 ms; RS² = 1,2 genau, 50 und 60 Hz liegen auf dem FIR-Raster; vMin = 0,2326·v50, vMax = 2,4883·v50 (Core begrenzt auf 0,25 … 2,4) — [Kern Z. 173, 179, 207–208, 294](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), Ausgabe von [V-drum const](/home/claude/scratch/trommel/t_drum.cpp)
- In Ordnung (bestätigt): Impuls durch Drum (read vor write wie in Core::step), Aufnahme-Tiefpass abgeschaltet: alle vier Köpfe bei 88,2 und 96 kHz Trommelrate, 50 und 60 Hz, Varispeed 0,25 / 0,5 / 1 / 1,5 / 2 genau Soll + 1,000 Abtastwert (z. B. 96 kHz, 50 Hz: 74,4087 / 148,8069 / 223,2052 / 297,6034 ms gegen Soll 74,3982 / 148,7965 / 223,1947 / 297,5930 ms; 60 Hz: 62,0090 / 124,0075 / 186,0060 / 248,0046 ms). Die FIR-Laufzeit M ist also richtig abgezogen — [V-drum delay](/home/claude/scratch/trommel/t_drum.cpp), [Kern Z. 256](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- T7, Auffälligkeit (bestätigt): der eine zusätzliche Abtastwert entsteht aus der Reihenfolge read → write und `at(j) = fbuf[w − 1 − j]`: gelesen wird um d + 1 + M zurück, abgezogen wird nur M. 10,4 µs (96 kHz) bzw. 11,3 µs (88,2 kHz), unhörbar. Vorschlag: `d = … − M − 1` oder Kommentar ergänzen — [Kern Z. 256, 259, 334, 337](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (bestätigt): mit Aufnahme-Tiefpass kommt dessen Gruppenlaufzeit dazu: +19,6 µs bei 1×, +32 µs bei 0,5×, +59 µs bei 0,25× (Einpol, proportional 1/v) — [V-drum delay](/home/claude/scratch/trommel/t_drum.cpp)
- In Ordnung (bestätigt): durch das ganze Gerät (Zwei-Ton-Phase 900/1100 Hz gegen `Core::gains`, ECHO, DRY 0) bei 44,1 / 48 / 88,2 / 96 / 192 kHz, 50 und 60 Hz sowie Varispeed 0,25 / 0,5 / 2: Echozeit = Soll + gemeldete Latenz + 5 … 22 µs. Die gemeldete Latenz (3 / 0 / 8 Abtastwerte) gleicht Halbbänder und Sammeln also richtig aus. Die Streuung von ±8 µs und ±0,35 dB je Kopf erkläre ich mit dem dokumentierten Übersprechen der abgeschalteten Köpfe über die Swell-Schiene (−36 dB), nicht mit der Trommel — [V-core delay](/home/claude/scratch/trommel/t_core.cpp), [Plan Z. 104](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- Standard-Raten ergeben nur zwei Trommelraten: 44,1 / 88,2 / 176,4 kHz → 88,2 kHz; 48 / 96 / 192 kHz → 96 kHz (os und dec in `Core::init`) — [Kern Z. 305–306](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [V-core delay](/home/claude/scratch/trommel/t_core.cpp)
- T7, Auffälligkeit (bestätigt): Umlaufzeit der Rückkopplung (REPEAT, Kopf 1, LENGTH OF SWELL 0,3, aus dem eingeschwungenen Zustand gerechnet): τ + 116,6 µs bei 44,1 kHz, τ + 108,1 µs bei 48 kHz (5,2 Abtastwerte: g5b vom vorigen Abtastwert, Halbbänder hinauf und hinunter, der eine Trommel-Abtastwert), τ + 32,9 µs bei 96 und 192 kHz. Jede Wiederholung ist also 0,15 % (48 kHz) bzw. 0,04 % (96 kHz) länger als τ; Unterschied zwischen den Raten 75 µs je Umlauf (0,1 %, etwa 1,7 Cent bei schwingender Schleife). Vorschlag: nur dokumentieren, oder die Trommelverzögerung um die Umlauf-Latenz kürzen (dann käme das erste Echo um denselben Betrag zu früh) — [V-core loop](/home/claude/scratch/trommel/t_core.cpp), [Kern Z. 336–339](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- T5: Effectrode nennt gemessen: Durchmesser 4,7″, Umfang „π × 4.7 = 15″“, 71 U/min, daraus „1065 / 60 = 18ips“ = 457 mm/s, Kopfabstand „1.3″ (34mm)“, Abgriffe 74 / 148 / 222 / 296 ms (an anderer Stelle rund 75 / 150 / 225 / 300 ms) — [Effectrode](https://www.effectrode.com/binson-echorec/binson-echorec-memory-system/)
- T5, Auffälligkeit (bestätigt durch Rechnung): Die Rundungen bei Effectrode heben sich auf. Ungerundet: 4,7″·π = 14,77″ = 375,0 mm; × 71/60 = 17,47 ips = 443,8 mm/s; 1,3″ = 33,02 mm; 33,02 / 443,8 = **74,4 ms** – genau der Wert des Modells. Umdrehung 60/71 = **0,845 s**; das Modell rechnet 0,375/0,457 = 0,8206 s (73,1 U/min, 2,9 % zu kurz). SCHALTPLAN Z. 11–15 stellt nur fest, dass die Angaben „nicht ganz zusammen“ passen, und behält 457 mm/s und 34 mm; die Begründung („maßgeblich sind die Verzögerungen“) übersieht, dass 33,0 mm / 444 mm/s dieselben Verzögerungen und zugleich die gemessene Drehzahl liefert — [Plan Z. 11–16](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md), [Kern Z. 173](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [Effectrode](https://www.effectrode.com/binson-echorec/binson-echorec-memory-system/)
- T5, Folgen im Modell: Zeit des Löschrests, Periode von Gleichlauf und WOBBLE (1,219 Hz statt 1,183 Hz), Tiefe des Leierns sin(π·τ/trev) (Kopf 2: 0,539 statt 0,525), Grenze HEAD_MAX (770 ms sind 93,8 % von 0,8206 s, aber nur 91,1 % von 0,845 s; Rest bis zum Aufnahmekopf dann 33 mm statt 23 mm). Vorschlag: v50 = 0,4438 m/s und gap = 33,02 mm setzen (tau1 bleibt 74,40 ms, `HEAD_MS0` ebenso), dsp im selben Verhältnis auf 30,1 µm (dsp ist ohnehin abgeglichen; d/v und damit der Klang bleiben gleich), „0,82 s“ in SCHALTPLAN Z. 122 und im Kommentar Z. 292–293 auf 0,845 s ändern — [Kern Z. 173–174, 292–294](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [Plan Z. 122](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- T9, Auffälligkeit (Doku): SCHALTPLAN Z. 21 nennt für 60 Hz „62/123/185/247 ms“ (= 74/148/222/296 durch 1,2); das Modell rechnet 62,0 / 124,0 / 186,0 / 248,0 ms (74,4 durch 1,2), Z. 127 nennt gemessen 62,5 / 124,5 / 186,4 / 248,5 ms. Zwei verschiedene Bezugswerte im selben Dokument — [Plan Z. 21, 127](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)

### Inferences
- Die Echozeiten selbst sind richtig und von der Abtastrate unabhängig; die verbleibenden Abweichungen (ein Abtastwert, Laufzeit des Aufnahme-Tiefpasses, Umlauf der Schleife) liegen zwischen 10 und 120 µs und sind unhörbar.
- T5 ist kein Rechenfehler im Code, sondern eine Wahl der Eingangsdaten; sie lässt sich ohne Klangänderung der Echos beheben.

### Gaps
- Ob Effectrode die 71 U/min an 50 Hz gemessen hat, sagt der Artikel in dem von mir gelesenen Auszug nicht ausdrücklich; die Rechnung oben setzt das voraus.
- Den vorhandenen Test `wisenttest time` (Toleranz 3 ms) habe ich nur als Ausgangswert laufen lassen (75,0 / 149,3 / 223,7 / 298,3 ms, „fertig“); er ist zu grob, um den einen Abtastwert zu sehen.

## Frage 2: Ringpuffer (Länge, Indexrechnung, Interpolation, Sprünge und Gleiten, Speicherzugriffe)

### Takeaway
Puffer, Indexumlauf und Interpolation sind richtig, ASan/UBSan finden auch an allen Grenzen nichts. Der eigentliche Fehler des Blocks liegt im Gleiten der Drehzahl: die Verzögerung wird als L/v(t) gerechnet, das ist nicht das, was eine Trommel tut (T1).

### Cited Findings
- In Ordnung (bestätigt): N = ceil((Umfang/vMin + 0,05 s)·fs) + 8 = 3,578 s (96 kHz: 343 525 Werte). Größte Lesetiefe über Core (HEAD 770 ms, Varispeed 0,25, Gleichlauf, Leiern): 296 834 Werte = 86 % von N; selbst bei vMin 318 004; eine Umdrehung bei vMin 338 716 < N. Kleinste Lesetiefe (HEAD 20 ms, 60 Hz × 2): 676 Werte = 7,0 ms, liegt hinter dem Taumel-Fenster KW = 384 (4 ms) — [Kern Z. 211, 197, 256–259](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [V-drum const](/home/claude/scratch/trommel/t_drum.cpp)
- In Ordnung (bestätigt): Stress mit ASan + UBSan, Drum allein bei 8 / 16 / 22,05 / 44,1 / 64 / 88,2 / 96 / 176 kHz je 12 s: zufällige Sprünge von Drehzahl (auch hz = 0, 1e9, negativ, vs bis 1e6, mit und ohne „now“), Kopfstellungen (Grenzen, außerhalb, „now“), WOBBLE, clear(), erneutes setup(), Eingang bis ±5e5: keine Meldung, 0 nicht endliche Werte von 24,7 Mio. Dasselbe über Core (setSpeed/setHeads/setWobble alle 32 Abtastwerte, 44,1 / 96 / 192 kHz, REPEAT mit allen Köpfen): keine Meldung, 0 nicht endliche Werte — [V-dyn stress](/home/claude/scratch/trommel/t_dyn.cpp), [V-core stress](/home/claude/scratch/trommel/t_core.cpp)
- In Ordnung (gelesen und im Stress bestätigt): FIR beim Schreiben über den Umlauf (`b[w − n]` / `b[w − n + N]`), `wobKernel` mit Umlauf nach beiden Seiten, `old = w − lround(trev·fs)` mit Umlauf — [Kern Z. 238, 242–244, 200–201](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung: Interpolation ist kubisch nach Hermite (Catmull-Rom, vier Stützstellen). Eigene Rechnung: in Halbstellung bei 96 kHz −0,03 dB bei 10 kHz, −0,5 dB bei 20 kHz (dort liegt die Trommel schon bei −50 dB) — [Kern Z. 260–261](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), Pegel aus [V-drum rates](/home/claude/scratch/trommel/t_drum.cpp)
- **T1, Fehler (bestätigt):** `mixFir()` setzt `tau1 = gap / v` für die augenblickliche Geschwindigkeit, `read()` liest bei `hm·tau1·fs`. Die Spur ist nach Zeit abgelegt, nicht nach Ort. Auf der Trommel gilt ∫ v dt = L von der Aufnahme bis zum Kopf; die gehörte Tonhöhe ist v(jetzt)/v(Aufnahme) und liegt bei Varispeed 0,25 … 2 immer zwischen 1/8 und 8. Das Modell liefert 1 − dD/dt mit D = L/v(t) — [Kern Z. 220, 253, 256](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- T1, Messwerte (Drum 96 kHz, Leserate des Modells gegen die aus ∫ v dt gerechnete Trommel, dazu ein 100-Hz-Ton am Kopf) — [V-dyn glide](/home/claude/scratch/trommel/t_dyn.cpp):
  - Varispeed 0,25 → 2, Kopf 4 (298 ms): Modell bis **21,8×**, Trommel bis 5,1×; der 100-Hz-Ton läuft bis 2137 Hz.
  - Varispeed 0,25 → 2, HEAD 770 ms: Modell bis **54,9×**, Trommel bis 6,7×; Ton bis 5445 Hz.
  - Varispeed 2 → 0,25, HEAD 770 ms: Modell bis **−0,92×**, liest 1,37 s lang rückwärts; Trommel mindestens 0,21×. Eingeschwungen nach 3,99 s (Modell) gegen 6,25 s (Trommel).
  - Varispeed 1 → 0,5, HEAD 770 ms: Modell bis 0,04× (steht fast), Trommel 0,53×.
  - Varispeed 2 → 0,25, Kopf 4: Modell 0,26×, Trommel 0,49×.
  - Kleine Wechsel: 1 → 1,2 (50 → 60 Hz), Kopf 4: Modell 1,15×, Trommel 1,10×; 0,9 → 1, Kopf 2: 1,05× gegen 1,037×.
- T1, eigene Rechnung dazu: mit v(t) = 0,25 + 1,75·e^(−t/0,4) ist dD/dt = 0,77 s · 4,375 · e/(0,25 + 1,75e)², größter Wert 1,925 bei e = 1/7, also Leserate −0,925 (passt zur Messung −0,92). Für den Originalkopf 4 bleibt dD/dt ≤ 0,744, daher dort kein Rückwärtslauf — [Kern Z. 211 (aV), 220](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- T1, Vorschlag: Ort der Spur mitführen. Je geschriebenem Abtastwert die Geschwindigkeit (oder den aufsummierten Weg X = Σ v/fs) ablegen; je Kopf einen gebrochenen Lesezeiger führen, der je Abtastwert um v(jetzt)/v(an der Lesestelle) weiterläuft (gleichwertig: X(jetzt) − X(Lesestelle) = hm·gap lösen). Kopfverschiebung (hm) und Leiern als Zusatz auf den Zeiger. Das FIR beim Schreiben passt dazu bereits (die Wellenlänge liegt mit der Aufnahme fest); die Kopfspannung wäre streng noch mit der Leserate zu multiplizieren. `wisenttest heads` und `time` blieben unverändert gültig (ruhende Drehzahl).
- T8, Auffälligkeit (bestätigt): Kopfstellung gleitet exponentiell mit 0,15 s: Leserate 20 → 770 ms bei Varispeed 1: −4,0 … 1; zurück 1 … 6,0; bei Varispeed 0,25: **−19 … 1** bzw. 1 … **21**; 149 → 500 ms: −1,34. „Tonhöhe gleitet mit“ ist dokumentiert und für einen wirklich verschobenen Kopf physikalisch sinnvoll (Rückwärtslauf eingeschlossen) — [V-dyn headglide](/home/claude/scratch/trommel/t_dyn.cpp), [Kern Z. 181, 254](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- „now“ (Drehzahl und Kopfstellung ohne Gleiten) springt hart; das wird nur beim Einrichten benutzt (`pl_activate`, `ws_init`, `plotSet`), im Lauf rufen Plugin und Seite immer ohne „now“ — [Plugin Z. 135, 146](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp), [wisent_wasm.cpp Z. 24, 29, 35](/home/claude/colonade/tonestack/engine/wasm/wisent_wasm.cpp)
- T10, Auffälligkeit (vermutet): `int di = (int)d` und `at()` fangen nur q < 0 ab. Ein negatives oder nicht endliches d (hm ≤ 0 oder NaN direkt in Drum gesetzt) gäbe q ≥ N bzw. undefiniertes Verhalten. Über Core nicht erreichbar (`headMult` begrenzt auf 20 … 770 ms und ersetzt NaN; `speed` begrenzt auf vMin … vMax, auch für hz = 0/NaN). Vorschlag: in `read()` d auf [1, N − 4] begrenzen — [Kern Z. 258–259, 295, 216](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)

### Inferences
- T1 ist hörbar, sobald VARISPEED oder die Netzfrequenz im Lauf deutlich verstellt wird (ein beliebter Effekt): Die Tonhöhe schießt weit über das hinaus, was die Trommel kann, und beim Abbremsen mit weit gestellten Köpfen läuft das Echo rückwärts. Für kleine Änderungen ist die Näherung brauchbar (15 % gegen 10 % beim Wechsel 50 → 60 Hz).
- T1/T8, gefolgert, nicht gemessen: Bei Leseraten über etwa 2,4 (48 kHz Nyquist der Trommelrate gegen 20 kHz Nutzband) überspringt die Hermite-Interpolation Abtastwerte ohne Bandbegrenzung; alles, was mit der Leserate über 48 kHz geschoben wird, faltet zurück ins Hörbare (bei Rate 21 ab 2,3 kHz). Mit der Korrektur von T1 sinkt die größte Rate beim Drehzahlwechsel auf 8.
- Die vorhandene Prüfung „größter Schritt“ in `wisenttest heads` erkennt weder Rückwärtslauf noch Aliasing.

### Gaps
- Das Aliasing beim schnellen Gleiten habe ich nicht als Spektrum gemessen.
- Wie schnell der Motor des Umbaus (Varispeed) wirklich nachläuft, ist nicht belegt; die 0,4 s sind Modellannahme und nicht Gegenstand von T1.

## Frage 3: Wiedergabe-FIR (Entwurf, Genauigkeit über das Geschwindigkeitsraster, Mischen, Verlustformeln)

### Takeaway
Entwurf, Phase, Normierung und die Verlustformeln sind richtig; die Angabe „50 Hz −0,7 dB, ab 300 Hz unter 0,15 dB“ stimmt bei 50 und 60 Hz für beide Trommelraten. Bei langsamer Trommel (Varispeed unter etwa 0,9) reicht die feste Länge ±1,2 ms nicht mehr: bis −3,5 dB bei 50 Hz (T3).

### Cited Findings
- In Ordnung (bestätigt): bei v50, 96 kHz: 50 Hz −0,70 dB, 100 Hz −0,54 dB, 300 Hz −0,12 dB, 1 … 20 kHz 0,00 dB; 60 Hz: −0,58 / −0,45 / −0,10 dB; bei 88,2 kHz dasselbe auf 0,01 dB. Phase genau +90°, Koeffizienten exakt antisymmetrisch, Summe −1,3e-12. Ziel bei 1 kHz für 60 Hz +0,62 dB (Doku: +0,6 dB) — [V-drum fir](/home/claude/scratch/trommel/t_drum.cpp), [Plan Z. 88–89](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- **T3, Auffälligkeit (bestätigt):** Abweichung vom Ziel an Rasterpunkten und bei den Varispeed-Werten (96 kHz; 88,2 kHz gleich auf 0,02 dB) — [V-drum fir](/home/claude/scratch/trommel/t_drum.cpp):

  | v/v50 | 30 Hz | 50 Hz | 100 Hz | 200 Hz | 300 Hz | 500 Hz |
  |---|---|---|---|---|---|---|
  | 0,25 | −3,49 | −3,21 | −2,57 | −1,49 | −0,66 | +0,26 |
  | 0,50 | −1,61 | −1,48 | −1,16 | −0,65 | −0,28 | +0,09 |
  | 0,75 | −1,04 | −0,95 | −0,74 | −0,41 | −0,17 | +0,05 |
  | 1,00 | −0,77 | −0,70 | −0,54 | −0,30 | −0,12 | +0,04 |
  | 2,40 | −0,31 | −0,28 | −0,22 | −0,11 | −0,05 | +0,02 |

  Die Grenze „ab 300 Hz unter 0,15 dB“ wird unterhalb von v/v50 ≈ 0,87 überschritten.
- T3, Ursache (eigene Rechnung): Die Stoßantwort von j·2πf·e^(−2π·τ·|f|) ist die Ableitung eines Poisson-Kerns der Breite τ = d/v und fällt nur mit 1/t³. Bei v50 ist τ = 68 µs (Fenster ±17 τ), bei Varispeed 0,25 ist τ = 271 µs (Fenster nur ±4 τ); der abgeschnittene Rest fehlt als Steilheit bei tiefen Frequenzen — [Kern Z. 178, 224–229](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- T3, Vorschlag: entweder die Fensterlänge mit v50/v wachsen lassen (bei 0,25 etwa 4,8 ms, viermal so viele Abgriffe nur bei langsamer Trommel), oder billiger: nach dem Fenstern die Steilheit bei f → 0 (−Σ n·h[n]) mit dem Sollwert vergleichen und den Fehlbetrag auf die beiden Abgriffe M ± 1 legen (zentrale Differenz). Die Angabe in SCHALTPLAN Z. 88 um „bei 50/60 Hz“ ergänzen und `wisenttest` (Abschnitt Wiedergabe-FIR, Z. 89–94) auf Varispeed 0,25 und 0,5 erweitern; der Test prüft bisher nur 50 und 60 Hz — [Test Z. 89–94](/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp), [Plan Z. 88](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- In Ordnung (bestätigt): Mischen zwischen Rasterpunkten ist stetig (|H(5 kHz)| knapp unter / auf / knapp über vier Rasterpunkten gleich bis zur 9. Stelle), also keine Pegelsprünge und keine Knackser beim Gleiten. Fehler der linearen Mischung in der Mitte zwischen zwei Punkten: unter 0,16 dB bis 3 kHz; +0,3 … +0,95 dB nur dort, wo das Ziel schon 30 … 70 dB unter 1 kHz liegt (z. B. v/v50 0,955: 20 kHz +0,65 dB) — [V-dyn fircont](/home/claude/scratch/trommel/t_dyn.cpp), [V-drum fir](/home/claude/scratch/trommel/t_drum.cpp), [Kern Z. 218–219](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (Rechnung): Abstandsverlust nach Wallace: 20·lg e^(−2π·d/λ) = −54,58 dB · d/λ, also gleichbedeutend mit „54,6 dB je Wellenlänge Abstand“; Spaltverlust sin(π·g/λ)/(π·g/λ) mit u = π·g·f/v. Zahlen bei v50: 1 kHz λ = 457 µm, Abstand −3,70 dB, Spalt 5 µm −0,002 dB; 10 kHz λ = 45,7 µm, Abstand −37,0 dB, Spalt −0,17 dB. Erste Nullstelle des Spalts bei v/g = 91 kHz (bei Varispeed 0,25: 22,9 kHz, dort liegt der Abstandsverlust schon weit über 100 dB) — [Kern Z. 226](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung: Spaltwerte 5 µm (Wiedergabe) und 10 µm (Aufnahme), Draht 0,1 mm, etwa 100 Windungen, Köpfe 600–700 Ω / 400–500 Ω stehen so bei Effectrode — [Effectrode](https://www.effectrode.com/binson-echorec/binson-echorec-memory-system/), [Kern Z. 3–5, 174](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (Überlegung): Die Normierung aller Rasterpunkte mit dem Faktor von 50 Hz ist physikalisch richtig: die Kopfspannung ist dΦ/dt = j·2πf·Φ, der Verlust hängt an f/v; bei gleicher Frequenz und schnellerer Trommel bleibt der Faktor 2πf, nur der Verlust sinkt — [Kern Z. 213, 223, 230–232](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (bestätigt): Trommel gesamt (Tiefpass × FIR) bei 88,2 gegen 96 kHz Trommelrate: höchstens 0,11 dB Unterschied bis 20 kHz bei 1×, 1,2× und 2,4×; bei 0,25× größere Unterschiede erst unter −78 dB — [V-drum rates](/home/claude/scratch/trommel/t_drum.cpp)

### Inferences
- Der Spaltverlust spielt bei keiner Einstellung eine hörbare Rolle; der Klang der Höhen hängt allein am abgeglichenen Abstand d = 31 µm (dokumentiert als Abgleich, kein Messwert).
- T3 macht das Echo bei langsamer Trommel im Bass um 1 … 3 dB dünner, als das eigene Zielmodell vorsieht. Das ist kein Absturz- oder Stabilitätsproblem, aber eine nicht dokumentierte Abweichung.

### Gaps
- Der wirksame Spalt eines Kopfes ist in der Literatur etwas größer als der mechanische (Größenordnung 10–15 %); ich habe dafür keine Quelle abgerufen. Für das Ergebnis ist es ohne Belang (siehe oben).

## Frage 4: Aufnahme (Sättigung, Aufnahme-Tiefpass, Abhängigkeit von Drehzahl und Abtastrate, Aliasing)

### Takeaway
In Ordnung: Tiefpass und Sättigung skalieren richtig mit der Drehzahl und klingen bei 88,2 und 96 kHz Trommelrate gleich; Aliasing aus der tanh-Sättigung ist nur bei stark übersteuerten hohen Tönen messbar.

### Cited Findings
- In Ordnung: Einpol mit `aLp = 1 − exp(−2π·fRec·(v/v50)/fs)`, Grenzfrequenz 12 kHz · v/v50 (Selbstlöschung hängt an der Wellenlänge), danach `isat·tanh(lp/isat)`; isat hängt nicht an der Drehzahl. Beides ist als Annahme dokumentiert — [Kern Z. 220, 237](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [Plan Z. 86](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- In Ordnung (bestätigt): digitaler Einpol gegen den analogen bei 96 kHz: +0,15 dB bei 10 kHz, +0,6 dB bei 20 kHz; `Core::drumH` rechnet mit dem digitalen Gang, Anzeige und Klang stimmen also überein — [V-drum rates](/home/claude/scratch/trommel/t_drum.cpp), [Kern Z. 343](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (bestätigt): k3 der Kopfspannung bei 1 kHz: −40,6 dB (0,3·isat), −21,4 dB (1·isat), −10,5 dB (3·isat), bei 88,2 und 96 kHz gleich auf 0,1 dB; bei 2,4-facher Drehzahl −36,2 / −17,1 / −6,1 dB (weniger Höhenverlust, die dritte Harmonische kommt stärker durch) — [V-drum sat](/home/claude/scratch/trommel/t_drum.cpp)
- In Ordnung (bestätigt): gefaltete Anteile (Harmonische über fs/2, zurück ins Band bis 20 kHz) der Trommel allein: bei 1, 2,9 und 5 kHz unter −70 dB gegen den Grundton, auch bei 3·isat; nur bei 9 kHz und 3·isat −44 dB (96 kHz, 11. Harmonische auf 3,0 kHz) bzw. −41 dB (88,2 kHz). Das passt zur dokumentierten Messung des ganzen Geräts (−30 … −40 dB nur bei starker Übersteuerung) — [V-drum sat](/home/claude/scratch/trommel/t_drum.cpp), [Plan Z. 135](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- In Ordnung (Rechnung): Rauschen `hiss = 4e-5·isat`, gleichverteilt ±0,5: Effektivwert 4e-5/√12 = 1,15e-5 = −98,7 dB re Sättigung (Doku: −99 dB) — [Kern Z. 239, 320](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [Plan Z. 87](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- In Ordnung (gelesen): `drum.kh` wird in `Core::init` aus Formeln für 50 Hz/1 kHz bestimmt (nicht aus dem augenblicklichen Zustand der Trommel), bleibt also gleich, wenn mit 60 Hz oder Varispeed eingerichtet wird — [Kern Z. 318–320](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)

### Inferences
- Das Rauschen ist je Abtastwert weiß; seine Dichte hängt damit leicht an der Trommelrate (88,2 gegen 96 kHz: 0,4 dB) und nicht an der Drehzahl. Das ist Teil der dokumentierten Annahme („weiß, vor der Ableitung“) und unhörbar.
- Der Tiefpass verzögert als Einpol um 13 … 59 µs (Frage 1); eine echte Selbstlöschung hätte keine Laufzeit. Ohne Belang.

### Gaps
- Ob 12 kHz und der Einsatz der Sättigung bei 3 V der Wirklichkeit entsprechen, ist nicht prüfbar (als „angenommen“ dokumentiert; kein Messwert in den Quellen).

## Frage 5: Löschrest

### Takeaway
In Ordnung: −49,9 dB genau eine Umdrehung später, bei jeder Drehzahl; die zweite Runde liegt bei −99,8 dB.

### Cited Findings
- In Ordnung (bestätigt): Tonimpuls 1 kHz, Kopf 1: Rest nach trev mit −49,90 dB, Zeitabweichung höchstens ±5 µs (Rundung `lround(trev·fs)`), zweiter Rest nach 2·trev mit −99,79 dB; geprüft bei 50 und 60 Hz, Varispeed 0,25 / 1 / 2 (trev 3,2823 / 0,8206 / 0,4103 s bzw. 2,7352 / 0,6838 / 0,3419 s) — [V-drum erase](/home/claude/scratch/trommel/t_drum.cpp), [Kern Z. 174, 238](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (Überlegung): Der Rest wird beim Schreiben auf die neue Magnetisierung gelegt und kommt daher an Kopf k zur Zeit trev + τ_k; das entspricht dem Weg Aufnahmekopf → Köpfe → Löschmagnet → Aufnahmekopf. Der Rest des Rests (0,0032²) entsteht von selbst richtig — [Kern Z. 238](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- Abhängig von T5: Mit 71 U/min läge der Rest bei 0,845 s statt 0,8206 s — [Effectrode](https://www.effectrode.com/binson-echorec/binson-echorec-memory-system/)
- Randbemerkung (bestätigt): Der Rest wird aus `buf` (Magnetisierung) genommen, der Zusatzverlust des Taumelns wirkt nur auf `fbuf`; nach dem Abschalten von WOBBLE endet jede Abweichung 0,296 s später (Kopf 4), der Löschrest trägt kein Taumeln weiter — [V-dyn bit](/home/claude/scratch/trommel/t_dyn.cpp)

### Inferences
- Während die Drehzahl gleitet, zeigt `old` auf die Stelle „eine Umdrehung bei der jetzigen Drehzahl“ und nicht auf die wirklich eine Umdrehung alte Stelle (gleiche Ursache wie T1). Bei −50 dB ohne hörbare Folge; mit der Korrektur von T1 (Ort der Spur) wäre es von selbst richtig.

### Gaps
- Der Pegel −50 dB ist Annahme (dokumentiert); Effectrode nennt Alnico-Dauermagnete, aber keinen Restpegel.

## Frage 6: WOBBLE (Abstand, Leiern, Bindung an die Umdrehung, „bitgleich“, Tonhöhe je Kopf)

### Takeaway
Die Rechnung des Taumelns stimmt (Tiefe, Bindung an Umdrehung und Varispeed, Tonhöhe je Kopf nach 2s·sin(π·τ/trev), WOBBLE 0 bitgleich). Zwei echte Mängel: WOBBLE springt ungeglättet und knackt (T2), und der Grund-Gleichlauf (wowA) ist mit anderem Vorzeichen und anderer Form gerechnet als das Leiern (T4). Dazu ein kleiner Normierungsfehler des Kerns (T6).

### Cited Findings
- In Ordnung (bestätigt): Die Phase `ph` läuft je Abtastwert um 1/(trev·fs), also mit der tatsächlichen Umdrehung einschließlich 60 Hz, Varispeed und Gleiten; Abstand (`dbuf` aus `ph` beim Schreiben) und Leiern hängen an derselben Phase — [Kern Z. 245, 255, 257](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (bestätigt): Schwankung des Echos über eine Umdrehung bei WOBBLE 10 gegen 2π·2·Δd·f/v: bei 1×: 200 Hz 1,36 dB (Soll 1,43), 1 kHz 7,19 (7,17), 3 kHz 21,54 (21,50); bei 0,5×: 2,93 (2,87) / 14,33 (14,33) / 42,91 (42,99); bei 0,25×: 5,98 (5,73) / 28,67 (28,66); bei 2×: 0,59 (0,72) / 3,52 (3,58) / 10,75 (10,75) — [V-dyn wobdepth](/home/claude/scratch/trommel/t_dyn.cpp)
- In Ordnung (bestätigt): „wob = 0: bitgleich“: Gegen einen eigenen Nachbau von write/read ohne Taumeln, Leiern und Kopfstellungen (aus dem Code herausgelöst) bei 88,2 und 96 kHz, mit Rauschen, Wechsel 50 → 60 Hz, Varispeed 0,3 und clear(): 0 abweichende Werte von 2,1 bzw. 2,3 Mio. Die Zweige sind bei wob = 0, wobS = 0, hm = 1/2/3/4 also wirkungslos — [V-dyn bit](/home/claude/scratch/trommel/t_dyn.cpp), [Kern Z. 245–249, 256–257](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (eigene Herleitung): Mit v(t) = v·(1 + s·sin 2πφ) folgt aus x(t) − x(t − D) = v·τ in erster Ordnung D = τ − s·trev/(2π)·(cos 2π(φ − τ/trev) − cos 2πφ), wie im Code; Tonhöhe ±2s·sin(π·τ/trev): bei 50 Hz Kopf 1 ±0,56 %, Kopf 2 ±1,08 %, Kopf 4 ±1,82 % (Doku: 0,6 / 1,1 / 1,8 %). Gemessen bei WOBBLE 10: ±0,534 / ±1,030 / ±1,770 % (die Differenz ist der gegenläufige Gleichlauf, T4) — [Kern Z. 184, 257](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [V-dyn wowhead](/home/claude/scratch/trommel/t_dyn.cpp), [Plan Z. 119](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- **T2, Fehler klein (bestätigt):** `Core::setWobble` schreibt `drum.wob` und `drum.wobS` unmittelbar; das Plugin ruft es in `follow()` mit dem rohen Parameterwert (Drehzahl und Kopfstellungen gleiten dagegen in Drum). `wobS` geht direkt in die Verzögerung ein: ein Sprung um Δs verschiebt sie um bis zu Δs·trev/π·sin(π·τ/trev), bei 0 → 10 an Kopf 4 um 0,01 · 0,261 s · 0,909 = **2,4 ms** — [Kern Z. 291, 257](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [Plugin Z. 145–146](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp)
- T2, Messwerte (Drum 96 kHz, 440-Hz-Ton, größter Schritt zwischen zwei Abtastwerten nach dem Sprung gegen vorher; normal sind 2,9 % der Amplitude) — [V-dyn wobstep](/home/claude/scratch/trommel/t_dyn.cpp):
  - WOBBLE 0 → 1 (von 10): Schritt 5,4- bis 13,5-fach (Kopf 4: 25 % der Amplitude).
  - WOBBLE 5 → 6: 5- bis 15-fach (Kopf 4: 43 %).
  - WOBBLE 0 → 10: bis 63-fach (Kopf 4: 146 %); 5 → 10: bis 61-fach.
  - Davon aus dem Abstand allein (wob): 0 → 10 nur 2,3- bis 3,6-fach; der Knackser kommt fast ganz vom Leiern.
  - Kleine Schritte (0 → 0,1; 5 → 5,1): kein erhöhter Schritt messbar.
- T2, Vorschlag: Zielwerte einführen und in `read()` gleiten lassen wie hm (`wobS += aH·(wobST − wobS)`, ebenso wob), oder im Plugin/WASM den Parameter vor `setWobble` glätten. Der Sollzustand „WOBBLE 0 bitgleich“ bleibt erhalten, wenn das Gleiten bei erreichtem Ziel abschaltet (wie bei hm).
- **T4, Auffälligkeit (bestätigt):** Der Gleichlauf ist als `d = hm·tau1·(1 + wow)` mit wow = wowA·sin 2πφ gerechnet, das Leiern (richtig hergeleitet) entspricht in erster Näherung τ·(1 − s·sin(2πφ − π·τ/trev)). Beide beschreiben eine Schwankung der Bahngeschwindigkeit einmal je Umdrehung, haben aber entgegengesetztes Vorzeichen und heben sich teilweise auf — [Kern Z. 255–257](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- T4, Messwerte Tonhöhenschwankung (1 kHz, 96 kHz, 50 Hz) — [V-dyn wowhead](/home/claude/scratch/trommel/t_dyn.cpp):

  | WOBBLE (von 10) | Kopf 74 ms | Kopf 149 ms | Kopf 298 ms | Kopf bei 770 ms |
  |---|---|---|---|---|
  | 0 | ±0,028 % | ±0,057 % | ±0,114 % | ±0,295 % |
  | 0,25 | ±0,016 % | ±0,037 % | ±0,103 % | ±0,304 % |
  | 0,5 | ±0,008 % | ±0,031 % | ±0,112 % | ±0,313 % |
  | 1 | ±0,030 % | ±0,067 % | ±0,169 % | ±0,332 % |
  | 10 | ±0,534 % | ±1,030 % | ±1,770 % | ±0,676 % |

  Leichtes Aufdrehen von WOBBLE verringert die Schwankung an Kopf 1 und 2 zunächst (nicht monoton). Die Formel des Codes sagt dieselben Werte voraus (im Versuch mitgerechnet).
- T4, zweiter Teil: Der Gleichlauf wächst linear mit der Kopfzeit (2π·wowA·τ/trev). Eine Geschwindigkeitsschwankung einmal je Umdrehung ergibt aber 2·wowA·sin(π·τ/trev) und verschwindet, wenn der Kopf fast eine volle Umdrehung entfernt ist: bei 770 ms ±0,019 % statt der gerechneten ±0,295 % (15-fach); bei den Originalköpfen 0,028 / 0,054 / 0,091 % statt 0,028 / 0,057 / 0,114 %. Bei WOBBLE 10 und Kopf bei 770 ms: ±0,676 % statt ±0,385 % — [V-dyn wowhead](/home/claude/scratch/trommel/t_dyn.cpp)
- T4, Vorschlag: den Gleichlauf in dieselbe Formel legen: s = wowA + wobS in Z. 257, den Faktor (1 + wow) in Z. 256 streichen. Das ändert die Originalköpfe bei WOBBLE 0 um höchstens 0,02 Prozentpunkte, hebt aber die Bitgleichheit zu 1.3 bei WOBBLE 0 auf.
- **T6, Auffälligkeit (bestätigt):** Der Kern `(atan((j + 0,5)/t) − atan((j − 0,5)/t))/π` wird bei ±20 Breiten bzw. bei KW = 4 ms abgeschnitten und nicht auf Summe 1 normiert. Gewinn bei 0 Hz statt 0 dB: −0,28 dB für alle Breiten mit Länge 20·t (bei 1×, 2×, 2,4×), −0,37 dB bei 0,5×, **−0,75 dB bei 0,25×** (Breite 50 Abtastwerte, 4 ms sind nur 7,6 Breiten). Bei 50 … 300 Hz Abweichung bis 0,3 dB; ab 1 kHz höchstens 0,05 dB — [V-dyn wobkern](/home/claude/scratch/trommel/t_dyn.cpp), [Kern Z. 197–199](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- T6/T9: SCHALTPLAN Z. 115 nennt „höchstens 0,12 dB“, der Kommentar im Kern Z. 192 „höchstens 0,3 dB“; `wisenttest wob` prüft nur Breiten bis 40 und Frequenzen ab 500 Hz (dort stimmt 0,12 dB, selbst nachgemessen). Vorschlag: jede Tabellenzeile durch ihre Summe k[0] + 2·Σk[j] teilen; dann ist der Gang bei 0 Hz genau 1, und an der Schwelle `ts ≥ WT0` entfällt auch der kleine Pegelsprung (−0,07 dB) — [Plan Z. 115](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md), [Kern Z. 192, 248](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [Test Z. 106–110](/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp)
- In Ordnung (Rechnung): Poisson-Kern der Breite 2·Δd/v ↔ e^(−2π·(2Δd/v)·|f|), also der Wallace-Verlust für die doppelte Strecke (Aufnahme und Wiedergabe); `ts = 2·dbuf·fs/v`. Größte Breite über Core: 50,4 Abtastwerte (96 kHz, 0,25×) < WT1 = 60 — [Kern Z. 190–191, 247](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)

### Inferences
- T2 trifft Presetwechsel, Zurücksetzen des Reglers, gestufte Automation und grobe Mausbewegung; eine feine Automationsrampe (0 → 10 in 1 s, Schritt je 32 Abtastwerte etwa 0,007) bleibt nach den Messwerten unauffällig.
- T4 ist bei den Originalköpfen unhörbar (unter 0,1 %); mit weit gestellten Köpfen (HEAD-Regler) erreicht der „unhörbare“ Gleichlauf ±0,3 % (etwa 5 Cent) und ist damit rund 15-mal größer, als die eigene Begründung (Exzentrizität einmal je Umdrehung) hergibt.
- T6 bewirkt bei vollem WOBBLE eine zusätzliche Lautstärkeschwankung von 0,3 dB (bei Varispeed 0,25: 0,75 dB) auch im Bass, wo der Zusatzverlust fast null sein müsste.

### Gaps
- Die Größen 30 µm und ±1 % sind Modellwahl (dokumentiert, „nicht am Gerät“); nicht prüfbar.
- Ob die Bedienoberfläche den WOBBLE-Knopf in feinen Schritten liefert, habe ich nicht untersucht (`wisentgui.hpp` nur gestreift); T2 ist am Kern gemessen, nicht am fertigen Plugin.

## Frage 7: Kopfstellungen HEAD 1–4

### Takeaway
In Ordnung: Grenzen, Umrechnung und Zusammenspiel mit Varispeed/60 Hz stimmen; Köpfe dürfen sich kreuzen (unabhängige Lesestellen, keine Wechselwirkung). Auffällig sind nur das sehr schnelle Gleiten (T8, siehe Frage 2) und die von T5 abhängige Begründung der Obergrenze.

### Cited Findings
- In Ordnung (bestätigt): HEAD_MIN 20 ms ↔ hm 0,2688 ↔ 9,1 mm; HEAD_MAX 770 ms ↔ hm 10,3497 ↔ 351,9 mm von 375 mm Umfang (Rest 23,1 mm für Löschmagnet und Aufnahmekopf). hm ist ein Ort (Vielfaches von 34 mm) und bleibt bei 60 Hz und Varispeed gleich; nur die Zeit skaliert — [Kern Z. 294–297](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [V-drum const](/home/claude/scratch/trommel/t_drum.cpp)
- In Ordnung (bestätigt, vorhandener Test): Köpfe bei 50 / 400 / 600 / 770 ms: gemessen 50,5 / 400,5 / 600,3 / 770,9 ms; mit Varispeed 0,75: 67,2 / 533,8 / 800,4 / 1027,7 ms; Originalstellung bitgleich zu ohne Aufruf — Lauf von [Test heads, Z. 42–57](/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp)
- In Ordnung (gelesen, im Stress bestätigt): `headMult` begrenzt, ersetzt NaN/Inf durch das Original und rastet auf ganze Vielfache ein; gekreuzte oder gleich gestellte Köpfe und Werte außerhalb −100 … 900 ms liefen im Stress ohne Meldung — [Kern Z. 295–297](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [V-dyn stress](/home/claude/scratch/trommel/t_dyn.cpp)
- In Ordnung (bestätigt): hm erreicht das Ziel genau (Abbruch bei 1e-9), eingeschwungen auf ±1 ms nach 0,03 … 1,2 s — [V-dyn headglide](/home/claude/scratch/trommel/t_dyn.cpp), [Kern Z. 254](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- T9, Auffälligkeit (Doku): Der Kopfkommentar Z. 6 („mindestens 62 ms lang“), Z. 193 („die Köpfe lesen weit dahinter“) und SCHALTPLAN Z. 115 („62 ms und mehr dahinter“) stammen aus der Zeit vor HEAD. Tatsächlich kleinste Lesetiefe über Core: 20 ms / 2,4 = 8,3 ms, minus FIR 1,2 ms = 7,0 ms gegen 4 ms Taumel-Fenster (Reserve 3 ms). Kein Fehler, aber keine Sicherung: Würde HEAD_MIN unter etwa 12,5 ms gesenkt, läsen die Köpfe bei 60 Hz × 2 Stellen, die das Taumeln noch nicht bearbeitet hat. Vorschlag: Kommentare berichtigen und ein `static_assert`/Prüfung in `wisenttest` auf HEAD_MIN/2,4 − TW > 4 ms — [Kern Z. 6, 193, 197](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [Plan Z. 115](/home/claude/colonade/tonestack/docs/wisent/SCHALTPLAN.md)
- In Ordnung (gelesen): `HEAD_MS0 = 1000·34e-3/0.457` wiederholt die Zahlen aus Drum (gleicher Wert; bei einer Änderung nach T5 an drei Stellen nachzuziehen: Kern Z. 173/186, Z. 294, `web/tonestack/wisent-echoreck/index.html` Z. 445) — [Kern Z. 294](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)

### Inferences
- Die Anzeige (`patternT`, `ws_head_s`) rechnet mit den Zielwerten hmT und vT und zeigt damit den eingeschwungenen Zustand; das ist stimmig.

### Gaps
- Wie breit Köpfe und Löschmagnet wirklich sind (ob 23 mm bzw. nach T5 33 mm Rest reichen und wie nah zwei Köpfe einander kommen können), ist nicht belegt; die Grenzen sind Modellwahl.

## Frage 8: Zahlenhygiene (Denormale, Drift, Zurücksetzen)

### Takeaway
In Ordnung: im Gerät keine Denormalen (Drahtrauschen ist immer an, das Plugin schützt zusätzlich), keine messbare Drift der Phase über Stunden, Zurücksetzen vollständig genug.

### Cited Findings
- In Ordnung (bestätigt): Drum allein mit hiss = 0 (Vorgabe der Struktur, so nur in Tests benutzt): nach einem Tonimpuls in 30 s Stille 15 595 Abtastwerte mit denormalen Werten in buf/fbuf/lp (bis 13,2 s, weil der Löschrest je Umdrehung um 50 dB fällt). Mit hiss > 0 wie nach `Core::init` (4e-5·isat): nur 46 Abtastwerte (der Tiefpass direkt nach exakt null Eingang) — [V-drum denorm](/home/claude/scratch/trommel/t_drum.cpp), [Kern Z. 174, 239, 320](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (gelesen): Das Plugin setzt einen `DenormGuard` um `process` und leert die Trommel beim Einschlafen nach trev + 2 s Stille sowie bei activate/start/reset — [Plugin Z. 155, 169, 173](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp)
- In Ordnung (bestätigt): Phasenakkumulator `ph` (double) nach 10 Stunden bei 96 kHz (3,456e9 Schritte): 5,7e-8 Umdrehungen Abweichung (4,7e-8 s) — [V-dyn phase](/home/claude/scratch/trommel/t_dyn.cpp), [Kern Z. 255](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (gelesen): Gleiten von v und hm endet durch Abbruchschwellen (1e-7 m/s, 1e-9) genau auf dem Ziel, danach wird `mixFir()` nicht mehr je Abtastwert gerechnet — [Kern Z. 253–254](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)
- In Ordnung (gelesen): `setup()` legt alle Puffer neu an und setzt w, lp, ph; `clear()` leert buf, fbuf, rbuf, dbuf, wobLeft, lp. Nicht zurückgesetzt werden `rng` (Rauschen nach erneutem Einrichten nicht wiederholbar), hm/hmT und wob/wobS (gewollt: Plugin setzt die Köpfe nach `init` mit „now“) — [Kern Z. 210–214, 234](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp), [Plugin Z. 135](/home/claude/colonade/tonestack/engine/clap/wisentplugin.cpp)
- In Ordnung (Überlegung): Spur als float (24 Bit Mantisse), Summen in double; das Rauschen des Drahts (−99 dB) liegt weit über der Quantisierung — [Kern Z. 176, 240–245](/home/claude/colonade/tonestack/engine/src/wisent_core.hpp)

### Inferences
- Die WebAssembly-Fassung hat keinen Denormalenschutz; wegen des ständig laufenden Rauschens ist das ohne Belang.

### Gaps
- Die Rechenzeit während des Gleitens (je Abtastwert `mixFir()` mit 233 Abgriffen, log und exp) habe ich nicht gemessen; aus dem Code sind es wenige hundert Rechenschritte je Abtastwert zusätzlich, also unkritisch.

## Ausdrücklich geprüft und richtig (Zusammenfassung)
- Einheiten und Konstanten (m, m/s, s, Abtastwerte), 18 ips, Umfang, 34/457, 60-Hz-Skalierung, Raster √1,2. — [V-drum const](/home/claude/scratch/trommel/t_drum.cpp)
- Echozeiten aller vier Köpfe bei 44,1 / 48 / 88,2 / 96 / 192 kHz, 50/60 Hz, Varispeed 0,25 … 2, einschließlich FIR- und Halbband-Ausgleich (Rest: ein Abtastwert der Trommelrate). — [V-drum delay](/home/claude/scratch/trommel/t_drum.cpp), [V-core delay](/home/claude/scratch/trommel/t_core.cpp)
- Ringpuffer: Länge, Umlauf, Lesen hinter Schreiben, keine Speicherfehler unter ASan/UBSan bei Grenzwerten, schneller Automation, Ratenwechsel, clear/setup. — [V-dyn stress](/home/claude/scratch/trommel/t_dyn.cpp), [V-core stress](/home/claude/scratch/trommel/t_core.cpp)
- FIR: Ziel, Phase +90°, Normierung, Angaben bei 50/60 Hz, Stetigkeit der Mischung; Verlustformeln nach Wallace und Spaltfunktion. — [V-drum fir](/home/claude/scratch/trommel/t_drum.cpp), [V-dyn fircont](/home/claude/scratch/trommel/t_dyn.cpp)
- Aufnahme-Tiefpass und Sättigung: Skalierung mit der Drehzahl, gleiche Werte bei 88,2 und 96 kHz, Aliasing gering. — [V-drum sat](/home/claude/scratch/trommel/t_drum.cpp), [V-drum rates](/home/claude/scratch/trommel/t_drum.cpp)
- Löschrest: Pegel und Zeit. — [V-drum erase](/home/claude/scratch/trommel/t_drum.cpp)
- WOBBLE: Tiefe des Abstandsverlusts, Bindung an Umdrehung und Varispeed, Formel und Tiefe des Leierns je Kopf, WOBBLE 0 bitgleich. — [V-dyn wobdepth, wowhead, bit](/home/claude/scratch/trommel/t_dyn.cpp)
- HEAD: Grenzen, Umrechnung, Kreuzen, Verhalten mit Varispeed/60 Hz. — [Test heads](/home/claude/colonade/tonestack/engine/tests/wisenttest.cpp), [V-drum const](/home/claude/scratch/trommel/t_drum.cpp)
- Denormale, Drift, Zurücksetzen. — [V-drum denorm](/home/claude/scratch/trommel/t_drum.cpp), [V-dyn phase](/home/claude/scratch/trommel/t_dyn.cpp)

Ausgangslauf der vorhandenen Tests (`wisenttest time heads wobpitch wob pattern lat`, 48 kHz): alle „fertig“, Werte wie in SCHALTPLAN.md Z. 127–132 angegeben (wobpitch ±1,03 %, wob 7,43 dB gegen 7,17 dB erwartet, FIR-Abweichungen wie dokumentiert).
