#!/usr/bin/env python3
# Erzeugt web/tonestack/fakeei-mfc42/index.html aus der Seite des Viereck 34: Kopf, Texte, Leiste, Hinweise und Prüftabelle werden ersetzt,
# das Hauptskript kommt aus engine/tools/fakeei_web_main.js (Frontplatte mit Knöpfen, Tasten, Leuchten, Tempoanzeige; Diagramm; Voreinstellungen),
# der Player wird auf Stereo umgestellt (fakeei-worklet.js, fakeei-render.js). Die Parameterliste kommt aus engine/src/fakeei_params.hpp.
# Danach den Rechenkern einbetten:
#   python3 engine/tools/fakeei_web.py . && python3 engine/tools/embed_wasm.py .
# Ändert sich die Viereck-Seite, bricht das Skript an der ersten nicht mehr passenden Stelle ab (assert); dann die Ersetzung anpassen.
import base64, json, os, re, sys
R = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')
out = open(os.path.join(R, 'web/tonestack/viereck-34/index.html'), encoding='utf-8').read()

def rep(a, b, n=1):
    global out
    c = out.count(a)
    assert c == n, (c, a[:120])
    out = out.replace(a, b)

def line_starting(prefix):
    hits = [l for l in out.split('\n') if l.startswith(prefix)]
    assert len(hits) == 1, (len(hits), prefix)
    return hits[0]

# ---- Parameter aus dem Kern ----
hdr = open(os.path.join(R, 'engine/src/fakeei_params.hpp'), encoding='utf-8').read()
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
main = open(os.path.join(R, 'engine/tools/fakeei_web_main.js'), encoding='utf-8').read()
order = re.search(r"\[('MCUT'[^\]]*)\]\.forEach", main).group(1)
keys = [k.strip().strip("'") for k in order.replace('\n', ' ').split(',')]
assert keys == [x.strip()[2:] for x in enum.replace('\n', ' ').split(',') if x.strip()], 'Reihenfolge der Parameter in fakeei_web_main.js'
geo = json.load(open(os.path.join(R, 'engine/gen/fakeeigeo.json')))
main = main.replace('__PD__', json.dumps(PD, ensure_ascii=False, separators=(',', ':'))).replace('__GEO__', json.dumps(geo, separators=(',', ':')))

# ---- Kopf ----
rep('<title>Viereck 34</title>', '<title>FakeEi MFC42</title>')
rep(line_starting('<meta name="description" content="Viereck 34'),
    '<meta name="description" content="FakeEi MFC42: Filtermodul nach dem Schaltplan des Akai MFC42 gerechnet: vier Zustandsvariablen-Filter mit SSM2164 als Mono- (2/4/8 Pole) und Stereokanal (2/4 Pole), '
    'Tiefpass, Hochpass, Bandpass, Kerbfilter, Resonanz bis zur Selbstoszillation, Groove-Modulator mit LFO, Hüllkurve und Tempo, Phaser, Distortion und EQ; mit Anhören eigener Audiodateien in Stereo.">')
rep('viereck-34-192.png', 'fakeei-mfc42-192.png'); rep('viereck-34-180.png', 'fakeei-mfc42-180.png')
rep('.fbtn .fbdown{opacity:0;pointer-events:none}.fbtn.an .fbdown{opacity:1}',
    '.fbtn .fbdown{opacity:0;pointer-events:none}.fbtn.an .fbdown,.fbtn:active .fbdown{opacity:1}\n#drive .stg .sb::after{left:83.33%;margin-left:-1px}   /* Strich: Grenze der Operationsverstärker (Balken bis 120 %) */\n'
    '#drive{grid-template-columns:repeat(2,minmax(120px,1fr))}')
