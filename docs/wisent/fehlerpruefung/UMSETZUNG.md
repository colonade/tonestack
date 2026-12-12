# Wisent Echoreck: Umsetzung der Fehlerprüfung in Plugin 1.10

Der Nutzer wollte alle Befunde des Berichts (`BERICHT.md`) auf einmal umgesetzt haben. Diese Datei sagt je Befund, was in 1.10 geändert ist und welche Prüfung es belegt (`engine/tests/wisenttest.cpp`, Teilprüfung in Klammern; `engine/tests/wisentwasm.js` für den WebAssembly-Kern). Die Reihenfolge folgt der Empfehlung des Berichts.

## Befunde F1–F16

| Nr. | Umsetzung in 1.10 | Beleg |
|---|---|---|
| F1 | Wiedergabekopf mit Verlustwiderstand (zusammen mit F15); das Wiedergabenetz rechnet mit derselben Rate wie die Aufnahme (bis 48 kHz doppelt), Halbbänder nur an Ein- und Ausgang; `Net1::response` wertet bei der verzerrten Frequenz fs/π·tan(π·f/fs) aus | `rate`: Varispeed 2, LENGTH OF SWELL 0 klingt bei 44,1 / 48 / 96 kHz mit etwa −17 dB/s ab; trocken und Echo bei 1 / 10 / 15 kHz zwischen den Raten auf 0,2 dB gleich |
| F2 | Eingang: nicht endlich → 0, Betrag höchstens 100 FS; Löser: NaN gilt als Fehlschlag (`DK_NANSAFE`, nur Wisent; andere Plugins bitgleich); ein nicht endlicher Ausgang holt den Ruhezustand zurück (`Core::rest`) | `nan`: NaN, ±Inf und 1e30 im Signal, Ausgang bleibt endlich, danach normaler Pegel |
| F3 | Abgleich in `Core::init` mit fester Bezugseinstellung (`refSetting`: Regler Grundstellung, TD 0,87, alle Kopftasten aus), danach die gewünschte Einstellung | `dc`: andere Einstellung beim Einrichten (alle Tasten, INPUT 10, VOLUME 0, SWELL) ergibt dieselben Abgleichwerte, Echo danach 0,0000 dB Unterschied |
| F4 | Gleitzähler über Blockgrenzen (Plugin und WebAssembly), Ereignisse zu ihrer Zeit im Block, Tasten sofort; Regler ändern nur Widerstandswerte im bestehenden Netz (`dk::InPlace`, Rang-1-Korrekturen, ohne Speicheranforderung) | `inplace`: Matrizen gegen neu übersetzt bis 3e-11 relativ, 0 Speicheranforderungen in `apply`, `tick` und `rest` |
| F5 | Pegelangleich der Seite nur nachgeführt, solange Eingang anliegt; Grenze ±12 dB | `wisent-worklet.js` |
| F6 | „hold“ aus der Schleife über alle gedrückten Rückkopplungsköpfe und alle Frequenzen (`ws_loop`, `Core::loopMax`), Ausklang aus der Summe der Schleifenbeträge; beim Start am Anfang der Datei `{reset: true}` an Worklet und Rechen-Thread (`ws_reset` → `Core::rest`) | `wisentwasm.js`: `ws_loop`, `ws_reset` |
| F7 | `pl_activate`: WOBBLE sofort, `dirty = true` | Plugin |
| F8 | Trommel führt den Ort der Spur mit (aufsummierter Weg je Wert); jeder Kopf und der Löschmagnet suchen ihre Stelle | `speed`: Schwenk 0,25 → 2 und zurück, Köpfe bis 770 ms: Leserate = v(jetzt)/v(Aufnahme) auf 0,1 %, nie rückwärts |
| F9 | `Core::rest()` (Netze, Übergaben, Halbbänder, Trommel, Auge) für reset/start/Schlaf im Plugin und `ws_reset` | `nan`: Neubeginn nach Ton mit Rückkopplung, danach unter −100 dBFS |
| F10 | wie F1 (beide Netze dieselbe Rate, Halbbänder aus der Rückkopplung genommen) | `rate` |
| F11 | Abbruchgrenze im Aufnahmenetz 1e-7 V (`Core::TOLREC`, auch ab dem zweiten Durchgang) | `tol`: Rest bei LEVEL 20 mV 0,37 % (−80 dBFS) und 0,07 % (−60 dBFS); vorher 320 % und 6,5 % |
| F12 | WOBBLE (Abstand und Leiern) gleitet in etwa 0,1 s; LEVEL gleitet im Kern (20 ms), OUTPUT im Plugin und in der Seite (20 ms) | `glide`: größter Schritt beim Sprung 0 → 10 wie im ruhigen Lauf |
| F13 | Ausklang: ohne Rückkopplungskopf wie ECHO, sonst Sockel von fünf Umläufen des spätesten Rückkopplungskopfs; Schwellentabelle je Zahl der gedrückten Köpfe (Originalstellung genau, sonst Schranke); Hinweistext nennt Kopfzahl und WOBBLE 0; Schleifenanzeige der Seite als Summe der gedrückten Köpfe | `thr`, `table` |
| F14 | `wisentwasm.js` mit DRY 0,87 und in `scripts/linux-tests.sh` (gegen den in die Seite eingebetteten Kern); `wisenttest` ratenfest (Sekunden, Raten aus dem Kern), Grenzen für alle Teilprüfungen; `wisenttest ci` in der CI bei 48, 44,1, 96 und 192 kHz; neue Teilprüfungen `rate`, `nan`, `speed`, `glide`, `inplace`, `tol`, `table` | `wisenttest ci` bei 22,05 bis 192 kHz bestanden |
| F15 | Wiedergabekopf 0,9 H, 650 Ω, 68 kΩ parallel zur Induktivität (Annahme; Resonanz etwa 10,6 kHz, höchstens +3,5 dB an H); Aufnahmekopf 0,3 H; Abstand neu abgeglichen (33 µm bei 443,8 mm/s, Echo bis 8 kHz wie 1.9 auf 0,3 dB) | `pattern`, `rate` |
| F16 | Feste Abweichung der Kopflagen 2, 3, 4 um +0,10 / −0,05 / +0,07 mm (Annahme); TF 0,40: ein Kopf schwingt ab 8,0 (Handbuch „8 oder 9“), mehrere Köpfe früher (zwei je nach Paar ab 6,8 bis 7,4, alle vier ab 6,8). Kriterium für mehrere Köpfe: die Summe der Schleifen schneidet die reelle Achse rechts von 1 | `thr`: Schwelle aus `loopMax` im Zeitbereich bestätigt (0,03 darunter abklingend, 0,03 darüber wachsend; ein, zwei und vier Köpfe) |

