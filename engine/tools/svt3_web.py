#!/usr/bin/env python3
# Erzeugt web/tonestack/ampfett-svt3pro/index.html aus der Seite des AmpFett SVT-CL: Kopf, Texte, Modell-Leiste und Tabelle werden ersetzt,
# das Hauptskript kommt aus engine/tools/svt3_web_main.js (Frontplatte mit Knöpfen, Tasten, Schiebern; Diagramm). Danach den Rechenkern einbetten:
#   python3 engine/tools/svt3_web.py . && python3 engine/tools/embed_wasm.py .
# Ändert sich die SVT-CL-Seite, bricht das Skript an der ersten nicht mehr passenden Stelle ab (assert); dann die Ersetzung anpassen.
import base64, json, os, sys
R = sys.argv[1]
src = open(os.path.join(R, 'web/tonestack/ampfett-svtcl/index.html'), encoding='utf-8').read()
lines = src.split('\n')
out = src

def rep(a, b, n=1):
    global out
    c = out.count(a)
    assert c == n, (c, a[:120])
    out = out.replace(a, b)

def line_starting(prefix):
    hits = [l for l in out.split('\n') if l.startswith(prefix)]
    assert len(hits) == 1, (len(hits), prefix)
    return hits[0]

# ---- Kopf ----
rep('<title>AmpFett SVT-CL Simulator</title>', '<title>AmpFett SVT-3PRO Simulator</title>')
rep(line_starting('<meta name="description" content="AmpFett SVT-CL'),
    '<meta name="description" content="AmpFett SVT-3PRO: Nachbau des Hybrid-Bassverstärkers Ampeg SVT-3PRO (450 W) nach den Werksplänen: Röhrenvorstufe mit BRIGHT, ULTRA HI/LO, '
    'Klangregelung mit fünfstufiger Mittenfrequenz, Grafik-EQ mit neun Bändern, Röhren-Spannungsverstärker mit TUBE GAIN und MOSFET-Endstufe; mit Anhören eigener Audiodateien.">')
rep('ampfett-svtcl-192.png', 'ampfett-svt3pro-192.png'); rep('ampfett-svtcl-180.png', 'ampfett-svt3pro-180.png')
# Tasten und Schieber auf der Frontplatte; Strich der Leistungsanzeige bei 450 W (Balken bis 562,5 W)
rep('#drive .stg .sb::after{left:66.67%;margin-left:-1px}#drive .stg:nth-of-type(6) .sb::after{left:80%}   /* Strich: Gitter erreicht 0 V (Balken bis 150 %) bzw. 300 W (Balken bis 375 W) */',
    '#drive .stg .sb::after{left:66.67%;margin-left:-1px}#drive .stg:nth-of-type(6) .sb::after{left:80%}   /* Strich: Gitter erreicht 0 V bzw. FX SEND 14 V (Balken bis 150 %), Leistung 450 W (Balken bis 562,5 W) */\n'
    '.fbtn,.fsl{cursor:pointer}.fsl{cursor:ns-resize}.fbtn:focus,.fsl:focus{outline:none}.fsl .fhit{touch-action:none}\n'
    '.fbtn .fbring,.fsl .fslring{stroke:transparent;stroke-width:2.5}.fbtn:focus-visible .fbring,.fbtn:hover .fbring,.fsl:focus-visible .fslring,.fsl:hover .fslring,.fsl.aktiv .fslring{stroke:#FFD34D}')