rep('<h1>Viereck 34: Tilt-Klangregelung nach dem Quad 34</h1>', '<h1>FakeEi MFC42: Filtermodul nach dem Akai MFC42</h1>')
rep(line_starting('  <p>Der Klangteil des Vorverstärkers Quad 34'),
    '  <p>Das analoge Filtermodul Akai MFC42 (2001) aus dem Werksschaltplan gerechnet: vier gleiche Zustandsvariablen-Filter mit SSM2164-VCAs, als Monokanal mit 2, 4 oder 8 Polen '
    'und als Stereokanal mit 2 oder 4 Polen, je Tiefpass, Hochpass, Bandpass oder Kerbfilter, mit Resonanz bis zur Selbstoszillation; dazu der Groove-Modulator (LFO mit vier Wellenformen '
    'oder Hüllkurve, nach Tempo oder frei), der Phaser mit NJM13700, die Dioden-Distortion und der Ausgangs-EQ. Die Analogschaltung stammt aus dem Plan; die Kennlinien der Firmware '
    '(welcher Reglerwert welche Frequenz, welche Zeit) sind geschätzt, bis Messungen am Gerät vorliegen.</p>')
# ---- Frontplatte ----
jpg = base64.b64encode(open(os.path.join(R, 'engine/gen/fakeeipanel.jpg'), 'rb').read()).decode()
old = line_starting('      <img src="data:image/jpeg;base64,')
assert 'alt=' in old
rep(old, '      <img src="data:image/jpeg;base64,' + jpg + '" alt="Frontplatte FakeEi MFC42" width="%d" height="%d">' % (geo['W'], geo['H']))
rep('<svg id="frontsvg" viewBox="0 0 1600 240"', '<svg id="frontsvg" viewBox="0 0 %d %d"' % (geo['W'], geo['H']))
rep('.frontbox{position:relative;min-width:720px;line-height:0}', '.frontbox{position:relative;min-width:1000px;line-height:0}')
rep(line_starting('  <div class="kipp" id="kipp"'),
    '  <div class="kipp" id="kipp" role="group" aria-label="Modell-Schalter"><div class="kipp2"><div class="kgrp"><label class="kt" for="alevel">LEVEL</label><select id="alevel" class="ksel"></select>'
    '<span class="ks">0 dBFS der Datei entspricht diesem Pegel an den Eingangsbuchsen (Spitzenwert eines Sinus); höher = Filter, Phaser und Distortion stärker ausgesteuert; das Gerät verträgt höchstens +16 dBu, darüber begrenzen die Eingangsstufen</span></div>'
    '<div class="kgrp"><label class="kt" for="aqual">QUALITÄT</label><select id="aqual" class="ksel"><option value="0">2× Überabtastung</option><option value="1">4× Überabtastung</option></select>'
    '<span class="ks">4×: weniger Spiegelfrequenzen der Distortion und genauere Höhen, doppelte Rechenlast; hier in der Grundstellung 2× (schwache Geräte), im Plugin 4×</span></div>'
    '<div class="kgrp drive" id="drive"><span class="kt">DRIVE</span>'
    + ''.join(f'<div class="stg"><span class="sn">{n}</span><span class="sb"><i></i></span><span class="sv">–</span></div>' for n in ['Eingang, Filter und Summen', 'Phaser (OTAs)', 'Ausgang IC1/IC2'])
    + '<span class="ks">Spitzenwert, 100 % = Grenze der Operationsverstärker (±8 V, Strich), beim Phaser = OTA ganz übersteuert (Ausgangsstrom = Steuerstrom; '
    'ab etwa 60 % (gelb) rund 1 % Klirr); beim Abspielen</span></div></div></div>')
rep(line_starting('  <figcaption>Knopf nach oben oder unten ziehen'),
    '  <figcaption>Knopf nach oben oder unten ziehen = drehen; seitliches Wischen dreht nie. Am Rechner auch Mausrad, Pfeiltasten (mit Umschalt in großen Schritten) und Doppelklick = Grundstellung. '
    'Die Firmware-Regler laufen wie am Gerät von 0 bis 127, stufenlos. Poltasten: nochmals antippen schaltet den Kanal ab; Mono 8 Pole und Stereo 4 Pole brauchen dieselben Filterzellen, die zuletzt gewählte gilt '
    '(die andere Leuchte glimmt schwach). WAVE und CLOCK schalten weiter, TAP misst das Tempo aus den letzten zwei Anschlägen, Drehen an RATE schaltet auf freien Takt, TRIGGER löst die Hüllkurve aus, solange er gedrückt ist. '
    'INPUT ROUTING (links): Stereodatei in den Stereokanal, ihre Summe in den Monokanal, oder beides.</figcaption>')
