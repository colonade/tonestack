# Mothers Drummer: Unterlagen statt Schaltplan (Vorlage: Moog DFAM, „Drummer From Another Mother“, 2018)

Ein Schaltplan oder Service-Manual des Geräts wurde nicht gefunden (Recherche 2026-12-30: weder vom Hersteller noch nachgezeichnet, auch kein
Klon-Projekt mit Plan). Diese Datei ist deshalb keine Abschrift, sondern führt je Wert die Herkunft:

- **H** Handbuch des Herstellers (User's Manual, 44 Seiten), mit Seitenzahl. Ausgelesen am 2026-12-30 über ein Abrufwerkzeug aus einer gespeicherten
  Kopie des PDF (vier Durchgänge: Patchfeld, Daten, Bedienteile, Ablauf); der Text lag dabei nicht wörtlich vor. In der Auslese ohne Inhalt:
  S. 1–2, 4–5, 42–43. Abbildungen (Grundstellung der Regler, Frontplatte, Lage der Buchsen, Patch-Blätter) sind nicht gesehen.
- **T** Testbericht oder Forenbeitrag (Beobachtung am Gerät, nicht vom Hersteller).
- **W** vom Hersteller veröffentlichter Schaltplan der Werkstatt-01 (verwandtes Gerät; dass der DFAM dieselbe Teilschaltung hat, ist nicht belegt).
- **S** Schätzung, steht im Kern in `dfam::Est` und im Messplan (MESSPLAN.md).

Noch zu tun vor Stufe 2: Werkstatt-01-Plan als Zeichnung abschreiben (bisher nur Bauteillisten ohne
Verdrahtung; die Ladder-Kondensatoren kamen dabei widersprüchlich heraus: 2,2 µF und 0,10 µF), den ModWiggler-Beitrag „An Inside Look at the Moog
DFAM“ (vermutlich Platinenfotos) im Browser lesen.

## Signalweg (H)
VCO 1 + VCO 2 + Rauschen/EXT AUDIO → Mischer mit drei Kanälen → 4-Pol-Ladder, umschaltbar Tiefpass/Hochpass → VCA → VOLUME → Ausgang.
Drei Hüllkurven (VCO EG, VCF EG, VCA EG) mit spannungssteuerbarem Decay; ein Trigger startet alle drei, die Höhe bestimmt VELOCITY.
Sequencer mit 8 Schritten, je Schritt PITCH und VELOCITY. Kein MIDI, kein Speicher (T).

## Oszillatoren
| Größe | Wert | Herkunft |
|---|---|---|
| FREQUENCY | zehn Oktaven, Mitte = empfohlene Grundstellung | H |
| Wellenform | Dreieck oder Rechteck je VCO | H |
| Ausgang VCO 1, VCO 2 | ±5 V (10 Vss) | H S. 27/28 |
| VCO 1 CV, VCO 2 CV | −5 … +5 V, 1 V/Okt; addiert zu FREQUENCY, EG AMOUNT und PITCH des Sequencers | H S. 27/28 |
| HARD SYNC | zwingt die Phase von VCO 2 auf VCO 1; VCO 2 tiefer als VCO 1: wenig bis kein Signal, vor allem beim Rechteck | H S. 10, 14 |
| 1→2 FM AMOUNT | VCO 1 moduliert die Frequenz von VCO 2; Buchse 1→2 FM AMT 0 … +8 V, zum Regler addiert, dort „Linear FM“ | H S. 14, 28 |
| VCO 1 / VCO 2 EG AMOUNT | beidseitig, Mitte = aus; eine gemeinsame Hüllkurve, je VCO ein Regler | H |
| SEQ PITCH MOD | VCO 1&2 / OFF / VCO 2 | H |
| Trigger setzt die Phase nicht zurück | | T |
| Aufwärmzeit einige Minuten bis zur stabilen Stimmung | nicht nachgebildet | H |
| Frequenz in Reglermitte | 130,81 Hz | S |
| Hub der Pitch-Hüllkurve bei EG AMOUNT voll | 5 Oktaven bei 8 V | S |
| FM: Hub | im Verhältnis zur Trägerfrequenz, voll = 100 % bei 5 V; Quelle = Ausgang VCO 1 (gewählte Wellenform), gleichspannungsgekoppelt | S |
| Art des Kerns (Dreieck oder Säge), Lage Rechteck zu Dreieck, Sync als Rücksetzen auf Phase 0 | | S |

Nach W (Werkstatt-01): VCO mit gepaartem Transistor PMP4201, CD4066, TL074, LM393 – also Exponentialwandler mit gepaartem Paar, Komparator und
Analogschalter. Übertragbarkeit auf den DFAM offen.

## Mischer und Rauschen
| Größe | Wert | Herkunft |
|---|---|---|
| Kanäle | VCO 1 LEVEL, NOISE/EXT LEVEL, VCO 2 LEVEL; hohe Pegel klingen aggressiver | H |
| volle Pegel: milde Sättigung am Filtereingang | | T |
| Rauschen | weißes Rauschen, Gerät laut Handbuch rein analog | H |
| EXT AUDIO | ersetzt das Rauschen im Mischerkanal; 10 Vss, schwächere Quellen brauchen Verstärkung | H S. 17, 25 |
| NOISE LEVEL (Buchse) | 0 … +8 V, zum Regler addiert; kann den Rausch-VCA übersteuern | H S. 26 |
| Rauschpegel 1,7 V effektiv, Gauß-ähnlich; Mischerfaktor 0,5 je Kanal bei vollem Regler; Reglerkennlinien linear | | S |

## Filter
| Größe | Wert | Herkunft |
|---|---|---|
| Bauart | 4-Pol-Ladder, 24 dB/Okt, LP/HP | H |
| CUTOFF | 20 Hz … 20 kHz | H |
| RESONANCE | LP: Selbstschwingen oberhalb etwa 3 Uhr; HP: nur bei vollem Regler und CUTOFF ab etwa 1 kHz | H |
| Hochpass klingt uneben, Resonanz schwach | | T |
| VCF EG AMOUNT | beidseitig | H |
| NOISE/VCF MOD | Rauschen auf die Grenzfrequenz (Polung des Reglers im Handbuch nicht genannt; Null am Linksanschlag laut Testbericht); VCF MOD (Buchse, −5 … +5 V) ersetzt das Rauschen, der Regler bleibt die Tiefe; einziger direkter CV-Weg zur Grenzfrequenz | H S. 20, 27 / T |
| Bezugsspannung der Kennlinie 5 V, Rückkopplung k = 5 · RESONANCE (Selbstschwingen ab 0,8 des Wegs) | | S |
| Hochpass als Mischung der Abgriffe (1, −4, 6, −4, 1) mit auf 0,82 verkleinerter Rückkopplung | | S |
| VCF EG AMOUNT voll: 8 Oktaven bei 8 V; NOISE/VCF MOD voll: 1 Oktave je Volt | | S |

Gerechnet wird die Ladder mit tanh am Eingang und an jeder Stufe (Großsignalgleichungen nach D'Angelo/Välimäki 2014), Trapezregel, Newton über
die vier Stufen. Bei tiefen Frequenzen heben sich die Kennlinien der Stufen auf; die Sättigung zeigt sich an und über der Grenzfrequenz und bei
Resonanz. Wie der Hersteller den Hochpass verschaltet, sagt keine gelesene Quelle; beide Lehrbuchformen (Mischung der Abgriffe, vier
Hochpass-Stufen) müssten so leicht schwingen wie der Tiefpass, was zum beschriebenen Verhalten nicht passt. Das klärt nur Messung oder Platine.

Nach W: Ladder aus fünf PMP4201-Doppeltransistoren, BC847-Paar, LM13700, NE5532; Versorgung ±9 V und +5 V aus +12 V (LM2611).

## Hüllkurven und VCA
| Größe | Wert | Herkunft |
|---|---|---|
| VCF DECAY | 10 ms … 10 s | H |
| VCO DECAY, VCA DECAY | nur Reglerstellungen genannt (S. 15, S. 21), keine Zeiten | H |
| VCA EG | FAST 1 ms, SLOW 100 ms Anstieg | H S. 20 |
| VCO EG, VCF EG | Anstieg 1 ms | H S. 20 |
| höhere VELOCITY verlängert das Decay leicht (ohne Zahl) | noch nicht nachgebildet | H S. 15, 19, 21, 22 |
| EG-Ausgänge | 0 … +8 V, Abbild der jeweiligen Steuerspannung (mit VELOCITY) | H S. 25–27 |
| Decay-Buchsen (VCO, VCF, VCA DECAY) | −5 … +5 V, zum Regler addiert; größter Bereich bei Regler in der Mitte | H S. 25, 26 |
| VELOCITY | 0 … 5 V, Höhe aller drei Hüllkurven; am Minimum kein Ton | H |
| VCA CV | 0 … +8 V, zur VCA-Hüllkurve addiert, kann übersteuern | H S. 24 |
| VCA-Ausgang (Buchse) | ±5 V, hinter VOLUME | H S. 25 |
| leiser Folgeschritt schneidet eine laufende laute Fahne nicht ab | einzelner Forenbericht | T |
| VCO/VCA DECAY 10 ms … 10 s wie VCF DECAY; „Zeit“ = Abfall auf 5 %; reine Exponentialkurve | | S |
| Decay-CV: 10 V = ganzer Reglerweg | | S |
| Trigger lädt die Hüllkurven nur nach oben (aus dem Forenbericht gefolgert) | | S |
| Anstieg der Hüllkurven als Ladekurve auf das 1,3-fache, Ende beim Zielwert | | S |
| VCA linear bis 10 V Steuerspannung, weiche Grenze des Ausgangs bei 6 V; Rausch-/EXT-Kanal weiche Grenze 6 V | | S |

## Sequencer und Bedienung
| Größe | Wert | Herkunft |
|---|---|---|
| Schritte | 8, feste Länge, kein Reset-Eingang | H / T |
| PITCH | ±5 V, etwa zehn Oktaven; liegt am PITCH-Ausgang | H |
| TEMPO | 0,7 … 700 Hz (S. 23) bzw. 10 … 10 000 BPM (S. 40); Buchse TEMPO −5 … +5 V, 1 V/Okt, zum Regler addiert | H S. 23, 28, 40 |
| RUN/STOP (Taster) | Start und Stopp; nach dem Stopp geht es an der Stoppstelle weiter | H / T |
| RUN/STOP (Buchse) | +5 V: läuft ab der aktuellen Stelle, solange die Spannung anliegt, 0 V: steht; dass der Start keine Hüllkurve auslöst, sagt nur der Testbericht | H S. 29 / T |
| ADVANCE | schaltet einen Schritt weiter, ohne auszulösen | H / T |
| TRIGGER (Taster) | löst den aktuellen Schritt aus, ohne weiterzuschalten | H |
| TRIGGER (Buchse) | auf den Takt des Sequencers vorbelegt; geht an die Hüllkurven und den TRIGGER-Ausgang | H |
| TRIGGER-Ausgang | 0 … +5 V, Puls etwa 1 ms, aus dem Takt des Sequencers bei jeder neuen Note | H S. 29 |
| ADV/CLOCK | steigende Flanke schaltet einen Schritt weiter, TEMPO wird dann nicht beachtet, langsame Flanken können übergangen werden; ob es im Stand wirkt und ob jede Flanke auslöst, steht nicht da | H S. 29 |
| ADVANCE und TRIGGER im Lauf | im Handbuch nicht beschrieben | H S. 22–23 |
| Zurücksetzen auf Schritt 1 | gibt es nicht; es geht „from the current step“ weiter | H S. 22, 29 |
| Schaltschwellen 2,5 V / 1,0 V; ADV/CLOCK wirkt nur bei laufendem Sequencer; Taster ADVANCE und TRIGGER wirken auch im Lauf | | S |
| Start per Taster: Takt beginnt neu, der stehende Schritt wird ausgelöst | | S |

## Patchfeld (H für die Namen; Pegel siehe oben)
Eingänge (15): TRIGGER, VCA CV, VELOCITY, VCA DECAY, EXT AUDIO, VCF DECAY, NOISE LEVEL, VCO DECAY, VCF MOD, VCO 1 CV, 1→2 FM AMT, VCO 2 CV, TEMPO,
RUN/STOP, ADV/CLOCK. Ausgänge (9): VCA, VCA EG, VCF EG, VCO EG, VCO 1, VCO 2, TRIGGER, VELOCITY, PITCH.
Feste Vorbelegungen: TRIGGER ← Takt, VELOCITY ← Reglerreihe, EXT AUDIO ← Rauschen, VCF MOD ← Rauschen.
Die Lage der Buchsen im Raster 3 × 8 steht im Text des Handbuchs nicht; die Oberfläche des Plugins ordnet sie selbst an.

## Daten und übriger Inhalt des Handbuchs (H)
- S. 40: zwei VCOs und Rauschgenerator; Filter HP/LP 4-Pol-Ladder −24 dB/Okt; drei Hüllkurven mit spannungsgesteuertem Decay, VCA-Hüllkurve mit wählbarem
  Anstieg; Sequencer 8 Schritte; 24 Buchsen 3,5 mm (15 Eingänge, 9 Ausgänge); Ausgang 6,3 mm (TRS Kopfhörer oder TS Instrument); Netzteil 12 V/1200 mA,
  typisch 3,0 W; Eurorack 60 TE, 26 mm tief, höchstens 230 mA aus +12 V. Ausgangspegel und -impedanz stehen nicht da.
- Kein Abgleich, keine Trimmer, keine Stimmanleitung (S. 6: einige Minuten Aufwärmzeit; S. 41: keine vom Nutzer wartbaren Teile).
- S. 8–12 „Exploring“: Einstieg ab einer Grundstellung, die nur als Abbildung vorliegt; Reglerstellungen als Uhrzeiten.
- S. 30–31: mehrere Geräte bzw. Mother-32 koppeln. S. 33–37: zehn Presets (Music Box, Quick Hats, Sequenced Bass, FM Toys, Kick/Snare/FM Osc 2, Filter As An
  Oscillator, Insane Toms, Swing Time, Sequencer As An Oscillator, Talking Drum), in der Auslese nur mit Stichworten, ohne Reglerstellungen.

## Stand des Kerns (engine/src/dfam_core.hpp, Stufe 1) und des Plugins
- Verhaltensmodell des ganzen Geräts nach den Tabellen oben; Schätzungen in `dfam::Est`, belegte Werte in `dfam::Spec`.
- VCOs als Phasenspeicher mit bandbegrenzter Korrektur (Sprünge, Knicke, Sync mit Zeitpunkt innerhalb des Abtastschritts), 2- oder 4-fache
  Überabtastung. Gemessen (dfamtest, 2093 Hz, Fremdanteile bis 20 kHz gegen den Grundton): Rechteck −67 dB (2-fach) / −87 dB (4-fach), Dreieck
  −99 / −104 dB.
- Patchfeld: je Eingang Vorbelegung, einer der neun Ausgänge (um einen inneren Abtastwert verzögert) oder ein äußerer Wert.
- Rechenlast hier: 3,8 % eines Kerns bei 2-fach, 7,3 % bei 4-fach (48 kHz; Decay-Faktoren und Taktfrequenz werden nur bei Änderung neu gerechnet).
- QUALITY wechselt im Lauf ohne Neubeginn und ohne Speicheranforderung (beide Abwärtstaster liegen seit init bereit).
- Plugin „Mothers Drummer“ (engine/clap/mothersplugin.cpp, mothersgui.hpp, engine/src/mothers_params.hpp; CLAP für Linux): 58 Parameter (alle Regler und
  Schalter, 8 × PITCH in Volt, 8 × VELOCITY in Volt, je Eingang des Patchfelds die Quelle), gezeichnete Oberfläche in eigener Anordnung mit Kabeln.
  Zusätze gegenüber der Vorlage: RUN/STOP als Parameter, CLOCK „Host“ (Schritt = Sechzehntel der Liedposition modulo 8, also mit festem Bezug zum
  Takt), EXT AUDIO vom Audioeingang des Plugins (nicht auf dem Mac), Noten als TRIGGER, OUTPUT, QUALITY. Veröffentlicht wie die übrigen Plugins (VST3, Mac, Windows, Paket) und als Web-Seite
  web/tonestack/mothers-drummer/ (Kern engine/wasm/mothers_wasm.cpp).
- Offen im Kern: Takt und Trigger liegen auf dem inneren Abtastraster (bei TEMPO im Hörbereich fehlt die Korrektur der Sprünge von PITCH und
  Hüllkurven); der Audioeingang wird zur Überabtastung nur gehalten; Selbstschwingen des Tiefpasses liegt bei RESONANCE voll 70 Cent unter der
  eingestellten Grenzfrequenz (Folge der Sättigung im Modell, am Gerät zu messen).