rep('<h1>AmpFett SVT-CL: Nachbau nach dem Service Manual</h1>', '<h1>AmpFett SVT-3PRO: Nachbau nach den Werksplänen</h1>')
rep(line_starting('  <p>Der 300-W-Röhren-Bassverstärker Ampeg SVT-CL'),
    '  <p>Der 450-W-Hybrid-Bassverstärker Ampeg SVT-3PRO im Zeitbereich, Bauteil für Bauteil nach den Werksplänen (Vorstufe 07S534 Rev. B, Endstufe 07S426-01 Rev. 15): '
    'Eingang mit −15-dB-Taste, Vorstufe mit drei 12AX7, BRIGHT, ULTRA LO und ULTRA HI, Klangregelung mit BASS, TREBLE und MIDRANGE (Spule mit fünf wählbaren Frequenzen), '
    'Grafik-EQ mit neun Bändern und LEVEL, Effektweg, MASTER; Endstufe mit 12AX7 und 12AU7 als Spannungsverstärker, deren Anodenspannung TUBE GAIN einstellt, '
    'und vier Paaren MOSFETs als Sourcefolger ohne Gegenkopplung. Die Herstellerangaben zur Klangregelung und zur Leistung trifft die Rechnung mit den Planwerten; '
    'Abweichungen sind unten benannt.</p>')
# Frontplatte: Bild und Zeichenfläche
jpg = base64.b64encode(open(os.path.join(R, 'engine/gen/svt3panel.jpg'), 'rb').read()).decode()
old_img = line_starting('      <img src="data:image/jpeg;base64,')
rep(old_img, '      <img src="data:image/jpeg;base64,' + jpg + '" alt="Frontplatte AmpFett SVT-3PRO" width="1760" height="280">' if 'alt=' in old_img else None)
rep('<svg id="frontsvg" viewBox="0 0 1390 260"', '<svg id="frontsvg" viewBox="0 0 1760 280"')
rep('.frontbox{position:relative;min-width:720px;line-height:0}', '.frontbox{position:relative;min-width:900px;line-height:0}')
# Modell-Leiste
rep(line_starting('  <div class="kipp" id="kipp"'),
    '  <div class="kipp" id="kipp" role="group" aria-label="Modell-Schalter"><div class="kipp2">'
    '<div class="kgrp"><label class="kt" for="avin">INPUT</label><span class="kin"><input type="range" id="avin" min="0" max="3.7" step="0.05" value="2"> <output id="avinv" for="avin">100 mV · −20,8 dBu</output></span><span class="ks">Spitzenpegel deines Instruments, 1 … 5000 mV; dBu wie ein Sinus mit dieser Spitze</span></div>'
    '<div class="kgrp"><label class="kt" for="aload">LOAD</label><select id="aload" class="ksel"><option value="0">4 Ω</option><option value="1">8 Ω</option></select><span class="ks">Last an der Lautsprecherbuchse (ohmsch)</span></div>'
    '<div class="kgrp"><label class="kt" for="amidtp">MID POT</label><select id="amidtp" class="ksel"><option value="0">Linear</option><option value="1">30 % in der Mitte</option></select><span class="ks">Kennlinie des MIDRANGE-Potis (Stückliste „50K-30% LINEAR“, Bedeutung unklar)</span></div>'
    '<div class="kgrp"><label class="kt" for="aspk">SPEAKER</label><select id="aspk" class="ksel"><option value="0">Aus</option><option value="1">8 × 10" geschlossen</option></select><span class="ks">Schalldruck einer üblichen 8×10-Box (geschätzt)</span></div>'
    '<div class="kgrp drive" id="drive"><span class="kt">DRIVE</span>'
    + ''.join(f'<div class="stg"><span class="sn">{n}</span><span class="sb"><i></i></span><span class="sv">–</span></div>' for n in ['V1A Eingang', 'V1B Gain', 'V2B Mitten', 'FX SEND', 'Endstufe V1A', 'Leistung'])
    + '<span class="ks" id="driveks">Gitterhub je Röhrenstufe, 100 % = Gitter erreicht 0 V (Strich); FX SEND, 100 % = 14 V; Leistung an der gewählten Last, Strich = 450 W</span></div></div></div>')
