# Wisent Echoreck – Plugin-Hülle (CLAP, VST3-Einstieg, Oberfläche, Geometrie, GUI-Test, README, Paketierung)

Stand der Prüfung: 2026-12-11, Checkout `/home/claude/colonade/tonestack` (nur gelesen, nichts verändert). Gebaut und gemessen in `/home/claude/scratch/plugin/`
(Linux x86-64, g++, 2 Kerne, Xvfb). Plugin-Version laut Quelle 1.9.

**Einstufung:** Fehler / wahrscheinlich Fehler / Auffälligkeit / in Ordnung. **Beleg:** „bestätigt“ = selbst nachgestellt (Befehl und Ausgabe unten),
„vermutet“ = nur aus dem Code gefolgert.

**Quellenangaben:** Pfade relativ zum Repository mit Zeilennummer; „shelltest“ = eigener Prüf-Host `/home/claude/scratch/plugin/shelltest.cpp`
(liegt nur im Scratch-Ordner). clap-wrapper wurde zum Nachlesen im festgelegten Stand 806bba0 (0.17.0, `engine/vst3/CMakeLists.txt:55–57`) nach
`/home/claude/scratch/plugin/cw` geklont.

## Ausgeführte Befehle (alle aus `engine/` bzw. `/home/claude/scratch/plugin`)

```
S=/home/claude/scratch/plugin
# Plugin wie engine/build.sh:55–56 (ohne Härtungsschalter), Ausgabe nach $S
g++ -O3 -std=c++17 -fPIC -shared -fvisibility=hidden -static-libgcc -static-libstdc++ -Wl,--version-script=clap/exports.map \
    -Isrc -Igen -Ithird_party clap/wisentplugin.cpp -o $S/Wisent_Echoreck.clap $(pkg-config --cflags --libs cairo x11) -lpthread
# Warnungen
g++ -O1 -g -std=c++17 -fPIC -shared -Wall -Wextra -Isrc -Igen -Ithird_party clap/wisentplugin.cpp -o $S/Wisent_warn.clap $(pkg-config --cflags --libs cairo x11) -lpthread
clang++ -O0 -std=c++17 -fsyntax-only -Wall -Wextra -Isrc -Igen -Ithird_party $(pkg-config --cflags cairo x11) clap/wisentplugin.cpp
# Prüfwerkzeuge des Repositorys wie build.sh:123–163
g++ -O2 -std=c++17 -Ithird_party tests/{hosttest,plugtest,defaults,paramtext}.cpp -ldl -o $S/…      (je einzeln)
g++ -O2 -std=c++17 -Ithird_party tests/rtcheck.cpp -ldl -lpthread -o $S/rtcheck
g++ -O1 -g -std=c++17 -Ithird_party tests/clapstress.cpp -ldl -lpthread $(pkg-config --cflags --libs x11) -o $S/clapstress
g++ -O2 -std=c++17 -Ithird_party tests/wisentguitest.cpp -ldl $(pkg-config --cflags --libs cairo x11) -o $S/wisentguitest
cd $S
./plugtest ./Wisent_Echoreck.clap params ; ./defaults ./Wisent_Echoreck.clap ; ./paramtext ./Wisent_Echoreck.clap
xvfb-run -a -s "-screen 0 2000x900x24" ./wisentguitest ./Wisent_Echoreck.clap ./wisentgui.png
xvfb-run -a -s "-screen 0 2000x900x24" ./clapstress ./Wisent_Echoreck.clap 3
./rtcheck ./Wisent_Echoreck.clap 2 256
# eigener Prüf-Host
g++ -O2 -std=c++17 -I…/engine/third_party shelltest.cpp -ldl -o shelltest
./shelltest ./Wisent_Echoreck.clap desc|text|ports|state|latency|react|half|edge|glide|tail
# Frontplatte neu erzeugen (in einen Scratch-Baum, nicht ins Repository) und vergleichen
python3 engine/tools/wisent_panel.py /home/claude/scratch/plugin/regen ; diff/cmp gegen engine/gen/wisentgeo_gen.h, wisentgeo.json, wisentpanel.jpg
bash scripts/versions.sh
git clone https://github.com/free-audio/clap-wrapper.git cw && git -C cw checkout 806bba0a5f792e3966b99c1561ab9952d3316d7c   (nur gelesen)
```

Nicht gelaufen / nicht anwendbar: `switchtest.cpp` (prüft nur den Laney-Kern, `tests/switchtest.cpp:1–5`), `hosttest`/`plugtest render|perf`
(durch shelltest und rtcheck abgedeckt), VST3-/AU-Bau (braucht VST3-SDK aus dem Netz bzw. macOS), Windows-Bau, clap-validator/pluginval, echte
Bildschirmanzeige (nur Xvfb), HiDPI.

---

## Befundliste (Kurzfassung, nach Gewicht)

| Nr. | Einstufung | Beleg | Ort | Kurz |
|---|---|---|---|---|
| B1 | **Fehler** | bestätigt | `engine/clap/wisentplugin.cpp:134–137`, `:145–146`, `:162` | Nach `deactivate`/`activate` (Abtastrate, Puffergröße, Host-Neustart) wirkt WOBBLE nicht mehr, bis irgendein Parameter angefasst wird |
| B2 | **Fehler** (Robustheit) | bestätigt | `wisentplugin.cpp:156`, `:163`, `:141`, `:155` | Ein einziger NaN/Inf-Abtastwert im Eingang macht das Plugin dauerhaft stumm (auch nach `reset()`); ein sehr großer endlicher Wert liefert Ausgang bis +341 dBFS |
| B3 | wahrscheinlich Fehler | bestätigt (Messung) | `wisentplugin.cpp:244–247` | Gemeldeter Ausklang in REPEAT/SWELL bei kleinem LENGTH OF SWELL zu kurz (0,40 s; zweite Wiederholung −22 dB liegt dahinter) |
| B4 | wahrscheinlich Fehler (gering) | bestätigt (Verhalten), Wirkung im Host vermutet | `wisentplugin.cpp:240`, `:134–137` | Latenz vor `activate` immer 3, nie `host->latency->changed`; bei 88,2–384 kHz ändert sie sich beim Aktivieren auf 0/8/22 – VST3-Wrapper fängt das ab, AUv2-Wrapper nicht |
| B5 | Auffälligkeit | bestätigt | `wisentplugin.cpp:149`, `:162` | Parameterereignisse nicht abtastgenau (wirken am Blockanfang); Gleitzeit der Regler hängt von der Blockgröße ab (52 ms … 1,8 ms) |
| B6 | Auffälligkeit | Code, bekannt | `wisentplugin.cpp:145`, `:87`, `:180` | Im Audio-Faden: Netzneubau mit Speicheranforderung bei jeder Reglerbewegung, `std::mutex` je Block |
| B7 | Auffälligkeit | bestätigt | `wisentplugin.cpp:60`, `:73`, `:84`, `:113`; `wisentgui.hpp:91–93` | Gestufte Parameter: Wert 0,5 zeigt „On“/„60 Hz“, wirkt aber als Off/50 Hz; Bruchwerte werden nicht gerundet |
| B8 | Auffälligkeit | bestätigt | `wisentplugin.cpp:76–79` | `text_to_value` gibt Werte außerhalb des Bereichs zurück („50“ bei MAINS → 50 → Host klemmt auf 60 Hz; „2 V“ → 2 mV); Kleinschreibung abgelehnt |
| B9 | Auffälligkeit | bestätigt | `wisentplugin.cpp:109–115` | Zustand: Zeilen ohne Nummer landen bei Parameter 0, Nummern ≥ 2³² laufen um, beliebiger Müll gilt als gültiger Zustand, kein Kennfeld |
| B10 | Auffälligkeit | bestätigt | `wisentplugin.cpp:41`, `:114`; `README-Wisent.txt:60`, `:19` | Zustand von 1.0 (ohne Nr. 17) lädt DRY 8,7 – klingt seit 1.8 anders als in 1.0–1.7; README sagt „load unchanged“ |
| B11 | Auffälligkeit | bestätigt | `wisentplugin.cpp:141`, `:155` | `reset()` leert nur die Trommel, nicht Netze, Halbbänder, Auge (CLAP: vollständiges Zurücksetzen) |
| B12 | Auffälligkeit | bestätigt | `wisentplugin.cpp:156`; `README-Wisent.txt:201` | Stereo-Eingang wird gemittelt, nicht summiert: nur ein Kanal belegt → −6,0 dB Aufnahmepegel |
| B13 | Auffälligkeit (Anzeige) | bestätigt (Rechnung) | `wisentgui.hpp:160`; `web/tonestack/wisent-echoreck/index.html:615` | „71 rpm“ passt nicht zum Kern (375 mm, 457 mm/s → 73,1 U/min; README: 0,82 s je Umdrehung) |
| B14 | Auffälligkeit (Doku) | bestätigt | siehe Abschnitt „Versionen/Doku“ | Kopfzeiten in drei Rundungen, Kommentar zur Latenz unvollständig, veraltete Angaben in Test/Prüfbild/Download-Seite |
| B15 | Auffälligkeit (GUI) | Code | `wisentplugin.cpp:199`, `:225`; `wisentgui.hpp:44`, `:59`, `:96–102` | Fenster ohne Timer des Hosts bleibt tot; Kopfknopf rastet anders als die Web-Seite nicht aufs Original; toter Code |
| B16 | Auffälligkeit | bestätigt | `wisentplugin.cpp:99` | `apply_configuration` wird auch im aktiven Zustand angenommen (CLAP: nur inaktiv) – folgenlos |