# ---- Diagramm ----
rep('<div class="ph"><h2 id="ph-plot">Frequenzgang</h2><p>Klangteil allein (Kleinsignal, aus der Schaltung), 20 Hz bis 20 kHz; 0 dB = flach mit BALANCE in der Mitte bei 1 kHz. Gestrichelt: alles flach, ohne Filter.</p></div>',
    '<div class="ph"><h2 id="ph-plot">Frequenzgang</h2><p>Filterkanal mit Ausgangs-EQ (Kleinsignal, ohne Modulation), 20 Hz bis 20 kHz; 0 dB = Filter aus und EQ in der Mitte. '
    'Gezeigt wird der Stereokanal, bei INPUT ROUTING „Mono“ der Monokanal. Die Lage der Eckfrequenz ist geschätzt.</p></div>')
rep('<label><input type="checkbox" id="showRef" checked> Flache Kurve einblenden</label>', '<label><input type="checkbox" id="showRef" checked> Vergleichskurve einblenden</label>')
rep('<span><i class="r"></i>Einzelne Bänder (Farben wie die Knopfkappen)</span>', '<span><i class="r"></i><span id="lgRef">Filter aus (nur EQ)</span></span>')
# ---- Anhören ----
rep('<p>Eigene Aufnahme durch den Equalizer spielen, umschalten, vergleichen, herunterladen.</p>', '<p>Eigene Aufnahme in Stereo durch das Filtermodul spielen, umschalten, vergleichen, herunterladen.</p>')
rep('<button type="button" data-lm="on" aria-pressed="true">Mit EQ</button>', '<button type="button" data-lm="on" aria-pressed="true">Mit Filter</button>')
rep('title="Taste B: zwischen Originaldatei und Equalizer umschalten"', 'title="Taste B: zwischen Originaldatei und Filtermodul umschalten"')
rep('title="Im Bypass wird das Original auf die Lautstärke des Equalizers gebracht', 'title="Im Bypass wird das Original auf die Lautstärke des Filtermoduls gebracht')
rep('title="Die Datei einmal durch den Equalizer rechnen und als WAV speichern (mono, 24 Bit, aktuelle Einstellung)"', 'title="Die Datei einmal durch das Filtermodul rechnen und als WAV speichern (stereo, 24 Bit, aktuelle Einstellung)"')
rep(line_starting('  <p class="note">Die Datei wird nur in deinem Browser verarbeitet'),
    '  <p class="note">Die Datei wird nur in deinem Browser verarbeitet und nirgendwohin hochgeladen. Sie liegt an den Eingängen an wie ein Signal mit dem unter LEVEL gewählten Pegel '
    '(Grundstellung +16 dBu für 0 dBFS); die Ausgangsspannung wird mit demselben Bezug zurückgerechnet. Hohe Resonanz kann deutlich lauter werden als das Original: Lautstärke senken, '
    'wenn „Übersteuert“ erscheint. Gerechnet wird stereo wie im Plugin.</p>')
rep(line_starting('  <p class="note"><b>Bypass</b> schaltet auf die unbearbeitete Datei'),
    '  <p class="note"><b>Bypass</b> schaltet auf die unbearbeitete Datei um (20 ms Überblendung), auf Wunsch auf die Lautstärke des Filtermoduls angeglichen. Das Original ist dabei um die Laufzeit '
    'des Rechenkerns verzögert, damit beim Umschalten nichts springt.</p>')
