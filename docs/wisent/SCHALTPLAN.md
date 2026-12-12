# Wisent Echoreck: Schaltplan und Modell (Nachbau des Binson Echorec PE 603 T)

Röhren-Echogerät mit Magnettrommel: ein Aufnahmekopf, vier Wiedergabeköpfe, Löschmagnet. Vorlage ist der PE 603 T (Wahl des Nutzers).

Quellen (nicht im Repository, docs/wisent/):
- „Echorec PE603T“, Nachzeichnung von H.-J. Duchert, Stand 12.10.97, „Alle Angaben ohne Gewähr“: Werte und Spannungen.
- „Wiring diagram of the P.E. 603-T Echorec“: Werksplan, dieselbe Schaltung, schwer lesbar; zum Abgleich der Nachzeichnung.
- Zum Vergleich: Echorec 2 (Plan 4-60/1-61), Guild T6F-A, PE 603, PE 603 TU (1969).

Trommel (Effectrode, „Binson Echorec memory system“, gemessen an einem T7E, nicht am PE 603 T; für die Transistorfassung des PE 603 T nennt Radiomuseum „Delay time 350-375 ms“, die Übertragung ist also nicht belegt):
- Trommel 4,7″, 71 U/min, Bandgeschwindigkeit „18 ips“ = 457 mm/s bei 50 Hz. Die Angaben passen nicht ganz zusammen: 4,7″ · π = 375 mm, bei 71 U/min
  also 444 mm/s (3 % weniger). Bis 1.9 rechnete das Modell mit 457 mm/s und 34 mm; ab 1.10 mit 443,8 mm/s und 33,02 mm (1,3″ = 33,0 mm): gleiche 74,4 ms, dazu 71 U/min (0,845 s je Umdrehung).
  Prüfung 2026-11-24: Effectrode rundet den Umfang auf 15″ (richtig 14,77″); die Verzögerungen nennt Effectrode „approximately 75ms … 150ms …
  225ms … 300ms“, andere Quellen 74 / 148 / 222 / 296 ms. Maßgeblich sind die Verzögerungen: 74,4 ms je Kopfabstand liegt dazwischen.
  (Die T-Rex-Angaben 533 mm/s und 61/122/182/243 ms und ein Soundgas-Zitat zum Festdrehzahlmotor ließen sich bei der Prüfung 2026-12 nicht wiederfinden.)
- Kopfabstand 1,3″ = 33,0 mm, daraus 74,4 / 148,8 / 223,2 / 297,6 ms (gerundet 74 / 149 / 223 / 298).
- Speicher: etwa 100 Windungen Stahldraht 0,1 mm, außen flach geschliffen.
- Spalt Aufnahme 10 µm, Wiedergabe 5 µm; Aufnahmekopf 400–500 Ω.
- Löschen mit Alnico-Dauermagneten. Asynchronmotor (Spaltpol), Drehzahl folgt der Netzfrequenz mit Schlupf.

Bei 60 Hz ergeben sich 62,0 / 124,0 / 186,0 / 248,0 ms, aber nur für ein 50-Hz-Gerät am 60-Hz-Netz: Werksgeräte für die USA hatten Motoren mit dünnerer Welle (Effectrode).

## Signalweg (Werte aus der Nachzeichnung)
- **Eingang:** Buchse mit 47 k gegen Masse, 47 nF, 1 M → V4A (½ ECC83).
  - Anode 100 k an B+3 (160 V), Kathode an Masse (Anlaufvorspannung über 1 M). Plan: Anode 80 V; Modell 68 V.
