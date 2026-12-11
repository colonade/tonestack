# Wisent Echoreck – Web-Fassung und WebAssembly-Bindung (Fehlerprüfung)

Geprüft am Stand `333bf00` (einziger Commit im Checkout), nur lesend. Alle Versuche liegen in `/home/claude/scratch/web/`.
Pfadkürzel: `IDX` = `web/tonestack/wisent-echoreck/index.html`, `WL` = `…/wisent-worklet.js`, `RD` = `…/wisent-render.js`, `WASM` = `engine/wasm/wisent_wasm.cpp`, `TEST` = `engine/tests/wisentwasm.js`.
Einstufung: **Fehler** / **wahrscheinlich Fehler** / **Auffälligkeit** / **in Ordnung**; dazu jeweils **bestätigt** (nachgestellt oder statisch zweifelsfrei) oder **vermutet**.

Vorab zur Lage, weil die Aufgabenbeschreibung an drei Stellen nicht zum Code passt:
- Es gibt **keine eigene .wasm-Datei**; der Kern steckt als Base64 in `IDX:436` (`<script id="wasmcore">`, 318 605 Bytes, SHA-256 `5e91c707…4baee5`). Gebaut wird mit wasi-sdk (nicht emscripten), `engine/build.sh:111–112`; wasi-sdk ist hier nicht installiert, ein Neubau war nicht möglich.
- `wisent-render.js` ist kein reiner Offline-Renderer, sondern der **Rechen-Thread** (Worker): im Live-Betrieb rechnet er den Kern, der AudioWorklet reicht nur Blöcke durch (Ringpuffer mit Vorlauf); derselbe Worker rechnet auch den Download.
- Es gibt **keinen Live-Eingang** (kein `getUserMedia` in `web/`), nur den Dateiplayer. Und es gibt **keinen 12-Stufen-Schalter**: Die Seite hat drei verriegelte Betriebsart-Tasten (beschriftet ECHO / REPEAT / SWELL) und zwei Reihen à vier Kopftasten – wie das Plugin.

## Übersicht der Befunde

| Nr. | Einstufung | Kurz |
|---|---|---|
| B1 | Fehler, bestätigt | Ausklang/„hold“ wird nur aus dem 1-kHz-Echomuster bestimmt: schwingende Schleife wird oft nicht erkannt, Gerät wird nach wenigen Sekunden abgeschaltet, Download zu kurz |
| B2 | Fehler, bestätigt | Anzeige „Schleife“/„schwingt“ rechnet nur mit dem ersten Rückkopplungskopf; bei mehreren Köpfen falsch |
| B3 | Fehler, bestätigt | `ws_reset` wird nie aufgerufen; Aussage „Beim Start einer Wiedergabe ist die Trommel leer“ stimmt nicht |
| B4 | Fehler, bestätigt (Simulation) | „Pegel angleichen“ läuft bei schwingender Schleife in der Pause auf +40 dB; „Original“ danach 40 dB zu laut |
| B5 | Fehler im Test, bestätigt | `wisentwasm.js` setzt DRY 0,67 statt 0,87 und schlägt fehl; läuft in keiner Prüfkette |
| B6 | wahrscheinlich Fehler (Bedienbarkeit), gemessen | `ws_pattern_t` blockiert den Hauptthread je Reglerbewegung bis 0,3–0,7 s; Muster bricht an der Ereignisgrenze ab |
| B7 | Fehler in Texten, bestätigt | „−11 dB“ (README seit 1.8: −15 dB); „296 ms“ gegen 297,6; Schwingschwellen 8,9/7,6/3,1 gegen gemessen 9,1/7,7/3,3 |
| B8–B17 | Auffälligkeiten | siehe unten |

---

## 1. JS ↔ WASM-Schnittstelle

### Takeaway
Die Schnittstelle ist fehlerfrei: alle 16 Exporte stimmen in Namen, Stelligkeit, Reihenfolge und Einheiten mit den Aufrufen überein, und der eingebettete Kern verhält sich wie die aktuellen C++-Quellen (Abweichung ~1e-7 relativ). Fehlerhaft ist nur der zugehörige Test (B5), und `ws_reset` wird nirgends benutzt (B3).

