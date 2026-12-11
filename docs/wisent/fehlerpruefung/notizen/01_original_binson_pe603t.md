# Original Binson Echorec P.E. 603-T: Faktenblatt zur Prüfung des Nachbaus „Wisent Echoreck"

Stand der Recherche: 2026-12-11. Wichtigste Primärquelle ist eine frei abrufbare PDF-Sammlung des Schweizer Museums SMEM mit vier Plänen: (1) Nachzeichnung „Echorec PE603T" von H.-J. Duchert, Stand 12.10.97; (2) Werksplan „Schema per echo mod. PE 603 TU", Binson, datiert 1-8-69; (3) Werksplan „Wiring diagram of the P.E. 603-T Echorec"; (4) Werksplan „Wiring diagram of the P.E. 603 Echorec". Im Folgenden kurz „SMEM-PDF S. 1–4": https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf

Die Werkspläne S. 2–4 liegen nur als Scans mit etwa 800–1050 Pixel Breite vor. Kleine Beschriftungen habe ich vergrößert gelesen; wo eine Lesung unsicher ist, steht das dabei. Die Trommeldaten stammen fast alle von Effectrode und wurden an einem T7E (Echorec 2) gemessen, nicht an einem PE 603 T.

Rangfolge der Quellen: Werksplan und Nachzeichnung > Messungen von Effectrode (anderes Modell) > Museums- und Händlertexte (Radiomuseum, SMEM, Soundgas) > Anleitungen moderner Nachbauten (T-Rex, Catalinbread).

## 1. Röhrenbestückung des PE 603 T und Aufgabe jeder Stufe; Unterschiede zu anderen Varianten

### Takeaway
Der PE 603 T hat laut beiden Plänen und Radiomuseum 5 × ECC83, 1 × ECC82 und 1 × EM84, dazu eine Germaniumdiode OA81 und einen Selen-Brückengleichrichter B250 C75; eine Gleichrichterröhre gibt es nicht. Die Doppeltrioden sind dieselben wie beim T7E, der aber eine EM81 als Anzeige hat.

