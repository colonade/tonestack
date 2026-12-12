# Akai MFC42: Messplan am Original

Der Schaltplan (SCHALTPLAN.md) legt die Analogteile fest. Was die Firmware entscheidet, steht nirgends und wird gemessen:
Reglerwert → Steuerspannung (Cutoff, Resonanz, Pegel, PAN, Distortion, Phaser), LFO- und Hüllkurvenformen, Zeiten, Aktualisierungstakt.
Fast alles lässt sich per MIDI-CC fernsteuern und automatisch auswerten.

CC-Nummern laut CC-Tabelle der Bedienungsanleitung (S. 19): CUTOFF 17/18, RESONANCE 19/20, LEVEL 21/22, DEPTH 23, RATE 24, L-R PHASE 25, PAN 26,
A/D/S/R 49–52, PHASER SPEED/DEPTH 53/54, DISTORTION OUTPUT 55, LFO an 82, WAVE 83, ENVELOPE an 84, PHASER an 92, DISTORTION an 93.
Vor der ersten Messung mit Messung 11 gegenprüfen.

## Aufbau
- Audio-Interface: Ausgang → MFC42 MONO IN bzw. STEREO IN (Klinke), MFC42 OUTPUT L/R → Interface-Eingänge. Kein Limiter, keine Effekte.
- MIDI: DAW → MFC42 MIDI IN; MFC42 MIDI OUT → DAW (für Messung 11). MIDI-Kanal am Gerät notieren.
- Bezug: einmal Interface-Ausgang direkt auf Interface-Eingang aufnehmen (gleiche Pegelstellungen), damit Pegel in dBu umgerechnet werden können.
- Analoge Regler (nicht per MIDI, Testmodus 2-2 bestätigt): INPUT (MONO und STEREO), MAIN VOLUME, EQ LOW/HIGH, PHONES. Für alle Messungen:
  EQ beide Mitte (Rastung prüfen), MAIN VOLUME voll, INPUT so, wie in der Messung angegeben, Stellungen fotografieren.
- Gerät 30 min warm laufen lassen, dann das Auto-Tuning nach der Bedienungsanleitung ausführen. Raumtemperatur notieren.
- Abtastrate 96 kHz, 24 Bit. Jede Messung als eigene WAV-Datei, Dateiname = Messnummer.

## Messungen
1. **Cutoff-Kennlinie (Selbstoszillation)**: kein Eingangssignal, MONO 2 Pole LP, RESONANCE CC 19 = 127, LEVEL CC 21 = 100.
   CC 17 = 0, 1, 2 … 127, je 1 s. Auswertung: Frequenz je Schritt. Wiederholen für STEREO (CC 18/20/22) und mit 4 und 8 Polen.
   Wichtig: Schwingt das Filter auch im Bass (CUTOFF unter etwa 35, unter 140 Hz)? Im Modell nicht (Laufzeit der Bauteile geschätzt 1 MHz); bei welcher RESONANCE
   setzt die Schwingung je CUTOFF ein, wie schnell schwingt sie an?
2. **Cutoff ohne Resonanz (Übertragungsfunktion)**: Eingang Sinus-Gleitton 10 Hz – 40 kHz (−20 dBu), RESONANCE 0, CC 17 = 0, 16, 32 … 127 und 127.
   Für LP, HP, BP, Notch und 2/4/8 Pole. Auswertung: f0, Güte, Verstärkung je Einstellung → Vergleich mit dem Zellenmodell.
3. **Resonanz-Kennlinie**: CC 17 = 64 fest, CC 19 = 0, 8, 16 … 127, Gleitton wie 2. Auswertung: Güte je Wert, Schwelle der Selbstoszillation,
   Amplitude der Schwingung. Bei 4 und 8 Polen: wirkt die Resonanz je Zelle oder gesamt?
4. **Pegel und PAN**: Sinus 1 kHz −20 dBu, Filter offen (LP, CC 17 = 127, RESONANCE 0). CC 21/22 = 0 … 127 (Schritte 8), CC 26 = 0 … 127.
5. **Distortion**: Sinus 100 Hz und 1 kHz, Pegel −30 … +10 dBu in 2-dB-Schritten, Distortion an, CC 55 = 0, 32, 64, 96, 127,
   dazu LEVEL CC 21 = 32, 64, 127 (laut Handbuch bestimmen INPUT und LEVEL den Grad). Einmal kalt (nach dem Einschalten) und warm.