### Cited Findings
- **In Ordnung, bestätigt – Exporte:** Das eingebettete Modul exportiert `memory, _initialize, ws_buffer, ws_target_buffer, ws_freq_buffer, ws_resp_buffer, ws_pattern_buffer, ws_init(1), ws_reset(0), ws_latency(0), ws_process(1), ws_eye(0), ws_tau1(0), ws_plot(3), ws_pattern(2), ws_pattern_t(3), ws_head_s(1)`; Importe nur `fd_close, fd_seek, fd_write` (JS liefert zusätzlich `proc_exit`, unschädlich). Deckt sich mit `WASM:22–47` und der Exportliste in `engine/build.sh:111–112`. — Versuch `node exports.js wisent-core.wasm`
- **In Ordnung, bestätigt – Aufrufe:** Benutzt werden `ws_target_buffer, ws_init, ws_buffer, ws_process, ws_eye, ws_reset` (`WL:10–17`), `ws_pattern_t, ws_pattern_buffer, ws_freq_buffer, ws_plot, ws_resp_buffer, ws_init` (`IDX:480, 485, 492–494, 508`). Nicht benutzt von der Seite: `ws_latency, ws_tau1, ws_pattern, ws_head_s` (nur im Test bzw. gar nicht). Kein Aufruf einer nicht vorhandenen Funktion.
- **In Ordnung, bestätigt – Zielwerte:** `targetOf` (`IDX:475`) schreibt genau die Belegung aus `WASM:7–9`: 0–4 Regler/10, 5 Betriebsart, 6–9 Wiedergabeköpfe (untere Reihe), 10–13 Rückkopplungsköpfe, 14 LEVEL in Volt (`mV/1000`), 15 OUTPUT dB, 16 Netz, 17 DRY/10, 18 Varispeed, 19 WOBBLE/10, 20–23 Kopfzeiten in ms. Identisch zu dem, was das Plugin an den Kern gibt (`engine/clap/wisentplugin.cpp:59–60, 135, 146`). Der Kern begrenzt jeden Wert selbst (`WASM:10–20`), NaN → Standard.
- **In Ordnung, bestätigt – Puffer und Speicher:** `bufW` hat 8192 Werte, `ws_process` begrenzt `n` (`WASM:28`); die Seite ruft mit 128 (live) bzw. ≤ 4096 (Download, `RD:16`, `IDX:935`) auf. Alle Typed-Array-Sichten werden bei jedem Aufruf neu auf `memory.buffer` gelegt (`WL:16–17`, `IDX:480, 485, 492–493`), ein Wachsen des Speichers kann also keine alte Sicht entwerten. Kein `malloc`/`free` über die Grenze, nichts freizugeben. `ws_plot` begrenzt `n ≤ 512` (Seite: 120), `ws_pattern_t` `N ≤ 32768` (Seite: 30000).
- **In Ordnung, bestätigt – Aktualität des eingebetteten Kerns:** (a) Gegen `wisenttest wav` aus den aktuellen Quellen: −93,5 dB (ohne WOBBLE) und −97,9 dB (WOBBLE 0,6), Latenz 3, Kopfabstand 74,40 ms. (b) `wisent_wasm.cpp` nativ übersetzt (g++) gegen das eingebettete Modul, zwei Einstellungen (Werk; und SWELL-Taste, 60 Hz, Varispeed 1,5×, verschobene Köpfe, WOBBLE), je `ws_plot`, `ws_pattern_t`, `ws_head_s`, Audiolauf bei 44,1/48/96 kHz: Werk-Diagramme zeichengleich auf 6 Stellen, sonst Abweichungen in der 6.–7. Stelle (Mathematik-Bibliothek). Damit entspricht der eingebettete Kern funktional dem Quellstand samt HEAD/WOBBLE/DRY 0,87. Byte-Gleichheit ließ sich ohne wasi-sdk nicht prüfen. — Versuche `native_ws.cpp`, `wasm_ws.js`
- **B5 – Fehler im Test, bestätigt:** `TEST:11` setzt `t[17] = 0.67` (DRY vor Plugin 1.8), während `wisenttest wav` mit dem Kern-Standard 0,87 rechnet (`engine/src/wisent_core.hpp:62`). Ergebnis des unveränderten Tests: `WebAssembly gegen C++: -8.8 dB … trocken -4.0/-3.8/-4.0 … FEHLER: 2` (Exit 1). Mit `0.87` an derselben Stelle: `-93.5 dB … alle Prüfungen bestanden`. Der Test wird weder in `engine/verify.sh` noch in `.github/workflows/` aufgerufen (`verify.sh:14`: „kein Klangvergleich für diesen Kern“), deshalb fiel das nicht auf. Vorschlag: `t[17] = 0.87` (oder `NaN` = Kern-Standard) und den Test in die CI aufnehmen. Der Kommentar `TEST:20` („−86 … −89 dB“) und der Seitentext „−97 dB“ (`IDX:430`) sind dateiabhängig beide plausibel.
- **Auffälligkeit, bestätigt (B8):** Kommentar `WL:9` spricht von „20 Zahlen“, geschrieben werden 24 (`WL:11`); die Sicht ist 28 lang (`WL:10`, `IDX:480`), `tgtW` hat 28 (`WASM:5`) – 24–27 bleiben ungenutzt. Nur Kommentar-/Aufräumsache.
- **Auffälligkeit, bestätigt (B9):** Die Diagramm-Instanz im Hauptthread ruft `x.ws_init(48000)` auf (`IDX:508`) und richtet damit die Signal-Instanz `A` ein, die dort nie rechnet (Anzeigen nutzen die eigene Instanz `P`, `WASM:35`). Kostet etwa 0,17 s Rechenzeit beim Laden (hier gemessen), dazu die erste `plotSet`-Einrichtung (~0,3–0,4 s). Vorschlag: Aufruf streichen.

### Inferences
- Eine Versionskennung gibt es weder im Modul noch in der Bindung; „aktuell“ lässt sich nur über das Verhalten (wie oben) oder über Byte-Vergleich nach einem Bau mit wasi-sdk (`engine/verify.sh`) feststellen.

### Gaps
- Byte-Vergleich des eingebetteten Moduls mit einem frischen Bau (wasi-sdk 24 fehlt hier).

---

## 2. Zuordnung der Bedienelemente (Seite ↔ Kern ↔ Plugin ↔ README)

### Takeaway
Bereiche, Standardwerte, Kennlinien und Schalter stimmen zwischen Seite, Plugin 1.9 und README überein; ich habe keinen Zuordnungsfehler und keinen Versatz um eins gefunden. Der Seite fehlt gegenüber dem Plugin nichts Klangwirksames; es gibt aber keinen 12-Stufen-Schalter und keinen Live-Eingang.

### Cited Findings
- **In Ordnung, bestätigt – Tabelle Seite / Plugin:**