- **Hinter V4A** (47 nF):
  - TD 1 M (Trocken-Trimmer) → 330 k → Mischpunkt (47 k gegen Masse) → 10 nF → V4B.
  - 100 k ∥ 820 pF → Knoten 6 → INPUT 0,5 M → 10 nF → V5A. Die 4,7 k an Knoten 6 führen zur Buchse 7 und sind im Modell offen.
  - Plan: 0,06 V bei 1 kHz hinter V4A (der Eingangspegel steht nicht im Plan) und 0,04 V. Am Abgriff hängen 330 k + 47 k: das
    Verhältnis 2/3 ergibt sich unter dieser Last bei Stellung 0,87 (wisenttest dc). Bis 1.7 stand TD auf 0,67, dem Verhältnis ohne Last; belastet
    ergab das 0,42, das trockene Signal lag also 4 dB zu tief gegen das Echo (unabhängige Prüfung 2026-11-24). Die 0,04 V stehen in beiden Werksplänen
    an der Buchse unter den 4,7 k (Knoten 6), nicht am Schleifer von TD (Prüfung 2026-12); 0,87 ist damit eine freie Grundstellung, die das Verhältnis 2/3 nachbildet.
- **Mischer:** V5A + V5B (ECC83), gemeinsame Anode, 47 k an B+2 (220 V), Kathoden je 560 Ω. Plan: Anode 130 V, Kathode 0,7 V; Modell 113 V und 0,64 V.
  - Gitter V5B: 10 nF vom Abgriff LENGTH OF SWELL (0,25 M; darunter 47 k gegen Masse), 470 pF, 1 M. V5A hat ebenfalls 1 M Gitterableitung.
  - Oberes Ende von LENGTH OF SWELL am Abgriff von TF (0,25 M, Trimmer) an F.
- **Aufnahme:** Mischer → 47 nF → R1 → 330 k ∥ 150 pF → Gitter V6A.
  - R1 hat TM 0,5 M gegen Masse (im Werksplan und in der Nachzeichnung „0,5 K“, Schreibfehler: als 0,5 kΩ läge der Aufnahmeweg fast an Masse; 0,5 MΩ steht im Plan PE 603 TU), Abgriff zur Anzeige. Vom Gitter V6A geht es über 120 k nach Y; Y hat 560 k ∥ 10 nF gegen Masse.
  - V6A (½ ECC82): Anode 47 k an B+1 (280 V), Kathode 1,5 k ∥ 22 nF. Plan: 130 V, Modell 130,5 V; Kathode Plan etwa 5 V („v 5“ im Wiring diagram), Modell 4,8 V.
  - Ausgang über 47 nF und 27 k zum Aufnahmekopf TR. Vormagnetisierung 0,6 mA bei 50 kHz aus V6B (Oszillator). V6B rechnet das Modell nicht.
  - Plan bei 1 kHz: 0,8 V am Mischer, 0,2 V am Gitter, 1 V an der Anode. Modell mit INPUT ganz auf: 1 mV am Eingang ergibt 1,2 V an der Anode (beim Planeingang 1,185 V).
- **Wiedergabe:** je Kopf ½ ECC83 (V1A, V1B, V2A, V2B).
  - Dass jede Hälfte zu einem Kopf gehört, sagt die „Echorec Bible“ (audioexmachina): Köpfe 1/2 an Röhre 2, 3/4 an Röhre 1. Der Plan zeichnet die Stufe einmal („1-2 AB“).
  - Kopf ∥ 220 pF → 2,2 nF → Gitter (10 M), Kathode an Masse. Anode 47 k an B+3 (Plan 120 V).
  - An der Anode: 20 nF + TSC (10 k, Trimmer „shunt caps“), 330 pF gegen Masse, 10 nF → H.
  - An H: TSW 0,5 M (Trimmer Swell-Pegel), Abgriff → 330 k → Swell-Schiene W. Plan: 0,5 V an H bei 1 kHz.
- **Schaltermatrix:** je Kopf zwei Tasten.
  - Obere Reihe: H → 100 k → Schiene T → 220 k → N (270 k gegen Masse).
  - Untere Reihe: H → 100 k → Schiene B → 220 k → X (270 k gegen Masse).
  - Echo-Gitter G mit 470 k gegen Masse. Vor dem Gitter liegt laut Wiring diagram des PE 603 T ein Koppelkondensator (Wert nicht angegeben; die
    Nachzeichnung lässt ihn weg). Ab 1.8 im Modell mit 10 nF wie im Werksplan des PE 603 TU („10 KpF“): Hochpass um 25 Hz, BASS 0/10 bei 100 Hz
    −24,1 / −0,6 dB statt −23,8 / −0,3 dB.