rep(line_starting('  <figcaption>Knopf nach oben oder unten ziehen'),
    '  <figcaption>Knopf nach oben oder unten ziehen = drehen; seitliches Wischen dreht nie. Am Rechner auch Mausrad, Pfeiltasten (mit Umschalt in ganzen Schritten) und Doppelklick = Grundstellung '
    '(TUBE GAIN 10, sonst 5). FREQUENCY rastet in fünf Stellungen (220 Hz bis 3 kHz). Tasten durch Antippen drücken oder lösen (gedrückt: heller, mit Leuchtpunkt). '
    'Schieber des Grafik-EQ senkrecht ziehen (rasten in der Mitte), Mausrad oder Pfeiltasten, Doppelklick = Mitte; sie wirken nur mit gedrückter Taste GRAPHIC EQ.</figcaption>')
# Diagramm
rep('<p>Kleinsignal im Arbeitspunkt, vom Eingang bis zum gewählten Abgriff des Ausgangsübertragers (an seiner Last), 20 Hz bis 20 kHz.</p>',
    '<p>Kleinsignal im Arbeitspunkt, vom Eingang bis zur Lautsprecherbuchse (an der gewählten Last), 20 Hz bis 20 kHz.</p>')
rep('<label><input type="checkbox" id="showRef" checked> Vergleich (Regler 5, 800 Hz, ULTRA aus) einblenden</label>',
    '<label><input type="checkbox" id="showRef" checked> Vergleich (Regler 5, 800 Hz, Tasten aus) einblenden</label>')
rep('<span><i class="r"></i>Alle Regler 5, FREQUENCY 800 Hz, ULTRA aus, gleiche Buchse und Last</span>',
    '<span><i class="r"></i>Alle Regler 5, FREQUENCY 800 Hz, Tasten aus, gleicher TUBE GAIN und gleiche Last</span>')
# Hinweise unter dem Player
rep(line_starting('  <p class="note">Die Datei wird nur in deinem Browser verarbeitet'),
    '  <p class="note">Die Datei wird nur in deinem Browser verarbeitet und nirgendwohin hochgeladen. Sie wird als Instrumentensignal an die Eingangsbuchse gelegt: Ihr Spitzenwert entspricht dem Regler INPUT. '
    'Die Wiedergabe ist absolut: 0 dBFS = 70 V an der Lautsprecherbuchse (die Schienenspannung in Ruhe); 450 W an 4 Ω sind 60 V Spitze (−1,3 dBFS), an 8 Ω gibt dieselbe Spannung die halbe Leistung. '
    'Ohne SPEAKER ist die Spannung an der Buchse zu hören, mit SPEAKER der Schalldruck einer Box (bei 1 kHz gleich laut).</p>')
rep(line_starting('  <p class="note">Buchsen: 0 dB geht über'),
    '  <p class="note">−15 dB: die Taste legt 15 kΩ hinter den 68-kΩ-Eingangswiderstand gegen Masse (Teiler 15/83, −14,9 dB), für aktive Bässe und starke Tonabnehmer. '
    'BRIGHT überbrückt die Kathode von V1B mit 0,1 µF und legt 220 pF + 47 kΩ hinter die Stufe gegen Masse (etwa +6,7 dB bei 2 kHz). '
    'TUBE GAIN stellt die Anodenspannung der Röhren in der Endstufe ein (etwa 100 V bei 0, 228 V bei 5, 282 V bei 10): weniger Spannung heißt weniger Verstärkung und früheres, weicheres Begrenzen. '
    'PEAK (rote LED unter GAIN, beim Abspielen): wie am Gerät aus vier Abgriffen der Vorstufe (hinter V1A, V1B, V2A und am Ausgang TP8); sie flackert, bevor die Vorstufe hörbar verzerrt '
    '(bei GAIN 10 und 1 kHz ab etwa 57 mV Spitze am Eingang). Die Bedienungsanleitung empfiehlt, GAIN so einzustellen, dass sie bei kräftigem Anschlag flackert.</p>')