| Element | Seite (`IDX:448, 453, 464–465, 475`) | Plugin (`wisentplugin.cpp:37–47, 59–60, 146`) | Ergebnis |
|---|---|---|---|
| INPUT | 0…10, Std. 2,5, /10 | 0…10, 2,5, /10 | gleich |
| LENGTH OF SWELL | 0…10, 5 | 0…10, 5 | gleich |
| VOLUME | 0…10, 10 | 0…10, 10 | gleich |
| BASS, TREBLE | 0…10, 5 | 0…10, 5 | gleich |
| Betriebsart | 0 ECHO, 1 REPEAT, 2 SWELL, Std. 1 | 0…2, Std. 1 | gleich |
| Wiedergabeköpfe (untere Reihe) | `ho`, Std. nur Kopf 2 → Ziel 6–9 | „Playback head“, Std. nur 2 | gleich |
| Rückkopplungsköpfe (obere Reihe) | `hf`, Std. nur Kopf 2 → Ziel 10–13 | „Feedback head“, Std. nur 2 | gleich |
| LEVEL | 20…2000 mV, 200, logarithmisch, → Volt | 20…2000, 200, → /1000 | gleich |
| OUTPUT | ±24 dB in 0,5 dB, 0 | ±24, 0 | gleich |
| Netz | 0 = 50 Hz, 1 = 60 Hz, Std. 50 | gleich | gleich |
| DRY | 0…10, 8,7 | 0…10, 8,7 | gleich |
| VARISPEED | 0,25…2, 1, logarithmisch, Raster 0,01 | 0,25…2, 1 | gleich |
| WOBBLE | 0…10, 0 | 0…10, 0 | gleich |
| HEAD 1–4 | 20…770 ms, Std. k·74,398 ms, Raster 0,5 ms, rastet am Original | 20…770, `HEAD_MS0·k` | gleich |
| LINK | nur Oberfläche, Std. aus | nur Oberfläche, Std. aus | gleich |

- **In Ordnung, bestätigt:** Regler gleiten im Kern wie im Plugin (höchstens 0,01 je 32 Abtastwerte bei 48 kHz, `WASM:29–30` gegen `wisentplugin.cpp:145, 162`), Tasten wirken sofort, Köpfe gleiten in ~0,15 s, Drehzahl in ~0,4 s (Kern). `ws_init` setzt zusätzlich WOBBLE und Köpfe sofort (`WASM:24`), das Plugin holt WOBBLE im ersten Block nach – gleiches Ergebnis.
- **In Ordnung, bestätigt:** Kopftaste „1“ ↔ Index 0 ↔ Ziel 6 bzw. 10; „Werkseinstellung“ (`IDX:766`) setzt alles einschließlich LINK zurück und verändert `DEF` nicht (neue Felder aus `clean`). „Einzelnes kurzes Echo“ und „SWELL mit zwei Rückkopplungsköpfen“ (`IDX:767–768`) setzen, was sie sagen.
- **Auffälligkeit, bestätigt (B10):** LEVEL und OUTPUT werden ohne Glättung gesetzt (`WASM:29`: `A->vin = vinT(); outG = gainT()`), also Stufen von 0,5 dB beim Drehen. Das Plugin macht es genauso (`wisentplugin.cpp:146`) – kein Web-Fehler, aber hörbar als leichtes Knistern möglich.
- **Auffälligkeit, bestätigt (B11):** „erstes Echo (Kopf n)“ im Frequenzgang nimmt den ersten *gedrückten* Kopf nach Nummer (`IDX:487–488`), nicht den zeitlich ersten. Sind Köpfe mit HEAD vertauscht (z. B. HEAD 1 = 500 ms, HEAD 2 = 100 ms, beide gedrückt), zeigt die Kurve Kopf 1 als „erstes Echo“. Die Ablesung „Erstes Echo“ (`IDX:601`) stimmt dagegen, sie kommt aus dem Muster.
- **Abweichung Seite ↔ Plugin, bestätigt (kein Fehler):** Das Plugin leert die Trommel bei Start/Reset und schläft nach Trommelumdrehung + 2 s Stille ein, wobei es die Trommel leert (`wisentplugin.cpp:155, 168–169`); die Seite leert nie (siehe B3) und schaltet nach einer aus dem Echomuster geschätzten Zeit ab (siehe B1).

### Inferences
- Zur Benennung: Die Seite beschriftet die Betriebsarten wie Plugin und README mit ECHO / REPEAT / SWELL. Ob die Originaltasten anders beschriftet sind, habe ich nicht geprüft; innerhalb des Repositorys ist die Benennung einheitlich.

### Gaps
- Die Kennlinie der Plugin-Oberfläche (`wisentgui.hpp`, Knopfwinkel ↔ Wert) habe ich nicht Zeile für Zeile mit `k01`/`fromK` (`IDX:464–465`) verglichen; die Parameterwerte selbst sind gleich.

---

## 3. Worklet und Rechen-Thread

### Takeaway
Nachrichtenreihenfolge, leere Eingänge, Kanalbehandlung, Abtastraten und der Rückgabewert von `process()` sind in Ordnung. Drei echte Fehler liegen in der Logik darum herum: der Ausklang wird falsch geschätzt (B1), die Trommel wird nie geleert (B3), und der Pegelangleich läuft bei schwingender Schleife weg (B4).

### Cited Findings
- **B1 – Fehler, bestätigt: Ausklang und „hold“ aus dem 1-kHz-Muster.** `tailOf` (`IDX:496–500`) leitet `tail` und `hold` allein aus dem Kleinsignal-Echomuster eines 1-kHz-Tons ab (`patternOf`, `IDX:484–485`). Die Schleife schwingt aber dort an, wo ihre Verstärkung am größten ist, und das ist nie 1 kHz (bei 1× etwa 1,9 kHz, bei 2× etwa 5,6 kHz). Zusätzlich bricht `ws_pattern_t` nach 300 000 Ereignissen ab (`wisent_core.hpp`, `patternT`), dann endet das Muster vorzeitig und `tailOf` hält das für das Ende der Echos. Der Worklet stellt nach `tail` Sekunden ohne Eingang die Rechnung ein (`WL:36, 45, 67–68`), der Download hängt nur `tail` an (`IDX:920, 927`). Messungen (0,2 s Rauschen, dann Stille; Pegel je 5 s):

