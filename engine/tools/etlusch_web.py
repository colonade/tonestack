#!/usr/bin/env python3
# Erzeugt web/tonestack/etlusch/index.html aus der Seite der FakeEi MFC42 (Stereo-Player, Leiste, Tafeln): Kopf, Texte, Frontplatte, Leiste, Hinweise und
# Prüftabelle werden ersetzt, das Hauptskript kommt aus engine/tools/etlusch_web_main.js (Frontplatte mit Knöpfen, Trimmern, Kippschalter und glühender Lampe;
# Diagramm beim augenblicklichen Zustand der Fotowiderstände; Voreinstellungen), der Player rechnet mit etlusch-worklet.js/etlusch-render.js.
# Die Parameterliste kommt aus engine/src/etlusch_params.hpp. Danach den Rechenkern einbetten:
#   python3 engine/tools/fakeei_web.py . && python3 engine/tools/etlusch_web.py . && python3 engine/tools/embed_wasm.py .
# Ändert sich die FakeEi-Seite, bricht das Skript an der ersten nicht mehr passenden Stelle ab (assert); dann die Ersetzung anpassen.
import base64, json, os, re, sys
R = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')
out = open(os.path.join(R, 'web/tonestack/fakeei-mfc42/index.html'), encoding='utf-8').read()

def rep(a, b, n=1):
    global out
    c = out.count(a)
    assert c == n, (c, a[:120])
    out = out.replace(a, b)

def line_starting(prefix):
    hits = [l for l in out.split('\n') if l.startswith(prefix)]
    assert len(hits) == 1, (len(hits), prefix)
    return hits[0]

def cut(a, b, new):   # Abschnitt von a (eingeschlossen) bis b (ausgeschlossen) ersetzen
    global out
    i = out.index(a); j = out.index(b, i)
    out = out[:i] + new + out[j:]

# ---- Parameter aus dem Kern ----
hdr = open(os.path.join(R, 'engine/src/etlusch_params.hpp'), encoding='utf-8').read()
names = {m.group(1): re.findall(r'"([^"]*)"', m.group(2)) for m in re.finditer(r'static const char \*(N_\w+)\[\] = \{([^}]*)\};', hdr)}
body = hdr[hdr.index('static const PDef PD[P_COUNT] = {'):]
body = body[body.index('{') + 1:body.index('};')]
PD = []
for m in re.finditer(r'\{"([^"]*)", (-?[\d.]+), (-?[\d.]+), (-?[\d.]+), (\w+), (\d+), (\d)\}', body):
    d = {'n': m.group(1), 'lo': float(m.group(2)), 'hi': float(m.group(3)), 'd': float(m.group(4)), 'k': int(m.group(7))}
    if m.group(5) != '0': d['names'] = names[m.group(5)]; assert len(d['names']) == int(m.group(6)), m.group(1)
    PD.append(d)
enum = hdr[hdr.index('enum {') + 6:hdr.index('P_COUNT };')]
assert len(PD) == len([x for x in enum.replace('\n', ' ').split(',') if x.strip()]), (len(PD), 'Parameterzahl')
main = open(os.path.join(R, 'engine/tools/etlusch_web_main.js'), encoding='utf-8').read()
order = re.search(r"\[('AMP'[^\]]*)\]\.forEach", main).group(1)
keys = [k.strip().strip("'") for k in order.replace('\n', ' ').split(',')]
assert keys == [x.strip()[2:] for x in enum.replace('\n', ' ').split(',') if x.strip()], 'Reihenfolge der Parameter in etlusch_web_main.js'
geo = json.load(open(os.path.join(R, 'engine/gen/etluschgeo.json')))
main = main.replace('__PD__', json.dumps(PD, ensure_ascii=False, separators=(',', ':'))).replace('__GEO__', json.dumps(geo, separators=(',', ':')))

# ---- Kopf ----
rep('<title>FakeEi MFC42</title>', '<title>Etlusch</title>')
rep(line_starting('<meta name="description" content="FakeEi MFC42'),
    '<meta name="description" content="Etlusch: Phaser mit zwei Glühlampen und acht Fotowiderständen nach Jürgen Haibles Krautrock Phaser (Nachbau des Schulte Compact Phasing A) aus der Schaltung gerechnet: '
    'LFO, Lampentreiber, Lampen als Wärmemodell, acht Allpässe, Rückkopplung, Mischung; mit Anhören eigener Audiodateien.">')