rep(line_starting('  <p class="note">Bei 44,1 und 48 kHz rechnet der Kern'),
    '  <p class="note">Gerechnet wird mit doppelter oder vierfacher Abtastrate (QUALITÄT; höchstens etwa 200 kHz); das Überabtastfilter kostet 64 Abtastwerte Verzögerung (1,3 ms bei 48 kHz), die Plugins melden sie dem Host. '
    'Ohne Host gibt es keinen Host-Takt: CLOCK schaltet hier zwischen RATE (frei) und BPM (TEMPO, TAP). Die Leuchten MOD, TAP und PEAK und die Tempoanzeige folgen der Wiedergabe.</p>')
# ---- Einstellungen ----
rep('<button class="btn" type="button" id="pFlat">Klang neutral (TILT 0, BASS 0 dB, Filter aus)</button>', '<button class="btn" type="button" id="pFlat">Neutral (Filter, Modulation und Effekte aus, EQ Mitte)</button>')
# ---- Schaltung und Prüfung ----
a = out.index('<p class="note">Gerechnet wird der linke Kanal vom Koppelkondensator C36')
b = out.index('</section>', a)
out = out[:a] + '''<p class="note">Gerechnet wird je Kanal der Signalweg des Werksschaltplans (PC FILTER/JACK/PHASER BLK, PC OPERATION BLK): Eingänge (Stereo invertierend 47K/47K, Mono als Folger), INPUT-Potis, die vier gleichen Filterzellen
(Summierer NJM4558 mit 47K, Integratoren NJM2082 mit 180 pF, SSM2164 mit 30K davor, Resonanz-VCA in der Rückführung des Bandpasses), Pegel und PAN über weitere SSM2164,
Summen, Phaser (Summierer IC16A mit fester Mitkopplung über einen Hochpass, vier Allpässe mit NJM13700 und 3300 pF, Mischung 27K/47K/18K; eingeschaltet über der Allpass-Frequenz
etwa 9 dB lauter, unter 100 Hz nur 3,3 … 3,8 dB, und invertiert, wie im Plan; Steuerstrom aus dem DAC über IC21 und R391, mit C178 10 µF an der Steuerleitung), Distortion (Verstärkung etwa 21 – der Rückkopplungswiderstand ist im Scan nicht sicher lesbar –, 10 µF und 2,2K in Reihe, zwei Dioden 1SS133 gegen Masse,
VCA für OUTPUT) und der Baxandall-EQ der Bedienplatine mit MAIN VOLUME. Jede Filterzelle wird je Steuertakt der Firmware exakt diskretisiert (Matrixexponential), mit zwei- oder vierfacher
Überabtastung (QUALITÄT; im Plugin in der Grundstellung vierfach; intern höchstens etwa 200 kHz).</p>
<table class="chk">
  <thead><tr><th>Prüfpunkt</th><th>Bezug</th><th>Hier</th></tr></thead>
  <tbody>
    <tr><td>Filterzelle: Zustandsmodell</td><td>Netz aus den Bauteilwerten des Plans (Operationsverstärker, VCAs als gesteuerte Stromquellen)</td><td>gleich bis 6·10⁻⁵ (relativ), alle vier Ausgänge</td></tr>
    <tr><td>Eckfrequenz und Güte</td><td>f0 = g · 1/(2π · 30 kΩ · 180 pF) = g · 29,5 kHz, Q = 30K/(47K · Resonanz-VCA)</td><td>exakt (ohne Laufzeit der Bauteile)</td></tr>
    <tr><td>Diskretisierung</td><td>Kleinsignal der Zelle</td><td>höchstens 0,25 dB bis 5 kHz bei 96 kHz, Fehler fällt mit der Abtastzeit im Quadrat</td></tr>
    <tr><td>Selbstoszillation</td><td>Anleitung: „It even oscillates when the knob is turned up too high“</td><td>schwingt bei hoher RESONANCE, Tonhöhe = Eckfrequenz (höchstens 0,12 % bis 20 kHz); der Einsatz hängt von CUTOFF ab (RES 83 bei 19 kHz … RES 127 bei 140 Hz), darunter keine Schwingung – das folgt aus der geschätzten Laufzeit der Bauteile und wird am Gerät gemessen</td></tr>
    <tr><td>EQ</td><td>Baxandall der Bedienplatine (3,3k/0,1 µ/10K B/1,8k/8,2 nF), 1K davor (R314)</td><td>Mitte −2,5 / −3,1 / −3,5 dB bei 50 Hz / 1 kHz / 10 kHz (durch R314); LOW +9,1/−10,9 dB bei 50 Hz, HIGH +9,4/−10,4 dB bei 10 kHz</td></tr>
    <tr><td>Phaser</td><td>Formel des Aufbaus laut Scan (Summierer, Mitkopplung 22K/47K, vier Allpässe mit dem Basisstrom der Puffer, Mischung 27K/47K/18K)</td><td>höchstens 0,1 dB Abweichung; Kerben bei 0,41 und 2,41 × Allpass-Frequenz (−9,3 / −10,8 dB), breites Band +8,4 dB</td></tr>
    <tr><td>Phaser großsignal</td><td>dieselbe Rechnung mit voll gelöster Schleife (OTAs und Begrenzer ohne Linearisierung), 0,3 … 4 V bei 1 kHz</td><td>Abweichung −51 … −78 dB</td></tr>
    <tr><td>WebAssembly gegen C++</td><td>gleicher Ablauf, Stereo, 2 s</td><td>bitgleich</td></tr>
  </tbody>
</table>
<p class="note"><b>Geschätzt</b> (die Firmware steckt im Maskenspeicher der CPU und ist nicht verfügbar): CUTOFF 20 Hz bis 20 kHz logarithmisch über 0 … 127; RESONANCE bis −76 dB am Resonanz-VCA
(der ganze Bereich des 12-Bit-DAC), quadratisch über dem Weg; LEVEL, PAN, DISTORTION OUTPUT; LFO-Rate 0,05 … 20 Hz, Hüllkurvenzeiten 2 ms … 5 s, Phaser-LFO 0,05 … 10 Hz (der Steuerweg selbst nach dem Scan: DAC-Spannung 2,5 … 0 V linear in den Steuerstrom, Allpässe etwa 346 Hz … 2,06 kHz, R336 als 12K gelesen, „1.2K“ ist auch in Originalauflösung nicht auszuschließen); die OTAs des Phasers arbeiten ohne Linearisierungsdioden (Pin 2/15 im Plan offen) mit (X + Y)/29 am Eingang und verzerren laut Rechnung schon ab etwa 0,3 V am Allpass-Eingang (1 % Klirr bei LEVEL +16 dBu je nach Frequenz ab etwa −26 bis −20 dBFS, Sinus) – ob das Original bei gleichem Pegel genauso verzerrt, ist nicht gemessen;
Steuertakt 1 kHz, die Steuerspannungen gleiten über einen Takt zum neuen Wert (ab 1.4; am Gerät läuft CUTOFF laut einem Besitzer glatt durch). Dazu die Laufzeit der Operationsverstärker (wie ein Tiefpass bei 1 MHz je Integrator), die bestimmt, ab welcher RESONANCE eine Zelle von selbst schwingt,
die Ausgangsgrenze ±8 V (NJM4558 an ±9 V laut Datenblatt) und die Dioden (wie 1N4148). Messungen am Gerät nach dem Messplan (docs/mfc42/MESSPLAN.md) ersetzen diese Werte.</p>
<p class="note"><b>Abweichungen vom Gerät</b>: kein MIDI (kein MIDI-Clock, kein Notenauslöser – im Plugin Host-Tempo und der automatisierbare Parameter Trigger); beim Host-Takt folgt
der LFO der Songposition (am Gerät laut einem Nutzerbericht nur die Rate); PHASER und DISTORTION blenden nacheinander aus und ein (2,5 + 2,5 ms), statt hart (mit Knacken) zu schalten; keine Eingangsstufe für Plattenspieler.</p>
''' + out[b:]
rep(line_starting('<footer class="note panel">Nachbau nach dem Schaltplan des Quad 34'),
    '<footer class="note panel">Nachbau nach dem Schaltplan des Akai MFC42; Frontplatte eigene Gestaltung (kein Foto, kein Logo, keine Nachbildung der Akai-Frontplatte). '
    '„Akai“ ist eine Marke ihres Inhabers; diese Seite ist eine unabhängige Simulation.</footer>')