| Einstellung | Kern im Zeitbereich | Seite schickt | Seite zeigt |
|---|---|---|---|
| Varispeed 2×, REPEAT Kopf 2, SWELL 5 | schwingt: −3,2 / −2,8 / −2,8 … dB eff. über 30 s | `tail 2,8 s, hold false` | „Schleife schwingt“ (+1,98 dB bei 5,6 kHz) |
| REPEAT, RK 1+2, HEAD 1/2 = 20/33,5 ms, SWELL 10 | schwingt: −17,3 dB eff. dauerhaft | `tail 6,6 s, hold false` (Muster endet bei 6,33 s von 30 s) | „−80 dB nach 6,3 s“ |
| Varispeed 2×, SWELL 3,5 / 4 / 6 | Schleifenmaximum +0,23 / +0,82 / +3,18 dB | `tail 1,6 / 1,9 / 5,0 s, hold false` | „Schleife schwingt“ |

  Folge: Nach Pause/Stopp bricht die schwingende Schleife nach wenigen Sekunden hart ab (im Direktbetrieb ohne Ausblenden, im Link-Betrieb mit 32 Abtastwerten), entgegen `IDX:385` („läuft das Gerät weiter, bis du sie zurücknimmst“); beim nächsten Start ist sie sofort wieder da, weil die Trommel nicht geleert wird (B3). Der Download endet mitten im Schwingen. Vorschlag: `hold` aus der Schleifenverstärkung über alle Frequenzen und alle Rückkopplungsköpfe bestimmen (z. B. Summe der Beträge ≥ 0 dB als sichere Seite) und `tail` auf 30 s setzen, wenn `patternT` an die Ereignisgrenze stößt (der Kern müsste das melden); oder den Ausklang wie das Plugin am Ausgangspegel festmachen (still unter −70 dBFS für Umdrehung + 2 s). — Versuche `t_hold.js`, `t_hold2.js`
- **B3 – Fehler, bestätigt: Trommel wird nie geleert.** `WisentWasm.reset()` (`WL:13`) ist toter Code: weder `WL:28–33` noch `RD:8–26` kennen eine Nachricht dafür, `IDX` schickt keine (Suche nach `reset` in `IDX`: kein Treffer). `IDX:385` behauptet „Beim Start einer Wiedergabe ist die Trommel leer.“ Nachgestellt (Werkseinstellung, Direktbetrieb): 0,3 s Ton, Stopp, 0,5 s später „Wiedergabe“ einer stillen Datei → Ausgang in der ersten Sekunde −40,9 dB eff., Spitze −28,3 dBFS aus alten Echos. Das Plugin leert bei Start (`wisentplugin.cpp:155`). Dasselbe Muster (reset definiert, nie gerufen) steht in `blech-worklet.js:19` und `kai-worklet.js:13`; nur die Wisent-Seite verspricht aber die leere Trommel. Vorschlag: in `startSource` bei `from === 0` bzw. bei Stopp `{reset: true}` an Worklet und Rechen-Thread schicken und dort `eng.reset()` rufen – oder den Satz streichen. — Versuch `t_basic.js` (e)
- **B4 – Fehler, bestätigt in der Simulation: Pegelangleich läuft weg.** `gMatch = sqrt(msAmp/msDry)` wird fortlaufend nachgeführt, solange nicht Bypass ist (`WL:61, 76`), auch während nach dem Ende des Eingangs Stille eingespeist wird. Schwingt die Schleife (`idle = Infinity`), fällt `msDry` mit 1 s Zeitkonstante, `msAmp` bleibt. Gemessen (Link-Betrieb nachgebildet, SWELL 9,5, 4 s Wiedergabe mit −20,6 dB eff., dann Pause): gMatch +0,9 dB → nach 12 s Pause +33,9 dB → nach 27 s +40,0 dB (Klemmgrenze 100). Danach „Original“ + Wiedergabe: Ausgang +19,4 dB eff. bei Eingang −20,6 dB eff., also **39,9 dB zu laut** und hart übersteuert, solange Bypass bleibt (Wert ist dann eingefroren). Bei abklingenden Fahnen (Werk, SWELL 8,5, ECHO) blieb gMatch innerhalb 0,3 dB – dort fällt beides gleich schnell, und unter 1e-8 wird nicht mehr nachgeführt. Der Code ist von den Verstärkerseiten übernommen (dort ohne Ausklang unkritisch). Vorschlag: nur nachführen, solange Eingang anliegt (`inp && inp.length`) und `msDry` über einer Schwelle relativ zum zuletzt gemessenen Wert liegt; Klemmgrenze auf etwa ±12 dB. — Versuch `t_link.js`
- **In Ordnung, bestätigt – Reihenfolge der Nachrichten:** Parameter vor dem Kern werden in `this.last` gehalten und nach dem Instanziieren gesetzt (`WL:30, 32`; `RD:10, 12`). Nachgestellt: `params` vor `wasm` → Antwort `{wasm:true}`, Zielwert im Kern = gesendeter Wert. Die Seite schickt nach dem Koppeln der Ports noch einmal `send()` (`IDX:836, 840`), Änderungen aus der Ladezeit gehen also nicht verloren.
- **In Ordnung, bestätigt – leere Eingänge und Rückgabewert:** `process()` gibt immer `true` zurück; `inputs = []`, `inputs[0] = []`, fehlender Kern und abgelaufener Ausklang liefern Nullen (`WL:45, 51, 67`). Nachgestellt in `t_basic.js` (a, c).
- **In Ordnung, bestätigt – Kanäle:** Eingang = Mittel aller Eingangskanäle (`WL:47, 70`), Ausgang mono auf beide Kanäle, bei einem Ausgangskanal richtig gemittelt (`WL:60, 75`). Der Knoten ist auf 2 Kanäle `explicit` gestellt (`IDX:826`), Mono-Dateien werden also verdoppelt und bleiben pegelgleich.
- **In Ordnung, bestätigt – Abtastrate:** Der Kern bekommt `sampleRate` bzw. `A.ctx.sampleRate` (`WL:32`, `IDX:838`), geprüft bei 44,1 / 48 / 96 kHz: Latenz 3 / 3 / 0 Abtastwerte wie README, Kopfabstand 74,398 ms, natives und WASM-Ergebnis gleich. Ringpuffer und Vorlauf skalieren mit der Rate (`WL:38–39`).
- **In Ordnung, bestätigt – Bypass-Vergleich im Link-Betrieb:** Das trockene Signal wird im selben Ring mitgeführt und mit demselben Index wie das gerechnete gelesen (`WL:47, 57`), ist also gleich verzögert (bis auf 3 Abtastwerte Kernlatenz).
- **In Ordnung, gemessen – Denormale/Rechenlast:** Keine Lastspitze bei Stille (das Drahtrauschen hält die Werte oben): hier in Node 30–50 % eines Kerns bei 44,1/48/96 kHz, mit und ohne Signal. Auf schwachen Geräten wird das knapp; der Link-Betrieb fängt das mit wachsendem Vorlauf bis 0,5 s ab (`WL:53`) und meldet es (`IDX:827`).
- **Auffälligkeit, bestätigt (B12):** Im Direktbetrieb (ohne Worker) endet der Ausklang mit einem harten Schnitt (`WL:67`); bei richtig geschätztem Ausklang liegt der Rest bei etwa −84 dBFS (gemessen 6,2e-5) und ist unhörbar, bei B1 aber nicht.
- **Auffälligkeit, bestätigt (B13):** Jede Parameter-Nachricht setzt `idle` neu (`WL:30`), und `render()` schickt bei jedem Neuzeichnen (auch Fenstergröße) Parameter (`IDX:608, 959–970`). Der Kern läuft dann jeweils `tail` Sekunden weiter – harmlos, kostet nur Rechenzeit.