rep('fakeei-mfc42-192.png', 'etlusch-192.png'); rep('fakeei-mfc42-180.png', 'etlusch-180.png')
rep('<h1>FakeEi MFC42: Filtermodul nach dem Akai MFC42</h1>', '<h1>Etlusch: Lampen-Phaser nach dem Schulte Compact Phasing A</h1>')
rep(line_starting('  <p>Das analoge Filtermodul Akai MFC42 (2001)'),
    '  <p>Ein Phaser der frühen 1970er aus Berlin, wie ihn Jürgen Haible als „Krautrock Phaser“ nachgebaut hat: ein langsamer Dreieck-LFO steuert zwei kleine Glühlampen, '
    'deren Licht acht Fotowiderstände in acht Allpässen verstellt; dazu Rückkopplung nach der zweiten Stufe und die Mischung aus trocken und nass. Die Lampe glüht, '
    'kühlt nach und schiebt die Kerben träge durch das Spektrum – das ist der Klang. Gerechnet wird Haibles Schaltplan Stufe für Stufe; Lampen und Fotowiderstände sind geschätzt, '
    'bis Messungen vorliegen.</p>')
# ---- Frontplatte ----
jpg = base64.b64encode(open(os.path.join(R, 'engine/gen/etluschpanel.jpg'), 'rb').read()).decode()
old = line_starting('      <img src="data:image/jpeg;base64,')
rep(old, '      <img src="data:image/jpeg;base64,' + jpg + '" alt="Frontplatte Etlusch" width="%d" height="%d">' % (geo['W'], geo['H']))
rep('<svg id="frontsvg" viewBox="0 0 1840 340" role="group" aria-label="Regler und Tasten auf der Frontplatte">', '<svg id="frontsvg" viewBox="0 0 %d %d" role="group" aria-label="Regler, Trimmer und Schalter auf der Frontplatte">' % (geo['W'], geo['H']))
rep(line_starting('  <div class="kipp" id="kipp"'),
    '  <div class="kipp" id="kipp" role="group" aria-label="Modell-Schalter"><div class="kipp2"><div class="kgrp"><label class="kt" for="alevel">LEVEL</label><select id="alevel" class="ksel"></select>'
    '<span class="ks">0 dBFS der Datei entspricht diesem Pegel an der Eingangsbuchse (Spitzenwert eines Sinus); höher = Eingangsstufe stärker ausgesteuert</span></div>'
    '<div class="kgrp"><label class="kt" for="acx">ALLPASS C</label><select id="acx" class="ksel"></select>'
    '<span class="ks">Kondensatoren der acht Allpässe (im Plan offen, auf dem bestückten Board 22 nF): größer = Kerben tiefer</span></div>'
    '<div class="kgrp"><label class="kt" for="aouts">AUSGÄNGE</label><select id="aouts" class="ksel"><option value="2">echtes Stereo: L und R je ein Signalweg</option><option value="0">Mischung auf beiden</option><option value="1">wie das Gerät: L Mischung, R trocken</option></select>'
    '<span class="ks">Das Gerät hat einen Eingang (dort führt R das trockene Signal); echtes Stereo rechnet zwei Signalwege an denselben Lampen</span></div>'
    '<div class="kgrp"><label class="kt" for="aqual">QUALITÄT</label><select id="aqual" class="ksel"><option value="0">2× Überabtastung</option><option value="1">4× Überabtastung</option></select>'
    '<span class="ks">4×: genauere Höhen bei starker Aussteuerung, doppelte Rechenlast</span></div>'
    '<div class="kgrp drive" id="drive"><span class="kt">DRIVE</span>'
    + ''.join(f'<div class="stg"><span class="sn">{n}</span><span class="sb"><i></i></span><span class="sv">–</span></div>' for n in ['Eingangsstufe U6', 'Mischung U7 (Ausgänge)'])
    + '<span class="ks">Spitzenwert, 100 % = Grenze der 741 (±13 V, Strich); beim Abspielen</span></div></div></div>')
rep(line_starting('  <figcaption>Knopf nach oben oder unten ziehen'),
    '  <figcaption>Knopf nach oben oder unten ziehen = drehen; seitliches Wischen dreht nie. Am Rechner auch Mausrad, Pfeiltasten (mit Umschalt in großen Schritten) und Doppelklick = Grundstellung. '
    'OSC. PERIOD: links schnell, rechts langsam (wie am Original). MODULATION: links trocken, rechts nur der Phaser-Weg (Vibrato), dazwischen Phasing. MODE: LFO oder MANUAL (PHASING stellt die Lampe dann fest ein). '
    'Rechts die Trimmer der Platine: RESO begrenzt die Rückkopplung (roter Strich: ab hier schwingt sie bei FEEDBACK 10 von selbst), LOWLIM die Vorheizung der Lampen, RANGE den Arbeitsbereich des Lampentreibers.</figcaption>')