rep(line_starting('  <p class="note">ULTRA LO: Bassanhebung'),
    '  <p class="note">ULTRA LO: überbrücktes T-Glied vor V2A, Bässe und Höhen bleiben, die Mitten sinken (etwa +2,6 dB bei 50 Hz, −11,5 dB bei 560 Hz). ULTRA HI: 0,015 µF mit 1,5 kΩ an der Kathode von V2A (etwa +6,6 dB bei 5 kHz). '
    'MIDRANGE hebt (rechts) oder senkt (links) um die mit FREQUENCY gewählte Frequenz: 220, 450, 800 Hz, 1,6 oder 3 kHz (Spule mit Anzapfungen 100 / 300 / 800 mH). '
    'GRAPHIC EQ schaltet den Grafik-EQ in den Weg (neun Bänder, LEVEL ±10 dB); ohne die Taste läuft das Signal über 68 kΩ daran vorbei.</p>')
rep(line_starting('  <p class="note">Gerechnet wird ohne Überabtastung'),
    '  <p class="note">Gerechnet wird ohne Überabtastung und ohne Latenz. Der Grafik-EQ wird nur gerechnet, wenn er eingeschaltet ist. '
    'Die Rechenlast liegt etwa bei zwei Dritteln des AmpFett SVT-CL.</p>')
rep('<button class="btn" type="button" id="pMid">Alle auf 5</button>', '<button class="btn" type="button" id="pMid">Grundstellung (Regler 5, TUBE GAIN 10, Schieber Mitte)</button>')
rep('<button class="btn" type="button" id="pFlat">Klang neutral: BASS, MIDRANGE, TREBLE 5, ULTRA aus</button>',
    '<button class="btn" type="button" id="pFlat">Klang neutral: BASS, MIDRANGE, TREBLE 5, BRIGHT und ULTRA aus, Schieber Mitte</button>')
rep('title="Aktuelle Regler, Buchse, ULTRA-Schalter, Abgriff und INPUT unter einem Namen speichern (im Browser)"',
    'title="Aktuelle Regler, Tasten, Schieber, Last und INPUT unter einem Namen speichern (im Browser)"')
# Schaltung und Prüfung
a = out.index('  <tbody>\n    <tr><td>Signal nach V1B'); b = out.index('</details>\n</section>\n', a) + len('</details>\n</section>\n')
rows = [('Ruhespannungen Vorstufe TP5 / TP6 / TP7 / TP8', '140 / 200 / 120 / 120 V', '139 / 198 / 109 / 116 V'),
        ('Ruhespannungen Endstufe TP2 / TP3 / TP4 / TP7 (TUBE GAIN 10)', '160 / 160 / 165 / 280 V', '157 / 158 / 162 / 282 V'),
        ('Verstärkung Eingang bis PREAMP OUT, 1 kHz (GAIN und MASTER 10, Klang 5, EQ aus)', '26 ± 2 dB', '29,8 dB (Abweichung)'),
        ('Verstärkung Endstufe, 1 kHz', '33 ± 2 dB', '34,0 dB'),
        ('BASS Maximum / Minimum bei 50 Hz', '±12 dB', '+12,5 / −11,6 dB'),
        ('TREBLE Maximum / Minimum bei 5 kHz', '+14 / −19 dB', '+14,4 / −20,5 dB'),
        ('MIDRANGE Maximum / Minimum bei 220 / 450 / 800 / 1600 / 3000 Hz', '±15 dB', '+11,7 … +10,9 / −19,8 … −18,2 dB (Abweichung)'),
        ('BRIGHT bei 2 kHz', '+6 dB', '+6,7 dB'),
        ('ULTRA HI bei 5 kHz', '+6 dB', '+6,6 dB'),
        ('ULTRA LO bei 50 / 560 / 5000 Hz', '+2,5 / −12 / +1,5 dB', '+2,6 / −11,5 / +1,5 dB'),
        ('Grafik-EQ ein (alle Schieber in der Raste) gegen aus, 1 kHz', '0 ± 2 dB', '−1,7 dB'),
        ('Grafik-EQ LEVEL Maximum / Minimum', '±10 dB', '+10,8 / −10,2 dB'),
        ('Ausgang an 4 Ω bei 5 % / 8 % Klirr', 'mindestens 41 / 43 V eff', 'etwa 44 / 47 V eff'),
        ('Ausgang an 8 Ω bei 5 % / 8 % Klirr', 'mindestens 43 / 47 V eff', 'etwa 45 / 50 V eff'),
        ('Ruhestrom je MOSFET', 'nach Abgleich etwa 21–32 mA (Forum)', 'etwa 22 mA'),
        ('Wechselspannung TP4 / TP5 / TP6 / TP7 / TP8 / TP9 bei 0,2 Vss, 1 kHz (GAIN 10, Klang 5)', '4,5 / 150 (wohl 15) / 22 / 0,7 / 30 / 2,5 Vss', '4,7 / 17,8 / 26,5 / 0,85 / 41,7 / 3,5 Vss (Abweichung)')]
