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
   Dazu (ab FakeEi 1.6) die Phase des Bandpasses gegen den Tiefpass bei gleicher Eckfrequenz (Stereo L BP, Stereo R LP, beide Ausgänge aufnehmen):
   das Modell rechnet nach dem Datenblatt (SSM2164 mit Strom-Spannungs-Wandler invertiert) BP = −(ω/s)·HP, bis 1.5 +(ω/s)·HP.
3. **Resonanz-Kennlinie**: CC 17 = 64 fest, CC 19 = 0, 8, 16 … 127, Gleitton wie 2. Auswertung: Güte je Wert, Schwelle der Selbstoszillation,
   Amplitude der Schwingung. Bei 4 und 8 Polen: wirkt die Resonanz je Zelle oder gesamt?
4. **Pegel und PAN**: Sinus 1 kHz −20 dBu, Filter offen (LP, CC 17 = 127, RESONANCE 0). CC 21/22 = 0 … 127 (Schritte 8), CC 26 = 0 … 127.
   PAN-Gesetz (ab FakeEi 1.6 linear, −6 dB in der Mitte; bis 1.5 gleiche Leistung, −3 dB): 1 kHz an MONO IN, Mono-LEVEL 127, PAN 64, L und R gegen
   denselben Pegel über die Stereo-Klinke. Zusätzlich Testmodus 2-3 laut Service Manual nachstellen: −16 dBs an der MONO- und an der L/MONO-Klinke,
   Soll −10 ± 2 bzw. −3 ± 2 dBs (Modell linear −8,6 dBs, gleiche Leistung −5,6 dBs).
   Treppen der Pegel-VCAs (ab 1.6 gleiten sie über einen Takt): CC 21 schnell von 127 auf 51 und Sprung 127 → 64 bei 1234 Hz und 100 Hz; Störlinien im
   Auffrischtakt, Klick beim Sprung?
5. **Distortion**: Sinus 100 Hz und 1 kHz, Pegel −30 … +10 dBu in 2-dB-Schritten, Distortion an, CC 55 = 0, 32, 64, 96, 127,
   dazu LEVEL CC 21 = 32, 64, 127 (laut Handbuch bestimmen INPUT und LEVEL den Grad). Einmal kalt (nach dem Einschalten) und warm.
   Rückkopplung von IC19 („1??K“, im Modell 100K): Kleinsignalverstärkung der Distortion bei sehr kleinem Pegel, unter dem Einsatz der Dioden (etwa 25 mV
   Spitze am Bus), gegen dieselbe Messung mit Distortion aus, DISTORTION OUTPUT 127: Modell mit 100K +25,7 dB, mit 150K +29,2 dB, mit 180K +30,8 dB.
   Schalten: CC 93 an/aus bei Stille und mit Ton (Knacken? Das Modell blendet nacheinander aus und ein); CC 55 schnell drehen (Treppen?).
6. **Phaser**: rosa Rauschen oder wiederholte kurze Gleittöne (50 ms), PHASER an, CC 53 (SPEED) = 0, 32, 64, 96, 127, CC 54 (DEPTH) = 0, 64, 127,
   je 20 s. Auswertung: Lage der Kerben über der Zeit (Zahl der Stufen, Bereich, LFO-Form und -Takt).
   Dazu Pegel an/aus: Sinus 1 kHz und 10 kHz, −20 dBu, CC 54 = 0, PHASER per CC 92 an und aus (Modell nach Scan: etwa +9 dB im breiten Band beim Einschalten,
   Polarität umgekehrt; unter 100 Hz nur +3,3 … +3,8 dB, deshalb auch 50 Hz). Bereich der Allpass-Frequenz: Kerben bei 0,41 und 2,41 × f_AP bei
   CC 54 = 0 und 127 (Modell ab 1.6: 346 Hz … 2,06 kHz, Steuerstrom linear in der DAC-Spannung über IC21/R391). Verlauf der Kerben über der Zeit: linear oder
   exponentiell in der Frequenz? Bei SPEED 127 (Modell 10 Hz) prüfen, ob das untere Ende angehoben ist: C178 10 µF hält den Steuerstrom unten träge
   (Modell ab 1.6: unteres Ende 438 Hz statt 346 Hz).
7. **LFO**: Resonanz 127 (schwingt, kein Eingang), CC 17 = 64, LFO an, DEPTH CC 23 = 127 und 32, Wellenform Dreieck/Rechteck/Sägezahn/Zufall
   (CC 83), RATE CC 24 = 0, 32, 64, 96, 127; außerdem Tempo 120 BPM mit jedem BEAT-Wert. Auswertung: Tonhöhe über der Zeit = LFO-Form.
   Stereo mit L-R PHASE CC 25 = 0, 64, 127 (beide Ausgänge aufnehmen).
   Sägezahn: steigt oder fällt die Tonhöhe (Modell ab 1.6 fallend wie das Symbol auf der Frontplatte, bis 1.5 steigend)? Zufall mit L-R PHASE 64/127:
   rechts derselbe Wert eine halbe Periode früher (Modell) oder eigene Werte?
   BEAT und Tempo während des Laufs wechseln: springt die Phase? TAP-Folge (2, 3, 4 Anschläge mit wechselndem Abstand): zählt nur der letzte Abstand
   (Modell ab 1.6, Anleitung S. 15), und startet TAP die Phase neu?