# ---- Diagramm ----
rep('<div class="ph"><h2 id="ph-plot">Frequenzgang</h2><p>Filterkanal mit Ausgangs-EQ (Kleinsignal, ohne Modulation), 20 Hz bis 20 kHz; 0 dB = Filter aus und EQ in der Mitte. Gezeigt wird der Stereokanal, bei INPUT ROUTING „Mono“ der Monokanal. Die Lage der Eckfrequenz ist geschätzt.</p></div>',
    '<div class="ph"><h2 id="ph-plot">Frequenzgang</h2><p>Von der Eingangsbuchse zum Ausgang L beim augenblicklichen Licht der Lampen (Kleinsignal), 20 Hz bis 20 kHz; 0 dB = gleiche Spannung. '
    'Die Kurve wandert mit dem LFO – auch ohne Wiedergabe, beim Abspielen im Takt des Audio-Kerns. Die Lage der Kerben hängt an den geschätzten Fotowiderständen.</p></div>')
rep('<span><i class="r"></i><span id="lgRef">Filter aus (nur EQ)</span></span>', '<span><i class="r"></i><span id="lgRef">Trocken (MODULATION 0)</span></span>')
rep('<div class="readout" id="readout" role="group" aria-label="Pegel bei den markierten Frequenzen"></div>', '<div class="readout" id="readout" role="group" aria-label="Zustand von LFO, Lampen und Allpässen"></div>')
# ---- Anhören ----
rep('<p>Eigene Aufnahme in Stereo durch das Filtermodul spielen, umschalten, vergleichen, herunterladen.</p>', '<p>Eigene Aufnahme durch den Phaser spielen, umschalten, vergleichen, herunterladen.</p>')
rep('<button type="button" data-lm="on" aria-pressed="true">Mit Filter</button>', '<button type="button" data-lm="on" aria-pressed="true">Mit Phaser</button>')
rep('title="Taste B: zwischen Originaldatei und Filtermodul umschalten"', 'title="Taste B: zwischen Originaldatei und Phaser umschalten"')
rep('title="Im Bypass wird das Original auf die Lautstärke des Filtermoduls gebracht', 'title="Im Bypass wird das Original auf die Lautstärke des Phasers gebracht')
rep('title="Die Datei einmal durch das Filtermodul rechnen und als WAV speichern (stereo, 24 Bit, aktuelle Einstellung)"', 'title="Die Datei einmal durch den Phaser rechnen und als WAV speichern (stereo, 24 Bit, aktuelle Einstellung)"')
rep(line_starting('  <p class="note">Die Datei wird nur in deinem Browser verarbeitet'),
    '  <p class="note">Die Datei wird nur in deinem Browser verarbeitet und nirgendwohin hochgeladen. Wie am Gerät gibt es einen Eingang: die Summe beider Kanäle liegt an der Eingangsbuchse '
    'mit dem unter LEVEL gewählten Pegel (Grundstellung 0 dBu für 0 dBFS); die Ausgangsspannung wird mit demselben Bezug zurückgerechnet. Hohe Rückkopplung mit großem RESO kann von selbst '
    'schwingen und laut werden: Lautstärke senken, wenn „Übersteuert“ erscheint. Unter AUSGÄNGE lässt sich wählen, ob R wie am Gerät trocken bleibt.</p>')
rep(line_starting('  <p class="note"><b>Bypass</b> schaltet auf die unbearbeitete Datei'),
    '  <p class="note"><b>Bypass</b> schaltet auf die unbearbeitete Datei um (20 ms Überblendung), auf Wunsch auf die Lautstärke des Phasers angeglichen. Das Original ist dabei um die Laufzeit '
    'des Rechenkerns verzögert, damit beim Umschalten nichts springt.</p>')
rep(line_starting('  <p class="note">Gerechnet wird mit doppelter Abtastrate'),
    '  <p class="note">Der Signalweg wird mit doppelter Abtastrate gerechnet (höchstens etwa 200 kHz); das Überabtastfilter kostet 64 Abtastwerte Verzögerung (1,3 ms bei 48 kHz), die Plugins melden sie dem Host. '
    'LFO, Lampen und Fotowiderstände laufen weiter, wenn nichts spielt – wie am Gerät, das ja eingeschaltet bleibt.</p>')