- **Betriebstasten** (verriegelt; Swell mit drei Kontaktpaaren, Repeat und Echo mit je einem):
  - SWELL: G–W, F–N (zwei Paare).
  - REPEAT: G–X.
  - ECHO: G–X.
- **Echo-Ausgang:** G → 10 nF (ab 1.8, siehe unten) → V3A (½ ECC83, Anode 47 k an B+2, Kathode 1,5 k ∥ 22 nF; Plan 1,4 V) → 22 nF → passive Baxandall-Klangregelung → VOLUME 0,5 M → 330 k → Mischpunkt.
  - BASS: 47 k, 1 M mit 2,2 nF/22 nF, 10 k; Abgriff über 100 k.
  - TREBLE: 220 pF, 1 M, 2,2 nF.
- **Ausgangsstufe:** V4B (½ ECC83) als Kathodenfolger: Kathode 1,5 k + 47 k, Gitterableitung 1 M vom Abgriff dazwischen (gebootstrappt), 100 pF vom Gitter gegen Masse; Ausgang 270 nF / 47 k.
  - Der Plan nennt 150 V an der Kathode. Mit 160 V an der Anode ist das als Kathodenfolger nicht möglich; das Modell rechnet etwa 35 V.
- **Anzeige:** R1 → TM → V3B → OA81 → EM84 (Gleichrichtung 470 k / 1 M / 100 nF). Modell ab 1.10: Spannung an R1/TM vor der Entzerrung je Sättigung, Anstieg 47 ms (470 k · 100 nF), Abfall 0,1 s (bis 1.9: Kopfstrom, 10 ms; reagierte auf Höhen 6 bis 11 dB stärker).

## Deutung der Schaltermatrix
Die Nachzeichnung zeigt die Kontaktpaare offen und ohne Ruhe-/Arbeitskontakt. F ist nur über Swell an N angeschlossen; Repeat und Echo verbinden beide G–X. Wörtlich genommen hätte REPEAT dann keine Rückkopplung.

Die Beschreibungen des Geräts sagen dagegen:
- Soundgas: vier Kopfwahltasten, dazu vier Rückkopplungstasten für Repeat und Swell.
- T-Rex: im Swell-Betrieb spielen alle vier Köpfe; sind die Kopftasten aus, gibt es im Swell keine Wiederholungen.

Das Modell deutet daher:
- **Untere Reihe** = Köpfe zum Ausgang (Schiene B → X).
- **Obere Reihe** = Köpfe in die Rückkopplung (Schiene T → N).
- **ECHO:** G–X, keine Rückkopplung.
- **REPEAT:** G–X und F–N.
- **SWELL:** G–W (alle Köpfe über TSW) und F–N.

LENGTH OF SWELL läuft nicht bis null, weil unter dem Poti 47 k liegen. In REPEAT bleibt daher immer eine zweite Wiederholung bei etwa −14 dB. In ECHO wirken die oberen Tasten nicht als Rückkopplung, koppeln aber über die Matrix einen zweiten Kopf mit etwa −20 dB auf den Ausgang (Prüfung 2026-12: −19,8 dB).