body = '  <tbody>\n' + ''.join(f'    <tr><td>{x}</td><td>{y}</td><td>{z}</td></tr>\n' for x, y, z in rows) + '  </tbody>\n</table>\n'
body += ('<p class="note">Geprüft in engine/tests/svt3test.cpp (Arbeitspunkte, Klangregelung, Verstärkung) und svt3pwr.cpp (Leistung, Klirr, TUBE GAIN); die Abschrift der Pläne '
         'wurde zusätzlich mit ngspice gegengerechnet (docs/svt3pro/). Herstellerangaben aus den Prüfvorgaben des Werks (Vorstufe 07-534-03, Endstufe 07-426-01) und dem Owner\'s Guide; '
         'die Leistungswerte sind dort als Mindestwerte angegeben. <b>Abweichungen</b>: Die Vorstufe verstärkt 29,8 statt 26 ± 2 dB; die Testpunkt-Tabelle des Werks zeigt dasselbe Bild: '
         'die Röhrenstufen verstärken je etwa 1 dB mehr als dort (bis TP8 zusammen +2,9 dB), die Abschnitte ohne Röhre stimmen. Das 12AX7-Modell trifft die Datenblattwerte '
         '(Verstärkung im Mittel etwas darunter, Klirr etwas darüber); die Röhren im Werk waren offenbar etwas schwächer. TP5 steht dort mit 150 Vss, was zu den übrigen Werten '
         'und dem „sauberen Sinus“ nicht passt (V1B begrenzt im Modell ab etwa 140 Vss); gemeint sind wohl 15 Vss. MIDRANGE hebt um etwa +11 dB an und senkt um etwa −19 dB statt ±15 dB; '
         'ngspice ergibt mit den Planwerten dasselbe. Die Stückliste nennt das MIDRANGE-Poti „50K-30% LINEAR“, der Plan „50KL“; was die 30 % bedeuten, ist ungeklärt '
         '(Schalter MID POT: linear oder 30 % in der Mitte; das ändert die Verteilung über den Drehweg, nicht die Endwerte).</p>\n')
body += '<details class="exp"><summary>Schaltung im Einzelnen</summary>\n'
body += ('<p class="note"><b>Eingang und V1</b> (12AX7): Buchse über 68 kΩ ans Gitter (3,3 MΩ gegen Masse), −15 dB legt 15 kΩ gegen Masse. V1A: Anode 100 kΩ, Kathode 1,5 kΩ (nicht überbrückt); '
         'über 0,1 µF und 220 kΩ auf GAIN (50 kΩ log), Schleifer über 22 kΩ ans Gitter von V1B (Anode 475 kΩ, Kathode 4,7 kΩ). <b>BRIGHT</b> überbrückt die Kathode mit 0,1 µF und legt '
         '220 pF + 47 kΩ hinter V1B gegen Masse. <b>ULTRA LO</b>: aus = Teiler 220 kΩ / 220 kΩ; ein = überbrücktes T aus 220 kΩ, 220 kΩ, 470 pF und 0,0047 µF. '
         '<b>V2A</b> mit <b>ULTRA HI</b> (0,015 µF und 1,5 kΩ an der Kathode gegen Masse), Anode 100 kΩ.</p>\n')