# ---- Einstellungen ----
rep('<button class="btn" type="button" id="pFlat">Neutral (Filter, Modulation und Effekte aus, EQ Mitte)</button>', '<button class="btn" type="button" id="pFlat">Trocken (MODULATION 0)</button>')
# ---- Schaltung und Prüfung ----
a = out.index('<p class="note">Gerechnet wird je Kanal der Signalweg des Werksschaltplans')
b = out.index('</section>', a)
out = out[:a] + '''<p class="note">Vorlage ist Jürgen Haibles Schaltplan „JH. Krautrock Phaser“ (2008), sein Nachbau des Schulte Compact Phasing A; ein lesbarer Plan des Originals liegt nicht vor.
Haible übernimmt nach eigener Beschreibung die Lampen-/Fotowiderstand-Steuerung, acht Phasing-Stufen mit zwei Stufen Rückkopplung („negative, lowpass-filtered feedback“), die 741er
und den Regler OSC. PERIOD mit der schnellsten Rate am Linksanschlag; hinzu kamen bei ihm Koppelkondensatoren, Relais-Bypass, der Schalter LFO/MANUAL und Buchsen für Rate und Tiefe.
Gerechnet werden: der LFO (Schmitt-Trigger U3 und Integrator U4 mit dem Netz R8/C7/R9/R24 und OSC. PERIOD 50k log), das Netz von PHASING/AMPLITUDE (R26–R30), LOWLIM (U5B, D12),
der Lampentreiber (Q1, D7, D13 mit RANGE, D8, Q4) mit den Durchlassspannungen, zwei Lampen 7 V/100 mA in Reihe als Wärmemodell, acht Fotowiderstände (LA2 beleuchtet R67, R68, R73, R74,
LA1 R69 bis R72, laut Bestückungsplan), die Eingangsstufe U6 mit RESO (R60) und FEEDBACK (R66) samt Rückführung über R63/C21/R62 nach der zweiten Stufe, die acht Allpässe U8 bis U15
mit 15k/15k, die Koppelkondensatoren, MODULATION (R65) auf U7 und die Ausgangsteiler 22k/2,4k. Die 741 begrenzen weich bei ±13 V.</p>
<table class="chk">
  <thead><tr><th>Prüfpunkt</th><th>Bezug</th><th>Hier</th></tr></thead>
  <tbody>
    <tr><td>Signalweg (Kleinsignal)</td><td>Knotennetz aller Bauteile des Signalwegs (741 als Verstärkung 10⁶, mit R53, C22/C29, C25/C26, R51, U7, C23/C24)</td><td>höchstens 0,001 dB Abweichung, 30 Hz bis 16 kHz</td></tr>
    <tr><td>Zeitbereich</td><td>Sinus durch den Rechenkern (MANUAL, Lampen eingeschwungen) gegen die Formel</td><td>höchstens 0,08 dB (2× und 4×, FEEDBACK 0 und 10)</td></tr>
    <tr><td>LFO</td><td>Rechnung: Hub (13/22) · 12 V, Ladestrom über R8 + R9 + R24∥R25, Teiler R24/(R24 + R25), Glied R8/C7</td><td>gleich bis 0,04 %; 39 Hz am Linksanschlag, 0,62 Hz in der Mitte, 0,094 Hz rechts</td></tr>
    <tr><td>Tiefennetz</td><td>Handrechnung W = P = 7,15 V (LFO), 3,49 V (MANUAL, PHASING 0)</td><td>exakt</td></tr>
    <tr><td>Selbstoszillation</td><td>Schleifenverstärkung (R60 ∥ 50k)/(R62 + R63) = 1 bei FEEDBACK 10 → R60 = 128,6 kΩ</td><td>klingt bei 0,85 × ab, schwingt bei 1,25 × begrenzt</td></tr>
    <tr><td>Lampe</td><td>Nennpunkt 7 V / 100 mA, Wärmezeitkonstante (Schätzung 50 ms)</td><td>100,0 mA, 50,1 ms</td></tr>
    <tr><td>Echtes Stereo</td><td>gleicher Eingang links und rechts gegen einen Eingang; nur links am Eingang</td><td>bitgleich; rechts still (unter −300 dBFS)</td></tr>
    <tr><td>WebAssembly gegen C++</td><td>gleicher Ablauf, Stereo, 2 s</td><td>bitgleich</td></tr>
  </tbody>
</table>
<p class="note"><b>Geschätzt</b> (nicht im Plan): die Fotowiderstände (1 kΩ beim Nennlicht der Lampe, Kennlinie R ∝ Licht^−0,8, 300 Ω bis 2 MΩ, heller werden in 8 ms, dunkler in 60 ms,
±12 % Streuung), die Lampen (2400 K bei 7 V, Widerstand ∝ T^1,2, Licht ∝ T^8,8, Wärmezeitkonstante 50 ms, die zweite 6 % träger), die Trimmer (RESO 47 kΩ, LOWLIM 6,2, RANGE 470 Ω wie auf dem
bestückten Board), die Ausgangsgrenzen der 741 und die Dioden (wie 1N4148). Messungen an einem Gerät ersetzen diese Werte.</p>
<p class="note"><b>Abweichungen vom Gerät</b>: keine Buchsen für Rate und Tiefe (bei Haible ohne Stecker wirkungslos), kein Relais-Bypass (dafür der Bypass des Players bzw. des Hosts);
das Gerät hat einen Eingang. Unter AUSGÄNGE wählbar: echtes Stereo (Grundstellung, ab 1.1: L und R laufen je durch einen eigenen Signalweg U6 bis U7, gesteuert von denselben Lampen, wie zwei Geräte an einem LFO), Mischung auf beiden (ein Eingang (L+R)/2, die Mischung an beiden Ausgängen) oder wie das Gerät (ein Eingang (L+R)/2, L Mischung, R trocken).</p>
''' + out[b:]
rep(line_starting('<footer class="note panel">Nachbau nach dem Schaltplan des Akai MFC42'),
    '<footer class="note panel">Nachbau nach Jürgen Haibles Schaltplan „JH. Krautrock Phaser“ (Nachbau des Schulte Compact Phasing A); Frontplatte eigene Gestaltung '
    '(kein Foto, kein Logo, keine Nachbildung des Originalgehäuses). „Schulte“ ist der Name des Herstellers; diese Seite ist eine unabhängige Simulation.</footer>')