## Modell (engine/src/wisent_core.hpp)
- **Elektronik:** Netz im Zeitbereich (dk.hpp), Röhren nach Dempwolf (12AX7) bzw. Koren-Form mit Messwerten (12AU7), Röhrenkapazitäten. Abbruchgrenze des Newton-Verfahrens im Aufnahmenetz ab 1.10 1e-7 V (vorher 1e-5 V, ab dem zweiten Durchgang 1e-4 V: bei Millivolt-Signalen 3 % Rest bei −60 dBFS; jetzt 0,07 % bei LEVEL 20 mV). Regler und Tasten ändern ab 1.10 nur Widerstandswerte im bestehenden Netz (dk::InPlace, Rang-1-Korrekturen, ohne Speicheranforderung; gegen neu übersetzt bis 3e-11 relativ). Ein nicht endlicher Eingangswert wird 0, Beträge über 100 FS begrenzt; ein nicht endlicher Ausgang setzt den Kern in den Ruhezustand (Core::rest).
  - Zwei Teilnetze: Aufnahme (V4A, V5A, V5B, V6A; nichtlinear) und Wiedergabe (Kopfstufen, Matrix, Klangregelung und V4B linear; V3A als Röhre, ab 1.1). Beide rechnen ab 1.10 mit derselben Rate (bis 48 kHz doppelt; vorher die Wiedergabe mit einfacher Rate: Kopfresonanz durch die Trapezregel bei 16 kHz, REPEAT pfiff bei 44,1/48 kHz und schneller Trommel schon bei LENGTH OF SWELL 0; Höhen und Schleifenlaufzeit hingen an der Rate). V3A: Kathode 1,40 V (Plan 1,4 V); bei Normaldrehzahl praktisch linear, sie begrenzt den Echopegel erst bei schwingender Schleife mit schneller Trommel. Schwingende Schleife: bei 50 Hz etwa −18 dBFS Spitze (Draht gesättigt), bei 60 Hz und 2× etwa +1 dBFS, mit BASS und TREBLE 10 etwa +9 dBFS.
  - Übergabe zwischen den Teilnetzen: Abgriff TD (ab 1.10 in der Wiedergabe als Leerlaufspannung hinter dem Innenwiderstand des Abgriffs, beim Einrichten gemessen: Quelle an p1 38 kΩ, bei 0,87 etwa 141 kΩ; vorher ideale Quelle, Echo 0,3 dB zu leise) und Gitter V5B (mit 36 pF Eingangskapazität der Röhre am Ende der Rückkopplung, ab 1.10). Nicht gerechnet: der Rückweg Echo → Mischpunkt → TD → INPUT (bei INPUT 10 bis −17 dB Schleifenverstärkung, Prüfung 2026-12).