body += ('<p class="note"><b>Klangregelung</b> passiv: BASS (1 MΩ log) über 220 kΩ mit 0,001 / 0,01 µF und 22 kΩ, über 120 kΩ zum Schleifer von TREBLE (1 MΩ log, 470 pF, 15 pF, 100 pF, 0,0047 µF), '
         'über 0,1 µF auf <b>V2B</b>. V2B, V3A und der Kathodenfolger V3B bilden eine Schleife: 100 kΩ vom Ausgang zurück an die Kathode von V2B. <b>MIDRANGE</b> (50 kΩ) liegt zwischen dieser Kathode '
         '(0,68 µF, 2,7 kΩ) und dem Ausgangsteiler (1 kΩ, 0,68 µF); der Schleifer führt über die Spule L1 (100 / 300 / 800 mH) und den mit FREQUENCY gewählten Kondensator gegen Masse: '
         'Reihenschwingkreise bei etwa 220, 450, 800, 1600 und 3000 Hz. Ausgang über den Teiler 100 kΩ / 22 kΩ.</p>\n')
body += ('<p class="note"><b>Grafik-EQ</b> (TL07x): Hochpass zweiter Ordnung IC2A, Bandstufe IC3C mit neun Gyratoren (33 Hz … 9 kHz, Schieber 100 kΩ linear mit Raste), LEVEL an IC3B, '
         'dann über 68 kΩ auf den Summierverstärker IC2B; ohne GRAPHIC EQ läuft das Signal über 68 kΩ direkt dorthin. FX SEND hinter IC2B (weich begrenzt bei ±14 V, Versorgung ±16 V), '
         'FX RETURN über den Puffer IC2D auf MASTER (50 kΩ log), Puffer IC2C, PREAMP OUT.</p>\n')
body += ('<p class="note"><b>Endstufe</b>: V1A (12AX7, Anode 100 kΩ, Kathode 820 Ω ∥ 22 µF), Kathodenfolger V1B (150 kΩ), Mu-Folger V2 (12AU7, 2,21 kΩ, 1,5 kΩ). Deren Anodenspannung kommt '
         'über den Emitterfolger Q1 (TIP-50) aus 310 V; die Basis hängt über 56 kΩ / 27 kΩ und 47 µF am Poti TUBE GAIN (1 MΩ log). Über 0,68 µF auf die Gates; Stromquellen Q3/Q4 (etwa 1,2 mA), '
         'Vorspannung über den Vbe-Vervielfacher Q2. Vier IRFP240 und vier IRFP9240 als Sourcefolger (je 0,47 Ω) an ±70 V (2 × 5600 µF), keine Gegenkopplung über die Endstufe; '
         'der Integrator IC1 hält den Ausgang gleichspannungsfrei.</p>\n')
body += ('<p class="note"><b>Geschätzt</b> (in keinem Plan): Innenwiderstand von Netztrafo und Schienen (1,2 Ω je Schiene), Kernverluste der Spule L1 (Wicklungswiderstand 1,7 Ω aus der Messung '
         'an einer originalen Spule), Stromverstärkung von Q1, das MOSFET-Modell (Schwelle 3 V, Mitte des Datenblattbereichs; Steilheit aus dem Datenblatt), die weiche Grenze von FX SEND, '
         'die Kennlinie der Log-Potis (15 % in der Mitte, laut Stückliste), die 12AX7/12AU7-Modelle (wie im AmpFett SVT-CL), die Schwelle der PEAK-LED (etwa 1,45 V am Abgriff aus den '
         'Durchlassspannungen der Darlington Q5 MPSA13 und der Diode 1N914 bei kleinem Strom). Lautsprecher (SPEAKER): dieselbe 8×10-Box wie beim AmpFett SVT-CL '
         '(−3 dB bei 58 Hz und 5 kHz, −10 dB bei 40 Hz), als Filter auf die Spannung an der Buchse; die Last im Netz bleibt ohmsch. Nicht gerechnet: MUTE, TUNER OUT, LINE OUT (eigene Platine mit Übertrager), '
         'die Strombegrenzung Q5/Q6 (wirkt nur bei Kurzschluss), Schutzrelais und Lüfter; MUTE schaltet am Gerät auch die PEAK-LED ein.</p>\n')