---

## Parameter: Liste, Nummern, Bereiche, Grundstellungen, Text, Stufen, Abgleich mit README und Web

### Takeaway
Die 25 Parameter sind eindeutig, stabil (nur hinten angehängt), stimmen in Bereich und Grundstellung mit README und Web-Seite überein, und Wert ↔ Text
läuft für alle vom Plugin erzeugten Texte rund (paramtext: 11 312 Werte ohne Abweichung). Schwächen gibt es nur an den Rändern: Bruchwerte bei gestuften
Parametern (B7) und eingetippte Texte außerhalb des Bereichs (B8). Einen 12-Stufen-Schalter gibt es im Plugin nicht (Tasten ECHO/REPEAT/SWELL und 2 × 4 Kopftasten) – das passt zum Gerät.

### Cited Findings
- Parameterliste (aus `./shelltest … desc` und `./plugtest … params`, Tabelle `PD[]` in [wisentplugin.cpp:37–47](engine/clap/wisentplugin.cpp)):

  | Nr. = id | Name | Bereich | Grundstellung | gestuft | Text |
  |---|---|---|---|---|---|
  | 0 | Input | 0…10 | 2.5 | – | `%.1f` |
  | 1 | Length of swell | 0…10 | 5 | – | `%.1f` |
  | 2 | Volume | 0…10 | 10 | – | `%.1f` |
  | 3 | Bass | 0…10 | 5 | – | `%.1f` |
  | 4 | Treble | 0…10 | 5 | – | `%.1f` |
  | 5 | Mode | 0…2 | 1 | ja (Echo/Repeat/Swell) | Name |
  | 6–9 | Playback head 1–4 | 0…1 | 0,1,0,0 | ja (Off/On) | Name |
  | 10–13 | Feedback head 1–4 | 0…1 | 0,1,0,0 | ja (Off/On) | Name |
  | 14 | Level (mV at 0 dBFS) | 20…2000 | 200 | – | `%.0f mV` |
  | 15 | Output (dB) | −24…24 | 0 | – | `%+.1f dB` |
  | 16 | Mains (drum speed) | 0…1 | 0 | ja (50 Hz/60 Hz) | Name |
  | 17 | Dry (trimmer TD) | 0…10 | 8.7 | – | `%.1f` |
  | 18 | Varispeed (mod) | 0.25…2 | 1 | – | `%.2fx` |
  | 19 | Wobble (worn drum) | 0…10 | 0 | – | `%.1f` |
  | 20–23 | Head 1–4 position (ms at 50 Hz) | 20…770 | 74.398…, 148.796…, 223.194…, 297.592… (= HEAD_MS0·k) | – | `%.1f` |
  | 24 | Head link (heads move together) | 0…1 | 0 | ja (Off/On) | Name |

  Flags: alle `CLAP_PARAM_IS_AUTOMATABLE`, benannte zusätzlich `IS_STEPPED | IS_ENUM` ([wisentplugin.cpp:68](engine/clap/wisentplugin.cpp)); `get_info(25)` und `get_value(25)` liefern false. **In Ordnung.**
- Nummern = Index, Reihenfolge 1.0: 0–16, 1.1: 17–18, 1.2: 19, 1.4: 20–23, 1.5: 24 (Kommentare [wisentplugin.cpp:41–46](engine/clap/wisentplugin.cpp)); die Ersatz-Aufzählung für `TS_NO_GUI` ([wisentplugin.cpp:13](engine/clap/wisentplugin.cpp)) ist gleich der in [wisentgui.hpp:38](engine/clap/wisentgui.hpp). **In Ordnung.**
- Abbildung auf den Kern ohne Versatz: Mode `lround` geklemmt 0…2 → `M_ECHO/M_REPEAT/M_SWELL` ([wisentplugin.cpp:60](engine/clap/wisentplugin.cpp), [wisent_core.hpp:59](engine/src/wisent_core.hpp)); `P_OUT1+k → s.out[k]` (untere Reihe), `P_FB1+k → s.fb[k]` (obere Reihe); MAINS `> 0.5 → 60 Hz` ([wisentplugin.cpp:135, 146](engine/clap/wisentplugin.cpp)); Kopfstellungen → `setHeads` (ms bei 50 Hz, [wisent_core.hpp:295–297](engine/src/wisent_core.hpp)). GUI: Tastencode 0–2 Mode, 10–13 Rückkopplung (y = WSHFB), 20–23 Wiedergabe (y = WSHOUT), 30 MAINS, 31 LINK ([wisentgui.hpp:104–107, 169](engine/clap/wisentgui.hpp)). Durch wisentguitest bestätigt (Klick obere Reihe Kopf 1 → Parameter 10, untere Reihe Kopf 3 → Parameter 8). **In Ordnung.**
- Grundstellungen gleich der Web-Seite: `KDEF = {input:2.5, swell:5, volume:10, bass:5, treble:5, level:200, out:0, dry:8.7, speed:1, wob:0, h1…h4: HEAD_MS0·1…4}`, `DEF = {mode:1, ho:[0,1,0,0], hf:[0,1,0,0], mains:0, link:0}` ([web/tonestack/wisent-echoreck/index.html:448–449](web/tonestack/wisent-echoreck/index.html)); gleich README (INPUT 2.5, VOLUME 10, LEVEL 200 mV, DRY 8.7, VARISPEED 1x, WOBBLE 0, Köpfe 74.4/148.8/223.2/297.6, LINK aus; [README-Wisent.txt:120–187](reaper-clap/README-Wisent.txt)). **In Ordnung.**
- `./paramtext ./Wisent_Echoreck.clap` → „25 Parameter, 11312 Werte – Text und Wert passen zusammen“, Rückgabe 0. **In Ordnung.**
- **B7 (Auffälligkeit, bestätigt):** Text rundet (`lround`, [wisentplugin.cpp:73](engine/clap/wisentplugin.cpp)), die Wirkung nimmt `> 0.5` ([wisentplugin.cpp:60, 135, 146](engine/clap/wisentplugin.cpp); GUI [wisentgui.hpp:91–93](engine/clap/wisentgui.hpp)); Werte werden weder aus Ereignissen ([wisentplugin.cpp:84](engine/clap/wisentplugin.cpp)) noch aus dem Zustand ([wisentplugin.cpp:113](engine/clap/wisentplugin.cpp)) auf ganze Stufen gerundet. Messung `./shelltest … half` (ECHO, DRY 0, nur Wiedergabekopf 1):
  `Kopf 1 = 0.5: Text 'On', Wert zurück 0.5, Echo-RMS −132.5 dB` gegen `Kopf 1 = 0.51: Text 'On', … −27.5 dB`. Ebenso `v2t(16, 0.5) = '60 Hz'` bei 50-Hz-Wirkung; ein Zustand mit `5=1.5` bleibt als 1.5 stehen (`get_value` liefert 1.5).
  Vorschlag: bei `d.names` den Wert beim Übernehmen runden (`std::round`) – in `apply_events`, `st_load`, `gui_setp` – dann stimmen Text, Wert und Wirkung überein.