### Inferences
- Live-Eingang: nicht vorhanden, daher nichts zu prüfen. Auch die Schwesterseiten haben keinen.
- Die Fehler B1, B3 und B4 verstärken sich: eine schwingende Schleife wird abgeschnitten (B1), bleibt auf der Trommel (B3) und verstellt in der Zwischenzeit den Pegelangleich (B4).

### Gaps
- Kein Lauf in einem echten Browser (kein Playwright-Lauf in dieser Prüfung); Worklet und Rechen-Thread wurden mit den Originaldateien in Node nachgebildet (`lib.js`), die Seite selbst (DOM, Zeigerereignisse) nur statisch gelesen. B4 ist deshalb „in der Simulation bestätigt“, nicht am Lautsprecher.

---

## 4. Download (Rechnen der ganzen Datei)

### Takeaway
Der Download rechnet bitgleich zum Live-Weg und meldet Fortschritt; es gibt keinen Abbruch, viel Speicherverbrauch bei langen Dateien, und der Ausklang erbt den Fehler B1.

### Cited Findings
- **In Ordnung, bestätigt – Gleichheit mit dem Live-Weg:** 1 s Signal + Ausklang über `RD` (Blöcke 4096) gegen denselben Kern in Blöcken zu 128: Abweichung exakt 0, `L` und `R` gleich, Länge = Datei + `tail`. — Versuch `t_misc.js` (C)
- **In Ordnung, bestätigt – Abtastrate:** Gerechnet und gespeichert wird mit der Rate des AudioContext (`IDX:922, 949`); die Datei ist beim Dekodieren schon dorthin umgerechnet. Keine doppelte Umrechnung.
- **Fehler (Folge von B1), bestätigt:** Ausklang = `hold ? 30 : min(30, tail)` (`IDX:920`); bei unerkannter schwingender Schleife nur wenige Sekunden, bei erkannter pauschal 30 s. Die Statuszeile nennt die angehängte Länge richtig.
- **Auffälligkeit, bestätigt (B14) – Speicher:** Es entstehen gleichzeitig: Monosumme `x` (`IDX:922–923`), Kopie `x.slice(0)` und deren strukturierte Kopie im Worker (`IDX:927`, ohne Transferliste), `L` und `R` je in voller Länge (`RD:16`), obwohl `R` gleich `L` ist und nie benutzt wird (`IDX:946–949`), dazu der WAV-Puffer. Das sind etwa fünf Float32-Felder der Dateilänge plus 3 Byte je Abtastwert; bei 60 min/48 kHz rund 3,5 GB + 0,5 GB. Die Grenze von 300 MB (`IDX:846`) gilt der komprimierten Datei, nicht der Dauer. Vorschlag: `x.buffer` übertragen statt kopieren, `R` weglassen.
- **Auffälligkeit, bestätigt (B15):** Kein Abbrechen des Rechnens (kein Knopf; `A.rendering` sperrt nur den Knopf, `IDX:941–942`). Fortschritt alle 200 ms vorhanden (`RD:19`).
- **Auffälligkeit, bestätigt:** Der Lautstärkeregler der Seite (Std. −6 dB) wird in die Datei eingerechnet (`IDX:946`); über 0,999 wird abgesenkt und das gemeldet (`IDX:947`). Der Knopftitel sagt „aktuelle Einstellung“, erwähnt die Lautstärke aber nicht.
- **Auffälligkeit, bestätigt:** Bei Dateien mit mehr als zwei Kanälen nimmt der Download nur Kanal 0 und 1 (`IDX:922`), die Wiedergabe mischt nach `speakers`-Regel auf zwei herunter (`IDX:826`).

### Inferences
- Die Latenz von 3 Abtastwerten wird im Download nicht ausgeglichen; bei einem Echogerät belanglos.

### Gaps
- Verhalten bei wirklich großen Dateien im Browser (Speichergrenzen, Abbruch des Tabs) nicht ausprobiert.

---

## 5. Diagramme (Echomuster, Frequenzgang) und Ablesewerte

### Takeaway
Die Diagramme kommen aus demselben Kern und denselben Zielwerten wie der Ton und werden bei jeder Änderung neu gezeichnet; falsch ist die Schleifenanzeige bei mehreren Rückkopplungsköpfen (B2), und die Musterrechnung kann die Oberfläche spürbar blockieren (B6).