body += ('<p class="note"><b>Quellen</b>: Werkspläne Vorverstärker 07S534-XX Rev. B (drei Blätter) und Endstufe 07S426-01 Rev. 15 (Endstufe, Schutz, Netzteil), Stückliste SVT3PROc (2006), '
         'Prüfvorgaben 07-534-03 und 07-426-01, Owner\'s Guide. Abschrift, Prüfungen und Recherche: docs/svt3pro/SCHALTPLAN.md und docs/svt3pro/RECHERCHE_Bauteildaten.md. '
         'Rechenweg: nichtlineare Zustandsraum-Methode (Trapezregel, Newton) in vier Netzen: Vorstufe, Grafik-EQ, Summierverstärker, Endstufe.</p>\n')
body += '</details>\n</section>\n'
out = out[:a] + body + out[b:]
rep(line_starting('<footer class="note panel">AmpFett SVT-CL ist ein Nachbau'),
    '<footer class="note panel">AmpFett SVT-3PRO ist ein Nachbau des Ampeg SVT-3PRO nach den Werksplänen. Frontplatte nachgezeichnet nach der Anordnung am Gerät (kein Foto, kein Logo), '
    'Schriftzug in Damion (SIL Open Font License); „Ampeg“ ist eine Marke ihres Inhabers (LOUD / Yamaha Guitar Group), diese Seite ist eine unabhängige Simulation.</footer>')
# WebAssembly: Platzhalter, embed_wasm.py setzt den Kern ein
wl = line_starting('<script id="wasmcore" type="text/plain">')
rep(wl, '<script id="wasmcore" type="text/plain"></script>')
# ---- Hauptskript ----
a = out.index('<script>\n(() => {\nconst $ = id => document.getElementById(id);\nconst NS =') + len('<script>\n')
b = out.index('})();\n\n(() => {\nconst $ = id => document.getElementById(id);\nconst A = {') + len('})();\n')
old_main = out[a:b]
i0 = old_main.index("$('pfile').onchange"); i1 = old_main.index("plist('');")
imp = old_main[i0:i1].rstrip('\n')
geo = json.load(open(os.path.join(R, 'engine/gen/svt3geo.json')))
main = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'svt3_web_main.js'), encoding='utf-8').read().replace('@GEO@', json.dumps(geo, ensure_ascii=False)).replace('@IMPORT@', imp)
out = out[:a] + main + out[b:]
# ---- Wiedergabe ----
rep("// pk: 0 V1B, 1 V1A, 2 V2B, 3 Endstufe V1A, 4/5 6550 Seite A/B (1 = Gitter erreicht 0 V), 6 Spitzenspannung am Abgriff (V)",
    "// pk: 0 V1A, 1 V1B, 2 V2B (Gitterhub, 1 = Gitter erreicht 0 V), 3 FX SEND (1 = ±14 V), 4 Endstufe V1A, 5 PEAK-LED (0 … 1), 6 Spitzenspannung an der Last (V)")
rep("const rows = document.querySelectorAll('#drive .stg'); const on = pk && A.playing, ohm = window.SVT.current().tap === 1 ? 2 : 4;",
    "const rows = document.querySelectorAll('#drive .stg'); const on = pk && A.playing, ohm = window.SVT.current().load === 1 ? 8 : 4; if (window.SVT.led) window.SVT.led(on ? pk[5] : null);")