- **Überabtastung:** IIR-Halbbänder (elliptisch, 8 Koeffizienten), ab 1.10 nur an Ein- und Ausgang. Sperrdämpfung 99 dB, Laufzeit 3 Abtastwerte. Ab 88,2 kHz rechnet das Gerät mit der einfachen Rate (Latenz 0); ab 176,4 kHz mit der halben, ab 352,8 kHz mit einem Viertel der Rate (Halbbänder hinunter und hinauf; Latenz 8 bzw. 22 Abtastwerte, gemessen).
- **Anodenspannungen:** ideal (Netzteil nicht gerechnet, Annahme).
- **Trommel:**
  - Aufnahme: Tiefpass 12 kHz (Selbstlöschung durch die Vormagnetisierung, angenommen), dann tanh-Sättigung. Die Sättigung setzt bei 3 V an der Anode V6A ein (9,5 dB über 1 V an der Anode; beim Planeingang 8,1 dB darüber; angenommen).
  - Löschrest des Dauermagneten −50 dB von der Stelle eine Umdrehung zurück (angenommen); Rauschen des Drahts −99 dB relativ zur Sättigung (weiß, vor der Ableitung der Wiedergabe; angenommen). Am Ausgang lag bis 1.9 der Abbruchfehler des Lösers darüber (−111 dBFS); ab 1.10 bestimmt das Drahtrauschen das Ruhegeräusch.
  - Wiedergabe: d/dt mal Abstandsverlust e^(−2π·d·f/v) mal Spaltverlust (5 µm), als linearphasiges FIR (Tukey-Fenster, ±1,2 ms bei 50 Hz und schneller, ab 1.10 bei langsamer Trommel bis ±4,8 ms: vorher fehlten bei 0,25× 3,2 dB bei 50 Hz) beim Schreiben, gespeichert je Stelle der Spur; die vier Köpfe lesen dieselbe gefilterte Spur. Abweichung vom Ziel: 50 Hz bis −0,8 dB, ab 300 Hz (schneller: ab 300 Hz · Geschwindigkeit) unter 0,15 dB, bei jeder Rate und Geschwindigkeit. Vorzeichen: positive Ableitung (Polarität der Köpfe im Gerät unbekannt, angenommen).
  - 60 Hz: dieselbe Normierung wie bei 50 Hz (höhere Geschwindigkeit, weniger Abstandsverlust: +0,6 dB bei 1 kHz, mehr Höhen).
  - **Varispeed (ab 1.1, Modell):** Der PE 603 T läuft fest mit dem Netz (im Plan nur Spannungsabgriffe des Motors). Regelbare Drehzahl gab es nur als späteren Umbau mit neuem Motor. Im Modell 0,25× bis 2× auf die Netzdrehzahl. Wiedergabe-FIRs auf einem Raster √1,2^i (0,23 … 2,49 · v50; 50 und 60 Hz liegen darauf), dazwischen gemischt. Der Aufnahme-Tiefpass wächst mit der Geschwindigkeit (Wellenlänge); die Drehzahl gleitet in 0,4 s. Ab 1.10 führt die Trommel den Ort der Spur mit (aufsummierter Weg je geschriebenem Wert); ein Kopf liest die Stelle mit X(jetzt) − X(Stelle) = Abstand. Beim Drehzahlwechsel hört man so v(jetzt)/v(Aufnahme) (bis 1.9 Verzögerung Abstand/v(jetzt): beim Schwenk 0,25 → 2 bis 55-fache Leserate, beim Abbremsen rückwärts; wisenttest speed).
  - Schwelle der Schleife (REPEAT, LENGTH OF SWELL) über r = v/v50, ein Kopf: 0,55 → 0,99; 0,7 → 0,91; 1,0 → 0,80; 1,2 → 0,71; 1,4 → 0,57; 1,7 → 0,37; 2,0 → 0,19; 2,4 → 0,03; unter etwa 0,55 schwingt sie nicht. Mehrere Köpfe (Originalstellung, schlechteste Kombination): bei 1,0 zwei Köpfe 0,68, drei 0,68, vier 0,68; Tabelle `loopThreshold(r, n, orig)` mit einer Schranke für verschobene Köpfe (wisenttest table erzeugt, wisenttest thr prüft gegen `Core::loopMax` und im Zeitbereich). Bei 44,1 bis 192 kHz gleich (unter 44,1 kHz bei schneller Trommel bis 0,035 tiefer). Schleife bei 0,5 und 50 Hz: höchstens −3,2 dB bei 680 Hz, 400–3000 Hz innerhalb 1,3 dB, 100 Hz −11,6 dB, 10 kHz −22 dB; an der Schwelle bei 50 Hz um 680 Hz, bei 60 Hz um 2,9 kHz.
  - d = 33 µm wirksam bei 443,8 mm/s (Draht 0,1 mm, Abstand, Dicke), abgeglichen, kein Messwert: ab 1.10 so, dass das Echo bis 8 kHz mit den neuen Köpfen klingt wie 1.9 (31 µm bei 457 mm/s) auf 0,3 dB. Damit fällt die Schleifenverstärkung über 3 kHz ab, und Wiederholungen werden dunkler. Mit 8 µm schwang die Schleife bei 4–10 kHz.
  - Gleichlauf: ±0,05 % einmal je Umdrehung als Schwankung der Bahngeschwindigkeit (ab 1.10; vorher als Schwankung der Verzögerung, bei langen Köpfen 15-fach zu groß). Der Wert stammt bei Effectrode vom Plattenspieler Garrard 401, kein Echorec-Messwert (Effectrode: bei gewartetem Gerät unhörbar).
  - Kopfspannung so abgeglichen, dass 1 V an der Anode V6A (1 kHz) 0,5 V an H ergibt (beides Planangaben). Ab 1.10 mit fester Bezugseinstellung (Regler in Grundstellung, TD 0,87, alle Kopftasten aus), vorher mit der Einstellung beim Einrichten (Kopfempfindlichkeit bis +1,37 dB mit allen Tasten, Ausgang bis +0,23 dB; Prüfung 2026-12, F3).