### Cited Findings
- **B2 – Fehler, bestätigt: „Schleife“ nur über den ersten Rückkopplungskopf.** `loopHead` nimmt den ersten gedrückten Kopf (`IDX:488`), `ws_plot` rechnet die Schleife nur über ihn (`IDX:493`, `WASM:40–41`), und daraus entstehen „Schleife … dB“, „schwingt“ am Knopf und „Schleife schwingt“ in der Ablesung (`IDX:512–513, 517–518, 602–603`). Mit mehreren Köpfen addieren sich die Wege. Gemessen: REPEAT, RK 1–4, Köpfe 61,5/157/263,5/411 ms, SWELL 8,5 → Kern schwingt (−44 → −20,6 dB eff. steigend und stehend), Seite zeigt „Schleife −10,5 dB“ und „−80 dB nach 29,7 s“ (wobei `tailOf` hier `hold true` meldet – zwei Anzeigen derselben Seite widersprechen sich). Umgekehrt, wo es nicht schwingt, ist die angezeigte Zahl um 6–12 dB zu niedrig (SWELL-Taste, RK 2+4, SWELL 8: angezeigt −6,0 dB, Summe der Beträge +0,2 dB). Vorschlag: Schleife als Summe über alle gedrückten Rückkopplungsköpfe mit Laufzeitphase rechnen (oder als sichere Schranke die Summe der Beträge) und die Ablesung „Wiederholungen“ an `tl.hold` koppeln; Legende entsprechend „alle Rückkopplungsköpfe“. — Versuche `t_loop.js`, `t_hold2.js`
- **B6 – wahrscheinlich Fehler (Bedienbarkeit), gemessen:** `patternOf` rechnet bei jeder neuen Einstellung synchron im Hauptthread 30 000 Rasterpunkte (`IDX:484–485`, aufgerufen aus `render`, `IDX:596`). Meist 1–20 ms, aber: RK 1+2 mit Köpfen 61,5/157 ms, SWELL 8 → 542 ms; RK 1+2 mit 20/33,5 ms, SWELL 10 → 661 ms; ein Kopf bei 20 ms, SWELL 10 → 302 ms (hier in Node auf einem Server; auf einem Handy ein Mehrfaches). Beim Ziehen eines Knopfs entsteht je Bild eine neue Einstellung, der Zwischenspeicher greift nicht. Ursache: wachsende Schleife bzw. nicht zusammenfallende Laufzeitsummen treiben die Ereignisliste an die Grenze von 300 000; das Muster endet dann vorzeitig (22,4 s bzw. 6,3 s statt 30 s) und das Diagramm zeigt ein Ende der Echos, das es nicht gibt. Vorschlag: Musterrechnung in den Worker, Zeitfenster auf die gezeichnete Achse (≤ 12 s) begrenzen, Ereignisse mit Zeit über dem Fenster gar nicht erst einreihen, Abbruch melden. — Versuch `t_hold.js` (C)
- **In Ordnung, bestätigt – gleiche Quelle:** Diagramm-Instanz ist dasselbe Modul mit denselben Zielwerten (`setT`, `IDX:480`); Muster gegen Frequenzgang stimmen (Test: Schleife 1 kHz −4,41 dB gegen Muster −4,27 dB, Echo auf 0,01 dB). Sie rechnet immer bei 48 kHz (`WASM:35`), der Ton bei der Geräterate – Unterschiede nur im Rahmen der Filterentwürfe.
- **In Ordnung, bestätigt – Aktualisierung:** Jede Knopfbewegung (`KSET` → `requestRender`, `IDX:639–640`), jede Taste und der Netzschalter (`press` → `render`, `IDX:651`) zeichnen neu; LINK ändert nur die Frontplatte (wirkt nicht auf den Klang).
- **In Ordnung, bestätigt – Achsen:** Frequenzachse 20 Hz–20 kHz logarithmisch, 120 Punkte, Beschriftung und Zeigerablesung benutzen dieselbe Abbildung (`IDX:486, 545, 573–576, 625–626`); dB-Achse in 6-dB-Schritten, 0 dB = trockenes Signal bei 1 kHz und DRY 8,7 (Eichung des Kerns; gemessen −0,00 dB). Zeitachse des Musters 1–12 s, Raster 1 ms.
- **Auffälligkeit, bestätigt (B16):** OUTPUT und LEVEL gehen nicht in die Diagramme ein (`ws_plot`/`patternT` ohne `outG`, `WASM:38–45`), WOBBLE auch nicht (im Text gesagt, `IDX:426`). Die Angabe „erstes Echo x dB“ am VOLUME-Knopf (`IDX:519`) ist also „gegen den Eingang bei OUTPUT 0“. Der Abschnittstext sagt „Kleinsignal“, nennt OUTPUT aber nicht.
- **Auffälligkeit, bestätigt (B17):** In der Kompaktansicht (immer aktiv, `IDX:1286`) ist die Legende ausgeblendet (`IDX:1179`); das von den Verstärkerseiten übernommene Skript sucht eine `.bar`, die es hier nicht gibt (`IDX:1298`), und verschiebt deshalb nichts. Im Frequenzgang stehen die Namen an den Kurven, im Echomuster gibt es keine Erklärung für grau/blau/gestrichelt. Der Tooltip der Ablesezeile „Pegel bei den markierten Frequenzen auf- oder zuklappen“ (`IDX:1308`) passt nicht zu den Wisent-Kennwerten (Erstes Echo, Wiederholungen, Schleife, Trommel).

### Inferences
- B1, B2 und B6 haben dieselbe Wurzel: Ein für die Anzeige gedachtes 1-kHz-Muster wird zugleich als Stabilitäts- und Ausklangmaß benutzt.

### Gaps
- Darstellung im Browser (Überlappungen, kleine Bildschirme) nicht angesehen.

---

## 6. Allgemeine Frontend-Prüfung

### Takeaway
Statisch habe ich keinen JavaScript-Fehler, keine fehlende Element-ID, keinen toten Pfad und kein Sicherheitsproblem gefunden; Speicherschlüssel, Manifest, Symbole und Service Worker sind stimmig.