rep("    if (!on || (i >= 3 && window.SVT.current().pre)) { bar.style.width = '0%'; bar.classList.remove('over'); v.classList.remove('over'); v.textContent = '–'; return; }   // PREAMP: Endstufe nicht gerechnet\n",
    "    if (!on) { bar.style.width = '0%'; bar.classList.remove('over'); v.classList.remove('over'); v.textContent = '–'; return; }\n")
rep("if (i < 5) { const x = i < 4 ? pk[i] : Math.max(pk[4], pk[5]);", "if (i < 5) { const x = pk[i];")
rep("bar.style.width = Math.min(100, w / 300 * 100 / 1.25) + '%'; const over = w > 300;", "bar.style.width = Math.min(100, w / 450 * 100 / 1.25) + '%'; const over = w > 450;")
rep("addModule('svtcl-worklet.js')", "addModule('svt3pro-worklet.js')")
rep("new AudioWorkletNode(A.ctx, 'svtcl-amp',", "new AudioWorkletNode(A.ctx, 'svt3pro-amp',")
rep("new Worker('svtcl-render.js')", "new Worker('svt3pro-render.js')", 2)
rep("if (!globalThis.SVTDSP) await", "if (!globalThis.SVT3DSP) await"); rep("sc.src = 'svtcl-worklet.js';", "sc.src = 'svt3pro-worklet.js';")
rep("const { SvtWasm, imports } = globalThis.SVTDSP, r = await WebAssembly.instantiate(wasmBin(), imports), eng = new SvtWasm(",
    "const { Svt3Wasm, imports } = globalThis.SVT3DSP, r = await WebAssembly.instantiate(wasmBin(), imports), eng = new Svt3Wasm(")
rep("lat = eng.x.sv_latency()", "lat = eng.x.s3_latency()")
rep("name = base + '-svtcl.wav';", "name = base + '-svt3pro.wav';")
rep("Buchse ${prm.jack === 1 ? '−15 dB' : '0 dB'}, ${prm.tap === 1 ? '2' : '4'} Ω${prm.ulo ? ', ULTRA LO' : ''}${prm.uhi ? ', ULTRA HI' : ''}, ${prm.os}x${A.mode === 'cmp' ? ', gemerkte Einstellung' : ''}",
    "${prm.load === 1 ? '8' : '4'} Ω${prm.pad ? ', −15 dB' : ''}${prm.bright ? ', BRIGHT' : ''}${prm.ulo ? ', ULTRA LO' : ''}${prm.uhi ? ', ULTRA HI' : ''}${prm.eq ? ', GRAPHIC EQ' : ''}, TUBE GAIN ${(prm.s.tgain * 10).toFixed(1).replace('.', ',')}${A.mode === 'cmp' ? ', gemerkte Einstellung' : ''}")
rep("const go = () => ['avin', 'amis', 'avol'].forEach(window.rknob);", "const go = () => ['avin', 'avol'].forEach(window.rknob);")
rep("status('Rechenkern startet (die Schaltung schwingt ein, einige Sekunden) …');", "status('Rechenkern startet (die Schaltung schwingt ein, etwa eine Sekunde) …');")
for bad in ('svtcl', 'SVT-CL Simulator', 'sv_', 'SVTDSP', 'SvtWasm', "$('atap')", "$('apsu')", "$('abal')", "$('apre')", "$('amis')", "$('ataper')", 'S.jack', 'S.tap', '6550'):
    rest = out.replace('Svt3Wasm', '').replace('SVT3DSP', '')
    if bad in rest:
        k = rest.index(bad); print('Rest:', bad, '…' + rest[max(0, k - 80):k + 80].replace('\n', ' ') + '…')
os.makedirs(os.path.join(R, 'web/tonestack/ampfett-svt3pro'), exist_ok=True)
open(os.path.join(R, 'web/tonestack/ampfett-svt3pro/index.html'), 'w', encoding='utf-8').write(out)
print('geschrieben', len(out))