# ---- Hauptskript ----
a = out.index('<script>\n(() => {\nconst $ = id => document.getElementById(id);\nconst NS')
b = out.index('})();\n\n(() => {\nconst $ = id => document.getElementById(id);\nconst A = {') + len('})();\n')
out = out[:a] + '<script>\n' + main + out[b:]
# ---- Player: Stereo ----
rep('window.VRQ', 'window.FEQ', out.count('window.VRQ'))
rep('function showPeaks() {}   // keine Aussteuerungsanzeige: der Equalizer ist linear', 'function showPeaks(p) { if (window.FEQ.peaks) window.FEQ.peaks(p); }   // Aussteuerung und Anzeige der Firmware')
rep("await A.ctx.audioWorklet.addModule('viereck-worklet.js');", "await A.ctx.audioWorklet.addModule('fakeei-worklet.js');")
rep("A.node = new AudioWorkletNode(A.ctx, 'viereck-34',", "A.node = new AudioWorkletNode(A.ctx, 'fakeei-mfc42',")
rep("w = new Worker('viereck-render.js')", "w = new Worker('fakeei-render.js')", 2)
rep("prefill: Math.round(A.ctx.sampleRate * (0.06 + 2 * (A.ctx.baseLatency || 0.02))) }, [ch.port2]);", "prefill: Math.round(A.ctx.sampleRate * (0.06 + 2 * (A.ctx.baseLatency || 0.02))), lat: d.latency || 0 }, [ch.port2]);")
a = out.index('function wav24(y, fs) {'); b = out.index('async function download() {')
out = out[:a] + r'''function wav24(y, fs) {   // WAV, 2 Kanäle, 24 Bit PCM; y = [L, R]
  const n = y[0].length, bytes = 44 + n * 6, b = new ArrayBuffer(bytes), v = new DataView(b), w = (o, t) => { for (let i = 0; i < t.length; i++) v.setUint8(o + i, t.charCodeAt(i)); };
  w(0, 'RIFF'); v.setUint32(4, bytes - 8, true); w(8, 'WAVE'); w(12, 'fmt '); v.setUint32(16, 16, true); v.setUint16(20, 1, true); v.setUint16(22, 2, true);
  v.setUint32(24, fs, true); v.setUint32(28, fs * 6, true); v.setUint16(32, 6, true); v.setUint16(34, 24, true); w(36, 'data'); v.setUint32(40, n * 6, true);
  let o = 44; for (let i = 0; i < n; i++) for (let c = 0; c < 2; c++) { const x = Math.max(-1, Math.min(1, y[c][i])); let q = Math.round(x * 8388607); if (q < 0) q += 16777216; v.setUint8(o, q & 255); v.setUint8(o + 1, (q >> 8) & 255); v.setUint8(o + 2, (q >> 16) & 255); o += 3; }
  return b;
}
// Abtastrate der Datei aus ihrem Kopf (WAV, FLAC, MP3, Ogg Vorbis/Opus); null = unbekannt (M4A/AAC u. a.: dann die Rate der Wiedergabe)
function fileRate(ab) { try { const u = new Uint8Array(ab), n = u.length, dv = new DataView(ab), s4 = o => String.fromCharCode(u[o], u[o + 1], u[o + 2], u[o + 3]);
    if (n > 12 && s4(0) === 'RIFF' && s4(8) === 'WAVE') { for (let o = 12; o + 16 <= n;) { const len = dv.getUint32(o + 4, true); if (s4(o) === 'fmt ') return dv.getUint32(o + 12, true) || null; o += 8 + len + (len & 1); } return null; }
    if (n > 21 && s4(0) === 'fLaC') return ((u[18] << 12) | (u[19] << 4) | (u[20] >> 4)) || null;
    if (n > 4 && s4(0) === 'OggS') { for (let o = 0; o + 16 < Math.min(n, 65536); o++) { if (u[o] === 1 && s4(o + 1) === 'vorb' && u[o + 5] === 105 && u[o + 6] === 115) return dv.getUint32(o + 12, true) || null;
        if (s4(o) === 'Opus' && s4(o + 4) === 'Head') return 48000; } return null; }
    if (n > 12 && s4(4) === 'ftyp') return null;
    let o = 0; if (n > 10 && u[0] === 73 && u[1] === 68 && u[2] === 51) o = 10 + (((u[6] & 127) << 21) | ((u[7] & 127) << 14) | ((u[8] & 127) << 7) | (u[9] & 127)) + (u[5] & 16 ? 10 : 0);
    // MP3: der erste Rahmen direkt nach dem ID3-Kopf (Nullbytes davor übersprungen); sonst unbekannt (eine Suche fände in MP4/M4A falsche Rahmenköpfe)
    while (o < n - 4 && u[o] === 0) o++;
    if (o < n - 4 && u[o] === 255 && (u[o + 1] & 0xe0) === 0xe0) { const ver = (u[o + 1] >> 3) & 3, lay = (u[o + 1] >> 1) & 3, ri = (u[o + 2] >> 2) & 3, br = u[o + 2] >> 4;
      if (ver !== 1 && lay !== 0 && ri !== 3 && br !== 15 && br !== 0) return [44100, 48000, 32000][ri] / (ver === 3 ? 1 : ver === 2 ? 2 : 4); }
    return null; } catch (e) { return null; } }
// Export mit der Rate der Datei (ab 1.6): decodeAudioData rechnet auf die Rate des Wiedergabe-Kontexts um, deshalb die Datei für den Export mit einem
// OfflineAudioContext in ihrer eigenen Rate dekodieren und dort rechnen; geht das nicht, mit der Rate der Wiedergabe
async function srcForExport() { const r = A.fileRate; if (!r || r === A.ctx.sampleRate || !A.fileBytes || typeof OfflineAudioContext === 'undefined') return { fs: A.ctx.sampleRate, b: A.buf };
  try { const b = await new OfflineAudioContext(2, 1, r).decodeAudioData(A.fileBytes.slice(0)); return b.sampleRate === r ? { fs: r, b } : { fs: A.ctx.sampleRate, b: A.buf }; } catch (e) { return { fs: A.ctx.sampleRate, b: A.buf }; } }
async function renderThroughAmp(prm, onProgress) {
  const { fs, b } = await srcForExport(), xl = b.getChannelData(0).slice(0), xr = b.getChannelData(b.numberOfChannels > 1 ? 1 : 0).slice(0);
  let w; try { w = new Worker('fakeei-render.js'); } catch (e) { return renderMain(prm, fs, xl, xr, onProgress); }
  try { return await new Promise((res, rej) => { w.onerror = e => rej(new Error(e.message || 'Rechen-Thread')); w.onmessage = ev => { const d = ev.data || {};
      if (d.wasm === false) rej(new Error(d.error || 'WebAssembly')); if ('progress' in d) onProgress(d.progress); if (d.done) res({ y: d.done, fs }); };
    w.postMessage({ params: prm, wasm: wasmBin().buffer.slice(0), fs, render: [xl.slice(0), xr.slice(0)] }); }); }
  catch (err) { return renderMain(prm, fs, xl, xr, onProgress); }   // Rechen-Thread nicht verfügbar oder gescheitert: im Hauptthread rechnen
  finally { w.terminate(); }
}
// Ausweichweg ohne Rechen-Thread: derselbe Kern im Hauptthread, in Stücken (die Seite bleibt bedienbar), mit Latenzausgleich
async function renderMain(prm, fs, xl, xr, onProgress) {
  if (!globalThis.FEDSP) await new Promise((res, rej) => { const sc = document.createElement('script'); sc.src = 'fakeei-worklet.js'; sc.onload = res; sc.onerror = () => rej(new Error('Rechenkern nicht ladbar')); document.head.appendChild(sc); });
  const { FeWasm, imports } = globalThis.FEDSP, r = await WebAssembly.instantiate(wasmBin(), imports), eng = new FeWasm(r.instance || r, fs); eng.setTarget(prm);
  const n = xl.length, yl = new Float32Array(n), yr = new Float32Array(n), lat = eng.lat, B = 4096, tl = new Float32Array(B), tr = new Float32Array(B);
  for (let p = 0, k = 0; p < n + lat; p += B, k++) { const e2 = Math.min(n + lat, p + B), len = e2 - p; for (let i = 0; i < len; i++) { tl[i] = p + i < n ? xl[p + i] : 0; tr[i] = p + i < n ? xr[p + i] : 0; }
    eng.process(tl, tr, len); for (let i = 0; i < len; i++) { const j = p + i - lat; if (j >= 0 && j < n) { yl[j] = tl[i]; yr[j] = tr[i]; } }
    if (k % 8 === 7) { onProgress(Math.min(1, e2 / n)); await new Promise(r2 => setTimeout(r2, 0)); } }
  return { y: [yl, yr], fs }; }
''' + out[b:]
rep("const g = Math.pow(10, +$('avol').value / 20); let pk = 0; for (let i = 0; i < y.length; i++) { y[i] *= g; const a = Math.abs(y[i]); if (a > pk) pk = a; }",
    "const g = Math.pow(10, +$('avol').value / 20); let pk = 0; for (const c of y) for (let i = 0; i < c.length; i++) { c[i] *= g; const a = Math.abs(c[i]); if (a > pk) pk = a; }")