### Cited Findings
- **In Ordnung, bestätigt – Element-IDs:** Alle per `$()`/`getElementById` benutzten IDs gibt es im Markup, keine doppelt. Einzige Ausnahme `lgFig` (`IDX:1304`) liegt in einem Zweig, der hier nie erreicht wird (übernommenes Skript). Die übernommenen Skripte für Modell-Schalter, Breitbild und Kompaktansicht prüfen ihre Elemente auf `null` (`IDX:1037, 1045, 1278`).
- **In Ordnung, bestätigt – Speicherschlüssel:** `wisent-echoreck-v1` und `wisent-echoreck-presets` (`IDX:451, 772`); kein anderer Seitenordner unter `web/tonestack/` benutzt diese Namen (alle 17 Seiten durchgesehen). Gespeicherter Stand und importierte Voreinstellungen laufen durch `clean()` (nur bekannte Felder, endliche Zahlen, begrenzt, `IDX:457–458`).
- **In Ordnung, bestätigt – Pfade und Dateien:** `manifest.webmanifest`, `wisent-worklet.js`, `wisent-render.js`, `../assets/fonts/archivo-latin.woff2`, die vier Symbole (180, 192, 512, maskable 512; Pixelmaße mit `file` geprüft, wie angegeben), `../sw.js`, `../` – alles vorhanden, Schreibweise stimmt. Übersicht verlinkt `wisent-echoreck/` mit Symbol (`web/tonestack/index.html:99–101`).
- **In Ordnung, bestätigt – Service Worker und Manifest:** Veröffentlicht wird `web/tonestack/` als Wurzel von `https://tonestack.fluxstatus.de/` (`.github/workflows/pages.yml:2–3`); `../sw.js` hat damit den Bereich `/`, das Manifest mit `start_url` und `scope` `./` zeigt auf `/wisent-echoreck/`. `sw.js:100–106` führt Seite, Manifest, beide Skripte und die Symbole 192/512. Strategie „Netz zuerst“ (`sw.js:151–157`), also keine veralteten Seiten bei bestehender Verbindung; Kern und Seite stecken in einer Datei, Worklet/Worker werden mitgeladen.
- **Auffälligkeit, bestätigt:** `sw.js` hält `wisent-echoreck-maskable-512.png` und `-180.png` nicht vor (bei allen Seiten so); sie werden erst beim ersten Abruf zwischengespeichert.
- **In Ordnung, bestätigt – Sicherheit:** CSP gesetzt (`IDX:5`, u. a. `script-src 'self' 'unsafe-inline' 'wasm-unsafe-eval'`, `worker-src 'self'`). Dateiname, Voreinstellungsnamen und Meldungen gehen über `textContent` (`IDX:778, 848, 856`); `innerHTML`/`insertAdjacentHTML` bekommen nur feste Texte und Zahlen aus dem geprüften Zustand (`IDX:589–590, 599, 613`).
- **In Ordnung, statisch – Knöpfe auf dem Handy:** `touchstart` wird unterbunden, Zeiger wird gefangen, Drehen erst nach 6 px senkrechter Bewegung, waagerechtes Wischen dreht nicht (`IDX:707–713`); unter 760 px vier Ausschnitte statt der breiten Frontplatte (`IDX:223, 736–747`). Doppelklick = Werkseinstellung geht auf Berührgeräten nicht (so auch im Text: „Am Rechner …“).
- **In Ordnung, statisch – Zugänglichkeit:** Knöpfe als `role=slider` mit Werten und Text, Tasten mit `aria-pressed`, Schalter mit `aria-checked`, Tastaturbedienung (Pfeile, Bild, Pos1/Ende, Enter/Leertaste), Statuszeilen `aria-live`. Die Wert-Tooltips an der Frontplatte sind per CSS abgeschaltet (`IDX:236`, gewollt); sichtbar bleibt die Werteleiste.
- **Auffälligkeit, statisch:** Die Trefferflächen der Knöpfe in den schmalen Ausschnitten liegen rechnerisch bei etwa 34–39 px Durchmesser auf einem 360-px-Bildschirm (Radius `r·1,3`, `IDX:702`), also etwas unter den üblichen 44 px.

### Inferences
- Die Abschnitte „Einstellungen“ und „Schaltung“ sind in der Kompaktansicht eingeklappt (`IDX:1323`), die Sprungleiste ist ausgeblendet; ein Aufruf mit `#sec-set` landet auf einem zugeklappten Abschnitt.

### Gaps
- Kein Lauf im Browser: Konsolenfehler, tatsächliche Berührbedienung, Installieren als App und Offline-Betrieb sind nur statisch beurteilt.

---

## 7. Texte und Versionsangaben

### Takeaway
Versionen passen (Plugin 1.9 in Quelle, README, Übersicht und Download-Links); auf der Wisent-Seite stehen aber drei überholte Zahlenangaben und eine falsche Aussage zum Verhalten.