- **Köpfe** (ab 1.10): Photovox-Datenblatt für B2/Export (Effectrode, Head Specifications): Wiedergabekopf 900 mH ±25 %, 600 Ω; Aufnahmekopf 300 mH ±25 %, 400 Ω; ob der PE 603 T dieselben Köpfe hat, ist nicht belegt. Modell: Wiedergabe 0,9 H, 650 Ω, dazu 68 kΩ parallel zur Induktivität (Wirbelstromverlust, angenommen): Resonanz mit 220 pF bei etwa 10,6 kHz (Effectrode: „bis etwa 10–12 kHz“), am Knoten des Kopfs höchstens +3,5 dB bei 9,2 kHz gegen 1 kHz; ohne Verlust +32 dB. Aufnahme 0,3 H, 450 Ω (−1,35 dB bei 15 kHz). Bis 1.9 beide 0,1 H (angenommen). Kopflagen 2, 3, 4 mit fester Abweichung +0,10 / −0,05 / +0,07 mm vom genauen Abstand (Annahme, ab 1.10): mit genau gleichen Abständen kam die Summe mehrerer Schleifen nicht mit Phase 0 zustande, mehrere Rückkopplungsköpfe schwangen bei 50 Hz fast nie (F16).
- **Trimmer:**
  - TF = 0,40 (ab 1.10; bis 1.9 0,35): in REPEAT mit einem Kopf schwingt die Schleife ab LENGTH OF SWELL 0,80 (Handbuch: „Swell oder Repeat, LENGTH OF SWELL 8 oder 9 → Selbstschwingen“; vorher ab 0,89 bis 0,91).
  - TSC = 5 k (Mitte). TSW ganz offen (ab 1.1; vorher Mitte: SWELL je Kopf 11 dB leiser als ECHO/REPEAT). Offen ist SWELL je Kopf noch etwa 4 dB leiser, lauter geht es mit der Schaltung nicht.
  - TD (Trocken-Anteil) als Modell-Regler DRY (ab 1.1); der Ausgang ist auf die Planstellung geeicht (ab 1.8: 0,87, Regler 8,7; bis 1.7: 0,67).
    Projekte mit DRY 6,7 aus früheren Fassungen behalten diese Stellung und klingen dadurch 4 dB leiser bei gleichem Verhältnis Echo/trocken. Zustände von 1.0 (ohne DRY) laden ab 1.10 mit 6,7 wie damals (vorher mit dem Grundwert 8,7).
- **Potis:** Kennbuchstaben im Werksplan: LENGTH OF SWELL „0,25 A“, BASS und TREBLE „1 MA“, INPUT und VOLUME „0,5 B“. Das Modell rechnet „A“ linear
  und „B“ logarithmisch (15 % in der Mitte, angenommen); die Funktion im Kern heißt aus alter Zeit `taperA`.
- **Klangregelung:** BASS und TREBLE linear; Rechtsanschlag = mehr Tiefen bzw. Höhen (wisenttest tone). Die Mittelstellung ist nicht linear im Frequenzgang.
- **Übersprechen:** Abgeschaltete Köpfe kommen über die Swell-Schiene W (TSW-Abgriffe, je 330 k) mit etwa −36 dB gegen das Echo auf einen eingeschalteten Kopf (TSW offen; bei TSW in Mittelstellung etwa −50 dB).
- **Ausgang:** so geeicht, dass trocken = Eingang (1 kHz), mit der Bezugseinstellung. Das trockene Signal ist wie im Plan umgedreht (umkehrende Stufe V4A, dann Kathodenfolger); die Seite spielt Bypass mit derselben Polarität.
- **Echo gegen trocken (Prüfung der Werkseinstellung 1.0):** Der trockene Weg geht vor INPUT ab (TD), INPUT regelt nur den Weg auf die Trommel. Aus 0,06 V hinter V4A folgen etwa 1 mV am Eingang (gerechnet; im Plan steht kein Eingangspegel). Steht INPUT so, dass der Draht gerade sättigt, liegt das Echo bei VOLUME 10 etwa bei (−15 dB − Spitzenpegel in dBFS) gegen trocken (LEVEL 200 mV; bis 1.7 mit TD 0,67: −11 dB). Mit der Werkseinstellung von 1.0 (VOLUME 8) lag das Echo etwa 10 dB unter dem trockenen Signal und SWELL etwa 21 dB darunter; das war kaum hörbar. Ab 1.1: VOLUME 10, TSW offen, DRY als Regler.

## Taumeln WOBBLE (ab 1.2, Modell, nicht am Gerät)