### Cited Findings
- Bestückung PE 603-T: „ECC83 ECC83 ECC83 ECC83 EM84 ECC83 ECC82" (7 Röhren), Baujahr „1969 ??", Netz 110/220 V. — [Radiomuseum PE603-T (Röhren)](https://radiomuseum.org/r/binson_echorec_pe603_t_tube.html)
- Abweichend nennt SMEM für den „P.E. 603-T" 7 × ECC83, 2 × ECC82 und EM84. Das widerspricht den Plänen in der eigenen PDF-Datei (5 × ECC83, 1 × ECC82, EM84). Pläne sind zuverlässiger als der Museumstext. — [SMEM-Seite](https://www.smemmusic.ch/index.php/de/node/4698); widerlegt durch [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Stufen laut Nachzeichnung und Werksplan PE 603-T (Röhrennummern wie im Plan):
  - V4A (½ ECC83): Eingangsstufe, Anode 100 k an Schiene 3, Kathode direkt an Masse, 80 V an der Anode.
  - V5A + V5B (ECC83): Mischer mit gemeinsamer Anode (47 k an Schiene 2, 130 V), Kathoden je 560 Ω (0,7 V). V5A bekommt das Eingangssignal über INPUT, V5B die Rückkopplung über LENGTH OF SWELL.
  - V6A (½ ECC82): Aufnahmeverstärker, Anode 47 k an Schiene 1 (130 V), Kathode 1,5 k ∥ 22 nF.
  - V6B (½ ECC82): Vormagnetisierungs-Oszillator mit angezapfter Spule an Schiene 2, 2 × 1 nF, 4,7 k, 120 k; Auskopplung über 10 nF und Trimmkondensator 100 pF auf den Aufnahmekopf; Angabe „0,6 mA 50 kHz" am Kopf.
  - V1A/B, V2A/B (2 × ECC83): vier gleiche Wiedergabestufen, im Plan einmal gezeichnet und mit „1°-2° A B" bezeichnet.
  - V3A (½ ECC83): Echo-Verstärker hinter der Tastenmatrix, vor der Klangregelung (Anode 47 k an Schiene 2, Kathode 1,5 k ∥ 22 nF, 1,4 V).
  - V3B (½ ECC83): Anzeigeverstärker (Anode 100 k an Schiene 2, 120 V; Kathode 1 k), danach 22 nF, OA81, EM84.
  - V4B (½ ECC83): Ausgangs-Kathodenfolger mit gebootstrappter Gitterableitung (1,5 k + 47 k, 1 M), Ausgang über 270 nF / 47 k.
  — [SMEM-PDF S. 1 (Nachzeichnung) und S. 3 (Werksplan)](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Netzteil PE 603-T: Netztrafo mit Primäranzapfungen 110/130/145/160/220/280 V (der Motor hängt an diesen Anzapfungen), 6,3 V Heizung, 250 V Anodenwicklung, Brückengleichrichter „B 250 C 75", Drossel, 2 × 40 µF/350 V, Siebwiderstände 4,7 k und 10 k; Schienen 1/2/3 = 280/220/160 V. — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Anderes Modell (T7E/Echorec 2): sieben Röhren, fünf 12AX7 (ECC83), eine 12AU7 (ECC82), eine EM81; Selen-Brückengleichrichter Siemens B250C75; 12AU7-Hälfte 6A als Aufnahmeverstärker, 6B als Bias-Oszillator; Stufen 1A/1B/2A/2B als Wiedergabeverstärker; Ausgang als Kathodenfolger. Der Aufbau entspricht also dem PE 603 T. — [Effectrode, Binson Echorec Schematic](https://www.effectrode.com/knowledge-base/binson-echorec-schematic/)
- Anderes Modell (PE 603 mit Drehschaltern): im Werksplan dieselbe Röhrenbezifferung, aber Anzeige „EM 81" und Drehschalter statt Tasten. Lesung der Röhrentypen bei geringer Auflösung, Anzeigeröhre gut lesbar. — [SMEM-PDF S. 4](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Anderes Modell (PE 603 TU, Plan vom 1-8-69): Schienen 280/220/170 V, andere Bauteilwerte (z. B. V3A als „ECC 82" mit 150 k Anodenwiderstand und 560 Ω Kathodenwiderstand, V6A-Kathode 2,2 k), Eingangswahlschalter mit Lampen. Der TU-Plan ist deshalb keine Quelle für Werte des PE 603 T. — [SMEM-PDF S. 2](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Anderes Modell (PE 603 M): vier Röhren ECC83, ECC83, ECC82, EM84; vier einzeln wählbare Wiedergabeköpfe; gegenüber dem PE 603-T nur sechs Programmtasten. — [Radiomuseum PE603 M](https://www.radiomuseum.org/r/binson_echorec_pe603_m.html)
- Anderes Modell (PE603T mit Transistoren, „1972 ??"): 14 Transistoren (BC107/108/109, BC140) und EM84; Notiz „Delay time 350-375 ms". — [Radiomuseum PE603T (Halbleiter)](https://radiomuseum.org/r/binson_echorec_p_e_603_tpe603.html)
- Anderes Modell (PE603-TU-6, „1972 ?"): Halbleitergerät, 11 Transistoren, EM84, ein Aufnahme- und sechs Wiedergabeköpfe. — [Radiomuseum PE603-TU-6](https://radiomuseum.org/r/binson_echorec_pe603_tu_6.html)
- Andere Modelle (Baby, Export, 4-Knopf-Geräte): „4-knob (4-tube) models" mit Bias-Spule auf der Platine; die Export-Modelle haben weniger Röhren und Trimmer als die übrigen. — [Effectrode, The Bias Oscillator Inductor](https://www.effectrode.com/knowledge-base/the-bias-oscillator-inductor); [Effectrode, Export Trimpot Adjustment](https://www.effectrode.com/knowledge-base/echorec-export-trimpot-adjustment/)
- Die Anzeigeröhre zeigt den Pegel, der auf die Trommel geschrieben wird; die meisten Röhren-Echorecs hatten ab Werk eine Philips EM81; Empfindlichkeit über internen Trimmer. — [Effectrode, The Magic Eye](https://www.effectrode.com/knowledge-base/the-magic-eye/)
- Der PE 603-T erschien 1969 als Röhrengerät, Transistormodelle ab 1971. — [SMEM-Seite](https://www.smemmusic.ch/index.php/de/node/4698)

### Inferences
- Die im Auftrag genannte Bezeichnung „6-Röhren-PE 603 T" trifft zu, wenn man nur die sechs Doppeltrioden zählt; mit der EM84 sind es sieben Kolben.
- Die SMEM-Angabe „7 × ECC83, 2 × ECC82" könnte zu einer anderen Variante gehören (im TU-Plan ist V3A als ECC82 gezeichnet); belegt ist das nicht.
- PE 603 T und T7E sind in der Stufenfolge gleich; Unterschiede liegen bei Anzeigeröhre, Bedienung (Tasten statt 12-Stufen-Schalter) und Klangregelung.

### Gaps
- Röhrenbestückung des T5E: keine belastbare Quelle gefunden.
- Welche Wiedergaberöhre zu welchem Kopf gehört (die im Repository zitierte „Echorec Bible" von audioexmachina): Quelle nicht auffindbar, nicht geprüft.
- Bedeutung der Kürzel T, TU, M: in keiner Quelle erklärt.

## 2. Trommel und Speicher: Maße, Drehzahl, Geschwindigkeit, Kopfabstand, Verzögerungen, Spalte, Draht, Löschen, Vormagnetisierung, Gleichlauf

### Takeaway
Alle Zahlen zur Trommel stammen von einem T7E: 4,7″ Durchmesser, 71 U/min, 1,3″ Kopfabstand, daraus rund 74 ms je Kopf (74/148/222/296 ms); die oft genannten 75/150/225/300 ms sind gerundet. Es gibt Wechselstrom-Vormagnetisierung (Plan: 50 kHz, 0,6 mA, aus V6B) und Löschen mit Alnico-Dauermagneten; für den PE 603 T selbst liegen keine veröffentlichten Messungen vor.

### Cited Findings
- Messung an einem T7E: Trommeldurchmesser 4,7″, Umfang „π × 4.7 = 15″", Drehzahl 71 U/min, daraus „1065 / 60 = 18 ips". — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Kopfabstand: „1.3″ (34mm)"; Verzögerung = Abstand / Geschwindigkeit, gerechnet 74, 148, 222, 296 ms; im Fließtext „approximately 75ms", 150, 225, 300 ms. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Draht: etwa 100 Windungen, 0,1 mm (0,004″), Chrom-Nickel-Edelstahl in Aufnahmequalität (durch das Ziehen ferromagnetisch); mit einer Hartmetallscheibe fast halbrund abgefräst, sodass eine flache Lauffläche entsteht. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Spalt Aufnahmekopf 10 µm, Wiedergabekopf 5 µm; die Photovox-Köpfe haben einen engeren Spalt als frühere Bauarten. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Kopfdaten Photovox für B2 und Export: Wiedergabekopf DA101 Spalt 5 µm ±10 %, Induktivität 900 mH ±25 %, Gleichstromwiderstand 600 Ω ±25 %; Aufnahmekopf AC102 Spalt 10 µm ±10 %, 300 mH ±25 %, 400 Ω ±25 %; Spurbreite je 2,5 mm. — [Effectrode, B2 and Export Head Specifications](https://www.effectrode.com/knowledge-base/binson-echorec-b2-and-export-head-specifications/)
- Wiedergabeköpfe etwa 600–700 Ω, Aufnahmeköpfe etwa 400–500 Ω (Röhren-Echorecs B2/Baby). — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Löschkopf: Dauermagnet aus drei Alnico-Magneten (Hauptmagnet Stab 10 mm × 8 mm Durchmesser zwischen zwei 2-mm-Stahlstücken, Spalt durch 0,5-mm-Kupferbeilage; zwei Polarisationsmagnete 10 × 8 × 6 mm). — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Vormagnetisierung im Plan des PE 603-T: „0,6 mA 50 kHz" am Aufnahmekopf, erzeugt von V6B (ECC82). — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Messung an einem T7E: Bias-Frequenz 58 kHz (Plan 50 kHz), 300 V Spitze-Spitze am Kopf, gerechneter Kopfstrom 0,64 mA (Plan 0,6 mA). Spule: 217 Windungen 0,15 mm auf Ferrit-Schalenkern 18 × 11 mm, Anzapfungen bei 0/43/130/217. — [Effectrode, The Bias Oscillator Inductor](https://www.effectrode.com/knowledge-base/the-bias-oscillator-inductor)
- An anderer Stelle nennt Effectrode „roughly 50–60 kHz" und etwa 250 V Spitze-Spitze, eingestellt mit einem 100-pF-Trimmer. Die dort genannte Umrechnung „175 V RMS" passt nicht zu 250 V Spitze-Spitze (das wären 88 V effektiv); im TU-Werksplan steht am Oszillator ein 50-kHz-Messpunkt mit „175 V". — [Effectrode, Binson Echorec Schematic](https://www.effectrode.com/knowledge-base/binson-echorec-schematic/); [SMEM-PDF S. 2](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Antrieb: Spaltpol-Asynchronmotor (40 W bei den meisten T7E und B2; der frühere T5E hatte einen Lorenz-Kondensatormotor), gefedertes Gummi-Reibrad zwischen Motorwelle und Trommel. Frühe Trommeln massives Eisen, fast 3 lb; spätere 3 mm Stahlblech, knapp 1 lb. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Gleichlauf: Effectrode nennt keinen Messwert für den Echorec. Die Zahl 0,05 % gilt für den Plattenspieler Garrard 401 (ähnliches Antriebsprinzip); beim gewarteten Echorec sollen Gleichlaufschwankungen unhörbar sein. Bei trockenen Lagern wird die Drehzahl unruhig. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/); [Effectrode, Servicing the Motor](https://www.effectrode.com/knowledge-base/servicing-the-motor/)
- Sekundärquelle (Catalinbread-Anleitung über das Original): Kopf 4 immer 300 ms, alle vier Köpfe etwa 75 ms Abstand; die Scheibe läuft nur mit einer Geschwindigkeit. — [Catalinbread Echorec Manual](https://c3.zzounds.com/media/ECHORECmanual-8e982c9aa1dd827e64f290fdbd704791.pdf)
- Abweichende Angabe für die Transistor-Variante PE603T: „Delay time 350-375 ms". — [Radiomuseum PE603T (Halbleiter)](https://radiomuseum.org/r/binson_echorec_p_e_603_tpe603.html)
- Sekundärquelle (T-Rex-Nachbau, anderes Gerät): Verzögerungsbereich 46–531 ms, Trommeldrehzahl ±20 % regelbar. — [Sweetwater, T-Rex Quickstart](https://www.sweetwater.com/sweetcare/articles/t-rex-binson-echorec-magnetic-disk-delay-quickstart-guide/)

### Inferences
- Die Effectrode-Zahlen sind in sich leicht widersprüchlich. 4,7″ · π = 14,77″ = 375,0 mm; bei 71 U/min ergibt das 443,8 mm/s = 17,5 ips, nicht 18 ips = 457 mm/s. 1,3″ sind 33,0 mm, nicht 34 mm. Die Verzögerung je Kopf ist trotzdem stabil: 33,0 mm / 443,8 mm/s = 74,4 ms und 34 mm / 457 mm/s = 74,4 ms. Mischt man die Angaben, liegt der Wert zwischen 72,2 und 76,6 ms (±3 %).
- Eine Umdrehung dauert bei 71 U/min 0,845 s.
- 50 kHz Bias liegt weit über dem Hörbereich; bei 444 mm/s ist die Bias-Wellenlänge etwa 9 µm, also in der Größenordnung des Aufnahmespalts.
- Mit 900 mH und den 220 pF parallel zum Wiedergabekopf läge die Kopfresonanz rechnerisch bei 11,3 kHz (mit Kabel- und Röhrenkapazität tiefer). Das passt zu Effectrodes Aussage „bis etwa 10–12 kHz" mit Photovox-Köpfen (siehe Abschnitt 4).
- Ob Trommel, Kopfabstand und Köpfe des PE 603 T denen des T7E gleichen, ist nicht belegt. Die Radiomuseum-Notiz „350-375 ms" für die Transistor-Variante deutet darauf, dass es in der 603-Familie andere Geometrien oder Kopfzahlen gab.

### Gaps
- Keine veröffentlichte Messung von Trommeldurchmesser, Drehzahl, Kopfabstand oder Echozeiten an einem PE 603 T gefunden.
- Kein Messwert für Gleichlaufschwankungen (Wow/Flutter) eines Echorec gefunden.
- Abstand Kopf–Draht: Effectrode nennt keinen Zahlenwert.
- Die im Repository zitierten T-Rex-Angaben (533 mm/s; 61/122/182/243 ms) konnte ich nicht nachprüfen; die Seiten mit der T-Rex-Bedienungsanleitung waren nicht abrufbar.
- DAFx- oder andere wissenschaftliche Arbeiten zur Modellierung des Echorec: Suche ohne Treffer.

## 3. Bedienelemente und Schalter des PE 603 T

### Takeaway
Der PE 603 T hat keinen 12-Stufen-Drehschalter: Er hat zwei Reihen von je vier Tasten (Kopfwahl und Rückkopplung) und drei Betriebstasten ECO / RIP / ALO (Echo / Repeat / Swell). Der 12-Stufen-Schalter „Switch" gehört zum T7E und zum PE 603 ohne „T". BASS und TREBLE sind beim PE 603 T zwei getrennte Regler.

### Cited Findings
- Werksplan PE 603-T: zwei Reihen mit je vier Schaltkontakten, je Kontakt 100 k in Reihe; obere Reihe auf eine Schiene, die über 220 k an einen Knoten mit 270 k gegen Masse geht; untere Reihe ebenso (220 k, 270 k gegen Masse). Drei Betriebstasten „ALO.", „RIP.", „ECO"; ALO mit drei Kontaktpaaren, RIP und ECO mit je einem. — [SMEM-PDF S. 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Verdrahtung der Betriebstasten in Nachzeichnung und Werksplan, wörtlich gelesen: RIP und ECO verbinden beide das Gitter V3A (mit 470 k) mit dem Knoten der unteren Reihe; ALO verbindet das Gitter mit der Swell-Schiene (je Kopf 330 k vom Abgriff eines 0,5-M-Trimmers) und mit zwei Kontaktpaaren die Rückkopplungsleitung (oberes Ende des 0,25-M-Trimmers) mit dem Knoten der oberen Reihe. Ruhe- und Arbeitskontakte sind nicht unterschieden. — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Beschreibung eines überholten PE 603-T: vier Wiedergabeköpfe mit je einem eigenen Wahlschalter; vier Rückkopplungsschalter für die Betriebsarten Repeat und Swell; die Tasten Echo/Repeat schalten zwischen einem einzelnen Echo und mehreren Wiederholungen; LENGTH OF SWELL regelt die Rückkopplung; die Selbstschwingung wird über einen internen Trimmer eingestellt. — [Soundgas, P.E.603-T](https://soundgas.com/product/binson-echorec-pe603t-disc-echo-for-sale); gleichlautend [SMEM-Seite](https://www.smemmusic.ch/index.php/de/node/4698)
- Regler im Plan des PE 603-T: „Input" 0,5 M, „Lenght of Swell" 0,25 M, „Volume" 0,5 M, „Bass" 1 M, „Treble" 1 M. Kennbuchstaben im Werksplan: „0,25 A", „0,5 B" (Input und Volume), „1 MA" (Bass und Treble). — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Buchsen im Plan des PE 603-T: Input, Output, „Jak Stereo to Premixer" (führt Eingang und Echo), „Echo off" (schließt das obere Ende des Volume-Reglers gegen Masse), Netz „Line" und „Aux". — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Interne Trimmer im Plan des PE 603-T: 1 M am Ausgang von V4A (Trocken-Anteil, Messwert 0,04 V am Abgriff), 0,25 M (Rückkopplung vor LENGTH OF SWELL), „0,5 K" am Mischerausgang zum Anzeigeverstärker, je Wiedergabestufe 10 k (in Reihe mit 20 nF an der Anode) und 0,5 M (Swell-Pegel), Trimmkondensator 100 pF (Bias). — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Anderes Modell (T7E): SELECTOR mit ECHO, REPEAT, SWELL und ein 12-stufiger SWITCH für die Kopfwahl: Stellungen 1–4 einzelne Köpfe, 5–7 Paare aus zwei Köpfen, 8–9 weitere Paare, 10–11 Dreiergruppen, 12 alle vier. Ein einziger Regler BASS/TREBLE (220 k log), VOLUME ECHO 470 k log, LENGTH OF SWELL 220 k linear. — [Effectrode, Binson Echorec Schematic](https://www.effectrode.com/knowledge-base/binson-echorec-schematic/)
- Anderes Modell (PE 603 ohne „T"): Drehschalter „Switch", Drehschalter „Selector: Echo/Rep/Swell", Length of Swell, Input Control, Off/On, Volume, Treble, Bass. — [Effectsdatabase, P.E. 603](https://www.effectsdatabase.com/model/binson/echorec/pe603); Drehschalter auch im [SMEM-PDF S. 4](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Anderes Modell (Export): vier Trimmer Mix (trocken/Echo), Tone, Swell (Rückkopplung), Magic Eye. — [Effectrode, Export Trimpot Adjustment](https://www.effectrode.com/knowledge-base/echorec-export-trimpot-adjustment/)
- Sekundärquelle (T-Rex-Nachbau): im Swell-Betrieb sind alle vier Wiedergabeköpfe aktiv. — [Sweetwater, T-Rex Quickstart](https://www.sweetwater.com/sweetcare/articles/t-rex-binson-echorec-magnetic-disk-delay-quickstart-guide/)

### Inferences
- Wörtlich gelesen hätten RIP und ECO dieselbe Wirkung und REPEAT keine Rückkopplung. Das widerspricht der Beschreibung von Soundgas. Vermutlich fehlt in den Plänen ein Kontakt oder die Unterscheidung zwischen Ruhe- und Arbeitskontakt. Die Deutung des Repositorys (REPEAT schließt zusätzlich Rückkopplungsleitung und Knoten der oberen Reihe) ist die naheliegende, aber durch keine Quelle belegt.
- Aus der Topologie folgt: obere Tastenreihe = Köpfe in die Rückkopplung, untere Reihe = Köpfe zum Echo-Ausgang. Ob die Reihen auf der Frontplatte ebenso angeordnet sind, zeigt der Plan nicht.
- Im Swell-Betrieb gehen laut Plan alle vier Köpfe über die Swell-Schiene zum Ausgang, unabhängig von der unteren Tastenreihe; die obere Reihe bestimmt die Rückkopplung.
- A = linear, B = logarithmisch ist die damals in Europa übliche Kennzeichnung und passt zu Effectrodes Angaben für den T7E (LENGTH OF SWELL linear, VOLUME logarithmisch).

### Gaps
- Original-Bedienungsanleitung des PE 603 T: nicht gefunden. Effectrode bietet nur einen Auszug und einen 14-MB-Scan einer Echorec-Anleitung ohne Modellangabe, den ich nicht auswerten konnte.
- Die genaue Kopfkombination je Stellung des 12-Stufen-Schalters am T7E (welche Köpfe in ECHO, REPEAT, SWELL) habe ich nur in der Gruppierung von Effectrode belegt, nicht Stellung für Stellung.
- Frontplatten-Beschriftung und Anordnung der Tasten am PE 603 T: keine auswertbare Quelle.
- Die im Repository zitierte T-Rex-Aussage „ohne Kopftasten keine Wiederholungen im Swell" konnte ich nicht nachprüfen.

## 4. Schaltungswerte und Verhalten laut veröffentlichten Plänen

### Takeaway
Die Nachzeichnung von Duchert und der Werksplan des PE 603-T stimmen in allen lesbaren Werten überein; sie nennen Pegel bei 1 kHz (0,06 V hinter V4A, 0,8 V am Mischer, 0,2 V am Gitter V6A, 1 V an dessen Anode, 0,5 V an der Wiedergabeanode, 8 V an der Anzeige). Zu Bandbreite und Rauschen des PE 603 T gibt es keine Messung; Effectrode nennt für den T7E etwa 10–12 kHz, der TU-Werksplan „Rumore −45 db".

### Cited Findings
- Eingang: Buchse mit 47 k gegen Masse, 47 nF, 1 M Gitterableitung; V4A-Anode 100 k, 80 V. Dahinter 47 nF; Messpunkt 0,06 V / 1 kHz; 1-M-Trimmer gegen Masse, Abgriff (0,04 V) über 330 k zum Mischpunkt (47 k gegen Masse, 10 nF zum Gitter V4B). — [SMEM-PDF S. 1](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Weg zur Aufnahme: 100 k ∥ 820 pF auf Knoten 6, von dort 4,7 k zum Steckerkontakt 7 und INPUT 0,5 M gegen Masse, Abgriff über 10 nF an das Gitter V5A (1 M). — [SMEM-PDF S. 1](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Rückkopplung: Rückkopplungsleitung auf das obere Ende eines 0,25-M-Trimmers, dessen Abgriff auf das obere Ende von LENGTH OF SWELL (0,25), darunter 47 k gegen Masse; Abgriff über 10 nF an das Gitter V5B mit 470 pF und 1 M gegen Masse. — [SMEM-PDF S. 1](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Aufnahmeverstärker: Mischer → 47 nF → Knoten 0,8 V (dort Trimmer „0,5 K" gegen Masse, Abgriff zu V3B) → 330 k ∥ 150 pF → Gitter V6A (0,2 V); vom Gitter 120 k auf einen Knoten mit 560 k ∥ 10 nF gegen Masse; Anode 1 V / 1 kHz; über 47 nF und 27 k auf den Aufnahmekopf. — [SMEM-PDF S. 1](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Der Trimmer am Mischerausgang heißt in der Nachzeichnung und im Werksplan PE 603-T „0,5 K"; im TU-Plan steht an der entsprechenden Stelle „0,5 MΩ", im Plan des PE 603 (soweit lesbar) „0,5 M". — [SMEM-PDF S. 1–4](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Wiedergabestufe: Kopf „TA" ∥ 220 pF, 2,2 nF zum Gitter, 10 M Gitterableitung, Kathode an Masse, Anode 47 k an Schiene 3 (120 V). An der Anode 330 pF gegen Masse, 20 nF in Reihe mit einem 10-k-Trimmer gegen Masse, 10 nF zum Ausgangsknoten; Messpunkt 0,5 V / 1 kHz. Am Ausgangsknoten 0,5-M-Trimmer gegen Masse, Abgriff über 330 k auf die Swell-Schiene. — [SMEM-PDF S. 1](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Vor dem Gitter V3A zeichnet der Werksplan PE 603-T einen Koppelkondensator ohne lesbaren Wert; die Nachzeichnung hat ihn nicht. Im TU-Plan steht an dieser Stelle „10 KpF". — [SMEM-PDF S. 1–3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Klangregelung (passiv, zwei Regler): V3A-Anode → 22 nF → Zweig Bass: 47 k, Poti 1 M mit 2,2 nF (oben–Abgriff) und 22 nF (Abgriff–unten), 10 k gegen Masse, Abgriff über 100 k zum oberen Ende von VOLUME; Zweig Treble: 220 pF, Poti 1 M, 2,2 nF gegen Masse, Abgriff direkt zum oberen Ende von VOLUME. VOLUME 0,5 M, Abgriff über 330 k zum Mischpunkt. — [SMEM-PDF S. 1](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Ausgangsstufe: V4B-Anode direkt an Schiene 3, Kathode über 1,5 k und 47 k an Masse, Gitterableitung 1 M an den Verbindungspunkt, 100 pF vom Gitter gegen Masse, Ausgang 270 nF und 47 k; an der Kathode steht „150 V". — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Anzeige: V3B-Anode 22 nF → OA81 → Gitter EM84 mit 470 k, 1 M, 100 nF; Messwerte 8 V Signal, −15 V am Gitter; EM84-Anode über 470 k an Schiene 1. An der Kathode V3B (1 k) steht „9 V". — [SMEM-PDF S. 1](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Legende des TU-Werksplans (anderes Modell): Quadrat = Gleichspannung, Kreis = 1 kHz, Dreieck = 50 kHz (Lesung unsicher, könnte auch 60 kHz heißen), Stern = „Segnale Passante"; dazu „Rumore −45 db" und eine Zeile „Max Segn. … KHz" (Zahl unleserlich). Eingangspegel dort 10–15 mV, 600 mV hinter V4A. — [SMEM-PDF S. 2](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Anderes Modell (T7E): Aufnahmeverstärker mit passiver Filterung erster Ordnung, −6 dB/Oktave an beiden Enden; 220 pF am Wiedergabekopf filtert Bias-Reste; mit den neueren Photovox-Köpfen reicht der Frequenzgang bis etwa 10–12 kHz, beim T5E mit breiterem Spalt nur bis etwa 5 kHz; die Eingangsstufe hat keinen Kathodenwiderstand; die 47 k am Eingang kann man für Gitarren-Tonabnehmer entfernen. — [Effectrode, Binson Echorec Schematic](https://www.effectrode.com/knowledge-base/binson-echorec-schematic/)
- Auch die Export-Modelle geraten in Selbstschwingung. — [Effectrode, Export Trimpot Adjustment](https://www.effectrode.com/knowledge-base/echorec-export-trimpot-adjustment/)

### Inferences
- Die Angabe „150 V" an der Kathode V4B ist mit 160 V an der Anode und 48,5 k Kathodenlast nicht vereinbar (das wären 3,1 mA bei 10 V Anodenspannung, für eine ECC83 unmöglich). Die Zahl steht aber in Nachzeichnung und Werksplan gleich; vermutlich ist sie falsch zugeordnet. Der Zweifel des Repositorys ist berechtigt.
- Auch „9 V" an 1 k Kathodenwiderstand von V3B (9 mA) ist für eine ECC83 mit 100 k Anodenwiderstand unmöglich; die Spannungsangaben der Pläne sind also nicht durchweg verlässlich.
- Ein 500-Ω-Trimmer direkt hinter dem 47-nF-Koppelkondensator des Mischers würde die Stufe fast kurzschließen und die 0,8 V am selben Knoten verhindern. Die Annahme 0,5 MΩ ist elektrisch plausibel und wird durch den TU-Plan gestützt.
- 20 nF in Reihe mit 0–10 k an der Anode der Wiedergabestufe bildet zusammen mit dem Quellwiderstand der Stufe einen einstellbaren Höhenabfall; das ist die Wiedergabe-Entzerrung für den mit der Frequenz steigenden Kopfpegel.
- „Rumore −45 db" im TU-Plan gibt eine Größenordnung für den Störabstand der Geräte dieser Familie, ohne Bezugspegel und für ein anderes Modell.

### Gaps
- Kein gemessener Frequenzgang, Klirrfaktor oder Sättigungspegel eines PE 603 T gefunden.
- Werte der Bias-Spule in Henry: nicht veröffentlicht.
- Wert des Koppelkondensators vor V3A im PE 603-T: im Scan nicht lesbar.
- Ein zweiter Scan des Plans bei Elektrotanya (https://elektrotanya.com/binson_pe603t_echorec_sch.pdf/download.html) wurde nicht ausgewertet; der Download erfordert eine Interaktion.

## 5. Unterschiede zwischen 50-Hz- und 60-Hz-Geräten

### Takeaway
Ein europäisches 50-Hz-Gerät läuft am 60-Hz-Netz etwa 20 % schneller, die Echozeiten werden etwa 20 % kürzer. Werkseitige US-Geräte (Guild) hatten aber Motoren mit dünnerer Welle, die das ausgleichen; sie haben also die normalen Echozeiten.

### Cited Findings
- Die Motordrehzahl hängt von Netzfrequenz und Polzahl ab (2 Pole, 50 Hz: 3000 U/min synchron). Ein europäischer Echorec läuft in Amerika etwa 20 % schneller, die Verzögerung wird etwa 20 % kürzer. Antriebsraddurchmesser oder Spannung ändern die Geschwindigkeit nicht. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Guild-Geräte für die USA: „fitted with motors that had smaller diameter spindles to correct the gearing ratio". — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Gemessener Wellendurchmesser gut 0,1″ (Umfang etwa 0,31″); aus Drehzahl und Trommelumfang gerechnet ergäbe sich 0,36″. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Netzteil des PE 603-T: Primäranzapfungen 110–280 V, der Motor wird von den Anzapfungen gespeist; ein Umschalter für die Netzfrequenz ist im Plan nicht gezeichnet. — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Ein von Soundgas angebotener PE 603 T6 (sechs Köpfe) hat eine nachträglich eingebaute Drehzahlregelung. — [Soundgas, P.E. 603 T6](https://soundgas.com/product/binson-echorec-p-e-603-t6)

### Inferences
- 74,4 ms / 1,2 = 62,0 ms je Kopf gilt für ein 50-Hz-Gerät am 60-Hz-Netz. Für ein werkseitiges 60-Hz-Gerät gilt es nicht.
- Der Unterschied zwischen gemessenem (0,31″) und gerechnetem (0,36″) Wellenumfang zeigt, dass der Spaltpolmotor mit Schlupf läuft; die Drehzahl folgt der Netzfrequenz nur näherungsweise und hängt von Last und Lagerzustand ab.
- Bei höherer Geschwindigkeit wird bei gleicher Frequenz die aufgezeichnete Wellenlänge länger; Spalt- und Abstandsverluste sinken, das Echo wird heller. Das folgt aus der Physik, ein Messbeleg am Gerät fehlt.

### Gaps
- Ob es den PE 603 T ab Werk in einer 60-Hz-Ausführung gab: keine Quelle.
- Messwerte der Echozeiten eines Echorec am 60-Hz-Netz: keine gefunden.
- Das im Repository zitierte Soundgas-Zitat „Binson Echorecs were all manufactured with a fixed speed motor" habe ich auf den abgerufenen Seiten nicht wiedergefunden.

## 6. Abgleich mit dem Repository (docs/wisent/SCHALTPLAN.md und Kopfkommentar engine/src/wisent_core.hpp)

### Takeaway
Die Schaltungswerte des Repositorys stimmen Bauteil für Bauteil mit der Nachzeichnung und dem Werksplan des PE 603-T überein; echte Widersprüche gibt es nur an wenigen Stellen. Die wichtigsten: die Kopf-Induktivitäten (0,1 H angenommen, veröffentlicht 0,9 H und 0,3 H), die falsche Zuordnung „Nachzeichnung 0,5 M" beim Trimmer TM, und die 60-Hz-Aussage, die für Werksgeräte mit 60 Hz nicht gilt.

### Cited Findings

Widersprüche zu den Quellen:

- **Kopf-Induktivitäten.** SCHALTPLAN.md, Abschnitt Modell: „Kopf-Induktivitäten 0,1 H (angenommen)"; wisent_core.hpp Zeile 44 und 46: `lh_rec = 0.1`, `lh_pb = 0.1`. Veröffentlicht sind für die Photovox-Köpfe (B2/Export) 900 mH ±25 % für den Wiedergabekopf und 300 mH ±25 % für den Aufnahmekopf. Die Annahme liegt um den Faktor 9 bzw. 3 daneben. Ob der PE 603 T dieselben Köpfe hat, ist nicht belegt, die Widerstandswerte (600 Ω / 400 Ω) passen aber zu den vom Repository übernommenen. — [Effectrode, Head Specifications](https://www.effectrode.com/knowledge-base/binson-echorec-b2-and-export-head-specifications/)
- **Trimmer TM, Quellenzuordnung.** wisent_core.hpp Zeile 43: „TM, im Werksplan ‚0,5 K' (Schreibfehler; Nachzeichnung 0,5 M)"; SCHALTPLAN.md Zeile 37 ähnlich. Die Nachzeichnung von Duchert (Stand 12.10.97) zeigt an dieser Stelle ebenfalls „0,5 K", nicht 0,5 M. Der Wert 0,5 M selbst ist plausibel und steht im TU-Plan („0,5 MΩ"); falsch ist nur die Zuordnung zur Nachzeichnung. — [SMEM-PDF S. 1–3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- **60 Hz.** SCHALTPLAN.md Zeile 21: „Bei 60 Hz ergeben sich 62/123/185/247 ms"; Zeile 19 und wisent_core.hpp Zeile 215: „Drehzahl folgt der Netzfrequenz". Das gilt nur für ein 50-Hz-Gerät am 60-Hz-Netz. US-Geräte (Guild) hatten Motoren mit dünnerer Welle, die das Übersetzungsverhältnis korrigieren. Außerdem ist der Motor ein Asynchronmotor mit Schlupf. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- **Dauer einer Umdrehung.** SCHALTPLAN.md Zeile 122: „Umfang (375 mm, 0,82 s je Umdrehung bei 50 Hz)". Mit der gemessenen Drehzahl von 71 U/min sind es 0,845 s. Die 0,82 s folgen aus 375 mm / 457 mm/s, also aus der im Dokument selbst als unstimmig erkannten Geschwindigkeit. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- **Kopfabstand.** SCHALTPLAN.md Zeile 16 und Kopfkommentar: „Kopfabstand 34 mm". Effectrode schreibt „1.3″ (34mm)"; 1,3″ sind 33,0 mm. Zusammen mit der Geschwindigkeit (444 statt 457 mm/s) heben sich die beiden Rundungen auf: 74,4 ms je Kopf bleiben richtig. Betroffen sind nur wellenlängenabhängige Größen (Spalt- und Abstandsverlust), die das Modell mit einer um 3 % zu hohen Geschwindigkeit rechnet. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)

Nicht belegte oder nur von anderen Modellen übertragene Angaben:

- **Alle Trommeldaten stammen vom T7E.** SCHALTPLAN.md sagt das richtig („gemessen an einem T7E"); der Kopfkommentar in wisent_core.hpp nennt nur „Messwerte von Effectrode" ohne diesen Vorbehalt. Für den PE 603 T gibt es keine eigene Messung. Die Radiomuseum-Notiz „Delay time 350-375 ms" für die Transistor-Variante PE603T zeigt, dass die Übertragung nicht selbstverständlich ist. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/); [Radiomuseum PE603T (Halbleiter)](https://radiomuseum.org/r/binson_echorec_p_e_603_tpe603.html)
- **Gleichlauf 0,05 %.** SCHALTPLAN.md Zeile 93 und `wowA = 0.0005`: Die Zahl ist bei Effectrode der Wert des Plattenspielers Garrard 401, kein Messwert eines Echorec. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- **Rauschen −99 dB.** SCHALTPLAN.md Zeile 87 (als Annahme gekennzeichnet). Der TU-Werksplan nennt „Rumore −45 db" (anderes Modell, Bezugspegel nicht angegeben). Das reale Gerät rauscht demnach um Größenordnungen stärker, als die Annahme für den Draht allein vermuten lässt. — [SMEM-PDF S. 2](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- **Deutung der Betriebstasten** (REPEAT = G–X und F–N). Im Repository als Deutung gekennzeichnet; die Pläne zeigen für RIP und ECO dieselbe Verbindung. Die Deutung passt zur Beschreibung von Soundgas, ein Beleg aus Anleitung oder Messung fehlt. — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf); [Soundgas, P.E.603-T](https://soundgas.com/product/binson-echorec-pe603t-disc-echo-for-sale)
- **T-Rex-Angaben** (533 mm/s; 61/122/182/243 ms; „ohne Kopftasten keine Wiederholungen im Swell"): nicht nachprüfbar. Belegt ist für den T-Rex nur der Bereich 46–531 ms, ±20 % Drehzahl und „Swell = alle vier Köpfe". — [Sweetwater, T-Rex Quickstart](https://www.sweetwater.com/sweetcare/articles/t-rex-binson-echorec-magnetic-disk-delay-quickstart-guide/)
- **„Echorec Bible" (audioexmachina)**, Zuordnung Köpfe 1/2 an Röhre 2, 3/4 an Röhre 1: Quelle nicht gefunden. Dass je Kopf eine Triodenhälfte arbeitet, stützt die Planbezeichnung „1°-2° A B". — [SMEM-PDF S. 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- **Soundgas-Zitat zum Festdrehzahlmotor:** auf den abgerufenen Seiten nicht wiedergefunden. In der Sache gestützt: Catalinbread schreibt, die Scheibe laufe nur mit einer Geschwindigkeit; der Plan zeigt den Motor fest an den Trafoanzapfungen. — [Catalinbread Echorec Manual](https://c3.zzounds.com/media/ECHORECmanual-8e982c9aa1dd827e64f290fdbd704791.pdf)
- **Aufnahme-Tiefpass 12 kHz, Sättigung bei 3 V, Löschrest −50 dB, Abstand 31 µm:** im Repository als Annahmen bzw. Abgleich gekennzeichnet; keine Quelle bestätigt oder widerlegt sie. Die 12 kHz liegen am oberen Rand von Effectrodes „etwa 10–12 kHz" (T7E). — [Effectrode, Binson Echorec Schematic](https://www.effectrode.com/knowledge-base/binson-echorec-schematic/)

Bestätigte Angaben (gegen Nachzeichnung und Werksplan PE 603-T geprüft, keine Abweichung gefunden):

- Röhrenzuordnung V1–V6, EM84, OA81; Schienen 280/220/160 V. — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Eingang und V4A (47 k, 47 nF, 1 M, 100 k, 80 V); TD 1 M, 330 k, 47 k, 10 nF; 100 k ∥ 820 pF, 4,7 k zum Kontakt 7, INPUT 0,5 M, 10 nF. — [SMEM-PDF S. 1](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Mischer (47 k, 2 × 560 Ω, 130 V, 0,7 V); LENGTH OF SWELL 0,25 M mit 47 k darunter, 10 nF, 470 pF, 1 M; TF 0,25 M. — [SMEM-PDF S. 1](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Aufnahme (47 nF, 330 k ∥ 150 pF, 120 k, 560 k ∥ 10 nF, 47 k, 1,5 k ∥ 22 nF, 47 nF, 27 k; 0,8 V / 0,2 V / 1 V; „v 5" an der Kathode im Werksplan); Bias 0,6 mA, 50 kHz aus V6B. — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Wiedergabe (220 pF, 2,2 nF, 10 M, 47 k, 120 V, 20 nF + 10 k, 330 pF, 10 nF, 0,5 M, 330 k; 0,5 V); Matrix (4 × 100 k je Reihe, 220 k, 270 k, 470 k); Betriebstasten wie beschrieben; fehlender bzw. vorhandener Koppelkondensator vor V3A. — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- V3A, Klangregelung, VOLUME, V4B, Ausgang, Anzeige; Poti-Kennbuchstaben „0,25 A", „0,5 B", „1 MA". — [SMEM-PDF S. 1 und 3](https://www.smemmusic.ch/sites/default/files/2024-05/binson_pe603t_echorec.pdf)
- Trommel: 4,7″, 71 U/min, 18 ips, 34 mm, 74/148/222/296 ms gegenüber „approximately 75 ms"; etwa 100 Windungen 0,1 mm, flach abgefräst; Spalte 10 µm und 5 µm; 400–500 Ω und 600–700 Ω; Alnico-Löschmagnet; Spaltpolmotor. Das Repository gibt Effectrode richtig wieder; der Draht ist genauer „Edelstahl" (Chrom-Nickel), nicht einfach Stahl. — [Effectrode, Memory System](https://www.effectrode.com/knowledge-base/binson-echorec-memory-system/)
- Soundgas: vier Kopfwahlschalter und vier Rückkopplungsschalter für Repeat und Swell. — [Soundgas, P.E.603-T](https://soundgas.com/product/binson-echorec-pe603t-disc-echo-for-sale)

### Inferences
- Folgen der zu kleinen Kopf-Induktivität: Mit 0,9 H und 220 pF liegt die Resonanz des Wiedergabekreises rechnerisch bei 11,3 kHz, mit 0,1 H bei 33,9 kHz. Das Modell hat also keine Resonanzüberhöhung im Hörbereich, das Original vermutlich schon (bedämpft durch den Kopfwiderstand und Verluste). Das betrifft den Höhenfrequenzgang des Echos und damit die Schleifenverstärkung bei hohen Frequenzen, auf die das Modell den Abstand (31 µm) und den Trimmer TF abgeglichen hat. Beim Aufnahmekopf verschiebt sich die Eckfrequenz der Stromspeisung über 27 k von 43,7 kHz (0,1 H) auf 14,5 kHz (0,3 H), also −3 dB Aufnahmestrom bei 14,5 kHz statt praktisch konstantem Strom.
- Effectrode ist bei der Aufnahmekopf-Induktivität selbst uneinheitlich: Die Bias-Rechnung verwendet 0,9 H und 600 Ω, das Datenblatt nennt 300 mH und 400 Ω für den Aufnahmekopf. Das Datenblatt ist die verlässlichere Angabe.
- Die Wahl „60 Hz" im Modell bildet ein europäisches Gerät am US-Netz ab, kein US-Gerät. Wenn das so gemeint ist, sollte es in der Dokumentation stehen.
- Der im Auftrag genannte 12-Stufen-Kopfschalter ist kein Fehler des Repositorys: Das Modell rechnet zu Recht mit Tasten (`out[4]`, `fb[4]`), wie sie der PE 603 T hat.
- Bedienelemente, die das Original hat und die in den gelesenen Repository-Texten nicht vorkommen: Buchse „Echo off" (Fußschalter, schließt das Echo vor VOLUME kurz) und die Premixer-Buchse. Das sind Auslassungen, keine falschen Angaben.

### Gaps
- Geprüft wurden nur docs/wisent/SCHALTPLAN.md und die Zeilen 1–140 sowie die Kommentare zur Trommel in engine/src/wisent_core.hpp, nicht der Rechenkern oder die Tests.
- Das Repository nennt als Quelle lokale Kopien der Pläne, die nicht im Repository liegen. Ich habe gegen die SMEM-Kopie geprüft; sollte die lokale Kopie der Nachzeichnung eine andere Fassung sein, könnte die TM-Beschriftung dort abweichen (dieselbe Standangabe 12.10.97 spricht dagegen).
- Die Vergleichspläne Echorec 2 (4-60/1-61) und Guild T6F-A, die das Repository nennt, lagen mir nicht vor.