6. **Phaser**: rosa Rauschen oder wiederholte kurze Gleittöne (50 ms), PHASER an, CC 53 (SPEED) = 0, 32, 64, 96, 127, CC 54 (DEPTH) = 0, 64, 127,
   je 20 s. Auswertung: Lage der Kerben über der Zeit (Zahl der Stufen, Bereich, LFO-Form und -Takt).
   Dazu Pegel an/aus: Sinus 1 kHz und 10 kHz, −20 dBu, CC 54 = 0, PHASER per CC 92 an und aus (Modell nach Scan: etwa +9 dB im breiten Band beim Einschalten,
   Polarität umgekehrt). Bereich der Allpass-Frequenz: Kerben bei 0,41 und 2,41 × f_AP bei CC 54 = 0 und 127 (Modell: etwa 340 Hz … 2 kHz).
7. **LFO**: Resonanz 127 (schwingt, kein Eingang), CC 17 = 64, LFO an, DEPTH CC 23 = 127 und 32, Wellenform Dreieck/Rechteck/Sägezahn/Zufall
   (CC 83), RATE CC 24 = 0, 32, 64, 96, 127; außerdem Tempo 120 BPM mit jedem BEAT-Wert. Auswertung: Tonhöhe über der Zeit = LFO-Form.
   Stereo mit L-R PHASE CC 25 = 0, 64, 127 (beide Ausgänge aufnehmen).
8. **Hüllkurve**: wie 7, ENVELOPE an, A/D/S/R (CC 49–52) je 0, 32, 64, 96, 127 einzeln bei den anderen auf 64; Auslösen per Note-On und zyklisch.
   Dazu: TRIGGER kurz (unter 50 ms) und lang drücken – endet die Hüllkurve beim Loslassen auch im Attack? Neustart bei null oder vom aktuellen Wert?
   Rechteck- und Zufallswelle: springt die Steuerspannung hart oder wird sie geglättet?
9. **Stufen und Takt**: wie 1, aber CC 17 in 10 s langsam von 40 auf 90 und dann ein Sprung 40 → 90. Auswertung: Stufen der Tonhöhe,
   Aktualisierungstakt und Glättung der Steuerspannung (Halteglied 0,1 µF).
10. **Rauschen, Maximalpegel, EQ**: Stille aufnehmen (alle Einstellungen aus 2, LP offen); Sinus 1 kHz bis 1 % Klirr; EQ LOW und HIGH je links,
    Mitte, rechts mit Gleitton bei offenem Filter. INPUT-Regler: Stellungen 0, 5, 10 mit 1 kHz.
11. **MIDI OUT**: Jeden Regler und jede Taste einmal bewegen, MIDI aufzeichnen. Klärt CC 89 (BEAT-Werte), fehlende CCs und den Wertebereich.
12. **Phaser-Pegel (ab FakeEi 1.5)**: Filter aus (Poltasten aus, ROUTING ST), PHASER an, SPEED 0, DEPTH 0 und 127; Sinus 200 Hz, 1 kHz und 3 kHz
    an der Stereo-Klinke je mit −30, −20, −14, −10, −6 und 0 dBu, dazu dasselbe mit PHASER aus. Auswertung: Klirrfaktor je Pegel mit und ohne Phaser.
    Das Modell sagt 1 % Klirr mit Phaser schon bei etwa −10 bis −4 dBu (abhängig von der Frequenz); bleibt das Original darunter, ist der Pegel an
    der Allpasskette im Gerät niedriger oder R336 („1.2K“/„12K“) legt die Allpass-Frequenzen anders.

## Optional, nur mit geöffnetem Gerät (Netzspannung! Nur wer das sicher kann)
- Steuerspannungen direkt am Ausgang der Halteglieder (NJM4558 neben C211–C214 usw.) mit dem Multimeter: VCF CUTOFF1 bei CC 17 = 0, 32, 64, 96, 127.
  Ersetzt die Umrechnung aus 1 und zeigt Versatz und Auto-Tuning-Korrektur.
- Fotos der Platinen mit lesbaren Aufdrucken (für 30K/33K und andere unsichere Werte).

## Was ich vorbereite
Testsignale (WAV), MIDI-Dateien mit den CC-Abläufen je Messung und ein Auswerteskript (Frequenz, Güte, Kennlinien).
