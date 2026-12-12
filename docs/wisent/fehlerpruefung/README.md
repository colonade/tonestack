# Wisent Echoreck: Fehlerprüfung (Stand Plugin 1.9)

Unabhängige Prüfung des Nachbaus des Binson Echorec PE 603 T auf Fehler, je Bauteilgruppe getrennt, dazu Rechenkern, Plugin-Hülle, Web-Fassung und ein Abgleich mit Quellen zum Original.

Geprüfter Stand: Commit `333bf00` (Plugin 1.9). Die Wisent-Dateien sind bis `13befba` unverändert. Bei der Prüfung wurde am Code nichts geändert; dieser Ordner enthält nur die Ergebnisse.

## Inhalt

- `BERICHT.md`: zusammengeführter Bericht. 16 Befunde F1–F16 nach Schwere mit Datei:Zeile, Zahlenbeleg, Folge und Korrekturvorschlag; danach je Bauteilgruppe ein Abschnitt, gesammelte Text- und Dokumentationsfehler, Lücken der Prüfung und eine empfohlene Reihenfolge der Korrekturen.
- `notizen/`: die zwölf Einzelprüfungen, auf denen der Bericht beruht.
- `UMSETZUNG.md`: was davon in Plugin 1.10 umgesetzt ist, mit den Prüfungen, die es belegen (Stand nach der Prüfung, kein Teil der Prüfung).

| Datei | Gegenstand |
|---|---|
| `01_original_binson_pe603t.md` | Quellen zum Original, Abgleich mit SCHALTPLAN.md |
| `02_eingang_v4a.md` | Eingang, V4A, Trimmer TD, INPUT-Zweig |
| `03_mischer_v5.md` | Mischer V5A/V5B |
| `04_aufnahme_v6a.md` | Aufnahmeverstärker V6A, Aufnahmekopf, Vormagnetisierung |
| `05_trommel_koepfe.md` | Trommel, Köpfe, FIR, Löschrest, Drehzahl, WOBBLE, HEAD |
| `06_wiedergabe_v1_v2.md` | Wiedergabestufen V1A/V1B/V2A/V2B |
| `07_schaltermatrix_schleife.md` | Schaltermatrix, Betriebsarten, Rückkopplung, Schwellentabelle |
| `08_v3a_klangregelung_volume.md` | V3A, Klangregelung, VOLUME |
| `09_ausgang_v4b_abgleich.md` | Ausgang V4B, Trocken-Übergabe, Abgleich |
| `10_rechenkern_tests.md` | Überabtastung, Abtastraten, Löser, Prüfprogramme |
| `11_plugin_clap_vst3_gui.md` | Plugin-Hülle CLAP/VST3, Oberfläche, Zustand |
| `12_web_wasm.md` | Webseite, Worklet, WebAssembly-Anbindung |

## Zum Lesen

- Die schwersten bestätigten Fehler sind F1 (Kopfresonanz rutscht bei 44,1/48 kHz in den Hörbereich, REPEAT schwingt bei Varispeed 2 schon bei LENGTH OF SWELL 0), F2 (NaN/Inf am Eingang), F3 (Abgleich in `Core::init` hängt von der Einstellung beim Einrichten ab) und F4 (Gleitzeit hängt von der Blockgröße ab).
- F1 wurde nach der Prüfung ein zweites Mal im Zeitbereich nachgestellt: 44,1 kHz −3,2 dBFS Dauerton bei 16,4 kHz, 48 kHz −3,0 dBFS bei 17,4 kHz, 96 kHz Abklingen auf −96 dBFS. F2, F3, F4 und F7 sind zusätzlich am Quelltext nachgelesen.
- F15 (Kopfinduktivität) und F16 (mehrere Rückkopplungsköpfe schwingen nicht) lassen sich ohne Messung an einem Gerät nicht entscheiden.
- Die Notizen nennen Messprogramme unter `/home/claude/scratch/…`. Diese liegen nicht im Repository; die Messungen sind in den Notizen so beschrieben, dass sie sich nachbauen lassen.
- Zehn der zwölf Prüfungen haben gegen `docs/wisent/SCHALTPLAN.md` geprüft, zwei zusätzlich gegen die öffentliche Plankopie des SMEM-Museums. Es gab keinen Lauf in einem echten Host oder Browser und keinen Mac-, AU-, VST3- oder WebAssembly-Bau.