- **B8 (Auffälligkeit, bestätigt):** [wisentplugin.cpp:76–79](engine/clap/wisentplugin.cpp) klemmt nicht und vergleicht Namen nur als Präfix mit Groß-/Kleinschreibung. `./shelltest … text`:
  `t2v(16,'50') = 1, 50` · `t2v(16,'60Hz') = 1, 60` · `t2v(14,'2 V') = 1, 2` · `t2v(14,'0.2 V') = 1, 0.2` · `t2v(5,'3') = 1, 3` · `t2v(0,'11') = 1, 11` · `t2v(5,'echo') = 0` · `t2v(6,'on') = 0` · `t2v(6,'Onx') = 1, 1` · `t2v(15,'- 3 dB') = 0`.
  Folge: wer bei MAINS „50“ eintippt, bekommt (nach dem Klemmen im Host) 60 Hz. Das Geschwister FakeEi klemmt und sucht den besten Namen ([fakeeiplugin.cpp:79–86](engine/clap/fakeeiplugin.cpp)).
  Vorschlag: Ergebnis auf `[lo, hi]` klemmen, Namen ohne Rücksicht auf Groß-/Kleinschreibung, bei MAINS die Zahlen 50/60 und bei LEVEL die Einheit V erkennen.
- Kosmetik: `v2t(15, −0.04) = '-0.0 dB'` neben `'+0.0 dB'`; `tsnum::rnd` (für genau diesen Fall gedacht, [numtext.hpp:23–26](engine/clap/numtext.hpp), Funktion in Zeile 26) wird im Wisent nicht benutzt. **Auffälligkeit, gering.**
- Kopfstellung als Text „74.4“ ist nicht die Grundstellung 74.398249…; eingetippt ergibt das einen um 1,7 µs verschobenen Kopf (kein ganzzahliges Vielfaches mehr, also nicht mehr „bitgleich Original“, [wisent_core.hpp:295–296](engine/src/wisent_core.hpp)). Praktisch unhörbar. **Auffälligkeit, gering.**

### Inferences
- LINK (24) ist als automatisierbarer Parameter geführt, wirkt aber nur auf die Bedienung der Oberfläche ([wisentplugin.cpp:46–47](engine/clap/wisentplugin.cpp)) – gewollt und dokumentiert, kein Fehler.
- Die README nennt dieselben Namen und Bereiche wie `PD[]`; Abweichungen nur bei den gerundeten Kopfzeiten (siehe Versionen/Doku).

### Gaps
- Verhalten der Parametertexte im VST3-/AU-Wrapper (normierte Werte, Stufenzahl) nicht geprüft: kein VST3-/AU-Bau in dieser Umgebung.

---

## Zustand speichern/laden

### Takeaway
Der Zustand ist Text („Nummer=Zahl“ je Zeile, `%.17g`), also ohne Annahmen zu Bytefolge oder Wortgröße; Rundlauf, ältere Fassungen 1.1–1.5 und
unbekannte Nummern funktionieren, und kein fehlerhafter Zustand führte zu Absturz oder Zugriff außerhalb der Grenzen. Es gibt aber kein Kenn- oder
Versionsfeld, Müll wird als gültig angenommen (B9), und ein Zustand von 1.0 klingt seit 1.8 anders (B10).

### Cited Findings
- Format: [wisentplugin.cpp:104–105](engine/clap/wisentplugin.cpp) schreibt 25 Zeilen in `char buf[1024]` (gemessen 205 Bytes in Grundstellung, höchstens etwa 25 × 28 Bytes – reicht), Dezimalzeichen wird auf „.“ gebracht (`tsnum::fixDot`). Laden: [wisentplugin.cpp:109–115](engine/clap/wisentplugin.cpp), höchstens 65 536 Bytes, leerer Zustand → false, Werte geklemmt, nicht endliche verworfen, fehlende Nummern → Grundstellung, danach `dirty` und `params.rescan(VALUES)`. **In Ordnung.**
- `./shelltest … state`: Rundlauf mit 25 Zufallswerten, gelesen in 7-Byte-Stücken: „load=1, abweichende Werte 0 von 25, params.rescan-Aufrufe 1“. **In Ordnung (bestätigt).**
- Ältere Fassungen (nachgebildet als Zustände mit 17/19/20/24/25 Zeilen): 1.1 → DRY/VARISPEED übernommen, WOBBLE 0, Köpfe Original, LINK 0; 1.2/1.3 → dazu WOBBLE; 1.4 → dazu Köpfe 100/200/300/400; 1.5–1.9 → dazu LINK. **In Ordnung (bestätigt)** – wie README Zeilen 36–60.
- Neuere Fassung (zusätzliche Nummern 25, 26, 999, −1): „load=1, abweichend 0“ – unbekannte Nummern werden überlesen. **In Ordnung (bestätigt).**
- Fehlerhafte Zustände (19 Fälle: leer, 1 Byte, nur Zeilenenden, 3000 Bytes Binärmüll, 70 000 Bytes, NaN/Inf/1e999, außerhalb des Bereichs, abgeschnitten, CRLF, ohne Zeilenende, Leerzeichen, doppelte Nummern, Null-Bytes, 500-stellige Zahlen …): kein Absturz, alle Werte danach im Bereich; „leer“ und „70000 Bytes“ → load=0, alle anderen load=1. **In Ordnung** hinsichtlich Speichersicherheit (bestätigt; ohne ASan-Bau des Plugins).
- **B9 (Auffälligkeit, bestätigt):** `std::atoi` ohne Prüfung ([wisentplugin.cpp:113](engine/clap/wisentplugin.cpp)):
  `"abc=5\nversion=3\n"` → INPUT = 3; `"=7\n"` → INPUT = 7; `"4294967296=6\n4294967297=7\n"` → INPUT = 6, SWELL = 7 (Überlauf von `atoi` ist zudem undefiniertes Verhalten);
  „ein Byte“, „nur Zeilenenden“, „Binärmüll“ → load=1 und alle Parameter auf Grundstellung. Ein Lesefehler des Hosts (`read` < 0) wird wie Dateiende behandelt ([wisentplugin.cpp:109](engine/clap/wisentplugin.cpp)).
  Vorschlag: Nummer mit `strtol` und Endzeiger lesen (nur Ziffern, 0 ≤ id < P_COUNT), mindestens eine gültige Zeile verlangen, sonst false; bei `r < 0` false; wünschenswert eine Kennzeile (z. B. `wisent=1`), die beim Laden geprüft, von alten Fassungen aber überlesen wird.
- **B10 (Auffälligkeit, bestätigt):** Zustand wie 1.0 (Nummern 0–16) → „… 8.7 1 0 74.3982 …“, also DRY 8,7. In 1.0–1.7 entsprach der feste bzw. voreingestellte Trimmer 6,7; seit 1.8 ist die Grundstellung 8,7 ([wisentplugin.cpp:41](engine/clap/wisentplugin.cpp), [wisent_core.hpp:37–38](engine/src/wisent_core.hpp)). Die README verspricht für 1.0-Projekte „load unchanged“ ([README-Wisent.txt:60](reaper-clap/README-Wisent.txt)) und nennt bei 1.8 nur Projekte „saved with DRY 6.7“ ([README-Wisent.txt:19](reaper-clap/README-Wisent.txt)) – 1.0-Projekte enthalten Nr. 17 nicht und wechseln stillschweigend auf 8,7 (Echo 4 dB leiser gegen trocken).
  Vorschlag: fehlt Nr. 17 (und 18), DRY = 6,7 setzen, oder den Satz in der README berichtigen.
- Laden im Hauptfaden bei laufendem Audio: nur `std::atomic<double>`-Schreibzugriffe und `dirty` ([wisentplugin.cpp:51, 113–115](engine/clap/wisentplugin.cpp)); rtcheck-Phase `zustand_laden_parallel`: `nan=0`, `cpu_over100=0`. **In Ordnung.**
- README: „A project saved with one format does not load its settings into the other“ ([README-Wisent.txt:67–68](reaper-clap/README-Wisent.txt)) – Folge des Wrappers, nicht geprüft.