### Cited Findings
- **In Ordnung, bestätigt:** `TS_VERSION "1.9"` (`wisentplugin.cpp:5`), README „Version 1.9“ (`reaper-clap/README-Wisent.txt:2`), Übersicht „Wisent Echoreck 1.9“ (`web/tonestack/index.html:119`), Downloads `…-1.9.zip` (`web/tonestack/plugins/index.html:135`). Die Wisent-Seite selbst trägt keine eigene Versionsnummer.
- **In Ordnung, bestätigt:** Röhren (ECC83 für V4A, V5A/B, Kopfstufen, V3A, V4B; ECC82 für V6A; EM84), Verzögerungen 74,4/148,8/223,2/297,6 ms und 62/124/186/248 ms bei 60 Hz, Latenz 3 Abtastwerte, DRY 8,7 als Planwert (`IDX:418–423, 428`) decken sich mit `docs/wisent/SCHALTPLAN.md:14–61` und README.
- **B7a – Fehler im Text, bestätigt:** `IDX:430`: „liegt das Echo bei VOLUME 10 etwa (−11 dB − Spitzenpegel …) gegen trocken“. README seit 1.8: „about (-15 dB minus the input peak in dBFS)“ (`README-Wisent.txt:131–133`), begründet mit DRY 8,7 statt 6,7 („echo sits 4 dB lower“, `README:16–20`). Die Seite nennt an anderer Stelle selbst die 4 dB (`IDX:428`), hat diese Zahl aber nicht nachgezogen.
- **B7b – Fehler im Text, bestätigt:** `IDX:311` (Einleitung): „74, 148, 222 und 296 ms“; die eigene Tabelle (`IDX:420`) und der Kern rechnen 297,6 ms, README schreibt „297“ bzw. „298“. 296 ist 4 × 74 gerundet, nicht 4 × 74,4.
- **B7c – Auffälligkeit, gemessen:** `IDX:430` und README (`:123–126`): Schleife schwingt „ab etwa 8,9“ (50 Hz), „7,6“ (60 Hz), „3,1“ (2×). Gemessen am aktuellen Kern (Schleifenmaximum auf 2048 Frequenzen): 0 dB wird erst bei etwa 9,1 (8,9: −0,20 dB; 9,0: −0,10 dB; 9,1: +0,01 dB), 7,7 (7,6: −0,10 dB; 7,8: +0,13 dB) und 3,3 (3,1: −0,25 dB; 3,3: −0,01 dB) erreicht; im Zeitbereich klingt SWELL 9,0 bei 50 Hz über 40 s ab (−42,5 → −76,4 dB). Die Tabelle `loopThreshold` im Kern (`wisent_core.hpp:68–70`) trägt dieselben alten Werte – gehört damit auch in die Kernprüfung. „Unter etwa 0,75× nicht mehr“ stimmt (0,75×, SWELL 10: −0,18 dB).
- **B7d – Fehler im Text, bestätigt:** „Beim Start einer Wiedergabe ist die Trommel leer“ (`IDX:385`) – siehe B3.
- **Auffälligkeit, bestätigt:** Gemessene Echozeiten `IDX:430` „75,0 / 149,3 / 223,7 / 298,3 ms“ gegen `SCHALTPLAN.md:127` „74,9/149,2/223,7/298,2 ms“ – Rundung, belanglos.

### Inferences
- Die überholten Zahlen stammen sehr wahrscheinlich aus der Zeit vor 1.8 (DRY 8,7, Koppelkondensator 10 nF vor V3A); die README wurde bei −15 dB nachgezogen, bei den Schwellen nicht.

### Gaps
- Die Zahl „−15 dB“ der README habe ich nicht selbst nachgemessen, nur den Widerspruch zur Seite festgestellt.

---

## Geprüft und in Ordnung (Zusammenfassung)

- Exporte/Importe des eingebetteten Kerns gegen `wisent_wasm.cpp` und alle Aufrufe in Worklet, Rechen-Thread und Seite; Belegung der 24 Zielwerte gegen Kern und Plugin.
- Eingebetteter Kern gegen aktuellen C++-Kern (−93,5 / −97,9 dB) und gegen die nativ übersetzte Bindung (Diagramme, Muster, Kopfzeiten, Audiolauf bei 44,1/48/96 kHz).
- Pufferlängen, Sichten auf den WASM-Speicher, Speicherwachstum.
- Alle Regler, Tasten und Schalter: Bereich, Standard, Kennlinie, Index.
- Worklet: Parameter vor Kern, leere Eingänge, Rückgabewert, Mono/Stereo, Abtastraten, Bypass-Laufzeit, Rechenlast bei Stille.
- Download bitgleich zum Live-Weg; Fortschritt; WAV-Kopf (mono, 24 Bit, Rate des Kontexts).
- Element-IDs, Selektoren, Dateipfade, Symbolgrößen, Speicherschlüssel aller 17 Seiten, Manifest, Service Worker, CSP, `innerHTML`-Stellen.
- Versionen und Schaltungsangaben gegen README und SCHALTPLAN.

## Ausgeführte Befehle (alle in `/home/claude/scratch/web/`, Node 22 unter `/opt/node22/bin/node`)

```
node extract.js <repo>/web/tonestack/wisent-echoreck/index.html wisent-core.wasm   # Kern aus der Seite holen
node exports.js wisent-core.wasm                                                   # Exporte, Importe, Stelligkeit
g++ -O3 -std=c++17 -I<repo>/engine/src <repo>/engine/tests/wisenttest.cpp -o wisenttest
./wisenttest wav in.f32 cpp.f32 1 0.25 0.5 0.8 0100 0100            # (und … 0.6 für WOBBLE)
node <repo>/engine/tests/wisentwasm.js wisent-core.wasm in.f32 cpp.f32          # → −8,8 dB, FEHLER: 2
node wisentwasm_087.js wisent-core.wasm in.f32 cpp.f32 [0.6]                    # Kopie mit t[17]=0.87 → bestanden
g++ -O3 -std=c++17 -I<repo>/engine/src -I<repo>/engine/wasm native_ws.cpp -o native_ws
./native_ws <24 Zielwerte> plot|pat|run …   gegen   node wasm_ws.js <24 Zielwerte> plot|pat|run …
node t_basic.js    # Worklet direkt: Reihenfolge, leere Eingänge, Ausklang, Neustart ohne Leeren (B3)
node t_link.js     # Worklet + Rechen-Thread nachgebildet: Pegelangleich nach Pause (B4)
node t_loop.js     # Schleifenanzeige bei mehreren Rückkopplungsköpfen (B2)
node t_hold.js     # hold/Ausklang gegen Schleifenmaximum, Rechenzeit und Abbruch des Musters (B1, B6)
node t_hold2.js    # Zeitbereich gegen Aussage der Seite (B1, B2)
node t_misc.js     # Schwellen fein, Rechenlast je Rate, Download gegen Live-Weg
```
`lib.js` lädt `wisent-worklet.js` und `wisent-render.js` unverändert aus dem Repository und bildet nur die Umgebung nach (`sampleRate`, `AudioWorkletProcessor`, Ports, `importScripts`); `targetOf`, `patternOf`, `tailOf`, `freqCalc` sind wörtlich aus `IDX:475–500` übernommen. Am Repository wurde nichts geändert.