Abgenutzte Trommel: die Scheibe läuft nicht plan. Der Abstand Kopf–Draht wächst einmal je Umdrehung sinusförmig um bis zu 30 µm (WOBBLE 10) über die 33 µm des Modells.
Starre Scheibe auf fester Achse: jede Stelle des Drahts behält ihren Abstand, beim Aufnehmen wie beim Abspielen; der Zusatzverlust hängt also an der Stelle der Spur
(für alle Köpfe gleich, jeder Kopf liest die Stelle zu seiner Zeit). Abstandsverlust nach Wallace e^(−2π·d·f/v), beim Aufnehmen wie beim Abspielen angenommen,
zusammen die doppelte Strecke. Gerechnet als Poisson-Kern der Breite 2·Δd/v längs der Spur (Fourier-Paar von e^(−2π·τ·|f|)), je Abtastwert über das Intervall
integriert, bis 200 Breiten lang (höchstens 4 ms; ab 1.10, vorher 20 Breiten: −0,28 dB breitbandig), aus einer Tabelle mit 160 log-gestuften Breiten (linear gemischt), auf die Kopfspannung der Spur,
4 ms hinter der zuletzt gerechneten Stelle (die Köpfe lesen 8 ms und mehr dahinter). Abweichung vom Ziel bis 30 dB Verlust höchstens 0,04 dB, unter 125 Hz bis 0,06 dB (wisenttest wob). Bei 50 Hz und
WOBBLE 10: Echo bei 1 kHz schwankt über eine Umdrehung um 7,6 dB (Rechnung 7,4 dB). Die Anzeigen (Frequenzgang, Echomuster) zeigen die plane Trommel. Ab 1.10 gleiten WOBBLE und das Leiern in etwa 0,1 s zum neuen Wert (vorher Sprung: Knackser beim Umschalten).


Ab 1.4 leiert die Trommel dabei auch (ausgeschlagene Lagerung, Wunsch des Nutzers „der wobble regler macht noch zu wenig“, Wahl „Tonhöhe mit schwanken“): Bahngeschwindigkeit v(t) = v·(1 + (g + s)·sin 2πφ) mit s bis 1 % (`Core::WOBSPD`, WOBBLE 10) und dem Gleichlauf g = 0,05 %, φ die Phase der Umdrehung. Ab 1.10 folgt die Tonhöhe aus dem Ort der Spur (Abschnitt Varispeed), vorher als Verzögerungsformel. Tonhöhe ±2(g + s)·sin(π·L/Umfang): bei 50 Hz Kopf 1 ±0,6 %, Kopf 2 ±1,1 %, Kopf 4 ±1,9 % (wisenttest wobpitch, Kopf 2 gemessen ±1,11 %).

## Kopfstellungen HEAD 1–4 (ab 1.4, Modell, nicht am Gerät)
Wunsch des Nutzers: Köpfe verschiebbar, Echozeiten bis etwa 1000 ms; Wahl „ein Regler je Kopf“. Je Wiedergabekopf eine Lage längs der Trommel, eingestellt als Verzögerung bei 50 Hz ohne Varispeed, 20 … 770 ms (`Core::HEAD_MIN/HEAD_MAX`; Original `HEAD_MS0` · 1, 2, 3, 4 = 74,4 / 148,8 / 223,2 / 297,6 ms). Grenze: Köpfe und Löschmagnet müssen auf den Umfang (375 mm, 0,845 s je Umdrehung bei 50 Hz) passen. Über 770 ms nur mit VARISPEED (0,75×: 1027 ms). In `Drum` als Vielfache `hm` des Kopfabstands (Original genau 1, 2, 3, 4 → bitgleich zu 1.3), gleitet in etwa 0,15 s bei 50 Hz, ab 1.10 bei langsamer Trommel entsprechend langsamer (gleiche Leserate; vorher bei 0,25× −19 bis +21). Echomuster für die Anzeigen (`Core::patternT`) aus Ereignissen mit genauen Laufzeiten, Ausgabe auf 1-ms-Raster.
LINK (ab 1.5, Modell; Wunsch des Nutzers „ein schalter der die Kopfe zueinander sperrt“, Wahl „Im Verhältnis“): Kippschalter neben den Kopfknöpfen, Parameter 24. Ein: Dreht man einen HEAD-Knopf, werden alle vier mit demselben Faktor multipliziert (Ausgang: die Stellungen zu Beginn des Ziehens), begrenzt so, dass jeder Kopf in 20 … 770 ms bleibt; landen alle vier auf ±0,3 ms am Original, genau das Original. Doppelklick stellt dann alle vier auf das Original. Nur Bedienung (Oberfläche und Seite), der Kern bekommt wie bisher vier Stellungen; Grundstellung aus, alte Projekte laden mit LINK aus.