### Inferences
- Tasten- und Kopfstellungen werden wie alle Parameter als Zahl gespeichert und wiederhergestellt; nach dem Laden gleiten die Köpfe (0,15 s) und Regler zum Ziel, weil `st_load` nur `dirty` setzt – beim Laden im inaktiven Zustand übernimmt `activate` die Werte sofort ([wisentplugin.cpp:135](engine/clap/wisentplugin.cpp)).
- Dezimalkomma: `tsnum::parse` nimmt „.“ und „,“ ([numtext.hpp:14–22](engine/clap/numtext.hpp)); `t2v('-3,5 dB') = −3.5` bestätigt.

### Gaps
- Deutsches Gebietsschema nicht prüfbar (`locale -a` kennt nur C/C.utf8/POSIX); `fixDot` nur am Code geprüft.
- Zustände echter alter Plugin-Dateien (1.0 … 1.8) lagen nicht vor; nachgebildet nach dem heutigen Format, das laut Quelltext-Kommentaren seit 1.0 unverändert ist.

---

## Threads, Echtzeit, Lebenszyklus, Ports, Sonderfälle in process()

### Takeaway
Die gemeinsam benutzten Daten sind sauber getrennt (Parameter und Merker als `std::atomic`, Oberfläche unter eigenem Mutex), und alle geprüften
Sonderfälle von `process()` laufen fehlerfrei und bitgleich. Zwei echte Fehler stecken im Lebenszyklus: WOBBLE geht nach erneutem Aktivieren verloren (B1),
und nicht endliche oder riesige Eingangswerte vergiften den Kern bis zur nächsten Aktivierung (B2).

### Cited Findings
- **B1 (Fehler, bestätigt):** `pl_activate` legt einen neuen Kern an und übergibt Einstellung, Netzfrequenz, Pegel, Varispeed und Köpfe, aber nicht WOBBLE, und setzt `dirty` nicht ([wisentplugin.cpp:134–137](engine/clap/wisentplugin.cpp)). `setWobble` steht nur in `follow()` ([wisentplugin.cpp:145–146](engine/clap/wisentplugin.cpp)), und `follow()` läuft nur bei `dirty` oder noch gleitenden Reglern ([wisentplugin.cpp:162](engine/clap/wisentplugin.cpp)). Beim allerersten Aktivieren ist `dirty` wahr (Anfangswert, [wisentplugin.cpp:51](engine/clap/wisentplugin.cpp)); nach einem `process` ist es verbraucht, und der neue Kern einer zweiten Aktivierung startet mit `wob = 0` ([wisent_core.hpp:185, 194](engine/src/wisent_core.hpp)).
  `./shelltest … react` (48 kHz, nur Echo, 1 kHz; A = frisch mit WOBBLE 10, B = WOBBLE 10 → ein Lauf → deactivate/activate, C = frisch mit WOBBLE 0):
  ```
  WOBBLE-Wert Instanz B nach Reaktivierung: 10
  max |A-B| ab 1 s: 0.191   max |B-C| ab 1 s: 2.7e-06   max |A-C| ab 1 s: 0.191
  1.25-1.50 s  RMS A -30.3 dB  B -23.6 dB  C -23.6 dB      (A schwankt −24,3 … −30,3 dB, B und C konstant −23,6 dB)
  B nach Anfassen von OUTPUT: 2.25 s RMS -29.1 dB           (Wobble ist wieder da)
  ```
  Betroffen: jeder Wechsel von Abtastrate oder Puffergröße und jeder Host, der das Plugin neu aktiviert, sofern WOBBLE > 0 – der Parameter zeigt weiter seinen Wert, der Klang ist der von WOBBLE 0.
  Vorschlag: in `pl_activate` nach `init` `pl->core->setWobble(pl->val[P_WOB].load() / 10); pl->outG = …;` oder schlicht `pl->dirty = true;` setzen.
- **B2 (Fehler/Robustheit, bestätigt):** Der Eingang wird ungeprüft in den Kern gegeben ([wisentplugin.cpp:156](engine/clap/wisentplugin.cpp)); abgefangen wird nur ein nicht endlicher Ausgangswert ([wisentplugin.cpp:163](engine/clap/wisentplugin.cpp)). `./shelltest … edge`:
  ```
  ein Abtastwert nan im Eingang bei 0,5 s: … RMS vorher −15.1 dB, 0,6–1 s −999 dB, 3–4 s −999 dB
      nach reset(): −999 dB      nach deactivate/activate: −15.1 dB
  ein Abtastwert inf …: gleich
  ein Abtastwert 1e+30 …: 0,6–1 s 341.4 dB, 3–4 s 182.8 dB;  nach reset(): 114.9 dB;  nach deactivate/activate: −15.1 dB
  ```
  Ein NaN eines vorgeschalteten Plugins schaltet den Wisent also stumm, bis der Host ihn neu aktiviert; ein riesiger endlicher Wert kommt als riesiger endlicher Ausgang durch (die Prüfung `isfinite` greift nicht). FakeEi behandelt nicht endliche Eingangswerte als Stille ([fakeeiplugin.cpp:175](engine/clap/fakeeiplugin.cpp), Kommentar „Eingang; nicht endliche Werte (Fehler im Host) als Stille“).
  Vorschlag: Eingang je Abtastwert prüfen und begrenzen (z. B. nicht endlich → 0, Betrag auf einige 10 begrenzen), Ausgang begrenzen, und bei nicht endlichem Kernausgang den Kern neu einschwingen (oder zumindest in `reset()`), siehe B11.
- **B11 (Auffälligkeit, bestätigt):** `reset()` setzt nur `fresh` ([wisentplugin.cpp:141](engine/clap/wisentplugin.cpp)); `fresh` leert nur die Trommel ([wisentplugin.cpp:155](engine/clap/wisentplugin.cpp), [wisent_core.hpp:234](engine/src/wisent_core.hpp)). Netzzustände (Kondensatoren), Halbbandfilter, `g5b`, Auge bleiben. CLAP verlangt in `reset` „a full reset of the processing state“ ([plugin.h:83–89](engine/third_party/clap-1.2.2/include/clap/plugin.h)). Beleg: nach NaN hilft `reset()` nicht (oben).
- **B5 (Auffälligkeit, bestätigt):** Ereignisse werden alle am Blockanfang übernommen ([wisentplugin.cpp:149](engine/clap/wisentplugin.cpp), `apply_events` ohne `header.time`); die 32-Abtastwerte-Schritte des Gleitens beginnen in jedem Block neu ([wisentplugin.cpp:162](engine/clap/wisentplugin.cpp)). `./shelltest … glide`:
  ```
  OUTPUT −24 dB als Ereignis bei Abtastwert 400 eines 512er-Blocks: Verhältnis Ausgang/Referenz im Bereich 100–390: 0.063   (wirkt also schon ab Blockanfang)
  DRY 8,7 → 0; Zeit bis 10 %:  Block 512: 52.0 ms, 64: 52.0 ms, 32: 52.0 ms, 48: 39.5 ms, 16: 26.0 ms, 1: 1.8 ms
  max. Abweichung gegen Block 32: 64: 0, 512: 0, 48: 0.046, 16: 0.0816, 1: 0.192
  ```
  Bei Blockgrößen, die kein Vielfaches von 32 sind, gleiten die Regler schneller (und es wird öfter neu übersetzt, siehe B6); das Ergebnis einer Automation hängt damit von der Puffergröße ab. FakeEi teilt den Block an den Ereignissen ([fakeeiplugin.cpp, `take_params`/`apply_one`](engine/clap/fakeeiplugin.cpp)).
  Vorschlag: Restzähler der 32er-Schritte über Blockgrenzen mitführen; Ereignisse nach `header.time` in Teilblöcken anwenden.