# ---- Hauptskript ----
a = out.index('<script>\n(() => {\nconst $ = id => document.getElementById(id);\nconst NS')
b = out.index('})();\n\n(() => {\nconst $ = id => document.getElementById(id);\nconst A = {') + len('})();\n')
out = out[:a] + '<script>\n' + main + out[b:]
# ---- Player ----
rep('window.FEQ', 'window.ETQ', out.count('window.FEQ'))
rep('function showPeaks(p) { if (window.ETQ.peaks) window.ETQ.peaks(p); }   // Aussteuerung und Anzeige der Firmware', 'function showPeaks(p) { if (window.ETQ.peaks) window.ETQ.peaks(p); }   // Aussteuerung, Lampen und Fotowiderstände')
rep("await A.ctx.audioWorklet.addModule('fakeei-worklet.js');", "await A.ctx.audioWorklet.addModule('etlusch-worklet.js');")
rep("A.node = new AudioWorkletNode(A.ctx, 'fakeei-mfc42',", "A.node = new AudioWorkletNode(A.ctx, 'etlusch',")
rep("new Worker('fakeei-render.js')", "new Worker('etlusch-render.js')", 2)
rep("if (!globalThis.FEDSP) await new Promise((res, rej) => { const sc = document.createElement('script'); sc.src = 'fakeei-worklet.js';", "if (!globalThis.ETDSP) await new Promise((res, rej) => { const sc = document.createElement('script'); sc.src = 'etlusch-worklet.js';")
rep("const { FeWasm, imports } = globalThis.FEDSP, r = await WebAssembly.instantiate(wasmBin(), imports), eng = new FeWasm(r.instance || r, fs);", "const { EtWasm, imports } = globalThis.ETDSP, r = await WebAssembly.instantiate(wasmBin(), imports), eng = new EtWasm(r.instance || r, fs);")
rep("name = base + '-fakeei-mfc42.wav';", "name = base + '-etlusch.wav';")
for bad in ('fakeei', 'FakeEi', 'FEDSP', 'FeWasm', 'fe_', 'MFC42', 'Akai', 'Filtermodul', 'FEQ', 'kaskade'):
    hits = [l[:100] for l in out.split('\n') if bad in l and 'base64' not in l and not l.startswith('<script id="wasmcore"')]
    assert not hits, (bad, hits[:3])
dst = os.path.join(R, 'web/tonestack/etlusch'); os.makedirs(dst, exist_ok=True)
open(os.path.join(dst, 'index.html'), 'w', encoding='utf-8').write(out)
print('ok', len(out), 'Zeichen')