## Auffälligkeiten aus den Abschnitten

- Eingang: `Parts::rsh`, `va3`, `ia3` entfernt; INPUT-Stufen bleiben (0,01 je Schritt).
- Mischer: Eingangskapazität von V5B (36,4 pF) im Wiedergabenetz.
- Aufnahme: magisches Auge aus der Spannung an R1/TM (vor der Entzerrung), 47 ms Anstieg, 0,1 s Abfall; V6B im Text genannt.
- Trommel: FIR-Fenster wächst bei langsamer Trommel bis ±4,8 ms; Gleichlauf als Schwankung der Bahngeschwindigkeit; 443,8 mm/s, 33,02 mm, 0,845 s; Taumel-Kern bis 200 Breiten statt Normierung (Begründung in `wisent_core.hpp`); der zusätzliche Abtastwert der Trommel ist weg; `read()` schützt sich selbst (endlich, Mindestabstand); Kopfstellung gleitet bei langsamer Trommel langsamer.
- Wiedergabe: Cgk in den vier Stufen; Kommentar zu den Pegeln berichtigt.
- Matrix: Hinweis zur Nebenkopplung der oberen Tasten in ECHO (Seite).
- V3A: Frequenzgang-Anzeige bei der Abtastrate des Klangs gerechnet (verzerrte Frequenz); V3A rechnet bei 44,1/48 kHz mit doppelter Rate.
- Ausgang: trockenes Signal als Quelle mit dem Innenwiderstand des Abgriffs TD; Bypass der Seite mit der Polarität des Geräts; Schlafschwelle wandert mit LEVEL und OUTPUT.
- Rechenkern: `init` prüft die Rate (8 bis 800 kHz, sonst 48 kHz); Speicheranforderungen nur noch beim Einrichten.
- Plugin: gestufte Parameter gerundet (0,5 wirkt wie angezeigt); `text_to_value` ohne Groß-/Kleinschreibung, abgekürzt, geklemmt, „2 V“ = 2000 mV; Zustand streng (`strtol`, Müll abgelehnt); Zustände von 1.0 mit DRY 6,7; `try_lock` statt Warten im Audio-Faden; `latency.changed` in `activate`; `apply_configuration` nur inaktiv; Kopfknöpfe rasten aufs Original; Drehzahl in der Anzeige aus den Trommeldaten (71 U/min, 443,8 mm/s); ohne Timer des Hosts pumpt das Fenster über `posix-fd-support`.
- Web: Muster mit Ereignisgrenze 40 000 und Hinweis „gekürzt“; erstes Echo nach Zeit; Download rechnet nur einen Kanal, ohne Kopie des Eingangs, abbrechbar; keine zweite Klanginstanz im Hauptthread; Legende des Echomusters in der Kompaktansicht.

## Bewusst nicht geändert (dokumentiert)

- Stereo-Eingang wird gemittelt (wie bisher; Text berichtigt).
- Regler gleiten weiter in Schritten von 0,01 (INPUT oben bis 3,6 % Pegelsprung je Schritt, Zipper-Seitenbänder −45 bis −52 dB); die Schrittweite ist jetzt bei jeder Blockgröße gleich.
- Umschalten der Tasten mit Signal springt wie am Gerät (Kontakte).
- Rückweg Echo → Mischpunkt → TD → INPUT nicht im Modell (zwei Teilnetze); im Text genannt.
- Gitterstrom von V5B ohne Rückwirkung, Gitteranlauf der Kopfstufen, Anlaufvorspannung V4A: innerhalb der Planunsicherheit, nicht geändert.
- Die Invertierung des trockenen Signals ist planrichtig und bleibt; Hinweis für Parallelbetrieb in README.
- Kopfdaten (F15) und Kopflagen (F16) bleiben Annahmen, bis es Messungen an einem PE 603 T gibt.

## Dokumentation

Alle Zeilen der Tabelle „Dokumentations- und Textfehler gesammelt“ sind in `SCHALTPLAN.md`, `README-Wisent.txt`, den Kommentaren von `wisent_core.hpp`, `wisentplugin.cpp`, `wisentgui.hpp`, den Seiten (`wisent-echoreck/index.html`, Übersicht, Plugins-Seite), `wisent-worklet.js`, `wisentguitest.cpp` und `mac/test/run.sh` berichtigt.