- **B6 (Auffälligkeit, Code; als offen bekannt):** `follow()` ruft bei jeder Stufe des Gleitens `core->apply()` → `buildRec`/`buildPb` + `compile` (Vektoren, Zeichenketten, Matrizen: Speicheranforderungen) im Audio-Faden ([wisentplugin.cpp:145](engine/clap/wisentplugin.cpp), [wisent_core.hpp:298, 266](engine/src/wisent_core.hpp)); `emit_gui` sperrt in jedem Block `std::mutex qm` ([wisentplugin.cpp:87](engine/clap/wisentplugin.cpp)), den der GUI-Faden während `deque::push_back` hält ([wisentplugin.cpp:180, 183](engine/clap/wisentplugin.cpp)) – mögliche Prioritätsumkehr. In `docs/PROJEKTSTAND.md:492` als „Nicht gemacht (gering oder optional): Speicheranforderung beim Netzneubau im Audiofaden (Cultec, Viereck, Wisent)“ vermerkt.
  Messung `./rtcheck … 2 256`: in allen Phasen `nan=0`, `cpu_over100=0`; Rechenzeit je Block höchstens 55 % (192 kHz), beim parallelen Laden des Zustands 40 % statt etwa 20–25 % in Ruhe. Die Überschreitungen in Wanduhrzeit (`over100` bis 49, `max` bis 622 %) stammen vom gleichzeitig mitbenutzten 2-Kern-Rechner und sagen hier nichts aus.
  Vorschlag: `try_lock` statt `lock` im Audio-Faden (oder verriegelungsfreie Warteschlange); Netzneubau nur wenn nötig bzw. vorgerechnet.
- Gemeinsame Daten: `val[]`, `dirty`, `fresh`, `active`, `load`, `eye`, `sleeping` sind `std::atomic` ([wisentplugin.cpp:51–52](engine/clap/wisentplugin.cpp)); `cur`, `outG`, `quiet` benutzt nur der Audio-Faden (und `activate`, wenn nicht gerechnet wird); die Oberfläche hängt an `gm` (rekursiver Mutex), der Zeitgeber nimmt ihn nur mit `try_to_lock` ([wisentplugin.cpp:210, 250](engine/clap/wisentplugin.cpp)). Bedienung an der Oberfläche und Automation im selben Block: beide schreiben `val[]`, der letzte gewinnt; die GUI-Änderung geht mit Geste (begin/value/end) an den Host ([wisentplugin.cpp:179–184, 86–91](engine/clap/wisentplugin.cpp)). **In Ordnung.**
- Sonderfälle, `./shelltest … edge` (Vergleich je mit frischer Instanz, 256er-Blöcke, Grundstellung):
  `process vor activate: Status 1, Ausgang 0` · `Blocklänge 0: Status 1, OUTPUT danach 6` (Ereignis wird übernommen) · `Blockgröße 100 / 1 gegen 256: max. Abweichung 0` · `Blockgröße 4096 bei max_frames 64: 0` (Puffer wird nachgezogen, [wisentplugin.cpp:153](engine/clap/wisentplugin.cpp) – dann mit Speicheranforderung) · `mono rein, stereo raus: 0, links/rechts 0` · `stereo rein, mono raus: 0` · `in-place: 0` · `64-Bit-Puffer: 0` · `ohne Eingangs-Port: Status 1, Ausgang 0` · `Eingang mit 0 Kanälen: Spitze 6.31e-06` (nur Drahtrauschen) · `Ereignisse NaN/1e9/−1e9/Nummer 99/Inf: INPUT 2.5, SWELL 10, VOLUME 0, MODE 1` (verworfen bzw. geklemmt) · `flush bei inaktivem Plugin: INPUT 7`. **In Ordnung (bestätigt).**
- Ports: ein Ein- und ein Ausgang, Grundstellung je stereo, über configurable-audio-ports 1→1, 1→2, 2→1, 2→2 ([ports.hpp:7–18](engine/clap/ports.hpp), [wisentplugin.cpp:96–101](engine/clap/wisentplugin.cpp)). `./shelltest … ports`: die vier Kombinationen `can=1 apply=1`, 3→2, 0→2, 2→6 (Surround) abgelehnt. **In Ordnung.** `process` richtet sich nach der Kanalzahl der übergebenen Puffer, nicht nach der Konfiguration.
- **B16 (Auffälligkeit, bestätigt):** „im aktiven Zustand: apply=1“ – CLAP erlaubt `apply_configuration` nur inaktiv ([configurable-audio-ports.h, „[main-thread && !active]“](engine/third_party/clap-1.2.2/include/clap/ext/configurable-audio-ports.h)); folgenlos, weil die Rechnung die Puffer zählt. Vorschlag: bei `active` false zurückgeben.
- **B12 (Auffälligkeit, bestätigt):** Stereo wird gemittelt (`x / nc`, [wisentplugin.cpp:156](engine/clap/wisentplugin.cpp)): „Stereo-Eingang nur links belegt: RMS −22.78 dB gegen beide Kanäle gleich −16.78 dB“. Die README sagt „a stereo input is summed“ ([README-Wisent.txt:201](reaper-clap/README-Wisent.txt)). Eine Mono-Quelle auf nur einem Kanal einer Stereospur trifft die Trommel 6 dB leiser. Vorschlag: README „averaged“ oder Hinweis; alternativ Summe mit −3 dB.
- Deskriptor nennt das Merkmal `mono` ([wisentplugin.cpp:263](engine/clap/wisentplugin.cpp)), die Ports stehen in Grundstellung auf stereo – uneinheitlich, ohne bekannte Folge. **Auffälligkeit, gering.**
- Bypass: kein Bypass-Parameter (`CLAP_PARAM_IS_BYPASS` kommt nicht vor) – der Host überbrückt selbst; die Latenz von 3 Abtastwerten gleicht er dann aus. **In Ordnung** (kein Fehler, nur Feststellung).
- Schlafen: Eingang < 1e-6 und Ausgang < 3e-4 für eine Umdrehung + 2 s → Ausgang genau 0, Trommel geleert ([wisentplugin.cpp:157–160, 168–169](engine/clap/wisentplugin.cpp)); im Ausklang-Test sichtbar („Spitze letzte Sekunde −999 dBFS“). Die Schwelle misst nach OUTPUT; bei OUTPUT −24 dB schläft das Plugin entsprechend früher. **In Ordnung**, Rückgabe immer `CLAP_PROCESS_CONTINUE`.
- Aktivieren dauert 0,14–0,40 s im Hauptfaden (shelltest latency, rtcheck `activate@…`), bei allen Raten von 22,05 bis 384 kHz erfolgreich. **In Ordnung.**

### Inferences
- B1 trifft nur WOBBLE: alle anderen Größen aus `follow()` werden in `activate` gesetzt (Einstellung, Drehzahl, Köpfe, `vin`) oder überdauern in der Plugin-Struktur (`outG`).
- Die Abhängigkeit von der Blockgröße (B5) betrifft nur Übergänge; im eingeschwungenen Zustand ist die Rechnung bei jeder Blockgröße bitgleich (bestätigt für 1, 100, 256, 4096).

### Gaps
- Kein ThreadSanitizer-/ASan-Lauf des Plugins (clapstress nur im normalen Bau: 3 Runden, „0 nicht-endliche Ausgabewerte“).
- Kanalzahlen in VST3 und AU ergeben sich aus dem Wrapper (aus configurable-audio-ports); nicht gebaut, nicht geprüft.
- Längster Block beim Verstellen jedes Parameters (`plugtest perf`) nicht gemessen.

---

## Latenz und Ausklang

### Takeaway
Die gemeldete Latenz ist nach `activate` bei jeder Rate gleich der des Kerns und passt zur Messung (3 / 0 / 8 / 22 Abtastwerte). Vor `activate` meldet
das Plugin immer 3 und teilt dem Host eine Änderung nie mit (B4). Der Ausklang wird gemeldet und bei schwingender Schleife als unendlich, ist aber in
REPEAT/SWELL mit kleinem LENGTH OF SWELL zu kurz (B3).