8. **Hüllkurve**: wie 7, ENVELOPE an, A/D/S/R (CC 49–52) je 0, 32, 64, 96, 127 einzeln bei den anderen auf 64; Auslösen per Note-On und zyklisch.
   Dazu: TRIGGER kurz (unter 50 ms) und lang drücken – endet die Hüllkurve beim Loslassen auch im Attack? Neustart bei null oder vom aktuellen Wert?
   (Modell ab 1.6: ein Druck kürzer als ein Firmware-Takt läuft einen ganzen Durchgang A → D auf S → R.)
   Zyklische Hüllkurve (ENVELOPE): S = 0/64/127 und R = 0/64/127 bei festem A/D. Laut Anleitung S. 10 fällt sie auf S und geht dann ohne Haltezeit in R
   (Modell ab 1.6; bis 1.5 fälschlich Sustain-Pegel 0, S und R wirkten nicht).
   Rechteck- und Zufallswelle: springt die Steuerspannung hart oder wird sie geglättet?
9. **Stufen und Takt**: wie 1, aber CC 17 in 10 s langsam von 40 auf 90 und dann ein Sprung 40 → 90. Auswertung: Stufen der Tonhöhe,
   Aktualisierungstakt und Glättung der Steuerspannung (Halteglied 0,1 µF).
10. **Rauschen, Maximalpegel, EQ**: Stille aufnehmen (alle Einstellungen aus 2, LP offen); Sinus 1 kHz bis 1 % Klirr; EQ LOW und HIGH je links,
    Mitte, rechts mit Gleitton bei offenem Filter. INPUT-Regler: Stellungen 0, 2,5, 5, 7,5, 10 mit 1 kHz (Modell ab 1.6 Kennlinie „A“ mit zwei Geraden,
    15 % in der Mitte).
    Eingangsknie (ab 1.6 Grenze ±8 V, weich ab 7,2 V nach dem NJM4558-Datenblatt; bis 1.5 ±7,5 V, weich ab 6 V): 1 kHz an der Stereo-Klinke +12 … +20 dBu
    in 1-dB-Schritten mit MAIN klein (damit IC2 nicht begrenzt), Klirr je Pegel.
11. **MIDI OUT**: Jeden Regler und jede Taste einmal bewegen, MIDI aufzeichnen. Klärt CC 89 (BEAT-Werte), fehlende CCs und den Wertebereich.
12. **Phaser-Pegel (ab FakeEi 1.5)**: Filter aus (Poltasten aus, ROUTING ST), PHASER an, SPEED 0, DEPTH 0 und 127; Sinus 200 Hz, 1 kHz und 3 kHz
    an der Stereo-Klinke je mit −30, −20, −14, −10, −6 und 0 dBu, dazu dasselbe mit PHASER aus. Auswertung: Klirrfaktor je Pegel mit und ohne Phaser.
    Das Modell sagt 1 % Klirr mit Phaser schon bei etwa −10 bis −4 dBu (abhängig von der Frequenz); bleibt das Original darunter, ist der Pegel an
    der Allpasskette im Gerät niedriger oder R336 („1.2K“/„12K“) legt die Allpass-Frequenzen anders. Ab 1.6 liegt das Knie des Modells höher (7,2 V statt 6 V);
    die OTAs selbst sind unverändert.
13. **LINK (neu ab 1.6)**: LFO auf Mono (DEST Mono, CUTOFF), LINK an, Stereo- und Monokanal mit eigener Resonanz, beide Ausgänge aufnehmen: läuft die
    Stereo-Eckfrequenz mit der Modulation mit (Modell) oder folgt sie nur dem CUTOFF-Knopf (Anleitung nennt nur den Knopf)?
14. **MAIN VOLUME (neu ab 1.6)**: 1 kHz −20 dBu, Filter aus, MAIN 0, 2,5, 5, 7,5, 10 (Stellung fotografieren); Kennlinie gegen das Modell (zwei Geraden,
    15 % in der Mitte, wie übliche „A“-Potis).

## Optional, nur mit geöffnetem Gerät (Netzspannung! Nur wer das sicher kann)
- Steuerspannungen direkt am Ausgang der Halteglieder (NJM4558 neben C211–C214 usw.) mit dem Multimeter: VCF CUTOFF1 bei CC 17 = 0, 32, 64, 96, 127.
  Ersetzt die Umrechnung aus 1 und zeigt Versatz und Auto-Tuning-Korrektur.
- Fotos der Platinen mit lesbaren Aufdrucken (für 30K/33K und andere unsichere Werte).
- R336 endgültig: Spannung an IC21B Pin 7 und IC21A Pin 1 bei zwei PHASER-DEPTH-Stellungen; das Verhältnis der Änderungen ist −1,2 bei 12K
  (Modell) und −0,12 bei 1,2K. Oder der Farbcode des Widerstands.
- Versorgung der Analogschalter BU4053 (IC47, IC48, IC51, IC52): VDD und VEE gegen Masse; daraus die Signalgrenzen der Schalter (das Modell begrenzt
  dort nicht).

## Was ich vorbereite
Testsignale (WAV), MIDI-Dateien mit den CC-Abläufen je Messung und ein Auswerteskript (Frequenz, Güte, Kennlinien).