## Prüfung (engine/tests/wisenttest.cpp)
- Ruhespannungen siehe oben.
- Echozeiten (Mitte eines Stoßes von 1 ms) bei 50 Hz: 74,9 / 149,6 / 223,5 / 298,3 ms (Kopflage 74,4 / 149,0 / 223,1 / 297,8 ms + 0,5 ms + 3 Abtastwerte Laufzeit; ab 1.10 ohne den zusätzlichen Abtastwert der Trommel); bei 60 Hz 62,5 / 124,8 / 186,5 / 248,6 ms.
- Rückkopplung (REPEAT, ein Kopf), Verhältnis 2./1. Wiederholung: −13,6 dB (LENGTH OF SWELL 0), −3,3 dB (0,5), −0,6 dB (0,75). Kleinsignal-Echomuster (Anzeige der Seite) gegen den Zeitbereich auf 0,15 dB.
- Schleife erreicht 0 dB: siehe Schwelle oben (wisenttest thr; Zeitbereich 0,03 unter der Schwelle abklingend, 0,03 darüber wachsend, für einen und mehrere Köpfe).
- Mehrere Rückkopplungsköpfe (ab 1.10 mit den festen Abweichungen der Kopflagen) schwingen früher als einer: bei 50 Hz zwei Köpfe je nach Paar ab 0,68 bis 0,74, alle vier ab 0,68 (bis 1.9 mit genau gleichen Abständen bei 6, 8 und 10 still, Prüfung 2026-12; die Aussage „zwei Köpfe wachsen bei 1,0 bis in die Sättigung“ galt nur in einem bestimmten Einrichtzustand und schwach).
- Abtastraten (wisenttest rate): trocken und Echo bei 1 / 10 / 15 kHz bei 44,1, 48 und 96 kHz auf 0,2 dB gleich; Varispeed 2 mit LENGTH OF SWELL 0 klingt bei jeder Rate ab.
- Latenz (wisenttest lat): 3,07 Abtastwerte bis 48 kHz, 0 bei 88,2/96 kHz, 8,1 bei 176,4/192 kHz, 22,4 bei 352,8/384 kHz.
- Rechenzeit ab 1.10: etwa 8 µs je Abtastwert bei 48 kHz (lautes Rauschen, 38 % eines Kerns auf dem langsamen Prüfrechner; 1.9 auf demselben Rechner 27 %), bei schwingender Schleife mit schneller Trommel etwa 50 %. Mehr als bisher, weil die Wiedergabe mit doppelter Rate und die Aufnahme mit engerer Abbruchgrenze rechnet. Speicheranforderungen in tick, apply und rest: keine (wisenttest inplace).
- WebAssembly gegen C++: −109 dB (Mathematik-Bibliotheken, durch Newton und Rückkopplung verstärkt); läuft ab 1.10 in scripts/linux-tests.sh mit dem in die Seite eingebetteten Kern.
- Aliasing (Sinus 2,9 kHz, ohne Gleichlauf und Rauschen, nicht harmonische Anteile gegen Grundton, ECHO Kopf 1): bis −10 dBFS bei INPUT 0,4 und bis −20 dBFS bei INPUT 0,8 unter −108 dB (1.9: −68 dB, dort lag der Abbruchfehler des Lösers darüber); bei starker Übersteuerung (INPUT 0,8 und −10 bzw. 0 dBFS, Aufnahme weit über der Sättigung) −38 bzw. −40 dB. V3A ohne Überabtastung bei 44,1/48 kHz gibt es ab 1.10 nicht mehr (das ganze Gerät rechnet doppelt).