### Cited Findings
- `g_latency` gibt `core->lat` zurück, ohne Kern die Konstante 3 ([wisentplugin.cpp:240](engine/clap/wisentplugin.cpp)); der Kern setzt 3 (bis unter 88 kHz), 0 (88–176,4 kHz), 8 (ab 176,4 kHz), 22 (ab 352,8 kHz) ([wisent_core.hpp:281, 305–306, 325](engine/src/wisent_core.hpp)).
- Messung `./shelltest … latency` (ECHO, Wiedergabeköpfe aus → nur trockener Weg; Gauß-Puls, Kreuzkorrelation; Laufzeit gegen 96 kHz als Bezug mit Latenz 0):

  | Rate | gemeldet vor / nach activate | gemessen gegen 96 kHz |
  |---|---|---|
  | 22 050 | 3 / 3 | 139,3 µs = 3,07 |
  | 44 100 | 3 / 3 | 69,5 µs = 3,07 |
  | 48 000 | 3 / 3 | 63,9 µs = 3,07 |
  | 64 000 | 3 / 3 | 47,9 µs = 3,07 |
  | 87 999 | 3 / 3 | 34,8 µs = 3,06 |
  | 88 000, 88 200, 96 000, 176 399 | 3 / 0 | 0 (alle −28,8 µs absolut, gleich) |
  | 176 400 | 3 / 8 | 46,1 µs = 8,13 |
  | 192 000 | 3 / 8 | 42,3 µs = 8,12 |
  | 352 800 | 3 / 22 | 63,5 µs = 22,4 |
  | 384 000 | 3 / 22 | 58,3 µs = 22,4 |

  Die gemeldete Latenz stimmt nach `activate` überall auf unter einen halben Abtastwert. **In Ordnung (bestätigt).** README Zeilen 201–204 nennt dieselben Zahlen.
- **B4 (wahrscheinlich Fehler, gering):** In allen Läufen „latency.changed 0, request_restart 0“. CLAP: Latenz darf sich nur in `activate` ändern, der Host wird über `clap_host_latency.changed` unterrichtet; `get` gilt nur aktiv/beim Aktivieren ([latency.h:11–23](engine/third_party/clap-1.2.2/include/clap/ext/latency.h)). Ein CLAP-Host, der sich daran hält, liest nach `activate` und bekommt den richtigen Wert. Der VST3-Wrapper gibt vor dem Aktivieren 0 zurück und löst beim Aktivieren `kLatencyChanged` aus (clap-wrapper 806bba0, `src/wrapasvst3.cpp:409–422` und `:229–235`) – VST3 ist damit abgedeckt. Der AUv2-Wrapper reicht `latency->get` jederzeit durch (`src/wrapasauv2.cpp:948–956`) und meldet Änderungen nur auf `latency_changed()` (`:1335–1337`): liest ein AU-Host die Latenz vor dem Initialisieren oder behält er sie über einen Ratenwechsel, steht dort 3 statt 0/8/22 Abtastwerte.
  Vorschlag: in `pl_activate` nach `init` die zuletzt gemeldete Latenz mit `core->lat` vergleichen und bei Abweichung `host->get_extension(CLAP_EXT_LATENCY)->changed(host)` rufen. Kommentar [wisentplugin.cpp:3](engine/clap/wisentplugin.cpp) („ab 88,2 kHz 0“) um 8/22 ergänzen.
- Ausklang: [wisentplugin.cpp:244–247](engine/clap/wisentplugin.cpp). REPEAT/SWELL mit LENGTH OF SWELL ≥ Schwelle − 0,02 (ein Rückkopplungskopf, `loopThreshold` über der Geschwindigkeit) → `UINT32_MAX` (CLAP: ≥ INT32_MAX = unendlich, [tail.h:11–16](engine/third_party/clap-1.2.2/include/clap/ext/tail.h); VST3-Wrapper → `kInfiniteTail`, `wrapasvst3.cpp:425–437`; AU: Abtastwerte/Rate, also rund 24,9 Stunden bei 48 kHz). **In Ordnung.**
- Messung `./shelltest … tail` (0,1 s Tonimpuls 1 kHz, 48 kHz):

  | Einstellung | gemeldet | gemessen |
  |---|---|---|
  | Grundstellung (REPEAT, 5, Kopf 2) | 6,09 s | über −60 dB re Spitze bis 1,89 s |
  | ECHO, Kopf 4 | 0,40 s | danach höchstens −56,4 dB (Löschrest der nächsten Umdrehung) |
  | **REPEAT, SWELL 0, Kopf 4 (Wiedergabe + Rückkopplung)** | **0,40 s** | **danach noch −22,2 dB re Spitze; über −60 dB bis 1,18 s** |
  | REPEAT, SWELL 0, Kopf 2 | 0,40 s | danach −37,6 dB; über −60 dB bis 0,95 s |
  | REPEAT, 6 / 7,5, alle vier Rückkopplungsköpfe | 10,2 / 19,6 s | 1,25 / 1,66 s (kein Aufschwingen) |
  | REPEAT, 8,6, Kopf 2 | 29,4 s | 14,1 s |
  | SWELL, 5 | 6,09 s | 1,62 s |
  | ECHO, VARISPEED 0,25, HEAD 4 = 770 ms | 3,18 s | 3,08 s |
  | REPEAT, 9 | ohne Ende | – |

- **B3 (wahrscheinlich Fehler, bestätigt):** Der Zuschlag für Wiederholungen ist `30·(sw/thr)³` und damit bei LENGTH OF SWELL 0 gleich 0 – die README sagt aber selbst, dass es in REPEAT immer eine zweite Wiederholung bei etwa −15 dB gibt ([README-Wisent.txt:127–129](reaper-clap/README-Wisent.txt)). Mit spätem Kopf liegt sie (und die dritte) hinter dem gemeldeten Ende. Ein Host, der nach dem Ausklang abschaltet oder beim Rendern abschneidet, schneidet hörbare Wiederholungen ab.
  Vorschlag: Sockel für REPEAT/SWELL von einigen Durchläufen des spätesten eingeschalteten Kopfs (z. B. Laufzeit × 60 dB / Dämpfung je Durchlauf, bei SWELL 0 also × 4) zusätzlich zum bisherigen Term.
- Das Plugin ruft `clap_host_tail.changed` nie (Zähler 0), obwohl der Ausklang von sechs Parametern abhängt. **Auffälligkeit, gering** (Hosts fragen in der Regel je Block bzw. beim Anhalten).

### Inferences
- In ECHO hängt der Term `0.4 / speed` nicht an der Netzfrequenz ([wisentplugin.cpp:247](engine/clap/wisentplugin.cpp)); er ist dadurch bei 60 Hz nur großzügiger, nie zu kurz.
- Mit mehreren Rückkopplungsköpfen schwingt die Schleife in den gemessenen Fällen nicht früher (die Köpfe belasten sich über die 100-kΩ-Summierung gegenseitig); die Schwelle „ein Kopf“ ist dort auf der sicheren Seite.

### Gaps
- Ob Logic/auval die Latenz vor dem Initialisieren liest, ist nicht geprüft (kein Mac); B4 ist deshalb in der Wirkung nur vermutet.
- Schwelle des Aufschwingens bei verschobenen Köpfen oder mehreren Köpfen nahe 8,7–10 nicht ausgemessen.

---

## Oberfläche, Geometrie, GUI-Test

### Takeaway
`wisentguitest` läuft ohne Bildschirm unter Xvfb durch (alle 31 Prüfungen „ok“, Rückgabe 0), die erzeugte Geometrie ist aktuell (Neuerzeugung
bytegleich), Trefferflächen überschneiden sich nicht, Zeiger und Schalterstellungen passen zum Wert. Gefunden wurden nur Kleinigkeiten (B13, B15).