rep("let note = ''; if (pk > 0.999) { const k = 0.999 / pk; for (let i = 0; i < y.length; i++) y[i] *= k;",
    "let note = ''; if (pk > 0.999) { const k = 0.999 / pk; for (const c of y) for (let i = 0; i < c.length; i++) c[i] *= k;")
rep("name = base + '-viereck-34.wav';", "name = base + '-fakeei-mfc42.wav';")
rep("    const y = await renderThroughAmp(prm, f =>", "    const { y, fs: rfs } = await renderThroughAmp(prm, f =>")
rep("wav24(y, A.ctx.sampleRate)", "wav24(y, rfs)")
rep("    const buf = await A.ctx.decodeAudioData(await file.arrayBuffer());", "    const ab = await file.arrayBuffer(); A.fileRate = fileRate(ab); A.fileBytes = ab.slice(0); const buf = await A.ctx.decodeAudioData(ab);")
rep("    A.buf = null; A.peaks = null; $('wave').hidden = true;", "    A.buf = null; A.fileBytes = null; A.peaks = null; $('wave').hidden = true;")
rep("st.textContent = `Gespeichert: ${name} (mono, 24 Bit, ${A.ctx.sampleRate} Hz,", "st.textContent = `Gespeichert: ${name} (stereo, 24 Bit, ${rfs} Hz,")
for bad in ('viereck', 'Viereck', 'VRDSP', 'VrWasm', 'vr_', 'Quad 34', 'Quad-'):
    hits = [l[:100] for l in out.split('\n') if bad in l and 'base64' not in l]
    assert not hits, (bad, hits[:3])
dst = os.path.join(R, 'web/tonestack/fakeei-mfc42'); os.makedirs(dst, exist_ok=True)
open(os.path.join(dst, 'index.html'), 'w', encoding='utf-8').write(out)
print('ok', len(out), 'Zeichen')
