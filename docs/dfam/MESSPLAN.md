# DFAM-Nachbau: Messplan (ersetzt die Schätzungen in dfam::Est)

Das Gerät führt fast alle inneren Signale auf das Patchfeld: VCO 1, VCO 2, die drei Hüllkurven, TRIGGER, VELOCITY und PITCH als Ausgänge,
EXT AUDIO als Eingang in den Mischer. Die Messungen kommen ohne Öffnen des Geräts aus.

Aufbau: Die Pegel reichen bis 10 Vss (VCO, VCA) und +8 V (Hüllkurven) – vor einem Audio-Interface einen Spannungsteiler setzen und dessen
Teilung mitmessen. Für Hüllkurven bis 10 s und für Gleichspannungen braucht es einen gleichspannungsgekoppelten Eingang oder ein Oszilloskop.
Gerät vorher mindestens 15 Minuten warmlaufen lassen. Reglerstellungen als Uhrzeit notieren (7 Uhr = links, 5 Uhr = rechts).

1. Oszillatoren (Ausgänge VCO 1, VCO 2; SEQ PITCH MOD OFF, EG AMOUNT Mitte)
   - Frequenz bei FREQUENCY links, 9, 12, 3 Uhr, rechts (vco_f0, Reglerkennlinie); Wellenform Dreieck und Rechteck aufnehmen (Form, Tastverhältnis,
     Lage Rechteck zu Dreieck: beide Ausgänge gleichzeitig, VCO 2 per HARD SYNC an VCO 1).
   - 1 V/Okt: PITCH-Ausgang in VCO 1 CV, Schritt für Schritt Spannung und Frequenz notieren.
   - HARD SYNC: VCO 2 bei VCO 1 = 100 Hz und VCO 2 = 150, 250, 400 Hz aufnehmen (Rücksetzen oder Umkehren, Lage des Rücksprungs); VCO 2 tiefer
     als VCO 1.
   - FM: VCO 1 = 100 Hz, VCO 2 = 1 kHz, 1→2 FM AMOUNT 9, 12, 3 Uhr, rechts; je Wellenform von VCO 1 (fm_depth; linear oder exponentiell; ob die
     gewählte Wellenform von VCO 1 moduliert; ob die mittlere Tonhöhe wandert = Gleichspannungskopplung).
   - Pitch-Hüllkurve: VCO EG und VCO 1 gleichzeitig aufnehmen, EG AMOUNT rechts und links, VELOCITY voll (vco_eg_oct).
2. Hüllkurven (Ausgänge VCO EG, VCF EG, VCA EG; TRIGGER-Taster, VELOCITY voll)
   - Decay-Kurve bei Regler links, 9, 12, 3 Uhr, rechts, je Hüllkurve (dec_lo, dec_hi, Reglerkennlinie, Kurvenform: Exponentialkurve oder nicht).
   - VCA EG FAST und SLOW: Anstieg (att_over, Form), Spitze in Volt.
   - VELOCITY 0, 1, 2, 3, 4, 5 V (VELOCITY-Ausgang mitmessen): Spitze je Hüllkurve (Kennlinie der Höhe).
   - Erneuter Trigger: langes Decay, Schritt 1 VELOCITY voll, Schritt 2 VELOCITY 9 Uhr, TEMPO so, dass Schritt 2 in die Fahne fällt (eg_max:
     schneidet der leise Schritt ab oder nicht?). Dasselbe für die VCA-Hüllkurve mit FAST und SLOW.
   - Decay-CV: PITCH-Ausgang (bekannte Spannung) in VCF DECAY, Regler Mitte: Zeit je Volt (dec_cv_v).
3. Filter (EXT AUDIO vom Interface, VCA über VCA CV offen halten oder VCA DECAY rechts und dauernd auslösen; Mischer nur NOISE/EXT)
   - Tiefpass, RESONANCE links: Frequenzgang bei CUTOFF 9, 12, 3 Uhr (Sinus-Gleitton, kleiner Pegel); Kennlinie CUTOFF gegen Reglerstellung.
   - RESONANCE 9, 12, 2, 3 Uhr, rechts: Überhöhung, Pegelverlust im Durchlassbereich, Einsatz des Selbstschwingens (res_k).
   - Selbstschwingen: Frequenz gegen CUTOFF und gegen eine Steuerspannung an VCF MOD (NOISE/VCF MOD voll: Oktaven je Volt = vcf_mod_oct); Pegel
     und Kurvenform.
   - Hochpass: dieselben Messungen (hp_k und die Frage, welche Schaltung es ist): Flankensteilheit, Verhalten bei RESONANCE, Selbstschwingen über
     CUTOFF.
   - Sättigung: Sinus 100 Hz, 1 kHz, 5 kHz bei CUTOFF 1 kHz, Pegel in 6-dB-Schritten bis 10 Vss, NOISE/EXT LEVEL voll: Klirr je Pegel (lad_v0,
     mix_gain); dasselbe mit VCO 1 LEVEL 9, 12, 3 Uhr, rechts (Pegel der VCOs am Filter).
   - VCF EG AMOUNT rechts und links, VELOCITY voll: Verschiebung der Selbstschwingfrequenz gegen VCF EG (vcf_eg_oct).
4. Rauschen: Ausgang bei NOISE/EXT LEVEL voll, CUTOFF rechts, RESONANCE links, VCA offen: Spektrum 20 Hz … 20 kHz, Effektivwert, Verteilung
   (noise_rms; weiß oder gefärbt; Wiederholung = Schieberegister?). NOISE LEVEL-Buchse mit 0, 4, 8 V.
5. VCA und Ausgang: Sinus über EXT AUDIO, Filter offen; VCA CV 0 … 10 V in 1-V-Schritten: Verstärkung und Klirr (vca_cv_max, vca_lim);
   Durchgriff bei geschlossenem VCA; VOLUME gegen Pegel am Hauptausgang (out_v, Kennlinie); Klick bei VCA EG FAST mit und ohne Signal.
6. Sequencer: TEMPO links, 12 Uhr, rechts (TRIGGER-Ausgang zählen); TEMPO-CV 1 V/Okt; Breite und Höhe des Trigger-Pulses; Schwelle an ADV/CLOCK,
   TRIGGER und RUN/STOP (Dreieck 0 … 5 V anlegen: thr_hi, thr_lo); wirkt ADV/CLOCK bei gestopptem Sequencer; was tun die Taster ADVANCE und
   TRIGGER im Lauf; löst der Start per Taster den stehenden Schritt aus; PITCH- und VELOCITY-Ausgang je Schritt bei Regler links, Mitte, rechts.
7. Reglerkennlinien: je Regler die Wirkung bei 7, 9, 12, 3, 5 Uhr (ergibt sich aus 1–6), dazu die Rasten und der tote Bereich der beidseitigen
   Regler.

Auswertung: Die Aufnahmen kommen nicht ins Repository; die Ergebnisse stehen danach in SCHALTPLAN.md mit der Herkunft „gemessen“.