### Cited Findings
- `xvfb-run … ./wisentguitest ./Wisent_Echoreck.clap ./wisentgui.png` → „GUI x11: 1“, „Größe 1640 x 264“, 31 × „ok“, „alle Prüfungen bestanden“, 3,6 s. Bild gesichtet: Frontplatte, Tasten, Zeiger, Kippschalter (MAINS oben = 60 Hz, LINK unten = aus) und Streifen stimmen mit den Parameterwerten überein. **In Ordnung (bestätigt).**
- `xvfb-run … ./clapstress ./Wisent_Echoreck.clap 3` → „Runde 1…3 ok“, „fertig: 0 nicht-endliche Ausgabewerte“, Rückgabe 0 (Öffnen/Schließen bei laufendem Audio, Zufallsklicks). **In Ordnung (bestätigt).**
- Geometrie: `engine/gen/wisentgeo.json` ist nicht leer, sondern eine einzige Zeile ohne Zeilenende (1242 Bytes; daher „0 Zeilen“). `python3 engine/tools/wisent_panel.py <Scratch-Baum>` erzeugt `wisentgeo_gen.h`, `wisentgeo.json` und `wisentpanel.jpg` **bytegleich** zu den eingecheckten; `wisentpanel_jpg.h` enthält genau die Bytes der JPEG-Datei (99 290), das Bild ist 2850 × 240 wie `WSW`/`WSH` ([wisentgeo_gen.h:2](engine/gen/wisentgeo_gen.h)). **In Ordnung (bestätigt).**
- Reihenfolge der Knöpfe: `KPARAM` ([wisentgui.hpp:40](engine/clap/wisentgui.hpp)) = Reihenfolge `KNOBS` im Zeichenskript ([wisent_panel.py:18–21](engine/tools/wisent_panel.py)) = `WSKNOB` ([wisentgeo_gen.h:3](engine/gen/wisentgeo_gen.h)). **In Ordnung.**
- Trefferflächen (aus den Zahlen gerechnet): Knopf 1,3 × Radius ([wisentgui.hpp:166](engine/clap/wisentgui.hpp)) → 39 px bei Abstand 120, 32,5 px bei den Kopfknöpfen mit Abstand 90; LINK/MAINS Kreis 40 px ([wisentgui.hpp:107](engine/clap/wisentgui.hpp)): HEAD 4 endet bei 1942,5, LINK beginnt bei 1955, LINK endet 2035, DRY beginnt 2091, OUTPUT endet 2649, MAINS beginnt 2695; Betriebstasten ±40 × ±20 um y 76/128/180 (Lücke 12); Kopftasten ±31 bei Abstand 80, Reihen y 100 ± 18 und 172 ± 18. Keine Überschneidung. **In Ordnung.**
- Kennlinien der Knöpfe: `knob01` und `fromKnob` sind zueinander invers (LEVEL logarithmisch 20…2000, VARISPEED logarithmisch 0,25…2, HEAD linear 20…770 auf 0,5 ms), Zeiger −150° … +150° wie die Skala im Zeichenskript, goldene Marke der Köpfe bei (HEAD_MS0·k − 20)/750, „1ד bei log 4 / log 8 ([wisentgui.hpp:43–45, 145–146](engine/clap/wisentgui.hpp), [wisent_panel.py:55–57, 67–71](engine/tools/wisent_panel.py)). Mausrad ±2 % des Wegs bewegt jeden Knopf an jeder Stelle (keine toten Stellen durch die Rundung; im Test: OUTPUT +1 dB, LEVEL 219 mV, DRY 8,5, VARISPEED 1,04, HEAD 4 312,5). **In Ordnung.**
- Gesten: Ziehen sendet begin/…/end; bei LINK bleiben die vier Gesten trotz nur eines Merkers `gestId` paarig (jede neue Geste schließt die vorige, übrige Werte werden einzeln geklammert; [wisentplugin.cpp:179–184](engine/clap/wisentplugin.cpp), [wisentgui.hpp:181](engine/clap/wisentgui.hpp)); `g_destroy` schließt eine offene Geste ([wisentplugin.cpp:202](engine/clap/wisentplugin.cpp)). **In Ordnung** (am Code geprüft).
- Lebensdauer: `g_destroy` meldet den Zeitgeber ab, zerstört Fenster und Flächen; `pl_destroy` tut dasselbe, falls der Host `gui.destroy` auslässt, und schließt die eigene X-Verbindung; `on_timer` prüft `pl->gui` und nimmt den Mutex nur mit `try_to_lock` ([wisentplugin.cpp:121–132, 202–207, 250–251](engine/clap/wisentplugin.cpp)); X-Fehler der eigenen Verbindung werden abgefangen ([x11safe.hpp](engine/clap/x11safe.hpp)). clapstress (mehrfaches Öffnen/Schließen) ohne Befund. **In Ordnung.**
- Größe: Grundbreite 1640, Höhe aus dem Seitenverhältnis (264), 700…2600 breit; unter Linux keine Skalierung (`set_scale` false), unter Windows Gerätepixel mit `guiScale` ([wisentplugin.cpp:212–227](engine/clap/wisentplugin.cpp)). **In Ordnung** (Windows/macOS nur gelesen).
- **B13 (Auffälligkeit, bestätigt durch Rechnung):** Streifen zeigt `71.0 * rel()` U/min ([wisentgui.hpp:160](engine/clap/wisentgui.hpp); ebenso die Web-Seite `Math.round(71 * rel())`, `index.html:615`). Der Kern rechnet mit Umfang 0,375 m und 0,457 m/s ([wisent_core.hpp:173](engine/src/wisent_core.hpp)) → 60 · 0,457 / 0,375 = 73,1 U/min; die README nennt 0,82 s je Umdrehung ([README-Wisent.txt:177](reaper-clap/README-Wisent.txt)) = 73,2 U/min. 71 U/min wären 0,845 s. Vorschlag: 73 (oder aus `circ`/`v` rechnen).
- **B15 (Auffälligkeiten, Code):**
  - `g_create` gibt true zurück, auch wenn der Host kein timer-support anbietet oder `register_timer` scheitert ([wisentplugin.cpp:199](engine/clap/wisentplugin.cpp)); dann pumpt niemand die X-Ereignisse – das Fenster bleibt leer und reagiert nicht. Vorschlag: false zurückgeben oder zusätzlich posix-fd-support nutzen.
  - Ein Kopfknopf rastet beim Ziehen/Mausrad nicht auf das Original ein: `fromKnob` rundet auf 0,5 ms ([wisentgui.hpp:44](engine/clap/wisentgui.hpp)), das Original (74,398… ms) ist so nicht erreichbar, nur per Doppelklick; die Web-Seite rastet innerhalb ±0,25 ms ein (`fromK`, `web/tonestack/wisent-echoreck/index.html:465`). Bedienung also verschieden; „bitgleich zum Original“ gibt es im Plugin nach einer Bewegung nur über den Doppelklick.
  - `g_resize_hints` meldet als Höhe des Seitenverhältnisses `(uint32_t)TOTALH` = 458 statt 458,5 ([wisentplugin.cpp:225](engine/clap/wisentplugin.cpp), [wisentgui.hpp:42](engine/clap/wisentgui.hpp)); gegen `adjust_size` höchstens 1 Bildpunkt Unterschied.
  - Toter Code seit dem Wegfall des Wert-Popups: `knobText` ([wisentgui.hpp:96–102](engine/clap/wisentgui.hpp)) wird nirgends aufgerufen, `showTip` nur gesetzt und in die Signatur geschrieben ([wisentgui.hpp:59, 194–199, 202](engine/clap/wisentgui.hpp)).
  - `loadImg` prüft das Ergebnis von `stbi_load_from_memory` nicht ([wisentgui.hpp:63–66](engine/clap/wisentgui.hpp)); unkritisch, weil das Bild eingebettet und (siehe oben) gültig ist.
  - Empfindlichkeit beim Ziehen: voller Weg = 250 Frontplatten-Bildpunkte, bei 1640 px Fensterbreite also etwa 144 Bildschirmpunkte, bei 700 px nur 61 ([wisentgui.hpp:197](engine/clap/wisentgui.hpp)) – bei kleinem Fenster recht grob.
- wisentguitest selbst: Kommentar „Kippschalter 2125/128“ ([wisentguitest.cpp:61](engine/tests/wisentguitest.cpp)) ist veraltet (MAINS liegt bei 2735, LINK bei 1995; der Test klickt richtig auf 2735). Alle Ereignisse tragen dieselbe Zeit 1000 – der Doppelklick-Test prüft also nicht die Zeitschwelle von 0,35 s. **Auffälligkeit, gering.**

### Inferences
- Die Neuzeichen-Signatur nimmt Parameter mit vier gültigen Stellen (`%.4g`, [wisentgui.hpp:202](engine/clap/wisentgui.hpp)); kleinere Änderungen (unter einem Zeigerbildpunkt) lösen kein Neuzeichnen aus – ohne sichtbare Folge.

### Gaps
- Echte Anzeige, HiDPI, Windows- und Mac-Ansicht (`winview.cpp`, `macview.mm`) nicht ausgeführt.
- Verhalten bei einem Host ohne timer-support nicht nachgestellt (nur am Code).

---

## Versionen, Doku, Paketierung, VST3-Einstieg

### Takeaway
Die Versionsnummer 1.9 steht überall gleich, weil alle Stellen sie aus `TS_VERSION` ableiten oder (README, Seiten, Projektstand) übereinstimmend nennen; die Einträge
für Bau und Pakete sind vollständig und in sich stimmig. Auffällig sind nur Textstellen (B14).

### Cited Findings
- `#define TS_VERSION "1.9"` ([wisentplugin.cpp:5](engine/clap/wisentplugin.cpp)) → Deskriptor (`./plugtest … params`: „… 1.9“), Streifen „PLUGIN VERSION 1.9“ (Prüfbild), `scripts/versions.sh` → `WISENT=1.9`, Tag `…_wisent-1.9_…`; CMake liest dieselbe Zeile ([engine/vst3/CMakeLists.txt:147, 165](engine/vst3/CMakeLists.txt)); README „Version 1.9“ ([README-Wisent.txt:2](reaper-clap/README-Wisent.txt)); Download-Seite „Wisent_Echoreck_CLAP-1.9.zip … Version 1.9“ ([web/tonestack/plugins/index.html:135–136](web/tonestack/plugins/index.html)); Startseite „Wisent Echoreck 1.9“ ([web/tonestack/index.html:119](web/tonestack/index.html)); `docs/PROJEKTSTAND.md:289` „Wisent 1.9“. **In Ordnung.**
- Paketierung: `scripts/plugins.txt:16` (`Wisent_Echoreck|WISENT|README-Wisent.txt|wisent|…`), AU-Kennung `WSEC` gleich in [CMakeLists.txt:165](engine/vst3/CMakeLists.txt), `mac/package.sh:8` und `mac/LIESMICH-Mac.txt:126`; Paketkennung `de.tonestack.wisent.component/.vst3` in `mac/make_pkg.sh:73, 159, 197–198`; CI-Schleifen (`plugins.yml:45, 118, 259, 274`) und `scripts/linux-tests.sh:6, 20–27, 40` enthalten den Wisent. **In Ordnung** (gelesen, nicht ausgeführt).
- VST3-Einstieg [wisent_entry.cpp:1–8](engine/vst3/wisent_entry.cpp): verweist auf `wisent_entry_init/deinit/factory`, die `wisentplugin.cpp:273–276` unter `TONESTACK_CLAP_FIRST` bereitstellt (gesetzt in [CMakeLists.txt:81](engine/vst3/CMakeLists.txt)); gleiche Bauart wie die Geschwister. **In Ordnung.**
- Warnungen: `g++ -Wall -Wextra` meldet in `wisentplugin.cpp` (Zeilen 67, 72, 77, 81, 137, 190, 232, 246, 262, 266), `wisentgui.hpp` (107, 206) und den Hilfsdateien nur `-Wmisleading-indentation` – Folge des einzeiligen Stils („if (…) return; weiter“), an jeder Stelle nachgelesen: gewollt. `clang++ -Wall -Wextra -fsyntax-only`: keine Warnung außerhalb von third_party. **In Ordnung.**
- **B14 (Auffälligkeiten, Doku/Text):**
  - Kopfzeiten in drei Rundungen: Deskriptor „74, 148, 222, 296 ms“ ([wisentplugin.cpp:264](engine/clap/wisentplugin.cpp)) und Startseite ([web/tonestack/index.html:101](web/tonestack/index.html)); README „74, 148, 222 and 297 ms“ ([README-Wisent.txt:92](reaper-clap/README-Wisent.txt)); README „74 / 149 / 223 / 298 ms“ ([README-Wisent.txt:42](reaper-clap/README-Wisent.txt)); genau 74,4 / 148,8 / 223,2 / 297,6. Richtig gerundet wäre 74 / 149 / 223 / 298.
  - Kopfkommentar [wisentplugin.cpp:3](engine/clap/wisentplugin.cpp): „Latenz: 3 … bis 48 kHz, ab 88,2 kHz 0“ – es fehlen 8 (ab 176,4 kHz) und 22 (ab 352,8 kHz); die Grenze liegt im Code bei 88 000 Hz, nicht „bis 48 kHz“.
  - README „Projects saved with 1.0 load unchanged“ ([README-Wisent.txt:60](reaper-clap/README-Wisent.txt)) – siehe B10; „a stereo input is summed“ – siehe B12.
  - Die Neuerungen von 1.9 in der README („values derived in the parameter text (dBu, Hz, decay …)“, [README-Wisent.txt:4–6](reaper-clap/README-Wisent.txt)) sind der gemeinsame Text aller Plugins; der Wisent hat keine solchen abgeleiteten Angaben und klemmt eingetippte Werte gerade nicht (B8).
  - Download-Seite: Beschreibung des Wisent-Plugins nennt DRY, VARISPEED, LEVEL, OUTPUT, 50/60 Hz, aber nicht WOBBLE, HEAD 1–4 und LINK ([web/tonestack/plugins/index.html:134](web/tonestack/plugins/index.html)).
  - Mac-Prüfbild wird mit `17=6.7` gerendert ([mac/test/run.sh:35, 54](mac/test/run.sh)) – die Grundstellung vor 1.8.
  - `mac/welcome.html:31` zählt beim Entfernen die Dateien nur bis „Wisent_Echoreck.*“ auf (Viereck, Cultec, SVT-3PRO, FakeEi fehlen) – betrifft den Wisent nicht, fiel beim Suchen auf.

### Inferences
- Da `versions.sh`, CMake und die Oberfläche dieselbe Quelle lesen, kann die Nummer nur in den von Hand gepflegten Texten (README, Seiten, Projektstand) abweichen; dort stimmt sie.

### Gaps
- `engine/verify.sh` (Vergleich mit `dist/`) nicht gelaufen: braucht den vollständigen Bau in `engine/build` und Pakete in `dist/`; im Checkout nicht vorhanden und nicht in den Scratch-Ordner umleitbar.
- `packaging/linux` und `engine/win` enthalten keinen Wisent-eigenen Eintrag (grep ohne Treffer); die Namen kommen dort aus `scripts/plugins.txt` bzw. CMake – nicht ausgeführt.

---

## Ausdrücklich geprüft und in Ordnung (Zusammenfassung)

- Parameternummern eindeutig und stabil, Bereiche/Grundstellungen = README = Web-Seite; paramtext ohne Abweichung.
- Zuordnung Tasten/Köpfe/Betriebsart/Netzfrequenz zum Kern ohne Versatz (Code und GUI-Test).
- Zustand: Rundlauf, stückweises Lesen, Dezimalkomma, CRLF, unbekannte Nummern, Fassungen 1.1–1.5; 19 fehlerhafte Zustände ohne Absturz; Größenbegrenzung 65 536; leerer Zustand abgelehnt; `params.rescan` nach dem Laden.
- `process`: vor `activate`, Länge 0, Blockgrößen 1/100/256/4096 (bitgleich), größer als `max_frames`, mono/stereo in allen Kombinationen, in-place, 64 Bit, ohne Eingang, NaN/Inf/außerhalb in Ereignissen, `flush` inaktiv.
- Latenz nach `activate` = Kern = Messung bei 13 Raten; Ausklang unendlich über der Schwelle.
- wisentguitest (31/31) und clapstress unter Xvfb; rtcheck ohne nicht endliche Werte, Rechenzeit unter 100 %.
- Geometrie und Bild aktuell (Neuerzeugung bytegleich), Trefferflächen überschneidungsfrei, Kennlinien der Knöpfe invers.
- Version 1.9 einheitlich; Bau-, Paket- und CI-Einträge vollständig; VST3-Einstieg passend; keine Warnung, die auf einen Fehler deutet.
